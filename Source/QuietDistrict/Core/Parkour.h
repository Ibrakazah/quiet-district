#pragma once
#include "QdMath.h"
#include <vector>
namespace qd
{
enum class Mode { Air, Run, Slide, Crouch, Roll, Traverse, Hang, WallRun, Zip, Climb };
enum class Kind { None, Vault, Hop, Mantle };
enum class Surf { Concrete, Brick, Cloth, Dirt, Foliage, Metal, Wood };
enum class Land { Soft, Cushion, Dead, Roll, Hard, Fall };
enum class Ev { Step, Land, Jump, Slide, Vault, Hop, Mantle, Catch, Grab, Rung, WallKick, WallJump, Leap, Bump, Zip, Unzip, WallRun, Corner };

struct Hit { bool ok = false; V p, n; double d = 0; Surf s = Surf::Concrete; explicit operator bool() const { return ok; } };
struct Sweep { bool ok = false; V moved, rest, n; };

/** Всё, что паркуру нужно знать о мире. Лучи не видят изнанку поверхностей. */
struct IWorld
{
	virtual ~IWorld() = default;
	virtual Hit Ray(const V& o, const V& dir, double len) const = 0;
	virtual bool Overlap(const V& centre, double radius, double height) const = 0;
	virtual Sweep Move(const V& centre, double radius, double height, const V& motion) const = 0;
};

struct Input { double f = 0, r = 0; bool sprint = false, walk = false, jump = false, crouch = false, jump_p = false, crouch_p = false; };
struct Tune { double speed = 1, accel = 1, grip = 1, jump = 1, air = 1, grav = 1, tempo = 1, grab = 1, fall = 1; };
struct Event { Ev k = Ev::Step; Surf s = Surf::Concrete; double speed = 0, h = 0, impact = 0, drop = 0, vy = 0, damage = 0, turn = 0; int foot = 0; bool quiet = false; Land land = Land::Soft; };
struct Edge { bool ok = false; V e; Surf s = Surf::Concrete; explicit operator bool() const { return ok; } };
struct Box { V lo, hi; };
struct Line { V a, b; };
struct Pipe { V a, b, n, edge; bool ladder = false; };
struct Hands { bool on = false; V l, r, n; bool wallOn = false; V wall; double side = 0; };

class Parkour
{
public:
	static constexpr double RADIUS = 0.34, STEP = 0.36, HEIGHT = 1.8, WALK = 1.9, JOG = 4.3, SPRINT = 6.9, CROUCH = 1.7, ACCEL_LOW = 15, ACCEL_HIGH = 3.2, BRAKE = 13, GRIP = 24, AIR_ACCEL = 3.5,
		G_UP = 14, G_DOWN = 17, JUMP = 4.7, COYOTE = 0.12, BUFFER = 0.18, VAULT_MAX = 1.25, VAULT_DEPTH = 1.3, MANTLE_MAX = 2.45, REACH = 2.35, ROLL_DROP = 3.5, DEAD_DROP = 11, WALL_TIME = 1.15, SHIM = 0.52;

	explicit Parkour(const IWorld& w) : world(w) {}
	void Reset(const V& p, double y = 0);
	void Tick(double dt);
	V Fwd() const { return V(-std::sin(yaw), 0, -std::cos(yaw)); }
	V Rgt() const { return V(std::cos(yaw), 0, -std::sin(yaw)); }
	double Speed() const { return std::hypot(vel.x, vel.z); }
	double StepLen(double s) const { return lerp(0.68, 1.95, clampd(s / SPRINT, 0, 1)); }
	bool CanStand() const { return Fits(pos, 0.75, HEIGHT, RADIUS - 0.06); }
	void LeaveGround();
	bool LastKeys() const { return kind != Kind::None && key + 2 >= int(keys.size()); }
	bool OnLastKey() const { return kind != Kind::None && key + 1 >= int(keys.size()); }
	double MoveShare() const { double all = 0, el = moveT; for (size_t i = 0; i < keys.size(); i++) { all += keys[i].t; if (int(i) < key) el += keys[i].t; } return all > 0 ? clampd(el / all, 0, 1) : 0; }
	double AirTime() const { return time - lastGround; }
	bool NearLine() const;
	bool Aiming() const { return aim.on; }
	V AimEdge() const { return aim.edge; }
	V AimN() const { return aim.n; }
	Hit Look(const V& o, const V& d, double len) const { return world.Ray(o, d, len); }

	Input inp; Tune tune; V pos, vel, wish, groundN = UP; double yaw = 0, modeT = 0, time = 0, stride = 0, stun = 0, slow = 1, clearH = 9, peakY = 0;
	Mode mode = Mode::Air; bool grounded = false, jumped = false; Surf surface = Surf::Concrete; Hands hands; Kind kind = Kind::None; double moveH = 0; int key = 0;
	std::vector<Event> events; std::vector<Box> soft; std::vector<Line> lines; std::vector<Pipe> pipes;
	V wallN, wallDir; double wallSpeed = 0, wallSide = 0, zipV = 0;

private:
	struct Key { V p, v; double t; };
	struct Aim { bool on = false; V edge, n, from; Surf s = Surf::Concrete; };
	const IWorld& world; std::vector<Key> keys;
	double moveT = 0; V p0, v0, exitV; bool moveAir = false;
	V ledgeE, ledgeN, ledgeT; Surf ledgeS = Surf::Concrete, wallS = Surf::Concrete; const Pipe* grip = nullptr; Aim aim;
	V zipA, zipD, zipOff; double zipLen = 0, zipS = 0;
	double lastGround = -9, jumpAt = -9, crouchAt = -9, pressAt = -9, noGround = 0, grabBlock = 0, backT = 0, burstAt = -9, shim = 0, shimW = 0; bool kicked = false, lastWallOn = false; V lastWall;

	void Set(Mode m) { mode = m; modeT = 0; }
	bool Low() const { return mode == Mode::Slide || mode == Mode::Crouch || mode == Mode::Roll; }
	bool WantsJump() const { return time - jumpAt < BUFFER; }
	void Emit(const Event& e) { events.push_back(e); }
	void Emit(Ev k, Surf s, double impact = 0, double h = 0) { Event e; e.k = k; e.s = s; e.impact = impact; e.h = h; events.push_back(e); }
	Hit Ray(const V& o, const V& d, double len) const { return len > 0 ? world.Ray(o, d, len) : Hit(); }
	std::vector<Hit> RayAll(const V& o, const V& d, double len) const;
	bool Fits(const V& p, double low = STEP + 0.03, double high = HEIGHT, double r = RADIUS - 0.03) const;
	bool Room(const V& edge, const V& n) const;
	Hit Probe(double down) const;
	void SlideMove(V motion);
	void Ground(double dt); void Air(double dt); void Traverse(double dt); void Hang(double dt); void WallRunTick(double dt); void ZipTick(double dt); void Climb(double dt);
	void Jump(const V& v); void Landed(const Hit& g);
	bool LedgeAhead(double dist);
	Edge TryLedge(double lo, double hi, double dist, bool peek = false);
	bool Lip(double y, const V& wall, const V& n, V& out) const;
	Edge Above(const V& from, const V& n, double lo, double hi) const;
	void WallKick();
	bool StartLedge(const V& edge, const V& n, const V& into, double h, Surf s);
	bool StartMantle(const V& edge, const V& n, const V& into, double h, Surf s, double sp, bool fromGround);
	bool StartTraverse(Kind k, std::vector<Key> ks, const V& exit, double h, Surf s, double impact, bool air);
	bool CanHang(const V& edge, const V& n, double h, bool fromGround, Surf s);
	void ShimHands(const V& n, const V& ax, double face);
	bool Catch(); bool Corner(const V& d, const V& n);
	void JumpUp(const V& edge, const V& n, Surf s); bool AimTick(double dt, bool want);
	void PushOff(const V& n, Surf s); void SideJump(const V& n, Surf s); void HopUp(const V& n, Surf s); bool PullUp();
	bool TryClimb(double dist); void Off(double block); bool TryZip(double dist); bool TryWallRun(); void QuitWall();
};
}
