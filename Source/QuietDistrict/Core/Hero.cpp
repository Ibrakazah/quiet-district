#include "Hero.h"
namespace qd
{
// падения: доля, высота глаз, наклон вперёд, крен, высота таза, наклон корпуса. 0 на колено, 1 плашмя, 2 в мягкое
static const double FALL_LEN[3] = {0.85, 1.85, 1.1}; static const int FALL_N[3] = {5, 8, 5};
static const double FALLS[3][8][6] = {
	{{0, 1.62, 0, 0, 0.95, 0}, {0.15, 0.62, -0.38, 0.05, 0.42, 1.05}, {0.36, 0.58, -0.26, 0.04, 0.4, 1.1}, {0.62, 1.0, -0.2, -0.03, 0.62, 0.7}, {1, 1.62, 0, 0, 0.95, 0}},
	{{0, 1.62, 0, 0, 0.95, 0}, {0.08, 0.75, -0.55, 0.12, 0.45, 0.8}, {0.15, 0.25, -0.3, 0.5, 0.17, 1.35}, {0.24, 0.31, -0.1, 0.42, 0.17, 1.4}, {0.44, 0.29, 0.02, 0.33, 0.17, 1.4}, {0.6, 0.56, -0.36, 0.1, 0.36, 1.15}, {0.78, 1.0, -0.26, -0.07, 0.56, 0.75}, {1, 1.62, 0, 0, 0.95, 0}},
	{{0, 1.62, 0, 0, 0.95, 0}, {0.18, 0.5, 0.55, -0.06, 0.24, -1}, {0.42, 0.55, 0.62, 0.05, 0.24, -1.05}, {0.7, 0.95, 0.1, 0.03, 0.45, -0.3}, {1, 1.62, 0, 0, 0.95, 0}}};
// удары: доля, кисть в кадре, направление трубы. Первый ключ заменяется тем, где рука была: справа налево, обратный, сверху
static const double SWING[8][7] = {{0, 0.29, -0.235, -0.5, -0.08, 0.72, -0.68}, {0.17, 0.38, -0.05, -0.3, 0.55, 0.75, 0.3}, {0.27, 0.35, -0.03, -0.42, 0.7, 0.45, -0.3}, {0.37, 0.1, -0.09, -0.62, -0.2, 0.22, -1}, {0.47, -0.18, -0.19, -0.55, -1, 0, -0.35}, {0.62, -0.31, -0.23, -0.44, -0.95, -0.2, 0.1}, {0.82, 0.02, -0.27, -0.46, -0.6, 0.5, -0.55}, {1, 0.29, -0.235, -0.5, -0.08, 0.72, -0.68}};
static const double BACK[8][7] = {{0, 0.29, -0.235, -0.5, -0.08, 0.72, -0.68}, {0.18, -0.22, -0.1, -0.36, -0.75, 0.6, 0.1}, {0.27, -0.2, -0.08, -0.45, -0.85, 0.35, -0.4}, {0.37, 0.06, -0.1, -0.62, 0.05, 0.2, -1}, {0.48, 0.32, -0.16, -0.53, 0.95, 0.05, -0.35}, {0.63, 0.41, -0.2, -0.43, 0.9, 0.05, 0.25}, {0.82, 0.36, -0.26, -0.46, 0.35, 0.65, -0.4}, {1, 0.29, -0.235, -0.5, -0.08, 0.72, -0.68}};
static const double OVER[8][7] = {{0, 0.29, -0.235, -0.5, -0.08, 0.72, -0.68}, {0.19, 0.25, 0.14, -0.3, 0.2, 0.7, 0.6}, {0.29, 0.19, 0.16, -0.4, 0.1, 0.95, 0.1}, {0.37, 0.06, -0.02, -0.62, -0.05, 0.35, -1}, {0.47, 0, -0.23, -0.6, -0.12, -0.45, -0.85}, {0.62, -0.02, -0.29, -0.52, -0.3, -0.5, -0.65}, {0.82, 0.15, -0.28, -0.48, -0.25, 0.4, -0.75}, {1, 0.29, -0.235, -0.5, -0.08, 0.72, -0.68}};
/** Плавная кривая через ключи: скорость не падает до нуля на каждом ключе и нет перелётов за крайние значения. */
template <int N> static double Curve(const double (*a)[N], int n, int j, double u)
{
	int i = 0; while (i < n - 2 && u > a[i + 1][0]) i++;
	const auto slope = [&](int k) { return (a[k + 1][j] - a[k][j]) / (a[k + 1][0] - a[k][0]); }; const auto tan = [&](int k) { if (k <= 0 || k >= n - 1) return 0.0; const double p = slope(k - 1), q = slope(k); return p * q <= 0 ? 0.0 : 2 * p * q / (p + q); };
	const double h = a[i + 1][0] - a[i][0], t = clampd((u - a[i][0]) / h, 0, 1), t2 = t * t, t3 = t2 * t; return a[i][j] * (2 * t3 - 3 * t2 + 1) + tan(i) * h * (t3 - 2 * t2 + t) + a[i + 1][j] * (3 * t2 - 2 * t3) + tan(i + 1) * h * (t3 - t2);
}
static void SwingAt(const double a[8][7], double u, const V& p0, const V& d0, V& p, V& d)
{
	double b[8][7]; for (int i = 0; i < 8; i++) for (int j = 0; j < 7; j++) b[i][j] = a[i][j];
	b[0][1] = p0.x; b[0][2] = p0.y; b[0][3] = p0.z; b[0][4] = d0.x; b[0][5] = d0.y; b[0][6] = d0.z; p = V(Curve<7>(b, 8, 1, u), Curve<7>(b, 8, 2, u), Curve<7>(b, 8, 3, u)); d = V(Curve<7>(b, 8, 4, u), Curve<7>(b, 8, 5, u), Curve<7>(b, 8, 6, u)).norm();
}
static const double LEAN[5][2] = {{0, 0}, {0.2, -1}, {0.37, 0.15}, {0.55, 1}, {1, 0}}; // корпус в ударе: отвод, перенос веса, возврат
static Q HandBasis(const V& fingers, const V& thumb) // Y вдоль пальцев, Z к большому пальцу
{
	const V y = fingers.norm(); V z = thumb.slide(y); z = z.len2() < 1e-6 ? cross(y, std::abs(y.x) < 0.9 ? V(1, 0, 0) : V(0, 0, 1)).norm() : z.norm(); return Q::basis(cross(y, z), y, z);
}
static double Loud(Surf s) { switch (s) { case Surf::Metal: return 1.7; case Surf::Wood: return 1.1; case Surf::Dirt: return 0.7; case Surf::Cloth: case Surf::Foliage: return 0.35; default: return 1; } }

Hero::Hero(const IWorld& w, IGame& g, const Rig& r) : pk(w), game(g) { pose.rig = &r; anim.rig = &r; anim.Play("idle", 1, 0); for (int i = 0; i < BONES; i++) pose.local[i] = r.rest[i]; pose.Solve(); }
void Hero::Spawn(const V& p, double y) { pk.Reset(p, y); yaw = y; pitch = 0; prev = ipos = p; lastY = p.y; hp = stamina = 100; dead = false; rollT = 9; charge = 0; hold = false; stab = nullptr; fall = -1; act = Act::None; held = -1; stow = 0; leanY = leanP = leanR = 0; }
void Hero::Look(double dy, double dp) { if (dead || frozen) return; yaw -= dy * sens; pitch = clampd(pitch - dp * sens, -1.5, 1.5); }

void Hero::Tick(double dt)
{
	prev = pk.pos; pk.yaw = yaw; Input i = want;
	if (tap) i.jump = true;
	if (dead || frozen) i = Input();
	i.jump_p = i.jump && (!jp || tap); tap = false; i.crouch_p = i.crouch && !cp; jp = i.jump; cp = i.crouch;
	if (i.jump_p && pk.grounded && i.f > -0.1 && std::abs(i.r) < 0.3 && SpringOff()) i.jump = i.jump_p = false;
	if (i.jump_p && pk.grounded && i.f < 0.1 && std::abs(i.f) + std::abs(i.r) > 0.3 && Dodge(i)) i.jump = i.jump_p = false;
	if (dodgeT < 0.3) { if (i.jump_p) late = 0.2; } else if (late > 0) { i.jump = i.jump_p = true; late = 0; } if (dodgeT >= 0.3) late -= dt; // пробел в рывке: прыжок на выходе
	if (dodgeT < 0.3) { i.jump = i.jump_p = false; i.f = i.r = 0; if (pk.grounded) pk.vel = dodgeD * lerp(9.6, 2.6, dodgeT / 0.3); }
	if (act != Act::None) { actT += dt; i.jump = i.jump_p = i.sprint = false; if (act == Act::Search || act == Act::Take || act == Act::Sleep) i.f = i.r = 0; else i.walk = true; if (Busy() || !pk.grounded || dead) act = Act::None; }
	if (block) { i.walk = true; i.sprint = false; }
	if (stabT < 0.75) { i.f = i.r = 0; i.jump = i.jump_p = false; }
	pk.inp = i; pk.Tick(dt * 0.5); pk.Tick(dt * 0.5);
	std::vector<Event> es; es.swap(pk.events); for (const Event& e : es) On(e);
	if (pk.pos.y < killY) Hurt(999, V());
	if (pk.mode == Mode::Zip) sy.v += Rand(-1, 1) * pk.zipV * dt * 0.5; // тряска троса на шаге 1/60, не от кадра
	Combat(dt);
}

bool Hero::Do(Act a, const V& at, double len) // начать дело: на это время руки заняты
{
	if (act != Act::None || dead || frozen || Busy() || !pk.grounded || atkT < atkDur || kickT < 0.6 || stabT < 0.75 || dodgeT < 0.3 || block || hold || Falling()) return false;
	act = a; actT = 0; actLen = len; actAt = at; held = -1; pk.vel *= 0.4;
	if (a == Act::Search || a == Act::Take || a == Act::Sleep) { const V d = at - camP; if (flat(d).len() > 0.25) { double q = std::atan2(-d.x, -d.z) - yaw; q -= 2 * PI_ * std::round(q / (2 * PI_)); turn += q; } }
	return true;
}

// ------------------------------------------------------------------ бой
bool Hero::Dodge(const Input& i) // пробел с движением вбок или назад: рывок, удар проходит мимо
{
	if (dodgeCool > 0 || stamina < 4 || dead || pk.stun > 0.4 || act == Act::Search || act == Act::Take || act == Act::Sleep) return false; // обыск рывком не срывать, а лечение и сборку можно
	dodgeD = (pk.Fwd() * i.f + pk.Rgt() * i.r).norm(); dodgeT = 0; dodgeCool = 0.45; stamina = std::max(0.0, stamina - 10); restT = 0.5; charge = 0; act = Act::None; sr.v -= i.r * 1.9; sy.v -= 0.9; game.Sfx("step_dirt", -4, 1.2); game.Sfx("swing", -12, 0.7);
	for (IFoe* z : game.Foes()) { const double d = z->Pos().dist(pk.pos); if ((z->Winding() && d < 3) || (z->Charging() && d < 5)) { game.Slow(0.35, 0.3); stamina = std::min(100.0, stamina + 20); break; } }
	return true;
}
void Hero::Blocking(double dt) // поднять прямо перед ударом: заражённый остаётся открытым
{
	blockT += dt; blockCool -= dt; parryT += dt; springT += dt;
	const bool can = guard && act == Act::None && !dead && !frozen && stamina > 1 && atkT > atkDur * 0.8 && kickT > 0.45 && dodgeT > 0.25 && stabT > 0.75 && (pk.mode == Mode::Run || pk.mode == Mode::Crouch) && pk.stun < 0.2 && !hold;
	if (can && !block) { blockT = blockCool <= 0 ? 0 : 1; game.Sfx("step_cloth", -12, 1.3); }
	if (block && !can) blockCool = 0.3;
	block = can; blockW = toward(blockW, block || parryT < 0.3 ? 1 : 0, dt * 11);
	if (block) restT = std::max(restT, 0.1);
}
bool Hero::Guarded(double dmg, const V& from, double push, IFoe* who)
{
	if (!block || from.len2() == 0) return false;
	const V d = flat(from - pk.pos);
	if (d.len() > 0.2 && d.norm().dot(pk.Fwd()) < 0.15) return false; // со спины не закрыться
	game.Sparks(See(0, -0.05, -0.55), UP - pk.Fwd()); hurtT = 9;
	if (push > 9) { stamina = 0; block = guard = false; game.Sfx("clang", -2, 0.6); return false; } // таран не удержать
	if (blockT < 0.26 && who) { parryT = 0; blockCool = 0; stamina = std::min(100.0, stamina + 30); who->Parried(); game.Sfx("clang", 1, 1.35); game.Sfx("hit", -3); game.Slow(0.22, 0.32); game.Stop(0.07); sf.v += 0.9; sp.v += 0.35; game.Noise(pk.pos, 12); return true; }
	stamina -= dmg * (push < 5 ? 1.1 : 1.6); hp = std::max(1.0, hp - dmg * 0.12); restT = 0.8; game.Sfx("clang", -3, 0.85); game.Stop(0.04); sf.v -= 0.9; sp.v -= 0.3; sr.v += Rand(-0.5, 0.5); jolt = 1; joltD = V(Rand(-0.05, 0.05), -0.02, 0.15); pk.vel -= d.norm() * (std::min(push, 3.0) * 0.8);
	if (who) who->Wait(0.35);
	if (stamina <= 0) { stamina = 0; block = guard = false; pk.stun = std::max(pk.stun, 0.5); sr.v += 1.6; game.Toast("Блок пробит"); }
	return true;
}
bool Hero::SpringOff() // прыжок с опорой на открытого заражённого
{
	if (stamina < 8 || stabT < 0.75 || act != Act::None) return false;
	for (IFoe* z : Targets(2.2, 0.6))
	{
		if (z->Opened() <= 0 || z->Brute()) continue;
		springT = 0; stamina -= 8; block = false; z->Hit(16, (pk.Fwd() + DOWN * 0.2).norm(), 9, HitKind::Kick); pk.vel = pk.Fwd() * std::max(5.2, pk.Speed()) + UP * 5.4; pk.LeaveGround(); pk.jumped = true;
		game.Sfx("effort", -4); game.Sfx("thud", -4, 1.1); sy.v -= 1.4; sf.v += 0.6; game.Slow(0.45, 0.35); return true;
	}
	return false;
}
IFoe* Hero::SneakTarget()
{
	if (dead || !pk.grounded || stabT < 0.8 || act != Act::None) return nullptr;
	for (IFoe* z : game.Foes()) { const V d = z->Pos() - pk.pos, h = flat(d).norm(); if (!z->Dead() && z->Unaware() && d.len() < 1.75 && pk.Fwd().dot(h) > 0.5 && z->Facing().dot(h) > 0.1) return z; }
	return nullptr;
}
bool Hero::SneakKill() { IFoe* z = SneakTarget(); if (!z) return false; stab = z; stabT = 0; z->Shock(0.7, 0); game.Sfx("step_cloth", -4, 0.7); return true; }
void Hero::Shown(bool strong) { for (IFoe* z : game.Foes()) if (z->Pos().dist(pk.pos) < 3.6) z->SeeSwing(strong); }
void Hero::Release()
{
	hold = false; if (charge > 0.3 && !dead && kickT < 0.5) return; // заряд дождётся конца пинка
	if (charge > 0.3 && !dead && kickT >= 0.5) { heavy = true; heavyT = atkT = 0; atkDur = 0.68; atkDone = false; atkSide = 1; Grab(); stamina = std::max(0.0, stamina - 24); restT = 0.9; combo = 0; over = true; Shown(true); game.Sfx("swing", -2, 0.75); game.Sfx("effort", -5); sr.v += 0.9; sf.v += 1; } // пинок ещё идёт: тяжёлый не начинать
	charge = 0;
}
void Hero::Grab() { const Q i = camQ.inv(); atkP = i.rot(handP[1] - camP); atkD = i.rot(handQ[1].rot(V(0, 0, 1))); if (atkP.len() > 1.2) { atkP = V(0.29, -0.235, -0.5); atkD = V(-0.08, 0.72, -0.68); } } // удар начинается оттуда, где рука сейчас
void Hero::Attack()
{
	if (dead || frozen || stabT < 0.75 || Busy() || kickT < 0.45 || act != Act::None || stow > 0.3 || Pinned()) return;
	if (atkT < atkDur * 0.72) { atkQueue = 0.45; return; }
	if (stamina < 6) { atkQueue = 0; game.Sfx("effort", -8); return; }
	heavy = false; combo = atkT < atkDur + 0.4 ? (combo + 1) % 3 : 0; over = combo == 2; // третий подряд идёт сверху; heavy снимать только когда лёгкий удар начался
	stamina = std::max(0.0, stamina - 15); restT = 0.75; atkSide = over ? 1 : combo == 0 ? 1 : -atkSide; Grab(); atkT = 0; atkDur = stamina > 0 ? (over ? 0.66 : 0.56) : 0.78; Shown(false); atkDone = false; atkQueue = 0;
	game.Sfx("swing", -6); sr.v += atkSide * 0.55; sp.v -= 0.12; if (Rand(0, 1) < 0.35) game.Sfx("effort", -13);
}
void Hero::Kick()
{
	if (kickT > 0.3 && kickT < 0.62) kickQueue = 0.3;
	if (dead || frozen || act != Act::None || kickT < 0.62 || Busy() || pk.mode == Mode::Slide || pk.mode == Mode::WallRun || stamina < 6) return;
	stamina = std::max(0.0, stamina - 14); restT = 0.75; kickT = kickQueue = 0; kickDone = false; kickAir = !pk.grounded; game.Sfx("swing", -8); game.Sfx("effort", -10); sf.v += 0.9;
}
void Hero::Lure() { if (dead || frozen || throwT < 0.8 || act != Act::None) return; if (game.Throw(See(-0.2, -0.05, -0.4), Cam(0, 0, -13) + UP * 3 + pk.vel * 0.6)) throwT = 0; }

void Hero::Combat(double dt)
{
	for (double* t : {&atkT, &heavyT, &dodgeT, &stabT, &kickT, &throwT, &landT, &hurtT}) *t += dt;
	dodgeCool -= dt; restT -= dt; atkQueue -= dt; kickQueue -= dt; Blocking(dt);
	if (restT <= 0) stamina = std::min(100.0, stamina + 27 * dt);
	if (hp < 35 && hurtT > 5 && !dead) hp = std::min(35.0, hp + 4 * dt);
	if (hold && atkT > atkDur && kickT > 0.5 && stamina > 12 && !dead && !Busy() && act == Act::None) { charge = std::min(1.0, charge + dt * 1.7); restT = std::max(restT, 0.2); }
	if (dead || Busy() || Pinned()) charge = 0;
	if (stab && stabT > 0.42) { if (!stab->Dead()) { stab->Takedown(); sp.v -= 0.8; game.Stop(0.05); } stab = nullptr; }
	if (atkQueue > 0 && atkT > atkDur * 0.72) Attack();
	if (!hold && charge > 0.3 && kickT >= 0.5) Release();
	if (kickQueue > 0 && kickT >= 0.62) Kick();
	if (!atkDone && atkT > atkDur * 0.36) { atkDone = true; if (heavy) Smash(); else Strike(); }
	if (!kickDone && kickT > (kickAir ? 0.08 : 0.17)) { if (KickHit() || kickT > (kickAir ? 0.5 : 0.24)) kickDone = true; else if (kickAir && pk.grounded) kickDone = true; }
}
std::vector<IFoe*> Hero::Targets(double reach, double cone)
{
	const V f = flat(Cam(0, 0, -1)).norm(); std::vector<std::pair<double, IFoe*>> o;
	for (IFoe* z : game.Foes())
	{
		if (z->Dead() || z->Down() || z->Slipping()) continue;
		const V d = z->Pos() - pk.pos, h = flat(d); const double l = h.len();
		if (l > reach || std::abs(d.y) > 1.7 || (l > 0.5 && h.norm().dot(f) < cone) || (l > 0.05 && pk.Look(pk.pos + UP * 1.3, h.norm(), l))) continue;
		o.push_back({l, z});
	}
	std::sort(o.begin(), o.end(), [](const std::pair<double, IFoe*>& a, const std::pair<double, IFoe*>& b) { return a.first < b.first; });
	std::vector<IFoe*> r; for (const auto& q : o) r.push_back(q.second); return r;
}
double Hero::Edge() const { return lerp(0.5, 1, smooth(0, 45, wear)); }
void Hero::Worn(double k) { if (god || wear <= 0) return; const double was = wear; wear = std::max(0.0, wear - k); if (was >= 25 && wear < 25) game.Toast("Труба гнётся. Почини её"); else if (wear <= 0) game.Toast("Труба погнулась и бьёт вполсилы"); }
void Hero::Recoil(double k) { jolt = k; joltD = over ? V(0.03, 0.2, 0.12) : V(atkSide * 0.16, 0.05, 0.13); }
void Hero::Strike()
{
	const std::vector<IFoe*> t = Targets(2.25, 0.55); const V f = Cam(0, 0, -1); const int n = std::min(2, int(t.size()));
	for (int i = 0; i < n; i++)
	{
		const V to = t[i]->Head() - camP; const bool head = (to - f * to.dot(f)).len() < 0.34 && i == 0; const V dir = (pk.Fwd() + pk.Rgt() * (-atkSide * (over ? 0.1 : 0.55)) + UP * (over ? -0.35 : 0.12)).norm();
		t[i]->Hit((head ? 42 : 27) * (over ? 1.35 : 1.0) * (i ? 0.6 : 1.0) * (stamina > 0 ? 1.0 : 0.6) * Edge(), dir, over ? 4.6 : 3.4, head || (over && i == 0) ? HitKind::Head : HitKind::Body);
	}
	if (n > 0) { Worn(0.8); game.Stop(0.075); if (pk.grounded) pk.vel *= 0.8; game.Sfx("hit", 1); sr.v -= atkSide * 0.6; sp.v += 0.28; sf.v -= 0.15; Recoil(0.7); game.Noise(pk.pos, 9); return; }
	const Hit w = pk.Look(camP, f, 1.5);
	if (w) { Worn(0.4); game.Sfx(w.s == Surf::Metal ? "clang" : "thud", -5); game.Sparks(w.p, w.n); sr.v -= atkSide * 0.9; sf.v -= 0.4; Recoil(1); game.Stop(0.05); game.Noise(w.p, w.s == Surf::Metal ? 26 : 15); }
}
void Hero::Smash() // удар с замаха: валит троих, под напряжением бьёт цепью
{
	const std::vector<IFoe*> t = Targets(2.6, 0.3);
	if (t.empty()) { Strike(); return; }
	const V c = t[0]->Pos();
	for (size_t i = 0; i < t.size() && i < 3; i++) t[i]->Hit(78 * Edge(), (pk.Fwd() + UP * 0.3).norm(), 6, HitKind::Heavy);
	Worn(1.6); if (shock || volts > 0) { if (volts > 0 && !--volts) game.Toast("Разряд кончился"); game.Sparks(c + UP * 1.3, UP); game.Zap(c); game.Sfx("clang", -4, 2.2); for (IFoe* z : game.Foes()) if (!z->Dead() && z->Pos().dist(c) < 4.5) z->Shock(1.9, 25); }
	game.Stop(0.13); game.Sfx("hit", 4, 0.8); game.Sfx("thud", 1, 0.7); sr.v -= 1; sp.v += 0.6; sf.v -= 0.4; Recoil(0.9); game.Noise(pk.pos, 15);
}
bool Hero::Stomp()
{
	for (IFoe* z : game.Foes())
	{
		if (z->Dead() || !z->Down() || z->DownFor() < 0.3) continue; // встающего нога тоже достаёт
		bool ok = false;
		for (const V& q : {z->Head(), z->Hips()}) { const V d = q - pk.pos; const double l = flat(d).len(); ok = ok || (l < 1.6 && std::abs(d.y) < 1 && (l < 0.7 || pk.Fwd().dot(flat(d).norm()) > 0.2)); }
		if (ok) { stamina = std::max(0.0, stamina - 10); z->Hit(62, DOWN, 1, HitKind::Stomp); game.Stop(0.09); game.Sfx("hit", 3, 0.75); game.Sfx("thud", 1); sy.v -= 1.6; sp.v -= 0.7; return true; }
	}
	return false;
}
bool Hero::KickHit()
{
	const std::vector<IFoe*> t = Targets(kickAir ? 2.5 : 1.95, 0.5);
	if (t.empty()) return !kickAir && Stomp();
	const double run = std::max(0.0, pk.vel.dot(pk.Fwd())), power = kickAir ? 3 + run : 4.4 + run * 0.6; const bool hard = power > 8.2; // сила в прыжке берётся из разбега
	for (size_t i = 0; i < t.size() && i < (kickAir && hard ? 2u : 1u); i++) t[i]->Hit(kickAir ? 8 + run * 3 : 10 + run * 1.2, (pk.Fwd() + UP * 0.12).norm(), power, HitKind::Kick);
	game.Stop(hard ? 0.09 : 0.045); game.Sfx("hit", hard ? 2 : -2); game.Sfx("thud", hard ? 1 : -4, hard ? 0.8 : 1); sf.v -= hard ? 0.7 : 0.4; sp.v += 0.4;
	if (kickAir) pk.vel = pk.Fwd() * (run * 0.3) + UP * (hard ? 1.4 : 0.4); else pk.vel -= pk.Fwd() * 0.7;
	return true;
}
void Hero::Hurt(double dmg, const V& from, double push, IFoe* who)
{
	const bool aimed = from.len2() > 0;
	if (dead || god || frozen || (aimed && (dodgeT < 0.34 || stabT < 0.6)) || Guarded(dmg, from, push, who)) return;
	charge = 0; combo = 0; if (aimed) { game.Sfx("hit", 0); act = Act::None; atkQueue = kickQueue = 0; }
	hp -= dmg; hurtT = 0; game.Sfx("hurt", -2); game.Flash(dmg);
	if (aimed)
	{
		const V d = flat(pk.pos - from).norm(); const double sd = d.dot(pk.Rgt()); sr.v += sd * 1.6 + (sd >= 0 ? 0.3 : -0.3); sp.v -= 0.8; sy.v -= 0.5; sf.v -= 0.5; flinch = sd >= 0 ? 1 : -1; atkT = std::max(atkT, atkDur); atkDone = true; kickDone = true; game.Stop(0.06); // сорванный замах и пинок не должны попасть следующим шагом
		if (push > 5) { pk.vel = d * push + UP * 2.6; pk.LeaveGround(); sy.v -= 2; } else if (pk.grounded) { pk.vel += d * push; pk.slow = 0.55; }
	}
	if (hp <= 0) { hp = 0; dead = true; game.Died(); }
}

// ------------------------------------------------------------------ события паркура
void Hero::On(const Event& e)
{
	game.ParkourSfx(e); const double loud = Loud(e.s);
	switch (e.k)
	{
	case Ev::Land:
	{
		if ((e.land == Land::Soft || e.land == Land::Hard) && e.drop > 0.25) { landT = 0; landDip = clampd(0.08 + e.vy * 0.022, 0, 0.32); }
		if (e.land == Land::Roll) { rollT = 0; sy.v -= 1.2; }
		else { const double f = clampd(e.vy / 9, 0, 1.6); sy.v -= f * f * 3.4 + f * 0.5; sp.v -= f * f * 1.5; sr.v += Rand(-0.4, 0.4) * f; }
		game.Noise(pk.pos, (3 + e.drop * 3.2) * loud * (e.land == Land::Roll ? 0.6 : e.land == Land::Cushion ? 0.4 : 1));
		if (e.land == Land::Cushion) { game.Dust(pk.pos + UP * 0.4); sy.v -= 1.6; game.Sfx("step_cloth", 2, 0.55); }
		if (e.land == Land::Hard || e.land == Land::Fall || e.land == Land::Cushion)
		{
			fall = e.land == Land::Hard ? 0 : e.land == Land::Fall ? 1 : 2; fallT = 0; charge = 0; if (fall == 1) { game.Sfx("thud", 3, 0.7); game.Sfx("effort", -2, 0.8); }
			for (int s = 0; s < 2; s++) plant[s] = pk.pos + pk.Fwd() * (fall == 0 ? 0.4 : 0.46) + pk.Rgt() * ((s ? 1 : -1) * (fall == 0 ? 0.2 : 0.27)) + UP * 0.05;
		}
		if (e.land == Land::Dead) Hurt(999, V()); else if (e.damage > 0) Hurt(e.damage, V());
		break;
	}
	case Ev::Step: { const double q = clampd(e.speed / 7, 0.1, 1.2); sy.v -= 0.17 * q; sp.v -= 0.045 * q; sr.v += (e.foot ? 0.06 : -0.06) * q; game.Noise(pk.pos, (e.quiet ? 0.8 : lerp(1, 13, std::pow(clampd(e.speed / 6.9, 0, 1), 1.6))) * loud); break; }
	case Ev::Jump: sy.v -= 0.5; sp.v += 0.3; break;
	case Ev::Vault: sr.v -= 1.3; sp.v -= 0.5; game.Noise(pk.pos, 6 * loud); break;
	case Ev::Hop: sp.v -= 0.5; sy.v -= 0.5; break;
	case Ev::Mantle: case Ev::Catch: { const double f = clampd(e.impact / 8, 0.15, 1.2); sy.v -= f * 1.5; sp.v -= f * 0.9; sr.v += 0.5 * f; tired = std::min(1.0, tired + 0.1); game.Noise(pk.pos, 6 * loud); break; }
	case Ev::Grab: sy.v -= 0.6; sp.v -= 0.3; game.Noise(pk.pos, 5); break;
	case Ev::Rung: sy.v -= 0.12; sr.v += e.foot ? 0.1 : -0.1; stamina = std::max(0.0, stamina - 0.6); restT = 0.3; break;
	case Ev::WallKick: sp.v += 0.5; sy.v -= 0.8; stamina = std::max(0.0, stamina - 6); restT = 0.4; game.Noise(pk.pos, 6); break;
	case Ev::Leap: sp.v += 0.4; sy.v -= 1; stamina = std::max(0.0, stamina - 8); restT = 0.5; game.Sfx("effort", -12); game.Noise(pk.pos, 5); break;
	case Ev::Bump: sf.v -= clampd(e.impact * 0.25, 0, 1.6); sp.v -= 0.6; break;
	case Ev::WallJump: sp.v += 0.3; break;
	case Ev::Zip: sy.v -= 1; sp.v -= 0.5; game.Sfx("clang", -8, 0.7); game.Noise(pk.pos, 10); break;
	case Ev::Unzip: sy.v -= 0.4; break;
	case Ev::Corner: turn += e.turn; sy.v -= 0.3; game.Noise(pk.pos, 2); break;
	case Ev::Slide: sy.v -= 0.7; break;
	default: break;
	}
}

// ------------------------------------------------------------------ камера
double Hero::FallLen() const { return FALL_LEN[fall]; }
void Hero::FallAt(double o[6]) const
{
	const double u = fallT / FallLen(); o[0] = u; for (int j = 1; j < 6; j++) o[j] = Curve<6>(FALLS[fall], FALL_N[fall], j, u);
}
void Hero::Frame(double dt, double alpha)
{
	dt = std::min(dt, 0.05); if (dt <= 0) return;
	if (std::abs(turn) > 0.002) { const double q = turn * decay(9, dt); yaw += q; turn -= q; } // поворот за угол карниза
	pk.yaw = yaw; ipos = prev.dist(pk.pos) < 2 ? lerp(prev, pk.pos, alpha) : pk.pos;
	const Mode md = pk.mode; const Kind kd = pk.kind; const V f = pk.Fwd(), r = pk.Rgt(); const double s = pk.Speed(), k = shake, dy = ipos.y - lastY; lastY = ipos.y;
	if (pk.grounded && std::abs(dy) < 0.5) stepY = clampd(stepY - dy, -0.5, 0.5);
	stepY *= std::exp(-13 * dt); const V ac = flat((pk.vel - pvel) / dt); pvel = pk.vel; acc = lerp(acc, ac.limit(25), decay(9, dt));
	sp.to = -acc.dot(f) * 0.0016; sr.to = -acc.dot(r) * 0.0028;
	if (md == Mode::WallRun) sr.to = pk.wallSide * 0.17;
	if (md == Mode::Zip) sr.to = std::sin(pk.modeT * 2.2) * 0.03;
	double e = md == Mode::Slide ? 0.78 : md == Mode::Crouch ? 1.0 : md == Mode::Roll ? 0.8 : 1.62;
	if (kd == Kind::Vault) e = std::max(1.12, pk.moveH + 0.08); else if (kd == Kind::Hop) e = 1.4; else if (kd == Kind::Mantle) e = pk.LastKeys() ? 1.25 : 1.6;
	const bool low = act == Act::Search || act == Act::Take; if (low) e = clampd(actAt.y - ipos.y + 0.6, 0.72, 1.6); else if (act == Act::Sleep) { const double q = smooth(0.05, 0.42, actT / actLen) * (1 - smooth(0.72, 0.98, actT / actLen)); e = lerp(1.62, 0.85, q); sr.to = 0.55 * q; }
	sf.to = low ? 0.14 : 0;
	if (dead) { e = 0.35; sr.to = 0.9; }
	eye += (e - eye) * decay(kd != Kind::None ? 13 : dead ? 5 : 9, dt);
	const double rn = pk.grounded && md == Mode::Run ? clampd(s / 6.9, 0, 1) : md == Mode::WallRun ? 0.8 : 0; runW = lerp(runW, rn, decay(8, dt)); tired = clampd(tired + (rn > 0.9 ? 0.03 : -0.06) * dt, 0, 1); breath += dt * (1.5 + tired * 3.2);
	const double ph = pk.stride * PI_, by = (std::sin(ph * 2 - 0.9) * 0.034 - 0.01) * runW + std::sin(breath) * (0.004 + tired * 0.01), bx = std::sin(ph + 0.35) * 0.024 * runW;
	for (Spring* q : {&sy, &sp, &sr, &sf}) q->Step(dt);
	fallT += dt; double fl[6] = {1, e, 0, 0, 0.95, 0}; if (Falling()) { FallAt(fl); eye = fl[1]; }
	airV = lerp(airV, md == Mode::Air ? smooth(7.5, 12, -pk.vel.y) : 0, decay(8, dt));
	double lk = 0;
	if (pk.hands.on && (kd == Kind::Mantle || kd == Kind::Hop || md == Mode::Hang)) lk = kd != Kind::None && pk.OnLastKey() ? -0.12 : clampd(std::atan2(pk.hands.l.y - (ipos.y + eye), 0.55) * 0.7, -0.5, 0.7);
	if (kd == Kind::Vault) lk = -0.26; else if (md == Mode::Slide) lk = -0.17; else if (md == Mode::Zip) lk = -0.05; else if (md == Mode::Air) lk = pk.vel.y < -3 ? -0.18 : -0.08; else if (md == Mode::Run) lk = -0.06 * runW; else if (md == Mode::Climb) lk = 0.22;
	if (low) lk = clampd(std::atan2(actAt.y - camP.y, std::max(0.3, flat(actAt - camP).len())) + 0.1 - pitch, -1.2, 0.6) * std::sin(std::sqrt(clampd(actT / actLen, 0, 1)) * PI_ * 0.5) * (act == Act::Take ? 0.7 : 1); else if (act == Act::Heal || act == Act::Craft || act == Act::Cell) lk = clampd(-0.34 - pitch, -0.6, 0.3) * smooth(0, 0.2, actT / actLen);
	if (kickT < 0.45) lk -= 0.12 * std::sin(kickT / 0.45 * PI_);
	look = lerp(look, lk, decay(13, dt)); rollT += dt / 0.62; const double tumble = rollT < 1 ? -2 * PI_ * smooth(0, 1, rollT) : 0;
	camP = ipos + UP * std::max(0.3, eye + stepY + (by + sy.x) * k) + r * (bx * k) + f * (0.08 + sf.x * k);
	const double px = clampd(pitch + look * k + sp.x * k + fl[2] * std::max(k, 0.4), -1.5, 1.5) + (k > 0 ? tumble : 0), rz = (sr.x + fl[3] + std::sin(breath * 7) * 0.05 * airV - std::sin(ph) * 0.006 * runW) * k; // кувырок после предела, иначе взгляд за 90°
	const double ln = atkT < atkDur ? Curve<2>(LEAN, 5, 1, atkT / atkDur) * k * (heavy ? 1.5 : 1.0) : 0, lq = decay(25, dt); // камера идёт за ударом
	leanY = lerp(leanY, (over ? 0.012 : 0.05 * atkSide) * ln, lq); leanP = lerp(leanP, (over ? 0.05 : 0.008) * ln, lq); leanR = lerp(leanR, (over ? 0.0 : 0.028 * atkSide) * ln, lq);
	camQ = (Q::axis(UP, yaw + leanY) * Q::axis(V(1, 0, 0), px - leanP) * Q::axis(V(0, 0, 1), rz + leanR)).norm(); fov = lerp(fov, baseFov + airV * 8 * k + clampd(s - 4, 0, 4) * 1.7 * k, decay(4, dt));
	Body(dt);
}

// ------------------------------------------------------------------ тело
void Hero::Body(double dt)
{
	const Mode md = pk.mode; const Kind kd = pk.kind; const V f = pk.Fwd(); const double s = pk.Speed();
	const auto run = [&](const char* n, double v) { const Clip* c = anim.rig->Find(n); anim.Play(n, v / pk.StepLen(v) * 0.5 * (c ? c->len : 1)); };
	if (md == Mode::Crouch) { if (s < 0.3) anim.Play("crouch_idle", 1); else anim.Play("crouch_walk", s / 1.1); }
	else if (md == Mode::Run && s > 0.35) run(std::abs(pk.inp.r) > std::abs(pk.inp.f) ? (pk.inp.r < 0 ? "strafe_left" : "strafe_right") : pk.inp.f < -0.1 ? "walk_back" : s < 2.4 ? "walk" : s < 5.4 ? "run" : "sprint", s);
	else if (md == Mode::Air) anim.Play("jump_air", 1); else anim.Play("idle", 1);
	const bool own = kd != Kind::None || (md != Mode::Run && md != Mode::Crouch && md != Mode::Air) || Falling() || landT < 0.13 || (md == Mode::Air && pk.AirTime() > 0.05) || kickT < 0.5; legs = toward(legs, own ? 1 : 0, dt * (own ? 9 : 6));
	model.q = Q::axis(UP, yaw + PI_); model.p = V(camP.x, ipos.y + stepY, camP.z) - f * (headZ + (md != Mode::Slide ? 0.13 : 0.02));
	double hip = 0.95, tilt = 0;
	if (md == Mode::Slide) { hip = 0.3; tilt = -0.55; } else if (md == Mode::Roll) { hip = 0.45; tilt = 0.5; } else if (md == Mode::Hang) hip = 1;
	if (kd == Kind::Vault) { hip = 0.34; tilt = -0.35; } else if (kd == Kind::Hop) hip = 0.44; else if (kd == Kind::Mantle) hip = 0.5; // ниже, иначе рука не достаёт до кромки
	if (md == Mode::Air && kickT > 0.5) { hip = 0.98; tilt = 0.16 * smooth(0.08, 0.25, pk.modeT) * smooth(0.35, 1.2, pk.clearH); }
	if (landT < 0.2 && md == Mode::Run) hip = 0.95 - landDip * std::sin(landT / 0.2 * PI_);
	if (Falling()) { double q[6]; FallAt(q); tilt = q[5]; hip = tilt > 0 ? std::max(0.14, q[1] - 0.1 - 0.66 * std::cos(tilt)) : q[4]; }
	if (kickT < 0.5) { hip = 0.95; tilt = -0.38 * std::sin(clampd(kickT / 0.5, 0, 1) * PI_); }
	hipH = lerp(hipH, hip, decay(14, dt)); hipTilt = lerp(hipTilt, tilt, decay(14, dt)); lie = lerp(lie, Falling() && fall != 2 ? 1 : 0, decay(16, dt));
	for (int i = 0; i < 2; i++)
	{
		const Target t = Foot(i); const V d = t.dir.norm();
		foot[i] = legs < 0.05 || foot[i].dist(t.p) > 2.5 ? t.p : lerp(foot[i] + pk.vel * dt, t.p, decay(t.rate, dt));
		footDir[i] = footDir[i].dot(d) > -0.95 ? slerpDir(footDir[i], d, decay(16, dt)) : d;
	}
	Hands(dt); anim.Tick(dt, pose); Solve(dt);
}
Hero::Target Hero::Foot(int idx) const
{
	const double side = idx ? 1 : -1; const bool R = idx != 0; const V f = pk.Fwd(), r = pk.Rgt(), toe = f + DOWN * 0.45; const auto at = [&](double x, double y, double z) { return ipos + r * x + f * z + UP * y; }; const Mode md = pk.mode; const Kind kd = pk.kind; const double cyc = fposmod1((pk.stride + (R ? 0 : 1)) * 0.5) * 2 * PI_;
	if (kickT < 0.5)
	{
		const double u = kickT / 0.5, ext = smooth(0.08, 0.36, u) * (1 - smooth(0.55, 1, u)), h = clampd(1.14 + pitch * 0.8, 0.45, 1.4);
		if (kickAir) return {at(side * 0.13, lerp(0.5, h, ext), lerp(0.3, 1, ext)), 34, f * 0.5 + UP * 0.9};
		if (R) return {at(0.08, lerp(0.55 * std::sin(u * PI_) + 0.1, h, ext), lerp(0.15, 1.04, ext)), 34, f * 0.3 + UP * 0.95};
		return {at(-0.12, 0.09, -0.12), 30, toe};
	}
	if (Falling())
	{
		const double u = fallT / FallLen();
		if (fall == 0) return {at(side * 0.15, R ? 0.13 : 0.09, R ? -0.34 * (1 - smooth(0.55, 0.95, u)) : 0.12), 26, toe};
		if (fall == 2) { const double o = 1 - smooth(0.55, 0.85, u); return {at(side * 0.16, 0.09 + 0.34 * o + side * 0.05 * o, 0.1 + 0.72 * o), 18, f + UP * (0.9 * o - 0.3)}; }
		const double low = 1 - smooth(0.48, 0.62, u), knee = 1 - smooth(0.72, 0.95, u);
		if (R) return {at(0.15, 0.1 + 0.1 * std::sin(clampd((u - 0.46) / 0.16, 0, 1) * PI_), lerp(0.16, -0.95, low)), 20, low < 0.5 ? toe : f * -0.4 + DOWN};
		return {at(-0.17, 0.11, lerp(-0.42 * knee, -1.02, low)), 20, knee < 0.3 ? toe : f * -0.2 + DOWN};
	}
	if (kd == Kind::Vault || kd == Kind::Hop)
	{
		const double arc = std::sin(pk.MoveShare() * PI_);
		if (kd == Kind::Vault) return {See(side * 0.13 + 0.2 * arc, -0.72 + arc * 0.3, -0.6 - (R ? 0.12 * arc : 0)), 20, f + UP * (arc * 0.7 - 0.3)};
		return {at(side * 0.12, R ? 0.12 + 0.42 * arc : 0.1, R ? 0.5 : -0.15), 20, toe};
	}
	if (kd == Kind::Mantle)
	{
		if (pk.LastKeys()) return {R ? at(0.16, 0.42, 0.42) : at(-0.12, -0.15, 0.05), 16, toe};
		return {at(side * 0.14, 0.42 + std::sin(pk.modeT * 11 + (R ? 0 : PI_)) * 0.17, 0.3), 20, f * 0.3 + UP};
	}
	switch (md)
	{
	case Mode::Hang: return {at(side * 0.11, 0.1, 0.12 + std::sin(pk.modeT * 2.3 + side * 0.4) * 0.07 * std::exp(-pk.modeT * 0.3)), 10, f + DOWN * 1.2};
	case Mode::Climb: { const double fr = fposmod1(pk.stride * 0.5 + (R ? 0 : 0.5)); return {at(side * 0.12, 0.34 + (smooth(0.5, 1, fr) - fr) * 0.6, 0.3), 24, f * 0.7 + UP * 0.35}; }
	case Mode::WallRun: { const double z = std::cos(cyc) * 0.5, off = std::max(0.0, -std::sin(cyc)) * 0.2; const Hit wh = pk.Look(ipos + pk.wallDir * (0.18 + z) + UP * 0.28, -pk.wallN, 1.0); const V on = wh ? wh.p + pk.wallN * 0.02 : ipos + pk.wallDir * (0.18 + z) - pk.wallN * 0.38; return {on + UP * (off * 0.9), 26, -pk.wallN + pk.wallDir * 0.35}; }
	case Mode::Slide: return R ? Target{at(0.13, 0.4, 1.02), 14, f * 0.6 + UP} : Target{at(-0.16, 0.2, 0.74), 14, f + UP * 0.5};
	case Mode::Roll: return {See(side * 0.14, -0.42, -0.45), 18, Cam(0, 0, -1)};
	case Mode::Zip: return {at(side * 0.1, 0.16 + side * 0.03, -0.12 - clampd(pk.zipV * 0.035, 0, 0.45) + std::sin(pk.modeT * 2.6 + side) * 0.04), 9, f * 0.4 + DOWN};
	case Mode::Air: // толчок назад, оба колена подбираются, обе ступни вытягиваются навстречу земле
	{
		const double push = pk.jumped ? 1 - smooth(0.05, 0.2, pk.modeT) : 0, reach = (1 - smooth(0.3, 1.15, pk.clearH)) * smooth(0.6, 2.6, -pk.vel.y), pedal = std::sin(pk.modeT * 9 + (R ? 0 : PI_)) * airV * (1 - reach);
		double y = lerp(0.5, 0.1, push), z = lerp(0.06, -0.3, push), gap = side * 0.035 * (1 - reach) + std::sin(pk.modeT * 3 + side * 1.3) * 0.03 * smooth(0.6, 1.2, pk.modeT); gap += pedal * 0.07; z += pedal * 0.24;
		y = lerp(y, 0.07, reach) + gap; z = lerp(z, 0.24, reach) - gap; const Hit face = pk.Look(ipos + UP * 0.25, f, 0.55); if (face && std::abs(face.n.y) < 0.35) z = std::min(z, face.d - 0.17); return {at(side * 0.12, y, z), lerp(17, 24, std::max(push, reach)), f + UP * lerp(lerp(-0.75, -1.3, push), 0.12, reach)};
	}
	default: break;
	}
	if (landT < 0.2) return {at(side * 0.12, 0.09, 0.2 - landT * std::min(pk.Speed(), 5.0) * 0.6), 30, toe};
	return {at(side * 0.11, 0.09, 0), 24, toe};
}
void Hero::Hands(double dt)
{
	jolt = std::max(0.0, jolt - dt * 5.5); const bool both = act != Act::None && act != Act::Take; if (act == Act::None) held = -1;
	stow = toward(stow, both ? 1 : 0, dt * 5); const double tuck = std::sin(stow * PI_), au = clampd(actT / actLen, 0, 1); // труба уходит за пояс и возвращается: рука ныряет вниз
	const Mode md = pk.mode; const qd::Hands& h = pk.hands; const V f = pk.Fwd(), cx = Cam(1, 0, 0); const bool room = stow < 0.5 && pk.kind == Kind::None && md != Mode::Hang && md != Mode::Roll && md != Mode::Zip && md != Mode::Climb && !(h.wallOn && h.side > 0);
	const bool fight = atkT < atkDur || charge > 0.05 || blockW > 0.02; freeT = room ? std::max(freeT + dt, fight ? 0.55 : 0.0) : 0; const bool armed = room && freeT > 0.3; const double draw = 1 - smooth(0.3, 0.55, freeT); // между уступами труба за поясом, потом рука достаёт её снизу
	for (int i = 0; i < 2; i++)
	{
		const double side = i ? 1 : -1, ph = std::sin(pk.stride * PI_ + (i ? 0 : PI_)), air = md == Mode::Air ? 1 : 0, up = clampd(-pk.vel.y / 9, 0, 1) * air, fu = Falling() ? fallT / FallLen() : 0;
		V t = See(side * (0.27 - 0.12 * runW * ph + air * 0.09), -0.4 + runW * (0.09 + ph * 0.1 - 0.03 * ph * ph) + up * 0.12 + air * 0.13, -0.33 - runW * (0.02 + ph * 0.15) - air * 0.1); // локти согнуты, кулаки ходят от бедра к груди
		V fing = Cam(-side * (0.4 + 0.25 * runW * std::max(ph, 0.0)), 0.35 + 0.55 * runW * ph, -1), thumb = Cam(-side * 0.35, 1, 0.2); double rate = 19; bool grip = false, own = false;
		if (act != Act::None && !Falling()) grip = Busying(i, au, t, fing, thumb, rate);
		else if (Falling() && fall != 2 && fu > 0.1 && fu < (fall == 0 ? 0.5 : 0.66 + side * 0.07)) { t = plant[i]; fing = f + UP * 0.1 - cx * (side * 0.25); thumb = cx * -side + UP * 0.15; rate = 32; grip = true; }
		else if (Falling() && fall != 2 && fu <= 0.1) { t = See(side * 0.2, -0.26, -0.5); fing = Cam(0, 0.8, -0.6); rate = 26; }
		else if (Falling() && fall == 2 && fallT < 0.7) { t = See(side * 0.5, -0.12 + 0.05 * std::sin(fallT * 9), -0.42); fing = Cam(side * 0.3, 0.8, -0.6); }
		else if (md == Mode::Air && pk.Aiming()) // тянется к краю выше
		{
			V ax(-pk.AimN().z, 0, pk.AimN().x); if (ax.dot(cx) < 0) ax = -ax; const V a = pk.AimEdge() + ax * (side * 0.2); t = lerp(t, See(side * 0.2, 0.34, -0.5), smooth(0.02, 0.2, pk.modeT)); if (a.dist(camP) < 0.95) t = a; fing = Cam(0, 1, -0.35); rate = 22;
		}
		else if (airV > 0.05 && md == Mode::Air) { own = true; const double a = pk.modeT * 10 + side * 0.9; t = lerp(t, See(side * (0.44 + 0.1 * std::cos(a)), 0.02 + 0.2 * std::sin(a * side), -0.42 + 0.12 * std::cos(a)), airV); fing = Cam(side * 0.3, 0.7, -0.7); } // руки ловят равновесие
		else if (h.on)
		{
			t = (i ? h.r : h.l) + h.n * 0.02 + DOWN * 0.02;
			if (t.dist(camP) < 1.25 || ((pk.kind == Kind::Mantle || pk.kind == Kind::Hop || pk.kind == Kind::Vault) && !pk.OnLastKey())) { fing = -h.n + UP * 0.55; thumb = cross(h.n, UP) * side; rate = 28; grip = true; t += h.n * 0.05 + UP * 0.015; } else { t = See(side * 0.2, 0.1, -0.5); fing = Cam(0, 1, -0.4); }
		}
		else if (h.wallOn && (h.side > 0) == (i == 1)) { t = h.wall + h.n * 0.05 - UP * 0.1; fing = UP + pk.wallDir * 0.5; thumb = pk.wallDir + UP * 0.01; rate = 26; grip = true; }
		else if (md == Mode::Slide && !i) t = See(-0.42, -0.4, -0.35);
		else if (md == Mode::Air && pk.jumped && pk.modeT < 0.42 && !i) t += Cam(-0.05, 0.2, -0.06) * std::sin(pk.modeT / 0.42 * PI_);
		else if (stabT < 0.75) { own = true; const double q = std::sin(clampd(stabT / 0.75, 0, 1) * PI_); t = See(side * lerp(0.3, 0.09, q), lerp(-0.4, 0.02, q), lerp(-0.3, -0.62, q)); fing = Cam(-side * 0.7, 0.4, -0.7); rate = 26; }
		else if (rollT < 1) t = lerp(t, See(side * 0.12, -0.16, -0.3), std::sin(rollT * PI_));
		else if (!i && throwT < 0.45) { t = See(-0.15, 0.05 - 0.25 * throwT / 0.45, -0.3 - 0.35 * std::sin(throwT / 0.45 * PI_)); rate = 30; }
		else if (springT < 0.4) { own = true; t = lerp(t, See(side * 0.19, -0.42, -0.55), std::sin(springT / 0.4 * PI_)); fing = Cam(-side * 0.15, -0.1, -1); rate = 34; }
		else if (!i && blockW > 0.02) { const double q = std::sin(clampd(parryT / 0.3, 0, 1) * PI_); t = lerp(t, See(-0.27, 0, -0.42 - 0.17 * q) + camQ.rot(joltD) * jolt, blockW); fing = Cam(0.55, 0.65, -0.5); thumb = Cam(1, 0.1, 0.1); rate = 30; } // свободная рука держит дальний конец трубы
		else if (!i && (atkT < atkDur || charge > 0.05)) // свободная рука: в ударе сверху подхватывает трубу к удару, в боковом держит равновесие
		{
			const double au2 = atkT / atkDur, q = over && charge <= 0.05 ? smooth(0.24, 0.36, au2) * (1 - smooth(0.6, 0.8, au2)) : 0; t = See(-0.27, -0.27 + 0.05 * std::sin(atkT * 9), -0.42); if (q > 0) { const V along = handQ[1].rot(V(0, 0, 1)); t = lerp(t, handP[1] - along * 0.105, q); thumb = lerp(thumb, along, q); fing = lerp(fing, Cam(0.75, 0.25, -0.5), q); rate = 45; }
		}
		if (i && armed && !grip)
		{
			const double sw = std::sin(breath) * 0.006; t = own ? t + Cam(0.12, 0, -0.08) : lerp(See(0.29 + air * 0.04, -0.235 + sw + up * 0.08 + air * 0.03, -0.5), t + Cam(0.01, 0.05, -0.05), runW); V w = lerp(Cam(-0.08, 0.72 + sw * 2, -0.68), Cam(-0.06 - 0.12 * ph, 0.78 + 0.1 * ph, -0.6 + 0.25 * ph), runW);
			if (charge > 0.05) { const double q = smooth(0, 0.5, charge); t = See(lerp(0.29, 0.31, q), lerp(-0.235, 0.11, q), lerp(-0.48, -0.36, q)) + Cam(std::sin(breath * 31), std::cos(breath * 37), 0) * (0.003 * charge); w = Cam(lerp(-0.1, 0.25, q), 0.8, lerp(-0.6, 0.5, q)); rate = 13; }
			if (blockW > 0.02 && springT > 0.4) { const double q = std::sin(clampd(parryT / 0.3, 0, 1) * PI_); t = lerp(t, See(0.24, -0.1 + 0.03 * std::sin(breath * 2), -0.4 - 0.2 * q), blockW); w = lerp(w, Cam(-1, 0.24 + 0.1 * q, -0.08), blockW); rate = 30; }
			if (atkT < atkDur)
			{
				const double u = atkT / atkDur; V p, d; SwingAt(over ? OVER : atkSide < 0 ? BACK : SWING, u, atkP, atkD, p, d);
				if (pitch < -0.45) { p.y += 0.12 * std::sin(u * 2 * PI_); d.y -= 0.3 * std::sin(u * PI_); }
				t = See(p.x, p.y, p.z); w = camQ.rot(d); rate = 60;
			}
			if (jolt > 0) { t += camQ.rot(joltD) * jolt; w = (w + camQ.rot(joltD) * (jolt * 2.2)).norm(); }
			if (draw > 0) { t += Cam(0.05, -0.34, 0.12) * draw; rate = std::max(rate, 26.0); } thumb = w; fing = (t - See(0.4, -0.56, -0.02)).slide(w.norm()); if (fing.len2() < 1e-3) fing = Cam(-0.75, 0.1, -0.65).slide(w.norm()); // запястье продолжает предплечье
		}
		if (i && tuck > 0.02 && !(both && stow >= 1)) { t += Cam(0.06, -0.42, 0.12) * tuck; rate = std::max(rate, 30.0); }
		if (hurtT < 0.42 && !grip) { const double q = std::sin(clampd(hurtT / 0.42, 0, 1) * PI_); t += Cam(flinch * 0.12, i ? -0.08 : 0.16, 0.06) * q; rate = std::max(rate, 30.0); if (!i) fing = lerp(fing, Cam(0.5, 0.8, -0.3), q); } // руки сбивает в сторону удара
		if (!grip) { const V loc = camQ.inv().rot(t - camP); const double ext = -loc.z; if (ext > 0.05) { const Hit wall = pk.Look(camP, Cam(0, 0, -1), ext + 0.04); if (wall && std::abs(wall.n.y) < 0.35 && wall.d < ext) t = camP + camQ.rot(V(loc.x, loc.y, -(wall.d - 0.03))); } } // кисть не за плоскость стены
		if (handP[i].dist(t) > 3) handP[i] = t;
		if (!grip) handP[i] += pk.vel * dt;
		handP[i] = lerp(handP[i], t, decay(rate, dt)); handQ[i] = slerp(handQ[i], HandBasis(fing, thumb), decay(rate, dt));
	}
	pipeShown = armed; const V bx = handQ[1].rot(V(1, 0, 0)), by = handQ[1].rot(V(0, 1, 0)), bz = handQ[1].rot(V(0, 0, 1)); pipe.q = Q::basis(bx, bz, cross(bx, bz)); pipe.p = handP[1] + by * 0.086 - bx * 0.031; // труба лежит в кулаке вдоль большого пальца
	const int hs = act == Act::Heal || act == Act::Cell ? 1 : 0; heldX.q = handQ[hs]; heldX.p = handP[hs] + handQ[hs].rot(V(hs ? -0.035 : 0.035, 0.095, 0.02));
}
bool Hero::Busying(int i, double u, V& t, V& fing, V& thumb, double& rate) // руки заняты делом: достать, перебрать, перевязать, собрать
{
	const double side = i ? 1 : -1, w = actT; const V to = actAt - camP, at = camP + to.limit(0.66), f = pk.Fwd(), r = pk.Rgt(); rate = 20;
	switch (act)
	{
	case Act::Take: // левая рука тянется, берёт и прячет в карман
	{
		if (i) return false;
		const double go = smooth(0, 0.4, u), back = smooth(0.48, 0.9, u); t = lerp(lerp(See(-0.24, -0.3, -0.36), at, go), See(-0.2, -0.5, -0.12), back); fing = lerp(f + DOWN * 0.7, Cam(0.3, -0.3, -0.7), back); thumb = r + UP * 0.4; rate = 26; return true;
	}
	case Act::Search: // сначала крышка или пола куртки, потом перебирает содержимое обеими руками
	{
		const double open = 1 - smooth(0.2, 0.32, u), out = smooth(0.88, 1, u), a = w * 7.4 + side * 1.1; const V lift = at + r * (side * 0.17) - f * 0.03 + UP * (0.03 + 0.17 * smooth(0.06, 0.24, u)), dig = at + r * (side * 0.1 + 0.075 * std::sin(a)) + UP * (-0.02 + 0.05 * std::sin(a * 1.37 + side)) + f * (0.05 + 0.05 * std::cos(a * 0.9));
		t = lerp(lerp(dig, lift, open), See(side * 0.2, -0.42, -0.3), out); fing = lerp(f + DOWN * (0.75 + 0.25 * std::sin(a)) - r * (side * 0.25), f + UP * 0.35, open); thumb = lerp(r * -side + UP * 0.6, UP + r * -side, open); rate = 24; return true;
	}
	case Act::Heal: // левое предплечье перед собой, правая обматывает бинтом
	{
		const double in = smooth(0, 0.16, u) * (1 - smooth(0.88, 1, u)), a = smooth(0.14, 0.86, u) * 2 * PI_ * 3.5;
		t = i ? See(-0.06 + 0.07 * u, -0.165 + 0.085 * std::sin(a), -0.4 + 0.085 * std::cos(a)) : See(0.09, -0.17 + 0.012 * std::sin(a), -0.4); t = lerp(See(side * 0.26, -0.5, -0.3), t, in); fing = i ? Cam(-0.65, 0.15 * std::cos(a), -0.75) : Cam(1, 0.12, -0.2); thumb = i ? Cam(0.1, 1, 0.2) : Cam(0.1, 1, 0.25); return true;
	}
	case Act::Craft: // левая держит, правая прикручивает
	{
		const double in = smooth(0, 0.14, u) * (1 - smooth(0.9, 1, u)), a = w * 9; t = See(side * 0.085 + (i ? 0.02 * std::sin(a) : 0), -0.18 + (i ? 0.028 * std::cos(a) : 0.008 * std::sin(a)), -0.41 + (i ? 0.02 * std::sin(a * 0.5) : 0)); t = lerp(See(side * 0.26, -0.5, -0.3), t, in);
		fing = i ? Cam(-0.75, 0.25 * std::sin(a), -0.6) : Cam(0.75, 0.1, -0.6); thumb = i ? Cam(0.35 * std::cos(a), 1, 0.35 * std::sin(a)) : Cam(0, 1, 0.1); return true;
	}
	case Act::Cell: // фонарь в левой, батарейка входит в него справа
	{
		const double in = smooth(0, 0.16, u) * (1 - smooth(0.9, 1, u)), push = smooth(0.3, 0.55, u) * (1 - smooth(0.72, 0.85, u)); t = i ? See(0.2 - 0.12 * push, -0.17, -0.42) : See(-0.1, -0.165 + 0.01 * push, -0.42); t = lerp(See(side * 0.26, -0.5, -0.3), t, in); fing = Cam(-side * 0.85, 0.1, -0.5); thumb = Cam(0, 1, 0.15); return true;
	}
	default: t = See(side * 0.2, -0.5, -0.25); return false;
	}
}
void Hero::Solve(double dt) // анимация, поверх неё руки и ноги доводятся до реальных опор
{
	const X inv = model.inv(); const V ce = inv.at(camP); headZ = pose.g[HEAD].p.z; const V right(1, 0, 0);
	const double over2 = pk.mode == Mode::Crouch || stabT < 0.75 || act == Act::Search || act == Act::Take || act == Act::Sleep ? std::max(0.0, pose.g[HEAD].p.y - ce.y + 0.09) : 0; drop = lerp(drop, std::min(over2, 0.7), decay(16, dt));
	const int TH[2] = {THIGH_L, THIGH_R}, SH[2] = {SHIN_L, SHIN_R}, FT[2] = {FOOT_L, FOOT_R}, TO[2] = {TOE_L, TOE_R}, UA[2] = {UARM_L, UARM_R}, FA[2] = {FARM_L, FARM_R}, HA[2] = {HAND_L, HAND_R};
	if (drop > 0.01) // присед: таз вниз, стопы на земле, колени сгибаются сами
	{
		const X keep[2] = {pose.g[FOOT_L], pose.g[FOOT_R]}; X hq = pose.g[HIPS]; hq.p.y -= drop; pose.Set(HIPS, hq);
		for (int i = 0; i < 2; i++) { pose.Ik(TH[i], SH[i], FT[i], keep[i].p, V(i ? -0.2 : 0.2, 0.25, 1), 1, false); X g = pose.g[FT[i]]; g.q = keep[i].q; pose.Set(FT[i], g); }
	}
	if (legs > 0.01)
	{
		X h = pose.g[HIPS]; h.p = lerp(h.p, V(0, hipH, -0.6 * std::sin(std::max(hipTilt, 0.0)) * lie), legs); h.q = (Q::axis(right, hipTilt * legs) * h.q).norm(); pose.Set(HIPS, h); pose.Turn(CHEST, Q::axis(right, -hipTilt * 0.8 * legs * (1 - lie)));
		for (int i = 0; i < 2; i++) { pose.Ik(TH[i], SH[i], FT[i], inv.at(foot[i]), V(i ? -0.12 : 0.12, 0.25, 1), legs, false); pose.Aim(FT[i], pose.g[TO[i]].p - pose.g[FT[i]].p, inv.q.rot(footDir[i]), legs); }
	}
	for (int i = 0; i < 2; i++)
	{
		const double s = i ? 1 : -1; const V t = inv.at(handP[i]); X ua = pose.g[UA[i]]; const double hi = smooth(-0.25, 0.1, t.y - ua.p.y); ua.p += V(-s * 0.09, -0.16, -0.1) * hi; // руки над головой: плечи уходят вниз и в стороны
		if (pk.mode == Mode::Zip) ua.p = V(ce.x - s * 0.36, ce.y - 0.42, ce.z + 0.02); else if (ua.p.y > ce.y - 0.2) ua.p = V(ce.x - s * 0.21, ce.y - 0.2, std::min(ua.p.z, ce.z - 0.04)); // плечи никогда не выше глаз
		pose.Set(UA[i], ua); pose.Ik(UA[i], FA[i], HA[i], t, V(-s * (0.75 + hi * 0.5), -1, -0.35), 1, true); X g = pose.g[HA[i]]; g.q = (inv.q * handQ[i]).norm(); pose.Set(HA[i], g);
	}
}
}
