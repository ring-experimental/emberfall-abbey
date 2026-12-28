#include "EmberAnim.h"
#include "EmberFighter.h"
#include "Animation/AnimSequence.h"

void FEmAnimProxy::PreUpdate(UAnimInstance* I, float Dt)
{
	FAnimInstanceProxy::PreUpdate(I, Dt); Base.Reset(); Up.Reset();
	const AEmFighter* F = Cast<AEmFighter>(I->GetOwningActor()); if (!F) return;
	for (auto& L : F->Base) if (L.Seq) Base.Add({ L.Seq, L.T, L.W, L.bLoop });
	for (auto& L : F->Upper) if (L.Seq && L.W > .001f) Up.Add({ L.Seq, L.T, L.W, L.bLoop });
	UpperRoot = F->UpperRoot;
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
		const FBoneContainer& BC = Out.Pose.GetBoneContainer(); TBitArray<> M(false, Out.Pose.GetNumBones()); const int32 Root = BC.GetPoseBoneIndexForBoneName(UpperRoot);
		for (const FCompactPoseBoneIndex B : Out.Pose.ForEachBoneIndex()) { const FCompactPoseBoneIndex P = BC.GetParentBoneIndex(B); M[B.GetInt()] = BC.MakeMeshPoseIndex(B).GetInt() == Root || (P != INDEX_NONE && M[P.GetInt()]); }
		for (auto& L : Up) Mix(L, &M);
	}
	// the way is walked by code (chars.json), never by the root bone
	if (Out.Pose.GetNumBones()) { FTransform& R = Out.Pose[FCompactPoseBoneIndex(0)]; R.SetTranslation(FVector(0, 0, R.GetTranslation().Z)); }
	Out.Pose.NormalizeRotations(); return true;
}
