#include "EmberDrake.h"
#include "EmberCradle.h"
#include "EmberFx.h"
#include "EmberGameMode.h"
#include "EmberPilgrim.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/DecalComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Engine/SkeletalMesh.h"
#include "Rendering/SkeletalMeshRenderData.h"

static constexpr float CUE = .42f; static float Rr(float A, float B) { return FMath::FRandRange(A, B); } static float Cl(float X, float A = 0, float B = 1) { return FMath::Clamp(X, A, B); }
static const FLinearColor Hot(1, .38f, .08f);
// clips: [@from when] name[/the same to the other side] then time:time in the clip (none: it goes round). Keys: time, then what is laid over the clip. ny neck to the side, np down, nc drawn back, jaw, ty tail to the side, tp down, by body to the side, bx rears up (-) or bows (+), z forward, y higher (m), rz rolled over, nu how much neck and head go for what she means, tu how straight the tail is held, hs share of the lunge, fr feet free of the ground
struct FRow { const TCHAR* N; const TCHAR* Base; const TCHAR* K; };
static const FRow Rows[] = {
	{ TEXT("bite"), TEXT("bite 0:0 .85:.1 1:.16 1.2:.3 1.6:.55 2.1:1.3"), TEXT("0;.55 nc .42 z -.4 np -.1 bx -.04 nu .3;.96 nc .55 jaw .3 z -.6 np -.12 bx -.07 nu .35;1.1 jaw .25 hs 1 nu 1 bx .07;1.2 hs 1.04 nu 1 bx .08;1.55 hs .7 nu .7 bx .04;2.1 nu .4") },
	{ TEXT("claw"), TEXT("rightClawsAttackForward/LeftClawsAttackForward 0:0 .75:.38 1:.52 1.17:.7 1.6:1.05 2.1:1.48"), TEXT("0;.6 bx -.05 nu .4;1 bx -.1 nu .4;1.17 hs 1 bx .04 nu .5;1.55 hs 1 nu .5;2.1 hs 1 nu .4") },
	{ TEXT("rend"), TEXT("ClawsAttack2HitComboForward 0:0 .75:.4 1:.52 1.17:.68 1.6:1.1 1.95:1.45 2.2:1.8 3:2.48"), TEXT("0;.6 bx -.05 nu .4;1 bx -.1 nu .4;1.17 hs 1 bx .04 nu .4;1.9 hs 1 nu .4;2.19 hs 2 nu .5;3 hs 2 nu .4") },
	{ TEXT("tail"), TEXT("turn90Left/turn90Right 0:0 .9:.12 1.05:.2 1.7:.86 2.1:.99"), TEXT("0;.6 ty -1.1 by -.16 ny .5 tu .85 nu .3;1.05 ty -1.5 by -.24 ny .6 tu 1 y -.15;1.62 ty 1 by .14 ny -.2 tu 1 y -.1;1.9 ty .8 tu .8 nu .3;2.7 nu .4") },
	{ TEXT("breath"), TEXT("spreadFire 0:0 2.65:.5 2.9:1.7 4.8:2.6 5.1:3.7 5.7:4.3"), TEXT("0 nu .3;.8 nc .3 bx -.08 nu .3;1.8 nc .5 np -.18 bx -.15 nu .3;2.7 nc .55 np -.24 bx -.18 nu .3;2.9 nc .35 np .5 nu .5 jaw .4 bx .07;3.3 nc .2 np .35 nu .6 jaw .3 bx .07;3.7 nu .85 jaw .12 bx .05;4.8 nu .85 jaw .12 bx .05;5.1 nu .5 bx .03;5.7 nu .4") },
	{ TEXT("gust"), TEXT("idleBreathe"), TEXT("0;.55 bx -.3 nc .25 np .1;1.05 bx -.42 nc .35 np .16 jaw .2;1.25 bx .05 np .1 jaw .5;1.75 bx -.27 nc .2 np .1;1.95 bx .07 np .1 jaw .5;2.7 nu .4") },
	{ TEXT("roar"), TEXT("idleBreathe"), TEXT("0;.7 nc .4 np .25 bx .07 y -.25;1.1 nc -.25 np -.85 jaw .8 bx -.2;1.8 nc -.27 np -.75 ny .28 jaw .95 bx -.22;2.6 nc -.25 np -.8 ny -.22 jaw .9 bx -.2;3.3 nu .4") },
	{ TEXT("air"), TEXT("takeOffToFlyStationary 0:0 2.1:2.15|@2.05 FlyStationary"), TEXT("0;.32;.55 nu .3 y .5 fr 1;1.6 nu .8 bx -.1 y 4 fr 1;6 nu .8 bx -.1 y 4 fr 1") },
	{ TEXT("land"), TEXT("FlyStationaryToLanding 0:.8 .75:1.92 1.7:2.48"), TEXT("0 nu .6 bx -.1 y 4 fr 1;.45 y 1.3 nu .5 fr 1;.73 nu .4;.86 y -.5 bx .05;1.7 nu .3") },
	{ TEXT("hop"), TEXT("idleBreathe"), TEXT("0;.18 y .4 bx -.2 fr 1;.5 y .55 bx -.2 fr 1;.8 bx .1;1.05") },
	{ TEXT("spit"), TEXT("spreadFire 0:0 .85:.5 1:1.7 2:2.6 2.5:4.3"), TEXT("0 nu .4;.6 nc .35 np -.1 nu .4;.85 nc .42 np -.15 jaw .1 nu .4;1 jaw .15 nu .9;2 jaw .15 nu .9;2.5 nu .4") },
	{ TEXT("hit"), TEXT("getHitLeft/getHitRight 0:0 .25:.25 .7:1"), TEXT("0;.12 jaw .2;.7") },
	{ TEXT("hit2"), TEXT("getHitFront 0:0 1.4:1"), TEXT("0;.14 np -.2 jaw .4 z -.3 bx -.08;.8 jaw .2 z -.2;1.4") },
	{ TEXT("guardbreak"), TEXT("getHitFront 0:0 .7:.7|@.55 idleBreathe"), TEXT("0;.25 np -.3 jaw .5 bx -.1;.8 nu 1 jaw .3 y -1.15 bx .1;1.1 nu .96 jaw .22 y -1.05 bx .08;9 nu 1 jaw .25 y -1.1 bx .09") },
	{ TEXT("knock"), TEXT("getHitFront 0:0 1.1:.5"), TEXT("0 bx -.2;.3 rz 1.2 np .2 jaw .4 fr 1;1.1 rz 1.3 np .3 fr 1") },
	{ TEXT("rise"), TEXT("idleBreathe"), TEXT("0 rz 1.2 fr 1;.7") },
	{ TEXT("death"), TEXT("death 0:.6 1.4:2.6 2.2:3.45"), TEXT("0;9") },
	{ TEXT("wake"), TEXT("idleBreathe"), TEXT("0 nu 1 y -1.5;.5 nu .95 y -1.45;1.6 nu .2 nc .2;2.2 nc .2") },
	{ TEXT("rest"), TEXT("idleBreathe"), TEXT("0;2.6 nu 1 y -1.5;9 nu 1 y -1.5") },
	{ TEXT("hatch"), TEXT("idleBreathe"), TEXT("0 np .6 jaw .4 y -.15;.4 np -.4 jaw .7;1 np -.2 jaw .6;1.4") },
};
static const TMap<FName, FEmDrakeKeys>& Keys()
{
	static TMap<FName, FEmDrakeKeys> M; if (M.Num()) return M; static const TCHAR* Tn[] = { TEXT("ny"), TEXT("np"), TEXT("nc"), TEXT("jaw"), TEXT("ty"), TEXT("tp"), TEXT("by"), TEXT("bx"), TEXT("z"), TEXT("y"), TEXT("rz"), TEXT("nu"), TEXT("tu"), TEXT("hs"), TEXT("fr") };
	for (auto& R : Rows)
	{
		FEmDrakeKeys K; TArray<FString> F; FString(R.Base).ParseIntoArray(F, TEXT("|")); for (auto& Q : F) { TArray<FString> W; Q.ParseIntoArrayWS(W); FEmDrakeSeg O; for (auto& X : W) { FString A, B; if (X[0] == '@') O.T = FCString::Atof(*X + 1); else if (X.Split(TEXT(":"), &A, &B)) O.W.Add(FVector2D(FCString::Atof(*A), FCString::Atof(*B))); else if (X.Split(TEXT("/"), &A, &B)) { O.A = *A; O.B = *B; K.bSide = true; } else O.A = O.B = *X; } K.S.Add(O); }
		F.Reset(); FString(R.K).ParseIntoArray(F, TEXT(";")); for (auto& Q : F) { TArray<FString> W; Q.ParseIntoArrayWS(W); FEmDrakeRow O; O.T = FCString::Atof(*W[0]); for (int32 I = 1; I + 1 < W.Num(); I += 2) for (int32 J = 0; J < TNum; J++) if (W[I].Equals(Tn[J], ESearchCase::CaseSensitive)) O.V[J] = FCString::Atof(*W[I + 1]); K.K.Add(O); } M.Add(R.N, K);
	}
	const auto De = M["death"], Hi = M["hit2"], Ro = M["roar"]; M.Add("death2", De); M.Add("take_damage", Hi); M.Add("staff", Ro); M.Add("powerup", Ro); return M;
}
enum EGeo { GHips, GMid, GChest, GNb, GN2, GHl, GHr, GTl, GTr, GFl, GFr };
AEmCradle* AEmDrake::C() const { return G() ? Cast<AEmCradle>(G()->Deep.Get()) : nullptr; }

void AEmDrake::Begin(const FEmSpawn& S, const FVector& At)
{
	Super::Begin(S, At); auto* Sk = GetMesh()->GetSkeletalMeshAsset(); const FReferenceSkeleton& R = Sk->GetRefSkeleton(); static const TCHAR* Kin = TEXT("MOUNTAIN_DRAGON_"); auto Plain = [](const FString& Q) { FString O; for (TCHAR X : Q) if (FChar::IsAlnum(X)) O += FChar::ToLower(X); return O; }; TMap<FString, FName> All; for (int32 I = 0; I < R.GetNum(); I++) All.Add(Plain(R.GetBoneName(I).ToString()), R.GetBoneName(I));
	auto Bn = [&](const FString& E) { const FName* N = All.Find(Plain(Kin + E)); if (!N) UE_LOG(LogTemp, Warning, TEXT("EMBER the dragon has no bone %s"), *E); return N ? *N : FName(); }; auto Row = [&](const TCHAR* E, int32 I) { return Bn(I ? FString::Printf(TEXT("%s%d"), E, I) : FString(E)); };
	Dr.Sp[0] = Bn(TEXT("Pelvis")); Dr.Sp[1] = Bn(TEXT("Spine")); Dr.Sp[2] = Bn(TEXT("Spine2")); for (int32 I = 0; I < 6; I++) Dr.Neck[I] = Row(TEXT("Neck"), I); Dr.Neck[6] = Bn(TEXT("Head")); Dr.Jaw = Bn(TEXT("Ponytail1")); for (int32 I = 0; I < 14; I++) Dr.Tail[I] = Row(TEXT("Tail"), I); UpperRoot = Bn(TEXT("WING_L_ARM")); Dr.Wing = Bn(TEXT("WING_R_ARM"));
	for (int32 I = 0; I < 2; I++) { static const TCHAR* W[] = { TEXT("ARM"), TEXT("FOREARM"), TEXT("HAND"), TEXT("FINGER_A_1"), TEXT("FINGER_A_2") }; for (int32 J = 0; J < 5; J++) Dr.Arm[I][J] = Bn(FString::Printf(TEXT("WING_%s_%s"), I ? TEXT("R") : TEXT("L"), W[J])); const FString Q = I ? TEXT("R") : TEXT("L"); const TCHAR* A[] = { TEXT("UpperArm"), TEXT("Forearm"), TEXT("Hand") }; const TCHAR* B[] = { TEXT("Thigh"), TEXT("Calf"), TEXT("HorseLink"), TEXT("Foot") }; for (int32 J = 0; J < 3; J++) Dr.Limb[I][J] = Bn(Q + A[J]); for (int32 J = 0; J < 4; J++) Dr.Limb[2 + I][J] = Bn(Q + B[J]); for (int32 J = 0; J < 3; J++) for (int32 K = 0; K < 3; K++) Dr.Tip[I * 3 + J][K] = Bn(FString::Printf(TEXT("WING_%s_FINGER_%c_%d"), *Q, TEXT("BCD")[J], K + 1)); }
	// the lips, seen from the head's bone: the foremost of the mesh as it was made
	{ auto Ref = [&](FName N) { int32 I = R.FindBoneIndex(N); FTransform T = FTransform::Identity; for (; I != INDEX_NONE; I = R.GetParentIndex(I)) T = T * R.GetRefBonePose()[I]; return T; }; const FTransform H = Ref(Dr.Neck[6]); const FBoxSphereBounds Bx = Sk->GetImportedBounds(); const FVector O = H.GetLocation(); Dr.Lips = H.InverseTransformPosition(FVector(O.X, FMath::Clamp(Bx.Origin.Y + Bx.BoxExtent.Y - 12, O.Y + 60, O.Y + 190), O.Z - 22)); Far = 0; for (int32 I = 0; I < 6; I++) Far += FVector::Dist(Ref(Dr.Neck[I]).GetLocation(), Ref(Dr.Neck[I + 1]).GetLocation()) / 100; Far += Dr.Lips.Size() / 100; static bool bSaid = false; if (!bSaid) { bSaid = true; UE_LOG(LogTemp, Display, TEXT("EMBER the dragon: neck %.2f m, head at %s, lips %s"), Far, *O.ToCompactString(), *Dr.Lips.ToCompactString()); } }
	Dr.bOn = true; Dr.K = Big; LenR = .3f; if (!D.bBoss) { Dr.Stiff = 1.7f; if (auto* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Emberfall/Mat/MC_wyrm_cut.MC_wyrm_cut"))) if (auto* Q = GetMesh()->CreateDynamicMaterialInstance(0, M)) Mids[0] = Q; }
	if (D.bBoss) { bHuge = true; GetCapsuleComponent()->SetCapsuleSize(60, 90); GetMesh()->SetRelativeLocation(FVector(0, 0, -90)); SetActorLocation(At + FVector(0, 0, 90)); Home = GetActorLocation(); GetCharacterMovement()->SetMovementMode(MOVE_None); GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryOnly); Play("rest", 0, 1, 3); /* what the first breath needs is there before it comes */ for (const TCHAR* N : { TEXT("/Game/RPG-FlameAttackVFX/VFX/Niagara/N_FlameAttack.N_FlameAttack"), TEXT("/Game/RuinedCrypt/Effects/Fire_01/ns_Fire_01_03_Small.ns_Fire_01_03_Small"), TEXT("/Game/RPG-FlameAttackVFX/VFX/Materials/MI_RadialBurnBlack.MI_RadialBurnBlack") }) if (UObject* O = LoadObject<UObject>(nullptr, N)) Kept.Add(O); if (auto* S0 = C()) { TArray<int32> L; for (int32 I = 0; I < 14; I++) L.Add(S0->Flame()); for (int32 I : L) S0->Pl[I].bBusy = false; } } GetMesh()->SetBoundsScale(1.6f); Pose(0);
}
bool AEmDrake::Has(FName N) const { return AEmFighter::Has(N) || (Meta && Keys().Contains(N)); }
// a row comes before a clip of the same name: it knows when the moments of the clip have to fall
void AEmDrake::Play(FName N, float Fade, float Speed, float From, int32 Loop)
{
	const auto* K = Keys().Find(N); if (!K) { if (!AEmFighter::Has(N)) return; Track = nullptr; AEmFighter::Play(N, FMath::Max(.25f, Fade), Speed, From, Loop); return; } Track = K; SegI = -1; Cur = N; T = From; Spd = Speed; Dur = K->K.Last().T; bDone = false; Seg(Fade);
}
void AEmDrake::Seg(float Fade)
{
	if (!Track) return; int32 I = 0; while (I < Track->S.Num() - 1 && Track->S[I + 1].T <= T) I++; const auto& S = Track->S[I]; auto Warp = [&](float X) { const auto& W = S.W; if (X <= W[0].X) return float(W[0].Y); for (int32 J = 1; J < W.Num(); J++) if (X < W[J].X) return float(FMath::Lerp(W[J - 1].Y, W[J].Y, (X - W[J - 1].X) / (W[J].X - W[J - 1].X))); return float(W.Last().Y); }; const bool bW = S.W.Num() > 0;
	if (I != SegI) { const FName C0 = Cur, N = Side < 0 ? S.B : S.A; const float T0 = T, S0 = Spd, Du0 = Dur; const bool b0 = bDone; SegI = I; /* what goes round already goes on */ if (bW || !Base.Num() || Base.Last().Clip != N || !Base.Last().bLoop) AEmFighter::Play(N, Fade > 0 ? FMath::Max(I ? .3f : .16f, Fade) : 0, bW ? 0 : 1, bW ? Warp(T) : 0, bW ? 0 : 1); else Base.Last().Spd = 1; Cur = C0; T = T0; Spd = S0; Dur = Du0; bDone = b0; } if (bW && Base.Num()) { Base.Last().T = Warp(T); Base.Last().Spd = 0; }
}
void AEmDrake::Pace(float S) { Spd = S; if (!Track && Base.Num()) Base.Last().Spd = S; }
float AEmDrake::RowAt(float Tt, int32 I) const { if (!Track) return 0; const auto& K = Track->K; int32 N = 0; while (N < K.Num() - 1 && K[N + 1].T <= Tt) N++; const auto& A = K[N]; const auto& B = K[FMath::Min(N + 1, K.Num() - 1)]; const float F = B.T > A.T ? Cl((Tt - A.T) / (B.T - A.T)) : 1; return A.V[I] + (B.V[I] - A.V[I]) * F * F * (3 - 2 * F); }

// ---------------------------------------------------------------- the body
void AEmDrake::Pose(float Dt)
{
	Seg(.25f); float W[TNum]; for (int32 I = 0; I < TNum; I++) W[I] = RowAt(T, I); auto* Pl = P(); const bool bLow = Cur == "rest" || Cur == "wake" || Cur == "guardbreak"; if (Track && Track->bSide && Side < 0) { W[TNy] *= -1; W[TTy] *= -1; W[TBy] *= -1; }
	if (!Track && bGeo && !bShade && Pl && Alive() && !Unaware() && State != EEm::Wait) { Prowl += ((Dist() < (D.bBoss ? 15 : 7) ? 1 : 0) - Prowl) * EmDamp(4, Dt); W[TNu] = .5f * Prowl; if (D.bBoss) { W[TNp] += .12f * Prowl; W[TBx] += .03f * Prowl; } } else if (!Track) Prowl = 0; if (Rk.bOn && bAim) W[TJaw] = .7f;
	const float R = Dt > 0 ? EmDamp(Track ? 22 : 7, Dt) : 1; for (int32 I = 0; I < TNum; I++) Dr.V[I] += (W[I] - Dr.V[I]) * R; for (int32 I = 0; I < 14; I++) Dr.Lag[I] = Track ? RowAt(T - I * .012f, TTy) * (Track->bSide ? Side : 1) : Dr.V[TTy];
	// what neck and head go for: the ground when she lies, the fire's way, the pilgrim
	const bool bBite = State == EEm::Attack && Mv && Mv->K == "bite"; Dr.bReach = bLow || (bBite && T > Mv->Cue[0] - .16f); FVector A = FVector::ZeroVector; if (bLow) { A = Feet() + EmDir(Yaw + .38f) * 465 * Big; A.Z = Feet().Z + 42 * Big; } else if (bAim) A = AimPt; else if (Fl >= 0) A = Mouth + EmDir(Yaw + Dr.V[TBy] + Dr.Hy) * 1500 - FVector(0, 0, 260 * Big); else if (Pl) A = Pl->AEmFighter::Chest(.55f); if (!(bBite && T > Mv->Cue[0] - .06f)) Dr.Aim = Dr.Aim.IsZero() || Dt <= 0 || FVector::DistSquared(Dr.Aim, A) > 9e6 || bAim || Fl >= 0 ? A : FMath::Lerp(Dr.Aim, A, EmDamp(12, Dt));
	// a blow runs through neck and back and swings out
	for (float X = FMath::Min(Dt, .1f); X > 0; X -= .01f) { const float H = FMath::Min(X, .01f); FlVy += (-Dr.FlY * 190 - FlVy * 13) * H; FlVp += (-Dr.FlP * 190 - FlVp * 13) * H; Dr.FlY += FlVy * H; Dr.FlP += FlVp * H; }
	{ auto Sm = [](float X) { X = Cl(X); return X * X * (3 - 2 * X); }; Dr.Sag = Sm(Nap / .7f); Dr.Limp = Cl((Nap - .15f) / .85f); const float Sh = .5f * Sm(Nap / .12f) * (1 - .6f * Sm((Nap - .14f) / .08f)) + 1 * Sm((Nap - .24f) / .3f); /* heavy lids: half down, up once more, shut */ for (auto& M : Mids) if (M && M != Veil) M->SetScalarParameterValue(TEXT("Shut"), Cl(Sh)); }
	Dr.Droop += ((bLow ? .85f : 0) - Dr.Droop) * (Dt > 0 ? EmDamp(1.8f, Dt) : 1); Dr.Floor = Feet().Z; Dr.Stiff = (D.bBoss ? 1 : 1.7f) * (Cur == "tail" ? 1.8f : 1); Dr.bStill = Dt <= 0 || IsHidden() || !GetMesh()->WasRecentlyRendered(.5f); Wd_ += ((D.bBoss ? Cl(1 - Hp / MaxHp) * .85f : 0) - Wd_) * (Dt > 0 ? EmDamp(1.5f, Dt) : 1); const float Rg = bBedded || State == EEm::Dead ? .05f : D.bBoss ? .12f + .22f * (Phase - 1) : .05f; for (auto& M : Mids) if (M && M != Veil) { M->SetScalarParameterValue(TEXT("Heat"), Dr.Heat); M->SetScalarParameterValue(TEXT("Way"), Dr.Way); M->SetScalarParameterValue(TEXT("Wound"), Wd_); M->SetScalarParameterValue(TEXT("Rage"), Rg * FMath::Max(.01f, SlowK)); M->SetScalarParameterValue(TEXT("Lid"), bBedded || (State == EEm::Dead && Cur == "rest") || (Cur == "rest") ? .0f : 1); }
	Parts(); Soles(Dt);
}
// where the ground is under each foot, and what it says when one comes down
void AEmDrake::Soles(float Dt)
{
	if (Dr.bStill || Dt <= 0) return; for (int32 I = 0; I < 4; I++)
	{
		const FVector W = Bone(Dr.Limb[I][I < 2 ? 2 : 3]); const float H = (W.Z - Feet().Z) / Big; FHitResult Q; float Z = 0; if (GetWorld()->LineTraceSingleByObjectType(Q, FVector(W.X, W.Y, Feet().Z + 60), FVector(W.X, W.Y, Feet().Z - 60), FCollisionObjectQueryParams(ECC_WorldStatic))) Z = Cl(Q.ImpactPoint.Z - Feet().Z, -40, 40); Dr.Gnd[I] += (Z - Dr.Gnd[I]) * EmDamp(10, Dt);
		const float Lo = I < 2 ? 42 : 62; if (H > Lo + 28) bUp[I] = true; else if (bUp[I] && H < Lo) { bUp[I] = false; if (!D.bBoss || bShade) continue; const FVector O(W.X, W.Y, Feet().Z + Z); G()->Dust(O, 7, .75f); G()->SoundAt(TEXT("boss_step"), O, .75f, Rr(.85f, 1), 7); if (P()) P()->ShakeCam(.16f * Cl(1 - FVector::Dist2D(O, P()->Feet()) / 1600)); }
	}
}
FVector AEmDrake::Bone(FName N) const { return GetMesh()->GetBoneTransform(N).GetLocation(); }
void AEmDrake::Parts()
{
	const FTransform H = GetMesh()->GetBoneTransform(Dr.Neck[6]); Mouth = H.TransformPosition(Dr.Lips); Head = FMath::Lerp(H.GetLocation(), Mouth, .3f); const FName Ns[] = { Dr.Sp[0], Dr.Sp[1], Dr.Sp[2], Dr.Neck[0], Dr.Neck[3], Dr.Limb[0][2], Dr.Limb[1][2], Dr.Limb[2][0], Dr.Limb[3][0], Dr.Limb[2][3], Dr.Limb[3][3] }; for (int32 I = 0; I < 11; I++) G_[I] = Bone(Ns[I]); for (int32 I = 0; I < 14; I++) Tail_[I] = Bone(Dr.Tail[I]); bGeo = true; if (!P()) return;
	const FVector P0 = P()->Feet(); float Bd = 1e9f; FVector Best = Head; FName Bn; auto Try = [&](FName N, const FVector& W) { const float L = FVector::Dist2D(W, P0) / 100 + (N == "head" ? (W.Z > P0.Z + 300 ? 1 : -1.6f) : N == "tail" ? 1.5f : 0) - (N == Near_ ? .8f : 0); if (L < Bd) { Bd = L; Best = W; Bn = N; } }; Try("head", Head); if (D.bBoss) { Try("chest", G_[GChest]); Try("hips", G_[GHips]); Try("tail", Tail_[4]); } else Try("chest", G_[GMid]); Near_ = Bn; SpotV = bSpot ? FMath::Lerp(SpotV, Best, .22f) : Best; bSpot = true; Lh = Cl((SpotV.Z - Feet().Z) / 100, .3f, 2.6f);
}
FVector AEmDrake::Spot() const { return bSpot ? FVector(SpotV.X, SpotV.Y, GetActorLocation().Z) : GetActorLocation(); }
FVector AEmDrake::Chest(float K) const { return bSpot ? SpotV : AEmFoe::Chest(K); }
void AEmDrake::Shapes(TArray<FEmShape>& O) const
{
	if (!bGeo) { Super::Shapes(O); return; } const float K = Big * 100; O.Add({ Head, Mouth, .42f * K, "head" }); O.Add({ G_[GNb], Head, .4f * K, "neck" }); O.Add({ G_[GChest], G_[GHips], .95f * K, "body" }); O.Add({ G_[GHl], G_[GChest], .34f * K, "leg" }); O.Add({ G_[GHr], G_[GChest], .34f * K, "leg" }); O.Add({ G_[GFl], G_[GTl], .4f * K, "leg" }); O.Add({ G_[GFr], G_[GTr], .4f * K, "leg" }); O.Add({ Tail_[0], Tail_[4], .5f * K, "tail" }); O.Add({ Tail_[4], Tail_[9], .32f * K, "tail" });
}
// somebody falls on him with the blade first
bool AEmDrake::Under(const FVector& W, FVector& At) const { TArray<FEmShape> S; Shapes(S); for (auto& Q : S) { if (Q.N == "leg" || Q.N == "tail") continue; const FVector C0 = FMath::ClosestPointOnSegment(W, Q.A, Q.B); if (FVector::Dist2D(C0, W) < Q.R + 75 && W.Z < C0.Z + Q.R + 35 && W.Z > C0.Z - 140) { At = C0; const_cast<AEmDrake*>(this)->Part = Q.N; return true; } } return false; }
// nobody walks through her: round posts under chest, belly, hips and a lying head push softly
void AEmDrake::Rings(float Dt)
{
	auto* Pl = P(); if (!Pl->Alive() || IsHidden() || bShade || (Alive() && G_[GHips].Z > Feet().Z + 480)) return; TArray<FVector4> L; const float K = Big; auto Add = [&](const FVector& W, float R) { L.Add(FVector4(W.X, W.Y, W.Z, R * 100)); }; Add(G_[GChest], .7f * K); Add(G_[GMid], K); Add(G_[GHips], 1.05f * K); if (Head.Z < Feet().Z + 130) Add(Head, .42f * K); if (!Alive()) { Add(Bone(Dr.Neck[1]), .55f); Add(G_[GN2], .5f); Add(Tail_[1], .6f); Add(Tail_[4], .45f); Add(Tail_[7], .35f); }
	const FVector F = Pl->Feet(); if (F.Z > Feet().Z + 260 || F.Z < Feet().Z - 100) return; for (auto& Q : L) { FVector Dv(F.X - Q.X, F.Y - Q.Y, 0); const float Ln = Dv.Size(), R = Q.W + Pl->Radius * 100; if (Ln >= R || Ln < .1f) continue; FHitResult H; Pl->AddActorWorldOffset(Dv / Ln * FMath::Min(R - Ln, Dt * 520), true, &H); }
}
void AEmDrake::Aim(float Dt, float K) { auto* Pl = P(); if (!Pl->Alive()) { Calm(Dt * .7f); return; } const float A = Cl(AngleTo(Pl->GetActorLocation()), -1.25f, 1.25f), Ds = FMath::Max(1.2f, float(FVector::Dist2D(Pl->GetActorLocation(), G_[GNb])) / 100), Dn = Cl(FMath::Atan2(float(G_[GNb].Z - Pl->Feet().Z) / 100 - .9f, Ds) - (D.bBoss ? .16f : .1f), -.5f, .8f); Dr.Hy += (A - Dr.Hy) * EmDamp(4.5f * K, Dt); Dr.Hp += (Dn - Dr.Hp) * EmDamp(4.5f * K, Dt); }
void AEmDrake::Calm(float Dt) { Dr.Hy *= FMath::Exp(-3 * Dt); Dr.Hp *= FMath::Exp(-3 * Dt); }

void AEmDrake::Tick(float Dt)
{
	if (bGone || !Meta || !P()) return; if (bShade) { AEmFighter::Tick(Dt); return; } StepAcc = D.bBoss ? 0 : StepAcc; if (D.bBoss) GetCharacterMovement()->Velocity = FVector::ZeroVector; if (!D.bBoss && (IsHidden() || (State == EEm::Idle && Flat(P()) > 40))) { if (IsHidden() && State != EEm::Attack) return; } Super::Tick(Dt); if (bGone) return; if (Track && T >= Dur) bDone = true;
	if (D.bBoss) { auto* M = GetCharacterMovement(); FVector L = GetActorLocation() + FVector(M->Velocity.X, M->Velocity.Y, 0) * Dt; M->Velocity = FVector::ZeroVector; const FVector C0 = C() ? C()->At(0, 0, 0) : Home; FVector R(L.X - C0.X, L.Y - C0.Y, 0); if (Alive()) R = R.GetClampedToMaxSize(740); L.X = C0.X + R.X; L.Y = C0.Y + R.Y; L.Z = Home.Z; SetActorLocation(L); Rings(Dt); }
	if (State != EEm::Attack && State != EEm::Dead && State != EEm::Stun && State != EEm::Stagger && State != EEm::Knock && State != EEm::Intro && State != EEm::Wait) { if (Unaware()) Calm(Dt); else Aim(Dt); } if (State == EEm::Stun || State == EEm::Dead) Calm(Dt * 2);
	Pose(Dt); if (State == EEm::Attack) { Strike(Dt); Rake(Dt); } else { Rk.bOn = false; if (Fl >= 0) Douse(); } Embers_(Dt);
}
// fire climbs from the chest to the mouth before it leaves
void AEmDrake::Embers_(float Dt)
{
	const auto* M = State == EEm::Attack ? Mv : nullptr; float K = M && M->Fire.X >= 0 ? Cl((T - M->Fire.X + (M->K == "breath" ? 2.65f : 1.2f)) / (M->K == "breath" ? 2.5f : 1.1f)) * (T < M->Fire.Y ? 1 : 0) : 0; if (Rk.bOn) K = Cl((Rk.T + .95f) / .85f); Fire += ((K > 0 ? 1 : 0) - Fire) * EmDamp(K > 0 ? 5 : 3, Dt); Way_ = K > 0 ? K : Way_ * FMath::Exp(-1.2f * Dt); Dr.Heat = Fire; Dr.Way = Way_;
	if (Fire > .1f) { const FVector W = Way_ < .45f ? FMath::Lerp(G_[GChest], G_[GN2], Way_ / .45f) : FMath::Lerp(G_[GN2], Mouth, Cl((Way_ - .45f) / .55f)); if (FMath::FRand() < Dt * 22) G()->Embers(W, 1, .2f * Big, 1); if ((Gt -= Dt) < 0) { Gt = .12f; G()->Gleam(W, (D.bBoss ? 26 : 5) * Fire, D.bBoss ? 900 : 400, .2f); } }
	if (State != EEm::Stun && State != EEm::Dead && !bLit) { GlowC = Hot; GlowK += (0 - GlowK) * EmDamp(5, Dt); }
}

// ---------------------------------------------------------------- what she does depends on where one stands
void AEmDrake::TickState(float Dt)
{
	auto* Pl = P(); if (State == EEm::Dead && D.bBoss) { if (!bLit) GlowK = 0; if (C() && !bBedded) C()->Lay(this, Dt); return; } if (State == EEm::Stun) { GlowK = FMath::Max(0.f, .8f * (1 - St / StunT)); Locomote(Dt, FVector::ZeroVector, false); if (St > StunT) { Cooldown = .5f; Set(EEm::Chase); Loco("idle"); } return; } if (State == EEm::Stagger) { if (bDone) { Cooldown = FMath::Min(Cooldown, .4f); Set(EEm::Chase); Loco("idle"); } return; }
	if (!D.bBoss) { Super::TickState(Dt); return; } if (State == EEm::Wait) return; if (State != EEm::Chase && State != EEm::Circle) { Super::TickState(Dt); return; }
	const FVector To = Pl->GetActorLocation(); const float A = AngleTo(To), L = FVector::Dist2D(To, GetActorLocation()) / 100; if (!Pl->Alive()) { Loco("idle"); Locomote(Dt, FVector::ZeroVector, false); return; } if (Cooldown <= 0) if (const auto* M = Pick(L)) { Side = A < 0 ? 1 : -1; if (M->Part == "tail") Side = A > 0 ? 1 : -1; BeginMove(M); return; }
	if (L > 7.6f && FMath::Abs(A) < .9f) { Go(To, false, Dt); } else if (FMath::Abs(A) > .3f) { const float Rt = 1 + Phase * .16f; Turn(Yaw + A, Rt, Dt); const FName N = A > 0 ? "turn90Left" : "turn90Right"; if (Cur != N) Play(N, .3f, Rt / 1.57f); else Pace(Rt / 1.57f); Locomote(Dt, FVector::ZeroVector, false); } else { Loco("idle"); Locomote(Dt, FVector::ZeroVector, false); }
}
const FEmMove* AEmDrake::Pick(float Ds)
{
	if (!D.bBoss) return Super::Pick(Ds); const float F = FMath::Abs(AngleTo(P()->GetActorLocation())); TArray<const FEmMove*> L; for (auto& M : D.Moves) if (M.W > 0 && M.Ph <= Phase && !(MvCd.FindRef(M.Index) > 0) && Ds >= M.R.X && Ds <= M.R.Y && F >= M.A.X && F <= M.A.Y) L.Add(&M); if (!L.Num()) return nullptr; auto W = [&](const FEmMove* M) { return M->W * (M == LastMv ? .3f : 1); }; float S = 0; for (auto* M : L) S += W(M); S *= FMath::FRand(); for (auto* M : L) if ((S -= W(M)) <= 0) return M; return L[0];
}
void AEmDrake::BeginMove(const FEmMove* M, bool bChained)
{
	Douse(); Set(EEm::Attack); Mv = LastMv = M; HitSet.Reset(); Burnt.Reset(); EvI = 0; CueI = 0; Win = -1; bRec = false; bPv = false; Dr.Reach = 0; Dash = Spun = 0; if (M->Cd > 0) MvCd.Add(M->Index, M->Cd); if (M->K == "rend") Side = 1; if (!D.bBoss) Side = FMath::RandBool() ? 1 : -1; Play(M->K, .2f); Vel = FVector::ZeroVector; if (M->Wing > 0) Flap(true, M->Wing); const bool bF = M->Fire.X >= 0; if (D.bBoss) G()->SoundAt(bF ? TEXT("troll_roar") : TEXT("boss_roar"), Mouth, bF ? .7f : .45f, bF ? .55f : 1.25f, 9); else if (FMath::FRand() < .7f) G()->Sound(TEXT("troll_voice"), this, .4f, 2);
}
void AEmDrake::TickAttack(float Dt)
{
	const auto& M = *Mv; auto* Pl = P(); bAlt = M.K == "air" && T > .5f; Spd = M.Cue.Num() && T < M.Cue[0] - CUE ? 1 / Cl(FEmData::Get().Diff.Tel, .8f, 1.25f) : 1; HitIn = M.Cue.Num() && T < M.Cue[0] ? M.Cue[0] - T : -1; if (Pl->Alive() && T < M.Tr) { Face(Pl->GetActorLocation(), M.Turn > 0 ? M.Turn : D.bBoss ? 1.3f : 4, Dt); Aim(Dt, 1.4f); }
	if (M.K == "bite") { if (T < M.Cue[0] - .1f) Dr.Reach = Cl(FVector::Dist(Pl->AEmFighter::Chest(.55f), G_[GNb]) / 100 - Far * Big * .8f, -.7f * Big, .95f * Big); } else if (M.K == "claw" || M.K == "rend") { if (M.K == "rend") Side = T < 1.6f ? 1 : -1; if (T < M.Cue[0] - .14f || (M.K == "rend" && T > 1.3f && T < 1.9f)) Dash = Cl(FVector::Dist2D(Pl->GetActorLocation(), GetActorLocation()) / 100 - 2.7f * Big, 0, D.bBoss ? 2.2f : .4f); }
	if (M.K == "tail") /* she whirls round, the tail comes after */ { const float X = Cl((T - 1.02f) / .7f), Y = X * X * (3 - 2 * X) * 1.5f; Yaw = EmWrap(Yaw + Side * (Y - Spun)); Spun = Y; }
	while (CueI < M.Cue.Num() && T >= M.Cue[CueI] - CUE) { CueI++; Cue(); } while (EvI < M.Ev.Num() && T >= M.Ev[EvI].T) { const FEmEvent E = M.Ev[EvI++]; Event(E); if (Mv != &M || State != EEm::Attack) return; } if (T >= Dur) Finish();
}
void AEmDrake::Finish()
{
	const auto& M = *Mv; if (M.Wing > 0) Flap(false); Douse(); if (!M.Next.IsNone() && Alive()) if (const auto* N = D.Moves.FindByPredicate([&](const FEmMove& Q) { return Q.Id == M.Next; })) { const float S = Side; BeginMove(N); Side = -S; return; } Cooldown = FMath::Max(M.Rest, Rr(D.Cd.X, D.Cd.Y) * (Phase > 1 ? .75f : 1) * (D.bBoss ? FEmData::Get().Diff.Boss : FEmData::Get().Diff.Cd)); if (!D.bBoss) G()->AtkGap = FEmData::Get().Diff.Gap; Set(EEm::Chase); Loco("idle");
}
void AEmDrake::AfterAttack(float Dt) { float F = Lunge(Mv->Ln, T, 1); if (F > 0 && !D.bBoss && Dist() < .7f) F = 0; if (F < 0 && Edge(-1)) F = 0; if (Dash > 0 && Dt > 0) F += Dash * (RowAt(T, THs) - RowAt(T - Dt * TimeK * Spd, THs)) / Dt; Locomote(Dt, EmDir(Yaw) * F, false); }
void AEmDrake::Cue() { const FVector W = Mv && Mv->Part == "paw" ? G_[Side > 0 ? GHr : GHl] : Mv && Mv->Part == "tail" ? Tail_[9] : Mouth; G()->Glint(W); G()->OnCue(this); }
bool AEmDrake::Say_(float Dmg, const FVector& Dir, bool bKnock, bool bNoParry) { auto* Pl = P(); FEmBlow B; B.Dmg = Dmg * FEmData::Get().Diff.Dmg; B.Dir = Dir; B.Src = this; B.bKnock = bKnock; B.From = GetActorLocation(); G()->Stat.Swings++; const auto R = Pl->Hurt(B, Pl->Chest()); return R != EEmHit::Dodge && R != EEmHit::None; }
// what the body does to others, once it has taken its pose
void AEmDrake::Strike(float Dt)
{
	const auto& M = *Mv; auto* Pl = P(); const FVector F = Pl->Feet(); const int32 Wi = M.Win.IndexOfByPredicate([&](const FVector2D& Q) { return T >= Q.X && T <= Q.Y; }); if (Wi >= 0)
	{
		if (Win >= 0 && Win != Wi) Win = -1; if (Win < 0) { Win = Wi; HitSet.Reset(); G()->SoundAt(TEXT("whoosh_heavy"), Head, D.bBoss ? 1 : .5f, D.bBoss ? .6f : 1.3f); } if (Pl->Alive() && !HitSet.Contains(Pl))
		{
			if (M.Part == "tail") { for (int32 I = 2; I < 13; I++) { const FVector A = Tail_[I], L = Tail_[I + 1] - A; const float K = Cl(((F.X - A.X) * L.X + (F.Y - A.Y) * L.Y) / FMath::Max(1., L.X * L.X + L.Y * L.Y)); const FVector Q = A + L * K; if (FVector::Dist2D(Q, F) < 34 + 36 * Big && F.Z < FMath::Min(float(Q.Z), float(Feet().Z) + 75) + 22 && F.Z > Feet().Z - 100) { if (Say_(D.Dmg * M.M, EmDir(Yaw + Side * -PI / 2), true, true)) HitSet.Add(Pl); break; } } }
			else { const FVector A = M.Part == "paw" ? G_[Side > 0 ? GHr : GHl] : Head, B = M.Part == "paw" ? A : Mouth, P0 = F + FVector(0, 0, Pl->Radius * 100), P1 = F + FVector(0, 0, (Pl->Height - Pl->Radius) * 100); const float R = (M.Hr * Big + Pl->Radius) * 100; if (!bPv) { Pv[0] = A; Pv[1] = B; bPv = true; } for (int32 I = 1; I <= 4; I++) { FVector X, Y; FMath::SegmentDistToSegmentSafe(FMath::Lerp(Pv[0], A, I / 4.f), FMath::Lerp(Pv[1], B, I / 4.f), P0, P1, X, Y); if (FVector::Dist(X, Y) < R) { if (Say_(D.Dmg * M.M, (F - Feet()).GetSafeNormal2D(), M.M > 1.1f, false)) HitSet.Add(Pl); break; } } Pv[0] = A; Pv[1] = B; }
		}
	}
	else { Win = -1; bPv = false; } if (M.Fire.X >= 0) { if (T >= M.Fire.X && T < M.Fire.Y) Breathe(Dt, (T - M.Fire.X) / (M.Fire.Y - M.Fire.X), M); else Douse(); }
}
// a tongue of fire from the mouth. Sweep: how far it wanders, Len: metres
void AEmDrake::Breathe(float Dt, float K, const FEmMove& M)
{
	auto* Gm = G(); auto* S = C(); if (!S) return; const bool b = D.bBoss; if (Fl < 0) { Fl = S->Flame(); F0 = Dr.Hy; Lt = 0; Gm->SoundAt(TEXT("fireball_hit"), Mouth, 1.1f, .5f, 9); } if (M.Sweep > 0) { const float E = K * K * (3 - 2 * K); Dr.Hy = Cl(F0 - Side * M.Sweep * (1 - 2 * E), -1.4f, 1.4f); }
	const bool bFl = M.K == "breath"; const float Dn = bFl ? 1 - FMath::SmoothStep(.1f, .3f, K) : 0; if (bFl) Flood(Dt, K, M); // first straight down before her feet, then over the hall
	const float A = Yaw + Dr.V[TBy] + Dr.Hy; float L = M.Len > 0 ? M.Len : 11; FVector W = EmDir(A); if (bAim) W = (AimPt - Mouth).GetSafeNormal(); else { W.Z = -Cl(((Mouth.Z - Feet().Z) / 100 - .7f) / (L * .82f), -.2f, 1.2f); W.Z = FMath::Lerp(W.Z, -2.6, double(Dn)); W.Normalize(); }
	FHitResult H; if (GetWorld()->LineTraceSingleByObjectType(H, Mouth, Mouth + W * L * 100, FCollisionObjectQueryParams(ECC_WorldStatic))) L *= FMath::Min(1.f, H.Time + .04f); const float On = FMath::Min(1.f, K * 9) * FMath::Min(1.f, (1 - K) * 9); { static TWeakObjectPtr<UNiagaraSystem> Ns; if (!Ns.IsValid()) Ns = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/RPG-FlameAttackVFX/VFX/Niagara/N_FlameAttack.N_FlameAttack")); if (!Jet.IsValid() && Ns.IsValid() && K < .9f) Jet = UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Ns.Get(), Mouth, W.Rotation(), FVector(b ? 1 : .3f)); if (Jet.IsValid()) { Jet->SetWorldLocationAndRotation(Mouth, W.Rotation()); if (K > .9f && !bAim) { Jet->Deactivate(); Jet = nullptr; } } } auto& Q = S->Pl[Fl]; Q.P = Mouth; Q.Ax = W * L * 110; Q.Wd = b ? 1.05f : .32f; S->ShowPlume(Fl, On); const FVector End = Mouth + W * L * 100;
	if (FMath::FRand() < Dt * (b ? 60 : 24)) Gm->Embers(FMath::Lerp(Mouth, End, FMath::FRand()), 2, b ? .5f : .15f, 3); if (FMath::FRand() < Dt * 12) Gm->Flame(End, b ? 1.2f : .5f); if ((Lt -= Dt) < 0) { Lt = .1f; Gm->Gleam(End - W * 60, b ? 60 : 12, b ? 1300 : 500, .22f); Gm->Gleam(Mouth, b ? 40 : 9, b ? 1000 : 500, .2f); if (--SnN < 0) { SnN = 3; Gm->SoundAt(TEXT("whoosh_heavy"), Mouth, b ? .8f : .35f, .5f, 8); } }
	if (On > .5f) { TArray<AEmFighter*> Bs = { P() }; for (auto* E : Gm->Foes) if (E != this && !E->IsHidden() && !E->D.bFire) Bs.Add(E); for (auto* E : Bs) { if (!E->Alive() || Burnt.Contains(E)) continue; const FVector Pt = E->AEmFighter::Chest(.5f), B0 = Pt - Mouth; const float F = (B0 | W) / 100; if (F < 0 || F > L + .6f || (B0 - W * F * 100).Size() > ((b ? .55f + F * .075f : .3f + F * .08f) + E->Radius) * 100 || !Gm->See(Mouth, Pt) || (bFl && !Gm->See(Wo + FVector(0, 0, 90), Pt))) continue; if (S->Smite(E, D.Dmg * (M.M > 0 ? M.M : .8f), W.GetSafeNormal2D(), Mouth, false, true)) { Burnt.Add(E); E->Push = W.GetSafeNormal2D() * (b ? 7 : 3); } } }
	if (M.Sweep > 0 && b && (Sc -= Dt) < 0) { Sc = .13f; Gm->Circle(End, 1, 2.6f, 2); }
	if (b && (ScT -= Dt) < 0 && H.bBlockingHit && H.ImpactNormal.Z > .7f) /* the stone stays black and glows out */ { ScT = .16f; static TWeakObjectPtr<UMaterialInterface> Mt; if (!Mt.IsValid()) Mt = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RPG-FlameAttackVFX/VFX/Materials/MI_RadialBurnBlack.MI_RadialBurnBlack")); const float Z = Rr(130, 210); if (auto* Dc = Mt.IsValid() ? UGameplayStatics::SpawnDecalAtLocation(this, Mt.Get(), FVector(60, Z, Z), H.ImpactPoint, FRotator(-90, Rr(0, 360), 0), 14) : nullptr) Dc->SetFadeOut(8, 6, false); }
}
// where the breath strikes the ground it runs out over the floor, to the walls, between the legs and along the neck. Her own body and the pillars stand against it: behind those one is safe, beside her throat nobody is
void AEmDrake::Flood(float Dt, float K, const FEmMove& M)
{
	auto* Gm = G(); auto* S = C(); auto* Pl = P(); const FVector Fw = EmDir(Yaw), Ch = G_[GChest]; const float Fz = Feet().Z; if (Fd.IsEmpty()) { Wo = Mouth + Fw * 30; Wo.Z = Fz; Wr = 0; for (int32 I = 0; I < 13; I++) { Fd.Add(S->Flame()); } Gm->SoundAt(TEXT("boss_slam"), Wo, 1, .7f, 10); Gm->Dust(Wo, 16, 1.4f); Gm->Circle(Wo, 7, .8f, 1); Pl->ShakeCam(.7f); }
	Wr = FMath::Min(Wr + Dt * 1500, 2100.f); const FVector O = Wo + FVector(0, 0, 90); const double Back = ((Wo - Ch) | Fw) + 40; const float On = FMath::Min(1.f, K * 12) * FMath::Min(1.f, (1 - K) * 7); static const float An[] = { 0, .36f, -.36f, .74f, -.74f, 1.14f, -1.14f, 1.56f, -1.56f, 2.06f, -2.06f, 2.62f, -2.62f };
	for (int32 I = 0; I < Fd.Num(); I++)
	{
		const FVector W = EmDir(Yaw + An[I]); double L = Wr; if (const double Cs = W | Fw; Cs < -.1) L = FMath::Min(L, Back / -Cs); FHitResult H; if (GetWorld()->LineTraceSingleByObjectType(H, O, O + W * L, FCollisionObjectQueryParams(ECC_WorldStatic))) L = H.Distance + 30; auto& Q = S->Pl[Fd[I]]; Q.P = Wo + FVector(0, 0, 55); Q.Ax = W * FMath::Max(60., L * 1.12); Q.Wd = FMath::Clamp(float(L) / 800, .5f, 1.7f); S->ShowPlume(Fd[I], On * .6f);
		if (FMath::FRand() < Dt * 1.6f) Gm->Flame(Wo + W * L * Rr(.3f, .95f), Rr(.8f, 1.5f));
	}
	if ((Fg -= Dt) < 0) { Fg = .14f; const FVector W = EmDir(Yaw + Rr(-1.4f, 1.4f)); Gm->Gleam(Wo + W * Wr * .5f + FVector(0, 0, 120), 32, 1300, .3f); } if (On < .5f) return;
	TArray<AEmFighter*> Bs = { Pl }; for (auto* E : Gm->Foes) if (E != this && !E->IsHidden() && !E->D.bFire) Bs.Add(E); for (auto* E : Bs)
	{
		if (!E->Alive() || Burnt.Contains(E)) continue; const FVector F = E->Feet(), Pt = E->AEmFighter::Chest(.5f); if (FVector::Dist2D(F, Wo) > Wr + E->Radius * 100 || F.Z > Fz + 230 || F.Z < Fz - 120 || ((F - Ch) | Fw) < -40 || !Gm->See(O, Pt)) continue; const FVector Dv = (F - Wo).GetSafeNormal2D(); bool bHit;
		if (E == Pl) { FEmBlow B; B.Dmg = D.Dmg * M.M * FEmData::Get().Diff.Dmg; B.Dir = Dv; B.From = Wo; B.bTrap = B.bFire = B.bKnock = B.bUnblock = true; /* it runs round a shield */ const auto R = Pl->Hurt(B, Pl->Chest()); bHit = R != EEmHit::Dodge && R != EEmHit::None; } else bHit = S->Smite(E, D.Dmg * M.M, Dv, Wo, true, true); if (bHit) { Burnt.Add(E); E->Push = Dv * 8; }
	}
}
void AEmDrake::Douse() { bAim = false; if (auto* S0 = C()) for (int32 I : Fd) { S0->ShowPlume(I, 0); S0->Pl[I].Ax = FVector::ZeroVector; S0->Pl[I].bBusy = false; } Fd.Reset(); if (Jet.IsValid()) Jet->Deactivate(); Jet = nullptr; if (Fl < 0) return; if (auto* S = C()) { S->ShowPlume(Fl, 0); S->Pl[Fl].Ax = FVector::ZeroVector; S->Pl[Fl].bBusy = false; } Fl = -1; }
// from above she draws two or three lines of fire over the floor; each is seen as a band of light first
void AEmDrake::Rake(float Dt)
{
	if (!Rk.bOn) return; auto* Gm = G(); auto* S = C(); Rk.T += Dt; if (Rk.T < 0 || !S) return; const float K = Rk.T / .5f; if (K >= 1) { Rk.bOn = false; Douse(); return; } const int32 I = FMath::Min(Rk.L.Num() - 1, int32(Rk.L.Num() * K)); if (I < 0) return; const FVector W = Rk.L[I]; AimPt = W; bAim = true; FEmMove M; M.Len = 30; M.M = 0; Burnt.Add(P()); Breathe(Dt, .5f, M); bAim = true; for (int32 J = Rk.I; J <= I; J++) { Gm->Flame(Rk.L[J], 1.3f); Gm->Embers(Rk.L[J], 8, .6f, 4); Gm->Gleam(Rk.L[J] + FVector(0, 0, 100), 30, 900, .5f); } Rk.I = I + 1;
	for (auto* E : S->Near(W, 2.6f)) if (E != this && !Rk.Hit.Contains(E)) { bool b = false; for (int32 J = FMath::Max(0, I - 1); J <= I; J++) b |= FVector::Dist2D(E->GetActorLocation(), Rk.L[J]) < 135 + E->Radius * 100; if (b && Gm->See(Mouth, E->AEmFighter::Chest(.7f)) && S->Smite(E, D.Dmg * .85f, (E->GetActorLocation() - W).GetSafeNormal2D(), W, true, true)) Rk.Hit.Add(E); }
}
void AEmDrake::Event(const FEmEvent& E)
{
	auto* Gm = G(); auto* Pl = P(); const FName W = E.What; const float R = E.R; const FVector F = Feet();
	if (W == "thud") { Gm->Dust(F, 34, R * .5f); Gm->Circle(F, R * 1.2f, .7f, 1); Gm->Sound(TEXT("boss_slam"), this, 1.3f, .8f); Pl->ShakeCam(1); AreaHit(F, R, D.Dmg * .7f, true); return; }
	if (W == "paw") { FVector Q = G_[Side > 0 ? GHr : GHl]; Q.Z = F.Z; Gm->Dust(Q, 18, R * .4f); Gm->Circle(Q, R * .85f, 4, 2); Gm->SoundAt(TEXT("boss_slam"), Q, 1, 1.05f, 6); Pl->ShakeCam(.6f); AreaHit(Q, R, D.Dmg * .6f, false); return; }
	if (W == "howl") { Gm->SoundAt(TEXT("troll_roar"), Mouth, 1.3f, .6f, 14); Gm->SoundAt(TEXT("boss_roar"), Mouth, 1.2f, .75f, 14); Pl->ShakeCam(1); Gm->Circle(F, R * .8f, .9f, 1); if (Dist() < 5) Pl->Push = (Pl->GetActorLocation() - GetActorLocation()).GetSafeNormal2D() * 9; if (Phase > 2) for (int32 I = 0; I < 6; I++) Later.Add({ .3f + I * .42f, [this, I] { if (!Alive()) return; FVector Q = P()->Feet(); if (I % 2) Q += FVector(Rr(-500, 500), Rr(-500, 500), 0); Q.Z = Feet().Z; Pillar(Q, 2, D.Dmg * .55f, 1.05f, true); } }); return; }
	if (W == "wind") { Gm->Sound(TEXT("whoosh_heavy"), this, 1.2f, .45f); for (int32 I = 0; I < 30; I++) { const float A = Yaw + Rr(-.9f, .9f), L = Rr(200, 900); AEmFx::FBit B; B.P = F + EmDir(A) * L + FVector(0, 0, Rr(10, 120)); B.V = EmDir(A) * Rr(800, 1500) + FVector(0, 0, Rr(0, 140)); B.Size = Rr(30, 70); B.Life = Rr(.5f, .9f); B.Drag = 1.4f; B.C = FLinearColor(.2f, .18f, .165f, .25f); Gm->Fx->Add(2, B); } const float L = FVector::Dist2D(Pl->GetActorLocation(), GetActorLocation()) / 100; if (Pl->Alive() && L < R && FMath::Abs(AngleTo(Pl->GetActorLocation())) < 1.15f && Pl->Feet().Z < F.Z + 400 && Gm->See(Head, Pl->AEmFighter::Chest())) { FEmBlow B; B.Dmg = D.Dmg * .22f * FEmData::Get().Diff.Dmg; B.Dir = EmDir(Yaw); B.Src = this; const auto Q = Pl->Hurt(B, Pl->AEmFighter::Chest()); if (Q != EEmHit::Dodge) { Pl->Push = (Pl->GetActorLocation() - GetActorLocation()).GetSafeNormal2D() * (Q == EEmHit::Hit ? 17 : 7); Pl->Vel *= .2f; } } return; }
	if (W == "rake") { const int32 N = Phase > 2 ? 3 : 2; for (int32 I = 0; I < N; I++) Later.Add({ .01f + I * 1.5f, [this] { auto* S = C(); if (!Alive() || State != EEm::Attack || !S) return; const float A = Rr(0, PI); const FVector C0 = P()->Feet(), Md = S->At(0, 0, 0); TArray<FVector> L; for (float Q = -13; Q <= 13; Q += 1.3f) { FVector W0 = C0 + EmDir(A) * Q * 100; W0.Z = Feet().Z + 4; if (FVector::Dist2D(W0, Md) < 1580) L.Add(W0); } if (L.Num() < 2) return; if (FVector::Dist(L[0], GetActorLocation()) > FVector::Dist(L.Last(), GetActorLocation())) Algo::Reverse(L); for (auto& W0 : L) G()->Circle(W0, 1.25f, 1.6f, 0); G()->SoundAt(TEXT("magic_cast"), C0, .9f, .8f); Later.Add({ .53f, [this] { if (Alive() && State == EEm::Attack) Cue(); } }); Rk = FRake(); Rk.L = L; Rk.T = -.95f; Rk.bOn = true; } }); return; }
	Super::Event(E);
}
// ---------------------------------------------------------------- being hit: the head is soft, scales on the tail
EEmHit AEmDrake::Hurt(const FEmBlow& B, const FVector& Pt)
{
	const FName Pa = Part; Part = NAME_None; if (bShade) return EEmHit::None; FEmBlow O = B; O.Dmg *= (Pa == "head" ? 1.35f : Pa == "tail" ? .8f : 1) * (B.bFire ? .7f : 1); if (Pa == "head") O.Poise *= 1.3f; if (B.bPlunge && D.bBoss) { O.Dmg *= 1.25f; O.Poise = D.Poise * .52f; G()->Embers(Pt, 40, .5f, 4); } const auto S = State; const auto R = Super::Hurt(O, Pt); if (R == EEmHit::Hit) { const float Kk = (D.bBoss ? 1 : 1.6f) * (B.bHeavy || B.bPlunge ? 1.7f : 1) * (Pa == "head" ? 1.5f : Pa == "tail" ? .4f : 1); FlVy += FMath::Sin(EmWrap(EmYawOf(B.Dir) - Yaw)) * 2.4f * Kk; FlVp += (B.bPlunge ? 2.5f : Rr(-1.2f, .8f)) * Kk; } if (S == EEm::Attack && State != EEm::Attack && Mv && Mv->Wing > 0) Flap(false); return R;
}
void AEmDrake::Parried() { if (Mv && Mv->Part == "tail") return; if (D.bBoss) { Flap(false); ReelBack(); return; } Stun(); }
void AEmDrake::Stun()
{
	Douse(); UpperOff(.2f); bAlt = false; Super::Stun(); Play("guardbreak", .1f); if (!D.bBoss) return; StunT = 5; G()->SoundAt(TEXT("troll_roar"), Head, .8f, .8f, 9); Later.Add({ .75f, [this] { if (State != EEm::Stun) return; G()->SoundAt(TEXT("boss_slam"), Head, 1); FVector W = Mouth; W.Z = Feet().Z; G()->Dust(W, 18, 1.2f); P()->ShakeCam(.6f); } });
}
void AEmDrake::Rage()
{
	if (!Alive()) return; Douse(); bAlt = false; RoarMv = FEmMove(); RoarMv.Index = 98; RoarMv.K = "roar"; RoarMv.Tr = .8f; RoarMv.Wing = 1.2f; RoarMv.Rest = .4f; RoarMv.M = 0; FEmEvent E; E.T = 1.1f; E.What = "howl"; E.R = 14; RoarMv.Ev.Add(E); BeginMove(&RoarMv); Poise = D.Poise; UE_LOG(LogTemp, Display, TEXT("EMBER %s is enraged, phase %d"), *D.Name, Phase);
}
void AEmDrake::Intro(float Du, bool bSeen) { Set(EEm::Intro); Aware = 1; Play("wake", .1f, bSeen ? 2.4f : 1); Later.Add({ Du * .42f, [this, bSeen] { if (State != EEm::Intro) return; Play("roar", .2f, bSeen ? 1.6f : .95f); Flap(true, 1.1f); G()->SoundAt(TEXT("boss_roar"), Mouth, 1.2f, .7f, 14); P()->ShakeCam(.8f); } }); Later.Add({ Du, [this] { Flap(false); } }); }
void AEmDrake::Die(const FEmBlow& B)
{
	Douse(); bAlt = false; if (!D.bBoss) { Super::Die(B); return; } Hp = 0; UpperOff(.3f); Set(EEm::Dead); GlowK = 0; Play("hit2", .2f, .8f); G()->SoundAt(TEXT("boss_roar"), Head, 1.1f, .5f, 12); G()->Killed(this);
}

// ---------------------------------------------------------------- she goes back to the empty cradle and lies down there
static const FVector Lie(5.1, -3.5, PI + .6); // far enough from the pillar for both wings to come down beside her
void AEmCradle::Lay(AEmFoe* E, float Dt)
{
	if (E->St < 1.6f) return; auto* D = CastChecked<AEmDrake>(E); FVector To = At(Lie.X, 0, Lie.Y) - E->GetActorLocation(); To.Z = 0; const float L = To.Size(); const FName N = L > 15 || FMath::Abs(EmWrap(Lie.Z - E->Yaw)) > .25f ? "walk" : "rest"; if (E->Cur != N) E->Play(N, .6f, N == "walk" ? .36f : 1); if (L > 15) E->SetActorLocation(E->GetActorLocation() + To / L * FMath::Min(L, Dt * 150)); const float A = EmWrap(Lie.Z - E->Yaw); E->Yaw = EmWrap(E->Yaw + A * FMath::Min(1.f, Dt * .9f)); E->Home = E->GetActorLocation(); if (L <= 15 && FMath::Abs(A) < .06f && E->Cur == "rest" && E->T > 2.6f) D->bBedded = true;
}
// ---------------------------------------------------------------- above the bridge she rises, breathes along it, sinks again. Only while the lava stands just below
void AEmCradle::Shades(float Dt)
{
	auto* Gm = G(); auto* Pr = P(); const bool bWant = Sunk() == 1 && !Gm->Beaten.Contains(TEXT("askara")); if (!bWant) { if (Shade.IsValid()) { Shade->Douse(); Shade->Destroy(); } Shade = nullptr; return; }
	if (!Shade.IsValid()) { FActorSpawnParameters S; S.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn; auto* E = GetWorld()->SpawnActor<AEmDrake>(At(0, 6, -11.4), FRotator::ZeroRotator, S); FEmSpawn Q; Q.Type = TEXT("askara"); E->Begin(Q, At(0, 6, -11.4)); E->bShade = E->bLit = true; E->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision); E->SetActorHiddenInGame(true); Shade = E; ShS = 0; ShT = 3; }
	auto* E = Shade.Get(); const FVector L = Here(Pr->Feet()); const bool b = FMath::Abs(L.Y - 18) < 1.6 && FVector2D(L.X, L.Z).Size() < 15.6 && FMath::Abs(L.Z) < 7; ShT -= Dt; const double Lo = EmLV[1] - 9, Hi = EmLV[1] - 2.3;
	if (ShS == 0) { if (b && ShT <= 0 && Gm->bPlay && Pr->Alive()) { ShS = 1; ShT = 2.4f; ShX = Cl(L.X, -7, 7); E->Yaw = 0; E->Side = L.X > 0 ? 1 : -1; E->SetActorHiddenInGame(false); E->Play("spit", 0, .001f); E->Flap(false); E->Burnt.Reset(); PlaySnd(TEXT("stone_crumble"), At(ShX, EmLV[1], -8), 1, .45f, 12); Pr->ShakeCam(.35f); bShCue = false; } else return; }
	const float Kk = ShS == 1 ? 1 - ShT / 2.4f : ShS == 3 ? ShT / 1.8f : 1, S = Kk * Kk * (3 - 2 * Kk); E->SetActorLocation(At(ShX, Lo + (Hi - Lo) * S, -11.4) + FVector(0, 0, 90)); if (ShS != 3) E->Aim(Dt); if (FMath::FRand() < Dt * (Kk < .98f ? 30 : 5)) Spit(At(ShX + Rr(-2.5f, 2.5f), EmLV[1] + .05, -9 + Rr(-2.5f, 2)), 2);
	if (ShS == 1) { E->T = .6f + .3f * Kk; if (ShT <= .42f && !bShCue) { bShCue = true; Gm->Glint(E->Mouth); PlaySnd(TEXT("troll_roar"), E->Head, 1.1f, .6f, 12); } if (ShT <= 0) { ShS = 2; ShT = 2.2f; } }
	else if (ShS == 2)
	{
		E->T = 1.4f; const float F = 1 - ShT / 2.2f, Dir = E->Side; const double X = Dir * (11 - F * 22); E->AimPt = At(X, 18.5, .9); E->bAim = true; E->Dr.Hy = Cl(EmWrap(EmYawOf(E->AimPt - E->GetActorLocation()) - E->Yaw), -1.35f, 1.35f); FEmMove M; M.Len = 26; M.M = 0; for (auto* O : Bodies(At(X, 18, 0), 9)) E->Burnt.Add(O); E->Breathe(Dt, .5f, M); if (FMath::FRand() < Dt * 14) Gm->Flame(At(X, 18.1, Rr(-1.4f, 1.4f)), .8f);
		const auto Br = J->GetObjectField(TEXT("BRIDGE")); const double Bz = Br->GetNumberField(TEXT("z")), R = Br->GetNumberField(TEXT("r")); const auto Ps = Nums(Br, TEXT("posts")); for (auto* O : Bodies(At(X, 18, 0), 2.6f)) { const FVector Q = Here(O->Feet()); if (ShHit.Contains(O) || FMath::Abs(Q.Z) > 2.6 || FMath::Abs(Q.X - X) > 1 + O->Radius) continue; const double Mz = FMath::Max(3., FMath::Abs(Here(E->Mouth).Z)); if (Q.Z > Bz && Ps.ContainsByPredicate([&](double Px) { return FMath::Abs(Q.X - Px - (Q.Z - Bz) * (X - ShX) / Mz * .6) < R + .22; })) continue; if (HurtBy(O, 130, FVector(0, 1, 0), E->Mouth, false, true)) { ShHit.Add(O); O->Push = FVector(Dir * -2, 9, 0); } }
		if (ShT <= 0) { E->Douse(); E->bAim = false; ShS = 3; ShT = 1.8f; ShHit.Reset(); }
	}
	else { E->T = 2.3f; if (ShT <= 0) { ShS = 0; ShT = 7; E->SetActorHiddenInGame(true); } } E->Pose(Dt); E->Glow(FLinearColor(1, .38f, .08f), .15f + .5f * (ShS == 2 ? 1 : ShS == 1 ? Kk : 0));
}
// as one sees her once it is over
void AEmCradle::Bed(bool bCold)
{
	if (Quiet.IsValid()) Quiet->Destroy(); FActorSpawnParameters S; S.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn; auto* E = GetWorld()->SpawnActor<AEmDrake>(At(Lie.X, -3, Lie.Y), FRotator::ZeroRotator, S); FEmSpawn Q; Q.Type = TEXT("askara"); Q.Yaw = Lie.Z; E->Begin(Q, At(Lie.X, -3, Lie.Y)); E->Hp = 0; E->Set(EEm::Dead); E->bBedded = true; E->Play("rest", 0, 1, 9); if (E->Base.Num()) E->Base.Last().T = Rr(0, 4); if (bCold) { E->Dye(FLinearColor(.2f, .19f, .19f)); E->SlowK = 0; E->Nap = 1; } Quiet = E;
}
void AEmDrake::Pierce() const
{
#if WITH_EDITOR
	auto* M = GetMesh(); const auto* Rd = M->GetSkeletalMeshRenderData(); if (!Rd || !Rd->LODRenderData.Num()) return; const FSkeletalMeshLODRenderData& L = Rd->LODRenderData[0]; const FSkinWeightVertexBuffer& Sw = *L.GetSkinWeightVertexBuffer(); TArray<FMatrix44f> Mx; M->CacheRefToLocalMatrices(Mx); TArray<FVector3f> X; USkinnedMeshComponent::ComputeSkinnedPositions(M, X, Mx, L, Sw); TArray<uint8> Kd; Kd.SetNumZeroed(X.Num()); const auto& Rs = M->GetSkeletalMeshAsset()->GetRefSkeleton();
	for (const auto& Sc_ : L.RenderSections) for (uint32 I = Sc_.BaseVertexIndex; I < Sc_.BaseVertexIndex + Sc_.NumVertices; I++) { float W = 0, G = 0; for (int32 J = 0; J < Sc_.MaxBoneInfluences; J++) { const float V = Sw.GetBoneWeight(I, J) / 65535.f; if (V <= 0) continue; const FString N = Rs.GetBoneName(Sc_.BoneMap[Sw.GetBoneIndex(I, J)]).ToString(); if (N.Contains(TEXT("WING"))) W += V; else for (const TCHAR* Q : { TEXT("UpperArm"), TEXT("Forearm"), TEXT("Hand"), TEXT("Finger"), TEXT("Thigh"), TEXT("Calf"), TEXT("HorseLink"), TEXT("Foot"), TEXT("Toe") }) if (N.Contains(Q)) { G += V; break; } } Kd[I] = W > .95f ? 1 : G > .6f && W <= 0 ? 2 : 0; }
	TArray<uint32> Ix; L.MultiSizeIndexContainer.GetIndexBuffer(Ix); struct FT { FVector P[3]; FBox Bx; }; TArray<FT> A, B; for (int32 I = 0; I + 2 < Ix.Num(); I += 3) { const uint8 Q = Kd[Ix[I]]; if (!Q || Q != Kd[Ix[I + 1]] || Q != Kd[Ix[I + 2]]) continue; FT Tq; Tq.Bx.Init(); for (int32 J = 0; J < 3; J++) Tq.Bx += Tq.P[J] = FVector(X[Ix[I + J]]); (Q == 1 ? A : B).Add(Tq); }
	auto Cut = [](const FT& P, const FT& Q) { FVector H, N; for (int32 J = 0; J < 3; J++) if (FMath::SegmentTriangleIntersection(P.P[J], P.P[(J + 1) % 3], Q.P[0], Q.P[1], Q.P[2], H, N)) return true; return false; }; int32 N = 0; double Ar = 0, All = 0; for (const FT& Tr : A) { const double S_ = ((Tr.P[1] - Tr.P[0]) ^ (Tr.P[2] - Tr.P[0])).Size() / 2; All += S_; for (const FT& Q : B) if (Tr.Bx.Intersect(Q.Bx) && (Cut(Tr, Q) || Cut(Q, Tr))) { N++; Ar += S_; break; } }
	UE_LOG(LogTemp, Display, TEXT("EMBER pierce: %d of %d wing triangles go through a leg (%d leg triangles), %.1f %% of the skin"), N, A.Num(), B.Num(), All > 0 ? Ar / All * 100 : 0);
#endif
}
