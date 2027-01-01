#include "EmberBreach.h"
#include "EmberGameMode.h"
#include "EmberPilgrim.h"
#include "EmberWake.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

AEmBreach::AEmBreach() { PrimaryActorTick.bCanEverTick = true; PrimaryActorTick.TickGroup = TG_PostPhysics; RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); }
AEmGameMode* AEmBreach::G() const { return GetWorld()->GetAuthGameMode<AEmGameMode>(); }
AEmPilgrim* AEmBreach::P() const { return G()->Player.Get(); }
static void Body_(UPrimitiveComponent* C, bool bOn) { C->SetCollisionObjectType(bOn ? ECC_PhysicsBody : ECC_WorldStatic); C->SetCollisionResponseToAllChannels(ECR_Block); C->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics); C->SetCanEverAffectNavigation(false); } // loose stone does not push the camera about

// one piece of the floor: a prism over a many-sided outline, its sides rough; what it strikes with is the smooth hull of it
UProceduralMeshComponent* AEmBreach::Chunk(const TArray<FVector2D>& Q, float Z0, float Z1, FRandomStream& Rs)
{
	auto* C = NewObject<UProceduralMeshComponent>(this); C->SetupAttachment(RootComponent); C->bUseComplexAsSimpleCollision = false; C->bUseAsyncCooking = false; C->SetCullDistance(7000); TArray<FVector> V, N, Hull; TArray<int32> I; TArray<FVector2D> Uv; TArray<FLinearColor> Co; TArray<FProcMeshTangent> Tg; FVector2D M(0, 0); for (auto& A : Q) M += A / Q.Num();
	auto Tri = [&](const FVector& A, const FVector& B, const FVector& D) { const FVector Nn = -FVector::CrossProduct(B - A, D - A).GetSafeNormal(); for (const FVector& E : { A, B, D }) { I.Add(V.Num()); V.Add(E); N.Add(Nn); Uv.Add(FVector2D(E.X, E.Y) / 100); Co.Add(FLinearColor::White); } };
	TArray<FVector> Ring[4]; const float Zs[] = { Z1, Z1 - (Z1 - Z0) * .12f, Z0 + (Z1 - Z0) * .45f, Z0 }; for (int32 K = 0; K < Q.Num(); K++) { const FVector2D A = Q[K], B = Q[(K + 1) % Q.Num()]; const int32 Cuts = FMath::Clamp(FMath::RoundToInt(float((B - A).Size()) / 28), 1, 6); for (int32 S = 0; S < Cuts; S++) for (int32 L = 0; L < 4; L++) { const FVector2D E = FMath::Lerp(A, B, double(S) / Cuts), In = (M - E).GetSafeNormal(); const float D = (L == 0 ? 3.5f : L == 1 ? .5f : L == 2 ? 3 : 7) + Rs.FRandRange(0, L == 0 ? 3 : 7); Ring[L].Add(FVector(E + In * D, Zs[L] + (L == 1 || L == 2 ? Rs.FRandRange(-4, 4) : L == 3 ? Rs.FRandRange(0, 6) : 0))); } }
	const int32 K = Ring[0].Num(); const FVector Ct(M, Z1), Cb(M, Z0 + 2); for (int32 A = 0; A < K; A++) { const int32 B = (A + 1) % K; Tri(Ct, Ring[0][B], Ring[0][A]); Tri(Cb, Ring[3][A], Ring[3][B]); for (int32 L = 0; L < 3; L++) { Tri(Ring[L][A], Ring[L][B], Ring[L + 1][A]); Tri(Ring[L][B], Ring[L + 1][B], Ring[L + 1][A]); } }
	for (auto& A : Q) for (float Z : { Z0, Z1 }) Hull.Add(FVector(A + (M - A).GetSafeNormal() * 2.5, Z)); C->SetCollisionConvexMeshes({ Hull }); C->CreateMeshSection_LinearColor(0, V, I, N, Uv, Co, Tg, false); C->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Emberfall/Mat/M_walk_chunk.M_walk_chunk"))); Body_(C, false); C->RegisterComponent(); C->SetWorldLocation(Up); Keep.Add(C); return C;
}
void AEmBreach::Lay(const FVector& Top, const FVector& Bottom)
{
	Up = Top; Dn = Bottom; SetActorLocation(Top); FRandomStream Rs(41);
	for (int32 Lay_ = 0; Lay_ < 2; Lay_++) // two courses: paving above, rubble masonry under it, each broken its own way, finer where the bell strikes
	{
		TArray<FVector2D> S; const int32 N = Lay_ ? 17 : 36; for (int32 Try = 0; S.Num() < N && Try < 4000; Try++) { const float R = (Hole + 30) * FMath::Pow(Rs.FRand(), .68f), A = Rs.FRand() * 2 * PI; const FVector2D Q(FMath::Cos(A) * R, FMath::Sin(A) * R); const float Gap = (Lay_ ? 1.5f : 1) * (55 + R * .13f); if (!S.ContainsByPredicate([&](const FVector2D& E) { return FVector2D::Distance(E, Q) < Gap; })) S.Add(Q); }
		for (int32 I = 0; I < S.Num(); I++)
		{
			TArray<FVector2D> Q; for (int32 K = 0; K < 12; K++) { const float A = (K + .5f) * PI / 6, R = Hole / FMath::Cos(PI / 12); Q.Add(FVector2D(FMath::Cos(A) * R, FMath::Sin(A) * R)); }
			for (int32 J = 0; J < S.Num() && Q.Num() > 2; J++) if (J != I) { const FVector2D M = (S[I] + S[J]) / 2, D = S[J] - S[I]; TArray<FVector2D> O; for (int32 K = 0; K < Q.Num(); K++) { const FVector2D A = Q[K], B = Q[(K + 1) % Q.Num()]; const double Da = (A - M) | D, Db = (B - M) | D; if (Da <= 0) O.Add(A); if ((Da < 0) != (Db < 0) && FMath::Abs(Da - Db) > 1e-6) O.Add(FMath::Lerp(A, B, Da / (Da - Db))); } Q = MoveTemp(O); }
			TArray<FVector2D> Cl; for (auto& A : Q) if (!Cl.Num() || (FVector2D::Distance(Cl.Last(), A) > 6 && FVector2D::Distance(Cl[0], A) > 6)) Cl.Add(A); if (Cl.Num() < 3) continue; // no splinters
			FBit B; FVector2D M(0, 0); float Far = 0; for (auto& A : Cl) { M += A / Cl.Num(); Far = FMath::Max(Far, float(A.Size())); } for (auto& A : Cl) B.Size = FMath::Max(B.Size, float(FVector2D::Distance(A, M))); B.C = Chunk(Cl, Lay_ ? -97 : -37, Lay_ ? -38 : 0, Rs); B.Mid = FVector(M, Lay_ ? -68 : -18); B.R = M.Size(); const bool bRim = Far > Hole - 6; const float Luck = Rs.FRand(); B.At = B.R < 265 ? 0 : !bRim ? Rs.FRandRange(.04f, .3f) : Luck < .3f && B.Size < 150 ? -1 : Luck < .72f ? Rs.FRandRange(.15f, .6f) : Rs.FRandRange(.9f, 2.6f); Bits.Add(B);
		}
	}
	Lid = NewObject<UStaticMeshComponent>(this); Lid->SetupAttachment(RootComponent); Lid->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"))); Lid->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Emberfall/Mat/M_walk_floor.M_walk_floor"))); Body_(Lid, false); Lid->RegisterComponent(); Lid->SetWorldLocation(Up - FVector(0, 0, 50)); Lid->SetWorldScale3D(FVector(8.8, 8.8, 1));
	// the bell: what falls is a hull of its shape, the bronze hangs on it
	Body = NewObject<UProceduralMeshComponent>(this); Body->SetupAttachment(RootComponent); Body->bUseComplexAsSimpleCollision = false; Body->bUseAsyncCooking = false; TArray<FVector> H; for (const FVector2D& Q : { FVector2D(255, -480), FVector2D(232, -415), FVector2D(135, -20), FVector2D(45, 88) }) for (int32 K = 0; K < 14; K++) { const float A = K * 2 * PI / 14; H.Add(FVector(FMath::Cos(A) * Q.X, FMath::Sin(A) * Q.X, Q.Y)); } Body->SetCollisionConvexMeshes({ H }); Body_(Body, true); Body->SetCollisionEnabled(ECollisionEnabled::NoCollision); Body->RegisterComponent(); Body->SetWorldLocation(Up + FVector(0, 0, Hang));
	Bell = NewObject<UStaticMeshComponent>(this); Bell->SetupAttachment(Body); Bell->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Emberfall/Kit/great/great/StaticMeshes/great.great"))); Bell->SetCollisionEnabled(ECollisionEnabled::NoCollision); Bell->SetCanEverAffectNavigation(false); Bell->RegisterComponent();
	for (int32 K = 0; K < 4; K++) { auto* C = NewObject<UStaticMeshComponent>(this); C->SetupAttachment(RootComponent); C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Emberfall/Kit/great_chain/great_chain/StaticMeshes/great_chain.great_chain"))); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCanEverAffectNavigation(false); C->RegisterComponent(); const float A = PI / 4 + K * PI / 2; C->SetWorldLocationAndRotation(Up + FVector(FMath::Cos(A) * 62, FMath::Sin(A) * 62, Hang + 82 + 1305 * .22f), FRotator(0, K * 45, 0)); C->SetWorldScale3D(FVector(.42f, .42f, .22f)); Chain.Add(C); }
	for (int32 K = 0; K < 2; K++) { auto* L = NewObject<UPointLightComponent>(this); L->SetupAttachment(RootComponent); L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(K ? 7 : 5); L->SetLightColor(FLinearColor(.45f, .66f, 1)); L->SetAttenuationRadius(K ? 2400 : 1500); L->SetSourceRadius(60); L->SetCastShadows(false); L->RegisterComponent(); L->SetWorldLocation(K ? Dn + FVector(0, 0, 1500) : Up - FVector(0, 0, 900)); L->SetVisibility(false); Glow.Add(L); } // a cold light in the shaft, so that one sees there is a bottom to it
	Beam = NewObject<USpotLightComponent>(this); Beam->SetupAttachment(RootComponent); Beam->SetIntensityUnits(ELightUnits::Candelas); Beam->SetIntensity(0); Beam->SetLightColor(FLinearColor(.62f, .78f, 1)); Beam->SetAttenuationRadius(3200); Beam->SetOuterConeAngle(34); Beam->SetInnerConeAngle(16); Beam->SetSourceRadius(40); Beam->SetCastShadows(true); Beam->SetVolumetricScatteringIntensity(2); Beam->RegisterComponent(); Beam->SetWorldLocationAndRotation(Up + FVector(0, 0, 1535), FRotator(-90, 0, 0)); Beam->SetVisibility(false); // where the chains tore out of the vault the moon comes in
	Whole(); UE_LOG(LogTemp, Display, TEXT("EMBER breach: %d pieces in the floor"), Bits.Num());
}
void AEmBreach::Whole() { State = 0; T = Since = 0; Lid->SetVisibility(true); Lid->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics); for (auto& B : Bits) { B.C->SetVisibility(false); B.C->SetCollisionEnabled(ECollisionEnabled::NoCollision); } if (Bits.Num()) { Bits[0].C->SetWorldLocation(Up - FVector(0, 0, 2)); Bits[0].C->SetVisibility(true); } /* one lies unseen inside the lid: its stone is known to the renderer long before the floor breaks */ }
void AEmBreach::Loose(FBit& B, const FVector& V)
{
	B.Where = 1; Body_(B.C, true); B.C->BodyInstance.bUseCCD = true; B.C->SetSimulatePhysics(true); B.C->SetMassOverrideInKg(NAME_None, FMath::Clamp(B.Size * B.Size * .05f, 40.f, 900.f)); B.C->SetLinearDamping(.05f); B.C->SetAngularDamping(.25f); B.C->SetPhysicsLinearVelocity(V); B.C->SetPhysicsAngularVelocityInDegrees(FMath::VRand() * FMath::FRandRange(20.f, 110.f));
}
// from the hall's end of the shaft to the ribs' end, with the speed it has; Out: how hard it is thrown aside on the way, so that the middle stays free
bool AEmBreach::Carry(UPrimitiveComponent* C, const FVector& W, float Out) { FVector O = W - Up; const FVector D(O.X, O.Y, 0); const FVector V = C->GetPhysicsLinearVelocity(); C->SetWorldLocation(C->GetComponentLocation() + Dn - Up + FVector(0, 0, Cut + Out_), false, nullptr, ETeleportType::TeleportPhysics); C->SetPhysicsLinearVelocity(FVector(V.X * .4, V.Y * .4, FMath::Max(V.Z, -1700.)) + (D.Size() > 20 ? D.GetSafeNormal() : FVector(1, 0, 0)) * Out); return true; }
void AEmBreach::Go() { if (State) return; State = 1; T = 0; auto* Gm = G(); Gm->Toast(TEXT("종을 매단 사슬이 끊어진다 · 가운데에서 물러서라")); Gm->Sound(TEXT("gate"), nullptr, .8f, .5f); UE_LOG(LogTemp, Display, TEXT("EMBER breach: the chains part")); }
void AEmBreach::Crash()
{
	State = 3; Since = 0; auto* Gm = G(); auto* Pl = P(); Lid->SetVisibility(false); Lid->SetCollisionEnabled(ECollisionEnabled::NoCollision); for (auto& L : Glow) L->SetVisibility(true);
	if (Bits.Num()) Bits[0].C->SetWorldLocation(Up); for (auto& B : Bits) { B.C->SetVisibility(true); Body_(B.C, false); if (B.At == 0) { const FVector O = B.Mid.GetSafeNormal2D(); Loose(B, O * FMath::FRandRange(40.f, 190.f) + FVector(0, 0, B.R < 190 ? FMath::FRandRange(-1150.f, -800.f) : FMath::FRandRange(-420.f, 320.f))); } } const FVector V = Body->GetPhysicsLinearVelocity(); Body->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Ignore); Body->SetPhysicsLinearVelocity(FVector(V.X, V.Y, -900)); // the stone takes some of its speed
	Gm->Sound(TEXT("bell"), nullptr, 1, .5f); Gm->Sound(TEXT("stone_crumble"), nullptr, 1, .6f); Gm->Sound(TEXT("stone_crumble"), nullptr, .9f, .85f); Gm->Later.Add({ .45f, [Gm] { Gm->Sound(TEXT("stone_crumble"), nullptr, .8f, .5f); } }); Gm->Sound(TEXT("boss_slam"), nullptr, 1, .55f); for (int32 K = 0; K < 10; K++) Gm->Dust(Up + EmDir(K * .628f) * 300, 9, 2.6f); Gm->Embers(Up, 30, 2.5f, 3); if (auto* W = AEmWake::On(GetWorld())) W->Crash(Up); if (FVector::Dist(Pl->GetActorLocation(), Up) < 2500) Pl->ShakeCam(1); UE_LOG(LogTemp, Display, TEXT("EMBER breach: the bell strikes the floor after %.2f s"), T);
}
// a record in which it has long happened: the same pieces, already on their way down far below while nobody is there
void AEmBreach::Open()
{
	if (State > 2) return; if (Bits.Num()) Bits[0].C->SetWorldLocation(Up); State = 3; Since = 0; Lid->SetVisibility(false); Lid->SetCollisionEnabled(ECollisionEnabled::NoCollision); for (auto& L : Glow) L->SetVisibility(true); for (auto& C : Chain) C->SetVisibility(false); BeamK = 1; Bell->SetVisibility(false); for (auto& B : Bits) { const bool bIn = B.At < 0; B.C->SetVisibility(bIn); if (bIn) Body_(B.C, false); } bPend = true;
}
void AEmBreach::Lie() // as soon as there is a floor below to lie on
{
	bPend = false; Bell->SetVisibility(true); int32 N = 0; for (auto& B : Bits) { if (B.At < 0) continue; B.C->SetVisibility(true); FVector W; float A = N * 2.4f; do { A += .5f; const float R = 230 + 560 * FMath::Sqrt((N * 7 % 50) / 50.f); W = Dn + FVector(FMath::Cos(A) * R, FMath::Sin(A) * R * .9, 90 + N * 22); } while (FVector2D::Distance(FVector2D(W), FVector2D(Dn) + FVector2D(-520, -60)) < 360); N++; const FQuat Q(FVector(FMath::Cos(A * 3), FMath::Sin(A * 3), 0), FMath::FRandRange(0.f, .7f)); B.C->SetWorldLocationAndRotation(W - Q.RotateVector(B.Mid), Q, false, nullptr, ETeleportType::TeleportPhysics); Loose(B, FVector::ZeroVector); B.Where = 2; }
	Body->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics); Body->BodyInstance.bUseCCD = true; Body->SetSimulatePhysics(true); Body->SetMassOverrideInKg(NAME_None, 12000); Body->SetWorldLocationAndRotation(Dn + FVector(-430, -60, 330), FRotator(0, 40, 78), false, nullptr, ETeleportType::TeleportPhysics); bBellBelow = true; UE_LOG(LogTemp, Display, TEXT("EMBER breach: open since long"));
}
void AEmBreach::Tick(float Dt)
{
	Super::Tick(Dt); auto* Gm = G(); auto* Pl = P(); if (!Pl || Up.IsZero()) return; const FVector Me = Pl->GetActorLocation(), O = Me - Up; T += Dt; const bool bHere = FVector::Dist(Me, Up) < 3000;
	if (State && T > 1.9f) BeamK = FMath::Min(1.f, BeamK + Dt * 1.1f); if (Beam->IsVisible() != (BeamK > 0 && bHere)) Beam->SetVisibility(BeamK > 0 && bHere); if (BeamK > 0) Beam->SetIntensity(95 * BeamK);
	if (bHere && Pl->Alive() && Pl->State == EEm::Free && O.Size2D() > 200 && (State == 1 || State == 2 || (State == 3 && Since < 1.6f)) && Pl->In.Look.IsNearlyZero()) { Pl->CamYaw = EmWrap(Pl->CamYaw + EmWrap(EmYawOf(O) - Pl->CamYaw) * EmDamp(2.6f, Dt)); Pl->CamPitch += ((State == 3 ? .34f : State == 2 ? .0f : -.3f) - Pl->CamPitch) * EmDamp(State == 1 ? 2.2f : 6, Dt); } // his eyes go where the noise is, unless he looks elsewhere himself
	if (State == 1) // it swings wider, dust runs from the vault, one chain after the other goes
	{
		const float K = FMath::Min(1.f, T / 2.6f), A = .05f * K * FMath::Sin(T * 4.2f); Body->SetWorldRotation(FQuat(FVector(0, 1, 0), A) * FQuat(FVector(1, 0, 0), T > 1.9f ? FMath::Min(.09f, (T - 1.9f) * .5f) : 0)); Pl->ShakeCam(K * .22f); if (FMath::FRand() < Dt * 9) Gm->Dust(Up + FVector(FMath::FRandRange(-250.f, 250.f), FMath::FRandRange(-250.f, 250.f), 1480), 3, .8f);
		for (int32 I = 0; I < 2; I++) if (T > 1.2f + I * .7f && Chain[I]->IsVisible()) { Chain[I]->SetVisibility(false); Gm->Sound(TEXT("anvil"), nullptr, .9f, .6f + I * .1f); Gm->Embers(Up + FVector(0, 0, Hang + 90), 26, .3f, 3); }
		if (T > 2.8f) { State = 2; for (auto& C : Chain) C->SetVisibility(false); Gm->Sound(TEXT("anvil"), nullptr, 1, .45f); Body->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics); Body->BodyInstance.bUseCCD = true; Body->SetSimulatePhysics(true); Body->SetMassOverrideInKg(NAME_None, 12000); Body->SetLinearDamping(0); Body->SetAngularDamping(.1f); Body->SetPhysicsAngularVelocityInDegrees(FVector(3, 5, 0)); }
	}
	if (State == 2)
	{
		const float Low = Body->GetComponentLocation().Z - 480 - Up.Z; if (O.Size2D() < 330 && O.Z > -50 && O.Z < 400 && Low < 520) { const FVector D = O.Size2D() > 5 ? O.GetSafeNormal2D() : FVector(0, 1, 0); Pl->SetActorLocation(Me + D * FMath::Min(1400 * Dt, 335 - O.Size2D()), true); } /* the wind of it drives him from under */ if (Low < 26 || T > 6) Crash();
	}
	if (State < 3) return; if (bPend) { if (G()->Floor(Dn + FVector(300, 0, 200)) > Dn.Z - 60) Lie(); else return; } Since += Dt;
	if (!bBellBelow) { const FVector V = Body->GetPhysicsLinearVelocity(), C = Body->GetComponentLocation() - Up; Body->SetPhysicsLinearVelocity(FVector(FMath::Clamp(V.X - C.X * .5, -60., 60.), FMath::Clamp(V.Y - C.Y * .5, -60., 60.), FMath::Min(V.Z, -620.))); Body->SetPhysicsAngularVelocityInDegrees(Body->GetPhysicsAngularVelocityInDegrees().GetClampedToMaxSize(9)); } // so heavy that nothing under it holds it up or lays it on its side: it drives everything before it down the shaft
	for (auto& B : Bits)
	{
		if (B.Where == 0) { if (B.At > 0 && Since > B.At && Since < 9) { const FVector In = -B.Mid.GetSafeNormal2D(); Loose(B, In * 60 + FVector(0, 0, -60)); if (B.At > .8f) { Gm->SoundAt(TEXT("stone_crumble"), Up + B.Mid, .7f, .8f); Gm->Dust(Up + B.Mid, 5, .8f); } } continue; }
		if (B.Where == 3) continue; const FVector C = B.C->GetCenterOfMass(); if (B.Where == 1 && C.Z < Up.Z - Cut) { Carry(B.C, C, FMath::FRandRange(170.f, 380.f)); B.Where = 2; if (B.Size > 70) Gm->SoundAt(TEXT("stone_crumble"), Dn + FVector(0, 0, 300), .4f, .8f); }
		else if (B.Where == 1 && Since > 4 && Since < 20 && FVector::Dist2D(C, Up) < Hole - 40 && C.Z > Up.Z - 300 && !B.C->RigidBodyIsAwake()) B.C->SetPhysicsLinearVelocity((Up - C).GetSafeNormal2D() * 160 + FVector(0, 0, -260)); // nothing stays wedged in the hole
		else if (Since > (B.Where == 2 ? 4 : 12) && !B.C->RigidBodyIsAwake()) { B.Where = 3; B.C->SetCollisionObjectType(ECC_WorldStatic); /* now it keeps the camera out like any wall */ if (B.Size < 62) B.C->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore); } // he walks over the small ones
		if (C.Z < Dn.Z - 600) { B.C->SetSimulatePhysics(false); B.C->SetVisibility(false); B.C->SetCollisionEnabled(ECollisionEnabled::NoCollision); B.Where = 3; }
	}
	if (!bBellBelow && Body->GetComponentLocation().Z - 200 < Up.Z - Cut) { bBellBelow = true; Body->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block); Carry(Body, Body->GetComponentLocation() + FVector(-300, -40, 0) - FVector((Body->GetComponentLocation() - Up).X, 0, 0), 300); Body->SetPhysicsAngularVelocityInDegrees(FVector(12, -46, 8)); Gm->Later.Add({ 1.1f, [Gm] { Gm->Sound(TEXT("bell"), nullptr, .7f, .4f); Gm->Sound(TEXT("boss_slam"), nullptr, .6f, .45f); } }); }
	if (bBellBelow && Body->IsSimulatingPhysics()) { RestT = Body->GetPhysicsLinearVelocity().Size() < 14 && Body->GetPhysicsAngularVelocityInDegrees().Size() < 5 ? RestT + Dt : 0; if (RestT > .6f || !Body->RigidBodyIsAwake()) { RestT = 0; Body->SetSimulatePhysics(false); Body->SetCollisionObjectType(ECC_WorldStatic); UE_LOG(LogTemp, Display, TEXT("EMBER breach: the bell lies still")); } } // twelve tons that have come to rest stay so, and keep the camera out like any wall
	if (Body->GetComponentLocation().Z < Dn.Z - 800) Body->SetWorldLocationAndRotation(Dn + FVector(-560, 0, 300), FRotator(0, 0, 80), false, nullptr, ETeleportType::ResetPhysics);
	// he himself
	auto* M = Pl->GetCharacterMovement(); if (!bDrop && Pl->Alive() && O.Size2D() < 620 && O.Z < -Cut + 90 && O.Z > -Cut - 600) { const FVector V = M->Velocity; FVector W = Me + Dn - Up + FVector(0, 0, Cut + Out_); W.Y = Dn.Y + FMath::Clamp(W.Y - Dn.Y, -90., 90.); W.X = Dn.X + FMath::Clamp(W.X - Dn.X, -200., 200.); if (bBellBelow) { double Best = 1e9; const FVector W0 = W; for (int32 I = -8; I <= 8; I++) for (int32 J = -1; J <= 1; J++) { const FVector Q(Dn.X + I * 40, Dn.Y + J * 90, W0.Z); FHitResult Hb; const double E = FVector::Dist2D(Q, W0); if (E < Best && !Body->SweepComponent(Hb, Q, Q - FVector(0, 0, Out_ + 900), FQuat::Identity, FCollisionShape::MakeSphere(85), false)) { Best = E; W = Q; } } } /* not onto the bell */ const float Yw = Pl->Yaw; Pl->Place(W - FVector(0, 0, Pl->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 4), Yw); M->SetMovementMode(MOVE_Falling); M->Velocity = FVector(0, 0, FMath::Max(V.Z, -1900.)); bDrop = true; Gm->Fade = FMath::Max(Gm->Fade, .55f); UE_LOG(LogTemp, Display, TEXT("EMBER breach: he is carried over at %.0f cm/s"), V.Z); }
	if (bDrop) { Pl->ResetFall(); if (M->Velocity.Z < -2000) M->Velocity.Z = -2000; if (Pl->Ground() || !Pl->Alive() || Me.Z < Dn.Z - 300) { bDrop = false; if (Me.Z < Dn.Z - 300) Pl->Place(Dn + FVector(0, 200, 30), PI); Pl->Set(EEm::Interact); Pl->Play("land", .05f, .8f); Pl->ShakeCam(.9f); Gm->Sound(TEXT("boss_slam"), nullptr, .7f, .7f); Gm->Dust(Pl->Feet(), 16, 1.5f); if (auto* W = AEmWake::On(GetWorld())) W->Land(Pl->Feet()); if (Through) Through(); } }
}
