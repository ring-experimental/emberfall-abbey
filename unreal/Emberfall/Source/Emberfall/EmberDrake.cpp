#include "EmberDrake.h"
#include "EmberCradle.h"
#include "EmberFx.h"
#include "EmberGameMode.h"
#include "EmberPilgrim.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

static constexpr float CUE = .42f; static float Rr(float A, float B) { return FMath::FRandRange(A, B); } static float Cl(float X, float A = 0, float B = 1) { return FMath::Clamp(X, A, B); }
static const FLinearColor Hot(1, .38f, .08f);
// time, then what differs from rest. ny neck to the side, np down, nc drawn back, jaw, ty tail to the side, tp down, by body to the side, bx rears up (-) or bows (+), z forward, y higher (m), aL aR paw lifted, nu how straight the neck stretches to whom it means (or to the ground), tu how straight the tail is held, hs share of the lunge
struct FRow { const TCHAR* N; const TCHAR* Base; bool bSide; const TCHAR* K; };
static const FRow Rows[] = {
	{ TEXT("bite"), TEXT("idle_stand"), false, TEXT("0;.5 nc .5 jaw .2 z -.5 np -.1;.95 nc .62 jaw .42 z -.75 np -.12;1.12 jaw .72 hs 1 nu 1 bx .08;1.2 jaw 0 hs 1.04 nu 1 bx .09;1.55 hs .8 nu .9 bx .07;2.1 nu .8 bx .06") },
	{ TEXT("claw"), TEXT("idle_stand"), true, TEXT("0;.5 aR 1 bx -.12 by -.16 nc .3;1 aR 1.25 bx -.16 by -.2 nc .36;1.16 aR -.25 bx .1 by .16 z .5 hs 1 np .3;1.55 aR -.1 bx .06 by .1 z .4 hs 1 nu .5;2.1 nu .8 bx .06") },
	{ TEXT("tail"), TEXT("idle_stand"), true, TEXT("0;.6 ty -1.1 by -.42 ny .5 tu .85;1.05 ty -1.3 by -.6 ny .7 tu 1;1.6 ty 1.3 by .75 ny -.5 tu 1;1.9 ty 1.1 by .6 tu .9 nu .4;2.7 nu .8 bx .05") },
	{ TEXT("breath"), TEXT("idle_stand"), false, TEXT("0;.7 nc .5 np -.3 bx -.1;1.3 nc .66 np -.4 bx -.16 jaw .15;1.5 nu .5 jaw .7 bx .07;3.3 nu .5 jaw .74 bx .07;3.6 nu .9 jaw .3 bx .08;4.2 nu .85 bx .06") },
	{ TEXT("gust"), TEXT("idle_stand"), false, TEXT("0;.55 bx -.34 nc .3 np -.2;1.05 bx -.46 nc .42 np -.24 jaw .3;1.25 bx .06 np .2 jaw .6;1.75 bx -.3 nc .2;1.95 bx .08 np .2 jaw .6;2.7 nu .8 bx .05") },
	{ TEXT("roar"), TEXT("idle_stand"), false, TEXT("0;.7 nc .4 np .1 bx .06;1.1 nc -.2 np -.7 jaw .85 bx -.2;2.6 nc -.2 np -.72 jaw .9 bx -.22;3.3 nu .7 bx .05") },
	{ TEXT("air"), TEXT("fly"), false, TEXT("0;.4 bx .12 np .3;1.5 y 6.4 bx -.35 np .5;6 y 6.4 bx -.35 np .5") },
	{ TEXT("land"), TEXT("fly"), false, TEXT("0 y 6.4 bx -.3 np .4;.6 y 1.6 bx -.3;.75 y 0 bx .12 np .3;1.7") },
	{ TEXT("hop"), TEXT("fly"), false, TEXT("0;.18 y .5 bx -.2;.5 y .7 bx -.2;.8 y 0 bx .1;1.05") },
	{ TEXT("spit"), TEXT("idle_stand"), false, TEXT("0;.6 nc .5 np -.3;.85 nc .6 np -.36 jaw .2;1 nc -.1 np .2 jaw .7;2 nc -.1 np .2 jaw .7;2.5") },
	{ TEXT("hit"), TEXT("idle_stand"), false, TEXT("0 ny .5 np -.2;.12 ny .7 np -.25 jaw .3;.55") },
	{ TEXT("hit2"), TEXT("idle_stand"), false, TEXT("0 np -.3 nc .3;.14 np -.6 nc .3 jaw .5 z -.5 bx -.12;.8 np -.3 jaw .2 z -.3;1.4") },
	{ TEXT("guardbreak"), TEXT("idle_stand"), false, TEXT("0 np -.4;.25 np -.7 jaw .6 bx -.14;.8 nu 1 jaw .35 bx .17 y -.35;1.1 nu .96 jaw .28 bx .15 y -.3;9 nu 1 jaw .3 bx .16 y -.32") },
	{ TEXT("knock"), TEXT("idle_stand"), false, TEXT("0 bx -.2;.3 rz 1.2 np .3 jaw .4;1.1 rz 1.3 np .4") },
	{ TEXT("rise"), TEXT("idle_stand"), false, TEXT("0 rz 1.2;.7") },
	{ TEXT("death"), TEXT("idle_stand"), false, TEXT("0 np -.4 jaw .5;.4 rz .9 np .3 jaw .6;.8 rz 1.45 np .7 jaw .3 tp .1;9 rz 1.45 np .7 jaw .25 tp .1") },
	{ TEXT("wake"), TEXT("idle_sit"), false, TEXT("0 nu 1 y -1.55;.5 nu .95 y -1.5;1.6 nu .2 nc .2 y 0;2.2 nc .3") },
	{ TEXT("rest"), TEXT("idle_sit"), false, TEXT("0;2.6 nu 1 y -1.55;9 nu 1 y -1.55") },
	{ TEXT("hatch"), TEXT("idle_stand"), false, TEXT("0 np .7 jaw .4 y -.2;.4 np -.5 jaw .8;1 np -.3 jaw .7;1.4") },
};
static const TMap<FName, FEmDrakeKeys>& Keys()
{
	static TMap<FName, FEmDrakeKeys> M; if (M.Num()) return M; static const TCHAR* Tn[] = { TEXT("ny"), TEXT("np"), TEXT("nc"), TEXT("jaw"), TEXT("ty"), TEXT("tp"), TEXT("by"), TEXT("bx"), TEXT("z"), TEXT("y"), TEXT("aL"), TEXT("aR"), TEXT("rz"), TEXT("nu"), TEXT("tu"), TEXT("hs") };
	for (auto& R : Rows) { FEmDrakeKeys K; K.Base = R.Base; K.bSide = R.bSide; TArray<FString> F; FString(R.K).ParseIntoArray(F, TEXT(";")); for (auto& Q : F) { TArray<FString> W; Q.ParseIntoArrayWS(W); FEmDrakeRow O; O.T = FCString::Atof(*W[0]); for (int32 I = 1; I + 1 < W.Num(); I += 2) for (int32 J = 0; J < TNum; J++) if (W[I].Equals(Tn[J], ESearchCase::CaseSensitive)) O.V[J] = FCString::Atof(*W[I + 1]); K.K.Add(O); } M.Add(R.N, K); }
	const auto De = M["death"], Hi = M["hit2"], Ro = M["roar"]; M.Add("death2", De); M.Add("take_damage", Hi); M.Add("staff", Ro); M.Add("powerup", Ro); return M;
}
enum EGeo { GHips, GMid, GChest, GNb, GN2, GHl, GHr, GTl, GTr, GFl, GFr };
AEmCradle* AEmDrake::C() const { return G() ? Cast<AEmCradle>(G()->Deep.Get()) : nullptr; }

void AEmDrake::Begin(const FEmSpawn& S, const FVector& At)
{
	Super::Begin(S, At); const FReferenceSkeleton& R = GetMesh()->GetSkeletalMeshAsset()->GetRefSkeleton(); auto Bn = [&](const FString& E) { const FName N(*(TEXT("DEF_") + E)); if (R.FindBoneIndex(N) == INDEX_NONE) UE_LOG(LogTemp, Warning, TEXT("EMBER the dragon has no bone %s"), *E); return N; }; auto Row = [&](const TCHAR* E, int32 I) { return Bn(I ? FString::Printf(TEXT("%s_%03d"), E, I) : FString(E)); };
	for (int32 I = 0; I < 5; I++) Dr.Neck[I] = Row(TEXT("neck"), I); Dr.Jaw = Bn(TEXT("Bone")); for (int32 I = 0; I < 17; I++) Dr.Tail[I] = Row(TEXT("tail"), I); Dr.AL = Bn(TEXT("upper_arm_L")); Dr.AR = Bn(TEXT("upper_arm_R")); UpperRoot = Bn(TEXT("Wing_Back_Support_L")); Dr.Wing = Bn(TEXT("Wing_Back_Support_R")); Spine[0] = Bn(TEXT("Spine")); Spine[1] = Bn(TEXT("Spine_002")); Spine[2] = Bn(TEXT("Spine_005")); HandL = Bn(TEXT("forearm_L_002")); HandR = Bn(TEXT("forearm_R_002")); ThL = Bn(TEXT("thigh_L")); ThR = Bn(TEXT("thigh_R")); FtL = Bn(TEXT("foot_L")); FtR = Bn(TEXT("foot_R"));
	Dr.bOn = true; Dr.K = Big; Dr.Of = FVector(1.14f, 0, -.3f); LenR = .3f; if (D.bBoss) { bHuge = true; GetCapsuleComponent()->SetCapsuleSize(60, 90); GetMesh()->SetRelativeLocation(FVector(0, 0, -90)); SetActorLocation(At + FVector(0, 0, 90)); Home = GetActorLocation(); GetCharacterMovement()->SetMovementMode(MOVE_None); GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryOnly); Play("rest", 0, 1, 3); } GetMesh()->SetBoundsScale(2); Pose(0);
}
bool AEmDrake::Has(FName N) const { return AEmFighter::Has(N) || (Meta && Keys().Contains(N)); }
// a name without a clip is a row of poses over a quiet one
void AEmDrake::Play(FName N, float Fade, float Speed, float From, int32 Loop)
{
	const bool bReal = AEmFighter::Has(N); const auto* K = bReal ? nullptr : Keys().Find(N); if (!bReal && !K) return; const FName B = bReal ? N : K->Base; if (!Base.Num() || Base.Last().Clip != B) AEmFighter::Play(B, FMath::Max(.2f, Fade), bReal ? Speed : 1, bReal ? From : 0, 1); else if (bReal) Base.Last().Spd = Speed; Track = K; Under_ = B; Cur = N; bDone = false; Spd = Speed; if (K) { T = From; Dur = K->K.Last().T; }
}
void AEmDrake::Pace(float S) { Spd = S; if (!Track && Base.Num()) Base.Last().Spd = S; }
float AEmDrake::RowAt(float Tt, int32 I) const { if (!Track) return 0; const auto& K = Track->K; int32 N = 0; while (N < K.Num() - 1 && K[N + 1].T <= Tt) N++; const auto& A = K[N]; const auto& B = K[FMath::Min(N + 1, K.Num() - 1)]; const float F = B.T > A.T ? Cl((Tt - A.T) / (B.T - A.T)) : 1; return A.V[I] + (B.V[I] - A.V[I]) * F * F * (3 - 2 * F); }

// ---------------------------------------------------------------- the body
void AEmDrake::Pose(float Dt)
{
	float W[TNum]; for (int32 I = 0; I < TNum; I++) W[I] = RowAt(T, I); /* the mother stalks with her neck low, so that a blade reaches her head */ if (D.bBoss && !Track && bGeo && !bShade && P() && Alive() && (State == EEm::Chase || State == EEm::Circle)) { Prowl += ((Dist() < 13 ? 1 : 0) - Prowl) * EmDamp(4, Dt); W[TNu] = FMath::Max(W[TNu], (.8f + .06f * FMath::Sin(GetWorld()->GetTimeSeconds() * 1.3f)) * Prowl); W[TBx] += .06f * Prowl; } else if (!Track) Prowl = 0; if (Track && Track->bSide && Side < 0) { W[TNy] *= -1; W[TTy] *= -1; W[TBy] *= -1; Swap(W[TAL], W[TAR]); } const float R = Dt > 0 ? EmDamp(Track ? 26 : 9, Dt) : 1; for (int32 I = 0; I < TNum; I++) Dr.V[I] += (W[I] - Dr.V[I]) * R; for (int32 I = 0; I < 17; I++) Dr.Lag[I] = Track ? RowAt(T - I * .014f, TTy) * (Track->bSide ? Side : 1) : Dr.V[TTy];
	static const TMap<FName, FVector> Off = { { "idle_stand", FVector(1.14f, 0, -.3f) }, { "idle_sit", FVector(1.16f, 0, .74f) }, { "walk", FVector(1.16f, 0, -.35f) }, { "run", FVector(1.16f, 0, -.35f) }, { "fly", FVector(1.16f, -5.3f, 1) } }; const FVector* O = Off.Find(Under_); if (O) Dr.Of += (*O - Dr.Of) * (Dt > 0 ? EmDamp(8, Dt) : 1); Parts();
}
FVector AEmDrake::Bone(FName N) const { return GetMesh()->GetBoneTransform(N).GetLocation(); }
void AEmDrake::Parts()
{
	const FTransform H = GetMesh()->GetBoneTransform(Dr.Neck[4]); const FQuat Q = H.GetRotation(); Head = H.GetLocation() + Q.RotateVector(FVector(0, 0, .55f)) * 67.2f * Big; Mouth = H.GetLocation() + Q.RotateVector(FVector(0, .1f, 1.5f)) * 67.2f * Big; const FName Ns[] = { Spine[0], Spine[1], Spine[2], Dr.Neck[0], Dr.Neck[2], HandL, HandR, ThL, ThR, FtL, FtR }; for (int32 I = 0; I < 11; I++) G_[I] = Bone(Ns[I]); for (int32 I = 0; I < 17; I++) Tail_[I] = Bone(Dr.Tail[I]); bGeo = true; if (!P()) return;
	const FVector P0 = P()->Feet(); float Bd = 1e9f; FVector Best = Head; FName Bn; auto Try = [&](FName N, const FVector& W) { const float L = FVector::Dist2D(W, P0) / 100 + (N == "head" ? (W.Z > P0.Z + 300 ? 1 : -1.6f) : N == "tail" ? 1.5f : 0) - (N == Near_ ? .8f : 0); if (L < Bd) { Bd = L; Best = W; Bn = N; } }; Try("head", Head); if (D.bBoss) { Try("chest", G_[GChest]); Try("hips", G_[GHips]); Try("tail", Tail_[4]); } else Try("chest", G_[GMid]); Near_ = Bn; SpotV = bSpot ? FMath::Lerp(SpotV, Best, .22f) : Best; bSpot = true; Lh = Cl((SpotV.Z - Feet().Z) / 100, .3f, 2.6f);
}
FVector AEmDrake::Spot() const { return bSpot ? FVector(SpotV.X, SpotV.Y, GetActorLocation().Z) : GetActorLocation(); }
FVector AEmDrake::Chest(float K) const { return bSpot ? SpotV : AEmFoe::Chest(K); }
void AEmDrake::Shapes(TArray<FEmShape>& O) const
{
	if (!bGeo) { Super::Shapes(O); return; } const float K = Big * 100; O.Add({ Head, Mouth, .42f * K, "head" }); O.Add({ G_[GNb], Head, .4f * K, "neck" }); O.Add({ G_[GChest], G_[GHips], .95f * K, "body" }); O.Add({ G_[GHl], G_[GChest], .34f * K, "leg" }); O.Add({ G_[GHr], G_[GChest], .34f * K, "leg" }); O.Add({ G_[GFl], G_[GTl], .4f * K, "leg" }); O.Add({ G_[GFr], G_[GTr], .4f * K, "leg" }); O.Add({ Tail_[0], Tail_[5], .42f * K, "tail" }); O.Add({ Tail_[5], Tail_[10], .3f * K, "tail" });
}
// somebody falls on him with the blade first
bool AEmDrake::Under(const FVector& W, FVector& At) const { TArray<FEmShape> S; Shapes(S); for (auto& Q : S) { if (Q.N == "leg" || Q.N == "tail") continue; const FVector C0 = FMath::ClosestPointOnSegment(W, Q.A, Q.B); if (FVector::Dist2D(C0, W) < Q.R + 75 && W.Z < C0.Z + Q.R + 35 && W.Z > C0.Z - 140) { At = C0; const_cast<AEmDrake*>(this)->Part = Q.N; return true; } } return false; }
// nobody walks through her: round posts under chest, belly, hips and a lying head push softly
void AEmDrake::Rings(float Dt)
{
	auto* Pl = P(); if (!Pl->Alive() || IsHidden() || bShade || (Alive() && Dr.V[TY] > 1.4f)) return; TArray<FVector4> L; const float K = Big; auto Add = [&](const FVector& W, float R) { L.Add(FVector4(W.X, W.Y, W.Z, R * 100)); }; Add(G_[GChest], .7f * K); Add(G_[GMid], K); Add(G_[GHips], 1.05f * K); if (Head.Z < Feet().Z + 130) Add(Head, .42f * K); if (!Alive()) { Add(Bone(Dr.Neck[1]), .55f); Add(G_[GN2], .5f); Add(Tail_[1], .6f); Add(Tail_[4], .45f); Add(Tail_[7], .35f); }
	const FVector F = Pl->Feet(); if (F.Z > Feet().Z + 260 || F.Z < Feet().Z - 100) return; for (auto& Q : L) { FVector Dv(F.X - Q.X, F.Y - Q.Y, 0); const float Ln = Dv.Size(), R = Q.W + Pl->Radius * 100; if (Ln >= R || Ln < .1f) continue; FHitResult H; Pl->AddActorWorldOffset(Dv / Ln * FMath::Min(R - Ln, Dt * 520), true, &H); }
}
void AEmDrake::Aim(float Dt, float K) { auto* Pl = P(); if (!Pl->Alive()) { Calm(Dt * .7f); return; } const float A = Cl(AngleTo(Pl->GetActorLocation()), -1.25f, 1.25f), Ds = FMath::Max(1.2f, float(FVector::Dist2D(Pl->GetActorLocation(), G_[GNb])) / 100), Dn = Cl(FMath::Atan2(float(G_[GNb].Z - Pl->Feet().Z) / 100 - .9f, Ds) - (D.bBoss ? .16f : .1f), -.5f, .8f); Dr.Hy += (A - Dr.Hy) * EmDamp(4.5f * K, Dt); Dr.Hp += (Dn - Dr.Hp) * EmDamp(4.5f * K, Dt); }
void AEmDrake::Calm(float Dt) { Dr.Hy *= FMath::Exp(-3 * Dt); Dr.Hp *= FMath::Exp(-3 * Dt); }

void AEmDrake::Tick(float Dt)
{
	if (bGone || !Meta || !P()) return; if (bShade) { AEmFighter::Tick(Dt); return; } if (D.bBoss) GetCharacterMovement()->Velocity = FVector::ZeroVector; if (!D.bBoss && (IsHidden() || (State == EEm::Idle && Flat(P()) > 40))) { if (IsHidden() && State != EEm::Attack) return; } Super::Tick(Dt); if (bGone) return; if (Track && T >= Dur) bDone = true;
	if (D.bBoss) { auto* M = GetCharacterMovement(); FVector L = GetActorLocation() + FVector(M->Velocity.X, M->Velocity.Y, 0) * Dt; M->Velocity = FVector::ZeroVector; const FVector C0 = C() ? C()->At(0, 0, 0) : Home; FVector R(L.X - C0.X, L.Y - C0.Y, 0); if (Alive()) R = R.GetClampedToMaxSize(740); L.X = C0.X + R.X; L.Y = C0.Y + R.Y; L.Z = Home.Z; SetActorLocation(L); Rings(Dt); }
	if (State != EEm::Attack && State != EEm::Dead && State != EEm::Stun && State != EEm::Stagger && State != EEm::Knock && State != EEm::Intro && State != EEm::Wait) { if (Unaware()) Calm(Dt); else Aim(Dt); } if (State != EEm::Attack || Mv->K != "bite") Dr.bLie = true; if (State == EEm::Stun || State == EEm::Dead) Calm(Dt * 2);
	Pose(Dt); if (State == EEm::Attack) { Strike(Dt); Rake(Dt); } else { Rk.bOn = false; if (Fl >= 0) Douse(); } Embers_(Dt);
}
// fire climbs from the chest to the mouth before it leaves
void AEmDrake::Embers_(float Dt)
{
	const auto* M = State == EEm::Attack ? Mv : nullptr; const float K = M && M->Fire.X >= 0 ? Cl((T - M->Fire.X + 1.2f) / 1.1f) * (T < M->Fire.Y ? 1 : 0) : 0; Fire += (K - Fire) * EmDamp(6, Dt); if (Fire > .1f) { const FVector W = FMath::Lerp(G_[GChest], Mouth, Cl(Fire)); if (FMath::FRand() < Dt * 30) G()->Embers(W, 1, .2f * Big, 1); if ((Gt -= Dt) < 0) { Gt = .12f; G()->Gleam(W, (D.bBoss ? 26 : 5) * Fire, D.bBoss ? 900 : 400, .2f); } }
	const float Q = FMath::Max(Phase > 1 ? .22f + .1f * (Phase - 2) : D.bBoss ? .1f : 0, Fire * .55f); if (State != EEm::Stun && State != EEm::Dead && !bLit) { GlowC = Hot; GlowK += (Q - GlowK) * EmDamp(5, Dt); }
}

// ---------------------------------------------------------------- what she does depends on where one stands
void AEmDrake::TickState(float Dt)
{
	auto* Pl = P(); if (State == EEm::Dead && D.bBoss) { if (!bLit) GlowK = 0; if (C() && !bBedded) C()->Lay(this, Dt); return; } if (State == EEm::Stun) { GlowK = FMath::Max(0.f, .8f * (1 - St / StunT)); Locomote(Dt, FVector::ZeroVector, false); if (St > StunT) { Cooldown = .5f; Set(EEm::Chase); Loco("idle"); } return; } if (State == EEm::Stagger) { if (bDone) { Cooldown = FMath::Min(Cooldown, .4f); Set(EEm::Chase); Loco("idle"); } return; }
	if (!D.bBoss) { Super::TickState(Dt); return; } if (State == EEm::Wait) return; if (State != EEm::Chase && State != EEm::Circle) { Super::TickState(Dt); return; }
	const FVector To = Pl->GetActorLocation(); const float A = AngleTo(To), L = FVector::Dist2D(To, GetActorLocation()) / 100; if (!Pl->Alive()) { Loco("idle"); Locomote(Dt, FVector::ZeroVector, false); return; } if (Cooldown <= 0) if (const auto* M = Pick(L)) { Side = A < 0 ? 1 : -1; if (M->Part == "tail") Side = A > 0 ? 1 : -1; BeginMove(M); return; }
	if (L > 8.6f && FMath::Abs(A) < .9f) { Go(To, false, Dt); if (FMath::FRand() < Dt * 1.6f) Pl->ShakeCam(.1f); } else if (FMath::Abs(A) > .3f) { Turn(Yaw + A, 1 + Phase * .16f, Dt); Loco("walk", D.Walk * .7f); Locomote(Dt, FVector::ZeroVector, false); if ((Thud -= Dt) < 0) { Thud = .9f; G()->Sound(TEXT("boss_step"), this, .8f); } } else { Loco("idle"); Locomote(Dt, FVector::ZeroVector, false); }
}
const FEmMove* AEmDrake::Pick(float Ds)
{
	if (!D.bBoss) return Super::Pick(Ds); const float F = FMath::Abs(AngleTo(P()->GetActorLocation())); TArray<const FEmMove*> L; for (auto& M : D.Moves) if (M.W > 0 && M.Ph <= Phase && !(MvCd.FindRef(M.Index) > 0) && Ds >= M.R.X && Ds <= M.R.Y && F >= M.A.X && F <= M.A.Y) L.Add(&M); if (!L.Num()) return nullptr; auto W = [&](const FEmMove* M) { return M->W * (M == LastMv ? .3f : 1); }; float S = 0; for (auto* M : L) S += W(M); S *= FMath::FRand(); for (auto* M : L) if ((S -= W(M)) <= 0) return M; return L[0];
}
void AEmDrake::BeginMove(const FEmMove* M, bool bChained)
{
	Set(EEm::Attack); Mv = LastMv = M; HitSet.Reset(); Burnt.Reset(); EvI = 0; CueI = 0; Win = -1; bRec = false; bPv = false; Dr.Reach = 0; if (M->Cd > 0) MvCd.Add(M->Index, M->Cd); if (!D.bBoss) Side = FMath::RandBool() ? 1 : -1; Play(M->K, .2f); Vel = FVector::ZeroVector; if (M->Wing > 0) Flap(true, M->Wing); const bool bF = M->Fire.X >= 0; if (D.bBoss) G()->SoundAt(bF ? TEXT("troll_roar") : TEXT("boss_roar"), Mouth, bF ? .7f : .45f, bF ? .55f : 1.25f, 9); else if (FMath::FRand() < .7f) G()->Sound(TEXT("troll_voice"), this, .4f, 2);
}
void AEmDrake::TickAttack(float Dt)
{
	const auto& M = *Mv; auto* Pl = P(); bAlt = M.K == "air" && T > .5f; Spd = M.Cue.Num() && T < M.Cue[0] - CUE ? 1 / Cl(FEmData::Get().Diff.Tel, .8f, 1.25f) : 1; HitIn = M.Cue.Num() && T < M.Cue[0] ? M.Cue[0] - T : -1; if (Pl->Alive() && T < M.Tr) { Face(Pl->GetActorLocation(), M.Turn > 0 ? M.Turn : D.bBoss ? 1.3f : 4, Dt); Aim(Dt, 1.4f); }
	if (M.K == "bite") { const float At = M.Cue[0], L = 3.3f * Big, Dy = Cl(float(G_[GNb].Z - Pl->Feet().Z) / 100 - (D.bBoss ? 1 : .75f), -L * .5f, L * .85f), Far = FMath::Sqrt(L * L - Dy * Dy); if (T < At - .1f) { Dr.Reach = Cl(FVector::Dist2D(Pl->GetActorLocation(), G_[GNb]) / 100 - Far - .35f * Big, -.6f * Big, 2.9f * Big); Dr.El = FMath::Atan2(Dy, Far); Dr.bLie = false; } } else if (M.K == "claw" && T < M.Cue[0] - .14f) Dr.Reach = Cl(FVector::Dist2D(Pl->GetActorLocation(), GetActorLocation()) / 100 - 2.7f * Big, 0, D.bBoss ? 1.7f : .4f);
	while (CueI < M.Cue.Num() && T >= M.Cue[CueI] - CUE) { CueI++; Cue(); } while (EvI < M.Ev.Num() && T >= M.Ev[EvI].T) { const FEmEvent E = M.Ev[EvI++]; Event(E); if (Mv != &M || State != EEm::Attack) return; } if (T >= Dur) Finish();
}
void AEmDrake::Finish()
{
	const auto& M = *Mv; if (M.Wing > 0) Flap(false); Douse(); if (!M.Next.IsNone() && Alive()) if (const auto* N = D.Moves.FindByPredicate([&](const FEmMove& Q) { return Q.Id == M.Next; })) { const float S = Side; BeginMove(N); Side = -S; return; } Cooldown = FMath::Max(M.Rest, Rr(D.Cd.X, D.Cd.Y) * (Phase > 1 ? .75f : 1) * (D.bBoss ? FEmData::Get().Diff.Boss : FEmData::Get().Diff.Cd)); if (!D.bBoss) G()->AtkGap = FEmData::Get().Diff.Gap; Set(EEm::Chase); Loco("idle");
}
void AEmDrake::AfterAttack(float Dt) { float F = Lunge(Mv->Ln, T, 1); if (F > 0 && !D.bBoss && Dist() < .7f) F = 0; if (F < 0 && Edge(-1)) F = 0; Locomote(Dt, EmDir(Yaw) * F, false); }
void AEmDrake::Cue() { const FVector W = Mv && Mv->Part == "paw" ? G_[Side > 0 ? GHr : GHl] : Mv && Mv->Part == "tail" ? Tail_[9] : Mouth; G()->Glint(W); G()->OnCue(this); }
bool AEmDrake::Say_(float Dmg, const FVector& Dir, bool bKnock, bool bNoParry) { auto* Pl = P(); FEmBlow B; B.Dmg = Dmg * FEmData::Get().Diff.Dmg; B.Dir = Dir; B.Src = this; B.bKnock = bKnock; B.From = GetActorLocation(); G()->Stat.Swings++; const auto R = Pl->Hurt(B, Pl->Chest()); return R != EEmHit::Dodge && R != EEmHit::None; }
// what the body does to others, once it has taken its pose
void AEmDrake::Strike(float Dt)
{
	const auto& M = *Mv; auto* Pl = P(); const FVector F = Pl->Feet(); if (M.Win.ContainsByPredicate([&](const FVector2D& Q) { return T >= Q.X && T <= Q.Y; }))
	{
		if (Win < 0) { Win = 0; G()->SoundAt(TEXT("whoosh_heavy"), Head, D.bBoss ? 1 : .5f, D.bBoss ? .6f : 1.3f); } if (Pl->Alive() && !HitSet.Contains(Pl))
		{
			if (M.Part == "tail") { for (int32 I = 3; I < 16; I++) { const FVector A = Tail_[I], L = Tail_[I + 1] - A; const float K = Cl(((F.X - A.X) * L.X + (F.Y - A.Y) * L.Y) / FMath::Max(1., L.X * L.X + L.Y * L.Y)); const FVector Q = A + L * K; if (FVector::Dist2D(Q, F) < 34 + 36 * Big && F.Z < FMath::Min(float(Q.Z), float(Feet().Z) + 75) + 22 && F.Z > Feet().Z - 100) { if (Say_(D.Dmg * M.M, EmDir(Yaw + Side * -PI / 2), true, true)) HitSet.Add(Pl); break; } } }
			else { const FVector A = M.Part == "paw" ? G_[Side > 0 ? GHr : GHl] : Head, B = M.Part == "paw" ? A : Mouth, P0 = F + FVector(0, 0, Pl->Radius * 100), P1 = F + FVector(0, 0, (Pl->Height - Pl->Radius) * 100); const float R = (M.Hr * Big + Pl->Radius) * 100; if (!bPv) { Pv[0] = A; Pv[1] = B; bPv = true; } for (int32 I = 1; I <= 4; I++) { FVector X, Y; FMath::SegmentDistToSegmentSafe(FMath::Lerp(Pv[0], A, I / 4.f), FMath::Lerp(Pv[1], B, I / 4.f), P0, P1, X, Y); if (FVector::Dist(X, Y) < R) { if (Say_(D.Dmg * M.M, (F - Feet()).GetSafeNormal2D(), M.M > 1.1f, false)) HitSet.Add(Pl); break; } } Pv[0] = A; Pv[1] = B; }
		}
	}
	else { Win = -1; bPv = false; } if (M.Fire.X >= 0) { if (T >= M.Fire.X && T < M.Fire.Y) Breathe(Dt, (T - M.Fire.X) / (M.Fire.Y - M.Fire.X), M); else Douse(); }
}
// a tongue of fire from the mouth. Sweep: how far it wanders, Len: metres
void AEmDrake::Breathe(float Dt, float K, const FEmMove& M)
{
	auto* Gm = G(); auto* S = C(); if (!S) return; const bool b = D.bBoss; if (Fl < 0) { Fl = S->Flame(); F0 = Dr.Hy; Lt = 0; Gm->SoundAt(TEXT("fireball_hit"), Mouth, 1.1f, .5f, 9); } if (M.Sweep > 0) { const float E = K * K * (3 - 2 * K); Dr.Hy = Cl(F0 - Side * M.Sweep * (1 - 2 * E), -1.4f, 1.4f); }
	const float A = Yaw + Dr.V[TBy] + Dr.Hy; float L = M.Len > 0 ? M.Len : 11; FVector W = EmDir(A); if (bAim) W = (AimPt - Mouth).GetSafeNormal(); else { W.Z = -Cl(((Mouth.Z - Feet().Z) / 100 - .7f) / (L * .82f), -.2f, 1.2f); W.Normalize(); }
	FHitResult H; if (GetWorld()->LineTraceSingleByObjectType(H, Mouth, Mouth + W * L * 100, FCollisionObjectQueryParams(ECC_WorldStatic))) L *= FMath::Min(1.f, H.Time + .04f); const float On = FMath::Min(1.f, K * 9) * FMath::Min(1.f, (1 - K) * 9); auto& Q = S->Pl[Fl]; Q.P = Mouth; Q.Ax = W * L * 110; Q.Wd = b ? 1.05f : .32f; S->ShowPlume(Fl, On); const FVector End = Mouth + W * L * 100;
	if (FMath::FRand() < Dt * (b ? 60 : 24)) Gm->Embers(FMath::Lerp(Mouth, End, FMath::FRand()), 2, b ? .5f : .15f, 3); if (FMath::FRand() < Dt * 12) Gm->Flame(End, b ? 1.2f : .5f); if ((Lt -= Dt) < 0) { Lt = .1f; Gm->Gleam(End - W * 60, b ? 60 : 12, b ? 1300 : 500, .22f); Gm->Gleam(Mouth, b ? 40 : 9, b ? 1000 : 500, .2f); if (--SnN < 0) { SnN = 3; Gm->SoundAt(TEXT("whoosh_heavy"), Mouth, b ? .8f : .35f, .5f, 8); } }
	if (On > .5f) { TArray<AEmFighter*> Bs = { P() }; for (auto* E : Gm->Foes) if (E != this && !E->IsHidden() && !E->D.bFire) Bs.Add(E); for (auto* E : Bs) { if (!E->Alive() || Burnt.Contains(E)) continue; const FVector Pt = E->AEmFighter::Chest(.5f), B0 = Pt - Mouth; const float F = (B0 | W) / 100; if (F < 0 || F > L + .6f || (B0 - W * F * 100).Size() > ((b ? .55f + F * .075f : .3f + F * .08f) + E->Radius) * 100 || !Gm->See(Mouth, Pt)) continue; if (S->Smite(E, D.Dmg * (M.M > 0 ? M.M : .8f), W.GetSafeNormal2D(), Mouth, false, true)) { Burnt.Add(E); E->Push = W.GetSafeNormal2D() * (b ? 7 : 3); } } }
	if (M.Sweep > 0 && b && (Sc -= Dt) < 0) { Sc = .13f; Gm->Circle(End, 1, 2.6f, 2); }
}
void AEmDrake::Douse() { bAim = false; if (Fl < 0) return; if (auto* S = C()) { S->ShowPlume(Fl, 0); S->Pl[Fl].Ax = FVector::ZeroVector; S->Pl[Fl].bBusy = false; } Fl = -1; }
// from above she draws two or three lines of fire over the floor; each is seen as a band of light first
void AEmDrake::Rake(float Dt)
{
	if (!Rk.bOn) return; auto* Gm = G(); auto* S = C(); Rk.T += Dt; if (Rk.T < 0 || !S) return; const float K = Rk.T / .5f; if (K >= 1) { Rk.bOn = false; Douse(); return; } const int32 I = FMath::Min(Rk.L.Num() - 1, int32(Rk.L.Num() * K)); if (I < 0) return; const FVector W = Rk.L[I]; AimPt = W; bAim = true; FEmMove M; M.Len = 30; M.M = 0; Burnt.Add(P()); Breathe(Dt, .5f, M); bAim = true; for (int32 J = Rk.I; J <= I; J++) { Gm->Flame(Rk.L[J], 1.3f); Gm->Embers(Rk.L[J], 8, .6f, 4); Gm->Gleam(Rk.L[J] + FVector(0, 0, 100), 30, 900, .5f); } Rk.I = I + 1;
	for (auto* E : S->Near(W, 2.6f)) if (E != this && !Rk.Hit.Contains(E)) { bool b = false; for (int32 J = FMath::Max(0, I - 1); J <= I; J++) b |= FVector::Dist2D(E->GetActorLocation(), Rk.L[J]) < 135 + E->Radius * 100; if (b && Gm->See(Mouth, E->AEmFighter::Chest(.7f)) && S->Smite(E, D.Dmg * .85f, (E->GetActorLocation() - W).GetSafeNormal2D(), W, true, true)) Rk.Hit.Add(E); }
}
void AEmDrake::Event(const FEmEvent& E)
{
	auto* Gm = G(); auto* Pl = P(); const FName W = E.What; const float R = E.R; const FVector F = Feet();
	if (W == "thud") { Gm->Dust(F, 34, R * .5f); Gm->Circle(F, R * 1.2f, .7f, 1); Gm->Sound(TEXT("boss_slam"), this, 1.3f, .8f); Pl->ShakeCam(1); AreaHit(F, R, D.Dmg * .7f, true); return; }
	if (W == "paw") { FVector Q = G_[Side > 0 ? GHr : GHl]; Q.Z = F.Z; Gm->Dust(Q, 18, R * .4f); Gm->Circle(Q, R * .85f, 4, 2); Gm->SoundAt(TEXT("boss_slam"), Q, 1, 1.05f, 6); Pl->ShakeCam(.6f); AreaHit(Q, R, D.Dmg * .6f, false); return; }
	if (W == "howl") { Gm->SoundAt(TEXT("troll_roar"), Mouth, 1.3f, .6f, 14); Gm->SoundAt(TEXT("boss_roar"), Mouth, 1.2f, .75f, 14); Pl->ShakeCam(1); Gm->Circle(F, R * .8f, .9f, 1); if (Dist() < 5) Pl->Push = (Pl->GetActorLocation() - GetActorLocation()).GetSafeNormal2D() * 9; if (Phase > 2) for (int32 I = 0; I < 6; I++) Later.Add({ .3f + I * .42f, [this, I] { if (!Alive()) return; FVector Q = P()->Feet(); if (I % 2) Q += FVector(Rr(-500, 500), Rr(-500, 500), 0); Q.Z = Feet().Z; Pillar(Q, 2, D.Dmg * .55f, 1.05f, true); } }); return; }
	if (W == "wind") { Gm->Sound(TEXT("whoosh_heavy"), this, 1.2f, .45f); for (int32 I = 0; I < 30; I++) { const float A = Yaw + Rr(-.9f, .9f), L = Rr(200, 900); AEmFx::FBit B; B.P = F + EmDir(A) * L + FVector(0, 0, Rr(10, 120)); B.V = EmDir(A) * Rr(800, 1500) + FVector(0, 0, Rr(0, 140)); B.Size = Rr(30, 70); B.Life = Rr(.5f, .9f); B.Drag = 1.4f; B.C = FLinearColor(.2f, .18f, .165f, .25f); Gm->Fx->Add(2, B); } const float L = FVector::Dist2D(Pl->GetActorLocation(), GetActorLocation()) / 100; if (Pl->Alive() && L < R && FMath::Abs(AngleTo(Pl->GetActorLocation())) < 1.15f && Pl->Feet().Z < F.Z + 400 && Gm->See(Head, Pl->AEmFighter::Chest())) { FEmBlow B; B.Dmg = D.Dmg * .22f * FEmData::Get().Diff.Dmg; B.Dir = EmDir(Yaw); B.Src = this; const auto Q = Pl->Hurt(B, Pl->AEmFighter::Chest()); if (Q != EEmHit::Dodge) { Pl->Push = (Pl->GetActorLocation() - GetActorLocation()).GetSafeNormal2D() * (Q == EEmHit::Hit ? 17 : 7); Pl->Vel *= .2f; } } return; }
	if (W == "rake") { const int32 N = Phase > 2 ? 3 : 2; for (int32 I = 0; I < N; I++) Later.Add({ .01f + I * 1.5f, [this] { auto* S = C(); if (!Alive() || State != EEm::Attack || !S) return; const float A = Rr(0, PI); const FVector C0 = P()->Feet(), Md = S->At(0, 0, 0); TArray<FVector> L; for (float Q = -13; Q <= 13; Q += 1.3f) { FVector W0 = C0 + EmDir(A) * Q * 100; W0.Z = Feet().Z + 4; if (FVector::Dist2D(W0, Md) < 1580) L.Add(W0); } if (L.Num() < 2) return; if (FVector::Dist(L[0], GetActorLocation()) > FVector::Dist(L.Last(), GetActorLocation())) Algo::Reverse(L); for (auto& W0 : L) G()->Circle(W0, 1.25f, 1.6f, 0); G()->SoundAt(TEXT("magic_cast"), C0, .9f, .8f); Later.Add({ .53f, [this] { if (Alive() && State == EEm::Attack) Cue(); } }); Rk = FRake(); Rk.L = L; Rk.T = -.95f; Rk.bOn = true; } }); return; }
	Super::Event(E);
}
// ---------------------------------------------------------------- being hit: the head is soft, scales on the tail
EEmHit AEmDrake::Hurt(const FEmBlow& B, const FVector& Pt)
{
	const FName Pa = Part; Part = NAME_None; if (bShade) return EEmHit::None; FEmBlow O = B; O.Dmg *= (Pa == "head" ? 1.35f : Pa == "tail" ? .8f : 1) * (B.bFire ? .7f : 1); if (Pa == "head") O.Poise *= 1.3f; if (B.bPlunge && D.bBoss) { O.Dmg *= 1.25f; O.Poise = D.Poise * .52f; G()->Embers(Pt, 40, .5f, 4); } const auto S = State; const auto R = Super::Hurt(O, Pt); if (S == EEm::Attack && State != EEm::Attack && Mv && Mv->Wing > 0) Flap(false); return R;
}
void AEmDrake::Parried() { if (Mv && Mv->Part == "tail") return; if (D.bBoss) { Flap(false); ReelBack(); return; } Stun(); }
void AEmDrake::Stun()
{
	Douse(); UpperOff(.2f); bAlt = false; Super::Stun(); Play("guardbreak", .1f); if (!D.bBoss) return; StunT = 5; G()->SoundAt(TEXT("troll_roar"), Head, .8f, .8f, 9); Later.Add({ .75f, [this] { if (State != EEm::Stun) return; G()->SoundAt(TEXT("boss_slam"), Head, 1); FVector W = Mouth; W.Z = Feet().Z; G()->Dust(W, 18, 1.2f); P()->ShakeCam(.6f); } });
}
void AEmDrake::Rage()
{
	if (!Alive()) return; Douse(); bAlt = false; RoarMv = FEmMove(); RoarMv.Index = 98; RoarMv.K = "roar"; RoarMv.Tr = .8f; RoarMv.Wing = 1.2f; RoarMv.Rest = .4f; RoarMv.M = 0; FEmEvent E; E.T = 1.1f; E.What = "howl"; E.R = 14; RoarMv.Ev.Add(E); BeginMove(&RoarMv); Poise = D.Poise; UE_LOG(LogTemp, Display, TEXT("EMBER %s is enraged, phase %d"), *D.Name, Phase);
}
void AEmDrake::Intro(float Du, bool bSeen) { Set(EEm::Intro); Aware = 1; Play("wake", .1f, bSeen ? 2.4f : 1); Later.Add({ Du * .42f, [this, bSeen] { if (State != EEm::Intro) return; Play("roar", .2f, bSeen ? 1.6f : .95f); Flap(true, 1.1f); G()->SoundAt(TEXT("boss_roar"), Mouth, 1.2f, .7f, 14); P()->ShakeCam(.8f); } }); Later.Add({ Du, [this] { Flap(false); } }); }
void AEmDrake::Die(const FEmBlow& B)
{
	Douse(); bAlt = false; if (!D.bBoss) { Super::Die(B); return; } Hp = 0; UpperOff(.3f); Set(EEm::Dead); GlowK = 0; Play("rest", .8f); G()->SoundAt(TEXT("boss_roar"), Head, 1.1f, .5f, 12); G()->Killed(this);
}

// ---------------------------------------------------------------- she goes back to the empty cradle and lies down there
static const FVector Lie(6.4, -4.4, PI + .6);
void AEmCradle::Lay(AEmFoe* E, float Dt)
{
	if (E->St < 1.6f) return; auto* D = CastChecked<AEmDrake>(E); FVector To = At(Lie.X, 0, Lie.Y) - E->GetActorLocation(); To.Z = 0; const float L = To.Size(); if (L > 15) E->SetActorLocation(E->GetActorLocation() + To / L * FMath::Min(L, Dt * 150)); const float A = EmWrap(Lie.Z - E->Yaw); E->Yaw = EmWrap(E->Yaw + A * FMath::Min(1.f, Dt * .9f)); E->Home = E->GetActorLocation(); if (L <= 15 && FMath::Abs(A) < .06f && E->St > 4) D->bBedded = true;
}
// ---------------------------------------------------------------- above the bridge she rises, breathes along it, sinks again. Only while the lava stands just below
void AEmCradle::Shades(float Dt)
{
	auto* Gm = G(); auto* Pr = P(); const bool bWant = Sunk() == 1 && !Gm->Beaten.Contains(TEXT("askara")); if (!bWant) { if (Shade.IsValid()) { Shade->Douse(); Shade->Destroy(); } Shade = nullptr; return; }
	if (!Shade.IsValid()) { FActorSpawnParameters S; S.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn; auto* E = GetWorld()->SpawnActor<AEmDrake>(At(0, 6, -11.4), FRotator::ZeroRotator, S); FEmSpawn Q; Q.Type = TEXT("askara"); E->Begin(Q, At(0, 6, -11.4)); E->bShade = E->bLit = true; E->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision); E->SetActorHiddenInGame(true); Shade = E; ShS = 0; ShT = 3; }
	auto* E = Shade.Get(); const FVector L = Here(Pr->Feet()); const bool b = FMath::Abs(L.Y - 18) < 1.6 && FVector2D(L.X, L.Z).Size() < 15.6 && FMath::Abs(L.Z) < 7; ShT -= Dt; const double Lo = EmLV[1] - 9, Hi = EmLV[1] - 2.3;
	if (ShS == 0) { if (b && ShT <= 0 && Gm->bPlay && Pr->Alive()) { ShS = 1; ShT = 2.4f; ShX = Cl(L.X, -7, 7); E->Yaw = 0; E->Side = L.X > 0 ? 1 : -1; E->SetActorHiddenInGame(false); E->Play("spit", 0, .001f); E->Flap(false); E->Burnt.Reset(); PlaySnd(TEXT("stone_crumble"), At(ShX, EmLV[1], -8), 1, .45f, 12); Pr->ShakeCam(.35f); bShCue = false; } else return; }
	const float Kk = ShS == 1 ? 1 - ShT / 2.4f : ShS == 3 ? ShT / 1.8f : 1, S = Kk * Kk * (3 - 2 * Kk); E->SetActorLocation(At(ShX, Lo + (Hi - Lo) * S, -11.4) + FVector(0, 0, 90)); if (ShS != 3) E->Aim(Dt); if (FMath::FRand() < Dt * (Kk < .98f ? 30 : 5)) Spit(At(ShX + Rr(-2.5f, 2.5f), EmLV[1] + .05, -9 + Rr(-2.5f, 2)), 2);
	if (ShS == 1) { E->T = .6f + .3f * Kk; if (ShT <= .42f && !bShCue) { bShCue = true; Gm->Glint(E->Mouth); PlaySnd(TEXT("troll_roar"), E->Head, 1.1f, .6f, 12); } if (ShT <= 0) { ShS = 2; ShT = 2.2f; } }
	else if (ShS == 2)
	{
		E->T = 1.4f; const float F = 1 - ShT / 2.2f, Dir = E->Side; const double X = Dir * (11 - F * 22); E->AimPt = At(X, 18.5, .9); E->bAim = true; E->Dr.Hy = Cl(EmWrap(EmYawOf(E->AimPt - E->GetActorLocation()) - E->Yaw), -1.35f, 1.35f); FEmMove M; M.Len = 26; M.M = 0; for (auto* O : Bodies(At(X, 18, 0), 9)) E->Burnt.Add(O); E->Breathe(Dt, .5f, M); if (FMath::FRand() < Dt * 14) Gm->Flame(At(X, 18.1, Rr(-1.4f, 1.4f)), .8f);
		const auto Br = J->GetObjectField(TEXT("BRIDGE")); const double Bz = Br->GetNumberField(TEXT("z")), R = Br->GetNumberField(TEXT("r")); const auto Ps = Nums(Br, TEXT("posts")); for (auto* O : Bodies(At(X, 18, 0), 2.6f)) { const FVector Q = Here(O->Feet()); if (ShHit.Contains(O) || FMath::Abs(Q.Z) > 2.6 || FMath::Abs(Q.X - X) > 1 + O->Radius) continue; const double Mz = FMath::Max(3., FMath::Abs(Here(E->Mouth).Z)); if (Q.Z > Bz && Ps.ContainsByPredicate([&](double Px) { return FMath::Abs(Q.X - Px - (Q.Z - Bz) * (X - ShX) / Mz * .6) < R + .22; })) continue; if (HurtBy(O, 130, FVector(0, 1, 0), E->Mouth, false, true)) { ShHit.Add(O); O->Push = FVector(Dir * -2, 9, 0); } }
		if (ShT <= 0) { E->Douse(); E->bAim = false; ShS = 3; ShT = 1.8f; ShHit.Reset(); }
	}
	else { E->T = 2.3f; if (ShT <= 0) { ShS = 0; ShT = 7; E->SetActorHiddenInGame(true); } } E->Pose(Dt); E->Glow(FLinearColor(1, .38f, .08f), .15f + .5f * (ShS == 2 ? 1 : ShS == 1 ? Kk : 0));
}
// as one sees her once it is over
void AEmCradle::Bed(bool bCold)
{
	if (Quiet.IsValid()) Quiet->Destroy(); FActorSpawnParameters S; S.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn; auto* E = GetWorld()->SpawnActor<AEmDrake>(At(Lie.X, -3, Lie.Y), FRotator::ZeroRotator, S); FEmSpawn Q; Q.Type = TEXT("askara"); Q.Yaw = Lie.Z; E->Begin(Q, At(Lie.X, -3, Lie.Y)); E->Hp = 0; E->Set(EEm::Dead); E->bBedded = true; E->Play("rest", 0, 1, 9); if (bCold) { E->Dye(FLinearColor(.2f, .19f, .19f)); E->SlowK = 0; } Quiet = E;
}
