// Dragons: the young ones of the nest and their mother. The clips of the Mountain Dragon give the movement, a row says when each of their moments comes and what is laid over them; the proxy (EmberAnim.cpp) then sets feet, neck, jaw, throat, tail and wing tips.
#pragma once
#include "EmberFoe.h"
#include "EmberDrake.generated.h"

class AEmCradle; struct FEmDrakeRow { float T = 0; float V[TNum] = {}; }; struct FEmDrakeSeg { float T = 0; FName A, B; TArray<FVector2D> W; }; struct FEmDrakeKeys { bool bSide = false; TArray<FEmDrakeSeg> S; TArray<FEmDrakeRow> K; }; class UNiagaraComponent;
UCLASS()
class EMBERFALL_API AEmDrake : public AEmFoe
{
	GENERATED_BODY()
public:
	virtual void Begin(const FEmSpawn& S, const FVector& At) override; virtual void Tick(float Dt) override; virtual bool Has(FName C) const override; virtual void Play(FName C, float Fade = .14f, float Speed = 1, float From = 0, int32 Loop = -1) override; virtual void Pace(float S) override;
	virtual void TickState(float Dt) override; virtual const FEmMove* Pick(float Ds) override; virtual void BeginMove(const FEmMove* M, bool bChained = false) override; virtual void TickAttack(float Dt) override; virtual void AfterAttack(float Dt) override; virtual void Event(const FEmEvent& E) override; virtual void Cue() override; virtual void Stun() override; virtual void Parried() override; virtual void Rage() override; virtual void Intro(float Du, bool bSeen) override; virtual void Die(const FEmBlow& B) override; virtual EEmHit Hurt(const FEmBlow& B, const FVector& P) override;
	virtual FVector Spot() const override; virtual float Girth() const override { return D.bBoss ? .55f : .3f; } virtual float LookH() const override { return D.bBoss ? Lh : Height * .55f; } virtual FVector Chest(float K = .62f) const override; virtual void Shapes(TArray<FEmShape>& Out) const override; virtual bool Under(const FVector& P, FVector& At) const override;
	bool bLit = false, bShade = false, bBedded = false; float Nap = 0; /* 0 she lies and looks, 1 asleep: lids down, no strength in body, neck, tail and wings */ FVector Head, Mouth; float Side = 1; FVector AimPt; bool bAim = false; TSet<AEmFighter*> Burnt;
	void Pierce() const; /* test: says how much of her wings goes through her legs, measured on the skin itself */ void Pose(float Dt); void Parts(); void Aim(float Dt, float K = 1); void Calm(float Dt); void Flap(bool b, float Sp = 1.5f) { if (b) UpperPlay("FlyStationary", .25f, Sp, 1); else UpperOff(.4f); } void Breathe(float Dt, float K, const FEmMove& M); void Flood(float Dt, float K, const FEmMove& M); void Douse(); void Rings(float Dt); AEmCradle* C() const;
private:
	UPROPERTY() TArray<TObjectPtr<UObject>> Kept;
	void Strike(float Dt); void Embers_(float Dt); void Rake(float Dt); void Finish(); bool Say_(float Dmg, const FVector& Dir, bool bKnock, bool bNoParry); float RowAt(float Tt, int32 I) const; FVector Bone(FName N) const; void Seg(float Fade); void Soles(float Dt);
	const FEmDrakeKeys* Track = nullptr; int32 SegI = -1; FVector G_[14], Tail_[14], SpotV = FVector::ZeroVector, Pv[2]; bool bGeo = false, bPv = false, bSpot = false, bAlt = false; float Prowl = 0, Lh = 1.5f, Fire = 0, F0 = 0, Lt = 0, Gt = 0, Sc = 0, Thud = 0, TailSwing = 0; int32 Fl = -1, SnN = 0; FName Near_; FEmMove RoarMv; bool bUp[4] = {}; float Far = 3, Way_ = 0, Dash = 0, Wd_ = 0, ScT = 0, Fg = 0, Wr = 0, FlVy = 0, FlVp = 0, Spun = 0; FVector Lie_ = FVector::ZeroVector, Wo = FVector::ZeroVector; TArray<int32> Fd; /* the breath on the floor: where it struck, how far it is, its tongues */ TWeakObjectPtr<UNiagaraComponent> Jet; struct FRake { TArray<FVector> L; float T = 0; int32 I = 0; bool bOn = false; TSet<AEmFighter*> Hit; } Rk;
};
