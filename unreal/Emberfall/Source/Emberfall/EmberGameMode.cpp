#include "EmberGameMode.h"
#include "EmberFx.h"
#include "EmberHud.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "RHIStats.h"
#include "RHI.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWave.h"
#include "UnrealClient.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/UObjectIterator.h"
#include "Components/StaticMeshComponent.h"
#include "Components/DecalComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Camera/CameraTypes.h"

AEmGameMode::AEmGameMode() { PrimaryActorTick.bCanEverTick = true; DefaultPawnClass = nullptr; HUDClass = AEmHud::StaticClass(); }
FVector AEmGameMode::Ground(float X, float Z) const // the floor a body stands on at the foot of things: from just above the earth down, not from the sky (a spawn under the gate tower would land on its roof)
{
	FHitResult H; const FVector A = EmAt(X, 90, Z), B(A.X, A.Y, -600); FCollisionQueryParams Q; float Top = 9000; bool bEarth = false; for (int32 I = 0; I < 24 && !bEarth && GetWorld()->LineTraceSingleByObjectType(H, FVector(A.X, A.Y, 9000), B, FCollisionObjectQueryParams(ECC_WorldStatic), Q); I++) { if (!H.GetActor()) break; if (H.GetActor()->GetClass()->GetName().Contains(TEXT("Landscape"))) { bEarth = true; Top = H.Location.Z + 250; } else Q.AddIgnoredActor(H.GetActor()); }
	return GetWorld()->LineTraceSingleByObjectType(H, FVector(A.X, A.Y, Top), B, FCollisionObjectQueryParams(ECC_WorldStatic)) ? H.Location : A;
}
float AEmGameMode::Floor(const FVector& P) const { FHitResult H; return GetWorld()->LineTraceSingleByObjectType(H, P, P - FVector(0, 0, 3000), FCollisionObjectQueryParams(ECC_WorldStatic)) ? H.Location.Z : P.Z - 3000; }
bool AEmGameMode::See(const FVector& A, const FVector& B) const { FHitResult H; return !GetWorld()->LineTraceSingleByObjectType(H, A, B, FCollisionObjectQueryParams(ECC_WorldStatic)); }

void AEmGameMode::RestartPlayer(AController* C)
{
	if (!Player)
	{
		FActorSpawnParameters S; S.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn; const FVector A = Ground(-43, 127.5f); Player = GetWorld()->SpawnActor<AEmPilgrim>(A + FVector(0, 0, 100), FRotator::ZeroRotator, S); Player->Place(A, 2.05f); Player->CamYaw = 2.05f - PI;
	}
	C->Possess(Player); if (auto* P = Cast<APlayerController>(C)) { P->SetInputMode(FInputModeGameOnly()); P->SetShowMouseCursor(false); }
}
void AEmGameMode::StartPlay()
{
	Super::StartPlay(); Fx = GetWorld()->SpawnActor<AEmFx>(); const auto& D = FEmData::Get(); const TCHAR* C = FCommandLine::Get(); bTour = FParse::Param(C, TEXT("EmTour")); bBot = FParse::Param(C, TEXT("EmBot")); ShotDir = FPaths::ProjectSavedDir() / TEXT("Shots"); if (bBot || bTour) FMath::RandInit(7);
	auto Ns = [](const TCHAR* P) { auto* S = LoadObject<UNiagaraSystem>(nullptr, P); if (!S) UE_LOG(LogTemp, Error, TEXT("EMBER no effect %s"), P); return S; }; SlashNs = Ns(TEXT("/Game/SlashTrail_SoftTofu/Niagara/Basic/NS_SlashTrail_Basic_Loop.NS_SlashTrail_Basic_Loop")); SlashFireNs = Ns(TEXT("/Game/SlashTrail_SoftTofu/Niagara/Fire/NS_SlashTrail_Fire_Loop.NS_SlashTrail_Fire_Loop")); HitNs = Ns(TEXT("/Game/SlashTrail_SoftTofu/Niagara/Basic/NS_Hit_Basic_Once.NS_Hit_Basic_Once"));
	for (auto& S : D.Shrines) { FEmFire F; F.Id = S.Key; F.Name = D.ShrineNames.FindRef(S.Key); F.P = S.Value; auto* L = NewObject<UPointLightComponent>(this); L->SetupAttachment(RootComponent); L->RegisterComponent(); L->SetWorldLocation(F.P + FVector(0, 0, 90)); L->SetLightColor(FLinearColor(1, .48f, .16f)); L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(9); L->SetAttenuationRadius(900); L->SetCastShadows(false); F.Light = L; if (auto* N = Ns(TEXT("/Game/RuinedCrypt/Effects/Fire_01/ns_Fire_01_03_Small.ns_Fire_01_03_Small"))) F.Fx = UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, N, F.P, FRotator::ZeroRotator, FVector(.5f)); Fires.Add(F); }
	for (const TCHAR* N : { TEXT("amb_sea"), TEXT("amb_wind"), TEXT("amb_crows"), TEXT("mus_explore"), TEXT("mus_combat"), TEXT("amb_cloister"), TEXT("mus_cloister"), TEXT("amb_fire") }) { auto* W = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Emberfall/Audio/S_%s.S_%s"), N, N)); auto* A = W ? UGameplayStatics::SpawnSound2D(this, W, .001f, 1, 0, nullptr, true, false) : nullptr; Loops.Add(A); }
	if (SlashNs && FParse::Param(C, TEXT("EmFight"))) { TArray<FNiagaraVariable> U; SlashNs->GetExposedParameters().GetUserParameters(U); for (auto& Q : U) UE_LOG(LogTemp, Display, TEXT("EMBER trail %s : %s"), *Q.GetName().ToString(), *Q.GetType().GetName()); } if (FParse::Param(C, TEXT("EmBack"))) if (auto* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Emberfall/Mat/M_backdbg.M_backdbg"))) for (TObjectIterator<UStaticMeshComponent> It; It; ++It) if (It->GetWorld() == GetWorld() && It->GetOwner() && !It->GetOwner()->GetActorNameOrLabel().Contains(TEXT("sky")) && (!It->GetMaterial(0) || It->GetMaterial(0)->GetName() != TEXT("M_sky"))) { const auto* M0 = It->GetMaterial(0); const FString Mn = It->GetStaticMesh() ? It->GetStaticMesh()->GetName() + (M0 ? M0->GetName() : FString()) : FString(); bool bCard = M0 && M0->GetBlendMode() != BLEND_Opaque; for (const TCHAR* K : { TEXT("Grass"), TEXT("Fern"), TEXT("Tree_"), TEXT("TreeSmall"), TEXT("Bush"), TEXT("shrub"), TEXT("nettle"), TEXT("heath"), TEXT("fern"), TEXT("ship") }) bCard |= Mn.Contains(K); if (bCard) { It->SetVisibility(false); continue; } for (int32 I = 0; I < It->GetNumMaterials(); I++) It->SetMaterial(I, M); } BossSet(); SpawnAll(); for (auto* E : Foes) UE_LOG(LogTemp, Display, TEXT("EMBER foe %s at (%.1f, %.1f, %.1f)"), *E->D.Name, E->Feet().X / 100, E->Feet().Z / 100, E->Feet().Y / 100); UE_LOG(LogTemp, Display, TEXT("EMBER start: %d foes, tour %d, bot %d"), Foes.Num(), bTour, bBot);
}
void AEmGameMode::SpawnAll()
{
	EndBoss(true); for (auto& E : FoesHeld) if (E) { E->Trail(false); E->Destroy(); } Foes.Reset(); FoesHeld.Reset(); FActorSpawnParameters S; S.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	auto One = [&](const FEmSpawn& P) { const FVector A = Ground(P.X, P.Z); auto* E = GetWorld()->SpawnActor<AEmFoe>(A + FVector(0, 0, 100), FRotator::ZeroRotator, S); E->Begin(P, A); Foes.Add(E); FoesHeld.Add(E); };
	if (!FParse::Param(FCommandLine::Get(), TEXT("EmAlone"))) for (auto& P : FEmData::Get().Spawns) if (FEmData::Get().Defs.Contains(P.Type) && (P.Z >= 30 ? P.X <= 20 || P.Z >= 60 : P.Z > -6 && P.X < 40)) One(P); // the abbey church, the graveyard and what lies behind them come later
	if (!Beaten.Contains("overlord")) if (auto* B = FEmData::Get().Bosses.Find("overlord")) { One(B->At); float H = 0; if (FParse::Value(FCommandLine::Get(), TEXT("EmBossHp="), H)) Foes.Last()->Hp = H; }
}
// ---------------------------------------------------------------- targets
bool AEmGameMode::InCombat() const { for (auto* E : Foes) if (E->Alive() && !E->Unaware() && E->State != EEm::Wait && E->Flat(Player) < 18) return true; return false; }
int32 AEmGameMode::Attackers(const AEmFoe* Ex) const { int32 N = 0; for (auto* E : Foes) if (E != Ex && E->State == EEm::Attack) N++; return N; }
bool AEmGameMode::OnScreen(const AEmFoe* E, FVector2D* At) const { auto* C = Cast<APlayerController>(Player->GetController()); FVector2D S, V; if (!C || !GEngine->GameViewport) return false; GEngine->GameViewport->GetViewportSize(V); if (!C->ProjectWorldLocationToScreen(E->Chest(), S)) return false; if (At) *At = S; return S.X > -.01f * V.X && S.X < 1.01f * V.X && S.Y > -.05f * V.Y && S.Y < 1.05f * V.Y; }
static bool Visible(const AEmGameMode* G, const AEmFoe* E, float R, FVector2D& N) { if (!E->Alive() || E->bGone || E->State == EEm::Wait || E->Flat(G->Player) > R + E->Radius || !G->OnScreen(E, &N)) return false; FVector2D V; GEngine->GameViewport->GetViewportSize(V); N = (N / V * 2 - FVector2D(1, 1)) * FVector2D(1, -1); return G->See(G->Player->CamPos, E->Chest(.8f)) || G->See(G->Player->Chest(.85f), E->Chest(.8f)); }
AEmFoe* AEmGameMode::PickLock(float R) { AEmFoe* B = nullptr; float Bs = 1e9f; for (auto* E : Foes) { FVector2D N; if (!Visible(this, E, R, N)) continue; const float S = FVector2D(N.X, N.Y * .6f).Size() * 9 + E->Flat(Player) * .55f; if (S < Bs) { Bs = S; B = E; } } return B; }
AEmFoe* AEmGameMode::SwitchLock(AEmFoe* C, float Dir) { FVector2D N0, N; if (!Visible(this, C, 26, N0)) return nullptr; AEmFoe* B = nullptr; float Bd = 1e9f; for (auto* E : Foes) { if (E == C || !Visible(this, E, 19, N)) continue; const float D = (N.X - N0.X) * Dir; if (D > .01f && D < Bd) { Bd = D; B = E; } } return B; }
AEmFoe* AEmGameMode::SoftTarget(float Yaw, float R) { AEmFoe* B = nullptr; float Bs = 1e9f; for (auto* E : Foes) { if (!E->Alive() || E->bGone || E->State == EEm::Wait) continue; const float D = E->Flat(Player) - E->Radius; if (D > R) continue; const float A = FMath::Abs(EmWrap(EmYawOf(E->GetActorLocation() - Player->GetActorLocation()) - Yaw)); if (A > (R > 6 ? .45f : 1.25f)) continue; const float S = D + A * 2; if (S < Bs) { Bs = S; B = E; } } return B; }
AEmFoe* AEmGameMode::StabTarget() { auto* P = Player.Get(); if (P->State != EEm::Free || !P->Ground()) return nullptr; AEmFoe* B = nullptr; float Bd = 1e9f; for (auto* E : Foes) { if (!E->Alive() || !E->Unaware()) continue; const float D = E->Flat(P); if (D > 1.65f + E->Radius || D > Bd || FMath::Abs(E->Feet().Z - P->Feet().Z) > 110 || FMath::Abs(P->AngleTo(E->GetActorLocation())) > 1.2f) continue; if (E->State != EEm::Sleep && FMath::Abs(E->AngleTo(P->GetActorLocation())) < 1.6f) continue; B = E; Bd = D; } return B; }
AEmFoe* AEmGameMode::CritTarget() { for (auto* E : Foes) if (E->Alive() && E->State == EEm::Stun && E->Flat(Player) < 2.5f + E->Radius && FMath::Abs(Player->AngleTo(E->GetActorLocation())) < 1.2f) return E; return nullptr; }
void AEmGameMode::Separate(AEmFighter* F) { if (!F->Alive()) return; auto Q = [&](AEmFighter* E) { if (!E || E == F || !E->Alive()) return; FVector D = F->GetActorLocation() - E->GetActorLocation(); if (FMath::Abs(D.Z) > 200) return; D.Z = 0; const float L = D.Size(), R = (F->Radius + E->Radius) * 100 + 14; if (L < R && L > .1f) { FHitResult H; F->AddActorWorldOffset(D / L * (R - L) * (F == Player ? .5f : .6f), true, &H); } }; for (auto* E : Foes) Q(E); Q(Player); }

// ---------------------------------------------------------------- effects
void AEmGameMode::Embers(const FVector& P, int32 N, float Sp, float V, FLinearColor C) { for (int32 I = 0; I < N; I++) { AEmFx::FBit B; B.P = P + FMath::VRand() * Sp * 100; B.V = FMath::VRand() * V * 30 + FVector(0, 0, V * FMath::FRandRange(30.f, 90.f)); B.Life = FMath::FRandRange(.6f, 1.6f); B.Size = FMath::FRandRange(.8f, 2.2f); B.Grav = -30; B.Drag = .8f; B.C = C * Lit; B.Len = .3f; Fx->Add(0, B); } }
void AEmGameMode::Sparks(const FVector& P, const FVector& D, int32 N, float Kk) { for (int32 I = 0; I < N; I++) { AEmFx::FBit B; B.P = P; B.V = (D.GetSafeNormal() * .5f + FMath::VRand() + FVector(0, 0, .4f)) * FMath::FRandRange(180.f, 620.f) * Kk; B.Life = FMath::FRandRange(.18f, .5f); B.Size = FMath::FRandRange(.6f, 1.3f); B.Grav = 900; B.Drag = 1.5f; B.C = FLinearColor(9, 4.6f, 1.4f) * Lit; B.Len = 1.6f; B.Floor = P.Z - 160; Fx->Add(0, B); } if (HitNs) if (auto* C = UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, HitNs, P, FRotator::ZeroRotator, FVector(.45f * Kk * (Lit < 1 ? .6f : 1)))) C->SetVariableVec3(TEXT("Color"), FVector(1, .55f, .2f) * Lit * Lit); }
void AEmGameMode::Blood(const FVector& P, const FVector& D, int32 N) { const float F = Floor(P); for (int32 I = 0; I < N; I++) { AEmFx::FBit B; B.P = P; B.V = (D.GetSafeNormal() + FMath::VRand() * .7f + FVector(0, 0, .5f)) * FMath::FRandRange(90.f, 420.f); B.Life = FMath::FRandRange(3.f, 7.f); B.Size = FMath::FRandRange(.7f, 2.4f); B.Grav = 980; B.C = FLinearColor(.09f, .004f, .003f); B.Len = .7f; B.Floor = F; Fx->Add(1, B); } }
void AEmGameMode::Bone(const FVector& P, const FVector& D, int32 N) { const float F = Floor(P); for (int32 I = 0; I < N; I++) { AEmFx::FBit B; B.P = P; B.V = (D.GetSafeNormal() + FMath::VRand() * .8f + FVector(0, 0, .6f)) * FMath::FRandRange(80.f, 360.f); B.Life = FMath::FRandRange(2.f, 5.f); B.Size = FMath::FRandRange(.8f, 2.6f); B.Grav = 980; B.C = FLinearColor(.42f, .36f, .26f); B.Floor = F; Fx->Add(1, B); } Dust(P, 3, .25f); }
void AEmGameMode::Dust(const FVector& P, int32 N, float R) { for (int32 I = 0; I < N; I++) { AEmFx::FBit B; const float A = FMath::FRand() * 6.28f; B.P = P + EmDir(A) * R * 60 + FVector(0, 0, 12); B.V = EmDir(A) * FMath::FRandRange(40.f, 170.f) * R + FVector(0, 0, FMath::FRandRange(20.f, 70.f)); B.Life = FMath::FRandRange(.8f, 1.9f); B.Size = FMath::FRandRange(45.f, 110.f) * FMath::Sqrt(FMath::Max(.2f, R)); B.Drag = 2; B.C = FLinearColor(.33f, .28f, .22f, .3f); Fx->Add(2, B); } }
void AEmGameMode::Glint(const FVector& P) { AEmFx::FBit B; B.P = P; B.Life = .22f; B.Size = 9; B.C = FLinearColor(30, 18, 7) * Lit; B.V = FVector::ZeroVector; Fx->Add(0, B); Sparks(P, FVector::UpVector, 5, .5f); Sound(TEXT("armor"), nullptr, .5f, 1.5f); }
void AEmGameMode::SlashFx(AEmFighter* F, bool bFire)
{
	F->Trail(false); auto* N = bFire ? SlashFireNs.Get() : SlashNs.Get(); if (!N) return; FVector A, B; F->Tip(A, B); const float L = FVector::Dist(A, B); auto* C = UNiagaraFunctionLibrary::SpawnSystemAttached(N, F->GetMesh(), F->SockR, (A + B) / 2, F->Hand(true).Rotator(), EAttachLocation::KeepWorldPosition, false); if (!C) return; F->TrailFx = C;
	C->SetVariableFloat(TEXT("Trail Width"), L); C->SetVariableFloat(TEXT("SwordLength"), L); C->SetVariableFloat(TEXT("Lifetime_SlashTrail"), .16f); static FVector Own(.55, .47, .38); static bool bOwn = false; if (!bOwn) { bOwn = true; FString Q; if (FParse::Value(FCommandLine::Get(), TEXT("EmTrail="), Q)) { TArray<FString> V; Q.ParseIntoArray(V, TEXT("_")); if (V.Num() == 3) Own = FVector(FCString::Atof(*V[0]), FCString::Atof(*V[1]), FCString::Atof(*V[2])); } }
	if (!bFire) C->SetVariableVec3(TEXT("Color_"), F == Player ? Own : FVector(.75f, .3f, .16f));
}
void AEmGameMode::Sound(const FString& N, AActor* At, float Vol, float Pitch)
{
	if (N.IsEmpty()) return; TArray<USoundBase*> L; for (int32 I = 1; I < 7; I++) { const FString K = FString::Printf(TEXT("S_%s_%d"), *N, I); auto* P = Snd.Find(K); if (!P) { const FString Pa = FString::Printf(TEXT("/Game/Emberfall/Audio/%s"), *K); P = &Snd.Add(K, FPackageName::DoesPackageExist(Pa) ? LoadObject<USoundBase>(nullptr, *(Pa + TEXT(".") + K)) : nullptr); } if (!*P) break; L.Add(*P); }
	if (!L.Num()) if (const FString K = TEXT("S_") + N, Pa = TEXT("/Game/Emberfall/Audio/") + K; FPackageName::DoesPackageExist(Pa)) { auto& One = Snd.FindOrAdd(K); if (!One) One = LoadObject<USoundBase>(nullptr, *(Pa + TEXT(".") + K)); if (auto* W = Cast<USoundWave>(One)) W->bLooping = false; if (One) { UGameplayStatics::PlaySound2D(this, One, Vol, Pitch); return; } }
	if (!L.Num()) { static TSet<FString> Told; if (!Told.Contains(N)) { Told.Add(N); UE_LOG(LogTemp, Warning, TEXT("EMBER no sound %s"), *N); } return; } auto* S = L[FMath::RandHelper(L.Num())]; Pitch *= FMath::FRandRange(.94f, 1.06f); static TWeakObjectPtr<USoundAttenuation> Att; if (!Att.IsValid()) { auto* A = NewObject<USoundAttenuation>(this); A->Attenuation.FalloffDistance = 3600; A->Attenuation.AttenuationShapeExtents = FVector(260); A->Attenuation.DistanceAlgorithm = EAttenuationDistanceModel::NaturalSound; Att = A; A->AddToRoot(); }
	if (At) UGameplayStatics::PlaySoundAtLocation(this, S, At->GetActorLocation(), Vol, Pitch, 0, Att.Get()); else UGameplayStatics::PlaySound2D(this, S, Vol, Pitch);
}
void AEmGameMode::StepSound(AEmFighter* F, float Vol, float V) { Sound(F->StepSnd, F, Vol * .8f); if (F == Player && V > 2) Sound(TEXT("armor"), F, Vol * .14f); if (V > 3) Dust(F->Feet(), 1, .22f); if (F->Height > 2.6f) { const float D = F->Flat(Player); if (D < 14) Player->ShakeCam(.32f * (1 - D / 14)); Dust(F->Feet(), 4, .5f); } }

// ---------------------------------------------------------------- what happens
void AEmGameMode::Toast(const FString& S) { ToastS = S; ToastT = 0; }
void AEmGameMode::HitStop(float S) { StopTill = FMath::Max(StopTill, FPlatformTime::Seconds() + S); }
void AEmGameMode::Slow(float Kk, float S) { SlowK = Kk; SlowTill = FPlatformTime::Seconds() + S; }
void AEmGameMode::Killed(AEmFoe* E) { Stat.Kills++; const int32 N = FMath::RoundToInt(E->D.Souls * FMath::FRandRange(.92f, 1.1f)); Player->Souls += N; Embers(E->Chest(.4f), 26, .4f, 1.4f); Sound(TEXT("ember_absorb"), Player, .5f); UE_LOG(LogTemp, Display, TEXT("EMBER %.1f killed %s, +%d, hp %.0f"), RunT, *E->D.Name, N, Player->Hp); if (E->D.bBoss) BossDead(E); }
void AEmGameMode::PlayerDied() { if (Boss) UE_LOG(LogTemp, Display, TEXT("EMBER beaten by %s, his hp %.0f"), *Boss->D.Name, Boss->Hp); DeadT = 0; Stat.Deaths++; if (Player->Souls > 0) { Drop = Player->Feet(); DropN = Player->Souls; } Player->Souls = 0; Slow(.4f, 1.1f); Sound(TEXT("bell"), nullptr, .7f, .8f); UE_LOG(LogTemp, Display, TEXT("EMBER %.1f the pilgrim died"), RunT); }
void AEmGameMode::Light(FEmFire& F, bool bNow) { F.bLit = true; if (F.Light.IsValid()) { F.Light->SetIntensity(70); F.Light->SetAttenuationRadius(1500); } if (F.Fx.IsValid()) F.Fx->SetWorldScale3D(FVector(1.15f)); if (!bNow) { Sound(TEXT("shrine_light"), nullptr, .8f); Embers(F.P + FVector(0, 0, 50), 60, .4f, 2.6f); Banner = TEXT("성소에 불을 밝혔다"); BannerT = 0; } }
void AEmGameMode::FindUse()
{
	Near = FEmUse(); if (!bPlay || !Player->Alive()) return; const FVector P = Player->Feet(); auto Try = [&](const FVector& At, float R, const FString& T, TFunction<void()> F) { const float D = FVector::Dist(At, P) / 100; if (D < R && D < Near.D) { Near.D = D; Near.Text = T; Near.Do = MoveTemp(F); } }; const FVector Up(0, 0, 0);
	for (int32 I = 0; I < Fires.Num(); I++) Try(Fires[I].P, 2.4f, Fires[I].bLit ? TEXT("성소에서 쉬기") : TEXT("성소에 불을 밝히기"), [this, I] { auto& F = Fires[I]; Player->Did.Add("use"); LastFire = F.Id; if (!F.bLit) { Light(F, false); if (F.Id == TEXT("beach")) return; } Player->Restore(); Player->Did.Add("rest"); SpawnAll(); Fade = 1; Sound(TEXT("heal"), nullptr, .4f); Toast(TEXT("쉬는 동안 적들이 다시 일어섰다")); });
	for (auto& W : FEmData::Get().Wayside) Try(W.P, 2.2f, TEXT("비문을 읽기"), [this, &W] { ReadName = W.Name; ReadText = W.Text; ReadT = 0; Sound(TEXT("page"), nullptr, .5f); }); if (DropN) Try(Drop, 2.2f, TEXT("잃어버린 재를 되찾기"), [this] { Player->Souls += DropN; DropN = 0; Sound(TEXT("ember_absorb"), nullptr, .7f); Embers(Drop, 40, .4f, 2); });
}
void AEmGameMode::Use() { if (Near.Do) { auto F = Near.Do; F(); Near = FEmUse(); } }
void AEmGameMode::Fireball(const FVector& P, const FVector& D, float Dmg, float Poise, AEmFoe* Aim) { FEmShot S; S.P = P; S.V = D * 1900; S.Dmg = Dmg; S.Poise = Poise; S.Aim = Aim; auto* L = NewObject<UPointLightComponent>(this); L->SetupAttachment(RootComponent); L->RegisterComponent(); L->SetWorldLocation(P); L->SetLightColor(FLinearColor(1, .45f, .14f)); L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(60 * Lit); L->SetAttenuationRadius(900); S.Light = L; Shots.Add(S); Sound(TEXT("whoosh_heavy"), Player, .6f, 1.3f); }
void AEmGameMode::Blast(const FVector& P, float R, float Dmg, float Poise) { for (int32 I = 0; I < 70; I++) { AEmFx::FBit B; const float A = I / 70.f * 6.283f; B.P = P + EmDir(A) * 50 + FVector(0, 0, FMath::FRandRange(20.f, 160.f)); B.V = EmDir(A) * FMath::FRandRange(400.f, 1100.f); B.Life = FMath::FRandRange(.35f, .8f); B.Size = FMath::FRandRange(1.5f, 3.5f); B.Drag = 3; B.C = FLinearColor(8, 5, 1.7f); B.Len = 1.5f; Fx->Add(0, B); } Dust(P, 18, 1.4f); Player->ShakeCam(.6f); Sound(TEXT("fireball_hit"), Player, 1, .7f); for (auto* E : Foes) if (E->Alive() && E->Flat(Player) < R + E->Radius) { FEmBlow B; B.Dmg = Dmg; B.Poise = Poise; B.Src = Player; B.bHeavy = B.bFire = true; B.Dir = (E->GetActorLocation() - P).GetSafeNormal2D(); E->Hurt(B, E->Chest()); } }

// ---------------------------------------------------------------- the great ones
void AEmGameMode::Flame(const FVector& At, float Kk)
{
	FVector P = At; P.Z = Floor(At + FVector(0, 0, 90)); Embers(P + FVector(0, 0, 20), 5, .3f, 3.2f); static TWeakObjectPtr<UNiagaraSystem> N; if (!N.IsValid()) N = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/RuinedCrypt/Effects/Fire_01/ns_Fire_01_03_Small.ns_Fire_01_03_Small")); if (!N.IsValid()) return;
	if (auto* C = UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, N.Get(), P, FRotator(0, FMath::FRand() * 360, 0), FVector(Kk))) { TWeakObjectPtr<UNiagaraComponent> W = C; Later.Add({ .45f, [W] { if (W.IsValid()) W->Deactivate(); } }); }
}
void AEmGameMode::Gleam(const FVector& P, float I, float R, float Life) { auto* L = NewObject<UPointLightComponent>(this); L->SetupAttachment(RootComponent); L->SetCastShadows(false); L->RegisterComponent(); L->SetWorldLocation(P); L->SetLightColor(FLinearColor(1, .45f, .14f)); L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(I); L->SetAttenuationRadius(R); Gleams.Add({ L, I, Life }); }
void AEmGameMode::Circle(const FVector& P, float R, float Life, int32 Kind) // 0 a warning drawn on the floor, 1 a ring running outwards, 2 cracks
{
	auto* Ma = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Emberfall/Mat/M_circle.M_circle")); if (!Ma) return; auto* D = UGameplayStatics::SpawnDecalAtLocation(this, Ma, FVector(160, R * 100, R * 100), P, FRotator(-90, 0, 0)); if (!D) return; auto* M = D->CreateDynamicMaterialInstance(); D->SetFadeScreenSize(.0001f); M->SetScalarParameterValue(TEXT("Kind"), Kind); M->SetScalarParameterValue(TEXT("K"), 0); Circles.Add({ D, M, Life });
}
void AEmGameMode::Wave(const FVector& From, float Yaw, float Len, float Dmg, AEmFoe* By) { FEmWave W; W.From = From; W.Yaw = Yaw; W.Len = Len; W.Dmg = Dmg; W.Owner = By; Waves.Add(W); }
void AEmGameMode::BossSet() // the curtains hang ready and unseen, so that nothing has to be loaded when the fight begins
{
	if (!Veils.Num()) if (auto* Me = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"))) if (auto* Ma = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Emberfall/Mat/M_veil.M_veil"))) for (float X : { 8.2f, 30.f }) { auto* C = NewObject<UStaticMeshComponent>(Fx.Get()); /* the rules themselves are a hidden actor */ C->SetupAttachment(Fx->GetRootComponent()); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(false); C->SetStaticMesh(Me); C->RegisterComponent(); const float Z = Floor(EmAt(X, 27, 13)); C->SetWorldLocationAndRotation(FVector(X * 100, 1300, Z + 180), FRotationMatrix::MakeFromXZ(FVector(0, 1, 0), FVector(1, 0, 0)).Rotator()); C->SetWorldScale3D(FVector(3.3f, 3.6f, 1)); auto* M = UMaterialInstanceDynamic::Create(Ma, this); C->SetMaterial(0, M); Veils.Add(C); VeilM.Add(M); }
	for (auto& V : Veils) { V->SetVisibility(false); UE_LOG(LogTemp, Display, TEXT("EMBER veil at %s, material %s, bounds %s"), *V->GetComponentLocation().ToCompactString(), *GetNameSafe(V->GetMaterial(0)), *V->Bounds.BoxExtent.ToCompactString()); } Circle(Player ? Player->Feet() - FVector(0, 0, 900) : FVector::ZeroVector, 1, 1, 0);
}
void AEmGameMode::StartBoss(AEmFoe* E)
{
	Boss = E; BossB = FEmData::Get().Bosses.Find(E->D.Type); if (!BossB) { Boss = nullptr; return; } bBossOn = true; BossLag = 1; Sound(TEXT("gate"), nullptr, .8f); Player->Lock = nullptr; Player->Vel = FVector::ZeroVector; if (Player->bCrouch) Player->bCrouch = false; if (Player->State == EEm::Free) Player->ToFree();
	for (auto* Q : Foes) if (Q != E && Q->Flat(E) < 40) Aside.Add(Q); for (auto* Q : Aside) { Foes.Remove(Q); Q->Trail(false); Q->SetActorHiddenInGame(true); Q->SetActorEnableCollision(false); Q->SetActorTickEnabled(false); }
	for (auto& V : Veils) V->SetVisibility(true); const bool bSeen = Known.Contains(E->D.Type); Known.Add(E->D.Type); CineT = 0; CineD = bSeen ? 1.7f : 4.6f; bPlay = false; E->Face(Player->GetActorLocation(), 99, 1); E->Intro(CineD, bSeen); UE_LOG(LogTemp, Display, TEXT("EMBER %.1f %s awakes, %d set aside, seen before %d"), RunT, *E->D.Name, Aside.Num(), bSeen);
}
void AEmGameMode::EndBoss(bool bReset)
{
	if (CineT >= 0) { CineT = -1; bPlay = true; } bBossOn = false; Boss = nullptr; if (bReset) { Waves.Reset(); Aside.Reset(); return; } for (auto* Q : Aside) { Foes.Add(Q); if (!Q->bGone) { Q->SetActorHiddenInGame(false); Q->SetActorEnableCollision(true); } Q->SetActorTickEnabled(true); } Aside.Reset();
}
void AEmGameMode::BossDead(AEmFoe* E)
{
	const FName Ty = E->D.Type; Beaten.Add(Ty); Waves.Reset(); Slow(.25f, 1.6f); BossT = 9; Player->ShakeCam(.9f); UE_LOG(LogTemp, Display, TEXT("EMBER %.1f the great one has fallen, hp %.0f, flasks %d"), RunT, Player->Hp, Player->Flasks);
	Later.Add({ 1.2f, [this] { EndBoss(false); Banner = TEXT("적을 재로 돌려보냈다"); BannerT = 0; Sound(TEXT("mus_victory"), nullptr, .8f); } });
	Later.Add({ 5.4f, [this, Ty] { const auto& D = FEmData::Get(); for (FName N : D.Bosses[Ty].Drop) if (D.Weapons.Contains(N)) { Player->Wield(N); Toast(D.Weapons[N].Name + TEXT("을 손에 쥐었다   ") + Player->PadOr(TEXT("[X]"), TEXT("[←]")) + TEXT(" 무기 바꾸기")); Sound(TEXT("quest_done"), nullptr, .5f); } else { Embered.AddUnique(N); const FString Na = D.Items.FindRef(N); Later.Add({ 3.6f, [this, Na] { Toast(Na + TEXT("을 거두었다")); } }); } } });
}
bool AEmGameMode::CineAt(FMinimalViewInfo& Out) const
{
	if (CineT < 0 || !Boss) return false; const float K = FMath::Clamp(CineT / CineD, 0.f, 1.f), E = K * K * (3 - 2 * K), H = Boss->Height, D = H * 1.9f; const FVector F = EmDir(Boss->Yaw), R(F.Y, -F.X, 0), B = Boss->Feet(); FVector C = B + F * D * (.75f + .55f * E) * 100 + R * H * (.62f - .5f * E) * 100; C.Z = FMath::Max(float(B.Z + H * (.18f + .34f * E) * 100), Floor(C + FVector(0, 0, 100)) + 30);
	const FVector L = B + F * 10 + FVector(0, 0, H * (.45f + .28f * E) * 100); float As = 16.f / 9; if (GEngine && GEngine->GameViewport) { FVector2D S; GEngine->GameViewport->GetViewportSize(S); if (S.Y > 1) As = S.X / S.Y; } Out.Location = C; Out.Rotation = (L - C).Rotation(); Out.FOV = FMath::RadiansToDegrees(2 * FMath::Atan(FMath::Tan(FMath::DegreesToRadians(21.f)) * As)); Out.AspectRatio = As; Out.bConstrainAspectRatio = false; return true;
}
void AEmGameMode::BossTick(float Dt)
{
	for (int32 I = Later.Num() - 1; I >= 0; I--) if ((Later[I].Key -= Dt) <= 0) { auto F = MoveTemp(Later[I].Value); Later.RemoveAt(I); F(); } BossT = FMath::Max(0.f, BossT - Dt);
	for (int32 I = Gleams.Num() - 1; I >= 0; I--) { auto& G = Gleams[I]; G.Age += Dt; if (G.Age > G.Life || !G.L.IsValid()) { if (G.L.IsValid()) G.L->DestroyComponent(); Gleams.RemoveAt(I); } else G.L->SetIntensity(G.I * FMath::Square(1 - G.Age / G.Life)); }
	for (int32 I = Circles.Num() - 1; I >= 0; I--) { auto& C = Circles[I]; C.Age += Dt; if (C.Age > C.Life || !C.D.IsValid()) { if (C.D.IsValid()) C.D->DestroyComponent(); Circles.RemoveAt(I); } else if (C.M.IsValid()) C.M->SetScalarParameterValue(TEXT("K"), C.Age / C.Life); }
	for (int32 I = Waves.Num() - 1; I >= 0; I--)
	{
		auto& W = Waves[I]; const float S0 = W.S; W.S += Dt * 13; const FVector D = EmDir(W.Yaw); for (float S = FMath::CeilToFloat(S0 / .75f) * .75f; S < W.S; S += .75f) { FVector Q = W.From + D * S * 100; Q.Z = Floor(Q + FVector(0, 0, 80)); Flame(Q, .85f); Circle(Q, .8f, 1.6f, 2); if (FMath::RoundToInt(S / .75f) % 3 == 0) { Gleam(Q + FVector(0, 0, 70), 26, 800, .4f); Sound(TEXT("fireball_hit"), W.Owner.Get(), .5f, 1.3f); } if (!W.bHit && Player->Alive() && FVector::Dist2D(Player->GetActorLocation(), Q) < 95 && FMath::Abs(Player->Feet().Z - Q.Z) < 150) { FEmBlow B; B.Dmg = W.Dmg * FEmData::Get().Diff.Dmg; B.Src = W.Owner.Get(); B.Dir = D; B.bFire = true; if (Player->Hurt(B, Player->Chest()) != EEmHit::Dodge) W.bHit = true; } } if (W.S > W.Len) Waves.RemoveAt(I);
	}
	static const bool bShow = FParse::Param(FCommandLine::Get(), TEXT("EmVeil")); if (bShow) { static float Ct = 0; if ((Ct -= Dt) < 0) { Ct = 1.9f; Circle(EmAt(14, 25.3f, 13), 5.2f, 1.9f, 0); Circle(EmAt(22, 25.3f, 13), 2, 1.9f, 2); Circle(EmAt(26, 25.3f, 13), 3, 1.9f, 1); for (auto& V : Veils) V->SetVisibility(true); } } VeilK = FMath::FInterpConstantTo(VeilK, bBossOn || bShow ? 1.f : 0.f, Dt, 1.4f); for (int32 I = 0; I < Veils.Num(); I++) { VeilM[I]->SetScalarParameterValue(TEXT("On"), VeilK); if (VeilK <= 0) Veils[I]->SetVisibility(false); else if (FMath::FRand() < Dt * 16 * VeilK) Embers(Veils[I]->GetComponentLocation() + FVector(0, FMath::FRandRange(-150.f, 150.f), FMath::FRandRange(-170.f, 40.f)), 1, .1f, 1.6f); }
	if (bBossOn && Boss)
	{
		const float To = Boss->Hp / Boss->MaxHp; BossLag = Boss->LastHit > .6f ? FMath::Max(To, BossLag - Dt * .35f) : FMath::Max(BossLag, To);
		if (CineT >= 0) { CineT += Dt; if (CineT >= CineD) { CineT = -1; bPlay = true; Boss->Wake(); Player->Lock = Boss; Player->CamYaw = EmYawOf(Player->GetActorLocation() - Boss->GetActorLocation()); } }
		for (AEmFighter* F : { static_cast<AEmFighter*>(Player.Get()), static_cast<AEmFighter*>(Boss) }) { const FVector A = F->GetActorLocation(); const FVector B(FMath::Clamp(A.X, BossB->X0 * 100, BossB->X1 * 100), FMath::Clamp(A.Y, BossB->Z0 * 100, BossB->Z1 * 100), A.Z); if (!A.Equals(B, .1f)) F->SetActorLocation(B); } return;
	}
	if (!bPlay || !Player->Alive() || DeadT >= 0) return; const FVector P = Player->GetActorLocation() / 100; for (auto* E : Foes) if (E->D.bBoss && E->State == EEm::Wait) if (auto* B = FEmData::Get().Bosses.Find(E->D.Type)) if (P.X > B->X0 + .7f && P.X < B->X1 - .7f && P.Y > B->Z0 + .7f && P.Y < B->Z1 - .7f && FMath::Abs(P.Z - E->GetActorLocation().Z / 100) < 4) { StartBoss(E); return; }
}

void AEmGameMode::Tick(float Dt)
{
	Super::Tick(Dt); if (!Player) return; const float Raw = FMath::Min(.1f, float(FApp::GetDeltaTime())); const double Now = FPlatformTime::Seconds(); RunT += Raw; UGameplayStatics::SetGlobalTimeDilation(this, Now < StopTill ? .02f : Now < SlowTill ? SlowK : 1);
	BossTick(Dt); AtkGap = FMath::Max(0.f, AtkGap - Dt); HurtFlash = FMath::Max(0.f, HurtFlash - Raw * 1.6f); AreaT += Raw; ToastT += Raw; ReadT += Raw; BannerT += Raw; if (DeadT < 0 && Fade > 0 && RunT > 1) Fade = FMath::Max(0.f, Fade - Raw * .8f); for (auto& N : Numbers) N.Age += Raw; Numbers.RemoveAll([](const FEmNumber& N) { return N.Age > 1.1f; });
	if (DeadT >= 0) { DeadT += Raw; if (DeadT > 4.6f) Fade = FMath::Min(1.f, Fade + Raw * 1.6f); if (DeadT > 5.6f) { DeadT = -1; const auto* F = Fires.FindByPredicate([&](const FEmFire& Q) { return Q.Id == LastFire; }); SpawnAll(); FVector A = F ? F->P : Player->Feet(); A = Ground(A.X / 100 + 1.6f, A.Y / 100 + 1.2f); Player->Place(A, 0); Player->Respawn(); BotWay.Reset(); Area.Reset(); } }
	for (int32 I = Shots.Num() - 1; I >= 0; I--) { auto& S = Shots[I]; S.Age += Dt; if (S.Aim.IsValid() && S.Aim->Alive() && S.Age < 1.2f) S.V = FMath::Lerp(S.V.GetSafeNormal(), (S.Aim->Chest() - S.P).GetSafeNormal(), FMath::Min(1.f, Dt * 2.6f)).GetSafeNormal() * 1900; const FVector Q = S.P + S.V * Dt; AEmFoe* Hit = nullptr; for (auto* E : Foes) if (E->Alive() && FVector::Dist2D(Q, E->GetActorLocation()) < (E->Radius + .32f) * 100 && Q.Z > E->Feet().Z - 20 && Q.Z < E->Feet().Z + E->Height * 100 + 20) Hit = E; const bool bEnd = Hit || S.Age > 2.5f || !See(S.P, Q); if (Hit) { FEmBlow B; B.Dmg = S.Dmg; B.Poise = S.Poise; B.Dir = S.V.GetSafeNormal(); B.Src = Player; B.bFire = B.bHeavy = true; Hit->Hurt(B, Q); } S.P = Q; if (S.Light.IsValid()) S.Light->SetWorldLocation(Q); Embers(Q, 4, .09f, .8f); if (bEnd) { Embers(Q, 60, .15f, 5); Dust(Q, 5, .5f); Sound(TEXT("fireball_hit"), Player, .9f); Player->ShakeCam(.35f); if (S.Light.IsValid()) S.Light->DestroyComponent(); Shots.RemoveAt(I); } }
	for (auto& F : Fires) if (F.Light.IsValid() && FVector::Dist(F.P, Player->GetActorLocation()) < 6000) { const float N = FMath::Sin(RunT * 9.1f) * .5f + FMath::Sin(RunT * 15.7f + 1) * .3f; F.Light->SetIntensity((F.bLit ? 70 : 9) * (1 + .14f * N)); if (F.bLit && FMath::FRand() < Dt * 7) Embers(F.P + FVector(0, 0, 60), 1, .2f, 1.2f); }
	const FVector P = Player->GetActorLocation(); const FString A = P.Y > 10400 ? TEXT("난파선 해안") : P.Y > 7000 ? TEXT("절벽 순례길") : P.X > -140 && P.X < 3740 && P.Y > -640 && P.Y < 3240 ? TEXT("침묵의 회랑") : P.X < -2400 && P.Y > 0 && P.Y < 3200 ? TEXT("순례자의 성소") : TEXT("수도원 앞 황야"); if (A != Area && RunT > 2.2f) { Area = A; AreaT = 0; } Lit += ((A == TEXT("침묵의 회랑") ? .3f : 1.f) - Lit) * EmDamp(1.5f, Raw); FindUse(); Guide(Raw);
	const bool bFight = InCombat() && Player->Alive(); const bool bCl = A == TEXT("침묵의 회랑"), bHush = BossT > 0 || DeadT >= 0; const float Vol[] = { P.Y > 10400 ? .6f : P.Y > 7000 ? .28f : .08f, P.Y > 10400 ? .24f : bCl ? .18f : .4f, P.Y > 7000 ? 0 : .1f, bFight || bHush || bCl ? 0 : .4f, (bFight || bBossOn) && !bHush ? (bBossOn ? .6f : .42f) : 0, bCl ? .4f : 0, bCl && !bFight && !bBossOn && !bHush ? .4f : 0, .5f * VeilK }; for (int32 I = 0; I < Loops.Num() && I < UE_ARRAY_COUNT(Vol); I++) if (Loops[I]) { const float V = FMath::FInterpTo(Loops[I]->VolumeMultiplier, FMath::Max(.001f, Vol[I]), Raw, 1.1f); Loops[I]->SetVolumeMultiplier(V); }
	if (bPlay && Player->Alive()) // the sea gives nobody a floor to walk on: it throws the pilgrim back to where the feet were last dry
	{
		const FVector Q = Player->Feet(); static FVector Next = FVector::ZeroVector; static float NextT = 0; if (Q.Z > 20 && Player->Ground()) { if (Dry.IsZero()) Dry = Next = Q; if ((NextT += Dt) > 1.5f) { NextT = 0; Dry = Next; Next = Q; } } else if (Q.Z < -130 && !Dry.IsZero()) { Player->Hp -= 60; Next = Dry; NextT = 0; Player->Place(Dry, Player->Yaw + PI); Fade = 1; Sound(TEXT("hurt_player"), nullptr, .7f); if (Player->Hp <= 0) Player->Die(); else Toast(TEXT("파도가 몸을 뭍으로 밀어냈다")); UE_LOG(LogTemp, Display, TEXT("EMBER %.1f thrown back by the sea to (%.0f, %.0f)"), RunT, Dry.X / 100, Dry.Y / 100); }
	}
	static const bool bKeys = FParse::Param(FCommandLine::Get(), TEXT("EmKeys")); if (bKeys) // sends real key events through the player controller, the way a keyboard does, and says what came of them
	{
		static float Kt = -3; static int32 Ki = 0; static FVector From; static bool bDown = false; Kt += Raw; struct FTry { FKey Key; float Hold; const TCHAR* Name; }; static const FTry Try[] = { {EKeys::W, 1.5f, TEXT("W")}, {EKeys::D, 1.f, TEXT("D")}, {EKeys::LeftMouseButton, .1f, TEXT("left button")}, {EKeys::F, .1f, TEXT("F")}, {EKeys::SpaceBar, .1f, TEXT("space")}, {EKeys::RightMouseButton, 1.f, TEXT("right button")}, {EKeys::C, .1f, TEXT("C")}, {EKeys::R, .1f, TEXT("R")}, {EKeys::MouseX, .3f, TEXT("mouse")} };
		auto* C = Cast<APlayerController>(Player->GetController()); static float Yaw0 = 0; static TSet<int32> Seen; if (Ki >= UE_ARRAY_COUNT(Try)) FPlatformMisc::RequestExit(false);
		else if (Kt > 0) { const auto& Q = Try[Ki]; const bool bAxis = Q.Key == EKeys::MouseX; if (!bDown) { bDown = true; From = Player->Feet(); Yaw0 = Player->CamYaw; Seen.Reset(); if (!bAxis) C->InputKey(FInputKeyEventArgs::CreateSimulated(Q.Key, IE_Pressed, 1)); } if (bAxis && Kt < Q.Hold) C->InputKey(FInputKeyEventArgs::CreateSimulated(Q.Key, IE_Axis, 4)); Seen.Add(int32(Player->State)); if (Kt > Q.Hold && Kt - Raw <= Q.Hold && !bAxis) C->InputKey(FInputKeyEventArgs::CreateSimulated(Q.Key, IE_Released, 0));
			if (Kt > Q.Hold * .8f && Kt - Raw <= Q.Hold * .8f) { UE_LOG(LogTemp, Display, TEXT("EMBER key %s held: guard %d crouch %d"), Q.Name, Player->bGuard, Player->bCrouch); } if (Kt > Q.Hold + 1.6f) { FString St; for (int32 X : Seen) St += FString::Printf(TEXT("%d "), X); UE_LOG(LogTemp, Display, TEXT("EMBER key %s: moved %.2f m, camera turned %.2f, states %s, crouch %d, flasks %d, hp %.0f"), Q.Name, FVector::Dist2D(From, Player->Feet()) / 100, EmWrap(Player->CamYaw - Yaw0), *St, Player->bCrouch, Player->Flasks, Player->Hp); Kt = 0; bDown = false; Ki++; } }
	}
	if (bTour) Tour(Raw); if (bBot) Bot(Dt);
}

// the way teaches: one line at a time, only while it is needed, never again once done
void AEmGameMode::Guide(float Dt)
{
	LessonT -= Dt; LessonGap -= Dt; auto* P = Player.Get(); if (!P->Alive() || !bPlay) return; if (LessonT > 0) { if (P->Did.Contains(LessonId)) { LessonT = FMath::Min(LessonT, .4f); LessonGap = 1; } return; } if (Near.Do || AreaT < 4 || BannerT < 4 || ReadT < 9) return;
	AEmFoe* F = nullptr; AEmFoe* Bk = nullptr; float Fd = 99, Bd = 13; for (auto* E : Foes) { if (!E->Alive()) continue; const float D = E->Flat(P); if (!E->Unaware() && D < Fd) { F = E; Fd = D; } if (E->Unaware() && D < Bd && (E->State == EEm::Sleep || FMath::Abs(E->AngleTo(P->GetActorLocation())) > 1.6f)) { Bk = E; Bd = D; } }
	auto K = [&](const TCHAR* A, const TCHAR* B) { return P->PadOr(A, B); }; struct FL { FName Id; bool bWhen; float Wait; int32 Max; FString T; }; const FL L[] = {
		{ "flask", P->Did.Contains("move") && P->Flasks > 0 && Fires.ContainsByPredicate([](const FEmFire& Q) { return Q.bLit; }) && P->Hp < P->MaxHp * .5f, 1.5f, 4, K(TEXT("[R]"), TEXT("[X]")) + TEXT("  재의 성배로 상처를 달랜다") },
		{ "move", P->Still > 2.5f, 0, 9, K(TEXT("[W A S D]"), TEXT("[왼쪽 막대]")) + TEXT("  걸음을 옮긴다") }, { "look", P->Did.Contains("move") && P->Vel.Size2D() > 1, 2, 3, K(TEXT("[마우스]"), TEXT("[오른쪽 막대]")) + TEXT("  주위를 둘러본다") },
		{ "light", F && Fd < 3.8f, .9f, 6, K(TEXT("[왼쪽 단추]"), TEXT("[RB]")) + TEXT("  베어 낸다") }, { "guard", P->HitsTaken >= 2 && Fd < 7, .5f, 4, K(TEXT("[오른쪽 단추]"), TEXT("[LB]")) + TEXT("  방패를 들어 막는다") }, { "roll", F && F->Soft.Moves.Contains(2) && !F->Soft.bWall && Fd < 9, .5f, 3, K(TEXT("[스페이스]"), TEXT("[B]")) + TEXT("  뛰어드는 적은 옆으로 굴러 피한다") },
		{ "heavy", P->ShieldHits >= 2 && Fd < 6, .3f, 4, K(TEXT("[F]"), TEXT("[RT]")) + TEXT("  온 힘으로 내리쳐 방패를 무너뜨린다") }, { "lock", P->Did.Contains("light") && F && Fd < 9 && !OnScreen(F), .6f, 3, K(TEXT("[Q]"), TEXT("[오른쪽 막대 누르기]")) + TEXT("  적에게서 눈을 떼지 않는다") }, { "parry", P->Blocks >= 3 && Fd < 7, .5f, 3, FString(TEXT("무기가 번쩍이는 순간 방패를 들면 튕겨 낸다")) },
		{ "crouch", Bk && Bd > 3 && !F, .6f, 3, K(TEXT("[C]"), TEXT("[왼쪽 막대 누르기]")) + TEXT("  웅크리면 발소리가 죽는다") }, { "stab", StabTarget() != nullptr, .1f, 9, K(TEXT("[왼쪽 단추]"), TEXT("[RB]")) + TEXT("  암살") }, { "sp", P->Did.Contains("light") && Stat.Kills >= 4 && Fd > 7 && Fd < 21, .6f, 2, K(TEXT("[1]"), TEXT("[Y]")) + TEXT("  성화를 던져 먼저 친다") }, { "sprint", P->Did.Contains("move") && P->Travel > 45 && !F && !Bk && P->Vel.Size2D() > 3.3f, 1, 3, K(TEXT("[Shift]"), TEXT("[LT]")) + TEXT("  누른 채 나아가면 달린다") } };
	for (auto& Q : L) { float& W = Wait.FindOrAdd(Q.Id); if (P->Did.Contains(Q.Id) || !Q.bWhen) { W = FMath::Min(W, 0.f); continue; } W += Dt; if (W > Q.Wait && LessonGap <= 0 && Shown.FindRef(Q.Id) < Q.Max) { Shown.FindOrAdd(Q.Id)++; W = -12; Lesson = Q.T; LessonId = Q.Id; LessonT = 6; LessonGap = 2; return; } }
}

// ---------------------------------------------------------------- checks: pictures and a player made of rules
void AEmGameMode::Shot(const FString& N) { FScreenshotRequest::RequestScreenshot(ShotDir / N + TEXT(".png"), true, false); }
void AEmGameMode::Tour(float Dt)
{
	static const float Tk = FParse::Param(FCommandLine::Get(), TEXT("EmFast")) ? .22f : 1; static TArray<FString> L; static TWeakObjectPtr<ACameraActor> Cam; auto* C = Cast<APlayerController>(Player->GetController()); if (TourI < 0) { FFileHelper::LoadFileToStringArray(L, *(FPaths::ProjectSavedDir() / TEXT("tour.txt"))); L.RemoveAll([](const FString& S) { return S.TrimStartAndEnd().IsEmpty(); }); Cam = GetWorld()->SpawnActor<ACameraActor>(); Cam->GetCameraComponent()->SetConstraintAspectRatio(false); C->SetViewTarget(Cam.Get()); TourI = 0; TourT = -6; Fade = 0; Player->Hp = Player->MaxHp; bPlay = false; }
	if (TourI >= L.Num()) { if (TourT > 1) FPlatformMisc::RequestExit(false); TourT += Dt; return; } TArray<FString> V; L[TourI].ParseIntoArrayWS(V); auto F = [&](int32 I) { return V.IsValidIndex(I) ? FCString::Atof(*V[I]) : 0.f; }; Fade = 0; // name x y z (browser metres, y = height above the ground if it starts with +)  yaw (browser)  pitch  fov
	FVector P = EmAt(F(1), F(2), F(3)); if (V[2].StartsWith(TEXT("+"))) P.Z = Ground(F(1), F(3)).Z + F(2) * 100; Cam->SetActorLocationAndRotation(P, FRotator(F(5), 90 - FMath::RadiansToDegrees(F(4)), 0)); Cam->GetCameraComponent()->SetFieldOfView(V.Num() > 6 ? F(6) : 75); const float Was = TourT; TourT += Dt; FrameSum += Dt; Frames++; if (Was < 2.2f && TourT >= 2.2f && FParse::Param(FCommandLine::Get(), TEXT("EmProfile"))) C->ConsoleCommand(TEXT("ProfileGPU")); if (Was < 2.6f * Tk && TourT >= 2.6f * Tk) { Shot(V[0]); UE_LOG(LogTemp, Display, TEXT("EMBER shot %s: %.1f ms a frame, GPU %.1f ms"), *V[0], FrameSum / Frames * 1000, FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles())); } if (TourT > 3 * Tk) { TourT = 0; TourI++; FrameSum = 0; Frames = 0; }
}
void AEmGameMode::Bot(float Dt)
{
	auto* P = Player.Get(); P->bBot = true; auto& In = P->In; const FEmInput Old = In; In = FEmInput(); BotT += FApp::GetDeltaTime(); BotShot += FApp::GetDeltaTime(); FrameSum += FApp::GetDeltaTime(); FrameMax = FMath::Max(FrameMax, float(FApp::GetDeltaTime())); Frames++; auto Press = [&](EKey K) { if (!Old.Down[int(K)]) In.Down[int(K)] = In.Pressed[int(K)] = true; }; auto Stick = [&](const FVector& D, float Kk = 1) { const float C = FMath::Cos(P->CamYaw), S = FMath::Sin(P->CamYaw); const FVector N = D.GetSafeNormal2D(); In.Move = FVector2D(C * N.X - S * N.Y, -S * N.X - C * N.Y) * Kk; };
	static float ShotEvery = 0; static bool bInit = false; if (!bInit) { bInit = true; FParse::Value(FCommandLine::Get(), TEXT("EmEvery="), ShotEvery); } if (ShotEvery > 0 && BotShot > ShotEvery) { BotShot = 0; Shot(FString::Printf(TEXT("bot_%04d"), int32(BotT * 10))); }
	if (Frames >= 600) { UE_LOG(LogTemp, Display, TEXT("EMBER %.0f s: %.1f ms a frame (worst %.0f), GPU %.1f ms, at (%.0f, %.0f, %.0f) step %d hp %.0f st %.0f state %d; kills %d hit %d dodge %d block %d parry %d stun %d deaths %d"), BotT, FrameSum / Frames * 1000, FrameMax * 1000, FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()), P->Feet().X / 100, P->Feet().Z / 100, P->Feet().Y / 100, BotStep, P->Hp, P->Stam, int32(P->State), Stat.Kills, Stat.Hits, Stat.Dodges, Stat.Blocks, Stat.Parries, Stat.Stuns, Stat.Deaths); FrameSum = FrameMax = 0; Frames = 0; }
	static const TArray<FVector2D> Way = FParse::Param(FCommandLine::Get(), TEXT("EmGolem")) ? TArray<FVector2D>{ {8, 70}, {14, 63} } : TArray<FVector2D>{ {-33.5, 122.4}, {-8, 126.5}, {9, 128}, {21, 120.5}, {26.6, 117}, {29.6, 104.6}, {14, 90}, {5.5, 82.5}, {2.5, 75.5}, {-4, 61.4}, {-1.6, 55.4}, {-10.5, 43.9}, {13.4, 24.2}, {4.8, 13}, {12, 13} }; if (!P->Alive() || RunT < 2) return;
	static bool bFrom = false; if (!bFrom) { bFrom = true; if (FParse::Value(FCommandLine::Get(), TEXT("EmFrom="), BotStep)) { BotStep = FMath::Clamp(BotStep, 1, Way.Num() - 1); if (BotStep > 12) LastFire = TEXT("clois"); P->Place(Ground(Way[BotStep - 1].X, Way[BotStep - 1].Y), 0); return; } }
	if (FParse::Param(FCommandLine::Get(), TEXT("EmIdle"))) { static float Gone = 0; if ((Gone += Dt) > 60 || Stat.Deaths > 1) FPlatformMisc::RequestExit(false); if (InCombat() || BotStep >= Way.Num()) return; } // stands still and lets itself be beaten: blows, death and return
	AEmFoe* F = nullptr; float Fd = 14; for (auto* E : Foes) if (E->Alive() && !E->Unaware() && E->State != EEm::Wait && E->Flat(P) < Fd) { F = E; Fd = E->Flat(P); }
	if (F)
	{
		if (!P->Lock.IsValid() && P->State == EEm::Free) Press(EKey::Lock); const FVector To = F->GetActorLocation() - P->GetActorLocation(); const float Gap = Fd - F->Radius - P->Radius; const bool bIn = F->HitIn >= 0 && F->HitIn < .2f && Gap < 3.4f; if (F->HitIn >= 0 && F->HitIn < .16f && Gap < 3.4f) BotGuard = .5f; BotGuard -= Dt;
		if (P->Hp < P->MaxHp * .42f && P->Flasks > 0 && Gap > 2.2f && F->State != EEm::Attack) Press(EKey::Flask); else if (F->D.bElite && bIn) { Stick(FVector::CrossProduct(To, FVector::UpVector)); Press(EKey::Roll); } else if (BotGuard > 0) In.Down[int(EKey::Guard)] = true; else if (F->State == EEm::Stun && Gap < 1.6f) Press(EKey::Light); else if (Gap > 7 && P->Fp >= 14 && P->State == EEm::Free) Press(EKey::Flame); else if (Gap > 1.1f) Stick(To); else if (P->Stam > 25 && !(F->HitIn >= 0 && F->HitIn < .55f)) Press(F->bGuarding ? EKey::Heavy : EKey::Light); BotWay.Reset(); return;
	}
	if (P->Hp < P->MaxHp * .5f && P->Flasks > 0 && P->State == EEm::Free) { Press(EKey::Flask); return; } if (BotStep >= Way.Num()) { static float End = 0; End += Dt; if (End > (Beaten.Num() ? 11 : 4)) { UE_LOG(LogTemp, Display, TEXT("EMBER bot finished in %.0f s: kills %d hit %d dodge %d block %d parry %d stun %d deaths %d souls %d"), BotT, Stat.Kills, Stat.Hits, Stat.Dodges, Stat.Blocks, Stat.Parries, Stat.Stuns, Stat.Deaths, P->Souls); FPlatformMisc::RequestExit(false); } return; }
	const FVector Goal = Ground(Way[BotStep].X, Way[BotStep].Y); if (auto* S = StabTarget()) { Press(EKey::Light); return; } if (FVector::Dist2D(Goal, P->GetActorLocation()) < 160) { if (Near.Do && (BotStep == 0 || BotStep == 11 || BotStep == 12)) { Press(EKey::Use); } UE_LOG(LogTemp, Display, TEXT("EMBER %.0f s reached %d"), BotT, BotStep); BotStep++; BotWay.Reset(); BotPath = 0; return; }
	if ((BotPath -= Dt) <= 0 || !BotWay.Num()) { BotPath = 1.5f; auto* Pa = UNavigationSystemV1::FindPathToLocationSynchronously(GetWorld(), P->Feet(), Goal); if (Pa && Pa->IsValid() && Pa->PathPoints.Num() > 1) { BotWay = Pa->PathPoints; BotWay.RemoveAt(0); if (Pa->IsPartial()) UE_LOG(LogTemp, Warning, TEXT("EMBER partial path to %d"), BotStep); } else { BotWay = { Goal }; UE_LOG(LogTemp, Warning, TEXT("EMBER no path to %d"), BotStep); } }
	while (BotWay.Num() > 1 && FVector::Dist2D(BotWay[0], P->GetActorLocation()) < 60) BotWay.RemoveAt(0); bool bSneak = false; for (auto* E : Foes) if (E->Alive() && E->Unaware() && E->Flat(P) < 6) { bSneak = true; static float Again = 0; if ((Again -= Dt) <= 0) { Again = .5f; auto* Pa = UNavigationSystemV1::FindPathToLocationSynchronously(GetWorld(), P->Feet(), E->Feet()); if (Pa && Pa->IsValid() && Pa->PathPoints.Num() > 1) { BotWay = Pa->PathPoints; BotWay.RemoveAt(0); } BotPath = 1.5f; } } if (bSneak != P->bCrouch) Press(EKey::Crouch); Stick(BotWay[0] - P->GetActorLocation()); In.Look.X = FMath::Clamp(EmWrap(P->CamYaw - EmYawOf(P->GetActorLocation() - BotWay[0])), -1.f, 1.f) * .05f;
	if (FVector::Dist2D(BotLast, P->GetActorLocation()) < 15) { if ((BotStuck += Dt) > 2) { UE_LOG(LogTemp, Warning, TEXT("EMBER stuck at (%.1f, %.1f, %.1f)"), P->Feet().X / 100, P->Feet().Z / 100, P->Feet().Y / 100); { FHitResult H; const FVector C0 = P->GetActorLocation() + FVector(0, 0, 5), Dn = (BotWay[0] - C0).GetSafeNormal2D(); const auto* Cc = P->GetCapsuleComponent(); FCollisionQueryParams Q; Q.AddIgnoredActor(P); const bool bHit = GetWorld()->SweepSingleByChannel(H, C0, C0 + Dn * 60, FQuat::Identity, ECC_Pawn, Cc->GetCollisionShape(), Q); UE_LOG(LogTemp, Warning, TEXT("EMBER   next (%.1f, %.1f, %.1f) of %d; %s; normal %s at %s, start inside %d, wish %.2f, capsule %.0f x %.0f, ground %d"), BotWay[0].X / 100, BotWay[0].Z / 100, BotWay[0].Y / 100, BotWay.Num(), bHit ? *GetPathNameSafe(H.GetComponent()).Right(60) : TEXT("nothing"), *H.ImpactNormal.ToCompactString(), *((H.ImpactPoint - P->Feet()) / 100).ToCompactString(), H.bStartPenetrating, In.Move.Size(), Cc->GetScaledCapsuleRadius(), Cc->GetScaledCapsuleHalfHeight(), P->Ground()); } BotStuck = 0; Press(EKey::Roll); } } else { BotStuck = 0; BotLast = P->GetActorLocation(); }
}
