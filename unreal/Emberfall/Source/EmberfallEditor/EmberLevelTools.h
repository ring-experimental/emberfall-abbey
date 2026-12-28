// What the level script (tools/build_level.py) cannot do from Python.
#pragma once
#include "Kismet/BlueprintFunctionLibrary.h"
#include "EmberLevelTools.generated.h"

UCLASS()
class UEmberLevelTools : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable, Category = "Ember") static AActor* MakeLandscape(const FString& R16, int32 Size, FVector Location, FVector Scale, UMaterialInterface* Material);
	UFUNCTION(BlueprintCallable, Category = "Ember") static AActor* MakeVolume(UClass* Class, FVector Center, FVector Extent);
	UFUNCTION(BlueprintCallable, Category = "Ember") static AActor* MakeInstances(UStaticMesh* Mesh, const TArray<FTransform>& At, const TArray<UMaterialInterface*>& Materials, bool bShadow, float CullDistance, const FString& Label);
};
