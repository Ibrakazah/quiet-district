#pragma once
#include "Rig.h"
#include "TriWorld.h"
namespace qd
{
/** Падение тела: суставы как тяжёлые точки, кости как жёсткие связи. */
struct Ragdoll
{
	static constexpr int N = BONES + 1; // последняя точка: макушка
	V p[N], old[N]; double still = 0, time = 0; bool active = false, settled = false;
	void Start(const X world[BONES], const V& top, const V& push, const V& at, const V& moving);
	void Tick(const TriWorld& w, double dt);
	void Apply(const Rig& r, const X& toModel, const V& scale, Pose& pose) const; // точки в позу
	bool FaceDown(const Rig& r) const;
private:
	struct Bar { int a, b; double len; int kind; }; // 0 жёстко, 1 не ближе, 2 не дальше
	std::vector<Bar> bars; double last = 1.0 / 60;
	Q Frame(const Rig* r, bool chest) const;
};
}
