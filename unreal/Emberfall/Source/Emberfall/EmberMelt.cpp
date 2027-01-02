#include "EmberMelt.h"
#include "EmberCradle.h"
#include "EmberTouch.h"
#include "Async/ParallelFor.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "RenderUtils.h"

static constexpr float DRY = .004f, VISC = .009f, SUB = 1 / 200.f, SUB_SMALL = 1 / 130.f; // a telephone: fewer and wider cells, and steps just as much longer
static float Yield(float Heat) { return .018f + .05f * (1 - Heat); } // a skin thinner than this stays where it is: the cooler, the thicker it has to be to run
static float Sm(float A, float B, float X) { X = FMath::Clamp((X - A) / (B - A), 0.f, 1.f); return X * X * (3 - 2 * X); }
// full floats where the device can blend between them, half ones elsewhere: the lava would stand in steps, or not at all
static EPixelFormat Fmt() { return UE::PixelFormat::HasCapabilities(PF_A32B32G32R32F, EPixelFormatCapabilities::TextureFilterable) ? PF_A32B32G32R32F : PF_FloatRGBA; }
static UTexture2D* Sheet4(int32 N) { auto* T = UTexture2D::CreateTransient(N, N, Fmt()); T->SRGB = false; T->Filter = TF_Bilinear; T->AddressX = T->AddressY = TA_Clamp; T->NeverStream = true; T->UpdateResource(); return T; }

AEmMelt::AEmMelt() { PrimaryActorTick.bCanEverTick = false; SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root"))); }
bool AEmMelt::Can(int32 Effects) { return (Effects > 0 || EmSmall()) && GPixelFormats[Fmt()].Supported; }

void AEmMelt::Ground(AEmCradle* Of, double From, double To, double Radius, double Inner)
{
	const int32 M = N * N;
	for (auto* A : { &B, &D, &D1, &K, &Mx, &Mz, &Crust, &Heat, &T0, &T1, &Zs, &Suck, &Rt, &Fm, &H2, &D2 }) A->Init(0, M); for (auto* A : { &U, &W, &U1, &W1 }) A->Init(0, M); In.Init(0, M); Hid.Init(0, M); Post.Init(0, M); Hf.Init(1, M); PixA.SetNum(M); PixB.SetNum(M);
	// ---- the ground: what a plumb line meets
	FCollisionQueryParams Q; Q.AddIgnoredActor(Of); Q.bTraceComplex = true; const FCollisionObjectQueryParams Oq(ECC_WorldStatic); auto* Wd = GetWorld();
	const float Open = To > 0 ? To - .3f : To + 1.5f; /* something whose underside lies higher than this spans the lava, which runs through below it */
	ParallelFor(N, [&](int32 J) { for (int32 I = 0; I < N; I++) { const int32 C = At(I, J); const float X = Cx(I), Z = Cx(J), R = FMath::Sqrt(X * X + Z * Z); if (R > Radius) { B[C] = 999; continue; } In[C] = 1; FHitResult H; const double Y0 = R > Inner ? FMath::Min(From + .4, To > 0 ? 99 : 1.2) : From + .4; B[C] = Low; if (!Wd->LineTraceSingleByObjectType(H, Of->Plan(X, Y0, Z), Of->Plan(X, Low, Z), Oq, Q)) continue; const float Hi = H.ImpactPoint.Z / 100; B[C] = Hi; if (Hi <= Open) continue; float Yu = Low; for (int32 Go = 0; Go < 6 && Yu < Hi - .1f; Go++) { if (!Wd->LineTraceSingleByObjectType(H, Of->Plan(X, Yu, Z), Of->Plan(X, Hi - .05, Z), Oq, Q)) break; Yu = H.ImpactPoint.Z / 100; if (Yu > Open) { Rt[C] = Hi; B[C] = Low; if (Wd->LineTraceSingleByObjectType(H, Of->Plan(X, Yu - .03, Z), Of->Plan(X, Low, Z), Oq, Q)) B[C] = H.ImpactPoint.Z / 100; break; } Yu += .03f; } } });
	// single cells that were read otherwise than all around them would be a gutter in the middle of a stair: everything would run to them and pour there
	for (int32 Go = 0; Go < 4; Go++) { const TArray<float> R0 = Rt, B0 = B; for (int32 J = 1; J < N - 1; J++) for (int32 I = 1; I < N - 1; I++) { const int32 C = At(I, J); if (!In[C]) continue; const float Hi = R0[C] != 0 ? R0[C] : B0[C]; if (Hi <= Open) continue; int32 Rn = 0, Gn = 0; float Lo = 999; for (int32 O = 0; O < 9; O++) { const int32 Q1 = C + O % 3 - 1 + (O / 3 - 1) * N; if (O == 4 || !In[Q1]) continue; if (R0[Q1] != 0) { if (FMath::Abs(R0[Q1] - Hi) < .6f) { Rn++; Lo = FMath::Min(Lo, B0[Q1]); } } else if (FMath::Abs(B0[Q1] - Hi) < .6f) Gn++; } if (R0[C] == 0 && Rn > 4) { Rt[C] = Hi; B[C] = Lo; } else if (R0[C] != 0 && Gn > 4) { Rt[C] = 0; B[C] = Hi; } } }
	// small tops, such as pillars: to a plumb line they are one block, to the eye columns of many heights, and a skin would float over them
	{ TArray<uint8> Seen; Seen.Init(0, M); TArray<int32> Me; auto Hi = [&](int32 C) { return Rt[C] != 0 ? Rt[C] : B[C]; }; for (int32 S = 0; S < M; S++) { if (Seen[S] || !In[S] || Hi(S) < To + .3) continue; Me.Reset(); Me.Add(S); Seen[S] = 1; for (int32 Q1 = 0; Q1 < Me.Num(); Q1++) { const int32 C = Me[Q1]; for (int32 O : { C + 1, C - 1, C + N, C - N }) if (O >= 0 && O < M && !Seen[O] && In[O] && FMath::Abs(Hi(O) - Hi(C)) < .6f && Hi(O) >= To + .3) { Seen[O] = 1; Me.Add(O); } } if (Me.Num() * Dx * Dx < 3) for (int32 C : Me) Post[C] = 1; } }
}
void AEmMelt::Canvas(AEmCradle* Of)
{
	const int32 M = N * N;
	// ---- a sheet as fine as the grid; its heights are read from the picture of the liquid
	TexA = Sheet4(N); TexB = Sheet4(N); Sheet = NewObject<UProceduralMeshComponent>(this); Sheet->SetupAttachment(RootComponent); Sheet->SetCollisionEnabled(ECollisionEnabled::NoCollision); Sheet->SetCastShadow(false); Sheet->SetCanEverAffectNavigation(false); Sheet->bUseAsyncCooking = true; Sheet->SetAffectDistanceFieldLighting(false); Sheet->SetVisibleInRayTracing(false);
	TArray<FVector> V, Nn; TArray<int32> Ix; TArray<FVector2D> Uv; TArray<FColor> Co; TArray<FProcMeshTangent> Ta; V.SetNumUninitialized(M + 2); Uv.SetNumUninitialized(M + 2); Nn.Init(FVector::UpVector, M + 2); for (int32 J = 0; J < N; J++) for (int32 I = 0; I < N; I++) { V[At(I, J)] = FVector(Cx(I) * 100, Cx(J) * 100, 0); Uv[At(I, J)] = FVector2D((I + .5) / N, (J + .5) / N); }
	V[M] = FVector(0, 0, 1500); V[M + 1] = FVector(0, 0, -1500); Uv[M] = Uv[M + 1] = FVector2D::ZeroVector; Ix.Reserve(M * 6); for (int32 J = 0; J + 1 < N; J++) for (int32 I = 0; I + 1 < N; I++) { const int32 A = At(I, J), R = A + 1, L = A + N, O = L + 1; if (!In[A] && !In[R] && !In[L] && !In[O]) continue; if ((I + J) & 1) Ix.Append({ A, L, R, R, L, O }); else Ix.Append({ A, L, O, A, O, R }); }
	Sheet->CreateMeshSection(0, V, Ix, Nn, Uv, Co, Ta, false); Sheet->RegisterComponent(); Sheet->SetWorldLocation(Of->Plan(0, Mid, 0));
	Mat = UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Emberfall/Mat/M_melt.M_melt")), this); Mat->SetTextureParameterValue(TEXT("TA"), TexA); Mat->SetTextureParameterValue(TEXT("TB"), TexB); Mat->SetScalarParameterValue(TEXT("Cell"), Dx); Mat->SetScalarParameterValue(TEXT("Size"), N); Sheet->SetMaterial(0, Mat);
	Ism = NewObject<UInstancedStaticMeshComponent>(this); Ism->SetupAttachment(RootComponent); Ism->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"))); Ism->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Emberfall/Mat/M_gob.M_gob"))); Ism->NumCustomDataFloats = 2; Ism->SetCollisionEnabled(ECollisionEnabled::NoCollision); Ism->SetCastShadow(false); Ism->SetCanEverAffectNavigation(false); Ism->SetAffectDistanceFieldLighting(false); Ism->SetVisibleInRayTracing(false); Ism->SetGenerateOverlapEvents(false); Ism->RegisterComponent();
	if (bTide) return;
	// the skins on stairs and bridges lie over the liquid: a sheet of their own
	TexC = Sheet4(N); TexD = Sheet4(N); Skin = NewObject<UProceduralMeshComponent>(this); Skin->SetupAttachment(RootComponent); Skin->SetCollisionEnabled(ECollisionEnabled::NoCollision); Skin->SetCastShadow(false); Skin->SetCanEverAffectNavigation(false); Skin->bUseAsyncCooking = true; Skin->SetAffectDistanceFieldLighting(false); Skin->SetVisibleInRayTracing(false); Skin->CreateMeshSection(0, V, Ix, Nn, Uv, Co, Ta, false); Skin->RegisterComponent(); Skin->SetWorldLocation(Of->Plan(0, Mid, 0));
	Mat2 = UMaterialInstanceDynamic::Create(Mat->Parent, this); Mat2->SetTextureParameterValue(TEXT("TA"), TexC); Mat2->SetTextureParameterValue(TEXT("TB"), TexD); Mat2->SetScalarParameterValue(TEXT("Cell"), Dx); Mat2->SetScalarParameterValue(TEXT("Size"), N); Mat2->SetScalarParameterValue(TEXT("Cut"), 1.7f); Skin->SetMaterial(0, Mat2);
}
void AEmMelt::Begin(AEmCradle* Of, double From, double To, double HalfSize, double Radius, double Inner, const TArray<FDrain>& Out)
{
	const double T = FPlatformTime::Seconds(); if (EmSmall()) { N = 160; MostG = 1500; } Of_ = Of; Half = HalfSize; Dx = 2 * Half / N; Low = To - 3; Mid = (From + To) / 2; Want = From; Drains = Out; Rs.Initialize(int32(From * 10)); Ground(Of, From, To, Radius, Inner); const int32 M = N * N;
	for (int32 C = N; C < N * N - N; C++) if (Rt[C] != 0) Roof.Add(C);
	float Sum = 0; int32 Ground = 0; for (int32 J = 0; J < N; J++) for (int32 I = 0; I < N; I++) { const int32 C = At(I, J); if (!In[C]) continue; Ground += B[C] > To + .1; for (auto& O : Drains) { const float R = FVector2f(Cx(I) - O.C.X, Cx(J) - O.C.Y).Size() / O.R; if (R < 1) { const float S = FMath::Square(1 - R * R); Suck[C] = FMath::Max(Suck[C], S); } } if (To < 0 && FMath::Square(Cx(I)) + FMath::Square(Cx(J)) > 252) Suck[C] = FMath::Max(Suck[C], .2f); /* the moat of the cradle leads away too */ Sum += Suck[C] * Dx * Dx; D[C] = FMath::Max(0.f, float(From) - B[C]); Crust[C] = 1; Heat[C] = 1; } SuckSum = FMath::Max(.1f, Sum);
	Canvas(Of);
	// ---- plates that broke off the crust, no two in step
	for (int32 I = 0, Try = 0; I < 40 && Try < 900; Try++) { const float An = Rs.FRand() * 6.283f, Ra = FMath::Sqrt(Rs.FRand()) * (Inner - 1.4f), X = FMath::Cos(An) * Ra, Z = FMath::Sin(An) * Ra, S = .22f + 1.15f * FMath::Square(Rs.FRand()); bool bFree = Grab(D, X, Z) > 1; for (auto& O : Slabs) if (FVector2f(O.P.X - X, O.P.Z - Z).Size() < O.R + S) bFree = false; if (!bFree) continue; I++;
		FSlab L; L.C = Plate(S); L.P = FVector3f(X, From - .05f, Z); L.V = FVector3f::ZeroVector; L.R = S; L.Yaw = 0; Slabs.Add(L); }
	Step(1e-4f, From); WorstMs = 0; UE_LOG(LogTemp, Display, TEXT("EMBER melt: %d cells of %.1f cm, %d of them ground that will rise, %d plates, %d cells spanned, %s floats, ready in %.0f ms"), M, Dx * 100, Ground, Slabs.Num(), Roof.Num(), Fmt() == PF_FloatRGBA ? TEXT("half") : TEXT("full"), (FPlatformTime::Seconds() - T) * 1000);
}
// a piece of crust: a broken outline, a thick rim
UProceduralMeshComponent* AEmMelt::Plate(float R)
{
	auto* C = NewObject<UProceduralMeshComponent>(this); C->SetupAttachment(RootComponent); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetGenerateOverlapEvents(false); C->SetCanEverAffectNavigation(false); C->SetVisibleInRayTracing(false); C->bUseAsyncCooking = true; C->SetAffectDistanceFieldLighting(false);
	const int32 M = 7 + Rs.RandHelper(5); const float Th = .05f + R * .1f, Sx = Rs.FRandRange(.62f, 1), Tu = Rs.FRand() * 6.283f; TArray<FVector> Ri; for (int32 I = 0; I < M; I++) { const float A = (I + Rs.FRandRange(-.32f, .32f)) / M * 6.283f, Ra = R * Rs.FRandRange(.72f, 1.1f); const FVector2D P(FMath::Cos(A) * Ra, FMath::Sin(A) * Ra * Sx); Ri.Add(FVector(P.X * FMath::Cos(Tu) - P.Y * FMath::Sin(Tu), P.X * FMath::Sin(Tu) + P.Y * FMath::Cos(Tu), Th * Rs.FRandRange(.1f, .7f)) * 100); }
	TArray<FVector> V, Nn; TArray<int32> Ix; TArray<FVector2D> Uv; TArray<FColor> Co; TArray<FProcMeshTangent> Ta; auto Tri = [&](const FVector& A, const FVector& B_, const FVector& D_, uint8 Ea, uint8 Eb, uint8 Ed) { FVector Q = FVector::CrossProduct(D_ - A, B_ - A).GetSafeNormal(); for (auto& P : { A, B_, D_ }) { Ix.Add(V.Add(P)); Nn.Add(Q); Uv.Add(FVector2D(P.X, P.Y) / 100); } Co.Add(FColor(Ea, 0, 0)); Co.Add(FColor(Eb, 0, 0)); Co.Add(FColor(Ed, 0, 0)); };
	const FVector Mi(0, 0, Th * 55); for (int32 I = 0; I < M; I++) { const FVector A = Ri[I], O = Ri[(I + 1) % M], A1 = FMath::Lerp(Mi, A, .72f), O1 = FMath::Lerp(Mi, O, .72f), Dn(0, 0, -Th * 160), A2 = A * FVector(.9f, .9f, 1) + Dn, O2 = O * FVector(.9f, .9f, 1) + Dn; Tri(Mi, O1, A1, 0, 0, 0); Tri(A1, O1, O, 0, 0, 120); Tri(A1, O, A, 0, 120, 120); Tri(A, O, O2, 120, 120, 255); Tri(A, O2, A2, 120, 255, 255); }
	C->CreateMeshSection(0, V, Ix, Nn, Uv, Co, Ta, false); C->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Emberfall/Mat/M_slab.M_slab"))); C->RegisterComponent(); return C;
}
// ---- what the falling lava leaves on a bridge: a film that creeps to the edges and runs off them in threads
void AEmMelt::Film(float Dt)
{
	const float A = Dx * Dx; for (int32 C : Roof) { const float E = B[C] + D[C]; if (E > Rt[C]) { Fm[C] = -1; continue; } if (Fm[C] < 0) { Fm[C] = .075f; Hf[C] = 1; D[C] = FMath::Max(0.f, D[C] - .075f); } float F = Fm[C]; Hf[C] += (.12f - Hf[C]) * Dt * (F > .05f ? .35f : .6f); const float Ye = Yield(Hf[C]); if (F <= Ye) continue; for (int32 O : { C + 1, C - 1, C + N, C - N }) { if (!In[O]) continue; if (Rt[O] != 0 && Rt[O] > Rt[C] - .4f) { if (Fm[O] < 0) continue; const float Q = FMath::Clamp((Rt[C] + F - Rt[O] - FMath::Max(0.f, Fm[O])) * .22f, -FMath::Max(0.f, Fm[O] - Yield(Hf[O])) * .2f, FMath::Max(0.f, F - Ye) * .2f); if (Rt[O] > Rt[C] + F || Rt[C] > Rt[O] + Fm[O] + .1f) { if (Q > 0 && Rt[C] > Rt[O]) { F -= Q; Fm[O] += Q; } continue; } F -= Q; Fm[O] += Q; continue; }
			const float Take = FMath::Max(0.f, F - Ye) * FMath::Min(.5f, Dt * (1.6f + F * 16)) * A, Unit = Rs.FRandRange(.0004f, .003f); F -= Take / A; if (Rs.FRand() > Take / Unit) continue; const FVector3f Di(O == C + 1 ? 1 : O == C - 1 ? -1 : 0, 0, O == C + N ? 1 : O == C - N ? -1 : 0); Spill(FVector3f(Cx(C % N) + Rs.FRandRange(-.5f, .5f) * Dx, Rt[C] + F * .5f, Cx(C / N) + Rs.FRandRange(-.5f, .5f) * Dx) + Di * Dx * .7f, Di * Rs.FRandRange(.15f, .7f) + FVector3f(0, Rs.FRandRange(-.4f, 0), 0), Unit, FMath::Max(.5f, Hf[C])); Shed++; }
		Fm[C] = F; }
}
float AEmMelt::Grab(const TArray<float>& A, float X, float Z) const { const float I = FMath::Clamp((X + Half) / Dx - .5f, 0.f, N - 1.001f), J = FMath::Clamp((Z + Half) / Dx - .5f, 0.f, N - 1.001f); const int32 I0 = I, J0 = J; const float F = I - I0, H = J - J0; const int32 C = At(I0, J0); return FMath::Lerp(FMath::Lerp(A[C], A[C + 1], F), FMath::Lerp(A[C + N], A[C + N + 1], F), H); }
float AEmMelt::Top(float X, float Z) const { return Grab(Zs, X, Z); }

// ---- one small step of the height field. U[c]: the speed through the face between c-1 and c, W[c]: between c-N and c
void AEmMelt::Flow(float Dt)
{
	const float Most = Dx / Dt * .45f;
	// carried by itself
	ParallelFor(N, [&](int32 J) { for (int32 I = 0; I < N; I++) { const int32 C = At(I, J); if (!In[C] || I < 1 || J < 1 || I > N - 2 || J > N - 2) { U1[C] = W1[C] = 0; continue; }
		{ const float Vx = U[C], Vz = (W[C] + W[C - 1] + W[C + N] + W[C + N - 1]) * .25f; U1[C] = FMath::Abs(Vx) + FMath::Abs(Vz) < 1e-4f ? Vx : Grab(U, Cx(I) - Vx * Dt, Cx(J) - Vz * Dt); }
		{ const float Vz = W[C], Vx = (U[C] + U[C + 1] + U[C - N] + U[C - N + 1]) * .25f; W1[C] = FMath::Abs(Vx) + FMath::Abs(Vz) < 1e-4f ? Vz : Grab(W, Cx(I) - Vx * Dt, Cx(J) - Vz * Dt); } } });
	// pulled by its own slope, held back by its toughness: a thin skin creeps, a deep stream runs
	auto Face = [&](float V, int32 L, int32 R) { if (!In[L] || !In[R]) return 0.f; const float Dl = D[L], Dr = D[R]; if (Dl < DRY && Dr < DRY) return 0.f; float El = B[L] + Dl, Er = B[R] + Dr; if (El > Er) { if (Dl < DRY || El <= B[R]) return 0.f; Er = FMath::Max(Er, B[L]); } else { if (Dr < DRY || Er <= B[L]) return 0.f; El = FMath::Max(El, B[R]); }
		V -= Gv * Dt * (Er - El) / Dx; const float H = V > 0 ? Dl : Dr; V /= 1 + Dt * (3 * VISC / FMath::Max(H * H, 1e-5f) + .06f + .05f * FMath::Abs(V) / FMath::Max(H, .05f)); const float Ye = Yield(Heat[V > 0 ? L : R]); return FMath::Clamp(V * Sm(Ye * .8f, Ye * 1.5f, H), -Most, Most); };
	ParallelFor(N, [&](int32 J) { for (int32 I = 0; I < N; I++) { const int32 C = At(I, J); U[C] = I ? Face(U1[C], C - 1, C) : 0; W[C] = J ? Face(W1[C], C - N, C) : 0; } });
	// and its toughness evens out what neighbours do: no combs at the brink of the whirl
	const float Ev = FMath::Min(.2f, .16f * Dt / (Dx * Dx)); auto Even = [&](TArray<float>& A, TArray<float>& O) { ParallelFor(N, [&](int32 J) { for (int32 I = 0; I < N; I++) { const int32 C = At(I, J); if (!In[C] || I < 1 || J < 1 || I > N - 2 || J > N - 2 || A[C] == 0) { O[C] = A[C]; continue; } float S = 0; int32 M = 0; for (int32 Q : { C - 1, C + 1, C - N, C + N }) if (A[Q] != 0) { S += A[Q]; M++; } O[C] = A[C] + (S - M * A[C]) * Ev; } }); Swap(A, O); }; Even(U, U1); Even(W, W1);
	// no cell gives more than it has
	const float S = Dt / Dx; ParallelFor(N - 1, [&](int32 J) { for (int32 I = 0; I < N - 1; I++) { const int32 C = At(I, J); if (!In[C]) { K[C] = 0; continue; } const float Out = (FMath::Max(0.f, -U[C]) + FMath::Max(0.f, U[C + 1]) + FMath::Max(0.f, -W[C]) + FMath::Max(0.f, W[C + N])) * S; K[C] = Out > 1 ? 1 / Out : 1; } });
	auto Fx = [&](float V, int32 L, int32 R) { return V > 0 ? V * D[L] * K[L] : V * D[R] * K[R]; };
	ParallelFor(N - 1, [&](int32 J) { for (int32 I = 1; I < N - 1; I++) { const int32 C = At(I, J); if (!In[C] || !J) { D1[C] = 0; continue; } D1[C] = FMath::Max(0.f, D[C] + S * (Fx(U[C], C - 1, C) - Fx(U[C + 1], C, C + 1) + Fx(W[C], C - N, C) - Fx(W[C + N], C, C + N))); } }); Swap(D, D1);
}
// ---- crust, heat and the place every bit of the surface came from go with the stream
void AEmMelt::Carry(float Dt)
{
	auto Go = [&](TArray<float>& A) { ParallelFor(N, [&](int32 J) { for (int32 I = 0; I < N; I++) { const int32 C = At(I, J); if (!In[C] || I > N - 2 || J > N - 2) { T0[C] = A[C]; continue; } const float Vx = (U[C] + U[C + 1]) * .5f, Vz = (W[C] + W[C + N]) * .5f; T0[C] = Grab(A, Cx(I) - Vx * Dt, Cx(J) - Vz * Dt); } }); Swap(A, T0); }; Go(Crust); Go(Heat); Go(Mx); Go(Mz);
	ParallelFor(N, [&](int32 J) { for (int32 I = 1; I < N - 1; I++) { const int32 C = At(I, J); if (!In[C] || J < 1 || J > N - 2) continue; const float Ux = (U[C + 1] - U[C]) / Dx, Wz = (W[C + N] - W[C]) / Dx, Sh = (U[C + N] - U[C - N] + W[C + 1] - W[C - 1]) / (2 * Dx), Tear = FMath::Sqrt(Ux * Ux + Wz * Wz + Sh * Sh * .5f); Mx[C] += (U[C] + U[C + 1]) * .5f * Dt; Mz[C] += (W[C] + W[C + N]) * .5f * Dt;
		Crust[C] = FMath::Clamp(Crust[C] - Dt * .6f * FMath::Max(0.f, Tear - (bTide ? 1.4f : .45f)) + Dt * (D[C] < .12f ? (bTide ? .9f : .32f) : Stiff) * (Hard - Crust[C]), 0.f, 1.f); const float To = (.1f + .9f * Sm(.03f, .4f, D[C])) * Warm; Heat[C] += (To - Heat[C]) * FMath::Min(1.f, Dt * (To < Heat[C] ? (bTide ? 1.6f : .55f) : .9f)); if (bTide) { const float S = 1 - Dt * .8f; Mx[C] *= S; Mz[C] *= S; } /* it runs long and in circles: its grain would be drawn out into threads */ } });
}
void AEmMelt::Spill(const FVector3f& P, const FVector3f& V, float Vol, float H) { if (Gobs.Num() >= MostG) return; FGob G; G.P = P; G.V = V; G.Vol = Vol; G.R = FMath::Pow(Vol * .2387f, 1 / 3.f) * (bTide ? .5f : 1); G.Heat = bTide ? H * .58f : H; Gobs.Add(G); }
// ---- drops: what has left the height field
void AEmMelt::Drops(float Dt)
{
	// over an edge: part of the stream takes to the air, and the height field loses just as much
	for (int32 J = 2; J < N - 2; J++) for (int32 I = 2; I < N - 2; I++) { const int32 C = At(I, J); if (!In[C] || D[C] < Yield(Heat[C])) continue; const float E = B[C] + D[C]; for (int32 Q = 0; Q < 4; Q++) { const int32 O = Q == 0 ? C + 1 : Q == 1 ? C - 1 : Q == 2 ? C + N : C - N; if (!In[O]) continue; const float Fall = B[C] - B[O] - D[O]; if (Fall < .5f) continue; const float V = Q == 0 ? U[C + 1] : Q == 1 ? -U[C] : Q == 2 ? W[C + N] : -W[C]; if (V <= .02f) continue; const float Take = FMath::Min(D[C] * .4f, V * D[C] * Dt / Dx * .55f) * Dx * Dx, Unit = Rs.FRandRange(.0006f, .0045f); if (Rs.FRand() > Take / Unit) continue;
		const float Vol = FMath::Min(Unit, D[C] * Dx * Dx * .8f); D[C] -= Vol / (Dx * Dx); const FVector3f Di(Q == 0 ? 1 : Q == 1 ? -1 : 0, 0, Q == 2 ? 1 : Q == 3 ? -1 : 0); Spill(FVector3f(Cx(I), E, Cx(J)) + Di * Dx * .6f + FVector3f(Rs.FRandRange(-.5f, .5f) * Dx, 0, Rs.FRandRange(-.5f, .5f) * Dx), Di * (V + Rs.FRandRange(.1f, .5f)) + FVector3f(0, Rs.FRandRange(-.2f, .3f), 0), Vol, FMath::Max(.55f, Heat[C])); Shed++; } }
	// streams that run into each other throw some of it up
	for (int32 T = 0; T < (bTide ? 900 : EmSmall() ? 1150 : 2600); T++) { const int32 I = 2 + Rs.RandHelper(N - 4), J = 2 + Rs.RandHelper(N - 4), C = At(I, J); if (!In[C] || D[C] < .25f) continue; const float Dv = (U[C + 1] - U[C] + W[C + N] - W[C]) / Dx, Sp = FMath::Sqrt(FMath::Square(U[C]) + FMath::Square(W[C])); if (-Dv < 2.2f || Sp < 1.2f || Rs.FRand() > (-Dv - 2) * .12f) continue; for (int32 Q = 0, M = 2 + Rs.RandHelper(5); Q < M; Q++) { const float Vol = Rs.FRandRange(.0004f, .005f); D[C] -= Vol / (Dx * Dx); Spill(FVector3f(Cx(I) + Rs.FRandRange(-.15f, .15f), B[C] + D[C] + .05f, Cx(J) + Rs.FRandRange(-.15f, .15f)), FVector3f(U[C] * .6f + Rs.FRandRange(-1.1f, 1.1f), Rs.FRandRange(1, 2.6f) + FMath::Min(3.f, -Dv * .32f), W[C] * .6f + Rs.FRandRange(-1.1f, 1.1f)), Vol, 1); } D[C] = FMath::Max(0.f, D[C]); }
	// neighbours pull at each other: threads and clots, not grains
	constexpr float Reach = .26f; TMap<FIntVector, TArray<int32, TInlineAllocator<8>>> Cells; Cells.Reserve(Gobs.Num()); auto Key = [](const FVector3f& P) { return FIntVector(FMath::FloorToInt(P.X / Reach), FMath::FloorToInt(P.Y / Reach), FMath::FloorToInt(P.Z / Reach)); }; for (int32 I = 0; I < Gobs.Num(); I++) Cells.FindOrAdd(Key(Gobs[I].P)).Add(I);
	TArray<FVector3f> Nv; Nv.SetNumUninitialized(Gobs.Num()); ParallelFor(Gobs.Num(), [&](int32 I) { const auto& G = Gobs[I]; FVector3f Sv(0), F(0); float Sw = 0; const FIntVector Ke = Key(G.P); for (int32 Q = 0; Q < 27; Q++) if (const auto* L = Cells.Find(Ke + FIntVector(Q % 3 - 1, Q / 3 % 3 - 1, Q / 9 - 1))) for (int32 O : *L) if (O != I) { const FVector3f X = Gobs[O].P - G.P; const float R = X.Size(); if (R >= Reach || R < 1e-4f) continue; const float We = 1 - R / Reach, Rest = (G.R + Gobs[O].R) * .8f; Sv += (Gobs[O].V - G.V) * We; Sw += We; F += X / R * (R > Rest ? 14.f * We : -60.f * (Rest - R) / Rest); } Nv[I] = G.V + (Sw > 0 ? Sv / Sw * FMath::Min(.5f, Sw * Dt * 9) : FVector3f(0)) + F.GetClampedToMaxSize(40) * Dt; });
	for (int32 I = Gobs.Num() - 1; I >= 0; I--) { auto& G = Gobs[I]; G.V = Nv[I]; G.V.Y -= Gv * Dt; G.V *= 1 - .08f * Dt; G.P += G.V * Dt; G.Age += Dt; G.Heat = FMath::Max(.18f, G.Heat - Dt * (.05f + .012f / FMath::Max(.02f, G.R))); const int32 X = FMath::Clamp(FMath::FloorToInt((G.P.X + Half) / Dx), 1, N - 2), Z = FMath::Clamp(FMath::FloorToInt((G.P.Z + Half) / Dx), 1, N - 2), C = At(X, Z); if (!In[C]) { G.V.X *= -.2f; G.V.Z *= -.2f; G.P += G.V * Dt * 3; if (G.Age > 4) Gobs.RemoveAtSwap(I, 1, EAllowShrinking::No); continue; }
		if (Rt[C] != 0 && Fm[C] >= 0 && G.P.Y <= Rt[C] + Fm[C] && G.P.Y - G.V.Y * Dt > Rt[C]) { Fm[C] += G.Vol / (Dx * Dx); Hf[C] = FMath::Min(1.f, Hf[C] + .1f); Gobs.RemoveAtSwap(I, 1, EAllowShrinking::No); continue; } // caught by a bridge below
			if (G.P.Y > B[C] + D[C]) continue; // home again: its mass, its push, a smaller splash
		const float A = Dx * Dx; D[C] += G.Vol / A; const float P = FMath::Min(1.f, G.Vol / (A * FMath::Max(.08f, D[C]))) * .5f; U[C] += G.V.X * P; U[C + 1] += G.V.X * P; W[C] += G.V.Z * P; W[C + N] += G.V.Z * P; if (D[C] > .2f) { Crust[C] = FMath::Max(0.f, Crust[C] - .25f); const float Push = FMath::Min(.9f, -G.V.Y * G.Vol * 9); if (Push > 0) { U[C] -= Push; U[C + 1] += Push; W[C] -= Push; W[C + N] += Push; } }
		const float Hit = -G.V.Y; const FGob Old = G; Gobs.RemoveAtSwap(I, 1, EAllowShrinking::No); if (Hit > 4 && Old.Vol > .0009f && Rs.FRand() < .3f) for (int32 Q = 0; Q < 2; Q++) { const float Vo = Old.Vol * .14f; if (D[C] * A < Vo) break; D[C] -= Vo / A; Spill(FVector3f(Old.P.X, B[C] + D[C] + .04f, Old.P.Z), FVector3f(Rs.FRandRange(-1.4f, 1.4f), Hit * Rs.FRandRange(.18f, .42f), Rs.FRandRange(-1.4f, 1.4f)), Vo, Old.Heat); } }
}
// ---- plates of crust: they float, push each other, tip where the surface tips, and go down with the whirl
void AEmMelt::Plates(float Dt)
{
	auto* Of = Of_.Get(); if (!Of) return; for (int32 I = 0; I < Slabs.Num(); I++) { auto& L = Slabs[I]; if (L.bGone) continue; for (int32 O = I + 1; O < Slabs.Num(); O++) { auto& Q = Slabs[O]; if (Q.bGone) continue; FVector2f X(Q.P.X - L.P.X, Q.P.Z - L.P.Z); const float R = X.Size(), Min = (L.R + Q.R) * .9f; if (R >= Min || R < .01f || FMath::Abs(Q.P.Y - L.P.Y) > .8f) continue; X /= R; const float Mi = Q.R * Q.R / (Q.R * Q.R + L.R * L.R), Pu = (Min - R) * .25f; L.P.X -= X.X * Pu * Mi; L.P.Z -= X.Y * Pu * Mi; Q.P.X += X.X * Pu * (1 - Mi); Q.P.Z += X.Y * Pu * (1 - Mi); const float Ve = (Q.V.X - L.V.X) * X.X + (Q.V.Z - L.V.Z) * X.Y; if (Ve < 0) { L.V.X += X.X * Ve * Mi; L.V.Z += X.Y * Ve * Mi; Q.V.X -= X.X * Ve * (1 - Mi); Q.V.Z -= X.Y * Ve * (1 - Mi); L.Spin += Ve * .12f; Q.Spin -= Ve * .09f; } }
		const float X = L.P.X, Z = L.P.Z, R = L.R * .6f, De = Grab(D, X, Z), Y = Grab(Zs, X, Z), Gx = (Grab(Zs, X + R, Z) - Grab(Zs, X - R, Z)) / (2 * R), Gz = (Grab(Zs, X, Z + R) - Grab(Zs, X, Z - R)) / (2 * R); const float Fl = FMath::Min(1.f, Dt * 3.2f / L.R), Vx = Grab(U, X, Z), Vz = Grab(W, X, Z); const bool bAir = L.P.Y > Y + .12f;
		if (bAir) L.V.Y -= Gv * Dt; else { if (De > .1f) { L.V.X += (Vx - L.V.X) * Fl; L.V.Z += (Vz - L.V.Z) * Fl; } else { const float S = FMath::Exp(-Dt * 5); L.V.X *= S; L.V.Z *= S; L.Spin *= S; } const float S = FMath::Min(4.f, FMath::Sqrt(Gx * Gx + Gz * Gz)); if (S > .15f) { L.V.X -= Gx / FMath::Sqrt(1 + S * S) * Gv * .55f * Dt; L.V.Z -= Gz / FMath::Sqrt(1 + S * S) * Gv * .55f * Dt; } L.V.Y += ((Y + .02f - L.P.Y) * 60 - L.V.Y * 11) * Dt; L.Spin += ((Grab(W, X + R, Z) - Grab(W, X - R, Z) - Grab(U, X, Z + R) + Grab(U, X, Z - R)) / (4 * R) - L.Spin) * Fl; }
		L.P += L.V * Dt; L.Yaw -= L.Spin * Dt; L.N = (L.N + (FVector3f(-Gx, 1, -Gz).GetSafeNormal() - L.N) * FMath::Min(1.f, Dt * 3 / L.R)).GetSafeNormal(); for (auto& O : Drains) if (FVector2f(X - O.C.X, Z - O.C.Y).Size() < O.R * .75f && De > .1f) L.Under += Dt * (1.3f + L.Under); if (L.Under > 1.3f) L.bGone = true;
		if (!In[At(FMath::Clamp(FMath::FloorToInt((L.P.X + Half) / Dx), 0, N - 1), FMath::Clamp(FMath::FloorToInt((L.P.Z + Half) / Dx), 0, N - 1))]) { const FVector2f Q = FVector2f(L.P.X, L.P.Z).GetSafeNormal(); L.P.X -= Q.X * Dx * 2; L.P.Z -= Q.Y * Dx * 2; L.V.X *= .3f; L.V.Z *= .3f; }
		if (auto* C = L.C.Get()) { C->SetVisibility(!L.bGone); const FVector Up(L.N.X, L.N.Z, L.N.Y); C->SetWorldLocationAndRotation(Of->Plan(L.P.X, L.P.Y - L.Under, L.P.Z), FQuat::FindBetweenNormals(FVector::UpVector, Up) * FQuat(FVector::UpVector, L.Yaw)); } }
}
void AEmMelt::Step(float Dt, double Level)
{
	const double T = FPlatformTime::Seconds(); Dt = FMath::Min(Dt, .05f); Clock += Dt; Want = Level; const float A = Dx * Dx; double Over = 0; for (int32 C = 0; C < N * N; C++) if (In[C]) Over += FMath::Max(0., B[C] + D[C] - FMath::Max(Level, double(B[C]))); Over *= A; /* all that still stands above the level */ const float Rate = FMath::Min(4000.0, Over / .2); if (FMath::FloorToInt(Clock) != FMath::FloorToInt(Clock - Dt)) { double Hs = 0, Ws = 0; for (int32 C = 0; C < N * N; C++) if (In[C] && D[C] > .05f) { Hs += B[C] + D[C]; Ws++; } UE_LOG(LogTemp, Verbose, TEXT("EMBER melt: %.0f s, wanted %.2f, stands at %.2f, %.0f m3 too much, %.0f m2 wet, %d drops, %d shed by ledges since"), Clock, Level, Hs / FMath::Max(1., Ws), Over, Ws * A, Gobs.Num(), Shed); Shed = 0; }
	const int32 M = FMath::Max(1, FMath::CeilToInt(Dt / (EmSmall() ? SUB_SMALL : SUB))); const float H = Dt / M; for (int32 Q = 0; Q < M; Q++)
	{
		Flow(H); const float Cut = Rate / SuckSum * H; for (int32 C = 0; C < N * N; C++) if (Suck[C] > 0 && (Suck[C] != .2f || B[C] + D[C] > Level)) D[C] -= FMath::Min(D[C] * .08f, Cut * Suck[C]) * (Low < -6 ? Sm(.02f, .7f, D[C]) : 1); for (auto& O : Drains) { const int32 I0 = FMath::Max(1, FMath::FloorToInt((O.C.X - O.R * 3 + Half) / Dx)), I1 = FMath::Min(N - 2, FMath::CeilToInt((O.C.X + O.R * 3 + Half) / Dx)), J0 = FMath::Max(1, FMath::FloorToInt((O.C.Y - O.R * 3 + Half) / Dx)), J1 = FMath::Min(N - 2, FMath::CeilToInt((O.C.Y + O.R * 3 + Half) / Dx)); const float Pw = FMath::Min(1.f, Rate / 60) * O.Turn * 5 * H;
			for (int32 J = J0; J <= J1; J++) for (int32 I = I0; I <= I1; I++) { const int32 C = At(I, J); if (!In[C]) continue; const float X = Cx(I) - O.C.X, Z = Cx(J) - O.C.Y, R = FMath::Sqrt(X * X + Z * Z) / O.R; if (R < 3 && D[C] > .05f) { const float S = Pw * FMath::Square(1 - R / 3) / FMath::Max(.35f, R) / O.R; U[C] -= Z * S; W[C] += X * S; } } }
	}
	if (Over > 0) { /* and a little through every crack of the ground */ double Ar = 0; for (int32 C = 0; C < N * N; C++) if (In[C] && D[C] > .05f && B[C] + D[C] > Level) Ar += A; const float Lo = Ar > 1 ? FMath::Max(0., Over / Ar - (Level < -4 ? .05 : .35)) * Dt * 1.1 : 0; if (Lo > 0) for (int32 C = 0; C < N * N; C++) if (In[C] && D[C] > .05f && B[C] + D[C] > Level) D[C] = FMath::Max(FMath::Min(D[C], .035f), D[C] - Lo); /* never the last skin: that stays and cools */ }
	const double T1_ = FPlatformTime::Seconds(); Carry(Dt); const double T2_ = FPlatformTime::Seconds(); Film(Dt); Drops(Dt); const double T3_ = FPlatformTime::Seconds(); Show(); const double T4_ = FPlatformTime::Seconds(); Plates(Dt); { const double E = FPlatformTime::Seconds(); const double L[] = { T1_ - T, T2_ - T1_, T3_ - T2_, T4_ - T3_, E - T4_ }; for (int32 Q = 0; Q < 5; Q++) Part[Q] += L[Q] * 1000; Steps++; MostGobs = FMath::Max(MostGobs, Gobs.Num()); } CostMs = (FPlatformTime::Seconds() - T) * 1000; WorstMs = FMath::Max(WorstMs, CostMs);
}
void AEmMelt::Show()
{
	// the height to draw: dry cells beside the liquid take its level, so that the sheet runs into the rock and not up its side
	ParallelFor(N, [&](int32 J) { for (int32 I = 0; I < N; I++) { const int32 C = At(I, J); T1[C] = In[C] && D[C] > DRY ? B[C] + D[C] : -999; } });
	ParallelFor(N, [&](int32 J) { for (int32 I = 0; I < N; I++) { const int32 C = At(I, J); T0[C] = T1[C]; Hid[C] = 0; if (bTide || T1[C] < -900 || D[C] > .3f || I < 1 || J < 1 || I > N - 2 || J > N - 2) continue; for (int32 O : { C + 1, C - 1, C + N, C - N, C + N + 1, C + N - 1, C - N + 1, C - N - 1 }) if (In[O] && B[O] + D[O] < B[C] - .45f) { T0[C] = -999; Hid[C] = 1; break; } } }); Swap(T0, T1);
	for (int32 Q = 0; Q < 2; Q++) { ParallelFor(N, [&](int32 J) { for (int32 I = 0; I < N; I++) { const int32 C = At(I, J); T0[C] = T1[C]; if (T1[C] < -900 || D[C] < .15f) continue; float S = T1[C] * 4, M = 4; for (int32 O = 0; O < 9; O++) { const int32 X = I + O % 3 - 1, Z = J + O / 3 - 1; if (O == 4 || X < 0 || Z < 0 || X >= N || Z >= N || D[At(X, Z)] < .15f) continue; const float V = T1[At(X, Z)], We = O & 1 ? 2 : 1; if (V > -900 && FMath::Abs(V - T1[C]) < 1.5f) { S += V * We; M += We; } } T0[C] = S / M; } }); Swap(T0, T1); }
	for (int32 Q = 0; Q < 3; Q++) { ParallelFor(N, [&](int32 J) { for (int32 I = 0; I < N; I++) { const int32 C = At(I, J); T0[C] = T1[C]; if (T1[C] > -900) continue; float S = 0, M = 0; for (int32 O = 0; O < 9; O++) { const int32 X = I + O % 3 - 1, Z = J + O / 3 - 1; if (X < 0 || Z < 0 || X >= N || Z >= N) continue; const float V = T1[At(X, Z)]; if (V > -900) { S += V; M++; } } if (M > 0) T0[C] = FMath::Min(S / M, B[C] - .01f); } }); Swap(T0, T1); }
	ParallelFor(N, [&](int32 J) { for (int32 I = 0; I < N; I++) { const int32 C = At(I, J); const float Y = T1[C] > -900 ? T1[C] : FMath::Min(B[C], Mid + 15) - .05f; Zs[C] = Y; const bool b = I < N - 1 && J < N - 1; PixA[C] = FVector4f(Y - Mid, T1[C] > -900 ? (D[C] > DRY ? FMath::Min(D[C], 1.f) : T1[C] < B[C] - .12f ? .3f : 0) : 0, b ? (U[C] + U[C + 1]) * .5f : 0, b ? (W[C] + W[C + N]) * .5f : 0); PixB[C] = FVector4f(Mx[C], Mz[C], Crust[C], Heat[C]); } });
	const bool bHalf = Fmt() == PF_FloatRGBA; auto Put = [&](UTexture2D* X, const TArray<FVector4f>& P) { const int32 Pb = bHalf ? sizeof(FFloat16Color) : sizeof(FVector4f); uint8* Me = (uint8*)FMemory::Malloc(N * N * Pb); if (bHalf) { auto* O = (FFloat16Color*)Me; for (int32 C = 0; C < N * N; C++) O[C] = FFloat16Color(FLinearColor(P[C].X, P[C].Y, P[C].Z, P[C].W)); } else FMemory::Memcpy(Me, P.GetData(), N * N * Pb); auto* R = new FUpdateTextureRegion2D(0, 0, 0, 0, N, N); X->UpdateTextureRegions(0, 1, R, N * Pb, Pb, Me, [](uint8* S, const FUpdateTextureRegion2D* Q) { FMemory::Free(S); delete Q; }); }; Put(TexA, PixA); Put(TexB, PixB);
	if (!bTide) {
	// the skins: what lies on a bridge, and the thin edge of a ledge that the big sheet leaves out. Around them the height runs on level, so that their rim is cut by the depth and not by a slope
	ParallelFor(N, [&](int32 J) { for (int32 I = 0; I < N; I++) { const int32 C = At(I, J); const bool bR = Rt[C] != 0 && Fm[C] > DRY && !Post[C]; bool bG = Hid[C] != 0 && !Post[C]; if (!bR && !bG && !Post[C] && In[C] && D[C] > DRY && D[C] < .3f && I > 0 && J > 0 && I < N - 1 && J < N - 1) for (int32 O : { C + 1, C - 1, C + N, C - N }) bG |= Hid[O] != 0; D2[C] = bR ? Fm[C] : bG ? D[C] : 0; T0[C] = bR ? Rt[C] + Fm[C] + .08f /* the stairs are ramps to a plumb line: over the corners of their steps */ : bG ? B[C] + D[C] + .006f : -999; PixB[C] = bR ? FVector4f(0, 0, 1 - Sm(.3f, .95f, Hf[C]), Hf[C]) : FVector4f(Mx[C], Mz[C], Crust[C], Heat[C]); } });
	for (int32 Q = 0; Q < 3; Q++) { ParallelFor(N, [&](int32 J) { for (int32 I = 0; I < N; I++) { const int32 C = At(I, J); H2[C] = T0[C]; if (T0[C] > -900) continue; float S = 0, M = 0; for (int32 O = 0; O < 9; O++) { const int32 X = I + O % 3 - 1, Z = J + O / 3 - 1; if (X < 0 || Z < 0 || X >= N || Z >= N) continue; const float V = T0[At(X, Z)]; if (V > -900) { S += V; M++; } } if (M > 0) H2[C] = S / M; } }); Swap(T0, H2); }
	ParallelFor(N * N, [&](int32 C) { PixA[C] = FVector4f((T0[C] > -900 ? T0[C] : Mid - 14) - Mid, D2[C], 0, 0); }); Put(TexC, PixA); Put(TexD, PixB); }
	auto* Of = Of_.Get(); if (!Of) return; FVector Eye(0, 0, 1e6); if (auto* Pc = GetWorld()->GetFirstPlayerController()) if (Pc->PlayerCameraManager) Eye = Pc->PlayerCameraManager->GetCameraLocation(); TArray<FTransform> L; L.SetNumUninitialized(Gobs.Num()); for (int32 I = 0; I < Gobs.Num(); I++) { const auto& G = Gobs[I]; const FVector V(G.V.X, G.V.Z, G.V.Y); const float S = V.Size(), St = FMath::Clamp(1 + S * .42f, 1.f, 4.5f), Gr = FMath::Min(1.f, .22f + G.Age * 2.6f) * Sm(70, 260, FVector::Dist(Eye, Of->Plan(G.P.X, G.P.Y, G.P.Z))); L[I] = FTransform(S > .1f ? FQuat::FindBetweenNormals(FVector::UpVector, V / S) : FQuat::Identity, Of->Plan(G.P.X, G.P.Y, G.P.Z), FVector(1 / FMath::Sqrt(St), 1 / FMath::Sqrt(St), St) * G.R * 2.3f * Gr); }
	const int32 Is = Ism->GetInstanceCount(); if (Is > L.Num()) { TArray<int32> Rm; for (int32 I = L.Num(); I < Is; I++) Rm.Add(I); Ism->RemoveInstances(Rm); } else if (Is < L.Num()) { TArray<FTransform> Ad; Ad.Init(FTransform::Identity, L.Num() - Is); Ism->AddInstances(Ad, false, true); } for (int32 I = 0; I < L.Num(); I++) { Ism->SetCustomDataValue(I, 0, Gobs[I].Heat, false); Ism->SetCustomDataValue(I, 1, Gobs[I].Vol * 977, false); } if (L.Num()) Ism->BatchUpdateInstancesTransforms(0, L, true, true, true);
}

// ---------------------------------------------------------------- the tide of Askara's hall: out of the moat and out of the wells, over the floor, between the pillars, and back
void AEmMelt::BeginTide(AEmCradle* Of, double AtRest, double Level, double Floor, const TArray<FVector2f>& Wells, double Moat)
{
	const double T = FPlatformTime::Seconds(); bTide = true; N = 128; MostG = 700; Half = 20.6f; Dx = 2 * Half / N; Of_ = Of; Rest = AtRest - .05; Crest = Level; Dry_ = Floor; Gv = 15; /* a little more than the earth: the hall has to be full in two seconds */ Low = Level - 3; Mid = Level; Want = Rest; Rs.Initialize(7); Ground(Of, 4, Level, 20.4, 13.6); Heat.Init(1, N * N);
	for (int32 J = 1; J < N - 1; J++) for (int32 I = 1; I < N - 1; I++) { const int32 C = At(I, J); if (!In[C]) continue; const float X = Cx(I), Z = Cx(J), R = FMath::Sqrt(X * X + Z * Z); D[C] = FMath::Max(0.f, Rest - B[C]); Crust[C] = 0; if (R > Moat && B[C] < Floor - .2) { Spring.Add(C); SpringPh.Add(-1); } else for (int32 Q = 0; Q < Wells.Num(); Q++) if (FVector2f(X - Wells[Q].X, Z - Wells[Q].Y).Size() < 1.15f) { Spring.Add(C); SpringPh.Add(Q * 2.1f); } }
	Canvas(Of); Mat->SetScalarParameterValue(TEXT("Gain"), .62f); Mat->SetScalarParameterValue(TEXT("Cut"), 2.2f); Mat->SetScalarParameterValue(TEXT("Rough"), .9f); Show(); Sheet->SetVisibility(false); UE_LOG(LogTemp, Display, TEXT("EMBER tide: %d cells of %.0f cm, %d of them springs, ready in %.0f ms"), N * N, Dx * 100, Spring.Num(), (FPlatformTime::Seconds() - T) * 1000);
}
float AEmMelt::Deep(float X, float Z) const { return bWet && X * X + Z * Z < Half * Half ? Grab(D, X, Z) : 0; }
// outwards from a place: wings, a body that falls in, fire that strikes it
void AEmMelt::Push(float X, float Z, float R, float V)
{
	const int32 I0 = FMath::Max(1, FMath::FloorToInt((X - R + Half) / Dx)), I1 = FMath::Min(N - 2, FMath::CeilToInt((X + R + Half) / Dx)), J0 = FMath::Max(1, FMath::FloorToInt((Z - R + Half) / Dx)), J1 = FMath::Min(N - 2, FMath::CeilToInt((Z + R + Half) / Dx));
	for (int32 J = J0; J <= J1; J++) for (int32 I = I0; I <= I1; I++) { const int32 C = At(I, J); const float Ax = Cx(I) - X, Az = Cx(J) - Z, L = FMath::Sqrt(Ax * Ax + Az * Az); if (!In[C] || D[C] < .08f || L > R || L < .01f) continue; const float S = V * FMath::Sin(L / R * PI) / L; U[C] += Ax * S; W[C] += Az * S; Crust[C] = FMath::Max(0.f, Crust[C] - FMath::Abs(V) * .12f); }
}
// Age: seconds since the springs opened, or since they closed; bFlow: they give
void AEmMelt::Swell(float Dt, float Age, bool bFlow)
{
	if (!bWet && !bFlow) return; Acc = FMath::Min(Acc + Dt, .05f); if (Acc < 1 / 62.f) return; const double T = FPlatformTime::Seconds(); const float H0 = Acc; Acc = 0; Clock += H0; if (!bWet) { bWet = true; Sheet->SetVisibility(true); }
	Warm = bFlow ? 1 - .5f * Sm(1.1f, 2.6f, Age) : .5f; Stiff = bFlow ? .05f + .75f * Sm(1.1f, 2.2f, Age) : 1.4f; Hard = bFlow ? .58f : 1; /* while it burns it runs hot between small plates; what stays behind is stone at once, dark and safe to the eye */ Mat->SetScalarParameterValue(TEXT("Gain"), bFlow ? .62f : FMath::Lerp(.62f, .05f, Sm(.3f, 1.9f, Age))); const int32 M = FMath::CeilToInt(H0 * 45); const float H = H0 / M, Hd = FMath::Lerp(Rest, Crest, Sm(0, .55f, Age)) + .55f * Sm(.15f, .6f, Age) * (1 - Sm(1.7f, 2.6f, Age));
	for (int32 Q = 0; Q < M; Q++)
	{
		for (int32 I = 0; I < Spring.Num(); I++)
		{
			const int32 C = Spring[I]; const float Ph = SpringPh[I], To = bFlow ? Hd + (Ph >= 0 ? .22f * FMath::Max(0.f, FMath::Sin(Clock * 2.3f + Ph)) * Sm(1.5f, 2.5f, Age) + .25f * (1 - Sm(1.2f, 2, Age)) : 0) : FMath::Lerp(Crest, Rest, Sm(0, .8f, Age)), Df = To - B[C] - D[C];
			if (bFlow ? Df > 0 : Df < 0) { D[C] = FMath::Max(0.f, D[C] + FMath::Clamp(Df * (bFlow ? 7.f : 9.f), -7.f, 5.f) * H); if (bFlow && (Ph >= 0 || Age < 1.6f)) { Crust[C] *= 1 - H * 3; Heat[C] = 1; } }
		}
		Flow(H);
	}
	// what stands too high goes into the cracks of the floor; at the end everything does, but for a skin that cools where it lies
	float Left = 0; const float Ly = .045f * (1 - Sm(2.6f, 5, Age)); for (int32 C = 0; C < N * N; C++) if (In[C] && D[C] > 0)
	{
		const float E = B[C] + D[C]; if (bFlow) { if (E > Crest + .04f && Age > 1.5f) D[C] -= FMath::Min(D[C], (E - Crest) * 1.5f * H0); continue; }
		if (B[C] > Rest + .1f) { if (D[C] > Ly) D[C] = FMath::Max(Ly, D[C] - .85f * H0); Heat[C] = FMath::Max(.1f, Heat[C] - H0 * (D[C] < .12f ? .5f : .12f)); Left = FMath::Max(Left, D[C]); } else if (Age > 1 && E > Rest) D[C] = FMath::Max(0.f, D[C] - (E - Rest) * H0 * 4);
	}
	const double Ta = FPlatformTime::Seconds(); Carry(H0); const double Tb = FPlatformTime::Seconds(); Drops(H0); const double Tc = FPlatformTime::Seconds(); Show(); const double Td = FPlatformTime::Seconds(); Part[1] += (Ta - T) * 1000; Part[2] += (Tb - Ta) * 1000; Part[3] += (Tc - Tb) * 1000; Part[4] += (Td - Tc) * 1000; CostMs = (Td - T) * 1000; WorstMs = FMath::Max(WorstMs, CostMs); Part[0] += CostMs; Steps++; MostGobs = FMath::Max(MostGobs, Gobs.Num());
	if (bFlow || Age < 3.2f || Left > .004f) return;
	bWet = false; Sheet->SetVisibility(false); Gobs.Reset(); Ism->ClearInstances(); for (int32 C = 0; C < N * N; C++) { D[C] = In[C] ? FMath::Max(0.f, Rest - B[C]) : 0; U[C] = W[C] = Mx[C] = Mz[C] = Crust[C] = 0; Heat[C] = 1; }
	UE_LOG(LogTemp, Display, TEXT("EMBER tide: gone; a step cost %.2f ms (stream %.2f, crust %.2f, drops %.2f, drawing %.2f), the worst %.2f, %d drops at most"), Part[0] / FMath::Max(1, Steps), Part[1] / FMath::Max(1, Steps), Part[2] / FMath::Max(1, Steps), Part[3] / FMath::Max(1, Steps), Part[4] / FMath::Max(1, Steps), WorstMs, MostGobs); for (float& Q : Part) Q = 0; WorstMs = 0; Steps = MostGobs = 0;
}
