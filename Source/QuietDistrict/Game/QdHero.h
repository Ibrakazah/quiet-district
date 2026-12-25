#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "QdHero.generated.h"

class UCameraComponent; class UPoseableMeshComponent; class UStaticMeshComponent; class USpotLightComponent;

UCLASS()
class AQdGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	AQdGameMode();
};

/** Тонкая оболочка Unreal: ввод и картинка. Вся игра живёт в Core. */
UCLASS()
class AQdHero : public APawn
{
	GENERATED_BODY()
public:
	AQdHero();
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;
	virtual void CalcCamera(float Dt, FMinimalViewInfo& Out) override;

private:
	UPROPERTY() TObjectPtr<UCameraComponent> Camera;
	UPROPERTY() TObjectPtr<USpotLightComponent> Lamp;
	UPROPERTY() TObjectPtr<UPoseableMeshComponent> Open;   // раскрытая ладонь
	UPROPERTY() TObjectPtr<UPoseableMeshComponent> Fist;   // правая кисть сжата на трубе
	UPROPERTY() TObjectPtr<UPoseableMeshComponent> Shade;  // только тень, вместе с головой
	UPROPERTY() TObjectPtr<USceneComponent> Pipe;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Held;     // вещь в руке
	UPROPERTY() TArray<TObjectPtr<class UStaticMesh>> Items;
	TSharedPtr<struct FQdRun> Run;
	UPROPERTY() TObjectPtr<class AQdCity> City;
	bool bLamp = false;
	void ReadKeys();
	bool Pause();
	void Think(double Step);
	void PlacePose();
	void Film(float Dt);
};
