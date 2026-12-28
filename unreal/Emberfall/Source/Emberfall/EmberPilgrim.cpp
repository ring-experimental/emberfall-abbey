#include "EmberPilgrim.h"
#include "EmberFoe.h"
#include "EmberGameMode.h"
#include "Camera/CameraTypes.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"

AEmPilgrim::AEmPilgrim() { AutoPossessPlayer = EAutoReceiveInput::Disabled; StepSnd = TEXT("step_gravel"); }
void AEmPilgrim::BeginPlay()
{
	Super::BeginPlay(); SockR = TEXT("hand_r"); SockL = TEXT("hand_l"); { const FEmGrip& R = FEmData::Get().Grip; GripR = R.R; GripL = R.L; }
	Setup(TEXT("player"), TEXT("/Game/Polyphoria/Polyphoria/Paladin/Meshes/UE5/Male/SK_ma_pala_combine_a.SK_ma_pala_combine_a"), TEXT("/Game/Emberfall/Chars/pilgrim/A_"), .34f, 1); MaxHp = 430; Hp = MaxHp * .45f; Stam = MaxSt(); Fp = MaxFp();
	Equip(true, FEmData::Get().Weapons[Weapon].Model); Equip(false, TEXT("palashield"));
	if (auto* S = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Polyphoria/Polyphoria/Paladin/Meshes/UE5/Male/Hats/SK_ma_tal_nrw_heavy_helm_paladin_a_V2.SK_ma_tal_nrw_heavy_helm_paladin_a_V2"))) { auto* C = NewObject<USkeletalMeshComponent>(this); C->SetSkeletalMeshAsset(S); C->SetupAttachment(GetMesh()); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->RegisterComponent(); C->SetLeaderPoseComponent(GetMesh()); } Play(TEXT("idle_relax"), 0);
	StabMove.Clip = TEXT("stab"); StabMove.Win = { FVector2D(.3f, .55f) }; StabMove.Can = 1.1f; StabMove.M = 6; StabMove.Id = TEXT("stab");
}
void AEmPilgrim::Wield(FName W) { Owned.AddUnique(W); Weapon = W; Equip(true, FEmData::Get().Weapons[W].Model); }
void AEmPilgrim::Restore() { Hp = MaxHp; Stam = MaxSt(); Fp = MaxFp(); Flasks = MaxFlasks; FpFlasks = MaxFpFlasks; }
void AEmPilgrim::Place(const FVector& F, float Y) { SetActorLocation(F + FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 4), false, nullptr, ETeleportType::ResetPhysics); Yaw = Y; bCamFirst = true; GetCharacterMovement()->Velocity = FVector::ZeroVector; FallFrom = GetActorLocation().Z; }
void AEmPilgrim::Respawn() { Restore(); Dissolve = 0; Lock = nullptr; Set(EEm::Free); Play(TEXT("idle_relax"), 0); }
void AEmPilgrim::OnState(EEm S) { if (S != EEm::Attack && bTrail) { Trail(false); bTrail = false; } }

void AEmPilgrim::ReadKeys()
{
	if (bBot) return; In = FEmInput(); auto* C = Cast<APlayerController>(GetController()); if (!C) return;
	auto D = [&](const FKey& K) { return C->IsInputKeyDown(K); }; auto P = [&](const FKey& K) { return C->WasInputKeyJustPressed(K); };
	In.Move = FVector2D((D(EKeys::D) ? 1 : 0) - (D(EKeys::A) ? 1 : 0), (D(EKeys::W) ? 1 : 0) - (D(EKeys::S) ? 1 : 0)); if (In.Move.Size() > 1) In.Move.Normalize();
	float Mx = 0, My = 0; C->GetInputMouseDelta(Mx, My); In.Look = FVector2D(Mx, My) * .042f; // radians for the usual mouse
	const float Lx = C->GetInputAnalogKeyState(EKeys::Gamepad_LeftX), Ly = C->GetInputAnalogKeyState(EKeys::Gamepad_LeftY), Rx = C->GetInputAnalogKeyState(EKeys::Gamepad_RightX), Ry = C->GetInputAnalogKeyState(EKeys::Gamepad_RightY); if (FVector2D(Lx, Ly).Size() > .2f) { In.Move = FVector2D(Lx, Ly); bPad = true; } if (FVector2D(Rx, Ry).Size() > .15f) { In.Look += FVector2D(Rx, Ry) * GetWorld()->GetDeltaSeconds() * 2.8f; bPad = true; }
	struct FBind { EKey Key; TArray<FKey> Value; }; const FBind Map[] = { {EKey::Light, {EKeys::LeftMouseButton, EKeys::Gamepad_RightShoulder}}, {EKey::Heavy, {EKeys::F, EKeys::Gamepad_RightTrigger}}, {EKey::Roll, {EKeys::SpaceBar, EKeys::Gamepad_FaceButton_Right}}, {EKey::Guard, {EKeys::RightMouseButton, EKeys::Gamepad_LeftShoulder}}, {EKey::Lock, {EKeys::Q, EKeys::MiddleMouseButton, EKeys::Gamepad_RightThumbstick}}, {EKey::Sprint, {EKeys::LeftShift, EKeys::Gamepad_LeftTrigger}}, {EKey::Walk, {EKeys::LeftAlt}}, {EKey::Crouch, {EKeys::C, EKeys::Gamepad_LeftThumbstick}}, {EKey::Flask, {EKeys::R, EKeys::Gamepad_FaceButton_Left}}, {EKey::FlaskFp, {EKeys::T, EKeys::Gamepad_DPad_Down}}, {EKey::Flame, {EKeys::One, EKeys::Gamepad_FaceButton_Top}}, {EKey::Nova, {EKeys::Two, EKeys::Gamepad_DPad_Right}}, {EKey::Bless, {EKeys::Three, EKeys::Gamepad_DPad_Up}}, {EKey::Use, {EKeys::E, EKeys::Gamepad_FaceButton_Bottom}}, {EKey::Swap, {EKeys::X, EKeys::Gamepad_DPad_Left}} };
	for (auto& M : Map) for (auto& K : M.Value) { In.Down[int(M.Key)] |= D(K); if (P(K)) { In.Pressed[int(M.Key)] = true; bPad = K.IsGamepadKey(); } }
}

bool AEmPilgrim::IFrame() const { return Inv > 0 || (State == EEm::Roll && T >= IWin.X && T <= IWin.Y) || State == EEm::Rise || (State == EEm::Knock && St > .1f); }
FName AEmPilgrim::Take() { if (Buf.IsNone()) return NAME_None; const FName A = Buf; static const TSet<FName> Need = { "light", "heavy", "dash", "jump", "roll" }; if (Need.Contains(A) && Stam <= 0) return NAME_None; Buf = NAME_None; return A; }
float AEmPilgrim::Atk(float M) const { const auto& W = FEmData::Get().Weapons[Weapon]; return W.Dmg * M * (Bless > 0 ? 1.22f : 1.f) * FMath::FRandRange(.96f, 1.04f); }

void AEmPilgrim::Tick(float Dt)
{
	AEmGameMode* Gm = G(); if (!Gm || !Meta) { Super::Tick(Dt); return; } ReadKeys(); const bool bCtl = Alive() && Gm->bPlay;
	St += Dt; Inv = FMath::Max(0.f, Inv - Dt); if (Bless > 0) { Bless -= Dt; if (FMath::FRand() < Dt * 40) { FVector A, B; Tip(A, B); Gm->Embers(FMath::Lerp(A, B, FMath::FRand()), 1, .04f, .7f); } }
	if (Regen > 0) Regen -= Dt; else if (State != EEm::Attack && State != EEm::Roll) Stam = FMath::Min(MaxSt(), Stam + Dt * (bGuard ? 16 : 42)); if (!Buf.IsNone() && (BufT -= Dt) < 0) Buf = NAME_None;
	// the stick, seen from the camera (yaw: where the camera stands, seen from the pilgrim)
	bWish = false; if (bCtl && In.Move.Size() > .1f) { const float C = FMath::Cos(CamYaw), S = FMath::Sin(CamYaw); Wish = FVector(-S * In.Move.Y + C * In.Move.X, -C * In.Move.Y - S * In.Move.X, 0); WishL = FMath::Min(1.f, float(Wish.Size())); WishYaw = EmYawOf(Wish); bWish = true; }
	if (bCtl)
	{
		if (In.Hit(EKey::Crouch) && State == EEm::Free && Ground()) { bCrouch = !bCrouch; bGuard = false; Did.Add("crouch"); }
		if (In.Hit(EKey::Light)) Want(bSprint ? "dash" : "light"); if (In.Hit(EKey::Heavy)) Want(bSprint ? "jump" : "heavy"); if (In.Hit(EKey::Roll)) Want("roll"); if (In.Hit(EKey::Flask)) Want("flask"); if (In.Hit(EKey::FlaskFp)) Want("flaskfp"); if (In.Hit(EKey::Flame)) Want("flame"); if (In.Hit(EKey::Nova)) Want("nova"); if (In.Hit(EKey::Bless)) Want("bless");
		if (In.Hit(EKey::Lock)) { if (Lock.IsValid()) Lock = nullptr; else { Lock = Gm->PickLock(19); if (Lock.IsValid()) { Did.Add("lock"); Gm->Sound(TEXT("ui_hover"), nullptr, .4f); } } }
		if (Lock.IsValid()) { SwitchT -= Dt; if (SwitchT <= 0 && FMath::Abs(In.Look.X) > .09f) if (auto* N = Gm->SwitchLock(Lock.Get(), FMath::Sign(In.Look.X))) { Lock = N; SwitchT = .4f; } }
		if (In.Hit(EKey::Swap) && State == EEm::Free && Owned.Num() > 1) { Wield(Owned[(Owned.Find(Weapon) + 1) % Owned.Num()]); Gm->Sound(TEXT("armor"), this, .5f, 1.2f); }
		if (In.Hit(EKey::Use)) Gm->Use(); Travel += Vel.Size2D() * Dt; Looked += FMath::Abs(In.Look.X); Still = bWish ? 0 : Still + Dt; if (Travel > 4) Did.Add("move"); if (Looked > .3f) Did.Add("look");
	}
	if (Lock.IsValid() && (!Lock->Alive() || Flat(Lock.Get()) > 26)) { const bool bDead = !Lock->Alive(); Lock = nullptr; if (bDead) Lock = Gm->PickLock(12); }
	const FName UpC = UpperClip(); const bool bWantGuard = bCtl && In.IsDown(EKey::Guard) && State == EEm::Free && UpC != TEXT("drink"); GuardT += Dt; GuardCd = FMath::Max(0.f, GuardCd - Dt);
	if (bWantGuard && !bGuard) { bGuard = true; bCrouch = false; GuardT = GuardCd > 0 ? 9 : 0; GuardCd = .45f; UpperPlay("guard", .07f); Gm->Sound(TEXT("armor"), this, .25f); } if (!bWantGuard && bGuard) { bGuard = false; if (UpC == TEXT("guard") || UpC == TEXT("guardhit")) UpperOff(.18f); } if (bGuard && UpC == NAME_None) UpperPlay("guard", .15f);
	if (DrinkT >= 0) { DrinkT += Dt; if (!bDrunk && DrinkT > .62f) { bDrunk = true; if (Alive() && UpC == TEXT("drink")) { Did.Add(bDrinkBlue ? "flaskfp" : "flask"); if (bDrinkBlue) { FpFlasks--; Fp = FMath::Min(MaxFp(), Fp + MaxFp() * .55f); } else { Flasks--; Hp = FMath::Min(MaxHp, Hp + 190 + MaxHp * .16f); } Gm->Embers(Chest(), 26, .5f, 1.2f, bDrinkBlue ? FLinearColor(.4f, 1.6f, 6) : FLinearColor(7, 2.4f, .5f)); Gm->Sound(TEXT("heal"), this, .5f); } } if (DrinkT > 1.1f) { DrinkT = -1; if (UpC == TEXT("drink")) UpperOff(.2f); } }
	switch (State) { case EEm::Free: Free(Dt); break; case EEm::Attack: TickAttack(Dt); break; case EEm::Roll: TickRoll(); break; case EEm::Cast: TickCast(Dt); break;
	case EEm::Stagger: if (bDone || (T > .24f && Cur != TEXT("guardbreak") && Buf == TEXT("roll") && Stam > 0)) ToFree(); break; case EEm::Knock: if (bDone && St > .85f) { Set(EEm::Rise); Play("rise", .12f, 1.35f); } break; case EEm::Rise: if (bDone || (T > .95f && (bWish || !Buf.IsNone()))) { Inv = .25f; ToFree(); } break; case EEm::Interact: if (bDone) ToFree(); break; default: break; }
	Super::Tick(Dt); if (State == EEm::Attack) AfterAttack(Dt); else if (State != EEm::Free) Locomote(Dt); if (State != EEm::Free) Vel = FVector::ZeroVector;
	Gm->Separate(this); if (Ground() && !bWasGround) { const float H = (FallFrom - GetActorLocation().Z) / 100; if (H > .9f) { Gm->Sound(TEXT("land"), this, FMath::Min(1.f, H * .25f)); if (H > 11) { Hp = 0; Die(); } else if (H > 3.2f) { Hp -= (H - 3) * 42; ShakeCam(.5f); if (Hp <= 0) Die(); else { Set(EEm::Interact); Play("land", .08f, 1.3f); } } } } bWasGround = Ground(); if (Ground()) FallFrom = GetActorLocation().Z; else FallFrom = FMath::Max(FallFrom, float(GetActorLocation().Z));
	Nz = FMath::Max(0.f, Nz - Dt * 26); const float V = State == EEm::Free ? Vel.Size2D() : 0; Noise = FMath::Max(V < .3f ? 0.f : bCrouch ? .8f : V < 2.3f ? 1.5f : V < 4.9f ? 6.5f : 12.f, Nz); Vis = bCrouch ? .5f : V < 2.3f && State == EEm::Free ? .8f : bSprint ? 1.15f : 1; ComboT += Dt;
}

void AEmPilgrim::Act(FName A)
{
	if (A == TEXT("light")) { if (auto* B = G()->StabTarget()) { Attack("stab", B); return; } if (auto* C = G()->CritTarget()) { Attack("crit", C); return; } Attack(!Combo.IsNone() && ComboT < .55f ? Combo : FName("l1")); } else if (A == TEXT("heavy")) Attack("h"); else if (A == TEXT("dash") || A == TEXT("jump")) Attack(A); else if (A == TEXT("roll")) Roll(); else if (A == TEXT("flask")) Drink(false); else if (A == TEXT("flaskfp")) Drink(true); else CastSpell(A);
}
void AEmPilgrim::Free(float Dt)
{
	AirT = Ground() ? 0 : AirT + Dt; if (!Ground() && AirT > .13f) Buf = NAME_None; const FName A = Take(); if (!A.IsNone()) { Act(A); if (State != EEm::Free) return; }
	const bool bDrink = UpperClip() == TEXT("drink"), bFight = G()->InCombat(); bSprint = bWish && WishL > .6f && In.IsDown(EKey::Sprint) && Stam > 0 && !bGuard && !bDrink; if (bSprint) { bCrouch = false; Did.Add("sprint"); Stam -= Dt * (bFight ? 13 : 5); Regen = bFight ? .3f : .15f; if (!bFight) Stam = FMath::Max(2.f, Stam); }
	const float Max = bSprint ? 6.5f : bDrink ? 1.6f : bGuard ? 2.1f : bCrouch ? (bWish && WishL < .55f ? 1.1f : 1.8f) : In.IsDown(EKey::Walk) || (bWish && WishL < .55f) ? 1.75f : 4.15f; const FVector To = bWish ? Wish.GetSafeNormal() * Max * FMath::Min(1.f, WishL) : FVector::ZeroVector; Vel += (To - Vel) * EmDamp(bWish ? 11 : 14, Dt); float V = Vel.Size2D();
	FName C = "idle"; float Sp = 1; const float Run = MoveClip == TEXT("jog") ? 2.1f : 2.6f, Dash = MoveClip == TEXT("sprint") ? 3.8f : 4.9f;
	if (Lock.IsValid() && !bSprint && !bCrouch)
	{
		Face(Lock->GetActorLocation(), 11, Dt); if (V > .35f) { const float R = EmWrap(EmYawOf(Vel) - Yaw), Ab = FMath::Abs(R); if (Ab < .85f) { C = V > Run ? "jog" : "walk"; Sp = V / (C == TEXT("jog") ? 3.75f : 1.6f); } else if (Ab > 2.3f) { C = "back"; Sp = FMath::Min(2.f, V / 1.6f); } else { C = R > 0 ? "left" : "right"; Sp = FMath::Min(2.1f, V / 1.75f); } if (V > 3.3f && Ab >= .85f) Vel *= 3.3f / V; }
	}
	else { if (bWish) Turn(WishYaw, bGuard ? 9 : 12, Dt); if (bCrouch) { if (V > .3f) { C = "sneak"; Sp = V / 1.25f; } else C = "crouch"; } else if (V > .35f) { if (bSprint && V > Dash) { C = "sprint"; Sp = V / 6.7f; } else if (V > Run) { C = "jog"; Sp = V / 3.75f; } else { C = "walk"; Sp = V / 1.6f; } } else if (!bFight && !bGuard) C = "idle_relax"; }
	if (!Ground() && AirT > .12f) C = "air";
	if (Cur != C) { const FEmClip* N = Meta->Clips.Find(C); const bool bKeep = Clip && Clip->bLoop && N && N->bLoop && !Cur.ToString().StartsWith(TEXT("idle")) && !C.ToString().StartsWith(TEXT("idle")); Play(C, C == TEXT("air") || bCrouch ? .28f : .2f, Sp, bKeep ? FMath::Frac(T / Dur) * N->D : 0); } else Pace(Sp);
	MoveClip = C; Locomote(Dt, Vel, false); Steps(Dt, V, C == TEXT("sprint") ? 2.35f : V > 2.5f ? 1.85f : 1.05f, bCrouch ? .07f : C == TEXT("sprint") ? .75f : V > 2.5f ? .55f : .2f);
}
void AEmPilgrim::ToFree() { Vel = FVector::ZeroVector; Set(EEm::Free); Play(bCrouch ? "crouch" : Lock.IsValid() || G()->InCombat() ? "idle" : "idle_relax", .26f); }

void AEmPilgrim::Attack(FName Id, AEmFoe* Target)
{
	Mv = Id == TEXT("stab") ? &StabMove : FEmData::Get().Sword.Find(Id); if (!Mv) return; MvId = Id; const bool bStab = Id == TEXT("stab"); if (!bStab) { bCrouch = false; Nz = FMath::Max(Nz, 10.f); } Spend(Mv->Stam * FEmData::Get().Weapons[Weapon].Stam); bGuard = false; UpperOff(.08f); Trail(false); bTrail = false; Set(EEm::Attack); HitSet.Reset(); bSeg = false; Win = -1; Combo = NAME_None; bRec = bSlammed = bWhoosh = bStabbed = false;
	static const bool bLog = FParse::Param(FCommandLine::Get(), TEXT("EmFight")); if (bLog) UE_LOG(LogTemp, Display, TEXT("EMBER attack %s at %s, gap %.2f"), *Id.ToString(), Target ? *Target->D.Name : TEXT("-"), Lock.IsValid() ? Flat(Lock.Get()) : -1.f);
	Play(Mv->Clip, .1f, Mv->Sp); Aim = Target ? Target : Lock.IsValid() ? Lock.Get() : G()->SoftTarget(bWish ? WishYaw : Yaw, 4.2f); if (Mv->M > 1.4f && FMath::FRand() < .6f) G()->Sound(TEXT("grunt_player"), this, .55f); Did.Add(Id == TEXT("h") ? "heavy" : "light");
	if (Id == TEXT("crit") || bStab) { Face(Target->GetActorLocation(), 99, 1); Inv = bStab ? 1.6f : 2.f; Victim = Target; if (bStab) { Target->Hold(); Lock = nullptr; Did.Add("stab"); } else { G()->Slow(.35f, .55f); Did.Add("crit"); } }
}
void AEmPilgrim::TickAttack(float Dt)
{
	const auto& M = *Mv; const float First = M.Win.Num() ? M.Win[0].X : .3f; if (MvId == TEXT("stab")) { if (!bStabbed && T > .42f) { bStabbed = true; if (Victim.IsValid()) { FEmBlow B; B.Dmg = Atk(6) + 200; B.Dir = EmDir(Yaw); B.Src = this; B.bCrit = B.bStab = true; Victim->Hurt(B, Victim->Chest()); ShakeCam(.35f); } } if (bDone || T > M.Can) { if (Victim.IsValid() && Victim->Alive()) Victim->Release(EmDir(Yaw)); ToFree(); } return; }
	if (bRec) { if (bWish && T > .12f) { ToFree(); return; } } else if (T < First) { if (Aim.IsValid() && Aim->Alive()) Face(Aim->GetActorLocation(), 9, Dt); else if (bWish) Turn(WishYaw, 7, Dt); }
	if (bRec || T >= M.Can)
	{
		const FName A = Take(); if (A == TEXT("light") && !M.bCrit) { if (auto* C = G()->CritTarget()) Attack("crit", C); else Attack(M.Next.IsNone() ? FName("l1") : M.Next); return; } if (A == TEXT("heavy")) { Attack(MvId == TEXT("h") ? "h2" : "h"); return; } if (!A.IsNone()) { ToFree(); Act(A); return; }
		if (((!bRec && bWish && T >= M.Can + .16f) || (In.IsDown(EKey::Guard) && !M.bCrit && (bRec || T >= M.Can + .04f)))) { Combo = M.Next; ComboT = 0; ToFree(); return; }
	}
	else if (M.Win.Num() && T > M.Win.Last().Y * .98f && Buf == TEXT("roll") && Stam > 0) { Buf = NAME_None; Roll(); return; }
	if (bDone) { if (!M.Rec.IsNone() && !bRec) { bRec = true; Play(M.Rec, .06f); } else { Combo = M.Next; ComboT = 0; ToFree(); } }
}
void AEmPilgrim::AfterAttack(float Dt)
{
	if (bRec || MvId == TEXT("stab")) { Locomote(Dt, FVector::ZeroVector, bRec); return; } const auto& M = *Mv; const auto& W = M.Win; FEmLunge L = M.Ln; if (!L.bOn && !(Clip && Clip->Z.Num() && FMath::Abs(Clip->Z.Last()) > .3f)) { L.bOn = true; L.T0 = FMath::Max(0., W[0].X - .16); L.T1 = W[0].X + .06; L.M = .55f; } float F = Lunge(L, T, M.Sp);
	if (Aim.IsValid() && Aim->Alive() && Flat(Aim.Get()) - Aim->Radius - Radius < .5f) { F = 0; Rm *= .08f; } Locomote(Dt, EmDir(Yaw) * F); const bool bFire = Bless > 0;
	if (!bWhoosh && T > W[0].X - .07f) { bWhoosh = true; G()->Sound(M.Snd, this, .7f); Trail(true, bFire); bTrail = true; }
	int32 I = W.IndexOfByPredicate([&](const FVector2D& Q) { return T >= Q.X && T <= Q.Y; }); if (I >= 0) { if (I != Win) { Win = I; HitSet.Reset(); bSeg = false; if (I) { G()->Sound(M.Snd, this, .7f); Trail(true, bFire); } } Sweep(G()->FoeList(), .16f, [&](AEmFighter* E, const FVector& P, const FVector& D) { Strike(CastChecked<AEmFoe>(E), P, D); }); } else if (bTrail && T > W.Last().Y + .02f) { Trail(false); bTrail = false; }
	if (M.bCrit && !bStabbed && Victim.IsValid() && T > W[0].X) { if (HitSet.Contains(Victim.Get())) bStabbed = true; else if (T > W[0].Y * .9f + W[0].X * .1f && Flat(Victim.Get()) < 3.2f + Victim->Radius) { bStabbed = true; HitSet.Add(Victim.Get()); Strike(Victim.Get(), Victim->Chest(), EmDir(Yaw)); } } // the blade's path may pass a staggered body by: an execution always lands
	if (M.bSlam && !bSlammed && T > (W.Last().X + W.Last().Y) / 2 + .06f) { bSlammed = true; const FVector P = Feet() + EmDir(Yaw) * 150; G()->Dust(P, 12, .7f); ShakeCam(.42f); G()->Sound(TEXT("boss_slam"), this, .35f, 1.25f); }
}
void AEmPilgrim::Strike(AEmFoe* E, const FVector& P, const FVector& D)
{
	static const bool bLog = FParse::Param(FCommandLine::Get(), TEXT("EmFight")); if (bLog) UE_LOG(LogTemp, Display, TEXT("EMBER strike %s on %s, hp %.0f, state %d, guard %d"), *MvId.ToString(), *E->D.Name, E->Hp, int32(E->State), E->bGuarding);
	const auto& M = *Mv; const float Po = M.P * FEmData::Get().Weapons[Weapon].Poise; FEmBlow B; B.Dmg = Atk(M.M); B.Poise = Po; B.Dir = D; B.Src = this; B.bCrit = M.bCrit && E == Victim.Get(); B.bHeavy = M.P > 50; B.bFire = Bless > 0; const EEmHit R = E->Hurt(B, P);
	if (R == EEmHit::Block) { ShieldHits++; G()->HitStop(.05f); return; } G()->HitStop(B.bCrit ? .16f : Po > 60 ? .11f : .065f); ShakeCam(B.bCrit ? .6f : Po > 60 ? .42f : .24f); if (B.bFire) G()->Embers(P, 12, .15f, 1.8f); Fp = FMath::Min(MaxFp(), Fp + 1.6f);
}
void AEmPilgrim::Roll()
{
	bGuard = bCrouch = false; Nz = FMath::Max(Nz, 7.f); UpperOff(.05f); Set(EEm::Roll); Did.Add("roll"); if (bWish) { Yaw = WishYaw; Spend(17); Play("roll", .06f, 1.55f); IWin = FVector2D(.03, .78); RollCan = 1.12f; G()->Sound(TEXT("roll"), this, .6f); G()->Dust(Feet(), 5, .35f); } else { Spend(12); Play("dback", .05f, 1.35f); IWin = FVector2D(0, .5); RollCan = .62f; G()->Sound(TEXT("roll"), this, .35f, 1.2f); }
}
void AEmPilgrim::TickRoll() { if (T < RollCan) return; const FName A = Take(); if (A == TEXT("light")) { Attack("roll"); return; } if (!A.IsNone()) { ToFree(); Act(A); return; } if (bWish || T >= RollCan + .25f || bDone) { const float V = Cur == TEXT("roll") ? 2.6f : 0; ToFree(); Vel = EmDir(Yaw) * V; } }
void AEmPilgrim::Drink(bool bBlue) { if (UpperClip() == TEXT("drink")) return; if ((bBlue ? FpFlasks : Flasks) <= 0) { G()->Toast(bBlue ? TEXT("푸른 성배가 비었다") : TEXT("성배가 비었다")); return; } UpperPlay("drink", .12f, 1.15f, 0); G()->Sound(TEXT("flask"), this, .7f); DrinkT = 0; bDrunk = false; bDrinkBlue = bBlue; }
void AEmPilgrim::CastSpell(FName Id)
{
	const float C = Id == TEXT("flame") ? 14 : Id == TEXT("nova") ? 26 : 22; if (Fp < C) { G()->Toast(TEXT("집중력이 부족하다")); return; } Fp -= C; bCrouch = bGuard = false; Nz = FMath::Max(Nz, 15.f); Set(EEm::Cast); UpperOff(.08f); SpellId = Id; bFired = false; Spend(8); Did.Add("sp"); Play(Id == TEXT("flame") ? "cast" : Id == TEXT("nova") ? "blast" : "powerup", .12f, Id == TEXT("flame") ? .85f : Id == TEXT("nova") ? .5f : .62f); G()->Sound(TEXT("magic_cast"), this, .7f); Aim = Lock.IsValid() ? Lock.Get() : G()->SoftTarget(bWish ? WishYaw : Yaw, 22);
}
void AEmPilgrim::TickCast(float Dt)
{
	if (Aim.IsValid() && Aim->Alive()) Face(Aim->GetActorLocation(), 12, Dt); const FVector H = Hand(false).GetLocation(); if (!bFired) { G()->Embers(H, 1, .1f, 1); if (T > (SpellId == TEXT("flame") ? .26f : SpellId == TEXT("nova") ? .22f : .36f)) { bFired = true; if (SpellId == TEXT("flame")) { const FVector From = Chest() + EmDir(Yaw) * 70; G()->Fireball(From, ((Aim.IsValid() ? Aim->Chest() : From + EmDir(Yaw) * 2000 - FVector(0, 0, 100)) - From).GetSafeNormal(), 105, 42, Aim.Get()); } else if (SpellId == TEXT("nova")) G()->Blast(Feet(), 4.6f, 135, 95); else { Bless = 45; G()->Sound(TEXT("holy"), this, .7f); G()->Toast(TEXT("무기에 성화가 깃든다")); } } } if (bDone) ToFree();
}

EEmHit AEmPilgrim::Hurt(const FEmBlow& B, const FVector& P)
{
	if (!Alive()) return EEmHit::None; auto* Gm = G(); if (IFrame()) { if (State == EEm::Roll) Gm->Stat.Dodges++; return EEmHit::Dodge; } const FVector S = B.Src ? B.Src->GetActorLocation() : GetActorLocation() - B.Dir * 100; const bool bFront = FMath::Abs(AngleTo(S)) < 1.35f; auto* F = Cast<AEmFoe>(B.Src);
	if (bGuard && bFront)
	{
		Face(S, 99, 1); const FVector At = P; if (GuardT < FEmData::Get().Diff.Parry * (F ? F->Soft.Parry : 1)) { GuardT = 9; GuardCd = 0; Gm->Sparks(At, EmDir(Yaw), 34, 1.6f); Gm->Sound(TEXT("parry"), this, 1); Gm->HitStop(.13f); ShakeCam(.4f); Stam = FMath::Min(MaxSt(), Stam + 18); UpperPlay("guardhit", .03f, 1.4f, 0); if (F) F->Parried(); Did.Add("parry"); Did.Add("guard"); Gm->Stat.Parries++; return EEmHit::Parry; }
		Spend(B.Dmg * .36f); Regen = .9f; Hp -= B.Dmg * .12f; Gm->Sparks(At, EmDir(Yaw), 14); Gm->Sound(TEXT("block"), this, .85f); ShakeCam(.28f); Push = B.Dir.GetSafeNormal2D() * (2.6f + B.Dmg * .012f); Did.Add("guard"); Blocks++; Gm->Stat.Blocks++; if (Stam < 0) { bGuard = false; UpperOff(.05f); Set(EEm::Stagger); Play("guardbreak", .05f, .8f); Gm->Sound(TEXT("hit_armor"), this, 1); } else UpperPlay("guardhit", .03f, 1.3f, 0); if (Hp <= 0) Die(); return EEmHit::Block;
	}
	bCrouch = false; Hp -= B.Dmg; HitsTaken++; Gm->Stat.Hits++; Gm->HurtFlash = FMath::Min(1.f, .35f + B.Dmg / MaxHp * 2); Gm->HitStop(.07f); ShakeCam(.3f + FMath::Min(.5f, B.Dmg / MaxHp)); Gm->Sound(TEXT("hit_flesh"), this, .8f); Gm->Sound(TEXT("hurt_player"), this, .7f); Gm->Blood(P, B.Dir, 14); Flash = .7f; UpperOff(.05f); if (Hp <= 0) { Die(); return EEmHit::Hit; }
	bGuard = false; Face(S, 99, 1); if (B.bKnock || B.Dmg > MaxHp * .34f) { Set(EEm::Knock); Play("knock", .05f); Inv = .5f; } else { Set(EEm::Stagger); Play(FMath::RandBool() ? "hit" : "hit2", .05f, .85f); Push = B.Dir.GetSafeNormal2D() * 3; } return EEmHit::Hit;
}
void AEmPilgrim::Die() { if (State == EEm::Dead) return; Hp = 0; bGuard = bCrouch = false; UpperOff(.05f); Lock = nullptr; Set(EEm::Dead); Play("death_a", .1f, 1.15f); G()->Sound(TEXT("death_player"), this, 1); G()->PlayerDied(); }

void AEmPilgrim::CalcCamera(float RawDt, FMinimalViewInfo& Out)
{
	const float Dt = FMath::Min(.05f, FApp::GetDeltaTime()); CamT += Dt; const FVector Ft = Feet(); if (G() && G()->CineAt(Out)) { bCamFirst = true; CamPos = Out.Location; CamPitch = .12f; SetActorHiddenInGame(false); if (Trauma > 0) { Out.Rotation.Pitch += FMath::Sin(CamT * 37) * Trauma * Trauma * 1.6f; Out.Rotation.Yaw += FMath::Sin(CamT * 29 + 2) * Trauma * Trauma * 1.6f; Trauma = FMath::Max(0.f, Trauma - Dt * 1.6f); } return; } auto Sm = [](float& V, float To, float Kk, float D) { V += (To - V) * EmDamp(Kk, D); };
	if (!Lock.IsValid()) { CamYaw = EmWrap(CamYaw - In.Look.X); CamPitch = FMath::Clamp(CamPitch - In.Look.Y, -.62f, 1.12f); }
	else { const FVector D = Lock->GetActorLocation() - GetActorLocation(); CamYaw = EmWrap(CamYaw + EmWrap(EmYawOf(-D) - CamYaw) * EmDamp(7, Dt)); const float Ty = (Lock->Feet().Z - Ft.Z) / 100 + Lock->Height * .55f - 1.5f; Sm(CamPitch, FMath::Clamp(.2f - FMath::Atan2(Ty, FMath::Max(2.f, float(D.Size2D() / 100))) * .55f, -.35f, .5f), 5, Dt); }
	const FVector F = Ft + FVector(0, 0, 150); if (bCamFirst) Focus = F; Focus.X += (F.X - Focus.X) * EmDamp(16, Dt); Focus.Y += (F.Y - Focus.Y) * EmDamp(16, Dt); Focus.Z += (F.Z - Focus.Z) * EmDamp(9, Dt);
	const float Cp = FMath::Cos(CamPitch); const FVector D(FMath::Sin(CamYaw) * Cp, FMath::Cos(CamYaw) * Cp, FMath::Sin(CamPitch)), R(FMath::Cos(CamYaw), -FMath::Sin(CamYaw), 0); FCollisionQueryParams Q(NAME_None, false, this); FHitResult H; auto* W = GetWorld();
	FVector Piv = Focus + R * (Lock.IsValid() ? 50 : 42); if (W->SweepSingleByObjectType(H, Focus, Piv, FQuat::Identity, FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionShape::MakeSphere(15), Q)) Piv = H.Location; const float Want = 4.3f + (bSprint ? .35f : 0) + (Lock.IsValid() ? FMath::Clamp(Lock->Height * .42f - .3f, 0.f, 2.4f) : 0); float To = Want; if (W->SweepSingleByObjectType(H, Piv, Piv + D * Want * 100, FQuat::Identity, FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionShape::MakeSphere(24), Q)) To = FMath::Max(.55f, H.Distance / 100);
	if (bCamFirst) CamCur = To; else Sm(CamCur, To, To < CamCur ? 22 : 3.2f, Dt); bCamFirst = false; CamPos = Piv + D * CamCur * 100; Out.Location = CamPos; FRotator Ro = (-D).Rotation();
	if (Trauma > 0) { const float Tt = Trauma * Trauma, Q2 = CamT * 31; auto N = [&](float S) { return FMath::Sin(Q2 * 1.13f + S * 7.1f) * .6f + FMath::Sin(Q2 * 2.41f + S * 3.7f) * .4f; }; Ro.Pitch += N(1) * Tt * 2; Ro.Yaw += N(2) * Tt * 2; Ro.Roll += N(3) * Tt * 1.4f; Trauma = FMath::Max(0.f, Trauma - Dt * 1.6f); }
	Out.Rotation = Ro; Sm(Fov, 52 + (bSprint ? 5 : 0), 6, Dt); float As = 16.f / 9; if (GEngine && GEngine->GameViewport) { FVector2D S; GEngine->GameViewport->GetViewportSize(S); if (S.Y > 1) As = S.X / S.Y; } Out.FOV = FMath::RadiansToDegrees(2 * FMath::Atan(FMath::Tan(FMath::DegreesToRadians(Fov / 2)) * As)); Out.AspectRatio = As; Out.bConstrainAspectRatio = false; SetActorHiddenInGame(CamCur < .8f);
}
