#include "EmberCruise.h"
#include "EmberGameMode.h"
#include "EmberFx.h"
#include "Camera/PlayerCameraManager.h"
#include "Algo/Reverse.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollection.h"
#include "Navigation/NavLinkProxy.h"
#include "ProceduralMeshComponent.h"
#include "UObject/UObjectIterator.h"

static float Rr(float A, float B) { return FMath::FRandRange(A, B); }
static float Ease(float X) { X = FMath::Clamp(X, 0.f, 1.f); return X * X * (3 - 2 * X); }
template <class T> static T* Mine(const UWorld* W) { for (TObjectIterator<T> It; It; ++It) if (It->GetWorld() == W && It->IsRegistered()) return *It; return nullptr; }
// which lamps are dead is the same in every state of the ship: a number of its own for each
static double Hs(double I) { const double Q = FMath::Sin(I * 78.233 + 4.1) * 43758.5453; return Q - FMath::FloorToDouble(Q); }
static int32 ZoneOf(double X, double Y) { return Y > 21 ? 3 : X < 15 || (X > 61 && X < 99 && Y > 6.5) ? 1 : 2; }

AEmCruise::AEmCruise()
{
	Key = TEXT("cruise"); Pre = TEXT("s."); ShrineKey = TEXT("SHRINES5"); Ox = 2400; Shrines = { TEXT("aft"), TEXT("salon"), TEXT("helm"), TEXT("halo") }; Last = TEXT("halo");
	FEmBoss R; R.At.Type = TEXT("rowen"); R.Area = TEXT("rowen"); R.Mus = TEXT("mus_combat"); R.Drop = { TEXT("baton") }; R.X0 = 2463; R.X1 = 2489; R.Z0 = -17; R.Z1 = 17; Lesser = { R };
	BossDef.At.Type = TEXT("captain"); BossDef.Area = TEXT("captain"); BossDef.Mus = TEXT("mus_boss"); BossDef.Drop = { TEXT("saber") }; BossDef.X0 = 2449.4f; BossDef.X1 = 2474.6f; BossDef.Z0 = -12.6f; BossDef.Z1 = 12.6f;
	Air.Fog = FLinearColor(.016f, .022f, .032f); Air.Sky = FLinearColor(.5f, .66f, 1); Air.Density = .009f; Air.Falloff = .045f; Air.SkyI = .9f; Air.Fill = 3.2f; Air.Sat = .98f; Air.Ext = 1; Air.bSun = false;
}
bool AEmCruise::Open() const { return G()->Rec.F.FindRef(TEXT("c.ember")) > 0; }
bool AEmCruise::Dawn() const { return G()->Beaten.Contains(TEXT("captain")); }
int32 AEmCruise::Power() const { return Has(TEXT("w3")) ? 3 : Has(TEXT("w2")) ? 2 : Has(TEXT("w1")) ? 1 : 0; }
FName AEmCruise::AreaId(const FVector& W) const { const FVector L = Here(W); const double Y = L.Y; return Y > 36 ? "s8" : Y > 25.6 ? "s7" : Y > 20.6 ? "s6" : Y > 17 ? "s5" : Y > 13.4 ? "s4" : Y > 9.8 ? (L.X < -126 ? "s3b" : "s3") : Y > 6.2 ? "s2" : Y > 2.6 ? "s1" : "s0"; }
FVector AEmCruise::Safe(const FVector& W) const { return bSafe && (!P()->Ground() || bSunk) ? SafeP : W; }
bool AEmCruise::Outdoors(const FVector& L) const { for (auto& V : List(TEXT("ROOMS"))) { const auto O = V->AsObject(); const auto R = Nums(O, TEXT("r")); const double Y = O->GetNumberField(TEXT("y")), H = O->GetNumberField(TEXT("h")); if (L.Y > Y - .8 && L.Y < Y + H + .3 && L.X > R[0] - .3 && L.X < R[1] + .3 && L.Z > R[2] - .3 && L.Z < R[3] + .3) return O->HasField(TEXT("open")); } return L.Y > 36; }
void AEmCruise::Set(FName N, float V) { UKismetMaterialLibrary::SetScalarParameterValue(this, Mpc, N, V); }

// ---------------------------------------------------------------- lightning
void AEmCruise::Line(const FVector& A, const FVector& B, float W, float L, float Jag, float Step, bool bFlat, float Life)
{
	if (Bolts.Num() > 160) return; FEmBolt Q; Q.A = A; Q.B = B; Q.W = W; Q.L = L; Q.Jag = Jag; Q.Step = Step; Q.bFlat = bFlat; Q.Life = Life; Q.Seed = Life > 0 ? uint32(FMath::Rand32()) : HashCombineFast(uint32(BeatN), uint32(++LineN) * 7919u); Bolts.Add(Q);
}
// what flies apart where a bolt strikes: arcs over the floor and blue sparks
void AEmCruise::Splash(const FVector& W, float R, int32 N)
{
	const float A0 = Rr(0, 6.28f); for (int32 I = 0; I < N; I++) { const float A = A0 + I * 6.283f / N + Rr(-.3f, .3f), D = R * Rr(.55f, 1.1f) * 100; Line(W + FVector(0, 0, 6), W + FVector(FMath::Cos(A) * D, FMath::Sin(A) * D, 6), .045f, 1, .2f, .3f, true, Rr(.18f, .42f)); }
	for (int32 I = 0; I < N * 4; I++) { AEmFx::FBit B; B.P = W + FVector(0, 0, 8); B.V = (FMath::VRand() + FVector(0, 0, .7f)) * Rr(150, 560); B.V.Z = FMath::Abs(B.V.Z); B.Life = Rr(.25f, .8f); B.Size = Rr(.5f, 1.4f); B.Grav = 900; B.Drag = 1.2f; B.C = FLinearColor(2.6f, 6, 13); B.Len = 1.5f; B.Floor = W.Z; G()->Fx->Add(0, B); }
}
void AEmCruise::Flush(float Dt)
{
	auto* C = BoltM.Get(); LineN = 0; if (Deck_) { const bool b = DeckK > .005f || DeckF > .005f || DeckW > .005f; if (Deck_->IsVisible() != b) Deck_->SetVisibility(b); if (b) { DeckI->SetScalarParameterValue(TEXT("K"), DeckK); DeckI->SetScalarParameterValue(TEXT("F"), DeckF); DeckI->SetScalarParameterValue(TEXT("W"), DeckW); DeckI->SetScalarParameterValue(TEXT("A"), WheelA); } }
	if (!Bolts.Num()) { if (C->IsVisible()) C->SetVisibility(false); return; }
	static TArray<FVector> V, Nn; static TArray<FVector2D> U0, U1; static TArray<FVector2D> No; static TArray<FColor> Cn; static TArray<FProcMeshTangent> Tn; static TArray<int32> Ix; V.Reset(); U0.Reset(); U1.Reset(); constexpr int32 MAXV = 32768;
	auto Hash = [](uint32 S, int32 I) { uint32 H = S ^ (uint32(I) * 0x9E3779B1u); H ^= H >> 15; H *= 0x85EBCA77u; H ^= H >> 13; H *= 0xC2B2AE3Du; H ^= H >> 16; return float(H & 0xFFFFFF) / 8388608.f - 1; };
	auto Wave = [&](uint32 S, float X) { const int32 I = FMath::FloorToInt32(X); return FMath::Lerp(Hash(S, I), Hash(S, I + 1), X - I); };
	TFunction<void(const FVector&, const FVector&, float, float, float, float, bool, uint32, int32)> Draw = [&](const FVector& A, const FVector& B, float W, float L, float Jag, float Step, bool bFlat, uint32 Seed, int32 Deep_)
	{
		const FVector D = B - A; const float Len = D.Size() / 100; if (Len < .05f) return; const FVector F = D / (Len * 100); FVector X = FVector::CrossProduct(F, FMath::Abs(F.Z) > .9f ? FVector::ForwardVector : FVector::UpVector).GetSafeNormal(); const FVector Y = FVector::CrossProduct(X, F); const int32 N = FMath::Clamp(FMath::CeilToInt32(Len / FMath::Max(.05f, Step * .16f)), 9, 80); if (V.Num() + (N + 1) * 4 > MAXV) return; const float Fr = 1 / FMath::Max(.15f, Step * 1.5f), Dr = T * 2.5f; const FVector2D Ax = bFlat ? FVector2D(1, .28f) : FVector2D(1, 1);
		TArray<FVector, TInlineAllocator<81>> Pt, Pg; for (int32 I = 0; I <= N; I++) { const float K = float(I) / N, S = K * Len, E = FMath::Min(1.f, FMath::Min(S, Deep_ ? 1e9f : Len - S) / FMath::Max(.12f, FMath::Min(.7f, Len * .25f))); FVector2D O(Wave(Seed, S * Fr + Dr) * .95f, Wave(Seed + 11, S * Fr - Dr) * .95f), O2(Wave(Seed + 23, S * Fr * 2.7f) * .42f + Wave(Seed + 37, S * Fr * 6.3f) * .22f, Wave(Seed + 41, S * Fr * 2.7f) * .42f + Wave(Seed + 53, S * Fr * 6.3f) * .2f); auto Off = [&](FVector2D Q) { Q *= Ax * Jag * E * 100; if (bFlat) Q.Y = FMath::Abs(Q.Y); return X * Q.X + Y * Q.Y * (bFlat && Y.Z < 0 ? -1 : 1); }; const FVector P0 = A + D * K; Pg.Add(P0 + Off(O)); Pt.Add(P0 + Off(O + O2)); }
		auto Band = [&](const TArray<FVector, TInlineAllocator<81>>& P, float Hw, float Li, float Halo) { for (int32 I = 0; I <= N; I++) { const float K = float(I) / N, Tp = Deep_ ? 1 - K : 1, Rim = Halo > 0 ? FMath::Min(1.f, FMath::Min(K, 1 - K) * N * .5f) : 1; const FVector Tg = (P[FMath::Min(N, I + 1)] - P[FMath::Max(0, I - 1)]).GetSafeNormal(); FVector S = FVector::CrossProduct(Tg, Eye_ - P[I]); if (!S.Normalize()) S = X; S *= Hw * 100 * (.35f + .65f * Tp); for (int32 E = 0; E < 2; E++) { V.Add(P[I] + (E ? S : -S)); U0.Add(FVector2D(K * Len, E)); U1.Add(FVector2D(I == 0 && P.GetData() == Pt.GetData() && Deep_ == 0 ? Li : Li * Tp * Rim, Halo)); } } for (int32 I = 0; I < 2; I++) { V.Add(FVector(V.Last())); U0.Add(FVector2D::ZeroVector); U1.Add(FVector2D(0, Halo)); } };
		// strips are drawn as quads between neighbours; the two points added at the end break the band
		Band(Pg, FMath::Max(.09f, W * 4.2f), L * .75f, 1); Band(Pt, FMath::Max(.008f, W * .8f), L, 0);
		if (!bRich || Deep_ > 1) return; const int32 Fk = Deep_ ? (Hash(Seed, 901) > .2f ? 1 : 0) : W >= .09f ? FMath::Clamp(int32(Len * .55f), 2, 8) : W >= .04f && Len > 1 ? 1 : 0;
		for (int32 I = 0; I < Fk; I++) { const uint32 S = Seed * 31 + 977 * (I + 1); const int32 At_ = FMath::Clamp(int32((Hash(S, 1) * .42f + .5f) * N), 1, N - 1); const FVector Tg = (Pt[At_ + 1] - Pt[At_ - 1]).GetSafeNormal(); FVector Q = X * Hash(S, 2) + (bFlat ? FVector::ZeroVector : Y * Hash(S, 3)); if (!Q.Normalize()) continue; const float Ln = FMath::Min(3.2f, Len * (.16f + .1f * (Hash(S, 4) + 1))) * 100; Draw(Pt[At_], Pt[At_] + (Tg + Q * (.75f + .35f * Hash(S, 5))).GetSafeNormal() * Ln, W * .5f, L * .6f, Jag * .7f, Step * .7f, bFlat, S, Deep_ + 1); }
	};
	for (auto& Q : Bolts) { const float K = Q.Life > 0 ? FMath::Pow(1 - Q.Age / Q.Life, 1.4f) : .8f + .3f * Hash(Q.Seed, 5); Draw(Q.A, Q.B, Q.W, Q.L * K, Q.Jag, Q.Step, Q.bFlat, Q.Seed, 0); Q.Age += Dt; } Bolts.RemoveAll([](const FEmBolt& Q) { return Q.Life <= 0 || Q.Age >= Q.Life; });
	int32 Cap = FMath::Max(BoltCap, 2048); while (Cap < V.Num()) Cap *= 2; const int32 Used = V.Num(); if (!Used) return; const FVector End = V.Last(); while (V.Num() < Cap) { V.Add(End); U0.Add(FVector2D::ZeroVector); U1.Add(FVector2D::ZeroVector); }
	if (Cap != BoltCap) { BoltCap = Cap; Ix.Reset(); for (int32 I = 0; I + 3 < Cap; I += 2) Ix.Append({ I, I + 1, I + 2, I + 1, I + 3, I + 2 }); C->ClearAllMeshSections(); C->CreateMeshSection(0, V, Ix, Nn, U0, U1, No, No, Cn, Tn, false); C->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Emberfall/Mat/M_arc.M_arc"))); }
	else C->UpdateMeshSection(0, V, Nn, U0, U1, No, No, Cn, Tn); if (!C->IsVisible()) C->SetVisibility(true);
}

// ---------------------------------------------------------------- building
void AEmCruise::Shut(const TSharedPtr<FJsonObject>& O)
{
	FEmGate Q; Q.Id = *O->GetStringField(TEXT("id")); double N = 0; if (!O->TryGetStringField(TEXT("name"), Q.Name) && !O->TryGetStringField(TEXT("n"), Q.Name)) Q.Name = TEXT("셔터"); FEmShut S; if (O->TryGetNumberField(TEXT("p"), N)) S.Need = int32(N); Q.bBars = S.Need > 0; Q.Why = TEXT("전기가 끊겨 셔터가 움직이지 않는다"); if (!Q.bBars && O->TryGetNumberField(TEXT("side"), N)) Q.Side = int32(N); Q.bX = O->GetBoolField(TEXT("along")); const double X = O->GetNumberField(TEXT("x")), Y = O->GetNumberField(TEXT("y")), Z = O->GetNumberField(TEXT("z")), A = O->GetNumberField(TEXT("w")) / 2; S.H = O->GetNumberField(TEXT("h")); Q.C = FVector(X, Y, Z);
	const FString Id = Q.Id.ToString(); auto* Gr = Group(At(X, Y, Z), Q.bX ? PI / 2 : 0); Q.Bar = Piece(*(TEXT("s_shut_") + Id), Gr); Piece(*(TEXT("s_frame_") + Id), Gr); for (int32 I = 0; I < 2; I++) { auto* C = Piece(TEXT("s_bulb"), Gr, FVector(0, I ? 20 : -20, FMath::Min(S.H - .25f, 2.55f) * 100), FQuat::Identity, .7f); C->SetCastShadow(false); S.L[I] = C->CreateDynamicMaterialInstance(0); S.L[I]->SetScalarParameterValue(TEXT("Col"), 1); } if (!Q.bBars) Q.Bolt = Piece(TEXT("s_bolt"), Gr, FVector(0, FMath::Sign(Q.Side) * 16, 0));
	Q.Wall = Box(X - (Q.bX ? .16 : A), X + (Q.bX ? .16 : A), Z - (Q.bX ? A : .16), Z + (Q.bX ? A : .16), Y - .2, Y + S.H); Gates.Add(Q); Shuts.Add(S);
}
void AEmCruise::MoveGate(FEmGate& Q) { const int32 I = int32(&Q - Gates.GetData()); if (!Shuts.IsValidIndex(I)) return; const auto& S = Shuts[I]; const float K = Ease(Q.K); if (Q.Bar.IsValid()) { Q.Bar->SetRelativeScale3D(FVector(1, 1, 1 - K * .93f)); Q.Bar->SetRelativeLocation(FVector(0, 0, K * S.H * 93)); } if (Q.Bolt.IsValid()) Q.Bolt->SetVisibility(!Q.Want); for (auto& L : S.L) if (L.IsValid()) L->SetScalarParameterValue(TEXT("Col"), Q.Want ? 2 : 1); On(Q.Wall.Get(), Q.K < .6f); }
void AEmCruise::Dress()
{
	Mpc = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/Emberfall/Mat/MPC_Cruise.MPC_Cruise")); Furnish(TEXT("SHRINES5"), TEXT("DRESS"), TEXT("CHESTS5")); for (const TCHAR* K : { TEXT("SHUTTERS"), TEXT("GATES") }) for (auto& V : List(K)) Shut(V->AsObject());
	// ---- night over the water
	Moon = NewObject<UDirectionalLightComponent>(this); Moon->SetupAttachment(RootComponent); Moon->SetCastShadows(true); Moon->SetDynamicShadowDistanceMovableLight(9000); Moon->SetVisibility(false); Moon->LightSourceAngle = .6f; Moon->SetAtmosphereSunLight(false); Moon->RegisterComponent();
	Sky = NewObject<UStaticMeshComponent>(this); Sky->SetupAttachment(RootComponent); Sky->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/EngineSky/SM_SkySphere.SM_SkySphere"))); Sky->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Emberfall/Mat/M_nightsky.M_nightsky"))); Sky->SetCollisionEnabled(ECollisionEnabled::NoCollision); Sky->SetCastShadow(false); Sky->SetVisibleInRayTracing(false); Sky->bAffectDistanceFieldLighting = false; Sky->bAffectDynamicIndirectLighting = false; Sky->SetCanEverAffectNavigation(false); Sky->RegisterComponent(); Sky->SetWorldLocation(At(0, 0, 0)); Sky->SetWorldScale3D(FVector(100));
	Piece(TEXT("s_sea"), nullptr, At(0, 0, 0))->SetCastShadow(false); Piece(TEXT("s_boat"), nullptr, At(-160, 9.3, -26.4), EmRot(.04f, 0, 0));
	BoltM = NewObject<UProceduralMeshComponent>(this); BoltM->SetupAttachment(RootComponent); BoltM->SetCollisionEnabled(ECollisionEnabled::NoCollision); BoltM->SetCastShadow(false); BoltM->SetCanEverAffectNavigation(false); BoltM->SetVisibleInRayTracing(false); BoltM->bAffectDistanceFieldLighting = false; BoltM->bAffectDynamicIndirectLighting = false; BoltM->RegisterComponent(); BoltM->SetWorldTransform(FTransform::Identity); BoltM->SetVisibility(false);
	Deck_ = NewObject<UStaticMeshComponent>(this); Deck_->SetupAttachment(RootComponent); Deck_->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"))); DeckI = UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Emberfall/Mat/M_livedeck.M_livedeck")), this); Deck_->SetMaterial(0, DeckI); Deck_->SetCollisionEnabled(ECollisionEnabled::NoCollision); Deck_->SetCastShadow(false); Deck_->SetCanEverAffectNavigation(false); Deck_->SetVisibleInRayTracing(false); Deck_->bAffectDistanceFieldLighting = false; Deck_->RegisterComponent(); Deck_->SetWorldLocation(At(62, 42.63, 0)); Deck_->SetWorldScale3D(FVector(25.6, 25.6, 1)); Deck_->SetVisibility(false);
	// ---- her own lamps, and those the engineers hung
	{ int32 I = 0; for (auto& V : List(TEXT("SHIPLAMPS"))) { const auto& A = Arr(V); FEmShipLamp Q; Q.I = I++; Q.bPost = Num(A, 3) > 0; Lamp(At(Num(A, 0), Num(A, 1) - .22, Num(A, 2)), FLinearColor(1, .87f, .68f), 1, 9); Q.L = Lamps.Num() - 1; Ship.Add(Q); } I = 0; for (auto& V : List(TEXT("EXTRA"))) { const auto& A = Arr(V); FEmShipLamp Q; Q.I = I++; Q.bWork = true; const FVector W = At(Num(A, 0), Num(A, 1), Num(A, 2)); Lamp(W - FVector(0, 0, 25), FLinearColor(1, .8f, .52f), 1, 11); Q.L = Lamps.Num() - 1; Piece(Num(A, 3) > 1.5 ? TEXT("s_lamp_20") : TEXT("s_lamp_12"), nullptr, W); auto* C = Piece(TEXT("s_bulb"), nullptr, W - FVector(0, 0, 3)); C->SetCastShadow(false); Q.M = C->CreateDynamicMaterialInstance(0); Ship.Add(Q); } for (auto& Q : Ship) Lamps[Q.L].Wave = 0; }
	// ---- a slope only bodies feel lies on the noses of every flight of steps: a capsule that goes slowly at a high frame rate sticks at a step, and beside the turn it could slip down between two flights
	// and upright walls keep it off the handrails, which it could mount and fall from
	{ auto* M = NewObject<UProceduralMeshComponent>(this); M->SetupAttachment(RootComponent); M->bUseComplexAsSimpleCollision = false; M->bUseAsyncCooking = false; M->SetCollisionObjectType(ECC_WorldDynamic); M->SetCollisionResponseToAllChannels(ECR_Ignore); M->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block); M->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics); M->SetCanEverAffectNavigation(false); M->ComponentTags.Add(TEXT("slope")); TArray<TArray<FVector>> H;
	for (auto& V : List(TEXT("FLIGHTS"))) { const auto& A = Arr(V); const FVector P0 = At(Num(A, 1), Num(A, 2), Num(A, 3)), P1 = At(Num(A, 4), Num(A, 5), Num(A, 6)); const FVector S = Num(A, 0) > 0 ? FVector(0, 1, 0) : FVector(1, 0, 0); const double W = Num(A, 7) * 100; auto Slab = [&](double S0, double S1, double Z0, double Z1) { TArray<FVector> C; for (const FVector& E : { P0, P1 }) for (double Y : { S0, S1 }) for (double Z : { Z0, Z1 }) C.Add(E + S * Y + FVector(0, 0, Z)); H.Add(MoveTemp(C)); }; Slab(-W, W, -16, 1); Slab(Num(A, 8) * 100 - 4, Num(A, 8) * 100 + 4, -16, 190); Slab(Num(A, 9) * 100 - 4, Num(A, 9) * 100 + 4, -16, 190); if (A.Num() > 10) for (auto& Q : Arr(A[10])) Slab(Num(Arr(Q), 0) * 100 - 4, Num(Arr(Q), 1) * 100 + 4, -16, 190); } M->SetCollisionConvexMeshes(H); M->RegisterComponent(); }
	// ---- the three switchboards
	for (auto& V : List(TEXT("BREAKERS"))) { const auto O = V->AsObject(); FEmSwitch Q; Q.Id = *O->GetStringField(TEXT("id")); Q.P = FVector(O->GetNumberField(TEXT("x")), O->GetNumberField(TEXT("y")), O->GetNumberField(TEXT("z"))); const auto A = Nums(O, TEXT("at")); Q.Ax = A[0]; Q.Az = A[1]; Q.Yaw = O->GetNumberField(TEXT("yaw")); const auto& Cm = O->GetArrayField(TEXT("cam")); for (int32 I = 0; I < 6; I++) Q.Cam[I] = Num(Arr(Cm[I / 3]), I % 3); auto* Gr = Group(At(Q.P.X, Q.P.Y, Q.P.Z), Q.Yaw); Piece(TEXT("s_board"), Gr); auto* L = Group(FVector(0, 16, 86), 0, Gr); Piece(TEXT("s_lever"), L); Q.L = L; auto* B = Piece(TEXT("s_bulb"), Gr, FVector(0, 11, 174), FQuat::Identity, .9f); B->SetCastShadow(false); Q.B = B->CreateDynamicMaterialInstance(0); const bool bN = FMath::Abs(FMath::Sin(Q.Yaw)) < .5; const double Nx = bN ? .9 : .35, Nz = bN ? .35 : .9; Box(Q.P.X - Nx, Q.P.X + Nx, Q.P.Z - Nz, Q.P.Z + Nz, Q.P.Y, Q.P.Y + 2); Boards.Add(Q); }
	for (auto& V : List(TEXT("DEAD"))) { const auto& A = Arr(V); Dead(TEXT("undead"), At(Num(A, 0), Num(A, 1), Num(A, 2)), Num(A, 3), *Text(A, 4), -1, FLinearColor(.36f, .42f, .44f)); } { /* the mesh of ways breaks off below the last landing of the bow stairs */ const FTransform X(At(109.2, 42.6, -12.5)); auto* N = GetWorld()->SpawnActorDeferred<ANavLinkProxy>(ANavLinkProxy::StaticClass(), X); FNavigationLink K(FVector(130, 0, -70), FVector(-130, 0, 0)); K.Direction = ENavLinkDirection::BothWays; K.SnapRadius = 60; N->PointLinks = { K }; N->bSmartLinkIsRelevant = false; N->FinishSpawning(X); } Laid(); Recall();
}
// one lamp in two has failed; the dark parts keep a few red ones
void AEmCruise::Wake(int32 K)
{
	Set("Power", K); for (auto& Q : Ship)
	{
		auto& L = Lamps[Q.L]; const FVector W = Here(L.P); const bool bLit = K >= ZoneOf(W.X, W.Y); FLinearColor C(1, .87f, .68f); float I = 0, R = 9; if (Q.bWork) { const double H = Hs(Q.I + 900); if (bLit) { C = FLinearColor(1, .8f, .52f); I = H < .86 ? 30 : 0; } else { C = FLinearColor(1, .12f, .05f); I = H > .55 ? 24 : 0; } R = 11; if (Q.M.IsValid()) { Q.M->SetScalarParameterValue(TEXT("Hot"), I > 0 ? 1 : 0); Q.M->SetScalarParameterValue(TEXT("Col"), bLit ? 0 : 1); } } else { const double H = Hs(Q.I); if (Q.bPost) { C = FLinearColor(1, .78f, .5f); I = bLit && H > .2 ? 15 : 0; } else if (bLit) I = H < .56 ? 15 : 0; else { C = FLinearColor(1, .12f, .05f); I = H > .9 ? 13 : 0; R = 8; } }
		L.I = I * .5f; L.C = C; L.R = R; if (auto* O = L.L.Get()) { O->SetLightColor(C); O->SetIntensity(L.I); O->SetAttenuationRadius(R * 110); if (I <= 0) O->SetVisibility(false); }
	} LampT = 0;
}
void AEmCruise::Recall()
{
	const int32 K = Power(); for (int32 I = 0; I < Gates.Num(); I++) { auto& Q = Gates[I]; Q.Want = Shuts[I].Need ? K >= Shuts[I].Need : Has(Q.Id); Q.K = Q.Want; MoveGate(Q); } for (auto& Q : Boards) { Q.A = Q.To = Has(Q.Id) ? 1 : 0; if (Q.L.IsValid()) Q.L->SetRelativeRotation(EmRot(2.1f - Q.A * 2.35f, 0, 0)); if (Q.B.IsValid()) Q.B->SetScalarParameterValue(TEXT("Col"), Q.A > .9f ? 2 : 1); } Wake(K); if (Dawn()) Reveal(); Breaks();
}
// moonlight, or the morning that was held back
void AEmCruise::Weather()
{
	const bool b = Dawn(); Set("Dawn", b ? 1 : 0); const FVector D = b ? FVector(.86, .34, .3) : FVector(-.42, .5, .66); Moon->SetWorldRotation((-D).Rotation()); Moon->SetLightColor(b ? FLinearColor(1, .68f, .42f) : FLinearColor(.56f, .7f, 1)); Moon->SetIntensity(b ? 7 : .85f); Moon->SetVolumetricScatteringIntensity(b ? 1.2f : .8f); Moon->SetVisibility(bOn); FogWas = -1;
	if (auto* S = Mine<USkyLightComponent>(GetWorld())) { S->SetIntensity((b ? .8f : Air.SkyI) * (EmSmall() ? .45f : 1)); S->SetLightColor(b ? FLinearColor(1, .95f, .92f) : Air.Sky); } if (auto* F = Mine<UExponentialHeightFogComponent>(GetWorld())) { F->SetFogDensity(b ? .006f : Air.Density); F->SetDirectionalInscatteringColor(b ? FLinearColor(.7f, .34f, .15f) : FLinearColor(.01f, .014f, .022f)); } auto& Q = Eye->Settings; Q.AutoExposureMaxBrightness = b ? 1.6f : Air.Max; Q.AutoExposureBias = (b ? .3f : Air.Bias) - (EmSmall() ? .85f : 0);
}
void AEmCruise::Shown(bool b) { if (b) { Weather(); SkyT = .5f; bNight = true; } else { Moon->SetVisibility(false); Bolts.Reset(); DeckK = DeckF = DeckW = 0; Flush(0); SkyT = .6f; } }

// ---------------------------------------------------------------- the way there and back
void AEmCruise::Above(float Dt)
{
	auto* Gm = G(); if (bNight && !Gm->Deep && (SkyT -= Dt) < 0) { bNight = false; if (auto* S = Mine<USkyLightComponent>(GetWorld())) S->RecaptureSky(); } if (!Open() || Gm->Deep) return; const auto O = J->GetObjectField(TEXT("BEACH")); const double X = O->GetNumberField(TEXT("x")), Z = O->GetNumberField(TEXT("z")), Yw = O->GetNumberField(TEXT("yaw")); if (Skiff) return;
	FVector W = EmAt(X, 0, Z); W.Z = Gm->Floor(EmAt(X, 12, Z)); if (W.Z < -5000) return; Skiff = NewObject<UStaticMeshComponent>(Gm->Fx); Skiff->SetupAttachment(Gm->Fx->GetRootComponent()); Skiff->SetStaticMesh(Kit(TEXT("s_boat"))); Skiff->SetCollisionEnabled(ECollisionEnabled::NoCollision); Skiff->SetCanEverAffectNavigation(false); Skiff->RegisterComponent(); Skiff->SetWorldLocationAndRotation(W - FVector(0, 0, 55), EmRot(.1f, Yw, .05f));
	SkiffS = NewObject<UBoxComponent>(Gm->Fx); SkiffS->SetupAttachment(Gm->Fx->GetRootComponent()); SkiffS->SetBoxExtent(FVector(680, 200, 200)); SkiffS->SetCollisionObjectType(ECC_WorldStatic); SkiffS->SetCollisionResponseToAllChannels(ECR_Block); SkiffS->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics); SkiffS->SetCanEverAffectNavigation(true); SkiffS->RegisterComponent(); SkiffS->SetWorldLocationAndRotation(W + FVector(0, 0, 120), EmRot(0, Yw, 0)); UE_LOG(LogTemp, Display, TEXT("EMBER a lifeboat lies on the beach, at %.1f m"), W.Z / 100);
}
void AEmCruise::Row()
{
	auto* Gm = G(); const bool bFirst = !Has(TEXT("seen")); P()->ToFree(); Gm->Sound(TEXT("splash"), nullptr, 1, .8f); Gm->Bound = TEXT("aft"); Gm->Curtain = [this, bFirst] { auto* M = G(); M->GoTo(TEXT("aft")); M->SpawnAll(); const auto& L = List(TEXT("ARRIVE")); ToSpot(Num(L, 0), Num(L, 1), Num(L, 2), Num(L, 3)); M->Quest(); M->Store(); if (bFirst) { M->Later.Add({ 2, [M] { M->Toast(TEXT("바다가 삼켰던 배가, 안개 속에 그대로 떠 있었다.")); } }); M->Later.Add({ 6, [M] { M->Toast(TEXT("불은 모두 꺼져 있었다. 누군가 일부러 끈 것처럼.")); } }); } };
}
void AEmCruise::Ashore() { P()->ToFree(); G()->Bound = TEXT("beach"); G()->Sound(TEXT("splash"), nullptr, .9f, .8f); G()->Curtain = [this] { auto* M = G(); M->GoTo(TEXT("beach")); M->SpawnAll(); const auto B = Nums(J->GetObjectField(TEXT("BEACH")), TEXT("back")); FVector W = EmAt(B[0], 12, B[1]); W.Z = M->Floor(W); auto* Q = P(); Q->Place(W, B[2]); Q->ToFree(); Q->CamYaw = EmWrap(B[2] + PI); Q->CamPitch = .1f; Q->Lock = nullptr; M->Quest(); M->Store(); }; }
void AEmCruise::Offer(FEmOffer Try)
{
	auto* Gm = G(); if (!bOn) { if (!Gm->Deep && Open() && Skiff && !Gm->InCombat()) { const auto A = Nums(J->GetObjectField(TEXT("BEACH")), TEXT("at")); FVector W = EmAt(A[0], 0, A[1]); W.Z = P()->Feet().Z; Try(W, 4.1f, TEXT("구명정을 저어 나가기"), [this] { Row(); }); } return; }
	Common(Try); if (!Gm->InCombat()) Try(At(-160, 10.8, -22.4), 2.4f, TEXT("구명정으로 돌아가기"), [this] { Ashore(); });
	for (int32 I = 0; I < Boards.Num(); I++) if (const auto& Q = Boards[I]; !Has(Q.Id) && Q.To == 0) Try(At(Q.Ax, Q.P.Y, Q.Az), 1.9f, TEXT("배전반의 레버를 내리기"), [this, I] { auto* M = G(); if (I == 1 && !M->Beaten.Contains(TEXT("rowen"))) { M->Toast(TEXT("앙코르가 끝나지 않았다")); return; } if (M->InCombat()) { M->Toast(TEXT("적이 가까이 있다")); return; } Pull(I); });
}
// a switchboard: a third of the ship wakes, and with it every pool in her
void AEmCruise::Pull(int32 I)
{
	auto* Gm = G(); auto* Pr = P(); auto& Q = Boards[I]; if (Has(Q.Id) || Gm->Film.Up) return; const FVector W = At(Q.P.X, Q.P.Y + 1.2, Q.P.Z); Pr->Set(EEm::Interact); Pr->Face(W, 99, 1); Pr->Play("cast", .25f, .5f); Q.To = 1; PlaySnd(TEXT("gate"), W, 1, 1.1f);
	Gm->Later.Add({ 1.1f, [this, I, W] {
		auto* M = G(); auto* Pr2 = P(); auto& B = Boards[I]; if (!Pr2->Alive() || !bOn) { B.To = 0; return; } const int32 K = I + 1; Mark(B.Id.ToString()); M->Sparks(W, FVector::UpVector, 26); PlaySnd(TEXT("parry"), W, 1, .45f); PlaySnd(TEXT("boss_slam"), W, .7f, .6f); Pr2->ToFree(); Pr2->Lock = nullptr; UE_LOG(LogTemp, Display, TEXT("EMBER switchboard %d is thrown"), K); TSharedRef<bool> bLit = MakeShared<bool>(false);
		auto Light_ = [this, K, bLit] { if (*bLit) return; *bLit = true; Wake(K); auto* M2 = G(); M2->Sound(TEXT("fireball_hit"), nullptr, .7f, .6f); M2->Sound(TEXT("gate"), nullptr, 1, .5f); for (int32 N = 0; N < Gates.Num(); N++) if (Shuts[N].Need == K) Gates[N].Want = 1; };
		FEmFilm F; F.Dur = 6.4f; F.bHard = true; F.Up = [this, I, Light_](float Tt, FVector& A, FVector& L, float& Fv) { const double* C = Boards[I].Cam; const float E = Ease(Tt / 6) * (I == 1 ? .05f : .16f); A = At(C[0] + (C[3] - C[0]) * E, C[1], C[2] + (C[5] - C[2]) * E); /* beside the great stair there is little room */ L = At(C[3], C[4], C[5]); Fv = 62; if (Tt > 1.1f) Light_(); if (Tt > 1.1f && Tt < 1.5f) A += FMath::VRand() * 2; };
		F.End = [this, I, K, Light_] { Light_(); auto* M2 = G(); M2->Banner = FString::Printf(TEXT("배의 불이 돌아왔다   %d / 3"), K); M2->BannerT = 0; M2->Quest(); static const TCHAR* S[] = { TEXT("아케이드 끝의 셔터가 올라갔다"), TEXT("뱃머리 계단의 셔터가 올라갔다"), TEXT("해무리 갑판으로 가는 셔터가 올라갔다") }; M2->Later.Add({ 2.4f, [M2, T_ = FString(S[I])] { M2->Toast(T_); } }); if (K < 3) M2->Later.Add({ 6, [M2] { M2->Toast(TEXT("전기가 돌면 젖은 바닥도 깨어난다")); } }); }; M->Roll(MoveTemp(F));
	} });
}
// the night is over
void AEmCruise::Morning()
{
	auto* Gm = G(); if (!bOn) return; P()->ToFree(); P()->Lock = nullptr; Gm->Curtain = [this] {
		auto* M = G(); for (auto& E : M->FoesHeld) if (E && E->D.Type != TEXT("captain")) { E->Trail(false); M->Foes.Remove(E.Get()); E->Destroy(); } M->FoesHeld.RemoveAll([](const TObjectPtr<AEmFoe>& E) { return !IsValid(E.Get()); }); By.Reset(); Back.Reset(); Weather(); SkyT = .3f; Wake(3); Reveal(); ToSpot(68, 42.6, 5, -1.3f); M->Sound(TEXT("holy"), nullptr, .7f); UE_LOG(LogTemp, Display, TEXT("EMBER the morning has come"));
		FEmFilm F; F.Dur = 13.4f; F.From = 1.6f; F.Per = 3.7f; F.L = { TEXT("등대가 꺼진 밤, 선장은 새벽을 멈추어 배를 가라앉지 않게 했다."), TEXT("아무도 죽지 않았고, 아무도 도착하지 못했다."), TEXT("이제 배에 불이 켜졌다. 멀리 수도원의 창에도, 하나.") }; F.Up = [this](float Tt, FVector& A, FVector& L, float& Fv) { const float E = Ease(Tt / 13); A = At(46 - E * 6, 47.9 + E * 5.1, 9 + E * 5); /* above the upper deck and its rail from the first picture on */ L = At(78 + E * 12, 46 - E, -2 + E * 4); Fv = 55; }; F.End = [this] { auto* M2 = G(); M2->Quest(); M2->Store(); M2->Banner = TEXT("배를 붙들던 밤이 풀렸다"); M2->BannerT = 0; }; M->Roll(MoveTemp(F));
	};
}
// a body of the player's size walks every storey of every stair tower, both ways, at several paces, in several lanes and at several frame rates:  do stairs
void AEmCruise::Stairs()
{
	auto* Q = P(); auto* M = Q->GetCharacterMovement(); const FVector Home = Q->GetActorLocation(); int32 N = 0, Bad = 0; for (int32 I = 0; I < Gates.Num(); I++) On(Gates[I].Wall.Get(), false);
	auto Go = [&](const TArray<FVector>& L, float V, float Dt) -> FString
	{
		const float Hh = Q->GetCapsuleComponent()->GetScaledCapsuleHalfHeight(); Q->SetActorLocation(At(L[0].X, L[0].Y, L[0].Z) + FVector(0, 0, Hh + 3), false, nullptr, ETeleportType::TeleportPhysics); M->SetMovementMode(MOVE_Walking); M->Velocity = FVector::ZeroVector; float Air_ = 0;
		for (int32 K = 1; K < L.Num(); K++) { int32 Still = 0; for (int32 I = 0;; I++) { const FVector W = Here(Q->Feet()); const double Dx = L[K].X - W.X, Dz = L[K].Z - W.Z, D = FMath::Sqrt(Dx * Dx + Dz * Dz); if (D < .25) break; M->Velocity.X = Dx / D * V * 100; M->Velocity.Y = Dz / D * V * 100; M->TickComponent(Dt, LEVELTICK_All, nullptr); const FVector U = Here(Q->Feet()); Air_ = M->IsFalling() ? Air_ + Dt : 0; if (U.Y < FMath::Min(L[0].Y, L.Last().Y) - .8) return FString::Printf(TEXT("fell to %.2f %.2f %.2f"), U.X, U.Y, U.Z); if (Air_ > .7f) return FString::Printf(TEXT("in the air at %.2f %.2f %.2f"), U.X, U.Y, U.Z); Still = FMath::Sqrt(FMath::Square(U.X - W.X) + FMath::Square(U.Z - W.Z)) < V * Dt * .06 ? Still + 1 : 0; if (Still > 30 || I > 2500) return FString::Printf(TEXT("stopped at %.2f %.2f %.2f"), U.X, U.Y, U.Z); } const double Y = Here(Q->Feet()).Y; if (FMath::Abs(Y - L[K].Y) > .5) return FString::Printf(TEXT("height %.2f instead of %.2f at %.2f %.2f"), Y, L[K].Y, L[K].X, L[K].Z); } return FString();
	};
	auto Try = [&](const FString& Nm, TArray<FVector> L, float V, float Dt) { for (int32 D = 0; D < 2; D++) { N++; const FString R = Go(L, V, Dt); if (R.Len()) { Bad++; if (Bad < 900) UE_LOG(LogTemp, Display, TEXT("EMBER stairs %s %s pace %.1f dt %.3f: %s"), *Nm, D ? TEXT("down") : TEXT("up"), V, Dt, *R); } Algo::Reverse(L); } };
	for (auto& V_ : List(TEXT("CORES"))) { const auto& A = Arr(V_); const double X = Num(A, 1), S = Num(A, 2); double H; for (double Y = Num(A, 3); Y < Num(A, 4) - .1; Y += H) { H = Y < 21.5 ? 3.6 : 3; for (float V : { 1.75f, 4.15f, 6.5f }) for (double O : { -.95, -.6, 0., .6, .95 }) for (float Dt : { 1 / 144.f, 1 / 30.f }) { const double A_ = 9.7 + O, B_ = 12.6 + O, I_ = S < 0 ? A_ : B_, O_ = S < 0 ? B_ : A_; TArray<FVector> L = { { X + 3.4, Y, S * I_ }, { X + 8.5, Y + H / 2, S * I_ }, { X + 8.5, Y + H / 2, S * O_ }, { X + 3.4, Y + H, S * O_ } }; for (int32 D = 0; D < 2; D++) { N++; const FString R = Go(L, V, Dt); if (R.Len()) { Bad++; if (Bad < 900) UE_LOG(LogTemp, Display, TEXT("EMBER stairs %s %.1f %s pace %.1f lane %.2f dt %.3f: %s"), *Text(A, 0), Y, D ? TEXT("down") : TEXT("up"), V, O, Dt, *R); } Algo::Reverse(L); } } } }
	int32 Fi = 0; for (auto& V_ : List(TEXT("FLIGHTS"))) { Fi++; const auto& A = Arr(V_); const bool bX = Num(A, 0) > 0; const FVector A0(Num(A, 1), Num(A, 2), Num(A, 3)), A1(Num(A, 4), Num(A, 5), Num(A, 6)); const bool bShut = A0.Y > 17.9 && A0.Y < 18.1 && A0.X < 0 && FMath::Abs(A0.Z) < 14; if (bShut || (A.Num() > 10 && Arr(A[10]).Num())) continue; /* welded, or parted by a rail */ const double W = FMath::Min(-Num(A, 8), Num(A, 9)) - .3; FVector Dd(A1.X - A0.X, 0, A1.Z - A0.Z); Dd.Normalize(); const FVector Sd = bX ? FVector(0, 0, 1) : FVector(1, 0, 0); for (float V : { 1.75f, 6.5f }) for (float Dt : { 1 / 144.f, 1 / 40.f }) for (int32 K = 0; K < 4; K++) { const double E0 = K == 0 ? -W : K == 1 ? W : K == 2 ? -W : W, E1 = K == 0 ? -W : K == 1 ? W : K == 2 ? W : -W; Try(FString::Printf(TEXT("flight %d (%.1f %.1f %.1f) side %d"), Fi, A0.X, A0.Y, A0.Z, K), { A0 + Sd * E0 - Dd * .1, A1 + Sd * E1 - Dd * .05 }, V, Dt); } }
	UE_LOG(LogTemp, Display, TEXT("EMBER stairs: %d walks, %d failed"), N, Bad); Q->SetActorLocation(Home, false, nullptr, ETeleportType::TeleportPhysics); M->SetMovementMode(MOVE_Walking); Recall();
}
void AEmCruise::Do(FName W)
{
	if (W == TEXT("stairs")) { Stairs(); return; }
	if (W == TEXT("w1") || W == TEXT("w2") || W == TEXT("w3")) { const int32 I = W == TEXT("w1") ? 0 : W == TEXT("w2") ? 1 : 2; if (bOn && !G()->bAuto) Pull(I); else { Mark(W.ToString()); if (bOn) Recall(); } } else if (W == TEXT("pull")) { if (Power() < 3) Pull(Power()); } else if (W == TEXT("row")) Row(); else if (W == TEXT("ashore")) Ashore(); else if (W == TEXT("morning")) { G()->Beaten.Add(TEXT("captain")); Morning(); } else if (W == TEXT("drop")) Drop(); else if (W == TEXT("boat")) { for (int32 I = 0; I < Hung.Num(); I++) Creak(I); } else if (W == TEXT("again")) { Recall(); G()->SpawnAll(); }
	else if (W == TEXT("arc") || W == TEXT("bolt") || W == TEXT("storm") || W == TEXT("surge") || W == TEXT("wheel")) { if (auto* E = G()->Boss) Act(W, E, E->Feet(), W == TEXT("arc") ? 15.f : 6.f); } else if (By.Contains(W)) { if (auto* E = By.FindRef(W).Get()) OnRouse(E); }
}

// ---------------------------------------------------------------- frame
void AEmCruise::Sink(float Dt)
{
	auto* Gm = G(); auto* Pr = P(); const FVector L = Here(Pr->Feet()); if (Pr->Ground() && Pr->Alive() && Gm->bPlay && (L.Y > 3 || Inside(L.X, L.Z))) { SafeP = Pr->Feet(); bSafe = true; }
	if (Pr->Alive() && !bSunk && L.Y < -.3 && !Inside(L.X, L.Z) && Gm->bPlay) { bSunk = true; Grave = -.5f; Gm->Sound(TEXT("splash"), Pr, 1.4f, .7f); Pr->Hp = 0; Pr->Die(); Pr->GetCharacterMovement()->DisableMovement(); UE_LOG(LogTemp, Display, TEXT("EMBER over the side at (%.1f, %.1f)"), L.X, L.Z); } if (!bSunk) return;
	if (!Pr->Alive()) { FVector C = Pr->GetActorLocation(); Pr->GetCharacterMovement()->DisableMovement(); Grave = FMath::Max(Grave - Dt * .45f, -1.9f); C.Z += (Grave - L.Y) * 100; Pr->SetActorLocation(C, false, nullptr, ETeleportType::TeleportPhysics); } else { bSunk = false; Pr->GetCharacterMovement()->SetMovementMode(MOVE_Falling); }
}
void AEmCruise::Frame(float Dt)
{
	auto* Gm = G(); auto* Pr = P(); const FVector L = Here(Pr->Feet()); if (auto* Pc = GetWorld()->GetFirstPlayerController()) if (Pc->PlayerCameraManager) Eye_ = Pc->PlayerCameraManager->GetCameraLocation(); const float Fk = FMath::FRand() < .12f ? Rr(.1f, .6f) : 1; Set("Flick", Fk); Eye->Settings.AutoExposureMinBrightness = FMath::Lerp(Dawn() ? -1.f : -1.7f, Air.Min, InnK);
	for (auto& Q : Ship) if (!Q.bWork && !Q.bPost && Hs(Q.I) < .1) { auto& La = Lamps[Q.L]; if (La.I > 0 && La.L.IsValid() && La.L->IsVisible()) La.L->SetIntensity(La.I * Fk); }
	for (auto& Q : Boards) if (Q.A != Q.To) { Q.A = Q.To > Q.A ? FMath::Min(Q.To, Q.A + Dt * 2.2f) : Q.To; if (Q.L.IsValid()) Q.L->SetRelativeRotation(EmRot(2.1f - Q.A * 2.35f, 0, 0)); if (Q.B.IsValid()) Q.B->SetScalarParameterValue(TEXT("Col"), Q.A > .9f ? 2 : 1); }
	if (SkyT > 0 && (SkyT -= Dt) <= 0) if (auto* S = Mine<USkyLightComponent>(GetWorld())) S->RecaptureSky();
	if ((bBeat = (BeatT += Dt) > .045f)) { BeatT = 0; BeatN++; } Traps(Dt); Folk(Dt); Fence(); Flush(Dt); Sink(Dt);
	// ---- indoors the haze is only what the lamps make of it
	const bool bDay = Dawn(); if ((InnT -= Dt) < 0) { InnT = .5f; Inn = Outdoors(Here(Gm->Film.Up ? Eye_ : Pr->GetActorLocation())) ? 0 : 1; } InnK += (Inn - InnK) * (1 - FMath::Exp(-Dt * 1.6f)); if (FMath::Abs(InnK - FogWas) > .01f) { FogWas = InnK; if (auto* F = Mine<UExponentialHeightFogComponent>(GetWorld())) F->SetFogInscatteringColor((bDay ? FLinearColor(.2f, .17f, .18f) : Air.Fog) * (1 - InnK * .82f)); }
	if (FMath::FRand() < Dt * 9) { AEmFx::FBit B; if (Inn < .5f) { B.P = Pr->Feet() + FVector(Rr(-1600, 1600), Rr(-1200, 1200), Rr(10, 160)); B.V = FVector(Rr(-70, -30), Rr(-10, 10), 0); B.Size = Rr(160, 300); B.Life = Rr(4, 7); B.C = bDay ? FLinearColor(.3f, .25f, .22f, .06f) : FLinearColor(.08f, .1f, .13f, .07f); Gm->Fx->Add(2, B); } else { B.P = Pr->Feet() + FVector(Rr(-700, 700), Rr(-600, 600), 300); B.V = FVector::ZeroVector; B.Size = 1.2f; B.Life = .8f; B.Grav = 900; B.Len = 2; B.C = FLinearColor(.2f, .26f, .32f); Gm->Fx->Add(1, B); } }
	if ((Rum -= Dt) < 0) { Rum = Rr(20, 44); if (!Gm->Boss) { const FVector W = Pr->Feet() + FVector(Rr(-2000, 2000), 0, -600); PlaySnd(TEXT("gate"), W, .5f, .32f, 14); PlaySnd(TEXT("troll_roar"), W, .12f, .3f, 14); } }
}
