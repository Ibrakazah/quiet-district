#pragma once
#include "Foe.h"
#include "Loot.h"
#include <functional>
#include <memory>
namespace qd
{
/** То, что оболочке надо показать или проиграть. */
struct Cue { enum Kind { Sound, Blood, Spark, Dust, Zap, Flash, Toast, Splash } kind; std::string name; V p, n; double a = 0, b = 1; bool here = false; };
struct Blob { V p, v; double t = 0; }; // плевок в полёте
struct Focus { enum Kind { None, Box, Item, Body, Bed } kind = None; int i = 0; V p; }; // на что смотрит герой
constexpr double IMMUNE = 240; // сколько секунд держится иммунитет в темноте

/** Весь живой город: герой, заражённые, шум, ультрафиолет, время суток. */
class Town final : public IGame
{
public:
	Town(const TriWorld& w, const Nav& n, const std::map<std::string, Rig>& people, const V& safe);
	Hero hero; std::vector<std::unique_ptr<Foe>> foes; std::vector<Cue> cues; std::vector<Blob> blobs; double hour = 15.5, noiseShow = 0, uv = 100, dayLen = 0; int kills = 0, lures = 3; bool uvOn = false, populate = true; V safe; std::vector<Home> homes; Loot loot; Focus focus; int bag[ITEMS] = {2, 1, 1, 1, 0, 1}; double immune = IMMUNE; bool use = false; // use: клавиша действия нажата
	 std::function<void(double)> before; // перед каждым шагом
	void Tick(double real);   // настоящие секунды: сама считает замедления и шаги по 1/60
	Foe& Spawn(Breed b, const V& p);
	void Fill(); void Respawn(const V& p, double yaw); void Fresh(); // «Начать заново»: сумка, петарды, убийства, труба
	bool ToggleUv();
	bool Chased() const { int all = 0; for (const auto& f : foes) { const bool on = !f->dead && (f->state == St::Chase || f->state == St::Attack); if ((on || f->state == St::Climb || f->state == St::Hop) && f->breed == Breed::Hunter && !f->dead) return true; if (on && f->breed != Breed::Walker) return true; all += on; } return all > 2; }
	bool Night() const { return hour >= 20.5 || hour < 6; }
	bool Evening() const { return hour >= 19 || hour < 6; }
	bool Safe(const V& p) const { if (p.dist(safe) < 7.5) return true; for (const Home& h : homes) if (h.In(p)) return true; return false; }
	bool Lamps(const V& p) const { if (p.dist(safe) < 8.5) return true; for (const Home& h : homes) if (h.In(p, 1) || p.dist(h.out) < 4.5) return true; return false; } // под лампами охотник горит
	const Home* Shelter(const V& p, double m) const { for (const Home& h : homes) if (h.In(p, m)) return &h; return nullptr; }
	bool Make(int recipe); bool CanMake(int recipe) const; bool Heal(); void Restock();
	double Asleep() const { return job.kind == Job::Bed ? hero.actT / hero.actLen : -1; }
	bool Busy() const { return job.kind != Job::None; }

	const TriWorld& World() const { return world; }
	const Nav& Map() const { return nav; }
	const std::map<std::string, Rig>& People() const { return people; }
	Hit Ray(const V& o, const V& d, double len) const { return len > 0 ? world.Ray(o, d, len) : Hit(); }
	int Attackers() const; bool CanClimb(const Foe& f) const; void Killed(Foe& f); void Reinforce(int n, const V& c); void Spit(const V& from, const V& to);
	void At(const char* name, const V& p, double db, double pitch) { cues.push_back({Cue::Sound, name, p, V(), db, pitch, false}); }
	void Blood(const V& p, const V& d, double k) { cues.push_back({Cue::Blood, "", p, d, k}); }

	const std::vector<IFoe*>& Foes() override { return list; }
	void Sfx(const char* name, double db, double pitch = 1) override { cues.push_back({Cue::Sound, name, V(), V(), db, pitch, true}); }
	void ParkourSfx(const Event& e) override; void Noise(const V& p, double r) override;
	void Stop(double s) override { stopT = std::max(stopT, s); }
	void Slow(double k, double s) override { if (slowT > 0 && k > slowK) return; slowK = k; slowT = std::max(slowT, s); } // слабое не сбивает сильное
	void Sparks(const V& p, const V& n) override { cues.push_back({Cue::Spark, "", p, n}); }
	void Dust(const V& p) override { cues.push_back({Cue::Dust, "", p, UP}); }
	void Zap(const V& p) override { cues.push_back({Cue::Zap, "", p, UP}); }
	void Flash(double d) override { cues.push_back({Cue::Flash, "", V(), V(), d}); }
	void Toast(const char* t) override { cues.push_back({Cue::Toast, t, V(), V()}); }
	void Died() override { Toast("Ты погиб"); }
	bool Throw(const V& p, const V& v) override;
private:
	const TriWorld& world; const Nav& nav; const std::map<std::string, Rig>& people; std::vector<IFoe*> list; std::mt19937 rng{11}; double R(double a, double b) { return std::uniform_real_distribution<double>(a, b)(rng); }
	double acc = 0, stopT = 0, slowT = 0, slowK = 1, spawnT = 0, bruteT = 60, uvLock = 0; int nextId = 1; struct Lure { V p, v; double t = 0; int bangs = 0; }; std::vector<Lure> thrown;
	struct Job { enum Kind { None, Box, Item, Body, Bed, Make, Heal } kind = None; int i = 0; } job; bool useWas = false, dark = false; double howlT = 9;
	void Give(const int (&n)[ITEMS]); void Roll(double rich); Focus Look() const; void Hands(double dt); void Infect(double dt);
	void Step(double dt); void Populate(double dt); Foe* Ring(Breed b, double lo, double hi, bool hidden); bool Seen(const V& p) const; void Rebuild(); void Blobs(double dt); void Lures(double dt); void Light(double dt);
};
}
