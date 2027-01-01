#include "EmberTouch.h"
#include "EmberGameMode.h"
#include "EmberWalk.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"

bool EmPhone() { static const bool b = PLATFORM_ANDROID || PLATFORM_IOS || FParse::Param(FCommandLine::Get(), TEXT("EmTouch")); return b; }
FString EmTouchText(const FString& S)
{
	static const TMap<FString, FString> M = { { TEXT("W A S D"), TEXT("왼쪽 화면 끌기") }, { TEXT("마우스"), TEXT("오른쪽 화면 끌기") }, { TEXT("왼쪽 단추"), TEXT("베기") }, { TEXT("오른쪽 단추"), TEXT("방패") }, { TEXT("스페이스"), TEXT("구르기") }, { TEXT("Shift"), TEXT("왼쪽 막대 끝까지") }, { TEXT("F"), TEXT("강공격") }, { TEXT("Q"), TEXT("고정") }, { TEXT("C"), TEXT("웅크리기") }, { TEXT("V"), TEXT("도약") }, { TEXT("E"), TEXT("살피기") }, { TEXT("X"), TEXT("무기") }, { TEXT("R"), TEXT("재의 성배") }, { TEXT("T"), TEXT("푸른 성배") }, { TEXT("1"), TEXT("성화") }, { TEXT("2"), TEXT("성광") }, { TEXT("3"), TEXT("축성") } };
	const bool b = S.StartsWith(TEXT("[")) && S.EndsWith(TEXT("]")); const FString* V = M.Find(b ? S.Mid(1, S.Len() - 2) : S); return V ? TEXT("[") + *V + TEXT("]") : FString();
}

bool AEmController::InputTouch(const FTouchId Id, const ETouchType::Type Type, const FVector2D& At, const float Force, const uint64 Stamp)
{
	if (Type == ETouchType::Began || Type == ETouchType::Moved || Type == ETouchType::Ended || Type == ETouchType::FirstMove) Ev.Add({ int32(Id.GetIndex()), uint8(Type == ETouchType::Began ? 0 : Type == ETouchType::Ended ? 2 : 1), At }); return Super::InputTouch(Id, Type, At, Force, Stamp); // kept in order: a quick tap may begin and end within one frame
}
bool AEmController::InputKey(const FInputKeyEventArgs& A)
{
#if PLATFORM_ANDROID
	if (A.Key.IsGamepadKey()) if (const FInputDeviceScope* S = FInputDeviceScope::GetCurrent()) { const FString N = S->InputDeviceName.ToString(); EmPadSony(N.Contains(TEXT("DualSense")) || N.Contains(TEXT("DualShock")) || N.Contains(TEXT("Sony")) || N.Contains(TEXT("PlayStation")) || N.Contains(TEXT("PS4")) || N.Contains(TEXT("PS5")) || N == TEXT("Wireless Controller")); }
#endif
	return Super::InputKey(A);
}

TArray<FEmTouchBtn> AEmGameMode::Glass(float W) const // what lies under the thumbs; W: how wide the picture is in hundredths of its height
{
	TArray<FEmTouchBtn> L; if (!Player || Scr != EScr::Play || CineT >= 0 || !Player->Alive()) return L; const float K = Opt.TouchSize; auto Rt = [&](EEmTouch B, float X, float Y, float R, bool bLook = true) { L.Add({ B, FVector2D(W - X * K, 100 - Y * K), R * K, bLook }); };
	Rt(EEmTouch::Light, 17, 19, 9.5f); Rt(EEmTouch::Heavy, 18, 39, 7.4f); Rt(EEmTouch::Roll, 36, 11.5f, 7.4f); Rt(EEmTouch::Guard, 36.5f, 28.5f, 7.6f); if (CanLeap()) Rt(EEmTouch::Leap, 52, 19, 6.4f); if (AEmWalk::On()) Rt(EEmTouch::Burst, 50, 47, 5.8f); if (Near.Do && bPlay) Rt(EEmTouch::Use, 53, 35, 7); Rt(EEmTouch::Lock, 34, 45.5f, 5.8f);
	L.Add({ EEmTouch::Crouch, FVector2D(46 * K, 100 - 9 * K), 5.4f * K, false });
	{ int32 N = 0; for (auto& S : { TPair<const TCHAR*, EEmTouch>(TEXT("flame"), EEmTouch::Flame), TPair<const TCHAR*, EEmTouch>(TEXT("nova"), EEmTouch::Nova), TPair<const TCHAR*, EEmTouch>(TEXT("bless"), EEmTouch::Bless) }) if (Rec.Spells.Contains(FName(S.Key))) Rt(S.Value, 8.5f + 13 * N++, 57.5f, 5.6f); }
	L.Add({ EEmTouch::Flask, FVector2D(9, 17.5f), 5.4f, false }); L.Add({ EEmTouch::FlaskFp, FVector2D(21.5f, 17.5f), 5.4f, false }); if (Player->Owned.Num() > 1) L.Add({ EEmTouch::Swap, FVector2D(34, 17.5f), 5.4f, false });
	L.Add({ EEmTouch::Pause, FVector2D(W - 8.5f, 15), 4.6f, false }); L.Add({ EEmTouch::Map, FVector2D(W - 20, 15), 4.6f, false }); return L;
}
void AEmGameMode::Fingers() // once a frame, whoever asks first
{
	auto& G = Tch; if (G.Frame == GFrameCounter) return; G.Frame = GFrameCounter; G.bTap = false; G.Drag = G.Turn = G.Move = FVector2D::ZeroVector; G.Pinch = 0; G.bStick = G.bSprint = false; for (int32 I = 0; I < int32(EEmTouch::N); I++) G.Down[I] = G.Pressed[I] = false;
	auto* C = Player ? Cast<AEmController>(Player->GetController()) : nullptr; if (!C || Player->bBot) return; FVector2D V(1, 1); if (GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(V); if (V.Y < 2) return; const double U = V.Y / 100; const float W = V.X / U, Raw = FMath::Min(.1f, float(FApp::GetDeltaTime())), K = Opt.TouchSize;
	const auto L = Glass(W); const bool bGame = Scr == EScr::Play; TArray<FVector2D> Was; for (auto& Q : G.F) Was.Add(Q.At);
	for (auto& E : C->Ev)
	{
		const FVector2D P = E.P / U; if (E.Type == 0)
		{
			G.F.RemoveAll([&](const FEmFinger& Q) { return Q.Id == E.Id; }); FEmFinger Q; Q.Id = E.Id; Q.From = Q.At = P; if (!G.bOn) { G.bOn = true; Player->bPad = false; UE_LOG(LogTemp, Display, TEXT("EMBER in the hands: glass")); }
			if (!bGame) Q.Role = FEmFinger::Menu; else
			{
				const FEmTouchBtn* B = nullptr; double Bd = 1.22; for (auto& J : L) { const double D = FVector2D::Distance(P, J.C) / J.R; if (D < Bd) { Bd = D; B = &J; } } // a thumb is no needle
				if (B) { Q.Role = FEmFinger::Button; Q.K = B->K; Q.bLook = B->bLook; G.Pressed[int(B->K)] = G.Down[int(B->K)] = true; } else if (P.X < W * .42f && P.Y > 30 && !G.F.ContainsByPredicate([](const FEmFinger& O) { return O.Role == FEmFinger::Stick; })) Q.Role = FEmFinger::Stick;
			}
			G.F.Add(Q); continue;
		}
		auto* Q = G.F.FindByPredicate([&](const FEmFinger& O) { return O.Id == E.Id; }); if (!Q) continue; const FVector2D D = P - Q->At; Q->At = P; Q->Far = FMath::Max(Q->Far, float(FVector2D::Distance(P, Q->From)));
		if (Q->Role == FEmFinger::Look || (Q->Role == FEmFinger::Button && Q->bLook)) G.Turn += D; if (Q->Role == FEmFinger::Menu) G.Drag += D; if (E.Type == 2) { if (Q->Role == FEmFinger::Menu && Q->Far < 3 && Q->T < .8f && !bGame) { G.bTap = true; G.Tap = P * U; } G.F.RemoveAll([&](const FEmFinger& O) { return O.Id == E.Id; }); }
	}
	C->Ev.Reset(); TArray<const FEmFinger*> Two; for (auto& Q : G.F) { Q.T += Raw; if (Q.Role == FEmFinger::Button && !Q.bDead) G.Down[int(Q.K)] = true; if (Q.Role == FEmFinger::Menu) Two.Add(&Q); }
	if (Two.Num() > 1) { static double Wide = 0; static uint64 At = 0; const double Now = FVector2D::Distance(Two[0]->At, Two[1]->At); if (At + 1 == GFrameCounter && Wide > 2 && Now > 2) G.Pinch = FMath::Loge(Now / Wide); Wide = Now; At = GFrameCounter; G.Drag /= 2; }
	for (auto& Q : G.F) if (Q.Role == FEmFinger::Stick) { const float R = 12 * K; FVector2D D = Q.At - Q.From; const double N = D.Size(); if (N > R * 2.2) { Q.From = Q.At - D / N * R * 2.2; D = Q.At - Q.From; } /* the foot of the stick follows a thumb that wanders off */ G.bStick = true; G.bSprint = N > R * 1.5; G.Foot = Q.From; G.Thumb = Q.From + (N > R ? D / N * R : D); if (N > R * .12) G.Move = FVector2D(D.X, -D.Y) / FMath::Max(N, double(R)); }
}
