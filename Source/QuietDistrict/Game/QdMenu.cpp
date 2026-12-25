#include "QdMenu.h"
#include "Core/Town.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

static const FLinearColor MenuInk(0.85f, 0.81f, 0.7f), MenuAmber(0.92f, 0.5f, 0.07f);
static FString PrefsFile() { return FPaths::ProjectSavedDir() / TEXT("settings.txt"); }

TArray<TPair<const TCHAR*, double FQdPrefs::*>> FQdPrefs::Fields()
{
	return {{TEXT("volume"), &FQdPrefs::Volume}, {TEXT("sens"), &FQdPrefs::Sens}, {TEXT("view"), &FQdPrefs::Fov}, {TEXT("bob"), &FQdPrefs::Bob}, {TEXT("quality"), &FQdPrefs::Quality}, {TEXT("full"), &FQdPrefs::Full}, {TEXT("speed"), &FQdPrefs::Speed}, {TEXT("accel"), &FQdPrefs::Accel}, {TEXT("grip"), &FQdPrefs::Grip}, {TEXT("jump"), &FQdPrefs::Jump}, {TEXT("air"), &FQdPrefs::Air}, {TEXT("grav"), &FQdPrefs::Grav}, {TEXT("tempo"), &FQdPrefs::Tempo}, {TEXT("grab"), &FQdPrefs::Grab}, {TEXT("fall"), &FQdPrefs::Fall}};
}
void FQdPrefs::Load()
{
	TArray<FString> L; if (!FFileHelper::LoadFileToStringArray(L, *PrefsFile())) return;
	for (const FString& S : L) { FString K, V; if (!S.Split(TEXT(" "), &K, &V) || !V.IsNumeric()) continue; bool bDigit = false; for (int32 i = 0; i < V.Len(); i++) bDigit |= FChar::IsDigit(V[i]); if (!bDigit) continue; for (const auto& F : Fields()) if (K == F.Key) { const double X = FCString::Atod(*V); if (FMath::IsFinite(X)) this->*F.Value = X; } } // битая строка не должна стать нулём
	Volume = FMath::Clamp(Volume, 0.0, 1.0); Sens = FMath::Clamp(Sens, 0.3, 2.5); Fov = FMath::Clamp(Fov, 55.0, 90.0); Bob = FMath::Clamp(Bob, 0.0, 1.6); Quality = FMath::Clamp(Quality, 0.0, 2.0); Full = FMath::Clamp(Full, 0.0, 1.0); // те же края, что у строк меню
	Speed = FMath::Clamp(Speed, 0.92, 1.3); Accel = FMath::Clamp(Accel, 0.6, 2.2); Grip = FMath::Clamp(Grip, 0.5, 2.0); Jump = FMath::Clamp(Jump, 0.92, 1.5); Air = FMath::Clamp(Air, 0.0, 3.0); Grav = FMath::Clamp(Grav, 0.8, 1.3); Tempo = FMath::Clamp(Tempo, 0.8, 1.4); Grab = FMath::Clamp(Grab, 0.8, 1.5); Fall = FMath::Clamp(Fall, 0.7, 2.0);
}
void FQdPrefs::Save() const { FString S; for (const auto& F : Fields()) S += FString::Printf(TEXT("%s %.4f\n"), F.Key, this->*F.Value); const FString Tmp = PrefsFile() + TEXT(".tmp"); if (FFileHelper::SaveStringToFile(S, *Tmp)) IFileManager::Get().Move(*PrefsFile(), *Tmp, true, true); } // сначала целый временный файл, потом замена
void FQdPrefs::Apply(qd::Hero& H) const
{
	H.sens = 0.0021 * Sens; H.baseFov = Fov; H.shake = Bob; qd::Tune& T = H.pk.tune; T.speed = Speed; T.accel = Accel; T.grip = Grip; T.jump = Jump; T.air = Air; T.grav = Grav; T.tempo = Tempo; T.grab = Grab; T.fall = Fall;
}
void FQdPrefs::Video() const
{
	UGameUserSettings* U = GEngine ? GEngine->GetGameUserSettings() : nullptr; if (!U) return;
	const int Q = FMath::Clamp(FMath::RoundToInt(Quality), 0, 2); U->SetOverallScalabilityLevel(Q + 1); if (Q == 2) { U->SetGlobalIlluminationQuality(2); U->SetReflectionQuality(2); } U->SetVSyncEnabled(false); // отражённый свет на высшей ступени вдвое дороже, а разницы почти не видно
	static double LastFull = -1; const bool bFull = LastFull < 0 || Full != LastFull; LastFull = Full; // F11 и Alt+Enter не откатывать, пока строка полного экрана не менялась
	const EWindowMode::Type M = Full > 0.5 ? EWindowMode::WindowedFullscreen : EWindowMode::Windowed; const FIntPoint Desk = U->GetDesktopResolution();
	if (bFull && U->GetFullscreenMode() != M) { U->SetFullscreenMode(M); U->SetScreenResolution(M == EWindowMode::Windowed ? FIntPoint(1440, 810) : Desk); U->ApplySettings(false); }
	else U->ApplyNonResolutionSettings();
}
void FQdPrefs::Scale(double H) const // зовётся, когда сменился размер экрана или качество
{
	const int Q = FMath::Clamp(FMath::RoundToInt(Quality), 0, 2); const double Out[3] = {810, 1080, 1440}, In[3] = {680, 860, 1080}; // мир рисуется в In строк, движок достраивает до Out, дальше обычное растяжение: полный экран Retina иначе втрое медленнее
	const double Second = FMath::Clamp(Out[Q] / FMath::Max(H, 1.0), 0.3, 1.0), First = FMath::Clamp(In[Q] / FMath::Max(H * Second, 1.0), 0.4, 1.0);
	const auto Set = [](const TCHAR* Name, double V) { if (IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(Name)) C->Set(float(V), ECVF_SetByGameSetting); }; Set(TEXT("r.SecondaryScreenPercentage.GameViewport"), Second * 100); Set(TEXT("r.ScreenPercentage"), First * 100); UE_LOG(LogTemp, Display, TEXT("QD экран %.0f строк, качество %d: %.0f%% и %.0f%%"), H, Q, Second * 100, First * 100);
}

const TArray<FString>& FQdMenu::Root() { static const TArray<FString> R = {TEXT("Продолжить"), TEXT("Настройки"), TEXT("Паркур"), TEXT("Управление"), TEXT("Начать заново"), TEXT("Выйти")}; return R; }
TArray<FQdMenu::FRow> FQdMenu::Rows(int Page)
{
	if (Page == 1) return {{TEXT("Громкость"), &FQdPrefs::Volume, 0, 1, 0}, {TEXT("Скорость мыши"), &FQdPrefs::Sens, 0.3, 2.5, 1}, {TEXT("Угол обзора"), &FQdPrefs::Fov, 55, 90, 2}, {TEXT("Раскачка камеры"), &FQdPrefs::Bob, 0, 1.6, 0}, {TEXT("Качество графики"), &FQdPrefs::Quality, 0, 2, 3}, {TEXT("Во весь экран"), &FQdPrefs::Full, 0, 1, 4}};
	if (Page == 2) return {{TEXT("Готовый набор"), nullptr, 0, 3, 5}, {TEXT("Скорость бега"), &FQdPrefs::Speed, 0.92, 1.3, 0}, {TEXT("Разгон"), &FQdPrefs::Accel, 0.6, 2.2, 0}, {TEXT("Сцепление и торможение"), &FQdPrefs::Grip, 0.5, 2, 0}, {TEXT("Высота прыжка"), &FQdPrefs::Jump, 0.92, 1.5, 0}, {TEXT("Управление в воздухе"), &FQdPrefs::Air, 0, 3, 0}, {TEXT("Тяжесть при падении"), &FQdPrefs::Grav, 0.8, 1.3, 0}, {TEXT("Темп движений"), &FQdPrefs::Tempo, 0.8, 1.4, 0}, {TEXT("Дальность зацепа"), &FQdPrefs::Grab, 0.8, 1.5, 0}, {TEXT("Стойкость к падению"), &FQdPrefs::Fall, 0.7, 2, 0}};
	return {};
}
static const TCHAR* FeelName[4] = {TEXT("Как задумано"), TEXT("Тяжелее"), TEXT("Резче"), TEXT("Легче")};
static const double Feel[4][9] = {{1, 1, 1, 1, 1, 1, 1, 1, 1}, {0.96, 0.75, 0.75, 0.95, 0.6, 1.12, 0.92, 0.95, 0.95}, {1.05, 1.6, 1.6, 1.05, 1.8, 1, 1.15, 1.15, 1.1}, {1.15, 1.8, 1.4, 1.25, 2.4, 0.88, 1.25, 1.3, 1.4}};
static double FQdPrefs::*const FeelV[9] = {&FQdPrefs::Speed, &FQdPrefs::Accel, &FQdPrefs::Grip, &FQdPrefs::Jump, &FQdPrefs::Air, &FQdPrefs::Grav, &FQdPrefs::Tempo, &FQdPrefs::Grab, &FQdPrefs::Fall};
static int FeelOf(const FQdPrefs& P) { for (int k = 0; k < 4; k++) { bool Same = true; for (int i = 0; i < 9; i++) Same &= FMath::Abs(P.*FeelV[i] - Feel[k][i]) < 0.004; if (Same) return k; } return -1; }

FString FQdMenu::Show(const FRow& R) const
{
	if (R.Kind == 5) { const int k = FeelOf(P); return k < 0 ? TEXT("Свой") : FeelName[k]; }
	const double V = P.*R.V; static const TCHAR* Q[3] = {TEXT("Низкое"), TEXT("Среднее"), TEXT("Высокое")};
	return R.Kind == 1 ? FString::Printf(TEXT("%.2f"), V) : R.Kind == 2 ? FString::Printf(TEXT("%.0f°"), V) : R.Kind == 3 ? Q[FMath::Clamp(FMath::RoundToInt(V), 0, 2)] : R.Kind == 4 ? (V > 0.5 ? TEXT("Да") : TEXT("Нет")) : FString::Printf(TEXT("%.0f%%"), V * 100);
}
FBox2D FQdMenu::Box(int i, bool bRoot, double H) const
{
	const double K = H / 1080; return bRoot ? FBox2D(FVector2D(110 * K, (300 + i * 62) * K), FVector2D(470 * K, (356 + i * 62) * K)) : FBox2D(FVector2D(600 * K, (318 + i * 54) * K), FVector2D(1400 * K, (366 + i * 54) * K));
}
bool FQdMenu::Turn(const FRow& R, double To)
{
	To = FMath::Clamp(To, R.A, R.B);
	if (R.Kind == 5) { const int k = FMath::RoundToInt(To); if (k == FeelOf(P)) return false; for (int i = 0; i < 9; i++) P.*FeelV[i] = Feel[k][i]; return true; }
	if (R.Kind >= 3) To = FMath::RoundToDouble(To); if (FMath::Abs(P.*R.V - To) < 1e-6) return false; P.*R.V = To; return true;
}
void FQdMenu::Open(APlayerController* C, bool On)
{
	bOpen = On; Page = Pick = 0; Drag = -1; if (!C) return; C->bShowMouseCursor = On;
	if (On) { FInputModeGameAndUI M; M.SetHideCursorDuringCapture(false); C->SetInputMode(M); } else C->SetInputMode(FInputModeGameOnly());
}
FQdMenu::EDo FQdMenu::Input(APlayerController* C, double W, double H)
{
	if (!C) return EDo::None;
	const auto Hit = [C](const FKey& K) { return C->WasInputKeyJustPressed(K); }; const TArray<FRow> L = Rows(Page); const int N = Root().Num(), M = L.Num(), All = N + M;
	float X = -1, Y = -1; C->GetMousePosition(X, Y); const FVector2D At(X, Y); const bool bMoved = !At.Equals(Last, 0.5); Last = At; int Over = -1;
	for (int i = 0; i < All; i++) if (Box(i < N ? i : i - N, i < N, H).IsInside(At)) Over = i;
	if (bMoved && Over >= 0 && Drag < 0) Pick = Over;
	if (Hit(EKeys::Down) || Hit(EKeys::S)) Pick = (Pick + 1) % All; if (Hit(EKeys::Up) || Hit(EKeys::W)) Pick = (Pick + All - 1) % All; Pick = FMath::Min(Pick, All - 1);
	if (Hit(EKeys::Escape)) { if (Page) { Pick = Page; Page = 0; return EDo::None; } return EDo::Resume; }
	const bool bClick = Hit(EKeys::LeftMouseButton) && Over >= 0; if (bClick) Pick = Over;
	if (!C->IsInputKeyDown(EKeys::LeftMouseButton)) { if (Drag >= 0) { Drag = -1; return EDo::Changed; } }
	if (Pick < N)
	{
		if (!bClick && !Hit(EKeys::Enter)) return EDo::None;
		if (Pick == 0) return EDo::Resume; if (Pick == 4) return EDo::Restart; if (Pick == 5) return EDo::Quit; Page = Page == Pick ? 0 : Pick; return EDo::None;
	}
	const FRow& R = L[Pick - N]; const double V = R.Kind == 5 ? FMath::Max(0, FeelOf(P)) : P.*R.V, Step = R.Kind >= 3 ? 1 : (R.B - R.A) / 20;
	if (Hit(EKeys::Right) || Hit(EKeys::D)) return Turn(R, V + Step) ? EDo::Changed : EDo::None; if (Hit(EKeys::Left) || Hit(EKeys::A)) return Turn(R, V - Step) ? EDo::Changed : EDo::None;
	if (R.Kind >= 3) { if (bClick || Hit(EKeys::Enter)) return Turn(R, V + 1 > R.B + 0.5 ? R.A : V + 1) ? EDo::Changed : EDo::None; return EDo::None; }
	if (bClick) Drag = Pick;
	if (Drag == Pick) { const FBox2D B = Box(Pick - N, false, H); const double K = H / 1080, A = B.Min.X + 330 * K; Turn(R, R.A + (R.B - R.A) * (At.X - A) / (320 * K)); }
	return EDo::None;
}
void FQdMenu::Draw(AHUD& Hud, double W, double H)
{
	const double K = H / 1080; for (int i = 0; i < 24; i++) { const int A = int(W * i / 24), B = int(W * (i + 1) / 24); Hud.DrawRect(FLinearColor(0.002f, 0.003f, 0.003f, 0.93f - i * 0.018f), float(A), 0, float(B - A), float(H)); } // целые точки, иначе видны швы
	Text(TEXT("Пауза"), 84, MenuInk, 108 * K, 120 * K, true); const int N = Root().Num();
	for (int i = 0; i < N; i++) { const FBox2D B = Box(i, true, H); Text(Root()[i], 34, i == Pick || (Page && i == Page) ? MenuAmber : MenuInk, B.Min.X, B.Min.Y + 6 * K, true); }
	if (Page == 3)
	{
		static const TCHAR* Q[][2] = {{TEXT("WASD, мышь"), TEXT("движение и взгляд")}, {TEXT("Shift"), TEXT("бежать")}, {TEXT("Alt"), TEXT("идти шагом")}, {TEXT("Пробел"), TEXT("прыгнуть, ещё раз ухватиться")}, {TEXT("Пробел + A или D"), TEXT("рывок в сторону")}, {TEXT("C или Ctrl"), TEXT("присесть, подкат, перекат")}, {TEXT("Левая кнопка"), TEXT("удар; держать: сильный удар")}, {TEXT("Правая кнопка"), TEXT("блок")}, {TEXT("E"), TEXT("удар ногой")}, {TEXT("V"), TEXT("ультрафиолет")}, {TEXT("T"), TEXT("фонарь")}, {TEXT("G"), TEXT("петарда")}, {TEXT("F"), TEXT("взять; держать: обыскать. Сзади: тихо убить")}, {TEXT("Tab"), TEXT("рюкзак и сборка")}, {TEXT("H"), TEXT("аптечка")}, {TEXT("Q"), TEXT("чутьё: заражённые и добыча")}, {TEXT("N"), TEXT("перемотать три часа вперёд")}};
		int i = 0; for (const auto& R : Q) { Text(R[0], 23, MenuAmber, 600 * K, (312 + i * 42) * K, true); Text(R[1], 23, MenuInk, 880 * K, (312 + i * 42) * K, false); i++; }
	}
	const TArray<FRow> L = Rows(Page);
	for (int i = 0; i < L.Num(); i++)
	{
		const FRow& R = L[i]; const FBox2D B = Box(i, false, H); const FLinearColor C = Pick == N + i ? MenuAmber : MenuInk; Text(R.Name, 23, C, B.Min.X, B.Min.Y + 9 * K, false);
		if (R.Kind < 3) { const double A = B.Min.X + 330 * K, Y = B.GetCenter().Y, F = (P.*R.V - R.A) / (R.B - R.A) * 320 * K; Hud.DrawRect(FLinearColor(1, 1, 1, 0.16f), float(A), float(Y - 3 * K), float(320 * K), float(6 * K)); Hud.DrawRect(MenuAmber, float(A), float(Y - 3 * K), float(F), float(6 * K)); Hud.DrawRect(C, float(A + F - 5 * K), float(Y - 11 * K), float(10 * K), float(22 * K)); }
		Text(Show(R), 23, MenuAmber, B.Min.X + (R.Kind < 3 ? 680 : 330) * K, B.Min.Y + 9 * K, true);
	}
}

// ------------------------------------------------------------------ рюкзак
FBox2D FQdBag::Box(int i, double H) { const double K = H / 1080; return FBox2D(FVector2D(640 * K, (292 + i * 96) * K), FVector2D(1500 * K, (380 + i * 96) * K)); }
void FQdBag::Open(APlayerController* C, bool On)
{
	bOpen = On; if (!C) return; C->bShowMouseCursor = On; if (On) { FInputModeGameAndUI M; M.SetHideCursorDuringCapture(false); C->SetInputMode(M); } else C->SetInputMode(FInputModeGameOnly());
}
int FQdBag::Input(APlayerController* C, const qd::Town& T, double W, double H)
{
	const auto Hit = [C](const FKey& K) { return C->WasInputKeyJustPressed(K); }; const int N = int(qd::Recipes().size()); if (Hit(EKeys::Tab) || Hit(EKeys::Escape)) return -2; if (Hit(EKeys::H)) return 100;
	float X = -1, Y = -1; C->GetMousePosition(X, Y); const FVector2D At(X, Y); const bool bMoved = !At.Equals(Last, 0.5); Last = At; int Over = -1; for (int i = 0; i < N; i++) if (Box(i, H).IsInside(At)) Over = i;
	if (bMoved && Over >= 0) Pick = Over; if (Hit(EKeys::Down) || Hit(EKeys::S)) Pick = (Pick + 1) % N; if (Hit(EKeys::Up) || Hit(EKeys::W)) Pick = (Pick + N - 1) % N;
	const FKey Num[5] = {EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five}; int Go = -1; for (int i = 0; i < FMath::Min(N, 5); i++) if (Hit(Num[i])) Go = Pick = i;
	if (Hit(EKeys::Enter) || (Hit(EKeys::LeftMouseButton) && Over >= 0)) Go = Pick;
	return Go >= 0 && T.CanMake(Go) ? Go : -1;
}
void FQdBag::Draw(AHUD& Hud, const qd::Town& T, double W, double H)
{
	const double K = H / 1080; Hud.DrawRect(FLinearColor(0.002f, 0.003f, 0.003f, 0.82f), 0, 0, float(W), float(H)); const FLinearColor Dim(0.85f, 0.81f, 0.7f, 0.38f);
	Text(TEXT("Рюкзак"), 64, MenuInk, 108 * K, 110 * K, true); Text(TEXT("Собрать"), 30, MenuInk, 640 * K, 232 * K, true);
	for (int i = 0; i < qd::ITEMS; i++) { const double Y = (240 + i * 62) * K; const FLinearColor C = T.bag[i] ? MenuInk : Dim; Text(UTF8_TO_TCHAR(qd::ItemName(i)), 28, C, 110 * K, Y, false); Text(FString::FromInt(T.bag[i]), 30, T.bag[i] ? MenuAmber : Dim, 400 * K, Y - 1 * K, true); }
	const auto Line = [&](int i, const TCHAR* Name, double V, const FString& S) { const double Y = (664 + i * 66) * K; Text(Name, 23, MenuInk, 110 * K, Y, false); Text(S, 23, MenuAmber, 400 * K, Y, true); Hud.DrawRect(FLinearColor(1, 1, 1, 0.14f), float(110 * K), float(Y + 34 * K), float(350 * K), float(5 * K)); Hud.DrawRect(MenuAmber, float(110 * K), float(Y + 34 * K), float(350 * K * FMath::Clamp(V, 0.0, 1.0)), float(5 * K)); };
	Line(0, TEXT("Труба"), T.hero.wear / 100, FString::Printf(TEXT("%.0f%%"), T.hero.wear)); Line(1, TEXT("Ток, осталось ударов"), T.hero.volts / 10.0, FString::FromInt(T.hero.volts)); Line(2, TEXT("Иммунитет"), T.immune / qd::IMMUNE, FString::Printf(TEXT("%d:%02d"), int(T.immune) / 60, int(T.immune) % 60)); Line(3, TEXT("Петарды"), T.lures / 8.0, FString::FromInt(T.lures));
	const auto& R = qd::Recipes();
	for (int i = 0; i < int(R.size()); i++)
	{
		const FBox2D B = Box(i, H); const bool bCan = T.CanMake(i), bOn = i == Pick; Hud.DrawRect(FLinearColor(1, 1, 1, bOn ? 0.09f : 0.03f), float(B.Min.X), float(B.Min.Y), float(B.GetSize().X), float(B.GetSize().Y)); if (bOn) Hud.DrawRect(MenuAmber, float(B.Min.X), float(B.Min.Y), float(4 * K), float(B.GetSize().Y));
		Text(FString::FromInt(i + 1), 26, bCan ? MenuAmber : Dim, B.Min.X + 24 * K, B.Min.Y + 26 * K, true); Text(UTF8_TO_TCHAR(R[size_t(i)].name), 27, bCan ? MenuInk : Dim, B.Min.X + 70 * K, B.Min.Y + 12 * K, true); Text(UTF8_TO_TCHAR(R[size_t(i)].note), 20, bCan ? FLinearColor(0.85f, 0.81f, 0.7f, 0.7f) : Dim, B.Min.X + 70 * K, B.Min.Y + 50 * K, false);
		double X = B.Min.X + 520 * K; for (int k = 0; k < qd::ITEMS; k++) if (const int n = R[size_t(i)].need[k]) { Text(UTF8_TO_TCHAR(qd::ItemName(k)), 20, T.bag[k] >= n ? MenuInk : Dim, X, B.Min.Y + 14 * K, false); Text(FString::Printf(TEXT("%d из %d"), FMath::Min(T.bag[k], n), n), 21, T.bag[k] >= n ? MenuAmber : FLinearColor(0.8f, 0.12f, 0.05f), X, B.Min.Y + 46 * K, true); X += 160 * K; }
	}
	Text(TEXT("Enter или щелчок собрать    H перевязаться    Tab закрыть"), 21, Dim, 640 * K, 800 * K, false);
}
