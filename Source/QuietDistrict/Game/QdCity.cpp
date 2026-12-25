#include "QdCity.h"
#include "QdMenu.h"
#include "QdData.h"
#include "QdPose.h"
#include "Core/Town.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "CanvasItem.h"
#include "Components/AudioComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/Font.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollection.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWave.h"
#include "Styling/CoreStyle.h"
#include "UObject/ConstructorHelpers.h"

static double Db(double x) { return FMath::Pow(10.0, x / 20); }
static const TCHAR* BreedName(qd::Breed B) { switch (B) { case qd::Breed::Runner: return TEXT("runner"); case qd::Breed::Brute: return TEXT("brute"); case qd::Breed::Screamer: return TEXT("screamer"); case qd::Breed::Hunter: return TEXT("hunter"); case qd::Breed::Spitter: return TEXT("spitter"); default: return TEXT("walker"); } }

AQdCity::AQdCity()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); PrimaryActorTick.bCanEverTick = false;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Ball(TEXT("/Engine/BasicShapes/Sphere.Sphere")); const TCHAR* Names[4] = {TEXT("Blood"), TEXT("Spark"), TEXT("Dust"), TEXT("Slime")};
	for (const TCHAR* N : Names) { UInstancedStaticMeshComponent* C = CreateDefaultSubobject<UInstancedStaticMeshComponent>(N); C->SetupAttachment(RootComponent); C->SetStaticMesh(Ball.Object); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(false); C->SetMobility(EComponentMobility::Movable); Drops.Add(C); }
	for (int i = 0; i < 6; i++) { UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Spit%d"), i)); C->SetupAttachment(RootComponent); C->SetStaticMesh(Ball.Object); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(false); C->SetRelativeScale3D(FVector(0.16)); C->SetVisibility(false); Balls.Add(C); }
	for (int i = 0; i < 3; i++) { UPointLightComponent* C = CreateDefaultSubobject<UPointLightComponent>(*FString::Printf(TEXT("UvLamp%d"), i)); C->SetupAttachment(RootComponent); C->SetIntensityUnits(ELightUnits::Candelas); C->SetIntensity(0); C->SetLightColor(FLinearColor(0.32f, 0.12f, 1)); C->SetAttenuationRadius(1300); C->SetSourceRadius(8); C->SetCastShadows(i == 0); C->SetVisibility(false); Uv.Add(C); }
}

void AQdCity::BeginPlay()
{
	Super::BeginPlay(); UMaterialInterface *Drop = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Mat/M_Drop.M_Drop")), *Glow = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Mat/M_Glow.M_Glow"));
	const FLinearColor Col[4] = {FLinearColor(0.13f, 0.004f, 0.004f), FLinearColor(9, 4.2f, 1.1f), FLinearColor(0.25f, 0.23f, 0.2f), FLinearColor(0.3f, 0.42f, 0.05f)};
	for (int i = 0; i < 4; i++) if (UMaterialInterface* M = i == 1 ? Glow : Drop) { UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(M, this); D->SetVectorParameterValue(TEXT("Color"), Col[i]); Drops[i]->SetMaterial(0, D); if (i == 3) for (auto& B : Balls) B->SetMaterial(0, D); }
	Mpc = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/Mat/MPC_World.MPC_World"));

	TArray<FAssetData> Found; FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get().ScanPathsSynchronous({TEXT("/Game/Sfx")}); FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get().GetAssetsByPath(TEXT("/Game/Sfx"), Found);
	for (const FAssetData& A : Found) if (USoundWave* W = Cast<USoundWave>(A.GetAsset())) { FString N = A.AssetName.ToString(); int32 U; if (N.FindLastChar('_', U) && N.Mid(U + 1).IsNumeric()) N.LeftInline(U); Bank.FindOrAdd(N).Add(W); Waves.Add(W); }
	Near = NewObject<USoundAttenuation>(this); FSoundAttenuationSettings& S = Near->Attenuation; S.bAttenuate = true; S.bSpatialize = true; S.DistanceAlgorithm = EAttenuationDistanceModel::Inverse; S.AttenuationShapeExtents = FVector(250); S.FalloffDistance = 7000; S.dBAttenuationAtMax = -60;
	const FQdData& D = FQdData::Get(); const FVector Home = QdAxes::Pos(D.Safe); for (int i = 0; i < Uv.Num(); i++) Uv[i]->SetWorldLocation(Home + FVector(FMath::Cos(i * 2.1) * 320, FMath::Sin(i * 2.1) * 320, 240));
	UE_LOG(LogTemp, Display, TEXT("QD звуков %d, общих параметров неба %s"), Waves.Num(), Mpc ? TEXT("есть") : TEXT("нет"));
}
void AQdCity::EndPlay(const EEndPlayReason::Type Reason)
{
	for (TPair<FString, FQdSkeleton*>& S : Skeletons) delete S.Value; Skeletons.Empty(); // скелеты на куче, карта их не держит
	Super::EndPlay(Reason);
}

// ------------------------------------------------------------------ звук
void AQdCity::Play(const qd::Cue& C)
{
	const TArray<USoundWave*>* L = Bank.Find(UTF8_TO_TCHAR(C.name.c_str())); if (!L || L->IsEmpty()) return;
	USoundWave* W = (*L)[Rnd.RandHelper(L->Num())]; const float V = float(Db(C.a) * Loud), P = float(C.b * Rnd.FRandRange(0.95f, 1.05f));
	if (C.here) UGameplayStatics::PlaySound2D(this, W, V, P); else UGameplayStatics::PlaySoundAtLocation(this, W, QdAxes::Pos(C.p), FRotator::ZeroRotator, V, P, 0, Near);
}
void AQdCity::Level(const TCHAR* Name, double Want, double Dt)
{
	double& At = LoopAt.FindOrAdd(Name); At = FMath::FInterpConstantTo(At, Want, Dt, 0.45); UAudioComponent*& C = LoopOf.FindOrAdd(Name);
	if (!C && At > 0.002) if (const TArray<USoundWave*>* L = Bank.Find(Name)) { C = UGameplayStatics::SpawnSound2D(this, (*L)[0], 0.01f, 1, 0, nullptr, false, false); if (C) Loops.Add(C); }
	if (!C) return;
	if (At > 0.002 && !C->IsPlaying()) C->Play();
	C->SetVolumeMultiplier(float(At * Loud)); if (At < 0.001 && C->IsPlaying()) C->Stop();
}

// ------------------------------------------------------------------ брызги
void AQdCity::Splash(const qd::Cue& C)
{
	const FVector P = QdAxes::Pos(C.p), N = QdAxes::Dir(C.n).GetSafeNormal(); int Kind = 0, Count = 0; double Speed = 0, Life = 1, Size = 1, Spread = 1;
	switch (C.kind)
	{
	case qd::Cue::Blood: Kind = 0; Count = int(16 * C.a); Speed = 260; Life = 6; Size = 1.5; Spread = 0.75; break;
	case qd::Cue::Spark: case qd::Cue::Zap: Kind = 1; Count = 14; Speed = 420; Life = 0.4; Size = 0.7; Spread = 0.9; break;
	case qd::Cue::Dust: Kind = 2; Count = 10; Speed = 130; Life = 0.7; Size = 0.9; Spread = 1; break;
	case qd::Cue::Splash: Kind = 3; Count = 18; Speed = 230; Life = 4; Size = 1.7; Spread = 0.9; break;
	default: return;
	}
	for (int i = 0; i < Count && Bits.Num() < 900; i++) { FDrop D; D.P = P; D.V = (N + Rnd.VRand() * Spread + FVector(0, 0, 0.25)).GetSafeNormal() * Speed * Rnd.FRandRange(0.3f, 1.2f); D.Life = Life * Rnd.FRandRange(0.6f, 1.2f); D.Size = Size * Rnd.FRandRange(0.5f, 1.6f); D.Kind = Kind; Bits.Add(D); }
}
void AQdCity::Flying(qd::Town& T, double Dt)
{
	TArray<FTransform> X[4];
	for (int i = Bits.Num() - 1; i >= 0; i--)
	{
		FDrop& D = Bits[i]; D.Life -= Dt; if (D.Life <= 0) { Bits.RemoveAtSwap(i); continue; }
		if (!D.Lies)
		{
			D.V.Z -= (D.Kind == 2 ? 120 : 980) * Dt; const FVector Go = D.V * Dt; const double L = Go.Size(); const qd::V O(D.P.X / 100, D.P.Z / 100, D.P.Y / 100), U(Go.X, Go.Z, Go.Y);
			if (const qd::Hit H = L > 0.01 ? T.Ray(O, U / L, L / 100 + 0.01) : qd::Hit()) { if (D.Kind == 0 || D.Kind == 3) { D.Lies = true; D.P = QdAxes::Pos(H.p); D.V = QdAxes::Dir(H.n); D.Size *= 1.9; } else D.V = FMath::GetReflectionVector(D.V, QdAxes::Dir(H.n)) * 0.35; } else D.P += Go;
		}
		const double K = D.Size * FMath::Min(1.0, D.Life * 3) / 100; // сфера движка метровая
		if (D.Lies) X[D.Kind].Add(FTransform(FRotationMatrix::MakeFromZ(D.V).ToQuat(), D.P, FVector(K, K, K * 0.12))); else X[D.Kind].Add(FTransform(FRotationMatrix::MakeFromZ(D.V).ToQuat(), D.P, FVector(K * 0.7, K * 0.7, K * (D.Kind == 1 ? 6 : 1.6))));
	}
	for (int k = 0; k < 4; k++) { if (X[k].Num() == 0 && Drops[k]->GetInstanceCount() == 0) continue; if (X[k].Num() == Drops[k]->GetInstanceCount()) Drops[k]->BatchUpdateInstancesTransforms(0, X[k], true, true, true); else { Drops[k]->ClearInstances(); Drops[k]->AddInstances(X[k], false, true); } }
	for (int i = 0; i < Balls.Num(); i++) { const bool On = size_t(i) < T.blobs.size(); Balls[i]->SetVisibility(On); if (On) Balls[i]->SetWorldLocation(QdAxes::Pos(T.blobs[size_t(i)].p)); }
}

// ------------------------------------------------------------------ заражённые
void AQdCity::People(qd::Town& T)
{
	const qd::V Me = T.hero.pk.pos;
	for (int i = Bodies.Num() - 1; i >= 0; i--)
	{
		bool Here = false; for (const auto& F : T.foes) Here = Here || F->id == Bodies[i].Id;
		if (!Here) { if (Bodies[i].Sob) { Bodies[i].Sob->Stop(); Loops.Remove(Bodies[i].Sob); Bodies[i].Sob->DestroyComponent(); } Bodies[i].C->SetVisibility(false); Spare.FindOrAdd(Bodies[i].Key).Add(Bodies[i].C); Bodies.RemoveAtSwap(i); }
	}
	if (!Warmed.Num()) // все модели, материалы и скелеты заражённых читаются на старте, а не посреди боя
	{
		const double T0 = FPlatformTime::Seconds(); const uint32 Quiet = LOAD_Quiet | LOAD_NoWarn;
		for (const auto& [Name, Rig] : T.People())
		{
			const FString Who = UTF8_TO_TCHAR(Name.c_str()); USkeletalMesh* M = Name == "player" ? nullptr : LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("/Game/People/%s/%s.%s"), *Who, *Who, *Who), nullptr, Quiet); if (!M) continue;
			Warmed.Add(M); if (!Skeletons.Contains(Who)) { FQdSkeleton* K = new FQdSkeleton; const double E = K->Init(M, Rig); if (E > 0.1) UE_LOG(LogTemp, Error, TEXT("QD скелет %s расходится на %.2f см"), *Who, E); Skeletons.Add(Who, K); }
			for (const FSkeletalMaterial& S : M->GetMaterials()) for (int32 b = 0; b < 6; b++) { const FString N = FString::Printf(TEXT("MI_z_%s_%s_%s"), BreedName(qd::Breed(b)), *Who, *S.MaterialSlotName.ToString()); if (UObject* I = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Mat/%s.%s"), *N, *N), nullptr, Quiet)) Warmed.Add(I); }
		}
		UE_LOG(LogTemp, Display, TEXT("QD заранее загружено %d за %.0f мс"), Warmed.Num(), (FPlatformTime::Seconds() - T0) * 1000); if (!Warmed.Num()) Warmed.Add(this);
	}
	for (const auto& F : T.foes)
	{
		FBody* B = Bodies.FindByPredicate([&](const FBody& Q) { return Q.Id == F->id; }); const FString Who = UTF8_TO_TCHAR(F->who.c_str());
		if (!B)
		{
			FBody N; N.Id = F->id; N.Key = FString(BreedName(F->breed)) + TEXT("_") + Who; TArray<UPoseableMeshComponent*>& Pool = Spare.FindOrAdd(N.Key);
			if (Pool.Num()) N.C = Pool.Pop();
			else
			{
				USkeletalMesh* M = LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("/Game/People/%s/%s.%s"), *Who, *Who, *Who)); if (!M) { UE_LOG(LogTemp, Error, TEXT("QD нет сетки %s"), *Who); continue; }
				N.C = NewObject<UPoseableMeshComponent>(this); N.C->SetupAttachment(RootComponent); N.C->SetUsingAbsoluteLocation(true); N.C->SetUsingAbsoluteRotation(true); N.C->SetUsingAbsoluteScale(true); N.C->SetSkinnedAssetAndUpdate(M); N.C->SetCollisionEnabled(ECollisionEnabled::NoCollision); N.C->SetBoundsScale(2.5f); N.C->RegisterComponent(); Meshes.Add(N.C);
				const TArray<FSkeletalMaterial>& S = M->GetMaterials();
				for (int32 i = 0; i < S.Num(); i++) { const FString Name = FString::Printf(TEXT("MI_z_%s_%s"), *N.Key, *S[i].MaterialSlotName.ToString()); if (UMaterialInterface* I = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Mat/%s.%s"), *Name, *Name))) N.C->SetMaterial(i, UMaterialInstanceDynamic::Create(I, this)); else UE_LOG(LogTemp, Warning, TEXT("QD нет материала %s"), *Name); }
				if (!Skeletons.Contains(Who)) { FQdSkeleton* K = new FQdSkeleton; const double E = K->Init(M, T.People().at(F->who)); if (E > 0.1) UE_LOG(LogTemp, Error, TEXT("QD скелет %s расходится на %.2f см"), *Who, E); Skeletons.Add(Who, K); }
			}
			Bodies.Add(N); B = &Bodies.Last();
		}
		const double D = F->pos.dist(Me);
		if (F->breed == qd::Breed::Screamer) // живая крикунья плачет в 3D, на смерти петля глохнет
		{
			if (!B->Sob) if (const TArray<USoundWave*>* Cry = Bank.Find(TEXT("sob"))) if (!Cry->IsEmpty()) { B->Sob = UGameplayStatics::SpawnSoundAttached((*Cry)[0], B->C, NAME_None, FVector(0, 0, 150), EAttachLocation::KeepRelativeOffset, false, float(Db(2) * Loud), 1, 0, Near, nullptr, false); if (B->Sob) Loops.Add(B->Sob); }
			if (B->Sob) { B->C->SetWorldLocation(QdAxes::Pos(F->pos)); B->Sob->SetVolumeMultiplier(float(Db(2) * Loud)); if (F->dead) { if (B->Sob->IsPlaying()) B->Sob->Stop(); } else if (!B->Sob->IsPlaying()) B->Sob->Play(); }
		}
		B->C->SetVisibility(D < 95); if (D >= 95) continue;
		B->C->SetCastShadow(D < 45); FTransform X = QdAxes::Xf(F->Model()); X.SetScale3D(FVector(F->sc.x, F->sc.z, F->sc.y));
		if (const double Sac = F->Sac(); Sac > 0) { FVector Sw[qd::BONES]; for (FVector& V : Sw) V = FVector::OneVector; Sw[qd::SPINE] = FVector(1.2 + 0.05 * Sac); Sw[qd::CHEST] = FVector(1.12); Sw[qd::NECK] = FVector(1.1 + 0.42 * Sac); for (int b : {qd::UARM_L, qd::FARM_L, qd::UARM_R, qd::FARM_R}) Sw[b] = FVector(0.86); Skeletons[Who]->Put(B->C, F->pose, X, Sw); } // раздутые живот и горло
		else Skeletons[Who]->Put(B->C, F->pose, X);
		const double Shock = F->shocked > 0 ? 1 : F->state == qd::St::Burn ? 0.6 : 0;
		if (FMath::Abs(B->Gore - F->gore) > 0.02 || B->Shock != Shock) { B->Gore = F->gore; B->Shock = Shock; for (int32 i = 0; i < B->C->GetNumMaterials(); i++) if (UMaterialInstanceDynamic* M = Cast<UMaterialInstanceDynamic>(B->C->GetMaterial(i))) { M->SetScalarParameterValue(TEXT("gore"), float(F->gore)); M->SetScalarParameterValue(TEXT("shock"), float(Shock)); } }
	}
}

// ------------------------------------------------------------------ добыча и жилые дома
struct FQdGuestPose { qd::Pose Pose; qd::Player Anim; };
void AQdCity::Furnish(qd::Town& T)
{
	static const TCHAR *Body[4] = {TEXT("chest_body"), TEXT("locker_body"), TEXT("bag_body"), TEXT("tools_body")}, *Lid[4] = {TEXT("chest_lid"), TEXT("locker_door"), TEXT("bag_flap"), TEXT("tools_lid")};
	const auto Make = [this](const FString& Name, const FTransform& X, float Far) { UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *Name); UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this); C->SetupAttachment(RootComponent); C->SetStaticMesh(M); C->SetWorldTransform(X); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCullDistance(Far); C->RegisterComponent(); if (!M) UE_LOG(LogTemp, Error, TEXT("QD нет предмета %s"), *Name); return C; };
	const auto Loot = [](const TCHAR* N) { return FString::Printf(TEXT("/Game/Loot/%s.%s"), N, N); };
	for (const qd::Stash& S : T.loot.boxes) { const FTransform X = QdAxes::Xf(qd::X{qd::Q::axis(qd::UP, S.yaw), S.p}); Boxes.Add(Make(Loot(Body[int(S.kind)]), X, 7000)); Lids.Add(Make(Loot(Lid[int(S.kind)]), X, 7000)); }
	for (const qd::Drop& D : T.loot.drops) Small.Add(Make(Loot(*FString::Printf(TEXT("item_%d"), int(D.what))), QdAxes::Xf(qd::X{qd::Q::axis(qd::UP, D.yaw), D.p}), 3500));
	UMaterialInterface* Glow = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Mat/M_Glow.M_Glow")); static const TCHAR* Who[5] = {TEXT("civ_male_a"), TEXT("civ_female_a"), TEXT("police"), TEXT("civ_female_b"), TEXT("civ_male_b")}; int n = 0;
	for (const qd::Home& H : T.homes)
	{
		const auto Lamp = [&](const qd::V& P, FLinearColor Col, float R, bool bShade) { UPointLightComponent* L = NewObject<UPointLightComponent>(this); L->SetupAttachment(RootComponent); L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(0); L->SetLightColor(Col); L->SetAttenuationRadius(R); L->SetSourceRadius(6); L->SetCastShadows(bShade); L->SetWorldLocation(QdAxes::Pos(P)); L->RegisterComponent(); return L; };
		Warmth.Add(Lamp(H.lamp, FLinearColor(1, 0.62f, 0.3f), 1300, true)); Doors.Add(Lamp(H.uv + qd::DOWN * 0.12, FLinearColor(0.32f, 0.12f, 1), 1100, false));
		const auto Tube = [&](const qd::V& P, FVector Scale, FLinearColor Col) { UStaticMeshComponent* C = Make(TEXT("/Engine/BasicShapes/Sphere.Sphere"), FTransform(QdAxes::Rot(qd::Q::axis(qd::UP, H.yaw)), QdAxes::Pos(P), Scale), 12000); C->SetCastShadow(false); if (Glow) { UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Glow, this); M->SetVectorParameterValue(TEXT("Color"), Col); C->SetMaterial(0, M); } return C; };
		Tubes.Add(Tube(H.lamp + qd::UP * 0.05, FVector(0.085, 0.085, 0.11), FLinearColor(16, 8.6f, 3.6f))); Tubes.Add(Tube(H.uv, FVector(0.78, 0.035, 0.035), FLinearColor(3.2f, 1.1f, 11)));
		FGuest G; G.Who = Who[n % 5]; G.Yaw = H.yaw; USkeletalMesh* M = LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("/Game/People/%s/%s.%s"), *G.Who, *G.Who, *G.Who)); const qd::Rig& Rig = T.People().at(TCHAR_TO_UTF8(*G.Who)); n++; if (!M) continue;
		G.C = NewObject<UPoseableMeshComponent>(this); G.C->SetupAttachment(RootComponent); G.C->SetUsingAbsoluteLocation(true); G.C->SetUsingAbsoluteRotation(true); G.C->SetSkinnedAssetAndUpdate(M); G.C->SetCollisionEnabled(ECollisionEnabled::NoCollision); G.C->SetBoundsScale(2); G.C->RegisterComponent(); Meshes.Add(G.C);
		TSharedPtr<FQdGuestPose> P = MakeShared<FQdGuestPose>(); P->Pose.rig = P->Anim.rig = &Rig; for (int i = 0; i < qd::BONES; i++) P->Pose.local[i] = Rig.rest[i]; P->Pose.Solve(); P->Anim.Play(n % 2 ? "idle" : "idle_var", 0.8 + n * 0.05, 0); Guests.Add(G); Poses.Add(P); if (!Skeletons.Contains(G.Who)) { FQdSkeleton* K = new FQdSkeleton; K->Init(M, Rig); Skeletons.Add(G.Who, K); }
	}
}
void AQdCity::Rooms(qd::Town& T, double Dt)
{
	if (!bBuilt) { bBuilt = true; Furnish(T); }
	const qd::V Me = T.hero.pk.pos;
	for (int i = 0; i < Lids.Num(); i++) // крышка на петле
	{
		const qd::Stash& S = T.loot.boxes[size_t(i)]; const double D = S.p.dist(Me); Boxes[i]->SetCastShadow(D < 30); Lids[i]->SetCastShadow(D < 30); if (D > 40 && Lids[i]->ComponentTags.Num()) continue; if (!Lids[i]->ComponentTags.Num()) Lids[i]->ComponentTags.Add(TEXT("ok"));
		const qd::V Z = S.Size(); const double e = qd::smooth(0, 1, S.lid); qd::X L; const qd::V Side(1, 0, 0);
		switch (S.kind)
		{
		case qd::Crate::Chest: L = {qd::Q::axis(Side, -1.75 * e), qd::V(0, 0.47, -Z.z / 2)}; break; case qd::Crate::Locker: L = {qd::Q::axis(qd::UP, -1.9 * e), qd::V(-Z.x / 2, 0, Z.z / 2)}; break;
		case qd::Crate::Bag: L = {qd::Q::axis(Side, -1.9 * e), qd::V(0, 0.44, -0.13)}; break; default: L = {qd::Q::axis(Side, -1.8 * e), qd::V(0, 0.2, -0.12)}; break;
		}
		Lids[i]->SetWorldTransform(QdAxes::Xf(qd::X{qd::Q::axis(qd::UP, S.yaw), S.p} * L));
	}
	for (int i = 0; i < Small.Num(); i++) Small[i]->SetVisibility(!T.loot.drops[size_t(i)].taken);
	int NearHome = -1; double NearD = 28; for (int i = 0; i < Warmth.Num(); i++) { const double Dist = T.homes[size_t(i)].lamp.dist(Me); if (Dist < NearD) { NearD = Dist; NearHome = i; } } // тень только у ближайшей лампы дома
	for (int i = 0; i < Warmth.Num(); i++)
	{
		const double D = T.homes[size_t(i)].lamp.dist(Me); Warmth[i]->SetIntensity(float(FMath::Lerp(14.0, 24.0, NightK))); Warmth[i]->SetCastShadows(i == NearHome); const float UvI = float(22 * NightK); Doors[i]->SetIntensity(UvI); const bool UvOn = UvI > 0; Doors[i]->SetVisibility(UvOn); Tubes[i * 2 + 1]->SetVisibility(UvOn);
		if (!Guests.IsValidIndex(i) || !Guests[i].C) continue; FGuest& G = Guests[i]; const bool bNear = D < 45; G.C->SetVisibility(bNear); if (!bNear) continue;
		const qd::V P = T.homes[size_t(i)].man, To = qd::flat(Me - P); double Want = To.len() < 4.5 ? std::atan2(To.x, To.z) : T.homes[size_t(i)].yaw; Want -= G.Yaw; Want -= 2 * PI * FMath::RoundToDouble(Want / (2 * PI)); G.Yaw += Want * qd::decay(2.2, Dt); // поворачивается к вошедшему
		FQdGuestPose& Q = *Poses[i]; Q.Anim.Tick(Dt, Q.Pose); Skeletons[G.Who]->Put(G.C, Q.Pose, QdAxes::Xf(qd::X{qd::Q::axis(qd::UP, G.Yaw), P}));
	}
}

// ------------------------------------------------------------------ время суток, те же правила, что в Tools/worldtime.py
using C3 = FVector3f; static C3 Mix(const C3& A, const C3& B, double T) { return A + (B - A) * float(T); }
void AQdCity::SetHour(double Hour, double Storm)
{
	LastHour = Hour; using qd::clampd; using qd::smooth; using qd::lerp;
	const double U = (Hour - 6) / 14.5, El = U >= 0 && U <= 1 ? FMath::Sin(U * PI) * 40 : -14, Az = lerp(-70.0, 115.0, clampd(U, 0, 1)), Day = smooth(-1, 12, El), Gold = (1 - smooth(5, 32, El)) * smooth(-2, 4, El), Night = 1 - Day, K = Storm > 0 ? smooth(0, 0.8, Storm) : 0; NightK = Night;
	const double E = 4.2 * smooth(0, 12, El) * (1 - Gold * 0.15) * (1 - K * 0.93); const C3 Sun = Mix(C3(1, .91f, .76f), C3(1, .72f, .47f), Gold); const double P = FMath::DegreesToRadians(FMath::Max(El, 0.6)), A = FMath::DegreesToRadians(Az);
	const C3 Top = Mix(Mix(C3(.07f, .42f, .8f), C3(.13f, .33f, .66f), Gold), C3(.004f, .007f, .016f), Night), Hor = Mix(Mix(C3(.85f, 1, 1.1f), C3(.86f, .78f, .72f), Gold), C3(.03f, .043f, .072f), Night), Dk = Mix(C3(.2f, .23f, .26f), C3(.004f, .006f, .011f), Night);
	C3 Lit = Mix(Mix(C3(1.9f, 1.85f, 1.72f), C3(1.5f, 1.12f, .88f), Gold), C3(.05f, .062f, .095f), Night), Dark = Mix(Mix(C3(.82f, .95f, 1), C3(.5f, .45f, .4f), Gold), C3(.007f, .009f, .015f), Night); const float V = Hor.GetMax(); C3 Fog = Mix(Hor, C3(V, V, V), .25) * .8f; double Fd = lerp(.0016, .007, Night);
	if (K > 0.5) { Lit = Mix(C3(.34f, .37f, .4f), C3(.036f, .044f, .062f), Night); Dark = Dk; } if (K > 0) { Fog = Mix(Fog, Dk * 1.6f, K); Fd = lerp(Fd, .0085, K); }
	if (Mpc)
	{
		const auto Set = [&](const TCHAR* N, const C3& C, double W) { UKismetMaterialLibrary::SetVectorParameterValue(this, Mpc, N, FLinearColor(C.X, C.Y, C.Z, float(W))); };
		Set(TEXT("world0"), C3(float(FMath::Sin(A) * FMath::Cos(P)), float(FMath::Sin(P)), float(FMath::Cos(A) * FMath::Cos(P))), Day); Set(TEXT("world1"), C3(.25f, 1, float(Night)), 0); Set(TEXT("top"), Top, smooth(.6, 1, Night)); Set(TEXT("horizon"), Hor, smooth(.7, 1, Night) * (1 - K)); Set(TEXT("glow"), C3(1, .6f, .3f) * float((.35 + Gold) * Day), lerp(.36, 1.05, K)); Set(TEXT("sunc"), Sun, E); Set(TEXT("cloud_lit"), Lit, 0); Set(TEXT("cloud_dark"), Dark, 0);
	}
	for (TActorIterator<ADirectionalLight> I(GetWorld()); I; ++I)
	{
		UDirectionalLightComponent* C = Cast<UDirectionalLightComponent>(I->GetLightComponent()); if (!C) continue;
		if (I->ActorHasTag(TEXT("sun"))) { C->SetIntensity(float(E * PI)); C->SetVisibility(E > 0.01); C->SetLightColor(FLinearColor(Sun.X, Sun.Y, Sun.Z)); C->SetWorldRotation(FRotator(-FMath::Max(El, 0.6), -90 - Az, 0)); }
		else if (I->ActorHasTag(TEXT("moon"))) { const double M = E > .01 ? 0 : .3 * smooth(.6, 1, Night) * PI * (1 - K * .55); C->SetIntensity(float(M)); C->SetVisibility(M > .005); }
	}
	for (TActorIterator<AExponentialHeightFog> I(GetWorld()); I; ++I) { const C3 F = Fog * float(lerp(.8, .6, Night)); I->GetComponent()->SetFogDensity(float(14.4 * Fd)); I->GetComponent()->SetFogInscatteringColor(FLinearColor(F.X, F.Y, F.Z)); I->GetComponent()->SetFogCutoffDistance(38000); }
	for (TActorIterator<ASkyLight> I(GetWorld()); I; ++I) { I->GetLightComponent()->SetIntensity(float(lerp(3.5, 6.0, Night))); const C3 W = Mix(C3(1, .8f, .6f), C3(1, 1, 1), Night); I->GetLightComponent()->SetLightColor(FLinearColor(W.X, W.Y, W.Z)); }
	for (TActorIterator<APostProcessVolume> I(GetWorld()); I; ++I) if (I->ActorHasTag(TEXT("post"))) 
	{
		FPostProcessSettings& Q = I->Settings; Q.AutoExposureBias = float(FMath::Log2(lerp(1.15, 2.6, Night)));
		Q.bOverride_LumenSkylightLeaking = true; Q.LumenSkylightLeaking = 0.12f; Q.bOverride_LocalExposureShadowContrastScale = true; Q.LocalExposureShadowContrastScale = 0.62f; Q.bOverride_LocalExposureHighlightContrastScale = true; Q.LocalExposureHighlightContrastScale = 0.72f; // тени читаются, крыши не выбеливаются
		Q.bOverride_ColorSaturation = true; Q.ColorSaturation = FVector4(1, 1, 1, 0.94); Q.bOverride_ColorContrast = true; Q.ColorContrast = FVector4(1, 1, 1, 1.04);
		Q.bOverride_MotionBlurAmount = true; Q.MotionBlurAmount = 0;
	}
	for (int i = 0; i < Uv.Num(); i++) { const float UvI = float(26 * Night); Uv[i]->SetIntensity(UvI); Uv[i]->SetVisibility(UvI > 0); }
}

void AQdCity::Sync(qd::Town& T, double Dt)
{
	for (const qd::Cue& C : T.cues)
	{
		if (C.kind == qd::Cue::Sound) Play(C); else if (C.kind == qd::Cue::Toast) { Toasts.Add({UTF8_TO_TCHAR(C.name.c_str()), 4.5}); if (Toasts.Num() > 4) Toasts.RemoveAt(0); }
		else if (C.kind == qd::Cue::Flash) Hurt = FMath::Min(1.0, Hurt + 0.25 + C.a / 60); else Splash(C);
	}
	T.cues.clear(); Hurt = FMath::Max(0.0, Hurt - Dt * 0.8); Scan = FMath::Max(0.0, Scan - Dt); for (int i = Toasts.Num() - 1; i >= 0; i--) if ((Toasts[i].T -= Dt) <= 0) Toasts.RemoveAt(i);
	if (FMath::Abs(T.hour - LastHour) > 0.02) SetHour(T.hour, 0);
	Rooms(T, Dt); People(T); Flying(T, Dt);
	const qd::Parkour& K = T.hero.pk; const bool Ch = T.Chased(); const double N = NightK, Deep = K.pos.y < -2 ? 1 : 0, Out = (Ch ? 0 : 1) * (1 - Deep), Fall = K.mode == qd::Mode::Air ? FMath::Clamp(-K.vel.y - 7, 0.0, 14.0) : 0;
	Level(TEXT("wind"), (0.13 + FMath::Clamp(K.pos.y / 70, 0.0, 0.18)) * (1 - Deep), Dt); Level(TEXT("fallwind"), Fall * 0.05 + FMath::Clamp(K.vel.len() - 8.5, 0.0, 8.0) * 0.02, Dt); Level(TEXT("birds"), 0.09 * (1 - N) * Out, Dt); Level(TEXT("crickets"), 0.035 * N * Out, Dt); Level(TEXT("bunker"), 0.4 * Deep, Dt); Level(TEXT("music_dark"), 0.34 * Deep, Dt); Level(TEXT("night_pad"), 0.13 * N * Out, Dt); Level(TEXT("chase"), Ch ? 0.34 : 0, Dt); Level(TEXT("music_calm"), T.Safe(K.pos) && !Ch ? 0.24 : 0, Dt);
	if (!T.hero.dead && (T.hero.hp < 35 || T.immune < 60)) { HeartT += Dt; if (HeartT >= 1.1) { HeartT -= 1.1; if (const TArray<USoundWave*>* Beat = Bank.Find(TEXT("heart"))) if (!Beat->IsEmpty()) UGameplayStatics::PlaySound2D(this, (*Beat)[0], float(Db(-6) * Loud), 1); } } else HeartT = 1.1; // удар раз в 1.1 с, пока жив и hp < 35
}

// ------------------------------------------------------------------ интерфейс
static const FLinearColor Ink(0.85f, 0.81f, 0.7f), Amber(0.91f, 0.51f, 0.07f), Red(0.71f, 0.05f, 0.025f), Violet(0.35f, 0.18f, 1);
static FLinearColor Al(FLinearColor C, double A) { C.A = float(FMath::Clamp(A, 0.0, 1.0)); return C; }
AQdHud::AQdHud() { static ConstructorHelpers::FObjectFinder<UFont> F(TEXT("/Engine/EngineFonts/Roboto.Roboto")); Face = F.Object; }
void AQdHud::Text(double X, double Y, const FString& S, int Size, FLinearColor C, int Align, bool bBold)
{
	const double K = Canvas->ClipY / 1080; FCanvasTextItem T(FVector2D(X, Y), FText::FromString(S), FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", FMath::Max(8, int(Size * K * 0.75))), C);
	T.EnableShadow(FLinearColor(0, 0, 0, C.A * 0.7f)); T.Font = Face; T.bCentreX = Align == 1; Canvas->DrawItem(T);
}
void AQdHud::Bar(double X, double Y, double W, double H, double V, FLinearColor C) { DrawRect(FLinearColor(0, 0, 0, 0.5f), float(X - 1), float(Y - 1), float(W + 2), float(H + 2)); DrawRect(C, float(X), float(Y), float(W * FMath::Clamp(V, 0.0, 1.0)), float(H)); }
void AQdHud::DrawHUD()
{
	Super::DrawHUD(); if (!Canvas || !Town || !City) return;
	const double W = Canvas->ClipX, H = Canvas->ClipY, K = H / 1080; const qd::Hero& P = Town->hero; Shown += GetWorld()->GetDeltaSeconds();
	if (Menu && Menu->bOpen) { Menu->Text = [this, K](const FString& S, int Size, FLinearColor C, double X, double Y, bool B) { Text(X, Y, S, Size, C, 0, B); }; Menu->Draw(*this, W, H); return; }
	if (Bag && Bag->bOpen) { Bag->Text = [this](const FString& S, int Size, FLinearColor C, double X, double Y, bool B) { Text(X, Y, S, Size, C, 0, B); }; Bag->Draw(*this, *Town, W, H); return; }
	if (const double Z = Town->Asleep(); Z > 0.2) { const double Dk = qd::smooth(0.26, 0.46, Z) * (1 - qd::smooth(0.64, 0.9, Z)); DrawRect(FLinearColor(0, 0, 0, float(Dk)), 0, 0, W, H); if (Dk > 0.95) return; }
	if (const double Im = 1 - Town->immune / 60; Im > 0) for (int i = 0; i < 16; i++) { const double q = i * 11 * K, t = 12 * K, Pu = 0.75 + 0.25 * FMath::Sin(Shown * 5); const FLinearColor C(0.05f, 0.012f, 0.12f, float(Im * Pu * 0.34 * (1 - i / 16.0))); DrawRect(C, q, q, W - 2 * q, t); DrawRect(C, q, H - q - t, W - 2 * q, t); DrawRect(C, q, q + t, t, H - 2 * q - 2 * t); DrawRect(C, W - q - t, q + t, t, H - 2 * q - 2 * t); }
	const double A = FMath::Max(City->Hurt, (35 - P.hp) / 60); if (A > 0) for (int i = 0; i < 14; i++) { const double q = i * 9 * K, t = 10 * K; const FLinearColor C(0.17f, 0.002f, 0, float(A * 0.2 * (1 - i / 14.0))); DrawRect(C, q, q, W - 2 * q, t); DrawRect(C, q, H - q - t, W - 2 * q, t); DrawRect(C, q, q + t, t, H - 2 * q - 2 * t); DrawRect(C, W - q - t, q + t, t, H - 2 * q - 2 * t); }
	if (P.dead) { DrawRect(FLinearColor(0, 0, 0, 0.55f), 0, 0, W, H); Text(W / 2, H * 0.42, TEXT("Ты погиб"), 64, Ink, 1, true); Text(W / 2, H * 0.52, TEXT("R  начать снова"), 26, Al(Ink, 0.8), 1); return; }
	const double Y = H - 64 * K; Bar(44 * K, Y, 250 * K, 7 * K, P.hp / 100, P.hp < 35 ? Red : Ink); Bar(44 * K, Y + 15 * K, 250 * K, 4 * K, P.stamina / 100, Amber); Bar(44 * K, Y + 27 * K, 250 * K, 4 * K, Town->uv / 100, Town->uvOn ? FLinearColor(0.7f, 0.5f, 1) : Violet);
	const FLinearColor Warn(0.86f, 0.24f, 0.17f); Text(44 * K, Y - 34 * K, FString::Printf(TEXT("Аптечки  %d      Петарды  %d      Труба  %.0f%%%s"), Town->bag[5], Town->lures, P.wear, P.volts > 0 ? *FString::Printf(TEXT(", ток %d"), P.volts) : TEXT("")), 17, P.wear < 25 ? Warn : Al(Ink, 0.85));
	if (Town->immune < qd::IMMUNE - 1) { const FLinearColor C = Town->immune < 60 ? Warn : FLinearColor(0.6f, 0.45f, 1); Text(W / 2, 40 * K, FString::Printf(TEXT("Иммунитет  %d:%02d    лампы или V"), int(Town->immune) / 60, int(Town->immune) % 60), 20, C, 1, true); Bar(W / 2 - 90 * K, 72 * K, 180 * K, 4 * K, Town->immune / qd::IMMUNE, C); }
	const double Ns = FMath::Clamp(Town->noiseShow / 40, 0.0, 1.0); for (int i = 0; i < 14; i++) { const double h = (5 + i * 1.5) * K; DrawRect(Ns * 14 > i ? (i < 8 ? Amber : Red) : Al(Ink, 0.16), W - (230 - i * 14) * K, H - 44 * K - h, 8 * K, h); } Text(W - 232 * K, H - 98 * K, TEXT("Тебя слышно"), 17, Al(Ink, 0.7));
	const int Hr = int(Town->hour), Mn = int((Town->hour - Hr) * 60); Text(W - 232 * K, 40 * K, FString::Printf(TEXT("%02d:%02d  %s"), Hr, Mn, Town->Night() ? TEXT("ночь") : TEXT("день")), 20, Town->Night() ? FLinearColor(0.5f, 0.45f, 1) : Al(Ink, 0.8), 0, true);
	double Ty = 128 * K; for (const auto& T : City->Toasts) { Text(60 * K, Ty, T.Text, 19, Al(Amber, T.T), 0, true); Ty += 28 * K; }
	DrawRect(Al(Ink, 0.5), W / 2 - 1.5 * K, H / 2 - 1.5 * K, 3 * K, 3 * K); if (P.charge > 0.05) Bar(W / 2 - 24 * K, H / 2 + 20 * K, 48 * K, 3 * K, P.charge, Ink);
	for (const auto& F : Town->foes) if (!F->dead && (F->breed == qd::Breed::Brute || F->breed == qd::Breed::Hunter) && F->hp < F->hp0 && F->pos.dist(P.pk.pos) < 16) { Text(W / 2, H - 150 * K, F->breed == qd::Breed::Brute ? TEXT("Громила") : TEXT("Охотник"), 22, Ink, 1, true); Bar(W / 2 - 210 * K, H - 114 * K, 420 * K, 8 * K, F->hp / F->hp0, Red); break; }
	TArray<FVector2D> Taken; const auto Mark = [&](const qd::V& At, const FString& S, FLinearColor C, bool bStack = false) { FVector Q = Project(QdAxes::Pos(At)); if (Q.Z <= 0) { Q.X = 70 * K; Q.Y = H * 0.5; if (const APlayerController* Pc = GetOwningPlayerController()) { FVector Eye; FRotator Rot; Pc->GetPlayerViewPoint(Eye, Rot); Q.X = Rot.UnrotateVector(QdAxes::Pos(At) - Eye).Y < 0 ? 70 * K : W - 70 * K; } } if (Q.Z <= 0 || Q.X < 0 || Q.X > W || Q.Y < 0 || Q.Y > H) { Q.X = FMath::Clamp(Q.X, 70 * K, W - 70 * K); Q.Y = FMath::Clamp(Q.Y, 120 * K, H - 170 * K); } DrawRect(C, Q.X - 4 * K, Q.Y - 4 * K, 8 * K, 8 * K); if (S.IsEmpty()) return; double Ly = Q.Y + 10 * K; if (bStack) { for (int n = 0; n < 8; n++) { bool Hit = false; for (const FVector2D& Pt : Taken) Hit = Hit || (FMath::Abs(Pt.X - Q.X) < 56 * K && FMath::Abs(Pt.Y - Ly) < 16 * K); if (!Hit) break; Ly += 16 * K; } if (Ly > H - 170 * K) return; Taken.Add(FVector2D(Q.X, Ly)); } Text(Q.X, Ly, S, 14, C, 1); };
	const qd::Focus& Fo = Town->focus; const double Go = P.actT / FMath::Max(P.actLen, 0.01);
	if (P.Doing() && P.act != qd::Act::Take && P.act != qd::Act::Sleep) Bar(W / 2 - 70 * K, H * 0.62, 140 * K, 5 * K, Go, Amber);
	else if (const qd::IFoe* Z = Town->hero.SneakTarget()) { const FVector Q = Project(QdAxes::Pos(Z->Head())); if (Q.Z > 0) Text(FMath::Clamp(Q.X, W * 0.2, W * 0.8), FMath::Clamp(Q.Y - 50 * K, H * 0.15, H * 0.8), TEXT("F  тихо убить"), 21, Ink, 1, true); }
	else if (Fo.kind != qd::Focus::None && !P.Doing())
	{
		static const TCHAR* Box[4] = {TEXT("сундук"), TEXT("шкаф"), TEXT("рюкзак"), TEXT("инструменты")}; const FVector Q = Project(QdAxes::Pos(Fo.p + qd::UP * 0.2)); FString S;
		if (Fo.kind == qd::Focus::Box) S = FString::Printf(TEXT("F держать:  обыскать %s"), Box[int(Town->loot.boxes[size_t(Fo.i)].kind)]); else if (Fo.kind == qd::Focus::Item) S = FString::Printf(TEXT("F  взять: %s"), *FString(UTF8_TO_TCHAR(qd::ItemName(int(Town->loot.drops[size_t(Fo.i)].what)))).ToLower()); else S = Fo.kind == qd::Focus::Body ? TEXT("F держать:  обыскать тело") : TEXT("F  спать до утра");
		if (Q.Z > 0) Text(FMath::Clamp(Q.X, W * 0.2, W * 0.8), FMath::Clamp(Q.Y - 34 * K, H * 0.15, H * 0.8), S, 21, Ink, 1, true);
	}
	if (City->Scan > 0)
	{
		for (const qd::Stash& S : Town->loot.boxes) if (!S.open && S.p.dist(P.pk.pos) < 32) Mark(S.p + qd::UP * (S.Size().y + 0.15), TEXT(""), Al(Ink, City->Scan * 0.9));
		for (const qd::Drop& D : Town->loot.drops) if (!D.taken && D.p.dist(P.pk.pos) < 22) { const FVector Q = Project(QdAxes::Pos(D.p + qd::UP * 0.12)); if (Q.Z > 0) DrawRect(Al(Ink, City->Scan * 0.6), Q.X - 2 * K, Q.Y - 2 * K, 4 * K, 4 * K); }
	}
	if (Town->Evening() || City->Scan > 0) { const qd::Home* Best = nullptr; for (const qd::Home& Q : Town->homes) if (!Best || Q.out.dist(P.pk.pos) < Best->out.dist(P.pk.pos)) Best = &Q; if (Best && Best->out.dist(P.pk.pos) > 7) Mark(Best->uv + qd::UP * 0.4, FString::Printf(TEXT("Жилой дом  %.0f м"), Best->out.dist(P.pk.pos)), FLinearColor(1, 0.62f, 0.25f, 0.9f), true); }
	if (City->Scan > 0) for (const auto& F : Town->foes) { const double D = F->pos.dist(P.pk.pos); if (!F->dead && D < 45) Mark(F->Head() + qd::UP * 0.35, FString::Printf(TEXT("%.0f м"), D), Al(F->breed == qd::Breed::Walker ? Amber : Red, City->Scan), true); }
	const double Ds = Town->safe.dist(P.pk.pos); if ((Town->Night() || City->Scan > 0) && Ds > 8) Mark(Town->safe + qd::UP * 1.6, FString::Printf(TEXT("Убежище на крыше  %.0f м"), Ds), FLinearColor(0.27f, 0.6f, 0.9f, 0.8f), true);
	if (Shown < 16 && bHints && !P.Doing() && !Town->hero.SneakTarget() && Fo.kind == qd::Focus::None) { const TCHAR* L[7] = {TEXT("WASD идти    Shift бежать    Пробел прыгнуть, ещё раз ухватиться"), TEXT("C присесть, подкат, перекат    Пробел + A/D рывок в сторону"), TEXT("ЛКМ удар, держать: сильный    ПКМ блок    E удар ногой"), TEXT("F взять, держать: обыскать    Tab рюкзак    H аптечка"), TEXT("V ультрафиолет    T фонарь    G петарда    Q чутьё: дом, добыча, заражённые"), TEXT("Esc настройки"), TEXT("")}; for (int i = 0; i < 6; i++) Text(W / 2, H * 0.62 + i * 34 * K, L[i], 22, Al(Ink, (16 - Shown) * 0.7), 1); }
}
