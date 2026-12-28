#include "EmberLevelTools.h"
#include "ActorFactories/ActorFactory.h"
#include "Builders/CubeBuilder.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Editor.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Volume.h"
#include "Landscape.h"
#include "LandscapeInfo.h"
#include "Misc/FileHelper.h"

AActor* UEmberLevelTools::MakeLandscape(const FString& R16, int32 Size, FVector Location, FVector Scale, UMaterialInterface* Material)
{
	TArray<uint8> B; if (!FFileHelper::LoadFileToArray(B, *R16) || B.Num() != Size * Size * 2) { UE_LOG(LogTemp, Error, TEXT("EMBER heightmap %s has %d bytes"), *R16, B.Num()); return nullptr; }
	TArray<uint16> H; H.SetNumUninitialized(Size * Size); FMemory::Memcpy(H.GetData(), B.GetData(), B.Num()); UWorld* W = GEditor->GetEditorWorldContext().World();
	ALandscape* L = W->SpawnActor<ALandscape>(Location, FRotator::ZeroRotator); L->LandscapeMaterial = Material; L->SetActorRelativeScale3D(Scale); TMap<FGuid, TArray<uint16>> Hs; Hs.Add(FGuid(), MoveTemp(H)); TMap<FGuid, TArray<FLandscapeImportLayerInfo>> Ls; Ls.Add(FGuid(), {});
	L->Import(FGuid::NewGuid(), 0, 0, Size - 1, Size - 1, 1, 63, Hs, nullptr, Ls, ELandscapeImportAlphamapType::Additive, TArrayView<const FLandscapeLayer>()); if (ULandscapeInfo* I = L->GetLandscapeInfo()) I->UpdateLayerInfoMap(L); L->RegisterAllComponents(); L->SetActorLabel(TEXT("Terrain")); return L;
}
AActor* UEmberLevelTools::MakeVolume(UClass* Class, FVector Center, FVector Extent)
{
	AVolume* V = GEditor->GetEditorWorldContext().World()->SpawnActor<AVolume>(Class, Center, FRotator::ZeroRotator); if (!V) return nullptr; UCubeBuilder* C = NewObject<UCubeBuilder>(); C->X = Extent.X * 2; C->Y = Extent.Y * 2; C->Z = Extent.Z * 2; UActorFactory::CreateBrushForVolumeActor(V, C); V->PostEditChange(); return V;
}
AActor* UEmberLevelTools::MakeInstances(UStaticMesh* Mesh, const TArray<FTransform>& At, const TArray<UMaterialInterface*>& Materials, bool bShadow, float CullDistance, const FString& Label)
{
	AActor* A = GEditor->GetEditorWorldContext().World()->SpawnActor<AActor>(); auto* R = NewObject<USceneComponent>(A, TEXT("Root"), RF_Transactional); A->SetRootComponent(R); A->AddInstanceComponent(R); R->RegisterComponent(); auto* C = NewObject<UInstancedStaticMeshComponent>(A, TEXT("Instances"), RF_Transactional); C->SetupAttachment(R); A->AddInstanceComponent(C);
	C->SetStaticMesh(Mesh); for (int32 I = 0; I < Materials.Num(); I++) if (Materials[I]) C->SetMaterial(I, Materials[I]); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCanEverAffectNavigation(false); C->SetCastShadow(bShadow); C->SetAffectDynamicIndirectLighting(false); if (CullDistance > 0) C->SetCullDistances(CullDistance * .8f, CullDistance); C->SetMobility(EComponentMobility::Static); C->RegisterComponent(); C->AddInstances(At, false, true); A->SetActorLabel(Label); return A;
}
