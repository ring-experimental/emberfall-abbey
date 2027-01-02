#include "EmberCradle.h"
#include "EmberTouch.h"
#include "EmberDrake.h"
#include "EmberGameMode.h"
#include "EmberFx.h"
#include "EmberMelt.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollection.h"
#include "NavAreas/NavArea_Default.h"
#include "NavAreas/NavArea_Null.h"
#include "NavModifierComponent.h"

static float Rr(float A, float B) { return FMath::FRandRange(A, B); }
static float Cl(float X, float A = 0, float B = 1) { return FMath::Clamp(X, A, B); }
static float Ease(float X) { X = Cl(X); return X * X * (3 - 2 * X); }
static const double FY[] = { 36, 27, 18, 9, -3 };
#define LV EmLV
static constexpr float T7 = 7, WHITE = 3.3f, WARN = 4.25f, FIRE = 5.15f, OUT_ = 6.75f; // the breath of a hole that takes turns: lifts, rests, whistles, burns
static const FLinearColor Fiery(6, 1.7f, .22f);

AEmCradle::AEmCradle()
{
	Key = TEXT("cradle"); Pre = TEXT("c."); ShrineKey = TEXT("SHRINES4"); Ox = 1200; Shrines = { TEXT("brow"), TEXT("miner"), TEXT("cradle") }; Last = TEXT("cradle"); StoneN = { TEXT("rubble_rock"), TEXT("rubble_glass") };
	FEmBoss H; H.At.Type = TEXT("hakon"); H.Area = TEXT("hakon"); H.Mus = TEXT("mus_combat"); H.Drop = { TEXT("hakon") }; H.X0 = 1187.4f; H.X1 = 1212.6f; H.Z0 = -26.6f; H.Z1 = -18; Lesser = { H };
	BossDef.At.Type = TEXT("askara"); BossDef.Area = TEXT("askara"); BossDef.Mus = TEXT("mus_boss"); BossDef.Drop = { TEXT("fang") }; BossDef.X0 = 1184.2f; BossDef.X1 = 1215.8f; BossDef.Z0 = -15.8f; BossDef.Z1 = 15.8f;
	Air.Fog = FLinearColor(.022f, .014f, .011f); Air.Sky = FLinearColor(.55f, .62f, .8f); Air.Density = .02f; Air.Falloff = .012f; Air.SkyI = .35f; Air.Fill = 3.4f; Air.Sat = 1; Air.bSun = false;
}
bool AEmCradle::Open() const { return G()->Beaten.Contains(TEXT("odran")); }
FName AEmCradle::AreaId(const FVector& W) const { const double H = W.Z / 100; return H > 32.2 ? "f1" : H > 23 ? "f2" : H > 14 ? "f3" : H > 5 ? "f4" : "f5"; }
FVector AEmCradle::Safe(const FVector& W) const { const FVector L = Here(W); return bSafe && (!P()->Ground() || Grave >= 0 || LavaAt(L.X, L.Z) > -90) ? SafeP : W; }

// ---------------------------------------------------------------- lava: where it stands
bool AEmCradle::InLava(int32 N, double X, double Z) const
{
	const auto O = List(TEXT("LAVA"))[N]->AsObject(); for (auto& V_ : O->GetArrayField(TEXT("disc"))) { const auto& A = Arr(V_); const double Q = FMath::Sqrt(FMath::Square(X - Num(A, 0)) + FMath::Square(Z - Num(A, 1))); if (Q < Num(A, 2) && Q >= Num(A, 3)) return true; } for (auto& V_ : O->GetArrayField(TEXT("rect"))) { const auto& A = Arr(V_); if (X > Num(A, 0) && X < Num(A, 1) && Z > Num(A, 2) && Z < Num(A, 3)) return true; } return false;
}
// its height at a place, or -99
double AEmCradle::LavaAt(double X, double Z) const
{
	if (Has(TEXT("ember"))) return -99; if (K == 3 && TideY > -3 && X * X + Z * Z < 441) { if (!Flood.IsValid() || X * X + Z * Z > 243) return TideY; if (Flood->Deep(X, Z) > .14f) return Flood->Top(X, Z); } /* only what has really come burns */ if (K == 3 && Y < FY[4]) for (auto& O : Pools) if (FMath::Square(X - O.X) + FMath::Square(Z - O.Z) < O.Y * O.Y) return FY[4] + .02; return InLava(K, X, Z) ? (SinkT >= 0 ? FMath::Min(Y, LV[K]) : LV[K]) : -99;
}
void AEmCradle::Set(FName N, float V_) { UKismetMaterialLibrary::SetScalarParameterValue(this, Mpc, N, V_); }
void AEmCradle::Level(int32 N) { K = N; Y = LV[N]; SinkT = -1; Set("Lv", LV[N]); Set("Was", LV[FMath::Max(0, N - 1)]); Sheets(); Ways(); }
void AEmCradle::Ways() { for (auto& O : Off) if (O.Value.IsValid()) O.Value->SetAreaClass(O.Key == K && !Has(TEXT("ember")) ? TSubclassOf<UNavArea>(UNavArea_Null::StaticClass()) : TSubclassOf<UNavArea>(UNavArea_Default::StaticClass())); }
// ---- the fine lava, where the graphics card has time for it: its own materials, drops that burst out of it, sparks at the foot of its falls
void AEmCradle::Quality(int32 N)
{
	bFine = N > 0; TArray<UStaticMeshComponent*> L; GetComponents(L); int32 Got = 0; for (auto* C : L) for (int32 I = 0; I < C->GetNumMaterials(); I++) if (auto* M = C->GetMaterial(I)) for (const TCHAR* S : { TEXT("M_lava"), TEXT("M_lavafall") }) { const FString A = S, B = A + TEXT("_hi"); const bool bHi = bFine || (EmSmall() && A == TEXT("M_lavafall")); /* a fall is narrow: even a telephone has time for it, and the plain one is a yellow band there */ if (M->GetName() != (bHi ? A : B)) continue; const FString To = bHi ? B : A; if (auto* Q = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Emberfall/Mat/%s.%s"), *To, *To))) { C->SetMaterial(I, Q); Got++; } }
	UE_LOG(LogTemp, Display, TEXT("EMBER lava %s, %d sheets"), bFine ? TEXT("fine") : TEXT("plain"), Got);
}
void AEmCradle::Spatter(const FVector& W, float S)
{
	auto* Gm = G(); const FVector Ln(Rr(-.4, .4), Rr(-.4, .4), 1); for (int32 I = 0, N = 5 + S * 9; I < N; I++) { AEmFx::FBit B; B.P = W + FVector(Rr(-12, 12), Rr(-12, 12), 0) * S; B.V = (Ln + FMath::VRand() * .45f) * Rr(110, 330) * FMath::Sqrt(S); B.V.Z = FMath::Abs(B.V.Z); B.Life = Rr(.5, 1.1); B.Size = Rr(1.2, 4.2) * S; B.Grav = 620; B.Drag = .3f; B.C = FLinearColor(7, 1.5f, .14f) * Gm->Lit; B.Len = .5f; B.Floor = W.Z - 20; Gm->Fx->Add(0, B); }
	Gm->Gleam(W + FVector(0, 0, 40), 5 * S, 420, .5f, FLinearColor(1, .3f, .06f));
}
void AEmCradle::Sheets()
{
	const bool bMv = SinkT >= 0, bEnd = Has(TEXT("ember")) && !G()->Film.Up; for (auto& S : Sh)
	{
		auto* C = S.C.Get(); if (!C) continue; bool b; double H = LV[S.K]; if (S.bDisc) { b = S.K == K || (bMv && S.K == K - 1); if (bMv && S.K == K) b = S.K == 3; if (S.K == K - 1) { H = Y; if (bMv && Y < -3.4) b = false; } if (Melt.IsValid()) b = false; } else { b = (S.K == K && (!bMv || Y < LV[S.K] + 1.2)) || (bMv && S.K == K - 1 && Y > LV[S.K] - 3); if (S.K != K) H = Y; } C->SetVisibility(b); C->SetWorldLocation(At(0, H, 0));
	}
	for (auto& F : Fa) for (int32 I = 0; I < 4; I++) if (auto* C = F.C[I].Get()) C->SetVisibility(I == K && !bEnd && (!F.Lv.Num() || F.Lv.Contains(K))); for (auto& L : Red) if (L.Value.IsValid()) { L.Value->SetVisibility((L.Key == K || (bMv && L.Key == K - 1)) && !bEnd); if (bMv && L.Key == K - 1) { FVector W = L.Value->GetComponentLocation(); W.Z = (Y + 2.2) * 100; L.Value->SetWorldLocation(W); } else { FVector W = L.Value->GetComponentLocation(); W.Z = (LV[L.Key] + 2.2) * 100; L.Value->SetWorldLocation(W); } }
}
void AEmCradle::Sink(int32 N, float D) { K = N; SinkT = 0; SinkD = D; Y0 = LV[N - 1]; Y1 = N == 3 ? -4.2 : LV[N]; Set("Was", Y0); Hot = 1; Set("Hot", 1); Ways(); Sheets(); }

// while the film runs the lava of the crater is a computed liquid; afterwards the still sheets lie there again
void AEmCradle::Pour(int32 N, float Dur)
{
	Sink(N, Dur); if (!AEmMelt::Can(G()->Opt.Grp[4])) return; TArray<AEmMelt::FDrain> Out; if (N == 1) Out.Add({ FVector2f(2.6f, -6.8f), 2.8f, 1 }); else if (N == 2) Out.Add({ FVector2f(-3.6f, -7.2f), 2.8f, -1 }); else { Out.Add({ FVector2f(-1, -1.5f), 3.4f, 1 }); for (auto& O : Pools) Out.Add({ FVector2f(O.X, O.Z), 2.5f, Out.Num() & 1 ? 1.f : -1.f }); }
	auto* M = GetWorld()->SpawnActor<AEmMelt>(); M->Begin(this, Y0, Y1, N == 3 ? 21.4 : 14.6, N == 3 ? 21 : 14.3, 13.6, Out); Melt = M; Sheets(); for (int32 I = 0; I < 11; I++) G()->Later.Add({ .5f + I * .62f, [this, I, O = Out[0].C] { if (Melt.IsValid()) PlaySnd(TEXT("splash"), At(O.X, Y, O.Y), .55f - .03f * I, Rr(.26f, .4f), 16); } });
}
void AEmCradle::Dam() { if (auto* M = Melt.Get()) { UE_LOG(LogTemp, Display, TEXT("EMBER melt: gone; a picture cost %.1f ms (stream %.1f, crust %.1f, drops %.1f, drawing %.1f, plates %.1f), the worst %.1f, %d drops at most"), (M->Part[0] + M->Part[1] + M->Part[2] + M->Part[3] + M->Part[4]) / FMath::Max(1, M->Steps), M->Part[0] / FMath::Max(1, M->Steps), M->Part[1] / FMath::Max(1, M->Steps), M->Part[2] / FMath::Max(1, M->Steps), M->Part[3] / FMath::Max(1, M->Steps), M->Part[4] / FMath::Max(1, M->Steps), M->WorstMs, M->MostGobs); M->Destroy(); } Melt = nullptr; Sheets(); }

// ---------------------------------------------------------------- columns of steam and of fire
int32 AEmCradle::Plume(const FVector& W, const FVector& Ax, float Wd, float Seed, bool bFire)
{
	auto* C = NewObject<UStaticMeshComponent>(this); C->SetupAttachment(RootComponent); C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"))); auto* M = UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr, bFire ? TEXT("/Game/Emberfall/Mat/M_plume_fire.M_plume_fire") : TEXT("/Game/Emberfall/Mat/M_plume_steam.M_plume_steam")), this); C->SetMaterial(0, M); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(false); C->SetCanEverAffectNavigation(false); C->SetVisibility(false); C->SetTranslucentSortPriority(bFire ? 1 : 2); C->RegisterComponent(); M->SetScalarParameterValue(TEXT("Seed"), Seed * 3.7f); FEmPlume Q; Q.C = C; Q.M = M; Q.P = W; Q.Ax = Ax; Q.Wd = Wd; Q.bFire = bFire; return Pl.Add(Q);
}
void AEmCradle::ShowPlume(int32 I, float S)
{
	if (!Pl.IsValidIndex(I)) return; auto& Q = Pl[I]; auto* C = Q.C.Get(); if (!C) return; FVector Eye_ = P()->CamPos; if (auto* Pc = GetWorld()->GetFirstPlayerController()) if (Pc->PlayerCameraManager) Eye_ = Pc->PlayerCameraManager->GetCameraLocation(); const bool b = bOn && S > .01f && FVector::DistSquared(Eye_, Q.P) < 2.4e7; if (C->IsVisible() != b) C->SetVisibility(b); if (!b) return;
	const double L = Q.Ax.Size(); const FVector X = Q.Ax / FMath::Max(1., L), Mid = Q.P + Q.Ax / 2; FVector N = Eye_ - Mid; N -= X * (N | X); if (!N.Normalize()) N = FVector::UpVector; C->SetWorldLocationAndRotation(Mid, FRotationMatrix::MakeFromXZ(X, N).ToQuat()); C->SetWorldScale3D(FVector(L / 100, Q.Wd * 2 * 2.2f, 1)); Q.M->SetScalarParameterValue(TEXT("K"), S); Q.M->SetScalarParameterValue(TEXT("L"), L / 100); Q.M->SetScalarParameterValue(TEXT("Wd"), Q.Wd);
}
int32 AEmCradle::Flame() { for (int32 I = 0; I < Pl.Num(); I++) if (Pl[I].bFire && Pl[I].Ax.IsZero() && !Pl[I].bBusy) { Pl[I].bBusy = true; return I; } const int32 I = Plume(At(0, -50, 0), FVector::ZeroVector, .8f, Rr(0, 20), true); Pl[I].bBusy = true; return I; }
void AEmCradle::Boom(const FVector& W, float S) { auto* Gm = G(); Gm->Embers(W, 60 * S, .4f * S, 5 * S); Gm->Dust(W, 10 * S, .8f * S); Gm->Gleam(W, 60 * S, 1200, .5f); for (int32 I = 0; I < 1 + 4 * S; I++) Gm->Flame(W + EmDir(I * 1.4f) * 45 * S, .7f + .4f * S); }
void AEmCradle::Spit(const FVector& W, int32 N, float V_) { for (int32 I = 0; I < N; I++) { AEmFx::FBit B; B.P = W; B.V = FVector(Rr(-200, 200), Rr(-200, 200), Rr(200, 600)) * V_; B.Life = Rr(.4f, .9f); B.Size = Rr(1.2f, 3.6f); B.Grav = 1300; B.C = Fiery; B.Len = 1.2f; G()->Fx->Add(0, B); } }
void AEmCradle::Steam(const FVector& W, const FVector& V_, float S, float Life, float A) { AEmFx::FBit B; B.P = W; B.V = V_ * 100; B.Life = Life; B.Size = S * 100; B.Drag = .8f; B.C = FLinearColor(.16f, .17f, .19f, A); G()->Fx->Add(2, B); }

// ---------------------------------------------------------------- plates
FEmDisc AEmCradle::Disc(double X, double Z, double R, double H) { FEmDisc D; D.X = X; D.Z = Z; D.R = R * .97; D.Y = H; auto* C = NewObject<UStaticMeshComponent>(this); C->SetupAttachment(RootComponent); C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"))); C->SetVisibility(false); C->SetCastShadow(false); C->SetCanEverAffectNavigation(false); C->SetCollisionObjectType(ECC_WorldStatic); C->SetCollisionResponseToAllChannels(ECR_Block); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->RegisterComponent(); C->SetWorldScale3D(FVector(D.R * 2, D.R * 2, .3)); D.S = C; return D; }
void AEmCradle::Put(FEmDisc& D, bool bNow) { auto* C = D.S.Get(); if (!C) return; if (D.bOn != bNow) { D.bOn = bNow; C->SetCollisionEnabled(bNow ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision); } if (bNow) C->SetWorldLocation(At(D.X, D.Y - .15, D.Z)); }
bool AEmCradle::Onto(const FEmDisc& D) const { const FVector L = Here(P()->Feet()); return D.bOn && P()->Ground() && FMath::Square(L.X - D.X) + FMath::Square(L.Z - D.Z) < D.R * D.R && FMath::Abs(L.Y - D.Y) < .14; }

// ---------------------------------------------------------------- building
void AEmCradle::Dress()
{
	Mpc = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/Emberfall/Mat/MPC_Cradle.MPC_Cradle")); Furnish(TEXT("SHRINES4"), TEXT("DRESS"), TEXT("CHESTS4")); for (auto& L : Lamps) if (L.L.IsValid()) L.L->SetCastShadows(L.bBig);
	auto Mid = [&](UStaticMeshComponent* C, int32 I = 0) { auto* M = C->CreateDynamicMaterialInstance(I); return M; }; auto Own = [&](const TCHAR* Mesh, const TCHAR* Mat) { auto* C = NewObject<UStaticMeshComponent>(this); C->SetupAttachment(RootComponent); C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"), Mesh, Mesh))); C->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Emberfall/Mat/%s.%s"), Mat, Mat))); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(false); C->SetCanEverAffectNavigation(false); C->RegisterComponent(); return C; };
	auto Stand = [&](double X, double H, double Z, double R, double Hi) { Posts.Add(FVector4(X, H, Z, R)); return Post(At(X, H, Z), R * 100, Hi * 50); };
	// ---- what the base does not know to be solid
	{ static const TMap<FString, float> Rs = { { TEXT("menhir"), .62f }, { TEXT("cross"), .3f }, { TEXT("cross2"), .3f }, { TEXT("highcross"), .55f }, { TEXT("mossrock"), 1.5f }, { TEXT("mossrock2"), 1.5f }, { TEXT("rocksC"), 3.4f } }; for (auto& V_ : List(TEXT("DRESS"))) { const auto& A = Arr(V_); if (const float* R = Rs.Find(Text(A, 0))) Stand(Num(A, 1), Num(A, 2), Num(A, 3), *R * Num(A, 5, 1), Text(A, 0) == TEXT("rocksC") ? .9 : 2.4); } }
	for (auto& V_ : List(TEXT("DEAD"))) { const auto& A = Arr(V_); Dead(TEXT("undead"), At(Num(A, 0), Num(A, 1), Num(A, 2)), Num(A, 3), *Text(A, 4), -1, FLinearColor(.3f, .28f, .27f)); }
	{ const TPair<FName, float> Po[] = { { "rise", .62f }, { "zrise", 2.35f }, { "rise", .86f } }; for (auto& V_ : List(TEXT("CASTS"))) { const auto& A = Arr(V_); const auto& Q = Po[int32(Num(A, 4))]; FEmCast C; C.P = FVector(Num(A, 0), Num(A, 1), Num(A, 2)); C.A = Dead(TEXT("undead"), At(C.P.X, C.P.Y, C.P.Z), Num(A, 3), Q.Key, Q.Value, FLinearColor(.42f, .4f, .38f)); C.C = Post(At(C.P.X, C.P.Y, C.P.Z), 36, 60); Casts.Add(C); } }
	for (auto& V_ : List(TEXT("SUITS"))) { const auto& A = Arr(V_); const double X = Num(A, 0), H = Num(A, 1), Z = Num(A, 2); Dead(TEXT("blood"), At(X, H, Z), Num(A, 3), TEXT("idle"), .3f, FLinearColor(.34f, .33f, .36f)); Post(At(X, H, Z), 40, 90); Piece(TEXT("c_stand"), nullptr, At(X, H + .02, Z), EmRot(0, Num(A, 3), 0)); }
	// ---- the forge
	for (auto& V_ : List(TEXT("FORGE"))) { const auto& A = Arr(V_); const FString N = Text(A, 0); const double X = Num(A, 1), H = Num(A, 2), Z = Num(A, 3); Piece(*(TEXT("c_") + N), nullptr, At(X, H, Z), EmRot(0, Num(A, 4), 0), N == TEXT("bones") ? (H < 0 ? 1.6f : 1.15f) : 1); if (N == TEXT("anvil")) Stand(X, H, Z, .48, 1); if (N == TEXT("bellows")) Box(X - 1.1, X + 1.1, Z - 2.6, Z + .4, H, H + 1.6); }
	{ int32 I = 0; for (auto& V_ : List(TEXT("EGGS"))) { const auto& A = Arr(V_); auto* C = Piece(TEXT("c_egg"), nullptr, At(Num(A, 0), Num(A, 1) - .06, Num(A, 2)), EmRot(FMath::Sin(I * 3.f) * .14f, I * 1.7f, FMath::Cos(I * 5.f) * .14f), Num(A, 3)); auto* M = Mid(C); M->SetScalarParameterValue(TEXT("Lit"), I ? .16f + .08f * FMath::Sin(I * 9.f) : .5f); Eggs.Add(C); EggI.Add(M); if (I++) Stand(Num(A, 0), Num(A, 1), Num(A, 2), .5 * Num(A, 3), 1); } }
	// ---- wheels: three sluices, the valve of the chimney
	auto Wheel = [&](const TSharedPtr<FJsonObject>& O, const TCHAR* Kind) { FEmWheel Q; Q.Id = *O->GetStringField(TEXT("id")); Q.P = FVector(O->GetNumberField(TEXT("x")), O->GetNumberField(TEXT("y")), O->GetNumberField(TEXT("z"))); Q.Yaw = O->GetNumberField(TEXT("yaw")); auto* Gr = Group(At(Q.P.X, Q.P.Y + 1.25, Q.P.Z), Q.Yaw); Piece(TEXT("c_axle"), Gr); auto* T_ = Group(FVector(0, 10, 0), 0, Gr); Piece(Kind, T_); Q.G = T_; Wh.Add(Q); }; for (auto& V_ : List(TEXT("SLUICES"))) Wheel(V_->AsObject(), TEXT("c_wheel")); Wheel(J->GetObjectField(TEXT("VALVE")), TEXT("c_valve"));
	// ---- the quenching trough, its chains, the bridge it leaves
	{ const auto Q = J->GetObjectField(TEXT("QUENCH")); const double X = Q->GetNumberField(TEXT("x")), H = Q->GetNumberField(TEXT("y")), Top = Q->GetNumberField(TEXT("top")); const auto R = Nums(Q, TEXT("r")); auto* Gr = Group(At(X, Top - 1, 0)); Piece(TEXT("c_trough"), Gr); Trough = Gr; for (auto& V_ : Q->GetArrayField(TEXT("posts"))) { const double Px = Num(Arr(V_), 0), Pz = Num(Arr(V_), 1); Piece(TEXT("c_chainpost"), nullptr, At(Px, H, Pz)); Stand(Px, H, Pz, .16, 2.4); Chain_.Add(Piece(TEXT("c_chain"), nullptr, At(Px + (X - Px) * .45, Top + 1.1, Pz * .7), EmRot(0, 0, 1.05f))); } Span = Piece(TEXT("c_bridge"), nullptr, At((R[0] + R[1]) / 2, H - .33, 0)); SpanHot = Piece(TEXT("c_hotslab"), nullptr, At((R[0] + R[1]) / 2, H - .52, 0)); SpanI = Mid(SpanHot.Get()); SpanS = Box(R[0], R[1], R[2], R[3], H - .7, H + .02); }
	CrustS = Box(-21, 21, -21, 21, -6, -3.9);
	// ---- lava, its light, its falls, where nobody walks because of it
	auto Rim = [&](const TCHAR* N) { auto* C = Piece(N, nullptr, At(0, 0, 0)); C->SetCastShadow(false); C->SetAffectDistanceFieldLighting(false); return C; }; for (int32 I = 0; I < 4; I++) { FEmSheet S; S.K = I; S.C = Rim(*FString::Printf(TEXT("c_lava_%d"), I)); Sh.Add(S); if (I == 0 || I == 2) { S.bDisc = false; S.C = Rim(*FString::Printf(TEXT("c_pools_%d"), I)); Sh.Add(S); } } TideM = Rim(TEXT("c_tide")); TideM->SetVisibility(false); Piece(TEXT("c_falls_stone"), nullptr, At(0, 0, 0)); FallHot = Rim(TEXT("c_falls_hot"));
	{ int32 I = 0; for (auto& V_ : List(TEXT("FALLS"))) { const auto O = V_->AsObject(); FEmFall F; for (double N : Nums(O, TEXT("lv"))) F.Lv.Add(N); const double X = O->GetNumberField(TEXT("x")), Z = O->GetNumberField(TEXT("z")); const auto D = Nums(O, TEXT("dir")); F.Foot = FVector2D(X + D[0] * (.22 + O->GetNumberField(TEXT("off"))), Z + D[1] * (.22 + O->GetNumberField(TEXT("off")))); for (int32 L = 0; L < 4; L++) { const FString N = FString::Printf(TEXT("c_fall_%d_%d"), I, L); if (FPackageName::DoesPackageExist(FString::Printf(TEXT("/Game/Emberfall/Kit/%s/%s/StaticMeshes/%s"), *N, *N, *N))) F.C[L] = Rim(*N); } if (!F.Lv.Num()) { const double Oo = .22 + O->GetNumberField(TEXT("off")); Pools.Add(FVector(X + D[0] * Oo, O->GetNumberField(TEXT("w")) * .32 + .62, Z + D[1] * Oo)); } Fa.Add(F); I++; } }
	auto Glow_ = [&](int32 L, double X, double Z, float I, float R) { auto* C = NewObject<UPointLightComponent>(this); C->SetupAttachment(RootComponent); C->SetUseInverseSquaredFalloff(false); C->SetLightFalloffExponent(EmSmall() ? 5 : 3.5f); C->SetIntensity(I * (EmSmall() ? .6f : 1)); C->SetLightColor(FLinearColor(1, .27f, .045f)); C->SetAttenuationRadius(R * 100); C->SetSourceRadius(160); C->SetSpecularScale(.25f); C->SetVolumetricScatteringIntensity(.5f); C->SetCastShadows(true); C->SetVisibility(false); C->RegisterComponent(); C->SetWorldLocation(At(X, LV[L] + 2.2, Z)); Red.Add({ L, C }); };
	auto Null = [&](int32 L, double X0, double X1, double Z0, double Z1) { FActorSpawnParameters Sp; auto* A = GetWorld()->SpawnActor<AActor>(Sp); auto* R = NewObject<USceneComponent>(A); A->SetRootComponent(R); R->RegisterComponent(); A->SetActorLocation(At((X0 + X1) / 2, LV[L] - .72, (Z0 + Z1) / 2)); auto* M = NewObject<UNavModifierComponent>(A); M->FailsafeExtent = FVector((X1 - X0) * 50, (Z1 - Z0) * 50, 86); M->bIncludeAgentHeight = false; M->AreaClass = UNavArea_Default::StaticClass(); M->RegisterComponent(); Off.Add({ L, M }); };
	{ int32 L = 0; for (auto& V_ : List(TEXT("LAVA"))) { const auto O = V_->AsObject(); for (auto& W : O->GetArrayField(TEXT("rect"))) { const auto& A = Arr(W); const double X0 = Num(A, 0), X1 = Num(A, 1), Z0 = Num(A, 2), Z1 = Num(A, 3); Null(L, X0, X1, Z0, Z1); const bool bX = X1 - X0 > Z1 - Z0; const int32 N = FMath::Max(1, FMath::RoundToInt(FMath::Max(X1 - X0, Z1 - Z0) / 9)); for (int32 I = 0; I < N; I++) { const double Q = (I + .5) / N; Glow_(L, bX ? X0 + (X1 - X0) * Q : (X0 + X1) / 2, bX ? (Z0 + Z1) / 2 : Z0 + (Z1 - Z0) * Q, 6, 12); } } if (L < 3) { Null(L, -13.7, 13.7, -13.7, 13.7); Glow_(L, 0, 0, 14, 30); } else { Null(L, -21, 21, -21, 21); for (int32 I = 0; I < 6; I++) Glow_(L, FMath::Cos(I * 1.047) * 18.3, FMath::Sin(I * 1.047) * 18.3, 6, 14); } L++; } }
	Lamp(At(0, 7.4, 0), FLinearColor(.6f, .72f, 1), 15, 24, true); // daylight from far above falls on the middle of the cradle
	Lamp(At(1.5, 13.4, -20.4), FLinearColor(1, .62f, .34f), 20, 16, true); // the smith must be seen before his fire
	// ---- holes
	{ int32 I = 0; for (auto& V_ : List(TEXT("VENTS"))) { const auto& A = Arr(V_); FEmVent Q; Q.Id = *Text(A, 0); Q.X = Num(A, 1); Q.Y = Num(A, 2); Q.Z = Num(A, 3); Q.R = Num(A, 4); Q.H = Num(A, 5); Q.Kind = Text(A, 6) == TEXT("turn") ? EVent::Turn : EVent::White; if (A.IsValidIndex(7)) for (auto& L : Arr(A[7])) Q.Lv.Add(L->AsNumber()); Q.Ph = Text(A, 0)[0] == 'v' ? FMath::Fmod(I * 2.63f, T7) : 0; Q.Soft = Q.Id == TEXT("v9") ? 7 : Q.Id == TEXT("w0") ? 8 : 0; V.Add(Q); I++; } for (auto& V_ : List(TEXT("ARENAV"))) { const double An = FMath::DegreesToRadians(Num(Arr(V_), 0)), R = Num(Arr(V_), 1); FEmVent Q; Q.Id = "a"; Q.X = FMath::Cos(An) * R; Q.Y = -3; Q.Z = FMath::Sin(An) * R; Q.R = 1.3; Q.H = 7.6; Q.Kind = EVent::Arena; V.Add(Q); }
	  I = 0; for (auto& Q : V) { const bool bUnder = Q.Id == TEXT("v9"); /* the bridge of the third floor (y 18, 1.65 m to either side, .8 thick) lies across this one: the column ends below it and comes up again along both its edges */ Q.W = Plume(At(Q.X, Q.Y - .1, Q.Z), FVector(0, 0, bUnder ? (FY[2] - 1 - Q.Y) * 100 : (Q.H + 1.2) * 100), Q.R * 1.15f, I, false); if (bUnder) for (int32 S = 0; S < 4; S++) { const float Sd = S & 1 ? 1 : -1; Q.Sides.Add(Plume(At(Q.X + (S & 2 ? .75 : -.75), FY[2] - 5.6, Q.Z + Sd * 2.55), FVector(0, Sd * 60, 790 + S * 40), .62f, I + 51 + S, false)); } if (Q.Kind == EVent::Turn) Q.F = Plume(At(Q.X, Q.Y - .1, Q.Z), FVector(0, 0, 540), Q.R * 1.05f, I + 7, true); I++; if (!Q.Soft) { Piece(*FString::Printf(TEXT("c_collar_%d"), int32(FMath::RoundToInt(Q.R * 100))), nullptr, At(Q.X, Q.Y, Q.Z)); if (Q.Id != TEXT("v3")) Piece(TEXT("c_pit"), nullptr, At(Q.X, Q.Y + .035, Q.Z), FQuat::Identity, Q.R * .98f)->SetCastShadow(false); } } }
	{ const auto F = J->GetObjectField(TEXT("FLUE")); const auto C = Nums(F, TEXT("c")); for (int32 I = 0; I < 4; I++) FlueP.Add(Plume(At(C[0], FY[3] - .3 + I * 8.2, C[1]), FVector(0, 0, 940), 1.63f, I + 31, false)); for (int32 I = 0; I < 3; I++) { Bars.Add(Piece(TEXT("c_grill"), nullptr, At(C[0], FY[I] + .02, C[1]))); BarS.Add(Box(C[0] - 1.7, C[0] + 1.7, C[1] - 1.7, C[1] + 1.7, FY[I] - .25, FY[I] + .04)); } }
	// ---- plates that carry one for a while
	auto Plate = [&](const FString& N, int32 L, double X, double Z, double R, double Up_) { FEmCrust C; C.K = L; C.X = X; C.Z = Z; C.R = R; auto* M = Piece(*N, nullptr, At(X, LV[L] + Up_, Z)); C.M = M; C.I = Mid(M); C.D = Disc(X, Z, R, LV[L] + Up_); return C; }; { int32 I = 0; for (auto& V_ : List(TEXT("CRUSTS"))) { const auto& A = Arr(V_); auto C = Plate(FString::Printf(TEXT("c_crust_%d"), I), Num(A, 0), Num(A, 1), Num(A, 2), Num(A, 3), .16); C.Ph = I++ * 1.7f; Cr.Add(C); } const auto& A = List(TEXT("ISLE")); Isle = Plate(TEXT("c_isle"), Num(A, 0), Num(A, 1), Num(A, 2), Num(A, 3), .24); Raft = Plate(TEXT("c_raft"), 1, 0, 0, 1.5, .2); }
	Laid(); /* traps, hiding places, veils */ Recall(); Quality(G()->Opt.Grp[4]);
}
// doors, lava, bridges ... as the record remembers them
void AEmCradle::Recall()
{
	for (auto& Q : Gates) { Q.K = Q.Want = Has(Q.Id); MoveGate(Q); } Level(Sunk()); const bool bCold = Has(TEXT("ember")); Set("Cold", bCold); Hot = 0; Set("Hot", 0); On(CrustS.Get(), bCold); for (auto& Q : Wh) { Q.A = Q.To = Has(Q.Id) ? 7 : 0; if (Q.G.IsValid()) Q.G->SetRelativeRotation(EmRot(0, 0, Q.A)); }
	const bool b = Has(TEXT("quench")); DouseT = -1; Trough->SetRelativeRotation(EmRot(b ? 1.25f : 0, 0, 0)); Span->SetVisibility(b); On(SpanS.Get(), b); SpanHot->SetVisibility(false); for (auto& C : Chain_) C->SetVisibility(!b); const bool bW = !Has(TEXT("boulder")); WallM->SetVisibility(bW); On(WallS.Get(), bW); Breaks(); if (bCold) Reveal();
}

// ---------------------------------------------------------------- the ways in, out and down
void AEmCradle::Above(float Dt)
{
	auto* Gm = G(); AEmDeep* B = Gm->Deep; if (!B || B->Key != TEXT("belfry") || !B->bLoaded) return; const bool b = Open(); if (b && !CrackM.IsValid()) { CrackM = B->Piece(TEXT("c_crack"), nullptr, B->At(12.93, 0, 3.4), EmRot(0, -PI / 2, 0)); B->Lamp(B->At(12.03, 1.5, 3.4), FLinearColor(1, .4f, .12f), 17, 9); CrackL = B->Lamps.Num() - 1; } if (!CrackM.IsValid()) return; CrackM->SetVisibility(b); if (B->Lamps.IsValidIndex(CrackL)) B->Lamps[CrackL].I = b ? 8.5f : 0; if (!b) return;
	const FVector L = B->Here(P()->Feet()); const double D = FVector2D(L.X - 11.6, L.Z - 3.4).Size(); if (L.Y > 4 || D > 14) return; if (FMath::FRand() < Dt * 9) Gm->Embers(B->At(12.78, Rr(.3f, 2.4f), 3.4 + Rr(-.4f, .4f)), 1, .15f, 1.3f); if (FMath::FRand() < Dt * 4) Steam(B->At(12.7, Rr(.3f, 2), 3.4), FVector(-.7, 0, .3), .2f, 1.8f, .15f);
}
void AEmCradle::Down()
{
	auto* Gm = G(); const bool bFirst = !Has(TEXT("seen")); P()->ToFree(); Gm->Sound(TEXT("whoosh_heavy"), nullptr, .8f, .4f); Gm->Bound = TEXT("brow"); Gm->Curtain = [this, bFirst] { auto* M = G(); M->GoTo(TEXT("brow")); M->SpawnAll(); const auto& L = List(TEXT("LANDING")); ToSpot(Num(L, 0), Num(L, 1), Num(L, 2), Num(L, 3)); M->Quest(); M->Store(); if (bFirst) Nave = .01f; };
}
void AEmCradle::Ascend() { P()->ToFree(); G()->Bound = TEXT("deep"); G()->Curtain = [this] { auto* M = G(); M->GoTo(TEXT("deep")); M->SpawnAll(); if (M->Deep) M->Deep->ToSpot(10.6, 0, 3.2, -PI / 2); M->Quest(); M->Store(); }; }
void AEmCradle::Offer(FEmOffer Try)
{
	auto* Gm = G(); if (!bOn) { if (AEmDeep* B = Gm->Deep; B && B->Key == TEXT("belfry") && Open() && CrackM.IsValid() && !Gm->InCombat()) Try(B->At(11.6, 0, 3.4), 1.9f, TEXT("더운 바람을 따라가기"), [this] { Down(); }); return; }
	Common(Try); { const auto& E = List(TEXT("ENTRY")); Try(At(Num(E, 0), Num(E, 1), Num(E, 2)), 1.7f, TEXT("균열로 돌아가기"), [this] { Ascend(); }); }
	for (int32 I = 0; I < Wh.Num(); I++) if (const auto& Q = Wh[I]; !Has(Q.Id) && Q.To == 0) Try(At(Q.P.X, Q.P.Y, Q.P.Z), 2, I < 3 ? TEXT("수문의 바퀴를 돌리기") : TEXT("밸브를 돌리기"), [this, I] { auto* M = G(); if (I == 3) { Turn(); return; } if (I == 2 && !M->Beaten.Contains(TEXT("hakon"))) { M->Toast(TEXT("하콘이 바퀴를 지키고 있다")); return; } if (M->InCombat()) { M->Toast(TEXT("적이 가까이 있다")); return; } Drain(I); });
	if (Gm->Beaten.Contains(TEXT("askara")) && !Has(TEXT("ember")) && !Gm->Boss) Try(At(0, -3, -12.2), 3.4f, TEXT("요람에 불씨를 돌려놓기"), [this] { Ember(); });
}
// a sluice opens: the lava of the whole crater goes down by nine metres and more
void AEmCradle::Drain(int32 I)
{
	auto* Gm = G(); auto* Pr = P(); auto& Q = Wh[I]; if (Has(Q.Id) || Gm->Film.Up) return; const FVector W = At(Q.P.X, Q.P.Y + 1.2, Q.P.Z); Pr->Set(EEm::Interact); Pr->Face(W, 99, 1); Pr->Play("cast", .25f, .42f); Q.To = 7; PlaySnd(TEXT("gate"), W, 1.1f, .6f); Gm->Later.Add({ .5f, [this, W] { PlaySnd(TEXT("gate"), W, 1, .5f); } });
	Gm->Later.Add({ 1.4f, [this, I] {
		auto* M = G(); auto* Pr2 = P(); if (!Pr2->Alive() || !bOn) return; Mark(Wh[I].Id.ToString()); Pr2->ToFree(); Pr2->Lock = nullptr; M->Sound(TEXT("stone_crumble"), nullptr, 1, .4f); M->Sound(TEXT("boss_slam"), nullptr, .8f, .45f); Pour(I + 1, 6.8f); UE_LOG(LogTemp, Display, TEXT("EMBER sluice %d is open"), I + 1);
		static const double C[3][6] = { { -11.4, 30.8, 4.6, 3, 25, -5 }, { 11.3, 22.4, -2.9, -5.4, 13.6, -7.6 }, { 3, 15.6, 10.6, -1, -2.6, -3.6 } }; FEmFilm F; F.Dur = 9.6f; F.bHard = true; F.Up = [this, I](float Tt, FVector& A, FVector& L, float& Fv) { const float E = FMath::Min(1.f, Tt / 9.6f); const auto* Q2 = C[I]; A = At(Q2[0], Q2[1] - E * 1.1, Q2[2]); L = At(Q2[3], Q2[4] - E * (I == 2 ? 1.5 : 4), Q2[5]); Fv = 60; if (Melt.IsValid() && Tt > 5.7f) /* close to what rises out of it, and what runs off that */ { static const double N[3][6] = { { -7.5, 21.2, 7.6, 1.5, 17.6, -.4 }, { 5.2, 14.6, 5.6, -2.6, 9.6, -11.5 }, { -7.5, 1.5, 7.5, 1, -2.8, -3 } }; const float U = (Tt - 5.7f) / 3.9f; const auto* Q3 = N[I]; A = At(Q3[0] + U * .9, Q3[1] - U * .7, Q3[2] - U * .5); L = At(Q3[3] + U * .8, Q3[4], Q3[5]); Fv = 50; } A += FVector(Rr(-1, 1), Rr(-1, 1), Rr(-1, 1)) * (Tt < 7 ? 1.2f : .3f); };
		F.End = [this, I] { static const TCHAR* S[] = { TEXT("잠겨 있던 저장고의 바닥이 드러났다"), TEXT("분화구 벽에 식어 가는 돌기둥 계단이 드러났다"), TEXT("산의 바닥에 섬이 떠올랐다") }; auto* M2 = G(); if (SinkT >= 0) SinkT = SinkD; Dam(); Breaks(); M2->Banner = FString::Printf(TEXT("용암이 내려갔다   %d / 3"), I + 1); M2->BannerT = 0; M2->Quest(); M2->Later.Add({ 2.6f, [M2, T_ = FString(S[I])] { M2->Toast(T_); } }); Drained(I + 1); }; M->Roll(MoveTemp(F));
	} });
}
void AEmCradle::Turn()
{
	auto& Q = Wh[3]; if (Has(TEXT("valve"))) return; auto* Gm = G(); auto* Pr = P(); const FVector W = At(Q.P.X, Q.P.Y + 1.2, Q.P.Z); Pr->Set(EEm::Interact); Pr->Face(W, 99, 1); Pr->Play("cast", .25f, .42f); Q.To = 5; PlaySnd(TEXT("gate"), W, 1, .8f);
	Gm->Later.Add({ 1.3f, [this, W] { auto* M = G(); Mark(TEXT("valve")); PlaySnd(TEXT("whoosh_heavy"), W, 1.3f, .35f); P()->ShakeCam(.4f); M->Later.Add({ 1.2f, [M] { M->Toast(TEXT("지름길이 열렸다 · 숨의 굴뚝")); } }); M->Later.Add({ 4, [this, M] { M->Toast(P()->PadOr(TEXT("C"), TEXT("왼쪽 막대 누르기")) + TEXT("  웅크리면 천천히 내려간다")); } }); } });
}
// iron waits for water
void AEmCradle::Douse() { if (DouseT >= 0 || Has(TEXT("quench"))) return; DouseT = 0; Breaks(); const FVector W = At(22, 30, 0); PlaySnd(TEXT("gate"), W, 1.1f, 1.4f); PlaySnd(TEXT("parry"), W, .8f, .6f); for (double Z : { -3.3, 3.3 }) G()->Sparks(At(18.2, 28.6, Z), FVector::UpVector, 14); }
void AEmCradle::Dousing(float Dt)
{
	if (DouseT < 0) return; auto* Gm = G(); const float Was = DouseT; DouseT += Dt; const float Q = DouseT, S = Cl((Q - .35f) / .7f); Trough->SetRelativeRotation(EmRot(1.25f * S * S, 0, 0)); if (Q > .3f) for (auto& C : Chain_) C->SetVisibility(false);
	if (Q > .7f && Q < 2.4f) { for (int32 I = 0; I < 4; I++) { AEmFx::FBit B; B.P = At(22 + Rr(-1.1f, 1.1f), 29.6 + Rr(-.4f, .4f), Rr(.2f, 2.6f)); B.V = FVector(Rr(-40, 40), Rr(-240, 60), Rr(-200, 0)); B.Life = 1; B.Size = Rr(3, 7); B.Grav = 1200; B.C = FLinearColor(.2f, .27f, .34f); Gm->Fx->Add(1, B); } if (Was <= .7f) PlaySnd(TEXT("splash"), At(22, 29, 0), 1, .7f); if (Q > 1.05f) for (int32 I = 0; I < 3; I++) Steam(At(22 + Rr(-1.1f, 1.1f), 27 + Rr(-.2f, .4f), Rr(-2.6f, 2.6f)), FVector(Rr(-1.6f, 1.6f), Rr(-1.6f, 1.6f), Rr(1.6f, 4.4f)), Rr(.5f, 1), Rr(1.4f, 2.8f), .3f); }
	if (Was <= 1.05f && Q > 1.05f) { const FVector W = At(22, 27, 0); PlaySnd(TEXT("fireball_hit"), W, 1.2f, .55f, 7); PlaySnd(TEXT("whoosh_heavy"), W, 1.2f, .5f); P()->ShakeCam(.6f); Span->SetVisibility(true); SpanHot->SetVisibility(true); On(SpanS.Get(), true); Mark(TEXT("quench")); for (auto* E : Bodies(W, 2.6f)) { const double Z = Here(E->Feet()).Z; if (FMath::Abs(Z) < 3.4) HurtBy(E, 40, FVector(0, Z < 0 ? -1 : 1, 0), W); } Gm->Later.Add({ 2.2f, [Gm] { Gm->Toast(TEXT("지름길이 열렸다 · 담금질 다리")); } }); }
	if (Q > 1.05f && SpanI.IsValid()) SpanI->SetScalarParameterValue(TEXT("Hot"), FMath::Max(0.f, 1 - (Q - 1.05f) / 14)); if (Q > 16) { DouseT = -1; SpanHot->SetVisibility(false); }
}
// what was taken goes back
void AEmCradle::Ember()
{
	auto* Gm = G(); auto* Pr = P(); if (Has(TEXT("ember")) || Gm->Film.Up) return; const FVector C0 = At(0, -2.3, -13.2), From = Pr->Chest(); Pr->ToFree(); Pr->Lock = nullptr; Pr->Face(C0, 99, 1); Pr->Set(EEm::Interact); Pr->Play("cast", .3f, .35f); Gm->Sound(TEXT("ember_absorb"), nullptr, .8f, .7f);
	FEmFilm F; F.Dur = 15.4f; F.bHard = true; F.From = 4.4f; F.Per = 3.6f; F.L = { TEXT("성 아우렐의 첫 불씨는, 끝내 깨어나지 못한 알의 심장이었다."), TEXT("훔친 불로 지은 수도원은 하루 세 번 종을 울려 어미를 재웠다."), TEXT("이제 불은 돌아왔고, 산은 천천히 숨을 거두듯 잠든다.") };
	TSharedRef<int32> Lit = MakeShared<int32>(0); auto Give = [this, C0] { auto* M = G(); Boom(C0, 1); M->Sound(TEXT("shrine_light"), nullptr, 1); M->Sound(TEXT("holy"), nullptr, .7f); Mark(TEXT("ember")); Reveal(); if (auto* Q = M->Fires.FindByPredicate([](const FEmFire& X) { return X.Id == TEXT("cradle"); })) M->Light(*Q, true); };
	F.Up = [this, C0, From, Lit, Give](float Tt, FVector& A, FVector& L, float& Fv) { const float E = Ease(Tt / 11); A = At(-2.6 - E * 4, -.8 + E * 1.6, -8.8 + E * 3.2); L = At(E * 2.8, -2.2 + E * .5, -13 + E * 4.4); Fv = 48; if (Tt < 2.6f) { const float Q = Ease(Tt / 2.4f); FVector W = FMath::Lerp(From, C0, Q); W.Z += FMath::Sin(Q * PI) * 60; G()->Embers(W, 2, .08f, .6f); } else if (!*Lit) { *Lit = 1; Give(); } if (Tt > 5) Set("Cold", FMath::Min(1.f, (Tt - 5) / 5)); if (auto* D = Quiet.IsValid() ? Quiet.Get() : ::Cast<AEmDrake>(By.FindRef(TEXT("askara")).Get())) { const float Q = Tt < 2.6f ? 0 : Tt < 6 ? (Tt - 2.6f) / 3.4f : FMath::Max(0.f, 1 - (Tt - 6) / 4); D->bLit = true; D->Glow(FLinearColor(1, .5f, .14f), Q * 1.6f); if (Q > .1f && FMath::FRand() < .5f) G()->Embers(At(6.4 + Rr(-2, 1.4f), -3 + Rr(.4f, 2.4f), -4.4 + Rr(-3, 1.6f)), 1, .3f, 1.2f); D->Nap = Cl((Tt - 5) / 5.5f); if (Tt > 6) D->SlowK = FMath::Max(0.f, 1 - (Tt - 6) / 3); } };
	F.End = [this, Lit, Give] { if (!*Lit) { *Lit = 1; Give(); } auto* M = G(); Set("Cold", 1); if (auto* D = Quiet.IsValid() ? Quiet.Get() : ::Cast<AEmDrake>(By.FindRef(TEXT("askara")).Get())) { D->SlowK = 0; D->Nap = 1; D->Glow(FLinearColor::Black, 0); } Sheets(); Ways(); On(CrustS.Get(), true); if (FallHot.IsValid()) FallHot->SetVisibility(false); auto* Q = P(); Q->ToFree(); Q->Face(At(0, -3, 40), 99, 1); Q->CamYaw = 1.9f; Q->CamPitch = .16f; M->Quest(); M->Store(); M->Banner = TEXT("요람에 불씨를 돌려놓았다"); M->BannerT = 0; UE_LOG(LogTemp, Display, TEXT("EMBER what was taken is back in the cradle")); }; Gm->Roll(MoveTemp(F));
}
void AEmCradle::Do(FName W)
{
	if (W == TEXT("scan")) { for (int32 I = 0; I < 5; I++) for (int32 Z = -27; Z < 28; Z += 2) { FString S; for (int32 X = -27; X < 28; X++) { FHitResult H; const FVector A = At(X, FY[I], Z); S += GetWorld()->LineTraceSingleByObjectType(H, A + FVector(0, 0, 60), A - FVector(0, 0, 60), FCollisionObjectQueryParams(ECC_WorldStatic)) ? TEXT("#") : TEXT("."); } UE_LOG(LogTemp, Display, TEXT("EMBER floor %d %4d %s"), I, Z, *S); } } else if (W == TEXT("down")) Down(); else if (W == TEXT("up")) Ascend(); else if (W == TEXT("again")) { Recall(); G()->SpawnAll(); } else if (W == TEXT("w1") || W == TEXT("w2") || W == TEXT("w3")) { if (bOn && !G()->bAuto) Drain(W == TEXT("w1") ? 0 : W == TEXT("w2") ? 1 : 2); else { Mark(W.ToString()); if (bOn) { Recall(); G()->SpawnAll(); } } } else if (W == TEXT("drain")) { if (Sunk() < 3) Drain(Sunk()); } else if (W == TEXT("quench")) Douse(); else if (W == TEXT("valve")) Turn(); else if (W == TEXT("wall")) Unwall(); else if (W == TEXT("ember")) Ember(); else if (W == TEXT("bed")) Bed(Has(TEXT("ember"))); else if (W.ToString().StartsWith(TEXT("by"))) /* test: the pilgrim beside her, so and so many metres ahead and to her side; byp: behind the nearest pillar */ { if (auto* E = Cast<AEmDrake>(G()->Boss)) { const FVector O = E->Feet(), Fw = EmDir(E->Yaw), Sd(-Fw.Y, Fw.X, 0); FVector Q; if (W == TEXT("byp")) { double Bd = 1e9; for (const float A : { 45.f, 135.f, 212.f, 328.f }) for (const double Sg : { 1., -1. }) { const float R = FMath::DegreesToRadians(A); const FVector C0 = At(FMath::Cos(R) * 11.6, -3, Sg * FMath::Sin(R) * 11.6), Dv = (C0 - E->Head).GetSafeNormal2D(); FHitResult H; if (!GetWorld()->LineTraceSingleByObjectType(H, C0 + FVector(0, 0, 200) - Dv * 300, C0 + FVector(0, 0, 200), FCollisionObjectQueryParams(ECC_WorldStatic)) || ((C0 - O) | Fw) < 300) continue; const double L = FVector::Dist2D(C0, O); if (L < Bd) { Bd = L; Q = C0 + Dv * 190; } } if (Bd > 1e8) UE_LOG(LogTemp, Display, TEXT("EMBER no pillar ahead of her")); } else { TArray<FString> V_; W.ToString().ParseIntoArray(V_, TEXT(":")); Q = O + Fw * FCString::Atof(*V_[1]) * 100 + Sd * FCString::Atof(*V_[2]) * 100; } Q.Z = O.Z + 110; P()->SetActorLocation(Q); P()->Vel = FVector::ZeroVector; } } else if (W == TEXT("pierce")) { if (Quiet.IsValid()) CastChecked<AEmDrake>(Quiet.Get())->Pierce(); } else if (W == TEXT("tide")) { Tide = .001f; } else if (W == TEXT("nave")) Nave = 4.9f; else if (W == TEXT("rock")) { RockS = 1; RockT = 0; } else if (W == TEXT("vents")) { for (auto& Q : V) if (Q.Kind == EVent::Arena) Q.On = 7; } else if (W == TEXT("hatch")) Hatch(false); else if (W == TEXT("glass")) { for (auto& Q : Glass) Shatter(Q, false); } else if (W == TEXT("shade")) ShT = 0; else if (By.Contains(W)) { if (auto* E = By.FindRef(W).Get()) OnRouse(E); }
}

// ---------------------------------------------------------------- the breath of the mountain
void AEmCradle::Touch(AEmFighter* A, double H)
{
	auto* Gm = G(); auto* Pr = P(); const FVector F = A->Feet(), W(F.X, F.Y, H * 100); PlaySnd(TEXT("fireball_hit"), W, .8f, 1.25f); PlaySnd(TEXT("splash"), W, .9f, .8f); Spit(W, 16); for (int32 I = 0; I < 3; I++) Gm->Embers(W, 8, .5f, 3); Gm->Gleam(W + FVector(0, 0, 60), 30, 800, .5f); // up again, a third of all life gone; who is not of the fire burns
	if (A != Pr) { auto* E = CastChecked<AEmFoe>(A); if (E->D.bFire) return; if (E->Alive()) { FEmBlow B; B.Dir = FVector::UpVector; E->Die(B); } E->Dissolve = FMath::Max(E->Dissolve, .25f); E->St = 9; E->GetCharacterMovement()->DisableMovement(); return; }
	const float S = .3f * Pr->Tal("lava"); Pr->Hp -= Pr->MaxHp * S; Pr->HitsTaken++; Gm->HurtFlash = FMath::Min(1.f, S * 2.4f); Pr->ShakeCam(.6f); Gm->HitStop(.05f); Pr->UpperOff(.05f); Pr->Trail(false); Pr->bCrouch = false; Pr->Flash = 1; Cd = .3f; Pr->FallFrom = Pr->GetActorLocation().Z; Gm->Sound(TEXT("hurt_player"), Pr, .9f); UE_LOG(LogTemp, Display, TEXT("EMBER lava at (%.1f, %.1f, %.1f), hp %.0f"), Here(F).X, H, Here(F).Z, Pr->Hp);
	auto* M = Pr->GetCharacterMovement(); FVector C = Pr->GetActorLocation(); C.Z += H * 100 + 6 - F.Z; Pr->SetActorLocation(C, false, nullptr, ETeleportType::TeleportPhysics); if (Pr->Hp <= 0) { Pr->Hp = 0; Grave = H; bSunk = true; Pr->Die(); M->DisableMovement(); return; } Pr->Push = FVector::ZeroVector; const FVector Go = Pr->Vel; Pr->Set(EEm::Leap); Pr->Vel = Go; M->SetMovementMode(MOVE_Falling); M->Velocity.Z = 800; Pr->Play("air", .06f, 1.3f); Pr->Did.Add("lava");
}
// lifts whoever is in the air above it. H: metres above the hole at which one hangs; Soft: metres around it in which a fall is slowed
bool AEmCradle::Up(double X, double Yy, double Z, double R, double H, float Soft, bool bFlue, float Sp, float Dt)
{
	auto* Pr = P(); if (!Pr->Alive() || Pr->Ground()) return false; auto* M = Pr->GetCharacterMovement(); if (M->MovementMode != MOVE_Falling) return false; const FVector L = Here(Pr->Feet()); const double Dx = L.X - X, Dz = L.Z - Z, Q0 = FMath::Sqrt(Dx * Dx + Dz * Dz), Wide = Soft > 0 ? R * .6 * Cl((L.Y - Yy) / H) : 0; double Vz = M->Velocity.Z / 100;
	if (Wide > 0 && Q0 > R + .12 + Wide) { if (Q0 > Soft || L.Y < Yy - .5 || L.Y > Yy + H || Vz > -7) return false; Vz += (-7 - Vz) * (1 - FMath::Exp(-9 * Dt)); M->Velocity.Z = Vz * 100; if (Vz > -11) Pr->FallFrom = FMath::Min(Pr->FallFrom, float(Pr->GetActorLocation().Z + 150)); if (FMath::FRand() < Dt * 40) Steam(Pr->Feet() + FVector(Rr(-120, 120), Rr(-120, 120), -Rr(50, 250)), FVector(0, 0, Rr(2, 5)), Rr(.4f, .8f), Rr(.6f, 1.1f), .15f); if (T > SoftT) { SoftT = T + 2; Pr->G()->Sound(TEXT("whoosh_heavy"), Pr, .6f, .5f); } return false; }
	if (Q0 > R + .12 + Wide || L.Y < Yy - 1.2 || L.Y > Yy + H + 3 || !(Pr->State == EEm::Leap || Pr->State == EEm::Free || Pr->State == EEm::Stagger || Pr->State == EEm::Knock)) return false;
	const double Want = (bFlue && Pr->bCrouch ? -4.6 : FMath::Clamp((Yy + H - L.Y) * 2.6, -3., double(Sp))) + .35 * FMath::Sin(T * 2.2f); Vz += (Want + 18.6 * Dt - Vz) * (1 - FMath::Exp(-(Vz < -6 ? 7 : 4.4) * Dt)); M->Velocity.Z = Vz * 100; Pr->FallFrom = Pr->GetActorLocation().Z; bLift = true; if ((Pr->State == EEm::Free || Pr->State == EEm::Leap) && !Pr->bWish) { Pr->Vel *= FMath::Exp(-2.6f * Dt); Pr->Vel += FVector(-Dx, -Dz, 0) * Dt * 2.2; } return true;
}
void AEmCradle::Vent(FEmVent& Q, float Dt)
{
	auto* Gm = G(); auto* Pr = P(); const FVector L = Here(Pr->Feet()); const double Far = FVector2D(Q.X - L.X, Q.Z - L.Z).Size(); const bool bLive = (!Q.Lv.Num() || Q.Lv.Contains(K)) && SinkT < 0 && !Melt.IsValid() && !Has(TEXT("ember")), bNear = bLive && Far < 34 && FMath::Abs(Q.Y - L.Y) < 13; int32 S = 0; float W = 0, F = 0;
	if (bLive) { if (Q.Kind == EVent::White) { S = 1; W = Q.Id == TEXT("w0") && Gm->Boss && Gm->Boss->D.bDrake ? 0 : 1; } else if (Q.Kind == EVent::Arena) { Q.On = FMath::Max(0.f, Q.On - Dt); S = 1; W = Cl(Q.On * 2) * Cl((7 - Q.On) * 1.5f); } else { const float U = FMath::Fmod(T + Q.Ph, T7); if (U < WHITE) { S = 1; W = Cl(U * 2.4f) * Cl((WHITE - U) * 2.4f); } else if (U < WARN) S = 0; else if (U < FIRE) S = 2; else if (U < OUT_) { S = 3; F = Cl((U - FIRE) * 9) * Cl((OUT_ - U) * 4); } } }
	ShowPlume(Q.W, W * .9f); for (int32 I : Q.Sides) ShowPlume(I, W * .6f); if (Q.F >= 0) ShowPlume(Q.F, F); if (!bNear) { Q.S = S; return; } const FVector A = At(Q.X, Q.Y + .15, Q.Z);
	if (S != Q.S) { Q.S = S; if (S == 2) { PlaySnd(TEXT("magic_cast"), A, .55f, 1.9f); PlaySnd(TEXT("gate"), A, .3f, 2.4f); Gm->Circle(A, Q.R * 1.3f, .95f, 0); } else if (S == 3) { Q.Hit.Reset(); PlaySnd(TEXT("fireball_hit"), A, .9f, .75f, 4); if (Far < 9) Pr->ShakeCam(.25f); Gm->Gleam(A + FVector(0, 0, 135), 46, 1100, 1.7f); } else if (S == 1 && Q.Kind == EVent::Turn) PlaySnd(TEXT("whoosh_heavy"), A, .4f, .55f); }
	if (W > .3f) { if (FMath::FRand() < Dt * 12) Steam(A + FVector(Rr(-60, 60) * Q.R, Rr(-60, 60) * Q.R, Rr(0, 100)), FVector(Rr(-.3f, .3f), Rr(-.3f, .3f), Rr(4, 7)), Rr(.3f, .55f), Rr(.8f, 1.5f), .12f); Up(Q.X, Q.Y, Q.Z, Q.R, Q.H, Q.Soft, false, 9, Dt); if ((Q.Sn -= Dt) < 0) { Q.Sn = 1.7f; PlaySnd(TEXT("whoosh_heavy"), A, .16f, .42f, 2.4f); } }
	if (S == 2) { if (FMath::FRand() < Dt * 40) Gm->Sparks(A, FVector::UpVector, 1); if (FMath::FRand() < Dt * 14) Gm->Embers(A, 2, Q.R * .5f, 1.4f); } if (F > .1f && FMath::FRand() < Dt * 40) Gm->Embers(A, 3, Q.R * .5f, 6);
	if (F > .5f) for (auto* E : Bodies(At(Q.X, Q.Y + 1, Q.Z), Q.R + .8f)) { if (Q.Hit.Contains(E) || FVector::Dist2D(E->GetActorLocation(), A) > (Q.R + E->Radius * .5) * 100 || E->Feet().Z > (Q.Y + 4.6) * 100) continue; FVector D = (E->GetActorLocation() - A) * FVector(1, 1, 0); if (!D.Normalize()) D = -EmDir(E->Yaw); if (HurtBy(E, 100, D, A, true, true)) { Q.Hit.Add(E); E->Push = D * 6; } }
}
void AEmCradle::Breath(float Dt)
{
	auto* Gm = G(); auto* Pr = P(); const FVector L = Here(Pr->Feet()); Cd -= Dt; if (Hot > 0) { Hot = FMath::Max(0.f, Hot - Dt / (HotEbb > 0 ? 9 : 125)); if (Hot <= 0 && HotEbb > 0) { HotEbb = 0; Set("Was", LV[FMath::Max(0, K - 1)]); } Set("Hot", Hot); }
	if (SinkT >= 0) { SinkT += Dt; Y = Y0 + (Y1 - Y0) * Ease(SinkT / SinkD); Set("Lv", Y); if (SinkT >= SinkD) { SinkT = -1; Y = LV[K]; Set("Lv", LV[K]); } Sheets(); } if (Melt.IsValid()) Melt->Step(Dt, SinkT >= 0 ? Y : Y1); if (K == 3 && L.Y < 6 && !Has(TEXT("ember"))) for (auto& O : Pools) if (FMath::FRand() < Dt * 9) Spit(At(O.X + Rr(-.4f, .4f), FY[4] + .1, O.Z + Rr(-.4f, .4f)), 1, .65f);
	bLift = false; for (auto& Q : V) Vent(Q, Dt);
	{ const bool b = Has(TEXT("valve")); FlueK += ((b ? 1 : 0) - FlueK) * FMath::Min(1.f, Dt * 1.6f); for (int32 I : FlueP) ShowPlume(I, FlueK * .8f); if (bBars == b) { bBars = !b; for (auto& C : Bars) C->SetVisibility(!b); for (auto& C : BarS) On(C.Get(), !b); } if (b) { Up(23.2, FY[3] - .3, 23.2, 1.6 * .92, FY[0] - FY[3] + 2.6, 0, true, 6.8f, Dt); if (FVector2D(23.2 - L.X, 23.2 - L.Z).Size() < 11 && FMath::FRand() < Dt * 14) Steam(At(23.2 + Rr(-1, 1), L.Y + Rr(-3, 2), 23.2 + Rr(-1, 1)), FVector(0, 0, Rr(4, 7)), Rr(.3f, .6f), Rr(.7f, 1.3f), .12f); } }
	if (bLift && !bWasLift) { Gm->Sound(TEXT("whoosh_heavy"), Pr, .5f, .6f); Pr->Did.Add("steam"); } bWasLift = bLift;
	// ---- plates
	const bool bLive = SinkT < 0 && !Melt.IsValid() && !Has(TEXT("ember")); for (auto& C : Cr)
	{
		const bool b = bLive && C.K == K; C.M->SetVisibility(b); if (!b) { Put(C.D, false); continue; } if (C.T < 0) { if (Onto(C.D)) { C.T = 0; PlaySnd(TEXT("stone_crumble"), At(C.X, C.D.Y, C.Z), .5f, 1.7f); } } else if ((C.T += Dt) > 7.4f) C.T = -1;
		const float Q = C.T, Dy = Q < 0 ? 0 : Q < .7f ? -.03f * (Q / .7f) : Q < 2.4f ? -.03f - .62f * FMath::Pow((Q - .7f) / 1.7f, 1.5f) : Q < 6.4f ? -.9f : -.9f * (1 - (Q - 6.4f)); C.D.Y = LV[C.K] + .16 + FMath::Sin(T * .9f + C.Ph) * .02 + Dy; Put(C.D, C.D.Y > LV[C.K] - .02); C.M->SetWorldLocationAndRotation(At(C.X, C.D.Y, C.Z), EmRot(FMath::Sin(T * .7f + C.Ph) * .014f + (Q > 0 && Q < .7f ? Rr(-.01f, .01f) : 0), 0, FMath::Cos(T * .8f + C.Ph) * .014f)); C.I->SetScalarParameterValue(TEXT("Hot"), Q < 0 ? .22f + .08f * FMath::Sin(T + C.Ph) : Cl(.3f + Q * .4f)); if (Q > .2f && Q < 2.3f && FMath::FRand() < Dt * 14) Gm->Embers(At(C.X, LV[C.K] + .1, C.Z) + EmDir(Rr(0, 6.28f)) * C.R * 100, 1, .1f, 1.2f);
	}
	{ const bool b = bLive && K == Isle.K; Isle.M->SetVisibility(b); Isle.D.Y = LV[Isle.K] + .24 + FMath::Sin(T * .6f) * .03; Put(Isle.D, b); if (b) Isle.M->SetWorldLocation(At(Isle.X, Isle.D.Y, Isle.Z)); }
	{ const bool b = bLive && K == Raft.K; Raft.M->SetVisibility(b); if (b) { RaftT = FMath::Fmod(RaftT + Dt, 34.f); const double U = RaftT / 17, Q = .5 - .5 * FMath::Cos((U > 1 ? 2 - U : U) * PI), A = FMath::DegreesToRadians(166 + (14 - 166) * Q); Raft.D.X = FMath::Cos(A) * 9.4; Raft.D.Z = FMath::Sin(A) * 9.4; Raft.D.Y = LV[1] + .2 + FMath::Sin(T * .7f) * .025; } Put(Raft.D, b); if (b) Raft.M->SetWorldLocation(At(Raft.D.X, Raft.D.Y, Raft.D.Z)); }
	// ---- who is in it
	if (bLive || Y < L.Y - 1) { const double H = LavaAt(L.X, L.Z); if (H > -90 && Pr->Alive() && Cd <= 0 && L.Y < H + .04 && L.Y > H - 4 && Gm->bPlay) Touch(Pr, H); }
	for (auto* E : TArray<AEmFoe*>(Gm->Foes)) { if (E->IsHidden() || E->bGone || E->State == EEm::Wait || E->Dissolve > 0) continue; const FVector F = Here(E->Feet()); const double H = LavaAt(F.X, F.Z); if (H > -90 && F.Y < H + .02 && F.Y > H - 9 && !E->D.bFire) Touch(E, H); }
	if (bSunk) { if (!Pr->Alive()) { FVector C = Pr->GetActorLocation(); if (Pr->Feet().Z > (Grave - 1.1) * 100) C.Z -= Dt * 22; Pr->SetActorLocation(C); Pr->Dissolve = FMath::Min(1.f, Pr->Dissolve + Dt * .28f); if (FMath::FRand() < Dt * 30) Gm->Embers(FVector(C.X + Rr(-40, 40), C.Y + Rr(-40, 40), Grave * 100 + 5), 2, .2f, 1.4f); } else { bSunk = false; Grave = -1; Pr->Dissolve = 0; Pr->GetCharacterMovement()->SetMovementMode(MOVE_Falling); } }
	if (Pr->Ground() && Pr->Alive() && LavaAt(L.X, L.Z) < -90 && !InLava(K, L.X, L.Z) && !(K == 0 && FMath::Abs(L.Y - 27) < .1 && FVector2D(L.X, L.Z).Size() < 13.6)) { SafeP = Pr->Feet(); bSafe = true; }
	if (bFine && !Has(TEXT("ember")))
	{
		if ((SpatT -= Dt) < 0) { SpatT = Rr(.25, .8); for (int32 I = 0; I < 6; I++) { const double A = L.X + Rr(-14, 14), B = L.Z + Rr(-14, 14), H = LavaAt(A, B); if (H < -90 || FMath::Abs(H - L.Y) > 14 || FMath::Square(A - L.X) + FMath::Square(B - L.Z) < 4) continue; Spatter(At(A, H + .03, B), Rr(.5, 1.3)); break; } }
		if ((FootT -= Dt) < 0) { FootT = .09f; for (auto& Q : Fa) { if (Q.Lv.Num() && !Q.Lv.Contains(K)) continue; const double H = LavaAt(Q.Foot.X, Q.Foot.Y); if (H < -90 || FVector2D::Distance(Q.Foot, FVector2D(L.X, L.Z)) > 26 || FMath::Abs(H - L.Y) > 14) continue; const FVector W = At(Q.Foot.X, H + .05, Q.Foot.Y); for (int32 I = 0; I < 2; I++) { AEmFx::FBit B; const float An = Rr(0, 6.283); B.P = W + FVector(FMath::Cos(An), FMath::Sin(An), 0) * Rr(20, 60); B.V = FVector(FMath::Cos(An) * Rr(40, 170), FMath::Sin(An) * Rr(40, 170), Rr(120, 330)); B.Life = Rr(.4, .9); B.Size = Rr(1, 3); B.Grav = 620; B.Drag = .3f; B.C = FLinearColor(7, 1.6f, .16f) * Gm->Lit; B.Len = .6f; B.Floor = W.Z - 20; Gm->Fx->Add(0, B); } if (FMath::FRand() < .12f) Gm->Dust(W, 1, .5f); } }
	}
	if (FMath::FRand() < Dt * 9 && !Has(TEXT("ember"))) for (int32 I = 0; I < 4; I++) { const double A = L.X + Rr(-13, 13), B = L.Z + Rr(-13, 13), H = LavaAt(A, B); if (H < -90 || FMath::Abs(H - L.Y) > 14) continue; const FVector W = At(A, H + .05, B); Gm->Embers(W, 3, .3f, 2.6f); if (FMath::FRand() < .35f && FVector::Dist(W, Pr->Feet()) < 900) PlaySnd(TEXT("splash"), W, .1f, .5f); break; }
}

// ---------------------------------------------------------------- frame
void AEmCradle::Frame(float Dt)
{
	auto* Gm = G(); auto* Pr = P(); const FVector L = Here(Pr->Feet()); Breath(Dt); Traps(Dt); Dousing(Dt); Folk(Dt); for (auto& Q : Wh) if (Q.A != Q.To) { Q.A = FMath::Min(Q.To, Q.A + Dt * 2.6f); Q.G->SetRelativeRotation(EmRot(0, 0, Q.A)); }
	// first sight of the crater: something large passes below the crust
	if (Nave > 0 && Gm->bPlay && K == 0) { Nave += Dt; const float U = Nave - 5; if (U > 0) { const float Q = U / 7; UKismetMaterialLibrary::SetVectorParameterValue(this, Mpc, "Dark", FLinearColor(12 - Q * 26, -3 + FMath::Sin(Q * 3) * 5, -1.25f + Q * .5f, FMath::Min(1.f, U) * Cl(7 - U))); if (U - Dt <= 0) { PlaySnd(TEXT("boss_roar"), At(0, 24, 0), .5f, .42f, 14); Pr->ShakeCam(.25f); } if (U > 7) { Nave = 0; UKismetMaterialLibrary::SetVectorParameterValue(this, Mpc, "Dark", FLinearColor(0, 0, 0, 0)); } } }
	if (FMath::FRand() < Dt * 26) { const bool bAsh = L.Y > 33 || (FVector2D(L.X, L.Z).Size() < 12 && FMath::FRand() < .5f); const FVector W = Pr->Feet() + FVector(Rr(-1000, 1000), Rr(-1000, 1000), bAsh ? Rr(0, 600) : Rr(-100, 400)); AEmFx::FBit B; B.P = W; B.V = bAsh ? FVector(Rr(-40, 0), Rr(-10, 30), Rr(-70, -30)) : FVector(Rr(-10, 10), Rr(-10, 10), Rr(5, 30)); B.Life = Rr(3, 7); B.Size = bAsh ? Rr(.6f, 1.6f) : Rr(.4f, .8f); B.C = bAsh ? FLinearColor(.12f, .115f, .11f) : FLinearColor(2.6f, .7f, .12f); B.Len = .4f; Gm->Fx->Add(bAsh ? 1 : 0, B); }
	if ((Rum -= Dt) < 0) { Rum = Rr(24, 50); if (!Gm->Boss && !Has(TEXT("ember"))) { PlaySnd(TEXT("troll_roar"), At(0, Y, 0), .22f, .4f, 16); PlaySnd(TEXT("stone_crumble"), At(0, Y, 0), .25f, .4f, 14); Pr->ShakeCam(.12f); } }
}
