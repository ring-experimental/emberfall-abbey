// Fingers on the glass: a stick that stands where the left thumb lands, buttons under the right one, everything else turns the view. Lengths are hundredths of the picture's height, as in the painter.
#pragma once
#include "GameFramework/PlayerController.h"
#include "EmberPilgrim.h"
#include "RHIGlobals.h"
#include "RHIFeatureLevel.h"
#include "EmberTouch.generated.h"

struct FEmTouchEv { int32 Id; uint8 Type; FVector2D P; };
enum class EEmTouch : uint8 { Light, Heavy, Roll, Guard, Lock, Crouch, Leap, Use, Flask, FlaskFp, Swap, Flame, Nova, Bless, Pause, Map, Burst, N };
struct FEmTouchBtn { EEmTouch K; FVector2D C; float R; bool bLook; };
struct FEmFinger { int32 Id = -1; FVector2D From, At; float T = 0, Far = 0; enum { Look, Stick, Button, Menu } Role = Look; EEmTouch K = EEmTouch::Light; bool bLook = true, bDead = false; };
struct FEmTouch
{
	bool bOn = false; TArray<FEmFinger> F; FVector2D Move = FVector2D::ZeroVector, Turn = FVector2D::ZeroVector, Drag = FVector2D::ZeroVector, Tap = FVector2D::ZeroVector, Foot = FVector2D::ZeroVector, Thumb = FVector2D::ZeroVector; float Pinch = 0, Scroll = 0; uint64 Frame = 0;
	bool bTap = false, bStick = false, bSprint = false, Down[int(EEmTouch::N)] = {}, Pressed[int(EEmTouch::N)] = {}; bool Hit(EEmTouch K) const { return Pressed[int(K)]; }
	void Swallow() { for (auto& Q : F) if (Q.Role == FEmFinger::Button) Q.bDead = true; for (int32 I = 0; I < 16; I++) Down[I] = Pressed[I] = false; } void Clear() { F.Reset(); Move = Turn = Drag = FVector2D::ZeroVector; bTap = bStick = bSprint = false; Pinch = 0; Swallow(); }
};
inline bool EmSmall() { return GMaxRHIFeatureLevel <= ERHIFeatureLevel::ES3_1; } // the renderer of a telephone: no light thrown back by walls, and nothing that keeps the light of the sky out of a room
bool EmPhone(); // the picture is a small one in two hands: larger letters, taller lines (-EmTouch: the same on a computer)
FString EmTouchText(const FString& Key); // what a key of the keyboard is called on the glass

UCLASS()
class EMBERFALL_API AEmController : public APlayerController
{
	GENERATED_BODY()
public:
	virtual bool InputTouch(const FTouchId Id, const ETouchType::Type Type, const FVector2D& At, const float Force, const uint64 Stamp) override; virtual bool InputKey(const FInputKeyEventArgs& A) override; using APlayerController::InputKey; using APlayerController::InputTouch;
	TArray<FEmTouchEv> Ev;
};
