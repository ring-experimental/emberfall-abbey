#include "EmberFighter.h"
#include "EmberGameMode.h"
#include "Animation/AnimSequence.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraComponent.h"

AEmFighter::AEmFighter()
{
	PrimaryActorTick.bCanEverTick = true; bUseControllerRotationYaw = false; auto* M = GetCharacterMovement(); M->bRunPhysicsWithNoController = true; M->GroundFriction = 0; M->BrakingDecelerationWalking = 0; M->BrakingFrictionFactor = 0; M->BrakingDecelerationFalling = 0; M->FallingLateralFriction = 0; M->MaxWalkSpeed = 6000; M->MaxAcceleration = 1; M->MaxStepHeight = 52; /* a dais is half a metre */ M->SetWalkableFloorAngle(54); M->bOrientRotationToMovement = false; M->GravityScale = 1.9f; M->bCanWalkOffLedges = true; M->bEnablePhysicsInteraction = false;
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision); GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones; GetMesh()->bCastDynamicShadow = true; GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore); GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	MeshR = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Right")); MeshL = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Left")); for (UStaticMeshComponent* W : { MeshR.Get(), MeshL.Get() }) { W->SetupAttachment(GetMesh()); W->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
}
AEmGameMode* AEmFighter::G() const { return GetWorld() ? GetWorld()->GetAuthGameMode<AEmGameMode>() : nullptr; }
bool AEmFighter::Ground() const { return !GetCharacterMovement()->IsFalling(); }
FVector AEmFighter::Feet() const { return GetActorLocation() - FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight()); }

void AEmFighter::Setup(FName Char, const FString& MeshPath, const FString& ClipPrefix, float InRadius, float Scale)
{
	Meta = FEmData::Get().Chars.Find(Char); check(Meta); Big = Scale; Height = Meta->Height * Big; Radius = InRadius; Prefix = ClipPrefix;
	const float H = Height * 50; GetCapsuleComponent()->SetCapsuleSize(FMath::Min(Radius * 100, H), H);
	auto* S = LoadObject<USkeletalMesh>(nullptr, *MeshPath); if (!S) UE_LOG(LogTemp, Error, TEXT("EMBER no mesh %s"), *MeshPath);
	auto* M = GetMesh(); M->SetSkeletalMeshAsset(S); M->SetRelativeLocationAndRotation(FVector(0, 0, -H), FRotator(0, -90, 0)); M->SetRelativeScale3D(FVector(Big)); M->SetAnimInstanceClass(UEmAnimInstance::StaticClass()); if (S && S->GetLODNum() > 1 && GMaxRHIFeatureLevel <= ERHIFeatureLevel::ES3_1) M->SetForcedLOD(S->GetLODNum()); /* no Nanite on the telephone: the light mesh */
	// the upper body begins at the bone both hands hang on
	if (S) { const FReferenceSkeleton& R = S->GetRefSkeleton(); auto Bone = [&](FName N) { int32 I = R.FindBoneIndex(N); return I; }; int32 A = Bone(SockR), B = Bone(SockL); TSet<int32> Up; for (int32 I = A; I != INDEX_NONE; I = R.GetParentIndex(I)) Up.Add(I); while (B != INDEX_NONE && !Up.Contains(B)) B = R.GetParentIndex(B); if (B != INDEX_NONE) UpperRoot = R.GetBoneName(B); if (R.FindBoneIndex(TEXT("spine_03")) != INDEX_NONE) UpperRoot = TEXT("spine_03"); }
	for (int32 I = 0; I < M->GetNumMaterials(); I++) if (M->GetMaterial(I) && M->GetMaterial(I)->GetName().StartsWith(TEXT("MC_"))) if (auto* D = M->CreateAndSetMaterialInstanceDynamic(I)) Mids.Add(D);
	{ TArray<UPrimitiveComponent*> L; GetComponents(L); for (auto* Q : L) Q->SetReceivesDecals(false); }
	Veil = UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Emberfall/Mat/M_overlay.M_overlay")), this); Mids.Add(Veil);
}
UAnimSequence* AEmFighter::Seq(FName C) { if (auto* P = Seqs.Find(C)) return *P; const FEmClip* M = Meta->Clips.Find(C); const FString N = Prefix + (M && M->Src.Len() ? M->Src : C.ToString()); auto* A = LoadObject<UAnimSequence>(nullptr, *(N + TEXT(".") + FPaths::GetBaseFilename(N))); if (!A) UE_LOG(LogTemp, Warning, TEXT("EMBER no clip %s"), *N); Seqs.Add(C, A); return A; }
FVector2D AEmFighter::RootAt(float Time) const { if (!Clip || Clip->Z.Num() < 2) return FVector2D::ZeroVector; const float F = FMath::Clamp(Time * 30, 0.f, Clip->Z.Num() - 1.001f); const int32 I = int32(F); const float R = F - I; auto At = [&](const TArray<float>& A) { return A.IsValidIndex(I) ? FMath::Lerp(A[I], A.IsValidIndex(I + 1) ? A[I + 1] : A[I], R) : 0.f; }; return FVector2D(At(Clip->X), At(Clip->Z)); }

void AEmFighter::Play(FName C, float Fade, float Speed, float From, int32 Loop)
{
	if (!Meta) return; const FEmClip* M = Meta->Clips.Find(C); if (!M) { UE_LOG(LogTemp, Warning, TEXT("EMBER %s has no clip %s"), *GetName(), *C.ToString()); return; }
	FEmLayer L; L.Seq = Seq(C); L.Clip = C; L.T = From; L.Spd = Speed; L.Fade = Fade; L.W = Base.Num() && Fade > 0 ? 0 : 1; L.bLoop = Loop < 0 ? M->bLoop : Loop > 0; L.Dur = M->D; if (Base.Num() > 4) Base.RemoveAt(0); Base.Add(L);
	Cur = C; Clip = M; T = From; Spd = Speed; Dur = M->D; bDone = false; RmPrev = RootAt(From);
}
void AEmFighter::UpperPlay(FName C, float Fade, float Speed, int32 Loop) { const FEmClip* M = Meta->Clips.Find(C); if (!M) return; for (auto& U : Upper) { U.To = 0; U.Fade = FMath::Max(.1f, Fade); } FEmLayer L; L.Seq = Seq(C); L.Clip = C; L.Spd = Speed; L.Fade = Fade; L.W = 0; L.bLoop = Loop < 0 ? M->bLoop : Loop > 0; L.Dur = M->D; Upper.Add(L); }
void AEmFighter::UpperOff(float Fade) { for (auto& U : Upper) if (U.To > 0) { U.To = 0; U.Fade = Fade; } }

void AEmFighter::Tick(float Dt)
{
	Super::Tick(Dt); const float D = Dt * TimeK; T += D * Spd; if (Clip && !Base.IsEmpty() && !Base.Last().bLoop && T >= Dur) bDone = true;
	for (int32 I = 0; I < Base.Num(); I++) { auto& L = Base[I]; L.T += D * L.Spd; if (L.bLoop && L.T >= L.Dur) L.T = FMath::Fmod(L.T, L.Dur); if (I) L.W = FMath::Min(1.f, L.W + Dt / FMath::Max(.01f, L.Fade)); }
	for (int32 I = Base.Num() - 1; I > 0; I--) if (Base[I].W >= 1) { Base.RemoveAt(0, I); Base[0].W = 1; break; }
	for (auto& U : Upper) { U.T += D * U.Spd; if (U.bLoop && U.T >= U.Dur) U.T = FMath::Fmod(U.T, U.Dur); U.W = FMath::FInterpConstantTo(U.W, U.To, Dt, 1 / FMath::Max(.01f, U.Fade)); } Upper.RemoveAll([](const FEmLayer& U) { return U.To <= 0 && U.W <= .001f; });
	Rm = FVector::ZeroVector; if (Clip && Clip->Z.Num()) { const FVector2D R = RootAt(FMath::Min(T, Dur)), Q = (R - RmPrev) * Big; RmPrev = R; const float C = FMath::Cos(Yaw), S = FMath::Sin(Yaw); Rm = FVector(Q.X * C + Q.Y * S, -Q.X * S + Q.Y * C, 0); }
	SetActorRotation(FRotator(0, 90 - FMath::RadiansToDegrees(Yaw), 0));
	Flash = FMath::Max(0.f, Flash - Dt * 5); const bool bVeil = (Flash > .01f || (GlowK > .01f && !bOwnSkin)) && Dissolve <= 0 && !Dr.bOn; /* the dragon shows it in his own skin */ if (Veil && bVeil != bVeiled) { bVeiled = bVeil; TArray<USkeletalMeshComponent*> L; GetComponents(L); for (auto* Q : L) Q->SetOverlayMaterial(bVeil ? Veil.Get() : nullptr); } for (auto& M : Mids) if (M) { M->SetScalarParameterValue(TEXT("Flash"), Flash * .45f); M->SetScalarParameterValue(TEXT("Dissolve"), Dissolve); M->SetScalarParameterValue(TEXT("Glow"), bOwnSkin ? 0 : GlowK); M->SetVectorParameterValue(TEXT("GlowColor"), GlowC); }
}
void AEmFighter::Dye(const FLinearColor& C) { for (auto& M : Mids) if (M && M != Veil) M->SetVectorParameterValue(TEXT("Tint"), C); }
void AEmFighter::Glow(const FLinearColor& C, float V) { GlowC = C; GlowK = V; }
void AEmFighter::Locomote(float Dt, const FVector& V, bool bRoot)
{
	if (Dt <= 0) return; FVector D = V + Push + Drift; if (bRoot) D += Rm / Dt; Push *= FMath::Exp(-7 * Dt); auto* M = GetCharacterMovement(); D = D.GetClampedToMaxSize2D(24); M->Velocity.X = D.X * 100; M->Velocity.Y = D.Y * 100;
}
void AEmFighter::Turn(float A, float InRate, float Dt) { const float D = EmWrap(A - Yaw), M = InRate * Dt; Yaw = EmWrap(Yaw + FMath::Clamp(D, -M, M)); }
void AEmFighter::Equip(bool bRight, const FString& Model, float Scale)
{
	UStaticMeshComponent* C = bRight ? MeshR : MeshL; (bRight ? WeapR : WeapL) = Model; if (bRight) LenR = FEmData::WeaponLen(Model) * (bTipY ? Big : Scale); if (Model.IsEmpty() || Model == TEXT("claw") || Model == TEXT("troll")) { C->SetStaticMesh(nullptr); return; }
	FTransform Tf = bRight ? GripR : GripL; auto Get = [](const FString& P) { auto* S = LoadObject<UStaticMesh>(nullptr, *(P + TEXT(".") + FPaths::GetBaseFilename(P))); if (!S) UE_LOG(LogTemp, Error, TEXT("EMBER no weapon %s"), *P); return S; }; auto Hang = [&](UStaticMeshComponent* Q, UStaticMesh* S) { Q->SetStaticMesh(S); Q->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetIncludingScale, bRight ? SockR : SockL); Q->SetRelativeTransform(Tf); };
	if (Model == TEXT("golemhammer")) { Hang(C, Get(TEXT("/Game/StoneGolem/Mesh/SM_StoneGolem_Hammer"))); return; } Tf.SetScale3D(FVector(Scale / Big));
	if (Model == TEXT("palashield")) { /* worn, not held: the forearm goes through the handle and lies against the board, the point 30 degrees off it: down when he guards. The wrist does not move it (tools/clip_body.py knows the same numbers) */ Hang(C, Get(TEXT("/Game/Polyphoria/Polyphoria/Paladin/Meshes/UE5/Weapons/SM_wp_shield_tri_01_b"))); C->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetIncludingScale, TEXT("lowerarm_l")); C->SetRelativeTransform(FTransform(FQuat(.21083, .67429, .69056, .15493).GetNormalized(), FVector(21.34f, .33f, -4.12f), Tf.GetScale3D())); return; }
	const FString Home = FPackageName::DoesPackageExist(FString::Printf(TEXT("/Game/Emberfall/Kit/%s/%s/StaticMeshes/%s"), *Model, *Model, *Model)) ? TEXT("Kit") : TEXT("Weapons"), D = FString::Printf(TEXT("/Game/Emberfall/%s/%s/%s/StaticMeshes/"), *Home, *Model, *Model); if (Model == TEXT("hatch")) Tf = FTransform(FRotator(0, 180, 0), FVector(-10, -9, 0)) * Tf; if (Model == TEXT("shield")) { Tf = FTransform(FRotator(0, 180, 0), FVector(-10, -9, 0)) * Tf; for (const TCHAR* N : { TEXT("shield_66ca74a4923f96e999f54713b5c89f23"), TEXT("shield_9444b5bcc921f03bbef07c754b3ba2eb") }) { auto* Q = NewObject<UStaticMeshComponent>(this); Q->SetCollisionEnabled(ECollisionEnabled::NoCollision); Q->SetupAttachment(GetMesh()); Q->RegisterComponent(); Hang(Q, Get(D + N)); More.Add(Q); } } Hang(C, Get(D + Model));
}
// in the socket the weapon stands along the browser's Y, which is Unreal's Z
void AEmFighter::Tip(FVector& A, FVector& B, bool bRight) const { const FTransform S = Hand(bRight); const FVector U = S.GetUnitAxis(bTipY ? EAxis::Y : EAxis::Z); A = S.GetLocation() + U * 8; B = S.GetLocation() + U * LenR * 100; }
void AEmFighter::Sweep(TArrayView<AEmFighter* const> L, float Extra, TFunctionRef<void(AEmFighter*, const FVector&, const FVector&)> Cb)
{
	FVector A, B; Tip(A, B); if (!bSeg) { bSeg = true; PrevA = A; PrevB = B; } const int32 N = FMath::Clamp(FMath::CeilToInt(FVector::Dist(PrevB, B) / 22), 1, 8); const FVector D = B - PrevB;
	for (AEmFighter* E : L)
	{
		if (!E || HitSet.Contains(E) || !E->Alive() || Flat(E) > 9 + E->Radius) continue; TArray<FEmShape> Sh; E->Shapes(Sh); bool bHit = false; const double Lift = E->bHuge ? 100 : FMath::Max(Height, E->Height) > 2.3f ? 55 : 0; // between one of a man's size and a giant what passes overhead or underneath still counts
		for (int32 I = 1; I <= N && !bHit; I++) { const float Q = float(I) / N; for (const auto& S : Sh) { FVector P0, P1; FMath::SegmentDistToSegmentSafe(FMath::Lerp(PrevA, A, Q), FMath::Lerp(PrevB, B, Q), S.A, S.B, P0, P1); FVector Gap = P1 - P0; Gap.Z = FMath::Sign(Gap.Z) * FMath::Max(0., FMath::Abs(Gap.Z) - Lift); if (Gap.SizeSquared() > FMath::Square(S.R + Extra * 100)) continue; HitSet.Add(E); E->Part = S.N; bHit = true; FVector Dir(D.X, D.Y, D.Z * .3f); if (Dir.SizeSquared() < 1) Dir = EmDir(Yaw); FVector P = P0; P.X += (P1.X - P.X) * .25f; P.Y += (P1.Y - P.Y) * .25f; Cb(E, P, Dir.GetSafeNormal()); break; } }
	}
	PrevA = A; PrevB = B;
}
void AEmFighter::Steps(float Dt, float V, float Len, float Vol) { if (V < .4f || !Ground()) { StepAcc = Len * .6f; return; } StepAcc += V * Dt; if (StepAcc > Len) { StepAcc = 0; if (G()) G()->StepSound(this, Vol, V); } }
void AEmFighter::Trail(bool bOn, bool bFire)
{
	if (!bOn) { if (TrailFx) { TrailFx->Deactivate(); TrailFx = nullptr; } return; }
	if (G()) G()->SlashFx(this, bFire);
}
