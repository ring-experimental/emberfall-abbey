// Plays the clips a fighter asks for: a stack for the whole body and one for the upper body. No Animation Blueprint is needed.
#pragma once
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "EmberAnim.generated.h"

struct FEmLayer { TObjectPtr<UAnimSequence> Seq = nullptr; FName Clip; float T = 0, Spd = 1, W = 1, Fade = .15f, To = 1, Dur = 1; bool bLoop = false; };

USTRUCT()
struct FEmAnimProxy : public FAnimInstanceProxy
{
	GENERATED_BODY()
	FEmAnimProxy() {}
	FEmAnimProxy(UAnimInstance* I) : FAnimInstanceProxy(I) {}
	virtual void PreUpdate(UAnimInstance* I, float Dt) override;
	virtual bool Evaluate(FPoseContext& Out) override;
	struct FL { UAnimSequence* Seq; float T, W; bool bLoop; }; TArray<FL> Base, Up; FName UpperRoot; float LeanPitch = 0;
};

UCLASS(Transient)
class EMBERFALL_API UEmAnimInstance : public UAnimInstance
{
	GENERATED_BODY()
public:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override { return new FEmAnimProxy(this); }
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* P) override { delete P; }
};
