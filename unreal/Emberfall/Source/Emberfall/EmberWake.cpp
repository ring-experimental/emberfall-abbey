#include "EmberWake.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "Components/BoxComponent.h"
#include "EmberFx.h"
#include "EmberGameMode.h"
#include "EmberPilgrim.h"
#include "EmberTouch.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/DecalComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Particles/ParticleSystem.h"
#include "UObject/UObjectIterator.h"

static FString Shape(const TCHAR* N) { return FString::Printf(TEXT("/Game/Emberfall/Wake/%s/%s/StaticMeshes/%s.%s"), N, N, N, N); }
static const TCHAR* const SCAN[] = { TEXT("vd4hbizcb"), TEXT("uhpocesfa"), TEXT("veipbcmcb"), TEXT("uhprdg2fa"), TEXT("vctkci0fa") }; // "Ice Cliff", Quixel Megascans: a curtain of icicles, three walls, a pillar
static UMaterialInterface* Mat(const TCHAR* N) { return LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Emberfall/Mat/%s.%s"), N, N)); }
static float S01(float X) { X = FMath::Clamp(X, 0.f, 1.f); return X * X * (3 - 2 * X); } static float Span(float T, float A, float B) { return S01((T - A) / (B - A)); } static float Rr(float A, float B) { return FMath::FRandRange(A, B); }
static constexpr float CRACK = 242, MID = 300, SIDE = 38, BIG = .9f, CUT1 = 3.7f, CUT2 = 10.0f, CUT3 = 15.0f, CUT4 = 21.6f, CUT5 = 28.6f, ENDS = 43, DRY = .5f; // the cuts of the film, in seconds
static const FVector SUN = FVector(1, .10, .235).GetSafeNormal();

AEmWake::AEmWake() { PrimaryActorTick.bCanEverTick = true; PrimaryActorTick.TickGroup = TG_PostPhysics; RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); }
AEmWake* AEmWake::On(UWorld* W) { for (TActorIterator<AEmWake> It(W); It; ++It) return *It; return nullptr; }
AEmGameMode* AEmWake::G() const { return GetWorld()->GetAuthGameMode<AEmGameMode>(); }
AEmPilgrim* AEmWake::P() const { return G()->Player.Get(); }
UStaticMeshComponent* AEmWake::Put(const TCHAR* Path, USceneComponent* To, const FVector& W, const FRotator& R, const FVector& S, bool bShadow)
{
	auto* C = NewObject<UStaticMeshComponent>(this); C->SetupAttachment(To ? To : RootComponent.Get()); C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, Path)); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCanEverAffectNavigation(false); C->SetCastShadow(bShadow); C->RegisterComponent(); C->SetWorldLocationAndRotation(W, R); C->SetWorldScale3D(S); return C;
}
UInstancedStaticMeshComponent* AEmWake::Heap(const TCHAR* Path, int32 Data, bool bShadow) { auto* C = NewObject<UInstancedStaticMeshComponent>(this); C->SetupAttachment(RootComponent); C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, Path)); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCanEverAffectNavigation(false); C->SetCastShadow(bShadow); C->NumCustomDataFloats = Data; C->RegisterComponent(); return C; }
UPointLightComponent* AEmWake::Lamp(const FVector& W, float Cd, float R, const FLinearColor& C, bool bShadow) { auto* L = NewObject<UPointLightComponent>(this); L->SetupAttachment(RootComponent); L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(Cd); L->SetAttenuationRadius(R); L->SetLightColor(C); L->SetCastShadows(bShadow); L->SetSourceRadius(30); L->RegisterComponent(); L->SetWorldLocation(W); return L; }
UNiagaraComponent* AEmWake::Fx(UWorld* W, const TCHAR* Path, const FVector& P, const FRotator& R, float S)
{
	const FString N = FPaths::GetBaseFilename(Path); UObject* O = LoadObject<UObject>(nullptr, *(FString(Path) + TEXT(".") + N)); if (auto* Q = Cast<UNiagaraSystem>(O)) return UNiagaraFunctionLibrary::SpawnSystemAtLocation(W, Q, P, R, FVector(S)); if (auto* Q = Cast<UParticleSystem>(O)) UGameplayStatics::SpawnEmitterAtLocation(W, Q, P, R, FVector(S)); else UE_LOG(LogTemp, Error, TEXT("EMBER wake: no effect %s"), Path); return nullptr;
}
enum { DUST, FIRE, ICE, SUCK, SPARK }; static const TCHAR* const FXS[] = { TEXT("/NiagaraFluids/Templates/Gas/3D/Systems/Grid3D_Gas_DustExplosion"), TEXT("/NiagaraFluids/Templates/Gas/3D/Systems/Grid3D_Gas_Explosion"), TEXT("/Game/Realistic_Starter_VFX_Pack_Vol2/Particles/Hit/P_Ice"), TEXT("/Game/AbsorbtionFX/FX/NS_Absorption_Orange"), TEXT("/Game/Sparks_Embers/Niagara/NS_Sparks05") };
UNiagaraComponent* AEmWake::Gas(const FVector& At, float S, int32 Res, bool bFire) { if (EmSmall() || G()->Opt.Grp[4] < 2) return nullptr; auto* C = Fx(GetWorld(), FXS[bFire ? FIRE : DUST], At, FRotator::ZeroRotator, S); if (!C) return nullptr; C->SetVariableBool(TEXT("DrawBounds"), false); C->SetVariableInt(TEXT("ResolutionMaxAxis"), Res); TWeakObjectPtr<UNiagaraComponent> W = C; C->SetVisibility(false); G()->Later.Add({ .1f, [W] { if (W.IsValid()) W->SetVisibility(true); } }); /* its first picture is the whole box, white */ G()->Later.Add({ 6.5f, [W] { if (W.IsValid()) W->DestroyComponent(); } }); return C; }
void AEmWake::Snow(const FVector& At, float R, int32 N, const FLinearColor& Cl, float Fast) { for (int32 I = 0; I < N; I++) { AEmFx::FBit B; const FVector D = EmDir(Rr(0, 6.28f)); B.P = At + D * R * Rr(.15f, 1); B.V = (D * R * Rr(.08f, .34f) + FVector(0, 0, R * Rr(.05f, .5f))) * Fast; B.Life = Rr(3.f, 6.5f); B.Size = R * Rr(.35f, .9f); B.Drag = .5f * Fast; B.Grav = R * .05f; B.C = Cl; G()->Fx->Add(2, B); } }
void AEmWake::Try(int32 I) { auto* Pl = P(); const FVector At = Pl->Feet() + EmDir(Pl->CamYaw + PI) * 900; if (I == 90 || I == 91) Gas(At, 3.5f, 144, I == 91); else if (I == 92) Crash(At); else if (I >= 0 && I < UE_ARRAY_COUNT(FXS)) Fx(GetWorld(), FXS[I], At); }

// ---------------------------------------------------------------- the hall of ribs
// behind the picture of the loading: every effect once, a thimble large before the camera, so that its shaders are ready when it is wanted
void AEmWake::Early_(float Dt)
{
	const float Was_ = Early; Early += Dt; if (Was_ > .25f || Early <= .25f) return; auto* Pc = GetWorld()->GetFirstPlayerController(); if (!Pc || !Pc->PlayerCameraManager) return; const FVector C = Pc->PlayerCameraManager->GetCameraLocation(), Fw = Pc->PlayerCameraManager->GetCameraRotation().Vector(); const bool bGas = !EmSmall() && G()->Opt.Grp[4] >= 2;
	for (int32 K = 0; K < 3; K++) { FBit B; B.P = C - FVector(0, 0, 420) + Fw * (40 * K); B.S = FVector(.2f); B.Q = FQuat::Identity; B.W = B.V = FVector::ZeroVector; B.Fl = B.P.Z; B.Hue = .5f; B.Hot = 0; B.K = K; B.bLie = true; B.Age = 43; Bits.Add(B); } // a splinter of every kind, under the floor
	for (int32 K = 0; K < Held.Num(); K++) if (K > FIRE || bGas) { TWeakObjectPtr<UNiagaraComponent> W = Fx(GetWorld(), FXS[K], C + Fw * 120, FRotator::ZeroRotator, .02f); if (!W.IsValid()) continue; if (K <= FIRE) W->SetVariableInt(TEXT("ResolutionMaxAxis"), 32); G()->Later.Add({ 1.2f, [W] { if (W.IsValid()) W->DestroyComponent(); } }); }
}
void AEmWake::Lay(const FVector& HeartAt, const FVector& Fall)
{
	const double T0 = FPlatformTime::Seconds(); for (const TCHAR* N : FXS) Held.Add(LoadObject<UObject>(nullptr, *(FString(N) + TEXT(".") + FPaths::GetBaseFilename(N)))); UE_LOG(LogTemp, Display, TEXT("EMBER wake: effects read in %.2f s"), FPlatformTime::Seconds() - T0);
	H = HeartAt; F = Fall; O = H + FVector(0, 1.5e6, 0); SetActorLocation(H); FRandomStream Rs(17); const FVector C0 = H + FVector(-45, 0, MID); auto* Meta = P() ? P()->GetMesh() : nullptr; if (Meta) Meta->SetReceivesDecals(false);
	Heart = Put(*Shape(TEXT("heart")), nullptr, C0, FRotator(SIDE, 0, 0), FVector(BIG)); HeartMi = Heart->CreateAndSetMaterialInstanceDynamic(0); Heart->SetWorldPositionOffsetDisableDistance(0); Heart->SetLightingChannels(false, true, false); Heart->SetReceivesDecals(false);
	for (const FVector4& Q : { FVector4(-690, -250, 880, .30), FVector4(640, -330, 980, .34), FVector4(-380, -560, 1120, .24), FVector4(330, -600, 760, .22), FVector4(-860, 430, 1010, .26) }) { auto* S = Put(*Shape(TEXT("heart")), nullptr, H + FVector(Q.X, Q.Y, Q.Z), FRotator(SIDE + Rs.FRandRange(-12, 12), Rs.FRandRange(-50, 50), 0), FVector(Q.W)); if (!ColdMi) ColdMi = S->CreateAndSetMaterialInstanceDynamic(0); else S->SetMaterial(0, ColdMi); Small.Add(S); String(H + FVector(Q.X, Q.Y, Q.Z + 230 * Q.W), H + FVector(Q.X + 10, Q.Y, 1610), 1.005f); Ropes.Last().bHeart = true; }
	struct FTie { FVector Key, Value; }; for (const FTie& Q : std::initializer_list<FTie>{ { { -1130, 330, 1180 }, { -190, 60, 150 } }, { { 1130, 260, 1120 }, { 230, 40, 150 } }, { { -1130, 120, 420 }, { -290, 30, -20 } }, { { 1130, 160, 560 }, { 300, 20, 60 } }, { { -430, -330, 1560 }, { -90, -40, 250 } }, { { 420, -260, 1560 }, { 120, -30, 250 } }, { { -1130, -560, 760 }, { -240, -120, 60 } }, { { 1130, -520, 800 }, { 260, -130, 90 } }, { { -820, 470, 4 }, { -150, 110, -180 } }, { { 840, 430, 4 }, { 140, 120, -190 } }, { { -1130, 620, 860 }, { -130, 170, 90 } }, { { 1130, 660, 700 }, { 190, 140, 10 } } }) String(C0 + Q.Value, H + Q.Key, 1.035f);
	Link = Heap(*Shape(TEXT("link"))); Link->SetMaterial(0, Mat(TEXT("M_iron"))); for (int32 K = 0; K < 3; K++) { Glass.Add(Heap(*Shape(*FString::Printf(TEXT("shard%d"), K)), 2, false)); }
	// ice out of scans: walls of it between the columns, curtains of icicles where water ran down the ribs, pillars that grew up to them
	TArray<FTransform> I5[5]; auto At = [&](double X, double Y, double Z) { return H + FVector(X * 100, Y * 100, Z * 100); };
	for (int32 K = 0; K < 10; K++) for (int32 Sd = -1; Sd <= 1; Sd += 2) { const double Y = -1.8 + K * 4.4; const int32 W = 1 + Rs.RandRange(0, 2); const float S = Rs.FRandRange(.85f, 1.25f); if (Rs.FRand() < .8f) I5[W].Add(FTransform(FRotator(0, Sd * 90 + Rs.FRandRange(-7, 7), 0), At(Sd * 12.2, Y + Rs.FRandRange(-.5, .5), -.3), FVector(S * .72f, S * .9f, S * 1.35f)));
		if (Rs.FRand() < .55f) I5[4].Add(FTransform(FRotator(0, Sd * 90 + Rs.FRandRange(-30, 30), 0), At(Sd * 11.3, Y + 2.2, -.2), FVector(.62f, .62f, Rs.FRandRange(.7f, 1.7f)))); }
	for (int32 K = 0; K < 275; K++) Rs.FRand(); // (what follows stands where it always stood)
	// hanging ice: eight bunches cut out of the scan, never in a row: it grows where the roof leaks, so some ribs are bare and some are bearded, long ones with their young about them
	{
		static const float SOF[] = { 36, 37, 38.5f, 42.5f, 48.5f, 55, 63, 74, 87, 101, 119, 142, 144 }, WET[] = { .5f, 1, .22f, .7f, .06f, .85f, .4f, 1, .12f, .6f, .9f }; FRandomStream R(77); TArray<FTransform> D[8]; auto Near = [](double X, double Y) { return X * X + FMath::Square(Y - 33.4) < 30; };
		auto Hang = [&](int32 K, double X, double Y, double Z, float S, float L, float Yaw) { if (!Near(X, Y)) D[K].Add(FTransform(FRotator(R.FRandRange(-4, 4), Yaw, R.FRandRange(-4, 4)), At(X, Y, Z + .14 * S), FVector(S, S * R.FRandRange(.85f, 1.3f) * (R.FRand() < .5f ? -1 : 1), S * L))); };
		auto Size = [&] { return .62f * FMath::Exp(R.FRandRange(-.5f, .85f)); };
		for (int32 K = 0; K < 11; K++) { const double Y = -4 + K * 4.4, Hw = 3.6 * (3.2 + .35 * FMath::Sin(K * .5)); auto Under = [&](double X) { const double U = FMath::Min(FMath::Abs(X) / Hw, .999) * 12; const int32 I = int32(U); return 15.2 - .031 * FMath::Lerp(SOF[I], SOF[I + 1], U - I); };
			for (int32 J = 0; J < 30; J++) { const double X = R.FRandRange(-.9f, .9f) * Hw; const float N = FMath::PerlinNoise2D(FVector2D(X * .23 + 9, Y * .11)) * 1.5f + .32f + .25f * FMath::Square(X / Hw); if (R.FRand() > WET[K] * N) continue; const float S = Size(), Side = FMath::Abs(X / Hw); const int32 Q = R.FRand() < .45f ? R.RandRange(0, 3) : R.RandRange(4, 7); Hang(Q, X, Y + R.FRandRange(-.42f, .42f), Under(X), S, R.FRandRange(.6f, 1.15f) + .5f * Side, Q < 4 ? (R.FRand() < .7f ? 90 : 0) + R.FRandRange(-28, 28) : R.FRandRange(0, 360));
				for (int32 I = R.RandRange(0, 4); I > 0; I--) { const double X2 = FMath::Clamp(X + R.FRandRange(-1.1f, 1.1f), -.97 * Hw, .97 * Hw); Hang(R.FRand() < .6f ? 5 + R.RandRange(0, 1) : 0, X2, Y + R.FRandRange(-.5f, .5f), Under(X2), S * R.FRandRange(.25f, .6f), R.FRandRange(.5f, 1.3f), R.FRandRange(0, 360)); } } }
		for (int32 J = 0; J < 17; J++) { const double X = R.FRandRange(-10.5f, 10.5f), Y = R.FRandRange(-4, 41); const float S = R.FRandRange(1.1f, 2.1f); Hang(R.FRand() < .5f ? 7 : 4, X, Y, 16.5, S, R.FRandRange(.7f, 1.2f), R.FRandRange(0, 360)); for (int32 I = R.RandRange(2, 8); I > 0; I--) { const float A = R.FRandRange(0, 6.28f), Q = R.FRandRange(.5f, 2.4f); Hang(R.RandRange(1, 6), X + FMath::Cos(A) * Q, Y + FMath::Sin(A) * Q, 16.5, S * R.FRandRange(.25f, .75f) / (.6f + Q * .4f), R.FRandRange(.5f, 1.2f), R.FRandRange(0, 360)); } }
		for (int32 K = 0; K < 8; K++) { auto* C = Heap(*Shape(*FString::Printf(TEXT("drip%d"), K))); C->AddInstances(D[K], false, true); C->SetReceivesDecals(false); Ice.Add(C); }
	}
	for (int32 K = 0; K < 5; K++) { auto* C = Heap(*FString::Printf(TEXT("/Game/Fab/Megascans/3D/Ice_Cliff_%s/High/%s_tier_1/StaticMeshes/%s_tier_1.%s_tier_1"), SCAN[K], SCAN[K], SCAN[K], SCAN[K])); C->AddInstances(I5[K], false, true); C->SetReceivesDecals(false); C->SetMaterial(0, Mat(*FString::Printf(TEXT("M_wake_ice%d"), K))); Ice.Add(C); }
	auto Decal = [&](const TCHAR* N, int32 Sort) { auto* D = NewObject<UDecalComponent>(this); D->SetupAttachment(RootComponent); D->DecalSize = FVector(1000, 2900, 1500); D->SetFadeScreenSize(0); D->SetSortOrder(Sort); D->SetDecalMaterial(Mat(N)); D->RegisterComponent(); D->SetWorldLocationAndRotation(H + FVector(0, 1700, 760), FRotator(-90, 0, 0)); return D; };
	Frost = Decal(TEXT("M_wake_frost"), 1); FrostMi = Frost->CreateDynamicMaterialInstance(); Veins = Decal(TEXT("M_wake_veins"), 2); VeinMi = Veins->CreateDynamicMaterialInstance(); Veins->SetVisibility(false); Warm = Decal(TEXT("M_wake_veins"), 2); Warm->SetDecalMaterial(VeinMi); Warm->DecalSize = FVector(25); Warm->SetVisibility(false);
	Core = Lamp(C0 + FVector(0, 300, 40), 0, 2600, FLinearColor(1, .44f, .13f), true); Ember = Lamp(H + FVector(0, 215, CRACK), 0, 700, FLinearColor(1, .20f, .05f), true); for (int32 K = 0; K < 2; K++) Run.Add(Lamp(C0, 0, 2200, FLinearColor(1, .46f, .15f))); for (const FVector& Q : { FVector(0, -560, 620), FVector(-300, 1500, 980), FVector(300, 3100, 980) }) { auto* L = Lamp(H + Q, 0, 2400, FLinearColor(.42f, .68f, 1)); L->SetLightingChannels(true, true, false); Cold.Add(L); } Ember->SetLightingChannels(true, true, false);
	Coal = Put(TEXT("/Engine/BasicShapes/Sphere.Sphere"), nullptr, H, FRotator::ZeroRotator, FVector(.09f, .07f, .08f), false); Coal->SetMaterial(0, Mat(TEXT("M_ghost"))); if (auto* M = Coal->CreateAndSetMaterialInstanceDynamic(0)) M->SetVectorParameterValue(TEXT("Tint"), FLinearColor(2.4f, .34f, .06f)); Coal->SetVisibility(false);
	Stage_(); Reset(false); UE_LOG(LogTemp, Display, TEXT("EMBER wake: %d chains, %d pieces of ice, %d beasts"), Ropes.Num(), I5[0].Num() + I5[1].Num() + I5[2].Num() + I5[3].Num() + I5[4].Num(), Herd.Num());
}
void AEmWake::Reset(bool b)
{
	bWoken = b; Front = b ? 1.15f : 0; Vein = b ? 90 : 0; Seed = 0; Given = -1; Ign = b; Bits.Reset(); for (auto& R : Ropes) if (b && R.bHeart && R.P.Num() > 9) Part(R, 0); else if (!b) { R.bHeart = R.bWall = true; const int32 N = R.P.Num(); for (int32 I = 0; I < N; I++) R.P[I] = R.Q[I] = FMath::Lerp(R.A, R.B, float(I) / (N - 1)); }
	if (Veins) Veins->SetVisibility(b); Show(0);
}
// ---------------------------------------------------------------- the chains: points that keep their distance (Verlet), a pair of links between every two
void AEmWake::String(const FVector& A, const FVector& B, float Slack) { FRope R; R.A = A; R.B = B; const int32 N = FMath::Max(3, FMath::CeilToInt(float((B - A).Size()) * Slack / 56) + 1); R.Seg = (B - A).Size() * Slack / (N - 1); for (int32 I = 0; I < N; I++) R.P.Add(FMath::Lerp(A, B, double(I) / (N - 1))); R.Q = R.P; Ropes.Add(MoveTemp(R)); }
void AEmWake::Part(FRope& R, float V) { if (!R.bHeart) return; R.bHeart = false; const FVector D = (R.B - R.A).GetSafeNormal(); for (int32 I = 0; I < R.P.Num() * 2 / 3; I++) R.Q[I] = R.P[I] - (D * V + FMath::VRand() * V * .35f) * (1 - 1.5f * I / R.P.Num()) / 60; }
void AEmWake::RopeTick(float Dt)
{
	static float Left = 0; Left = FMath::Min(Left + Dt, .05f); while (Left >= 1 / 60.f) { Left -= 1 / 60.f; for (auto& R : Ropes) { const int32 N = R.P.Num(); for (int32 I = 0; I < N; I++) { const FVector V = (R.P[I] - R.Q[I]) * .988; R.Q[I] = R.P[I]; R.P[I] += V + FVector(0, 0, -980 / 3600.); } const FVector A = R.A + (R.A - (H + FVector(0, 0, MID))).GetSafeNormal() * -Beat * 7; for (int32 K = 0; K < 14; K++) { if (R.bHeart) R.P[0] = A; if (R.bWall) R.P[N - 1] = R.B; for (int32 I = 0; I + 1 < N; I++) { FVector D = R.P[I + 1] - R.P[I]; const double L = D.Size(); if (L < 1) continue; D *= (L - R.Seg) / L * .5; const bool b0 = R.bHeart && I == 0, b1 = R.bWall && I + 2 == N; R.P[I] += D * (b0 ? 0 : b1 ? 2 : 1); R.P[I + 1] -= D * (b1 ? 0 : b0 ? 2 : 1); } } if (!R.bHeart) for (auto& Q : R.P) if (Q.Z < H.Z + 7) { Q.Z = H.Z + 7; } } }
	TArray<FTransform> M; for (auto& R : Ropes) for (int32 I = 0; I + 1 < R.P.Num(); I++) { const FVector D = R.P[I + 1] - R.P[I]; const double L = D.Size(); if (L > 1) M.Add(FTransform(FQuat::FindBetweenNormals(FVector(0, 0, 1), D / L), (R.P[I] + R.P[I + 1]) / 2, FVector(1, 1, L / 56))); } if (Link->GetInstanceCount() != M.Num()) { Link->ClearInstances(); Link->AddInstances(M, false, true); } else Link->BatchUpdateInstancesTransforms(0, M, true, true, true);
}
// ---------------------------------------------------------------- splinters of glass: they fly, strike the stone, ring and stay where they fell
void AEmWake::Shatter(const FVector& At, const FVector& Mid, int32 N, float V, float Hot) { const float Fl = G()->Floor(At + FVector(0, 0, 40)); for (int32 I = 0; I < N && Bits.Num() < (EmSmall() ? 260 : 900); I++) { FBit B; B.P = At + FMath::VRand() * 24; const FVector D = (B.P - Mid).GetSafeNormal(); B.V = (D + FMath::VRand() * .55f + FVector(0, 0, .35f)) * V * Rr(.35f, 1.25f); B.S = FVector(Rr(.14f, .5f), Rr(.12f, .4f), 1) * Rr(.6f, 1.3f); B.S.Z = .5f; B.Q = FQuat(FMath::VRand(), Rr(0, 6)); B.W = FMath::VRand() * Rr(2, 15); B.Fl = Fl; B.Hue = FMath::FRand(); B.Hot = Hot * Rr(.5f, 1.4f); B.K = FMath::RandRange(0, 2); Bits.Add(B); } }
void AEmWake::BitTick(float Dt)
{
	if (!Bits.Num() && !(BitN[0] + BitN[1] + BitN[2])) return; TArray<FTransform> M[3]; TArray<float> D[3]; for (int32 I = Bits.Num() - 1; I >= 0; I--)
	{
		auto& B = Bits[I]; B.Age += Dt; if (B.Age > 46 || B.P.Z < B.Fl - 4000) { Bits.RemoveAtSwap(I); continue; } if (!B.bLie) { B.V.Z -= 980 * Dt; B.V *= FMath::Exp(-.35f * Dt); B.P += B.V * Dt; const float W = B.W.Size(); if (W > .01f) B.Q = FQuat(B.W / W, W * Dt) * B.Q; if (B.P.Z < B.Fl + 1.5f && B.V.Z < 0 && B.P.Z > B.Fl - 60) { B.P.Z = B.Fl + 1.5f; if (B.V.Z < -150) { B.V *= FVector(.55, .55, -Rr(.15f, .38f)); B.W = FMath::VRand() * Rr(3, 18); if (FMath::FRand() < .05f) G()->SoundAt(TEXT("hit_stone"), B.P, .16f, Rr(2.1f, 2.9f)); } else { B.bLie = true; B.Q = FQuat(FVector(0, 0, 1), Rr(0, 6)) * FQuat(FVector(1, 0, 0), Rr(-.12f, .12f)); } } }
		M[B.K].Add(FTransform(B.Q, B.P, B.S * FMath::Clamp((46 - B.Age) * .5f, 0.f, 1.f))); D[B.K].Add(B.Hue); D[B.K].Add(B.Hot * (.10f + FMath::Exp(-B.Age * .8f)));
	}
	for (int32 K = 0; K < 3; K++) { auto* C = Glass[K].Get(); if (BitN[K] != M[K].Num()) { C->ClearInstances(); if (M[K].Num()) C->AddInstances(M[K], false, true); BitN[K] = M[K].Num(); } else if (M[K].Num()) C->BatchUpdateInstancesTransforms(0, M[K], true, true, true); for (int32 I = 0; I < M[K].Num(); I++) { C->SetCustomDataValue(I, 0, D[K][I * 2], false); C->SetCustomDataValue(I, 1, D[K][I * 2 + 1], I + 1 == M[K].Num()); } }
}
// ---------------------------------------------------------------- the bell goes through the floor: a real cloud of dust where the computer can bear it, glass that still lay there, beams out of the vault
void AEmWake::Crash(const FVector& Up)
{
	const int32 Q = EmSmall() ? 0 : FMath::Clamp(G()->Opt.Grp[4], 0, 2); Gas(Up, 3.6f, 144); const FLinearColor Dc(.36f, .30f, .24f, .62f); Snow(Up + FVector(0, 0, 40), 420, Q ? 70 : 30, Dc, 2.6f); G()->Later.Add({ .45f, [this, Up, Dc] { Snow(Up + FVector(0, 0, 60), 330, 24, Dc, 1.3f); } }); G()->Sparks(Up, FVector::UpVector, 90, 2.5f); 
	for (int32 K = 0; K < 10; K++) { const FVector D = EmDir(K * .628f); Shatter(Up + D * Rr(150, 460) + FVector(0, 0, 25), Up - FVector(0, 0, 260), 18, 820, .8f); }
}
void AEmWake::Land(const FVector& At) { auto* W = GetWorld(); Fx(W, FXS[ICE], At + FVector(0, 0, 5), FRotator(90, 0, 0), 1.6f); Snow(At - FVector(0, 0, 30), 190, 12, FLinearColor(.50f, .55f, .62f, .34f), 2.4f); for (int32 K = 0; K < 26; K++) Shatter(At + FVector(Rr(-700, 700), Rr(-600, 600), Rr(300, 1500)), At + FVector(0, 0, 900), 3, 120, 1.1f); }
void AEmWake::Offer(float K)
{
	Given = K; auto* Pl = P(); if (K < 0) { if (Suck) { Suck->Deactivate(); Suck = nullptr; } return; } if (K == 0 && !Suck) { Suck = Fx(GetWorld(), FXS[SUCK], H + FVector(0, 205, CRACK), FRotator(0, 90, 0), .24f); G()->Sound(TEXT("ember_absorb"), nullptr, .6f, .5f); }
}

// ---------------------------------------------------------------- the two sets that stand far away: the eye, and the sea of ice with its beasts
void AEmWake::Stage_()
{
	EyeG = NewObject<USceneComponent>(this); EyeG->SetupAttachment(RootComponent); EyeG->RegisterComponent(); SeaG = NewObject<USceneComponent>(this); SeaG->SetupAttachment(RootComponent); SeaG->RegisterComponent(); TerG = NewObject<USceneComponent>(this); TerG->SetupAttachment(SeaG); TerG->RegisterComponent(); EyeP = O + FVector(-90000, 40000, 16000); EyeG->SetWorldLocation(EyeP); SeaG->SetWorldLocation(O); FRandomStream Rs(23);
	auto* Lid = Put(*Shape(TEXT("lids")), EyeG, EyeP, FRotator::ZeroRotator, FVector(1)); LidMi = Lid->CreateAndSetMaterialInstanceDynamic(0); Lid->SetWorldPositionOffsetDisableDistance(0); Ball = Put(TEXT("/Engine/BasicShapes/Sphere.Sphere"), EyeG, EyeP, FRotator::ZeroRotator, FVector(3.56f)); Ball->SetMaterial(0, Mat(TEXT("M_wake_eye"))); BallMi = Ball->CreateAndSetMaterialInstanceDynamic(0); { auto* Bk = Put(TEXT("/Engine/BasicShapes/Sphere.Sphere"), EyeG, EyeP - FVector(0, 45, 0), FRotator(0, 180, 0), FVector(5.2f, 3.3f, 3.5f)); Bk->SetMaterial(0, Mat(TEXT("M_wake_eye"))); }
	auto Spot = [&](const FVector& W, const FVector& To, float Cd, const FLinearColor& C) { auto* L = NewObject<USpotLightComponent>(this); L->SetupAttachment(EyeG); L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(Cd); L->SetAttenuationRadius(4000); L->SetOuterConeAngle(50); L->SetInnerConeAngle(20); L->SetSourceRadius(60); L->SetLightColor(C); L->RegisterComponent(); L->SetWorldLocationAndRotation(W, (To - W).Rotation()); return L; };
	Key = Spot(EyeP + FVector(-900, 620, 1150), EyeP, 420, FLinearColor(.66f, .80f, 1)); Rim = Spot(EyeP + FVector(1150, 420, -250), EyeP + FVector(0, 100, 0), 90, FLinearColor(1, .62f, .36f)); Glow = NewObject<UPointLightComponent>(this); Glow->SetupAttachment(EyeG); Glow->SetIntensityUnits(ELightUnits::Candelas); Glow->SetIntensity(0); Glow->SetLightColor(FLinearColor(1, .38f, .08f)); Glow->SetAttenuationRadius(900); Glow->SetSpecularScale(0); Glow->SetSourceRadius(40); Glow->SetCastShadows(false); Glow->RegisterComponent(); Glow->SetWorldLocation(EyeP + FVector(0, 330, 0));
	auto* Sk = Put(TEXT("/Engine/BasicShapes/Sphere.Sphere"), SeaG, O, FRotator::ZeroRotator, FVector(24000), false); Sk->SetMaterial(0, Mat(TEXT("M_wake_sky"))); SkyMi = Sk->CreateAndSetMaterialInstanceDynamic(0); SkyMi->SetVectorParameterValue(TEXT("S"), FLinearColor(SUN)); auto* Sea = Put(TEXT("/Engine/BasicShapes/Plane.Plane"), SeaG, O, FRotator::ZeroRotator, FVector(24000, 24000, 1), false); Sea->SetMaterial(0, Mat(TEXT("M_wake_sea"))); SeaMi = Sea->CreateAndSetMaterialInstanceDynamic(0); SeaMi->SetVectorParameterValue(TEXT("O"), FLinearColor(O)); for (auto* C : { Sk, Sea }) { C->SetVisibleInRayTracing(false); C->bAffectDistanceFieldLighting = false; C->bAffectDynamicIndirectLighting = false; C->MarkRenderStateDirty(); }
	Sun = NewObject<UDirectionalLightComponent>(this); Sun->SetupAttachment(SeaG); Sun->SetCastShadows(true); Sun->SetDynamicShadowDistanceMovableLight(60000); Sun->LightSourceAngle = 1.6f; Sun->SetAtmosphereSunLight(false); Sun->SetIntensity(0); Sun->SetLightColor(FLinearColor(1, .70f, .44f)); Sun->bEnableLightShaftBloom = true; Sun->BloomScale = .22f; Sun->BloomThreshold = .6f; Sun->BloomTint = FColor(255, 196, 130); Sun->SetVisibility(false); Sun->RegisterComponent(); Sun->SetWorldRotation((-SUN).Rotation());
	Beasts = Heap(*Shape(TEXT("beast")), 4); Beasts->SetWorldPositionOffsetDisableDistance(0); { FBeast B; B.P = O; B.bMain = true; B.Up = 1; Herd.Add(B); }
	for (const FVector4& Q : { FVector4(8.5, 5200, 95, 24), FVector4(-15, 7800, -70, 23), FVector4(24, 9400, 120, 25), FVector4(-29, 11500, 60, 22), FVector4(2.5, 13500, -100, 26), FVector4(38, 15500, -50, 24), FVector4(-9, 17500, 100, 27), FVector4(16, 20500, 75, 24), FVector4(-41, 17000, 110, 25), FVector4(-21, 24500, -95, 28), FVector4(31, 26500, 100, 26), FVector4(7, 29500, 80, 28), FVector4(-34, 32000, -80, 28), FVector4(-3.5, 36000, 105, 30), FVector4(44, 33000, 70, 28) }) { FBeast B; const float A = FMath::DegreesToRadians(Q.X); B.P = O + FVector(FMath::Cos(A), FMath::Sin(A), 0) * Q.Y * 21; B.Yaw = Q.Z; B.S = Q.W; B.At = 1.4f + Herd.Num() * .42f; B.Ph = Rs.FRand(); Herd.Add(B); }
	// the tower on which he stands, its battlements, snow on them
	Ter = O + FVector(2.35 * 2200, 0, 8.25 * 2200); TerG->SetWorldLocation(Ter); auto* Wall = Mat(TEXT("M_walk_wall")); auto* Pave = Mat(TEXT("M_walk_floor")); auto* Tw = Put(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"), TerG, Ter - FVector(0, 0, 2000), FRotator::ZeroRotator, FVector(9.6, 9.6, 39.98)); Tw->SetMaterial(0, Wall); auto* Fl = Put(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"), TerG, Ter - FVector(0, 0, 20), FRotator::ZeroRotator, FVector(10.2, 10.2, .4)); Fl->SetMaterial(0, Pave); Fl->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics); Fl->SetCollisionResponseToAllChannels(ECR_Block);
	for (int32 K = 0; K < 20; K++) { const float A = K * PI / 10; const FVector D(FMath::Cos(A), FMath::Sin(A), 0); const FRotator R(0, FMath::RadiansToDegrees(A) + Rs.FRandRange(-2, 2), 0); auto* B = Put(TEXT("/Engine/BasicShapes/Cube.Cube"), TerG, Ter + D * 478 + FVector(0, 0, 32), R, FVector(.5, 1.56, .68)); B->SetMaterial(0, Wall); if (K % 2 == 0) { auto* M = Put(TEXT("/Engine/BasicShapes/Cube.Cube"), TerG, Ter + D * 478 + FVector(0, 0, 92 + Rs.FRandRange(-9, 4)), R, FVector(.52, 1.05, .62)); M->SetMaterial(0, Wall); } }
	// the ice over every beast but his own: twenty plates that fit together, splinters on the nearer ones; real bodies, with the back, the head and the legs that lift them, and the sheet around that holds
	Pools = Heap(*Shape(TEXT("hole")), 0, false); auto* Slip = NewObject<UPhysicalMaterial>(this); Slip->Friction = .12f; Slip->StaticFriction = .16f; Slip->Restitution = .06f; Slip->Density = .9f;
	auto Solid = [&](UPrimitiveComponent* C, ECollisionChannel Ch) { C->SetCollisionObjectType(Ch); C->SetCollisionResponseToAllChannels(ECR_Ignore); C->SetCollisionResponseToChannel(ECC_PhysicsBody, ECR_Block); if (Ch == ECC_PhysicsBody) C->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Block); C->SetPhysMaterialOverride(Slip); C->SetCanEverAffectNavigation(false); };
	for (int32 N = 0; N < Herd.Num(); N++)
	{
		auto& B = Herd[N]; B.P0 = B.P; Pools->AddInstance(FTransform(FRotator(0, B.Yaw, 0), B.P - FVector(0, 0, 9000), FVector(B.S)), true); if (B.bMain) continue; const FRotator Yw(0, B.Yaw, 0); const float S = B.S; const int32 More = EmSmall() ? 0 : N < 7 ? 14 : 0;
		for (int32 K = 0; K < 20 + More; K++)
		{
			auto* C = Put(*Shape(*FString::Printf(TEXT("floe%d_%d"), N % 2, K < 20 ? K : Rs.RandRange(0, 19))), SeaG, B.P, Yw, FVector(S)); const FBox Bx = C->GetStaticMesh()->GetBoundingBox(); FFloe Fe; Fe.B = N; Fe.M = Bx.GetCenter(); Fe.E = Bx.GetExtent(); Fe.At = FTransform(Yw, B.P - FVector(0, 0, 5.7 * S), FVector(S));
			if (K >= 20) { const float Q = S * Rs.FRandRange(.14f, .36f), A = Rs.FRandRange(0, 6.28f), D = FMath::Sqrt(Rs.FRand()); const FRotator Rt(Rs.FRandRange(-8, 8), Rs.FRandRange(0, 360), 0); Fe.At = FTransform(Rt, B.P + Yw.RotateVector(FVector(110 + 560 * D * FMath::Cos(A), 330 * D * FMath::Sin(A), 24) * S) - Rt.RotateVector(Fe.M * Q), FVector(Q)); C->SetWorldTransform(Fe.At); }
			C->SetGenerateOverlapEvents(false); C->bReceivesDecals = false; C->SetVisibleInRayTracing(false); C->bAffectDistanceFieldLighting = false; C->bAffectDynamicIndirectLighting = false; Solid(C, ECC_PhysicsBody); C->BodyInstance.SetMaxDepenetrationVelocity(260); C->SetLinearDamping(.02f); C->SetAngularDamping(.06f); Floes.Add(C); Plate.Add(Fe);
		}
		auto Limb = [&](UShapeComponent* C, TArray<TObjectPtr<UShapeComponent>>& To) { C->SetupAttachment(SeaG); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetGenerateOverlapEvents(false); Solid(C, ECC_WorldDynamic); C->RegisterComponent(); To.Add(C); };
		for (int32 K = 0; K < 7; K++) { auto* C = NewObject<UCapsuleComponent>(this); static const float RH[][2] = { { 265, 470 }, { 165, 300 }, { 85, 190 }, { 78, 230 }, { 78, 230 }, { 78, 230 }, { 78, 230 } }; C->InitCapsuleSize(RH[K][0] * S, RH[K][1] * S); Limb(C, Limbs); }
		for (int32 K = 0; K < 12; K++) { auto* C = NewObject<UBoxComponent>(this); const float A = (K + .5f) * PI / 6; const FVector P1(110 + 760 * FMath::Cos(A - PI / 12), 480 * FMath::Sin(A - PI / 12), 0), P2(110 + 760 * FMath::Cos(A + PI / 12), 480 * FMath::Sin(A + PI / 12), 0), Al = P2 - P1, Ot = FVector(Al.Y, -Al.X, 0).GetSafeNormal(); C->InitBoxExtent(FVector(Al.Size() * .5 + 60, 280, 60) * S); Limb(C, Rims); C->SetWorldLocationAndRotation(B.P + Yw.RotateVector((P1 + P2) * .5 + Ot * 280 - FVector(0, 0, 60)) * S, FRotator(0, B.Yaw + Al.Rotation().Yaw, 0)); }
	}
}
void AEmWake::Show(int32 S)
{
	Set_ = S; EyeG->SetVisibility(S == 1, true); SeaG->SetVisibility(S > 0, true); Sun->SetVisibility(S == 2); Beasts->SetVisibility(S == 2); Pools->SetVisibility(S == 2); for (int32 N = 1; N < Herd.Num(); N++) Thaw(N, false); if (S == 2) for (auto& Q : Floes) Q->SetVisibility(true); // (drawn once while all is dark)
	 TerG->SetVisibility(S == 2, true); if (S != 1) { Key->SetVisibility(false); Rim->SetVisibility(false); Glow->SetVisibility(false); }
}
// the ice over one beast comes loose, or lies whole and unseen again
void AEmWake::Thaw(int32 B, bool b)
{
	const ECollisionEnabled::Type On_ = b ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision; for (int32 K = 0; K < 7; K++) { auto* C = Limbs[(B - 1) * 7 + K].Get(); C->SetWorldLocation(Herd[B].P0 - FVector(0, 0, 60000)); C->SetCollisionEnabled(On_); } for (int32 K = 0; K < 12; K++) Rims[(B - 1) * 12 + K]->SetCollisionEnabled(On_);
	Pools->UpdateInstanceTransform(B, FTransform(FRotator(0, Herd[B].Yaw, 0), Herd[B].P0 + FVector(0, 0, b ? 45 : -9000), FVector(Herd[B].S)), true, true, true);
	for (int32 I = 0; I < Plate.Num(); I++) if (Plate[I].B == B) { auto* C = Floes[I].Get(); if (!b) { C->SetSimulatePhysics(false); C->AttachToComponent(SeaG, FAttachmentTransformRules::KeepWorldTransform); } C->SetWorldTransform(Plate[I].At, false, nullptr, ETeleportType::ResetPhysics); C->SetCollisionEnabled(On_); C->SetVisibility(b); if (b) { C->SetSimulatePhysics(true); C->WakeRigidBody(); } Plate[I].Wet = 0; }
}
// what lies in the water is carried by it at its four corners, and held back; the rest is the engine's: weight, the back that throws it up, the edge it breaks its fall on
void AEmWake::FloeTick(float Dt)
{
	static constexpr float HEAVY = 2.2f; /* plates as wide as a church fall for seconds on end and seem to float: they weigh this much more, and none flies off faster than 34 m/s */ const float Tm = GetWorld()->GetTimeSeconds(); for (int32 I = 0; I < Plate.Num(); I++)
	{
		auto& Fe = Plate[I]; auto* C = Floes[I].Get(); if (!C->IsSimulatingPhysics()) continue; const FTransform Q = C->GetComponentTransform(); const float S = Q.GetScale3D().X, Hh = Fe.E.Z * S; const double Sea = Herd[Fe.B].P0.Z; const FVector Mid = Q.TransformPosition(Fe.M); FVector V0 = C->GetPhysicsLinearVelocity(); const float Ms = C->GetMass() * .25f; float In = 0; if (V0.Z > 3400 || V0.SizeSquared2D() > FMath::Square(2600.)) { const FVector2D Vh = FVector2D(V0).GetClampedToMaxSize(2600); V0 = FVector(Vh.X, Vh.Y, FMath::Min(V0.Z, 3400.)); C->SetPhysicsLinearVelocity(V0); }
		if (C->RigidBodyIsAwake()) C->AddForce(FVector(0, 0, -980 * (HEAVY - 1)), NAME_None, true); if (const FVector Lc = FRotator(0, Herd[Fe.B].Yaw, 0).UnrotateVector(Mid - Herd[Fe.B].P) / Herd[Fe.B].S; Lc.Z > 380 && FMath::Abs(Lc.X) < 620 && FMath::Abs(Lc.Y) < 300) C->AddForce(FRotator(0, Herd[Fe.B].Yaw, 0).RotateVector(FVector(0, Lc.Y < 0 ? -1100 : 1100, 0)), NAME_None, true);
		if (Mid.Z > Sea + Fe.E.Size() * S) { Fe.Wet = FMath::Max(0.f, Fe.Wet - Dt); continue; }
		for (int32 K = 0; K < 4; K++) { const FVector W = Q.TransformPosition(Fe.M + FVector(Fe.E.X * (K & 1 ? .6 : -.6), Fe.E.Y * (K & 2 ? .6 : -.6), 0)); const float D = FMath::Clamp((Sea - W.Z + Hh) / (2 * Hh), 0., 1.); if (D <= 0) continue; In += D * .25f; const FVector V = C->GetPhysicsLinearVelocityAtPoint(W); C->AddForceAtLocation(Ms * D * (FVector(0, 0, 980 * HEAVY * 1.45 + 170 * FMath::Sin(Tm * .9f + I * 1.7f + K)) - V * FVector(.8, .8, 2.4)), W); }
		if (In > .1f && Fe.Wet <= 0 && V0.Z < -700) Snow(Mid, FMath::Min(Fe.E.X, Fe.E.Y) * S * 1.1f, 5, FLinearColor(.5f, .56f, .62f), 1.6f); Fe.Wet = In > 0 ? 1.2f : FMath::Max(0.f, Fe.Wet - Dt);
	}
}
void AEmWake::HerdTick(float Dt)
{
	TArray<FTransform> M; TArray<float> D; int32 N = 0; for (auto& B : Herd)
	{
		const float S = Roll_ - (CUT5 - 2.6f) - B.At; if (!B.bMain) { B.Up = S01(S / 6.5f); B.Head = S01((S - 3.2f) / 3) * .42f; B.Walk = Span(S, 6.2f, 9); if (S > .15f && !B.bBurst) { B.bBurst = true; Thaw(N, true); if (B.At < 2.3f && &B - Herd.GetData() < 3) Gas(B.P, 70, 112); Snow(B.P, B.S * 300, 24); if (B.At < 4) G()->Sound(TEXT("stone_crumble"), nullptr, .5f, .4f); } } else { B.Walk = Span(Roll_, CUT5 + 1, CUT5 + 4) * .8f; B.Head = Span(Roll_, CUT5 + 1, CUT5 + 5) * .30f; }
		if (!B.bMain && S > 0 && S < 6 && FMath::FRand() < Dt * 9) Snow(B.P, B.S * 300, 1); B.Ph += Dt * .17f * B.Walk; const FVector Fw = FRotator(0, B.Yaw, 0).Vector(); if (!B.bMain) B.P += Fw * B.Walk * 620 * Dt; /* and shakes the ice off his back */ const double Dn = ((1 - B.Up) * -8.6 - (B.bMain ? 0 : 1.15) * B.Up) * B.S * 100; /* he stands in the water to his shins */ M.Add(FTransform(FRotator((1 - B.Up) * -7 * (B.bMain ? 0 : 1), B.Yaw, (1 - B.Up) * 5 + (B.bMain ? 0 : 5.5f * FMath::Sin((S - 2.9f) * 4.4f) * Span(S, 2.9f, 3.6f) * (1 - Span(S, 5.4f, 7)))), B.P + FVector(0, 0, Dn), FVector(B.S))); D.Append({ B.bMain ? 1.f : .25f + .75f * B.Up, B.Ph, B.Head, B.Walk });
		if (B.bBurst) { const FTransform Tr = FTransform(M.Last().GetRotation(), M.Last().GetLocation()); static const FVector AT[] = { { 10, 0, 415 }, { -50, 0, 740 }, { 560, 0, 400 }, { -360, 165, 215 }, { -360, -165, 215 }, { 280, 165, 215 }, { 280, -165, 215 } }; for (int32 K = 0; K < 7; K++) Limbs[(N - 1) * 7 + K]->SetWorldLocationAndRotation(Tr.TransformPosition(AT[K] * B.S), K < 3 ? Tr.GetRotation() * FQuat(FRotator(90, 0, 0)) : Tr.GetRotation()); }
		N++;
	}
	if (Beasts->GetInstanceCount() != M.Num()) { Beasts->ClearInstances(); Beasts->AddInstances(M, false, true); } else Beasts->BatchUpdateInstancesTransforms(0, M, true, false, true); for (int32 I = 0; I < M.Num(); I++) for (int32 K = 0; K < 4; K++) Beasts->SetCustomDataValue(I, K, D[I * 4 + K], I + 1 == M.Num() && K == 3); FloeTick(Dt);
}
// the air over the ice: grey, then the low sun in it. K < 0: as it was
void AEmWake::Air(float K)
{
	UExponentialHeightFogComponent* Fg = nullptr; USkyLightComponent* Sl = nullptr; for (TObjectIterator<UExponentialHeightFogComponent> It; It; ++It) if (It->GetWorld() == GetWorld() && It->IsRegistered()) Fg = *It; for (TObjectIterator<USkyLightComponent> It; It; ++It) if (It->GetWorld() == GetWorld() && It->IsRegistered()) Sl = *It; if (!Fg || !Sl) return;
	if (!Old.b) { if (K < 0) return; Old = { Fg->FogDensity, Fg->FogHeightFalloff, Sl->Intensity, Fg->FogInscatteringLuminance, Fg->DirectionalInscatteringLuminance, Sl->GetLightColor(), true }; } if (K < 0) { Fg->SetFogDensity(Old.Den); Fg->SetFogHeightFalloff(Old.Fall); Sl->SetIntensity(Old.Sky); Fg->SetFogInscatteringColor(Old.Ins); Fg->SetDirectionalInscatteringColor(Old.Dir); Sl->SetLightColor(Old.SkyC); Old.b = false; return; }
	Fg->SetFogDensity(.0016f); Fg->SetFogHeightFalloff(.045f); Fg->SetFogInscatteringColor(FMath::Lerp(FLinearColor(.085f, .102f, .125f), FLinearColor(.120f, .104f, .100f), K)); Fg->SetDirectionalInscatteringExponent(7); Fg->SetDirectionalInscatteringStartDistance(6000); Fg->SetDirectionalInscatteringColor(FLinearColor(.16f, .085f, .035f) * K); Sl->SetIntensity(FMath::Lerp(2.6f, 3.4f, K)); Sl->SetLightColor(FMath::Lerp(FLinearColor(.62f, .78f, 1), FLinearColor(.86f, .78f, .80f), K));
}

// ---------------------------------------------------------------- the film
// the pictures of every set are in memory, sharp, before the film cuts to it
void AEmWake::Near_(float Sec) { TArray<UMeshComponent*> L; GetComponents(L); for (auto* C : L) C->PrestreamTextures(Sec, true); }
void AEmWake::Film(TFunction<void()> End)
{
	auto* Gm = G(); auto* Pl = P(); End_ = MoveTemp(End); Home = H + FVector(0, 245, 0); HomeYaw = PI; Did.Reset(); Roll_ = 0; Was = 0; Ign = Open = 0; Seed = 1; Front = Vein = 0; for (auto& B : Herd) { B.Up = B.bMain; B.Head = B.Walk = 0; B.bBurst = false; B.P = B.P0; } Pl->Lock = nullptr; Pl->Place(Home, HomeYaw); Pl->Set(EEm::Interact); Pl->Play("kneel", 0, 1, 1.4f); Near_(50); Offer(-1); for (auto* M : { Pl->MeshR.Get(), Pl->MeshL.Get() }) if (M) M->SetVisibility(false, true);
	FEmFilm Fm; Fm.Dur = ENDS; Fm.bHard = true; Fm.From = CUT4 + .8f; Fm.Per = 6.6f; Fm.L = { TEXT("등불은 비었고, 밖이 밝아 온다."), TEXT("얼음 아래 잠들었던 것들이 하나씩 일어선다."), TEXT("걷는 수도원") }; Fm.Up = [this](float Tm, FVector& C, FVector& L, float& V) { Shot(Tm, C, L, V); };
	Fm.End = [this] { Roll_ = -1; bFar = false; Air(-1); Reset(true); auto* Q = P(); Q->GetCharacterMovement()->SetMovementMode(MOVE_Walking); Q->Place(Home + FVector(0, 120, 0), HomeYaw); Q->ToFree(); Q->CamYaw = 0; for (auto* M : { Q->MeshR.Get(), Q->MeshL.Get() }) if (M) M->SetVisibility(true, true); G()->Fade = 1; if (End_) { auto E = MoveTemp(End_); End_ = nullptr; E(); } }; Gm->Roll(MoveTemp(Fm)); if (From > 0) Gm->Film.T = From; UE_LOG(LogTemp, Display, TEXT("EMBER wake: the film begins"));
}
void AEmWake::Shot(float Tm, FVector& C, FVector& L, float& V)
{
	if (Tm < DRY) Tm = Tm < DRY / 2 ? CUT3 + .1f : CUT5 + 5; // the picture is still black: behind it the far sets are drawn once, so that stone, scales and light are there when the film cuts to them
	const FVector Cr = H + FVector(0, 175, CRACK); const float Sh = FMath::Sin(Tm * .9f) * 2, Sv = FMath::Sin(Tm * .7f + 1) * 2; const FVector Hand(Sh, Sv, Sh * .5f);
	if (Tm < CUT1) { const float K = S01(Tm / CUT1); C = Cr + FMath::Lerp(FVector(400, 330, -105), FVector(315, 285, -92), K) + Hand; L = Cr + FVector(-20, 40, -62); V = 38; }
	else if (Tm < CUT2) { const float K = S01((Tm - CUT1) / (CUT2 - CUT1)); C = H + FMath::Lerp(FVector(330, 1010, 128), FVector(215, 850, 172), K) + Hand; L = H + FVector(FMath::Lerp(40.f, 12.f, K), 0, FMath::Lerp(300.f, 335.f, K)); V = 43; }
	else if (Tm < CUT3) { const float U = (Tm - CUT2) / (CUT3 - CUT2), K = U * U * .55f + U * .45f; C = H + FMath::Lerp(FVector(-60, 820, 430), FVector(40, 3650, 860), K) + Hand; L = H + FVector(0, 0, FMath::Lerp(420.f, 560.f, K)); V = FMath::Lerp(50.f, 58.f, K); }
	else if (Tm < CUT4) { const float K = S01((Tm - CUT3) / (CUT4 - CUT3)); C = EyeP + FMath::Lerp(FVector(70, 1040, -10), FVector(25, 800, -4), K) + Hand * .6f; L = EyeP + FVector(0, 190, FMath::Lerp(18.f, -6.f, K)); V = 38; }
	else if (Tm < CUT5) { const float K = S01((Tm - CUT4) / (CUT5 - CUT4)); const FVector B = TerG->GetComponentLocation(); C = B + FMath::Lerp(FVector(-225, -96, 168), FVector(-330, -150, 212), K) + Hand * .7f; L = B + FMath::Lerp(FVector(900, 90, 250), FVector(1100, 110, 330), K); V = 40; }
	else { const float U = FMath::Clamp((Tm - CUT5) / (ENDS - CUT5 - .5f), 0.f, 1.f), K = FMath::Pow(S01(U), 2.1f), K1 = S01(U * 2); const FVector B = TerG->GetComponentLocation(); C = B + FMath::Lerp(FMath::Lerp(FVector(-330, -150, 212), FVector(1500, -7000, 2200), K1), FVector(-54000, -45000, -3000), K) + FVector(0, 0, 5200 * FMath::Sin(K * PI)) + Hand; /* out to the side first, then back: past the towers, never through them */ const FVector D = FMath::Lerp((FVector(1100, 110, 330) - FVector(-330, -150, 212)).GetSafeNormal(), FMath::Lerp(FVector(1, .11, -.045), FVector(1, .53, -.018), K).GetSafeNormal(), K1); L = C + D * 1000; V = FMath::Lerp(40.f, 46.f, K1); }
	if (bCut) { bCut = false; if (auto* Pc = GetWorld()->GetFirstPlayerController()) if (Pc->PlayerCameraManager) Pc->PlayerCameraManager->SetGameCameraCutThisFrame(); }
}
void AEmWake::Tick(float Dt)
{
	Super::Tick(Dt); auto* Gm = G(); auto* Pl = P(); if (!Pl || H.IsZero()) return; T += Dt; if (Early < 1) Early_(Dt); const FVector Cam = Roll_ >= 0 ? H : Pl->CamPos; const bool bNear = FMath::Abs(Cam.X - H.X) < 2200 && Cam.Z < H.Z + 2600 && Cam.Z > H.Z - 900; if (bNear != bHall) { bHall = bNear; for (auto& L : Cold) L->SetVisibility(bNear); for (auto* C : TArray<USceneComponent*>{ Heart, Link, Core, Frost }) C->SetVisibility(bNear); for (auto& S : Small) S->SetVisibility(bNear); for (auto& I : Ice) I->SetVisibility(bNear); Veins->SetVisibility(bNear && Vein > 0); } BitTick(Dt); if (bNear != (WarmT >= 0)) { WarmT = bNear ? 0 : -1; if (bNear) Near_(40); } if (bNear && WarmT < 4) { WarmT += Dt; if (auto* Pc = GetWorld()->GetFirstPlayerController()) if (Pc->PlayerCameraManager) Warm->SetWorldLocation(Pc->PlayerCameraManager->GetCameraLocation()); Warm->SetVisibility(WarmT < 4); } else if (Warm->IsVisible()) Warm->SetVisibility(false); if (!bNear) return;
	Beat = FMath::Max(0.f, Beat - Dt * (Beat > .6f ? 3.4f : 1.15f)); if (Roll_ >= 0) { Was = Roll_; Roll_ = Gm->Film.T; if (Gm->Scr != EScr::Film) Roll_ = Was + Dt; } const float R = Roll_; if (bWoken && R < 0 && (Next -= Dt) < 0) { Next = 2.6f; Pulse(.75f); if (FVector::Dist(Pl->GetActorLocation(), H) < 1800) Gm->Sound(TEXT("wake_beat"), nullptr, .22f, .9f); }
	if (R >= 0)
	{
		for (const float Ct : { CUT1, CUT2, CUT3, CUT4, CUT5 }) if (Was < Ct && R >= Ct && Ct != CUT5) bCut = true; const int32 S = R < DRY ? (R < DRY / 2 ? 1 : 2) : R < CUT3 ? 0 : R < CUT4 ? 1 : 2; if (S != Set_) { Show(S); bCut = true; if (!S) Air(-1); } for (const float Q : { 1.35f, 2.75f }) if (Once(int32(Q * 100), Q)) { Pulse(1.15f); Gm->Sound(TEXT("wake_beat"), nullptr, 1.1f); Pl->ShakeCam(.35f); }
		for (int32 K = 0; K < 12; K++) if (Once(1000 + K, 4.3f + K * .86f) && R < CUT3) { Pulse(1); Gm->Sound(TEXT("boss_step"), nullptr, .35f, .42f); Pl->ShakeCam(.22f); } Front = FMath::Max(Front, 1.15f * FMath::Pow(FMath::Clamp((R - 3.3f) / 4.6f, 0.f, 1.f), 1.35f)); Vein = R > 6.6f ? 2.5f + 58 * FMath::Pow(FMath::Clamp((R - 6.6f) / 8.2f, 0.f, 1.f), 1.7f) : 0; if (Vein > 0 && !Veins->IsVisible()) Veins->SetVisibility(true); Seed = R < CUT1 ? .55f + .45f * Beat : FMath::Max(0.f, Seed - Dt * .5f);
		if (Once(8, 5.6f)) Pl->Play("rise", .4f, .7f); if (Once(1, 3.4f)) Gm->Sound(TEXT("wake_fire"), nullptr, 1); for (int32 K = 0; K < Ropes.Num(); K++) if (Ropes[K].P.Num() > 9 && Ropes[K].A.Z > H.Z + 40 && Once(2000 + K, 7.7f + (K * 7 % Ropes.Num()) * .17f)) { Part(Ropes[K], 620); const FVector A = Ropes[K].A; Fx(GetWorld(), FXS[SPARK], A, (Ropes[K].B - A).Rotation(), .8f); Gm->Sparks(A, Ropes[K].B - A, 26, 1.5f); Gm->SoundAt(TEXT("anvil"), A, .55f, Rr(.5f, .8f)); Pl->ShakeCam(.3f); }
		if (Once(3, 7.1f)) { Gas(H + FVector(-40, 60, 20), 3, 112, true); for (int32 K = 0; K < 8; K++) Gm->Embers(H + FVector(Rr(-260, 260), Rr(0, 240), Rr(40, 400)), 12, 1.2f, 2.5f); } if (R > CUT2 && R < CUT3) for (int32 K = 0; K < 2; K++) { const FVector Q = H + FVector(Rr(-950, 950), Rr(300, 3600), Rr(900, 1400)); if (FMath::FRand() < Dt * 24) Gm->Dust(Q, 2, .7f); if (FMath::FRand() < Dt * 60) Gm->Embers(Q - FVector(0, 0, Rr(0, 800)), 3, 1.2f, 1.4f); }
		if (R > CUT4 - .25f && !bFar) { bFar = true; Pl->Place(Ter + FVector(40, 0, 0), PI / 2); Pl->ToFree(); Pl->GetCharacterMovement()->DisableMovement(); Gm->Sound(TEXT("wake_score"), nullptr, .85f); } // while only the eye is seen: no smear in the first picture of the next shot
		if (S == 1) { if (Once(4, CUT3)) { Key->SetVisibility(true); Rim->SetVisibility(true); Glow->SetVisibility(true); } const float E = R - CUT3; Open = Span(E, 1.15f, 1.5f) * .10f + Span(E, 1.9f, 3.0f) * .90f - .30f * FMath::Exp(-FMath::Square((E - 4.35f) / .11f)); BallMi->SetScalarParameterValue(TEXT("Pin"), Span(E, 2.3f, 3.5f)); BallMi->SetScalarParameterValue(TEXT("Glow"), .7f + 1.0f * Span(E, 1.9f, 3.1f)); LidMi->SetScalarParameterValue(TEXT("Open"), Open); LidMi->SetScalarParameterValue(TEXT("Glow"), 1.1f); Glow->SetIntensity(2.2f * Open); Ball->SetWorldRotation(FRotator(0, FMath::Lerp(-15.f, 3.f, Span(E, 3.1f, 3.5f)) + FMath::Sin(E * 5.1f) * .25f, FMath::Lerp(-7.f, 1.f, Span(E, 3.1f, 3.5f))));
			if (Once(5, CUT3 + 1.1f)) { Gm->Sound(TEXT("wake_call"), nullptr, 1.1f); Gm->Sound(TEXT("stone_crumble"), nullptr, .7f, .6f); Pl->ShakeCam(.4f); } if (E > 1.1f && E < 4.2f) for (int32 K = 0; K < 3; K++) if (FMath::FRand() < Dt * 55) { AEmFx::FBit B; B.P = EyeP + FVector(Rr(-300, 300), 250, Rr(60, 210)); B.V = FVector(Rr(-20, 20), Rr(20, 90), Rr(-60, 10)); B.Life = 2.4f; B.Size = Rr(1.5f, 4.5f); B.Grav = 300; B.C = FLinearColor(.6f, .68f, .8f); B.Len = .3f; Gm->Fx->Add(1, B); } Air(0); }
		if (S == 2)
		{
			Ign = FMath::Pow(FMath::Clamp((R - CUT4 - 1.7f) / 4.2f, 0.f, 1.f), 1.4f); if (Once(6, CUT4 + 1.8f)) { Gm->Sound(TEXT("fireball_hit"), nullptr, .5f, .45f); Pl->ShakeCam(.25f); } if (Once(7, CUT5 + 2)) Gm->Sound(TEXT("wake_answer"), nullptr, 1); SkyMi->SetScalarParameterValue(TEXT("Ign"), Ign); Sun->SetIntensity(.25f + 5.5f * Ign); HerdTick(Dt); Air(Ign);
			const auto& B = Herd[0]; TerG->SetWorldLocation(Ter + FVector(0, 0, B.Walk * 7 * FMath::Sin(B.Ph * 12.566f) * B.S + 0) + FVector(0, B.Walk * 9 * FMath::Sin(B.Ph * 6.2832f) * B.S, 0)); if (bFar) Pl->SetActorLocation(TerG->GetComponentLocation() + FVector(40, 0, Pl->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 3), false, nullptr, ETeleportType::TeleportPhysics);
			for (int32 K = 0; K < 3; K++) if (bFar && R < CUT5 + 4 && FMath::FRand() < Dt * 70) { AEmFx::FBit Q; Q.P = Pl->CamPos + FVector(Rr(260, 1900), Rr(-700, 500), Rr(-250, 420)); Q.V = FVector(Rr(-40, 20), Rr(150, 320), Rr(-70, -20)); Q.Life = 3; Q.Size = Rr(.6f, 1.5f); Q.C = FMath::Lerp(FLinearColor(.34f, .40f, .48f), FLinearColor(1.1f, .66f, .35f), Ign); Q.Len = .3f; Gm->Fx->Add(0, Q); }
		}
		float Fd = FMath::Clamp(1 - (R - DRY) / .5f, 0.f, 1.f); for (const float Ct : { CUT3, CUT4 }) Fd = FMath::Max(Fd, 1 - FMath::Abs(R - Ct) / (R > Ct ? .55f : .28f)); Fd = FMath::Max(Fd, 1 - (ENDS - R) / (Gm->Film.T > ENDS - .6f ? .6f : 2.2f)); Gm->Fade = FMath::Clamp(Fd, 0.f, 1.f);
	}
	else if (Given >= 0) { Seed = FMath::Min(1.f, Given * 1.1f); const FVector A = Pl->GetMesh()->GetSocketLocation(TEXT("pelvis")) + FVector(0, 0, 10), B = H + FVector(0, 178, CRACK); const float K = S01(Given * 1.15f); Coal->SetVisibility(Given > .03f && Given < .93f); Coal->SetWorldLocation(FMath::Lerp(A, B, K) + FVector(0, 0, FMath::Sin(K * PI) * 36)); if (FMath::FRand() < Dt * 30) Gm->Embers(Coal->GetComponentLocation(), 2, .05f, .5f); } else { Seed = FMath::Max(0.f, Seed - Dt); Coal->SetVisibility(false); }
	if (R >= 0 && Coal->IsVisible()) Coal->SetVisibility(false); Light_(Dt); if (Set_ < 2) RopeTick(Dt);
	if (R < CUT3 && (SnowT -= Dt) < 0 && !EmSmall()) { SnowT = .05f; AEmFx::FBit B; B.P = (R >= 0 ? H + FVector(0, 900, 300) : Pl->CamPos) + FVector(Rr(-900, 900), Rr(-900, 900), Rr(-100, 600)); B.V = FVector(Rr(-9, 9), Rr(-9, 9), Rr(-32, -14)); B.Life = 7; B.Size = Rr(.5f, 1.1f); B.C = FMath::Lerp(FLinearColor(.24f, .30f, .38f), FLinearColor(.9f, .42f, .14f), FMath::Min(1.f, Front)); B.Len = .3f; Gm->Fx->Add(0, B); }
}
void AEmWake::Light_(float Dt)
{
	const float K = FMath::Clamp(Front / 1.1f, 0.f, 1.f), Dk = Roll_ >= 0 && Roll_ < CUT1 ? .10f : Given > 0 ? 1 - .62f * Given : 1; HeartMi->SetScalarParameterValue(TEXT("Front"), Front); HeartMi->SetScalarParameterValue(TEXT("Beat"), Beat); HeartMi->SetScalarParameterValue(TEXT("Seed"), Seed); HeartMi->SetScalarParameterValue(TEXT("Heat"), .24f + .16f * FMath::Exp(-FMath::Square((Front - .6f) / .4f))); ColdMi->SetScalarParameterValue(TEXT("Front"), FMath::Clamp((Vein - 6) / 14, 0.f, 1.15f)); ColdMi->SetScalarParameterValue(TEXT("Beat"), Beat * .7f); ColdMi->SetScalarParameterValue(TEXT("Heat"), .24f);
	VeinMi->SetScalarParameterValue(TEXT("R"), Vein); VeinMi->SetScalarParameterValue(TEXT("Beat"), Beat); VeinMi->SetScalarParameterValue(TEXT("Heat"), Roll_ >= 0 ? .34f : .13f); FrostMi->SetScalarParameterValue(TEXT("Melt"), FMath::Clamp((Vein - 8) / 70, 0.f, .75f)); Core->SetIntensity(K * K * (70 + 75 * Beat)); Core->SetVisibility(K > .01f && Set_ == 0); Ember->SetIntensity(Seed * (.22f + .5f * Beat)); Ember->SetVisibility(Seed > .01f && Set_ == 0); const float Cc[] = { 26, 15, 13 }; for (int32 I = 0; I < 3; I++) { Cold[I]->SetIntensity(Cc[I] * Dk * (1 - .75f * (I ? FMath::Clamp((Vein - I * 14) / 14, 0.f, 1.f) : K * 1.25f))); Cold[I]->SetVisibility(Set_ == 0); }
	for (int32 I = 0; I < 2; I++) { const float A = FMath::Min(Vein * (I ? .55f : .9f), I ? 21.f : 37.f) - 4; Run[I]->SetVisibility(Vein > 6 && Set_ == 0); Run[I]->SetWorldLocation(H + FVector(I ? 260 : -260, A * 100, 780)); Run[I]->SetIntensity(FMath::Clamp((Vein - 6) / 9, 0.f, 1.f) * (30 + 26 * Beat)); }
}
