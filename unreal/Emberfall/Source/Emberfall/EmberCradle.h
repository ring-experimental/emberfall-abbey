// The cradle of fire inside the mountain: lava at four heights, holes that lift and burn, crusts that carry one for a moment, and who guards the sluices.
#pragma once
#include "EmberDeep.h"
#include "EmberCradle.generated.h"

class UPointLightComponent; class UMaterialParameterCollection; class UNavModifierComponent; class UCapsuleComponent; class AEmDrake; class AEmMelt;
inline constexpr double EmLV[] = { 26.2, 17.2, 8.2, -3.9 }; // where the lava stands, sluice by sluice
struct FEmPlume { TWeakObjectPtr<UStaticMeshComponent> C; TWeakObjectPtr<UMaterialInstanceDynamic> M; FVector P, Ax; float Wd = 1; bool bFire = false, bBusy = false; }; // a strip that turns its broad side to the eye; P in the world, Ax its length and way
struct FEmDisc { double X = 0, Z = 0, R = 1, Y = 0; bool bOn = false; TWeakObjectPtr<UStaticMeshComponent> S; };
struct FEmCrust { int32 K = 0; double X = 0, Z = 0, R = 1; float T = -1, Ph = 0; FEmDisc D; TWeakObjectPtr<UStaticMeshComponent> M; TWeakObjectPtr<UMaterialInstanceDynamic> I; };
enum class EVent : uint8 { Turn, White, Arena };
struct FEmVent { TArray<int32> Sides;  FName Id; double X = 0, Y = 0, Z = 0, R = 1, H = 5; EVent Kind = EVent::Turn; TArray<int32> Lv; float Ph = 0, On = 0, Sn = 0, Soft = 0; int32 S = 0, W = -1, F = -1; TSet<AEmFighter*> Hit; }; // S: 0 rest, 1 white, 2 warns, 3 burns
struct FEmSheet { int32 K = 0; bool bDisc = true; TWeakObjectPtr<UStaticMeshComponent> C; };
struct FEmFall { TArray<int32> Lv; FVector2D Foot = FVector2D::ZeroVector; TWeakObjectPtr<UStaticMeshComponent> C[4]; };
struct FEmWheel { FName Id; FVector P; float Yaw = 0, A = 0, To = 0; TWeakObjectPtr<USceneComponent> G; };
struct FEmJet { double Z = 0, Y = 0, X0 = 0, X1 = 1; float T = 3, On = 1, Ph = 0; int32 S = 0, P = -1; TSet<AEmFighter*> Hit; };
struct FEmTooth { FVector P; double Top = 0; int32 S = 0; float T = 0, V = 0; TWeakObjectPtr<UStaticMeshComponent> M; TSet<AEmFighter*> Hit; }; // 0 hangs, 1 cracks, 2 falls, 3 gone
struct FEmCast { FVector P; bool bWhole = true; TWeakObjectPtr<AEmFolk> A; TWeakObjectPtr<UCapsuleComponent> C; };
struct FEmGlass { FName Id; FVector P; float Yaw = 0, Back = 0; bool bWhole = true; TWeakObjectPtr<UStaticMeshComponent> M; TWeakObjectPtr<UBoxComponent> B; };
struct FEmKin { float Fuse = 0, Dead = -1, Back = 0, Lure = 0, Burnt = 0, Dip = -1, Again = 0, Bury = 0, Ph = 0; bool bPop = false, bTold = false, bCue = false, bHot = false; int32 Pose = 0; };
struct FEmLane { FVector P; float Yaw = 0, S = 0, Len = 9, Dmg = 1; int32 N = 0; bool bDead = false; TWeakObjectPtr<AEmFoe> By; TSet<AEmFighter*> Hit; };
struct FEmLob { FVector From, V; float T = 0, End = 1; TWeakObjectPtr<AEmFoe> By; TWeakObjectPtr<UStaticMeshComponent> M; TWeakObjectPtr<UPointLightComponent> L; };
struct FEmBurn { FVector P; float T = 2.5f, N = 0, R = 1.35f; };

UCLASS()
class EMBERFALL_API AEmCradle : public AEmDeep
{
	GENERATED_BODY()
public:
	AEmCradle(); virtual bool Refuge(FVector& W) const override; virtual bool Bad(const FVector& W) const override { const FVector L = Here(W); const double H = LavaAt(L.X, L.Z); return H > -90 && L.Y > H - 1 && L.Y < H + 1.2; } virtual bool CanLeap() const override { return true; } virtual void Dress() override; virtual void Spawn() override; virtual void Offer(FEmOffer Try) override; virtual void Frame(float Dt) override; virtual void Above(float Dt) override; virtual void Do(FName What) override; virtual bool Act(FName What, AEmFoe* E, const FVector& At, float R) override; virtual void Won(FName Who) override; virtual void OnRouse(AEmFoe* E) override; virtual FName AreaId(const FVector& W) const override; virtual FVector Safe(const FVector& W) const override; virtual bool LastOn() const override { return Has(TEXT("ember")); }
	// ---- for the dragons (EmberDrake.cpp)
	int32 Plume(const FVector& W, const FVector& Ax, float Wd, float Seed, bool bFire); void ShowPlume(int32 I, float K); int32 Flame(); TArray<FEmPlume> Pl; void Lay(AEmFoe* E, float Dt); bool Smite(AEmFighter* E, float Dmg, const FVector& Dir, const FVector& From, bool bKnock, bool bFire) { return HurtBy(E, Dmg, Dir, From, bKnock, bFire); } TArray<AEmFighter*> Near(const FVector& W, float R) const { return Bodies(W, R); } FVector Plan(double X, double Y_, double Z) const { return At(X, Y_, Z); } double LavaAt(double X, double Z) const; float Tide = 0; int32 Sunk() const { return Has(TEXT("w3")) ? 3 : Has(TEXT("w2")) ? 2 : Has(TEXT("w1")) ? 1 : 0; }
private:
	// ---- the mountain (EmberCradle.cpp)
	virtual void Quality(int32 N) override; void Spatter(const FVector& W, float S); bool bFine = false; float SpatT = 0, FootT = 0; bool Open() const; bool InLava(int32 K, double X, double Z) const; void Level(int32 K); void Sheets(); void Ways(); void Sink(int32 K, float Dur); void Set(FName N, float V); void Breath(float Dt); void Vents(float Dt); void Vent(FEmVent& V, float Dt); bool Up(double X, double Y, double Z, double R, double H, float Soft, bool bFlue, float Sp, float Dt); void Touch(AEmFighter* A, double Y); FEmDisc Disc(double X, double Z, double R, double Y); void Put(FEmDisc& D, bool bNow); bool Onto(const FEmDisc& D) const; void Recall(); void Breaks(); void Down(); void Ascend(); void Drain(int32 I); void Turn(); void Douse(); void Dousing(float Dt); void Ember(); void Boom(const FVector& W, float K); void Spit(const FVector& W, int32 N, float V = 1); void Steam(const FVector& W, const FVector& V, float S, float Life, float A = .2f);
	int32 K = 0; double Y = 26.2, Y0 = 0, Y1 = 0; float SinkT = -1, SinkD = 6, Hot = 0, Cd = 0, Grave = -1, WhiteT = 12, Nave = 0, Rum = 18, Bub = 1, SoftT = 0, DouseT = -1, HotK = 0, RaftT = 0, FlueK = 0; int32 LastA = -1; bool bLift = false, bWasLift = false, bBars = true, bSunk = false; double TideY = -9; FVector SafeP = FVector::ZeroVector; bool bSafe = false;
	TArray<FEmVent> V; TArray<FEmCrust> Cr; FEmCrust Isle, Raft; TArray<FEmSheet> Sh; TArray<FEmFall> Fa; TArray<FVector> Pools; TArray<FEmWheel> Wh; TArray<int32> FlueP; TArray<TWeakObjectPtr<UStaticMeshComponent>> Bars, Chain_; TArray<TWeakObjectPtr<UBoxComponent>> BarS; TWeakObjectPtr<USceneComponent> Trough; TWeakObjectPtr<UStaticMeshComponent> Span, SpanHot, TideM, FallHot; TWeakObjectPtr<UMaterialInstanceDynamic> SpanI; TWeakObjectPtr<UBoxComponent> SpanS, CrustS; TArray<TPair<int32, TWeakObjectPtr<UPointLightComponent>>> Red; TArray<TPair<int32, TWeakObjectPtr<UNavModifierComponent>>> Off;
	UPROPERTY() TObjectPtr<UMaterialParameterCollection> Mpc; TWeakObjectPtr<UStaticMeshComponent> CrackM; int32 CrackL = -1;
	TWeakObjectPtr<AEmMelt> Melt, Flood; float FloodT = -1, EbbT = -1, HotEbb = 0; void Brim(); void Flows(float Dt); /* her tide as a liquid: made while she wakes */ void Pour(int32 N, float Dur); void Dam(); // the liquid of the film (EmberMelt.cpp)
	// ---- what hurts (EmberCradleFolk.cpp)
	void Traps(float Dt); void Unwall(); TArray<FEmJet> Jets; TArray<FEmTooth> Teeth; TWeakObjectPtr<UStaticMeshComponent> Rock, RockPlate, WallM; TWeakObjectPtr<UBoxComponent> WallS; int32 RockS = 0, RockI = 0; float RockT = 0, RockV = 0, RockVy = 0, RockSn = 0; FVector2D RockD = FVector2D(1, 0); TArray<FVector2D> RockWay; TSet<AEmFighter*> RockHit; void Laid();
	// ---- who lives here
	void One(const FEmArr& A); int32 Need(const FEmArr& A) const; void Drained(int32 N); void Folk(float Dt); void Shatter(FEmGlass& Q, bool bEarly); void Hatch(bool bEarly); void Crumble(int32 I); void Pop(AEmFoe* E); void Lob(AEmFoe* E); void Lanes(float Dt); void Lobs(float Dt); void Lurk(AEmFoe* E, FEmKin& Q, float Dt, bool bLive); void Dip(AEmFoe* E, FEmKin& Q, float Dt); void Tides(float Dt); void Boss(FName Who); TMap<AEmFoe*, FEmKin> Kin; TArray<FEmCast> Casts; TArray<FEmGlass> Glass; TArray<FEmLane> Lane; TArray<FEmLob> Lobbed; TArray<FEmBurn> Burn; TArray<TWeakObjectPtr<UStaticMeshComponent>> Eggs; TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> EggI; TArray<FVector4> Posts; float EggT = 0; bool bEgg = true; struct FVeil { FName Who; TWeakObjectPtr<UStaticMeshComponent> C; TWeakObjectPtr<UMaterialInstanceDynamic> M; TWeakObjectPtr<UBoxComponent> S; float K = 0; }; TArray<FVeil> Veil; void Shades(float Dt); TWeakObjectPtr<AEmDrake> Shade, Quiet; int32 ShS = 0; float ShT = 3, ShX = 0; bool bShCue = false; TSet<AEmFighter*> ShHit; void Bed(bool bCold);
};
