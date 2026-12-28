#include "EmberFoe.h"
#include "EmberGameMode.h"
#include "EmberPilgrim.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
static constexpr float CUE = .42f;

AEmPilgrim* AEmFoe::P() const { return G()->Player; }
float AEmFoe::Dist() const { return Flat(P()); }
float AEmFoe::HoldOf(const FEmMove& M) const { const float* H = FEmData::Get().Hold.Find(D.Char.ToString() + TEXT(":") + M.Clip.ToString()); return H ? *H : M.Win.Num() ? M.Win[0].X : 0; }
float AEmFoe::LagOf(const FEmMove& M) const { const float* H = FEmData::Get().Lag.Find(D.Char.ToString() + TEXT(":") + M.Clip.ToString()); return H ? *H : .02f; }

void AEmFoe::Begin(const FEmSpawn& S, const FVector& At)
{
	D = FEmData::Get().Defs[S.Type]; Spawn = S; Soft = S.Soft; if (Soft.bOn) { D.Dmg *= Soft.Dmg; D.Sight *= Soft.Sight; D.Cd *= Soft.Cd; if (Soft.Moves.Num()) for (auto& M : D.Moves) if (!Soft.Moves.Contains(M.Index)) M.W = 0; }
	const FString C = D.Char.ToString(); const bool bGolem = C == TEXT("golem"); if (bGolem) { SockR = TEXT("weapon_r"); SockL = TEXT("weapon_l"); bTipY = true; }
	Setup(D.Char, bGolem ? FString(TEXT("/Game/StoneGolem/Mesh/SKM_StoneGolem.SKM_StoneGolem")) : FString::Printf(TEXT("/Game/Emberfall/Chars/%s/%s/SkeletalMeshes/%s.%s"), *C, *C, *C, *C), bGolem ? FString(TEXT("/Game/StoneGolem/Animations/AS_StoneGolem_")) : FString::Printf(TEXT("/Game/Emberfall/Chars/%s/%s/SkeletalMeshes/%s"), *C, *C, *C), D.Radius, D.Scale);
	Hp = MaxHp = D.Hp; Poise = D.Poise; StepSnd = D.Step; if (D.Weapon.Num()) Equip(true, D.Weapon[0], D.WScale); if (D.Weapon.Num() > 1) Equip(false, D.Weapon[1]); if (D.Weapon.Num() && D.Weapon[0] == TEXT("claw")) LenR = .28f;
	SetActorLocation(At + FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 3)); Yaw = S.Yaw; Home = GetActorLocation(); LosT = FMath::FRand() * .15f; Set(S.bSleep ? EEm::Sleep : D.bBoss ? EEm::Wait : EEm::Idle); if (S.bSleep) Play("rise", 0, 0, .02f); else Play(D.Loco["idle"], 0, 1, FMath::FRand());
}
void AEmFoe::OnState(EEm S) { if (S != EEm::Attack) { if (Te.bRun) UpperOff(.12f); Te = FTele(); HitIn = -1; if (bTrail) { Trail(false); bTrail = false; } } if (S != EEm::Suspect) Sq = 0; bChecked = false; }
bool AEmFoe::Path(const FVector& To) { Way.Reset(); auto* N = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld()); if (!N) return false; auto* Pa = N->FindPathToLocationSynchronously(GetWorld(), Feet(), To); if (!Pa || !Pa->IsValid() || Pa->PathPoints.Num() < 2) return false; Way = Pa->PathPoints; Way.RemoveAt(0); return true; }

void AEmFoe::Tick(float Dt)
{
	if (bGone || !Meta || !P()) return; St += Dt; LastHit += Dt; if (Cooldown > 0) Cooldown -= Dt; for (auto& C : MvCd) C.Value -= Dt; if (LastHit > 3) Poise = FMath::Min(D.Poise, Poise + Dt * D.Poise * .35f); for (int32 I = Later.Num() - 1; I >= 0; I--) if ((Later[I].Key -= Dt) <= 0) { auto F = MoveTemp(Later[I].Value); Later.RemoveAt(I); F(); }
	if (bGuarding && !Soft.bWall && (GuardFor -= Dt) < 0) { bGuarding = false; UpperOff(.25f); }
	TimeK = State == EEm::Attack ? 1 + (Phase - 1) * .07f : 1; if (D.bBoss && Alive() && Phase > 1) { if (State != EEm::Stun && State != EEm::Stagger) { GlowC = FLinearColor(1, .36f, .08f); GlowK += (.35f - GlowK) * EmDamp(2, Dt); } if (FMath::FRand() < Dt * 26) G()->Embers(Chest(FMath::FRandRange(.2f, .9f)), 1, .3f, 1.1f); }
	TickState(Dt); if (Soft.bWall && !WeapL.IsEmpty() && !bGuarding && St > .25f && (State == EEm::Chase || State == EEm::Circle)) { bGuarding = true; UpperPlay("guard", .2f); }
	Super::Tick(Dt); if (State == EEm::Attack) AfterAttack(Dt); else if (State == EEm::Stagger || State == EEm::Knock || State == EEm::Rise || State == EEm::Wake || State == EEm::Dead || State == EEm::Stun) Locomote(Dt); else if (State == EEm::Sleep || State == EEm::Held) Locomote(Dt, FVector::ZeroVector, false);
	Mark = FMath::Max(0.f, Mark - Dt * .9f); if (Alive() && State != EEm::Attack) G()->Separate(this);
}
bool AEmFoe::Sense(float Dt)
{
	auto* Pl = P(); if (!Pl->Alive() || !G()->bPlay) return false; const float Ds = Dist(); float R = 0; bool bSaw = false;
	if (Ds < D.Sight * 1.4f) { const float S = D.Sight * (State == EEm::Suspect ? 1.2f : 1) * Pl->Vis, A = FMath::Abs(AngleTo(Pl->GetActorLocation())), Cone = A < 1 ? 1 : A < 1.7f && Ds < 6 * Pl->Vis ? .4f : 0; if (Cone > 0 && Ds < S && State != EEm::Sleep) { if ((LosT -= Dt) <= 0) { LosT = .12f; bLos = G()->See(Chest(.88f), Pl->Chest(Pl->bCrouch ? .45f : .8f)); } if (bLos) { R = Cone * (.45f + 4.6f * FMath::Pow(1 - Ds / S, 1.6f)) * (Pl->bCrouch ? .65f : 1); bSaw = true; } } const float N = Pl->Noise * Soft.Dull; if (Ds < N) R = FMath::Max(R, .6f + 2.2f * (1 - Ds / N)); if (Ds < .85f + Radius && !Pl->bCrouch && State != EEm::Sleep) R = FMath::Max(R, 1.6f); }
	R *= Soft.Dull; if (R > 0) { CalmT = 0; Stim = Pl->GetActorLocation(); const float Cap = bSaw || Ds < 2.4f || State == EEm::Sleep ? 2 : .94f; Aware = FMath::Max(Aware, FMath::Min(Cap, Aware + R * Dt)); } else if ((CalmT += Dt) > 1) Aware = FMath::Max(0.f, Aware - Dt * .18f); return Aware >= 1;
}
void AEmFoe::Hear(const FVector& Pt, float Kk) { if (!Alive() || !Unaware()) return; Aware = FMath::Max(Aware, FMath::Min(.94f, Kk)); Stim = Pt; CalmT = 0; if (State != EEm::Suspect && State != EEm::Sleep && Aware > .42f) Suspect(); }
void AEmFoe::Suspect() { Set(EEm::Suspect); Sq = 0; Way.Reset(); G()->Sound(D.Voice, this, .35f, 1.12f); }
void AEmFoe::Alert(bool bChain)
{
	if (!Alive() || !Unaware()) return; Mark = Aware = 1; Seen = 0; G()->Stat.Alerts++; if (State == EEm::Sleep) { Set(EEm::Wake); Play("rise", .1f, .82f, .02f); G()->Sound(D.Voice, this, .7f); return; } Set(EEm::Chase); Cooldown = FMath::Max(Cooldown, .55f); G()->Sound(D.Voice, this, .8f);
	if (bChain) for (auto* E : G()->Foes) if (E && E != this && E->Alive() && E->Unaware() && Flat(E) < 9) { TWeakObjectPtr<AEmFoe> W = E; Later.Add({ FMath::FRandRange(.5f, 1.2f), [this, W] { if (!W.IsValid() || !W->Alive() || !W->Unaware() || !Alive()) return; const float L = Flat(W.Get()); if (W->State == EEm::Sleep) { if (L < 4) W->Alert(false); } else if (L < 5 || G()->See(W->Chest(.88f), Chest(.8f))) W->Alert(false); else W->Hear(GetActorLocation(), .7f); } }); }
}
void AEmFoe::Loco(FName N, float Sp) { const FName* L = D.Loco.Find(N); const FName C = L ? *L : D.Loco["walk"]; const float* No = D.Nom.Find(C); const float S = Sp < 0 ? 1 : Sp / (No ? *No : 1.6f); if (Cur != C) Play(C, .25f, S, FMath::FRand() * .3f); else Pace(S); }
void AEmFoe::Go(const FVector& To, bool bRun, float Dt) { const float Sp = bRun ? D.Run : D.Walk; Face(To, D.bBoss ? 4.5f : 6, Dt); Vel += (EmDir(Yaw) * Sp - Vel) * EmDamp(7, Dt); Loco(bRun ? "run" : "walk", Sp); Locomote(Dt, Vel, false); Steps(Dt, Sp, D.bStepHeavy ? Height * .8f : bRun ? 1.7f : 1, D.bStepHeavy ? 1 : bRun ? .5f : .3f); }
void AEmFoe::ChaseTo(float Dt, bool bRun)
{
	const FVector T0 = P()->Feet(); FVector H; const bool bDirect = FMath::Abs(T0.Z - Feet().Z) < 160 && !UNavigationSystemV1::NavigationRaycast(GetWorld(), Feet(), T0, H); if (bDirect) { Way.Reset(); Go(T0, bRun, Dt); return; } if ((PathT -= Dt) <= 0) { PathT = FMath::FRandRange(.6f, 1.f); if (!Path(T0)) { Go(T0, bRun, Dt); return; } } if (Way.Num()) { if (FVector::Dist2D(Way[0], GetActorLocation()) < 50) Way.RemoveAt(0); if (Way.Num()) { Go(Way[0], bRun, Dt); return; } } Go(T0, bRun, Dt);
}
void AEmFoe::TickState(float Dt)
{
	auto* Pl = P(); switch (State)
	{
	case EEm::Wait: Loco("idle"); Vel = FVector::ZeroVector; Locomote(Dt); break; case EEm::Intro: Vel = FVector::ZeroVector; if (bDone) Loco("idle"); Locomote(Dt, FVector::ZeroVector, false); break;
	case EEm::Idle: if (Spawn.bStill && Aware < .1f) Turn(Spawn.Yaw, 1.4f, Dt); Loco("idle"); Vel = FVector::ZeroVector; Locomote(Dt); if (Sense(Dt)) { Alert(); return; } if (Aware > .42f) { Suspect(); return; } if (!Spawn.bStill && St > WanderT) { WanderT = FMath::FRandRange(4.f, 10.f); St = 0; const float A = FMath::FRand() * 6.28f; const FVector To = Home + EmDir(A) * FMath::FRandRange(150.f, 400.f); FVector H; if (!UNavigationSystemV1::NavigationRaycast(GetWorld(), Feet(), To, H)) { Dest = To; Set(EEm::Patrol); } } break;
	case EEm::Patrol: if (Sense(Dt)) { Alert(); return; } if (Aware > .42f) { Suspect(); return; } Go(Dest, false, Dt); if (FVector::Dist2D(Dest, GetActorLocation()) < 50 || St > 6) Set(EEm::Idle); break;
	case EEm::Sleep: if (Sense(Dt)) Alert(); break;
	case EEm::Suspect: if (Sense(Dt)) { Alert(); return; } if (Sq == 0) { Loco("idle"); Face(Stim, 3.4f, Dt); Locomote(Dt); if (St > 1.5f) { St = 0; Sq = !Spawn.bStill && FVector::Dist2D(Stim, Home) < 1300 && Path(Stim) ? 1 : 2; ScanYaw = Yaw; } } else if (Sq == 1) { if (!Way.Num() || St > 9 || FVector::Dist2D(Stim, GetActorLocation()) < 110) { Sq = 2; St = 0; ScanYaw = Yaw; return; } if (FVector::Dist2D(Way[0], GetActorLocation()) < 50) Way.RemoveAt(0); if (Way.Num()) Go(Way[0], false, Dt); } else { Loco("idle"); Turn(ScanYaw + FMath::Sin(St * 1.7f) * 1.05f, 1.9f, Dt); Locomote(Dt); if (St > 3.7f) { Aware = FMath::Min(Aware, .15f); Set(EEm::Return); PathT = 0; } } break;
	case EEm::Return: if (Sense(Dt)) { Set(EEm::Idle); Alert(); return; } if (Aware > .55f) { Suspect(); return; } Hp = FMath::Min(MaxHp, Hp + Dt * MaxHp * .1f); if (FVector::Dist2D(Home, GetActorLocation()) < 100) { Aware = 0; Set(EEm::Idle); return; } if (!Way.Num() || (PathT -= Dt) < 0) { PathT = 3; if (!Path(Home)) Way = { Home }; } if (Way.Num()) { if (FVector::Dist2D(Way[0], GetActorLocation()) < 50) Way.RemoveAt(0); else Go(Way[0], false, Dt); } break;
	case EEm::Wake: if (bDone) { Aware = 1; Set(EEm::Chase); } break;
	case EEm::Chase:
	{
		const float Ds = Dist() - (D.bBoss ? Radius * .6f : 0); if (!Pl->Alive()) { if (D.bBoss) { Loco("idle"); Vel = FVector::ZeroVector; Locomote(Dt); return; } Set(EEm::Return); return; } if (!D.bBoss && FVector::Dist2D(Home, GetActorLocation()) > 3400) { Set(EEm::Return); Aware = 0; return; } if ((LosT -= Dt) <= 0) { LosT = .3f; bLos = Ds < 4 || (Ds < D.Sight * 1.5f && G()->See(Chest(.88f), Pl->Chest(Pl->bCrouch ? .45f : .8f))); } if (bLos) { Seen = 0; Stim = Pl->GetActorLocation(); } else if ((Seen += Dt) > 4.5f && Ds > 7 && !D.bBoss) { Aware = .8f; CalmT = .1f; Suspect(); return; }
		if (Soft.bWall && !bLured) { if (Ds < 4) NearT += Dt; bLured = Knocks > 1 || NearT > 5; } const FEmMove* M = Cooldown <= 0 && !(Soft.bWall && !bLured) ? Pick(Ds) : nullptr; if (M) { BeginMove(M); return; } float Mx = 0; for (auto& Q : D.Moves) if (Q.W > 0 && Q.R.X < 1 && Q.Ph <= Phase) Mx = FMath::Max(Mx, float(Q.R.Y)); if (Mx <= 0) Mx = 2;
		if (Ds < Mx * .85f && D.bStrafe && Cooldown > .25f) { Strafe = FMath::RandBool() ? 1 : -1; Set(EEm::Circle); return; } if (Ds > Mx * .62f) ChaseTo(Dt, Ds > Mx + (D.bBoss ? 2 : 1) || (D.bBoss && Cooldown <= 0)); else { Face(Pl->GetActorLocation(), 5, Dt); Loco("idle"); Vel *= FMath::Exp(-8 * Dt); Locomote(Dt); } break;
	}
	case EEm::Circle: { const float Ds = Dist(); Face(Pl->GetActorLocation(), 6, Dt); if (Cooldown <= 0 || St > 2.4f || Ds > 5.5f + Radius * 3) { Set(EEm::Chase); return; } const bool bBack = Ds < 1.8f + Radius; const float A = Yaw + (bBack ? PI : Strafe * PI / 2); Loco(bBack ? "back" : Strafe > 0 ? "left" : "right", D.Walk); FVector H; const bool bOk = !UNavigationSystemV1::NavigationRaycast(GetWorld(), Feet(), Feet() + EmDir(A) * 80, H); if (!bOk) Strafe *= -1; Locomote(Dt, bOk ? EmDir(A) * D.Walk : FVector::ZeroVector, false); Steps(Dt, D.Walk, 1, .25f); if (D.Guard > 0 && !WeapL.IsEmpty() && !bGuarding && FMath::FRand() < Dt * .8f) { bGuarding = true; GuardFor = FMath::FRandRange(.8f, 2.f); UpperPlay("guard", .2f); } break; }
	case EEm::Attack: TickAttack(Dt); break;
	case EEm::Stun: GlowK = FMath::Max(0.f, .9f * (1 - St / StunT)); if (bDone && St < StunT) Pace(0); if (St > StunT) { GlowK = Phase > 1 ? .35f : 0; Cooldown = .3f; Set(EEm::Chase); } break;
	case EEm::Stagger: if (bDone || (bChecked && St > .3f)) { Cooldown = FMath::Min(Cooldown, .4f); Set(EEm::Chase); } break;
	case EEm::Knock: if (bDone && St > 1.05f) { if (Has("rise")) { Set(EEm::Rise); Play("rise", .12f, 1.2f); } else Set(EEm::Chase); } break; case EEm::Rise: if (bDone) Set(EEm::Chase); break;
	case EEm::Dead: if (const float T0 = D.bBoss ? 4 : 2.6f; St > T0) { Dissolve = FMath::Min(1.f, (St - T0) / (D.bBoss ? 4.5f : 1.8f)); if (FMath::FRand() < Dt * (D.bBoss ? 90 : 28)) G()->Embers(Feet() + FVector(FMath::FRandRange(-1.f, 1.f), FMath::FRandRange(-1.f, 1.f), .5f) * Radius * 200, 1, .2f, 1.3f); if (Dissolve >= 1) { bGone = true; SetActorHiddenInGame(true); SetActorEnableCollision(false); GetCharacterMovement()->DisableMovement(); } } break;
	default: break;
	}
}

const FEmMove* AEmFoe::Pick(float Ds)
{
	TArray<const FEmMove*> C; for (auto& M : D.Moves) if (M.W > 0 && M.Ph <= Phase && Ds >= M.R.X && Ds <= M.R.Y && !(MvCd.FindRef(M.Index) > 0)) C.Add(&M); if (!C.Num() || FMath::Abs(AngleTo(P()->GetActorLocation())) > 1.1f) return nullptr; if (!D.bBoss) { if (G()->Attackers(this) >= FEmData::Get().Diff.Att || G()->AtkGap > 0) return nullptr; if (!G()->OnScreen(this) && FMath::FRand() > .012f) return nullptr; }
	auto Wt = [&](const FEmMove* M) { return M->W * (M == LastMv ? .35f : 1); }; float S = 0; for (auto* M : C) S += Wt(M); S *= FMath::FRand(); for (auto* M : C) if ((S -= Wt(M)) <= 0) return M; return C[0];
}
void AEmFoe::BeginMove(const FEmMove* M, bool bChained) { Set(EEm::Attack); Mv = LastMv = M; bGuarding = false; UpperOff(.1f); HitSet.Reset(); bSeg = false; Win = -1; EvI = 0; bRec = bArcHit = false; ChainN = bChained ? ChainN + 1 : 0; Tele(*M, bChained); if (M->Cd > 0) MvCd.Add(M->Index, M->Cd); D0 = Dist(); if (M->M >= 1.2f || FMath::FRand() < .4f) G()->Sound(D.Voice, this, .6f); Vel = FVector::ZeroVector; }
// every blow is announced the same way: draw the weapon back, hold it, flash CUE seconds before the hit, strike at full speed
void AEmFoe::Tele(const FEmMove& M, bool bChained)
{
	Te = FTele(); CueI = -1; Lead = 0; const float Sp = M.Sp; if (!M.Win.Num()) { Play(M.Clip, .16f, Sp); return; } const float W0 = M.Win[0].X, Kk = FEmData::Get().Diff.Tel * Soft.Tel, Want = FMath::Max(D.bBoss ? FMath::Max(M.Wu + W0 / Sp, bChained ? .52f : .72f) * FMath::Clamp(Kk, .85f, 1.15f) : FMath::Min(1.5f, (bChained ? .62f : M.M >= 1.2f ? 1.05f : .92f) * Kk), M.bRun ? W0 / Sp + .1f : 0.f), H = FMath::Min(HoldOf(M), W0), S = (W0 - H) / Sp;
	if (Want < W0 / Sp + .06f) { Play(M.Clip, bChained ? .1f : .16f, Sp); return; } Te.bOn = true; Te.Tt = Te.T0 = Want; Te.S = S; Te.Tr = FMath::Min(Want - S, FMath::Max(H / Sp, bChained ? .2f : .36f)); Te.Sp = Sp; Te.At = H; Play(M.Clip, bChained ? .12f : .24f, H / Te.Tr);
}
bool AEmFoe::Edge(float L) const { const FVector A = Feet() + EmDir(Yaw) * L * 100; const float F = G()->Floor(A + FVector(0, 0, 60)); return (Feet().Z - F) / 100 > L * 1.3f; }
// a charge: with the weapon drawn back he runs in until the blow will arrive, and stays after whoever steps back
void AEmFoe::Rush(float Dt)
{
	const auto& M = *Mv; auto* Pl = P(); FVector To = (Pl->GetActorLocation() - GetActorLocation()) / 100; To.Z = 0; const float L = FMath::Max(.01f, float(To.Size())), Ds = Dist(), S = Te.S + LagOf(M); if (Te.bPp && Dt > 0) { FVector V = (Pl->GetActorLocation() - Te.Pp) / 100 / Dt; V.Z = 0; Te.W += (V.GetClampedToMaxSize(4.4f) - Te.W) * EmDamp(12, Dt); } Te.Pp = Pl->GetActorLocation(); Te.bPp = true; Te.U = FMath::Max(0.f, float(Te.W | To) / L);
	const float Left = Ds + Te.U * (S + .14f) - M.RunR; float Need = Left > 0 ? Left / FMath::Max(1.2f, M.RunV - Te.U) + (1 - Te.V / M.RunV) * .1f : 0; if (Need > 0 && Edge(1)) Need = 0; if (CueI < 0) Te.Tt = FMath::Clamp(Te.T + Need + Te.S, Te.T0, Te.T0 + M.RunMost);
	if (!Te.bRun && Te.T >= Te.Tr && Need > .08f && Te.T + Need + Te.S >= Te.Tt - Dt) { Te.bRun = true; Te.V = 0; UpperPlay(M.Clip, .12f, 0); if (Upper.Num()) Upper.Last().T = Te.At; Play(M.RunClip, .16f, .6f); G()->Sound(TEXT("armor"), this, .45f, 1.1f); }
	if (Te.bRun) { const float Want = Need > 0 ? FMath::Min(M.RunV, Left / FMath::Max(.05f, Te.Tt - Te.S - Te.T)) : 0; Te.V += (Want - Te.V) * EmDamp(11, Dt); const float* No = D.Nom.Find(M.RunClip); Pace(FMath::Max(.35f, Te.V / (No ? *No : 5.9f))); Steps(Dt, Te.V, 1.8f, .6f); }
}
void AEmFoe::Cue() { FVector A, B; Tip(A, B); G()->Glint(D.Weapon.Num() && D.Weapon[0] == TEXT("claw") ? A : B); G()->OnCue(this); }
void AEmFoe::TickAttack(float Dt)
{
	const auto& M = *Mv; auto* Pl = P(); const float Lag = LagOf(M);
	if (Te.bOn) { Te.T += Dt; if (M.bRun) Rush(Dt); if (Te.T >= Te.Tr) { if (Te.T < Te.Tt - Te.S) { if (!Te.bRun) Pace(.04f); } else { if (Te.bRun) { Play(M.Clip, .08f, Te.Sp, Te.At); UpperOff(.08f); } else Pace(Te.Sp); Te.bOn = Te.bRun = false; D0 = Dist(); Lead = M.bRun ? Te.U * (Te.S + Lag + .08f) : 0; } } }
	const float Tm = Te.bRun ? 0 : T; int32 W = -1; float L = -1; if (Te.bOn) { W = 0; L = Te.Tt - Te.T + Lag; } else if (!bRec) { W = M.Win.IndexOfByPredicate([&](const FVector2D& Q) { return Q.X + Lag * M.Sp > Tm; }); if (W >= 0) L = (M.Win[W].X - Tm) / M.Sp + Lag; if (W > 0 && M.Win[W].X - M.Win[W - 1].X < .4f * M.Sp) L = -1; } HitIn = L; if (L >= 0 && L <= CUE && CueI < W) { CueI = W; Cue(); }
	if (Pl->Alive() && (Te.bOn ? Te.Tt - Te.T > (M.bRun && Pl->State != EEm::Roll ? .17f : .24f) : Tm < M.Tr)) Face(Pl->GetActorLocation() + (M.Near > 0 && Te.bOn && Pl->State != EEm::Roll ? Te.W * 24 : FVector::ZeroVector), D.bBoss ? 4.2f : Te.bOn ? 3.8f : 2.4f, Dt); while (!Te.bOn && EvI < M.Ev.Num() && Tm >= M.Ev[EvI].T) Event(M.Ev[EvI++]);
	if (!Te.bOn && M.ChainT >= 0 && Tm > M.ChainT && !bRec) { if (Dist() < 4.2f + Radius * 3 && Pl->Alive() && ChainN < 3 && FMath::FRand() < .75f + (D.bBoss ? Phase * .08f : 0) && D.Moves.IsValidIndex(M.ChainI)) { BeginMove(&D.Moves[M.ChainI], true); return; } ChainN = 9; }
	if (bDone && !Te.bOn) { if (!M.Rec.IsNone() && !bRec) { bRec = true; Play(M.Rec, .08f); return; } Cooldown = FMath::Max(M.Rest, float(FMath::FRandRange(D.Cd.X, D.Cd.Y)) * (D.bBoss ? (Phase > 1 ? .72f : 1) : FEmData::Get().Diff.Cd)); G()->AtkGap = FEmData::Get().Diff.Gap; Set(EEm::Chase); }
}
void AEmFoe::AfterAttack(float Dt)
{
	const auto& M = *Mv; auto* Pl = P(); if (bRec) { Locomote(Dt); return; } if (Te.bRun) { const float F = Dist() < .9f + Radius || Edge(.7f) ? 0 : Te.V; Locomote(Dt, EmDir(Yaw) * F, false); return; }
	float F = Lunge(M.Ln, T, Spd); if (M.Ln.bOn && M.Ln.M > 2) F *= FMath::Min(M.Far, FMath::Max(0.f, D0 + Lead - 1.2f - Radius) / M.Ln.M); if (Dist() < .75f + Radius) { F = 0; Rm *= .15f; } if (M.bRun && Edge(.7f)) { F = 0; Rm = FVector::ZeroVector; } Locomote(Dt, EmDir(Yaw) * F); if (Te.bOn) return;
	const int32 W = M.Win.IndexOfByPredicate([&](const FVector2D& Q) { return T >= Q.X && T <= Q.Y; }); if (W >= 0)
	{
		if (W != Win) { Win = W; HitSet.Reset(); bSeg = false; G()->Sound(D.bBoss || M.M > 1.2f ? TEXT("whoosh_heavy") : TEXT("whoosh_light"), this, .8f, D.bBoss ? .75f : 1); if (!bTrail && D.Weapon.Num() && D.Weapon[0] != TEXT("claw")) { Trail(true); bTrail = true; } }
		FEmBlow B; B.Dmg = D.Dmg * M.M * FMath::FRandRange(.95f, 1.05f) * FEmData::Get().Diff.Dmg; B.Src = this; B.bKnock = M.bKnock || (D.bBoss && M.M > 1.3f); auto Hit = [&](const FVector& Pt, const FVector& Di) { B.Dir = Di; G()->Stat.Swings++; return Pl->Hurt(B, Pt); };
		if (M.bArc) { if (!bArcHit && Dist() < M.Arc.X && FMath::Abs(AngleTo(Pl->GetActorLocation())) < M.Arc.Y) { if (Hit(Pl->Chest(), (Pl->GetActorLocation() - GetActorLocation()).GetSafeNormal2D()) != EEmHit::Dodge) bArcHit = true; } }
		else { AEmFighter* L[] = { Pl }; Sweep(L, D.Weapon.Num() && D.Weapon[0] == TEXT("claw") ? .3f : D.Edge, [&](AEmFighter* E, const FVector& Pt, const FVector& Di) { if (Hit(Pt, Di) == EEmHit::Dodge) HitSet.Remove(E); }); }
	}
	else if (bTrail && M.Win.Num() && T > M.Win.Last().Y + .03f) { Trail(false); bTrail = false; }
}
void AEmFoe::Event(const FEmEvent& E)
{
	FVector At = Feet() + EmDir(Yaw) * (D.bBoss ? FMath::Min(3.4f + Radius, E.R) * 80 : D.Radius > .6f ? 240 : 170); At.Z = G()->Floor(At + FVector(0, 0, 80));
	if (E.What == TEXT("wave")) { G()->Wave(At, Yaw, E.R, D.Dmg * .8f, this); return; } if (E.What == TEXT("rune")) { G()->Circle(Feet(), E.R, 1.9f, 0); G()->Sound(TEXT("magic_cast"), this, 1, .7f); return; }
	if (E.What == TEXT("nova")) { G()->Circle(Feet(), E.R * 1.25f, .7f, 1); for (int32 I = 0; I < 22; I++) G()->Flame(Feet() + EmDir(I / 22.f * 6.283f) * FMath::FRandRange(.35f, 1.f) * E.R * 100, .9f); G()->Gleam(Chest(), 70, 2000, .6f); P()->ShakeCam(.9f); G()->Sound(TEXT("fireball_hit"), this, 1.1f, .75f); G()->Sound(TEXT("boss_slam"), this, 1); AreaHit(Feet(), E.R, D.Dmg * 1.1f, true); return; }
	if (E.What == TEXT("slam")) { if (D.bBoss) { G()->Circle(At, E.R * .8f, .5f, 2); if (Phase > 1) { G()->Embers(At, 40, .8f, 3); G()->Gleam(At + FVector(0, 0, 60), 60, 1200, .4f); } } G()->Dust(At, 22, E.R * .32f); P()->ShakeCam(FMath::Max(0.f, .85f - Dist() * .03f)); G()->Sound(TEXT("boss_slam"), this, 1); AreaHit(At, E.R * .75f, D.Dmg * .55f, false); }
}
void AEmFoe::AreaHit(const FVector& At, float R, float Dmg, bool bKnock) { auto* Pl = P(); if (Pl->Alive() && FVector::Dist2D(Pl->GetActorLocation(), At) < (R + .2f) * 100 && FMath::Abs(Pl->Feet().Z - At.Z) < 220 && !HitSet.Contains(Pl)) { FEmBlow B; B.Dmg = Dmg * FEmData::Get().Diff.Dmg; B.Src = this; B.bKnock = bKnock; B.Dir = (Pl->GetActorLocation() - At).GetSafeNormal2D(); if (Pl->Hurt(B, Pl->Chest()) != EEmHit::Dodge) { HitSet.Add(Pl); bArcHit = true; } } }

void AEmFoe::Stun() { bGuarding = false; UpperOff(.05f); Set(EEm::Stun); Poise = D.Poise; Play(Has("guardbreak") ? "guardbreak" : "hit", .06f, .5f); StunT = D.bBoss ? 3.2f : 2.4f * Soft.Stun; if (D.bBoss) Pace(.42f); G()->Sound(TEXT("hit_armor"), this, .9f, .7f); Glow(FLinearColor(1, .75f, .4f), .9f); G()->Stat.Stuns++; }
// a parried boss is not beaten yet: the blow is stopped and a good part of his balance is gone
void AEmFoe::Parried() { if (!D.bBoss) { Stun(); return; } Poise -= D.Poise * .3f; LastHit = 0; if (Poise <= 0) { Stun(); return; } Set(EEm::Stagger); bChecked = true; Pace(.35f); Cooldown = .3f; }
void AEmFoe::Intro(float Du, bool bSeen) { Set(EEm::Intro); Aware = 1; if (bSeen) Play("powerup", .3f, .35f); else Later.Add({ Du * .46f, [this] { Play("powerup", .3f, .32f); } }); Later.Add({ Du * .66f, [this] { G()->Sound(TEXT("boss_roar"), this, 1.2f, 1.15f); P()->ShakeCam(.7f); G()->Dust(Feet(), 12, Radius * 1.4f); } }); }
void AEmFoe::Rage()
{
	if (!Alive()) return; UpperOff(.05f); Set(EEm::Stagger); Poise = D.Poise; Play("powerup", .15f, .4f); Glow(FLinearColor(1, .36f, .08f), .8f); auto* Gm = G(); Gm->Sound(TEXT("boss_roar"), this, 1.2f); Gm->Sound(TEXT("fireball_hit"), this, 1, .6f); P()->ShakeCam(1); Gm->Embers(Chest(), 120, .6f, 5); Gm->Circle(Feet(), 7, .8f, 1); Gm->Gleam(Chest(), 70, 2200, 1); for (int32 I = 0; I < 10; I++) Gm->Flame(Feet() + EmDir(I * .628f) * 160, .8f);
	if (Dist() < 5) P()->Push = (P()->GetActorLocation() - GetActorLocation()).GetSafeNormal2D() * 11; Cooldown = .2f; UE_LOG(LogTemp, Display, TEXT("EMBER %s is enraged, phase %d"), *D.Name, Phase);
}
void AEmFoe::Hold() { bGuarding = false; UpperOff(.05f); const bool bLying = State == EEm::Sleep; Set(EEm::Held); Vel = Push = FVector::ZeroVector; Aware = 0; if (!bLying) Pace(.08f); }
void AEmFoe::Release(const FVector& Dir) { Aware = Mark = 1; Poise = D.Poise; Set(EEm::Stagger); Play(Has("hit2") ? "hit2" : "hit", .1f, .5f); Push = Dir * 5.5f; Cooldown = .7f; }
EEmHit AEmFoe::Hurt(const FEmBlow& B, const FVector& Pt)
{
	if (!Alive() || State == EEm::Wait || State == EEm::Intro) return EEmHit::None; LastHit = 0; auto* Gm = G();
	if (bGuarding && B.Src && !B.bCrit && FMath::Abs(AngleTo(B.Src->GetActorLocation())) < 1.1f) { Poise -= B.Poise * (Soft.bWall && !B.bHeavy ? .2f : .8f); if (Soft.bWall && !B.bHeavy && ++Knocks < 4) Cooldown = FMath::Max(Cooldown, 2.4f); Gm->Sparks(Pt, B.Dir, 14); Gm->Sound(TEXT("block"), this, 1); Push = B.Dir.GetSafeNormal2D() * 2.2f; UpperPlay("guardhit", .03f, 1.3f, 0); if (Soft.bWall) Later.Add({ .4f, [this] { if (bGuarding) UpperPlay("guard", .15f); } }); if (Poise <= 0) Stun(); else { Hp = FMath::Max(1.f, Hp - B.Dmg * .15f); if (!Soft.bWall && FMath::RandBool()) { bGuarding = false; UpperOff(.1f); Cooldown = 0; } } return EEmHit::Block; }
	float Dmg = B.Dmg * (State == EEm::Stun && !B.bCrit ? 1.25f : 1) * (State == EEm::Sleep ? 1.5f : 1); if (B.bStab && !D.bElite) Dmg = MaxHp + 1; else if (!B.bCrit && Unaware()) Dmg *= 1.9f; Hp -= Dmg; Flash = .8f; Gm->Damage(this, Dmg, B.bCrit); if (D.bBone) Gm->Bone(Pt, B.Dir, 14); else { if (D.bMetal) Gm->Sparks(Pt, B.Dir, 10); Gm->Blood(Pt, B.Dir, B.bCrit ? 40 : 18); } Gm->Sound(D.HitSnd, this, .9f, B.bHeavy ? .85f : 1); if (B.bCrit) Gm->Sound(TEXT("hit_flesh"), this, 1, .7f);
	if (Hp <= 0) { Die(B); return EEmHit::Hit; } if (D.Phases.IsValidIndex(Phase - 1) && Hp < MaxHp * D.Phases[Phase - 1]) { Phase++; Later.Add({ .05f, [this] { Rage(); } }); return EEmHit::Hit; } if (B.bStab) return EEmHit::Hit; if (Unaware()) { Aware = 1; const bool bSl = State == EEm::Sleep; Alert(); if (bSl) return EEmHit::Hit; } Poise -= B.Poise;
	if (B.bCrit) { if (Has("knock") && !D.bBoss) { Set(EEm::Knock); Play("knock", .05f); } else { Set(EEm::Stagger); Play(Has("hit2") ? "hit2" : "hit", .05f, .7f); } return EEmHit::Hit; }
	if (State != EEm::Stun && Poise <= 0) { bGuarding = false; UpperOff(.05f); Poise = D.Poise; if (D.bElite) Stun(); else if (B.bHeavy && Has("knock")) { if (B.Src) Face(B.Src->GetActorLocation(), 99, 1); Set(EEm::Knock); Play("knock", .05f); } else { Set(EEm::Stagger); Play(Has("hit2") && FMath::RandBool() ? "hit2" : "hit", .05f, .8f); Push = B.Dir.GetSafeNormal2D() * 3.4f; } }
	else if (State != EEm::Attack && State != EEm::Stun && !D.bElite && Has("hit")) { Set(EEm::Stagger); Play("hit", .06f, 1.2f); Push = B.Dir.GetSafeNormal2D() * 1.8f; } return EEmHit::Hit;
}
void AEmFoe::Die(const FEmBlow& B) { Hp = 0; bGuarding = false; UpperOff(.05f); Set(EEm::Dead); GlowK = 0; Play(!D.bBoss && Has("death2") && FMath::RandBool() ? "death2" : "death", .1f, D.bBoss ? .72f : 1.1f); if (!D.bBoss) Push = B.Dir.GetSafeNormal2D() * 2.4f; G()->Sound(D.DeathSnd, this, D.bBoss ? 1.2f : B.bStab ? .4f : .85f, D.bBoss ? .75f : 1); G()->Killed(this); }
