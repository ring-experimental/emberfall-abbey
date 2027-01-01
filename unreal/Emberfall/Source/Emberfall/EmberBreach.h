// The floor of the bell chamber in the walking abbey and the bell that goes through it. Until then the bell hangs over the middle on its chains; then the chains part, it falls as a heavy body falls, the paving bursts under it
// and everything - stone, bell, and he who steps over the rim - drops down one shaft and comes out of the ceiling of the ribs. The two ends of the shaft lie far apart in the world; what passes its middle is carried over with its speed.
#pragma once
#include "GameFramework/Actor.h"
#include "EmberBreach.generated.h"

class UProceduralMeshComponent; class UStaticMeshComponent; class UPointLightComponent; class AEmGameMode; class AEmPilgrim;

UCLASS()
class EMBERFALL_API AEmBreach : public AActor
{
	GENERATED_BODY()
public:
	AEmBreach(); void Lay(const FVector& Top, const FVector& Bottom); void Whole(); void Go(); void Open(); virtual void Tick(float Dt) override; // Top: the middle of the hall's floor; Bottom: the floor of the ribs under the shaft's lower end
	bool Broken() const { return State > 2; } bool Falling() const { return State == 1 || State == 2; } bool Idle() const { return State == 0; } bool bDrop = false; // he is between the two
	static constexpr float Hole = 420; TFunction<void()> Through; // called when he has come out below
private:
	struct FBit { UProceduralMeshComponent* C = nullptr; FVector Mid; float R = 0, Size = 0, At = -1; int32 Where = 0; }; TArray<FBit> Bits; // Mid, R: where it lies, how far from the middle. At: when it lets go (-1 never). Where: 0 in the floor, 1 loose, 2 below, 3 at rest
	AEmGameMode* G() const; AEmPilgrim* P() const; UProceduralMeshComponent* Chunk(const TArray<FVector2D>& Q, float Z0, float Z1, FRandomStream& Rs); void Loose(FBit& B, const FVector& V); bool Carry(UPrimitiveComponent* C, const FVector& W, float Out); void Crash(); void Lie();
	int32 State = 0; /* 0 whole, 1 the chains part, 2 the bell falls, 3 broken */ float T = 0, Since = 0; float RestT = 0; bool bBellBelow = false, bPend = false; FVector Up = FVector::ZeroVector, Dn = FVector::ZeroVector; static constexpr float Cut = 1300; static constexpr float Out_ = 1900; static constexpr float Hang = 1370; // how deep under the hall one is carried over, how high above the ribs one comes out, how high the bell hangs
	UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Keep; UPROPERTY() TObjectPtr<UProceduralMeshComponent> Body; UPROPERTY() TObjectPtr<UStaticMeshComponent> Bell; UPROPERTY() TObjectPtr<UStaticMeshComponent> Lid; UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Chain; UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Glow; UPROPERTY() TObjectPtr<class USpotLightComponent> Beam; float BeamK = 0;
};
