// What hurts in the cradle besides the mountain's own breath, who hides where and how he is found out, those who burst, those who throw fire, and Hakon.
#include "EmberCradle.h"
#include "EmberMelt.h"
#include "EmberDrake.h"
#include "EmberFolk.h"
#include "EmberFx.h"
#include "EmberGameMode.h"
#include "EmberPilgrim.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

static float Rr(float A, float B) { return FMath::FRandRange(A, B); }
static float Cl(float X, float A = 0, float B = 1) { return FMath::Clamp(X, A, B); }
static const FLinearColor Ember_(1, .4f, .08f); static constexpr double FL = -3, LV2 = 8.2, TIDE = -2.35;
static double Near2(const FVector& L, double X, double Z) { return FMath::Sqrt(FMath::Square(L.X - X) + FMath::Square(L.Z - Z)); }

// ---------------------------------------------------------------- laid once
void AEmCradle::Laid()
{
	auto Own = [&](const TCHAR* Mesh, const TCHAR* Mat) { auto* C = NewObject<UStaticMeshComponent>(this); C->SetupAttachment(RootComponent); C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"), Mesh, Mesh))); C->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Emberfall/Mat/%s.%s"), Mat, Mat))); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(false); C->SetCanEverAffectNavigation(false); C->RegisterComponent(); return C; };
	{ int32 I = 50; for (auto& V_ : List(TEXT("JETS"))) { const auto O = V_->AsObject(); FEmJet Q; Q.Z = O->GetNumberField(TEXT("z")); Q.Y = O->GetNumberField(TEXT("y")); Q.X0 = O->GetNumberField(TEXT("x0")); Q.X1 = O->GetNumberField(TEXT("x1")); Q.T = O->GetNumberField(TEXT("T")); Q.On = O->GetNumberField(TEXT("on")); Q.Ph = O->GetNumberField(TEXT("ph")); Piece(TEXT("c_nozzle"), nullptr, At(Q.X0, Q.Y + 1, Q.Z)); Q.P = Plume(At(Q.X0 + .4, Q.Y + 1, Q.Z), FVector((Q.X1 - Q.X0 - .8) * 100, 0, 35), .62f, I++, true); auto* C = Own(TEXT("Plane"), TEXT("M_scorch")); C->SetWorldLocation(At((Q.X0 + Q.X1) / 2 + .2, Q.Y + .02, Q.Z)); C->SetWorldScale3D(FVector(Q.X1 - Q.X0 - .3, .9, 1)); Jets.Add(Q); } }
	{ int32 I = 0; for (auto& V_ : List(TEXT("STAL"))) { const auto& A = Arr(V_); FEmTooth Q; Q.P = FVector(Num(A, 0), Num(A, 1), Num(A, 2)); FHitResult H; const bool b = GetWorld()->LineTraceSingleByObjectType(H, At(Q.P.X, Q.P.Y + .6, Q.P.Z), At(Q.P.X, Q.P.Y + 12, Q.P.Z), FCollisionObjectQueryParams(ECC_WorldStatic)); Q.Top = Q.P.Y + (b ? FMath::Min(6.4, H.Distance / 100. + .6) : 5.4); Q.M = Piece(*FString::Printf(TEXT("c_stal_%d"), I++), nullptr, At(Q.P.X, Q.Top + .1, Q.P.Z)); Teeth.Add(Q); } }
	{ const auto B = J->GetObjectField(TEXT("BOULDER")); const auto F = Nums(B, TEXT("from")), Pt = Nums(B, TEXT("plate")); Rock = Piece(TEXT("c_boulder"), nullptr, At(F[0], F[1], F[2])); RockPlate = Piece(TEXT("c_plate"), nullptr, At(Pt[0], Pt[1] + .02, Pt[2]), EmRot(.06f, .12f, 0)); for (auto& V_ : B->GetArrayField(TEXT("path"))) RockWay.Add(FVector2D(Num(Arr(V_), 0), Num(Arr(V_), 1))); const auto W = B->GetObjectField(TEXT("wall")); const double X = W->GetNumberField(TEXT("x")), Y_ = W->GetNumberField(TEXT("y")), Z = W->GetNumberField(TEXT("z")), Wd = W->GetNumberField(TEXT("w")), Hi = W->GetNumberField(TEXT("h")); WallM = Piece(TEXT("c_wall"), nullptr, At(X, Y_ + Hi / 2, Z)); WallS = Box(X - Wd / 2 - .1, X + Wd / 2 + .1, Z - .25, Z + .25, Y_ - .3, Y_ + Hi); }
	for (auto& V_ : List(TEXT("FOES"))) { const auto& A = Arr(V_); FString As, Id; if (!A.IsValidIndex(5) || !A[5]->AsObject()->TryGetStringField(TEXT("as"), As) || As != TEXT("glass")) continue; FEmGlass Q; Q.Id = *A[5]->AsObject()->GetStringField(TEXT("id")); Q.P = FVector(Num(A, 1), Num(A, 2), Num(A, 3)); Q.Yaw = Num(A, 4); Q.M = Piece(TEXT("c_glass"), nullptr, At(Q.P.X, Q.P.Y + 1.24, Q.P.Z), EmRot(0, Q.Yaw + .2f, 0)); Q.B = Box(Q.P.X - .5, Q.P.X + .5, Q.P.Z - .45, Q.P.Z + .45, Q.P.Y, Q.P.Y + 2.4); Glass.Add(Q); }
	// curtains of fire before the ways out, only while one of the two masters fights
	auto Hang = [&](const TCHAR* Who, double X0, double Z0, double X1, double Z1, double Y_) { FVeil Q; Q.Who = Who; const FVector A = At(X0, Y_, Z0), B = At(X1, Y_, Z1), D = (B - A).GetSafeNormal(); auto* C = Own(TEXT("Plane"), TEXT("M_veil")); C->SetWorldLocationAndRotation((A + B) / 2 + FVector(0, 0, 170), FRotationMatrix::MakeFromXZ(D, FVector(D.Y, -D.X, 0)).Rotator()); C->SetWorldScale3D(FVector(FVector::Dist(A, B) / 100 + .3, 3.4, 1)); C->SetVisibility(false); Q.C = C; Q.M = C->CreateDynamicMaterialInstance(0); const double L = FVector::Dist(A, B) / 200 + .2; auto* S = Box(-L, L, -.15, .15, 0, 4); S->SetWorldLocationAndRotation((A + B) / 2 + FVector(0, 0, 200), D.Rotation()); On(S, false); Q.S = S; Veil.Add(Q); };
	Hang(TEXT("hakon"), -1.6, -17.7, 1.6, -17.7, 9); Hang(TEXT("hakon"), -13, -22.6, -13, -20.2, 9); Hang(TEXT("hakon"), 13, -21.6, 13, -19.2, 9); Hang(TEXT("askara"), -12.9, 10.7, -10.7, 12.9, -3);
}
// what a blow can break besides masonry
void AEmCradle::Breaks()
{
	Brk.Reset(); for (int32 I = 0; I < Glass.Num(); I++) if (Glass[I].bWhole) Brk.Add({ Glass[I].P + FVector(0, 1.2, 0), FVector(.75, 1.4, .75), [this, I] { Shatter(Glass[I], true); } }); if (bEgg) if (auto* E = By.FindRef(TEXT("e0")).Get()) if (E->Alive() && E->IsHidden()) { const auto& A = Arr(List(TEXT("EGGS"))[0]); Brk.Add({ FVector(Num(A, 0), Num(A, 1) + .6, Num(A, 2)), FVector(.7, .8, .7), [this] { Hatch(true); } }); }
	for (int32 I = 0; I < Casts.Num(); I++) if (Casts[I].bWhole) Brk.Add({ Casts[I].P + FVector(0, .6, 0), FVector(.45, .8, .45), [this, I] { Crumble(I); } }); if (!Has(TEXT("quench")) && DouseT < 0) { const auto Q = J->GetObjectField(TEXT("QUENCH")); for (auto& V_ : Q->GetArrayField(TEXT("posts"))) Brk.Add({ FVector(Num(Arr(V_), 0), Q->GetNumberField(TEXT("y")) + 1.3, Num(Arr(V_), 1)), FVector(.45, 1.5, .45), [this] { Douse(); } }); }
}
void AEmCradle::Crumble(int32 I)
{
	auto& C = Casts[I]; if (!C.bWhole) return; C.bWhole = false; if (C.A.IsValid()) { Still.Remove(C.A.Get()); C.A->SetActorHiddenInGame(true); } if (C.C.IsValid()) C.C->SetCollisionEnabled(ECollisionEnabled::NoCollision); const FVector W = At(C.P.X, C.P.Y + .6, C.P.Z); G()->Dust(W, 22, .7f); G()->Bone(W, FVector::UpVector, 16); PlaySnd(TEXT("stone_crumble"), W, .8f, 1.6f); if (I == 3 && !Has(TEXT("cast"))) { Mark(TEXT("cast")); G()->Give("stone", NAME_None); } Breaks();
}

// ---------------------------------------------------------------- traps
void AEmCradle::Unwall()
{
	if (Has(TEXT("boulder"))) return; Mark(TEXT("boulder")); WallM->SetVisibility(false); On(WallS.Get(), false); const auto W = J->GetObjectField(TEXT("BOULDER"))->GetObjectField(TEXT("wall")); const double X = W->GetNumberField(TEXT("x")), Y_ = W->GetNumberField(TEXT("y")), Z = W->GetNumberField(TEXT("z")); const FVector C = At(X, Y_ + 1.5, Z); G()->Dust(C, 30, 1.6f); PlaySnd(TEXT("stone_crumble"), C, 1.3f, .75f); PlaySnd(TEXT("boss_slam"), C, .9f, .9f); P()->ShakeCam(.6f); FEmThrow O; O.S = .4f; O.R = 1.1f; O.Out = 1.6f; O.Up = 2; O.F = Y_; O.Dir = FVector2D(0, -4); ThrowStones(C, 40, O); G()->Later.Add({ .9f, [this] { G()->Toast(TEXT("무너진 벽 너머에서 따뜻한 빛이 샌다")); } });
}
void AEmCradle::Traps(float Dt)
{
	auto* Gm = G(); auto* Pr = P(); const FVector L = Here(Pr->Feet());
	// ---- jets: .7 s of hissing, then the flame
	for (auto& Q : Jets)
	{
		const double Mx = (Q.X0 + Q.X1) / 2; const bool bN = Near2(L, Mx, Q.Z) < 24 && FMath::Abs(L.Y - Q.Y) < 7; const float U = FMath::Fmod(T + Q.Ph, Q.T), K_ = U - (Q.T - Q.On); const int32 S = K_ < -.7f ? 0 : K_ < 0 ? 1 : 2; ShowPlume(Q.P, bN && S == 2 ? Cl(K_ * 9) * Cl((Q.On - K_) * 5) : 0); if (!bN) { Q.S = S; continue; } const FVector A = At(Q.X0 + .5, Q.Y + 1, Q.Z);
		if (S != Q.S) { if (S == 1) PlaySnd(TEXT("magic_cast"), A, .4f, 2.2f); if (S == 2) { Q.Hit.Reset(); PlaySnd(TEXT("fireball_hit"), A, .7f, 1.05f); Gm->Gleam(At(Mx, Q.Y + 1.2, Q.Z), 34, 1000, .95f); } Q.S = S; } if (S == 1 && FMath::FRand() < Dt * 30) Gm->Embers(A, 2, .1f, 1);
		if (S == 2) { Gm->Embers(At(Rr(Q.X0 + 1, Q.X1), Q.Y + Rr(.6f, 1.5f), Q.Z), 1, .2f, 1.4f); const double End = Q.X0 + .8 + (Q.X1 - Q.X0 - 1) * Cl(K_ * 6); for (auto* E : Bodies(At(Mx, Q.Y, Q.Z), 7)) { const FVector F = Here(E->Feet()); if (Q.Hit.Contains(E) || F.X > End || F.X < Q.X0 || FMath::Abs(F.Z - Q.Z) > .46 + E->Radius * .6 || F.Y > Q.Y + 1.35 || F.Y + E->Height < Q.Y + .6) continue; const float D = F.Z < Q.Z ? -1 : 1; if (HurtBy(E, 85, FVector(.4, D, 0).GetSafeNormal(), A, false, true)) { Q.Hit.Add(E); E->Push = FVector(1, D * 5, 0); } } }
	}
	// ---- teeth of the ceiling: grit, a crack, half a second
	for (auto& Q : Teeth)
	{
		if (Q.S == 3 || Near2(L, Q.P.X, Q.P.Z) > 20 || FMath::Abs(L.Y - Q.P.Y) > 7) continue; const FVector A = At(Q.P.X, Q.P.Y, Q.P.Z); auto Grit = [&](float R, float Up_) { AEmFx::FBit B; B.P = At(Q.P.X + Rr(-R, R), Q.Top - Up_, Q.P.Z + Rr(-R, R)); B.V = FVector::ZeroVector; B.Life = 1; B.Size = 2; B.Grav = 900; B.C = FLinearColor(.2f, .18f, .17f); Gm->Fx->Add(1, B); };
		if (Q.S == 0) { if (Near2(L, Q.P.X, Q.P.Z) < 8 && FMath::FRand() < Dt * .7f) Grit(.2f, 1.3f); for (auto* E : Bodies(A, 1.05f)) if (E->Ground() && FVector::Dist2D(E->GetActorLocation(), A) < 105) { Q.S = 1; Q.T = 0; PlaySnd(TEXT("hit_stone"), At(Q.P.X, Q.Top - 1, Q.P.Z), 1, 1.7f); PlaySnd(TEXT("stone_crumble"), A, .6f, 1.8f); Gm->Dust(At(Q.P.X, Q.Top - .6, Q.P.Z), 8, .6f); Gm->Circle(A, .8f, .8f, 3); break; } }
		else if (Q.S == 1) { Q.T += Dt; Q.M->SetWorldLocation(At(Q.P.X + Rr(-.015f, .015f), Q.Top + .1, Q.P.Z)); if (FMath::FRand() < Dt * 40) Grit(.3f, 1); if (Q.T > .52f) { Q.S = 2; Q.V = 5; Q.T = 0; Q.Hit.Reset(); } }
		else { Q.V += 28 * Dt; Q.T += Q.V * Dt; const double Y_ = Q.Top + .1 - Q.T, Tip = Y_ - 1.7; Q.M->SetWorldLocation(At(Q.P.X, Y_, Q.P.Z)); for (auto* E : Bodies(A, .8f)) if (!Q.Hit.Contains(E) && Tip < Here(E->Feet()).Y + E->Height && FVector::Dist2D(E->GetActorLocation(), A) < 50 + E->Radius * 100) { Q.Hit.Add(E); HurtBy(E, 95, (E->GetActorLocation() - A + FVector(1, 0, 0)).GetSafeNormal2D(), At(Q.P.X, Q.P.Y + 3, Q.P.Z)); } if (Tip < Q.P.Y) { Q.S = 3; Q.M->SetVisibility(false); PlaySnd(TEXT("stone_crumble"), A, 1, 1.25f); Gm->Dust(A, 14, .9f); Pr->ShakeCam(Near2(L, Q.P.X, Q.P.Z) < 6 ? .35f : .1f); FEmThrow O; O.S = .22f; O.R = .4f; O.Out = 2.6f; O.Up = 2.4f; O.F = Q.P.Y; ThrowStones(A + FVector(0, 0, 50), 14, O); } }
	}
	// ---- the boulder
	{
		const auto B = J->GetObjectField(TEXT("BOULDER")); const auto Pt = Nums(B, TEXT("plate")), F0 = Nums(B, TEXT("from")); const double R = B->GetNumberField(TEXT("r")); const FVector A = At(Pt[0], Pt[1], Pt[2]);
		if (RockS == 0) for (auto* E : Bodies(A, Pt[3])) if (E->Ground() && FMath::Abs(E->Feet().Z - A.Z) < 70 && FVector::Dist2D(E->GetActorLocation(), A) < Pt[3] * 100) { RockS = 1; RockT = 0; PlaySnd(TEXT("gate"), A, .8f, 1.7f); PlaySnd(TEXT("ui_click"), A, .7f, .5f); Gm->Dust(A, 5, .5f); Gm->Later.Add({ .25f, [this, W = At(F0[0], F0[1], F0[2])] { PlaySnd(TEXT("stone_crumble"), W, 1.3f, .5f, 9); P()->ShakeCam(.3f); } }); break; }
		{ FVector W = RockPlate->GetComponentLocation(); W.Z = FMath::FInterpTo(W.Z, A.Z + (RockS == 0 ? 2 : -5), Dt, 14); RockPlate->SetWorldLocation(W); }
		if (RockS == 1) { RockT += Dt; Rock->SetWorldLocation(At(F0[0], F0[1] + Rr(-.02f, .02f), F0[2])); if (RockT > 1) { RockS = 2; RockI = 1; RockV = 1.5f; RockVy = 0; RockHit.Reset(); } }
		else if (RockS == 2)
		{
			RockV = FMath::Min(8.4f, RockV + Dt * 5); double Left = RockV * Dt; FVector C = Here(Rock->GetComponentLocation()); while (Left > 0 && RockI < RockWay.Num()) { const FVector2D D = RockWay[RockI] - FVector2D(C.X, C.Z); const double Ln = D.Size(); if (Ln < Left) { C.X = RockWay[RockI].X; C.Z = RockWay[RockI].Y; Left -= Ln; RockI++; } else { RockD = D / Ln; C.X += RockD.X * Left; C.Z += RockD.Y * Left; Left = 0; } }
			const double Fl = Gm->Floor(At(C.X, C.Y - R + .4, C.Z)) / 100; RockVy -= 18 * Dt; C.Y += RockVy * Dt; if (C.Y < Fl + R) { if (RockVy < -4) { PlaySnd(TEXT("boss_slam"), At(C.X, Fl, C.Z), .6f, 1.2f); Pr->ShakeCam(.3f); } C.Y = Fl + R; RockVy = 0; } Rock->SetWorldLocationAndRotation(At(C.X, C.Y, C.Z), FQuat(FVector(RockD.Y, -RockD.X, 0), -RockV * Dt / R) * Rock->GetComponentQuat()); const double Far = Near2(L, C.X, C.Z);
			if ((RockSn -= Dt) < 0) { RockSn = .24f; PlaySnd(TEXT("stone_crumble"), At(C.X, C.Y, C.Z), .75f, .55f, 5); Pr->ShakeCam(FMath::Max(0., .34 - Far * .03)); Gm->Dust(At(C.X, Fl, C.Z), 3, .7f); } const FVector Dw(RockD.X, RockD.Y, 0);
			for (auto* E : Bodies(At(C.X, Fl, C.Z), 1.8f)) { const FVector F = Here(E->Feet()); if (RockHit.Contains(E) || Near2(F, C.X, C.Z) > R * .92 + E->Radius || F.Y > Fl + R * 1.5) continue; RockHit.Add(E); const float Sd = (F.X - C.X) * RockD.Y - (F.Z - C.Z) * RockD.X < 0 ? -1 : 1; if (HurtBy(E, 150, Dw, At(C.X, Fl, C.Z), true)) E->Push = FVector(RockD.Y * Sd * 7 + RockD.X * 4, -RockD.X * Sd * 7 + RockD.Y * 4, 0); }
			const auto W = B->GetObjectField(TEXT("wall")); const bool bW = !Has(TEXT("boulder")) && C.Z < W->GetNumberField(TEXT("z")) + R + .3 && FMath::Abs(C.X - W->GetNumberField(TEXT("x"))) < 1.6; if (bW || RockI >= RockWay.Num()) { RockS = 3; Rock->SetVisibility(false); if (bW) Unwall(); const FVector Q = At(C.X, C.Y, C.Z); PlaySnd(TEXT("stone_crumble"), Q, 1.2f, .9f); Gm->Dust(Q, 16, 1.2f); FEmThrow O; O.S = .4f; O.R = .9f; O.Out = 3; O.Up = 3; O.F = Fl; ThrowStones(Q, 26, O); }
		}
	}
	// ---- walls that breathe
	for (auto& V_ : List(TEXT("LEAKS"))) { const auto& A = Arr(V_); const double X = Num(A, 0), Y_ = Num(A, 1), Z = Num(A, 2); const bool bFar = X < -20; if (!Has(bFar ? TEXT("boulder") : TEXT("valve")) && Near2(L, X, Z) < 13 && FMath::Abs(L.Y - Y_) < 7 && FMath::FRand() < Dt * 9) Steam(At(X + Rr(-.7f, .7f), Y_ + Rr(0, 1.6f), Z), FVector(Rr(-.1f, .1f), bFar ? Rr(.5f, 1) : Rr(-1, -.5f), Rr(.3f, .7f)), Rr(.15f, .3f), Rr(1, 2), .25f); }
}

// ---------------------------------------------------------------- everybody at his place. Whoever stands where the lava still is comes later
int32 AEmCradle::Need(const FEmArr& A) const { double Lv = 0; if (A.IsValidIndex(5) && A[5]->AsObject()->TryGetNumberField(TEXT("lv"), Lv)) return Lv; const double H = Num(A, 2); return H < 5 ? 3 : H < 12 ? 2 : H < 20 ? 1 : 0; }
void AEmCradle::Spawn()
{
	By.Reset(); Kin.Reset(); Lane.Reset(); Burn.Reset(); for (auto& Q : Lobbed) { if (Q.M.IsValid()) Q.M->DestroyComponent(); if (Q.L.IsValid()) Q.L->DestroyComponent(); } Lobbed.Reset(); Tide = 0; TideY = -9; TideM->SetVisibility(false); if (Flood.IsValid()) Flood->Destroy(); Flood = nullptr; if (FloodT >= 0 || EbbT >= 0) Set("Lv", EmLV[K]); if (HotEbb > 0) Hot = .001f; FloodT = EbbT = -1; WhiteT = 12; for (auto& Q : V) Q.On = 0; if (Shade.IsValid()) Shade->Destroy(); Shade = nullptr; if (Quiet.IsValid()) Quiet->Destroy(); Quiet = nullptr; for (auto& Q : Pl) if (Q.bFire && Q.bBusy) { Q.bBusy = false; Q.Ax = FVector::ZeroVector; if (Q.C.IsValid()) Q.C->SetVisibility(false); }
	for (auto& Q : Glass) { Q.bWhole = true; Q.Back = 0; Q.M->SetVisibility(true); On(Q.B.Get(), true); } bEgg = true; EggT = 0; Eggs[0]->SetVisibility(true); for (auto& Q : Teeth) { Q.S = 0; Q.M->SetVisibility(true); Q.M->SetWorldLocation(At(Q.P.X, Q.Top + .1, Q.P.Z)); } RockS = 0; Rock->SetVisibility(true); { const auto F = Nums(J->GetObjectField(TEXT("BOULDER")), TEXT("from")); Rock->SetWorldLocationAndRotation(At(F[0], F[1], F[2]), FQuat::Identity); } Recall();
	const int32 N = Sunk(); for (auto& V_ : List(TEXT("FOES"))) if (Need(Arr(V_)) <= N) One(Arr(V_)); auto* Gm = G(); if (N >= 2 && !Gm->Beaten.Contains(TEXT("hakon"))) Boss("hakon"); if (N >= 3) { if (Gm->Beaten.Contains(TEXT("askara"))) Bed(Has(TEXT("ember"))); else Boss("askara"); } Breaks();
}
void AEmCradle::Boss(FName Who)
{
	if (auto* E = By.FindRef(Who).Get()) if (E->Alive()) return; const auto& A = List(Who == "hakon" ? TEXT("HAKON_AT") : TEXT("BOSS4_AT")); FEmArr Q; Q.Add(MakeShared<FJsonValueString>(Who.ToString())); for (int32 I = 0; I < 4; I++) Q.Add(MakeShared<FJsonValueNumber>(Num(A, I))); if (auto* E = Foe(Q)) { E->Set(EEm::Wait); UE_LOG(LogTemp, Display, TEXT("EMBER %s waits"), *E->D.Name); }
}
static const TPair<FName, float>& KneelOf(FName Id) { static const TPair<FName, float> Po[] = { { "rise", .62f }, { "zrise", 2.35f }, { "rise", .86f } }; return Po[Id == TEXT("h1") ? 0 : Id == TEXT("h2") ? 1 : 2]; }
void AEmCradle::One(const FEmArr& A)
{
	FString Sa; if (A.IsValidIndex(5)) A[5]->AsObject()->TryGetStringField(TEXT("as"), Sa); if (Sa == TEXT("lava") && Sunk() != 2) return; auto* E = Foe(A); if (!E) return; const FName As = E->Spawn.As; auto* M = E->GetCharacterMovement(); auto& Q = Kin.FindOrAdd(E); Q.Ph = Rr(0, 6); M->bCanWalkOffLedges = false;
	if (As == TEXT("cast")) { const auto& K_ = KneelOf(E->Spawn.Id); E->Set(EEm::Wait); E->Play(K_.Key, 0, 0, K_.Value); } else if (As == TEXT("demo")) { E->Set(EEm::Wait); E->Hp = 60; } else if (As == TEXT("suit")) { E->Set(EEm::Wait); E->Play("idle", 0, 0, .3f); } else if (As == TEXT("glass") || As == TEXT("egg")) { E->Set(EEm::Wait); E->SetActorHiddenInGame(true); M->SetMovementMode(MOVE_None); }
	else if (As == TEXT("lava")) { E->Set(EEm::Wait); E->SetActorHiddenInGame(true); M->SetMovementMode(MOVE_None); FVector W = E->GetActorLocation(); W.Z = (LV2 - .8 + E->Height / 2) * 100; E->SetActorLocation(W); } else if (As == TEXT("buried")) { Q.Bury = .16f; E->GetMesh()->AddRelativeLocation(FVector(0, 0, -16)); }
}
void AEmCradle::Drained(int32 N)
{
	for (auto* E : TArray<AEmFoe*>(G()->Foes)) if (N > 2 && E->Spawn.As == TEXT("lava") && E->IsHidden()) { E->Hp = 0; E->bGone = true; } for (auto& V_ : List(TEXT("FOES"))) if (Need(Arr(V_)) == N) One(Arr(V_)); if (N == 2) Boss("hakon"); if (N == 3) Boss("askara"); Breaks();
}

// ---------------------------------------------------------------- ambushes
void AEmCradle::OnRouse(AEmFoe* E)
{
	if (E->State != EEm::Wait || !E->Posed()) return; PlaySnd(TEXT("stone_crumble"), E->Feet(), .9f, 1.6f); G()->Dust(E->Chest(), 14, .6f); G()->Embers(E->Chest(), 14, .4f, 1.4f); if (E->Spawn.As == TEXT("cast")) { const auto& K_ = KneelOf(E->Spawn.Id); E->Aware = E->Mark = 1; E->Set(EEm::Wake); E->Play(K_.Key, .05f, K_.Key == "zrise" ? 1.5f : 1.1f, K_.Value); G()->Sound(E->D.Voice, E, .8f); E->Cooldown = .4f; } else { E->Set(EEm::Idle); E->Play("idle", .2f); E->Alert(false); E->Cooldown = .9f; }
}
void AEmCradle::Shatter(FEmGlass& Q, bool bEarly)
{
	if (!Q.bWhole) return; Q.bWhole = false; Q.M->SetVisibility(false); On(Q.B.Get(), false); const FVector W = At(Q.P.X, Q.P.Y + 1.2, Q.P.Z); PlaySnd(TEXT("stone_crumble"), W, 1.1f, 1.9f); PlaySnd(TEXT("parry"), W, .5f, 1.7f); G()->Dust(W, 10, .7f); FEmThrow O; O.S = .2f; O.R = .5f; O.Out = 2; O.Up = 1.8f; O.F = Q.P.Y; ThrowStones(W, 26, O, 1); auto* E = By.FindRef(Q.Id).Get(); Breaks(); if (!E || !E->Alive()) return;
	E->SetActorHiddenInGame(false); E->GetCharacterMovement()->SetMovementMode(MOVE_Falling); if (bEarly) { E->Fell(); E->Pace(.45f); E->Poise *= .35f; } else { E->Set(EEm::Idle); E->Alert(false); E->Cooldown = .7f; }
}
void AEmCradle::Hatch(bool bEarly)
{
	auto* E = By.FindRef(TEXT("e0")).Get(); if (!E || !E->Alive() || !bEgg) return; bEgg = false; Eggs[0]->SetVisibility(false); const auto& A = Arr(List(TEXT("EGGS"))[0]); const FVector W = At(Num(A, 0), Num(A, 1) + .6, Num(A, 2)); PlaySnd(TEXT("stone_crumble"), W, .9f, 2.1f); G()->Dust(W, 8, .5f); G()->Embers(W, 26, .4f, 2); FEmThrow O; O.S = .15f; O.R = .4f; O.Out = 1.8f; O.Up = 2.2f; O.F = Num(A, 1); ThrowStones(W, 18, O, 1); E->SetActorHiddenInGame(false); E->GetCharacterMovement()->SetMovementMode(MOVE_Falling); E->Aware = E->Mark = 1; if (bEarly) { E->Stun(); E->StunT = 3.4f; } else { E->Set(EEm::Wake); E->Play("hatch", 0); PlaySnd(TEXT("troll_voice"), W, .6f, 2.3f); } Breaks();
}
// below the surface: a row of bubbles follows whoever walks along the shore
void AEmCradle::Lurk(AEmFoe* E, FEmKin& Q, float Dt, bool bLive)
{
	auto* Gm = G(); auto* Pr = P(); const FVector L = Here(Pr->Feet()), F = Here(E->GetActorLocation()); const double Dx = L.X - F.X, Dz = L.Z - F.Z, D = FMath::Max(.01, FMath::Sqrt(Dx * Dx + Dz * Dz)); if (!bLive || FMath::Abs(L.Y - 9) > 2 || D > 13) { Q.Lure = 0; return; } const double Sp = FMath::Min(D - .5, 2.4) * Dt, Nx = F.X + Dx / D * Sp, Nz = F.Z + Dz / D * Sp; const FVector Hm = Here(E->Home); if (Sp > 0 && InLava(2, Nx + Dx / D * .5, Nz + Dz / D * .5) && Near2(Hm, Nx, Nz) < 9) { FVector W = At(Nx, 0, Nz); W.Z = E->GetActorLocation().Z; E->SetActorLocation(W); } E->Yaw = FMath::Atan2(Dx, Dz);
	const FVector W = At(F.X, LV2 + .05, F.Z); if (FMath::FRand() < Dt * 11) { Spit(W + FVector(Rr(-35, 35), Rr(-35, 35), 0), 2, .3f); if (FMath::FRand() < .3f) PlaySnd(TEXT("splash"), W, .22f, .6f); } Q.Lure = D < 3 && L.Y < 10.4 ? Q.Lure + Dt : FMath::Max(0.f, Q.Lure - Dt); if (Q.Lure > .55f && !Q.bCue) { Q.bCue = true; Gm->SoundAt(E->D.Voice, W, .8f, .7f); PlaySnd(TEXT("splash"), W, 1, .7f); Boom(W, .4f); }
	if (Q.Lure > 1) { E->Spawn.As = NAME_None; E->SetActorHiddenInGame(false); FVector C = E->GetActorLocation(); C.Z = LV2 * 100 + E->Height * 50; E->SetActorLocation(C); auto* M = E->GetCharacterMovement(); M->SetMovementMode(MOVE_Falling); M->bCanWalkOffLedges = true; M->Velocity.Z = 740; E->Aware = E->Mark = 1; E->Set(EEm::Wake); E->Play("jumpatk", 0, .5f, .5f); const double K_ = FMath::Min(D, 3.2) * 7.5; E->Push = FVector(Dx / D * K_, Dz / D * K_, 0); PlaySnd(TEXT("splash"), W, 1.3f, .6f); Spit(W, 26); Boom(W, .5f); } else if (Q.Lure <= 0) Q.bCue = false;
}

// ---------------------------------------------------------------- blows of a special kind
bool AEmCradle::Act(FName N, AEmFoe* E, const FVector& Pt, float R)
{
	auto* Gm = G(); auto& Q = Kin.FindOrAdd(E);
	if (N == "fuse") { Gm->Sound(TEXT("undead_voice"), E, 1, 1.5f); Gm->Sound(TEXT("magic_cast"), E, .7f, 1.7f); Q.Fuse = 1.3f; Gm->Circle(E->Feet(), 3.2f, 1.35f, 0); return true; } if (N == "flash") { Gm->Glint(E->Chest()); return true; } if (N == "burst") { Pop(E); return true; } if (N == "lob") { Lob(E); return true; }
	if (N == "lane") { FVector A = E->Feet() + EmDir(E->Yaw) * (E->D.bBoss ? 220 : 160); A.Z = Gm->Floor(A + FVector(0, 0, 40)); for (int32 I = -1; I < 2; I++) { if (I && !(E->D.bBoss && Q.bHot)) continue; FEmLane L; L.P = A; L.Yaw = E->Yaw + I * .42f; L.Len = R; L.Dmg = E->D.Dmg * .7f; L.By = E; if (E->HitSet.Contains(P())) L.Hit.Add(P()); Lane.Add(L); } return true; }
	if (N == "tide") { Tide = .001f; PlaySnd(TEXT("stone_crumble"), At(0, FL, 0), 1.4f, .35f, 16); PlaySnd(TEXT("troll_roar"), At(0, FL, 0), .8f, .35f, 16); Gm->Toast(TEXT("용암이 차오른다")); return true; } if (N == "dip") { Gm->Sound(TEXT("whoosh_heavy"), E, 1, .5f); Q.Dip = 0; return true; } return false;
}
// he bursts: everyone near is hit, foes as well
void AEmCradle::Pop(AEmFoe* E)
{
	auto& Q = Kin.FindOrAdd(E); if (Q.bPop) return; Q.bPop = true; auto* Gm = G(); const FVector W = E->Feet(); Boom(W + FVector(0, 0, 90), 1.4f); Gm->Circle(W, 2.5f, 5, 2); PlaySnd(TEXT("fireball_hit"), W, 1.3f, .7f, 7); PlaySnd(TEXT("boss_slam"), W, .7f, 1.3f); P()->ShakeCam(FMath::Max(.1, .8 - FVector::Dist(W, P()->Feet()) * .0006)); Struck(W + FVector(0, 0, 100)); for (auto* O : Bodies(W, 3.7f)) { if (O == E || FVector::Dist2D(O->GetActorLocation(), W) > (3.2 + O->Radius) * 100) continue; FVector D = (O->GetActorLocation() - W).GetSafeNormal2D(); if (D.IsZero()) D = FVector(0, 1, 0); if (HurtBy(O, 150, D, W, true, true)) O->Push = D * 7; }
	FEmThrow O; O.S = .14f; O.R = .3f; O.Out = 4; O.Up = 3.4f; O.F = W.Z / 100; ThrowStones(W + FVector(0, 0, 80), 10, O); if (E->Alive()) { FEmBlow B; B.Dir = FVector::UpVector; E->Die(B); } E->Dissolve = .4f; E->St = 9;
}
// a lump of fire in a high arc; the place where it will land is marked before it leaves the hand
void AEmCradle::Lob(AEmFoe* E)
{
	auto* Gm = G(); auto* Pr = P(); FEmLob Q; Q.By = E; Q.From = E->Hand(false).GetLocation(); FVector To = Pr->Feet() + Pr->Vel * 55; To.Z = Gm->Floor(To + FVector(0, 0, 50)); if (To.Z < Pr->Feet().Z - 300) To = Pr->Feet(); const float D = FVector::Dist2D(To, Q.From) / 100; Q.End = Cl(D / 10, 1, 1.9f); Q.V = (To - Q.From) / Q.End; Q.V.Z = (To.Z + 20 - Q.From.Z) / Q.End + 1100 * Q.End / 2;
	auto* C = NewObject<UStaticMeshComponent>(this); C->SetupAttachment(RootComponent); C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"))); C->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Emberfall/Mat/M_lava.M_lava"))); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(false); C->RegisterComponent(); C->SetWorldLocation(Q.From); C->SetWorldScale3D(FVector(.34f)); Q.M = C; auto* L = NewObject<UPointLightComponent>(this); L->SetupAttachment(C); L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(14); L->SetLightColor(FLinearColor(1, .46f, .14f)); L->SetAttenuationRadius(800); L->SetCastShadows(false); L->RegisterComponent(); Q.L = L; PlaySnd(TEXT("whoosh_light"), Q.From, .8f, .7f); Gm->Circle(To, 1.7f, Q.End + .1f, 0); Lobbed.Add(Q);
}
void AEmCradle::Lobs(float Dt)
{
	auto* Gm = G(); for (int32 I = Lobbed.Num() - 1; I >= 0; I--)
	{
		auto& Q = Lobbed[I]; Q.T += Dt; FVector W = Q.From + Q.V * Q.T; W.Z -= 550 * Q.T * Q.T; const FVector Was = Q.M.IsValid() ? Q.M->GetComponentLocation() : W; if (Q.M.IsValid()) Q.M->SetWorldLocation(W); Gm->Embers(W, 1, .15f, .5f); if (Q.T < Q.End && !(Q.T > .2f && !Gm->See(Was, W))) continue; auto* By_ = Q.By.Get(); if (Q.M.IsValid()) Q.M->DestroyComponent(); if (Q.L.IsValid()) Q.L->DestroyComponent(); Lobbed.RemoveAt(I); W.Z = FMath::Max(W.Z, double(Gm->Floor(W + FVector(0, 0, 60))) + 10); Boom(W, .7f); PlaySnd(TEXT("fireball_hit"), W, 1, .95f);
		for (auto* O : Bodies(W, 2.1f)) if (O != By_ && FVector::Dist2D(O->GetActorLocation(), W) < (1.55 + O->Radius) * 100) HurtBy(O, 96, (O->GetActorLocation() - W).GetSafeNormal2D(), W, false, true); Burn.Add({ W }); Struck(W);
	}
	for (int32 I = Burn.Num() - 1; I >= 0; I--) { auto& B = Burn[I]; B.T -= Dt; if (FMath::FRand() < Dt * 9) Gm->Flame(B.P + FVector(Rr(-1, 1), Rr(-1, 1), 0) * B.R * 80, .7f); if ((B.N -= Dt) < 0) { B.N = .55f; Gm->Gleam(B.P + FVector(0, 0, 40), 12, 600, .6f); for (auto* O : Bodies(B.P, B.R)) if (FVector::Dist2D(O->GetActorLocation(), B.P) < B.R * 100 + 10 && O->Feet().Z < B.P.Z + 70) HurtBy(O, 26, (O->GetActorLocation() - B.P).GetSafeNormal2D(), B.P, false, true); } if (B.T <= 0) Burn.RemoveAt(I); }
}
// fire that runs over the ground until it meets an anvil, a wall, a pillar
void AEmCradle::Lanes(float Dt)
{
	auto* Gm = G(); for (auto& L : Lane)
	{
		L.S += Dt * 11.5f; const FVector D = EmDir(L.Yaw); for (; L.N * .75f < L.S && !L.bDead; L.N++)
		{
			const float S = L.N * .75f; FVector W = L.P + D * S * 100; W.Z = Gm->Floor(FVector(W.X, W.Y, L.P.Z + 50)); const FVector Q = Here(W); const bool bStop = FMath::Abs(W.Z - L.P.Z) > 70 || (L.N && !Gm->See(W - D * 75 + FVector(0, 0, 45), W + FVector(0, 0, 45))) || Posts.ContainsByPredicate([&](const FVector4& O) { return O.W > .3 && Near2(Q, O.X, O.Z) < O.W + .25 && Q.Y > O.Y - 1 && Q.Y < O.Y + 2.4; }); if (S > L.Len || bStop) { L.bDead = true; if (S <= L.Len) { Boom(W + FVector(0, 0, 40), .4f); PlaySnd(TEXT("hit_stone"), W, .7f); } break; }
			Gm->Flame(W, .8f); Gm->Embers(W, 3, .25f, 2.4f); Gm->Circle(W, .75f, 1.8f, 2); if (L.N % 3 == 0) { Gm->Gleam(W + FVector(0, 0, 50), 26, 800, .4f); PlaySnd(TEXT("fireball_hit"), W, .5f, 1.3f); } for (auto* O : Bodies(W, 1.3f)) if (O != L.By.Get() && !L.Hit.Contains(O) && O->Feet().Z < W.Z + 80 && FVector::Dist2D(O->GetActorLocation(), W) < 60 + O->Radius * 100 && HurtBy(O, L.Dmg, D, L.P, false, true)) L.Hit.Add(O);
		}
	}
	Lane.RemoveAll([](const FEmLane& L) { return L.bDead; });
}
// his hammer goes into the fire under the floor; whoever strikes him hard now stops it
void AEmCradle::Dip(AEmFoe* E, FEmKin& Q, float Dt)
{
	auto* Gm = G(); FVector A, B; E->Tip(A, B); if (Q.Dip >= 0) { if (E->State != EEm::Attack) { Q.Dip = -1; if (E->Alive()) { Gm->Toast(TEXT("담금질을 막았다")); Q.Again = 14; if (E->State != EEm::Stun) E->Stun(); } } else { Q.Dip += Dt; if (FMath::FRand() < Dt * 60) Gm->Sparks(B, FVector::UpVector, 2); Gm->Embers(B, 1, .2f, 2); if (Q.Dip > 1.7f) { Q.Dip = -1; Q.bHot = true; Boom(B, 1.1f); PlaySnd(TEXT("fireball_hit"), B, 1.1f, .7f); } } }
	if (E->Alive() && Q.bHot) { E->Glow(FLinearColor(1, .36f, .08f), FMath::Max(E->GlowK, .5f)); if (FMath::FRand() < Dt * 30) Gm->Embers(B, 2, .15f, 1.2f); } if (Q.Again > 0 && E->Alive() && (Q.Again -= Dt) <= 0) { if (E->State == EEm::Chase || E->State == EEm::Circle) E->Rage(); else Q.Again = .3f; }
}
// the ground of the hall is measured once, while she rises: nothing stops when the lava comes
void AEmCradle::Brim()
{
	if (Flood.IsValid() || K != 3 || !AEmMelt::Can(G()->Opt.Grp[4])) return; TArray<FVector2f> Wells; for (auto& Q : V) if (Q.Kind == EVent::Arena) Wells.Add(FVector2f(Q.X, Q.Z)); auto* M = GetWorld()->SpawnActor<AEmMelt>(); M->BeginTide(this, EmLV[3], TIDE, FL, Wells, 16); Flood = M;
}
// what is seen of it, where it is a liquid
void AEmCradle::Flows(float Dt)
{
	auto* Gm = G(); if (Gm->Boss && Gm->bBossOn && Gm->Boss->D.bDrake) Brim(); auto* M = Flood.Get(); if (!M) return; const bool bFlow = Tide > 1 && Tide < 8.2f;
	if (bFlow) { if (FloodT < 0) { FloodT = 0; PlaySnd(TEXT("whoosh_heavy"), At(0, FL, 0), 1.2f, .35f, 16); PlaySnd(TEXT("splash"), At(0, FL, 0), 1.1f, .3f, 16); } FloodT += Dt; EbbT = -1; }
	else if (FloodT >= 0) { FloodT = -1; EbbT = 0; PlaySnd(TEXT("whoosh_heavy"), At(0, FL, 0), .8f, .28f, 16); if (Hot < .05f || HotEbb > 0) { HotEbb = 1; Hot = .8f; Set("Was", TIDE + .25); Set("Hot", Hot); } } // the stone it has touched glows on for a while
	if (EbbT >= 0) EbbT += Dt; if (!bFlow && !M->Wet()) return; const FVector L = Here(P()->Feet());
	if (AEmFoe* E = Gm->Boss; E && bFlow && E->Alive()) { const FVector F = Here(E->Feet()); if (F.Y > FL + 1.5 && F.Y < FL + 12) M->Push(F.X, F.Z, 6.5f, 5 * Dt * (.5f + .5f * FMath::Sin(T * 5))); else if (E->Vel.Size2D() > 40) M->Push(F.X, F.Z, 2.6f, 4 * Dt); }
	M->Swell(Dt, bFlow ? FloodT : FMath::Max(0.f, EbbT), bFlow); Set("Lv", bFlow ? FMath::Lerp(EmLV[3], TIDE, double(Cl((FloodT - .4f) / 1.8f))) : FMath::Lerp(TIDE, EmLV[3], double(Cl(EbbT / .9f))));
	if (bFlow && FMath::FRand() < Dt * 5) for (int32 I = 0; I < 5; I++) { const double A = L.X + Rr(-9, 9), B = L.Z + Rr(-9, 9); if (M->Deep(A, B) < .25f) continue; const FVector W = At(A, M->Top(A, B), B); Spatter(W, Rr(.7f, 1.5f)); M->Push(A, B, 1.1f, 1.6f); if (FMath::FRand() < .4f) PlaySnd(TEXT("splash"), W, .22f, Rr(.35f, .5f)); break; }
}
void AEmCradle::Tides(float Dt)
{
	Flows(Dt);
	auto Mesh = [&] { TideM->SetVisibility(TideY > FL - .25 && !Flood.IsValid()); TideM->SetWorldLocation(At(0, TideY, 0)); }; if (Tide <= 0) { if (TideY > -9) { TideY -= Dt * .9; if (TideY < FL - .3) TideY = -9; Mesh(); } return; } const float U = (Tide += Dt); auto* Gm = G(); if (U < 2.4f) { P()->ShakeCam(.16f); if (FMath::FRand() < Dt * 60) { const float A = Rr(0, 6.28f), R = Rr(16 - 4 * U / 2.4f, 16); Gm->Embers(At(FMath::Cos(A) * R, FL + .05, FMath::Sin(A) * R), 3, .3f, 2); } }
	TideY = U < 1.6f ? -9 : U < 3.2f ? FL - .25 + (TIDE - FL + .25) * Cl((U - 1.6f) / 1.6f) : TIDE; if (U > 1.6f && U - Dt <= 1.6f) for (auto& Q : V) if (Q.Kind == EVent::Arena) Q.On = FMath::Max(Q.On, 7.4f); if (U > 8.2f) Tide = 0; Mesh();
}
bool AEmCradle::Refuge(FVector& W) const
{
	if (Tide <= 0 && TideY < -8) return false; const FVector L = Here(P()->Feet()); double B = 1e9; for (auto& V_ : J->GetObjectField(TEXT("NEST"))->GetArrayField(TEXT("plat"))) { const double A = FMath::DegreesToRadians(Num(Arr(V_), 0)), R = Num(Arr(V_), 1), X = FMath::Cos(A) * R, Z = FMath::Sin(A) * R, D = Near2(L, X, Z); if (D < B) { B = D; W = At(X, FL + 1.15, Z); } } return true;
}
void AEmCradle::Won(FName Who)
{
	auto* Gm = G(); if (Who == TEXT("hakon")) { Gm->Later.Add({ 5, [Gm] { Gm->Toast(TEXT("수문의 바퀴가 풀려났다")); } }); return; } Tide = 0; Gm->Later.Add({ 5.5f, [Gm] { Gm->Toast(TEXT("그녀는 쓰러지지 않았다. 빈 요람 곁으로 돌아가 머리를 뉘였을 뿐이다.")); Gm->Quest(); } }); Gm->Later.Add({ 9.5f, [Gm] { Gm->Toast(TEXT("요람이 비어 있다")); } });
}

// ---------------------------------------------------------------- frame
void AEmCradle::Folk(float Dt)
{
	auto* Gm = G(); auto* Pr = P(); const FVector L = Here(Pr->Feet()); const bool bLive = Gm->bPlay && Pr->Alive(); Lanes(Dt); Lobs(Dt); Tides(Dt); Shades(Dt); if (Quiet.IsValid()) Quiet->SetActorHiddenInGame(L.Y > 16 && !Gm->Film.Up);
	for (auto& Q : Glass) { auto* E = By.FindRef(Q.Id).Get(); if (!Q.bWhole || !E || !E->Alive() || !bLive || FMath::Abs(L.Y - Q.P.Y) > 1.6) continue; const bool b = Near2(L, Q.P.X, Q.P.Z) < 6 && FMath::Abs(Pr->AngleTo(At(Q.P.X, 0, Q.P.Z))) > 1.7f; Q.Back = b ? Q.Back + Dt : FMath::Max(0.f, Q.Back - Dt); if (Q.Back > .45f) Shatter(Q, false); }
	for (auto* E : TArray<AEmFoe*>(Gm->Foes))
	{
		if (E->bGone) continue; auto& Q = Kin.FindOrAdd(E); const FName As = E->Spawn.As; const double D = E->Flat(Pr); const bool bSame = FMath::Abs(E->Feet().Z - Pr->Feet().Z) < 150;
		if (Q.Fuse > 0 && E->Alive()) { Q.Fuse -= Dt; const float K_ = 1 - Q.Fuse / 1.3f; E->Glow(Ember_, .5f + 1.6f * K_ * (.6f + .4f * FMath::Sin(T * (14 + 30 * K_)))); if (FMath::FRand() < Dt * 40 * K_) Gm->Embers(E->Chest(), 2, .3f, 1.4f); if (E->State != EEm::Attack) { Q.Fuse = 0; E->Glow(Ember_, .2f); } }
		if (E->D.Type == TEXT("popper")) { if (!E->Alive() && !Q.bPop && !Q.bTold) { Q.bTold = true; Q.Dead = Pr->State == EEm::Attack && Pr->MvId == TEXT("stab") ? -1 : .9f; if (Q.Dead > 0) Gm->Circle(E->Feet(), 3.2f, .95f, 0); } if (Q.Dead > 0) { const float Was = Q.Dead; Q.Dead -= Dt; E->Glow(Ember_, 1 + FMath::Sin(T * 40) * .6f); if (Was >= .42f && Q.Dead < .42f) Gm->Glint(E->Chest()); if (Q.Dead <= 0) Pop(E); } else if (E->Alive() && Q.Fuse <= 0) E->Glow(Ember_, .22f + .1f * FMath::Sin(T * 3 + Q.Ph)); }
		if (E->D.Type == TEXT("hakon")) { Dip(E, Q, Dt); if (E->State == EEm::Wait && bLive && !Gm->bBossOn && L.Y < 11 && L.Y > 8 && L.Z > -26.6 && L.Z < -18.1 && FMath::Abs(L.X) < 12.2) Gm->StartBoss(E); } if (E->D.Type == TEXT("askara") && E->State == EEm::Wait && bLive && !Gm->bBossOn && L.Y < FL + .6 && Near2(L, 0, 0) < 13.8 && Pr->Ground()) Gm->StartBoss(E); if (!E->Alive()) continue;
		if (Q.Bury > 0 && E->State != EEm::Sleep) { E->GetMesh()->AddRelativeLocation(FVector(0, 0, Q.Bury * 100)); Q.Bury = 0; Gm->Dust(E->Feet(), 12, .6f); }
		if (E->State != EEm::Wait) continue; if (As == TEXT("cast")) { E->Glow(FLinearColor(1, .36f, .07f), .1f + .13f * (.5f + .5f * FMath::Sin(T * 1.7f + Q.Ph))); if (bLive && bSame && D < (Pr->bCrouch ? 1.2f : 2.5f)) OnRouse(E); }
		else if (As == TEXT("suit")) { Q.Back = bLive && bSame && D < 7 && FMath::Abs(Pr->AngleTo(E->GetActorLocation())) > 1.75f && !Gm->OnScreen(E) ? Q.Back + Dt : FMath::Max(0.f, Q.Back - Dt); if (Q.Back > .4f) OnRouse(E); }
		else if (As == TEXT("demo")) { E->Glow(Ember_, .15f); if (bLive && D < 3) { E->Hp = E->MaxHp; E->Spawn.As = NAME_None; E->Set(EEm::Idle); E->Alert(false); } else if (bLive && D < 17 && V[0].S == 3 && Gm->OnScreen(E)) { E->Spawn.As = NAME_None; E->Set(EEm::Idle); FEmBlow B; B.Dir = FVector(-1, 0, 0); E->Die(B); E->Dissolve = .1f; E->St = 1.4f; Boom(E->Chest(), .9f); } else if (D < 17 && FMath::FRand() < Dt * .3f) Gm->Sound(TEXT("undead_voice"), E, .5f); }
		else if (As == TEXT("egg") && bEgg) { const float Dd = FVector::Dist2D(E->GetActorLocation(), Pr->GetActorLocation()) / 100; EggT = bLive && bSame && Dd < 3.2f && !Pr->bCrouch ? EggT + Dt : FMath::Max(0.f, EggT - Dt * .5f); const float K_ = Dd < 9 && bSame ? 1 : 0; EggI[0]->SetScalarParameterValue(TEXT("Lit"), .5f + .3f * FMath::Sin(T * 2.6f) * K_); Eggs[0]->SetWorldRotation(EmRot(0, 0, K_ * .05f * FMath::Sin(T * 11) * FMath::Pow(FMath::Max(0.f, FMath::Sin(T * 1.9f)), 4) + EggT * .06f * FMath::Sin(T * 30))); if (K_ > 0 && FMath::FRand() < Dt * .7f) PlaySnd(TEXT("hit_stone"), E->Feet(), .16f, 2.2f); if (EggT > .8f) Hatch(false); }
		else if (As == TEXT("lava")) Lurk(E, Q, Dt, bLive);
	}
	const FName Now = Gm->bBossOn && Gm->Boss ? Gm->Boss->D.Type : NAME_None; if (Now == TEXT("askara") && bLive && (WhiteT -= Dt) < 0) { WhiteT = 20; TArray<int32> Ar; for (int32 I = 0; I < V.Num(); I++) if (V[I].Kind == EVent::Arena) Ar.Add(I); int32 I; do I = FMath::RandRange(0, Ar.Num() - 1); while (I == LastA && Ar.Num() > 1); LastA = I; auto& Q = V[Ar[I]]; Q.On = 7; PlaySnd(TEXT("whoosh_heavy"), At(Q.X, FL, Q.Z), 1, .5f); } // while she fights the mountain breathes white, one hole after the other
	for (auto& Q : Veil) { const bool b = Now == Q.Who; if (!b && Q.K <= 0) continue; Q.K = FMath::FInterpConstantTo(Q.K, b && Gm->bPlay ? 1.f : 0.f, Dt, 1.4f); Q.M->SetScalarParameterValue(TEXT("On"), Q.K); Q.C->SetVisibility(Q.K > 0); On(Q.S.Get(), b && Q.Who == TEXT("hakon")); if (FMath::FRand() < Dt * 16 * Q.K) Gm->Embers(Q.C->GetComponentLocation() + FVector(Rr(-120, 120), Rr(-60, 60), Rr(-160, 40)), 1, .1f, 1.6f); }
}
