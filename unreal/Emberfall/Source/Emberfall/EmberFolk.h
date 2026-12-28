// Those who do not fight: the nun and the smith in the sanctuary, and later whoever else only stands, sits or flies.
#pragma once
#include "EmberFighter.h"
#include "EmberFolk.generated.h"

UCLASS()
class EMBERFALL_API AEmFolk : public AEmFighter
{
	GENERATED_BODY()
public:
	void Begin(FName Char, const FVector& Feet, float InYaw, float Scale, FName Clip); virtual void Tick(float Dt) override;
	float Home = 0; bool bStill = false, bFly = false; // a flier is led by whoever owns him
};
