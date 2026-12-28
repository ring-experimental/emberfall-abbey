// The first screen, the pause screen, settings, the written record of a pilgrimage, and which device is in the hands. Also a script of key and pad events for checks.
#include "EmberGameMode.h"
#include "Engine/StaticMeshActor.h"
#include "UObject/UObjectIterator.h"
#include "EmberDeep.h"
#include "EmberPad.h"
#include "EmberFx.h"
#include "Camera/CameraTypes.h"
#include "Components/PointLightComponent.h"
#include "Components/AudioComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/GameUserSettings.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "HAL/IConsoleManager.h"
#include "RHI.h"
#include "Scalability.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "HAL/FileManager.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "UnrealClient.h"
#include "Misc/App.h"
#include "Engine/Engine.h"

static APlayerController* Pc(const AEmGameMode* G) { return G->Player ? Cast<APlayerController>(G->Player->GetController()) : nullptr; }

// ---------------------------------------------------------------- settings and record
static FString Section(const FString& Slot) { return TEXT("Emberfall") + Slot; }
void AEmGameMode::Picture() const // how much the graphics card is given to do
{
	Scalability::FQualityLevels Q = Scalability::GetQualityLevels(); const int32* L = Opt.Grp; Q.SetFromSingleQualityLevel(L[4] + 1); static const float Sc[] = { 0, 50, 67, 77, 100 }; Q.ResolutionQuality = Opt.Scale ? Sc[Opt.Scale] : Opt.Gfx == 1 ? 67 : Opt.Gfx ? 0 : 50; Q.TextureQuality = L[0] ? L[0] + 1 : 1; Q.ShadowQuality = L[1] + 1; Q.GlobalIlluminationQuality = L[2] + 1; Q.ReflectionQuality = L[3] + 1; Q.FoliageQuality = Q.ViewDistanceQuality = Q.LandscapeQuality = L[5] + 1; // the scale of 0 leaves it to the engine
	if (auto* U = UGameUserSettings::GetGameUserSettings()) { U->ScalabilityQuality = Q; if (!bAuto) U->SaveSettings(); } Scalability::SetQualityLevels(Q); auto Set = [](const TCHAR* N, int32 V) { if (auto* C = IConsoleManager::Get().FindConsoleVariable(N)) { if (C->GetInt() != V) C->Set(V, ECVF_SetByGameOverride); } else UE_LOG(LogTemp, Warning, TEXT("EMBER no setting %s"), N); };
	const bool b = Opt.bRT && GRHISupportsRayTracing; Set(TEXT("r.RayTracing.Enable"), b); Set(TEXT("r.Lumen.HardwareRayTracing"), b); Set(TEXT("r.Lumen.HardwareRayTracing.LightingMode"), b && L[3] == 2 ? 2 : 0); Set(TEXT("r.Lumen.Reflections.HardwareRayTracing.HitLighting"), b && L[3] == 1); /* people are not in the surface cache: at the middle step only rays that meet them are lit anew */ // 2: what is seen in a mirror is lit anew where the ray lands
	Set(TEXT("r.MotionBlurQuality"), Opt.bBlur ? 3 : 0); Set(TEXT("r.FilmGrain"), Opt.bGrain); if (GEngine) GEngine->DisplayGamma = 2.2f * Opt.Bright; FApp::SetUnfocusedVolumeMultiplier(Opt.bQuiet ? 0 : 1); EmPadPictures(Opt.Icons); for (auto& D : Deeps) if (D && D->bLoaded) D->Quality(Opt.Grp[4]);
	UE_LOG(LogTemp, Display, TEXT("EMBER picture %d, ray tracing %s"), Opt.Gfx, b ? TEXT("on") : GRHISupportsRayTracing ? TEXT("off") : TEXT("not there"));
}
void AEmGameMode::LoadSettings()
{
	const FString Se = Section(Slot); auto F = [&](const TCHAR* K, float& V) { GConfig->GetFloat(*Se, K, V, GGameUserSettingsIni); }; auto B = [&](const TCHAR* K, bool& V) { GConfig->GetBool(*Se, K, V, GGameUserSettingsIni); };
	if (!bAuto) { F(TEXT("Master"), Opt.Master); F(TEXT("Music"), Opt.Music); F(TEXT("Sfx"), Opt.Sfx); F(TEXT("Mouse"), Opt.Mouse); F(TEXT("Pad"), Opt.Pad); B(TEXT("InvY"), Opt.bInvY); B(TEXT("Rumble"), Opt.bRumble); FString D; if (GConfig->GetString(*Se, TEXT("Diff"), D, GGameUserSettingsIni) && FEmData::Get().Diffs.Contains(*D)) Opt.Diff = *D; } FEmData::Get().Diff = FEmData::Get().Diffs[Opt.Diff];
	if (!bAuto) { GConfig->GetInt(*Se, TEXT("Gfx"), Opt.Gfx, GGameUserSettingsIni); B(TEXT("RT"), Opt.bRT); for (int32& K : Opt.Grp) K = FMath::Clamp(Opt.Gfx, 0, 2); FString P; TArray<FString> Q; if (GConfig->GetString(*Se, TEXT("Parts"), P, GGameUserSettingsIni) && P.ParseIntoArray(Q, TEXT(" ")) == 6) for (int32 I = 0; I < 6; I++) Opt.Grp[I] = FMath::Clamp(FCString::Atoi(*Q[I]), 0, 2); GConfig->GetInt(*Se, TEXT("Scale"), Opt.Scale, GGameUserSettingsIni); GConfig->GetInt(*Se, TEXT("Icons"), Opt.Icons, GGameUserSettingsIni); Opt.Scale = FMath::Clamp(Opt.Scale, 0, 4); Opt.Icons = FMath::Clamp(Opt.Icons, -1, 1); B(TEXT("Blur"), Opt.bBlur); B(TEXT("Grain"), Opt.bGrain); B(TEXT("Fps"), Opt.bFps); B(TEXT("Hint"), Opt.bHint); B(TEXT("Numbers"), Opt.bNum); B(TEXT("Quiet"), Opt.bQuiet); F(TEXT("Bright"), Opt.Bright); F(TEXT("Shake"), Opt.Shake); F(TEXT("Fov"), Opt.Fov); Opt.Bright = FMath::Clamp(Opt.Bright, .7f, 1.4f); Opt.Fov = FMath::Clamp(Opt.Fov, 44.f, 72.f); } if (FParse::Value(FCommandLine::Get(), TEXT("EmGfx="), Opt.Gfx)) for (int32& K : Opt.Grp) K = FMath::Clamp(Opt.Gfx, 0, 2); FParse::Bool(FCommandLine::Get(), TEXT("EmRT="), Opt.bRT); Opt.Gfx = FMath::Clamp(Opt.Gfx, 0, 3); Picture();
}
void AEmGameMode::StoreSettings()
{
	FEmData::Get().Diff = FEmData::Get().Diffs[Opt.Diff]; if (bAuto) return; const FString Se = Section(Slot); auto F = [&](const TCHAR* K, float V) { GConfig->SetFloat(*Se, K, V, GGameUserSettingsIni); }; F(TEXT("Master"), Opt.Master); F(TEXT("Music"), Opt.Music); F(TEXT("Sfx"), Opt.Sfx); F(TEXT("Mouse"), Opt.Mouse); F(TEXT("Pad"), Opt.Pad);
	GConfig->SetBool(*Se, TEXT("InvY"), Opt.bInvY, GGameUserSettingsIni); GConfig->SetBool(*Se, TEXT("Rumble"), Opt.bRumble, GGameUserSettingsIni); GConfig->SetString(*Se, TEXT("Diff"), *Opt.Diff.ToString(), GGameUserSettingsIni); GConfig->SetInt(*Se, TEXT("Gfx"), Opt.Gfx, GGameUserSettingsIni); GConfig->SetBool(*Se, TEXT("RT"), Opt.bRT, GGameUserSettingsIni); GConfig->SetString(*Se, TEXT("Parts"), *FString::Printf(TEXT("%d %d %d %d %d %d"), Opt.Grp[0], Opt.Grp[1], Opt.Grp[2], Opt.Grp[3], Opt.Grp[4], Opt.Grp[5]), GGameUserSettingsIni); GConfig->SetInt(*Se, TEXT("Scale"), Opt.Scale, GGameUserSettingsIni); GConfig->SetInt(*Se, TEXT("Icons"), Opt.Icons, GGameUserSettingsIni); F(TEXT("Bright"), Opt.Bright); F(TEXT("Shake"), Opt.Shake); F(TEXT("Fov"), Opt.Fov); auto B = [&](const TCHAR* K, bool V) { GConfig->SetBool(*Se, K, V, GGameUserSettingsIni); }; B(TEXT("Blur"), Opt.bBlur); B(TEXT("Grain"), Opt.bGrain); B(TEXT("Fps"), Opt.bFps); B(TEXT("Hint"), Opt.bHint); B(TEXT("Numbers"), Opt.bNum); B(TEXT("Quiet"), Opt.bQuiet); GConfig->Flush(false, GGameUserSettingsIni);
}
FString AEmGameMode::SaveFile() const { return FPaths::ProjectSavedDir() / TEXT("SaveGames") / (TEXT("emberfall") + Slot + TEXT(".json")); }
bool AEmGameMode::HasSave() const { return FPaths::FileExists(SaveFile()); }
void AEmGameMode::Store() const
{
	if (bAuto || !bBegun || !Player) return; auto O = MakeShared<FJsonObject>(); auto Names = [&](const TCHAR* K, const auto& L) { TArray<TSharedPtr<FJsonValue>> A; for (const FName& N : L) A.Add(MakeShared<FJsonValueString>(N.ToString())); O->SetArrayField(K, A); }; TArray<FName> Burning; for (auto& F : Fires) if (F.bLit) Burning.Add(F.Id);
	Names(TEXT("lit"), Burning); Names(TEXT("beaten"), Beaten); Names(TEXT("known"), Known); Names(TEXT("owned"), Player->Owned); Names(TEXT("did"), Player->Did); O->SetStringField(TEXT("weapon"), Player->Weapon.ToString()); O->SetStringField(TEXT("fire"), LastFire.ToString()); O->SetNumberField(TEXT("souls"), Player->Souls);
	{ auto R = MakeShared<FJsonObject>(); auto Map = [&](const TCHAR* K, const TMap<FName, int32>& M) { auto Q = MakeShared<FJsonObject>(); for (auto& P : M) Q->SetNumberField(P.Key.ToString(), P.Value); R->SetObjectField(K, Q); }; auto Lst = [&](const TCHAR* K, const TArray<FName>& L) { TArray<TSharedPtr<FJsonValue>> A; for (FName N : L) A.Add(MakeShared<FJsonValueString>(N.ToString())); R->SetArrayField(K, A); };
	Map(TEXT("stats"), Rec.Stats); Map(TEXT("up"), Rec.Up); Map(TEXT("flags"), Rec.F); Map(TEXT("inv"), Rec.Inv); Map(TEXT("quests"), Rec.Quests); Map(TEXT("stock"), Rec.Stock); Lst(TEXT("done"), Rec.Done); Lst(TEXT("talismans"), Rec.Talismans); Lst(TEXT("spells"), Rec.Spells); TArray<TSharedPtr<FJsonValue>> C; for (int32 I : Rec.Chests) C.Add(MakeShared<FJsonValueNumber>(I)); R->SetArrayField(TEXT("chests"), C); R->SetStringField(TEXT("talisman"), Rec.Talisman.ToString()); R->SetNumberField(TEXT("level"), Rec.Level); R->SetNumberField(TEXT("kills"), Rec.Kills); R->SetNumberField(TEXT("deaths"), Rec.Deaths); R->SetNumberField(TEXT("time"), Rec.Time); R->SetNumberField(TEXT("flasks"), Player->MaxFlasks); R->SetNumberField(TEXT("fpflasks"), Player->MaxFpFlasks); O->SetObjectField(TEXT("rec"), R); }
	if (DropN) { O->SetNumberField(TEXT("lost"), DropN); O->SetArrayField(TEXT("at"), { MakeShared<FJsonValueNumber>(Drop.X), MakeShared<FJsonValueNumber>(Drop.Y), MakeShared<FJsonValueNumber>(Drop.Z) }); }
	FString S; FJsonSerializer::Serialize(O, TJsonWriterFactory<>::Create(&S)); const FString F = SaveFile(), T = F + TEXT(".new"); if (FFileHelper::SaveStringToFile(S, *T, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)) IFileManager::Get().Move(*F, *T, true, true); else UE_LOG(LogTemp, Error, TEXT("EMBER the record could not be written: %s"), *T);
}
bool AEmGameMode::Load()
{
	FString S; TSharedPtr<FJsonObject> O; if (!FFileHelper::LoadFileToString(S, *SaveFile()) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(S), O) || !O) { UE_LOG(LogTemp, Warning, TEXT("EMBER the record cannot be read")); return false; }
	auto Names = [&](const TCHAR* K) { TArray<FName> L; const TArray<TSharedPtr<FJsonValue>>* A; if (O->TryGetArrayField(K, A)) for (auto& V : *A) { FString N; if (V->TryGetString(N) && !N.IsEmpty()) L.Add(*N); } return L; }; const auto& W = FEmData::Get().Weapons;
	for (FName N : Names(TEXT("lit"))) for (auto& F : Fires) if (F.Id == N) Light(F, true); Beaten = TSet<FName>(Names(TEXT("beaten"))); Known = TSet<FName>(Names(TEXT("known"))); Player->Did = TSet<FName>(Names(TEXT("did"))); for (FName N : Names(TEXT("owned"))) if (W.Contains(N)) Player->Owned.AddUnique(N);
	FString X; if (O->TryGetStringField(TEXT("weapon"), X) && W.Contains(*X)) Player->Wield(*X); if (O->TryGetStringField(TEXT("fire"), X) && Fires.ContainsByPredicate([&](const FEmFire& F) { return F.Id == *X; })) LastFire = *X; double V = 0; if (O->TryGetNumberField(TEXT("souls"), V)) Player->Souls = V;
	Rec = FEmRec(); const TSharedPtr<FJsonObject>* Rp; if (O->TryGetObjectField(TEXT("rec"), Rp))
	{
		const auto& R = *Rp; auto Map = [&](const TCHAR* K, TMap<FName, int32>& M) { const TSharedPtr<FJsonObject>* Q; if (R->TryGetObjectField(K, Q)) for (auto& P : (*Q)->Values) { double N; if (P.Value->TryGetNumber(N)) M.Add(FName(*FString(P.Key)), N); } }; auto Lst = [&](const TCHAR* K, TArray<FName>& L) { const TArray<TSharedPtr<FJsonValue>>* Q; if (R->TryGetArrayField(K, Q)) { L.Reset(); for (auto& P : *Q) L.Add(*P->AsString()); } }; auto Nu = [&](const TCHAR* K, int32& N) { double Q; if (R->TryGetNumberField(K, Q)) N = Q; };
		Map(TEXT("stats"), Rec.Stats); Map(TEXT("up"), Rec.Up); Map(TEXT("flags"), Rec.F); Map(TEXT("inv"), Rec.Inv); Map(TEXT("quests"), Rec.Quests); Map(TEXT("stock"), Rec.Stock); Lst(TEXT("done"), Rec.Done); Lst(TEXT("talismans"), Rec.Talismans); Lst(TEXT("spells"), Rec.Spells); const TArray<TSharedPtr<FJsonValue>>* Q; if (R->TryGetArrayField(TEXT("chests"), Q)) for (auto& P : *Q) Rec.Chests.Add(P->AsNumber()); FString T; if (R->TryGetStringField(TEXT("talisman"), T)) Rec.Talisman = *T; Nu(TEXT("level"), Rec.Level); Nu(TEXT("kills"), Rec.Kills); Nu(TEXT("deaths"), Rec.Deaths); Nu(TEXT("flasks"), Player->MaxFlasks); Nu(TEXT("fpflasks"), Player->MaxFpFlasks); double Tm; if (R->TryGetNumberField(TEXT("time"), Tm)) Rec.Time = Tm;
		Rec.Talismans.RemoveAll([](FName N) { return !FEmData::Get().Talismans.Contains(N); });
	}
	for (auto& B : FEmData::Get().Bosses) if (Beaten.Contains(B.Key)) for (FName N : B.Value.Drop) if (W.Contains(N)) Player->Owned.AddUnique(N); else if (FEmData::Get().Items.Contains(N)) Rec.Inv.FindOrAdd(N) = 1; if (Beaten.Contains("overlord")) Rec.Spells.AddUnique("nova"); if (Beaten.Contains("troll")) Rec.Spells.AddUnique("bless"); // also for records from before there were such things
	for (auto& Q : Deeps) { TArray<FEmBoss> Bs = Q->Lesser; Bs.Add(Q->BossDef); for (auto& B : Bs) if (Beaten.Contains(B.At.Type)) for (FName N : B.Drop) if (W.Contains(N)) Player->Owned.AddUnique(N); else if (FEmData::Get().Talismans.Contains(N)) Rec.Talismans.AddUnique(N); if (Q->LastOn()) for (auto& F : Fires) if (F.Id == Q->Last) { F.bHid = false; if (F.Light.IsValid()) F.Light->SetVisibility(true); Kindle(F); } } for (auto& C : Chests) { C.bOpen = C.Flag.IsNone() ? Rec.Chests.Contains(C.I) : Rec.F.FindRef(C.Flag) > 0; } Player->Refit(); Quest(true);
	const TArray<TSharedPtr<FJsonValue>>* A; if (O->TryGetNumberField(TEXT("lost"), V) && O->TryGetArrayField(TEXT("at"), A) && A->Num() == 3) { DropN = V; Drop = FVector((*A)[0]->AsNumber(), (*A)[1]->AsNumber(), (*A)[2]->AsNumber()); } return true;
}
FVector AEmGameMode::BesideFire() const { const auto* F = Fires.FindByPredicate([&](const FEmFire& Q) { return Q.Id == LastFire; }); if (F && !F->Stand.IsZero()) return F->Stand; const FVector A = F ? F->P : Player->Feet(); return Ground(A.X / 100 + 1.6f, A.Y / 100 + 1.2f); }

// ---------------------------------------------------------------- screens
void AEmGameMode::Begin(bool bNew)
{
	Scr = EScr::Play; bPlay = bBegun = true; RunT = 0; AreaT = 9; Area.Reset(); Fade = 1; Player->CamPitch = -.13f; Items.Reset();
	if (!bNew && Load()) { GoTo(LastFire); SpawnAll(); Player->Place(BesideFire(), 0); Player->Respawn(); Player->CamYaw = PI; } else { Player->Place(Player->Feet(), Player->Yaw); Player->Restore(); Store(); }
	if (auto* C = Pc(this)) { C->SetInputMode(FInputModeGameOnly()); C->SetShowMouseCursor(false); } Player->Swallow(); UE_LOG(LogTemp, Display, TEXT("EMBER the pilgrimage %s, weapon %s, souls %d, at (%.0f, %.0f)"), bNew ? TEXT("begins") : TEXT("goes on"), *Player->Weapon.ToString(), Player->Souls, Player->Feet().X / 100, Player->Feet().Y / 100);
	if (bNew && (!Player->bBot && FCString::Strifind(FCommandLine::Get(), TEXT("EmScript")) == nullptr || FParse::Param(FCommandLine::Get(), TEXT("EmFilm")))) Opening();
}
void AEmGameMode::Show(EScr S, EPage P)
{
	Scr = S; Page = P; Sel = 0; bSure = false; CredY = 0; Items.Reset(); auto Add = [&](const TCHAR* N, TFunction<void()> Do) { FEmItem I; I.N = N; I.Do = MoveTemp(Do); Items.Add(MoveTemp(I)); }; auto Back = [this] { const int32 K = Page == EPage::Set ? 0 : Page == EPage::Ctl ? 1 : 2; const EScr Q = Scr; if (Page == EPage::Set) StoreSettings(); Show(Q, EPage::Main); Sel = FMath::Min(Items.Num() - 1, K + (Q == EScr::Title ? (HasSave() ? 2 : 1) : 4)); };
	if (P == EPage::Main)
	{
		if (S == EScr::Title) { if (HasSave()) Add(TEXT("이어하기"), [this] { After = [this] { Begin(false); }; }); Add(TEXT("새로운 순례"), [this] { if (HasSave() && !bSure) { bSure = true; Items[Sel].V = TEXT("지난 기록이 사라집니다. 한 번 더 누르세요"); return; } After = [this] { Begin(true); }; }); }
		else { Add(TEXT("순례를 잇는다"), [this] { Resume(); }); Add(TEXT("장비"), [this] { OpenPanel(EPage::Gear); }); Add(TEXT("여정"), [this] { OpenPanel(EPage::Journal); }); }
		if (S == EScr::Pause) Add(TEXT("지도"), [this] { OpenPanel(EPage::Map); }); Add(TEXT("설정"), [this] { Show(Scr, EPage::Set); }); Add(TEXT("조작"), [this] { Show(Scr, EPage::Ctl); });
		if (S == EScr::Title) Add(TEXT("제작에 쓰인 것들"), [this] { Show(Scr, EPage::Cred); }); else Add(TEXT("처음 화면으로"), [this] { After = [this] { Store(); bBegun = false; UGameplayStatics::SetGamePaused(this, false); UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this))); }; });
		Add(TEXT("끝내기"), [this] { After = [this] { Store(); UKismetSystemLibrary::QuitGame(this, Pc(this), EQuitPreference::Quit, false); }; });
	}
	else if (P == EPage::Set)
	{
		SetPage([&](const TCHAR* N, TFunction<void()> Do) -> FEmItem& { Add(N, MoveTemp(Do)); return Items.Last(); }); Add(TEXT("돌아가기"), Back);
	}
	else { if (P == EPage::Cred && !Cred.Num()) { FString Sr; TSharedPtr<FJsonObject> O; if (FFileHelper::LoadFileToString(Sr, *(FPaths::ProjectContentDir() / TEXT("Emberfall/Data/credits.json"))) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Sr), O) && O) for (auto& Q : O->GetArrayField(TEXT("sections"))) { Cred.Add(TEXT("#") + Q->AsObject()->GetStringField(TEXT("title"))); for (auto& V : Q->AsObject()->GetArrayField(TEXT("items"))) Cred.Add(V->AsString()); Cred.Add(FString()); } } Add(TEXT("돌아가기"), Back); }
	if (Fx && P != EPage::Main) Sound(TEXT("ui_open"), nullptr, .4f);
}
const TArray<FString>& AEmGameMode::Tabs() { static const TArray<FString> T = { TEXT("화면"), TEXT("그래픽"), TEXT("소리"), TEXT("조작"), TEXT("게임") }; return T; }
FBox2D AEmGameMode::TabBox(int32 I, const FVector2D& Sz) const { const float U = Sz.Y / 100, W = 15 * U, X = Sz.X / 2 + (I - Tabs().Num() / 2.f) * W; return FBox2D(FVector2D(X, 18.4f * U), FVector2D(X + W, 23 * U)); }
void AEmGameMode::SetPage(TFunctionRef<FEmItem&(const TCHAR*, TFunction<void()>)> Put)
{
	auto Num = [&](const TCHAR* N, float* V, float Lo, float Hi, float St, bool bPic = false, const TCHAR* Unit = nullptr) -> FEmItem& { auto& I = Put(N, nullptr); I.Text = [V, Unit] { return Unit ? FString::Printf(TEXT("%d%s"), FMath::RoundToInt(*V), Unit) : FString::Printf(TEXT("%d%%"), FMath::RoundToInt(*V * 100)); }; I.K = [V, Lo, Hi] { return (*V - Lo) / (Hi - Lo); }; I.Side = [this, V, Lo, Hi, St, bPic](int32 D) { *V = FMath::Clamp(FMath::RoundToFloat((*V + D * St) / St) * St, Lo, Hi); if (bPic) Picture(); }; return I; };
	auto Yes = [&](const TCHAR* N, bool* V, bool bPic = false) -> FEmItem& { auto Do = [this, V, bPic] { *V = !*V; if (bPic) Picture(); StoreSettings(); }; auto& I = Put(N, Do); I.Text = [V] { return FString(*V ? TEXT("켜기") : TEXT("끄기")); }; I.Side = [Do](int32) { Do(); }; return I; };
	auto Pick = [&](const TCHAR* N, TArray<FString> L, TFunction<int32()> Get, TFunction<void(int32)> Set, bool bRound = false) -> FEmItem& { auto& I = Put(N, nullptr); const int32 M = L.Num(); I.Text = [L, Get] { const int32 K = Get(); return L.IsValidIndex(K) ? L[K] : FString(TEXT("사용자 지정")); }; I.Side = [M, Get, Set, bRound](int32 D) { const int32 K = Get(), W = bRound ? (K + D + M) % M : FMath::Clamp(K + D, 0, M - 1); if (W != K) Set(W); }; return I; };
	auto* U = UGameUserSettings::GetGameUserSettings(); switch (Tab)
	{
	case 0:
	{
		if (!U) break; Wish = U->GetScreenResolution(); auto Size = [this](UGameUserSettings* Q) { Q->ApplyResolutionSettings(false); Q->SaveSettings(); Wish = Q->GetScreenResolution(); };
		Pick(TEXT("화면 방식"), { TEXT("전체 화면"), TEXT("테두리 없는 창"), TEXT("창") }, [U] { return int32(U->GetFullscreenMode()); }, [U, Size](int32 K) { const auto M = EWindowMode::ConvertIntToWindowMode(K); const FIntPoint D = U->GetDesktopResolution(); U->SetFullscreenMode(M); if (M != EWindowMode::Windowed) U->SetScreenResolution(D); else if (U->GetScreenResolution().Y >= D.Y) U->SetScreenResolution(D.X > 1920 ? FIntPoint(1920, 1080) : D.X > 1600 ? FIntPoint(1600, 900) : FIntPoint(1280, 720)); Size(U); });
		{ auto& I = Put(TEXT("해상도"), [this, U, Size] { if (U->GetFullscreenMode() == EWindowMode::WindowedFullscreen || Wish == U->GetScreenResolution()) return; U->SetScreenResolution(Wish); Size(U); }); I.Sub = TEXT("좌우로 고른 뒤 확인을 누르면 바뀐다"); I.Text = [this, U] { if (U->GetFullscreenMode() == EWindowMode::WindowedFullscreen) return FString(TEXT("화면에 맞춤")); return FString::Printf(TEXT("%d × %d%s"), Wish.X, Wish.Y, Wish == U->GetScreenResolution() ? TEXT("") : TEXT("  적용?")); };
		I.Side = [this, U](int32 D) { if (U->GetFullscreenMode() == EWindowMode::WindowedFullscreen) return; const FIntPoint Dk = U->GetDesktopResolution(); TArray<FIntPoint> L; UKismetSystemLibrary::GetSupportedFullscreenResolutions(L); for (const FIntPoint& Q : { FIntPoint(1280, 720), FIntPoint(1600, 900), FIntPoint(1920, 1080), FIntPoint(2560, 1440), Dk }) L.AddUnique(Q); L.RemoveAll([&](const FIntPoint& Q) { return Q.X > Dk.X || Q.Y > Dk.Y || Q.Y < 720 || Q.X < Q.Y; }); L.Sort([](const FIntPoint& A, const FIntPoint& B) { return A.X != B.X ? A.X < B.X : A.Y < B.Y; }); int32 K = 0; while (K + 1 < L.Num() && L[K] != Wish) K++; Wish = L[FMath::Clamp(K + D, 0, L.Num() - 1)]; }; }
		{ auto Do = [U] { U->SetVSyncEnabled(!U->IsVSyncEnabled()); U->ApplyNonResolutionSettings(); U->SaveSettings(); }; auto& I = Put(TEXT("수직 동기화"), Do); I.Text = [U] { return FString(U->IsVSyncEnabled() ? TEXT("켜기") : TEXT("끄기")); }; I.Side = [Do](int32) { Do(); }; I.Sub = TEXT("화면이 어긋나 찢어져 보이는 것을 막는다"); }
		static const int32 Li[] = { 30, 60, 90, 120, 144, 165, 240, 0 }; Pick(TEXT("프레임 제한"), { TEXT("30"), TEXT("60"), TEXT("90"), TEXT("120"), TEXT("144"), TEXT("165"), TEXT("240"), TEXT("제한 없음") }, [U] { const int32 V = FMath::RoundToInt(U->GetFrameRateLimit()); if (V <= 0) return 7; for (int32 I = 0; I < 7; I++) if (Li[I] >= V) return I; return 7; }, [U](int32 K) { U->SetFrameRateLimit(Li[K]); U->ApplyNonResolutionSettings(); U->SaveSettings(); }).Sub = TEXT("낮추면 그래픽카드의 열과 소음이 줄어든다");
		Num(TEXT("밝기"), &Opt.Bright, .7f, 1.4f, .05f, true); Num(TEXT("시야각"), &Opt.Fov, 44, 72, 2, false, TEXT("°")).Sub = TEXT("위아래로 보이는 각도"); Yes(TEXT("움직임 흐림"), &Opt.bBlur, true); Yes(TEXT("필름 입자"), &Opt.bGrain, true); Yes(TEXT("프레임 수 표시"), &Opt.bFps); break;
	}
	case 1:
	{
		const TArray<FString> Lv = { TEXT("하"), TEXT("중"), TEXT("상") }; auto& All = Pick(TEXT("전체 화질"), Lv, [this] { return Opt.Gfx; }, [this](int32 K) { Opt.Gfx = K; for (int32& Q : Opt.Grp) Q = K; Picture(); }); All.Sub = TEXT("아래 항목을 한꺼번에 바꾼다");
		Pick(TEXT("업스케일링"), { TEXT("자동"), TEXT("성능"), TEXT("균형"), TEXT("품질"), TEXT("원본 해상도") }, [this] { return Opt.Scale; }, [this](int32 K) { Opt.Scale = K; Picture(); }).Sub = TEXT("작게 그린 뒤 크게 되살린다. 성능 쪽일수록 가볍다");
		auto Ray = [this] { if (GRHISupportsRayTracing) { Opt.bRT = !Opt.bRT; Picture(); StoreSettings(); } }; { auto& I = Put(TEXT("레이트레이싱"), Ray); I.Text = [this] { return FString(!GRHISupportsRayTracing ? TEXT("지원하지 않음") : Opt.bRT ? TEXT("켜기") : TEXT("끄기")); }; I.Side = [Ray](int32) { Ray(); }; I.Sub = TEXT("빛과 반사를 광선으로 계산한다"); }
		static const TCHAR* Na[] = { TEXT("텍스처"), TEXT("그림자"), TEXT("간접 조명"), TEXT("반사"), TEXT("효과와 후처리"), TEXT("풀과 먼 풍경") }; for (int32 G = 0; G < 6; G++) Pick(Na[G], Lv, [this, G] { return Opt.Grp[G]; }, [this, G](int32 K) { Opt.Grp[G] = K; bool b = true; for (int32 Q : Opt.Grp) b &= Q == K; Opt.Gfx = b ? K : 3; Picture(); }); break;
	}
	case 2: Num(TEXT("전체 소리"), &Opt.Master, 0, 1, .1f); Num(TEXT("음악"), &Opt.Music, 0, 1, .1f); Num(TEXT("효과음"), &Opt.Sfx, 0, 1, .1f); Yes(TEXT("다른 창을 볼 때 소리 끄기"), &Opt.bQuiet, true); break;
	case 3: Num(TEXT("마우스 감도"), &Opt.Mouse, .2f, 2.5f, .1f); Num(TEXT("게임패드 감도"), &Opt.Pad, .3f, 2.5f, .1f); Yes(TEXT("위아래 뒤집기"), &Opt.bInvY); Yes(TEXT("게임패드 진동"), &Opt.bRumble); Pick(TEXT("패드 버튼 그림"), { TEXT("자동"), TEXT("Xbox"), TEXT("PlayStation") }, [this] { return Opt.Icons + 1; }, [this](int32 K) { Opt.Icons = K - 1; EmPadPictures(Opt.Icons); }, true); break;
	default: { static const FName Order[] = { "easy", "normal", "hard" }; TArray<FString> L; for (FName N : Order) L.Add(FEmData::Get().Diffs[N].Name); Pick(TEXT("난이도"), L, [this] { int32 I = 0; while (I < 2 && Order[I] != Opt.Diff) I++; return I; }, [this](int32 K) { Opt.Diff = Order[K]; }, true); Yes(TEXT("조작 도움말"), &Opt.bHint); Yes(TEXT("피해 숫자"), &Opt.bNum); Num(TEXT("화면 흔들림"), &Opt.Shake, 0, 1, .1f); }
	}
}
void AEmGameMode::Pause() { if (Scr != EScr::Play || !Player->Alive() || DeadT >= 0 || CineT >= 0) return; Sound(TEXT("ui_open"), nullptr, .4f); UGameplayStatics::SetGlobalTimeDilation(this, 1); UGameplayStatics::SetGamePaused(this, true); Opened = .12f; Show(EScr::Pause, EPage::Main); if (auto* C = Pc(this)) { FInputModeGameAndUI M; M.SetHideCursorDuringCapture(false); C->SetInputMode(M); } }
void AEmGameMode::Resume() { Sound(TEXT("ui_close"), nullptr, .35f); Scr = EScr::Play; Items.Reset(); UGameplayStatics::SetGamePaused(this, false); if (auto* C = Pc(this)) { C->SetInputMode(FInputModeGameOnly()); C->SetShowMouseCursor(false); } Player->Swallow(); }
FBox2D AEmGameMode::Row(int32 I, const FVector2D& Sz) const // where a line of the menu stands; the painter and the mouse both ask here
{
	const float U = Sz.Y / 100; if (Page == EPage::Map) return FBox2D(FVector2D(4 * U, (22 + I * 5.2f) * U), FVector2D(36 * U, (26.6f + I * 5.2f) * U)); if (Page == EPage::Journal) return FBox2D(FVector2D(Sz.X / 2 - 20 * U, 88 * U), FVector2D(Sz.X / 2 + 20 * U, 93 * U)); if (Page >= EPage::Shrine) { const int32 K = I - TopRow; if (K < 0 || K > 8) return FBox2D(FVector2D(-9, -9), FVector2D(-8, -8)); const float X = Page == EPage::Gear ? Sz.X / 2 - 44 * U : Sz.X - 74 * U; return FBox2D(FVector2D(X, (23 + K * 7.2f) * U), FVector2D(X + (Page == EPage::Gear ? 88 : 68) * U, (29.6f + K * 7.2f) * U)); } if (Page == EPage::Ctl || Page == EPage::Cred) return FBox2D(FVector2D(Sz.X / 2 - 20 * U, 88 * U), FVector2D(Sz.X / 2 + 20 * U, 93 * U)); if (Page == EPage::Set) return FBox2D(FVector2D(Sz.X / 2 - 44 * U, (27 + I * 5.8f) * U), FVector2D(Sz.X / 2 + 44 * U, (32.2f + I * 5.8f) * U));
	if (Scr == EScr::Title) return FBox2D(FVector2D(9 * U, (50 + I * 6.2f) * U), FVector2D(60 * U, (55.6f + I * 6.2f) * U)); return FBox2D(FVector2D(Sz.X / 2 - 24 * U, (36 + I * 6.2f) * U), FVector2D(Sz.X / 2 + 24 * U, (41.4f + I * 6.2f) * U));
}
void AEmGameMode::MenuTick(float Raw)
{
	auto* C = Pc(this); if (!C || !C->PlayerInput) return; C->SetShowMouseCursor(!Player->bPad); if (After) { Fade = FMath::Min(1.f, Fade + Raw * 1.6f); if (Fade >= 1) { auto F = MoveTemp(After); After = nullptr; F(); } return; } if (Curtain) return; Fade = FMath::Max(0.f, Fade - Raw * (Scr == EScr::Panel ? 2 : .8f)); if (Sel >= Items.Num() || Player->bBot) return;
	if (Opened > 0) { Opened -= Raw; if (Scr != EScr::Panel) Fade = 0; return; } // the press that opened the screen is still "just pressed" a frame later
	auto Hit = [&](std::initializer_list<FKey> L) { for (auto& K : L) if (C->WasInputKeyJustPressed(K)) return true; return false; }; auto Dn = [&](std::initializer_list<FKey> L) { for (auto& K : L) if (C->IsInputKeyDown(K)) return true; return false; }; const float Lx = C->PlayerInput->GetRawKeyValue(EKeys::Gamepad_LeftX), Ly = C->PlayerInput->GetRawKeyValue(EKeys::Gamepad_LeftY);
	FIntPoint D((Dn({ EKeys::D, EKeys::Right, EKeys::Gamepad_DPad_Right }) ? 1 : 0) - (Dn({ EKeys::A, EKeys::Left, EKeys::Gamepad_DPad_Left }) ? 1 : 0), (Dn({ EKeys::S, EKeys::Down, EKeys::Gamepad_DPad_Down }) ? 1 : 0) - (Dn({ EKeys::W, EKeys::Up, EKeys::Gamepad_DPad_Up }) ? 1 : 0)); if (D == FIntPoint::ZeroValue) { if (FMath::Abs(Ly) > .55f && FMath::Abs(Ly) >= FMath::Abs(Lx)) D.Y = Ly > 0 ? -1 : 1; else if (FMath::Abs(Lx) > .55f) D.X = Lx > 0 ? 1 : -1; }
	FIntPoint Go(0, 0); if (D != NavWas) { NavWas = D; NavT = .36f; Go = D; } else if (D != FIntPoint::ZeroValue && (NavT -= Raw) <= 0) { NavT = .105f; Go = D; } const int32 Old = Sel;
	if (Page == EPage::Cred) CredY = FMath::Max(0.f, CredY + Raw * (3 + D.Y * 22) + (Hit({ EKeys::MouseScrollDown }) ? 6 : 0) - (Hit({ EKeys::MouseScrollUp }) ? 6 : 0)); else if (Go.Y) Sel = (Sel + Go.Y + Items.Num()) % Items.Num();
	bool bOk = Hit({ EKeys::Enter, EKeys::SpaceBar, EKeys::E, EKeys::Gamepad_FaceButton_Bottom }); int32 Side = Go.X; float Mx = 0, My = 0; FVector2D V(1, 1); if (GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(V); const bool bClick = Hit({ EKeys::LeftMouseButton });
	if (!Player->bPad && C->GetMousePosition(Mx, My)) { const FVector2D M(Mx, My); const bool bMoved = !M.Equals(MouseWas, 1); MouseWas = M; if (bMoved || bClick) for (int32 I = 0; I < Items.Num(); I++) { const FBox2D R = Row(I, V); if (!R.IsInside(M)) continue; Sel = I; if (bClick) { if (Items[I].Side) Side = M.X > (R.Min.X + R.Max.X) / 2 + V.Y * .2f ? 1 : -1; else bOk = true; } } }
	if (Page == EPage::Set) { const int32 N = Tabs().Num(); int32 To = Tab; if (Hit({ EKeys::Tab, EKeys::Gamepad_RightShoulder })) To = (Tab + 1) % N; if (Hit({ EKeys::Q, EKeys::Gamepad_LeftShoulder })) To = (Tab + N - 1) % N; if (bClick) for (int32 I = 0; I < N; I++) if (TabBox(I, V).IsInside(FVector2D(Mx, My))) To = I; if (To != Tab) { StoreSettings(); Tab = To; Show(Scr, EPage::Set); return; } }
	if (Page == EPage::Map) { MapTick(Raw); if (Sel != Old && Sel < Plans[MapK].F.Num()) OpenMap(MapK, Sel); if (Go.X && Items.Num() > Plans[MapK].F.Num() + 1) { auto F = Items[Items.Num() - 2].Do; F(); return; } if (bMapOnly && Hit({ EKeys::M, EKeys::Gamepad_Special_Left, EKeys::Gamepad_Special_Right })) { Resume(); return; } }
	if (Sel < TopRow) TopRow = Sel; if (Sel > TopRow + 8) TopRow = Sel - 8; if (Sel != Old) { Sound(TEXT("ui_hover"), nullptr, .3f); bSure = false; for (auto& I : Items) I.V.Reset(); } if (Side && Items[Sel].Side) { auto F = Items[Sel].Side; F(Side); Sound(TEXT("ui_click"), nullptr, .4f); if (Page != EPage::Set) return; StoreSettings(); if (Items[Sel].N == TEXT("게임패드 진동")) Player->Rumble(.7f, .25f); return; }
	if (bOk && Items[Sel].Do) { UE_LOG(LogTemp, Display, TEXT("EMBER menu: %s"), *Items[Sel].N); Sound(TEXT("ui_click"), nullptr, .5f); auto F = Items[Sel].Do; F(); return; }
	if (Hit({ EKeys::Escape, EKeys::BackSpace, EKeys::Gamepad_FaceButton_Right }) || (Scr == EScr::Pause && Hit({ EKeys::Gamepad_Special_Right }))) { if (Page != EPage::Main) { if (Page == EPage::Set) StoreSettings(); auto F = Items.Last().Do; F(); Sound(TEXT("ui_close"), nullptr, .35f); } else if (Scr == EScr::Pause) Resume(); }
}
// ---- the map: drawn beforehand by tools/maps.py, one sheet for each floor, held only while somebody looks at it
int32 AEmGameMode::PlanOf(const FVector& W) const { int32 Best = 0; for (int32 I = 0; I < Plans.Num(); I++) if (FMath::Abs(W.X / 100 - Plans[I].Ox) < FMath::Abs(W.X / 100 - Plans[Best].Ox)) Best = I; return Best; }
int32 AEmGameMode::FloorOf(int32 K, const FVector& W) const { if (!Plans.IsValidIndex(K)) return 0; const auto& F = Plans[K].F; const float Y = W.Z / 100; for (int32 I = 0; I < F.Num(); I++) if (Y >= F[I].Lo) return I; return FMath::Max(0, F.Num() - 1); }
FBox2D AEmGameMode::MapBox(const FVector2D& Sz) const { const float U = Sz.Y / 100; return FBox2D(FVector2D(39 * U, 6 * U), FVector2D(Sz.X - 6 * U, 92 * U)); }
float AEmGameMode::MapScale(const FVector2D& Sz) const { const FVector2D A = MapBox(Sz).GetSize(), R = Plans[MapK].R.GetSize(); return FMath::Min(A.X / R.X, A.Y / R.Y) * MapZ; }
void AEmGameMode::OpenMap(int32 K, int32 F)
{
	if (!Plans.Num()) { FString S; TSharedPtr<FJsonObject> O; const FString At = FPaths::ProjectContentDir() / TEXT("Emberfall/Data/maps.json"); if (!FFileHelper::LoadFileToString(S, *At) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(S), O) || !O) { UE_LOG(LogTemp, Error, TEXT("EMBER no maps at %s"), *At); Show(EScr::Pause, EPage::Main); return; }
		for (const TCHAR* N : { TEXT("abbey"), TEXT("belfry"), TEXT("cradle"), TEXT("cruise") }) { const TSharedPtr<FJsonObject>* Q; if (!O->TryGetObjectField(N, Q)) continue; FEmPlan P; P.Key = N; P.Name = (*Q)->GetStringField(TEXT("n")); for (auto& D : Deeps) if (D->Key == P.Key) P.Ox = D->Ox; const auto& R = (*Q)->GetArrayField(TEXT("r")); P.R = FBox2D(FVector2D(R[0]->AsNumber(), R[1]->AsNumber()), FVector2D(R[2]->AsNumber(), R[3]->AsNumber())); for (auto& V : (*Q)->GetArrayField(TEXT("f"))) { auto G = V->AsObject(); FEmPlanFloor L; L.Name = G->GetStringField(TEXT("n")); L.Lo = G->GetNumberField(TEXT("lo")); L.Hi = G->GetNumberField(TEXT("hi")); for (auto& W : G->GetArrayField(TEXT("t"))) { const auto& A = W->AsArray(); L.T.Add({ A[0]->AsString(), FVector2D(A[1]->AsNumber(), A[2]->AsNumber()) }); } P.F.Add(MoveTemp(L)); } Plans.Add(MoveTemp(P)); }
		if (!Plans.Num()) { Show(EScr::Pause, EPage::Main); return; } K = PlanOf(Player->GetActorLocation()); F = FloorOf(K, Player->GetActorLocation()); }
	const bool bNew = !Items.Num() || K != MapK; if (bNew) { const FVector W = Player->GetActorLocation(); const FBox2D R = Plans[K].R; MapZ = R.GetSize().X > R.GetSize().Y * 3 ? 2 : 1; MapV = MapC = K == PlanOf(W) ? FVector2D(W.X / 100 - Plans[K].Ox, W.Y / 100) : R.GetCenter(); } MapK = K; MapF = FMath::Clamp(F, 0, Plans[K].F.Num() - 1);
	const FString N = FString::Printf(TEXT("%s_%d"), *Plans[K].Key.ToString(), MapF); if (N != MapN || !MapT) { MapN = N; MapT = FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir() / TEXT("Emberfall/Data/maps") / (N + TEXT(".jpg"))); UE_LOG(LogTemp, Display, TEXT("EMBER map %s %s"), *N, MapT ? TEXT("open") : TEXT("is missing")); if (MapT) { MapT->Filter = TF_Trilinear; MapT->AddressX = MapT->AddressY = TA_Clamp; MapT->UpdateResource(); } }
	if (!bNew) return; Items.Reset(); auto Add = [&](const FString& S, TFunction<void()> Do) { FEmItem I; I.N = S; I.Do = MoveTemp(Do); Items.Add(MoveTemp(I)); }; for (auto& Q : Plans[K].F) Add(Q.Name, nullptr); const int32 Mine = PlanOf(Player->GetActorLocation()); auto Been = [&](int32 I) { return I == Mine || Fires.ContainsByPredicate([&](const FEmFire& Q) { return Q.bLit && PlanOf(Q.P) == I; }); }; int32 Nx = K; do Nx = (Nx + 1) % Plans.Num(); while (Nx != K && !Been(Nx));
	if (Nx != K) Add(TEXT("다음 지도 — ") + Plans[Nx].Name, [this, Nx, Mine] { OpenMap(Nx, Nx == Mine ? FloorOf(Nx, Player->GetActorLocation()) : 0); }); Add(TEXT("돌아가기"), [this] { MapT = nullptr; MapN.Reset(); if (bMapOnly) Resume(); else { Show(EScr::Pause, EPage::Main); Sel = 3; } }); Sel = MapF; TopRow = 0;
}
void AEmGameMode::MapTick(float Raw) // nearer, farther, aside
{
	auto* C = Pc(this); FVector2D V(1, 1); if (GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(V); auto Ax = [&](const FKey& K) { return C->PlayerInput->GetRawKeyValue(K); }; auto Dz = [](float X) { return FMath::Abs(X) > .2f ? X : 0.f; };
	float Zm = (Dz(Ax(EKeys::Gamepad_RightTriggerAxis)) - Dz(Ax(EKeys::Gamepad_LeftTriggerAxis))) * Raw * 1.6f; if (C->WasInputKeyJustPressed(EKeys::MouseScrollUp)) Zm += .25f; if (C->WasInputKeyJustPressed(EKeys::MouseScrollDown)) Zm -= .25f; MapZ = FMath::Clamp(MapZ * FMath::Exp(Zm), 1.f, 6.f);
	const float S = MapScale(V); FVector2D Mv = FVector2D(Dz(Ax(EKeys::Gamepad_RightX)), -Dz(Ax(EKeys::Gamepad_RightY))) * Raw * V.Y * .7f / S; static FVector2D Was(0, 0); float Mx = 0, My = 0; if (C->GetMousePosition(Mx, My)) { const FVector2D M(Mx, My); if (C->IsInputKeyDown(EKeys::LeftMouseButton) && !C->WasInputKeyJustPressed(EKeys::LeftMouseButton) && MapBox(V).IsInside(M)) Mv -= (M - Was) / S; Was = M; }
	const FVector2D H = MapBox(V).GetSize() / S / 2; const FBox2D R = Plans[MapK].R; auto Fit = [](double X, double A, double B, double Hf) { return B - A <= Hf * 2 ? (A + B) / 2 : FMath::Clamp(X, A + Hf, B - Hf); }; if (!Mv.IsNearlyZero()) MapC = MapV + Mv; MapV = FVector2D(Fit(MapC.X, R.Min.X, R.Max.X, H.X), Fit(MapC.Y, R.Min.Y, R.Max.Y, H.Y));
}
bool AEmGameMode::TitleAt(FMinimalViewInfo& Out) const // a slow sway inside the ruined choir
{
	if (Scr != EScr::Title) return false; const float T = TitleT; static float Z0 = 0; static bool bZ = false; if (!bZ) { bZ = true; Z0 = Ground(1, -34).Z; } const float X = .5f - FMath::Sin(T * .05f) * 3.2f; Out.Location = EmAt(X, 0, -34 + FMath::Sin(T * .037f) * .7f); Out.Location.Z = Z0 + 250 + FMath::Cos(T * .04f) * 14; Out.Rotation = FRotator(6.5f + FMath::Sin(T * .031f) * .6f, 180 - 7 + FMath::Sin(T * .043f) * 1.2f, 0);
	float As = 16.f / 9; if (GEngine && GEngine->GameViewport) { FVector2D S; GEngine->GameViewport->GetViewportSize(S); if (S.Y > 1) As = S.X / S.Y; } Out.FOV = FMath::RadiansToDegrees(2 * FMath::Atan(FMath::Tan(FMath::DegreesToRadians(19.f)) * As)); Out.AspectRatio = As; Out.bConstrainAspectRatio = false; return true;
}
void AEmGameMode::Mix(TArrayView<const float> V, float Raw) { static const bool Mus[] = { false, false, false, true, true, false, true, false, true, true, true }; for (int32 I = 0; I < Loops.Num() && I < V.Num(); I++) if (Loops[I]) { const float To = FMath::Max(.001f, V[I] * Opt.Master * (Mus[I] ? Opt.Music : Opt.Sfx)); Loops[I]->SetVolumeMultiplier(FMath::FInterpTo(Loops[I]->VolumeMultiplier, To, Raw, Scr == EScr::Play ? 1.1f : 3)); } }

// ---------------------------------------------------------------- the device in the hands
void AEmGameMode::Devices(float Raw)
{
	auto* C = Pc(this); if (!C || !C->PlayerInput || Player->bBot) return; static const TArray<FKey> Pads = { EKeys::Gamepad_FaceButton_Bottom, EKeys::Gamepad_FaceButton_Right, EKeys::Gamepad_FaceButton_Left, EKeys::Gamepad_FaceButton_Top, EKeys::Gamepad_LeftShoulder, EKeys::Gamepad_RightShoulder, EKeys::Gamepad_LeftTrigger, EKeys::Gamepad_RightTrigger, EKeys::Gamepad_LeftThumbstick, EKeys::Gamepad_RightThumbstick, EKeys::Gamepad_DPad_Up, EKeys::Gamepad_DPad_Down, EKeys::Gamepad_DPad_Left, EKeys::Gamepad_DPad_Right, EKeys::Gamepad_Special_Left, EKeys::Gamepad_Special_Right };
	static const TArray<FKey> Keys = { EKeys::W, EKeys::A, EKeys::S, EKeys::D, EKeys::Up, EKeys::Down, EKeys::Left, EKeys::Right, EKeys::E, EKeys::F, EKeys::Q, EKeys::R, EKeys::T, EKeys::C, EKeys::X, EKeys::One, EKeys::Two, EKeys::Three, EKeys::SpaceBar, EKeys::Enter, EKeys::Escape, EKeys::Tab, EKeys::M, EKeys::LeftShift, EKeys::LeftMouseButton, EKeys::RightMouseButton };
	bool bP = false, bK = false; for (auto& K : Pads) bP |= C->WasInputKeyJustPressed(K); for (auto& K : Keys) bK |= C->WasInputKeyJustPressed(K); for (auto& K : { EKeys::Gamepad_LeftX, EKeys::Gamepad_LeftY, EKeys::Gamepad_RightX, EKeys::Gamepad_RightY }) bP |= FMath::Abs(C->PlayerInput->GetRawKeyValue(K)) > .5f;
	float Mx = 0, My = 0; C->GetInputMouseDelta(Mx, My); static float Moved = 0, Quiet = 0; if (FMath::Abs(Mx) + FMath::Abs(My) > 0) { Quiet = 0; Moved += FMath::Abs(Mx) + FMath::Abs(My); } else if ((Quiet += Raw) > .4f) Moved = 0; if (Moved > 4) bK = true; const bool Was = Player->bPad; if (bP) { Player->bPad = true; Moved = 0; } else if (bK) Player->bPad = false; if (Was != Player->bPad) UE_LOG(LogTemp, Display, TEXT("EMBER in the hands: %s"), Player->bPad ? TEXT("pad") : TEXT("keyboard and mouse"));
}
void AEmGameMode::PadChanged(EInputDeviceConnectionState S, FPlatformUserId, FInputDeviceId Id)
{
	if (!Player || Player->bBot || GetWorld()->GetRealTimeSeconds() < 2) return; if (S == EInputDeviceConnectionState::Connected) Toast(TEXT("게임패드가 연결되었습니다")); else if (S == EInputDeviceConnectionState::Disconnected && Player->bPad) { Player->bPad = false; Toast(TEXT("게임패드 연결이 끊겼습니다")); Pause(); }
}

// ---------------------------------------------------------------- checks: -EmScript=file sends key and pad events through the player controller.  down KEY | up KEY | tap KEY [s] | axis KEY v | wait s | say NAME | shot NAME | place x z | what x y (0..1: names what stands there in the picture) | quit
void AEmGameMode::Script(float Raw)
{
	static TArray<FString> L; static int32 I = 0; static float W = 1.5f; static bool bRead = false; static TMap<FKey, float> Ax; static TArray<TPair<float, FKey>> Up; if (!bRead) { bRead = true; FString F; FParse::Value(FCommandLine::Get(), TEXT("EmScript="), F); if (!FFileHelper::LoadFileToStringArray(L, *F)) UE_LOG(LogTemp, Error, TEXT("EMBER no script %s"), *F); }
	auto* C = Pc(this); if (!C) return; auto Send = [&](const FKey& K, EInputEvent E, float V) { C->InputKey(FInputKeyEventArgs::CreateSimulated(K, E, V)); }; for (auto& A : Ax) Send(A.Key, IE_Axis, A.Value); for (int32 J = Up.Num() - 1; J >= 0; J--) if ((Up[J].Key -= Raw) <= 0) { Send(Up[J].Value, IE_Released, 0); Up.RemoveAt(J); } if ((W -= Raw) > 0) return;
	while (I < L.Num() && W <= 0)
	{
		TArray<FString> V; L[I++].ParseIntoArrayWS(V); if (V.Num() < 1 || V[0].StartsWith(TEXT("#"))) continue; const FString& O = V[0]; const FKey K = V.Num() > 1 ? FKey(*V[1]) : FKey(); const float N = V.Num() > 2 ? FCString::Atof(*V[2]) : 0;
		if (O == TEXT("down")) Send(K, IE_Pressed, 1); else if (O == TEXT("up")) Send(K, IE_Released, 0); else if (O == TEXT("tap")) { Send(K, IE_Pressed, 1); Up.Add({ N > 0 ? N : .08f, K }); W = (N > 0 ? N : .08f) + .1f; } else if (O == TEXT("axis")) Ax.Add(K, N); else if (O == TEXT("wait")) W = FCString::Atof(*V[1]); else if (O == TEXT("shot")) { Shot(V[1]); W = .3f; } else if (O == TEXT("place")) Player->Place(Ground(FCString::Atof(*V[1]), N), 0); else if (O == TEXT("skip")) { if (Scr == EScr::Talk) { Talk.T = 99; Next(); W = .02f; I--; } } else if (O == TEXT("go")) { GoTo(*V[1]); LastFire = *V[1]; SpawnAll(); Player->Place(BesideFire(), 0); } else if (O == TEXT("at")) { if (Deep && V.Num() > 4) Deep->ToSpot(FCString::Atof(*V[1]), N, FCString::Atof(*V[3]), FCString::Atof(*V[4])); } else if (O == TEXT("mark")) { if (Deep) Deep->Mark(V[1]); } else if (O == TEXT("do")) { AEmDeep* To = Deep; if (V.Num() > 2) for (auto& Q : Deeps) if (Q->Key == *V[2]) To = Q; if (To) To->Do(*V[1]); } else if (O == TEXT("beat")) Beaten.Add(*V[1]); else if (O == TEXT("souls")) Player->Souls += FCString::Atoi(*V[1]); else if (O == TEXT("give")) Give(*V[1], V.Num() > 2 ? FName(*V[2]) : NAME_None, V.Num() > 3 ? FCString::Atoi(*V[3]) : 1); else if (O == TEXT("flag")) { Rec.F.Add(*V[1], 1); Quest(); } else if (O == TEXT("ending")) Ending(); else if (O == TEXT("opening")) Opening(); else if (O == TEXT("hurtboss")) { for (auto* E : Foes) if (E->D.bBoss && E->State != EEm::Wait) E->Hp = N; } else if (O == TEXT("cam")) { Player->CamYaw = FCString::Atof(*V[1]); Player->CamPitch = N; } else if (O == TEXT("what")) // what stands at this place of the picture (0..1 from the left, from the top)
		{
			int32 Sx, Sy; C->GetViewportSize(Sx, Sy); FVector Po, Di; C->DeprojectScreenPositionToWorld(FCString::Atof(*V[1]) * Sx, N * Sy, Po, Di); TArray<TPair<double, FString>> Fo; int32 All = 0, Vis = 0; for (TObjectIterator<UPrimitiveComponent> It; It; ++It) if (++All && It->GetWorld() == GetWorld() && It->IsRegistered() && It->IsVisible() && ++Vis) { const FBox Bx = It->Bounds.GetBox(); if (Bx.IsInside(Po) || FMath::LineBoxIntersection(Bx.ExpandBy(1), Po, Po + Di * 3000, Di * 3000)) { auto* Sm = Cast<UStaticMeshComponent>(*It); Fo.Add({ FMath::Sqrt(Bx.ComputeSquaredDistanceToPoint(Po)) / 100, FString::Printf(TEXT("%s [%s] at %s size %s"), *It->GetName(), Sm && Sm->GetStaticMesh() ? *Sm->GetStaticMesh()->GetPathName() : *It->GetClass()->GetName(), *Bx.GetCenter().ToCompactString(), *Bx.GetSize().ToCompactString()) }); } }
			Fo.Sort([](auto& A, auto& B) { return A.Key < B.Key; }); UE_LOG(LogTemp, Display, TEXT("EMBER eye %s looks %s, %d of %d things"), *Po.ToCompactString(), *Di.ToCompactString(), Vis, All); for (auto& Q : Fo) UE_LOG(LogTemp, Display, TEXT("EMBER sees %.2f m %s"), Q.Key, *Q.Value);
		}
		else if (O == TEXT("plan")) Plan(); else if (O == TEXT("mirror")) { /* a sheet of a material in front of the hero, to see what is reflected: mirror <material> <metres> */ auto* A = GetWorld()->SpawnActor<AStaticMeshActor>(); A->SetMobility(EComponentMobility::Movable); auto* Mc = A->GetStaticMeshComponent(); Mc->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"))); Mc->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Emberfall/Mat/%s.%s"), *V[1], *V[1]))); Mc->SetCollisionEnabled(ECollisionEnabled::NoCollision); const double Mk = V.Num() > 2 ? FCString::Atof(*V[2]) : 2; const FVector D = EmDir(Player->Yaw) * (Mk < 0 ? -1 : 1); A->SetActorLocation(Player->Feet() + D * 100 * FMath::Abs(Mk) + FVector(0, 0, 150)); A->SetActorRotation(FRotationMatrix::MakeFromZX(-D, FVector::UpVector).ToQuat()); A->SetActorScale3D(FVector(3, 4, 1)); }
		else if (O == TEXT("tough")) Player->Hp = Player->MaxHp = 1e7f; else if (O == TEXT("calm")) { Player->Hp = 1e7f; for (auto* E : Foes) if (E) { E->SetActorHiddenInGame(true); E->SetActorTickEnabled(false); } } else if (O == TEXT("load")) { UE_LOG(LogTemp, Display, TEXT("EMBER load at %s: %.2f ms a frame, GPU %.2f ms"), *V[1], 1000 / FMath::Max(1.f, Fps), GpuMs); } /* what the last seconds cost */ else if (O == TEXT("face")) Player->Yaw = FCString::Atof(*V[1]); else if (O == TEXT("quit")) FPlatformMisc::RequestExit(false);
		else if (O == TEXT("say")) { UE_LOG(LogTemp, Display, TEXT("EMBER say %s: screen %d page %d line %d (%s) paused %d | at (%.1f, %.1f) high %.2f near [%s] v %.1f cam %.2f %.2f state %d clip %s guard %d crouch %d sprint %d lock %d | hp %.0f fp %.0f flasks %d %d weapon %s pad %d diff %s master %.1f rumbles %d"), *V[1], int32(Scr), int32(Page), Sel, Items.IsValidIndex(Sel) ? *Items[Sel].N : TEXT("-"), UGameplayStatics::IsGamePaused(this), Player->Feet().X / 100, Player->Feet().Y / 100, Player->Feet().Z / 100, *Near.Text, Player->Vel.Size2D(), Player->CamYaw, Player->CamPitch, int32(Player->State), *Player->Cur.ToString(), Player->bGuard, Player->bCrouch, Player->bSprint, Player->Lock.IsValid(), Player->Hp, Player->Fp, Player->Flasks, Player->FpFlasks, *Player->Weapon.ToString(), Player->bPad, *Opt.Diff.ToString(), Opt.Master, Player->Rumbles); }
		else UE_LOG(LogTemp, Error, TEXT("EMBER script does not know %s"), *O);
	}
}
