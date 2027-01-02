#include "EmberAnim.h"
#include "EmberFighter.h"
#include "Animation/AnimSequence.h"

void FEmAnimProxy::PreUpdate(UAnimInstance* I, float Dt)
{
	FAnimInstanceProxy::PreUpdate(I, Dt); Base.Reset(); Up.Reset();
	const AEmFighter* F = Cast<AEmFighter>(I->GetOwningActor()); if (!F) return;
	for (auto& L : F->Base) if (L.Seq) Base.Add({ L.Seq, L.T, L.W, L.bLoop });
	for (auto& L : F->Upper) if (L.Seq && L.W > .001f) Up.Add({ L.Seq, L.T, L.W, L.bLoop });
	Dr = F->Dr; Cw = F->GetMesh()->GetComponentTransform(); Step = Dt; Sink = F->Sink; UpperRoot = F->UpperRoot; StoopW = F->StoopW * F->StoopW * (3 - 2 * F->StoopW); if (StoopW > .002f) { StoopR = F->StoopR; Hand = F->GetMesh()->GetSocketBoneName(F->SockR); Unit = F->GetMesh()->GetComponentScale().X; FVector A, B; F->Tip(A, B); const FTransform H = F->GetMesh()->GetBoneTransform(Hand); TipA = H.InverseTransformPosition(A); TipB = H.InverseTransformPosition(B); }
}
bool FEmAnimProxy::Evaluate(FPoseContext& Out)
{
	if (!Base.Num()) { Out.ResetToRefPose(); return true; }
	auto Pose = [](FPoseContext& C, const FL& L) { FAnimationPoseData D(C); L.Seq->GetAnimationPose(D, FAnimExtractContext(double(L.bLoop ? L.T : FMath::Min(L.T, L.Seq->GetPlayLength() - .001f)), false, FDeltaTimeRecord(), L.bLoop)); if (L.bPin) /* a fall that slides on: the code says where he lies */ { FTransform& R = C.Pose[FCompactPoseBoneIndex(0)]; FVector O = R.GetTranslation(); O.Y = -130; R.SetTranslation(O); } };
	Pose(Out, Base[0]);
	auto Mix = [&](const FL& L, const TBitArray<>* Mask) { FPoseContext C(Out); Pose(C, L); for (const FCompactPoseBoneIndex B : Out.Pose.ForEachBoneIndex()) { if (Mask && !(*Mask)[B.GetInt()]) continue; FTransform T; T.Blend(Out.Pose[B], C.Pose[B], L.W); Out.Pose[B] = T; } };
	for (int32 I = 1; I < Base.Num(); I++) Mix(Base[I], nullptr);
	if (Up.Num())
	{
		const FBoneContainer& BC = Out.Pose.GetBoneContainer(); TBitArray<> M(false, Out.Pose.GetNumBones()); const int32 Root = BC.GetPoseBoneIndexForBoneName(UpperRoot), Root2 = Dr.bOn ? BC.GetPoseBoneIndexForBoneName(Dr.Wing) : -2;
		for (const FCompactPoseBoneIndex B : Out.Pose.ForEachBoneIndex()) { const FCompactPoseBoneIndex P = BC.GetParentBoneIndex(B); M[B.GetInt()] = BC.MakeMeshPoseIndex(B).GetInt() == Root || BC.MakeMeshPoseIndex(B).GetInt() == Root2 || (P != INDEX_NONE && M[P.GetInt()]); }
		for (auto& L : Up) Mix(L, &M);
	}
	// the way is walked by code (chars.json), never by the root bone
	if (Dr.bOn) Drake(Out.Pose); else if (Out.Pose.GetNumBones()) { FTransform& R = Out.Pose[FCompactPoseBoneIndex(0)]; R.SetTranslation(FVector(0, 0, R.GetTranslation().Z - Sink)); }
	if (StoopW > .002f) Stoop(Out.Pose); Out.Pose.NormalizeRotations(); return true;
}
// A body of 4.6 m moving with clips made for a man: his level cuts would pass a metre above the pilgrim's head. Knees and spine bend, the eyes stay on the foe, until the blade itself crosses at chest height. Component space: the face looks along +Y, the floor is z = 0.
void FEmAnimProxy::Stoop(FCompactPose& P) const
{
	const FBoneContainer& BC = P.GetBoneContainer(); auto Bone = [&](const TCHAR* N) { const int32 I = BC.GetPoseBoneIndexForBoneName(FName(FString(TEXT("QuickRigCharacter_")) + N)); return I == INDEX_NONE ? FCompactPoseBoneIndex(INDEX_NONE) : BC.MakeCompactPoseIndex(FMeshPoseBoneIndex(I)); };
	const FCompactPoseBoneIndex Hips = Bone(TEXT("Hips")), Sp[] = { Bone(TEXT("Spine")), Bone(TEXT("Spine1")) }, Neck = Bone(TEXT("Neck")); const int32 Hi = BC.GetPoseBoneIndexForBoneName(Hand); if (Hips == INDEX_NONE || Sp[0] == INDEX_NONE || Sp[1] == INDEX_NONE || Neck == INDEX_NONE || Hi == INDEX_NONE) return; const FCompactPoseBoneIndex Hb = BC.MakeCompactPoseIndex(FMeshPoseBoneIndex(Hi));
	auto At = [&](FCompactPoseBoneIndex B) { FTransform T = P[B]; for (B = BC.GetParentBoneIndex(B); B != INDEX_NONE; B = BC.GetParentBoneIndex(B)) T = T * P[B]; return T; }; auto Turn = [&](FCompactPoseBoneIndex B, const FQuat& R) { const FQuat Q = At(BC.GetParentBoneIndex(B)).GetRotation(); P[B].SetRotation((Q.Inverse() * R * Q * P[B].GetRotation()).GetNormalized()); };
	const float M = 100 / Unit; const FVector F(0, 1, 0); auto Ease = [](float X) { X = FMath::Clamp(X, 0.f, 1.f); return X * X * (3 - 2 * X); }; struct FLeg { FCompactPoseBoneIndex U, L, F; FTransform T; }; TArray<FLeg, TInlineAllocator<2>> Legs; for (const TCHAR* Sd : { TEXT("Left"), TEXT("Right") }) { FLeg L{ Bone(*(FString(Sd) + TEXT("UpLeg"))), Bone(*(FString(Sd) + TEXT("Leg"))), Bone(*(FString(Sd) + TEXT("Foot"))) }; if (L.U == INDEX_NONE || L.L == INDEX_NONE || L.F == INDEX_NONE) return; L.T = At(L.F); Legs.Add(L); }
	{ const FTransform T = At(Hips), Pa = At(BC.GetParentBoneIndex(Hips)); FVector H = T.GetLocation(); H.Z -= FMath::Clamp(float(H.Z) - 1.5f * M, 0.f, .62f * M) * StoopW; P[Hips].SetTranslation(Pa.InverseTransformPosition(H)); }
	for (auto& L : Legs) // the hip has sunk, the sole stays where it was
	{
		const FVector H = At(L.U).GetLocation(), K = At(L.L).GetLocation(), O = At(L.F).GetLocation(); const float A = FVector::Dist(K, H), B = FVector::Dist(O, K), D = FMath::Min(A + B - .01f * M, FMath::Max(.3f * M, float(FVector::Dist(L.T.GetLocation(), H)))); FVector N = FVector::CrossProduct(H - K, O - K); N = N.SizeSquared() < 1e-4f ? FVector(-1, 0, 0) : N.GetSafeNormal(); const float Now = FMath::Acos(FMath::Clamp(float((H - K).GetSafeNormal() | (O - K).GetSafeNormal()), -1.f, 1.f)), To = FMath::Acos(FMath::Clamp((A * A + B * B - D * D) / (2 * A * B), -1.f, 1.f));
		Turn(L.L, FQuat(N, To - Now)); Turn(L.U, FQuat::FindBetweenVectors(At(L.F).GetLocation() - H, L.T.GetLocation() - H)); P[L.F].SetRotation((At(BC.GetParentBoneIndex(L.F)).GetRotation().Inverse() * L.T.GetRotation()).GetNormalized());
	}
	float Lean = 0; for (int32 I = 0; I < 2; I++) // how far must he lean to the side the blade points to, so that it is at chest height where the pilgrim stands? Never into the floor
	{
		const FTransform H = At(Hb); const FVector A = H.TransformPosition(TipA), B = H.TransformPosition(TipB), O = At(Sp[I]).GetLocation(); FVector U = (B - A) * FVector(1, 1, 0); const float L = U.Size(); if (L < .5f * M) continue; U /= L; const float K = Ease(((U | F) + .35f) / .8f); if (K <= 0) continue; const float R3 = StoopR / 100; const float Sa = (A - O) | U, Sb = (B - O) | U, Za = A.Z - O.Z, Zb = B.Z - O.Z, R = R3 * M - (O | U), Goal = (1.5f - .5f * Ease((R3 - 1.6f) / 2.2f)) * M - O.Z, Fl = .08f * M - O.Z;
		auto Ok = [&](float T) { const float C = FMath::Cos(T), S = FMath::Sin(T), Xa = Sa * C + Za * S, Xb = Sb * C + Zb * S, Ya = Za * C - Sa * S, Yb = Zb * C - Sb * S; if (FMath::Min(Ya, Yb) < Fl) return false; const float Y = Xb - Xa < .2f * M ? Ya : Ya + (Yb - Ya) * FMath::Clamp((R - Xa) / (Xb - Xa), 0.f, 1.f); return Y > Goal; };
		if (!Ok(0)) continue; float Lo = 0, Up_ = .66f; if (Ok(Up_)) Lo = Up_; else for (int32 J = 0; J < 12; J++) { const float Q = (Lo + Up_) / 2; (Ok(Q) ? Lo : Up_) = Q; } const float T = Lo * K * StoopW * (I ? 1 : .5f); Lean += T * FMath::Max(0.f, float(U | F)); Turn(Sp[I], FQuat(FVector(-U.Y, U.X, 0), T));
	}
	if (Lean > .01f) Turn(Neck, FQuat(FVector(-1, 0, 0), -Lean * .55f));
}

// Component space: the dragon looks along +Y, his left is +X, the floor is z = 0. All angles as the browser game counts them, hence the minus signs.
static float Sm(float X, float A, float B) { X = FMath::Clamp((X - A) / (B - A), 0.f, 1.f); return X * X * (3 - 2 * X); }
struct FEmBones
{
	FCompactPose& P; const FBoneContainer& BC; FEmBones(FCompactPose& InP) : P(InP), BC(InP.GetBoneContainer()) {}
	FCompactPoseBoneIndex operator()(FName N) const { const int32 I = N.IsNone() ? INDEX_NONE : BC.GetPoseBoneIndexForBoneName(N); return I == INDEX_NONE ? FCompactPoseBoneIndex(INDEX_NONE) : BC.MakeCompactPoseIndex(FMeshPoseBoneIndex(I)); }
	FTransform At(FCompactPoseBoneIndex B) const { FTransform T = P[B]; for (B = BC.GetParentBoneIndex(B); B != INDEX_NONE; B = BC.GetParentBoneIndex(B)) T = T * P[B]; return T; }
	FQuat Up(FCompactPoseBoneIndex B) const { const FCompactPoseBoneIndex Pa = BC.GetParentBoneIndex(B); return Pa == INDEX_NONE ? FQuat::Identity : At(Pa).GetRotation(); }
	void Turn(FCompactPoseBoneIndex B, const FQuat& R) { if (B == INDEX_NONE) return; const FQuat Q = Up(B); P[B].SetRotation((Q.Inverse() * R * Q * P[B].GetRotation()).GetNormalized()); }
	void Rot(FCompactPoseBoneIndex B, const FVector& Ax, float A) { if (FMath::Abs(A) > 1e-4f) Turn(B, FQuat(Ax, -A)); }
	void Face(FCompactPoseBoneIndex B, const FQuat& R) { if (B != INDEX_NONE) P[B].SetRotation((Up(B).Inverse() * R).GetNormalized()); }
};
void FEmAnimProxy::Drake(FCompactPose& P)
{
	FEmBones B(P); const float* V = Dr.V; const FVector Zu(0, 0, 1), Rt(1, 0, 0); const float Cm = 100 / Dr.K;
	// where the clip has the four feet, before the body is moved over them
	struct FLimb { FCompactPoseBoneIndex J[4] = { FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE) }; int32 N = 0; FTransform T; float W = 0; } L[4];
	for (int32 I = 0; I < 4; I++) { auto& Q = L[I]; for (int32 J = 0; J < 4; J++) { const auto X = B(Dr.Limb[I][J]); if (X != INDEX_NONE) Q.J[Q.N++] = X; } if (Q.N < 3) continue; Q.T = B.At(Q.J[Q.N - 1]); const float Z = Q.T.GetLocation().Z; Q.W = (1 - (I < 2 ? Sm(Z, 35, 95) : Sm(Z, 60, 120))) * (1 - FMath::Clamp(V[TFr], 0.f, 1.f)) * (I < 2 ? 1 - Sm(-V[TBx], .1f, .24f) : 1); }
	{ const FCompactPoseBoneIndex R(0); const FQuat M = FQuat(Rt, -V[TBx]) * FQuat(Zu, -V[TBy]) * FQuat(FVector(0, 1, 0), -V[TRz]); FVector O = P[R].GetTranslation(); O.Y += V[TZ] * 100 + V[THs] * Dr.Reach * Cm; O.Z += V[TY] * Cm; P[R].SetTranslation(O); P[R].SetRotation((M * P[R].GetRotation()).GetNormalized()); }
	for (int32 I = 1; I < 3; I++) { const auto S = B(Dr.Sp[I]); B.Rot(S, Zu, Dr.Hy * .09f + Dr.FlY * .25f); B.Rot(S, Rt, Dr.FlP * .2f); }
	// the soles stay where they were: every leg is bent anew between its hip, which has moved, and its foot
	for (int32 I = 0; I < 4; I++)
	{
		auto& Q = L[I]; if (Q.N < 3 || Q.W < .01f) continue; const int32 N = Q.N; FVector X[4]; float Len[3], Sum = 0; for (int32 J = 0; J < N; J++) X[J] = B.At(Q.J[J]).GetLocation(); for (int32 J = 0; J < N - 1; J++) Sum += Len[J] = FVector::Dist(X[J], X[J + 1]); FVector T = FMath::Lerp(X[N - 1], Q.T.GetLocation() + FVector(0, 0, Dr.Gnd[I] / Dr.K), Q.W); const FQuat F = FQuat::Slerp(B.At(Q.J[N - 1]).GetRotation(), Q.T.GetRotation(), Q.W);
		const FVector H = X[0]; T = H + (T - H).GetClampedToMaxSize(Sum * .985f); if (FVector::DistSquared(T, X[N - 1]) > .04f) for (int32 K = 0; K < 8; K++) { X[N - 1] = T; for (int32 J = N - 2; J >= 0; J--) X[J] = X[J + 1] + (X[J] - X[J + 1]).GetSafeNormal() * Len[J]; X[0] = H; for (int32 J = 1; J < N; J++) X[J] = X[J - 1] + (X[J] - X[J - 1]).GetSafeNormal() * Len[J - 1]; if (FVector::DistSquared(X[N - 1], T) < .04f) break; }
		for (int32 J = 0; J < N - 1; J++) { const FVector O = B.At(Q.J[J]).GetLocation(); B.Turn(Q.J[J], FQuat::FindBetweenVectors(B.At(Q.J[J + 1]).GetLocation() - O, X[J + 1] - O)); } B.Face(Q.J[N - 1], F);
	}
	// neck: first how he carries it, then towards what he means
	FCompactPoseBoneIndex N[7] = { B(Dr.Neck[0]), B(Dr.Neck[1]), B(Dr.Neck[2]), B(Dr.Neck[3]), B(Dr.Neck[4]), B(Dr.Neck[5]), B(Dr.Neck[6]) }; for (auto& Q : N) if (Q == INDEX_NONE) return;
	const float Ny = (V[TNy] + Dr.Hy * .82f + Dr.FlY) / 7, Np = (V[TNp] + Dr.Hp + Dr.FlP) / 7; for (int32 I = 0; I < 7; I++) { B.Rot(N[I], Zu, Ny); const FVector S = FQuat(Zu, -(V[TBy] + Ny * (I + 1))).RotateVector(Rt); B.Rot(N[I], S, Np + V[TNc] * (I < 3 ? -.5f : I > 3 ? .46f : 0)); }
	auto Lips = [&] { return B.At(N[6]).TransformPosition(Dr.Lips); }; if (V[TNu] > .01f && !Dr.Aim.IsZero())
	{
		const FVector T = Cw.InverseTransformPosition(Dr.Aim); const float W = FMath::Min(1.f, V[TNu]); auto Part = [](const FQuat& Q, float K, float Most) { FVector Ax; double A; Q.ToAxisAndAngle(Ax, A); A = FMath::UnwindRadians(A); return FQuat(Ax, FMath::Clamp(A * K, -double(Most), double(Most))); };
		if (Dr.bReach) { for (int32 K = 0; K < 3; K++) for (int32 I = 5; I >= 0; I--) { const FVector O = B.At(N[I]).GetLocation(); B.Turn(N[I], Part(FQuat::FindBetweenVectors(Lips() - O, T - O), .55f * W, .16f * W)); } const FVector O = B.At(N[6]).GetLocation(); B.Turn(N[6], Part(FQuat::FindBetweenVectors(Lips() - O, T - B.At(N[3]).GetLocation()), .6f * W, .5f)); }
		else for (int32 K = 0; K < 2; K++) { const FVector O = B.At(N[6]).GetLocation(); const FQuat Q = FQuat::FindBetweenVectors(Lips() - O, T - O); for (int32 I = 0; I < 7; I++) B.Turn(N[I], Part(Q, W * (I < 3 ? .09f : I < 6 ? .16f : .25f), .3f)); }
	}
	if (const float J = V[TJaw]; FMath::Abs(J) > .001f) { const auto Jw = B(Dr.Jaw); const FVector D = B.At(N[6]).TransformVector(Dr.Lips); const FVector S = FVector(D.Y, -D.X, 0).GetSafeNormal(); B.Rot(Jw, S.IsNearlyZero() ? Rt : S, J * .75f); }
	if (Dr.Droop > .01f) /* wings at rest hang down */ { const FVector Fw(0, 1, 0); B.Rot(B(UpperRoot), Fw, -Dr.Droop); B.Rot(B(Dr.Wing), Fw, Dr.Droop); }
	// what climbs the throat swells it ring by ring
	if (Dr.Heat > .01f) { float Pr = 1; for (int32 I = 1; I < 7; I++) { const float S = I < 6 ? 1 + .17f * Dr.Heat * FMath::Exp(-FMath::Square((.34f + .08f * I - Dr.Way) / .11f)) : 1; P[N[I]].SetScale3D(P[N[I]].GetScale3D() * (S / Pr)); P[N[I]].SetTranslation(P[N[I]].GetTranslation() / Pr); Pr = S; } }
	const float Tq = V[TTp] + FMath::Min(0.f, V[TBx]) * .8f; if (V[TTu] > .01f || FMath::Abs(Tq) > .001f) for (int32 I = 0; I < 14; I++) { const auto X = B(Dr.Tail[I]); if (X == INDEX_NONE) break; if (V[TTu] > .01f && I < 13) { const auto Y = B(Dr.Tail[I + 1]); if (Y == INDEX_NONE) break; const FVector U = B.At(Y).GetLocation() - B.At(X).GetLocation(); B.Rot(X, Zu, FMath::UnwindRadians(V[TBy] + PI + Dr.Lag[I] * FMath::Min(1.f, (I + 1) / 5.f) - FMath::Atan2(U.X, U.Y)) * V[TTu]); } if (I < 5) B.Rot(X, Rt, -Tq / 5); }
	if (Dr.bStill) { Tl.X.Reset(); for (auto& Q : Tp) Q.X.Reset(); return; } Swing(P, Dr.Tail, 14, Tl, 15 * Dr.Stiff, 7 * Dr.Stiff, .5f, 34, 9); for (int32 I = 0; I < 6; I++) Swing(P, Dr.Tip[I], 3, Tp[I], 30, 17, .36f, 5, 5);
}
// Each point hangs on a spring at the place its bone has in the clip, seen from the point before it: what the root does arrives at the tip later and wider. Never into the floor.
void FEmAnimProxy::Swing(FCompactPose& P, const FName* Nm, int32 Num, FEmChain& S, float W0, float W1, float Z, float R0, float R1)
{
	FEmBones B(P); FCompactPoseBoneIndex J[14] = { FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE) }; FVector A[14];
	for (int32 I = 0; I < Num; I++) { J[I] = B(Nm[I]); if (J[I] == INDEX_NONE) return; A[I] = Cw.TransformPosition(B.At(J[I]).GetLocation()); }
	if (S.X.Num() != Num || FVector::DistSquared(S.X[0], A[0]) > FMath::Square(350 * Dr.K)) { S.X.SetNum(Num); S.V.SetNum(Num); for (int32 I = 0; I < Num; I++) { S.X[I] = A[I]; S.V[I] = FVector::ZeroVector; } }
	const float Dt = FMath::Min(Step, .1f); const int32 Sub = FMath::Clamp(FMath::CeilToInt(Dt * 120), 1, 12); const float H = Dt / Sub; const FVector X0 = S.X[0]; if (Dt > 1e-5f) for (int32 K = 1; K <= Sub; K++)
	{
		S.X[0] = FMath::Lerp(X0, A[0], float(K) / Sub); for (int32 I = 1; I < Num; I++) { const float F = float(I) / (Num - 1), W = FMath::Lerp(W0, W1, F), Ln = FVector::Dist(A[I], A[I - 1]); const FVector To = S.X[I - 1] + A[I] - A[I - 1], Was = S.X[I]; S.V[I] += ((To - S.X[I]) * W * W - S.V[I] * 2 * Z * W) * H; FVector X = S.X[I] + S.V[I] * H; X = S.X[I - 1] + (X - S.X[I - 1]).GetSafeNormal() * Ln; X.Z = FMath::Max(X.Z, FMath::Min(Dr.Floor + FMath::Lerp(R0, R1, F) * Dr.K, A[I].Z)); S.V[I] = ((X - Was) / H).GetClampedToMaxSize(6000); S.X[I] = X; }
	}
	for (int32 I = 1; I < Num; I++) { const FVector O = B.At(J[I - 1]).GetLocation(); B.Turn(J[I - 1], FQuat::FindBetweenVectors(B.At(J[I]).GetLocation() - O, Cw.InverseTransformPosition(S.X[I]) - O)); }
}
