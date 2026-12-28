// What hurts aboard the liner and who is still there: wet floors, lifeboats on their last rope, the chandelier, the encore, the captain under the halo.
#include "EmberCruise.h"
#include "EmberGameMode.h"
#include "EmberFx.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

static float Rr(float A, float B) { return FMath::FRandRange(A, B); }
static const FLinearColor Blue(.5f, 1.9f, 6);
static constexpr float DR = 1.9f; static constexpr double FL = 42.6, RX = 62, RR_ = 12.6, CHX = 76, CHY = 13.2, CHR = 4; // the deck of the last fight, its round place; where the chandelier hangs
static const double DryAt[3][2] = { { -7.4, -4.6 }, { 6.8, -6 }, { 0, 7.8 } }; // where the current does not reach
static constexpr float PERIOD = 3.8f, WARN = .95f, LIVE = .5f;
static double Hyp(double A, double B) { return FMath::Sqrt(A * A + B * B); }

// ---------------------------------------------------------------- building, and back to the beginning
void AEmCruise::Laid()
{
	int32 I = 0; for (auto& V : List(TEXT("PUDDLES"))) { const auto O = V->AsObject(); FEmPool Q; Q.P = FVector(O->GetNumberField(TEXT("x")), O->GetNumberField(TEXT("y")), O->GetNumberField(TEXT("z"))); Q.R = O->GetNumberField(TEXT("r")); Q.Need = int32(O->GetNumberField(TEXT("p"))); Q.Ph = O->GetNumberField(TEXT("ph")); const FVector W = At(Q.P.X, Q.P.Y, Q.P.Z); FHitResult H; const FVector A = W + FVector(0, 0, 60); const double Hi = GetWorld()->LineTraceSingleByObjectType(H, A, A + FVector(0, 0, 900), FCollisionObjectQueryParams(ECC_WorldStatic)) ? FMath::Min(7., H.Distance / 100 + .55) : 3;
		auto* C = Piece(TEXT("s_pool"), nullptr, W + FVector(0, 0, 2.5f)); C->SetWorldScale3D(FVector(Q.R, Q.R, 1)); C->SetCastShadow(false); Q.M = C; auto* M = C->CreateDynamicMaterialInstance(0); M->SetScalarParameterValue(TEXT("Rad"), Q.R); Q.I = M; Piece(TEXT("s_cable"), nullptr, W, EmRot(0, ++I * 2.4f, 0))->SetWorldScale3D(FVector(1, 1, Hi / 3)); Pools.Add(Q); }
	for (auto& V : List(TEXT("BOAT"))) { const auto O = V->AsObject(); FEmHung Q; Q.X = O->GetNumberField(TEXT("x")); Q.Z = O->GetNumberField(TEXT("s")) * 22.25; auto* Gr = Group(At(Q.X, 17.35, Q.Z)); Piece(TEXT("s_boat"), Gr); Q.G = Gr; for (int32 K = 0; K < 2; K++) Q.Rope[K] = Piece(TEXT("s_rope"), nullptr, At(Q.X + (K ? 4.6 : -4.6), 18.9, Q.Z)); Hung.Add(Q); }
	auto* Gr = Group(At(CHX, CHY, 0)); Piece(TEXT("s_chandelier"), Gr); Chand = Gr; ChandC = Piece(TEXT("s_chain"), nullptr, At(CHX, CHY + 6.6, 0));
}
void AEmCruise::Still_()
{
	Arc.Reset(); Bolts.Reset(); DeckK = DeckF = DeckW = 0; SurgeT = -1; WheelT = -9; SurgeE = WheelE = nullptr; Back.Reset(); bDropped = false; for (auto& Q : Hung) { Q.S = 0; Q.T = Q.Vy = Q.Vz = Q.Fy = 0; Q.Hit.Reset(); if (auto* C = Q.G.Get()) { C->SetWorldLocationAndRotation(At(Q.X, 17.35, Q.Z), FQuat::Identity); C->SetVisibility(true, true); } for (auto& C : Q.Rope) if (C.IsValid()) C->SetVisibility(true); } for (auto& Q : Pools) { Q.S = 0; Q.Hit.Reset(); }
	ChS = 0; ChT = ChV = 0; if (auto* C = Chand.Get()) { C->SetWorldLocationAndRotation(At(CHX, CHY, 0), FQuat::Identity); C->SetVisibility(true, true); } if (ChandC.IsValid()) ChandC->SetVisibility(true);
}
void AEmCruise::Breaks() { Brk.Reset(); for (int32 I = 0; I < Hung.Num(); I++) if (Hung[I].S == 0) for (double D : { -4.6, 4.6 }) Brk.Add({ FVector(Hung[I].X + D, 19.6, Hung[I].Z), FVector(.6, 1.6, .6), [this, I] { Creak(I); } }); }
void AEmCruise::Spawn()
{
	By.Reset(); Still_(); Recall(); for (auto& V : List(TEXT("FOES"))) { auto* E = Foe(Arr(V)); if (!E) continue; if (E->Spawn.As == TEXT("dummy")) { E->Set(EEm::Wait); E->Play("idle", 0, 0, .3f); } }
	auto* Gm = G(); for (FName N : { FName("rowen"), FName("captain") }) if (!Gm->Beaten.Contains(N)) { const auto& A = List(N == "rowen" ? TEXT("HALL_BOSS") : TEXT("LAST_BOSS")); FEmArr Q; Q.Add(MakeShared<FJsonValueString>(N.ToString())); for (int32 I = 0; I < 4; I++) Q.Add(MakeShared<FJsonValueNumber>(Num(A, I))); if (auto* E = Foe(Q)) E->Set(EEm::Wait); }
}
void AEmCruise::OnRouse(AEmFoe* E) { if (E->State != EEm::Wait || !E->Posed()) return; G()->Sound(TEXT("armor"), E, .9f, 1.2f); E->Set(EEm::Idle); E->Play("idle", .2f); E->Alert(false); E->Cooldown = .9f; }

// ---------------------------------------------------------------- current: off the ground nobody is struck, and those it runs in do not mind
bool AEmCruise::Shocked(AEmFighter* E, double Y) const { const double F = E->Feet().Z / 100; return F < Y + .3 && (E->Ground() || F < Y + .12); }
bool AEmCruise::Shock(AEmFighter* E, float Dmg, const FVector& Dir, const FVector& From) { if (E != P() && CastChecked<AEmFoe>(E)->D.Volt > 0) return false; return HurtBy(E, E == P() ? Dmg * P()->Tal("shock") : Dmg, Dir, From); }
bool AEmCruise::Dry(double X, double Z, double R) const { for (auto& D : DryAt) if (Hyp(X - D[0], Z - D[1]) < R) return true; return false; }
bool AEmCruise::Bad(const FVector& W) const { const FVector L = Here(W); for (auto& Q : Pools) if (Q.S && FMath::Abs(L.Y - Q.P.Y) < 1.2 && Hyp(L.X - Q.P.X, L.Z - Q.P.Z) < Q.R + .5) return true; return false; }
bool AEmCruise::Refuge(FVector& W) const { if (SurgeT < 0) return false; const FVector L = Here(P()->Feet()); double Best = 1e9; for (auto& D : DryAt) if (const double Q = Hyp(L.X - RX - D[0], L.Z - D[1]); Q < Best) { Best = Q; W = At(RX + D[0], FL, D[1]); } return true; }

// ---------------------------------------------------------------- wet floors, boats, the chandelier
void AEmCruise::Creak(int32 I) { auto& Q = Hung[I]; if (Q.S) return; Q.S = 1; Q.T = 0; const FVector W = At(Q.X, 18, Q.Z); PlaySnd(TEXT("gate"), W, 1.1f, 1.9f); PlaySnd(TEXT("door_heavy"), W, .8f, 1.6f); G()->Dust(W, 8, 1.4f); Breaks(); }
void AEmCruise::Drop() { if (ChS) return; ChS = 1; ChT = 0; const FVector W = At(CHX, CHY + 3, 0); PlaySnd(TEXT("gate"), W, 1.2f, 1.6f); PlaySnd(TEXT("parry"), W, .8f, .6f); G()->Sparks(W, FVector::UpVector, 24); G()->Circle(At(CHX, 7.2, 0), CHR, 1.7f, 1); }
void AEmCruise::Traps(float Dt)
{
	auto* Gm = G(); auto* Pr = P(); const FVector L = Here(Pr->Feet()); const int32 K0 = Power(); const bool bDay = Dawn(); auto Flat3 = [](const FVector& V) { return V.GetSafeNormal2D().IsZero() ? FVector(0, 1, 0) : V.GetSafeNormal2D(); };
	for (auto& Q : Pools)
	{
		const bool bNear = Q.Need <= K0 && !bDay && Hyp(Q.P.X - L.X, Q.P.Z - L.Z) < 30 && FMath::Abs(Q.P.Y - L.Y) < 6; if (!bNear) { if (Q.S) { Q.S = 0; } Q.I->SetScalarParameterValue(TEXT("Live"), 0); continue; }
		const float Tt = FMath::Fmod(T + Q.Ph, PERIOD), A = Tt - (PERIOD - LIVE - WARN); const int32 S = A < 0 ? 0 : A < WARN ? 1 : 2; const FVector W = At(Q.P.X, Q.P.Y + .1, Q.P.Z); auto Pt = [&](float R) { const float An = Rr(0, 6.28f), D = FMath::Sqrt(FMath::FRand()) * R; return At(Q.P.X + FMath::Cos(An) * D, Q.P.Y + .07, Q.P.Z + FMath::Sin(An) * D); };
		if (S != Q.S) { Q.S = S; if (S == 1) PlaySnd(TEXT("magic_cast"), W, .55f, 2.5f); if (S == 2) { Q.Hit.Reset(); PlaySnd(TEXT("fireball_hit"), W, .7f, 2.1f); PlaySnd(TEXT("parry"), W, .4f, .55f); Gm->Gleam(W + FVector(0, 0, 60), 30, 1100, LIVE, FLinearColor(.45f, .75f, 1)); for (int32 I = 0; I < 6; I++) Gm->Embers(Pt(Q.R * .92f), 3, .1f, 2.6f, Blue); } }
		Q.I->SetScalarParameterValue(TEXT("Live"), S == 2 ? Rr(1.1f, 1.7f) : S == 1 ? (.12f + .5f * A / WARN) * Rr(.5f, 1.2f) : FMath::FRand() < .02f ? .3f : 0);
		if (S == 1) { if (FMath::FRand() < Dt * 26) Gm->Sparks(W, FVector::UpVector, 2); if (bBeat && FMath::FRand() < .4f + A) Line(W, Pt(Q.R * (.3f + .6f * A)), .025f, .55f, .12f, .3f, true, .13f); }
		else if (S == 2) { if (bBeat) for (int32 I = 0; I < 4; I++) Line(Pt(Q.R * .4f), Pt(Q.R * .92f), .05f, 1.1f, .2f, .32f, true, .16f); for (auto* E : Bodies(W, Q.R + .4f)) if (!Q.Hit.Contains(E) && Shocked(E, Q.P.Y) && FVector::Dist2D(E->GetActorLocation(), W) < Q.R * 93) { const FVector D = Flat3(E->GetActorLocation() - W); if (Shock(E, 105, D, W)) { Q.Hit.Add(E); Gm->Sparks(E->Chest(), D, 10); E->Push = D * 4; if (E == Pr) UE_LOG(LogTemp, Display, TEXT("EMBER the wet floor strikes at (%.0f, %.1f, %.1f), hp %.0f"), Q.P.X, Q.P.Y, Q.P.Z, Pr->Hp); } } }
	}
	// ---- lifeboats: grit from the rope as one comes near, a crack, three quarters of a second
	for (int32 I = 0; I < Hung.Num(); I++)
	{
		auto& Q = Hung[I]; auto* C = Q.G.Get(); if (Q.S == 4 || !C) continue; const double D = Hyp(Q.X - L.X, Q.Z - L.Z); if (D > 45 && !Q.S) continue; const float Sd = Q.Z < 0 ? -1 : 1; FVector Pp = Here(C->GetComponentLocation());
		if (Q.S == 0) { C->SetWorldRotation(EmRot(FMath::Sin(T * .9f + Q.X) * .035f, 0, 0)); if (D < 14 && FMath::FRand() < Dt * 1.6f) { const FVector W = At(Q.X + (FMath::RandBool() ? -4.6 : 4.6), 18.6, Q.Z); Gm->Dust(W, 1, .1f); if (FMath::FRand() < .3f) PlaySnd(TEXT("door_heavy"), W, .22f, 2.1f); } if (Pr->Alive() && Gm->bPlay && FMath::Abs(L.X - Q.X) < 5.8 && FMath::Abs(L.Z - Q.Z) < 5.8 && FMath::Abs(L.Y - 14.4) < 1.2 && FMath::Abs(L.Z) > 19.8) Creak(I); }
		else if (Q.S == 1) { Q.T += Dt; C->SetWorldLocationAndRotation(At(Q.X + Rr(-.03f, .03f), 17.35, Q.Z), EmRot(0, 0, -.05f * FMath::Min(1.f, Q.T * 2))); if (Q.T > .78f) { Q.S = 2; Q.Vy = 2; Q.Hit.Reset(); for (auto& R : Q.Rope) if (R.IsValid()) R->SetVisibility(false); } }
		else if (Q.S == 2) { Q.Vy += 24 * Dt; Pp.Y -= Q.Vy * Dt; for (auto* E : Bodies(At(Q.X, 14.4, Q.Z), 7)) { const FVector F = Here(E->Feet()); if (!Q.Hit.Contains(E) && FMath::Abs(F.X - Q.X) < 6.9 && FMath::Abs(F.Z - Q.Z) < 2.5 && Pp.Y < F.Y + E->Height) { Q.Hit.Add(E); HurtBy(E, 190, FVector(0, -Sd, 0), At(Q.X, 18, Q.Z), true); if (E == Pr) UE_LOG(LogTemp, Display, TEXT("EMBER a lifeboat comes down on the pilgrim, hp %.0f"), Pr->Hp); } } if (Pp.Y < 14.5) { Pp.Y = 14.5; Q.S = 3; Q.T = 0; const FVector W = At(Q.X, 14.5, Q.Z); PlaySnd(TEXT("boss_slam"), W, 1.2f, .8f); PlaySnd(TEXT("gate"), W, 1, .6f); Pr->ShakeCam(D < 14 ? .8f : .25f); for (int32 K = 0; K < 4; K++) Gm->Dust(W + FVector(Rr(-600, 600), 0, 0), 6, 1.2f); } C->SetWorldLocation(At(Q.X, Pp.Y, Q.Z)); }
		else { Q.T += Dt; if (Q.T > .5f) { Q.Vz = FMath::Min(9.f, Q.Vz + 7 * Dt); Pp.Z += Sd * Q.Vz * Dt; if (FMath::Abs(Pp.Z) > 25.5) { Q.Fy += 20 * Dt; Pp.Y -= Q.Fy * Dt; } C->SetWorldLocationAndRotation(At(Pp.X, Pp.Y, Pp.Z), EmRot(Sd * FMath::Min(1.4f, (Q.T - .5f) * 1.2f), 0, 0)); if (Pp.Y < -.5) { Q.S = 4; C->SetVisibility(false, true); PlaySnd(TEXT("splash"), At(Q.X, 0, Pp.Z), 1.4f, .6f, 12); } } }
	}
	if (auto* C = Chand.Get(); C && ChS == 1) { ChT += Dt; C->SetWorldLocationAndRotation(At(CHX + Rr(-.04f, .04f), CHY, 0), EmRot(0, 0, FMath::Sin(ChT * 9) * .05f)); if (FMath::FRand() < Dt * 30) Gm->Sparks(At(CHX + Rr(-3, 3), CHY + 1, Rr(-3, 3)), -FVector::UpVector, 3); if (ChT > 1.45f) { ChS = 2; ChV = 3; if (ChandC.IsValid()) ChandC->SetVisibility(false); } }
	else if (C && ChS == 2)
	{
		ChV += 26 * Dt; FVector W = C->GetComponentLocation(); W.Z -= ChV * Dt * 100; C->SetWorldLocation(W); if (W.Z > 750) return; ChS = 3; C->SetVisibility(false, true); W = At(CHX, 7.3, 0); PlaySnd(TEXT("boss_slam"), W, 1.3f, .75f); PlaySnd(TEXT("stone_crumble"), W, 1.2f, 1.9f); PlaySnd(TEXT("parry"), W, 1, 1.7f); Pr->ShakeCam(1); Gm->Sparks(W + FVector(0, 0, 60), FVector::UpVector, 60, 1.4f); for (int32 I = 0; I < 6; I++) Gm->Dust(W + FVector(Rr(-300, 300), Rr(-300, 300), 0), 6, 1); FEmThrow O; O.S = .22f; O.R = 3.4f; O.Out = 4; O.Up = 3; O.F = 7.2f; ThrowStones(W + FVector(0, 0, 70), 60, O);
		for (auto* E : Bodies(W, CHR + 1)) { if (FVector::Dist2D(E->GetActorLocation(), W) > (CHR + E->Radius) * 100) continue; HurtBy(E, 165, Flat3(E->GetActorLocation() - W), W, true); if (E != Pr) if (auto* B = CastChecked<AEmFoe>(E); B->D.bBoss && B->Alive()) { B->Stun(); Gm->Toast(TEXT("샹들리에가 악장을 덮쳤다")); UE_LOG(LogTemp, Display, TEXT("EMBER the chandelier strikes the conductor")); } }
	}
}

// ---------------------------------------------------------------- blows of a special kind
bool AEmCruise::Act(FName N, AEmFoe* E, const FVector& Pt, float R)
{
	auto* Gm = G(); auto* Pr = P(); if (N == "arc") { const int32 C = E->Phase > 2 ? 5 : E->Phase > 1 || !E->D.bBoss ? 3 : 2; const float W = E->D.bBoss ? .42f : .3f; const FVector O = E->Feet() + EmDir(E->Yaw) * (E->Radius + .6f) * 100; PlaySnd(TEXT("magic_cast"), O, .9f, 1.7f); for (int32 I = 0; I < C; I++) Lash(O, E->Yaw + (I - (C - 1) / 2.f) * W, R, E->D.Dmg * .62f, E); return true; }
	if (N == "bolt") { Strike(Pr->Feet() + Pr->Vel * 35, E->D.Dmg, E, .95f); return true; }
	if (N == "storm") { Gm->Sound(TEXT("boss_roar"), E, .7f, 1.3f); for (int32 I = 0; I < int32(R); I++) Gm->Later.Add({ .2f + I * .42f, [this, I, Q = TWeakObjectPtr<AEmFoe>(E)] { auto* B = Q.Get(); if (!B || !B->Alive() || G()->Boss != B) return; FVector W = P()->Feet(); if (P()->State == EEm::Knock || P()->State == EEm::Rise) W.X += 340; else if (I % 2) W += FVector(Rr(-300, 300), Rr(-300, 300), 0); Strike(W, B->D.Dmg * .62f, B, .9f); } }); return true; }
	if (N == "surge") { SurgeT = 0; SurgeE = E; bSurgeHit = false; Gm->Toast(TEXT("갑판이 젖는다. 마른 곳으로")); Gm->Sound(TEXT("magic_cast"), E, 1.2f, .6f); for (auto& D : DryAt) Gm->Circle(At(RX + D[0], FL, D[1]), DR, 4.7f, 0); return true; }
	if (N == "wheel") { const FVector L = Here(Pr->Feet()); WheelT = -1.3f; WheelA = FMath::Atan2(L.X - RX, L.Z) + PI / 2; WheelD = FMath::RandBool() ? -1 : 1; WheelE = E; WheelCd = 0; PlaySnd(TEXT("magic_cast"), At(RX, FL, 0), 1.1f, .9f); return true; } return false;
}
// a line of current over the floor: drawn faintly first
void AEmCruise::Lash(const FVector& O, float Yaw, float Len, float Dmg, AEmFoe* By_) { FHitResult H; const FVector D = EmDir(Yaw), A = O + FVector(0, 0, 60); FCollisionQueryParams Q; Q.AddIgnoredActor(By_); const float L = GetWorld()->LineTraceSingleByObjectType(H, A, A + D * Len * 100, FCollisionObjectQueryParams(ECC_WorldStatic), Q) ? H.Distance : Len * 100; FEmArc E; E.A = O; E.B = O + D * L; E.T = -.8f; E.Dmg = Dmg; E.By = By_; Arc.Add(E); }
void AEmCruise::Strike(FVector W, float Dmg, AEmFoe* By_, float Wait) { W.Z = G()->Floor(W + FVector(0, 0, 50)); if (W.Z < -10000) return; G()->Circle(W, 1.35f, Wait + .1f, 1, FLinearColor(.9f, 3, 8)); PlaySnd(TEXT("magic_cast"), W, .6f, 2.2f); FEmArc E; E.A = W + FVector(0, 0, 1400); E.B = W; E.T = -Wait; E.Dmg = Dmg; E.By = By_; E.bSky = true; Arc.Add(E); }
void AEmCruise::Arcs(float Dt)
{
	auto* Gm = G(); for (auto& Q : Arc)
	{
		const float T0 = Q.T; Q.T += Dt; if (Q.T < 0) { if (Q.bSky) { if (FMath::FRand() < Dt * 40) Gm->Embers(Q.B, 1, .7f, 2, Blue); /* the charge creeps together over the floor */ if (bBeat) { const float A = Rr(0, 6.28f), R = Rr(70, 150), R1 = R * Rr(.1f, .4f), A1 = A + Rr(-.6f, .6f); Line(Q.B + FVector(FMath::Cos(A) * R, FMath::Sin(A) * R, 6), Q.B + FVector(FMath::Cos(A1) * R1, FMath::Sin(A1) * R1, 6), .02f, .7f, .12f, .25f, true, .14f); } } else Line(Q.A + FVector(0, 0, 7), Q.B + FVector(0, 0, 7), .016f, .28f + .35f * FMath::Clamp(1 + Q.T / .8f, 0.f, 1.f), .05f, .5f, true); continue; }
		if (T0 < 0) { const FVector W = Q.bSky ? Q.B : (Q.A + Q.B) / 2; PlaySnd(TEXT("fireball_hit"), W, .8f, 1.8f); PlaySnd(TEXT("parry"), W, .45f, .5f); Gm->Gleam(W + FVector(0, 0, 100), Q.bSky ? 70 : 45, 1500, .34f, FLinearColor(.5f, .78f, 1)); if (Q.bSky) { Splash(Q.B, 2.1f, bRich ? 9 : 5); Gm->Dust(Q.B, 4, .5f); Gm->Circle(Q.B, 1.5f, 2.2f, 2, FLinearColor(.8f, 2.6f, 7)); Gm->Circle(Q.B, 2.6f, .4f, 1, FLinearColor(1.2f, 3.6f, 9)); } else { const FVector D = Q.B - Q.A, Sd = FVector::CrossProduct(D.GetSafeNormal(), FVector::UpVector); for (float S = 60; S < D.Size(); S += 130) { const FVector O = Q.A + D.GetSafeNormal() * S + FVector(0, 0, 10); Line(O, O + Sd * Rr(-130, 130) + D.GetSafeNormal() * Rr(-40, 110), .035f, .9f, .16f, .3f, true, Rr(.16f, .36f)); Gm->Embers(O, 1, .1f, 2.4f, Blue); } Splash(Q.B, .9f, 5); } }
		if (Q.T >= .26f) { Q.bDead = true; continue; } const float Li = Q.T < .1f ? 1.5f : 1.5f * (1 - (Q.T - .1f) / .2f); if (Q.bSky) { Line(Q.A, Q.B, .15f, Li, .55f, 1.2f); Line(Q.A + FVector(60, -40, 0), Q.B, .06f, Li * .7f, .75f, .9f); } else { Line(Q.A + FVector(0, 0, 25), Q.B + FVector(0, 0, 12), .11f, Li, .2f, .55f, true); Line(Q.A + FVector(0, 0, 25), Q.B + FVector(0, 0, 12), .045f, Li * .8f, .38f, .8f, true); } if (Q.T > .2f) continue;
		auto Hit = [&](AEmFighter* E) { if (!E->Alive() || E == Q.By.Get() || Q.Hit.Contains(E) || FMath::Abs(E->Feet().Z - Q.B.Z) > 160) return; if (E != P()) { auto* O = CastChecked<AEmFoe>(E); if (O->D.bBoss || O->IsHidden() || O->State == EEm::Wait) return; } const FVector C = E->GetActorLocation(); double D; if (Q.bSky) D = FVector::Dist2D(C, Q.B) - 125; else { const FVector2D Ab(Q.B - Q.A), Ac(C - Q.A); const double K = FMath::Clamp((Ac | Ab) / FMath::Max(1., Ab.SizeSquared()), 0., 1.); D = (Ac - Ab * K).Size() - 32; if (!Shocked(E, Q.B.Z / 100)) return; } if (D > E->Radius * 100) return; if (Shock(E, Q.Dmg, (C - Q.A).GetSafeNormal2D(), Q.A)) Q.Hit.Add(E); }; Hit(P()); for (auto* E : TArray<AEmFoe*>(Gm->Foes)) Hit(E);
	}
	Arc.RemoveAll([](const FEmArc& Q) { return Q.bDead; });
}
// the whole deck, in three beats; the dry places are marked
void AEmCruise::Surge(float Dt)
{
	DeckF = FMath::Max(0.f, DeckF - Dt * 3.4f); if (SurgeT < 0) { DeckK = FMath::Max(0.f, DeckK - Dt * 2.5f); return; } auto* Gm = G(); auto* Pr = P(); auto* E = SurgeE.Get(); const float T0 = SurgeT; SurgeT += Dt; if (!E || !E->Alive() || SurgeT > 4.7f) { SurgeT = -1; return; } bool bLive = false; DeckK = FMath::Min(1.f, SurgeT / 2.1f) * Rr(.9f, 1); const FVector L = Here(Pr->Feet());
	for (int32 I = 0; I < 3; I++) { const float O = 2.3f + I * .95f; if (T0 < O - .42f && SurgeT >= O - .42f) E->Cue(); if (T0 < O && SurgeT >= O) { Gm->Sound(TEXT("fireball_hit"), Pr, 1, 1.5f); Gm->Gleam(At(L.X, FL + 2, L.Z), 70, 2200, .3f, FLinearColor(.45f, .75f, 1)); Pr->ShakeCam(.3f); bSurgeHit = false; DeckF = 1; } if (SurgeT >= O && SurgeT < O + .26f) bLive = true; }
	if (bBeat) for (int32 I = 0, N = bLive ? 13 : SurgeT < 2.3f ? 1 + int32(SurgeT * 1.4f) : 3; I < N; I++) { FVector2D Q(0, 0); for (int32 K = 0; K < 9; K++) { const float A = Rr(0, 6.28f), R = FMath::Sqrt(FMath::FRand()) * RR_; Q = FVector2D(FMath::Cos(A), FMath::Sin(A)) * R; if (!Dry(Q.X, Q.Y, DR)) break; } const float W = Rr(0, 6.28f); FVector2D E2 = Q + FVector2D(FMath::Cos(W), FMath::Sin(W)) * 2.4; if (Dry(E2.X, E2.Y, DR)) E2 = Q * .7 + E2 * .3; Line(At(RX + Q.X, FL + .07, Q.Y), At(RX + E2.X, FL + .07, E2.Y), bLive ? .06f : .022f, bLive ? 1.2f : .5f, .24f, .4f, true, bLive ? .2f : .15f); if (bLive && I < 4) Line(At(RX + Q.X, FL + .05, Q.Y), At(RX + Q.X + Rr(-.5f, .5f), FL + Rr(.8f, 1.9f), Q.Y + Rr(-.5f, .5f)), .035f, 1, .22f, .3f, false, .16f); }
	if (bLive && !bSurgeHit && Pr->Alive() && Shocked(Pr, FL) && Hyp(L.X - RX, L.Z) < RR_ + 2 && !Dry(L.X - RX, L.Z, DR + .1) && Shock(Pr, E->D.Dmg * .6f, FVector(0, 1, 0), E->Feet())) bSurgeHit = true;
}
// two spokes turn around the middle of the deck: walk with them or leap over
void AEmCruise::Wheel(float Dt)
{
	if (WheelT < -5) { DeckW = FMath::Max(0.f, DeckW - Dt * 3); return; } auto* Gm = G(); auto* Pr = P(); auto* E = WheelE.Get(); const float T0 = WheelT; WheelT += Dt; WheelCd -= Dt; if (!E || !E->Alive() || WheelT > 6.2f) { WheelT = -9; return; } const bool bLive = WheelT > 0; const FVector L = Here(Pr->Feet()); if (bLive) WheelA += WheelD * Dt * FMath::Min(.95f, .3f + WheelT * .3f); if (T0 < 0 && bLive) Gm->Sound(TEXT("fireball_hit"), Pr, 1, 1.3f); if (bLive && FMath::FRand() < Dt * 6) Gm->Sound(TEXT("magic_cast"), Pr, .4f, 2.4f); if (bLive && FMath::FRand() < Dt * 12) Gm->Gleam(At(RX, FL + 1.5, 0), 38, 1600, .15f, FLinearColor(.45f, .75f, 1));
	for (float S : { 0.f, PI }) { const double A = WheelA + S, Sa = FMath::Sin(A), Ca = FMath::Cos(A); const FVector O = At(RX, FL + .3, 0), Tp = At(RX + Sa * (RR_ + .6), FL + .3, Ca * (RR_ + .6)); DeckW = bLive ? FMath::Min(1.f, DeckW + Dt * 5) : .16f * Rr(.7f, 1); Line(O, Tp, bLive ? .1f : .018f, bLive ? 1.35f : .5f, bLive ? .2f : .06f, .6f, true); if (bLive) { Line(O, Tp, .04f, 1, .42f, .9f, true); if (bBeat) { for (int32 I = 0; I < (bRich ? 3 : 1); I++) { const FVector Q = FMath::Lerp(O, Tp, double(Rr(.08f, 1))); Line(Q, Q + FVector(Rr(-110, 110), Rr(-110, 110), -26), .03f, .9f, .16f, .28f, true, .18f); } Line(O, O + FVector(Rr(-60, 60), Rr(-60, 60), Rr(20, 170)), .035f, 1, .2f, .3f, false, .14f); Gm->Embers(FMath::Lerp(O, Tp, double(FMath::FRand())), 1, .1f, 2.2f, Blue); } } if (!bLive || WheelCd > 0 || !Pr->Alive() || L.Y > FL + .55) continue; const double Dx = L.X - RX, Al = Dx * Sa + L.Z * Ca, Off = FMath::Abs(Dx * Ca - L.Z * Sa); if (Al > .3 && Al < RR_ + .6 && Off < .3 + Pr->Radius && (Pr->Ground() || L.Y < FL + .3) && Shock(Pr, E->D.Dmg * .58f, FVector(Ca * WheelD, -Sa * WheelD, 0), At(RX, FL, 0))) WheelCd = .9f; }
}
// rings of current round the two fights
void AEmCruise::Fence()
{
	auto* Gm = G(); auto* E = Gm->Boss; if (!E) return; const bool bCap = E->D.Type == TEXT("captain"); if (!bCap) { if (bBeat) for (double Z : { -6., 6. }) Line(At(62.6, 7.2 + Rr(.1f, 2.6f), Z - 1.6), At(62.6, 7.2 + Rr(.1f, 2.6f), Z + 1.6), .04f, .8f, .22f, .4f, false, .16f); return; }
	const int32 N = 22; const double R = RR_ + .35; if (bBeat) for (int32 I = 0; I < N; I++) if (FMath::FRand() < .2f) { const double A = I * 6.2832 / N, B = (I + 1) * 6.2832 / N, H = FL + Rr(.1f, 1.5f); Line(At(RX + FMath::Sin(A) * R, H, FMath::Cos(A) * R), At(RX + FMath::Sin(B) * R, H, FMath::Cos(B) * R), .028f, .55f, .3f, .7f, false, Rr(.16f, .4f)); }
	for (AEmFighter* F : { static_cast<AEmFighter*>(P()), static_cast<AEmFighter*>(E) }) { const FVector C = F->GetActorLocation(), L = Here(C); const double Dx = L.X - RX, D = Hyp(Dx, L.Z), M = RR_ - F->Radius; if (D > M && D < RR_ + 6 && FMath::Abs(Here(F->Feet()).Y - FL) < 4) { FVector W = At(RX + Dx / D * M, 0, L.Z / D * M); W.Z = C.Z; F->SetActorLocation(W); } }
}
void AEmCruise::Won(FName Who)
{
	auto* Gm = G(); Arc.Reset(); Bolts.Reset(); SurgeT = -1; WheelT = -9; if (Who == TEXT("rowen")) { Gm->Later.Add({ 5, [Gm] { Gm->Toast(TEXT("무대 뒤로 가는 길이 비었다")); } }); return; } Gm->Later.Add({ 7.2f, [this] { Morning(); } });
}

// ---------------------------------------------------------------- frame
void AEmCruise::Folk(float Dt)
{
	auto* Gm = G(); auto* Pr = P(); const FVector L = Here(Pr->Feet()); const bool bLive = Gm->bPlay && Pr->Alive(); Arcs(Dt); Surge(Dt); Wheel(Dt); for (auto* E : TArray<AEmFoe*>(Gm->Foes))
	{
		if (!E->Alive() || E->bGone) continue; const FVector F = Here(E->Feet()); if (F.Y < -1 && !Inside(F.X, F.Z)) { FEmBlow B; B.Dir = FVector::UpVector; E->Die(B); E->bGone = true; E->SetActorHiddenInGame(true); E->GetCharacterMovement()->DisableMovement(); PlaySnd(TEXT("splash"), At(F.X, 0, F.Z), 1.2f, .8f); continue; }
		if (E->Spawn.As == TEXT("dummy") && E->State == EEm::Wait) { const double D = Hyp(F.X - L.X, F.Z - L.Z); float& Q = Back.FindOrAdd(E); Q = bLive && FMath::Abs(F.Y - L.Y) < 1.5 && D < 7 && FMath::Abs(Pr->AngleTo(E->GetActorLocation())) > 1.75f && !Gm->OnScreen(E) ? Q + Dt : FMath::Max(0.f, Q - Dt); if (Q > .4f || (bLive && FMath::Abs(F.Y - L.Y) < 1.5 && D < 1.1)) OnRouse(E); }
		if (E->D.Volt > 0 && E->State != EEm::Stun && FVector::DistSquared(E->GetActorLocation(), Pr->GetActorLocation()) < 1.6e7) { E->Glow(FLinearColor(.2f, .55f, 1), E->D.Volt * Rr(.7f, 1.2f)); if (E->Phase > 1 && FMath::FRand() < Dt * 7) Line(E->Chest(Rr(.3f, 1)), E->Feet() + FVector(Rr(-100, 100), Rr(-100, 100), 0), .025f, .8f, .18f, .3f, false, .2f); if (E->D.bBoss && bBeat && FMath::FRand() < .4f) { FVector A, B; E->Tip(A, B); Line(A, B, .014f, .9f, .07f, .16f, false, .13f); } }
		if (E->D.Type == TEXT("rowen")) { if (E->State == EEm::Wait && bLive && L.Y < 9 && L.Y > 6.5 && L.X > 66 && L.X < 87 && FMath::Abs(L.Z) < 16) Gm->StartBoss(E); if (E->Phase > 1 && !bDropped) { bDropped = true; Drop(); } }
		if (E->D.Type == TEXT("captain") && E->State == EEm::Wait && bLive && FMath::Abs(L.Y - FL) < 1 && Hyp(L.X - RX, L.Z) < RR_ - 1.5) { const bool bSeen = Gm->Known.Contains(E->D.Type); Gm->StartBoss(E); E->Play("staff", .3f, bSeen ? 1.1f : .5f); }
	}
}
