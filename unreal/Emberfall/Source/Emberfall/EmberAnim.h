// Plays the clips a fighter asks for: a stack for the whole body and one for the upper body. No Animation Blueprint is needed.
#pragma once
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "EmberAnim.generated.h"

struct FEmLayer { TObjectPtr<UAnimSequence> Seq = nullptr; FName Clip; float T = 0, Spd = 1, W = 1, Fade = .15f, To = 1, Dur = 1; bool bLoop = false; };

// A dragon plays the clips of his kind; on top of them the body leans, feet keep their ground, neck and jaw go for what he means, fire swells the throat, tail and wing tips swing after (EmberDrake.cpp fills this, the proxy turns the bones)
enum EEmTrack { TNy, TNp, TNc, TJaw, TTy, TTp, TBy, TBx, TZ, TY, TRz, TNu, TTu, THs, TFr, TNum };
struct FEmDrakePose { bool bOn = false, bReach = false, bStill = false; float V[TNum] = {}, Hy = 0, Hp = 0, FlY = 0, FlP = 0, Reach = 0, K = 1, Heat = 0, Way = 0, Stiff = 1, Droop = 0, Lag[14] = {}, Gnd[4] = {}, Limp = 0, Sag = 0; /* how far the strength has left her, how far the belly is down */ double Floor = 0; FVector Aim = FVector::ZeroVector, Lips = FVector::ZeroVector; FName Sp[3], Neck[7], Jaw, Tail[14], Limb[4][4], Wing, Tip[6][4], Arm[2][5]; };
struct FEmLimp { TArray<FVector> X, O; TArray<double> Gz; TArray<FVector4> Wall; float Calm = 0, Old = 0; }; // points that only fall, where they were, the ground below each and the pillar beside it
struct FEmChain { TArray<FVector, TInlineAllocator<14>> X, V; }; // points that follow their bones on springs

struct FEmCoatPose { bool bOn = false; double Floor = 0; FVector Wind = FVector::ZeroVector, Aim = FVector::ZeroVector; float AimW = 0; }; // a long coat that hangs by itself (EmberCoat.cpp), and where its wearer looks
struct FEmCloth { TArray<FVector> X, V; float Calm = 0; };

USTRUCT()
struct FEmAnimProxy : public FAnimInstanceProxy
{
	GENERATED_BODY()
	FEmAnimProxy() {}
	FEmAnimProxy(UAnimInstance* I) : FAnimInstanceProxy(I) {}
	virtual void PreUpdate(UAnimInstance* I, float Dt) override;
	virtual bool Evaluate(FPoseContext& Out) override;
	struct FL { UAnimSequence* Seq; float T, W; bool bLoop, bPin = false; }; TArray<FL> Base, Up; FName UpperRoot; float LeanPitch = 0, Sink = 0;
	float StoopW = 0, StoopR = 300, Unit = 1; FVector TipA, TipB; FName Hand; FEmDrakePose Dr; FTransform Cw; float Step = 0; FEmChain Tl, Tp[6]; FEmLimp Fa; FEmCoatPose Coat; FEmCloth Cl; const UWorld* Wd = nullptr; void Skirts(FCompactPose& P); void Drake(FCompactPose& P); void Fall(FCompactPose& P); void Swing(FCompactPose& P, const FName* N, int32 Num, FEmChain& S, float W0, float W1, float Z, float R0, float R1); void Stoop(FCompactPose& P) const; // a tall body bends into its low cuts
};

UCLASS(Transient)
class EMBERFALL_API UEmAnimInstance : public UAnimInstance
{
	GENERATED_BODY()
public:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override { return new FEmAnimProxy(this); }
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* P) override { delete P; }
};
