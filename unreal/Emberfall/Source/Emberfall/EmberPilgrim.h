// The player: third-person camera, sword and shield, roll, flasks, miracles.
#pragma once
#include "EmberFighter.h"
#include "EmberPilgrim.generated.h"

enum class EKey : uint8 { Light, Heavy, Roll, Guard, Lock, Sprint, Walk, Crouch, Flask, FlaskFp, Flame, Nova, Bless, Use, Swap, Count };
struct FEmInput { FVector2D Move = FVector2D::ZeroVector, Look = FVector2D::ZeroVector; bool Down[int(EKey::Count)] = {}, Pressed[int(EKey::Count)] = {}; bool IsDown(EKey K) const { return Down[int(K)]; } bool Hit(EKey K) const { return Pressed[int(K)]; } };
class AEmFoe;

UCLASS()
class EMBERFALL_API AEmPilgrim : public AEmFighter
{
	GENERATED_BODY()
public:
	friend class AEmGameMode; AEmPilgrim();
	virtual void BeginPlay() override; virtual void Tick(float Dt) override; virtual void CalcCamera(float Dt, FMinimalViewInfo& Out) override; virtual void OnState(EEm S) override;
	virtual EEmHit Hurt(const FEmBlow& B, const FVector& P) override;
	void Restore(); void Place(const FVector& Feet, float InYaw); void ShakeCam(float V) { Trauma = FMath::Min(1.f, FMath::Max(Trauma, V)); }
	void Respawn();
	float MaxSt() const { return 100; } float MaxFp() const { return 60; } bool IFrame() const; FString PadOr(const TCHAR* Key, const TCHAR* Pad) const { return bPad ? Pad : Key; }

	FEmInput In; bool bBot = false, bPad = false; float Stam = 100, Fp = 60, Bless = 0, Regen = 0, Inv = 0, GuardT = 9, GuardCd = 0, Noise = 0, Nz = 0, Vis = 1; int32 Flasks = 4, FpFlasks = 2, MaxFlasks = 4, MaxFpFlasks = 2, Souls = 0; bool bGuard = false, bCrouch = false, bSprint = false; FName Weapon = TEXT("rustsword"); TArray<FName> Owned = { TEXT("rustsword") }; void Wield(FName W);
	TWeakObjectPtr<AEmFoe> Lock, Aim, Victim; float CamYaw = -1.09f, CamPitch = -.13f; FVector CamPos;
	// what the guide has seen
	TSet<FName> Did; float Travel = 0, Looked = 0, Still = 0; int32 HitsTaken = 0, Blocks = 0, ShieldHits = 0;
private:
	void ReadKeys(); void Free(float Dt); void Act(FName A); void Attack(FName Id, AEmFoe* Target = nullptr); void TickAttack(float Dt); void AfterAttack(float Dt); void Roll(); void TickRoll(); void Drink(bool bBlue); void CastSpell(FName Id); void TickCast(float Dt); void ToFree(); void Die(); FName Take(); void Want(FName A) { Buf = A; BufT = .32f; } void Spend(float C) { Stam -= C; Regen = Stam < 0 ? 1.f : .55f; } float Atk(float M) const; void Strike(AEmFoe* E, const FVector& P, const FVector& D);
	FName Buf, MvId, MoveClip, SpellId; float BufT = 0, AirT = 0, ComboT = 0, RollCan = 1, FallFrom = 0; FName Combo; const FEmMove* Mv = nullptr; bool bRec = false, bWhoosh = false, bSlammed = false, bFired = false, bTrail = false, bWasGround = true, bStabbed = false; int32 Win = -1; FVector2D IWin = FVector2D(0, .7f); float DrinkT = -1; bool bDrinkBlue = false, bDrunk = false; FEmMove StabMove;
	bool bWish = false; FVector Wish = FVector::ZeroVector; float WishL = 0, WishYaw = 0;
	float CamCur = 4.3f, Trauma = 0, CamT = 0, Fov = 52, SwitchT = 0; FVector Focus = FVector::ZeroVector; bool bCamFirst = true;
};
