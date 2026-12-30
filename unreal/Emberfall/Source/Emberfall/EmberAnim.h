// Plays the clips a fighter asks for: a stack for the whole body and one for the upper body. No Animation Blueprint is needed.
#pragma once
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "EmberAnim.generated.h"

struct FEmLayer { TObjectPtr<UAnimSequence> Seq = nullptr; FName Clip; float T = 0, Spd = 1, W = 1, Fade = .15f, To = 1, Dur = 1; bool bLoop = false; };

// a dragon has five clips only; neck, jaw, tail, paws and body are led on top of them (EmberDrake.cpp fills this, the proxy turns the bones)
enum EEmTrack { TNy, TNp, TNc, TJaw, TTy, TTp, TBy, TBx, TZ, TY, TAL, TAR, TRz, TNu, TTu, THs, TNum };
struct FEmDrakePose { bool bOn = false, bLie = true; float V[TNum] = {}, Hy = 0, Hp = 0, El = 0, Reach = 0, K = 1, Lag[17] = {}; FVector Of = FVector::ZeroVector; FName Neck[5], Jaw, Tail[17], AL, AR, Wing; };

USTRUCT()
struct FEmAnimProxy : public FAnimInstanceProxy
{
	GENERATED_BODY()
	FEmAnimProxy() {}
	FEmAnimProxy(UAnimInstance* I) : FAnimInstanceProxy(I) {}
	virtual void PreUpdate(UAnimInstance* I, float Dt) override;
	virtual bool Evaluate(FPoseContext& Out) override;
	struct FL { UAnimSequence* Seq; float T, W; bool bLoop; }; TArray<FL> Base, Up; FName UpperRoot; float LeanPitch = 0, Sink = 0;
	float StoopW = 0, StoopR = 300, Unit = 1; FVector TipA, TipB; FName Hand; FEmDrakePose Dr; void Drake(FCompactPose& P) const; void Stoop(FCompactPose& P) const; // a tall body bends into its low cuts
};

UCLASS(Transient)
class EMBERFALL_API UEmAnimInstance : public UAnimInstance
{
	GENERATED_BODY()
public:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override { return new FEmAnimProxy(this); }
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* P) override { delete P; }
};
