#include "EmberHaro.h"
#include "EmberCruise.h"
#include "EmberFx.h"
#include "EmberGameMode.h"
#include "Components/CapsuleComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

static float Rh(float A, float B) { return FMath::FRandRange(A, B); }
static const FLinearColor Pale(.45f, .75f, 1), Spark_(2.6f, 6, 13);
static constexpr double RIM = 12.6; static const FVector2D MID(62, 0); // the round deck of the fight, in the liner's own metres

AEmCruise* AEmHaro::Deck() const { return Cast<AEmCruise>(G()->Deep); }
void AEmHaro::Begin(const FEmSpawn& S, const FVector& At)
{
	Super::Begin(S, At); Coat.bOn = true; for (int32 I = 0; MeshR && I < MeshR->GetNumMaterials(); I++) Steel.Add(MeshR->CreateDynamicMaterialInstance(I)); Lamp = NewObject<UPointLightComponent>(this); Lamp->SetupAttachment(MeshR); Lamp->SetCastShadows(false); Lamp->SetIntensityUnits(ELightUnits::Candelas); Lamp->SetLightColor(Pale); Lamp->SetAttenuationRadius(900); Lamp->SetSourceRadius(12); Lamp->SetIntensity(0); Lamp->RegisterComponent(); Lamp->SetRelativeLocation(FVector(0, 0, 118)) /* beyond the point: a light beside the hand would bleach it */; Armed(false);
}
void AEmHaro::EndPlay(const EEndPlayReason::Type R) { if (R == EEndPlayReason::Destroyed && Dawn > 0) if (auto* W = GetWorld()->GetAuthGameMode<AEmGameMode>()) if (auto* D_ = Cast<AEmCruise>(W->Deep)) D_->Weather(); Super::EndPlay(R); }
void AEmHaro::Armed(bool b) { if (MeshR) MeshR->SetVisibility(b, true); }
bool AEmHaro::Sting(float Dmg, const FVector& From) { auto* C = Deck(); return C && C->Shock(P(), Dmg, (P()->GetActorLocation() - From).GetSafeNormal2D(), From); }
// a ribbon whose shape is kept: the same bolt at every beat
void AEmHaro::Draw(const FVector& A, const FVector& B, float W, float L, float Jag, float Step, uint32 Seed, bool bFlat) { auto* C = Deck(); if (!C || C->Bolts.Num() > 170) return; FEmBolt Q; Q.A = A; Q.B = B; Q.W = W; Q.L = L; Q.Jag = Jag; Q.Step = Step; Q.Seed = Seed; Q.bFlat = bFlat; C->Bolts.Add(Q); }
void AEmHaro::Bolt(const FVector& To, float K, float Life)
{
	auto* C = Deck(); if (!C) return; const FVector Up(Rh(-260, 260), Rh(-260, 260), 2600); C->Line(To + Up, To, .085f * K, 1.35f, .8f, 1.5f, false, Life); C->Line(To + Up * .6f, To, .03f * K, 1, .95f, 1, false, Life * .7f); G()->Gleam(To + FVector(0, 0, 90), 75 * K, 3000, Life * 1.1f, Pale); G()->Sound(TEXT("thunder"), this, 1.1f * K, Rh(.92f, 1.1f));
}
void AEmHaro::Cue()
{
	FVector A, B; Tip(A, B); AEmFx::FBit Q; Q.P = B; Q.V = FVector::ZeroVector; Q.Life = .24f; Q.Size = 9; Q.C = FLinearColor(9, 20, 34); G()->Fx->Add(0, Q); for (int32 I = 0; I < 7; I++) { Q.V = FMath::VRand() * 260; Q.Life = Rh(.15f, .3f); Q.Size = 1.2f; Q.C = Spark_; Q.Len = 1.5f; G()->Fx->Add(0, Q); } G()->Sound(TEXT("armor"), nullptr, .5f, 1.5f); Charge(.75f); G()->OnCue(this);
}
void AEmHaro::Intro(float Du, bool bSeen)
{
	Set(EEm::Intro); Aware = 1; auto Call = [this](float At, float Sp) { Later.Add({ At, [this, Sp] { Play("call", .22f, Sp); } }); Later.Add({ At + .95f / Sp, [this] { FVector A, B; Tip(A, B); Bolt(B, 1.2f, .5f); Charge(1.5f); P()->ShakeCam(.8f); if (auto* C = Deck()) C->Splash(Feet(), 2.6f, 9); } }); };
	if (bSeen) { Armed(true); Call(.05f, 1.35f); return; } Loco("idle"); G()->Sound(TEXT("shiphorn"), nullptr, .8f); Later.Add({ .75f, [this] { Play("draw", .25f, 1.15f); } }); Later.Add({ 1.25f, [this] { Armed(true); G()->Sound(TEXT("draw_sword"), this, 1, .9f); } }); Call(2.05f, .95f);
}
// between two parts of the fight the sky itself hands him the current; what he held back of the morning begins to show
void AEmHaro::Rage()
{
	if (!Alive()) return; UpperOff(.05f); LeapT = -1; SetActorHiddenInGame(false); Set(EEm::Stagger); Poise = D.Poise; Cooldown = .15f; auto* Gm = G(); const bool bLast = Phase > 2; Play(bLast ? "levin" : "call", .18f, bLast ? .8f : 1.15f); Charge(.9f); Cut.Reset(); if (bLast) { DawnTo = 1; bFirstHalt = true; Gm->Sound(TEXT("shiphorn"), nullptr, 1, .9f); }
	Later.Add({ .85f, [this, bLast] { if (!Alive()) return; FVector A, B; Tip(A, B); Bolt(B, 1.5f, .55f); Charge(2); P()->ShakeCam(1); if (auto* C = Deck()) { C->Splash(Feet(), 5, 14); if (bLast) for (int32 I = 0; I < 6; I++) { const float Q = I * 1.047f; C->Line(Chest() + FVector(0, 0, 1800), Feet() + EmDir(Q) * 560, .07f, 1.1f, .6f, 1.1f, false, .5f); } } if (Dist() < 5.5f) P()->Push = (P()->GetActorLocation() - GetActorLocation()).GetSafeNormal2D() * 11; } });
	UE_LOG(LogTemp, Display, TEXT("EMBER %s is enraged, phase %d"), *D.Name, Phase);
}
void AEmHaro::Stun() { LeapT = -1; SetActorHiddenInGame(false); Super::Stun(); G()->Sound(TEXT("thunder"), this, .5f, 1.5f); Volt = 0; }
const FEmMove* AEmHaro::Pick(float Ds) { if (bFirstHalt) if (const auto* M = D.Moves.FindByPredicate([](const FEmMove& Q) { return Q.Ev.Num() && Q.Ev[0].What == TEXT("halt"); })) { bFirstHalt = false; return M; } if (const auto* C = Deck(); C && (C->SurgeT >= 0 || C->WheelT > -5 || Pole.Num())) { const FEmMove* M = Super::Pick(Ds); /* one trouble of the sky at a time: meanwhile he only fences */ for (int32 I = 0; I < 6 && M && M->M <= 0 && M->Ev.Num(); I++) M = Super::Pick(Ds); return M && M->M <= 0 && M->Ev.Num() ? nullptr : M; } return Super::Pick(Ds); }
void AEmHaro::BeginMove(const FEmMove* M, bool bChained) { Super::BeginMove(M, bChained); CutWin = -1; bHang = M->Ev.ContainsByPredicate([](const FEmEvent& E) { return E.What == TEXT("hang"); }); }
void AEmHaro::Event(const FEmEvent& E)
{
	if (E.What == TEXT("hang")) return; if (E.What == TEXT("blink")) { Vanish(); return; } if (E.What == TEXT("halt")) { Halt(); return; } if (E.What == TEXT("storm") || E.What == TEXT("surge") || E.What == TEXT("wheel")) { FVector A, B; Tip(A, B); Bolt(B, .9f); Charge(1.4f); } if (E.What == TEXT("storm")) { for (int32 I = 0; I < int32(E.R); I++) G()->Later.Add({ .2f + I * .42f, [I, Q = TWeakObjectPtr<AEmHaro>(this)] { auto* T_ = Q.Get(); auto* C = T_ ? T_->Deck() : nullptr; if (!C || !T_->Alive() || T_->G()->Boss != T_) return; auto* Pl = T_->P(); FVector W = Pl->Feet(); if (Pl->State == EEm::Knock || Pl->State == EEm::Rise) W.X += 340; else if (I % 2) W += FVector(Rh(-300, 300), Rh(-300, 300), 0); C->Strike(W, T_->D.Dmg * .62f, T_, .9f); } }); return; }
	Super::Event(E);
}
// ---------------------------------------------------------------- a cut that stays
void AEmHaro::AfterAttack(float Dt)
{
	Super::AfterAttack(Dt); if (!bHang || State != EEm::Attack || !Mv || Te.bOn) { if (Cut.Num()) Cut.Last().bOpen = false; return; } const int32 W = Mv->Win.IndexOfByPredicate([&](const FVector2D& Q) { return T >= Q.X - .03f && T <= Q.Y + .05f; }); if (W < 0) { if (Cut.Num()) Cut.Last().bOpen = false; return; }
	if (W != CutWin) { CutWin = W; FCut C; C.Dir = (P()->GetActorLocation() - GetActorLocation()).GetSafeNormal2D(); C.Dmg = D.Dmg * .5f; C.Seed = FMath::Rand32(); C.Go = 1.0f; Cut.Add(C); } FVector A, B; Tip(A, B); auto& C = Cut.Last(); if (!C.B.Num() || FVector::Dist(C.B.Last(), B) > 16) { C.A.Add(FMath::Lerp(A, B, .45)); C.B.Add(B); C.C = C.Dir; }
}
void AEmHaro::Cuts(float Dt)
{
	auto* C = Deck(); if (!C) { Cut.Reset(); return; } auto* Pl = P(); for (auto& Q : Cut)
	{
		const float T0 = Q.T; Q.T += Dt; const int32 N = Q.B.Num(); if (N < 2) continue; const float K = Q.T / Q.Go; const bool bFly = K >= 1; if (T0 < Q.Go && bFly) { G()->Sound(TEXT("whoosh_heavy"), this, .9f, 1.4f); G()->Sound(TEXT("thunder"), this, .35f, 1.8f); } if (T0 < Q.Go - .42f && Q.T >= Q.Go - .42f) { AEmFx::FBit B; B.P = Q.B[N / 2]; B.V = FVector::ZeroVector; B.Life = .24f; B.Size = 9; B.C = FLinearColor(9, 20, 34); G()->Fx->Add(0, B); G()->Sound(TEXT("armor"), nullptr, .4f, 1.7f); }
		if (bFly) { const FVector S = Q.Dir * 1500 * Dt; for (auto& P_ : Q.A) P_ += S; for (auto& P_ : Q.B) P_ += S; } const float L = bFly ? 1.3f * FMath::Min(1.f, (Q.Go + .95f - Q.T) * 4) : .5f + .35f * FMath::Square(K) + (Q.T > Q.Go - .42f ? .45f : 0), Wd = bFly ? .028f : .008f + .012f * K; const int32 M_ = FMath::Clamp(N * 2, 8, 22); auto On = [N](const TArray<FVector>& P_, float X) { const float F = X * (N - 1); const int32 I = FMath::Clamp(FMath::FloorToInt32(F), 0, N - 2); const FVector &A = P_[FMath::Max(0, I - 1)], &B = P_[I], &C_ = P_[I + 1], &D_ = P_[FMath::Min(N - 1, I + 2)]; return FMath::CubicInterp(B, (C_ - A) * .5, C_, (D_ - B) * .5, double(F - I)); };
		for (int32 I = 0; I < M_; I++) { const float X0 = float(I) / M_, X1 = float(I + 1) / M_, Mid = 1 - FMath::Square(X0 + X1 - 1) * .75f; /* thin towards the ends, as the blade left it */ Draw(On(Q.B, X0), On(Q.B, X1), Wd * Mid, L * (.45f + .55f * Mid), .006f, .5f, Q.Seed); if (bFly) { const FVector Bk = Q.Dir * -38; Draw(On(Q.B, X0) + Bk, On(Q.B, X1) + Bk, .006f, L * .35f * Mid, .01f, .5f, Q.Seed + 5); } }
		if (!bFly || Q.bHit || !Pl->Alive()) continue; const FVector Lo = Pl->Feet() + FVector(0, 0, 25), Hi = Pl->Feet() + FVector(0, 0, Pl->bCrouch ? 110 : 172); for (int32 I = 0; I + 1 < N && !Q.bHit; I++) { FVector X, Y; FMath::SegmentDistToSegmentSafe(Lo, Hi, Q.B[I], Q.B[I + 1], X, Y); if (FVector::DistSquared(X, Y) < FMath::Square(Pl->Radius * 100 + 14) && Sting(Q.Dmg, Q.B[I] - Q.Dir * 200)) Q.bHit = true; }
	}
	Cut.RemoveAll([](const FCut& Q) { return Q.T > Q.Go + .95f || (!Q.bOpen && Q.B.Num() < 2); });
}
// ---------------------------------------------------------------- time stands: bolts come down round the pilgrim and do not go away
void AEmHaro::Halt()
{
	auto* C = Deck(); if (!C) return; Charge(2); FVector A, B; Tip(A, B); Bolt(B, 1.3f); P()->ShakeCam(.5f); G()->Toast(TEXT("번개가 멈춘다. 다시 흐르기 전에 사이로")); const FVector O = C->Here(P()->Feet()); TArray<FVector2D> L; const float A0 = Rh(0, 6.28f); for (int32 I = 0, N = 0; I < 60 && N < 8; I++) { const float Q = A0 + N * .785f + Rh(-.25f, .25f), R = (N % 2 ? 5.6f : 3.1f) + Rh(-.4f, .5f); FVector2D X(O.X + FMath::Cos(Q) * R, O.Z + FMath::Sin(Q) * R); if (I % 3 == 2) N++; if ((X - MID).Size() > RIM - 1 || L.ContainsByPredicate([&](const FVector2D& Y) { return (Y - X).Size() < 2.3; })) continue; L.Add(X); N++; }
	for (int32 I = 0; I < L.Num(); I++) { FPole Q; Q.P = C->At(L[I].X, 42.6, L[I].Y); Q.P.Z = G()->Floor(Q.P + FVector(0, 0, 60)); Q.T = -.75f - I * .13f; Q.Till = 4.6f + I * .22f; Q.Seed = FMath::Rand32(); Pole.Add(Q); G()->Circle(Q.P, .9f, .8f + I * .13f, 1, FLinearColor(.9f, 3, 8)); } Stands = 1; UE_LOG(LogTemp, Display, TEXT("EMBER %d bolts stand still"), Pole.Num());
}
void AEmHaro::Poles(float Dt)
{
	auto* C = Deck(); if (!C || (!Alive() && Pole.Num())) { Pole.Reset(); return; } PoleCd -= Dt; auto* Pl = P(); for (auto& Q : Pole)
	{
		const float T0 = Q.T; Q.T += Dt; if (T0 < 0 && Q.T >= 0) { Bolt(Q.P, .7f, .2f); C->Splash(Q.P, .9f, 4); } if (Q.T < 0) continue; const float Left = Q.Till - Q.T, D2 = FVector::Dist2D(Pl->GetActorLocation(), Q.P) / 100; if (T0 < Q.Till - 1 && Left <= 1) { G()->Circle(Q.P, 2.1f, 1.1f, 1, FLinearColor(.9f, 3, 8)); G()->Sound(TEXT("magic_cast"), this, .35f, 2.2f); }
		if (Left > 0) { const float Hot = Left < 1 ? 1 + (1 - Left) * .8f : 1; Draw(Q.P + FVector(FMath::Sin(Q.Seed % 628 * .01f) * 380, FMath::Cos(Q.Seed % 628 * .01f) * 380, 2200), Q.P, .032f * Hot, .75f * Hot, .55f, 1.15f, Q.Seed); if (FMath::FRand() < Dt * 9) { AEmFx::FBit B; B.P = Q.P + FVector(0, 0, Rh(20, 300)); B.V = FMath::VRand() * 60; B.Life = Rh(.3f, .8f); B.Size = Rh(.5f, 1.2f); B.C = Spark_; B.Len = .6f; G()->Fx->Add(0, B); } if (D2 < .42f + Pl->Radius && PoleCd <= 0 && Pl->Alive() && Sting(D.Dmg * .35f, Q.P)) PoleCd = .9f; continue; }
		if (Q.S == 0) { Q.S = 1; Bolt(Q.P, 1, .32f); C->Splash(Q.P, 2.1f, 8); Pl->ShakeCam(FMath::Max(0.f, .5f - D2 * .04f)); } if (!Q.bHit && Left > -.14f && D2 < 1.95f + Pl->Radius * .5f && FMath::Abs(Pl->Feet().Z - Q.P.Z) < 260 && Pl->Alive() && Sting(D.Dmg * .6f, Q.P)) { Q.bHit = true; PoleCd = .9f; }
	}
	Pole.RemoveAll([](const FPole& Q) { return Q.T > Q.Till + .2f; }); if (!Pole.Num()) Stands = 0;
}
// ---------------------------------------------------------------- through the sky: gone in one bolt, back in the next, whose place is marked
void AEmHaro::Vanish()
{
	auto* C = Deck(); if (!C) return; LeapT = 0; Bolt(Feet(), 1.1f, .4f); C->Splash(Feet(), 2, 8); SetActorHiddenInGame(true); SetActorEnableCollision(false); const FVector O = C->Here(P()->Feet()); double Best = -1; for (int32 I = 0; I < 14; I++) { const float A = P()->CamYaw + PI + I * .449f; FVector2D X(O.X + FMath::Sin(A) * 2.9, O.Z + FMath::Cos(A) * 2.9); const double In = RIM - 1.4 - (X - MID).Size(); const double K = FMath::Min(In, 0.) * 9 + 3 - I * .08; if (K > Best || I == 0) { Best = K; LeapAt = C->At(X.X, 42.6, X.Y); } }
	LeapAt.Z = G()->Floor(LeapAt + FVector(0, 0, 60)); G()->Circle(LeapAt, 1.5f, 1.0f, 1, FLinearColor(.9f, 3, 8)); G()->SoundAt(TEXT("magic_cast"), LeapAt, 1, 1.6f);
}
void AEmHaro::Leap(float Dt)
{
	LeapT += Dt; if (auto* C = Deck(); C && C->bBeat) C->Line(LeapAt + FVector(Rh(-60, 60), Rh(-60, 60), Rh(150, 420)), LeapAt + FVector(Rh(-90, 90), Rh(-90, 90), 4), .02f, .6f, .2f, .4f, false, .12f); if (LeapT < .95f) return; LeapT = -1; SetActorLocation(LeapAt + FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 3), false, nullptr, ETeleportType::TeleportPhysics); SetActorHiddenInGame(false); SetActorEnableCollision(true); Face(P()->GetActorLocation(), 99, 1); Vel = FVector::ZeroVector; Bolt(Feet(), 1.1f, .4f); if (auto* C = Deck()) C->Splash(Feet(), 2, 8); Charge(1.3f); if (Dist() < 1.35f) Sting(D.Dmg * .35f, Feet());
	const FEmMove* M = D.Moves.FindByPredicate([](const FEmMove& Q) { return Q.Clip == TEXT("h1"); }); if (M && Alive()) BeginMove(M, true); else { Cooldown = .2f; Set(EEm::Chase); }
}
EEmHit AEmHaro::Hurt(const FEmBlow& B, const FVector& Pt) { return LeapT >= 0 ? EEmHit::None : Super::Hurt(B, Pt); }
void AEmHaro::TickState(float Dt)
{
	if (LeapT >= 0 && Alive()) { Leap(Dt); return; } if (State != EEm::Dead) { Super::TickState(Dt); return; }
	// the sky takes its current back, he stays on one knee, and the first light carries him off
	if (St > 3.6f) { Dissolve = FMath::Min(1.f, (St - 3.6f) / 3.4f); if (FMath::FRand() < Dt * 70) G()->Embers(Feet() + FVector(Rh(-45, 45), Rh(-45, 45), Rh(20, 190)), 1, .15f, 1, FLinearColor(7, 4.2f, 1.9f)); if (Dissolve > .8f) Armed(false); if (Dissolve >= 1) { bGone = true; SetActorHiddenInGame(true); SetActorEnableCollision(false); GetCharacterMovement()->DisableMovement(); } }
}
void AEmHaro::Die(const FEmBlow& B)
{
	LeapT = -1; SetActorHiddenInGame(false); SetActorEnableCollision(true); Cut.Reset(); Pole.Reset(); Hp = 0; UpperOff(.05f); Set(EEm::Dead); GlowK = 0; Later.Reset(); Play("kneel", .22f, .8f); G()->Sound(D.Voice, this, 1, .8f); Later.Add({ .8f, [this] { FVector A, C; Tip(A, C); Bolt(C, 1.6f, .8f); if (auto* Q = Deck()) Q->Splash(Feet(), 4, 12); Volt = 2.2f; P()->ShakeCam(1); } }); Later.Add({ 2.6f, [this] { G()->Sound(TEXT("shiphorn"), nullptr, .7f, .94f); } }); DawnTo = 1.6f; G()->Killed(this);
}
// how the sky stands: in the last part a strip of the morning he held back lies on the sea
void AEmHaro::Sky(float Dt)
{
	if (Dawn == DawnTo) return; Dawn = FMath::FInterpConstantTo(Dawn, DawnTo, Dt, .45f); auto* C = Deck(); if (!C || C->Dawn()) return; const float K = FMath::Min(1.f, Dawn); C->Set("Dawn", .045f * Dawn); if (C->Moon) { C->Moon->SetLightColor(FMath::Lerp(FLinearColor(.56f, .7f, 1), FLinearColor(1, .70f, .52f), K * .75f)); C->Moon->SetIntensity(FMath::Lerp(.85f, 1.15f, K)); }
}
void AEmHaro::Tick(float Dt)
{
	LastDt = Dt; Super::Tick(Dt); if (!P()) return; auto* C = Deck(); const float Base_ = !Alive() ? 0 : State == EEm::Wait || State == EEm::Stun ? .04f : Phase > 2 ? .62f : Phase > 1 ? .4f : .16f; Volt += (Base_ - Volt) * EmDamp(Volt > Base_ ? 2.6f : 2, Dt); const float Fk = Volt * Rh(.8f, 1.15f); for (auto& M : Mids) if (M && M != Veil) M->SetScalarParameterValue(TEXT("Volt"), FMath::Min(1.f, Fk)); for (auto& M : Steel) if (M) { M->SetScalarParameterValue(TEXT("Volt"), FMath::Min(2.f, Fk * 1.6f)); M->SetScalarParameterValue(TEXT("Dissolve"), Dissolve); } if (Lamp) Lamp->SetIntensity(IsHidden() ? 0 : 3.4f * Fk);
	if (C && Alive() && !IsHidden() && C->bBeat && Volt > .3f && State != EEm::Wait) { FVector A, B; Tip(A, B); if (FMath::FRand() < Volt) C->Line(FMath::Lerp(A, B, Rh(0, .5f)), B, .010f, .8f, .07f, .16f, false, .1f); if (FMath::FRand() < Volt * .22f) C->Line(FMath::Lerp(A, B, .8), Feet() + FVector(Rh(-130, 130), Rh(-130, 130), 3), .018f, .8f, .2f, .3f, false, .14f); }
	Cuts(Dt); Poles(Dt); Sky(Dt); Sway += Dt; Coat.Floor = Feet().Z; Coat.Wind = FVector(1.1f + .9f * FMath::Sin(Sway * .7f) + .5f * FMath::Sin(Sway * 2.3f), .8f * FMath::Sin(Sway * 1.1f + 1), FMath::Max(0.f, Volt - .9f) * 9) * 100; const bool bLook = Alive() && State != EEm::Wait && State != EEm::Stun && !(State == EEm::Attack && !Te.bOn); Coat.AimW += ((bLook ? 1.f : 0.f) - Coat.AimW) * EmDamp(5, Dt); Coat.Aim = P()->Chest(.9f);
}
