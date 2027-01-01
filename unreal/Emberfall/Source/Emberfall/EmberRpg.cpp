// What lies between the fights: resting, growing, forging, trading, talk, chests, the way of the story, the walls of fire, and the place names with their sounds.
#include "EmberGameMode.h"
#include "EmberFx.h"
#include "EmberDeep.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"

static FString Fmt(double V) { return FText::AsNumber(FMath::RoundToInt(V)).ToString(); }
static FString Jo(const FString& S, const TCHAR* With, const TCHAR* Without) { if (S.IsEmpty()) return S; const int32 C = S[S.Len() - 1]; return S + (C >= 0xAC00 && C <= 0xD7A3 && (C - 0xAC00) % 28 ? With : Without); }
static const TPair<FName, const TCHAR*> ATTR[] = { { TEXT("vig"), TEXT("생명력") }, { TEXT("end"), TEXT("지구력") }, { TEXT("str"), TEXT("근력") }, { TEXT("fai"), TEXT("신앙") } };
static const TCHAR* ATTRS[] = { TEXT("최대 체력"), TEXT("최대 스태미나"), TEXT("무기 공격력"), TEXT("기적과 집중력") };

// ---------------------------------------------------------------- the ones who only stand there
void AEmFolk::Begin(FName Char, const FVector& At, float InYaw, float Scale, FName C) { const FString N = Char.ToString(), P = FString::Printf(TEXT("/Game/Emberfall/Chars/%s/%s/SkeletalMeshes/%s"), *N, *N, *N); Setup(Char, P + TEXT(".") + N, P, .4f, Scale); SetActorLocation(At + FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 2)); Yaw = Home = InYaw; Play(C, 0, 1, 0, 1); /* over and over, whatever the clip says of itself */ }
void AEmFolk::Tick(float Dt)
{
	if (!Meta || (bStill && T > 0 && GetGameTimeSinceCreation() > 1)) return; if (bStill) { Super::Tick(Dt); return; } if (bFly) { const float A = GetWorld()->GetTimeSeconds() * .11f; SetActorLocation(EmAt(84 + FMath::Cos(A) * 58, 74 + FMath::Sin(A * 2.3f) * 7, -74 + FMath::Sin(A) * 46)); Yaw = FMath::Atan2(-FMath::Sin(A) * 58, FMath::Cos(A) * 46); Super::Tick(Dt); SetActorRotation(FRotator(0, 90 - FMath::RadiansToDegrees(Yaw), 16)); return; }
	if (!bFly && G() && G()->Player) { const bool bNear = Flat(G()->Player) < 5; Turn(bNear ? EmYawOf(G()->Player->GetActorLocation() - GetActorLocation()) : Home, bNear ? 2.2f : 1, Dt); } Super::Tick(Dt); if (!bFly) Locomote(Dt, FVector::ZeroVector, false);
}

// Sister Adel has no clips, only a head and two eyes that turn (tools/nun.py). Who comes near is followed by the eyes first, then the head; where the neck does not reach she turns round
void AEmGameMode::GazeTick(float Raw)
{
	if (!Nun || Deep) return; auto& Z = Gaze; const FVector At = Nun->GetComponentLocation(), To = Player->GetMesh()->GetBoneLocation(TEXT("head")) + FVector(0, 0, 9); const float Far = FVector::Dist2D(At, To); if (Far > 4000) return; const bool bNear = Player->Alive() && Far < 600;
	const float Want = bNear ? EmYawOf(To - At) : Z.Home, Off = EmWrap(Want - Z.Yaw); if (FMath::Abs(Off) > (bNear ? .7f : .02f)) Z.bTurn = true; else if (FMath::Abs(Off) < .06f) Z.bTurn = false; if (Z.bTurn) Z.Yaw = EmWrap(Z.Yaw + FMath::Clamp(Off * EmDamp(3, Raw), -1.5f * Raw, 1.5f * Raw));
	Nun->SetWorldRotation(FRotator(0, -FMath::RadiansToDegrees(Z.Yaw), 0));
	// in her own space she faces +Y; the eyes of the scan are painted askance, Look is where each of them points as it was made
	static const FVector Look[2] = { FVector(.340, .921, -.191).GetSafeNormal(), FVector(.346, .916, -.204).GetSafeNormal() }; auto Way = [](const FVector& D) { return FVector2f(FMath::Atan2(D.X, D.Y), FMath::Atan2(D.Z, D.Size2D())); };
	const FVector Mid = (Z.Eye[0].GetLocation() + Z.Eye[1].GetLocation()) / 2; const FVector2f A = bNear ? Way(Nun->GetComponentTransform().InverseTransformPosition(To) - Mid) : FVector2f::ZeroVector; Z.HeadA += (FMath::Clamp(A.X, -.8f, .8f) - Z.HeadA) * EmDamp(4, Raw); Z.HeadP += (FMath::Clamp(A.Y, -.3f, .3f) - Z.HeadP) * EmDamp(4, Raw);
	const FQuat H = FQuat(FVector::UpVector, -Z.HeadA) * FQuat(FVector::ForwardVector, Z.HeadP); FTransform T = Z.Head; T.SetRotation(H * T.GetRotation()); Nun->SetBoneTransformByName("head", T, EBoneSpaces::ComponentSpace);
	for (int32 I = 0; I < 2; I++)
	{
		const FVector O = Z.Head.GetLocation() + H.RotateVector(Z.Eye[I].GetLocation() - Z.Head.GetLocation()); if (!I) { const FVector2f E = bNear ? Way(H.UnrotateVector(Nun->GetComponentTransform().InverseTransformPosition(To) - (Z.Head.GetLocation() + H.RotateVector(Mid - Z.Head.GetLocation())))) : FVector2f::ZeroVector; Z.EyeA += (FMath::Clamp(E.X, -.36f, .36f) - Z.EyeA) * EmDamp(16, Raw); Z.EyeP += (FMath::Clamp(E.Y, -.22f, .2f) - Z.EyeP) * EmDamp(16, Raw); }
		const FVector D(FMath::Sin(Z.EyeA) * FMath::Cos(Z.EyeP), FMath::Cos(Z.EyeA) * FMath::Cos(Z.EyeP), FMath::Sin(Z.EyeP)); Nun->SetBoneTransformByName(I ? "eye_l" : "eye_r", FTransform(H * FQuat::FindBetweenNormals(Look[I], D) * Z.Eye[I].GetRotation(), O, Z.Eye[I].GetScale3D()), EBoneSpaces::ComponentSpace);
	}
	static const bool bLog = FString(FCommandLine::Get()).Contains(TEXT("-EmGaze")); static float Lt = 0; if (bLog && (Lt += Raw) > .5f) { Lt = 0; const FVector D = Nun->GetComponentTransform().TransformVectorNoScale(H.RotateVector(FVector(FMath::Sin(Z.EyeA) * FMath::Cos(Z.EyeP), FMath::Cos(Z.EyeA) * FMath::Cos(Z.EyeP), FMath::Sin(Z.EyeP)))); const FVector E = Nun->GetComponentTransform().TransformPosition(Z.Head.GetLocation() + H.RotateVector(Mid - Z.Head.GetLocation())); UE_LOG(LogTemp, Display, TEXT("EMBER gaze misses him by %.1f degrees; body %.0f head %.0f eyes %.0f, %.1f m, near %d"), FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(D | (To - E).GetSafeNormal(), -1., 1.))), FMath::RadiansToDegrees(Z.Yaw), FMath::RadiansToDegrees(Z.HeadA), FMath::RadiansToDegrees(Z.EyeA), Far / 100, bNear); }
}

// ---------------------------------------------------------------- places
FName AEmGameMode::AreaOf(const FVector& P) const
{
	if (Deep) return Deep->AreaId(P); const float X = P.X / 100, Z = P.Y / 100; if (X > -1.4f && X < 37.4f && Z > -6.4f && Z < 32.4f) return "clois"; if (X > 42 && Z > -12 && Z < 46) return "grave"; if (X > 60 && Z <= -12) return "keep"; if (X > -62 && X < 48 && Z < -10) return "abbey"; if (X < -24 && Z > 0 && Z < 32) return "hub"; return Z > 104 ? "beach" : Z > 70 ? "climb" : "moor";
}
int32 AEmGameMode::AddChest(const FVector& At, float Yw, FEmChest Q)
{
	auto* Root = Fx->GetRootComponent(); Q.P = At; Q.P.Z = Floor(Q.P + FVector(0, 0, 30)); if (!Q.Flag.IsNone()) Q.bOpen = Rec.F.FindRef(Q.Flag) > 0;
 auto* G = NewObject<USceneComponent>(Fx.Get()); G->SetupAttachment(Root); G->RegisterComponent(); G->SetWorldLocationAndRotation(Q.P, FRotator(0, -FMath::RadiansToDegrees(Yw), 0)); G->SetWorldScale3D(FVector(1.15f)); auto* Lid = NewObject<USceneComponent>(Fx.Get()); Lid->SetupAttachment(G); Lid->RegisterComponent(); FVector Piv = FVector::ZeroVector;
		for (const TCHAR* N : { TEXT("lid"), TEXT("lock"), TEXT("bottom"), TEXT("handle_left"), TEXT("handle_right") }) { const FString K = FString::Printf(TEXT("treasure_chest_%s_L0"), N); auto* M = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Emberfall/Props/chest/chest/StaticMeshes/%s.%s"), *K, *K)); if (!M) continue; const bool bLid = N[0] == 'l'; if (N == FString(TEXT("lid"))) { const FBox B = M->GetBoundingBox(); Piv = FVector(0, B.Min.Y, B.Min.Z); Lid->SetRelativeLocation(Piv); } auto* C = NewObject<UStaticMeshComponent>(Fx.Get()); C->SetupAttachment(bLid ? Lid : G); C->SetStaticMesh(M); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->RegisterComponent(); if (bLid) C->SetRelativeLocation(-Piv); }
		auto* B = NewObject<UBoxComponent>(Fx.Get()); B->SetupAttachment(G); B->SetBoxExtent(FVector(48, 27, 34)); B->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics); B->SetCollisionObjectType(ECC_WorldDynamic); B->SetCollisionResponseToAllChannels(ECR_Ignore); B->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block); B->CanCharacterStepUpOn = ECB_No; B->RegisterComponent(); B->SetRelativeLocation(FVector(0, 0, 34)); Q.Lid = Lid; Q.Root = G; Chests.Add(Q); { auto* L = NewObject<UPointLightComponent>(Fx.Get()); L->SetupAttachment(Root); L->RegisterComponent(); L->SetWorldLocation(Q.P + FVector(0, 0, 130) + EmDir(Yw) * 70); L->SetLightColor(FLinearColor(1, .62f, .30f)); L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(4); L->SetAttenuationRadius(520); L->SetCastShadows(false); } // so that it is found in the dark
	return Chests.Num() - 1;
}
void AEmGameMode::SetPlaces()
{
	const auto& D = FEmData::Get(); auto* Root = Fx->GetRootComponent(); FActorSpawnParameters S; S.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	auto Post = [&](const FVector& P, float R, float H) { auto* C = NewObject<UCapsuleComponent>(Fx.Get()); C->SetupAttachment(Root); C->InitCapsuleSize(R, H); C->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics); C->SetCollisionObjectType(ECC_WorldDynamic); C->SetCollisionResponseToAllChannels(ECR_Ignore); C->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block); C->CanCharacterStepUpOn = ECB_No; C->RegisterComponent(); C->SetWorldLocation(P + FVector(0, 0, H)); };
	{ const FVector P = Ground(-38.2f, 14.7f); if (auto* M = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Emberfall/Chars/nun/nun/SkeletalMeshes/nun.nun"))) { auto* C = NewObject<UPoseableMeshComponent>(Fx.Get()); C->SetupAttachment(Root); C->SetSkinnedAssetAndUpdate(M); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->RegisterComponent(); C->SetWorldLocationAndRotation(P, FRotator(0, -FMath::RadiansToDegrees(Gaze.Yaw), 0)); Nun = C; Gaze.Head = C->GetBoneTransformByName("head", EBoneSpaces::ComponentSpace); Gaze.Eye[0] = C->GetBoneTransformByName("eye_r", EBoneSpaces::ComponentSpace); Gaze.Eye[1] = C->GetBoneTransformByName("eye_l", EBoneSpaces::ComponentSpace); } else UE_LOG(LogTemp, Error, TEXT("EMBER no nun")); Post(P, 34, 85); Npcs.Add({ "nun", P, 1.42f }); }
	{ const FVector P = Ground(-31.4f, 17); auto* F = GetWorld()->SpawnActor<AEmFolk>(P + FVector(0, 0, 100), FRotator::ZeroRotator, S); F->Begin("paladin", P, -2.4f, .97f, "idle_relax"); F->Equip(true, TEXT("mace")); Folk.Add(F); Post(P, 38, 92); Npcs.Add({ "monk", P, 1.62f }); }
	{ const FVector P = EmAt(142, 74, -74); auto* F = GetWorld()->SpawnActor<AEmFolk>(P, FRotator::ZeroRotator, S); F->Begin("dragon", P, 0, 1, "fly"); F->bFly = true; F->SetActorEnableCollision(false); F->GetCharacterMovement()->DisableMovement(); Folk.Add(F); } // circles the far keep
	for (int32 I = 0; I < D.ChestAt.Num() && I < D.Gifts.Num(); I++) { FEmChest Q; Q.I = I; Q.Gift = D.Gifts[I]; AddChest(FVector(D.ChestAt[I]), D.ChestAt[I].W, Q); }
	// walls of fire around the graveyard and before the choir: narrow curtains that follow the ground
	auto Earth = [&](float X, float Z) { FHitResult H; FCollisionQueryParams Q; const FVector A = EmAt(X, 90, Z); for (int32 I = 0; I < 24 && GetWorld()->LineTraceSingleByObjectType(H, A, FVector(A.X, A.Y, -600), FCollisionObjectQueryParams(ECC_WorldStatic), Q) && H.GetActor(); I++) { if (H.GetActor()->GetClass()->GetName().Contains(TEXT("Landscape"))) return float(H.Location.Z); Q.AddIgnoredActor(H.GetActor()); } return float(Ground(X, Z).Z); };
	auto* Me = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")); auto* Ma = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Emberfall/Mat/M_wall.M_wall")); if (!Me || !Ma) return;
	auto Wall = [&](FName Id, float H, std::initializer_list<FVector4> L) { auto* C = NewObject<UInstancedStaticMeshComponent>(Fx.Get()); C->SetupAttachment(Root); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(false); C->SetStaticMesh(Me); C->SetCanEverAffectNavigation(false); C->RegisterComponent(); auto* M = UMaterialInstanceDynamic::Create(Ma, this); M->SetScalarParameterValue(TEXT("On"), 0); M->SetScalarParameterValue(TEXT("H"), H); C->SetMaterial(0, M);
		for (auto& Q : L) { const FVector2D A(Q.X, Q.Y), B(Q.Z, Q.W), Dn = (B - A).GetSafeNormal(); const float Len = FVector2D::Distance(A, B); const int32 N = FMath::CeilToInt(Len / 2); for (int32 I = 0; I < N; I++) { const FVector2D P = A + Dn * (I + .5f) * Len / N; const float Z = Earth(P.X, P.Y) - 30; C->AddInstance(FTransform(FRotationMatrix::MakeFromXY(FVector(Dn.X, Dn.Y, 0), FVector::UpVector).ToQuat(), FVector(P.X * 100, P.Y * 100, Z + H * 50), FVector(Len / N, H, 1)), true); } } C->SetVisibility(false); Walls.Add({ Id, C, M }); };
	Wall("grave", 5, { FVector4(46, -8, 86, -8), FVector4(46, 33, 86, 33), FVector4(46, -8, 46, 33), FVector4(86, -8, 86, 33) }); Wall("abbey", 8.5f, { FVector4(-55, -22, -9, -22), FVector4(-55, -46, -9, -46), FVector4(-9, -46, -9, -22) });
}
void AEmGameMode::Halt() { bPlay = false; Near = FEmUse(); auto* P = Player.Get(); P->Lock = nullptr; P->bGuard = false; P->Vel = FVector::ZeroVector; }
void AEmGameMode::RpgTick(float Dt)
{
	const float Raw = FMath::Min(.1f, float(FApp::GetDeltaTime())); Rec.Time += Raw; if (Curtain) { Fade = FMath::Min(1.f, Fade + Raw * 2.4f); if (Fade >= 1) Pass(Curtain); } if (Toasts.Num() && ToastT > 2.2f) { ToastS = Toasts[0]; Toasts.RemoveAt(0); ToastT = 0; }
	for (auto& C : Chests) { const float To = C.bOpen ? 1 : 0; if (C.K != To && C.Lid.IsValid()) { C.K = FMath::FInterpConstantTo(C.K, To, Raw, .9f); const float E = C.K * C.K * (3 - 2 * C.K); C.Lid->SetRelativeRotation(FQuat(FVector(1, 0, 0), E * 1.75f)); } }
	const FVector P = Player->GetActorLocation(); const bool bShut = !Fl("veil") && !Fl("stelae"); static const bool bShow = FParse::Param(FCommandLine::Get(), TEXT("EmVeil"));
	for (auto& W : Walls) { const float To = bShow || (bBossOn && BossB && BossB->Area == W.Area) ? 1 : W.Area == TEXT("abbey") && bShut ? .8f : 0; W.K = FMath::FInterpConstantTo(W.K, To, Raw, 1.1f); if (!W.C.IsValid()) continue; W.C->SetVisibility(W.K > 0); if (W.K > 0) W.M->SetScalarParameterValue(TEXT("On"), W.K); }
	if (bShut) if (auto* B = FEmData::Get().Bosses.Find("stelae")) { const float M = 45, X0 = B->X0 * 100 - M, X1 = B->X1 * 100 + M, Z0 = B->Z0 * 100 - M, Z1 = B->Z1 * 100 + M; if (P.X > X0 && P.X < X1 && P.Y > Z0 && P.Y < Z1) { const float D[] = { float(P.X - X0), float(X1 - P.X), float(P.Y - Z0), float(Z1 - P.Y) }; int32 I = 0; for (int32 K = 1; K < 4; K++) if (D[K] < D[I]) I = K; FVector Q = P; (I < 2 ? Q.X : Q.Y) = I == 0 ? X0 : I == 1 ? X1 : I == 2 ? Z0 : Z1; Player->SetActorLocation(Q, true); } }
	static float Slow_ = 0; if ((Slow_ -= Raw) < 0) { Slow_ = .4f; for (auto* E : Foes) { const bool bF = !E->bGone && E->Flat(Player) > 75 && (E->Unaware() || E->State == EEm::Wait); if (bF != E->bFar) { E->bFar = bF; E->SetActorTickEnabled(!bF); E->SetActorHiddenInGame(bF); if (auto* M = E->GetMesh()) M->SetComponentTickEnabled(!bF); E->GetCharacterMovement()->SetComponentTickEnabled(!bF); } } if (!Rec.F.Contains("hubSeen") && Here == TEXT("hub") && bBegun) { Rec.F.Add("hubSeen", 1); Quest(); } }
	GazeTick(Raw); if (Scr == EScr::Talk) TalkTick(Raw);
}

// ---------------------------------------------------------------- what is given
void AEmGameMode::Learn(FName Sp) { if (Rec.Spells.Contains(Sp)) return; Rec.Spells.Add(Sp); const bool bN = Sp == TEXT("nova"); Toasts.Add(FString(bN ? TEXT("기적 ‘성광 폭발’을 깨달았다   ") : TEXT("기적 ‘무기 축성’을 깨달았다   ")) + (bN ? Player->PadOr(TEXT("[2]"), TEXT("[십자 위]")) : Player->PadOr(TEXT("[3]"), TEXT("[십자 오른쪽]")))); }
void AEmGameMode::Give(FName Kind, FName Id, int32 N)
{
	const auto& D = FEmData::Get(); FString Na; if (Kind == TEXT("weapon")) { if (!D.Weapons.Contains(Id)) return; if (Player->Owned.Contains(Id)) { Player->Souls += 600; return; } const auto& W = D.Weapons[Id]; const auto& Old = D.Weapons[Player->Weapon]; if (W.bHeavy == Old.bHeavy && W.Dmg > Old.Dmg * (1 + Rec.Up.FindRef(Player->Weapon) * .11f)) Player->Wield(Id); else Player->Owned.Add(Id); Na = W.Name; }
	else if (Kind == TEXT("talisman")) { const auto* T = D.Talismans.Find(Id); if (!T) return; Rec.Talismans.AddUnique(Id); if (Rec.Talisman == TEXT("none")) Rec.Talisman = Id; Na = T->Name; }
	else { Rec.Inv.FindOrAdd(Kind) += N; Na = D.Items.FindRef(Kind); if (N > 1) Na += FString::Printf(TEXT(" ×%d"), N); }
	Toasts.Add(Jo(Na, TEXT("을 얻었다"), TEXT("를 얻었다")) + (Kind == TEXT("weapon") ? TEXT("   ") + Player->PadOr(TEXT("[X]"), TEXT("[십자 아래]")) + TEXT(" 무기 바꾸기") : FString())); if (ToastT > 1.6f) ToastT = 9; Sound(TEXT("pickup"), nullptr, .7f); UE_LOG(LogTemp, Display, TEXT("EMBER given: %s"), *Na); Quest(); Store();
}
void AEmGameMode::OpenChest(int32 I) { auto& C = Chests[I]; if (C.Do) { auto F = C.Do; F(); return; } C.bOpen = true; if (C.Flag.IsNone()) Rec.Chests.Add(C.I); else Rec.F.Add(C.Flag, 1); Sound(TEXT("chest_open"), nullptr, .8f); auto* P = Player.Get(); P->Face(C.P, 99, 1); P->Lock = nullptr; P->Set(EEm::Interact); P->Play("chest", .2f); const FVector At = C.P; const FEmGift G = C.Gift; Later.Add({ 1.f, [this, At, G] { Embers(At + FVector(0, 0, 50), 24, .3f, 1.2f); if (!G.Kind.IsNone()) Give(G.Kind, G.Id, G.N); if (G.Souls) Player->Souls += G.Souls; Store(); } }); }

// ---------------------------------------------------------------- the way of the story
void AEmGameMode::Quest(bool bQuiet)
{
	const auto& D = FEmData::Get(); auto& Q = Rec.Quests; bool bNew = false; auto Say_ = [&](const TCHAR* A, FName N) { bNew = true; if (!bQuiet) { Toasts.Add(FString(A) + TEXT(" — ") + D.Quests[N].Name); } };
	auto Done = [&](FName N) { if (!Rec.Done.Contains(N)) { Rec.Done.Add(N); Q.Remove(N); Say_(TEXT("여정을 마쳤다"), N); if (!bQuiet) Sound(TEXT("quest_done"), nullptr, .5f); } }; auto Start = [&](FName N) { if (!Q.Contains(N) && !Rec.Done.Contains(N)) { Q.Add(N, 0); Say_(TEXT("새 여정"), N); if (!bQuiet) Sound(TEXT("quest_new"), nullptr, .5f); } };
	if (!Q.Num() && !Rec.Done.Num()) Q.Add("main1", 0); const bool A = Rec.Inv.FindRef("emberA") > 0, B = Rec.Inv.FindRef("emberB") > 0; const auto* Gate = Fires.FindByPredicate([](const FEmFire& F) { return F.Id == TEXT("gate"); });
	if (Q.Contains("main1")) { Q["main1"] = Fl("hubSeen") || (Gate && Gate->bLit) ? 1 : 0; if (Fl("nun")) { Done("main1"); Start("main2"); } } if (Q.Contains("main2") && A && B) { Done("main2"); Start("main3"); } if (Q.Contains("main3")) { Q["main3"] = Fl("veil") ? 2 : 0; if (Fl("stelae")) Done("main3"); } if (Fl("monk")) Start("side1");
	if (Fl("stelae") && Fl("ended")) Start("main4"); if (Q.Contains("main4")) { Q["main4"] = Fl("odran") ? 3 : Fl("b.fall") ? 2 : Fl("b.seen") ? 1 : 0; if (Fl("nun5")) Done("main4"); } if (Fl("odran")) Start("main5"); if (Q.Contains("main5")) { Q["main5"] = Fl("c.ember") ? 4 : Fl("askara") ? 3 : Fl("c.w3") ? 2 : Fl("c.seen") ? 1 : 0; if (Fl("nun6")) Done("main5"); }
	if (Fl("c.ember") && Fl("nun6")) Start("main6"); if (Q.Contains("main6")) { Q["main6"] = Fl("captain") ? 4 : Fl("s.w3") ? 3 : Fl("rowen") ? 2 : Fl("s.seen") ? 1 : 0; if (Fl("nun7")) Done("main6"); }
	auto Go = [&](const FString& T, float X, float Z) { GoalText = T; GoalAt = EmAt(X, 0, Z); bGoal = true; }; auto St = [&](FName N, int32 I) { return D.Quests[N].Steps[I]; }; GoalText.Reset(); bGoal = false;
	if (Q.Contains("main1")) { if (Q["main1"]) Go(St("main1", 1), -36, 12); else Go(St("main1", 0), -3, 62); } else if (Q.Contains("main2")) Go(!A && !B ? FString(TEXT("두 개의 잿불을 되찾는다 (회랑 · 묘지)")) : !A ? St("main2", 0) : St("main2", 1), !A ? 18 : 66, !A ? 13 : 14); else if (Q.Contains("main3")) { if (Fl("veil")) Go(St("main3", 2), -34, -34); else Go(St("main3", 0), -36, 12); }
	else if (Q.Contains("main4") && !(Q["main4"] == 3 && Fl("c.seen"))) { const int32 I = Q["main4"]; if (!I && !Fl("nun4")) Go(TEXT("수녀 아델에게 네 번째 종소리를 묻는다"), -36, 12); else Go(St("main4", I), I == 3 ? -36 : -34, I == 3 ? 12 : -34); } else if (Q.Contains("main5")) { const int32 I = Q["main5"]; Go(St("main5", I), I == 4 ? -36 : -34, I == 4 ? 12 : -34); } else if (Q.Contains("main6")) { const int32 I = Q["main6"]; Go(St("main6", I), I == 4 ? -36 : -47.6f, I == 4 ? 12 : 129.4f); } else if (Fl("stelae")) GoalText = TEXT("고요한 수도원을 거닐어도 좋다");
	if (Deep) bGoal = false; if (bNew) { UE_LOG(LogTemp, Display, TEXT("EMBER story: %s"), *GoalText); if (!bQuiet) Store(); }
}
TArray<FString> AEmGameMode::Journal() const { TArray<FString> L; const auto& D = FEmData::Get(); static const FName Or[] = { "main1", "main2", "main3", "main4", "main5", "main6", "side1" }; for (FName N : Or) if (auto* V = Rec.Quests.Find(N)) { const auto& Q = D.Quests[N]; L.Add(TEXT("#") + Q.Name); for (int32 I = 0; I < Q.Steps.Num(); I++) { const bool bEm = N == TEXT("main2"); const bool bDone = bEm ? Rec.Inv.FindRef(I ? "emberB" : "emberA") > 0 : I < *V; if (bEm || I <= *V) L.Add((bDone ? TEXT("●  ") : TEXT("○  ")) + Q.Steps[I]); } L.Add(FString()); } for (FName N : Or) if (Rec.Done.Contains(N)) L.Add(TEXT("-") + D.Quests[N].Name + TEXT(" — 마쳤다")); return L; }

// ---------------------------------------------------------------- talk
void AEmGameMode::Say(const FString& Name, const TArray<FString>& L, TFunction<void()> Then) { if (!L.Num()) { if (Then) Then(); return; } Talk.Name = Name; Talk.L = L; Talk.I = 0; Talk.T = 0; Talk.Then = MoveTemp(Then); Opened = .12f; Scr = EScr::Talk; Items.Reset(); if (auto* C = Cast<APlayerController>(Player->GetController())) C->SetShowMouseCursor(false); }
void AEmGameMode::Next() { if (!Talk.L.IsValidIndex(Talk.I)) return; if (Talk.T * 30 < Talk.L[Talk.I].Len()) { Talk.T = 99; return; } Sound(TEXT("page"), nullptr, .25f); Talk.I++; Talk.T = 0; if (Talk.I >= Talk.L.Num()) { auto F = MoveTemp(Talk.Then); Talk.Then = nullptr; if (F) F(); else EndTalk(); } }
void AEmGameMode::TalkTick(float Raw) { Talk.T += Raw; if (Opened > 0) { Opened -= Raw; return; } if (Player->bBot) { if (Talk.T > .5f) { Talk.T = 99; Next(); } return; } auto* C = Cast<APlayerController>(Player->GetController()); if (!C) return; if (Tch.bTap || Back(C)) { Next(); return; } for (const FKey& K : { EKeys::E, EKeys::Enter, EKeys::SpaceBar, EKeys::LeftMouseButton, EKeys::Escape, EKeys::Gamepad_FaceButton_Bottom, EKeys::Gamepad_FaceButton_Right }) if (C->WasInputKeyJustPressed(K)) { Next(); return; } }
void AEmGameMode::EndTalk() { bTalkCam = false; Scr = EScr::Play; bPlay = true; Items.Reset(); if (Player->State == EEm::Rest || Player->State == EEm::Free) Player->ToFree(); if (auto* C = Cast<APlayerController>(Player->GetController())) { C->SetInputMode(FInputModeGameOnly()); C->SetShowMouseCursor(false); } Player->Swallow(); Quest(); Store(); }
void AEmGameMode::TalkWith(FName Who)
{
	const auto* N = Npcs.FindByPredicate([&](const FEmNpc& Q) { return Q.Who == Who; }); if (!N) return; Halt(); Player->ToFree(); Player->Face(N->P, 99, 1); const auto& V = FEmData::Get().Voices[Who]; auto L = [&](const TCHAR* K) { return V.L.FindRef(K); }; auto& F = Rec.F;
	{ const FVector R = (Player->GetActorLocation() - N->P).GetSafeNormal2D(), Sd(R.Y, -R.X, 0), Hd = N->P + FVector(0, 0, N->Head * 100); float Bs = -1; static const FVector2D Try[] = { {1.9, .75}, {1.9, -.75}, {1.5, 1.2}, {1.5, -1.2}, {2.3, .2}, {1.1, 1.6}, {1.1, -1.6} }; for (auto& Q : Try) { const FVector C = Hd + (R * Q.X + Sd * Q.Y) * 100 + FVector(0, 0, 10); FHitResult H; const float K = GetWorld()->SweepSingleByObjectType(H, Hd, C, FQuat::Identity, FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionShape::MakeSphere(18)) ? H.Time : 1; if (K > Bs + .02f) { Bs = K; TalkAt = FMath::Lerp(Hd, C, K); TalkTo = Hd - Sd * 20 * FMath::Sign(Q.Y) - FVector(0, 0, 8); } if (K > .98f) break; } bTalkCam = true; }
	if (Who == TEXT("nun")) { Gaze.Yaw = EmYawOf(Player->GetActorLocation() - N->P); Gaze.bTurn = false; Gaze.HeadA = Gaze.EyeA = 0; } /* the picture jumps to her here: nobody sees her turn */
	if (Who == TEXT("monk"))
	{
		if (!Fl("monk")) { auto A = L(TEXT("first")); A.Append(L(TEXT("side"))); F.Add("monk", 1); Say(V.Name, A, [this] { Quest(); Ask(); }); }
		else if (Rec.Quests.Contains("side1") && Rec.Inv.FindRef("stone") >= 3) Say(V.Name, L(TEXT("sidedone")), [this] { Rec.Quests.Remove("side1"); Rec.Done.AddUnique("side1"); int32& U = Rec.Up.FindOrAdd(Player->Weapon); U = FMath::Min(10, U + 1); Sound(TEXT("anvil"), nullptr, .9f); Toasts.Add(FEmData::Get().Weapons[Player->Weapon].Name + FString::Printf(TEXT(" 무료 강화 +%d"), U)); Give("talisman", "ember"); Ask(); });
		else Ask(); return;
	}
	// whoever goes on from the bell straight down to the cradle still hears first what became of Odran
	TArray<FString> A; auto With = [&](const TCHAR* K) { A.Append(L(K)); }; const bool bA = Rec.Inv.FindRef("emberA") > 0, bB = Rec.Inv.FindRef("emberB") > 0; TFunction<void()> Then;
	if (Fl("captain")) { if (Fl("nun7")) With(TEXT("after6")); else { if (!Fl("nun5")) With(TEXT("deep")); if (!Fl("nun6")) With(TEXT("home")); With(TEXT("dawn")); } F.Add("nun5", 1); F.Add("nun6", 1); F.Add("nun7", 1); } else if (Fl("c.ember")) { if (Fl("nun6")) With(TEXT("wait6")); else { if (!Fl("nun5")) With(TEXT("deep")); With(TEXT("home")); With(TEXT("sixth")); } F.Add("nun5", 1); F.Add("nun6", 1); } else if (Fl("odran")) { if (Fl("nun5")) With(TEXT("wait5")); else { With(TEXT("deep")); With(TEXT("fifth")); } F.Add("nun5", 1); }
	else if (Fl("stelae") && Fl("ended")) { With(Fl("nun4") ? TEXT("wait4") : TEXT("fourth")); F.Add("nun4", 1); } else if (Fl("stelae")) With(TEXT("after")); else if (bA && bB) { With(TEXT("both")); if (!Fl("veil")) Then = [this] { Rec.F.Add("veil", 1); Sound(TEXT("gate"), nullptr, .8f); Toasts.Add(TEXT("내진의 불의 장막이 걷혔다")); EndTalk(); }; else A.RemoveAt(0), A.SetNum(FMath::Min(1, A.Num())); }
	else if (!Fl("nun")) { With(TEXT("first")); F.Add("nun", 1); } else if (bA || bB) With(TEXT("one")); else { const auto W = L(TEXT("wait")); int32& K = F.FindOrAdd("nw"); if (W.Num()) A = { W[K++ % W.Num()] }; }
	Say(V.Name, A, MoveTemp(Then));
}
void AEmGameMode::Ask() { OpenPanel(EPage::Ask); }

// ---------------------------------------------------------------- the fire
void AEmGameMode::Rest(int32 I)
{
	auto& F = Fires[I]; Player->Did.Add("use"); LastFire = F.Id; Player->Lock = nullptr; const bool bFirst = !F.bLit; Halt(); Player->Face(F.P, 99, 1); Player->Kneel(); if (bFirst) Light(F, false); const bool bEnd = bFirst && F.Id == TEXT("beach");
	Later.Add({ bFirst ? 2.2f : .5f, [this, bEnd] { if (bEnd) { Player->ToFree(); bPlay = true; Quest(); Store(); return; } Player->Did.Add("rest"); Curtain = [this] { SpawnAll(); Player->Restore(); Quest(); Store(); Sound(TEXT("heal"), nullptr, .4f); OpenPanel(EPage::Shrine); }; } });
}
void AEmGameMode::WarpTo(FName Id) { Bound = Id; Curtain = [this, Id] { LastFire = Id; GoTo(Id); SpawnAll(); ClosePanel(); Player->Place(BesideFire(), 0); Player->CamYaw = PI; Area.Reset(); Store(); UE_LOG(LogTemp, Display, TEXT("EMBER warped to %s (%.0f, %.0f)"), *Id.ToString(), Player->Feet().X / 100, Player->Feet().Y / 100); }; }
void AEmGameMode::ClosePanel() { if (Page == EPage::Ask || Page == EPage::Shop || Page == EPage::Smith) { EndTalk(); return; } Sound(TEXT("ui_close"), nullptr, .4f); EndTalk(); }
void AEmGameMode::OpenPanel(EPage P, int32 Keep)
{
	const auto& D = FEmData::Get(); auto* Pl = Player.Get(); const bool bPause = Scr == EScr::Pause || Scr == EScr::Title; const bool bSame = Page == P && Items.Num(); if (!bPause && Scr != EScr::Panel) { Opened = .12f; if (auto* C = Cast<APlayerController>(Pl->GetController())) { FInputModeGameAndUI M; M.SetHideCursorDuringCapture(false); C->SetInputMode(M); } Sound(TEXT("ui_open"), nullptr, .4f); }
	if (!bPause) Scr = EScr::Panel; Page = P; if (!bSame) { TopRow = 0; if (P == EPage::Level) for (int32& A : Plus) A = 0; } bSure = false; Items.Reset(); Info.Reset(); HeadSub.Reset(); auto Put = [&](const FString& N, const FString& Sub, TFunction<void()> Do, bool bOff = false) -> FEmItem& { FEmItem I; I.N = N; I.Sub = Sub; I.Do = MoveTemp(Do); I.bOff = bOff; Items.Add(MoveTemp(I)); return Items.Last(); }; auto No = [this](const TCHAR* S) { Sound(TEXT("ui_error"), nullptr, .5f); if (S) Toast(S); };
	const FString Leave = TEXT("돌아간다"); switch (P)
	{
	case EPage::Shrine: { Head = D.ShrineNames.FindRef(LastFire); HeadSub = TEXT("불 곁에서 숨을 고른다. 성배가 다시 채워졌다."); const int32 C = Cost(Rec.Level); Put(TEXT("힘을 기른다"), FString::Printf(TEXT("레벨 %d%s"), Rec.Level, Pl->Souls >= C ? TEXT(" · 지금 오를 수 있다") : TEXT("")), [this] { OpenPanel(EPage::Level); }); Put(TEXT("다른 성소로 떠난다"), FString(), [this] { OpenPanel(EPage::Warp); }); Put(TEXT("성배를 나눈다"), FString::Printf(TEXT("%d / %d"), Pl->MaxFlasks, Pl->MaxFpFlasks), [this] { OpenPanel(EPage::Share); }); Put(TEXT("불에서 일어선다"), FString(), [this] { ClosePanel(); }); break; }
	case EPage::Level:
	{
		int32 N = 0; for (int32 A : Plus) N += A; auto Sum = [this](int32 K) { int32 C = 0; for (int32 I = 0; I < K; I++) C += Cost(Rec.Level + I); return C; }; Head = TEXT("힘을 기른다"); HeadSub = FString::Printf(TEXT("레벨 %d%s · 가진 잿불 %s · 다음 비용 %s"), Rec.Level, N ? *FString::Printf(TEXT(" › %d"), Rec.Level + N) : TEXT(""), *Fmt(Pl->Souls - Sum(N)), *Fmt(Cost(Rec.Level + N)));
		for (int32 I = 0; I < 4; I++) { auto& It = Put(ATTR[I].Value, ATTRS[I], nullptr); const int32 V = Rec.Stat(ATTR[I].Key) + Plus[I]; const bool bUp = Plus[I] > 0; It.Text = [V, bUp] { return FString::Printf(TEXT("%d%s"), V, bUp ? TEXT(" ↑") : TEXT("")); }; It.Side = [this, I, N, Sum, No](int32 S) { if (S > 0) { if (Sum(N + 1) > Player->Souls) { No(nullptr); return; } Plus[I]++; } else if (Plus[I]) Plus[I]--; else return; OpenPanel(EPage::Level, I); }; }
		Put(TEXT("결정"), FString(), [this, N, Sum, No] { if (!N) { No(nullptr); return; } Player->Souls -= Sum(N); Rec.Level += N; for (int32 I = 0; I < 4; I++) Rec.Stats.Add(ATTR[I].Key, Rec.Stat(ATTR[I].Key) + Plus[I]); Player->Refit(); Player->Restore(); Player->Did.Add("level"); Sound(TEXT("levelup"), nullptr, .8f); Embers(Player->Chest(), 60, .6f, 2); Store(); UE_LOG(LogTemp, Display, TEXT("EMBER level %d: hp %.0f st %.0f fp %.0f atk %.0f"), Rec.Level, Player->MaxHp, Player->MaxSt(), Player->MaxFp(), Player->Atk(1, true)); OpenPanel(EPage::Shrine); }, !N); Put(Leave, FString(), [this] { OpenPanel(EPage::Shrine); });
		const float Hp0 = Pl->MaxHp, Hp1 = 430 + (Rec.Stat("vig") + Plus[0] - 10) * 26; const float A[] = { Pl->MaxSt(), Pl->MaxFp(), Pl->Atk(1, true) }; auto Was = Rec.Stats; for (int32 I = 0; I < 4; I++) Rec.Stats.Add(ATTR[I].Key, Rec.Stat(ATTR[I].Key) + Plus[I]); const float B[] = { Pl->MaxSt(), Pl->MaxFp(), Pl->Atk(1, true) }; Rec.Stats = Was; auto Rowt = [&](const TCHAR* T, float X, float Y) { Info.Add(FString(T) + TEXT("|") + Fmt(X) + (Y > X + .5f ? TEXT(" › ") + Fmt(Y) : FString())); }; Rowt(TEXT("최대 체력"), Hp0, Hp1); Rowt(TEXT("스태미나"), A[0], B[0]); Rowt(TEXT("집중력"), A[1], B[1]); Rowt(TEXT("공격력"), A[2], B[2]); break;
	}
	case EPage::Warp: Head = TEXT("성소로 떠난다"); HeadSub = TEXT("불씨는 서로를 기억한다."); for (FName N : D.ShrineOrder) if (Fires.ContainsByPredicate([&](const FEmFire& F) { return F.Id == N && F.bLit; })) { const bool bHere = N == LastFire; Put(D.ShrineNames.FindRef(N), bHere ? TEXT("지금 이곳") : TEXT(""), [this, N] { WarpTo(N); }, bHere); } Put(Leave, FString(), [this] { OpenPanel(EPage::Shrine); }); break;
	case EPage::Share: { Head = TEXT("성배를 나눈다"); HeadSub = TEXT("재의 성배는 체력을, 푸른 성배는 집중력을 되돌린다."); auto& It = Put(TEXT("재의 성배"), FString::Printf(TEXT("푸른 성배 %d개"), Pl->MaxFpFlasks), nullptr); const int32 V = Pl->MaxFlasks; It.Text = [V] { return FString::FromInt(V); }; It.Side = [this](int32 S) { auto* Q = Player.Get(); if (S > 0 ? Q->MaxFpFlasks <= 0 : Q->MaxFlasks <= 1) return; Q->MaxFlasks += S; Q->MaxFpFlasks -= S; Q->Restore(); Store(); OpenPanel(EPage::Share); }; Put(Leave, FString(), [this] { OpenPanel(EPage::Shrine); }); break; }
	case EPage::Ask: { Head = D.Voices["monk"].Name; HeadSub = TEXT("무얼 도와줄까?"); Put(TEXT("무기를 벼린다"), FString(), [this] { OpenPanel(EPage::Smith); }); Put(TEXT("물건을 본다"), FString(), [this] { OpenPanel(EPage::Shop); }); Put(TEXT("이야기를 듣는다"), FString(), [this] { const auto& V = FEmData::Get().Voices["monk"]; if (Fl("hakon") && !Fl("mh2")) { Rec.F.Add("mh2", 1); Say(V.Name, V.L.FindRef("master"), nullptr); return; } const auto H = V.L.FindRef("hint"); int32& K = Rec.F.FindOrAdd("mh"); Say(V.Name, { H[K++ % H.Num()] }, nullptr); }); Put(TEXT("떠난다"), FString(), [this] { ClosePanel(); }); break; }
	case EPage::Shop: Head = TEXT("콜롬의 보따리"); HeadSub = TEXT("가진 잿불 ") + Fmt(Pl->Souls); for (int32 I = 0; I < D.Shop.Num(); I++) { const auto& Q = D.Shop[I]; const int32 Left = Q.Stock - Rec.Stock.FindRef(*Q.Id); const bool bT = Q.Id.StartsWith(TEXT("tal:")); Put(Q.Name, Left ? FString::Printf(TEXT("잿불 %s · 남은 수량 %d"), *Fmt(Q.Price), Left) + (bT ? TEXT(" · ") + D.Talismans[*Q.Id.Mid(4)].Desc : FString()) : FString(TEXT("다 팔렸다")), [this, I, Left, No] { const auto& W = FEmData::Get().Shop[I]; if (!Left) { No(nullptr); return; } if (Player->Souls < W.Price) { No(TEXT("잿불이 모자란다")); return; } Player->Souls -= W.Price; Rec.Stock.FindOrAdd(*W.Id)++; Sound(TEXT("coin"), nullptr, .7f); if (W.Id == TEXT("stone")) Give("stone", NAME_None); else if (W.Id == TEXT("flaskup")) { Player->MaxFlasks++; Player->Flasks++; Toast(TEXT("성배가 하나 늘었다")); } else Give("talisman", *W.Id.Mid(4)); Store(); OpenPanel(EPage::Shop, I); }, !Left); } Put(TEXT("떠난다"), FString(), [this] { OpenPanel(EPage::Ask); }); break;
	case EPage::Smith: Head = TEXT("무기를 벼린다"); HeadSub = FString::Printf(TEXT("단조석 %d개 · 잿불 %s"), Rec.Inv.FindRef("stone"), *Fmt(Pl->Souls)); for (int32 I = 0; I < Pl->Owned.Num(); I++) { const FName N = Pl->Owned[I]; const auto& W = D.Weapons[N]; const int32 U = Rec.Up.FindRef(N), Need = 1 + U / 2, Gold = 250 + U * 260; Put(W.Name + (U ? FString::Printf(TEXT(" +%d"), U) : FString()), U >= 10 ? FString(TEXT("더 벼릴 수 없다")) : FString::Printf(TEXT("단조석 %d · 잿불 %s · 공격력 %s › %s"), Need, *Fmt(Gold), *Fmt(W.Dmg * (1 + U * .11f)), *Fmt(W.Dmg * (1 + (U + 1) * .11f))), [this, N, U, Need, Gold, I, No] { int32& Stn = Rec.Inv.FindOrAdd("stone"); if (U >= 10 || Stn < Need || Player->Souls < Gold) { No(TEXT("재료가 모자란다")); return; } Stn -= Need; Player->Souls -= Gold; Rec.Up.Add(N, U + 1); Player->Did.Add("smith"); Sound(TEXT("anvil"), nullptr, .9f); Toast(FEmData::Get().Weapons[N].Name + FString::Printf(TEXT(" +%d"), U + 1)); Store(); OpenPanel(EPage::Smith, I); }, U >= 10); } Put(TEXT("떠난다"), FString(), [this] { OpenPanel(EPage::Ask); }); break;
	case EPage::Gear: Head = TEXT("장비"); HeadSub = FString::Printf(TEXT("레벨 %d · 생명력 %d · 지구력 %d · 근력 %d · 신앙 %d · 공격력 %s · 단조석 %d"), Rec.Level, Rec.Stat("vig"), Rec.Stat("end"), Rec.Stat("str"), Rec.Stat("fai"), *Fmt(Pl->Atk(1, true)), Rec.Inv.FindRef("stone")); for (int32 I = 0; I < Pl->Owned.Num(); I++) { const FName N = Pl->Owned[I]; const auto& W = D.Weapons[N]; const int32 U = Rec.Up.FindRef(N); auto& It = Put(W.Name + (U ? FString::Printf(TEXT(" +%d"), U) : FString()), (W.bHeavy ? TEXT("양손 · ") : TEXT("한손 · ")) + W.Desc, [this, N, I] { Player->Wield(N); OpenPanel(EPage::Gear, I); }); if (N == Pl->Weapon) It.V = TEXT("장비 중"); } for (int32 I = 0; I < Rec.Talismans.Num(); I++) { const FName N = Rec.Talismans[I]; const auto& T = D.Talismans[N]; const int32 At = Items.Num(); const bool bOn = N == Rec.Talisman; auto& It = Put(T.Name, TEXT("부적 · ") + T.Desc, [this, N, At, bOn] { Rec.Talisman = bOn ? FName("none") : N; OpenPanel(EPage::Gear, At); }); if (bOn) It.V = TEXT("지니는 중"); } Put(TEXT("돌아가기"), FString(), [this] { Show(EScr::Pause, EPage::Main); Sel = 1; }); break;
	case EPage::Map: { const int32 K = PlanOf(Player->GetActorLocation()); bMapOnly = false; MapZ = 1; OpenMap(K, FloorOf(K, Player->GetActorLocation())); break; }
	case EPage::Journal: Head = TEXT("여정"); Info = Journal(); Put(TEXT("돌아가기"), FString(), [this] { Show(EScr::Pause, EPage::Main); Sel = 2; }); break;
	default: break;
	}
	if (P != EPage::Map) Sel = FMath::Clamp(Keep, 0, Items.Num() - 1);
}

// ---------------------------------------------------------------- the first and the last picture
void AEmGameMode::Roll(FEmFilm F) { Film = MoveTemp(F); Film.T = 0; Opened = .3f; Items.Reset(); Scr = EScr::Film; bPlay = false; bTalkCam = false; if (auto* C = Cast<APlayerController>(Player->GetController())) C->SetShowMouseCursor(false); }
void AEmGameMode::FilmTick(float Raw)
{
	Film.T += Raw; if (Opened > 0) Opened -= Raw; auto* C = Cast<APlayerController>(Player->GetController()); bool bSkip = (Player->bBot && Film.T > 4) || (Opened <= 0 && (Tch.bTap || (C && Back(C)))); if (C && Opened <= 0) for (const FKey& K : { EKeys::E, EKeys::Enter, EKeys::SpaceBar, EKeys::Escape, EKeys::LeftMouseButton, EKeys::Gamepad_FaceButton_Bottom, EKeys::Gamepad_FaceButton_Right, EKeys::Gamepad_Special_Right }) if (C->WasInputKeyJustPressed(K)) bSkip = true;
	static const bool bStay = FParse::Param(FCommandLine::Get(), TEXT("EmStay")); /* for recordings beside a pad in use */ if (bStay) bSkip = false;
	if (bSkip && Film.T < Film.Dur - .5f) Film.T = Film.Dur - .5f; Fade = Film.bHard ? 0 : Film.bOut ? FMath::Clamp(1 - (Film.Dur - Film.T) / 2, bSkip ? .2f : 0.f, 1.f) : FMath::Max(0.f, 1 - Film.T / 1.2f); if (Film.T >= Film.Dur) { auto F = MoveTemp(Film.End); Film = FEmFilm(); Scr = EScr::Play; bPlay = true; if (C) { C->SetInputMode(FInputModeGameOnly()); } Player->Swallow(); if (F) F(); }
}
void AEmGameMode::Opening()
{
	auto* P = Player.Get(); P->Set(EEm::Rest); P->Play("rise", 0, .001f); auto bUp = MakeShared<bool>(false); FEmFilm F; F.Dur = 13; F.From = .3f; F.Per = 2.9f; F.L = { TEXT("바다가 배를 삼키던 밤, 수도원의 불이 꺼졌다."), TEXT("종은 울리지 않았고, 성인의 석상이 일어나 걸었다."), TEXT("그리고 재 속에서, 순례자가 눈을 뜬다.") };
	F.Up = [this, P, bUp](float T, FVector& C, FVector& L, float& V) { if (T < 8.6f) { const float K = FMath::Min(1.f, T / 9), E = K * K * (3 - 2 * K); C = EmAt(-60 + E * 14, 9 - E * 3.4f, 146 - E * 10); L = EmAt(-20 - E * 6, 17 - E * 5, 60 + E * 20); V = 46; } else { const float Q = FMath::Min(1.f, (T - 8.6f) / 4.4f), W = Q * Q * (3 - 2 * Q); const FVector B = P->Feet(); C = B + EmAt(-2.6f + W * .6f, .5f + W * 1.2f, 2.9f - W * .9f); L = B + FVector(0, 0, 30 + W * 100); V = 48; if (T > 9.4f && !*bUp) { *bUp = true; P->Play("rise", 0, .62f); } } C.Z = FMath::Max(C.Z, Floor(C + FVector(0, 0, 300)) + 40); };
	F.End = [P] { P->ToFree(); P->bCamFirst = true; }; Roll(MoveTemp(F));
}
// once the saint has fallen the way goes on down the well: its stone is brought in behind a black picture, never on the walk there (that stood still for a third of a second)
void AEmGameMode::Ahead() { if (Fl("stelae") && Fl("ended")) for (auto& D : Deeps) if (D && D->Key == TEXT("belfry")) D->Load(); }
void AEmGameMode::Ending()
{
	bDawn = true; auto* P = Player.Get(); P->Lock = nullptr; P->Place(Ground(-40, -34), -PI / 2); P->Kneel(); const FVector B = P->Feet(); FEmFilm F; F.Dur = 19; F.From = .8f; F.Per = 5.4f; F.bOut = true; F.L = { TEXT("석상이 무너진 자리에서, 작은 불씨 하나가 숨을 쉬었다."), TEXT("수녀는 종을 세 번 울렸고, 죽은 자들은 비로소 누웠다."), TEXT("수도원은 다시 어두워지겠지만, 이제 그것은 밤일 뿐이다.") };
	F.Up = [B](float T, FVector& C, FVector& L, float& V) { const float K = FMath::Min(1.f, T / 26), E = K * K * (3 - 2 * K); C = B + EmAt(5 + E * 24, 1.1f + E * 7, 1.4f - E * 1.2f); L = B + EmAt(-15, 2.6f + E * 5, 0); V = 44; };
	F.End = [this] { Rec.F.Add("ended", 1); LastFire = TEXT("hub"); if (auto* Q = Fires.FindByPredicate([](const FEmFire& X) { return X.Id == TEXT("hub"); })) Light(*Q, true); SpawnAll(); Player->Restore(); Player->ToFree(); Player->Place(BesideFire(), 0); Player->CamYaw = PI; Area.Reset(); Fade = 1; bDawn = false; Quest(); Store(); Ahead(); Later.Add({ 7.f, [this] { Toasts.Add(TEXT("어딘가에서 종이 한 번 더 울렸다")); Sound(TEXT("bell"), nullptr, .6f); } }); UE_LOG(LogTemp, Display, TEXT("EMBER the end, and after it: %s"), *GoalText); }; Roll(MoveTemp(F));
}
