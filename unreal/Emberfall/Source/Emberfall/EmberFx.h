// Small bits thrown about by blows: sparks, blood, bone, embers, dust. Moved here, drawn as instances.
#pragma once
#include "GameFramework/Actor.h"
#include "EmberFx.generated.h"

UCLASS()
class EMBERFALL_API AEmFx : public AActor
{
	GENERATED_BODY()
public:
	AEmFx(); virtual void Tick(float Dt) override; virtual void BeginPlay() override;
	struct FBit { FVector P, V; float Life = 1, Age = 0, Size = 1, Grav = 0, Drag = 0, Len = 1, Floor = -1e9f, Seed = FMath::FRand(); FLinearColor C; bool bRest = false; };
	void Add(int32 Kind, const FBit& B) { if (Bits[Kind].Num() < 700) Bits[Kind].Add(B); } // 0 glowing, 1 wet or solid, 2 dust
	TArray<FBit> Bits[3]; UPROPERTY() TArray<TObjectPtr<class UInstancedStaticMeshComponent>> Ism;
};
