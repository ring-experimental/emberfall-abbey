#include "EmberHud.h"
#include "EmberGameMode.h"
#include "Engine/GameViewportClient.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Misc/Paths.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SLeafWidget.h"

// Everything on the screen is painted in units of one hundredth of the picture's height, like the browser game.
class SEmHud : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SEmHud) {} SLATE_END_ARGS()
	void Construct(const FArguments&, AEmGameMode* In) { G = In; SetCanTick(false); ForceVolatile(true); Font = MakeShared<FStandaloneCompositeFont>(NAME_None, FPaths::ProjectContentDir() / TEXT("Emberfall/Fonts/GowunBatang-Regular.ttf"), EFontHinting::Default, EFontLoadingPolicy::LazyLoad); }
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(100, 100); }
	virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geo, const FSlateRect&, FSlateWindowElementList& Out, int32 L, const FWidgetStyle&, bool) const override
	{
		const auto* Gm = G.Get(); if (!Gm || !Gm->Player) return L; const auto* P = Gm->Player.Get(); const FVector2D Sz = Geo.GetLocalSize(); const float U = Sz.Y / 100; const FSlateBrush* Wh = FCoreStyle::Get().GetBrush("WhiteBrush");
		auto Box = [&](float X, float Y, float W, float H, const FLinearColor& C) { if (W > 0) FSlateDrawElement::MakeBox(Out, L + 1, Geo.ToPaintGeometry(FVector2D(W, H), FSlateLayoutTransform(FVector2D(X, Y))), Wh, ESlateDrawEffect::None, C); };
		auto Text = [&](const FString& S, float X, float Y, float Size, const FLinearColor& C, float Al = 0) { const FSlateFontInfo F(Font, FMath::Max(6, FMath::RoundToInt(Size * U * .75f))); const FVector2D M = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(S, F); const float Tx = X - M.X * Al; FSlateDrawElement::MakeText(Out, L + 2, Geo.ToPaintGeometry(M, FSlateLayoutTransform(FVector2D(Tx + U * .13f, Y + U * .13f))), S, F, ESlateDrawEffect::None, FLinearColor(0, 0, 0, C.A * .85f)); FSlateDrawElement::MakeText(Out, L + 3, Geo.ToPaintGeometry(M, FSlateLayoutTransform(FVector2D(Tx, Y))), S, F, ESlateDrawEffect::None, C); };
		auto Band = [&](float Cx, float Y, float W, float H, float A) { TArray<FSlateGradientStop> St; for (float Q : { 0.f, .2f, .8f, 1.f }) St.Add(FSlateGradientStop(FVector2D(W * Q, 0), FLinearColor(.012f, .009f, .008f, Q > .1f && Q < .9f ? A : 0))); FSlateDrawElement::MakeGradient(Out, L, Geo.ToPaintGeometry(FVector2D(W, H), FSlateLayoutTransform(FVector2D(Cx - W / 2, Y))), St, Orient_Vertical); };
		auto Ring = [&](FVector2D C, float R, float Th, const FLinearColor& Co, float Part = 1) { TArray<FVector2D> Pt; const int32 N = 40; for (int32 I = 0; I <= N * Part; I++) { const float A = I * 2 * PI / N - PI / 2; Pt.Add(C + FVector2D(FMath::Cos(A), FMath::Sin(A)) * R); } if (Pt.Num() > 1) FSlateDrawElement::MakeLines(Out, L + 1, Geo.ToPaintGeometry(), Pt, ESlateDrawEffect::None, Co, true, Th); };
		if (Gm->CineT >= 0 && Gm->Boss) { const float Cx = Sz.X / 2, A = FMath::Clamp(FMath::Min((Gm->CineT - .5f) / .7f, (Gm->CineD - .1f - Gm->CineT) / .4f), 0.f, 1.f); Box(0, 0, Sz.X, 8 * U, FLinearColor(0, 0, 0, 1)); Box(0, Sz.Y - 8 * U, Sz.X, 8 * U, FLinearColor(0, 0, 0, 1)); Text(Gm->Boss->D.Name, Cx, Sz.Y * .7f, 6.2f, FLinearColor(.86f, .76f, .60f, A), .5f); Box(Cx - 20 * U * A, Sz.Y * .7f + 9.6f * U, 40 * U * A, 1.5f, FLinearColor(.6f, .3f, .1f, A)); return L + 6; }
		const FLinearColor Bone(.80f, .72f, .60f), Dim(.45f, .40f, .33f), Ember(1, .36f, .08f); const float Cx = Sz.X / 2; auto Fd = [](float T, float In, float Hold, float Outt) { return T < In ? T / In : T < In + Hold ? 1.f : FMath::Max(0.f, 1 - (T - In - Hold) / Outt); };
		// ---- the pilgrim's own state
		const float X0 = 3.4f * U, Y0 = 3.4f * U; auto Bar = [&](float Y, float W, float H, float K, const FLinearColor& C) { Box(X0 - U * .15f, Y - U * .15f, W + U * .3f, H + U * .3f, FLinearColor(.25f, .19f, .11f, .75f)); Box(X0, Y, W, H, FLinearColor(.01f, .008f, .007f, .85f)); Box(X0, Y, W * FMath::Clamp(K, 0.f, 1.f), H, C); };
		Bar(Y0, 38 * U, 1.35f * U, P->Hp / P->MaxHp, FLinearColor(.38f, .022f, .016f)); Bar(Y0 + 2.2f * U, 21 * U, .8f * U, P->Fp / P->MaxFp(), FLinearColor(.05f, .13f, .36f)); Bar(Y0 + 3.8f * U, 32 * U, .8f * U, P->Stam / P->MaxSt(), FLinearColor(.12f, .22f, .06f));
		const float Yb = Sz.Y - 9.5f * U; auto Slot = [&](float X, const FString& Key, const FString& N, int32 C, const FLinearColor& Co) { Box(X, Yb, 11 * U, 6 * U, FLinearColor(.012f, .009f, .008f, .6f)); Box(X, Yb, .35f * U, 6 * U, Co); Text(N, X + 1.2f * U, Yb + .7f * U, 1.7f, C ? Bone : Dim); Text(Key, X + 1.2f * U, Yb + 3.3f * U, 1.4f, Dim); Text(FString::FromInt(C), X + 10 * U, Yb + 2.6f * U, 2.4f, C ? Bone : Dim, 1); };
		Slot(X0, P->PadOr(TEXT("R"), TEXT("X")), TEXT("재의 성배"), P->Flasks, Ember); Slot(X0 + 12 * U, P->PadOr(TEXT("T"), TEXT("↓")), TEXT("푸른 성배"), P->FpFlasks, FLinearColor(.12f, .4f, 1)); Text(FEmData::Get().Weapons[P->Weapon].Name, X0, Yb - 2.8f * U, 1.7f, Bone); Text(FText::AsNumber(P->Souls).ToString(), Sz.X - 3.4f * U, Sz.Y - 6 * U, 2.9f, Bone, 1); Text(TEXT("재"), Sz.X - 3.4f * U, Sz.Y - 8.2f * U, 1.4f, Dim, 1);
		if (Gm->bBossOn && Gm->Boss) { const auto* B = Gm->Boss; const float W = 84 * U, X = Cx - W / 2, Y = Sz.Y - 13 * U, K = FMath::Clamp(B->Hp / B->MaxHp, 0.f, 1.f); Text(B->D.Name, X, Y - 3.5f * U, 2.1f, Bone); Box(X - U * .15f, Y - U * .15f, W + U * .3f, 1.3f * U, FLinearColor(.25f, .19f, .11f, .8f)); Box(X, Y, W, U, FLinearColor(.01f, .008f, .007f, .9f)); Box(X, Y, W * Gm->BossLag, U, FLinearColor(.55f, .34f, .08f)); Box(X, Y, W * K, U, FLinearColor(.42f, .024f, .016f)); for (float Q : B->D.Phases) Box(X + W * Q - 1, Y, 2, U, FLinearColor(.7f, .55f, .3f, .8f)); Box(X, Y + 1.45f * U, W * FMath::Clamp(B->Poise / B->D.Poise, 0.f, 1.f), .3f * U, FLinearColor(.6f, .42f, .14f)); }
		// ---- the others
		for (auto* E : Gm->Foes)
		{
			FVector2D S; if (!E || E->bGone || !Gm->OnScreen(E, &S)) continue; FVector2D H; APlayerController* Pc = Cast<APlayerController>(P->GetController()); if (!Pc || !Pc->ProjectWorldLocationToScreen(E->Feet() + FVector(0, 0, E->Height * 112), H)) continue; const float Sc = Geo.Scale; H /= Sc; S /= Sc; const float D = P->Flat(E); if (D > 26) continue;
			if (E->Alive() && !E->D.bBoss && (E->Hp < E->MaxHp || P->Lock == E) && E->LastHit < 60) { const float W = (E->D.bElite ? 22 : 13) * U, K = E->Hp / E->MaxHp; Box(H.X - W / 2 - 1, H.Y - 1, W + 2, .75f * U + 2, FLinearColor(0, 0, 0, .75f)); Box(H.X - W / 2, H.Y, W * K, .75f * U, FLinearColor(.45f, .03f, .02f)); Box(H.X - W / 2, H.Y + .85f * U, W * FMath::Clamp(E->Poise / E->D.Poise, 0.f, 1.f), .25f * U, FLinearColor(.6f, .42f, .14f)); Text(E->D.Name, H.X, H.Y - 2.6f * U, 1.6f, Bone, .5f); }
			if (E->Alive() && E->Unaware() && E->Aware > .05f) { Ring(H - FVector2D(0, 2 * U), 1.3f * U, 2, FLinearColor(1, .8f, .35f, .9f), FMath::Min(1.f, E->Aware)); Text(E->State == EEm::Suspect ? TEXT("?") : TEXT("·"), H.X, H.Y - 3.4f * U, 2, FLinearColor(1, .8f, .35f), .5f); } if (E->Mark > 0) Text(TEXT("!"), H.X, H.Y - 6.5f * U, 4.4f, FLinearColor(1, .22f, .06f, E->Mark), .5f);
			if (P->Lock == E) { Ring(S, .75f * U, 2, FLinearColor(1, .9f, .75f, .95f)); } if (E->HitIn >= 0 && E->HitIn < 1.4f && E->State == EEm::Attack) { const bool bNow = E->HitIn < .42f; Ring(S, (1.4f + E->HitIn * 5) * U, bNow ? 3 : 1.5f, bNow ? FLinearColor(1, .75f, .3f, 1) : FLinearColor(1, .4f, .15f, .55f)); }
			if (E->State == EEm::Stun) { const FString Tx = P->PadOr(TEXT("왼쪽 단추"), TEXT("RB")) + TEXT("  처형"); Text(Tx, S.X, S.Y + 3 * U, 1.9f, Bone, .5f); }
		}
		if (auto* Pc = Cast<APlayerController>(P->GetController())) for (auto& N : Gm->Numbers) { FVector2D S; if (Pc->ProjectWorldLocationToScreen(N.P + FVector(0, 0, N.Age * 45), S)) Text(FString::FromInt(FMath::RoundToInt(N.V)), S.X / Geo.Scale, S.Y / Geo.Scale, N.bCrit ? 3.4f : 2.1f, FLinearColor(1, N.bCrit ? .5f : .85f, N.bCrit ? .15f : .65f, FMath::Clamp(1.6f - N.Age * 1.6f, 0.f, 1.f)), .5f); }
		// ---- words
		if (Gm->Near.Do && Gm->bPlay) { Band(Cx, Sz.Y - 20 * U, 44 * U, 4.6f * U, .82f); Text(P->PadOr(TEXT("[E]"), TEXT("[A]")) + TEXT("  ") + Gm->Near.Text, Cx, Sz.Y - 19 * U, 2, Bone, .5f); } else if (!Gm->Lesson.IsEmpty() && Gm->LessonT > 0) { const float A = FMath::Min(1.f, Gm->LessonT * 2); Band(Cx, Sz.Y - 20 * U, 70 * U, 4.6f * U, .7f * A); Text(Gm->Lesson, Cx, Sz.Y - 19 * U, 2, Bone.CopyWithNewOpacity(A), .5f); }
		if (Gm->ToastT < 3.4f) { const float A = Fd(Gm->ToastT, .2f, 2.6f, .6f); Band(Cx, Sz.Y * .7f - 1.2f * U, 70 * U, 5.2f * U, .75f * A); Text(Gm->ToastS, Cx, Sz.Y * .7f, 2.1f, Bone.CopyWithNewOpacity(A), .5f); }
		if (Gm->AreaT < 5) { const float A = Fd(Gm->AreaT, .9f, 2.4f, 1.6f); Text(Gm->Area, Cx, Sz.Y * .22f, 5.2f, Bone.CopyWithNewOpacity(A), .5f); Box(Cx - 14 * U * A, Sz.Y * .22f + 8 * U, 28 * U * A, 1.5f, FLinearColor(.5f, .36f, .18f, A)); }
		if (Gm->BannerT < 4.5f) { const float A = Fd(Gm->BannerT, .5f, 2.6f, 1.2f); Band(Cx, Sz.Y * .42f, 120 * U, 12 * U, .8f * A); Text(Gm->Banner, Cx, Sz.Y * .42f + 2.6f * U, 5, FLinearColor(1, .62f, .25f, A), .5f); }
		if (Gm->ReadT < 9) { const float A = Fd(Gm->ReadT, .4f, 7.2f, 1); Band(Cx, Sz.Y * .74f - 1 * U, 110 * U, 8 * U, .82f * A); Text(Gm->ReadName, Cx, Sz.Y * .74f, 1.7f, FLinearColor(.75f, .5f, .22f, A), .5f); Text(Gm->ReadText, Cx, Sz.Y * .74f + 2.9f * U, 2.1f, Bone.CopyWithNewOpacity(A), .5f); }
		// ---- pain, death, curtain
		if (Gm->HurtFlash > 0 || P->Hp < P->MaxHp * .3f) { const float A = FMath::Max(Gm->HurtFlash * .5f, P->Hp < P->MaxHp * .3f ? .22f : 0.f); for (int32 V = 0; V < 2; V++) { TArray<FSlateGradientStop> St; const float W = V ? Sz.Y : Sz.X; auto Add = [&](float Q, float Al) { St.Add(FSlateGradientStop(V ? FVector2D(0, W * Q) : FVector2D(W * Q, 0), FLinearColor(.3f, .004f, .002f, Al))); }; Add(0, A); Add(.22f, 0); Add(.78f, 0); Add(1, A); FSlateDrawElement::MakeGradient(Out, L, Geo.ToPaintGeometry(), St, V ? Orient_Horizontal : Orient_Vertical); } }
		if (Gm->DeadT > 1.2f) { const float A = FMath::Min(1.f, (Gm->DeadT - 1.2f) / 1.2f); Box(0, 0, Sz.X, Sz.Y, FLinearColor(0, 0, 0, .55f * A)); Text(TEXT("재가 되었다"), Cx, Sz.Y * .42f, 9, FLinearColor(.55f, .05f, .03f, A), .5f); }
		if (Gm->Fade > 0) FSlateDrawElement::MakeBox(Out, L + 5, Geo.ToPaintGeometry(), Wh, ESlateDrawEffect::None, FLinearColor(0, 0, 0, Gm->Fade)); return L + 6;
	}
private: TWeakObjectPtr<AEmGameMode> G; TSharedPtr<const FCompositeFont> Font;
};
void AEmHud::BeginPlay() { Super::BeginPlay(); if (auto* Gm = GetWorld()->GetAuthGameMode<AEmGameMode>()) if (auto* V = GetWorld()->GetGameViewport()) { TSharedRef<SEmHud> H = SNew(SEmHud, Gm); H->SetVisibility(EVisibility::HitTestInvisible); W = H; V->AddViewportWidgetContent(H, 5); } }
void AEmHud::EndPlay(const EEndPlayReason::Type R) { if (W) if (auto* V = GetWorld()->GetGameViewport()) V->RemoveViewportWidgetContent(W.ToSharedRef()); W.Reset(); Super::EndPlay(R); }
