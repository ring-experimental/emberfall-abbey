// The liner Haemuri, adrift in the night: three switchboards that wake her part by part, wet floors that carry the current, a conductor who does not end, a captain who stopped the morning.
#pragma once
#include "EmberDeep.h"
#include "EmberCruise.generated.h"

class UDirectionalLightComponent; class UMaterialParameterCollection;
struct FEmPool { FVector P; float R = 2, Ph = 0; int32 Need = 0, S = 0; TSet<AEmFighter*> Hit; TWeakObjectPtr<UStaticMeshComponent> M; TWeakObjectPtr<UMaterialInstanceDynamic> I; }; // S: 0 quiet, 1 warns, 2 strikes
struct FEmHung { double X = 0, Z = 0; int32 S = 0; float T = 0, Vy = 0, Vz = 0, Fy = 0; TWeakObjectPtr<USceneComponent> G; TWeakObjectPtr<UStaticMeshComponent> Rope[2]; TSet<AEmFighter*> Hit; }; // 0 hangs, 1 creaks, 2 falls, 3 tips over the side, 4 gone
struct FEmSwitch { FName Id; FVector P; double Ax = 0, Az = 0; float Yaw = 0, A = 0, To = 0; double Cam[6] = {}; TWeakObjectPtr<USceneComponent> L; TWeakObjectPtr<UMaterialInstanceDynamic> B; };
struct FEmShut { float H = 3; int32 Need = 0; TWeakObjectPtr<UMaterialInstanceDynamic> L[2]; }; // what a shutter has beyond a gate
struct FEmShipLamp { int32 I = 0; bool bPost = false, bWork = false; int32 L = -1; TWeakObjectPtr<UMaterialInstanceDynamic> M; };
struct FEmArc { FVector A, B; float T = 0, Dmg = 0; bool bSky = false, bDead = false; TWeakObjectPtr<AEmFoe> By; TSet<AEmFighter*> Hit; };
struct FEmBolt { FVector A, B; float W = .1f, L = 1, Jag = .2f, Step = .4f, Life = 0, Age = 0; bool bFlat = false; uint32 Seed = 0; }; // Life 0: for this picture only

UCLASS()
class EMBERFALL_API AEmCruise : public AEmDeep
{
	GENERATED_BODY()
	friend class AEmHaro; // the captain calls on her lightning and her sky
public:
	AEmCruise(); virtual bool CanLeap() const override { return true; } virtual void Dress() override; virtual void Spawn() override; virtual void Offer(FEmOffer Try) override; virtual void Frame(float Dt) override; virtual void Above(float Dt) override; virtual void Do(FName What) override; virtual bool Act(FName What, AEmFoe* E, const FVector& At, float R) override; virtual void Won(FName Who) override; virtual void OnRouse(AEmFoe* E) override; virtual FName AreaId(const FVector& W) const override; virtual FVector Safe(const FVector& W) const override; virtual bool Bad(const FVector& W) const override; virtual bool Refuge(FVector& W) const override; virtual void Shown(bool b) override; virtual void MoveGate(FEmGate& Q) override;
private:
	// ---- the ship (EmberCruise.cpp)
	bool Open() const; bool Dawn() const; int32 Power() const; static bool Inside(double X, double Z) { return X > -106 && X < -38 && FMath::Abs(Z) < 20.9; } bool Outdoors(const FVector& L) const; void Set(FName N, float V); void Wake(int32 K); void Weather(); void Recall(); void Breaks(); void Row(); void Ashore(); void Pull(int32 I); void Stairs(); void Morning(); void Shut(const TSharedPtr<FJsonObject>& O); void Sink(float Dt);
	UPROPERTY() TObjectPtr<UDirectionalLightComponent> Moon; UPROPERTY() TObjectPtr<UStaticMeshComponent> Sky; UPROPERTY() TObjectPtr<UStaticMeshComponent> Skiff; UPROPERTY() TObjectPtr<UBoxComponent> SkiffS; UPROPERTY() TObjectPtr<UMaterialParameterCollection> Mpc; TArray<FEmShut> Shuts; TArray<FEmSwitch> Boards; TArray<FEmShipLamp> Ship; float InnK = 0, Inn = 0, InnT = 0, Rum = 14, Grave = 0, FogWas = -1, SkyT = -1; bool bSunk = false, bSafe = false, bNight = false; FVector SafeP = FVector::ZeroVector;
	// ---- lightning: ribbons that face the eye, with forks and a glow round them, torn anew at every beat
	void Line(const FVector& A, const FVector& B, float W, float L, float Jag, float Step, bool bFlat = false, float Life = 0); void Flush(float Dt); void Splash(const FVector& W, float R, int32 N); virtual void Quality(int32 N) override { bRich = N > 0; } TArray<FEmBolt> Bolts; UPROPERTY() TObjectPtr<class UProceduralMeshComponent> BoltM; UPROPERTY() TObjectPtr<UStaticMeshComponent> Deck_; UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> DeckI; int32 BoltCap = 0, BeatN = 0, LineN = 0; float BeatT = 0, DeckK = 0, DeckF = 0, DeckW = 0; bool bBeat = false, bRich = true; FVector Eye_ = FVector::ZeroVector;
	// ---- what hurts aboard, and who (EmberCruiseFolk.cpp)
	void Laid(); void Still_(); void Traps(float Dt); void Creak(int32 I); void Drop(); bool Shocked(AEmFighter* E, double Y) const; bool Shock(AEmFighter* E, float Dmg, const FVector& Dir, const FVector& From); void Folk(float Dt); void Arcs(float Dt); void Surge(float Dt); void Wheel(float Dt); void Lash(const FVector& O, float Yaw, float Len, float Dmg, AEmFoe* By); void Strike(FVector W, float Dmg, AEmFoe* By, float Wait); bool Dry(double X, double Z, double R) const; void Fence();
	TArray<FEmPool> Pools; TArray<FEmHung> Hung; TWeakObjectPtr<USceneComponent> Chand; TWeakObjectPtr<UStaticMeshComponent> ChandC; int32 ChS = 0; float ChT = 0, ChV = 0; TArray<FEmArc> Arc; float SurgeT = -1, WheelT = -9, WheelA = 0, WheelD = 1, WheelCd = 0; bool bSurgeHit = false; TWeakObjectPtr<AEmFoe> SurgeE, WheelE; TMap<AEmFoe*, float> Back; bool bDropped = false;
};
