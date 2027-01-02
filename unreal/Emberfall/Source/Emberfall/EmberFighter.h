// The body every fighter has: clips with root motion, health, weapon sweeps, steps, pushes.
#pragma once
#include "GameFramework/Character.h"
#include "EmberData.h"
#include "EmberAnim.h"
#include "EmberFighter.generated.h"

class AEmGameMode; class AEmPilgrim; class UStaticMeshComponent; class UNiagaraComponent;
enum class EEm : uint8 { Free, Attack, Roll, Stagger, Knock, Rise, Dead, Cast, Interact, Rest, Idle, Patrol, Sleep, Suspect, Return, Chase, Circle, Stun, Wake, Held, Wait, Intro, Leap, Plunge };
enum class EEmHit : uint8 { None, Dodge, Block, Parry, Hit };
struct FEmShape { FVector A, B; float R = 30; FName N; }; // a part of a body that can be struck
struct FEmBlow { float Dmg = 0, Poise = 0; FVector Dir = FVector::ForwardVector; class AEmFighter* Src = nullptr; bool bCrit = false, bHeavy = false, bKnock = false, bFire = false, bStab = false, bTrap = false, bUnblock = false, bPlunge = false; FVector From = FVector::ZeroVector; }; // a trap has no owner, only a place it came from

UCLASS(Abstract)
class EMBERFALL_API AEmFighter : public ACharacter
{
	GENERATED_BODY()
public:
	AEmFighter();
	virtual void Tick(float Dt) override;
	// ---- clips
	void Setup(FName Char, const FString& MeshPath, const FString& ClipPrefix, float Radius, float Scale);
	virtual bool Has(FName C) const { return Meta && Meta->Clips.Contains(C); }
	virtual void Play(FName C, float Fade = .14f, float Speed = 1, float From = 0, int32 Loop = -1);
	void UpperPlay(FName C, float Fade = .15f, float Speed = 1, int32 Loop = -1);
	void UpperOff(float Fade = .2f); FName UpperClip() const { return Upper.Num() && Upper.Last().To > 0 ? Upper.Last().Clip : NAME_None; }
	virtual void Pace(float S) { Spd = S; if (Base.Num()) Base.Last().Spd = S; }
	float Lunge(const FEmLunge& L, float Time, float Sp) const { return L.bOn && Time >= L.T0 && Time < L.T1 ? L.M / (L.T1 - L.T0) * Sp : 0; }
	// ---- body
	void Locomote(float Dt, const FVector& V = FVector::ZeroVector, bool bRoot = true); // V in metres a second
	void Set(EEm S) { OnState(S); State = S; St = 0; } virtual void OnState(EEm) {}
	void Turn(float A, float Rate, float Dt); void Face(const FVector& P, float Rate, float Dt) { Turn(EmYawOf(P - GetActorLocation()), Rate, Dt); }
	float AngleTo(const FVector& P) const { return EmWrap(EmYawOf(P - GetActorLocation()) - Yaw); }
	float Flat(const AActor* O) const { const auto* E = Cast<AEmFighter>(O); return FVector::Dist2D(Spot(), E ? E->Spot() : O->GetActorLocation()) / 100; }
	virtual FVector Spot() const { return GetActorLocation(); } virtual float Girth() const { return Radius; } virtual float LookH() const { return Height * .55f; } virtual void Shapes(TArray<FEmShape>& Out) const { Out.Add({ Feet() + FVector(0, 0, Radius * 100), Feet() + FVector(0, 0, Height * 92), Radius * 100, NAME_None }); } virtual bool Under(const FVector& P, FVector& At) const { const FVector F = Feet(); At = Chest(.85f); return FVector::Dist2D(F, P) < Radius * 100 + 100 && P.Z < F.Z + Height * 95 && P.Z > F.Z - 100; } FName Part; bool bHuge = false, bOwnSkin = false /* shows what he carries in his own surfaces: no glowing veil over them */; FEmCoatPose Coat; FEmDrakePose Dr; // the place of him that is nearest, how thick he is there, how high one looks, who is below a falling blade
	FVector Feet() const; virtual FVector Chest(float K = .62f) const { return Feet() + FVector(0, 0, Height * K * 100); }
	bool Alive() const { return Hp > 0; } bool Ground() const;
	void Equip(bool bRight, const FString& Model, float Scale = 1); FTransform Hand(bool bRight) const { return (bRight ? GripR : GripL) * GetMesh()->GetSocketTransform(bRight ? SockR : SockL); }
	void Tip(FVector& A, FVector& B, bool bRight = true) const;
	void Sweep(TArrayView<AEmFighter* const> L, float Extra, TFunctionRef<void(AEmFighter*, const FVector&, const FVector&)> Cb);
	void Steps(float Dt, float V, float Len, float Vol);
	virtual EEmHit Hurt(const FEmBlow& B, const FVector& P) { return EEmHit::None; }
	void Dye(const FLinearColor& C); void Glow(const FLinearColor& C, float K); void Trail(bool bOn, bool bFire = false);

	const FEmChar* Meta = nullptr; TArray<FEmLayer> Base, Upper; FName UpperRoot, Cur, SockR = TEXT("sock_R"), SockL = TEXT("sock_L");
	float T = 0, Spd = 1, Dur = 1, St = 0, TimeK = 1; bool bDone = false; EEm State = EEm::Free; const FEmClip* Clip = nullptr;
	float Yaw = 0, Height = 1.8f, Radius = .36f, Big = 1, Hp = 100, MaxHp = 100, StepAcc = 0, Flash = 0, Dissolve = 0, GlowK = 0; FLinearColor GlowC = FLinearColor(1, .4f, .1f); FString StepSnd = TEXT("step_stone");
	FVector Drift = FVector::ZeroVector /* metres a second: a floor that leans */, Push = FVector::ZeroVector, Vel = FVector::ZeroVector, Rm = FVector::ZeroVector; FString WeapR, WeapL; float LenR = 1; float StoopW = 0, StoopR = 300, Sink = 0; /* cm the body is drawn lower than its clip has it */ bool bSeg = false, bTipY = false; FVector PrevA, PrevB; FTransform GripR, GripL; TSet<AEmFighter*> HitSet;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> MeshR; UPROPERTY() TObjectPtr<UStaticMeshComponent> MeshL; UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> More; UPROPERTY() TObjectPtr<UNiagaraComponent> TrailFx; UPROPERTY() TArray<TObjectPtr<class UMaterialInstanceDynamic>> Mids; UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Veil; bool bVeiled = false; UPROPERTY() TMap<FName, TObjectPtr<UAnimSequence>> Seqs;
	AEmGameMode* G() const;
protected:
	FString Prefix; bool bRoot0 = false; FVector2D RmPrev = FVector2D::ZeroVector; FVector2D RootAt(float Time) const; UAnimSequence* Seq(FName C);
};
