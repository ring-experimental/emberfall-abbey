// The rules around the fighters: spawns, shrines, targets, hit stop, sounds, effects, death and return. Also drives the picture tour and the playing bot used for checks.
#pragma once
#include "GameFramework/GameModeBase.h"
#include "EmberFoe.h"
#include "EmberPilgrim.h"
#include "EmberGameMode.generated.h"

struct FEmStat { int32 Kills = 0, Hits = 0, Dodges = 0, Parries = 0, Blocks = 0, Stuns = 0, Alerts = 0, Swings = 0, Deaths = 0; };
struct FEmNumber { FVector P; float V, Age = 0; bool bCrit; };
struct FEmFire { FName Id; FString Name; FVector P; bool bLit = false; TWeakObjectPtr<class UPointLightComponent> Light; TWeakObjectPtr<UNiagaraComponent> Fx; };
struct FEmChest { FVector P; int32 I; bool bOpen = false; };
struct FEmShot { FVector P, V; float Dmg, Poise, Age = 0; TWeakObjectPtr<AEmFoe> Aim; TWeakObjectPtr<class UPointLightComponent> Light; };
struct FEmWave { FVector From; float Yaw, S = .6f, Len, Dmg; TWeakObjectPtr<AEmFoe> Owner; bool bHit = false; };
struct FEmGleam { TWeakObjectPtr<class UPointLightComponent> L; float I, Life, Age = 0; };
struct FEmCircle { TWeakObjectPtr<class UDecalComponent> D; TWeakObjectPtr<class UMaterialInstanceDynamic> M; float Life, Age = 0; };
struct FEmUse { FString Text; TFunction<void()> Do; float D = 1e9f; };

UCLASS()
class EMBERFALL_API AEmGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	AEmGameMode(); virtual void StartPlay() override; virtual void Tick(float Dt) override; virtual void RestartPlayer(AController* C) override;
	// ---- targets
	TArrayView<AEmFighter* const> FoeList() const { return TArrayView<AEmFighter* const>(reinterpret_cast<AEmFighter* const*>(Foes.GetData()), Foes.Num()); }
	bool InCombat() const; AEmFoe* PickLock(float R); AEmFoe* SwitchLock(AEmFoe* C, float Dir); AEmFoe* SoftTarget(float Yaw, float R); AEmFoe* StabTarget(); AEmFoe* CritTarget(); int32 Attackers(const AEmFoe* Ex) const; bool OnScreen(const AEmFoe* E, FVector2D* At = nullptr) const; bool See(const FVector& A, const FVector& B) const; float Floor(const FVector& P) const; void Separate(AEmFighter* F);
	// ---- what happens
	void Use(); void Toast(const FString& S); void HitStop(float S); void Slow(float K, float S); void Damage(AEmFoe* E, float V, bool bCrit) { Numbers.Add({ E->Chest(.95f), V, 0, bCrit }); E->Seen = 0; } void Killed(AEmFoe* E); void PlayerDied(); void OnCue(AEmFoe* E) {} void Fireball(const FVector& P, const FVector& D, float Dmg, float Poise, AEmFoe* Aim); void Blast(const FVector& P, float R, float Dmg, float Poise);
	// ---- the great ones: the arena closes behind the pilgrim, everyone else waits outside
	void BossSet(); void StartBoss(AEmFoe* E); void EndBoss(bool bReset); void BossDead(AEmFoe* E); void BossTick(float Dt); bool CineAt(struct FMinimalViewInfo& Out) const; void Wave(const FVector& From, float Yaw, float Len, float Dmg, AEmFoe* By);
	AEmFoe* Boss = nullptr; const FEmBoss* BossB = nullptr; float CineT = -1, CineD = 0, BossLag = 1, BossT = 0; TSet<FName> Known, Beaten; TArray<FName> Embered; TArray<AEmFoe*> Aside; TArray<FEmWave> Waves; TArray<FEmGleam> Gleams; TArray<FEmCircle> Circles; TArray<TPair<float, TFunction<void()>>> Later; UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Veils; UPROPERTY() TArray<TObjectPtr<class UMaterialInstanceDynamic>> VeilM; float VeilK = 0, Lit = 1; /* how bright thrown light may be: the eye opens in dark halls */
	// ---- heard and seen
	void Flame(const FVector& P, float K = 1); void Gleam(const FVector& P, float I, float R, float Life); void Circle(const FVector& P, float R, float Life, int32 Kind);
	void Sound(const FString& N, AActor* At, float Vol = 1, float Rate = 1); void StepSound(AEmFighter* F, float Vol, float V); void SlashFx(AEmFighter* F, bool bFire); void Embers(const FVector& P, int32 N, float Spread, float Speed, FLinearColor C = FLinearColor(7, 1.7f, .25f)); void Sparks(const FVector& P, const FVector& D, int32 N, float K = 1); void Blood(const FVector& P, const FVector& D, int32 N); void Bone(const FVector& P, const FVector& D, int32 N); void Dust(const FVector& P, int32 N, float R); void Glint(const FVector& P);

	UPROPERTY() TObjectPtr<AEmPilgrim> Player; UPROPERTY() TArray<TObjectPtr<AEmFoe>> FoesHeld; TArray<AEmFoe*> Foes; UPROPERTY() TObjectPtr<class AEmFx> Fx; UPROPERTY() TMap<FString, TObjectPtr<class USoundBase>> Snd; UPROPERTY() TArray<TObjectPtr<class UAudioComponent>> Loops; UPROPERTY() TObjectPtr<class UNiagaraSystem> SlashNs; UPROPERTY() TObjectPtr<UNiagaraSystem> SlashFireNs; UPROPERTY() TObjectPtr<UNiagaraSystem> HitNs;
	TArray<FEmNumber> Numbers; TArray<FEmFire> Fires; TArray<FEmChest> Chests; TArray<FEmShot> Shots; FEmStat Stat; FEmUse Near; bool bPlay = true, bBossOn = false; float AtkGap = 0, HurtFlash = 0, DeadT = -1, Fade = 1, AreaT = 9, ToastT = 9, ReadT = 99, BannerT = 9; FString Area, ToastS, ReadName, ReadText, Banner, Lesson; float LessonT = 0; FVector Dry = FVector::ZeroVector, Drop = FVector::ZeroVector; int32 DropN = 0; FName LastFire = TEXT("beach");
private:
	void SpawnAll(); void Light(FEmFire& F, bool bNow); void FindUse(); void Guide(float Dt); void Tour(float Dt); void Bot(float Dt); void Shot(const FString& N); FVector Ground(float X, float Z) const;
	double StopTill = 0, SlowTill = 0; float SlowK = 1, MusicT = 0, RunT = 0, LessonGap = 0; FName LessonId; TMap<FName, float> Wait; TMap<FName, int32> Shown;
	bool bTour = false, bBot = false; int32 TourI = -1; float TourT = 0, BotT = 0, BotStuck = 0, BotShot = 0, BotGuard = 0, FrameSum = 0, FrameMax = 0; int32 Frames = 0, BotStep = 0; FString ShotDir; TArray<FVector> BotWay; FVector BotLast = FVector::ZeroVector; TArray<FString> BotLog; float BotPath = 0;
};
