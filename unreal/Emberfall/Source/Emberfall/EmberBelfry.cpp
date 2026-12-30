#include "EmberBelfry.h"
#include "EmberGameMode.h"
#include "EmberFx.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

static const FLinearColor Blue(.5f, 1.9f, 6), Pale(.3f, .6f, 1); static const FVector2D WellAt(-34, -34); static constexpr double Lx0 = 14, Lx1 = 17, Lz0 = -17, Lz1 = -14, Ly0 = 12.6, Ly1 = 36; static constexpr float SeaAt = 1.9f, Cue = .42f;
static float Rr(float A, float B) { return FMath::FRandRange(A, B); }
AEmBelfry::AEmBelfry()
{
	Key = TEXT("belfry"); Pre = TEXT("b."); ShrineKey = TEXT("SHRINES3"); Ox = 600; Shrines = { TEXT("bell"), TEXT("ossuary"), TEXT("deep") }; Last = TEXT("deep"); BossDef.At.Type = TEXT("odran"); BossDef.Area = TEXT("deep"); BossDef.Mus = TEXT("mus_boss"); BossDef.Drop = { TEXT("odran") }; BossDef.X0 = 587; BossDef.X1 = 613; BossDef.Z0 = -13; BossDef.Z1 = 13;
}
int32 AEmBelfry::Rung() const { return int32(Has(TEXT("b1"))) + Has(TEXT("b2")) + Has(TEXT("b3")); }
FName AEmBelfry::AreaId(const FVector& W) const { const double Y = W.Z / 100; return Y > 34.5 ? "b1" : Y > 26.5 ? "b2" : Y > 18.5 ? "b3" : Y > 10.5 ? "b4" : "b5"; }

// ---------------------------------------------------------------- everything that moves or gives way
FEmSlab AEmBelfry::MakeSlab(FName Id, const TArray<double>& R, double Y, int32 Nx, int32 Nz, float H, const TCHAR* K)
{
	FEmSlab S; S.Id = Id; S.X0 = R[0]; S.X1 = R[1]; S.Z0 = R[2]; S.Z1 = R[3]; S.Y = Y; const double W = (S.X1 - S.X0) / Nx, D = (S.Z1 - S.Z0) / Nz; for (int32 I = 0; I < Nx; I++) for (int32 J2 = 0; J2 < Nz; J2++) { const FVector O = At(S.X0 + (I + .5) * W, Y - H / 2 + Rr(-.016f, .004f), S.Z0 + (J2 + .5) * D); S.P.Add(Piece(K, nullptr, O, EmRot(Rr(-.012f, .012f), 0, Rr(-.012f, .012f)))); S.O.Add(O); S.W.Add(FVector::ZeroVector); S.V.Add(0); } S.S = Box(S.X0, S.X1, S.Z0, S.Z1, Y - H, Y); return S;
}
void AEmBelfry::ShowSlab(FEmSlab& S, bool bNow) { S.State = bNow ? 0 : 3; S.T = 0; On(S.S.Get(), bNow); for (int32 I = 0; I < S.P.Num(); I++) if (auto* C = S.P[I].Get()) { C->SetVisibility(bNow); C->SetWorldLocationAndRotation(S.O[I], EmRot(Rr(-.012f, .012f), 0, Rr(-.012f, .012f))); S.V[I] = 0; } }
void AEmBelfry::DropSlab(FEmSlab& S) { if (S.State > 1) return; S.State = 2; S.T = 0; On(S.S.Get(), false); for (int32 I = 0; I < S.P.Num(); I++) { S.V[I] = -Rr(0, 140); S.W[I] = FVector(Rr(-140, 140), Rr(-140, 140), 0); } }
void AEmBelfry::TickSlab(FEmSlab& S, float Dt)
{
	if (S.State == 0 || S.State == 3) return; S.T += Dt; for (int32 I = 0; I < S.P.Num(); I++) if (auto* C = S.P[I].Get()) { if (S.State == 1) C->SetWorldLocation(S.O[I] + FVector(Rr(-1.2f, 1.2f), Rr(-1.2f, 1.2f), Rr(-1.8f, .4f))); else { S.V[I] -= 1800 * Dt; C->AddWorldOffset(FVector(0, 0, S.V[I] * Dt)); C->AddLocalRotation(FRotator(S.W[I].X * Dt, 0, S.W[I].Y * Dt)); } } if (S.State == 2 && S.T > 2.4f) { S.State = 3; for (auto& C : S.P) if (C.IsValid()) C->SetVisibility(false); }
}
void AEmBelfry::Dress()
{
	Furnish(TEXT("SHRINES3"), TEXT("DRESS"), TEXT("CHESTS3")); for (auto& L : Lamps) if (L.L.IsValid()) L.L->SetCastShadows(L.bBig);
	for (auto& V : List(TEXT("DUMMY"))) { const auto& A = Arr(V); const double X = Num(A, 0), Y = Num(A, 1), Z = Num(A, 2); const auto& Pa = FEmData::Get().Defs[TEXT("choirman")]; Dead(TEXT("paladin"), At(X, Y, Z), Num(A, 3), TEXT("idle2h"), .3f, Pa.Tint, Pa.Weapon[0]); Prop(TEXT("fern"), FTransform(EmRot(0, 1, 0), At(X - .5, Y, Z - .45), FVector(.5)), 2); Prop(TEXT("mossrock"), FTransform(EmRot(0, 1, 0), At(X + .5, Y - .05, Z - .5), FVector(.12)), 1); Post(At(X, Y, Z), 50, 100); }
	for (auto& V : List(TEXT("DEAD"))) { const auto& A = Arr(V); Dead(TEXT("undead"), At(Num(A, 0), Num(A, 1), Num(A, 2)), Num(A, 3), *Text(A, 4), -1, FLinearColor(.5f, .52f, .55f)); }
	for (auto& V : List(TEXT("BELLS"))) { const auto O = V->AsObject(); FEmBell B; const FString Id = O->GetStringField(TEXT("id")); B.Id = *Id; B.P = FVector(O->GetNumberField(TEXT("x")), O->GetNumberField(TEXT("y")), O->GetNumberField(TEXT("z"))); B.H = O->GetNumberField(TEXT("h")); B.R = O->GetNumberField(TEXT("r")); const FVector W = At(B.P.X, B.P.Y + B.H, B.P.Z); auto* Gr = Group(W); Piece(*(TEXT("bell_") + Id), Gr); auto* S = Group(FVector::ZeroVector, 0, Gr); Piece(*(TEXT("clapper_") + Id), S); Piece(*(TEXT("yoke_") + Id), nullptr, W); B.G = Gr; B.Sw = S; Bells.Add(B); }
	{ auto* Gr = Group(At(0, 36.8, 0)); Piece(TEXT("great"), Gr); Great = Gr; GreatC = Piece(TEXT("great_chain"), nullptr, At(0, 50.2, 0)); GreatS = Box(-.3, 4.3, -11.8, -7.4, -.2, 3.6); }
	Lid = Piece(TEXT("lid"), nullptr, At(0, 0, 0)); for (const auto& Q : { FVector2D(3.45, 12.3), FVector2D(2.95, 12.7) }) for (double Z = -Q.X; Z < Q.X - .01; Z += Q.X / 5) { const double Zc = Z + Q.X / 10, X = FMath::Sqrt(FMath::Max(0., Q.X * Q.X - Zc * Zc)); LidS.Add(Box(-X, X, Z, Z + Q.X / 5, 11.6, Q.Y)); }
	const auto Br = J->GetObjectField(TEXT("BRIDGE")); Bridge = MakeSlab(TEXT("bridge"), Nums(Br, TEXT("r")), 28, 7, 2, .46f, TEXT("slab_bridge")); for (auto& V : List(TEXT("CRUMBLE"))) { const auto O = V->AsObject(); const FString Id = O->GetStringField(TEXT("id")); const auto R = Nums(O, TEXT("r")); Crumble.Add(MakeSlab(*Id, R, O->GetNumberField(TEXT("y")), 3, R[3] - R[2] < 2 ? 2 : 3, .32f, *(TEXT("slab_") + Id))); }
	Piece(TEXT("chain_climb"), nullptr, At(0, 41, 5.5)); { auto* C = Piece(TEXT("ladder"), nullptr, At(-6.9, 36, 18.8), EmRot(0, .7f, 0)); C->SetCullDistance(4000); }
	{ auto* Gr = Group(At(15.5, Ly0, -15.5)); Piece(TEXT("lift"), Gr); Lift = Gr; for (float Z : { -1.38f, 1.38f }) Piece(TEXT("lift_chain"), nullptr, At(16.88, 40.8, -15.5 + Z)); LiftS = Box(Lx0 + .02, Lx1 - .02, Lz0 + .02, Lz1 - .02, Ly0 - .25, Ly0); LiftS->SetCanEverAffectNavigation(false); Guard = Piece(TEXT("lift_guard"), nullptr, At(Lx0 + .02, Ly1, -15.5), EmRot(0, PI / 2, 0)); GuardS = Box(Lx0 - .08, Lx0 + .08, Lz0, Lz1, Ly1 - .2, Ly1 + 1); int32 I = 0; for (double Y : { Ly0, Ly1 }) { Piece(TEXT("lever_foot"), nullptr, At(12.5, Y, -14.1)); auto* Le = Group(At(12.5, Y + .7, -14.1)); Piece(TEXT("lever"), Le); Levers[I++] = Le; } }
	for (auto& V : List(TEXT("NICHES"))) { const auto O = V->AsObject(); const auto C = Nums(O, TEXT("c")); FEmNiche N; N.Id = *O->GetStringField(TEXT("id")); N.bX = O->GetStringField(TEXT("ax")) == TEXT("x"); N.S = O->GetNumberField(TEXT("s")); N.P = FVector(C[0], O->GetNumberField(TEXT("y")), C[1]); N.M = Piece(TEXT("niche_plaster"), nullptr, At(C[0] + (N.bX ? .02 * N.S : 0), N.P.Y - .02, C[1] + (N.bX ? 0 : .02 * N.S)), EmRot(0, N.bX ? N.S * PI / 2 : N.S > 0 ? 0 : PI, 0)); const double A = N.bX ? .1 : .74, B = N.bX ? .74 : .1; N.B = Box(C[0] - A, C[0] + A, C[1] - B, C[1] + B, N.P.Y, N.P.Y + 2.6); Niches.Add(N); }
	for (auto& V : List(TEXT("FALSE"))) { const auto O = V->AsObject(); const auto C = Nums(O, TEXT("c")); FEmNiche N; N.Id = *O->GetStringField(TEXT("id")); N.bX = O->GetStringField(TEXT("ax")) == TEXT("x"); N.P = FVector(C[0], O->GetNumberField(TEXT("y")), C[1]); N.M = Piece(TEXT("false_wall"), nullptr, At(C[0], N.P.Y + 1.6, C[1]), EmRot(0, N.bX ? PI / 2 : 0, 0)); const double A = N.bX ? .16 : 1.03, B = N.bX ? 1.03 : .16; N.B = Box(C[0] - A, C[0] + A, C[1] - B, C[1] + B, N.P.Y - .2, N.P.Y + 3.2); Lies.Add(N); }
	// ---- traps
	for (auto& V : List(TEXT("PLATES"))) { const auto O = V->AsObject(); FEmPlate Q; Q.P = FVector(O->GetNumberField(TEXT("x")), O->GetNumberField(TEXT("y")), O->GetNumberField(TEXT("z"))); Q.W = O->GetNumberField(TEXT("w")); const auto F = Nums(O, TEXT("from")), D = Nums(O, TEXT("dir")); Q.From = FVector(F[0], F[1], F[2]); Q.Dir = FVector(D[0], 0, D[1]); Q.bX = FMath::Abs(D[0]) > .7; const FString N = Q.W > 1 ? TEXT("11") : TEXT("8"); const FQuat R = EmRot(0, Q.bX ? PI / 2 : 0, 0); Q.Top = Piece(*(TEXT("plate_") + N), nullptr, At(Q.P.X, Q.P.Y + .02, Q.P.Z), R); Piece(*(TEXT("plate_rim_") + N), nullptr, At(Q.P.X, Q.P.Y, Q.P.Z), R); for (int32 K = 0; K < 3; K++) { const double S = (K - 1) * .42; Piece(TEXT("hole"), nullptr, At(F[0] + (Q.bX ? 0 : S), F[1], F[2] + (Q.bX ? S : 0)), R); Q.A[K].M = Piece(TEXT("arrow"), nullptr, At(F[0], F[1], F[2]), EmRot(0, FMath::Atan2(D[0], D[1]), 0)); Q.A[K].M->SetVisibility(false); } Plates.Add(Q); }
	{ int32 I = 0; for (auto& V : List(TEXT("SPIKES"))) { const auto O = V->AsObject(); FEmSpike Q; Q.P = FVector(O->GetNumberField(TEXT("x")), O->GetNumberField(TEXT("y")), O->GetNumberField(TEXT("z"))); Q.Hx = O->GetNumberField(TEXT("hx")); Q.Hz = O->GetNumberField(TEXT("hz")); Q.M = Piece(*FString::Printf(TEXT("spikes_%d"), I), nullptr, At(Q.P.X, Q.P.Y - .77, Q.P.Z)); Piece(*FString::Printf(TEXT("spike_rim_%d"), I++), nullptr, At(Q.P.X, Q.P.Y + .005, Q.P.Z)); Spikes.Add(Q); } }
	WireM = Piece(TEXT("wire"), nullptr, At(-1.6, 28.32, 0));
	{ int32 I = 0; for (auto& V : List(TEXT("CAGES"))) { const auto O = V->AsObject(); FEmCage C; const FString Id = O->GetStringField(TEXT("id")); C.Id = *Id; C.bFull = Id[0] == 'c'; C.X = O->GetNumberField(TEXT("x")); C.Z = O->GetNumberField(TEXT("z")); C.Top = O->GetNumberField(TEXT("top")); C.Ph = 2.1f * I++; auto* Gr = Group(At(C.X, C.Top, C.Z)); Piece(TEXT("cage"), Gr); C.G = Gr; Cages.Add(C); } }
	for (auto& V : List(TEXT("PENDULA"))) { const auto O = V->AsObject(); FEmPend Q; Q.P = FVector(O->GetNumberField(TEXT("x")), O->GetNumberField(TEXT("y")), 0); Q.Ph = O->GetNumberField(TEXT("ph")); auto* Gr = Group(At(Q.P.X, Q.P.Y, 0)); Piece(TEXT("pendulum"), Gr); Piece(TEXT("beam"), nullptr, At(Q.P.X, Q.P.Y + .2, 0)); Q.G = Gr; Pend.Add(Q); }
	for (auto& V : List(TEXT("PLINTHS"))) { const auto& A = Arr(V); FEmPlinth Q; Q.X = Num(A, 0); Q.Z = Num(A, 1); Q.M = Piece(TEXT("plinth"), nullptr, At(Q.X, .55, Q.Z)); Q.S = Box(Q.X - 1.02, Q.X + 1.02, Q.Z - 1.02, Q.Z + 1.02, -.2, 1.1); Plinths.Add(Q); }
	// ---- cold fire on the floor of the bell
	auto Own = [&](const TCHAR* Mesh, const TCHAR* Mat, UMaterialInstanceDynamic*& I) { auto* C = NewObject<UStaticMeshComponent>(this); C->SetupAttachment(RootComponent); C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"), Mesh, Mesh))); I = UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Emberfall/Mat/%s.%s"), Mat, Mat)), this); C->SetMaterial(0, I); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(false); C->SetCanEverAffectNavigation(false); C->SetVisibility(false); C->RegisterComponent(); return C; };
	UMaterialInstanceDynamic* I = nullptr; Sheet = Own(TEXT("Plane"), TEXT("M_coldfloor"), I); SheetI = I; Sheet->SetWorldLocation(At(0, .045, 0)); Sheet->SetWorldScale3D(FVector(27.2, 27.2, 1)); for (int32 K = 0; K < 4; K++) { SurgeM.Add(Own(TEXT("Cylinder"), TEXT("M_surge"), I)); SurgeI.Add(I); }
	Water = Piece(TEXT("water"), nullptr, At(0, Level, 0)); Water->SetCastShadow(false); WaterI = Water->CreateAndSetMaterialInstanceDynamic(0);
	{ auto* L = NewObject<USpotLightComponent>(this); L->SetupAttachment(RootComponent); L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(2600); L->SetLightColor(FLinearColor(.51f, .67f, 1)); L->SetAttenuationRadius(6000); L->SetInnerConeAngle(6); L->SetOuterConeAngle(15); L->SetSourceRadius(60); L->SetVolumetricScatteringIntensity(1.2f); L->RegisterComponent(); L->SetWorldLocationAndRotation(At(0, 53, 0), FRotator(-90, 0, 0)); } // what is left of the day
	{ const auto& A = List(TEXT("MIMIC")); FEmChest C; C.Flag = *(Pre + Text(A, 0)); C.I = -1; C.Do = [this] { Bite(false); }; Mim = G()->AddChest(At(Num(A, 1), Num(A, 2), Num(A, 3)), Num(A, 4), C); if (auto* R = G()->Chests[Mim].Root.Get()) MimAt = R->GetComponentTransform(); }
	Recall();
}
// doors, bridge, water ... as the record remembers them
void AEmBelfry::Recall()
{
	const bool F = Has(TEXT("fall")); for (auto& Q : Gates) { Q.Want = Q.bBars ? F : Has(Q.Id) || (Q.Id == TEXT("s2") && F); Q.K = Q.Want; MoveGate(Q); } ShowSlab(Bridge, !F); Lid->SetVisibility(!F); for (auto& S : LidS) On(S.Get(), !F); Level = F ? 11.5f : 12.5f; Water->SetWorldLocation(At(0, Level, 0)); Water->SetVisibility(!F); GreatC->SetVisibility(!F);
	if (F) Great->SetWorldLocationAndRotation(At(2, -.35 + 4.4 * .93, -9.6), EmRot(.2f, .3f, -.18f)); else Great->SetWorldLocationAndRotation(At(0, 36.8, 0), FQuat::Identity); On(GreatS.Get(), F); for (auto& N : Lies) { N.bShut = !Has(N.Id); N.M->SetVisibility(N.bShut); On(N.B.Get(), N.bShut); } if (!Has(TEXT("s5"))) LiftY = float(Ly0); else LiftY = float(LiftY > 20 ? Ly1 : Ly0); LiftTo = LiftY; MoveLift(); FallT = -1; if (G()->Beaten.Contains(TEXT("odran"))) Reveal(); Breaks();
}
void AEmBelfry::Breaks()
{
	Brk.Reset(); for (auto& N : Niches) if (N.bShut) Brk.Add({ N.P + FVector(0, 1.2, 0), FVector(N.bX ? .3 : .8, 1.4, N.bX ? .8 : .3), [this, Id = N.Id] { Burst(Id, true); } }); for (auto& N : Lies) if (N.bShut) Brk.Add({ N.P + FVector(0, 1.4, 0), FVector(N.bX ? .4 : 1, 1.8, N.bX ? 1 : .4), [this, Id = N.Id] { Unwall(Id); } });
	if (Mim >= 0 && !G()->Chests[Mim].bOpen) { const auto& A = List(TEXT("MIMIC")); Brk.Add({ FVector(Num(A, 1), Num(A, 2) + .4, Num(A, 3)), FVector(.5, .6, .4), [this] { Bite(true); } }); }
}
void AEmBelfry::MoveLift() { Lift->SetWorldLocation(At(15.5, LiftY, -15.5)); LiftS->SetWorldLocation(At(15.5, LiftY - .125, -15.5)); On(GuardS.Get(), FMath::Abs(LiftY - Ly1) > .05); }

// ---------------------------------------------------------------- everybody at his place, every ambush laid again
void AEmBelfry::Clear() { for (auto& O : Orbs) { if (O.L.IsValid()) O.L->DestroyComponent(); if (O.M.IsValid()) O.M->DestroyComponent(); } Orbs.Reset(); Surges.Reset(); for (auto& M : SurgeM) M->SetVisibility(false); SeaT = -1; Sheet->SetVisibility(false); for (auto& P_ : Plinths) { P_.M->SetVisibility(true); On(P_.S.Get(), true); } }
void AEmBelfry::Spawn()
{
	auto* Gm = G(); By.Reset(); Wet_.Reset(); Back.Reset(); Clear(); for (auto& N : Niches) { N.bShut = true; N.M->SetVisibility(true); On(N.B.Get(), true); }
	for (auto& Q : Plates) { Q.S = 0; Q.T = 0; for (auto& A : Q.A) { A.bOn = false; A.M->SetVisibility(false); } } for (auto& Q : Spikes) { Q.S = 0; Q.M->SetWorldLocation(At(Q.P.X, Q.P.Y - .77, Q.P.Z)); } bWire = true; WirePx = 0; WireM->SetVisibility(true); for (auto& C : Cages) { C.Amp = C.bFull ? .035f : .006f; C.S = C.bFull ? 0 : 2; C.E = nullptr; } for (auto& S : Crumble) ShowSlab(S, !Has(S.Id));
	{ auto& C = Gm->Chests[Mim]; C.bOpen = Has(TEXT("m1")); C.K = 0; MimE = nullptr; if (auto* R = C.Root.Get()) { R->AttachToComponent(Gm->Fx->GetRootComponent(), FAttachmentTransformRules::KeepWorldTransform); R->SetWorldTransform(MimAt); R->SetVisibility(!C.bOpen, true); } } Recall();
	for (auto& V : List(TEXT("FOES")))
	{
		auto* E = Foe(Arr(V)); if (!E) continue; const FName As = E->Spawn.As, Id = E->Spawn.Id; auto* M = E->GetCharacterMovement(); if (As == TEXT("niche")) { E->Set(EEm::Wait); E->SetActorHiddenInGame(true); M->SetMovementMode(MOVE_None); } else if (As == TEXT("cage")) { E->Set(EEm::Wait); M->SetMovementMode(MOVE_None); for (auto& C : Cages) if (C.Id == Id) C.E = E; } else if (As == TEXT("stone")) { E->Set(EEm::Wait); E->Play("idle2h", 0, 0, .3f); Back.Add(E, 0); } else if (As == TEXT("water")) Wet_.Add(E);
	}
	if (!Gm->Beaten.Contains(TEXT("odran")))
	{
		const auto& B = List(TEXT("BOSS_AT")); FEmSpawn S; S.Type = TEXT("odran"); S.X = Num(B, 0) + Ox; S.Z = Num(B, 2); S.Yaw = Num(B, 3); S.bStill = true; auto* E = Gm->SpawnFoe(S, At(Num(B, 0), Num(B, 1), Num(B, 2))); By.Add(TEXT("odran"), E); E->GetCharacterMovement()->bCanWalkOffLedges = false; // the broken bell he wears over his head
		auto* Me = E->GetMesh(); if (Me->GetBoneIndex(TEXT("head")) != INDEX_NONE) { Me->TickAnimation(0, false); Me->RefreshBoneTransforms(); auto* C = NewObject<UStaticMeshComponent>(E); C->SetStaticMesh(Kit(TEXT("crown"))); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetupAttachment(Me, TEXT("head")); C->RegisterComponent(); C->SetWorldLocationAndRotation(Me->GetSocketLocation(TEXT("head")) + FVector(0, 0, 30 * E->Big), FQuat::Identity); C->SetWorldScale3D(FVector(E->Big)); Crown = C; } else UE_LOG(LogTemp, Warning, TEXT("EMBER odran has no head to put the bell on"));
	}
	Breaks();
}

// ---------------------------------------------------------------- ambushes
void AEmBelfry::Burst(FName Id, bool bEarly)
{
	auto* N = Niches.FindByPredicate([&](const FEmNiche& Q) { return Q.Id == Id; }); if (!N || !N->bShut) return; N->bShut = false; N->M->SetVisibility(false); On(N->B.Get(), false); const FVector W = At(N->P.X, N->P.Y + 1.2, N->P.Z); const FVector2D D(N->bX ? -N->S : 0, N->bX ? 0 : -N->S); PlaySnd(TEXT("stone_crumble"), W, 1.1f, 1.35f); G()->Dust(W, 18, .8f); FEmThrow O; O.S = .26f; O.R = .7f; O.Out = .6f; O.Up = 1.4f; O.F = N->P.Y; O.Dir = D * 3; ThrowStones(W, 30, O, 1); Breaks();
	auto* E = By.FindRef(Id).Get(); if (!E || !E->Alive()) return; E->SetActorHiddenInGame(false); E->GetCharacterMovement()->SetMovementMode(MOVE_Falling); const FVector Dd(D.X, D.Y, 0); E->Home = E->GetActorLocation() + Dd * 140; E->SetActorLocation(E->GetActorLocation() + Dd * 45); if (bEarly) { E->Fell(); E->Pace(.45f); E->Poise *= .4f; } else { E->Set(EEm::Idle); E->Alert(false); E->Push = Dd * 5; E->Cooldown = .5f; }
}
void AEmBelfry::Unwall(FName Id) { auto* N = Lies.FindByPredicate([&](const FEmNiche& Q) { return Q.Id == Id; }); if (!N || !N->bShut) return; N->bShut = false; N->M->SetVisibility(false); On(N->B.Get(), false); Mark(Id.ToString()); const FVector W = At(N->P.X, N->P.Y + 1.3, N->P.Z); G()->Dust(W, 22, 1.2f); G()->Embers(W, 30, .9f, 1.2f, Blue); PlaySnd(TEXT("stone_crumble"), W, 1, .9f); FEmThrow O; O.S = .24f; O.R = 1; O.Out = 1; O.Up = .6f; O.F = N->P.Y; ThrowStones(W, 26, O); Breaks(); }
void AEmBelfry::Bite(bool bStruck)
{
	auto* Gm = G(); auto* Pl = P(); auto& C = Gm->Chests[Mim]; if (C.bOpen) return; C.bOpen = true; Breaks(); const FVector W = MimAt.GetLocation(); PlaySnd(TEXT("chest_open"), W, 1, 1.5f); PlaySnd(TEXT("undead_voice"), W, 1.1f, .6f); const auto& A = List(TEXT("MIMIC")); FEmSpawn S; S.Type = TEXT("mimic"); S.X = Num(A, 1) + Ox; S.Z = Num(A, 3); S.Yaw = Num(A, 4); auto* E = Gm->SpawnFoe(S, W); E->GetCharacterMovement()->bCanWalkOffLedges = false; MimE = E; E->Aware = 1;
	if (!bStruck) { Pl->Face(W, 99, 1); Pl->Set(EEm::Stagger); Pl->Play("hit2", .05f, .8f); Gm->Later.Add({ .16f, [this, W] { auto* Q = P(); FEmBlow B; B.Dmg = 110 * FEmData::Get().Diff.Dmg; B.Dir = (Q->GetActorLocation() - W).GetSafeNormal2D(); B.bTrap = B.bKnock = B.bUnblock = true; B.From = W; Q->Hurt(B, Q->Chest()); } }); E->Set(EEm::Chase); E->Cooldown = 1.5f; } else E->Stun();
	if (auto* R = C.Root.Get()) { TArray<USceneComponent*> L; R->GetChildrenComponents(true, L); for (auto* Q : L) if (auto* B = ::Cast<UPrimitiveComponent>(Q)) B->SetCollisionEnabled(ECollisionEnabled::NoCollision); const float Yw = S.Yaw; R->SetWorldLocationAndRotation(E->Feet() - EmDir(Yw) * 34 + FVector(0, 0, E->Height * 52), EmRot(-.35f, Yw, 0)); R->SetWorldScale3D(FVector(.86f)); R->AttachToComponent(E->GetMesh(), FAttachmentTransformRules::KeepWorldTransform, E->UpperRoot); }
}
void AEmBelfry::OnRouse(AEmFoe* E) { if (E->State != EEm::Wait) return; PlaySnd(TEXT("stone_crumble"), E->Feet(), .8f, 1.5f); G()->Dust(E->Chest(), 12, .7f); E->Set(EEm::Idle); E->Play("idle2h", .2f); E->Alert(false); E->Cooldown = .9f; Back.Remove(E); }

// ---------------------------------------------------------------- bells
void AEmBelfry::Ring(FName Id)
{
	auto* Gm = G(); auto* Pl = P(); if (Has(Id) || FallT >= 0) return; const auto* Q = Bells.FindByPredicate([&](const FEmBell& B) { return B.Id == Id; }); Pl->Set(EEm::Interact); Pl->Face(At(Q->P.X, Q->P.Y, Q->P.Z), 99, 1); Pl->Play("cast", .2f, .55f);
	Gm->Later.Add({ .5f, [this, Id] {
		auto* Gm = G(); auto* B = Bells.FindByPredicate([&](const FEmBell& E) { return E.Id == Id; }); if (!B) return; Mark(Id.ToString()); B->T = 0; B->A = .55f; const FVector W = At(B->P.X, B->P.Y + B->H - 1, B->P.Z); PlaySnd(TEXT("bell"), W, 1.4f, Id == TEXT("small") ? 1.5f : Id == TEXT("b1") ? .95f : Id == TEXT("b2") ? .84f : .75f, 14); Gm->Embers(W, 40, 1, 1.4f, Blue); Gm->Gleam(W, 60, 1600, 1.2f, Pale); Gm->Circle(At(B->P.X, B->P.Y, B->P.Z), 9, 1.5f, 1); P()->ShakeCam(.35f); Gm->Quest(); UE_LOG(LogTemp, Display, TEXT("EMBER bell %s answers, %d of 3"), *Id.ToString(), Rung());
		if (Id == TEXT("small")) { Gm->Later.Add({ 1.3f, [this] { auto* M = G(); M->Banner = TEXT("몸이 가벼워졌다"); M->BannerT = 0; M->Toast(P()->PadOr(TEXT("V"), TEXT("LT")) + TEXT("  도약 — 종의 울림이 닿는 곳에서는 뛰어오를 수 있다")); M->Embers(P()->Chest(), 40, .5f, 1.6f, Blue); M->Sound(TEXT("holy"), nullptr, .6f); } }); return; }
		const int32 N = Rung(); if (N < 3) Gm->Later.Add({ 1.2f, [Gm, N] { Gm->Banner = FString::Printf(TEXT("종이 응답했다   %d / 3"), N); Gm->BannerT = 0; } }); if (Id == TEXT("b2")) Gm->Later.Add({ 1.6f, [this] { if (auto* E = By.FindRef(TEXT("s2")).Get()) if (E->Alive() && E->State == EEm::Wait) OnRouse(E); } });
		if (Id == TEXT("b3")) Gm->Later.Add({ 1.5f, [this] { for (auto& W_ : Wet_) if (W_.IsValid() && W_->State == EEm::Sleep) G()->Later.Add({ Rr(0, 1.6f), [W_] { if (W_.IsValid() && W_->Alive() && W_->State == EEm::Sleep) W_->Alert(false); } }); } }); if (N == 3) Gm->Later.Add({ 3.4f, [this] { Fall(); } });
	} });
}
// three have answered: the great one comes down
void AEmBelfry::Fall()
{
	auto* Gm = G(); auto* Pl = P(); if (FallT >= 0 || Has(TEXT("fall")) || !bOn) return; if (!Pl->Alive() || Gm->Scr != EScr::Play || !Gm->bPlay) { Gm->Later.Add({ 1, [this] { Fall(); } }); return; } FallT = 0; FallS = 0; FallV = 0; Pl->ToFree(); Pl->Vel = FVector::ZeroVector; Pl->Lock = nullptr; Gm->Sound(TEXT("gate"), nullptr, 1, .5f);
	FEmFilm F; F.Dur = 6.6f; F.bHard = true; F.Up = [this](float Tt, FVector& C, FVector& L, float& V) { const double Y = Great->GetComponentLocation().Z / 100 - 2.4; if (Tt < 2.62f) { C = At(4.7, 27.9 + Tt * .25, 4.1); L = At(0, FMath::Max(22., Y), 0); V = 62; } else { C = At(4.1 + (Tt - 2.6) * .05, 16.6, 3.5); /* within the shaft: from the gallery a pier fills half the picture */ L = At(0, Tt < 3.6f ? FMath::Clamp(Y, 13., 18.) : 12.6 - FMath::Min(2., Tt - 3.6), 0); V = 64; } };
	F.End = [this] { Mark(TEXT("fall")); Mark(TEXT("s2")); Recall(); for (auto& Q : Gates) if (Q.bBars) { Q.K = 0; MoveGate(Q); } Level = 11.6f; Water->SetVisibility(true); G()->Quest(); G()->Toast(TEXT("어딘가 아래에서 창살이 올라간다")); G()->Sound(TEXT("gate"), nullptr, .7f, .8f); UE_LOG(LogTemp, Display, TEXT("EMBER the great bell lies on the floor")); }; Gm->Roll(MoveTemp(F));
}
void AEmBelfry::Falling(float Dt)
{
	auto* Gm = G(); FallT += Dt; auto Sw = [&](double Y) { return At(0, Y, 0); }; auto Say = [&](const TCHAR* N, double Y, float V, float R) { PlaySnd(N, Sw(Y), V, R, 14); };
	if (!FallS) { Great->SetWorldRotation(EmRot(0, 0, FMath::Sin(FallT * 17) * .012f * FallT)); if (FallT > 1.35f) { FallS = 1; GreatC->SetVisibility(false); Say(TEXT("parry"), 37, 1.2f, .45f); Say(TEXT("gate"), 37, 1.2f, .7f); Gm->Sparks(Sw(37), FVector::UpVector, 40); FEmThrow O; O.S = .3f; O.R = 1.6f; O.Out = 1; O.Up = 0; O.F = 12; ThrowStones(Sw(37.4), 20, O); } return; } if (FallS > 3) return;
	FallV += 13 * Dt; FVector A = Great->GetComponentLocation(); A.Z -= FallV * Dt * 100; Great->SetWorldLocation(A); Great->AddWorldRotation(FRotator(Dt * 2, 0, Dt * 3)); const double Y = A.Z / 100, Mouth = Y - 4.4;
	if (FallS == 1 && Mouth < 28.1) { FallS = 2; FallV *= .8f; DropSlab(Bridge); Say(TEXT("boss_slam"), 28, 1.3f, 1); Say(TEXT("stone_crumble"), 28, 1.2f, .8f); Say(TEXT("bell"), 28, 1.2f, .5f); P()->ShakeCam(.8f); Gm->Dust(Sw(28), 26, 2); FEmThrow O; O.S = .55f; O.R = 2.4f; O.Out = 3; O.Up = 2; O.F = 12; ThrowStones(Sw(27.8), 34, O); }
	if (FallS == 2 && Mouth < 12.7) { FallS = 3; FallV *= .7f; Lid->SetVisibility(false); for (auto& S : LidS) On(S.Get(), false); Say(TEXT("boss_slam"), 13, 1.6f, .7f); Say(TEXT("bell"), 13, 1.6f, .38f); Say(TEXT("stone_crumble"), 13, 1.4f, .6f); Splash(Sw(12.5), 2); for (const FVector4& L : { FVector4(0, 17.6, 0, 120), FVector4(5.6, 15.4, -2.4, 60), FVector4(-4.6, 14.4, -4.4, 60) }) Gm->Gleam(At(L.X, L.Y, L.Z), L.W, 1500, 7, FLinearColor(.42f, .68f, 1)); P()->ShakeCam(1); Gm->Dust(Sw(12.8), 40, 2.6f); Cold(Sw(13), 2.4f); FEmThrow O; O.S = .6f; O.R = 3; O.Out = 5; O.Up = 6; O.F = 12; ThrowStones(Sw(12.6), 50, O); for (int32 I = 0; I < 4; I++) Ripple(At(FMath::Cos(I * 1.6) * 3, 12.5, FMath::Sin(I * 1.6) * 3), .5f); }
	if (Y < 5) { FallS = 4; Say(TEXT("boss_slam"), 2, 1.2f, .5f); Say(TEXT("bell"), 2, 1.2f, .3f); P()->ShakeCam(.7f); A.Z = 300; Great->SetWorldLocation(A); }
}

// ---------------------------------------------------------------- the ways down, up and across
void AEmBelfry::Descend() { auto* Gm = G(); const bool bFirst = !Has(TEXT("seen")); Gm->Sound(TEXT("bell"), nullptr, .9f, .5f); P()->ToFree(); Gm->Bound = TEXT("bell"); Gm->Curtain = [this, bFirst] { auto* M = G(); M->GoTo(TEXT("bell")); M->SpawnAll(); const auto& L = List(TEXT("LANDING")); ToSpot(Num(L, 0), Num(L, 1), Num(L, 2), Num(L, 3)); M->Quest(); M->Store(); if (bFirst) M->Later.Add({ 2.5f, [M] { M->Toast(TEXT("종소리가 발밑에서 울린다")); } }); }; }
void AEmBelfry::Ascend() { P()->ToFree(); G()->Bound = TEXT("beach"); G()->Curtain = [this] { auto* M = G(); M->GoTo(TEXT("beach")); M->SpawnAll(); FVector W = EmAt(WellAt.X + 2.7, 40, WellAt.Y + .6); W.Z = M->Floor(W); P()->Place(W, PI / 2); P()->CamYaw = -PI / 2; M->Quest(); M->Store(); }; }
void AEmBelfry::Climb(bool bUp) { P()->ToFree(); G()->Sound(TEXT("gate"), nullptr, .7f, 1.1f); for (int32 I = 0; I < 3; I++) G()->Later.Add({ .3f + I * .22f, [this] { G()->Sound(TEXT("armor"), nullptr, .4f); } }); G()->Curtain = [this, bUp] { ToSpot(0, bUp ? 28 : 20, 7.45, 0); }; }
void AEmBelfry::Offer(FEmOffer Try)
{
	auto* Gm = G(); if (!bOn) { if (bWellUp && !Gm->Deep && !Gm->InCombat()) { FVector W = P()->Feet(); W.X = WellAt.X * 100; W.Y = WellAt.Y * 100; Try(W, 3, TEXT("우물로 내려가기"), [this] { Descend(); }); } return; }
	Common(Try); const auto& En = List(TEXT("ENTRY")); Try(At(Num(En, 0), Num(En, 1), Num(En, 2)), 1.7f, TEXT("우물을 오르기"), [this] { Ascend(); }); if (FallT < 0) for (auto& B : Bells) if (!Has(B.Id)) { const FName Id = B.Id; Try(At(B.P.X, B.P.Y, B.P.Z), 1.9f, TEXT("종을 울리기"), [this, Id] { Ring(Id); }); }
	const bool bC = Has(TEXT("s3")); if (bC) Try(At(0, 20, 6.7), 1.9f, TEXT("사슬을 타고 오르기"), [this] { Climb(true); }); else Try(At(0, 20, 6.7), 1.9f, TEXT("평형추 사슬을 풀기"), [this] { Mark(TEXT("s3")); G()->Sound(TEXT("gate"), nullptr, 1, .8f); G()->Sound(TEXT("armor"), nullptr, .6f, .6f); P()->ShakeCam(.3f); G()->Toast(TEXT("지름길이 열렸다 · 평형추 사슬")); }); Try(At(0, 28, 6.7), 1.9f, TEXT("사슬을 타고 내려가기"), [this, bC] { if (bC) Climb(false); else G()->Toast(TEXT("사슬이 아래에서 묶여 있다")); });
	if (LiftTo == LiftY)
	{
		const FVector L = Here(P()->Feet()); const bool bOk = Has(TEXT("s5")), bUp = LiftY > 20, bIn = L.X > Lx0 + .1 && L.X < Lx1 - .1 && L.Z > Lz0 + .1 && L.Z < Lz1 - .1 && FMath::Abs(L.Y - LiftY) < .4; auto Move = [this](double To) { LiftTo = float(To); G()->Sound(TEXT("gate"), nullptr, .9f, .6f); };
		if (bIn && bOk) Try(P()->Feet(), 1, bUp ? TEXT("승강기로 내려가기") : TEXT("승강기로 올라가기"), [Move, bUp] { Move(bUp ? Ly0 : Ly1); }); else for (int32 I = 0; I < 2; I++) { const FVector W = At(13.2, I ? Ly1 : Ly0, -13.2); if (!bOk) Try(W, 2, TEXT("지렛대를 당기기"), [this, I] { if (I) { G()->Toast(TEXT("사슬이 아래에서 걸려 있다")); return; } Mark(TEXT("s5")); G()->Sound(TEXT("gate"), nullptr, 1, .7f); G()->Toast(TEXT("지름길이 열렸다 · 종추 승강기")); }); else if (bUp != (I == 1)) Try(W, 2, TEXT("승강기 부르기"), [Move, I] { Move(I ? Ly1 : Ly0); }); }
	}
}
// up in the abbey: the well stands open in the choir once its saint has fallen
void AEmBelfry::Above(float Dt)
{
	auto* Gm = G(); if (Gm->Deep) return; const bool bUp = Gm->Fl(TEXT("stelae")) && Gm->Fl(TEXT("ended")) && !Gm->Deep; if (bUp && !Well.Num())
	{
		FVector W = EmAt(WellAt.X, 40, WellAt.Y); W.Z = Gm->Floor(W); auto Own = [&](UStaticMesh* S, const FVector& At_, const FVector& Sc, UMaterialInterface* M) { auto* C = NewObject<UStaticMeshComponent>(Gm->Fx.Get()); C->SetupAttachment(Gm->Fx->GetRootComponent()); C->SetStaticMesh(S); if (M) C->SetMaterial(0, M); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCanEverAffectNavigation(false); C->RegisterComponent(); C->SetWorldLocation(At_); C->SetWorldScale3D(Sc); Well.Add(C); return C; };
		Own(Kit(TEXT("well")), W, FVector(1), nullptr); Own(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder")), W + FVector(0, 0, 14), FVector(2.8f, 2.8f, .02f), LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Emberfall/Mat/M_blackwater.M_blackwater")))->SetCastShadow(false); auto* Gh = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Emberfall/Mat/M_ghost.M_ghost")); auto* Sp = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")); for (int32 I = 0; I < 11; I++) { const float R = 28 * FMath::Sqrt(float(I)), K = 1.4f - I * .06f; Own(Sp, W + FVector(FMath::Cos(I * 2.4f) * R, FMath::Sin(I * 2.4f) * R, 18), FVector(.05f, .05f, .18f) * K, Gh)->SetCastShadow(false); }
		auto* C = NewObject<UCapsuleComponent>(Gm->Fx.Get()); C->SetupAttachment(Gm->Fx->GetRootComponent()); C->InitCapsuleSize(172, 172); C->SetCollisionObjectType(ECC_WorldDynamic); C->SetCollisionResponseToAllChannels(ECR_Ignore); C->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block); C->CanCharacterStepUpOn = ECB_No; C->RegisterComponent(); C->SetWorldLocation(W + FVector(0, 0, 172)); Well.Add(C); WellL = NewObject<UPointLightComponent>(Gm->Fx.Get()); WellL->SetupAttachment(Gm->Fx->GetRootComponent()); WellL->SetIntensityUnits(ELightUnits::Candelas); WellL->SetIntensity(26); WellL->SetLightColor(FLinearColor(.26f, .56f, 1)); WellL->SetAttenuationRadius(1300); WellL->RegisterComponent(); WellL->SetWorldLocation(W + FVector(0, 0, 110));
	}
	if (bUp && !bLoaded && !Gm->Curtain && Gm->Scr == EScr::Play && !Gm->InCombat() && FVector::Dist2D(Gm->Player->GetActorLocation(), EmAt(WellAt.X, 0, WellAt.Y)) < 3400) Load(); /* so that the way down is short */ if (bUp != bWellUp) { bWellUp = bUp; for (auto& C : Well) { C->SetVisibility(bUp); if (C->IsA<UCapsuleComponent>()) C->SetCollisionEnabled(bUp ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision); } if (WellL) WellL->SetVisibility(bUp); } if (bUp && Well.Num() && FVector::Dist2D(Gm->Player->GetActorLocation(), Well[0]->GetComponentLocation()) < 4500 && FMath::FRand() < Dt * 14) Gm->Embers(Well[0]->GetComponentLocation() + FVector(0, 0, 40), 1, .8f, 1.2f, Blue);
}
void AEmBelfry::Do(FName W) { if (W == TEXT("fall")) Fall(); else if (W == TEXT("down")) Descend(); else if (W == TEXT("up")) Ascend(); else if (W == TEXT("again")) { Recall(); G()->SpawnAll(); } else Ring(W); }

// ---------------------------------------------------------------- black water
bool AEmBelfry::Wet(const FVector& W) const { const FVector L = Here(W); return Level > 12.1f && L.Y < Level - .12f && L.Y > 11.4 && !(L.X < -10.4 && L.Z > 10.4); }
void AEmBelfry::Ripple(const FVector& W, float S) { if (!WaterI) return; const FVector L = Here(W); WaterI->SetVectorParameterValue(*FString::Printf(TEXT("Rip%d"), RipI++ % 4), FLinearColor(L.X, L.Z, GetWorld()->GetRealTimeSeconds(), S)); }
void AEmBelfry::Splash(const FVector& W, float K) { const float Now = GetWorld()->GetTimeSeconds(); if (Now - SplashT < .09f) return; SplashT = Now; PlaySnd(TEXT("wade"), W, FMath::Min(1.f, .25f + K * .5f), K > 1.2f ? Rr(.68f, .78f) : Rr(.92f, 1.08f)); }
void AEmBelfry::Spray(const FVector& W, int32 N) { for (int32 I = 0; I < N; I++) { AEmFx::FBit B; B.P = FVector(W.X + Rr(-20, 20), W.Y + Rr(-20, 20), Level * 100 + 3); B.V = FVector(Rr(-100, 100), Rr(-100, 100), Rr(100, 260)); B.Life = Rr(.25f, .5f); B.Size = Rr(.8f, 2); B.Grav = 1000; B.C = FLinearColor(.12f, .16f, .2f); G()->Fx->Add(1, B); } }
void AEmBelfry::Wade(AEmFighter* F, float V) { const float K = FMath::Min(1.f, V / 5) * (F == P() && P()->bCrouch ? .3f : 1); const FVector W = F->Feet(); Splash(W, .25f + K * .8f); if (F->Flat(P()) < 18) { Ripple(W, .06f + K * .16f); if (K > .4f) Spray(W, 5 * K); } }

// ---------------------------------------------------------------- traps: seen or heard beforehand, half a second, then the strike
void AEmBelfry::Traps(float Dt)
{
	auto* Gm = G(); auto* Pl = P(); const FVector L = Here(Pl->Feet()); auto Near_ = [&](const FVector& Q, double R) { return FMath::Abs(Q.X - L.X) < R && FMath::Abs(Q.Z - L.Z) < R && FMath::Abs(Q.Y - L.Y) < 7; };
	for (auto& Q : Plates)
	{
		if (Q.S == 0 && !Near_(Q.P, 24) && !Q.A[0].bOn && !Q.A[1].bOn && !Q.A[2].bOn) continue; const double Hx = Q.bX ? .46 : Q.W, Hz = Q.bX ? Q.W : .46; const FVector W = At(Q.P.X, Q.P.Y, Q.P.Z), F = At(Q.From.X, Q.From.Y, Q.From.Z), D(Q.Dir.X, Q.Dir.Z, 0); bool bStep = false; for (auto* E : Bodies(W, 1.4f)) { const FVector A = Here(E->Feet()); if (E->Ground() && FMath::Abs(A.X - Q.P.X) < Hx && FMath::Abs(A.Z - Q.P.Z) < Hz && FMath::Abs(A.Y - Q.P.Y) < .3) bStep = true; }
		if (Q.S == 0 && bStep) { Q.S = 1; Q.T = 0; PlaySnd(TEXT("gate"), W, .5f, 2); PlaySnd(TEXT("ui_click"), W, .7f, .6f); Gm->Dust(W, 3, .3f); } else if (Q.S == 1 && (Q.T += Dt) > .5f) { Q.S = 2; Q.T = 0; PlaySnd(TEXT("whoosh_heavy"), F, 1, 1.7f); Gm->Dust(F, 4, .3f); for (int32 K = 0; K < 3; K++) { auto& A = Q.A[K]; A.bOn = true; A.bStuck = false; A.T = 0; A.Hit.Reset(); A.P = F + FVector(Q.bX ? 0 : (K - 1) * 42, Q.bX ? (K - 1) * 42 : 0, 0); A.M->SetVisibility(true); A.M->SetWorldLocation(A.P); } } else if (Q.S == 2 && (Q.T += Dt) > 2.6f && !bStep) { Q.S = 0; PlaySnd(TEXT("gate"), W, .25f, 1.7f); }
		Q.Top->SetWorldLocation(FMath::VInterpTo(Q.Top->GetComponentLocation(), W + FVector(0, 0, Q.S == 0 ? 2 : -3.5f), Dt, 18));
		for (auto& A : Q.A)
		{
			if (!A.bOn) continue; A.T += Dt; if (A.bStuck) { if (A.T > 7) { A.bOn = false; A.M->SetVisibility(false); } continue; } const FVector To = A.P + D * 2700 * Dt; for (auto* E : Bodies(A.P - FVector(0, 0, 100), 2.2f)) { if (A.Hit.Contains(E)) continue; const FVector C = E->Feet(), N = FMath::ClosestPointOnSegment(FVector(C.X, C.Y, A.P.Z), A.P - D * 30, To + D * 30); const float H = E->Height * 100 * (E == Pl && Pl->bCrouch ? .72f : 1); if (FVector::Dist2D(N, C) < E->Radius * 100 + 7 && A.P.Z > C.Z && A.P.Z < C.Z + H) { A.Hit.Add(E); if (HurtBy(E, 70, D, F)) { A.bOn = false; A.M->SetVisibility(false); } } }
			if (!A.bOn) continue; if (A.T > .05f && !Gm->See(A.P, To)) { A.bStuck = true; A.T = 0; PlaySnd(TEXT("hit_stone"), A.P, .5f, 1.4f); Gm->Sparks(A.P, -D, 6); continue; } A.P = To; A.M->SetWorldLocation(To); if (A.T > 3) { A.bOn = false; A.M->SetVisibility(false); }
		}
	}
	for (auto& Q : Spikes)
	{
		if (Q.S == 0 && !Near_(Q.P, 16)) continue; const FVector W = At(Q.P.X, Q.P.Y, Q.P.Z); auto In = [&](AEmFighter* E, float K) { const FVector A = Here(E->Feet()); return FMath::Abs(A.X - Q.P.X) < Q.Hx + K && FMath::Abs(A.Z - Q.P.Z) < Q.Hz + K; }; double Up = 0; Q.T += Dt;
		if (Q.S == 0) { for (auto* E : Bodies(W, 3)) if (E->Ground() && In(E, 0) && FMath::Abs(E->Feet().Z - W.Z) < 25) { Q.S = 1; Q.T = 0; PlaySnd(TEXT("gate"), W, .7f, 1.9f); break; } } else if (Q.S == 1) { Up = Rr(0, .05f); if (Q.T > .5f) { Q.S = 2; Q.T = 0; Q.Hit.Reset(); PlaySnd(TEXT("whoosh_heavy"), W, .8f, 1.5f); PlaySnd(TEXT("hit_armor"), W, .5f, 1.5f); } }
		else if (Q.S == 2) { Up = FMath::Min(.77, Q.T * 11.); if (Q.T < .7f) for (auto* E : Bodies(W, 3)) if (!Q.Hit.Contains(E) && In(E, .1f) && E->Feet().Z - W.Z < 50) { FVector D = (E->Feet() - W).GetSafeNormal2D(); if (D.IsZero()) D = FVector(0, 1, 0); if (HurtBy(E, 80, D, W)) Q.Hit.Add(E); } if (Q.T > 1.3f) { Q.S = 3; Q.T = 0; } } else { Up = FMath::Max(0., .77 - Q.T * .7); if (Q.T > 1.4f) Q.S = 0; } Q.M->SetWorldLocation(At(Q.P.X, Q.P.Y - .77 + Up, Q.P.Z));
	}
	if (bWire) { if (FMath::Abs(L.X + 1.6) < 4 && FMath::Abs(L.Y - 28.3) < 7 && L.Z > 11 && L.Z < 20) { const float S = FMath::Sign(L.X + 1.6); if (WirePx && S && S != WirePx && L.Y < 28.35 && L.Y > 27.3) { bWire = false; WireM->SetVisibility(false); const FVector W = At(-1.6, 28.32, L.Z); for (int32 I = 0; I < 5; I++) Gm->Later.Add({ .01f + I * .11f, [this, W, I] { PlaySnd(TEXT("bell"), W, .5f, FMath::Min(2.f, 1.6f + I * .1f)); } }); Gm->Sparks(W, FVector::UpVector, 8); Pl->Nz = FMath::Max(Pl->Nz, 9.f); Gm->Later.Add({ .35f, [this] { for (const TCHAR* Id : { TEXT("z1"), TEXT("z2"), TEXT("z3") }) if (auto* E = By.FindRef(Id).Get()) if (E->Alive()) E->Alert(false); } }); } if (S) WirePx = S; } else WirePx = 0; }
	for (auto& C : Cages)
	{
		const bool bNear = Near_(FVector(C.X, C.Top - 3, C.Z), 26); if (bNear) { C.A = C.Amp * FMath::Sin(T * 1.55f + C.Ph); C.G->SetWorldRotation(EmRot(C.A, 0, C.A * .7f)); if (C.Amp > (C.S == 0 ? .035f : .012f)) C.Amp *= FMath::Exp(-.5f * Dt); } auto* E = C.E.Get(); if (!E || !E->Alive() || C.S == 2) continue;
		if (C.S == 0) { FVector A = At(C.X + FMath::Sin(C.A * .7f) * 2.5, C.Top - 2.57, C.Z - FMath::Sin(C.A) * 2.5); const double Fy = A.Z / 100; A.Z += E->GetCapsuleComponent()->GetScaledCapsuleHalfHeight(); E->SetActorLocation(A); if (Gm->bPlay && Pl->Alive() && FVector2D(C.X - L.X, C.Z - L.Z).Size() < 2.2 && L.Y < Fy - .8 && L.Y > Fy - 4) { C.S = 1; C.T = 0; C.Amp = .32f; auto* M = E->GetCharacterMovement(); M->SetMovementMode(MOVE_Falling); M->Velocity = FVector(0, 0, -100); E->Play("hit2", .1f, .25f); PlaySnd(TEXT("gate"), A, 1, 1.6f); PlaySnd(*E->D.Voice, A, .9f); Gm->Dust(A, 6, .4f); } }
		else if ((C.T += Dt) > .1f && E->Ground()) { C.S = 2; E->Home = E->GetActorLocation(); E->Fell(); }
	}
	for (auto& Q : Pend)
	{
		const float W = 2 * PI / Q.T, A = Q.A * FMath::Sin(W * T + Q.Ph), Va = FMath::Cos(W * T + Q.Ph); Q.G->SetWorldRotation(EmRot(-A, 0, 0)); if (!Near_(FVector(Q.P.X, 29, 0), 22)) continue; Q.Cd -= Dt; const FVector C = At(Q.P.X, Q.P.Y - FMath::Cos(A) * Q.L, FMath::Sin(A) * Q.L); if (const float S = FMath::Sign(A); S != Q.Sg) { Q.Sg = S; PlaySnd(TEXT("whoosh_heavy"), C, .55f, .55f); PlaySnd(TEXT("armor"), C, .3f, .6f); } if (Q.Cd > 0) continue;
		for (auto* E : Bodies(FVector(C.X, C.Y, 2800), 2.2f)) { const FVector F = E->Feet(); const FVector N(F.X, F.Y, FMath::Clamp(C.Z, F.Z, F.Z + E->Height * 100)); if (FVector::Dist(N, C) > 52 + E->Radius * 100) continue; const FVector D(0, FMath::Sign(Va), 0); if (!HurtBy(E, 95, D, C - D * 100)) continue; Q.Cd = .9f; E->Push = D * 7 + FVector(Rr(-.5f, .5f), 0, 0); Pl->ShakeCam(.5f); PlaySnd(TEXT("hit_armor"), C, .9f, .6f); }
	}
	for (int32 I = 0; I < Crumble.Num(); I++) { auto& S = Crumble[I]; TickSlab(S, Dt); if (S.State || !Pl->Ground() || L.X < S.X0 - .1 || L.X > S.X1 + .1 || L.Z < S.Z0 - .1 || L.Z > S.Z1 + .1 || FMath::Abs(L.Y - S.Y) > .15) continue; S.State = 1; S.T = 0; const FVector W = At((S.X0 + S.X1) / 2, S.Y, (S.Z0 + S.Z1) / 2); PlaySnd(TEXT("stone_crumble"), W, .9f, 1.2f); Gm->Dust(W, 8, .7f); Pl->ShakeCam(.2f); Gm->Later.Add({ .55f, [this, I, W] { auto& Q = Crumble[I]; if (Q.State != 1) return; DropSlab(Q); Mark(Q.Id.ToString()); PlaySnd(TEXT("boss_slam"), W, .6f, 1.1f); PlaySnd(TEXT("stone_crumble"), W, 1, .8f); G()->Dust(W, 16, 1.1f); FEmThrow O; O.S = .22f; O.R = 1; O.Out = 1; O.Up = .4f; O.F = Q.Y - 8; ThrowStones(W - FVector(0, 0, 20), 16, O); } }); }
}

// ---------------------------------------------------------------- cold fire: what the priests throw and what the hammer calls out of the floor
bool AEmBelfry::Act(FName W, AEmFoe* E, const FVector& W0, float R)
{
	if (W == TEXT("orb")) { Orb(E); return true; } if (W == TEXT("toll")) { Toll(E, W0); return true; } if (W == TEXT("sea")) { Sea(E); return true; }
	if (W == TEXT("slam") && E->D.Type == TEXT("odran") && E->Phase > 2) for (auto& Q : Plinths) if (Q.M->IsVisible() && FVector::Dist2D(At(Q.X, 0, Q.Z), W0) < (R * .6f + 1) * 100) { Q.M->SetVisibility(false); On(Q.S.Get(), false); FEmThrow O; O.S = .42f; O.R = .8f; O.Out = 4; O.Up = 3; O.Life = 4; ThrowStones(At(Q.X, .6, Q.Z), 22, O); G()->Dust(At(Q.X, .3, Q.Z), 16, 1.2f); PlaySnd(TEXT("stone_crumble"), W0, 1.1f, .8f); } return false;
}
void AEmBelfry::Orb(AEmFoe* E)
{
	FEmOrb O; O.P = E->MeshL ? E->Hand(false).GetLocation() : E->Chest(); O.P.Z = E->Feet().Z + E->Height * 80; O.D = (P()->Chest() - O.P).GetSafeNormal(); O.By = E; auto* L = NewObject<UPointLightComponent>(this); L->SetupAttachment(RootComponent); L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(15); L->SetLightColor(Pale); L->SetAttenuationRadius(800); L->SetCastShadows(false); L->RegisterComponent(); L->SetWorldLocation(O.P); O.L = L;
	auto* C = NewObject<UStaticMeshComponent>(this); C->SetupAttachment(RootComponent); C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"))); auto* M = UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Emberfall/Mat/M_ghost.M_ghost")), this); M->SetVectorParameterValue(TEXT("Tint"), FLinearColor(.3f, .9f, 3)); C->SetMaterial(0, M); C->SetCastShadow(false); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetWorldScale3D(FVector(.22f)); C->RegisterComponent(); C->SetWorldLocation(O.P); O.M = C; Orbs.Add(O); PlaySnd(TEXT("whoosh_heavy"), O.P, .7f, .75f); PlaySnd(TEXT("magic_cast"), O.P, .5f, 1.5f);
}
void AEmBelfry::Boom(const FVector& W) { Cold(W, .65f); PlaySnd(TEXT("fireball_hit"), W, .7f, 1.35f); P()->ShakeCam(.2f); }
void AEmBelfry::Toll(AEmFoe* E, const FVector& A)
{
	auto One = [this](AEmFoe* By_, FVector C) { C.Z = 0; PlaySnd(TEXT("bell"), C, 1, .55f, 9); PlaySnd(TEXT("fireball_hit"), C, .8f, .8f); Cold(C + FVector(0, 0, 40), .9f); P()->ShakeCam(.5f); FEmSurge S; S.C = C; S.By = By_; S.Max = 13 + FVector2D(C.X / 100 - Ox, C.Y / 100).Size() * .6f; bool Us[4] = {}; for (auto& Q : Surges) Us[Q.I] = true; for (int32 I = 3; I >= 0; I--) if (!Us[I]) S.I = I; Surges.Add(S); }; One(E, A); if (E->Phase > 1) { TWeakObjectPtr<AEmFoe> W = E; G()->Later.Add({ .95f, [One, W, A] { if (W.IsValid() && W->Alive()) One(W.Get(), A); } }); }
}
void AEmBelfry::Sea(AEmFoe* E) { if (SeaT >= 0) return; SeaT = 0; SeaE = E; bSeaHit = bSeaCue = false; Sheet->SetVisibility(true); PlaySnd(TEXT("bell"), E->Feet(), 1.2f, .5f, 12); PlaySnd(TEXT("magic_cast"), E->Feet(), 1, .55f, 8); }
void AEmBelfry::Rite(float Dt)
{
	auto* Gm = G(); auto* Pl = P(); const float Df = FEmData::Get().Diff.Dmg;
	for (int32 I = Orbs.Num() - 1; I >= 0; I--)
	{
		auto& O = Orbs[I]; O.T += Dt; AEmFoe* E = O.By.Get(); AEmFighter* To = O.bBack ? static_cast<AEmFighter*>(E) : Pl; if (To && To->Alive() && O.T < 1.5f) O.D = FMath::Lerp(O.D, (To->Chest() - O.P).GetSafeNormal(), FMath::Min(1.f, Dt * (O.bBack ? 5 : 1.15f))).GetSafeNormal(); const FVector Q = O.P + O.D * O.Sp * 100 * Dt; O.M->SetWorldLocation(O.P); O.M->SetWorldScale3D(FVector(.22f * (1 + .1f * FMath::Sin(O.T * 40)))); O.L->SetWorldLocation(O.P); Gm->Embers(O.P, FMath::FRand() < Dt * 90 ? 2 : 0, .07f, .5f, Blue); bool bEnd = false;
		if (!O.bBack && !O.bCued) { const FVector D = Pl->Chest() - O.P; if ((D | O.D) > 0 && (D.Size() / 100 - .7f) / O.Sp < Cue) { O.bCued = true; Gm->Glint(O.P); } }
		auto Meets = [&](AEmFighter* B) { const float Y = (O.P.Z - B->Feet().Z) / 100; return B->Alive() && FVector::Dist2D(O.P, B->GetActorLocation()) < (B->Radius + .3f) * 100 && Y > -.2f && Y < B->Height + .15f; };
		if (O.bBack) { for (auto* B : Gm->Foes) if (!B->IsHidden() && Meets(B)) { FEmBlow H; H.Dmg = Pl->Atk(1.7f); H.Poise = 90; H.Dir = O.D.GetSafeNormal2D(); H.Src = Pl; H.bHeavy = true; B->Hurt(H, O.P); bEnd = true; break; } }
		else if (!O.bPast && Meets(Pl)) { FEmBlow H; H.Dmg = (E ? E->D.Dmg : 78) * Df; H.Dir = O.D.GetSafeNormal2D(); H.bTrap = true; H.From = O.P - O.D * 100; const auto R = Pl->Hurt(H, O.P); if (R == EEmHit::Parry && E) { O.bBack = true; O.Sp = 19; O.T = 0; O.D = (E->Chest() - O.P).GetSafeNormal(); Cold(O.P, .5f); continue; } if (R != EEmHit::Dodge && R != EEmHit::None) bEnd = true; else O.bPast = true; }
		if (bEnd || O.T > 3.2f || !Gm->See(O.P, Q)) { Boom(O.P); O.L->DestroyComponent(); O.M->DestroyComponent(); Orbs.RemoveAt(I); continue; } O.P = Q;
	}
	const FVector F = Pl->Feet(); for (int32 I = Surges.Num() - 1; I >= 0; I--)
	{
		auto& S = Surges[I]; const bool bThird = S.By.IsValid() && S.By->Alive() && S.By->Phase > 2; bool bEnd = false; S.R += S.D * 8.5f * Dt; if (S.D > 0 && S.R > S.Max) { if (bThird) { S.D = -1; S.bHit = false; } else bEnd = true; } if (S.R < .3f) bEnd = true; auto* M = SurgeM[S.I].Get(); if (bEnd) { M->SetVisibility(false); Surges.RemoveAt(I); continue; }
		const float K = S.D > 0 ? FMath::Min(1.f, (S.Max - S.R) / 2.5f + (bThird ? .6f : 0)) : FMath::Min(1.f, S.R / 2); M->SetVisibility(true); M->SetWorldLocation(FVector(S.C.X, S.C.Y, 42)); M->SetWorldScale3D(FVector(S.R * 2, S.R * 2, .9f)); SurgeI[S.I]->SetScalarParameterValue(TEXT("On"), FMath::Max(.02f, K)); SurgeI[S.I]->SetVectorParameterValue(TEXT("Tint"), FLinearColor(.4f, 1.6f, 5.5f, 0));
		const FVector D(F.X - S.C.X, F.Y - S.C.Y, 0); const float L = D.Size() / 100; if (!S.bHit && Pl->Alive() && FMath::Abs(L - S.R) < .42f && F.Z < 50) { FEmBlow B; B.Dir = D.GetSafeNormal() * S.D; B.Dmg = (S.By.IsValid() ? S.By->D.Dmg : 150) * .62f * Df; B.bTrap = true; B.From = F - B.Dir * 150; const auto R = Pl->Hurt(B, Pl->Chest()); if (R != EEmHit::Dodge && R != EEmHit::None) S.bHit = true; } if (FMath::FRand() < Dt * 50) { const float A = Rr(0, 6.28f); Gm->Embers(S.C + EmDir(A) * S.R * 100 + FVector(0, 0, 20), 1, .1f, 1.4f, Blue); }
	}
	if (SeaT < 0) return; const float Was = SeaT; SeaT += Dt; const float Tt = SeaT; SheetI->SetScalarParameterValue(TEXT("K"), Tt < SeaAt ? FMath::Min(1.f, Tt / 1.2f) * (.8f + .2f * FMath::Sin(Tt * 22)) : FMath::Max(0.f, 1 - (Tt - SeaAt) * 1.2f)); SheetI->SetScalarParameterValue(TEXT("F"), Tt < SeaAt ? 0 : FMath::Max(0.f, 1 - FMath::Square((Tt - SeaAt) / .75f))); auto* E = SeaE.Get(); if ((!E || !E->Alive()) && Tt < SeaAt) { SeaT = -1; Sheet->SetVisibility(false); return; }
	if (!bSeaCue && Tt > SeaAt - Cue) { bSeaCue = true; Gm->Glint(F + FVector(0, 0, 10)); Gm->Sound(TEXT("parry"), nullptr, .5f, .7f); } if (Tt >= SeaAt && Was < SeaAt) { Gm->Sound(TEXT("fireball_hit"), nullptr, 1.2f, .6f); Pl->ShakeCam(.8f); for (int32 I = 0; I < 26; I++) { const float A = I * 2.4f, R = FMath::Sqrt(I / 26.f) * 12.4f; Gm->Embers(At(FMath::Cos(A) * R, .2, FMath::Sin(A) * R), 7, .5f, 3, Blue); } Gm->Gleam(At(0, 2.4, 0), 160, 3000, .8f, Pale); }
	if (Tt >= SeaAt && Tt < SeaAt + .26f && !bSeaHit && Pl->Alive() && F.Z < 30 && Gm->Boss) { FEmBlow B; B.Dmg = E->D.Dmg * .85f * Df; B.Dir = -EmDir(Pl->Yaw); B.bTrap = B.bKnock = B.bUnblock = true; B.From = F + EmDir(Pl->Yaw) * 100; const auto R = Pl->Hurt(B, Pl->Chest()); if (R != EEmHit::Dodge && R != EEmHit::None) bSeaHit = true; } if (Tt > SeaAt + .9f) { SeaT = -1; Sheet->SetVisibility(false); }
}
void AEmBelfry::Won(FName Who)
{
	auto* Gm = G(); Gm->Later.Add({ 6, [this] { Reveal(); G()->Embers(At(0, .6, 0), 60, .6f, 3); G()->Sound(TEXT("shrine_light"), nullptr, .7f); G()->Quest(); } }); const TCHAR* L[] = { TEXT("그는 도망치지 않았다. 종이 석상을 깨울 줄 알고, 온몸으로 종을 막았다."), TEXT("이제 아무도 막지 않는 종이, 아무도 부르지 않고 한 번 울렸다."), TEXT("물이 멎고, 위에서 바람이 내려왔다.") }; for (int32 I = 0; I < 3; I++) Gm->Later.Add({ 8.5f + I * 4.2f, [Gm, S = FString(L[I])] { Gm->Toast(S); } }); Gm->Later.Add({ 9.6f, [this] { PlaySnd(TEXT("bell"), At(0, 4, -9), 1, .6f, 16); } });
}

// ---------------------------------------------------------------- frame
void AEmBelfry::Frame(float Dt)
{
	auto* Gm = G(); auto* Pl = P(); const FVector L = Here(Pl->Feet()); if (FallT >= 0) Falling(Dt); TickSlab(Bridge, Dt); if (FallT < 0 && Level > 11.5f && Has(TEXT("fall"))) { Level -= Dt * .16f; Water->SetWorldLocation(At(0, Level, 0)); if (Level <= 11.5f) { Level = 11.5f; Water->SetVisibility(false); } }
	const bool bWet = Wet(Pl->Feet()); if (bWet != Pl->bWet) { Pl->bWet = bWet; if (bWet) { Splash(Pl->Feet(), 1); Ripple(Pl->Feet(), .3f); Spray(Pl->Feet(), 10); } }
	for (auto& B : Bells) if (B.T < 14) { B.T += Dt; const float A = B.T > 14 ? 0 : B.A * FMath::Exp(-B.T * .32f) * FMath::Sin(B.T * 3.6f / FMath::Sqrt(B.R)); B.G->SetRelativeRotation(EmRot(A, 0, 0)); B.Sw->SetRelativeRotation(EmRot(-A * .7f, 0, 0)); }
	if (LiftTo != LiftY) { const float D = FMath::Sign(LiftTo - LiftY); const bool bUnder = D < 0 && L.X > Lx0 - .3 && L.X < Lx1 + .3 && L.Z > Lz0 - .3 && L.Z < Lz1 + .3 && L.Y < LiftY - .3 && L.Y > LiftY - 2.4; if (!bUnder) { LiftY = FMath::FInterpConstantTo(LiftY, LiftTo, Dt, 3); const FVector W = At(15.5, LiftY, -15.5); if ((LiftSn -= Dt) < 0) { LiftSn = 1.1f; PlaySnd(TEXT("gate"), W, .5f, .55f); } if (LiftY == LiftTo) PlaySnd(TEXT("land"), W, .8f, .7f); MoveLift(); } }
	GuardK += ((FMath::Abs(LiftY - Ly1) < .05 ? -1.06f : 0) - GuardK) * FMath::Min(1.f, Dt * 5); Guard->SetWorldLocation(At(Lx0 + .02, Ly1 + GuardK, -15.5)); for (auto& Q : Levers) Q->SetWorldRotation(FMath::QInterpTo(Q->GetComponentQuat(), EmRot(LiftTo > 20 ? -.6f : .6f, 0, 0), Dt, 5));
	Traps(Dt); Rite(Dt); const bool bLive = Gm->bPlay && Pl->Alive();
	for (int32 I = 0; I < Niches.Num(); I++) { auto& N = Niches[I]; auto* E = By.FindRef(N.Id).Get(); if (!N.bShut || !E || !E->Alive() || !bLive || FMath::Abs(L.Y - N.P.Y) > 1.6) continue; const float W = (N.bX ? L.X - N.P.X : L.Z - N.P.Z) * -N.S, S = N.bX ? L.Z - N.P.Z : L.X - N.P.X; if (W < -.2f) continue; const float D = FMath::Sqrt(W * W + S * S); if (D < 5.5f && FMath::FRand() < Dt * .55f) PlaySnd(TEXT("hit_stone"), At(N.P.X, N.P.Y + 1.2, N.P.Z), .16f, 1.9f); if (D < 2.6f && FMath::Abs(S) < (Pl->bCrouch ? 1.1f : 2) && W < 2.5f) Burst(N.Id, false); }
	{ TArray<AEmFoe*> Up; for (auto& Q : Back) if (Q.Key->State == EEm::Wait && bLive && Q.Key->Alive() && FMath::Abs(Q.Key->Feet().Z - Pl->Feet().Z) < 150) { const bool bB = Q.Key->Flat(Pl) < 7 && FMath::Abs(Pl->AngleTo(Q.Key->GetActorLocation())) > 1.75f && !Gm->OnScreen(Q.Key); Q.Value = bB ? Q.Value + Dt : FMath::Max(0.f, Q.Value - Dt); if (Q.Value > .4f) Up.Add(Q.Key); } for (auto* E : Up) OnRouse(E); }
	for (int32 I = Wet_.Num() - 1; I >= 0; I--) { auto* E = Wet_[I].Get(); if (!E) { Wet_.RemoveAtSwap(I); continue; } if (E->State != EEm::Sleep) { if (Wet(E->Feet())) { Splash(E->Feet(), 1.3f); Spray(E->Feet(), 14); Ripple(E->Feet(), .4f); } Wet_.RemoveAtSwap(I); continue; } if (Level > 12.1f && FMath::Abs(E->Feet().Z - Pl->Feet().Z) < 500 && E->Flat(Pl) < 15 && FMath::FRand() < Dt * .8f) { Ripple(E->Feet() + FVector(Rr(-30, 30), Rr(-30, 30), 0), .07f); if (FMath::FRand() < .4f) Splash(E->Feet(), .1f); } }
	if (auto* E = MimE.Get()) { auto& C = Gm->Chests[Mim]; if (!E->Alive() && !Has(TEXT("m1"))) { Mark(TEXT("m1")); Gm->Later.Add({ 1.4f, [Gm] { Gm->Give("talisman", "echo"); } }); } if (E->bGone && C.Root.IsValid()) C.Root->SetVisibility(false, true); } else if (Mim >= 0 && !Gm->Chests[Mim].bOpen && Gm->Chests[Mim].Lid.IsValid()) Gm->Chests[Mim].Lid->SetRelativeRotation(EmRot(-.055f * FMath::Pow(FMath::Max(0.f, FMath::Sin(T * 1.5f)), 3.f), 0, 0));
	if (auto* E = By.FindRef(TEXT("odran")).Get()) if (E->Alive() && E->State == EEm::Wait && bLive && !Gm->bBossOn && L.Y < 2.4 && Pl->Ground() && FMath::Abs(L.X) < 12.4 && FMath::Abs(L.Z) < 12.4) { By.Remove(TEXT("odran")); Gm->StartBoss(E); }
	if ((Dist -= Dt) < 0) { Dist = Rr(38, 75); if (!Gm->bBossOn && !Has(TEXT("fall"))) PlaySnd(TEXT("bell"), At(0, 34, 0), .3f, .5f, 16); }
}
