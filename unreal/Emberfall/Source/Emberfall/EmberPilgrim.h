// The player: third-person camera, sword and shield, roll, flasks, miracles.
#pragma once
#include "EmberFighter.h"
#include "EmberPad.h"
#include "EmberPilgrim.generated.h"

enum class EKey : uint8 { Light, Heavy, Roll, Guard, Lock, Sprint, Walk, Crouch, Flask, FlaskFp, Flame, Nova, Bless, Use, Swap, Leap, Count };
struct FEmInput { float Flick = 0; FVector2D Move = FVector2D::ZeroVector, Look = FVector2D::ZeroVector; bool Down[int(EKey::Count)] = {}, Pressed[int(EKey::Count)] = {}; bool IsDown(EKey K) const { return Down[int(K)]; } bool Hit(EKey K) const { return Pressed[int(K)]; } };
class AEmFoe;

UCLASS()
class EMBERFALL_API AEmPilgrim : public AEmFighter
{
	GENERATED_BODY()
public:
	friend class AEmGameMode; AEmPilgrim();
	virtual void BeginPlay() override; virtual void Tick(float Dt) override; virtual void CalcCamera(float Dt, FMinimalViewInfo& Out) override; virtual void OnState(EEm S) override;
	virtual EEmHit Hurt(const FEmBlow& B, const FVector& P) override;
	void Restore(); void Place(const FVector& Feet, float InYaw); void ShakeCam(float V) { Trauma = FMath::Min(1.f, FMath::Max(Trauma, V)); if (V > .2f) Rumble(V, .1f + V * .18f); } void Rumble(float K, float Time); void Swallow(); int32 Rumbles = 0;
	void Respawn(); void Leap(); void Plunge(); void Air(float Dt); bool Swinging() const { return State == EEm::Attack && Win >= 0 && !bRec && MvId != TEXT("stab"); } bool bWet = false, bPlunged = false, bDrive = false; float Shove = 0; // the leap is only for places whose bells carry the body
	float MaxSt() const; float MaxFp() const; float Tal(FName K, float Else = 1) const; bool Heavy() const; float Atk(float M, bool bSteady = false) const; void Refit(); void Kneel(); void ToFree(); void ResetFall() { FallFrom = GetActorLocation().Z; } bool IFrame() const; bool Drinking() const { return DrinkT >= 0; } FString PadOr(const TCHAR* Key, const TCHAR* Pad) const { return bPad ? EmPadText(Pad) : Glassy(Key); } FString Glassy(const FString& Key) const;

	FEmInput In; bool bBot = false, bPad = false; float Stam = 100, Fp = 60, Bless = 0, Regen = 0, Inv = 0, GuardT = 9, GuardCd = 0, Noise = 0, Nz = 0, Vis = 1; int32 Flasks = 4, FpFlasks = 2, MaxFlasks = 4, MaxFpFlasks = 2, Souls = 0; bool bGuard = false, bCrouch = false, bSprint = false; FName Weapon = TEXT("rustsword"); TArray<FName> Owned = { TEXT("rustsword") }; void Wield(FName W);
	TWeakObjectPtr<AEmFoe> Lock, Aim, Victim; float CamYaw = -1.09f, CamPitch = -.13f; FVector CamPos;
	// what the guide has seen
	TSet<FName> Did; float Travel = 0, Looked = 0, Still = 0; int32 HitsTaken = 0, Blocks = 0, ShieldHits = 0;
private:
	friend class AEmCradle; friend class AEmCruise;
	TSet<FKey> Lost; float RollT = -1, RxWas = 0; void ReadKeys(); void Free(float Dt); void Act(FName A); void Attack(FName Id, AEmFoe* Target = nullptr); void TickAttack(float Dt); void AfterAttack(float Dt); void Roll(); void TickRoll(); void Drink(bool bBlue); void CastSpell(FName Id); void TickCast(float Dt); void Die(); FName Take(); void Want(FName A) { Buf = A; BufT = .32f; } void Spend(float C) { Stam -= C; Regen = Stam < 0 ? 1.f : .55f; } void Strike(AEmFoe* E, const FVector& P, const FVector& D);
	void Unstick(float Dt); FVector HeldAt = FVector::ZeroVector, LiftA = FVector::ZeroVector, LiftB = FVector::ZeroVector; float HeldT = 0, LiftT = 0;
	FName Buf, MvId, MoveClip, SpellId; float BufT = 0, AirT = 0, ComboT = 0, RollCan = 1, FallFrom = 0; FName Combo; const FEmMove* Mv = nullptr; bool bRec = false, bWhoosh = false, bSlammed = false, bFired = false, bTrail = false, bWasGround = true, bStabbed = false; int32 Win = -1; FVector2D IWin = FVector2D(0, .7f); float DrinkT = -1; bool bDrinkBlue = false, bDrunk = false; FEmMove StabMove;
	bool bWish = false; FVector Wish = FVector::ZeroVector; float WishL = 0, WishYaw = 0;
	float CamCur = 4.3f, Trauma = 0, CamT = 0, Fov = 52, SwitchT = 0; FVector Focus = FVector::ZeroVector; bool bCamFirst = true;
};
