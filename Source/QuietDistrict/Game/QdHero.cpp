#include "QdHero.h"
#include "QdAxes.h"
#include "QdData.h"
#include "QdCity.h"
#include "QdMenu.h"
#include "QdPose.h"
#include "Core/Town.h"
#if WITH_EDITOR
#include "AssetCompilingManager.h"
#include "ShaderCompiler.h"
#endif
#include "Camera/CameraComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "UnrealClient.h"
#include "RenderTimer.h"
#include "RHI.h"
#include "DynamicRHI.h"
#include "UObject/ConstructorHelpers.h"

AQdGameMode::AQdGameMode() { DefaultPawnClass = AQdHero::StaticClass(); HUDClass = AQdHud::StaticClass(); }

/** Состояние игры: живой город и то, что нужно для съёмки. */
struct FQdRun
{
	const FQdData& Data; qd::Town Town; qd::Hero& Hero; bool Held[16] = {}; FQdSkeleton Skel; FVector Slim[qd::BONES];
	qd::Bot Bot; FString ShotDir; double ShotEvery = 1, ShotT = 0, BotYaw = 0, Clock = 0; int Shots = 0, MaxShots = 40, Warm = 0, Frames = 0; double Sum = 0, Worst = 0, TickMs = 0; bool bShot = true; bool bSpace = false, bBot = false, bFilm = false, bFight = false, bAuto = false, bWaitClick = false; int BagDo = -1; FQdMenu Menu; FQdBag Bag; FString Do; double DoT = 1.2; double SeenH = 0, SeenQ = -1, ForceQ = -1;
	explicit FQdRun(const FQdData& D) : Data(D), Town(D.World, D.Nav, D.People, D.Safe), Hero(Town.hero) { Hero.pk.pipes = D.Pipes; Hero.pk.lines = D.Lines; Hero.pk.soft = D.Soft; Hero.killY = D.KillY; Town.homes = D.Homes; Town.loot = D.Loot; for (FVector& V : Slim) V = FVector::OneVector; }
};

AQdHero::AQdHero()
{
	PrimaryActorTick.bCanEverTick = true; PrimaryActorTick.TickGroup = TG_PrePhysics; AutoPossessPlayer = EAutoReceiveInput::Disabled;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera")); Camera->SetupAttachment(RootComponent); Camera->SetUsingAbsoluteLocation(true); Camera->SetUsingAbsoluteRotation(true);
	Lamp = CreateDefaultSubobject<USpotLightComponent>(TEXT("Lamp")); Lamp->SetupAttachment(Camera); Lamp->SetRelativeLocation(FVector(0, 16, -18)); Lamp->SetVisibility(false); Lamp->SetOuterConeAngle(27); Lamp->SetInnerConeAngle(8); Lamp->SetAttenuationRadius(3800); Lamp->SetIntensityUnits(ELightUnits::Candelas); Lamp->SetIntensity(900); Lamp->SetLightColor(FLinearColor(1, 0.94f, 0.82f));
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> Body(TEXT("/Game/People/player/player.player")), Hand(TEXT("/Game/People/player_fist/player_fist.player_fist"));
	const auto Make = [this](const TCHAR* Name, USkeletalMesh* M)
	{
		UPoseableMeshComponent* C = CreateDefaultSubobject<UPoseableMeshComponent>(Name); C->SetupAttachment(RootComponent); C->SetUsingAbsoluteLocation(true); C->SetUsingAbsoluteRotation(true); C->SetSkinnedAssetAndUpdate(M); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetBoundsScale(3); C->SetCastShadow(false); return C;
	};
	Open = Make(TEXT("Open"), Body.Object); Fist = Make(TEXT("Fist"), Hand.Object); Shade = Make(TEXT("Shade"), Body.Object); Shade->SetCastShadow(true); Shade->bCastHiddenShadow = true; Shade->SetHiddenInGame(true);
	Pipe = CreateDefaultSubobject<USceneComponent>(TEXT("Pipe")); Pipe->SetupAttachment(RootComponent); Pipe->SetUsingAbsoluteLocation(true); Pipe->SetUsingAbsoluteRotation(true);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Rod(TEXT("/Engine/BasicShapes/Cylinder.Cylinder")); int N = 0;
	const auto Add = [&](double R, double H, double Y, bool Side) // радиус, длина и место вдоль трубы, метры
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Rod%d"), N++)); C->SetupAttachment(Pipe); C->SetStaticMesh(Rod.Object); C->SetRelativeScale3D(FVector(R * 2, R * 2, H)); C->SetRelativeLocation(FVector(0, 0, Y * 100)); if (Side) C->SetRelativeRotation(FRotator(90, 0, 0)); C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	};
	Add(0.016, 0.74, 0.25, false); Add(0.0195, 0.24, 0, false); Add(0.026, 0.055, 0.6, false); Add(0.026, 0.09, 0.64, true); for (int i = 0; i < 7; i++) Add(0.0215, 0.009, 0.36 + i * 0.026, false);
}

static void HideHead(UPoseableMeshComponent* C) // голову не видно изнутри, тень от неё остаётся
{
	const USkeletalMesh* M = Cast<USkeletalMesh>(C->GetSkinnedAsset()); if (!M || !M->GetResourceForRendering()) return;
	const FSkeletalMeshLODRenderData& L = M->GetResourceForRendering()->LODRenderData[0];
	for (int32 i = 0; i < L.RenderSections.Num(); i++)
	{
		const int32 Id = L.RenderSections[i].MaterialIndex; const FString S = M->GetMaterials()[Id].MaterialSlotName.ToString();
		if (S == TEXT("Eye") || S == TEXT("Hair") || S == TEXT("Face")) C->ShowMaterialSection(Id, i, false, 0);
	}
}

void AQdHero::BeginPlay()
{
	Super::BeginPlay(); const FQdData& D = FQdData::Get(); if (!D.bOk) { UE_LOG(LogTemp, Error, TEXT("QD данные не загружены")); return; }
	Run = MakeShared<FQdRun>(D); Run->Hero.Spawn(D.Spawn + qd::UP * 0.1, D.SpawnYaw);

	Held = NewObject<UStaticMeshComponent>(this); Held->SetupAttachment(RootComponent); Held->SetUsingAbsoluteLocation(true); Held->SetUsingAbsoluteRotation(true); Held->SetCollisionEnabled(ECollisionEnabled::NoCollision); Held->SetCastShadow(false); Held->SetVisibility(false); Held->RegisterComponent();
	for (int i = 0; i <= qd::ITEMS; i++) Items.Add(LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Loot/item_%d.item_%d"), i, i)));
	if (!Cast<USkeletalMesh>(Open->GetSkinnedAsset()) || !Cast<USkeletalMesh>(Fist->GetSkinnedAsset())) { UE_LOG(LogTemp, Error, TEXT("QD нет сетки героя")); Run.Reset(); return; } // без сетки CastChecked разыменует ноль
	const TArray<FSkeletalMaterial>&From = CastChecked<USkeletalMesh>(Open->GetSkinnedAsset())->GetMaterials(), &To = CastChecked<USkeletalMesh>(Fist->GetSkinnedAsset())->GetMaterials();
	for (int32 i = 0; i < To.Num(); i++) for (const FSkeletalMaterial& F : From) if (F.MaterialSlotName == To[i].MaterialSlotName) Fist->SetMaterial(i, F.MaterialInterface);
	HideHead(Open); HideHead(Fist);

	const qd::Rig& Rig = D.People.at("player"); const double Worst = Run->Skel.Init(Open->GetSkinnedAsset(), Rig); UE_LOG(LogTemp, Display, TEXT("QD скелет сошёлся с точностью %.3f см"), Worst); if (Worst > 1e8) { Run.Reset(); return; } // иначе Tick продолжит без города
	const int Arm[2][2] = {{qd::UARM_L, qd::FARM_L}, {qd::UARM_R, qd::FARM_R}};
	for (int s = 0; s < 2; s++) for (int k = 0; k < 2; k++) // рука тоньше поперёк кости; вдоль неё длина прежняя
	{
		const int b = Arm[s][k]; const FVector A = Run->Skel.RestG[b].GetRotation().UnrotateVector(QdAxes::Dir(Rig.restG[b].q.rot(qd::V(0, 1, 0)))).GetAbs(); const double w = Run->Hero.armXZ[k];
		Run->Slim[b] = FVector(A.X > 0.7 ? 1 : w, A.Y > 0.7 ? 1 : w, A.Z > 0.7 ? 1 : w);
	}

	UMaterialInterface* Steel = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Mat/M_Held.M_Held")); TArray<USceneComponent*> Rods; Pipe->GetChildrenComponents(false, Rods);
	if (Steel) for (int32 i = 0; i < Rods.Num(); i++) if (UStaticMeshComponent* C = Cast<UStaticMeshComponent>(Rods[i]))
	{
		UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Steel, this); const FVector S = C->GetRelativeScale3D(); M->SetVectorParameterValue(TEXT("size"), FLinearColor(S.X, S.Y, S.Z)); M->SetScalarParameterValue(TEXT("seed"), i * 0.23f);
		M->SetScalarParameterValue(TEXT("wrap"), i == 1 ? 1 : 0); M->SetScalarParameterValue(TEXT("rust"), i > 1 ? 1 : 0.35f); M->SetScalarParameterValue(TEXT("blood"), i == 1 ? 0.2f : 1); C->SetMaterial(0, M); // 1 - рукоять
	}

	if (APlayerController* C = Cast<APlayerController>(GetController())) { C->SetInputMode(FInputModeGameOnly()); C->bShowMouseCursor = false; }
	FString Name; const TCHAR* Cmd = FCommandLine::Get(); const bool bAuto = FParse::Param(Cmd, TEXT("qdquiet")); // съёмка не должна забирать мышь
	if (APlayerController* C = Cast<APlayerController>(GetController())) { if (bAuto) { C->SetInputMode(FInputModeUIOnly()); C->bShowMouseCursor = true; } else { C->SetInputMode(FInputModeGameOnly()); C->bShowMouseCursor = false; } }
	City = GetWorld()->SpawnActor<AQdCity>(); qd::Town& T = Run->Town; T.dayLen = 24 * 60; FParse::Value(Cmd, TEXT("qdhour="), T.hour);
	Run->bAuto = bAuto; Run->Menu.P.Load(); Run->Menu.P.Apply(Run->Hero); if (!bAuto) Run->Menu.P.Video(); else if (FParse::Value(Cmd, TEXT("qdquality="), Run->ForceQ)) { FQdPrefs V; V.Quality = Run->ForceQ; V.Full = 0; V.Video(); }
	T.before = [this](double Dt) { Think(Dt); };
	if (FParse::Value(Cmd, TEXT("qdroute="), Name)) for (const qd::Route& R : D.Routes) if (Name == UTF8_TO_TCHAR(R.name.c_str())) { Run->bBot = true; Run->Bot.Start(R); const qd::V a = R.at[1] - R.at[0]; Run->BotYaw = std::atan2(-a.x, -a.z); T.populate = FParse::Param(Cmd, TEXT("qdfoes")); T.Respawn(R.at[0] + qd::UP * 0.1, Run->BotYaw); Run->Hero.god = true; }
	if (FParse::Param(Cmd, TEXT("qdfight"))) { Run->bFight = true; T.populate = false; T.Respawn(qd::V(0, 0.1, 20), 0); Run->Hero.god = true; for (int i = 0; i < 6; i++) T.Spawn(qd::Breed(i), qd::V(-3.5 + i * 1.4, 0.1, 13.5 - (i % 2))); }
	if (!Run->bBot && !Run->bFight) T.Respawn(D.Spawn + qd::UP * 0.1, D.SpawnYaw);
	if (FParse::Value(Cmd, TEXT("qdat="), Name, false)) { TArray<FString> A; Name.ParseIntoArray(A, TEXT(",")); if (A.Num() > 4) { T.populate = FParse::Param(Cmd, TEXT("qdfoes")); T.Respawn(qd::V(FCString::Atod(*A[0]), FCString::Atod(*A[1]), FCString::Atod(*A[2])), FCString::Atod(*A[3])); Run->Hero.pitch = FCString::Atod(*A[4]); Run->Hero.god = true; } }
	FParse::Value(Cmd, TEXT("qddo="), Run->Do);
	if (int Bi = -1; FParse::Value(Cmd, TEXT("qdbox="), Bi) && Bi >= 0 && Bi < int(T.loot.boxes.size())) { const qd::Stash& Sb = T.loot.boxes[size_t(Bi)]; const qd::V Fr = Sb.Front(); T.populate = false; T.Respawn(Sb.p + Fr * (Sb.Size().z / 2 + 0.6) + qd::UP * 0.1, std::atan2(Fr.x, Fr.z)); Run->Hero.pitch = -0.6; Run->Hero.god = true; } // для снимков: встать к ящику
	if (FParse::Value(Cmd, TEXT("qdshots="), Run->ShotDir)) { Run->bFilm = true; FParse::Value(Cmd, TEXT("qdevery="), Run->ShotEvery); FParse::Value(Cmd, TEXT("qdmax="), Run->MaxShots); Run->ShotT = -1;
		UGameViewportClient::OnScreenshotCaptured().AddWeakLambda(this, [this](int32 W, int32 H, const TArray<FColor>& Pix) // собранное приложение само снимок не сохраняет
		{
			TArray<FColor> P = Pix; for (FColor& Q : P) Q.A = 255; TArray64<uint8> Png; FImageUtils::PNGCompressImageArray(W, H, TArrayView64<const FColor>(P.GetData(), P.Num()), Png); FFileHelper::SaveArrayToFile(Png, *FString::Printf(TEXT("%s/ue_%03d.png"), *Run->ShotDir, Run->Shots - 1));
		});
	}
}

void AQdHero::ReadKeys()
{
	const APlayerController* C = Cast<APlayerController>(GetController()); if (!C) return;
	qd::Hero& H = Run->Hero; const auto K = [C](const FKey& Key) { return C->IsInputKeyDown(Key); };
	qd::Input I; I.f = double(K(EKeys::W)) - double(K(EKeys::S)); I.r = double(K(EKeys::D)) - double(K(EKeys::A)); I.sprint = K(EKeys::LeftShift); I.walk = K(EKeys::LeftAlt); I.jump = K(EKeys::SpaceBar); if (I.jump && !Run->bSpace) H.tap = true; Run->bSpace = I.jump; I.crouch = K(EKeys::C) || K(EKeys::LeftControl); H.want = I;
	double X = 0, Y = 0; C->GetInputMouseDelta(X, Y); H.Look(X / 0.07, -Y / 0.07);
	if (Run->bWaitClick) Run->bWaitClick = K(EKeys::LeftMouseButton); // щелчок по меню не должен стать ударом
	const auto Edge = [this](int i, bool Now) { const int R = Now == Run->Held[i] ? 0 : Now ? 1 : -1; Run->Held[i] = Now; return R; };
	if (const int e = Edge(0, K(EKeys::LeftMouseButton) && !Run->bWaitClick)) { if (e > 0) { H.hold = true; H.Attack(); } else H.Release(); }
	if (const int e = Edge(1, K(EKeys::RightMouseButton))) H.Guard(e > 0);
	if (Edge(2, K(EKeys::E)) > 0) H.Kick();
	if (Edge(3, K(EKeys::T)) > 0) { bLamp = !bLamp; Run->Town.Sfx("ui", -8); }
	if (Edge(4, K(EKeys::G)) > 0) H.Lure();
	if (Edge(5, K(EKeys::R)) > 0 && H.dead) { const qd::V Home = Run->Town.safe + qd::UP * 0.1; Run->Town.Respawn(Run->Town.Night() ? Home : Run->Data.Spawn + qd::UP * 0.1, Run->Data.SpawnYaw); }
	if (Edge(6, K(EKeys::V) || K(EKeys::MiddleMouseButton)) > 0) Run->Town.ToggleUv();
	if (Edge(7, K(EKeys::Q)) > 0 && City) { City->Scan = 5; Run->Town.Sfx("ui", -8, 0.8); }
	Run->Town.use = K(EKeys::F); if (Edge(9, K(EKeys::H)) > 0) Run->Town.Heal();
	if (Edge(8, K(EKeys::N)) > 0) Run->Town.hour = FMath::Fmod(Run->Town.hour + 3, 24.0);
}

void AQdHero::Think(double Step) // перед каждым шагом мира: съёмочный бот и боец
{
	qd::Hero& H = Run->Hero; qd::Town& T = Run->Town; Run->Clock += Step;
	if (Run->bBot && !Run->Bot.Done())
	{
		double y = 0; H.want = Run->Bot.Think(H.pk, Step, y); double d = y - Run->BotYaw; d -= 2 * PI * FMath::RoundToDouble(d / (2 * PI)); Run->BotYaw += d * qd::decay(14, Step); H.yaw = y;
		if (Run->Bot.Check(H.pk)) { UE_LOG(LogTemp, Warning, TEXT("QD бот застрял на точке %d"), int(Run->Bot.i)); H.pk.Reset(Run->Bot.route->at[Run->Bot.i] + qd::UP * 0.1, y); Run->Bot.i++; Run->Bot.leg = 0; }
		if (Run->Bot.Done()) { UE_LOG(LogTemp, Display, TEXT("QD маршрут пройден, застреваний %d"), Run->Bot.stuck); H.want = qd::Input(); }
	}
	if (!Run->Do.IsEmpty() && Run->Clock > 1) // для снимков: держать действие, лечиться, собирать
	{
		if (Run->Do == TEXT("use")) T.use = std::fmod(Run->Clock, 3.0) > 0.4; else if (std::fmod(Run->Clock, 2.4) < Step) { T.Restock(); for (int& b : T.bag) b = 4; H.wear = T.uv = 30; H.hp = 40; if (Run->Do == TEXT("heal")) T.Heal(); else T.Make(FCString::Atoi(*Run->Do.Right(1))); }
	}
	if (Run->bFight)
	{
		const qd::Foe* F = nullptr; double Best = 99; for (const auto& Z : T.foes) if (!Z->dead && Z->pos.dist(H.pk.pos) < Best) { Best = Z->pos.dist(H.pk.pos); F = Z.get(); }
		if (T.Night() && std::fmod(Run->Clock, 6.0) < Step) T.ToggleUv();
		if (!F) return;
		const qd::V D = F->Head() - H.camP; double a = std::atan2(-D.x, -D.z) - H.yaw; a -= 2 * PI * FMath::RoundToDouble(a / (2 * PI)); if (Run->Clock > 3) { H.yaw += a * qd::decay(6, Step); H.pitch += (std::atan2(D.y, std::hypot(D.x, D.z)) - H.pitch) * qd::decay(6, Step); }
		if (Best < 2.4 && std::fmod(Run->Clock, 0.75) < Step) { if (std::fmod(Run->Clock, 3.0) < 0.75) H.Kick(); else { H.Attack(); H.Release(); } }
	}
}

bool AQdHero::Pause() // меню по Esc; оно же открывается, когда игрок ушёл в другое окно
{
	APlayerController* C = Cast<APlayerController>(GetController()); FQdMenu& M = Run->Menu; if (!C) return false;
	const auto Drop = [&] // закрыли окно: запомнить клавиши, снять заряд и блок
	{
		const auto K = [C](const FKey& Key) { return C->IsInputKeyDown(Key); }; const bool bRmb = K(EKeys::RightMouseButton);
		Run->bWaitClick = true; Run->Hero.charge = 0; Run->Hero.Release(); Run->Hero.Guard(bRmb); // Release после charge=0: тяжёлый удар не срывается
		Run->Held[0] = false; Run->Held[1] = bRmb; Run->Held[2] = K(EKeys::E); Run->Held[3] = K(EKeys::T); Run->Held[4] = K(EKeys::G); Run->Held[5] = K(EKeys::R); Run->Held[6] = K(EKeys::V) || K(EKeys::MiddleMouseButton); Run->Held[7] = K(EKeys::Q); Run->Held[8] = K(EKeys::N); Run->Held[9] = K(EKeys::H);
	};
	if (FQdBag& B = Run->Bag; !M.bOpen) // рюкзак: Tab
	{
		const bool bPeek = Run->bAuto && Run->Do == TEXT("bag"); if (bPeek && Run->Clock > 0.5) B.bOpen = true;
		if (!Run->bAuto && !B.bOpen && Run->Clock > 0.5 && !Run->Hero.dead && !Run->Hero.frozen && C->WasInputKeyJustPressed(EKeys::Tab)) { B.Open(C, true); Run->Town.Sfx("step_cloth", -8, 0.8); Run->Hero.Guard(false); Run->Hero.hold = false; Run->Hero.charge = 0; return true; } // бой замирает вместе с миром
		bool bShutBag = false;
		if (B.bOpen && !Run->bAuto)
		{
			FVector2D Z(1600, 900); if (GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(Z); const int Do = B.Input(C, Run->Town, Z.X, Z.Y);
			if (Do != -1) { B.Open(C, false); Drop(); bShutBag = true; if (Do == 100 || Do >= 0) Run->BagDo = Do; } // сборку и лечение начать, когда Do уже пустит
		}
		if (B.bOpen) return true; if (bShutBag) return false; // Esc закрыл рюкзак: паузу в этом кадре не открывать
	}
	if (!M.bOpen) { if (Run->Clock < 0.5) return false; if (Run->bAuto ? !FParse::Param(FCommandLine::Get(), TEXT("qdmenu")) : !C->WasInputKeyJustPressed(EKeys::Escape) && FApp::HasFocus()) return false; M.Open(C, true); if (Run->bAuto) M.Peek(); return true; }
	FVector2D Z(1600, 900); if (GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(Z); const FQdMenu::EDo Do = Run->bAuto ? FQdMenu::EDo::None : M.Input(C, Z.X, Z.Y);
	const auto Shut = [&] { M.Open(C, false); Drop(); };
	if (Do == FQdMenu::EDo::Resume) Shut();
	else if (Do == FQdMenu::EDo::Restart) { Shut(); Run->BagDo = -1; Run->Town.Fresh(); Run->Town.Respawn(Run->Data.Spawn + qd::UP * 0.1, Run->Data.SpawnYaw); }
	else if (Do == FQdMenu::EDo::Quit) { M.P.Save(); FPlatformMisc::RequestExit(false); }
	else if (Do == FQdMenu::EDo::Changed) { M.P.Save(); M.P.Video(); Run->Town.Sfx("ui", -4); }
	M.P.Apply(Run->Hero); return M.bOpen;
}

void AQdHero::Tick(float Real)
{
	Super::Tick(Real); if (!Run) return;
	if (!Run->bAuto || Run->ForceQ >= 0) // размер экрана известен не сразу и может смениться
	{
		FVector2D Z(0, 0); if (GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(Z); FQdPrefs V = Run->Menu.P; if (Run->ForceQ >= 0) V.Quality = Run->ForceQ;
		if (Z.Y > 0 && (Z.Y != Run->SeenH || V.Quality != Run->SeenQ)) { Run->SeenH = Z.Y; Run->SeenQ = V.Quality; V.Scale(Z.Y); }
	}
	qd::Hero& H = Run->Hero; const bool bPause = Pause(); if (bPause) H.tap = false; else if (!Run->bBot && !Run->bFight) ReadKeys();
	if (!bPause && Run->BagDo >= 0) // после рюкзака дождаться, пока Do снова пустит руки
	{
		if (H.dead) Run->BagDo = -1; else if (Run->BagDo == 100) { if (Run->Town.Heal() || !Run->Town.bag[5] || H.hp > 99) Run->BagDo = -1; } else if (Run->Town.Make(Run->BagDo) || !Run->Town.CanMake(Run->BagDo)) Run->BagDo = -1;
	}
	if (!bPause && (!Run->bFilm || Run->Warm >= 60)) { const double T0 = FPlatformTime::Seconds(); Run->Town.Tick(Real); Run->TickMs = (FPlatformTime::Seconds() - T0) * 1000; } if (Run->bBot) H.yaw = Run->BotYaw; // взгляд поворачивается плавно, а ноги идут точно к цели
	const bool Uv = Run->Town.uvOn; Lamp->SetVisibility(Uv || bLamp); Lamp->SetLightColor(Uv ? FLinearColor(0.3f, 0.08f, 1) : FLinearColor(1, 0.94f, 0.82f)); Lamp->SetIntensity(Uv ? 700 : 900);
	if (City) { City->Loud = Run->Menu.P.Volume; City->Sync(Run->Town, bPause ? 0 : Real); }
	if (const APlayerController* C = Cast<APlayerController>(GetController())) if (AQdHud* U = Cast<AQdHud>(C->GetHUD())) { U->Town = &Run->Town; U->City = City; U->bHints = !Run->bFilm; U->Menu = &Run->Menu; U->Bag = &Run->Bag; }
	PlacePose(); if (Run->bFilm) Film(Real);
}

void AQdHero::PlacePose()
{
	const qd::Hero& H = Run->Hero; const FVector F = QdAxes::Dir(H.camQ.rot(qd::V(0, 0, -1))), U = QdAxes::Dir(H.camQ.rot(qd::V(0, 1, 0)));
	SetActorLocation(QdAxes::Pos(H.pk.pos)); Camera->SetWorldLocationAndRotation(QdAxes::Pos(H.camP), FRotationMatrix::MakeFromXZ(F, U).ToQuat());
	Open->SetVisibility(!H.pipeShown); Fist->SetVisibility(H.pipeShown); Pipe->SetVisibility(H.pipeShown, true);
	for (UPoseableMeshComponent* C : {Open.Get(), Fist.Get(), Shade.Get()}) Run->Skel.Put(C, H.pose, QdAxes::Xf(H.model), Run->Slim);
	Pipe->SetWorldTransform(QdAxes::Xf(H.pipe));
	const bool bItem = Items.IsValidIndex(H.held) && Items[H.held]; Held->SetVisibility(bItem); if (bItem) { if (Held->GetStaticMesh() != Items[H.held]) { Held->EmptyOverrideMaterials(); Held->SetStaticMesh(Items[H.held]); } Held->SetWorldTransform(QdAxes::Xf(H.heldX)); }
}

void AQdHero::CalcCamera(float Dt, FMinimalViewInfo& Out)
{
	Super::CalcCamera(Dt, Out); if (!Run) return;
	FVector2D S(16, 9); if (GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(S);
	const double A = S.Y > 0 ? S.X / S.Y : 16.0 / 9; Out.FOV = FMath::RadiansToDegrees(2 * FMath::Atan(FMath::Tan(FMath::DegreesToRadians(Run->Hero.fov) * 0.5) * A)); // в ядре угол по вертикали
	Out.bConstrainAspectRatio = false; Out.AspectRatioAxisConstraint = AspectRatio_MaintainXFOV; Out.PerspectiveNearClipPlane = 4;
}

void AQdHero::Film(float Dt)
{
	if (Run->Warm < 60) // ждём шейдеры, чтобы не снимать серые заглушки
	{
		Run->Warm++;
#if WITH_EDITOR
		FAssetCompilingManager::Get().FinishAllCompilation(); if (GShaderCompilingManager) GShaderCompilingManager->FinishAllCompilation();
#endif
		return;
	}
	if (Dt > 0.03 && !Run->bShot) UE_LOG(LogTemp, Display, TEXT("QD рывок %.0f мс на %.1f с: мир %.1f, игра %.1f, отрисовка %.1f, видеокарта %.1f, людей %d"), Dt * 1000, Run->Clock, Run->TickMs, FPlatformTime::ToMilliseconds(GGameThreadTime), FPlatformTime::ToMilliseconds(GRenderThreadTime), FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()), int(Run->Town.foes.size()));
	if (!Run->bShot) { Run->Sum += Dt; Run->Worst = FMath::Max(Run->Worst, double(Dt)); Run->Frames++; } Run->bShot = false; // кадр со снимком не считается
	Run->ShotT += Dt; if (Run->ShotT < Run->ShotEvery) return;
	Run->ShotT = 0; Run->bShot = true;
	if (Run->Shots >= Run->MaxShots || (Run->bBot && Run->Bot.Done() && Run->Shots > 2)) { FVector2D Z(0, 0); if (GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(Z); UE_LOG(LogTemp, Display, TEXT("QD кадров %d, в среднем %.1f мс, худший %.1f мс, %.0f на %.0f"), Run->Frames, Run->Sum / FMath::Max(1, Run->Frames) * 1000, Run->Worst * 1000, Z.X, Z.Y); FPlatformMisc::RequestExit(false); return; }
	FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("%s/ue_%03d.png"), *Run->ShotDir, Run->Shots++), false, false);
}
