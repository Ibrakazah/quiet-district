#pragma once
#include "CoreMinimal.h"
class AHUD; class APlayerController;
namespace qd { class Hero; class Town; }

/** Настройки игрока: лежат в Saved/settings.txt, переживают выход из игры. */
struct FQdPrefs
{
	double Volume = 0.45, Sens = 1, Fov = 66, Bob = 1, Quality = 1, Full = 1;
	double Speed = 1, Accel = 1, Grip = 1, Jump = 1, Air = 1, Grav = 1, Tempo = 1, Grab = 1, Fall = 1;
	void Load(); void Save() const; void Apply(qd::Hero& H) const; void Video() const; void Scale(double H) const;
	static TArray<TPair<const TCHAR*, double FQdPrefs::*>> Fields();
};

/** Пауза: мышь или стрелки и Enter. Рисуется поверх кадра. */
struct FQdMenu
{
	enum class EDo { None, Resume, Restart, Quit, Changed };
	bool bOpen = false; FQdPrefs P; TFunction<void(const FString&, int, FLinearColor, double, double, bool)> Text;
	void Open(APlayerController* C, bool On);
	EDo Input(APlayerController* C, double W, double H); // что нажали в этом кадре
	void Draw(AHUD& Hud, double W, double H);
	void Peek() { Page = 2; Pick = 8; } // для снимков
private:
	struct FRow { FString Name; double FQdPrefs::*V = nullptr; double A = 0, B = 1; int Kind = 0; }; // 0 проценты, 1 множитель, 2 градусы, 3 качество, 4 да или нет, 5 набор
	int Page = 0, Pick = 0, Drag = -1; FVector2D Last = FVector2D(-1, -1);
	static const TArray<FString>& Root(); static TArray<FRow> Rows(int Page); FBox2D Box(int i, bool bRoot, double H) const; FString Show(const FRow& R) const;
	bool Turn(const FRow& R, double To);
};

/** Рюкзак: что есть и что из этого собрать. Мышь, стрелки и Enter или цифры. */
struct FQdBag
{
	bool bOpen = false; TFunction<void(const FString&, int, FLinearColor, double, double, bool)> Text;
	void Open(APlayerController* C, bool On);
	int Input(APlayerController* C, const qd::Town& T, double W, double H); // -1 открыт, -2 закрыть, 100 лечиться, иначе номер сборки
	void Draw(AHUD& Hud, const qd::Town& T, double W, double H);
private:
	int Pick = 0; FVector2D Last = FVector2D(-1, -1); static FBox2D Box(int i, double H);
};
