#pragma once
#include "Hero.h"
#include "Ragdoll.h"
namespace qd
{
class Town;
enum class Breed { Walker, Runner, Brute, Screamer, Hunter, Spitter };
enum class St { Idle, Wander, Seek, Chase, Attack, Scream, Windup, Charge, Stagger, Dodge, Notice, Land, Hop, Getup, Climb, Down, Spit, Burn };
struct Stats { double hp, speed, acc, dmg, feel, tall, wind, all, rest, tough, weight; };

/** Ломает живую походку: сутулость, свёрнутая шея, руки к цели, свой удар поверх движения. */
struct FoePose
{
	bool smallHead = false, over = false, lock = false, active = true; double reach = 0, hunch = 0.35, tilt = 0.4, twitch = 0, t = 0, weep = 0, wail = 0, hip = 0, swing = -1, swingW = 0, arm[2] = {0.5, 0.5}; int side = 1; V flinch, lean, tips[2], elbows[2];
	void Apply(Pose& p, const X& model, const V& scale, double dt);
private:
	double lockW = 0, step[2] = {1, 1}; V pin[2], from[2];
	void Bend(Pose& p, double dt); void Swing(Pose& p); void Feet(Pose& p, const X& model, const V& scale, double dt);
};

/** Заражённый: почти слеп, живёт слухом. Перенос zombie.gd. */
class Foe final : public IFoe
{
public:
	Foe(Town& t, Breed b, const V& p, int id);
	Breed breed; St state = St::Idle; std::string who; int id; Pose pose; Player anim; V pos, sc; double yaw = 0, gore = 0.12, shocked = 0, hp = 100, hp0 = 100, dieT = 0, burn = 0; bool dead = false, gone = false, searched = false; double interest = 0; V goal, vel;
	void Tick(double dt); void Frame(double dt);
	void Hear(const V& p, double strength);
	void Scorch(double dt, bool beam); // ультрафиолет
	double Sac() const { return breed == Breed::Spitter ? 1 + 0.12 * std::sin(st * 5) + (state == St::Spit ? 0.5 * std::sin(clampd(st / 0.8, 0, 1) * PI_) : 0) : 0; } // насколько раздуто горло плевуна
	X Model() const { return X{Q::axis(UP, yaw), pos}; }
	bool onFeet() const { return onGround && !dead; }
	bool Nimble() const { return breed == Breed::Runner || breed == Breed::Hunter; }

	V Pos() const override { return pos; }
	V Head() const override; V Hips() const override { return World(HIPS); }
	V Facing() const override { return V(std::sin(yaw), 0, std::cos(yaw)); }
	bool Dead() const override { return dead; }
	bool Down() const override { return state == St::Down || state == St::Getup; }
	double DownFor() const override { return state == St::Down ? st : 9; }
	bool Unaware() const override { return !dead && (state == St::Idle || state == St::Wander) && breed != Breed::Brute; }
	bool Brute() const override { return breed == Breed::Brute; }
	bool Winding() const override { return state == St::Attack && !atkDone; }
	bool Charging() const override { return state == St::Charge; }
	bool Slipping() const override { return state == St::Dodge && st < 0.36; }
	double Opened() const override { return opened; }
	void Hit(double dmg, const V& dir, double power, HitKind k) override;
	void Parried() override; void Wait(double s) override { cool = std::max(cool, s); }
	void Takedown() override; void Shock(double s, double dmg) override; void SeeSwing(bool strong) override;

private:
	Town& town; Stats k; FoePose body; Ragdoll rag; std::mt19937 rng; double R(double a, double b) { return std::uniform_real_distribution<double>(a, b)(rng); }
	double st = 0, top = 1, vy = 0, fallY = 0, downY = 0, groan = 0, atk = 9, cool = 0, stuck = 0, hold = 0.62, opened = 0, scream = 0, chargeCool = 2, dodgeCool = 0, repath = 0, noCut = 0, probe = 0, edgeT = 0, airT = 0, fear = 0, lit = 9, blendT = 1; int phase = 0, calls = 0; size_t pi = 0;
	bool onGround = true, atkDone = true, lunge = false, lost = false, cut = false, tipOn = false; V chargeD, dodgeD, climbN, bumpN, tip[2]; std::vector<V> path; X snap[BONES];
	struct { V a, b; double h = 0, d = 1; bool up = false; } hop;
	struct { bool ok = false; V foot, top, n, goal; double t = 0; } way; bool planned = false; double loose = 0; double skirt = 0; int hand = 1; // где подняться к цели
	void Plan();
	V World(int bone) const { const V p = pose.g[bone].p; return Model().at(V(p.x * sc.x, p.y * sc.y, p.z * sc.z)); }
	bool Is(std::initializer_list<St> l) const { for (St s : l) if (s == state) return true; return false; }
	void Go(St s) { state = s; st = 0; }
	void Play(const char* n, double rate = 1, double blend = 0.25) { anim.Play(n, rate, blend); }
	void Act(const char* n, double dur, double blend = 0.1);
	void Notice(); void Knock(const V& v, const V& at); void Die(const V& dir, double power, const V& at); bool Ledge(const V& dir) const; bool Touch() const; bool Dodge(const V& d);
	void Sense(double dist); V Steer(double dt); void Call(); V Face(const V& p, double w); void Move(double dt); void Climb(double dt); void Hopping(double dt); void Hop(const V& to, double topY, double dur, const char* clip, bool up); bool Obstacle(const V& d); bool Gap(const V& d); void DownTick(); bool Door(double dt);
};
}
