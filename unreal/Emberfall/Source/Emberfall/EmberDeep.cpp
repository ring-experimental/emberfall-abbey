#include "EmberDeep.h"
#include "EmberGameMode.h"
#include "EmberFx.h"
#include "AssetRegistry/AssetRegistryModule.h"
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
#include "Engine/LevelStreamingDynamic.h"
#include "Engine/Level.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Sound/SoundAttenuation.h"
#include "UObject/UObjectIterator.h"

static const FEmArr NoArr;
AEmDeep::AEmDeep() { PrimaryActorTick.bCanEverTick = true; auto* R = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); R->SetMobility(EComponentMobility::Movable); SetRootComponent(R); }
AEmGameMode* AEmDeep::G() const { return GetWorld() ? GetWorld()->GetAuthGameMode<AEmGameMode>() : nullptr; }
AEmPilgrim* AEmDeep::P() const { return G()->Player; }
bool AEmDeep::Has(const TCHAR* Id) const { return G()->Rec.F.FindRef(FName(*(Pre + Id))) > 0; }
bool AEmDeep::LastOn() const { return G()->Beaten.Contains(BossDef.At.Type); }
void AEmDeep::Mark(const FString& Id) { G()->Rec.F.Add(FName(*(Pre + Id)), 1); G()->Store(); }
const FEmArr& AEmDeep::List(const TCHAR* K) const { const FEmArr* A; return J && J->TryGetArrayField(K, A) ? *A : NoArr; }
const FEmArr& AEmDeep::Arr(const TSharedPtr<FJsonValue>& V) { const FEmArr* A; return V && V->TryGetArray(A) ? *A : NoArr; }
double AEmDeep::Num(const FEmArr& A, int32 I, double Else) { double V; return A.IsValidIndex(I) && A[I]->TryGetNumber(V) ? V : Else; }
FString AEmDeep::Text(const FEmArr& A, int32 I) { FString S; if (A.IsValidIndex(I)) A[I]->TryGetString(S); return S; }
TArray<double> AEmDeep::Nums(const TSharedPtr<FJsonObject>& O, const TCHAR* K) const { TArray<double> R; const FEmArr* A; if (O && O->TryGetArrayField(K, A)) for (auto& V : *A) R.Add(V->AsNumber()); return R; }

// ---------------------------------------------------------------- the stone, and the air of the place
void AEmDeep::Begin()
{
	FString S; const FString File = FPaths::ProjectContentDir() / TEXT("Emberfall/Data") / Key.ToString() + TEXT(".json"); const bool bRead = FFileHelper::LoadFileToString(S, *File); /* the names in a FJsonObject know no capitals: "X" (which way a door lies) took the place of "x" (where it is) */ S.ReplaceInline(TEXT("\"X\":"), TEXT("\"along\":"), ESearchCase::CaseSensitive); if (!bRead || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(S), J)) { UE_LOG(LogTemp, Error, TEXT("EMBER no plan %s"), *File); return; }
	const auto Sh = J->GetObjectField(ShrineKey); for (FName Id : Shrines) { const auto O = Sh->GetObjectField(Id.ToString()); const auto Q = Nums(O, TEXT("p")), A = Nums(O, TEXT("at")); FEmFire F; F.Id = Id; F.P = At(Q[0], Q[1], Q[2]); F.Stand = At(A[0], Q[1], A[1]); F.Deep = this; F.bHid = Id == Last && !LastOn(); G()->AddFire(F); }
	SetActorTickEnabled(false); Eye = NewObject<UPostProcessComponent>(this); Eye->bUnbound = true; Eye->Priority = 10; Eye->bEnabled = false; auto& Q = Eye->Settings; Q.bOverride_AutoExposureMinBrightness = Q.bOverride_AutoExposureMaxBrightness = Q.bOverride_AutoExposureBias = Q.bOverride_ColorSaturation = Q.bOverride_bMegaLights = true; Q.AutoExposureMinBrightness = Air.Min; Q.AutoExposureMaxBrightness = Air.Max; Q.AutoExposureBias = Air.Bias - (EmSmall() ? .85f : 0); Q.ColorSaturation = FVector4(Air.Sat, Air.Sat, Air.Sat, 1); Q.bMegaLights = true; Eye->SetupAttachment(RootComponent); Eye->RegisterComponent();
	Fill = NewObject<UPointLightComponent>(this); Fill->SetupAttachment(RootComponent); Fill->SetCastShadows(false); Fill->SetIntensityUnits(ELightUnits::Candelas); Fill->SetIntensity(Air.Fill); Fill->SetAttenuationRadius(900); Fill->SetLightColor(FLinearColor(.75f, .85f, 1)); Fill->SetSpecularScale(0); Fill->SetVisibility(false); Fill->RegisterComponent();
}
void AEmDeep::Load()
{
	if (bLoaded) return; bLoaded = true; const double T0 = FPlatformTime::Seconds(); FString N = Key.ToString(); N[0] = FChar::ToUpper(N[0]); bool bOk = false; Stone = ULevelStreamingDynamic::LoadLevelInstance(this, TEXT("/Game/Emberfall/Maps/") + N, FVector::ZeroVector, FRotator::ZeroRotator, bOk); if (!bOk) UE_LOG(LogTemp, Error, TEXT("EMBER no map %s"), *N); UGameplayStatics::FlushLevelStreaming(this); const double T1 = FPlatformTime::Seconds();
	for (const TCHAR* M : StoneN) { auto* C = NewObject<UInstancedStaticMeshComponent>(this); C->SetupAttachment(RootComponent); C->SetStaticMesh(Kit(M)); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCanEverAffectNavigation(false); C->RegisterComponent(); StoneM.Add(C); }
	Dress(); for (auto& H : Heap) { TArray<FString> K; H.Key.ParseIntoArray(K, TEXT("|")); auto* C = NewObject<UInstancedStaticMeshComponent>(this); C->SetupAttachment(RootComponent); C->SetStaticMesh(Asset(K[0])); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCanEverAffectNavigation(false); C->SetCullDistances(4500, 5200); C->RegisterComponent(); C->AddInstances(H.Value, false, true); } Heap.Reset(); if (!bOn) { Veiled(true); SetActorHiddenInGame(true); for (auto& S : Still) if (S) S->SetActorHiddenInGame(true); }
	UE_LOG(LogTemp, Display, TEXT("EMBER %s: stone in %.1f s, furnished in %.1f s, %d lamps"), *N, T1 - T0, FPlatformTime::Seconds() - T1, Lamps.Num());
}
// the stone stays in the world, only unseen: its floor and the ways over it are known then
void AEmDeep::Veiled(bool b) { if (auto* L = Stone ? Stone->GetLoadedLevel() : nullptr) for (AActor* A : L->Actors) if (auto* M = ::Cast<AStaticMeshActor>(A)) if (M->GetStaticMeshComponent()->GetVisibleFlag()) M->SetActorHiddenInGame(b); }
void AEmDeep::Show(bool bNow)
{
	bOn = bNow; SetActorTickEnabled(bNow); Eye->bEnabled = bNow; Fill->SetVisibility(bNow); if (bNow) Mark(TEXT("seen")); Veiled(!bNow); for (auto& L : Lamps) if (L.L.IsValid()) L.L->SetVisibility(false); LampT = 0; SetActorHiddenInGame(!bNow); for (auto& S : Still) if (S) S->SetActorHiddenInGame(!bNow);
	struct FWas { float Sun = 1, Sky = 1, Den = 1, Fall = 1, Ext = 1; FLinearColor SkyC, Ins, Dir; bool bHas = false; }; static FWas W; UDirectionalLightComponent* Sun = nullptr; USkyLightComponent* Sky = nullptr; UExponentialHeightFogComponent* Fog = nullptr; auto Mine = [&](auto*& O) { for (TObjectIterator<std::remove_reference_t<decltype(*O)>> It; It; ++It) if (It->GetWorld() == GetWorld() && It->IsRegistered()) { O = *It; break; } }; Mine(Sun); Mine(Sky); Mine(Fog); if (!Sun || !Sky || !Fog) { Shown(bNow); return; }
	if (bNow) { W = { Sun->Intensity, Sky->Intensity, Fog->FogDensity, Fog->FogHeightFalloff, Fog->VolumetricFogExtinctionScale, Sky->GetLightColor(), Fog->FogInscatteringLuminance, Fog->DirectionalInscatteringLuminance, true }; Sun->SetVisibility(Air.bSun); Sky->SetIntensity(Air.SkyI * (EmSmall() ? .38f : 1)); Sky->SetLightColor(Air.Sky); Fog->SetFogDensity(Air.Density); Fog->SetFogHeightFalloff(Air.Falloff); Fog->SetFogInscatteringColor(Air.Fog); Fog->SetDirectionalInscatteringColor(FLinearColor::Black); Fog->SetVolumetricFogExtinctionScale(Air.Ext); }
	else if (W.bHas) { Sun->SetVisibility(true); Sky->SetIntensity(W.Sky); Sky->SetLightColor(W.SkyC); Fog->SetFogDensity(W.Den); Fog->SetFogHeightFalloff(W.Fall); Fog->SetFogInscatteringColor(W.Ins); Fog->SetDirectionalInscatteringColor(W.Dir); Fog->SetVolumetricFogExtinctionScale(W.Ext); }
	Shown(bNow);
}
void AEmDeep::ToSpot(double X, double Y, double Z, float Yaw) { auto* Pl = P(); FVector A = At(X, Y, Z); A.Z = G()->Floor(A + FVector(0, 0, 40)); Pl->Place(A, Yaw); Pl->ToFree(); Pl->CamYaw = EmWrap(Yaw + PI); Pl->CamPitch = .1f; Pl->Lock = nullptr; }

// ---------------------------------------------------------------- building
UStaticMesh* AEmDeep::Asset(const FString& Path) { auto* M = LoadObject<UStaticMesh>(nullptr, *(Path + TEXT(".") + FPaths::GetBaseFilename(Path))); if (!M) UE_LOG(LogTemp, Error, TEXT("EMBER no piece %s"), *Path); return M; }
UStaticMesh* AEmDeep::Kit(const FString& N) { return Asset(FString::Printf(TEXT("/Game/Emberfall/Kit/%s/%s/StaticMeshes/%s"), *N, *N, *N)); }
USceneComponent* AEmDeep::Group(const FVector& W, float Yaw, USceneComponent* To) { auto* C = NewObject<USceneComponent>(this); C->SetupAttachment(To ? To : RootComponent.Get()); C->RegisterComponent(); if (To) C->SetRelativeLocationAndRotation(W, EmRot(0, Yaw, 0)); else C->SetWorldLocationAndRotation(W, EmRot(0, Yaw, 0)); return C; }
UStaticMeshComponent* AEmDeep::Piece(const TCHAR* Name, USceneComponent* To, const FVector& L, const FQuat& Q, float S) { auto* C = NewObject<UStaticMeshComponent>(this); C->SetupAttachment(To ? To : RootComponent.Get()); C->SetStaticMesh(Kit(Name)); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCanEverAffectNavigation(false); C->RegisterComponent(); if (To) C->SetRelativeLocationAndRotation(L, Q); else C->SetWorldLocationAndRotation(L, Q); C->SetRelativeScale3D(FVector(S)); return C; }
UBoxComponent* AEmDeep::Box(double X0, double X1, double Z0, double Z1, double Y0, double Y1, USceneComponent* To)
{
	auto* C = NewObject<UBoxComponent>(this); C->SetupAttachment(To ? To : RootComponent.Get()); C->SetBoxExtent(FVector(X1 - X0, Z1 - Z0, Y1 - Y0) * 50); C->SetCollisionObjectType(ECC_WorldStatic); C->SetCollisionResponseToAllChannels(ECR_Block); C->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics); C->SetCanEverAffectNavigation(true); C->RegisterComponent(); C->SetWorldLocationAndRotation(At((X0 + X1) / 2, (Y0 + Y1) / 2, (Z0 + Z1) / 2), FQuat::Identity); return C;
}
void AEmDeep::On(UBoxComponent* B, bool bNow) const { if (!B) return; const auto E = bNow ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision; if (B->GetCollisionEnabled() != E) { B->SetCollisionEnabled(E); B->SetCanEverAffectNavigation(bNow); } }
UCapsuleComponent* AEmDeep::Post(const FVector& W, float R, float H) { auto* C = NewObject<UCapsuleComponent>(this); C->SetupAttachment(RootComponent); C->InitCapsuleSize(R, FMath::Max(R, H)); C->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics); C->SetCollisionObjectType(ECC_WorldDynamic); C->SetCollisionResponseToAllChannels(ECR_Ignore); C->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block); C->CanCharacterStepUpOn = ECB_No; C->RegisterComponent(); C->SetWorldLocation(W + FVector(0, 0, FMath::Max(R, H))); return C; }
// furniture from the abbey's store, gathered into heaps of the same kind
void AEmDeep::Prop(const FString& N, const FTransform& Tf, int32 V)
{
	static TMap<FString, TArray<FString>> Known; auto* L = Known.Find(N); if (!L) { TArray<FString> F; const FString D = TEXT("/Game/Emberfall/Props/") + N + TEXT("/") + N + TEXT("/StaticMeshes"); FString Dir; FPackageName::TryConvertLongPackageNameToFilename(D, Dir); IFileManager::Get().FindFiles(F, *(Dir / TEXT("*.uasset")), true, false); if (!F.Num()) { auto& R = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get(); TArray<FAssetData> A; R.GetAssetsByPath(*D, A); for (auto& Q : A) F.Add(Q.AssetName.ToString()); } F.Sort(); for (auto& S : F) S = D / FPaths::GetBaseFilename(S); L = &Known.Add(N, F); if (!F.Num()) UE_LOG(LogTemp, Error, TEXT("EMBER no prop %s"), *N); }
	if (!L->Num()) return; static const TSet<FString> Many = { TEXT("fern"), TEXT("mossrock"), TEXT("rocksA"), TEXT("rocksB"), TEXT("rocksC"), TEXT("roots"), TEXT("statue"), TEXT("niche"), TEXT("effigy") }; if (Many.Contains(N) && L->Num() > 1 && (N == TEXT("fern") || N == TEXT("mossrock"))) { Heap.FindOrAdd((*L)[V % L->Num()]).Add(Tf); return; } for (auto& S : *L) Heap.FindOrAdd(S).Add(Tf);
}
void AEmDeep::Lamp(const FVector& W, const FLinearColor& C, float I, float R, bool bBig)
{
	auto* L = NewObject<UPointLightComponent>(this); L->SetupAttachment(RootComponent); L->SetUseInverseSquaredFalloff(false); L->SetLightFalloffExponent(6); I *= .5f; L->SetIntensity(I); L->SetLightColor(C); L->SetAttenuationRadius(R * 110); L->SetSourceRadius(4); L->SetSoftSourceRadius(14); L->SetCastShadows(true); L->SetVolumetricScatteringIntensity(.8f); L->SetVisibility(false); L->RegisterComponent(); L->SetWorldLocation(W); Lamps.Add({ W, C, I, R, float(W.X * .03 + W.Y * .01), bBig, L });
}
void AEmDeep::Flames(const TArray<FVector4>& L, bool bBlue)
{
	if (!L.Num()) return; auto* C = NewObject<UInstancedStaticMeshComponent>(this); C->SetupAttachment(RootComponent); C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"))); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCanEverAffectNavigation(false); C->SetCastShadow(false); C->SetCullDistances(4000, 4600); auto* M = UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Emberfall/Mat/M_ghost.M_ghost")), this); M->SetVectorParameterValue(TEXT("Tint"), bBlue ? FLinearColor(.22f, .62f, 2.2f) : FLinearColor(2.2f, .85f, .2f)); C->SetMaterial(0, M); C->RegisterComponent();
	TArray<FTransform> A; for (auto& Q : L) A.Add(FTransform(FQuat::Identity, FVector(Q) + FVector(0, 0, 3 * Q.W), FVector(.022f, .022f, .075f) * Q.W)); C->AddInstances(A, false, true);
}
// fires on their stands, shrines, what lies on the ground
// how a fire bowl lies in the ground: firepit_set has the line of the ground at its zero, so it goes on the spot itself and leans with the floor under its ring (where the floor is not found or a step runs through, level at the height of the plan)
static FTransform Sunk(const AEmGameMode* Gm, const FVector& P, float S)
{
	double Z = 0, A = 0, B = 0, Off = 0; double H[16]; const double R = 66; for (int32 I = 0; I < 16; I++) { const double T = I * PI / 8; H[I] = Gm->Floor(P + FVector(R * FMath::Cos(T), R * FMath::Sin(T), 40)) - P.Z; Z += H[I] / 16; A += H[I] * FMath::Cos(T) / 8 / R; B += H[I] * FMath::Sin(T) / 8 / R; }
	for (int32 I = 0; I < 16; I++) Off = FMath::Max(Off, FMath::Abs(H[I] - Z - R * (A * FMath::Cos(I * PI / 8) + B * FMath::Sin(I * PI / 8)))); const bool bOk = Off < 4 && FMath::Abs(Z) < 15; UE_LOG(LogTemp, Display, TEXT("EMBER bowl at %s: floor %.1f cm off the plan, lean %.1f deg, %.1f cm off a plane%s"), *P.ToCompactString(), Z, FMath::RadiansToDegrees(FMath::Atan(FMath::Sqrt(A * A + B * B))), Off, bOk ? TEXT("") : TEXT(", laid level")); if (!bOk) Z = A = B = 0;
	return FTransform(FRotationMatrix::MakeFromZX(FVector(-A, -B, 1), FVector(1, 0, A)).ToQuat(), P + FVector(0, 0, Z), FVector(S));
}
void AEmDeep::Furnish(const TCHAR* ShrineAt, const TCHAR* DressKey, const TCHAR* ChestKey)
{
	struct FFl { const TCHAR* Prop; float S; TArray<FVector4> L; }; static TMap<FString, FFl> Fl; if (!Fl.Num())
	{
		Fl.Add(TEXT("cand"), { TEXT("candles"), 1, { FVector4(0, .366, -.015, 1), FVector4(.052, .267, .021, 1), FVector4(-.053, .219, .016, 1) } }); Fl.Add(TEXT("stand"), { TEXT("candlestand"), 1, { FVector4(0, 1.5, .003, 1.6), FVector4(.277, 1.316, -.002, 1.6), FVector4(-.276, 1.312, .002, 1.6), FVector4(-.002, 1.312, -.276, 1.6), FVector4(-.001, 1.311, .274, 1.6) } });
		TArray<FVector4> B; const float R[][3] = { {0, 1.853f, 0}, {.161f, 1.777f, 0}, {-.161f, 1.777f, 0}, {0, 1.777f, .162f}, {0, 1.777f, -.162f}, {.095f, 1.609f, 0}, {-.095f, 1.609f, 0}, {0, 1.609f, .095f}, {0, 1.609f, -.095f}, {.2f, 1.456f, .2f}, {-.2f, 1.456f, .2f}, {.2f, 1.456f, -.2f}, {-.2f, 1.456f, -.2f}, {.284f, 1.456f, 0}, {-.284f, 1.456f, 0}, {0, 1.456f, .284f}, {0, 1.456f, -.284f} }; for (auto& Q : R) B.Add(FVector4(Q[0], Q[1], Q[2], .8f)); Fl.Add(TEXT("bra"), { TEXT("candelabra"), .95f, B });
	}
	TArray<FVector4> Fb, Fw; const auto& Fi = J->GetObjectField(TEXT("FIRE")); const TSharedPtr<FJsonObject>* Kd = nullptr; J->TryGetObjectField(TEXT("KIND"), Kd); for (auto& V : List(TEXT("LAMPS")))
	{
		const auto& A = Arr(V); const FString K = Text(A, 0), Cc = Text(A, 5); const auto* F = Fl.Find(K); if (!F || !Kd) continue; const double X = Num(A, 1), Y = Num(A, 2), Z = Num(A, 3), Yw = Num(A, 4), Ca = FMath::Cos(Yw), Sa = FMath::Sin(Yw); Prop(F->Prop, FTransform(EmRot(0, Yw, 0), At(X, Y, Z), FVector(F->S))); auto& Li = Cc == TEXT("b") ? Fb : Fw; for (auto& Q : F->L) { const FVector E = At(X + (Q.X * Ca + Q.Z * Sa) * F->S, Y + Q.Y * F->S, Z + (Q.Z * Ca - Q.X * Sa) * F->S); Li.Add(FVector4(E.X, E.Y, E.Z, Q.W)); }
		if (K != TEXT("cand")) Post(At(X, Y, Z), K == TEXT("bra") ? 26 : 20, 80); const auto Hs = Nums(*Kd, *K); const auto& Co = Fi->GetObjectField(Cc); const auto Rgb = Nums(Co, TEXT("rgb")); Lamp(At(X, Y + Hs[0] + .12, Z), FLinearColor(Rgb[0], Rgb[1], Rgb[2]), Co->GetNumberField(TEXT("I")) * Hs[1], Co->GetNumberField(TEXT("r")), K == TEXT("bra"));
	}
	Flames(Fb, true); Flames(Fw, false);
	for (auto& V : List(DressKey)) { const auto& A = Arr(V); const FString N = Text(A, 0); const double X = Num(A, 1), Y = Num(A, 2), Z = Num(A, 3), Yw = Num(A, 4), S = Num(A, 5, 1); Prop(N, FTransform(EmRot(0, Yw, 0), At(X, Y, Z), FVector(S)), Num(A, 6)); const bool bSide = FMath::Abs(FMath::Sin(Yw)) > .7; if (N == TEXT("effigy") || N == TEXT("niche")) { const double L = N == TEXT("effigy") ? 1.22 : 1.6 * S, D = N == TEXT("effigy") ? .46 : .5 * S, H = N == TEXT("effigy") ? .72 : 1.2 * S; Box(X - (bSide ? D : L), X + (bSide ? D : L), Z - (bSide ? L : D), Z + (bSide ? L : D), Y, Y + H); } else if (N.Contains(TEXT("statue")) || N == TEXT("mourner") || N == TEXT("angel")) Post(At(X, Y, Z), (N == TEXT("angel") ? 220 : 72) * S, 150); }
	const auto& Sh = J->GetObjectField(ShrineAt); for (FName Id : Shrines) { const auto Q = Nums(Sh->GetObjectField(Id.ToString()), TEXT("p")); auto* C = NewObject<UStaticMeshComponent>(this); C->SetupAttachment(RootComponent); C->SetStaticMesh(Asset(TEXT("/Game/Emberfall/Props/firepit_set/firepit_set/StaticMeshes/firepit_set"))); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->RegisterComponent(); C->SetWorldTransform(Sunk(G(), At(Q[0], Q[1], Q[2]), .92f)); FirePits.Add(C); if (Id != Last) Post(At(Q[0], Q[1], Q[2]), 72, 72); else C->SetVisibility(LastOn()); }
	for (auto& V : List(TEXT("LOOT"))) { const auto& A = Arr(V); FEmLoot L; L.Id = *Text(A, 0); L.P = At(Num(A, 1), Num(A, 2), Num(A, 3)); const auto& W = Arr(A[4]); L.Kind = *Text(W, 0); L.Item = *Text(W, 1); L.N = Num(W, 1, 1); auto* Gr = Group(L.P); auto* C = NewObject<UStaticMeshComponent>(this); C->SetupAttachment(Gr); C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"))); C->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Emberfall/Mat/M_ghost.M_ghost"))); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(false); C->RegisterComponent(); C->SetRelativeLocation(FVector(0, 0, 14)); C->SetRelativeScale3D(FVector(.05f, .05f, .09f)); L.M = Gr; Loot.Add(L); }
	Chests_(ChestKey); Doors(); Words(); ShowLoot();
}
void AEmDeep::Chests_(const TCHAR* K) { for (auto& V : List(K)) { const auto& A = Arr(V); FEmChest C; C.Flag = *(Pre + Text(A, 0)); C.I = -1; const auto O = A[5]->AsObject(); const FEmArr* Gv; if (O->TryGetArrayField(TEXT("give"), Gv)) { C.Gift.Kind = *Text(*Gv, 0); const FString I = Text(*Gv, 1); double N = 1; if ((*Gv)[1]->Type == EJson::Number) N = Num(*Gv, 1); else C.Gift.Id = *I; C.Gift.N = N; } double S = 0; if (O->TryGetNumberField(TEXT("souls"), S)) C.Gift.Souls = S; G()->AddChest(At(Num(A, 1), Num(A, 2), Num(A, 3)), Num(A, 4), C); } }
void AEmDeep::ShowLoot() { for (auto& L : Loot) if (L.M.IsValid()) L.M->SetVisibility(!Has(L.Id), true); }
void AEmDeep::Reveal() { if (bShown) return; bShown = true; for (int32 I = 0; I < Shrines.Num(); I++) if (Shrines[I] == Last && FirePits.IsValidIndex(I)) { FirePits[I]->SetVisibility(true); Post(FirePits[I]->GetComponentLocation(), 72, 72); } for (auto& F : G()->Fires) if (F.Id == Last) { F.bHid = false; if (F.Light.IsValid()) F.Light->SetVisibility(true); G()->Kindle(F); } }
AEmFolk* AEmDeep::Dead(FName Char, const FVector& W, float Yaw, FName Clip, float From, const FLinearColor& Tint, const FString& Weapon) { FActorSpawnParameters S; S.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn; auto* F = GetWorld()->SpawnActor<AEmFolk>(W + FVector(0, 0, 100), FRotator::ZeroRotator, S); F->Begin(Char, W, Yaw, 1, Clip); F->bStill = true; const auto* C = F->Meta->Clips.Find(Clip); F->Play(Clip, 0, 0, From >= 0 ? From : C ? C->D - .02f : 0); if (!Weapon.IsEmpty()) F->Equip(true, Weapon); F->Dye(Tint); F->SetActorEnableCollision(false); F->GetCharacterMovement()->DisableMovement(); F->SetActorHiddenInGame(!bOn); Still.Add(F); return F; }

// ---------------------------------------------------------------- barred doors: planks as high as the arch, iron bands, the bolt on one side; or bars that rise
void AEmDeep::Doors()
{
	for (auto& V : List(TEXT("GATES")))
	{
		const auto O = V->AsObject(); if (!O) continue; FEmGate Q; Q.Id = *O->GetStringField(TEXT("id")); FString S; if (O->TryGetStringField(TEXT("name"), S)) Q.Name = S; if (O->TryGetStringField(TEXT("why"), S)) Q.Why = S; double N = 0; if (O->TryGetNumberField(TEXT("side"), N)) Q.Side = N; Q.bBars = O->HasField(TEXT("bars")); FString Dn; if (!O->TryGetStringField(TEXT("door"), Dn)) continue; const auto* Dv = List(TEXT("DOORS")).FindByPredicate([&](const TSharedPtr<FJsonValue>& E) { return E->AsObject()->GetStringField(TEXT("id")) == Dn; }); if (!Dv) continue; const auto D = (*Dv)->AsObject(); const auto C = Nums(D, TEXT("c")); const double W = D->GetNumberField(TEXT("w")), Y = D->GetNumberField(TEXT("y")), A = W / 2; Q.bX = D->GetStringField(TEXT("ax")) == TEXT("x"); Q.C = FVector(C[0], Y, C[1]);
		auto* Gr = Group(At(C[0], Y, C[1]), Q.bX ? PI / 2 : 0); Q.Wall = Box(C[0] - (Q.bX ? .14 : A), C[0] + (Q.bX ? .14 : A), C[1] - (Q.bX ? A : .14), C[1] + (Q.bX ? A : .14), Y - .2, Y + 3.3); const int32 Wi = FMath::RoundToInt(W * 10);
		if (Q.bBars) Q.Bar = Piece(*FString::Printf(TEXT("bars_%d"), Wi), Gr); else { for (int32 E : { -1, 1 }) { auto* H = Group(FVector(E * A * 100, 0, 0), 0, Gr); auto* M = Piece(*FString::Printf(TEXT("leaf_%d"), Wi), H); if (E < 0) M->SetRelativeRotation(FQuat(FVector(0, 0, 1), PI)); (E < 0 ? Q.L : Q.R) = H; } Q.Bolt = Piece(TEXT("bolt"), Gr, FVector(0, Q.Side * 10, 0)); } Gates.Add(Q);
	}
}
void AEmDeep::MoveGate(FEmGate& Q) { const float K = Q.K * Q.K * (3 - 2 * Q.K); if (Q.Bar.IsValid()) Q.Bar->SetRelativeLocation(FVector(0, 0, K * 295)); for (int32 E : { -1, 1 }) if (auto* H = (E < 0 ? Q.L : Q.R).Get()) H->SetRelativeRotation(EmRot(0, -E * K * 1.72f * (Q.Side ? Q.Side : 1), 0)); if (Q.Bolt.IsValid()) Q.Bolt->SetVisibility(!Q.Want); On(Q.Wall.Get(), Q.K < .75f); }
void AEmDeep::Words() { for (auto& V : List(TEXT("WORDS"))) { const auto O = V->AsObject(); const double X = O->GetNumberField(TEXT("x")), Y = O->GetNumberField(TEXT("y")), Z = O->GetNumberField(TEXT("z")); double Yw; if (!O->TryGetNumberField(TEXT("yaw"), Yw)) Yw = FMath::Atan2(-X, -Z); Piece(TEXT("words"), Group(At(X, Y, Z), Yw)); Words_.Add({ At(X, Y, Z), O->GetStringField(TEXT("n")), O->GetStringField(TEXT("t")) }); } }

// ---------------------------------------------------------------- what one can do at doors, with things on the ground, with words
void AEmDeep::Common(FEmOffer Try)
{
	for (auto& Q : Gates) if (!Q.Want) { const FVector L = Here(P()->Feet()); const float S = Q.bX ? L.X - Q.C.X : L.Z - Q.C.Z; const bool bOk = Q.Side && S * Q.Side > 0; const FName Id = Q.Id; Try(At(Q.C.X, Q.C.Y, Q.C.Z), 1.9f, Q.bBars ? (Q.Why.IsEmpty() ? TEXT("창살을 살피기") : TEXT("셔터를 살피기")) : bOk ? TEXT("빗장 열기") : TEXT("문을 열기"), [this, Id, bOk] {
		auto* W = Gates.FindByPredicate([&](const FEmGate& E) { return E.Id == Id; }); auto* Gm = G(); if (!bOk) { Gm->Sound(TEXT("door_heavy"), nullptr, .35f, 1.4f); Gm->Toast(W->bBars ? (W->Why.IsEmpty() ? FString(TEXT("셋의 종이 응답해야 열린다")) : W->Why) : FString(TEXT("반대편에서 빗장이 걸려 있다"))); return; } Mark(Id.ToString()); W->Want = 1; P()->Face(At(W->C.X, W->C.Y, W->C.Z), 99, 1); P()->Set(EEm::Interact); P()->Play("blast", .2f, .5f); Gm->Sound(TEXT("gate"), nullptr, .6f, 1.4f); Gm->Later.Add({ .45f, [Gm] { Gm->Sound(TEXT("door_heavy"), nullptr, .9f); } }); Gm->Later.Add({ 1.2f, [Gm, N = W->Name] { Gm->Toast(TEXT("지름길이 열렸다 · ") + N); } }); }); }
	for (auto& L : Loot) if (!Has(L.Id)) Try(L.P, 1.5f, TEXT("줍기"), [this, L] { auto* Gm = G(); Mark(L.Id.ToString()); ShowLoot(); Gm->Embers(L.P + FVector(0, 0, 20), 16, .15f, 1.2f, FLinearColor(.5f, 1.9f, 6)); if (L.Kind == TEXT("souls")) { P()->Souls += L.N; Gm->Sound(TEXT("ember_absorb"), nullptr, .6f); Gm->Toast(FString::Printf(TEXT("잿불 %d"), L.N)); } else if (L.Kind == TEXT("shard")) { P()->MaxFlasks++; P()->Flasks++; Gm->Sound(TEXT("pickup"), nullptr, .7f); Gm->Toast(TEXT("성배가 하나 늘었다")); } else if (L.Item.IsNone() || L.Kind == TEXT("stone")) Gm->Give(L.Kind, NAME_None, L.N); else Gm->Give(L.Kind, L.Item); Gm->Store(); });
	if (!G()->InCombat()) for (auto& W : Words_) Try(W.P, 2, TEXT("글을 읽기"), [this, W] { G()->ReadName = W.N; G()->ReadText = W.T; G()->ReadT = 0; G()->Sound(TEXT("page"), nullptr, .5f); });
}
// a blow, a roll, a ball of fire against things that only look whole
void AEmDeep::Struck(const FVector& W) { if (!bOn) return; const FVector L = Here(W); for (int32 I = Brk.Num() - 1; I >= 0; I--) { const auto& B = Brk[I]; if (FMath::Abs(L.X - B.P.X) < B.H.X + .9 && FMath::Abs(L.Y - B.P.Y) < B.H.Y + .6 && FMath::Abs(L.Z - B.P.Z) < B.H.Z + .9) { auto F = B.F; F(); return; } } }

// ---------------------------------------------------------------- frame
void AEmDeep::Tick(float Dt)
{
	Super::Tick(Dt); if (!bOn || !P()) return; T += Dt; auto* Gm = G(); auto* Pl = P(); const FVector C = Pl->CamPos;
	if ((LampT -= Dt) <= 0) { LampT = .2f; FVector Look = C; if (auto* Pc = GetWorld()->GetFirstPlayerController()) if (Pc->PlayerCameraManager) Look = Pc->PlayerCameraManager->GetCameraLocation(); /* a film looks elsewhere */ for (auto& L : Lamps) if (L.L.IsValid()) { auto By_ = [&](const FVector& Q) { return FMath::Abs(L.P.Z - Q.Z) < 1150 && FVector::Dist2D(L.P, Q) < 2900; }; const bool bNear = L.I > 0 && (By_(Pl->GetActorLocation()) || (Gm->Film.Up && By_(Look))); if (L.L->IsVisible() != bNear) L.L->SetVisibility(bNear); } for (auto& S : Still) if (S) S->SetActorHiddenInGame(FVector::Dist(S->GetActorLocation(), C) > 4000); }
	for (auto& L : Lamps) if (L.Wave > 0 && L.L.IsValid() && L.L->IsVisible() && FVector::DistSquared(L.P, C) < 1.4e6) L.L->SetIntensity(L.I * (1 + .07f * FMath::Sin(T * 9.1f + L.Ph) + .05f * FMath::Sin(T * 15.7f + L.Ph * 2)));
	{ FVector Vc = C; bool bAway = false; if (auto* Pc = GetWorld()->GetFirstPlayerController()) if (Pc->PlayerCameraManager) { Vc = Pc->PlayerCameraManager->GetCameraLocation(); bAway = FVector::DistSquared(Vc, C) > 9e4; } Fill->SetWorldLocation(bAway ? Vc + FVector(0, 0, 60) : FMath::Lerp(Pl->Chest(1.1f), C, .6f) + FVector(0, 0, 40)); Fill->SetIntensity(Air.Fill * (bAway ? 7 : Gm->Boss ? 2.5f : 1)); } /* the light goes with who looks */
	for (auto& Q : Gates) if (Q.K != Q.Want) { Q.K = FMath::Min(float(Q.Want), Q.K + Dt * (Q.bBars ? .4f : .75f)); MoveGate(Q); }
	if (Brk.Num()) { TArray<FVector> Pt; if (Pl->State == EEm::Attack && Pl->Swinging()) { FVector A, B; Pl->Tip(A, B); Pt = { B, (A + B) / 2 }; } else if (Pl->State == EEm::Roll) Pt = { Pl->Feet() + EmDir(Pl->Yaw) * 50 + FVector(0, 0, 100) }; for (auto& W : Pt) { const FVector L = Here(W); bool bHit = false; for (auto& B : Brk) if (FMath::Abs(L.X - B.P.X) < B.H.X && FMath::Abs(L.Y - B.P.Y) < B.H.Y && FMath::Abs(L.Z - B.P.Z) < B.H.Z) { if (Pl->State == EEm::Attack) { Gm->HitStop(.05f); Gm->Sound(TEXT("hit_stone"), nullptr, .8f); } auto F = B.F; F(); bHit = true; break; } if (bHit) break; } }
	for (auto& L : Loot) if (!Has(L.Id) && FMath::Abs(L.P.Z - Pl->Feet().Z) < 700 && FVector::Dist2D(L.P, Pl->Feet()) < 2400 && FMath::FRand() < Dt * 5) Gm->Embers(L.P + FVector(0, 0, 15), 1, .08f, .6f, FLinearColor(.5f, 1.9f, 6));
	if (Stones.Num()) { TArray<FTransform> M[2]; for (int32 I = Stones.Num() - 1; I >= 0; I--) { auto& S = Stones[I]; S.T += Dt; if (S.T > S.L) { Stones.RemoveAtSwap(I); continue; } const float Lo = S.F + S.S.Z * 40; S.V.Z -= 1600 * Dt; S.P += S.V * Dt; if (S.P.Z < Lo) { S.P.Z = Lo; if (S.V.Z < -100) { S.V *= FVector(.5, .5, -.28); S.W *= .4f; } else { S.V.Z = 0; S.V.X *= FMath::Exp(-9 * Dt); S.V.Y *= FMath::Exp(-9 * Dt); S.W = FRotator::ZeroRotator; } } S.A += S.W * Dt; M[S.Kind].Add(FTransform(S.A, S.P, S.S * FMath::Clamp((S.L - S.T) * 1.5f, 0.f, 1.f))); } for (int32 K = 0; K < 2; K++) { auto* I = StoneM[K].Get(); if (I->GetInstanceCount() != M[K].Num()) { I->ClearInstances(); if (M[K].Num()) I->AddInstances(M[K], false, true); } else if (M[K].Num()) I->BatchUpdateInstancesTransforms(0, M[K], true, true, true); } }
	if (FMath::FRand() < Dt * 9) { AEmFx::FBit B; B.P = Pl->GetActorLocation() + FVector(FMath::FRandRange(-900.f, 900.f), FMath::FRandRange(-900.f, 900.f), FMath::FRandRange(-100.f, 500.f)); B.V = FMath::VRand() * 7; B.Life = FMath::FRandRange(3.f, 6.f); B.Size = .5f; B.C = FLinearColor(.12f, .16f, .22f); B.Len = .3f; Gm->Fx->Add(0, B); }
	Frame(Dt);
}
void AEmDeep::ThrowStones(const FVector& W, int32 N, const FEmThrow& O, int32 Kind)
{
	auto R = [](float A, float B) { return FMath::FRandRange(A, B); }; for (int32 I = 0; I < N && Stones.Num() < 140; I++) { const float A = FMath::FRand() * 6.28f, Q = FMath::FRand(); FEmStone S; S.P = W + EmDir(A) * O.R * Q * 100 + FVector(0, 0, R(-O.R, O.R) * 100); S.V = EmDir(A) * O.Out * Q * 100 + FVector(O.Dir.X * R(.4f, 1), O.Dir.Y * R(.4f, 1), 0) * 100 + FVector(0, 0, R(.1f, 1) * O.Up * 100); S.A = FRotator(R(0, 360), R(0, 360), 0); S.W = FRotator(R(-400, 400), R(-400, 400), 0); S.S = FVector(R(.4f, 1.3f), R(.4f, 1.2f), R(.3f, .8f)) * O.S; S.F = O.F * 100; S.L = O.Life * R(.7f, 1.2f); S.Kind = Kind; Stones.Add(S); }
}
// type, x, y, z, yaw, { still, sleep, as, id }
AEmFoe* AEmDeep::Foe(const FEmArr& A)
{
	FEmSpawn S; S.Type = *Text(A, 0); if (!FEmData::Get().Defs.Contains(S.Type)) { UE_LOG(LogTemp, Warning, TEXT("EMBER %s: nobody is called %s"), *Key.ToString(), *S.Type.ToString()); return nullptr; } S.X = Num(A, 1) + Ox; S.Z = Num(A, 3); S.Yaw = Num(A, 4); if (A.IsValidIndex(5)) if (const auto O = A[5]->AsObject()) { FString N; double V = 0; S.bStill = O->TryGetNumberField(TEXT("still"), V) && V; S.bSleep = O->TryGetNumberField(TEXT("sleep"), V) && V; if (O->TryGetStringField(TEXT("as"), N)) S.As = *N; if (O->TryGetStringField(TEXT("id"), N)) S.Id = *N; }
	FVector W = At(Num(A, 1), Num(A, 2), Num(A, 3)); W.Z = S.As == TEXT("cage") || S.As == TEXT("lava") ? W.Z : G()->Floor(W + FVector(0, 0, 50)); auto* E = G()->SpawnFoe(S, W); E->GetCharacterMovement()->bCanWalkOffLedges = false; if (!S.Id.IsNone()) By.Add(S.Id, E); if (E->D.bBoss) By.Add(S.Type, E); return E;
}
void AEmDeep::Cold(const FVector& W, float S) { auto* Gm = G(); Gm->Embers(W, 26 * S, S * .5f, 3, FLinearColor(.5f, 1.9f, 6)); for (int32 I = 0; I < 5; I++) { AEmFx::FBit B; B.P = W; B.V = FMath::VRand() * 140 * S + FVector(0, 0, 60); B.Life = FMath::FRandRange(.7f, 1.4f); B.Size = 60 * S; B.Drag = 1.6f; B.C = FLinearColor(.05f, .065f, .09f, .4f); Gm->Fx->Add(2, B); } Gm->Gleam(W, 50 * S, 1300, .45f, FLinearColor(.3f, .6f, 1)); }
void AEmDeep::PlaySnd(const TCHAR* N, const FVector& W, float Vol, float Rate, float Ref) { G()->SoundAt(N, W, Vol, Rate, Ref); }
TArray<AEmFighter*> AEmDeep::Bodies(const FVector& W, float R) const { TArray<AEmFighter*> L; auto In = [&](AEmFighter* E) { const FVector F = E->Feet(); return E->Alive() && FMath::Abs(F.X - W.X) < R * 100 && FMath::Abs(F.Y - W.Y) < R * 100 && FMath::Abs(F.Z - W.Z) < 240; }; if (In(P())) L.Add(P()); for (auto* E : G()->Foes) if (E->State != EEm::Wait && !E->bGone && !E->IsHidden() && In(E)) L.Add(E); return L; }
// true: it went home (not dodged)
bool AEmDeep::HurtBy(AEmFighter* E, float Dmg, const FVector& Dir, const FVector& From, bool bKnock, bool bFire) { if (bFire && E != P() && CastChecked<AEmFoe>(E)->D.bFire) return false; FEmBlow B; B.Dir = Dir; B.bFire = bFire; B.bKnock = bKnock; B.bTrap = true; B.From = From; if (E == P()) B.Dmg = Dmg * FEmData::Get().Diff.Dmg; else { B.Dmg = Dmg * 2; B.Poise = 70; B.bHeavy = true; } const auto R = E->Hurt(B, E->Chest()); return R != EEmHit::Dodge && R != EEmHit::None; }
