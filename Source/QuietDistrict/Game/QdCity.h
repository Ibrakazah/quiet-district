#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/HUD.h"
#include "QdCity.generated.h"
class UPoseableMeshComponent; class UInstancedStaticMeshComponent; class UStaticMeshComponent; class USoundWave; class USoundAttenuation; class UAudioComponent; class UPointLightComponent; class UMaterialParameterCollection;
namespace qd { class Town; struct Cue; }

/** Показывает живой город: заражённые, брызги, звуки, небо и свет по часам. */
UCLASS()
class AQdCity : public AActor
{
	GENERATED_BODY()
public:
	AQdCity();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	void Sync(qd::Town& Town, double Dt);
	void SetHour(double Hour, double Storm);
	struct FToast { FString Text; double T = 0; };
	TArray<FToast> Toasts; double Hurt = 0, Scan = 0, Loud = 1;
private:
	struct FBody { UPoseableMeshComponent* C = nullptr; UAudioComponent* Sob = nullptr; FString Key; int Id = 0; double Gore = -1, Shock = -1; };
	struct FDrop { FVector P, V; double Life = 0, Size = 1; int Kind = 0; bool Lies = false; };
	UPROPERTY() TArray<TObjectPtr<UObject>> Warmed; UPROPERTY() TArray<TObjectPtr<UPoseableMeshComponent>> Meshes; UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Drops; UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Balls; UPROPERTY() TArray<TObjectPtr<USoundWave>> Waves; UPROPERTY() TArray<TObjectPtr<UAudioComponent>> Loops; UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Uv; UPROPERTY() TObjectPtr<USoundAttenuation> Near; UPROPERTY() TObjectPtr<UMaterialParameterCollection> Mpc;
	TArray<FBody> Bodies; TMap<FString, TArray<UPoseableMeshComponent*>> Spare; TMap<FString, struct FQdSkeleton*> Skeletons; TMap<FString, TArray<USoundWave*>> Bank; TMap<FString, UAudioComponent*> LoopOf; TMap<FString, double> LoopAt; TArray<FDrop> Bits; double LastHour = -99, NightK = 0, HeartT = 1.1; FRandomStream Rnd{5};
	struct FGuest { UPoseableMeshComponent* C = nullptr; FString Who; double Yaw = 0; }; TArray<FGuest> Guests; TArray<TSharedPtr<struct FQdGuestPose>> Poses; bool bBuilt = false;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Boxes; UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Lids; UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Small; UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Warmth; UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Doors; UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Tubes;
	void Furnish(qd::Town& T); void Rooms(qd::Town& T, double Dt);
	void Play(const qd::Cue& C); void Splash(const qd::Cue& C); void Level(const TCHAR* Name, double Want, double Dt); void People(qd::Town& T); void Flying(qd::Town& T, double Dt);
};

/** Полоски здоровья и сил, шум, подсказки. */
UCLASS()
class AQdHud : public AHUD
{
	GENERATED_BODY()
public:
	AQdHud();
	virtual void DrawHUD() override;
	qd::Town* Town = nullptr; AQdCity* City = nullptr; double Shown = 0; bool bHints = true; struct FQdMenu* Menu = nullptr; struct FQdBag* Bag = nullptr;
private:
	UPROPERTY() TObjectPtr<class UFont> Face;
	void Text(double X, double Y, const FString& S, int Size, FLinearColor C, int Align = 0, bool bBold = false);
	void Bar(double X, double Y, double W, double H, double V, FLinearColor C);
};
