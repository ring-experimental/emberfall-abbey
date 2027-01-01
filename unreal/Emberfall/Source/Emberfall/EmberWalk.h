// The walking abbey (docs/WALKING_ABBEY.md): a house on the back of a beast. The floor leans at every step it takes, a lantern of five flames is lent out and won back, and the wax people are not killed but lit.
// One comes here over the frozen sea, once the liner is at peace (-EmWalk begins here at once, with a record of its own). The stone itself never turns: the picture, whatever hangs and the bodies lean instead, and whoever stands is carried to the low side. Places and people: tools/walk.py.
#pragma once
#include "EmberDeep.h"
#include "EmberFoe.h"
#include "EmberWalk.generated.h"

class AEmWalk; struct FMinimalViewInfo;

// the snuffed, the wick-keeper and the chandler: one jointed doll in wax, of three sizes
UCLASS()
class EMBERFALL_API AEmWaxen : public AEmFoe
{
	GENERATED_BODY()
public:
	virtual void Begin(const FEmSpawn& S, const FVector& At) override; virtual void Tick(float Dt) override; virtual void TickState(float Dt) override; virtual void AfterAttack(float Dt) override; virtual void Die(const FEmBlow& B) override; virtual void Rage() override;
	bool Plain() const { return D.Type == TEXT("snuffed"); } void Give(bool bNow); bool bLit = false, bBurn = false; float LitT = 0, See = 0, PotT = 0; int32 No = -1; // No: his number in the plan. bBurn: fire on the head of one who still fights. See: how bright it is now
	TArray<FVector> PackAt; UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Pack; UPROPERTY() TObjectPtr<UStaticMeshComponent> Candle; UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Flame; UPROPERTY() TObjectPtr<UPointLightComponent> Glim;
};

UCLASS()
class EMBERFALL_API AEmWalk : public AEmDeep
{
	GENERATED_BODY()
public:
	AEmWalk(); static bool Asked(); static AEmWalk* On(); static void Prepare(AEmGameMode& G);
	virtual bool CanLeap() const override { return true; } virtual void Dress() override; virtual void Spawn() override; virtual void Offer(FEmOffer Try) override; virtual void Above(float Dt) override; virtual void Frame(float Dt) override; virtual void Do(FName What) override; virtual FName AreaId(const FVector& P) const override; virtual FVector Safe(const FVector& P) const override; virtual void Won(FName Who) override; virtual void Shown(bool b) override; virtual bool LastOn() const override { return Has(TEXT("ember")); }
	// ---- the step: which way the floor falls (-1 west, 1 east) and how far, 0..1
	float Side = 1, K = 0, Clock = 0; int32 Steps = 0, Held = 0, Next_ = 0; static float Way(float Clock); float Amp() const; FQuat Lean(float Share = 1) const; FRotator Look(const FRotator& R) const; float Grip(const AEmFighter* F) const;
	// ---- the lantern
	static constexpr int32 Full = 5; int32 Fuel = Full; float BurstT = 9, LostT = 9; bool Spend_(); void Lose(const TCHAR* Say = nullptr); void Fill_(int32 N); void Burst();
	int32 Bigs() const { return int32(Has(TEXT("big1"))) + Has(TEXT("big2")) + Has(TEXT("big3")); }
private:
	bool Open() const; void Follow(); void Return(); UPROPERTY() TObjectPtr<UStaticMeshComponent> Sheet; bool bLaid = false; // the frozen sea before the beach
	struct FHang { USceneComponent* Pivot = nullptr; UPointLightComponent* L = nullptr; float A = 0, V = 0, Ph = 0, Lag = 1; }; TArray<FHang> Hangs; FHang Own; UStaticMeshComponent* OwnF = nullptr;
	struct FStand { FVector P; bool bLeft = true; UPointLightComponent* L = nullptr; UInstancedStaticMeshComponent* F = nullptr; }; TArray<FStand> Stands;
	struct FFilm { FName Id; FVector P; float W = 3, H = 4; bool bX = false; UStaticMeshComponent* M = nullptr; float Melt = -1; }; TArray<FFilm> Films;
	struct FBig { FName Id; FVector P; UInstancedStaticMeshComponent* F = nullptr; UPointLightComponent* L = nullptr; float See = 0; }; TArray<FBig> Bigs_;
	struct FFolk { FVector P; float Yaw = 0, S = 1; int32 Wake = 0, Pose = 0, I = 0; bool bLit = false; }; TArray<FFolk> Folk;
	struct FSwing { USceneComponent* G = nullptr; FVector P; float L = 8, A = 0, V = 0, Ph = 0, HitT = 0; }; TArray<FSwing> Swings;
	struct FPot { USceneComponent* G = nullptr; UStaticMeshComponent* Pool = nullptr; FVector P; float A = 0, V = 0, Fill = 11, Sl = 0, SlV = 0, Run = -1, Dry_ = 0, Pool_ = 0, PoolT = 9; int32 Dir = 1; bool bDone = true; FVector Land = FVector::ZeroVector; UStaticMeshComponent* Top = nullptr; UStaticMeshComponent* Jet[7] = {}; }; TArray<FPot> Pots; // A, V: how far it leans on its axle and how fast. Fill: the wax stands so many cm under the rim. Sl: the slopping of it. Run: seconds since it began to run over, Dry_: since it stopped
	struct FFlock { FVector Home, P, V; float Ph = 0, Off = 0; int32 Ate = 0, State = 0; TArray<FVector> Lag; }; TArray<FFlock> Flocks;
	void Beat(float Dt); void Swing(FHang& H, float To, float Dt); void Fall(); void Folk_(); void Kid_(float Dt); void Melting(float Dt); void Pendulums(float Dt); void Pots_(float Dt); void Flocks_(float Dt); void Heart_(float Dt); void Down(); void Jump(); void Kindled(int32 I); void Shadow(); void Bosses(); bool Lamp_(const FVector& W, float R, FVector& At) const; bool Outside(const FVector& L) const { return L.Y > 7 - 28 && L.Y < -10 && (L.Z > 83 || L.X > 32.6); }
	UStaticMeshComponent* Thing(const TCHAR* Path, USceneComponent* To, const FVector& L, const FVector& S); UInstancedStaticMeshComponent* Many(const TCHAR* Path, UMaterialInterface* M, bool bShadow, float Cull); UInstancedStaticMeshComponent* Wicks(const FVector& W, float S); FVector Pt(const FEmArr& A, int32 I) const { return At(Num(A, I), Num(A, I + 1), Num(A, I + 2)); }
	UInstancedStaticMeshComponent* Seat[3] = {}; UInstancedStaticMeshComponent* Crowns = nullptr; UInstancedStaticMeshComponent* Tips = nullptr; TArray<UPointLightComponent*> Choir; UInstancedStaticMeshComponent* Wings = nullptr; class UDirectionalLightComponent* Moon = nullptr; UStaticMeshComponent* Sky = nullptr; float SkyT = 0, Dawn = 0, DawnTo = 0;
	UStaticMeshComponent* Kid = nullptr; UStaticMeshComponent* KidF = nullptr; UPointLightComponent* KidL = nullptr; int32 KidAt = -1; float KidT = 0; TArray<FVector> KidP; FVector HeartP, FallP, ChainP; UPROPERTY() TObjectPtr<class AEmBreach> Breach; UPROPERTY() TObjectPtr<class AEmWake> Wake; float HeartT = -1, WonT = 0; UStaticMeshComponent* Ghostly = nullptr; float GhostT = -1; FVector GhostA, GhostB;
	TArray<TWeakObjectPtr<AEmWaxen>> Wax; TWeakObjectPtr<AEmWaxen> Him; float Giving = -1, DryT = 0, Told = 0; FVector Dry = FVector::ZeroVector; TSet<int32> Took;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Ghost; UPROPERTY() TObjectPtr<class AEmFolk> Flier; friend class AEmWaxen;
};
