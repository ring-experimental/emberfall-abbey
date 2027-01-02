// The lava of the crater while a sluice stands open: a liquid that is really computed, and only as long as the film runs.
// Askara's tide in the hall is the same liquid on a coarse grid (BeginTide, Swell): no plates, no skins, few drops, sixty steps a second.
#pragma once
#include "GameFramework/Actor.h"
#include "EmberMelt.generated.h"

class UProceduralMeshComponent; class UTexture2D; class UMaterialInstanceDynamic; class UInstancedStaticMeshComponent; class UStaticMeshComponent; class AEmCradle;

// A height field (shallow water on a staggered grid, after Chentanez and Mueller 2010) carries the body of the lava, its crust and its heat.
// What runs over an edge leaves it as drops with a mass of their own, which clot, fall, and give mass and push back where they land. Plates of crust drift on it as bodies.
UCLASS()
class EMBERFALL_API AEmMelt : public AActor
{
	GENERATED_BODY()
public:
	struct FGob { FVector3f P, V; float R = .1f, Heat = 1, Age = 0, Vol = 0; }; // metres of the place: x, height, z
	struct FSlab { TWeakObjectPtr<UProceduralMeshComponent> C; FVector3f P, V; FVector3f N = FVector3f(0, 1, 0); float Yaw = 0, Spin = 0, R = 1, Under = 0; bool bGone = false; };
	struct FDrain { FVector2f C; float R = 2, Turn = 1; };
	AEmMelt(); static bool Can(int32 Effects);
	void Begin(AEmCradle* Of, double From, double To, double HalfSize, double Radius, double Inner, const TArray<FDrain>& Out);
	void Step(float Dt, double Level); // Level: where the lava should stand on average now
	void BeginTide(AEmCradle* Of, double AtRest, double Level, double Floor, const TArray<FVector2f>& Wells, double Moat); void Swell(float Dt, float Age, bool bFlow); void Push(float X, float Z, float R, float V); float Deep(float X, float Z) const; bool Wet() const { return bWet; }
	float Top(float X, float Z) const; float CostMs = 0, WorstMs = 0, Part[5] = {}; int32 Steps = 0, MostGobs = 0, Shed = 0;
private:
	int32 N = 240, MostG = 6000; bool bTide = false, bWet = false; float Rest = 0, Crest = 0, Dry_ = 0, Acc = 0, Gv = 9.81f, Warm = 1, Stiff = .05f, Hard = 1; TArray<int32> Spring; TArray<float> SpringPh; void Ground(AEmCradle* Of, double From, double To, double Radius, double Inner); void Canvas(AEmCradle* Of); int32 At(int32 I, int32 J) const { return J * N + I; } float Cx(int32 I) const { return (I + .5f) * Dx - Half; }
	float Grab(const TArray<float>& A, float X, float Z) const; void Flow(float Dt); void Carry(float Dt); void Drops(float Dt); void Plates(float Dt); void Film(float Dt); UProceduralMeshComponent* Plate(float R); void Show(); void Spill(const FVector3f& P, const FVector3f& V, float Vol, float Heat);
	TArray<float> B, D, U, W, U1, W1, D1, K, Mx, Mz, Crust, Heat, T0, T1, Zs; TArray<float> Rt, Fm, Hf, H2, D2; TArray<uint8> Hid, Post; TArray<int32> Roof; /* what spans the lava: its top, the film left on it, the heat of that film, and the picture of every thin skin on a ledge; its cells */ TArray<uint8> In; TArray<FVector4f> PixA, PixB; TArray<FGob> Gobs; TArray<FSlab> Slabs; TArray<FDrain> Drains; TArray<float> Suck; float SuckSum = 1;
	float Dx = .1f, Half = 16, Low = 0, Mid = 0, Clock = 0; double Want = 0; FRandomStream Rs; TWeakObjectPtr<AEmCradle> Of_;
	UPROPERTY() TObjectPtr<UProceduralMeshComponent> Sheet; UPROPERTY() TObjectPtr<UTexture2D> TexA; UPROPERTY() TObjectPtr<UTexture2D> TexB; UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Mat; UPROPERTY() TObjectPtr<UProceduralMeshComponent> Skin; UPROPERTY() TObjectPtr<UTexture2D> TexC; UPROPERTY() TObjectPtr<UTexture2D> TexD; UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Mat2; UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Ism;
};
