#pragma once
// Поза ядра на сетке Unreal
#include "QdAxes.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"
struct FQdSkeleton
{
	TArray<FTransform> RestG; const qd::Rig* Rig = nullptr;
	double Init(const USkinnedAsset* M, const qd::Rig& R) // возвращает расхождение с ядром в сантиметрах
	{
		const FReferenceSkeleton& Sk = M->GetRefSkeleton(); const TArray<FTransform>& L = Sk.GetRefBonePose(); RestG.SetNum(L.Num()); Rig = &R; double Worst = 0;
		for (int32 i = 0; i < L.Num(); i++) { const int32 P = Sk.GetParentIndex(i); RestG[i] = P < 0 ? L[i] : L[i] * RestG[P]; if (i < qd::BONES) Worst = FMath::Max(Worst, FVector::Dist(RestG[i].GetLocation(), QdAxes::Pos(R.restG[i].p))); }
		return L.Num() == qd::BONES ? Worst : 1e9;
	}
	void Put(UPoseableMeshComponent* C, const qd::Pose& Pose, const FTransform& World, const FVector* Scale = nullptr) const
	{
		C->SetWorldTransform(World); if (RestG.Num() < qd::BONES || C->BoneSpaceTransforms.Num() < qd::BONES) return;
		FTransform G[qd::BONES];
		for (int i = 0; i < qd::BONES; i++) { G[i] = RestG[i] * QdAxes::Xf(Pose.g[i] * Rig->restG[i].inv()); if (Scale) G[i].SetScale3D(Scale[i]); }
		for (int i = 0; i < qd::BONES; i++) C->BoneSpaceTransforms[i] = Rig->parent[i] < 0 ? G[i] : G[i].GetRelativeTransform(G[Rig->parent[i]]);
		C->MarkRefreshTransformDirty(); C->RefreshBoneTransforms();
	}
};
