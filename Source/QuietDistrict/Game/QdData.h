#pragma once
// Данные города и людей из Content/Data, общие на всю игру
#include "CoreMinimal.h"
#include "Core/Bot.h"
#include "Core/Loot.h"
#include "Core/Nav.h"
#include "Core/Rig.h"
#include "Core/TriWorld.h"
struct FQdData
{
	qd::TriWorld World; qd::Nav Nav; std::vector<float> Keys; std::map<std::string, qd::Rig> People; std::vector<qd::Pipe> Pipes; std::vector<qd::Line> Lines; std::vector<qd::Box> Soft; std::vector<qd::Route> Routes; std::vector<qd::Home> Homes; qd::Loot Loot; qd::V Spawn, Safe; double SpawnYaw = 0, KillY = -12; bool bOk = false;
	static const FQdData& Get();
private:
	bool Load();
};
