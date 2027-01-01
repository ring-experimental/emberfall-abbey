#include "EmberMoth.h"
#include "EmberWake.h"
#include "EmberDeep.h"
#include "EmberFx.h"
#include "EmberGameMode.h"
#include "EmberPilgrim.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Async/ParallelFor.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "EngineUtils.h"
#include "RHIStats.h"
#include "RenderTimer.h"

static constexpr float CUE = .42f; static float Rr(float A, float B) { return FMath::FRandRange(A, B); } static float Cl(float X, float A = 0, float B = 1) { return FMath::Clamp(X, A, B); } static float Sm(float X) { X = Cl(X); return X * X * (3 - 2 * X); }
// ---- the hall she lives in: all that ties her to one room. To move her, change this (metres, in the coordinates of the stage; its middle is 0, 0)
static const TCHAR* const HallKey = TEXT("belfry"); static const FVector2D BowlAt[] = { { 0, 8.4 }, { 7.27, 4.2 }, { 7.27, -4.2 }, { 0, -8.4 }, { -7.27, -4.2 }, { -7.27, 4.2 } }; static constexpr float BowlH = 1.1f; // the plinths: their places, their height
static const uint8 WholeOf[] = { 0b010010, 0b010101, 0b110110, 0b111111 }; // which bowls are whole when there are 2, 3, 4, 6: never all on one side
static const FVector2D RestAt(1.75, -6.75), StartAt(-2.6, 10.6), BellAt(2, -9.6); static constexpr float StartYaw = 2.95f, BellR = 330, Rim = 1090, Wall = 1130; // where she waits and he begins; the bell she keeps off; how far from the middle she and the small ones fly (cm)

static const FLinearColor Hot(1, .47f, .15f), Pale(.55f, .62f, .78f); 
static TWeakObjectPtr<AEmBowls> GBowls; 
static TWeakObjectPtr<AEmSwarm> GSwarm;
static void Perf(const TCHAR* W, float T, int32 N, float Own) // -EmPerf: what a frame costs, twice a second
{
	static const bool b = FParse::Param(FCommandLine::Get(), TEXT("EmPerf")); if (!b) return; static double At = 0, G = 0, R = 0, U = 0, O = 0, Mx = 0; static int32 K = 0; const double Gt = FPlatformTime::ToMilliseconds(GGameThreadTime); G += Gt; Mx = FMath::Max(Mx, Gt); R += FPlatformTime::ToMilliseconds(GRenderThreadTime); U += FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()); O += Own; K++; const double Now = FPlatformTime::Seconds(); if (Now - At < .5) return;
	UE_LOG(LogTemp, Display, TEXT("EMBER perf %s %.1f s, %d moths: GPU %.2f game %.2f (worst %.1f) render %.2f swarm %.3f ms, %d frames"), W, T, N, U / K, G / K, Mx, R / K, O / K, K); At = Now; G = R = U = O = Mx = 0; K = 0;
}
static FString Told_(const float* S, int32 Sips, int32 Lits);
static float Few_() { int32 N = 0; if (GBowls.IsValid()) for (auto& Q : GBowls->B) N += Q.bWhole; return FMath::Max(1, N); }
static bool Log() { static const bool b = FParse::Param(FCommandLine::Get(), TEXT("EmFight")); return b; }

// ---------------------------------------------------------------- the bowls
AEmBowls::AEmBowls() { PrimaryActorTick.bCanEverTick = true; RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); }
void AEmBowls::Lay()
{
	auto* Gm = GetWorld()->GetAuthGameMode<AEmGameMode>(); auto* Me = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Emberfall/Props/firepit/firepit/StaticMeshes/firepit.firepit")), *Set = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Emberfall/Props/firepit_set/firepit_set/StaticMeshes/firepit_set.firepit_set")); auto* Ns = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/RuinedCrypt/Effects/Fire_01/ns_Fire_01_03_Small.ns_Fire_01_03_Small"));
	const int32 K = Few(Gm->Opt.Diff); const uint8 Bits = WholeOf[K == 2 ? 0 : K == 3 ? 1 : K == 4 ? 2 : 3]; auto* Rk = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Emberfall/Props/rocksB/rocksB/StaticMeshes/rocksB.rocksB"));
	for (const auto& Q : BowlAt) { FEmBowl N; N.bWhole = Bits >> B.Num() & 1; N.P = Gm->Deep->At(Q.X, BowlH, Q.Y); N.Ph = B.Num() * 1.7f; auto* C = NewObject<UStaticMeshComponent>(this); C->SetupAttachment(RootComponent); C->SetStaticMesh(N.bWhole && Set ? Set : Me); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCanEverAffectNavigation(false); C->RegisterComponent(); C->SetWorldLocationAndRotation(N.P, FRotator(0, B.Num() * 77, 0)); C->SetWorldScale3D(FVector(N.bWhole ? .69f : .82f)); // let into the plinth: only the ring of stones stands above it
		if (!N.bWhole) { const FVector In = (Gm->Deep->At(0, BowlH, 0) - N.P).GetSafeNormal2D(), Sd(-In.Y, In.X, 0); C->SetWorldLocationAndRotation(N.P + In * 128 + Sd * 22 - FVector(0, 0, 62), FQuat(Sd, FMath::DegreesToRadians(64.f)) * FQuat(FVector::UpVector, B.Num() * 1.3f)); if (Rk) { auto* R = NewObject<UStaticMeshComponent>(this); R->SetupAttachment(RootComponent); R->SetStaticMesh(Rk); R->SetCollisionEnabled(ECollisionEnabled::NoCollision); R->SetCanEverAffectNavigation(false); R->RegisterComponent(); const float Rs = 105 / FMath::Max(20.f, float(Rk->GetBounds().BoxExtent.GetMax())); R->SetWorldLocationAndRotation(N.P + In * 150 - Sd * 45 - FVector(0, 0, 108), FRotator(0, B.Num() * 71, 0)); R->SetWorldScale3D(FVector(Rs, Rs, Rs * .7f)); } B.Add(N); continue; } // thrown down from its plinth, which stands bare
		auto* L = NewObject<UPointLightComponent>(this); L->SetupAttachment(RootComponent); L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(0); L->SetLightColor(Hot); L->SetAttenuationRadius(1150); L->SetSourceRadius(12); L->SetSoftSourceRadius(30); L->SetCastShadows(false); L->SetVolumetricScatteringIntensity(1.4f); L->SetVisibility(false); L->RegisterComponent(); L->SetWorldLocation(N.P + FVector(0, 0, 150)); N.L = L; if (Ns) { auto* F = UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Ns, N.P + FVector(0, 0, 8), FRotator::ZeroRotator, FVector(1.1f), false, false); N.F = F; } B.Add(N); }
}
int32 AEmBowls::Few(FName Df) { int32 K = 0; if (FParse::Value(FCommandLine::Get(), TEXT("EmBowls="), K)) return K; return Df == TEXT("master") ? 2 : Df == TEXT("hard") ? 3 : Df == TEXT("skilled") ? 4 : 6; }
bool AEmBowls::Light(int32 I, bool bQuiet) { auto& Q = B[I]; if (!Q.bWhole || Q.Ash > 0 || Q.Fuel > .8f) return false; Q.Fuel = 1; if (!bQuiet) { auto* Gm = GetWorld()->GetAuthGameMode<AEmGameMode>(); Gm->SoundAt(TEXT("shrine_light"), Q.P, .8f, 1.15f); Gm->Embers(Q.P + FVector(0, 0, 50), 46, .3f, 3); if (Log()) UE_LOG(LogTemp, Display, TEXT("EMBER moth: bowl %d lit"), I); if (auto* E = M.Get()) E->Startle(I); } return true; }
void AEmBowls::Eat(int32 I, float K) { auto& Q = B[I]; if (Q.Fuel <= 0) return; Q.Fuel -= K; if (Q.Fuel <= .12f) Out(I); }
void AEmBowls::Out(int32 I) { auto& Q = B[I]; if (Q.Fuel <= 0) return; Q.Fuel = 0; const FName D = GetWorld()->GetAuthGameMode<AEmGameMode>()->Opt.Diff; Q.Ash = D == TEXT("master") ? 17 : D == TEXT("hard") ? 14 : D == TEXT("skilled") ? 11 : 7; auto* Gm = GetWorld()->GetAuthGameMode<AEmGameMode>(); Gm->Dust(Q.P + FVector(0, 0, 40), 6, .5f); Gm->SoundAt(TEXT("whoosh_light"), Q.P, .5f, .6f); }
int32 AEmBowls::Nearest(const FVector& W, bool bBurning) const { int32 N = -1; float D = 1e9f; for (int32 I = 0; I < B.Num(); I++) if (B[I].bWhole && (!bBurning || B[I].Burns())) if (const float L = FVector::Dist2D(W, B[I].P); L < D) { D = L; N = I; } return N; }
void AEmBowls::Tick(float Dt)
{
	Super::Tick(Dt); auto* Gm = GetWorld()->GetAuthGameMode<AEmGameMode>(); const float T = GetWorld()->GetTimeSeconds(); auto* E = M.Get();
	for (int32 I = 0; I < B.Num(); I++)
	{
		auto& Q = B[I]; Q.Ash = FMath::Max(0.f, Q.Ash - Dt); if (Q.Fuel > 0) { Q.Fuel -= Dt / 75; if (Q.Fuel <= .12f) Out(I); } if (Q.bWhole) for (auto& S : Gm->Shots) if (FVector::Dist2D(S.P, Q.P) < 105 && FMath::Abs(S.P.Z - Q.P.Z - 40) < 110) Light(I); // a flame that flies past is enough
		float To = Q.Fuel > 0 ? .55f + .45f * Q.Fuel : 0; if (To > 0 && E && E->Alive() && E->State != EEm::Wait) To *= 1 - .5f * Cl(1.6f - FVector::Dist2D(E->GetActorLocation(), Q.P) / 330); Q.See += (To - Q.See) * EmDamp(To > Q.See ? 5 : 3, Dt); const bool bNow = Q.See > .02f;
		if (auto* L = Q.L.Get()) { if (L->IsVisible() != bNow) L->SetVisibility(bNow); if (bNow) L->SetIntensity(52 * Gm->Lit * Q.See * (1 + .09f * FMath::Sin(T * 9.7f + Q.Ph) + .06f * FMath::Sin(T * 17.3f + Q.Ph * 2))); } if (auto* F = Q.F.Get()) { const bool bF = Q.Fuel > 0; if (bF != Q.bOn) { Q.bOn = bF; if (bF) F->Activate(true); else F->Deactivate(); } if (bF) F->SetWorldScale3D(FVector(.55f + .75f * Q.See)); }
		if (Q.Fuel > 0 && FMath::FRand() < Dt * 5) Gm->Embers(Q.P + FVector(0, 0, 55), 1, .2f, 1.2f);
	}
}

// ---------------------------------------------------------------- the way in
bool AEmMoth::Asked() { static const bool b = FParse::Param(FCommandLine::Get(), TEXT("EmMoth")); return b; }
void AEmMoth::Prepare(AEmGameMode& G)
{
	auto* Pl = G.Player.Get(); G.Rec = FEmRec(); G.Rec.Level = 30; for (FName K : { TEXT("vig"), TEXT("str"), TEXT("end"), TEXT("fai") }) G.Rec.Stats.Add(K, 22); G.Rec.Spells = { TEXT("flame"), TEXT("nova"), TEXT("bless") }; for (FName K : { TEXT("nun"), TEXT("monk"), TEXT("veil"), TEXT("ended"), TEXT("b.fall"), TEXT("b.seen"), TEXT("b.small") }) G.Rec.F.Add(K, 1); for (FName K : { TEXT("overlord"), TEXT("troll"), TEXT("stelae") }) G.Beaten.Add(K);
	for (FName W : { TEXT("bastard"), TEXT("tuner") }) { Pl->Owned.AddUnique(W); G.Rec.Up.Add(W, 5); } Pl->Wield("tuner"); Pl->MaxFlasks = 7; Pl->MaxFpFlasks = 5; Pl->Refit(); Pl->Restore(); G.GoTo("deep"); G.LastFire = "deep"; G.Ahead(); G.SpawnAll(); Pl->Place(G.BesideFire(), 0); Pl->Respawn(); G.Toasts.Reset(); G.ToastT = 9; if (G.Deep) G.Deep->ToSpot(StartAt.X, 0, StartAt.Y, StartYaw); Pl->CamPitch = -.02f; G.Scr = EScr::Play; G.bPlay = true; G.Fade = 1; if (int32 Fx; FParse::Value(FCommandLine::Get(), TEXT("EmFx="), Fx)) { G.Opt.Grp[4] = FMath::Clamp(Fx, 0, 2); G.Picture(); } G.Slot += TEXT("_moth"); /* what is changed in the menu here stays here */ // bBegun stays false: nothing of this is ever written down
	if (!G.bAuto) if (auto* C = Cast<APlayerController>(Pl->GetController())) { C->SetInputMode(FInputModeGameOnly()); C->SetShowMouseCursor(false); } Pl->Swallow(); UE_LOG(LogTemp, Display, TEXT("EMBER moth: the trial begins, difficulty %s, hp %.0f"), *G.Opt.Diff.ToString(), Pl->MaxHp);
}
void AEmMoth::Put(AEmGameMode& G)
{
	auto* De = G.Deep.Get(); if (!De || (De->Key != HallKey && De->Key != TEXT("walk"))) return; for (int32 I = G.Foes.Num() - 1; I >= 0; I--) if (auto* E = G.Foes[I]; E && E->D.Type == TEXT("odran")) { G.Foes.RemoveAt(I); G.FoesHeld.Remove(E); E->Destroy(); } // he keeps out of this
	if (!De->Lesser.ContainsByPredicate([](const FEmBoss& B) { return B.At.Type == TEXT("moth"); })) { FEmBoss B = De->BossDef; B.At.Type = "moth"; B.Drop.Reset(); De->Lesser.Add(B); } G.Beaten.Remove("moth");
	if (FParse::Param(FCommandLine::Get(), TEXT("EmEmpty"))) return; /* the bare hall, to measure against */ if (GSwarm.IsValid()) GSwarm->Destroy(); if (GBowls.IsValid()) GBowls->Destroy(); GBowls = G.GetWorld()->SpawnActor<AEmBowls>(); GBowls->Lay(); { int32 K = 0; for (int32 I : { 0, 2, 4, 1, 5 }) if (K < 3 && GBowls->Light(I, true)) K++; }
	FEmSpawn S; S.Type = "moth"; const FVector W = De->At(RestAt.X, 0, RestAt.Y) /* on the mouth of the bell, her back to the hall */; S.X = W.X / 100; S.Z = W.Y / 100; S.Yaw = 0; if (auto* E = Cast<AEmMoth>(G.SpawnFoe(S, W))) { E->Mid = De->At(0, 0, 0); GBowls->M = E; if (De->Key == TEXT("walk")) E->Hp = E->MaxHp = 14500; for (auto& L : De->Lamps) E->Lamp0.Add(L.I); }
}
void AEmMoth::Offer(AEmGameMode& G, TFunctionRef<void(const FVector&, float, const FString&, TFunction<void()>)> Try)
{
	if (!GBowls.IsValid()) return; for (int32 I = 0; I < GBowls->B.Num(); I++) { const auto& Q = GBowls->B[I]; if (!Q.bWhole || Q.Fuel > .55f) continue; if (Q.Ash > 0) Try(Q.P, 2.35f, TEXT("화로가 나방 가루에 덮여 있다"), [&G] { G.Toast(TEXT("가루가 가라앉으면 다시 불이 붙는다")); }); else Try(Q.P, 2.35f, TEXT("화로에 불을 붙이기"), [I] { if (GBowls.IsValid()) GBowls->Light(I); }); }
	if (!Asked()) return; auto* E = GBowls->M.Get(); if (E && !E->Alive() && E->bGone && G.Deep) Try(G.Deep->At(0, 0, 0), 3, TEXT("나방을 다시 부르기"), [&G] { G.SpawnAll(); G.Player->Restore(); });
}

// plays the trial by itself (-EmMoth -EmBot): flame while she is dark, steel while she burns, a bowl when there is no flame left
void AEmMoth::Bot(AEmGameMode& G, float Bt, TFunctionRef<void(EKey)> Press, TFunctionRef<void(const FVector&, float)> Stick)
{
	auto* Pl = G.Player.Get(); auto* E = GBowls.IsValid() ? GBowls->M.Get() : nullptr; static float End = 0, T0 = 0; auto& In = Pl->In; if (!E || !E->Alive()) { End += FApp::GetDeltaTime(); static bool bTwice = FParse::Param(FCommandLine::Get(), TEXT("EmTwice")); if (bTwice && E && E->bGone && End > 11) { const FVector W = G.Deep->At(0, 0, 0) - Pl->GetActorLocation(); if (W.Size2D() > 150) Stick(W, 1); else { Press(EKey::Use); bTwice = false; End = 0; UE_LOG(LogTemp, Display, TEXT("EMBER moth: calls again, a swarm still flying %d"), GSwarm.IsValid()); } return; } if (End > 22) { int32 Left = 0; for (TActorIterator<AEmSwarm> It(G.GetWorld()); It; ++It) Left++; UE_LOG(LogTemp, Display, TEXT("EMBER moth: swarms left in the hall %d"), Left); UE_LOG(LogTemp, Display, TEXT("EMBER moth: bot done, fight %.0f s, deaths %d hits %d dodges %d parries %d stuns %d, hp %.0f flasks %d %d, saved %d"), Bt - T0 - 22, G.Stat.Deaths, G.Stat.Hits, G.Stat.Dodges, G.Stat.Parries, G.Stat.Stuns, Pl->Hp, Pl->Flasks, Pl->FpFlasks, G.bBegun); FPlatformMisc::RequestExit(false); } return; }
	static const bool bStand = FParse::Param(FCommandLine::Get(), TEXT("EmStand")), bParry = FParse::Param(FCommandLine::Get(), TEXT("EmParry")); const FVector To = E->GetActorLocation() - Pl->GetActorLocation(); const float Gap = E->Dist() - E->Radius - Pl->Radius; if (E->State == EEm::Wait || E->State == EEm::Intro) { T0 = Bt; if (E->State == EEm::Wait) Stick(To, 1); return; } static const bool bQuick = FParse::Param(FCommandLine::Get(), TEXT("EmQuick")); if (bQuick) { E->Hp = FMath::Min(E->Hp, 60.f); Pl->Hp = Pl->MaxHp; } End = 0; static const bool bNoFp = FParse::Param(FCommandLine::Get(), TEXT("EmNoFp")); if (bNoFp) { Pl->Fp = 0; Pl->FpFlasks = 0; } static float Say = 0; if (Bt - Say > 30) { Say = Bt; UE_LOG(LogTemp, Display, TEXT("EMBER moth: so far hp %.0f, his %.0f, %s"), E->Hp, Pl->Hp, *Told_(E->Sum, E->Sips, E->Lits)); } const bool bFree = Pl->State == EEm::Free, bSoon = E->HitIn >= 0 && E->HitIn < .2f && Gap < 3.6f;
	if (bStand || bParry) { Pl->Hp = Pl->MaxHp; Pl->Stam = 100; if (Bt - T0 > 75) FPlatformMisc::RequestExit(false); if (!Pl->Lock.IsValid() && bFree) Press(EKey::Lock); if (bParry && E->HitIn >= 0 && E->HitIn < .12f && Gap < 6) In.Down[int(EKey::Guard)] = true; return; } // only to see that every blow lands, or can be turned
	if (!Pl->Lock.IsValid() && bFree) Press(EKey::Lock); if (bSoon) { Stick(FVector::CrossProduct(To, FVector::UpVector), 1); Press(EKey::Roll); return; } if (Pl->Hp < Pl->MaxHp * .45f && Pl->Flasks > 0 && Gap > 2) { Press(EKey::Flask); return; } if (E->State == EEm::Attack && E->HitIn >= 0 && E->HitIn < .6f && Gap < 3.6f) return;
	if (Pl->Fp < 14 && Pl->FpFlasks > 0 && Gap > 3) { Press(EKey::FlaskFp); return; } if (!E->Bare() && Pl->Fp >= 14 && bFree && Gap > 1.5f) { Press(EKey::Flame); return; } if (!E->Bare() && Pl->Fp < 14) { if (const int32 I = GBowls->Nearest(Pl->GetActorLocation(), false); I >= 0 && !GBowls->B[I].Burns() && GBowls->B[I].Ash <= 0) { const FVector W = GBowls->B[I].P - Pl->GetActorLocation(); if (W.Size2D() > 190) Stick(W, 1); else if (bFree) Press(EKey::Use); return; } if (const int32 I = GBowls->Nearest(Pl->GetActorLocation(), true); I >= 0 && FVector::Dist2D(GBowls->B[I].P, Pl->GetActorLocation()) > 260) { Stick(GBowls->B[I].P - Pl->GetActorLocation(), 1); return; } /* he waits by the fire */ if (Gap > 3) return; }
	if (Gap > .9f) Stick(To, 1); else if (Pl->Stam > 25) Press(EKey::Light);
}

// ---------------------------------------------------------------- what becomes of her
AEmSwarm::AEmSwarm()
{
	PrimaryActorTick.bCanEverTick = true; PrimaryActorTick.TickGroup = TG_PostPhysics; RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); White = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("White")); Glass = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("GlassOnes"));
	for (auto* I : { White.Get(), Glass.Get() }) { I->SetupAttachment(RootComponent); I->SetAbsolute(true, true, true); I->SetCollisionEnabled(ECollisionEnabled::NoCollision); I->SetCastShadow(false); I->SetCanEverAffectNavigation(false); I->bAffectDynamicIndirectLighting = false; I->bAffectDistanceFieldLighting = false; I->bVisibleInRayTracing = false; I->SetReceivesDecals(false); }
}
// her wings from the hem inwards, then the body: every small one leaves from the place that is just coming undone
void AEmSwarm::Rise(AEmMoth* M, const TArray<FVector>& With)
{
	auto* Me = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Emberfall/Props/mothling/mothling/StaticMeshes/mothling.mothling")); if (!Me) { Destroy(); return; } Of = M; auto* Gm = GetWorld()->GetAuthGameMode<AEmGameMode>(); Mid = Gm->Deep ? Gm->Deep->At(0, 0, 0) : M->Feet(); C = M->Chest(); const int32 Fx = FMath::Clamp(Gm->Opt.Grp[4], 0, 2), N = (EmSmall() ? TArray<int32>{ 500, 800, 1200 } : TArray<int32>{ 1500, 3000, 5200 })[Fx]; const float Big = FMath::Min(1.5f, FMath::Pow(5200.f / N, .38f)); /* fewer of them are larger, so that she does not leave a hole */ N0 = N * 6 / 7; A.SetNum(N);
	for (int32 I = 0; I < N; I++)
	{
		auto& Q = A[I]; Q.bOut = false; Q.V = FVector::ZeroVector; Q.P = C; Q.Fl = Mid.Z; Q.Ph = Rr(0, 6.28f); Q.S = Rr(.8f, 1.7f) * (FMath::FRand() < .1f ? 1.5f : 1) * Big; Q.H = 10 + 740 * FMath::FRand(); Q.R = 130 + 920 * FMath::Sqrt(FMath::FRand()); Q.bStay = I % 53 == 7; const float W = FMath::FRand(); Q.Part = W < .26f ? 0 : W < .52f ? 1 : W < .65f ? 2 : W < .78f ? 3 : 4; Q.Q = Rr(-1, 1);
		if (Q.Part < 4) { Q.F = FMath::Pow(FMath::FRand(), .6f); Q.Born = .8f + 4.2f * .7f * (1.12f - Q.F) / 1.35f + Rr(-.1f, .25f); } else { Q.F = FMath::FRand(); Q.Born = .8f + 4.2f * Rr(.42f, .97f); } if (I < With.Num()) { Q.P = With[I]; Q.Born = 0; Q.bOut = true; } Q.End = Q.bStay ? Rr(12.5f, Total - .8f) : FMath::Max(Q.Born + 4, Rr(7.5f, 12.5f));
	}
	int32 K = 0; for (auto* I : { White.Get(), Glass.Get() }) { X[K].Init(FTransform(FQuat::Identity, C, FVector(.001f)), K ? N - N0 : N0); I->SetStaticMesh(Me); if (auto* D = I->CreateAndSetMaterialInstanceDynamic(0)) { D->SetVectorParameterValue(TEXT("Tint"), FLinearColor(.85f, .82f, .78f)); D->SetScalarParameterValue(TEXT("Reveal"), K); D->SetScalarParameterValue(TEXT("Jewel"), K); D->SetScalarParameterValue(TEXT("Heat"), 2.1f * Gm->Lit); D->SetScalarParameterValue(TEXT("Vary"), 1 - K); D->SetScalarParameterValue(TEXT("Flash"), K ? 0 : .022f * Gm->Lit); /* the white ones shine a little of themselves */ } I->AddInstances(X[K], false, true); K++; }
	if (Log()) UE_LOG(LogTemp, Display, TEXT("EMBER moth: comes undone into %d small ones"), N);
}
void AEmSwarm::Tick(float Dt)
{
	Super::Tick(Dt); T += Dt; if (T > Total) { if (Log()) UE_LOG(LogTemp, Display, TEXT("EMBER moth: the last small one is gone, most at once %d"), Most); Destroy(); return; } if (Dt <= 0 || !A.Num()) return; const double T0 = FPlatformTime::Seconds(); auto* Gm = GetWorld()->GetAuthGameMode<AEmGameMode>(); FVector Eye = Mid + FVector(0, 0, 1e5f); if (auto* Pc = GetWorld()->GetFirstPlayerController(); Pc && Pc->PlayerCameraManager) Eye = Pc->PlayerCameraManager->GetCameraLocation();
	if (auto* M = Of.Get()) { if (M->Un < 1) C += (M->Chest() - C) * EmDamp(3, Dt); for (auto& Q : A) if (!Q.bOut && T >= Q.Born) { Q.bOut = true; Q.P = M->Leaves(Q.Part, Q.F, Q.Q); Q.V = (Q.P - C).GetSafeNormal() * 45; } } else for (auto& Q : A) if (!Q.bOut) { Q.bOut = true; Q.End = 0; }
	for (auto& Q : A) if (Q.bStay && T - Q.Born > 4.6f && Q.Fl == Mid.Z) Q.Fl = Gm->Floor(Q.P) + 3; const float D1 = EmDamp(2.3f, Dt); const FVector Ax = C;
	ParallelFor(TEXT("Swarm"), A.Num(), 400, [&](int32 I)
	{
		auto& Q = A[I]; auto& O = I < N0 ? X[0][I] : X[1][I - N0]; const float Age = T - Q.Born; if (!Q.bOut || T > Q.End) { O.SetScale3D(FVector(.0001f)); return; }
		const FVector Rd(Q.P.X - Ax.X, Q.P.Y - Ax.Y, 0); const float R = FMath::Max(1., Rd.Size()), Wide = Sm((T - 4.4f + Q.Q * 1.1f) / 4.6f) * Sm(Age / 1.5f), Land = Q.bStay ? Sm((Age - 4.6f) / 1.5f) : 0; const FVector U = Rd / R, Ta(-U.Y, U.X, 0); // a column that winds about her at first, then lets go
		const float Rt = FMath::Lerp(45 + 175 * FMath::Abs(Q.Q) + 12 * Age, Q.R, Wide), Vt = FMath::Lerp(330.f, 95.f, Wide) * (.75f + .25f * FMath::Sin(Q.Ph * 3)), Zt = Mid.Z + 40 + Q.H * (.8f + .2f * Wide); FVector W = Ta * Vt + U * FMath::Clamp((Rt - R) * 1.1f, -260.f, 260.f); W.Z = FMath::Clamp((Zt - Q.P.Z) * .8f, -90., 235.); W += FVector(FMath::Sin(T * 1.9f + Q.Ph * 5 + Q.P.Y * .011f), FMath::Sin(T * 2.3f + Q.Ph * 7 + Q.P.X * .012f), .8f * FMath::Sin(T * 3.1f + Q.Ph * 11)) * 95;
		bool bDown = false; if (Land > 0) { const float Hi = Q.P.Z - Q.Fl; bDown = Hi < 2; W = FMath::Lerp(W, bDown ? FVector::ZeroVector : FVector(38 * FMath::Sin(T * 1.3f + Q.Ph), 38 * FMath::Cos(T * 1.1f + Q.Ph), -FMath::Clamp(Hi * .9f, 14.f, 110.f)), Land); } Q.V += (W - Q.V) * (bDown ? .2f : D1 * FMath::Min(1.f, .35f + Age)); Q.P += Q.V * Dt; if (Land > 0) Q.P.Z = FMath::Max(Q.P.Z, double(Q.Fl)); FVector F(Q.P.X - Mid.X, Q.P.Y - Mid.Y, 0); if (F.SizeSquared() > double(Wall) * Wall) { F = F.GetSafeNormal() * Wall; Q.P.X = Mid.X + F.X; Q.P.Y = Mid.Y + F.Y; } Q.P.Z = FMath::Max(Q.P.Z, Mid.Z + 3);
		const float Beat = bDown ? .75f + .25f * FMath::Sin(T * 2.2f + Q.Ph) : FMath::Sin(T * (17 + 6 * FMath::Frac(Q.Ph * 3)) + Q.Ph * 9), Sz = Q.S * Sm(Age / .45f) * Sm((Q.End - T) / .9f) * Cl((FVector::Dist(Q.P, Eye) - 45) / 130); O = FTransform(FRotator(bDown ? -86 : -55 + 14 * FMath::Sin(Q.Ph + T * 2), FMath::RadiansToDegrees(FMath::Atan2(Q.V.Y, Q.V.X)) + 90, 0), Q.P, FVector(1, Beat * 1.6f, 1) * FMath::Max(Sz, .0001f));
	});
	White->BatchUpdateInstancesTransforms(0, X[0], true, true, true); Glass->BatchUpdateInstancesTransforms(0, X[1], true, true, true); int32 On = 0; for (auto& Q : A) On += Q.bOut && T < Q.End; Most = FMath::Max(Most, On); Perf(TEXT("death"), T, On, (FPlatformTime::Seconds() - T0) * 1000);
}
FVector AEmMoth::Leaves(int32 Pa, float F, float Q) const
{
	if (Pa > 3) return FMath::Lerp(Bone(TEXT("abdC"), FVector(0, 0, -34)), Bone(TEXT("head")), F) + FMath::VRand() * 26; const TCHAR* K = Pa % 2 ? TEXT("R") : TEXT("L"); const FVector A = Bone(*FString::Printf(TEXT("fore%sA"), K)), B = Bone(*FString::Printf(TEXT("fore%sB"), K)), Hb = Bone(*FString::Printf(TEXT("hind%sB"), K)), Hd = (Hb - B).GetSafeNormal();
	if (Pa < 2) { const FVector E = Bone(*FString::Printf(TEXT("fore%sC"), K)); const float L = F * 3; return (L < 1 ? FMath::Lerp(A, B, L) : L < 2 ? FMath::Lerp(B, E, L - 1) : E + (E - B) * .85f * (L - 2)) + Hd * (Q * 45 + 15) * F; } const FVector Ah = Bone(*FString::Printf(TEXT("hind%sA"), K)); return Ah + (Hb - Ah) * F * 1.75f + FVector::CrossProduct(FVector::CrossProduct(Hb - Ah, Hd), Hb - Ah).GetSafeNormal() * Q * 45 * F;
}

// ---------------------------------------------------------------- herself
AEmMoth::AEmMoth()
{
	Lt = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glass")); Lt->SetupAttachment(RootComponent); Lt->SetIntensityUnits(ELightUnits::Candelas); Lt->SetIntensity(0); Lt->SetLightColor(FLinearColor(1, .52f, .24f)); Lt->SetAttenuationRadius(1000); Lt->SetSourceRadius(60); Lt->SetSoftSourceRadius(90); Lt->SetCastShadows(false); Lt->SetVisibility(false); Lt->SetRelativeLocation(FVector(170, 0, -50)); Lt->SetVolumetricScatteringIntensity(.4f);
	Ism = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Lings")); Ism->SetupAttachment(RootComponent); Ism->SetAbsolute(true, true, true); Ism->SetCollisionEnabled(ECollisionEnabled::NoCollision); Ism->SetCastShadow(false); Ism->SetCanEverAffectNavigation(false); Ism->bAffectDynamicIndirectLighting = false; Ism->bAffectDistanceFieldLighting = false;
}
// how long a flame holds on her, how much of her shows in the dark, how long a bowl lasts her, whether she slips out of the eye when she is far, and how much she shuns a burning bowl
const AEmMoth::FHabit& AEmMoth::Habit() const { static const FHabit H[] = { { 7.5f, .46f, 6.5f, 7, false, 0 }, { 6.4f, .34f, 5.4f, 11, false, .4f }, { 5.4f, .27f, 4.6f, 14, true, .7f }, { 4.5f, .22f, 4, 17, true, 1 } }; const FName Df = G()->Opt.Diff; return H[Df == TEXT("master") ? 3 : Df == TEXT("hard") ? 2 : Df == TEXT("skilled") ? 1 : 0]; }
void AEmMoth::Begin(const FEmSpawn& S, const FVector& At)
{
	Super::Begin(S, At); D.bDrake = true; bHuge = true; Mids.Remove(Veil); Veil = nullptr; /* the overlay would show the cards the fur is cut from */ GetCharacterMovement()->SetMovementMode(MOVE_None); GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryOnly); GetMesh()->SetBoundsScale(1.6f); Mid = At; Mid.Z = At.Z; Home = GetActorLocation(); Alt = AltTo = 1.05f; SeeK = .5f; Play("roar", 0, 0);
	Sip.K = "drink"; Sip.Index = 97; Sip.M = 0; if (auto* M = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Emberfall/Props/mothling/mothling/StaticMeshes/mothling.mothling"))) { Ism->SetStaticMesh(M); if (auto* I = Ism->CreateAndSetMaterialInstanceDynamic(0)) I->SetVectorParameterValue(TEXT("Tint"), FLinearColor(.5f, .5f, .55f)); TArray<FTransform> L; for (int32 I = 0; I < 42; I++) { FLing Q; Q.R = Rr(90, 420); Q.H = Rr(-90, 210); Q.Ph = Rr(0, 6.28f); Q.Sp = Rr(.5f, 1.5f) * (I % 2 ? 1 : -1); Q.S = Rr(.8f, 1.7f); Q.P = At + FVector(Rr(-200, 200), Rr(-200, 200), Rr(50, 330)); Q.V = FVector::ZeroVector; Lings.Add(Q); L.Add(FTransform(FQuat::Identity, Q.P)); } Ism->AddInstances(L, false, true); }
}
void AEmMoth::EndPlay(const EEndPlayReason::Type R) { if (auto* Gm = GetWorld() ? GetWorld()->GetAuthGameMode<AEmGameMode>() : nullptr) if (Gm->Deep && Gm->Deep->Lamps.Num() == Lamp0.Num()) for (int32 I = 0; I < Lamp0.Num(); I++) Gm->Deep->Lamps[I].I = Lamp0[I]; Super::EndPlay(R); }
FVector AEmMoth::Bone(FName N, const FVector& Off) const { return GetMesh()->GetBoneTransform(N).TransformPosition(Off); }
FVector AEmMoth::Chest(float) const { return Bone(TEXT("body")); }
void AEmMoth::Shapes(TArray<FEmShape>& O) const
{
	O.Add({ Bone(TEXT("abdA")), Bone(TEXT("abdC"), FVector(0, 0, -34)), 34 * Big, TEXT("heart") }); O.Add({ Bone(TEXT("body"), FVector(0, 0, -20)), Bone(TEXT("head"), FVector(0, 0, 14)), 36 * Big, TEXT("body") });
	for (int32 S : { 1, -1 }) { const TCHAR* K = S > 0 ? TEXT("L") : TEXT("R"); const FVector A = Bone(*FString::Printf(TEXT("fore%sA"), K)), B = Bone(*FString::Printf(TEXT("fore%sB"), K)), C = Bone(*FString::Printf(TEXT("fore%sC"), K)), H = Bone(*FString::Printf(TEXT("hind%sB"), K)); O.Add({ A, B, 30, TEXT("wing") }); O.Add({ B, C, 34, TEXT("wing") }); O.Add({ A, H, 34, TEXT("wing") }); }
}
bool AEmMoth::Under(const FVector& W, FVector& At) const { TArray<FEmShape> S; Shapes(S); for (int32 I = 0; I < 2; I++) { const FVector Q = FMath::ClosestPointOnSegment(W, S[I].A, S[I].B); if (FVector::Dist2D(Q, W) < S[I].R + 55 && W.Z < Q.Z + S[I].R + 50 && W.Z > Q.Z - 90) { At = Q; return true; } } return false; }

void AEmMoth::Say(FName Id, const TCHAR* S) { if (Told.Contains(Id)) return; Told.Add(Id); G()->Toast(S); }
void AEmMoth::Bared(float S) { if (!Alive()) return; if (BareT <= 0 && S > .7f) { G()->Sound(TEXT("fireball_hit"), this, .45f, 1.5f); G()->SoundAt(TEXT("holy"), Chest(), .35f, 1.35f); G()->Embers(Chest(), 34, 1.1f, 2.2f); if (Log()) UE_LOG(LogTemp, Display, TEXT("EMBER moth: bared for %.1f s, hp %.0f"), S, Hp); } BareT = FMath::Max(BareT, S); }
void AEmMoth::Powder(int32 N, const FVector& P, float K) { for (int32 I = 0; I < N; I++) { AEmFx::FBit B; B.P = P + FMath::VRand() * 60 * K; B.V = FMath::VRand() * 26 + FVector(0, 0, -8); B.Life = Rr(1.4f, 3.2f); B.Size = Rr(.5f, 1.25f); B.Grav = 16; B.Drag = .9f; B.C = Pale * Rr(1.2f, 3.4f); B.Len = .3f; G()->Fx->Add(0, B); } }
void AEmMoth::Shards(const FVector& P, const FVector& Di, int32 N) { static const FLinearColor C[] = { { 5, .25f, .2f }, { .2f, 1.6f, .5f }, { .25f, .6f, 5 }, { 6, 2.8f, .4f }, { 2.2f, .5f, 4 } }; const float F = G()->Floor(P); for (int32 I = 0; I < N; I++) { AEmFx::FBit B; B.P = P; B.V = (Di.GetSafeNormal() + FMath::VRand() * .9f + FVector(0, 0, .5f)) * Rr(90, 430); B.Life = Rr(.7f, 1.9f); B.Size = Rr(1.f, 2.4f); B.Grav = 980; B.C = C[I % 5] * G()->Lit * 1.6f; B.Floor = F; B.Len = .8f; G()->Fx->Add(0, B); } G()->Sound(TEXT("hit_stone"), this, .4f, 2.1f); }

void AEmMoth::Tick(float Dt)
{
	if (!Meta || !P()) return; if (bGone) { Flock(Dt); return; } Super::Tick(Dt); if (bGone) { Lt->SetVisibility(false); return; } GlowK = 0;
	// ---- the way she flies: her own, no floor holds her
	{ FVector L = GetActorLocation(); L.X += V.X * Dt; L.Y += V.Y * Dt; FVector R(L.X - Mid.X, L.Y - Mid.Y, 0); if (R.Size2D() > Rim) { R = R.GetClampedToMaxSize2D(Rim); V *= FMath::Exp(-6 * Dt); } L.X = Mid.X + R.X; L.Y = Mid.Y + R.Y; const bool bAny = State == EEm::Attack && Mv && Mv->K == "dive"; if (State != EEm::Wait && State != EEm::Intro && !bAny && Alt < 1.5f) { auto Off = [&](double X, double Y, float Rd) { FVector Q(L.X - Mid.X - X, L.Y - Mid.Y - Y, 0); const float S = Q.Size2D(); if (S < Rd && S > 1) { Q *= (Rd - S) / S * FMath::Min(1.f, Dt * 7); L += Q; } }; for (const auto& Q : BowlAt) Off(Q.X * 100, Q.Y * 100, 165); if (auto* De = G()->Deep.Get(); !De || De->Key != TEXT("walk")) Off(BellAt.X * 100, BellAt.Y * 100, BellR); if (FHitResult H; GetWorld()->SweepSingleByObjectType(H, L + FVector(0, 0, 25), L + FVector(0, 0, 27), FQuat::Identity, FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionShape::MakeSphere(125)) && H.bStartPenetrating) { const FVector N = H.Normal.GetSafeNormal2D(); L += N * FMath::Min(H.PenetrationDepth, Dt * 520); V -= N * FMath::Min(0., V | N); } } // walls and stairs hold her wings off
	Alt += (AltTo - Alt) * EmDamp(AltK, Dt); L.Z = Mid.Z + Alt * 100 + Height * 50 + (Alive() && State != EEm::Stun ? 7 * FMath::Sin(GetWorld()->GetTimeSeconds() * 1.9f) : 0); SetActorLocation(L); GetCharacterMovement()->Velocity = FVector::ZeroVector; }
	if (Dt > 0) { const FVector N = P()->GetActorLocation(); if (!SeenAt.IsZero()) Pv += ((N - SeenAt) / Dt - Pv).GetClampedToMaxSize(900) * EmDamp(8, Dt); SeenAt = N; } if (Alive()) Perf(TEXT("fight"), St, Lings.Num(), 0); Look(Dt); Flock(Dt); Dim(Dt); Tally(Dt);
}
void AEmMoth::Fly(const FVector& To, float Sp, float Acc, float Dt) { FVector Q = To - GetActorLocation(); Q.Z = 0; const float L = Q.Size(); const FVector W = Skirt(L > 5 ? Q / L * FMath::Min(Sp * 100, L * 2.6f) : FVector::ZeroVector, State == EEm::Chase ? 1 : 0); const float Fr = State == EEm::Chase && But < 0 ? Fear_() : 0; const int32 I = Fr > 0 && GBowls.IsValid() ? GBowls->Nearest(GetActorLocation(), true) : -1; if (I >= 0 && FVector::Dist2D(GBowls->B[I].P, GetActorLocation()) < 380) Acc *= 1 + 2.5f * Fr; /* out of the light she hurries */ V += (W - V) * EmDamp(Acc, Dt); }
float AEmMoth::Fear_() const { static float O = -1; static const bool b = FParse::Value(FCommandLine::Get(), TEXT("EmFear="), O); return b ? O : Habit().Fear; }
// burning bowls stand in her way: she slides round their light, and is pushed out of it when it catches her. A blow she has begun knows no fear
FVector AEmMoth::Skirt(const FVector& W, float K) const
{
	const float F = Fear_() * K; if (F <= 0 || !GBowls.IsValid()) return W; FVector R = W; const float Far = 400 + 240 * F; for (int32 I = 0; I < GBowls->B.Num(); I++) { const auto& Q = GBowls->B[I]; if (I == But || !Q.Burns()) continue; FVector O = GetActorLocation() - Q.P; O.Z = 0; const float L = FMath::Max(1., O.Size()); if (L > Far) continue; O /= L; const float S = Sm((Far - L) / 200) * FMath::Sqrt(F), In = -FMath::Min(0., R | O); const FVector Tn(-O.Y, O.X, 0); const float Wy = FMath::Abs(R | Tn) > 30 ? ((R | Tn) > 0 ? 1 : -1) : Side; R += O * (In + (L < 380 ? 860 : 420)) * S + Tn * (Wy * In * .9f * S); } return R.GetClampedToMaxSize(900);
}
// a bowl that flares up beside her throws her back: so she can be driven into the light when there is no flame left to throw
void AEmMoth::Startle(int32 I)
{
	Lits++; const float F = Fear_(); if (F <= 0 || !Alive() || State != EEm::Chase) return; FVector O = GetActorLocation() - GBowls->B[I].P; O.Z = 0; const float L = O.Size(); if (L > 760) return; O /= FMath::Max(1.f, L); Want = nullptr; But = -1; V = O * 620; Powder(26, Chest(), 1.6f); G()->Sound(TEXT("whoosh_heavy"), this, .8f, .8f); if (L < 480) { Bared(Habit().Fire * .55f); Set(EEm::Stagger); Play("hit2", .08f, .8f); } if (Log()) UE_LOG(LogTemp, Display, TEXT("EMBER moth: startled by bowl %d at %.1f m"), I, L / 100); Say("shun", TEXT("나방이 불빛을 꺼린다. 화로 곁으로 몰아 불을 붙여라"));
}
void AEmMoth::Tally(float Dt) // for the checks: how long she is bared, how long she stays by a fire
{
	if (!Alive() || State == EEm::Wait || State == EEm::Intro || !GBowls.IsValid()) return; const int32 I = GBowls->Nearest(GetActorLocation(), true); const bool bBy = I >= 0 && FVector::Dist2D(GBowls->B[I].P, GetActorLocation()) < 340; Sum[0] += Dt; if (Bare()) Sum[1] += Dt; if (I >= 0) Sum[2] += Dt; if (I >= 0 && State == EEm::Chase && But < 0) { Sum[5] += Dt; if (bBy) Sum[6] += Dt; } if (bBy) Sum[Mv == &Sip && State == EEm::Attack ? 4 : 3] += Dt;
}
static FString Told_(const float* S, int32 Sips, int32 Lits) { return FString::Printf(TEXT("%.0f s, bared %.0f%%, a bowl burned %.0f%%, of that by its light %.0f%% and drinking %.0f%%, on the wing by it %.0f%% of %.0f s, drank %d, lit %d"), S[0], 100 * S[1] / FMath::Max(1.f, S[0]), 100 * S[2] / FMath::Max(1.f, S[0]), 100 * S[3] / FMath::Max(1.f, S[2]), 100 * S[4] / FMath::Max(1.f, S[2]), 100 * S[6] / FMath::Max(1.f, S[5]), S[5], Sips, Lits); }
// what the eye gets of her, and what gives her away
void AEmMoth::Look(float Dt)
{
	auto* Gm = G(); const auto& H = Habit(); const bool bLive = Alive() && State != EEm::Wait; if (State != EEm::Intro) BareT = FMath::Max(0.f, BareT - Dt); if (bLive && State != EEm::Intro && GBowls.IsValid() && !(State == EEm::Attack && Mv && Mv->K == "dark")) for (auto& Q : GBowls->B) if (Q.Burns() && FVector::Dist2D(Q.P, GetActorLocation()) < 340 && Alt < 2) { if (BareT <= 0) Bared(.9f); BareT = FMath::Max(BareT, .9f); }
	if (State == EEm::Stun || State == EEm::Dead) BareT = FMath::Max(BareT, .5f); if (State != EEm::Intro) { const float To = Bare() ? 1 : 0; Wake_ = FMath::FInterpConstantTo(Wake_, To, Dt, To > Wake_ ? 2.1f : .8f); }
	float See = State == EEm::Wait ? .62f : State == EEm::Intro ? FMath::Lerp(1.f, H.See, Sm((St - .82f * (bSeenIntro ? 1.7f : 4.6f)) / .6f)) : State == EEm::Attack && Mv->M > 0 ? FMath::Max(H.See, .72f) : H.See + .16f * Cl(1.5f - Dist() / 3.5f); if (Bare()) See = 1; SeeK += (See - SeeK) * EmDamp(See > SeeK ? 6 : 2.2f, Dt); const float Hit = State == EEm::Stun ? 1.35f : 1; for (auto& M : Mids) if (M) { M->SetScalarParameterValue(TEXT("See"), SeeK); M->SetScalarParameterValue(TEXT("Un"), Un); M->SetScalarParameterValue(TEXT("Reveal"), Wake_); M->SetScalarParameterValue(TEXT("Heat"), Hit * (.75f + .25f * Cl(BareT))); }
	const float I = 30 * Gm->Lit * Wake_ * FMath::Square(1 - Un) * (Alive() ? 1 : .5f); const bool b = I > .3f; if (Lt->IsVisible() != b) Lt->SetVisibility(b); if (b) Lt->SetIntensity(I * (1 + .1f * FMath::Sin(GetWorld()->GetTimeSeconds() * 7.3f))); if (!bLive) return;
	if ((PowT -= Dt) < 0) { PowT = Bare() ? .16f : .045f; if (Bare()) Gm->Embers(Bone(FMath::RandBool() ? TEXT("foreLB") : TEXT("foreRB")), 1, .5f, .9f); else Powder(1, Bone(FMath::RandBool() ? TEXT("foreLB") : TEXT("foreRB")), 1); }
	if ((BeatT -= Dt) < 0 && State != EEm::Stun && State != EEm::Intro) { BeatT = Cur == TEXT("walk") ? .5f : .7f; Gm->SoundAt(TEXT("whoosh_heavy"), Chest(), Bare() ? .3f : .5f, .5f, 9); } // the wings are always heard, from where she is
	if (!Bare() && H.bLose && Dist() > 8.5f && P()->Lock == this && State != EEm::Intro && Gm->CineT < 0) { P()->Lock = nullptr; Say("lose", TEXT("시선이 나방을 놓쳤다. 날갯소리와 가루를 따라가라")); }
}
void AEmMoth::Flock(float Dt)
{
	if (!Lings.Num() || Dt <= 0) return; const float Now = GetWorld()->GetTimeSeconds(); TArray<FTransform> X; X.Reserve(Lings.Num()); const FVector C = Bone(TEXT("body")); const int32 Bn = GBowls.IsValid() ? GBowls->Nearest(C, true) : -1;
	for (int32 I = 0; I < Lings.Num(); I++) { auto& Q = Lings[I]; const bool bFire = Bn >= 0 && I % 3 == 0; const float A = Q.Ph + Now * Q.Sp, R = bFire ? 45 + Q.R * .2f : Q.R * (Bare() ? 1.35f : 1); const FVector To = (bFire ? GBowls->B[Bn].P + FVector(0, 0, 80 + Q.H * .25f) : C + FVector(0, 0, Q.H)) + FVector(FMath::Cos(A), FMath::Sin(A), .35f * FMath::Sin(A * 2.3f)) * R; Q.V += ((To - Q.P) * 1.7f - Q.V) * EmDamp(2.4f, Dt); Q.V += FMath::VRand() * 900 * Dt; Q.P += Q.V * Dt; Q.P.Z = FMath::Max(Q.P.Z, Mid.Z + 18); const float F = FMath::Sin(Now * 21 + Q.Ph * 9), Yw = FMath::RadiansToDegrees(FMath::Atan2(Q.V.Y, Q.V.X)); X.Add(FTransform(FRotator(-55 + 14 * FMath::Sin(A * 3), Yw + 90, 0), Q.P, FVector(1, F * 1.6f, 1) * Q.S)); }
	Ism->BatchUpdateInstancesTransforms(0, X, true, true, true);
}
// cold lamps duck where she passes: one can follow her by them. After the darkness she makes they come back slowly
void AEmMoth::Dim(float Dt)
{
	auto* De = G()->Deep.Get(); if (!De || De->Lamps.Num() != Lamp0.Num() || State == EEm::Wait) return; DimT = FMath::Max(0.f, DimT - Dt); const FVector C = GetActorLocation(); const float All = Alive() ? 1 - .55f * Sm(DimT / 1.6f) : 1 - .72f * Sm(St / 1.4f) * (1 - Sm((St - 5.4f) / 2.4f)); /* the hall holds its breath while she comes undone */ for (int32 I = 0; I < Lamp0.Num(); I++) { auto& L = De->Lamps[I]; if (FMath::Abs(L.P.Z - C.Z) > 900) continue; const float To = Lamp0[I] * All * (Alive() ? 1 - .5f * Sm(1.5f - FVector::Dist2D(L.P, C) / 420) : 1); L.I += (To - L.I) * EmDamp(4, Dt); if (L.L.IsValid() && L.L->IsVisible()) L.L->SetIntensity(L.I); }
}

// ---------------------------------------------------------------- what she wants
void AEmMoth::TickState(float Dt)
{
	auto* Pl = P(); auto* Gm = G(); const float Ds = Dist();
	if (State == EEm::Wait) { if (!bAsked && Asked() && Gm->Deep) { bAsked = true; Gm->Deep->ToSpot(StartAt.X, 0, StartAt.Y, StartYaw); Pl->CamPitch = -.02f; } /* every try begins across the hall from her */ V = FVector::ZeroVector; if (Gm->Deep && Gm->Deep->Key == TEXT("walk")) return; /* there the stage itself says when: only once one stands in her hall */ if (Gm->bPlay && !Gm->bBossOn && Pl->Alive() && St > .8f && (Ds < 11.5f || St > 40) && Gm->LoadT < 0 && Gm->Fade < .2f) Gm->StartBoss(this); return; }
	if (State == EEm::Intro) { V = FVector::ZeroVector; const float Du = bSeenIntro ? 1.7f : 4.6f, K = St / Du; Wake_ = Sm((K - .34f) / .16f) * (1 - Sm((K - .78f) / .14f)); BareT = 0; if (K > .6f) Hover(.55f, 2); if (K > .76f && !bIntro) { bIntro = true; if (GBowls.IsValid()) { int32 K_ = 0; for (int32 I : { 0, 2, 4, 1, 5 }) if (GBowls->B[I].Burns() && K_++) GBowls->Out(I); } /* one is left */ Powder(90, Chest(), 3); Gm->Dust(FVector(GetActorLocation().X, GetActorLocation().Y, Mid.Z), 14, 2); Gm->Sound(TEXT("whoosh_heavy"), this, 1, .42f); } if (bDone) Loco("idle"); return; }
	if (State == EEm::Stun) { V *= FMath::Exp(-5 * Dt); Hover(St < StunT - .5f ? -(Height * .5f - .62f) : .15f, St < StunT - .5f ? 7 : 4); if (St > .3f && Fell_ < 1) { Fell_ = 1; const FVector F(GetActorLocation().X, GetActorLocation().Y, Mid.Z + 5); Gm->Dust(F, 20, 1.7f); Gm->Sound(TEXT("boss_slam"), this, .7f, 1.3f); Pl->ShakeCam(.45f); Shards(Chest(), FVector::UpVector, 26); } if (St > StunT) { Cooldown = .5f; BareT = FMath::Max(BareT, 1.2f); Set(EEm::Chase); Loco("idle"); } return; }
	if (State == EEm::Dead) { V *= FMath::Exp(-3 * Dt); if (St > .9f) Hover(-.35f, .9f); const bool bWas = Un >= 1; Un = Cl((St - .8f) / 4.2f); if (Un >= 1 && !bWas) SetActorHiddenInGame(true); if (St > 8.5f) { bGone = true; SetActorEnableCollision(false); GetCharacterMovement()->DisableMovement(); } return; } // she sinks a little and comes undone; what is left of her flies, see AEmSwarm
	if (State == EEm::Stagger) { V *= FMath::Exp(-4 * Dt); Hover(.3f); if (bDone) { Cooldown = FMath::Min(Cooldown, .5f); Set(EEm::Chase); Loco("idle"); } return; } if (State != EEm::Chase) { Super::TickState(Dt); return; }
	// ---- on the wing
	const FVector C = GetActorLocation(), To = Pl->GetActorLocation(); if (!Pl->Alive()) { Fly(Mid, 2, 1.5f, Dt); Hover(1.6f, 1.2f); Loco("idle"); return; } if (Ds < 3.4f && Pl->Bless > 0) Pl->Bless = FMath::Max(0.f, Pl->Bless - 1.6f * Dt); // she drinks from the blade too
	if ((SideT -= Dt) < 0) { SideT = Rr(3, 6); if (FMath::FRand() < .45f) Side = -Side; } Shy = FMath::Max(0.f, Shy - Dt); int32 Fi = GBowls.IsValid() ? GBowls->Nearest(C, true) : -1; const float Fear = Fear_(); But = -1;
	if (Fear > 0 && Fi >= 0) { float Best = -1; for (int32 I = 0; I < GBowls->B.Num(); I++) if (const auto& Q = GBowls->B[I]; Q.Burns()) if (const float L = FVector::Dist2D(Q.P, To); L > Best) { Best = L; Fi = I; } if (Shy <= 0) Over += Dt; if (Best < 450 + 300 * Fear && Over < 8 + 5 * Fear) Fi = -1; } // she steals to the fire he has left alone; if he never leaves one, she comes all the same after a while
	if (Fi >= 0 && Shy <= 0 && Cooldown <= 0 && !Want) // light draws her more than he does
	{
		But = Fi; 		const FVector Q = GBowls->B[Fi].P; FVector In = Mid - Q; In.Z = 0; In.Normalize(); const FVector At = Q + In * 205; Fly(At, 6, 3, Dt); Hover(.5f, 2.6f); Turn(EmYawOf(Q - C), 3.4f, Dt); Loco(V.Size2D() > 330 ? "walk" : "idle"); if (FVector::Dist2D(At, C) < 55) { Bowl = Fi; DrunkHp = Hp; DrinkT = Habit().Drink; Over = 0; Sips++; Set(EEm::Attack); Mv = &Sip; Play("drink", .35f); Say("drink", TEXT("나방이 불을 마신다. 지금이라면 유리 날개가 드러난다")); if (Log()) UE_LOG(LogTemp, Display, TEXT("EMBER moth: drinks bowl %d"), Fi); } return;
	}
	Turn(EmYawOf(To - C), 2.8f, Dt); if (Cooldown <= 0 && !Want) { Want = Pick(Ds); WantT = 2.4f; }
	if (Want) { const float Lo = Want->K == "sweep" ? 2.6f : Want->K == "rake" ? 3 : Want->K == "dive" ? 6.5f : Want->K == "dust" ? 5 : 0; FVector O = C - To; O.Z = 0; O.Normalize(); Fly(Lo > 0 ? To + O * Lo * 100 : C, Lo > 0 && Ds < Lo ? 5.5f : 7.5f, 3.4f, Dt); Hover(Want->K == "dive" ? 1.1f : .12f, 3); Loco(V.Size2D() > 330 ? "walk" : "idle"); WantT -= Dt; if ((FMath::Abs(Ds - Lo) < 1 || Lo == 0 || WantT < (Fear_() > 0 ? -.8f : 0)) && FMath::Abs(AngleTo(To)) < .7f) { const auto* M = Want; Want = nullptr; BeginMove(M); } return; }
	{ const float Rd = Bare() ? 3.3f : 6.2f + FMath::Sin(St * .8f); FVector O = C - To; O.Z = 0; O.Normalize(); const FVector Tn = FVector::CrossProduct(FVector::UpVector, O) * Side; const FVector At = To + O * Rd * 100 + Tn * (Bare() ? 110 : 260); if (FVector::Dist2D(At, Mid) > Rim) Side = -Side; Fly(At, Bare() ? 3 : 4.6f, 2, Dt); Hover(Bare() ? .1f : 1.15f + .45f * FMath::Sin(St * 1.3f), 1.8f); Loco(V.Size2D() > 380 ? "walk" : "idle"); }
}
const FEmMove* AEmMoth::Pick(float Ds)
{
	TArray<const FEmMove*> L; for (auto& M : D.Moves) if (M.W > 0 && M.Ph <= Phase && !(MvCd.FindRef(M.Index) > 0) && Ds >= M.R.X && (Ds <= M.R.Y || M.R.X < 3)) L.Add(&M); if (!L.Num()) return nullptr; const float Up = P()->bGuard && P()->GuardT > 1.4f ? 1 + FEmData::Get().Diff.Guard : 1; auto W = [&](const FEmMove* M) { return M->W * (M == LastMv ? .3f : 1) * (M->M > 1 ? Up : 1) * (M->K == "dive" && Ds > 6 ? 1.7f : 1); }; float S = 0; const float Fr = Fear_(); const int32 By = Fr > 0 && GBowls.IsValid() ? GBowls->Nearest(P()->GetActorLocation(), true) : -1; const bool bLitMan = By >= 0 && FVector::Dist2D(GBowls->B[By].P, P()->GetActorLocation()) < 480; /* he keeps to the fire: rather powder and a dive than wings in the light */ auto W2 = [&](const FEmMove* M) { return W(M) * (!bLitMan ? 1 : M->K == "dust" ? 1 + 1.6f * Fr : M->K == "dive" ? 1 + .8f * Fr : M->K == "dark" ? 1 : 1 - .45f * Fr); }; for (auto* M : L) S += W2(M); S *= FMath::FRand(); for (auto* M : L) if ((S -= W2(M)) <= 0) return M; return L[0];
}
void AEmMoth::BeginMove(const FEmMove* M, bool bChained)
{
	Set(EEm::Attack); Mv = LastMv = M; Want = nullptr; HitSet.Reset(); Nc = 0; Twist = 0; Win = -1; EvI = 0; ChainN = bChained ? ChainN + 1 : 0; if (M->Cd > 0) MvCd.Add(M->Index, M->Cd * FEmData::Get().Diff.Boss); Play(M->K, bChained ? .14f : .22f); Late = FMath::FRand() < FEmData::Get().Diff.Delay ? 1.3f : 1; From = GetActorLocation(); Aim = FVector::ZeroVector; if (Log()) UE_LOG(LogTemp, Display, TEXT("EMBER moth: %s at %.1f m, bare %.1f"), *M->K.ToString(), Dist(), BareT);
	if (M->K == "dark") { G()->Circle(FVector(GetActorLocation().X, GetActorLocation().Y, Mid.Z), 6.6f, 2.2f, 0, FLinearColor(.5f, .8f, 2.6f)); G()->Sound(TEXT("magic_cast"), this, 1, .55f); Say("dark", TEXT("나방이 날개를 여민다. 불을 던지면 깨뜨릴 수 있다")); } else if (M->K == "dive") G()->Sound(TEXT("whoosh_heavy"), this, .9f, .4f);
}
void AEmMoth::Cue() { const FVector W = Mv->K == "rake" ? Bone(Nc == 0 ? TEXT("foreRC") : TEXT("foreLC")) : Mv->K == "sweep" ? Bone(TEXT("foreLC")) : Bone(TEXT("head"), FVector(0, 0, 22)); G()->Glint(W); G()->OnCue(this); }
bool AEmMoth::Say_(float Dmg, const FVector& Di, bool bKnock) { auto* Pl = P(); FEmBlow B; B.Dmg = Dmg * Rr(.96f, 1.04f) * FEmData::Get().Diff.Dmg; B.Dir = Di; B.Src = this; B.bKnock = bKnock; B.From = GetActorLocation(); G()->Stat.Swings++; const auto R = Pl->Hurt(B, Pl->Chest()); if (Log()) UE_LOG(LogTemp, Display, TEXT("EMBER moth: %s lands at %.2f -> %d"), *(Mv ? Mv->K : FName()).ToString(), T, int32(R)); return R != EEmHit::Dodge && R != EEmHit::None; }
void AEmMoth::TickAttack(float Dt)
{
	if (Mv == &Sip) { Drink(Dt); return; } const auto& M = *Mv; auto* Pl = P(); auto* Gm = G(); const FVector C = GetActorLocation(), Pp = Pl->GetActorLocation(); const float Ds = Dist(); FVector O = Pp - C; O.Z = 0; O.Normalize();
	const float C0 = M.Cue[0]; Spd = T < C0 - CUE ? 1 / (Cl(FEmData::Get().Diff.Tel, .8f, 1.25f) * Late) : 1; if (Base.Num()) Base.Last().Spd = Spd; HitIn = -1; for (float Q : M.Cue) if (T < Q) { HitIn = (Q - T) / Spd; break; } while (Nc < M.Cue.Num() && T >= M.Cue[Nc] - CUE) { Cue(); Nc++; } if (Pl->Alive() && T < M.Tr && (M.K != "rake" || T < .88f)) Turn(EmYawOf(O), T < C0 - .2f ? 3.6f : 1.6f, Dt); const FName K = M.K; const bool bIn = M.Win.ContainsByPredicate([&](const FVector2D& Q) { return T >= Q.X && T <= Q.Y; });
	if (K == "sweep" || K == "rake")
	{
		if (K == "rake") { const float N = .95f * Sm((T - .88f) / .24f) - 1.9f * Sm((T - 1.36f) / .24f) + .95f * Sm((T - 1.9f) / .45f); Yaw = EmWrap(Yaw + N - Twist); Twist = N; } // the whole body goes with the wing
		Hover(-.05f, 4); const bool bGo = K == "sweep" ? T > C0 - .2f && T < C0 + .06f : (T > .86f && T < 1.12f) || (T > 1.36f && T < 1.62f); if (bGo) V += ((K == "rake" ? O : EmDir(Yaw)) * (Ds > 1.9f ? 1050 : 60) - V) * EmDamp(14, Dt); else if (T < C0 - .2f) Fly(Pp - O * 330, 5, 3, Dt); else V *= FMath::Exp(-7 * Dt);
		const int32 W = M.Win.IndexOfByPredicate([&](const FVector2D& Q) { return T >= Q.X && T <= Q.Y; }); if (W != Win) { Win = W; if (W >= 0) { HitSet.Reset(); Gm->Sound(TEXT("whoosh_heavy"), this, .9f, .75f); } }
		if (W >= 0 && Pl->Alive() && !HitSet.Contains(Pl)) for (int32 S : { 1, -1 }) { if (K == "rake" && (W == 0) != (S < 0)) continue; const TCHAR* Kk = S > 0 ? TEXT("L") : TEXT("R"); const FVector A = Bone(*FString::Printf(TEXT("fore%sA"), Kk)), B = Bone(*FString::Printf(TEXT("fore%sB"), Kk)), Cc = Bone(*FString::Printf(TEXT("fore%sC"), Kk)), E = Bone(*FString::Printf(TEXT("fore%sC"), Kk), FVector(S * 82, 0, 12)); auto Near2 = [&](const FVector& U, const FVector& Q) { const FVector X = FMath::ClosestPointOnSegment(FVector(Pp.X, Pp.Y, 0), FVector(U.X, U.Y, 0), FVector(Q.X, Q.Y, 0)); return FVector::Dist2D(X, Pp); }; if (FMath::Min3(Near2(A, B), Near2(B, Cc), Near2(Cc, E)) < 40 + Pl->Radius * 100) { if (Say_(D.Dmg * M.M, O, false)) HitSet.Add(Pl); break; } }
	}
	else if (K == "dive")
	{
		if (T < .98f) { Hover(2.1f, 2.8f); Fly(Pp - O * 760, 5, 2.4f, Dt); } else { if (Aim.IsZero()) { From = C; Aim = Pp + FVector(Pv.X, Pv.Y, 0) * .16f; Aim.Z = C.Z; Yaw = EmYawOf(Aim - From); } const float L = FMath::Max(120.f, float(FVector::Dist2D(From, Aim)) - 85), Sp = L / .36f; const FVector Di = EmDir(Yaw); if (T < M.Cue[0]) { const float Q = FMath::Square(Cl((T - .98f) / .38f)); const FVector At = From + Di * L * Q; V = (At - C) / FMath::Max(.001f, Dt); V.Z = 0; V = V.GetClampedToMaxSize(4200); Hover(-.55f, 9); } else { V = Di * FMath::Min(Sp, 1500.f) * FMath::Exp(-(T - M.Cue[0]) * 3.4f); Hover(T > 1.62f ? 1.1f : -.5f, 4); } }
		if (bIn && Pl->Alive() && !HitSet.Contains(Pl) && FVector::Dist2D(C, Pp) < 118 && Say_(D.Dmg * M.M, EmDir(Yaw), true)) HitSet.Add(Pl); if (T > .98f && T < 1.5f) Powder(2, Chest(), 1.4f);
	}
	else if (K == "dust")
	{
		Hover(.45f, 3); Fly(Pp - O * 520, 2.4f, 2, Dt); if (EvI < M.Cue.Num() && T >= M.Cue[EvI]) { EvI++; const FVector Di = EmDir(Yaw), W = Chest(); Gm->Sound(TEXT("whoosh_heavy"), this, 1, .48f); for (int32 I = 0; I < 46; I++) { AEmFx::FBit B; const FVector Q = (Di + FMath::VRand() * .38f); B.P = W + Di * 60 + FMath::VRand() * 70; B.V = Q * Rr(500, 1250); B.Life = Rr(.5f, 1.25f); B.Drag = 1.5f; if (I % 4 == 0) { B.Size = Rr(50, 120); B.C = FLinearColor(.5f, .52f, .58f, .24f); Gm->Fx->Add(2, B); } else { B.Size = Rr(.7f, 1.6f); B.C = Pale * 3; B.Len = 1; Gm->Fx->Add(0, B); } } BareT = FMath::Max(0.f, BareT - 1.4f); // the powder smothers what burns: on her, on the blade, in the bowls
			if (Ds < 8.5f && FMath::Abs(AngleTo(Pp)) < .46f && Pl->Alive()) { if (Say_(D.Dmg * M.M, Di, false)) { Pl->Push = Di * 5; Pl->Bless = FMath::Max(0.f, Pl->Bless - 9); } } if (GBowls.IsValid()) for (int32 I = 0; I < GBowls->B.Num(); I++) if (FVector::Dist2D(GBowls->B[I].P, C) < 900 && FMath::Abs(AngleTo(GBowls->B[I].P)) < .5f) GBowls->Eat(I, .34f); }
	}
	else if (K == "dark")
	{
		Hover(T < C0 - .15f ? 1.f : .5f, 4); /* the laid wings reach far down */ V *= FMath::Exp(-4 * Dt); if (T < C0) { BareT = 0; DimT = FMath::Max(DimT, 1.6f * Cl(T / 1.2f)); if (GBowls.IsValid()) for (int32 I = 0; I < 6; I++) GBowls->Eat(I, Dt * .5f); if (FMath::FRand() < Dt * 60) { AEmFx::FBit B; const FVector Q = FMath::VRand() * Rr(300, 600); B.P = Chest() + FVector(Q.X, Q.Y, FMath::Abs(Q.Z) * .4f); B.V = -Q * 1.5f; B.Life = .6f; B.Size = 1.3f; B.C = Hot * 5 * Gm->Lit; B.Len = 1.4f; Gm->Fx->Add(0, B); } }
		else if (EvI == 0) { EvI = 1; DimT = 6; const FVector F(C.X, C.Y, Mid.Z + 4); Gm->Circle(F, 8, .8f, 1, FLinearColor(1.4f, 1.8f, 3)); Gm->Dust(F, 26, 3); Powder(120, Chest(), 3.4f); Gm->Sound(TEXT("boss_slam"), this, 1, .8f); Gm->Sound(TEXT("bell"), this, .8f, .5f); Pl->ShakeCam(.7f); if (GBowls.IsValid()) for (int32 I = 0; I < 6; I++) GBowls->Out(I); if (Ds < 6.6f && Pl->Alive()) { Say_(D.Dmg * M.M, O, true); Pl->Bless = 0; } }
	}
	if (T >= Dur) Finish();
}
void AEmMoth::Finish()
{
	const auto& M = *Mv; const auto& Df = FEmData::Get().Diff; if (ChainN < 1 && M.K != "dark" && M.K != "dust" && P()->Alive() && FMath::FRand() < Df.Combo) if (const auto* N = Pick(Dist()); N && N->K != "dark") { BeginMove(N, true); return; } Cooldown = FMath::Max(M.Rest, float(Rr(D.Cd.X, D.Cd.Y)) * (Phase > 1 ? .8f : 1) * Df.Boss); Set(EEm::Chase); Loco("idle"); if (FMath::RandBool()) Side = -Side;
}
void AEmMoth::Drink(float Dt)
{
	HitIn = -1; if (!GBowls.IsValid() || Bowl < 0) { Leave(); return; } auto& Q = GBowls->B[Bowl]; FVector In = Mid - Q.P; In.Z = 0; In.Normalize(); Fly(Q.P + In * 185, 3, 4, Dt); Hover(.28f, 3); Turn(EmYawOf(Q.P - GetActorLocation()), 3, Dt); GBowls->Eat(Bowl, Dt * .9f / DrinkT); if (FMath::FRand() < Dt * 34) { AEmFx::FBit B; const FVector H = Bone(TEXT("head"), FVector(0, 0, -5)), A = Q.P + FVector(Rr(-25, 25), Rr(-25, 25), Rr(20, 80)); B.P = A; B.V = (H - A) * 2.2f; B.Life = .42f; B.Size = 1.5f; B.C = Hot * 7 * G()->Lit; B.Len = 1.5f; G()->Fx->Add(0, B); }
	if (DrunkHp - Hp > MaxHp * .11f) { BareT = FMath::Max(BareT, Habit().Fire * .45f); Leave(); Set(EEm::Stagger); Play("hit2", .08f, .9f); V = In * 500 + EmDir(Yaw + PI / 2) * 380 * Side; return; } if (!Q.Burns()) { Poise = FMath::Min(D.Poise, Poise + D.Poise * .3f); G()->Sound(TEXT("ember_absorb"), this, .8f, .7f); Leave(); }
}
void AEmMoth::Leave() { Bowl = But = -1; Shy = Rr(7, 11) * (1 + .7f * Fear_()) * FEmData::Get().Diff.Boss; Cooldown = .7f; Set(EEm::Chase); Loco("idle"); }

// ---------------------------------------------------------------- what befalls her
EEmHit AEmMoth::Hurt(const FEmBlow& B, const FVector& Pt)
{
	const FName Pa = Part; Part = NAME_None; if (!Alive() || State == EEm::Wait || State == EEm::Intro) return EEmHit::None; auto* Pl = P(); const bool bCast = B.bFire && Pl->State == EEm::Cast; const bool bThrown = B.bFire && B.bHeavy && (bCast || Pl->State != EEm::Attack) && !B.bPlunge; FEmBlow O = B; const bool bWas = Bare() || Wake_ > .5f; if (B.bFire) Bared(bThrown ? Habit().Fire : FMath::Min(4.f, FMath::Max(BareT, .6f) + 1.3f));
	if (bThrown && State == EEm::Attack && Mv && Mv->K == "dark" && T < Mv->Cue[0]) { Bared(Habit().Fire); O.Poise = D.Poise * 2; G()->Toast(TEXT("여민 날개가 불에 깨졌다")); }
	if (!bWas && !B.bFire && !B.bCrit) { O.Dmg *= .12f; O.Poise *= .2f; O.bHeavy = false; D.HitSnd = TEXT("roll"); Powder(22, Pt, .5f); Say("pale", TEXT("칼이 흰 가루만 벤다. 불로 비추어야 한다")); }
	else { O.Dmg *= Pa == "heart" ? 1.35f : Pa == "wing" ? .8f : 1; if (Pa == "heart") O.Poise *= 1.25f; D.HitSnd = TEXT("hit_flesh"); Shards(Pt, B.Dir, Pa == "wing" ? 16 : 9); }
	const float H0 = Hp; const auto S0 = State; const auto R = Super::Hurt(O, Pt); if (Log()) UE_LOG(LogTemp, Display, TEXT("EMBER moth: hit on %s, %s, %.0f -> hp %.0f poise %.0f"), *Pa.ToString(), bWas ? TEXT("bare") : B.bFire ? TEXT("fire") : TEXT("pale"), H0 - Hp, Hp, Poise); if (S0 == EEm::Attack && State != EEm::Attack) { Want = nullptr; Bowl = -1; } return R;
}
void AEmMoth::Stun() { Want = nullptr; Bowl = -1; Fell_ = 0; Super::Stun(); GlowK = 0; const float Q = G()->Opt.Diff == TEXT("master") ? 3.4f : G()->Opt.Diff == TEXT("hard") ? 3.8f : 4.4f; StunT = Q; Play("guardbreak", .08f, 3.2f / Q); Bared(Q + 1); }
void AEmMoth::Parried() { Bared(Habit().Fire * .35f); Want = nullptr; ReelBack(); if (State == EEm::Stagger) { Play("hit2", .06f, .7f); V = EmDir(Yaw) * -420; } } // the sparks of it are fire enough
void AEmMoth::Rage() { if (!Alive()) return; if (State == EEm::Stun) { Later.Add({ .5f, [this] { Rage(); } }); return; } Poise = D.Poise; MvCd.Reset(); if (const auto* M = D.Moves.FindByPredicate([](const FEmMove& Q) { return Q.K == "dark"; })) BeginMove(M); UE_LOG(LogTemp, Display, TEXT("EMBER %s is enraged, phase %d"), *D.Name, Phase); }
void AEmMoth::Intro(float Du, bool bSeen) { Set(EEm::Intro); Aware = 1; bSeenIntro = bSeen; bIntro = false; Play("roar", .1f, 4.4f / Du); G()->Sound(TEXT("bell"), nullptr, .7f, .55f); Later.Add({ Du * .42f, [this] { G()->Sound(TEXT("whoosh_heavy"), this, 1, .45f); G()->Sound(TEXT("holy"), this, .7f, .8f); P()->ShakeCam(.4f); } }); Later.Add({ Du + .4f, [this] { Say("start", TEXT("나방은 빛에 이끌린다. 화로에 불을 붙여 불러들여라")); } }); }
void AEmMoth::Die(const FEmBlow& B)
{
	if (Log()) UE_LOG(LogTemp, Display, TEXT("EMBER moth: tally %s: %s"), *G()->Opt.Diff.ToString(), *Told_(Sum, Sips, Lits)); Hp = 0; Want = nullptr; Set(EEm::Dead); BareT = 99; Play("death", .12f, .72f); V = B.Dir.GetSafeNormal2D() * 160; G()->Sound(TEXT("bell"), this, 1.1f, .45f); G()->Sound(TEXT("holy"), this, .8f, .7f); Shards(Chest(), FVector::UpVector, 12); G()->Gleam(Chest(), 26, 1500, 2.6f);
	if (auto* W = AEmWake::On(GetWorld())) for (int32 I = 0; I < 7; I++) Later.Add({ .25f + I * .23f, [this, I] { if (auto* W = AEmWake::On(GetWorld())) for (int32 Sd = -1; Sd <= 1; Sd += 2) { const FVector R = EmDir(Yaw + PI / 2) * Sd, C = Chest(); W->Shatter(C + R * (380 - I * 48) + FVector(0, 0, 120 - I * 16), C - FVector(0, 0, 60), 26, 430, 1.8f); } G()->Sound(TEXT("hit_stone"), this, .6f, 1.7f + .1f * I); G()->Gleam(Chest() + FVector(0, 0, 90), 30, 1400, .45f, I % 3 == 0 ? FLinearColor(1, .35f, .2f) : I % 3 == 1 ? FLinearColor(.35f, 1, .5f) : FLinearColor(.4f, .6f, 1)); } }); // the glass of her wings goes from the tips inwards, pane by pane
	{ TArray<FVector> L; for (auto& Q : Lings) L.Add(Q.P); Lings.Reset(); Ism->SetVisibility(false); if (GSwarm.IsValid()) GSwarm->Destroy(); GSwarm = GetWorld()->SpawnActor<AEmSwarm>(); GSwarm->Rise(this, L); } for (int32 I = 0; I < 9; I++) Later.Add({ .9f + I * .55f, [this, I] { G()->SoundAt(TEXT("whoosh_light"), Chest() + FVector(0, 0, I * 70), .3f - .02f * I, 1.5f + .09f * I); } });
	 if (GBowls.IsValid()) for (int32 I = 0, Nth = 0; I < 6; I++) { GBowls->B[I].Ash = 0; if (!GBowls->B[I].bWhole) continue; const int32 Q = I; Later.Add({ 5.4f + Nth++ * .36f * 6 / Few_(), [Q] { if (GBowls.IsValid()) GBowls->Light(Q); } }); } G()->Killed(this); // the light she has eaten goes back to where it came from
}
