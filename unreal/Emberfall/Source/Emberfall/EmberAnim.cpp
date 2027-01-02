#include "EmberAnim.h"
#include "EmberFighter.h"
#include "Misc/CommandLine.h"
#include "Animation/AnimSequence.h"

void FEmAnimProxy::PreUpdate(UAnimInstance* I, float Dt)
{
	FAnimInstanceProxy::PreUpdate(I, Dt); Base.Reset(); Up.Reset();
	const AEmFighter* F = Cast<AEmFighter>(I->GetOwningActor()); if (!F) return;
	for (auto& L : F->Base) if (L.Seq) Base.Add({ L.Seq, L.T, L.W, L.bLoop });
	for (auto& L : F->Upper) if (L.Seq && L.W > .001f) Up.Add({ L.Seq, L.T, L.W, L.bLoop });
	Dr = F->Dr; if (Dr.Limp <= 0) Fa.X.Reset(); Coat = F->Coat; Wd = F->GetWorld(); Cw = F->GetMesh()->GetComponentTransform(); Step = Dt; Sink = F->Sink; UpperRoot = F->UpperRoot; StoopW = F->StoopW * F->StoopW * (3 - 2 * F->StoopW); if (StoopW > .002f) { StoopR = F->StoopR; Hand = F->GetMesh()->GetSocketBoneName(F->SockR); Unit = F->GetMesh()->GetComponentScale().X; FVector A, B; F->Tip(A, B); const FTransform H = F->GetMesh()->GetBoneTransform(Hand); TipA = H.InverseTransformPosition(A); TipB = H.InverseTransformPosition(B); }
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
	if (StoopW > .002f) Stoop(Out.Pose); if (Coat.bOn) Skirts(Out.Pose); Out.Pose.NormalizeRotations(); return true;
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
	if (Dr.Sag > 0) /* chest and hips come down on the belly */ { const FCompactPoseBoneIndex R(0); auto C = [&] { return B.At(B(Dr.Sp[2])).GetLocation(); }; auto H = [&] { return B.At(B(Dr.Sp[0])).GetLocation(); }; const FVector D = C() - H(); B.Turn(R, FQuat(Rt, (FMath::Atan2(13., D.Y) - FMath::Atan2(D.Z, D.Y)) * Dr.Sag)); FVector O = P[R].GetTranslation(); O.Z -= (H().Z - 74) * Dr.Sag; P[R].SetTranslation(O); }
	for (int32 I = 1; I < 3; I++) { const auto S = B(Dr.Sp[I]); B.Rot(S, Zu, Dr.Hy * .09f + Dr.FlY * .25f); B.Rot(S, Rt, Dr.FlP * .2f); }
	// the soles stay where they were: every leg is bent anew between its hip, which has moved, and its foot
	for (int32 I = 0; I < 4; I++)
	{
		auto& Q = L[I]; if (Q.N < 3 || Q.W < .01f) continue; const int32 N = Q.N; FVector X[4]; float Len[3], Sum = 0; for (int32 J = 0; J < N; J++) X[J] = B.At(Q.J[J]).GetLocation(); for (int32 J = 0; J < N - 1; J++) Sum += Len[J] = FVector::Dist(X[J], X[J + 1]); FVector T = FMath::Lerp(X[N - 1], Q.T.GetLocation() + FVector(0, 0, Dr.Gnd[I] / Dr.K), Q.W); const FQuat F = FQuat::Slerp(B.At(Q.J[N - 1]).GetRotation(), Q.T.GetRotation(), Q.W);
		if (Dr.Sag > 0) for (int32 J = 1; J < N - 1; J++) X[J].X += (I % 2 ? -1 : 1) * 70 * Dr.Sag; /* the knees give way outwards */ const FVector H = X[0]; T = H + (T - H).GetClampedToMaxSize(Sum * .985f); if (FVector::DistSquared(T, X[N - 1]) > .04f) for (int32 K = 0; K < 8; K++) { X[N - 1] = T; for (int32 J = N - 2; J >= 0; J--) X[J] = X[J + 1] + (X[J] - X[J + 1]).GetSafeNormal() * Len[J]; X[0] = H; for (int32 J = 1; J < N; J++) X[J] = X[J - 1] + (X[J] - X[J - 1]).GetSafeNormal() * Len[J - 1]; if (Dr.Sag > 0) for (int32 J = 1; J < N - 1; J++) X[J].Z = FMath::Max(X[J].Z, 30. * Dr.Sag); if (FVector::DistSquared(X[N - 1], T) < .04f) break; }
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
	if (Dr.bStill) { Tl.X.Reset(); for (auto& Q : Tp) Q.X.Reset(); if (Dr.Limp > 0 && Fa.X.Num()) Fall(P); return; } Swing(P, Dr.Tail, 14, Tl, 15 * Dr.Stiff, 7 * Dr.Stiff, .5f, 34, 9); for (int32 I = 0; I < 6; I++) Swing(P, Dr.Tip[I], 3, Tp[I], 30, 17, .36f, 5, 5); if (Dr.Limp > 0) Fall(P);
}
// ---------------------------------------------------------------- without strength: neck, tail and both wings are only points with weight, held together by their bones and the skin between them; they come to lie on whatever is under them
// wing: 0 shoulder (held by the body) 1 elbow 2 wrist | 3 4 and tip 5: thumb | 6..9, 10..13, 14..17: the three long fingers with their tips. Neck: 36 held, ..41, head 42, lips 43. Tail: 44 held, ..57, tip 58
static constexpr int32 FALL = 59;
void FEmAnimProxy::Fall(FCompactPose& P)
{
	FEmBones B(P); const float K = Dr.K; FCompactPoseBoneIndex J[FALL]; FVector A[FALL]; float R[FALL]; auto Put = [&](int32 I, FName N, float Rd) { J[I] = B(N); R[I] = Rd * K; if (J[I] == INDEX_NONE) return false; A[I] = Cw.TransformPosition(B.At(J[I]).GetLocation()); return true; }; auto End = [&](int32 I, float Ln, float Rd) /* beyond the last bone, in its own direction */ { J[I] = FCompactPoseBoneIndex(INDEX_NONE); R[I] = Rd * K; A[I] = Cw.TransformPosition(B.At(J[I - 1]).TransformPosition(P[J[I - 1]].GetTranslation().GetSafeNormal() * Ln)); };
	for (FCompactPoseBoneIndex& Q : J) Q = FCompactPoseBoneIndex(INDEX_NONE); bool b = true; for (int32 S = 0; S < 2 && b; S++) { const int32 O = S * 18; b = Put(O, Dr.Arm[S][0], 30) && Put(O + 1, Dr.Arm[S][1], 26) && Put(O + 2, Dr.Arm[S][2], 24) && Put(O + 3, Dr.Arm[S][3], 16) && Put(O + 4, Dr.Arm[S][4], 12); if (!b) break; End(O + 5, 60, 6); for (int32 F = 0; F < 3 && b; F++) { const int32 Q = O + 6 + F * 4; static const float Tl_[] = { 240, 172, 112 }; for (int32 I = 0; I < 3 && b; I++) b = Put(Q + I, Dr.Tip[S * 3 + F][I], 15 - I * 3.f); if (b) End(Q + 3, Tl_[F], 6); } }
	static const float Rn[] = { 50, 42, 36, 31, 32, 36, 54 }; for (int32 I = 0; I < 7 && b; I++) b = Put(36 + I, Dr.Neck[I], Rn[I]); for (int32 I = 0; I < 14 && b; I++) b = Put(44 + I, Dr.Tail[I], FMath::Lerp(44.f, 15.f, I / 13.f)); if (!b) return; R[43] = 34 * K; A[43] = Cw.TransformPosition(B.At(J[42]).TransformPosition(Dr.Lips)); End(58, 80, 8);
	const bool bNew = Fa.X.Num() != FALL || FVector::DistSquared(Fa.X[0], A[0]) > FMath::Square(350 * K); if (bNew) { Fa.X.SetNum(FALL); Fa.O.SetNum(FALL); Fa.Gz.Init(Dr.Floor, FALL); Fa.Wall.Init(FVector4(0, 0, 0, 0), FALL); for (int32 I = 0; I < FALL; I++) Fa.X[I] = Fa.O[I] = A[I]; Fa.Calm = Fa.Old = 0; }
	// what holds: two points, how far apart at least and at most, how firmly
	struct FHold { int32 A, B; float Lo, Hi, W; }; TArray<FHold, TInlineAllocator<160>> H; auto Hold = [&](int32 I, int32 Q, float Lo, float Hi, float W = 1) { const float D = FVector::Dist(A[I], A[Q]); H.Add({ I, Q, D * Lo, D * Hi, W }); }; auto Bend = [&](int32 I, float Lo) /* no sharper than this, but what the clip itself bends more may stay */ { const float Ln = FVector::Dist(A[I], A[I + 1]) + FVector::Dist(A[I + 1], A[I + 2]); H.Add({ I, I + 2, FMath::Min(Ln * Lo, float(FVector::Dist(A[I], A[I + 2])) * .985f), 1e9f, .3f }); };
	for (int32 O = 0; O < 36; O += 18)
	{
		Hold(O, O + 1, 1, 1); Hold(O + 1, O + 2, 1, 1); Hold(O, O + 2, .72f, 1.12f, .5f); Hold(O + 3, O + 4, 1, 1); Hold(O + 4, O + 5, 1, 1); Hold(O + 2, O + 5, .9f, 1, .5f); static const int32 Pm[] = { 2, 3, 6, 10, 14 }; for (int32 I = 0; I < 5; I++) for (int32 Q = I + 1; Q < 5; Q++) Hold(O + Pm[I], O + Pm[Q], 1, 1); Hold(O + 1, O + 6, .9f, 1.06f, .3f); Hold(O + 1, O + 14, .9f, 1.06f, .3f); Hold(O + 1, O + 10, .9f, 1.06f, .3f);
		for (int32 F = 0; F < 3; F++) { const int32 Q = O + 6 + F * 4; for (int32 I = 0; I < 3; I++) Hold(Q + I, Q + I + 1, 1, 1); Bend(Q, .97f); Bend(Q + 1, .97f); Hold(O + 2, Q + 1, .97f, 1.02f, .6f); if (F < 2) for (int32 I = 1; I < 4; I++) Hold(Q + I, Q + 4 + I, .45f, 1.02f, .5f); } Hold(O, O + 16, .4f, 1.1f, .4f); Hold(O, O + 17, .4f, 1.1f, .4f);
	}
	for (int32 I = 36; I < 43; I++) { Hold(I, I + 1, 1, 1); if (I < 42) Bend(I, .955f); } for (int32 I = 44; I < 58; I++) { Hold(I, I + 1, 1, 1); if (I < 57) Bend(I, .965f); }
	// the skin between the fingers and behind the forearm, as places in triangles of points; and her legs, which lie still while it comes down over them
	struct FSkin { int32 P[3]; float W[3], Q; }; static const TArray<FSkin> Skin = [] { TArray<FSkin> L; auto Tri = [&](int32 A, int32 B, int32 C) { for (int32 I = 0; I < 5; I++) for (int32 J = 0; J < 5 - I; J++) { FSkin Q = { { A, B, C }, { I / 4.f, J / 4.f, (4 - I - J) / 4.f }, 0 }; for (float W : Q.W) Q.Q += W * W; L.Add(Q); } }; for (int32 F = 0; F < 2; F++) for (int32 I = 0; I < 3; I++) { const int32 Q = 6 + F * 4 + I; Tri(Q, Q + 1, Q + 4); Tri(Q + 1, Q + 5, Q + 4); } Tri(1, 2, 14); Tri(1, 14, 15); Tri(1, 15, 16); Tri(1, 16, 17); return L; }();
	struct FLeg { FVector A, D; double Q; float Ra, Rb; }; TArray<FLeg, TInlineAllocator<7>> Leg[2]; for (int32 I = 0; I < 4; I++) { static const float Rl[4][4] = { { 48, 36, 28, 28 }, { 48, 36, 28, 28 }, { 62, 46, 38, 34 }, { 62, 46, 38, 34 } }; const int32 Nl = I < 2 ? 3 : 4; FVector X[5]; bool bL = true; for (int32 N = 0; N < Nl && bL; N++) { const auto Q = B(Dr.Limb[I][N]); bL = Q != INDEX_NONE; if (bL) X[N] = Cw.TransformPosition(B.At(Q).GetLocation()); } if (!bL) continue; X[Nl] = X[Nl - 1] + Cw.TransformVectorNoScale(FVector(0, 1, 0)) * 60 * K; for (int32 N = 0; N < Nl; N++) Leg[I & 1].Add({ X[N], X[N + 1] - X[N], FMath::Max(1., FVector::DistSquared(X[N], X[N + 1])), (Rl[I][N] + 5) * K, (Rl[I][FMath::Min(N + 1, Nl - 1)] + 5) * K }); }
	bool On[FALL] = {};
	auto Held = [](int32 I) { return I == 0 || I == 18 || I == 36 || I == 44; }; const FVector C0 = Cw.TransformPosition(B.At(B(Dr.Sp[2])).GetLocation()), C1 = Cw.TransformPosition(B.At(B(Dr.Sp[0])).GetLocation()); const bool bJump = bNew && Dr.Limp >= 1; /* a record that is loaded: all of it at once, in the same order */
	auto Feel = [&] { const FCollisionObjectQueryParams Ob(ECC_WorldStatic); FHitResult Q; for (int32 I = 0; I < FALL; I++) { const FVector X = Fa.X[I]; const double Z = FMath::Max(X.Z, Dr.Floor); Fa.Gz[I] = Wd->LineTraceSingleByObjectType(Q, FVector(X.X, X.Y, Z + 30), FVector(X.X, X.Y, Dr.Floor - 40), Ob) && !Q.bStartPenetrating ? Q.ImpactPoint.Z : FMath::Min(Fa.Gz[I], Dr.Floor); if (I >= 36) continue; FVector C = FMath::ClosestPointOnSegment(X, C0, C1), E = X; C.Z = E.Z = Z + 20; E += (E - C).GetSafeNormal2D() * 40 * K; const bool bW = Wd->LineTraceSingleByObjectType(Q, C, E, Ob) && !Q.bStartPenetrating && FMath::Abs(Q.ImpactNormal.Z) < .5; const FVector Nw = Q.ImpactNormal.GetSafeNormal2D(); Fa.Wall[I] = bW ? FVector4(Nw.X, Nw.Y, 0, Nw | Q.ImpactPoint) : FVector4(0, 0, 0, 0); } };
	const double T0 = FPlatformTime::Seconds(); if (Wd && Fa.Calm < 1 && !bJump) Feel(); const float Dt = bJump ? 13 : FMath::Min(Step, .1f); const int32 Sub = FMath::CeilToInt(Dt * 120); const float S = Sub ? Dt / Sub : 0; float Go = 0; if (Fa.Calm < 1) for (int32 N = 0; N < Sub; N++)
	{
		if (bJump && Wd && N % 24 == 0) Feel(); const float L = bJump ? FMath::Min(1.f, N * S / 4) : Dr.Limp, Pull = FMath::Square(8 * (1 - L)), Rub = 16 * (1 - L), Ease = FMath::Clamp(1.5f - Fa.Old / 2, 0.f, 1.f);
		for (int32 I = 0; I < FALL; I++)
		{
			if (Held(I)) { Fa.X[I] = Fa.O[I] = A[I]; continue; } FVector V = (Fa.X[I] - Fa.O[I]) / S; const float Air = I < 36 ? 2.6f : 5; if (I < 36 && Fa.X[I].Z > Dr.Floor + 70 * K) /* a wing that would stay lying against back or neck slips off it, outwards and to the back */ { const FVector Q = Cw.InverseTransformPosition(Fa.X[I]); V += Cw.TransformVectorNoScale(FVector((I < 18 ? 1 : -1) * (FMath::Abs(Q.X) < 260 ? 700 : 150), Q.Y > 0 || I % 18 == 1 ? -500 : 0, I % 18 == 1 ? -900 : 0)) * (L * L * Ease * S); if (const float Tall = (Fa.X[I].Z - Dr.Floor) / K - 110; I % 18 > 2 && Tall > 0) /* nor does it stay standing on its edge */ V += Cw.TransformVectorNoScale(FVector((I < 18 ? 1 : -1) * 6, -9, 0)) * (FMath::Min(Tall, 120.f) * L * L * Ease * S); } V += ((A[I] - Fa.X[I]) * Pull - V * (Rub + Air) + FVector(0, 0, -981 * L)) * S; if (On[I] || Fa.X[I].Z <= Fa.Gz[I] + R[I] + 1) { const float Gr = 7 + 50 * FMath::Min(1.f, Fa.Old / 4); V.X *= 1 - Gr * S; V.Y *= 1 - Gr * S; if (On[I]) V.Z *= 1 - Gr * S; } Fa.O[I] = Fa.X[I]; Fa.X[I] += V.GetClampedToMaxSize(1500) * S;
		}
		for (int32 T = 0; T < 8; T++)
		{
			for (auto& Q : H) { const FVector D = Fa.X[Q.B] - Fa.X[Q.A]; const float Ln = D.Size(), To = FMath::Clamp(Ln, Q.Lo, Q.Hi); if (Ln < .01f || To == Ln) continue; const float Wa = Held(Q.A) ? 0 : 1, Wb = Held(Q.B) ? 0 : 1; if (Wa + Wb == 0) continue; const FVector M = D * ((Ln - To) / Ln * Q.W / (Wa + Wb)); Fa.X[Q.A] += M * Wa; Fa.X[Q.B] -= M * Wb; }
			if (T == 0) FMemory::Memzero(On); if (T % 3 == 1) for (int32 O = 0; O < 36; O += 18) for (const FSkin& Q : Skin) /* nor the skin through a leg */
			{
				FVector& Xa = Fa.X[O + Q.P[0]]; FVector& Xb = Fa.X[O + Q.P[1]]; FVector& Xc = Fa.X[O + Q.P[2]]; const FVector X = Xa * Q.W[0] + Xb * Q.W[1] + Xc * Q.W[2]; for (const FLeg& G : Leg[O / 18])
				{
					const double U = FMath::Clamp(((X - G.A) | G.D) / G.Q, 0., 1.); const double Rb = FMath::Lerp(G.Ra, G.Rb, float(U)) * FMath::Min(1.f, L * 2); FVector D = X - G.A - G.D * U; if (D.SizeSquared() >= Rb * Rb) continue; D.Z = FMath::Max(D.Z, Rb * .2); /* over it, never under it */ const FVector M = D * (Rb / D.Size()) + G.A + G.D * U - X; for (int32 I = 0; I < 3; I++) if (Q.W[I] > 0) { Fa.X[O + Q.P[I]] += M * (Q.W[I] / Q.Q * (.15 + .45 * Ease)); On[O + Q.P[I]] = true; } break;
				}
			}
			for (int32 I = 0; I < FALL; I++) { if (Held(I)) continue; if (I < 36) /* not through the flank */ { const FVector C = FMath::ClosestPointOnSegment(Fa.X[I], C0, C1); const FVector D = Fa.X[I] - C; const float Ln = D.Size(), Rb = (I % 18 == 1 ? 78 : 88) * K * FMath::Min(1.f, L * 2); if (Ln < Rb && Ln > .1f) Fa.X[I] = C + D * (Rb / Ln); if (const FVector4& W = Fa.Wall[I]; (W.X != 0 || W.Y != 0) && Fa.X[I].Z < Dr.Floor + R[I] + 70 * K && Fa.X[I - I % 18 + 1].Z < Dr.Floor + 175 * K) /* only what is down slides away from a pillar: a wing that met it in the air would stay leaning there */ { const double In = FMath::Max(W.X * Fa.X[I].X + W.Y * Fa.X[I].Y - W.W - R[I], -.3); if (In < 0) { Fa.X[I].X -= W.X * In; Fa.X[I].Y -= W.Y * In; } } } const double Lo = FMath::Min(Fa.Gz[I] + R[I], L < 1 ? FMath::Max(A[I].Z, Fa.Gz[I] + R[I] * L) : 1e9); if (Fa.X[I].Z < Lo) Fa.X[I].Z = Lo; }
		}
		for (int32 I = 0; I < FALL; I++) if (!Held(I)) Fa.X[I] = Fa.O[I] + (Fa.X[I] - Fa.O[I]).GetClampedToMaxSize((I < 36 ? 900 : 260) * S); // heavy things: what the bones correct is never a throw
	}
	static const bool bTell = FParse::Param(FCommandLine::Get(), TEXT("EmNap")); if (bTell && Sub && Fa.Calm < 1 && !bJump) { int32 W = 0; float M = 0; for (int32 I = 0; I < FALL; I++) if (const float Q = FVector::Dist(Fa.X[I], Fa.O[I]) / S; Q > M) { M = Q; W = I; } static int32 Nn = 0; if (++Nn % 60 == 0) UE_LOG(LogTemp, Display, TEXT("EMBER nap: limp %.2f since %.1f s, point %d the fastest with %.0f cm/s"), Dr.Limp, Fa.Old, W, M); }
	if (Sub && Fa.Calm < 1) { for (int32 I = 0; I < FALL; I++) Go = FMath::Max(Go, float(FVector::Dist(Fa.X[I], Fa.O[I])) / S); Fa.Old += Dr.Limp >= 1 && !bJump ? Dt : 0; /* stone holds leather: what creeps comes to rest */ Fa.Calm = bJump || Fa.Old > 9 ? 1 : Fa.Old > 0 && Go < 4 ? Fa.Calm + Dt : 0; if (Fa.Calm >= 1 || bJump) { float Hi[2] = {}; for (int32 I = 0; I < 36; I++) if (I % 18) Hi[I / 18] = FMath::Max(Hi[I / 18], float(Fa.X[I].Z - Dr.Floor) / 100); UE_LOG(LogTemp, Display, TEXT("EMBER the dragon sleeps: wings no higher than %.2f and %.2f m, lips at %.2f, tail at %.2f (%.0f ms)"), Hi[0], Hi[1], (Fa.X[43].Z - Dr.Floor) / 100, (Fa.X[58].Z - Dr.Floor) / 100, (FPlatformTime::Seconds() - T0) * 1000); } } // once all of it lies still nothing is computed any more
	// the bones follow the points
	auto To = [&](int32 I, int32 Q) { const FVector O = B.At(J[I]).GetLocation(), D = (J[Q] != INDEX_NONE ? B.At(J[Q]).GetLocation() : Q == 43 ? B.At(J[42]).TransformPosition(Dr.Lips) : B.At(J[I]).TransformPosition(P[J[I]].GetTranslation().GetSafeNormal() * 50)) - O; B.Turn(J[I], FQuat::FindBetweenVectors(D, Cw.InverseTransformVector(Fa.X[Q] - Fa.X[I]))); };
	for (int32 O = 0; O < 36; O += 18)
	{
		auto Roll = [&](int32 I, int32 Q, int32 N) /* about its own length, so that the skin on it lies where N is */ { const FVector C = B.At(J[O + I]).GetLocation(), Ax = (B.At(J[O + Q]).GetLocation() - C).GetSafeNormal(), U = FVector::VectorPlaneProject(B.At(J[O + N]).GetLocation() - C, Ax).GetSafeNormal(), V = FVector::VectorPlaneProject(Cw.InverseTransformVector(Fa.X[O + N] - Fa.X[O + I]), Ax).GetSafeNormal(); B.Turn(J[O + I], FQuat(Ax, FMath::Atan2((U ^ V) | Ax, U | V))); };
		To(O, O + 1); Roll(0, 1, 2); To(O + 1, O + 2); Roll(1, 2, 15); To(O + 2, O + 6); Roll(2, 6, 14);
		To(O + 3, O + 4); To(O + 4, O + 5); for (int32 F = 0; F < 3; F++) for (int32 I = 0; I < 3; I++) To(O + 6 + F * 4 + I, O + 7 + F * 4 + I);
	}
	for (int32 I = 36; I < 43; I++) To(I, I + 1); for (int32 I = 44; I < 58; I++) To(I, I + 1);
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
