#pragma once
#include "Parkour.h"
#include "Rig.h"
#include <random>
namespace qd
{
enum class Act { None, Take, Search, Heal, Craft, Cell, Sleep }; // дело руками
enum class HitKind { Body, Head, Heavy, Kick, Stomp };
/** Заражённый глазами героя. */
struct IFoe
{
	virtual ~IFoe() = default;
	virtual V Pos() const = 0; virtual V Head() const = 0; virtual V Hips() const = 0; virtual V Facing() const = 0;
	virtual bool Dead() const = 0; virtual bool Down() const = 0; virtual double DownFor() const = 0; virtual bool Unaware() const = 0; virtual bool Brute() const = 0;
	virtual bool Winding() const = 0;  // замахнулся, но ещё не ударил
	virtual bool Charging() const = 0; virtual bool Slipping() const = 0; virtual double Opened() const = 0;
	virtual void Hit(double dmg, const V& dir, double power, HitKind k) = 0; virtual void Parried() = 0; virtual void Wait(double s) = 0; virtual void Takedown() = 0; virtual void Shock(double s, double dmg) = 0; virtual void SeeSwing(bool strong) = 0;
};
/** Что герой просит у игры вокруг. */
struct IGame
{
	virtual ~IGame() = default;
	virtual const std::vector<IFoe*>& Foes() = 0;
	virtual void Sfx(const char* name, double db, double pitch = 1) = 0; virtual void ParkourSfx(const Event& e) = 0; virtual void Noise(const V& p, double r) = 0; virtual void Stop(double s) = 0; virtual void Slow(double k, double s) = 0;
	virtual void Sparks(const V& p, const V& n) = 0; virtual void Dust(const V& p) = 0; virtual void Zap(const V& p) = 0; virtual void Flash(double dmg) = 0; virtual void Toast(const char* t) = 0; virtual void Died() = 0; virtual bool Throw(const V& p, const V& v) = 0;
};
struct Spring { double k, d, x = 0, v = 0, to = 0; void Step(double dt) { for (int i = 0; i < 2; i++) { v += ((to - x) * k - v * d) * dt * 0.5; x += v * dt * 0.5; } } };

/** Герой: камера с весом, тело от первого лица, бой. Перенос player.gd и body.gd. */
class Hero
{
public:
	Hero(const IWorld& w, IGame& g, const Rig& r);
	void Spawn(const V& p, double y);
	void Look(double dyaw, double dpitch);
	void Tick(double dt);              // шаг физики, 60 раз в секунду
	void Frame(double dt, double alpha); // каждый кадр
	void Attack(); void Release(); void Kick(); void Lure(); bool SneakKill(); IFoe* SneakTarget();
	void Guard(bool on) { if (on && !guard) atkQueue = 0; guard = on; } // блок отменяет удар из очереди
	void Hurt(double dmg, const V& from, double push = 2, IFoe* who = nullptr);
	double SinceDodge() const { return dodgeT; }
	void Jolt(double y, double p, double r) { sy.v += y; sp.v += p; sr.v += r; }
	bool Do(Act a, const V& at, double len); bool Doing() const { return act != Act::None; }
	bool Falling() const { return fall >= 0 && fallT < FallLen(); }

	bool tap = false; // пробел нажат между шагами мира: не терять в паузе удара
	Parkour pk; Input want; Pose pose; Player anim; X model; bool frozen = false, god = false, hold = false, shock = false; double killY = -12, sens = 0.0021, shake = 1, baseFov = 66;
	double yaw = 0, pitch = 0, hp = 100, stamina = 100, charge = 0, fov = 66; bool dead = false;
	V camP; Q camQ; bool pipeShown = true; X pipe; Act act = Act::None; double actT = 0, actLen = 1, wear = 100; int volts = 0, held = -1; X heldX; // held: что в кулаке, по номеру предмета
	double armXZ[2] = {0.74, 0.86}; // насколько тоньше плечо и предплечье

private:
	IGame& game; std::mt19937 rng{7}; double Rand(double a, double b) { return std::uniform_real_distribution<double>(a, b)(rng); }
	Spring sy{150, 17}, sp{120, 15}, sr{70, 14}, sf{90, 14};
	double eye = 1.62, stepY = 0, look = 0, runW = 0, rollT = 9, breath = 0, tired = 0, lastY = 0, airV = 0, turn = 0; V acc, prev, pvel, ipos;
	double atkT = 9, atkDur = 0.5, atkSide = 1, atkQueue = 0, kickQueue = 0, late = 0, kickT = 9, restT = 0, throwT = 9, heavyT = 9, dodgeT = 9, dodgeCool = 0, stabT = 9, landT = 9, landDip = 0, fallT = 9, hurtT = 9, flinch = 0, jolt = 0;
	double blockT = 9, blockCool = 0, parryT = 9, blockW = 0, springT = 9; bool atkDone = true, kickDone = true, kickAir = false, heavy = false, over = false, guard = false, block = false, jp = false, cp = false; int combo = 0, fall = -1; IFoe* stab = nullptr; V dodgeD, joltD, plant[2], actAt, atkP, atkD; double freeT = 9, leanY = 0, leanP = 0, leanR = 0;
	double stow = 0, legs = 0, hipH = 0.95, hipTilt = 0, lie = 0, headZ = 0.1, drop = 0; V foot[2], footDir[2] = {V(0, 0, -1), V(0, 0, -1)}, handP[2]; Q handQ[2];
	struct Target { V p; double rate; V dir; };

	double FallLen() const; void FallAt(double o[6]) const;
	V See(double x, double y, double z) const { return camP + camQ.rot(V(x, y, z)); }
	V Cam(double x, double y, double z) const { return camQ.rot(V(x, y, z)); }
	bool Busy() const { return pk.mode == Mode::Traverse || pk.mode == Mode::Hang || pk.mode == Mode::Roll || pk.mode == Mode::Zip || pk.mode == Mode::Climb; }
	bool Pinned() const { return (Falling() && fall != 2 && fallT < FallLen() * (fall ? 0.73 : 0.5)) || (pk.hands.wallOn && pk.hands.side > 0); } // правая рука упёрта в землю или в стену: бить нечем
	bool Dodge(const Input& i); bool SpringOff(); void Blocking(double dt); bool Guarded(double dmg, const V& from, double push, IFoe* who); void Combat(double dt); void Shown(bool strong); void Grab();
	std::vector<IFoe*> Targets(double reach, double cone); void Recoil(double k); double Edge() const; void Worn(double k); bool Busying(int i, double u, V& t, V& fing, V& thumb, double& rate); void Strike(); void Smash(); bool Stomp(); bool KickHit(); void On(const Event& e);
	void Body(double dt); Target Foot(int s) const; void Hands(double dt); void Solve(double dt);
};
}
