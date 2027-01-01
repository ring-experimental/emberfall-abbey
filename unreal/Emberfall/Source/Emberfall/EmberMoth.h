// The moth that eats light (a trial, reached with -EmMoth): white and hardly to be seen in the dark, a stained-glass window as long as fire falls on her.
// Fire is what the pilgrim has already: the flame miracle, a blessed or glowing blade, the nova - and six fire bowls on the plinths of Odran's hall, which draw her on and which she drinks empty.
#pragma once
#include "EmberFoe.h"
#include "EmberPilgrim.h"
#include "EmberMoth.generated.h"

class UPointLightComponent; class UInstancedStaticMeshComponent;
struct FEmBowl { FVector P; float Fuel = 0, Ash = 0, Ph = 0, See = 0; TWeakObjectPtr<UPointLightComponent> L; TWeakObjectPtr<UNiagaraComponent> F; bool bOn = false, bWhole = true; /* a broken one is never lit again */ bool Burns() const { return Fuel > .12f; } };

UCLASS()
class EMBERFALL_API AEmBowls : public AActor // the six bowls: they stay when she is gone
{
	GENERATED_BODY()
public:
	AEmBowls(); virtual void Tick(float Dt) override; void Lay(); bool Light(int32 I, bool bQuiet = false); void Eat(int32 I, float K); void Out(int32 I); int32 Nearest(const FVector& W, bool bBurning) const; static int32 Few(FName Diff); TArray<FEmBowl> B; TWeakObjectPtr<class AEmMoth> M;
};

UCLASS()
class EMBERFALL_API AEmSwarm : public AActor // what becomes of her: she comes undone into small moths, they wind upwards about the place where she was, spread through the hall and are gone. It clears itself away
{
	GENERATED_BODY()
public:
	AEmSwarm(); virtual void Tick(float Dt) override; void Rise(class AEmMoth* M, const TArray<FVector>& With); static constexpr float Total = 16.5f;
private:
	struct FOne { FVector P, V; float Born, End, F, Q, H, R, Ph, S, Fl; uint8 Part; bool bStay, bOut; }; TArray<FOne> A; TArray<FTransform> X[2]; int32 N0 = 0, Most = 0; float T = 0, Cost = 0; FVector C = FVector::ZeroVector, Mid = FVector::ZeroVector; TWeakObjectPtr<class AEmMoth> Of;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> White; UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Glass;
};

UCLASS()
class EMBERFALL_API AEmMoth : public AEmFoe
{
	GENERATED_BODY()
public:
	AEmMoth(); static bool Asked(); static void Prepare(AEmGameMode& G); static void Put(AEmGameMode& G); static void Offer(AEmGameMode& G, TFunctionRef<void(const FVector&, float, const FString&, TFunction<void()>)> Try); static void Bot(AEmGameMode& G, float T, TFunctionRef<void(EKey)> Press, TFunctionRef<void(const FVector&, float)> Stick); // the way in: a record that is never written, her hall, what E does there
	virtual void Begin(const FEmSpawn& S, const FVector& At) override; virtual void Tick(float Dt) override; virtual void TickState(float Dt) override; virtual const FEmMove* Pick(float Ds) override; virtual void BeginMove(const FEmMove* M, bool bChained = false) override; virtual void TickAttack(float Dt) override; virtual void AfterAttack(float Dt) override {} virtual void Cue() override; virtual void Stun() override; virtual void Parried() override; virtual void Rage() override; virtual void Intro(float Du, bool bSeen) override; virtual void Die(const FEmBlow& B) override; virtual EEmHit Hurt(const FEmBlow& B, const FVector& P) override; virtual void EndPlay(const EEndPlayReason::Type R) override;
	virtual FVector Chest(float K = .62f) const override; virtual float Girth() const override { return .5f; } virtual float LookH() const override { return Height * .52f; } virtual void Shapes(TArray<FEmShape>& Out) const override; virtual bool Under(const FVector& P, FVector& At) const override;
	void Bared(float S); bool Bare() const { return BareT > 0; } FVector Leaves(int32 Part, float F, float Q) const; float Un = 0; /* how far she has come undone */ float Wake_ = 0; // how much longer the fire holds on her; how far the glass has woken
private:
	struct FHabit { float Fire, See, Drink, Ash; bool bLose; float Fear; }; const FHabit& Habit() const; FVector Bone(FName N, const FVector& Off = FVector::ZeroVector) const; bool Say_(float Dmg, const FVector& Dir, bool bKnock); void Fly(const FVector& To, float Sp, float Acc, float Dt); void Hover(float H, float K = 3.2f) { AltTo = H; AltK = K; } float Fear_() const; FVector Skirt(const FVector& W, float K) const; void Startle(int32 I); void Tally(float Dt); void Finish(); void Drink(float Dt); void Leave(); void Look(float Dt); void Flock(float Dt); void Dim(float Dt); void Powder(int32 N, const FVector& P, float K); void Shards(const FVector& P, const FVector& D, int32 N); void Say(FName Id, const TCHAR* S);
	FVector Mid = FVector::ZeroVector, V = FVector::ZeroVector, From = FVector::ZeroVector, Aim = FVector::ZeroVector, SeenAt = FVector::ZeroVector, Pv = FVector::ZeroVector; float Alt = 0, AltTo = 0, AltK = 3, BareT = 0, SeeK = 0, Side = 1, SideT = 3, DrinkT = 4, DrunkHp = 0, WantT = 0, BeatT = 0, DimT = 0, Late = 1, PowT = 0, Fell_ = 0, Shy = 0, Twist = 0; int32 Bowl = -1, Nc = 0; const FEmMove* Want = nullptr; FEmMove Sip; float Over = 0, Sum[7] = {}; int32 But = -1, Sips = 0, Lits = 0; friend class AEmBowls; bool bIntro = false, bSeenIntro = false, bAsked = false; TSet<FName> Told; TArray<float> Lamp0;
	UPROPERTY() TObjectPtr<UPointLightComponent> Lt; UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Ism; struct FLing { FVector P, V; float R, H, Ph, Sp, S; }; TArray<FLing> Lings;
};
