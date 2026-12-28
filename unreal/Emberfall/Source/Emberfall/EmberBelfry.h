// The sunken belfry under the choir: five floors around one shaft, bells that answer, a floor that burns.
#pragma once
#include "EmberDeep.h"
#include "EmberBelfry.generated.h"

struct FEmBell { FName Id; FVector P; float H = 4, R = 1, T = 99, A = 0; TWeakObjectPtr<USceneComponent> G, Sw; };
struct FEmSlab { FName Id; double X0 = 0, X1 = 1, Z0 = 0, Z1 = 1, Y = 0; int32 State = 0; float T = 0; TWeakObjectPtr<UBoxComponent> S; TArray<TWeakObjectPtr<UStaticMeshComponent>> P; TArray<FVector> O, W; TArray<float> V; }; // 0 whole, 1 trembling, 2 falling, 3 gone
struct FEmNiche { FName Id; FVector P; bool bX = false, bShut = true; int32 S = 1; TWeakObjectPtr<UStaticMeshComponent> M; TWeakObjectPtr<UBoxComponent> B; };
struct FEmArrow { bool bOn = false, bStuck = false; float T = 0; FVector P; TSet<AEmFighter*> Hit; TWeakObjectPtr<UStaticMeshComponent> M; };
struct FEmPlate { FVector P, From, Dir; float W = 1, T = 0; bool bX = false; int32 S = 0; TWeakObjectPtr<UStaticMeshComponent> Top; FEmArrow A[3]; };
struct FEmSpike { FVector P; float Hx = 1, Hz = 1, T = 0; int32 S = 0; TWeakObjectPtr<UStaticMeshComponent> M; TSet<AEmFighter*> Hit; };
struct FEmCage { FName Id; double X = 0, Z = 0, Top = 0; float A = 0, Amp = 0, Ph = 0, T = 0; bool bFull = false; int32 S = 0; TWeakObjectPtr<USceneComponent> G; TWeakObjectPtr<AEmFoe> E; }; // 0 waits, 1 drops, 2 empty
struct FEmPend { FVector P; float Ph = 0, L = 5.5f, T = 3.4f, A = .72f, Cd = 0, Sg = 0; TWeakObjectPtr<USceneComponent> G; };
struct FEmPlinth { double X = 0, Z = 0; TWeakObjectPtr<UStaticMeshComponent> M; TWeakObjectPtr<UBoxComponent> S; };
struct FEmOrb { FVector P, D; TWeakObjectPtr<AEmFoe> By; bool bBack = false, bCued = false, bPast = false; float T = 0, Sp = 11; TWeakObjectPtr<UPointLightComponent> L; TWeakObjectPtr<UStaticMeshComponent> M; };
struct FEmSurge { FVector C; float R = .3f, D = 1, Max = 13; bool bHit = false; int32 I = 0; TWeakObjectPtr<AEmFoe> By; };

UCLASS()
class EMBERFALL_API AEmBelfry : public AEmDeep
{
	GENERATED_BODY()
public:
	AEmBelfry(); virtual bool CanLeap() const override { return Has(TEXT("small")); } virtual void Dress() override; virtual void Spawn() override; virtual void Offer(FEmOffer Try) override; virtual void Frame(float Dt) override; virtual void Above(float Dt) override; virtual void Do(FName What) override; virtual bool Act(FName What, AEmFoe* E, const FVector& At, float R) override; virtual void Won(FName Who) override; virtual void OnRouse(AEmFoe* E) override; virtual FName AreaId(const FVector& P) const override; virtual bool Wet(const FVector& P) const override; virtual void Wade(AEmFighter* F, float V) override;
private:
	void Recall(); void Breaks(); void MoveLift(); void Burst(FName Id, bool bEarly); void Unwall(FName Id); void Bite(bool bStruck); void Ring(FName Id); void Fall(); void Falling(float Dt); void Climb(bool bUp); void Descend(); void Ascend(); void Ripple(const FVector& W, float S); void Splash(const FVector& W, float K); void Spray(const FVector& W, int32 N); int32 Rung() const;
	FEmSlab MakeSlab(FName Id, const TArray<double>& R, double Y, int32 Nx, int32 Nz, float H, const TCHAR* Kit); void ShowSlab(FEmSlab& S, bool bOn); void DropSlab(FEmSlab& S); void TickSlab(FEmSlab& S, float Dt); void Traps(float Dt); void Rite(float Dt); void Orb(AEmFoe* E); void Toll(AEmFoe* E, const FVector& At); void Sea(AEmFoe* E); void Boom(const FVector& W); void Clear();
	TArray<FEmBell> Bells; TArray<FEmSlab> Crumble; FEmSlab Bridge; TArray<FEmNiche> Niches, Lies; TArray<FEmPlate> Plates; TArray<FEmSpike> Spikes; TArray<FEmCage> Cages; TArray<FEmPend> Pend; TArray<FEmPlinth> Plinths; TArray<FEmOrb> Orbs; TArray<FEmSurge> Surges; TArray<TWeakObjectPtr<UBoxComponent>> LidS; TArray<TWeakObjectPtr<AEmFoe>> Wet_; TMap<AEmFoe*, float> Back;
	TWeakObjectPtr<USceneComponent> Great, Lift, Levers[2]; TWeakObjectPtr<UStaticMeshComponent> GreatC, Lid, Water, Guard, WireM, Sheet, Crown; TWeakObjectPtr<UBoxComponent> GreatS, LiftS, GuardS; UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> SurgeM; UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> SurgeI; UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> WaterI; UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> SheetI; UPROPERTY() TObjectPtr<UPointLightComponent> WellL; UPROPERTY() TArray<TObjectPtr<UPrimitiveComponent>> Well;
	float Level = 12.5f, LiftY = 12.6f, LiftTo = 12.6f, LiftSn = 0, GuardK = 0, SeaT = -1, FallT = -1, FallV = 0, Dist = 25, SplashT = 0, WirePx = 0; int32 FallS = 0, RipI = 0, Mim = -1; bool bWire = true, bSeaHit = false, bSeaCue = false, bWellUp = false; TWeakObjectPtr<AEmFoe> SeaE; FTransform MimAt; TWeakObjectPtr<AEmFoe> MimE;
};
