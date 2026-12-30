#include "EmberAnim.h"
#include "EmberFighter.h"
#include "Animation/AnimSequence.h"

void FEmAnimProxy::PreUpdate(UAnimInstance* I, float Dt)
{
	FAnimInstanceProxy::PreUpdate(I, Dt); Base.Reset(); Up.Reset();
	const AEmFighter* F = Cast<AEmFighter>(I->GetOwningActor()); if (!F) return;
	for (auto& L : F->Base) if (L.Seq) Base.Add({ L.Seq, L.T, L.W, L.bLoop });
	for (auto& L : F->Upper) if (L.Seq && L.W > .001f) Up.Add({ L.Seq, L.T, L.W, L.bLoop });
	Dr = F->Dr; Sink = F->Sink; UpperRoot = F->UpperRoot; StoopW = F->StoopW * F->StoopW * (3 - 2 * F->StoopW); if (StoopW > .002f) { StoopR = F->StoopR; Hand = F->GetMesh()->GetSocketBoneName(F->SockR); Unit = F->GetMesh()->GetComponentScale().X; FVector A, B; F->Tip(A, B); const FTransform H = F->GetMesh()->GetBoneTransform(Hand); TipA = H.InverseTransformPosition(A); TipB = H.InverseTransformPosition(B); }
}
bool FEmAnimProxy::Evaluate(FPoseContext& Out)
{
	if (!Base.Num()) { Out.ResetToRefPose(); return true; }
	auto Pose = [](FPoseContext& C, const FL& L) { FAnimationPoseData D(C); L.Seq->GetAnimationPose(D, FAnimExtractContext(double(L.bLoop ? L.T : FMath::Min(L.T, L.Seq->GetPlayLength() - .001f)), false, FDeltaTimeRecord(), L.bLoop)); };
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
void FEmAnimProxy::Drake(FCompactPose& P) const
{
	const FBoneContainer& BC = P.GetBoneContainer(); auto Bone = [&](FName N) { const int32 I = N.IsNone() ? INDEX_NONE : BC.GetPoseBoneIndexForBoneName(N); return I == INDEX_NONE ? FCompactPoseBoneIndex(INDEX_NONE) : BC.MakeCompactPoseIndex(FMeshPoseBoneIndex(I)); };
	auto At = [&](FCompactPoseBoneIndex B) { FTransform T = P[B]; for (B = BC.GetParentBoneIndex(B); B != INDEX_NONE; B = BC.GetParentBoneIndex(B)) T = T * P[B]; return T; }; auto Rot = [&](FCompactPoseBoneIndex B, const FVector& Ax, float A) { if (B == INDEX_NONE || FMath::Abs(A) < 1e-4f) return; const FCompactPoseBoneIndex Pa = BC.GetParentBoneIndex(B); const FQuat Q = Pa == INDEX_NONE ? FQuat::Identity : At(Pa).GetRotation(); P[B].SetRotation((Q.Inverse() * FQuat(Ax, -A) * Q * P[B].GetRotation()).GetNormalized()); };
	auto Wrap = [](float A) { return FMath::UnwindRadians(A); }; const float* V = Dr.V; const FVector Zu(0, 0, 1), R(1, 0, 0);
	{ const FQuat M = FQuat(R, -V[TBx]) * FQuat(Zu, -V[TBy]) * FQuat(FVector(0, 1, 0), -V[TRz]); FVector O = M.RotateVector(FVector(Dr.Of.X, Dr.Of.Z, 0) * 100); O.Z = Dr.Of.Y * 100 + V[TY] * 100 / Dr.K; O.Y += V[TZ] * 100 + V[THs] * Dr.Reach * 100 / Dr.K; for (const FCompactPoseBoneIndex B : P.ForEachBoneIndex()) if (BC.GetParentBoneIndex(B) == INDEX_NONE) { P[B].SetTranslation(M.RotateVector(P[B].GetTranslation()) + O); P[B].SetRotation((M * P[B].GetRotation()).GetNormalized()); } }
	const float Ny = (V[TNy] + Dr.Hy) / 5, Np = (V[TNp] + Dr.Hp) / 5; float Nl = Dr.El; FCompactPoseBoneIndex N[5] = { Bone(Dr.Neck[0]), Bone(Dr.Neck[1]), Bone(Dr.Neck[2]), Bone(Dr.Neck[3]), Bone(Dr.Neck[4]) };
	for (int32 I = 0; I < 5; I++)
	{
		if (N[I] == INDEX_NONE) return; Rot(N[I], Zu, Ny); const float C2 = I < 2 ? -V[TNc] * .8f : I > 2 ? V[TNc] * .62f : 0, H = V[TBy] + Ny * (I + 1); const FVector S = FQuat(Zu, -H).RotateVector(R); Rot(N[I], S, Np + C2); if (V[TNu] <= .01f) continue;
		const FTransform T = At(N[I]); const FVector A = T.GetLocation(), B = I < 4 ? At(N[I + 1]).GetLocation() : A + T.GetRotation().RotateVector(FVector(0, .1f, 1.5f)) * 67.2f, U = B - A; if (!I && Dr.bLie) Nl = FMath::Asin(FMath::Clamp((float(A.Z) / 100 - 1.1f) / 1.9f, .3f, .97f)); const float Want = Dr.bLie ? (I < 4 ? Nl : .62f) : Nl * (I < 4 ? 1.12f : .8f); Rot(N[I], S, Wrap(Want - FMath::Atan2(-U.Z, U.X * FMath::Sin(H) + U.Y * FMath::Cos(H))) * V[TNu]);
	}
	if (V[TJaw] > .001f) Rot(Bone(Dr.Jaw), FQuat(Zu, -Ny * 5).RotateVector(R), V[TJaw] * .75f);
	const float Tp = V[TTp] + FMath::Min(0.f, V[TBx]) * 1.05f; if (V[TTu] > .01f || FMath::Abs(Tp) > .001f) for (int32 I = 0; I < 17; I++) { const auto B = Bone(Dr.Tail[I]); if (B == INDEX_NONE) break; if (V[TTu] > .01f && I < 16) { const auto Nx = Bone(Dr.Tail[I + 1]); if (Nx == INDEX_NONE) break; const FVector U = At(Nx).GetLocation() - At(B).GetLocation(); Rot(B, Zu, Wrap(V[TBy] + PI + Dr.Lag[I] * FMath::Min(1.f, (I + 1) / 6.f) - FMath::Atan2(U.X, U.Y)) * V[TTu]); } if (I < 5) Rot(B, R, -Tp / 5); }
	Rot(Bone(Dr.AL), R, -V[TAL]); Rot(Bone(Dr.AR), R, -V[TAR]);
}
