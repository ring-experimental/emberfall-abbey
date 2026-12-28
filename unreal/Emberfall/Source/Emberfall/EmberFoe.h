// Enemies: sight and hearing, suspicion, chase, strafing, announced blows, stagger, stun.
#pragma once
#include "EmberFighter.h"
#include "EmberFoe.generated.h"

UCLASS()
class EMBERFALL_API AEmFoe : public AEmFighter
{
	GENERATED_BODY()
public:
	void Begin(const FEmSpawn& S, const FVector& At); virtual void Tick(float Dt) override; virtual void OnState(EEm S) override; virtual EEmHit Hurt(const FEmBlow& B, const FVector& P) override;
	void Alert(bool bChain = true); void Hear(const FVector& P, float Kk); void Parried(); void Rage(); void Intro(float Dur, bool bSeen); void Wake() { Aware = 1; Cooldown = .7f; Set(EEm::Chase); } void Stun(); void Hold(); void Release(const FVector& Dir); void Die(const FEmBlow& B); bool Unaware() const { return State == EEm::Idle || State == EEm::Patrol || State == EEm::Sleep || State == EEm::Suspect || State == EEm::Return; }
	FEmDef D; FEmSoft Soft; FEmSpawn Spawn; float Aware = 0, Mark = 0, HitIn = -1, LastHit = 9, Poise = 30, Seen = 0; int32 Phase = 1; bool bGuarding = false, bChecked = false, bGone = false; FVector Home;
private:
	AEmPilgrim* P() const; float Dist() const; bool Sense(float Dt); void Suspect(); void Loco(FName N, float Sp = -1); void Go(const FVector& To, bool bRun, float Dt); void ChaseTo(float Dt, bool bRun); const FEmMove* Pick(float Ds); void BeginMove(const FEmMove* M, bool bChained = false); void Tele(const FEmMove& M, bool bChained); void Rush(float Dt); void TickAttack(float Dt); void AfterAttack(float Dt); void Event(const FEmEvent& E); void Cue(); bool Edge(float L) const; bool Path(const FVector& To); void TickState(float Dt); void AreaHit(const FVector& At, float R, float Dmg, bool bKnock);
	float HoldOf(const FEmMove& M) const; float LagOf(const FEmMove& M) const;
	const FEmMove* Mv = nullptr; const FEmMove* LastMv = nullptr; int32 Win = -1, EvI = 0, ChainN = 0, CueI = -1, Strafe = 1; bool bRec = false, bArcHit = false, bLos = false, bTrail = false, bLured = false; float Cooldown = 0, LosT = 0, CalmT = 0, PathT = 0, D0 = 0, Lead = 0, StunT = 2, GuardFor = 0, WanderT = 5, ScanYaw = 0, NearT = 0; int32 Knocks = 0, Sq = 0; FVector Stim, Dest; TArray<FVector> Way; TMap<int32, float> MvCd; TArray<TPair<float, TFunction<void()>>> Later;
	struct FTele { bool bOn = false, bRun = false; float T = 0, Tt = 0, S = 0, Tr = 0, Sp = 1, T0 = 0, At = 0, U = 0, V = 0; FVector W = FVector::ZeroVector, Pp = FVector::ZeroVector; bool bPp = false; } Te;
};
