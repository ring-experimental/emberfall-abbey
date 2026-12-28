#include "EmberFx.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"

AEmFx::AEmFx()
{
	PrimaryActorTick.bCanEverTick = true; PrimaryActorTick.TickGroup = TG_PostPhysics; RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	for (int32 I = 0; I < 3; I++) { auto* C = CreateDefaultSubobject<UInstancedStaticMeshComponent>(*FString::Printf(TEXT("Bits%d"), I)); C->SetupAttachment(RootComponent); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(I == 1); C->NumCustomDataFloats = 5; C->bAffectDistanceFieldLighting = false; C->SetVisibleInRayTracing(false); Ism.Add(C); }
}
void AEmFx::BeginPlay()
{
	Super::BeginPlay(); const TCHAR* M[] = { TEXT("/Engine/BasicShapes/Sphere.Sphere"), TEXT("/Engine/BasicShapes/Sphere.Sphere"), TEXT("/Engine/BasicShapes/Plane.Plane") }; const TCHAR* A[] = { TEXT("/Game/Emberfall/Mat/M_FxGlow.M_FxGlow"), TEXT("/Game/Emberfall/Mat/M_FxWet.M_FxWet"), TEXT("/Game/Emberfall/Mat/M_FxDust.M_FxDust") };
	for (int32 I = 0; I < 3; I++) { Ism[I]->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, M[I])); Ism[I]->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, A[I])); }
}
void AEmFx::Tick(float Dt)
{
	Super::Tick(Dt); FVector Cam = FVector::ZeroVector; if (auto* C = UGameplayStatics::GetPlayerCameraManager(this, 0)) Cam = C->GetCameraLocation();
	for (int32 K = 0; K < 3; K++)
	{
		auto& L = Bits[K]; auto* C = Ism[K].Get(); for (int32 I = L.Num() - 1; I >= 0; I--) { auto& B = L[I]; if ((B.Age += Dt) > B.Life) { L.RemoveAtSwap(I); continue; } if (B.bRest) continue; B.V.Z -= B.Grav * Dt; B.V *= FMath::Exp(-B.Drag * Dt); B.P += B.V * Dt; if (B.P.Z < B.Floor && K < 2) { B.P.Z = B.Floor + .4f; if (K == 1) { B.bRest = true; B.V = FVector::ZeroVector; } else B.V = FVector(B.V.X * .5f, B.V.Y * .5f, FMath::Abs(B.V.Z) * .3f); } }
		TArray<FTransform> X; X.Reserve(L.Num()); for (auto& B : L)
		{
			const float Q = B.Age / B.Life; if (K == 2) { const FVector D = (Cam - B.P).GetSafeNormal(); X.Add(FTransform(FRotationMatrix::MakeFromZX(D, FVector::UpVector.RotateAngleAxis(B.Size * 57, D)).ToQuat(), B.P, FVector(B.Size * (.5f + 1.6f * FMath::Sqrt(Q)) / 100))); continue; }
			const float S = B.Size / 100 * (K == 0 ? 1 - Q * Q : Q > .85f ? (1 - Q) / .15f : 1); if (B.bRest) { X.Add(FTransform(FQuat::Identity, B.P, FVector(S * 2, S * 2, S * .15f))); continue; } const float V = B.V.Size(); const FQuat R = V > 1 ? B.V.ToOrientationQuat() : FQuat::Identity; X.Add(FTransform(R, B.P, FVector(S * (1 + V * .01f * B.Len), S, S)));
		}
		while (C->GetInstanceCount() < X.Num()) C->AddInstance(FTransform::Identity); if (C->GetInstanceCount() > X.Num()) { TArray<int32> R; for (int32 I = X.Num(); I < C->GetInstanceCount(); I++) R.Add(I); C->RemoveInstances(R); }
		if (!X.Num()) continue; C->BatchUpdateInstancesTransforms(0, X, true, false, true); for (int32 I = 0; I < L.Num(); I++) { auto& B = L[I]; const float Q = B.Age / B.Life, A = K == 2 ? B.C.A * FMath::Min(1.f, Q * 8) * (1 - Q) : 1 - Q * .5f; C->SetCustomData(I, { B.C.R * (K == 0 ? 1 - Q * .7f : 1), B.C.G * (K == 0 ? 1 - Q : 1), B.C.B * (K == 0 ? 1 - Q : 1), A, B.Seed }, false); } C->MarkRenderInstancesDirty();
	}
}
