// The rules around the fighters: spawns, shrines, targets, hit stop, sounds, effects, death and return. Also drives the picture tour and the playing bot used for checks.
#pragma once
#include "GameFramework/GameModeBase.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "EmberFoe.h"
#include "EmberFolk.h"
#include "EmberPilgrim.h"
#include "EmberTouch.h"
#include "EmberGameMode.generated.h"

struct FEmStat { int32 Kills = 0, Hits = 0, Dodges = 0, Parries = 0, Blocks = 0, Stuns = 0, Alerts = 0, Swings = 0, Deaths = 0; };
struct FEmNumber { FVector P; float V, Age = 0; bool bCrit; };
struct FEmFire { FName Id; FString Name; FVector P; bool bLit = false, bHid = false; FVector Stand = FVector::ZeroVector; TWeakObjectPtr<class AEmDeep> Deep; TWeakObjectPtr<class UPointLightComponent> Light; TWeakObjectPtr<UNiagaraComponent> Fx; };
struct FEmChest { FVector P; int32 I = 0; bool bOpen = false; float K = 0; TWeakObjectPtr<class USceneComponent> Lid, Root; FName Flag; FEmGift Gift; TFunction<void()> Do; };
struct FEmGaze { float Yaw = 2.05f, Home = 2.05f, HeadA = 0, HeadP = 0, EyeA = 0, EyeP = 0; bool bTurn = false; FTransform Head, Eye[2]; }; // how Sister Adel stands and where she looks: body, head, eyes, in radians
struct FEmNpc { FName Who; FVector P; float Head = 1.5f; };
struct FEmRec // what a pilgrimage has brought: written down with it
{
	TMap<FName, int32> Stats, Up, F, Inv, Quests; TArray<FName> Done, Talismans, Spells = { TEXT("flame") }; TSet<int32> Chests; TMap<FName, int32> Stock; FName Talisman = TEXT("none"); int32 Level = 1, Kills = 0, Deaths = 0; float Time = 0;
	int32 Stat(FName N) const { const int32* V = Stats.Find(N); return V ? *V : 10; }
};
struct FEmTalk { FString Name; TArray<FString> L; int32 I = 0; float T = 0; TFunction<void()> Then; };
struct FEmWall { FName Area; TWeakObjectPtr<class UInstancedStaticMeshComponent> C; TWeakObjectPtr<class UMaterialInstanceDynamic> M; float K = 0; };
struct FEmShot { FVector P, V; float Dmg, Poise, Age = 0; TWeakObjectPtr<AEmFoe> Aim; TWeakObjectPtr<class UPointLightComponent> Light; };
struct FEmWave { FVector From; float Yaw, S = .6f, Len, Dmg; TWeakObjectPtr<AEmFoe> Owner; bool bHit = false; };
struct FEmGleam { TWeakObjectPtr<class UPointLightComponent> L; float I, Life, Age = 0; };
struct FEmCircle { TWeakObjectPtr<class UDecalComponent> D; TWeakObjectPtr<class UMaterialInstanceDynamic> M; float Life, Age = 0; };
enum class EScr : uint8 { Play, Title, Pause, Talk, Panel, Film };
struct FEmFilm { float T = 0, Dur = 0, From = 0, Per = 3; TFunction<void(float, FVector&, FVector&, float&)> Up; TFunction<void()> End; TArray<FString> L; bool bOut = false, bHard = false; }; // a moving picture with words under it
enum class EPage : uint8 { Main, Set, Ctl, Cred, New, Shrine, Level, Warp, Share, Shop, Smith, Ask, Gear, Journal, Map };
struct FEmPlanWord { FString N; FVector2D P; }; struct FEmPlanFloor { FString Name; float Lo = -999, Hi = 999; TArray<FEmPlanWord> T; }; struct FEmPlan { FName Key; FString Name; float Ox = 0; FBox2D R; TArray<FEmPlanFloor> F; }; // Data/maps.json: metres of the place
struct FEmItem { FString N, V, Sub; bool bOff = false; TFunction<void()> Do; TFunction<void(int32)> Side; TFunction<FString()> Text; TFunction<float()> K; /* in the squares of the bag and on the cards of the places */ FName Pic; FString Kind; TArray<FString> Rows; /* name|value|better 1, worse -1 */ bool bOn = false; };
struct FEmOpt { float Master = 1, Music = 1, Sfx = 1, Mouse = 1, Pad = 1; bool bInvY = false, bRumble = true, bRT = true, bBlur = true, bGrain = true, bFps = false, bHint = true, bNum = true, bQuiet = false, bTilt = true /* the picture leans with the walking abbey */; int32 Gfx = 2 /* 3: each part by itself */, Grp[6] = { 2, 2, 2, 2, 2, 2 } /* textures, shadows, light, mirrors, effects, plants */, Scale = 0, Icons = -1; float Bright = 1, Shake = 1, Fov = 52, Touch = 1, TouchSize = 1, TouchSee = .6f; FName Diff = TEXT("normal"); };
struct FEmUse { FString Text; TFunction<void()> Do; float D = 1e9f; };

UCLASS()
class EMBERFALL_API AEmGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	AEmGameMode(); virtual void StartPlay() override; virtual void EndPlay(const EEndPlayReason::Type R) override; virtual void Tick(float Dt) override; virtual void RestartPlayer(AController* C) override;
	// ---- targets
	TArrayView<AEmFighter* const> FoeList() const { return TArrayView<AEmFighter* const>(reinterpret_cast<AEmFighter* const*>(Foes.GetData()), Foes.Num()); }
	bool InCombat() const; AEmFoe* PickLock(float R); AEmFoe* SwitchLock(AEmFoe* C, float Dir); AEmFoe* SoftTarget(float Yaw, float R); AEmFoe* StabTarget(); AEmFoe* CritTarget(); int32 Attackers(const AEmFoe* Ex) const; bool OnScreen(const AEmFoe* E, FVector2D* At = nullptr) const; bool See(const FVector& A, const FVector& B) const; float Floor(const FVector& P) const; void Separate(AEmFighter* F);
	// ---- what happens
	void Use(); void Toast(const FString& S); void HitStop(float S); void Slow(float K, float S); void Damage(AEmFoe* E, float V, bool bCrit) { Numbers.Add({ E->Chest(.95f), V, 0, bCrit }); E->Seen = 0; } void Killed(AEmFoe* E); void PlayerDied(); void OnCue(AEmFoe* E) {} void Fireball(const FVector& P, const FVector& D, float Dmg, float Poise, AEmFoe* Aim); void Blast(const FVector& P, float R, float Dmg, float Poise);
	// ---- the great ones: the arena closes behind the pilgrim, everyone else waits outside
	void BossSet(); void StartBoss(AEmFoe* E); void EndBoss(bool bReset); void BossDead(AEmFoe* E); void BossTick(float Dt); bool CineAt(struct FMinimalViewInfo& Out) const; void Wave(const FVector& From, float Yaw, float Len, float Dmg, AEmFoe* By);
	AEmFoe* Boss = nullptr; const FEmBoss* BossB = nullptr; FEmFilm Film; bool bDawn = false; void Roll(FEmFilm F); void FilmTick(float Raw); void Opening(); void Ending(); float CineTurn = 0, CineSide = 1, CineT = -1, CineD = 0, BossLag = 1, BossT = 0; TSet<FName> Known, Beaten; TArray<AEmFoe*> Aside; TArray<FEmWave> Waves; TArray<FEmGleam> Gleams; TArray<FEmCircle> Circles; TArray<TPair<float, TFunction<void()>>> Later; UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Veils; UPROPERTY() TArray<TObjectPtr<class UMaterialInstanceDynamic>> VeilM; float VeilK = 0, Lit = 1; /* how bright thrown light may be: the eye opens in dark halls */
	// ---- screens, settings, the record (EmberMenu.cpp)
	EScr Scr = EScr::Play; EPage Page = EPage::Main; TArray<FEmItem> Items; int32 Sel = 0; TArray<FString> Cred; float CredY = 0, TitleT = 0, SplashT = -1; UPROPERTY() TObjectPtr<class UTexture2D> SplashP; void SplashTick(float Raw);
	/* on the way to another place: a picture of it, a word of advice, how far it is. Bound: the fire that the falling Curtain leads to */ FName Bound; float LoadT = -1, LoadP = 0, LoadOut = 0; bool bLoadGo = false, bFar = false; int32 LoadN = 0, LoadMax = 0; FString LoadS, LoadAt, LoadTip; UPROPERTY() TObjectPtr<class UTexture2D> LoadPic; bool Hold(FName Id); void LoadTick(float Raw); void Home(); void Pass(TFunction<void()>& T); FEmOpt Opt; void Picture() const; FString Slot; bool bAuto = false, bBegun = false, bSure = false; FBox2D Row(int32 I, const FVector2D& Sz) const; bool HasSave() const; bool TitleAt(struct FMinimalViewInfo& Out) const;
	TArray<FEmPlan> Plans; int32 MapK = 0, MapF = 0; float MapZ = 1; FVector2D MapC = FVector2D::ZeroVector, MapV = FVector2D::ZeroVector; /* what one wants in the middle, and what the edge of the sheet allows */ bool bMapOnly = false; UPROPERTY() TObjectPtr<class UTexture2D> MapT; FString MapN; int32 Tab = 0; FIntPoint Wish = FIntPoint::ZeroValue; float Fps = 0, GpuMs = 0; static const TArray<FString>& Tabs(); FBox2D TabBox(int32 I, const FVector2D& Sz) const; void SetPage(TFunctionRef<FEmItem&(const TCHAR*, TFunction<void()>)> Put); void OpenMap(int32 K, int32 F); void MapTick(float Raw); int32 PlanOf(const FVector& W) const; int32 FloorOf(int32 K, const FVector& W) const; FBox2D MapBox(const FVector2D& Sz) const; float MapScale(const FVector2D& Sz) const;
	void Show(EScr S, EPage P); void Pause(); void Resume(); void Begin(bool bNew); void Ahead(); /* brings the belfry in while the picture is black */ void Store() const; bool Load(); void LoadSettings(); void StoreSettings(); FString SaveFile() const; void MenuTick(float Raw); void Devices(float Raw); FEmTouch Tch; void Fingers(); TArray<FEmTouchBtn> Glass(float W) const; void Away_(); bool Back(const APlayerController* C) const { return C->WasInputKeyJustPressed(EKeys::Android_Back); } void Script(float Raw); void Mix(TArrayView<const float> V, float Raw); FVector BesideFire() const; void PadChanged(EInputDeviceConnectionState S, FPlatformUserId U, FInputDeviceId Id);
	// ---- the sanctuary, its people, and what is carried (EmberRpg.cpp)
	FEmRec Rec; FEmTalk Talk; TArray<FEmNpc> Npcs; UPROPERTY() TObjectPtr<class UPoseableMeshComponent> Nun; FEmGaze Gaze; void GazeTick(float Raw); UPROPERTY() TArray<TObjectPtr<AEmFolk>> Folk; TArray<FEmWall> Walls; FString Head, HeadSub; TArray<FString> Info; int32 TopRow = 0, Plus[4] = {}, GearAt = 0 /* hand, arm, charm, pocket */, WarpAt = -1 /* the place whose fires are shown; -1: all places */, WarpFrom = -1; UPROPERTY() TMap<FName, TObjectPtr<class UTexture2D>> Pics; class UTexture2D* Pic(FName N); bool Squares() const { return Page == EPage::Gear || (Page == EPage::Warp && WarpAt < 0); } int32 Beside(int32 I, FIntPoint D, const FVector2D& Sz) const; bool ReadPlans(); void GearPage(int32 Keep); void WarpPage(); TArray<FString> Toasts; bool bTalkCam = false; FVector TalkAt, TalkTo; FString GoalText; FVector GoalAt; bool bGoal = false; TFunction<void()> Curtain; FName Here;
	bool Fl(FName N) const { return Rec.F.FindRef(N) > 0 || Beaten.Contains(N); } int32 Cost(int32 Level) const { return FMath::FloorToInt(180 * FMath::Pow(float(Level), 1.32f) + 220); } void SetPlaces(); void OpenPanel(EPage P, int32 Keep = 0); void ClosePanel(); void Say(const FString& Name, const TArray<FString>& L, TFunction<void()> Then); void TalkTick(float Raw); void Next(); void TalkWith(FName Who); void EndTalk(); void Ask(); void Rest(int32 I); void OpenChest(int32 I); void Give(FName Kind, FName Id, int32 N = 1); void Quest(bool bQuiet = false); void RpgTick(float Dt); void WarpTo(FName Id); void Halt(); void Learn(FName Spell); TArray<FString> Journal() const; FName AreaOf(const FVector& P) const;
	// ---- the places below and beyond the abbey (EmberDeep.h)
	UPROPERTY() TArray<TObjectPtr<class AEmDeep>> Deeps; UPROPERTY() TObjectPtr<class AEmDeep> Deep; TArray<TWeakObjectPtr<AActor>> Away; void Again(); void GoTo(FName Fire); void AddFire(FEmFire F); int32 AddChest(const FVector& At, float Yaw, FEmChest C); AEmFoe* SpawnFoe(const FEmSpawn& S, const FVector& At); bool CanLeap() const; bool SameFloor(const AActor* A, const AActor* B, float M = 300) const; TFunction<bool()> Ready;
	// ---- heard and seen
	void SpawnAll(); void Kindle(FEmFire& F); void Light(FEmFire& F, bool bNow); void Flame(const FVector& P, float K = 1); void Gleam(const FVector& P, float I, float R, float Life, FLinearColor C = FLinearColor(1, .45f, .14f)); void SoundAt(const FString& N, const FVector& P, float Vol = 1, float Rate = 1, float Ref = 6); void Circle(const FVector& P, float R, float Life, int32 Kind, FLinearColor C = FLinearColor(3.6f, .95f, .14f));
	void Sound(const FString& N, AActor* At, float Vol = 1, float Rate = 1); void StepSound(AEmFighter* F, float Vol, float V); void SlashFx(AEmFighter* F, bool bFire); void Embers(const FVector& P, int32 N, float Spread, float Speed, FLinearColor C = FLinearColor(7, 1.7f, .25f)); void Sparks(const FVector& P, const FVector& D, int32 N, float K = 1); void Blood(const FVector& P, const FVector& D, int32 N); void Bone(const FVector& P, const FVector& D, int32 N); void Dust(const FVector& P, int32 N, float R); void Glint(const FVector& P);

	UPROPERTY() TObjectPtr<AEmPilgrim> Player; UPROPERTY() TArray<TObjectPtr<AEmFoe>> FoesHeld; TArray<AEmFoe*> Foes; UPROPERTY() TObjectPtr<class AEmFx> Fx; UPROPERTY() TMap<FString, TObjectPtr<class USoundBase>> Snd; UPROPERTY() TArray<TObjectPtr<class UAudioComponent>> Loops; UPROPERTY() TObjectPtr<class UNiagaraSystem> SlashNs; UPROPERTY() TObjectPtr<UNiagaraSystem> SlashFireNs; UPROPERTY() TObjectPtr<UNiagaraSystem> HitNs;
	TArray<FEmNumber> Numbers; TArray<FEmFire> Fires; TArray<FEmChest> Chests; TArray<FEmShot> Shots; FEmStat Stat; FEmUse Near; bool bPlay = true, bBossOn = false; float AtkGap = 0, HurtFlash = 0, DeadT = -1, Fade = 1, AreaT = 9, ToastT = 9, ReadT = 99, BannerT = 9; FString Area, ToastS, ReadName, ReadText, Banner, Lesson; float LessonT = 0; FVector Dry = FVector::ZeroVector, Drop = FVector::ZeroVector; int32 DropN = 0; FName LastFire = TEXT("beach"), Lock_;
private:
	TFunction<void()> After; FIntPoint NavWas = FIntPoint::ZeroValue; float NavT = 0, Opened = 0; FVector2D MouseWas = FVector2D::ZeroVector; int32 SkyN = 0; FDelegateHandle PadH;
	void FindUse(); void Guide(float Dt); void Tour(float Dt); void Bot(float Dt); void BotRoute(float Dt); void NavMap(); void Plan(); void Shot(const FString& N); FVector Ground(float X, float Z) const;
	double StopTill = 0, SlowTill = 0; float SlowK = 1, MusicT = 0, RunT = 0, LessonGap = 0; FName LessonId; TMap<FName, float> Wait; TMap<FName, int32> Shown;
	bool bTour = false, bBot = false; struct FEmLeg { FVector P; FName What; }; TArray<FEmLeg> Legs; FName LegFire; int32 TourI = -1; float TourT = 0, BotT = 0, BotStuck = 0, BotShot = 0, BotGuard = 0, FrameSum = 0, FrameMax = 0; int32 Frames = 0, BotStep = 0; FString ShotDir; TArray<FVector> BotWay; FVector BotLast = FVector::ZeroVector; TArray<FString> BotLog; float BotPath = 0;
};
