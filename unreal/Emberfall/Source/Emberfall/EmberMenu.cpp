// The first screen, the pause screen, settings, the written record of a pilgrimage, and which device is in the hands. Also a script of key and pad events for checks.
#include "EmberGameMode.h"
#include "UObject/UObjectIterator.h"
#include "EmberDeep.h"
#include "EmberFx.h"
#include "Camera/CameraTypes.h"
#include "Components/PointLightComponent.h"
#include "Components/AudioComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/GameUserSettings.h"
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

static APlayerController* Pc(const AEmGameMode* G) { return G->Player ? Cast<APlayerController>(G->Player->GetController()) : nullptr; }

// ---------------------------------------------------------------- settings and record
static FString Section(const FString& Slot) { return TEXT("Emberfall") + Slot; }
void AEmGameMode::LoadSettings()
{
	const FString Se = Section(Slot); auto F = [&](const TCHAR* K, float& V) { GConfig->GetFloat(*Se, K, V, GGameUserSettingsIni); }; auto B = [&](const TCHAR* K, bool& V) { GConfig->GetBool(*Se, K, V, GGameUserSettingsIni); };
	if (!bAuto) { F(TEXT("Master"), Opt.Master); F(TEXT("Music"), Opt.Music); F(TEXT("Sfx"), Opt.Sfx); F(TEXT("Mouse"), Opt.Mouse); F(TEXT("Pad"), Opt.Pad); B(TEXT("InvY"), Opt.bInvY); B(TEXT("Rumble"), Opt.bRumble); FString D; if (GConfig->GetString(*Se, TEXT("Diff"), D, GGameUserSettingsIni) && FEmData::Get().Diffs.Contains(*D)) Opt.Diff = *D; } FEmData::Get().Diff = FEmData::Get().Diffs[Opt.Diff];
}
void AEmGameMode::StoreSettings()
{
	FEmData::Get().Diff = FEmData::Get().Diffs[Opt.Diff]; if (bAuto) return; const FString Se = Section(Slot); auto F = [&](const TCHAR* K, float V) { GConfig->SetFloat(*Se, K, V, GGameUserSettingsIni); }; F(TEXT("Master"), Opt.Master); F(TEXT("Music"), Opt.Music); F(TEXT("Sfx"), Opt.Sfx); F(TEXT("Mouse"), Opt.Mouse); F(TEXT("Pad"), Opt.Pad);
	GConfig->SetBool(*Se, TEXT("InvY"), Opt.bInvY, GGameUserSettingsIni); GConfig->SetBool(*Se, TEXT("Rumble"), Opt.bRumble, GGameUserSettingsIni); GConfig->SetString(*Se, TEXT("Diff"), *Opt.Diff.ToString(), GGameUserSettingsIni); GConfig->Flush(false, GGameUserSettingsIni);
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
	Scr = S; Page = P; Sel = 0; bSure = false; CredY = 0; Items.Reset(); auto Add = [&](const TCHAR* N, TFunction<void()> Do) { FEmItem I; I.N = N; I.Do = MoveTemp(Do); Items.Add(MoveTemp(I)); }; auto Back = [this] { const int32 K = Page == EPage::Set ? 0 : Page == EPage::Ctl ? 1 : 2; const EScr Q = Scr; if (Page == EPage::Set) StoreSettings(); Show(Q, EPage::Main); Sel = FMath::Min(Items.Num() - 1, K + (Q == EScr::Title ? (HasSave() ? 2 : 1) : 3)); };
	if (P == EPage::Main)
	{
		if (S == EScr::Title) { if (HasSave()) Add(TEXT("이어하기"), [this] { After = [this] { Begin(false); }; }); Add(TEXT("새로운 순례"), [this] { if (HasSave() && !bSure) { bSure = true; Items[Sel].V = TEXT("지난 기록이 사라집니다. 한 번 더 누르세요"); return; } After = [this] { Begin(true); }; }); }
		else { Add(TEXT("순례를 잇는다"), [this] { Resume(); }); Add(TEXT("장비"), [this] { OpenPanel(EPage::Gear); }); Add(TEXT("여정"), [this] { OpenPanel(EPage::Journal); }); }
		Add(TEXT("설정"), [this] { Show(Scr, EPage::Set); }); Add(TEXT("조작"), [this] { Show(Scr, EPage::Ctl); });
		if (S == EScr::Title) Add(TEXT("제작에 쓰인 것들"), [this] { Show(Scr, EPage::Cred); }); else Add(TEXT("처음 화면으로"), [this] { After = [this] { Store(); bBegun = false; UGameplayStatics::SetGamePaused(this, false); UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this))); }; });
		Add(TEXT("끝내기"), [this] { After = [this] { Store(); UKismetSystemLibrary::QuitGame(this, Pc(this), EQuitPreference::Quit, false); }; });
	}
	else if (P == EPage::Set)
	{
		auto Num = [&](const TCHAR* N, float* V, float Lo, float Hi, float St) { Add(N, nullptr); auto& I = Items.Last(); I.Text = [V] { return FString::Printf(TEXT("%d%%"), FMath::RoundToInt(*V * 100)); }; I.K = [V, Lo, Hi] { return (*V - Lo) / (Hi - Lo); }; I.Side = [V, Lo, Hi, St](int32 D) { *V = FMath::Clamp(FMath::RoundToFloat((*V + D * St) / St) * St, Lo, Hi); }; };
		auto Yes = [&](const TCHAR* N, bool* V) { Add(N, [V] { *V = !*V; }); auto& I = Items.Last(); I.Text = [V] { return FString(*V ? TEXT("켜기") : TEXT("끄기")); }; I.Side = [V](int32) { *V = !*V; }; };
		static const FName Order[] = { "easy", "normal", "hard" }; Add(TEXT("난이도"), nullptr); Items.Last().Text = [this] { return FEmData::Get().Diffs[Opt.Diff].Name; }; Items.Last().Side = [this](int32 D) { int32 I = 0; while (I < 2 && Order[I] != Opt.Diff) I++; Opt.Diff = Order[(I + D + 3) % 3]; };
		Num(TEXT("전체 소리"), &Opt.Master, 0, 1, .1f); Num(TEXT("음악"), &Opt.Music, 0, 1, .1f); Num(TEXT("효과음"), &Opt.Sfx, 0, 1, .1f); Num(TEXT("마우스 감도"), &Opt.Mouse, .2f, 2.5f, .1f); Num(TEXT("게임패드 감도"), &Opt.Pad, .3f, 2.5f, .1f); Yes(TEXT("위아래 뒤집기"), &Opt.bInvY); Yes(TEXT("게임패드 진동"), &Opt.bRumble);
		auto Full = [] { if (auto* U = UGameUserSettings::GetGameUserSettings()) { const bool bF = U->GetFullscreenMode() != EWindowMode::Windowed; U->SetFullscreenMode(bF ? EWindowMode::Windowed : EWindowMode::WindowedFullscreen); U->SetScreenResolution(bF ? FIntPoint(1600, 900) : U->GetDesktopResolution()); U->ApplyResolutionSettings(false); U->SaveSettings(); } }; Add(TEXT("전체 화면"), Full); Items.Last().Text = [] { const auto* V = GEngine && GEngine->GameViewport ? GEngine->GameViewport->Viewport : nullptr; return FString(V && V->IsFullscreen() ? TEXT("켜기") : TEXT("끄기")); }; Items.Last().Side = [Full](int32) { Full(); }; Add(TEXT("돌아가기"), Back);
	}
	else { if (P == EPage::Cred && !Cred.Num()) { FString Sr; TSharedPtr<FJsonObject> O; if (FFileHelper::LoadFileToString(Sr, *(FPaths::ProjectContentDir() / TEXT("Emberfall/Data/credits.json"))) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Sr), O) && O) for (auto& Q : O->GetArrayField(TEXT("sections"))) { Cred.Add(TEXT("#") + Q->AsObject()->GetStringField(TEXT("title"))); for (auto& V : Q->AsObject()->GetArrayField(TEXT("items"))) Cred.Add(V->AsString()); Cred.Add(FString()); } } Add(TEXT("돌아가기"), Back); }
	if (Fx && P != EPage::Main) Sound(TEXT("ui_open"), nullptr, .4f);
}
void AEmGameMode::Pause() { if (Scr != EScr::Play || !Player->Alive() || DeadT >= 0 || CineT >= 0) return; Sound(TEXT("ui_open"), nullptr, .4f); UGameplayStatics::SetGlobalTimeDilation(this, 1); UGameplayStatics::SetGamePaused(this, true); Opened = .12f; Show(EScr::Pause, EPage::Main); if (auto* C = Pc(this)) { FInputModeGameAndUI M; M.SetHideCursorDuringCapture(false); C->SetInputMode(M); } }
void AEmGameMode::Resume() { Sound(TEXT("ui_close"), nullptr, .35f); Scr = EScr::Play; Items.Reset(); UGameplayStatics::SetGamePaused(this, false); if (auto* C = Pc(this)) { C->SetInputMode(FInputModeGameOnly()); C->SetShowMouseCursor(false); } Player->Swallow(); }
FBox2D AEmGameMode::Row(int32 I, const FVector2D& Sz) const // where a line of the menu stands; the painter and the mouse both ask here
{
	const float U = Sz.Y / 100; if (Page == EPage::Journal) return FBox2D(FVector2D(Sz.X / 2 - 20 * U, 88 * U), FVector2D(Sz.X / 2 + 20 * U, 93 * U)); if (Page >= EPage::Shrine) { const int32 K = I - TopRow; if (K < 0 || K > 8) return FBox2D(FVector2D(-9, -9), FVector2D(-8, -8)); const float X = Page == EPage::Gear ? Sz.X / 2 - 44 * U : Sz.X - 74 * U; return FBox2D(FVector2D(X, (23 + K * 7.2f) * U), FVector2D(X + (Page == EPage::Gear ? 88 : 68) * U, (29.6f + K * 7.2f) * U)); } if (Page == EPage::Ctl || Page == EPage::Cred) return FBox2D(FVector2D(Sz.X / 2 - 20 * U, 88 * U), FVector2D(Sz.X / 2 + 20 * U, 93 * U)); if (Page == EPage::Set) return FBox2D(FVector2D(Sz.X / 2 - 44 * U, (21 + I * 6.4f) * U), FVector2D(Sz.X / 2 + 44 * U, (26.6f + I * 6.4f) * U));
	if (Scr == EScr::Title) return FBox2D(FVector2D(9 * U, (50 + I * 6.2f) * U), FVector2D(60 * U, (55.6f + I * 6.2f) * U)); return FBox2D(FVector2D(Sz.X / 2 - 24 * U, (36 + I * 6.4f) * U), FVector2D(Sz.X / 2 + 24 * U, (41.6f + I * 6.4f) * U));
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
	if (Sel < TopRow) TopRow = Sel; if (Sel > TopRow + 8) TopRow = Sel - 8; if (Sel != Old) { Sound(TEXT("ui_hover"), nullptr, .3f); bSure = false; for (auto& I : Items) I.V.Reset(); } if (Side && Items[Sel].Side) { auto F = Items[Sel].Side; F(Side); Sound(TEXT("ui_click"), nullptr, .4f); if (Page != EPage::Set) return; StoreSettings(); if (Items[Sel].N == TEXT("게임패드 진동")) Player->Rumble(.7f, .25f); return; }
	if (bOk && Items[Sel].Do) { UE_LOG(LogTemp, Display, TEXT("EMBER menu: %s"), *Items[Sel].N); Sound(TEXT("ui_click"), nullptr, .5f); auto F = Items[Sel].Do; F(); return; }
	if (Hit({ EKeys::Escape, EKeys::BackSpace, EKeys::Gamepad_FaceButton_Right }) || (Scr == EScr::Pause && Hit({ EKeys::Gamepad_Special_Right }))) { if (Page != EPage::Main) { if (Page == EPage::Set) StoreSettings(); auto F = Items.Last().Do; F(); Sound(TEXT("ui_close"), nullptr, .35f); } else if (Scr == EScr::Pause) Resume(); }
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
	static const TArray<FKey> Keys = { EKeys::W, EKeys::A, EKeys::S, EKeys::D, EKeys::Up, EKeys::Down, EKeys::Left, EKeys::Right, EKeys::E, EKeys::F, EKeys::Q, EKeys::R, EKeys::T, EKeys::C, EKeys::X, EKeys::One, EKeys::Two, EKeys::Three, EKeys::SpaceBar, EKeys::Enter, EKeys::Escape, EKeys::LeftShift, EKeys::LeftMouseButton, EKeys::RightMouseButton };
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
		else if (O == TEXT("face")) Player->Yaw = FCString::Atof(*V[1]); else if (O == TEXT("quit")) FPlatformMisc::RequestExit(false);
		else if (O == TEXT("say")) { UE_LOG(LogTemp, Display, TEXT("EMBER say %s: screen %d page %d line %d (%s) paused %d | at (%.1f, %.1f) high %.2f near [%s] v %.1f cam %.2f %.2f state %d clip %s guard %d crouch %d sprint %d lock %d | hp %.0f fp %.0f flasks %d %d weapon %s pad %d diff %s master %.1f rumbles %d"), *V[1], int32(Scr), int32(Page), Sel, Items.IsValidIndex(Sel) ? *Items[Sel].N : TEXT("-"), UGameplayStatics::IsGamePaused(this), Player->Feet().X / 100, Player->Feet().Y / 100, Player->Feet().Z / 100, *Near.Text, Player->Vel.Size2D(), Player->CamYaw, Player->CamPitch, int32(Player->State), *Player->Cur.ToString(), Player->bGuard, Player->bCrouch, Player->bSprint, Player->Lock.IsValid(), Player->Hp, Player->Fp, Player->Flasks, Player->FpFlasks, *Player->Weapon.ToString(), Player->bPad, *Opt.Diff.ToString(), Opt.Master, Player->Rumbles); }
		else UE_LOG(LogTemp, Error, TEXT("EMBER script does not know %s"), *O);
	}
}
