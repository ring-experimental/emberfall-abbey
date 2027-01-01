// The places below and beyond the abbey: what they have in common. Each one is an actor that stands at its own spot in the world, holds what its plan lists (Data/<key>.json)
// and brings its stone (Maps/<Key>) in when somebody first goes there. Only one place is ever lived in: the abbey, or one of these.
#pragma once
#include "GameFramework/Actor.h"
#include "EmberData.h"
#include "EmberDeep.generated.h"


class AEmGameMode; class AEmFoe; class AEmFighter; class AEmPilgrim; class UBoxComponent; class UStaticMeshComponent; class UStaticMesh; class UPointLightComponent; class UInstancedStaticMeshComponent; class UMaterialInstanceDynamic; class FJsonObject; class FJsonValue;
typedef TArray<TSharedPtr<FJsonValue>> FEmArr;
struct FEmGate { FName Id; FString Name, Why; FVector C; bool bX = false, bBars = false; int32 Side = 0; float K = 0; int32 Want = 0; TWeakObjectPtr<USceneComponent> L, R, Bar, Bolt; TWeakObjectPtr<UBoxComponent> Wall; };
struct FEmLamp { FVector P; FLinearColor C; float I = 10, R = 9, Ph = 0; bool bBig = false; TWeakObjectPtr<UPointLightComponent> L; float Wave = 1; }; // Wave: how much its flame wavers
struct FEmLoot { FName Id, Kind, Item; int32 N = 1; FVector P; TWeakObjectPtr<USceneComponent> M; };
struct FEmBreak { FVector P, H; TFunction<void()> F; }; // metres of the place, y up like the plan
struct FEmWord { FVector P; FString N, T; };
struct FEmThrow { float S = .2f, R = .4f, Out = 2, Up = 1.5f, F = 0, Life = 5; FVector2D Dir = FVector2D::ZeroVector; };
struct FEmStone { FVector P, V, S; FRotator A, W; float F = 0, T = 0, L = 5; int32 Kind = 0; };
struct FEmAir { FLinearColor Fog = FLinearColor(.02f, .03f, .045f), Sky = FLinearColor(.5f, .65f, 1); float Density = .02f, Falloff = .02f, SkyI = .2f, Bias = .6f, Min = -3.2f, Max = 1.2f, Sat = .94f, Ext = 1.2f, Fill = 3.6f; bool bSun = false; };
typedef TFunctionRef<void(const FVector&, float, const FString&, TFunction<void()>)> FEmOffer; // where, how close, what it says, what it does

UCLASS(Abstract)
class EMBERFALL_API AEmDeep : public AActor
{
	GENERATED_BODY()
public:
	AEmDeep(); virtual void Tick(float Dt) override;
	void Begin(); virtual void Load(); void Veiled(bool b); void Show(bool bOn); // read the plan and light no fire yet; bring the stone in; be the place one is in
	virtual bool CanLeap() const { return false; } virtual void Dress() {} virtual void Spawn() {} virtual void Offer(FEmOffer Try) {} virtual void Frame(float Dt) {} virtual void Above(float Dt) {} virtual void Do(FName What) {} virtual bool Act(FName What, AEmFoe* E, const FVector& At, float R) { return false; } virtual void Won(FName Who) {} virtual void OnRouse(AEmFoe* E) {} virtual FName AreaId(const FVector& P) const { return NAME_None; } virtual FVector Safe(const FVector& P) const { return P; } virtual bool Wet(const FVector& P) const { return false; } virtual void Wade(AEmFighter* F, float V) {} virtual bool LastOn() const; virtual void Shown(bool b) {} virtual void Quality(int32 N) {} /* 0..2: how much the effects may cost */
	const FEmBoss* Master(FName W) const { for (const auto& B : Lesser) if (B.At.Type == W) return &B; return &BossDef; }
	virtual bool Bad(const FVector& W) const { return false; } virtual bool Refuge(FVector& W) const { return false; } // nobody should set his foot there; where one is safe now, if the ground is not
	void Common(FEmOffer Try); void Struck(const FVector& P);
	FName Key; FString Pre, ShrineKey; float Ox = 0; FName Last; bool bOn = false, bLoaded = false; FEmAir Air; TArray<FName> Shrines; FEmBoss BossDef; TArray<FEmBoss> Lesser; TArray<const TCHAR*> StoneN = { TEXT("rubble"), TEXT("rubble_plaster") };
	AEmGameMode* G() const; AEmPilgrim* P() const; bool Has(const TCHAR* Id) const; bool Has(FName Id) const { return Has(*Id.ToString()); } void Mark(const FString& Id);
	FVector At(double X, double Y, double Z) const { return EmAt(X + Ox, Y, Z); } FVector Here(const FVector& W) const { return FVector(W.X / 100 - Ox, W.Z / 100, W.Y / 100); } // plan <-> world
	void ToSpot(double X, double Y, double Z, float Yaw);
protected:
	friend class AEmGameMode; friend class AEmCradle; friend class AEmMoth;
	TSharedPtr<FJsonObject> J; const FEmArr& List(const TCHAR* K) const; static double Num(const FEmArr& A, int32 I, double Else = 0); static FString Text(const FEmArr& A, int32 I); static const FEmArr& Arr(const TSharedPtr<FJsonValue>& V); TArray<double> Nums(const TSharedPtr<FJsonObject>& O, const TCHAR* K) const;
	USceneComponent* Group(const FVector& W, float Yaw = 0, USceneComponent* To = nullptr); UStaticMeshComponent* Piece(const TCHAR* Name, USceneComponent* To, const FVector& L = FVector::ZeroVector, const FQuat& Q = FQuat::Identity, float S = 1); static UStaticMesh* Kit(const FString& Name); static UStaticMesh* Asset(const FString& Path);
	UBoxComponent* Box(double X0, double X1, double Z0, double Z1, double Y0, double Y1, USceneComponent* To = nullptr); void On(UBoxComponent* B, bool bOn) const; class UCapsuleComponent* Post(const FVector& W, float R, float H);
	void Furnish(const TCHAR* ShrineAt, const TCHAR* DressKey, const TCHAR* ChestKey); void Prop(const FString& N, const FTransform& T, int32 Variant = 0); void Lamp(const FVector& W, const FLinearColor& C, float I, float R, bool bBig = false); void Flames(const TArray<FVector4>& L, bool bBlue); void Doors(); void Words(); void Chests_(const TCHAR* K); class AEmFolk* Dead(FName Char, const FVector& W, float Yaw, FName Clip, float From, const FLinearColor& Tint, const FString& Weapon = FString()); void Reveal(); void ShowLoot();
	void ThrowStones(const FVector& W, int32 N, const FEmThrow& O, int32 Kind = 0); AEmFoe* Foe(const FEmArr& A); void Cold(const FVector& W, float S = 1); void PlaySnd(const TCHAR* N, const FVector& W, float Vol = 1, float Rate = 1, float Ref = 6); bool HurtBy(AEmFighter* E, float Dmg, const FVector& Dir, const FVector& From, bool bKnock = false, bool bFire = false); TArray<AEmFighter*> Bodies(const FVector& W, float R) const; virtual void MoveGate(FEmGate& Q);
	TArray<FEmGate> Gates; TArray<FEmLamp> Lamps; TArray<FEmLoot> Loot; TArray<FEmBreak> Brk; TArray<FEmWord> Words_; TArray<FEmStone> Stones; TMap<FName, TWeakObjectPtr<AEmFoe>> By; float LampT = 0, T = 0; bool bShown = false; TMap<FString, TArray<FTransform>> Heap;
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> StoneM; UPROPERTY() TArray<TObjectPtr<class AEmFolk>> Still; UPROPERTY() TObjectPtr<class UPostProcessComponent> Eye; UPROPERTY() TObjectPtr<UPointLightComponent> Fill; UPROPERTY() TObjectPtr<class ULevelStreamingDynamic> Stone; UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> FirePits;
};
// a turn about the plan's own axes (x, y up, z), as the browser game counts them
inline FQuat EmRot(float X, float Y, float Z) { return FQuat(FVector(1, 0, 0), -X) * FQuat(FVector(0, 0, 1), -Y) * FQuat(FVector(0, 1, 0), -Z); }
