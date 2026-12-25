#pragma once
// Общая заготовка проверок: настоящая карта, люди, вещи и дома без Unreal. Пример сценариев: town_test.cpp
#include "Core/Town.h"
#include "arena.h"
#include <chrono>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <iterator>
#include <set>
using namespace qd;
[[maybe_unused]] static int bad = 0;
[[maybe_unused]] static void Say(bool ok, const char* what, const std::string& more = "") { bad += !ok; printf("%s %s%s%s\n", ok ? "ok  " : "FAIL", what, more.empty() ? "" : ": ", more.c_str()); }
template <class... A> [[maybe_unused]] static std::string F(const char* f, A... a) { char b[400]; snprintf(b, sizeof b, f, a...); return b; }
[[maybe_unused]] static std::vector<char> Read(const char* n) { std::ifstream f(n, std::ios::binary); return {(std::istreambuf_iterator<char>(f)), {}}; }
[[maybe_unused]] static bool Fin(const V& v) { return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z); }
[[maybe_unused]] static const double DT = 1.0 / 60;
[[maybe_unused]] static int Count(const Town& t, Cue::Kind k, const char* n = nullptr) { int c = 0; for (const Cue& q : t.cues) c += q.kind == k && (!n || q.name == n); return c; }
[[maybe_unused]] static void Go(Town& t, double secs, const std::function<bool()>& f = nullptr) { for (double s = 0; s < secs; s += DT) { t.Tick(DT); if (f && f()) break; } }
[[maybe_unused]] static void LookAt(Town& t, const V& p) { const V d = p - t.hero.camP; const double y = std::atan2(-d.x, -d.z), e = std::atan2(d.y, flat(d).len()); double a = y - t.hero.yaw; a -= 2 * PI_ * std::round(a / (2 * PI_)); t.hero.yaw += a; t.hero.pitch = e; t.hero.pk.yaw = t.hero.yaw; }

struct Kit
{
	TriWorld w; Nav nav; std::vector<float> keys; std::map<std::string, Rig> people; std::unique_ptr<Town> tp; V spawn, safe, street; // street: точка на улице
	std::function<V(const V&, double)> around;   // свободная точка на земле в стольких метрах от данной
	std::function<void(double)> clear;           // пустой город, герой на улице, указанный час
	explicit Kit(char** a)
	{
		auto b = Read(a[1]); w.Load(b.data(), b.size()); b = Read(a[2]); if (!nav.Load(b.data(), b.size())) { puts("нет карты путей"); exit(1); }
		const auto kb = Read(a[3]); keys.resize(kb.size() / 4); std::memcpy(keys.data(), kb.data(), keys.size() * 4);
		std::ifstream g(a[4]); double fps; int np; g >> fps >> np; int par[BONES]; for (int& i : par) g >> i;
		for (int i = 0; i < np; i++)
		{
			std::string who; int nc; g >> who >> nc; Rig& r = people[who]; r.keys = &keys; r.fps = fps;
			for (int k = 0; k < BONES; k++) { r.parent[k] = par[k]; X& x = r.rest[k]; g >> x.q.x >> x.q.y >> x.q.z >> x.q.w >> x.p.x >> x.p.y >> x.p.z; }
			for (int k = 0; k < nc; k++) { std::string n; Clip c; int l; g >> n >> c.at >> c.frames >> c.len >> l; c.loop = l; r.clips[n] = c; }
			r.Finish();
		}
		double yaw; g >> spawn.x >> spawn.y >> spawn.z >> yaw >> safe.x >> safe.y >> safe.z; if (!g) { puts("не прочитаны люди"); exit(1); }
		tp = std::make_unique<Town>(w, nav, people, safe); Town& t = *tp; t.populate = false; street = Arena(w, nav); printf("улица %.1f %.1f %.1f, убежище %.1f %.1f %.1f\n", street.x, street.y, street.z, safe.x, safe.y, safe.z);
		int nh = 0; g >> nh; for (int i = 0; i < nh; i++) { Home h; for (V* q : {&h.lo, &h.hi, &h.out, &h.bed, &h.man}) g >> q->x >> q->y >> q->z; t.homes.push_back(h); }
		{ const auto t0 = std::chrono::steady_clock::now(); const Loot l = PlaceLoot(w, nav, t.homes); const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(); Solid(w, l, t.homes); w.Build(); const double all = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(); t.loot = l; std::map<int, int> k; int low = 0, high = 0, under = 0; for (const Stash& q : l.boxes) { k[int(q.kind)]++; under += q.p.y < -2; low += std::abs(q.p.y) < 0.5; high += q.p.y > 8; } Say(l.boxes.size() >= 45 && l.drops.size() >= 60, "добыча разложена", F("ящиков %d шкафов %d сумок %d инструментов %d, внизу %d, на земле %d, на крышах %d, мелочи %d, %.0f мс, с пересборкой %.0f", k[0], k[1], k[2], k[3], under, low, high, int(l.drops.size()), ms, all)); }
		around = [this](const V& c, double r) { for (int i = 0; i < 64; i++) { const V q = c + V(std::cos(i * 0.4), 0, std::sin(i * 0.4)) * r, p = nav.Closest(q); if (p.dist(q) < 1 && !w.Ray(c + UP * 1.4, (p - c).norm(), p.dist(c)) && w.Ray(p + UP, DOWN, 1.5)) return p + UP * 0.05; } printf("нет места в %.0f м\n", r); return c; };
		clear = [this](double h) { Town& t = *tp; t.Respawn(street, 0); t.cues.clear(); t.hour = h; t.hero.god = false; Go(t, 0.3); };
	}
};
/* Образец:
int main(int, char** a) { Kit k(a); Town& t = *k.tp; k.clear(15.5); Foe& f = t.Spawn(Breed::Walker, k.around(k.street, 6)); Go(t, 3); Say(f.hp > 0, "жив"); puts(bad ? "ИТОГ: есть ошибки" : "ИТОГ: всё прошло"); return bad != 0; } */
