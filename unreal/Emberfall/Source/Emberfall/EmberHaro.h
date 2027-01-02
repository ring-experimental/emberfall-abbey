// Ian Haro, the captain who stopped the morning: an old officer, drowned in his coat, who fences with the lightning in his sabre. His cuts stay hanging in the air, he goes through the sky from one place to another, and in the end the bolts themselves stand still.
#pragma once
#include "EmberFoe.h"
#include "EmberHaro.generated.h"

class AEmCruise;

UCLASS()
class EMBERFALL_API AEmHaro : public AEmFoe
{
	GENERATED_BODY()
public:
	AEmHaro() { bOwnSkin = true; }
	virtual void Begin(const FEmSpawn& S, const FVector& At) override; virtual void Tick(float Dt) override; virtual void TickState(float Dt) override; virtual const FEmMove* Pick(float Ds) override; virtual void BeginMove(const FEmMove* M, bool bChained = false) override; virtual void Event(const FEmEvent& E) override; virtual void AfterAttack(float Dt) override; virtual void Cue() override; virtual void Rage() override; virtual void Intro(float Du, bool bSeen) override; virtual void Stun() override; virtual void Die(const FEmBlow& B) override; virtual EEmHit Hurt(const FEmBlow& B, const FVector& P) override; virtual void EndPlay(const EEndPlayReason::Type R) override;
private:
	struct FCut { TArray<FVector> A, B; FVector Dir, C; float T = 0, Go = .8f, Dmg = 0; uint32 Seed = 0; bool bHit = false, bOpen = true; }; // a cut that hangs in the air and comes down later
	struct FPole { FVector P; float T = 0, Till = 5; uint32 Seed = 0; int32 S = 0; bool bHit = false; };                                 // a bolt that stands still
	AEmCruise* Deck() const; void Bolt(const FVector& To, float K, float Life = .34f); void Draw(const FVector& A, const FVector& B, float W, float L, float Jag, float Step, uint32 Seed, bool bFlat = false); void Charge(float K) { Volt = FMath::Max(Volt, K); } void Cuts(float Dt); void Poles(float Dt); void Halt(); void Vanish(); void Leap(float Dt); void Sky(float Dt); void Armed(bool b); bool Sting(float Dmg, const FVector& From);
	TArray<FCut> Cut; TArray<FPole> Pole; UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Steel; UPROPERTY() TObjectPtr<class UPointLightComponent> Lamp; float Volt = 0, Dawn = 0, DawnTo = 0, LeapT = -1, PoleCd = 0, Stands = 0, Sway = 0, LastDt = 0; int32 CutWin = -1; bool bHang = false, bHalted = false, bFirstHalt = false; FVector LeapAt;
};
