// Паркур. Скорость не обрывается: каждый приём начинается с текущей скорости и отдаёт её дальше. Перенос parkour.gd.
#include "Parkour.h"
namespace qd
{
void Parkour::Reset(const V& p, double y)
{
	pos = p; vel = V(); yaw = y; Set(Mode::Air); grounded = false; stun = 0; slow = 1; kind = Kind::None; keys.clear(); hands = Hands(); peakY = p.y; grip = nullptr;
	aim = Aim(); shim = 0; pressAt = lastGround = jumpAt = crouchAt = -9; noGround = 0; lastWallOn = false; grabBlock = 0; events.clear();
}

void Parkour::Tick(double dt)
{
	time += dt; modeT += dt;
	if (inp.jump_p) { jumpAt = time; pressAt = time; }
	if (inp.crouch_p) crouchAt = time;
	stun = std::max(0.0, stun - dt); slow = toward(slow, 1, dt * 1.6);
	wish = (Fwd() * inp.f + Rgt() * inp.r).limit(1);
	switch (mode)
	{
	case Mode::Traverse: Traverse(dt); break;
	case Mode::Hang: Hang(dt); break;
	case Mode::WallRun: WallRunTick(dt); break;
	case Mode::Zip: ZipTick(dt); break;
	case Mode::Climb: Climb(dt); break;
	default: if (grounded) Ground(dt); else Air(dt);
	}
	inp.jump_p = inp.crouch_p = false;
}

// ---------------------------------------------------------------- запросы к миру
std::vector<Hit> Parkour::RayAll(const V& o, const V& d, double len) const
{
	std::vector<Hit> out; double used = 0;
	for (int i = 0; i < 12; i++)
	{
		const Hit h = Ray(o + d * used, d, len - used);
		if (!h) break;
		out.push_back(h); used += h.d + 0.02;
		if (used >= len) break;
	}
	return out;
}

bool Parkour::Fits(const V& p, double low, double high, double r) const
{
	const double h = std::max(high - low, r * 2);
	return !world.Overlap(p + UP * (low + h * 0.5), r, h);
}

bool Parkour::Room(const V& edge, const V& n) const // можно ли встать за кромкой
{
	if (!Fits(edge - n * (RADIUS + 0.12))) return false;
	for (double h : {0.5, 1.2}) if (Ray(edge + n * 0.2 + UP * h, -n, RADIUS + 0.45)) return false;
	return true;
}

Hit Parkour::Probe(double down) const
{
	Hit best; const double up = STEP + 0.06, q = RADIUS * 0.62;
	const double o[5][2] = {{0, 0}, {q, 0}, {-q, 0}, {0, q}, {0, -q}};
	for (const auto& c : o)
	{
		const Hit h = Ray(pos + V(c[0], up, c[1]), DOWN, up + down);
		if (h && h.n.y > 0.62 && (!best || h.p.y > best.p.y)) best = h;
	}
	return best;
}

void Parkour::SlideMove(V motion)
{
	const double h = (Low() ? 1.05 : HEIGHT) - STEP; const V off = UP * (STEP + h * 0.5); V at = pos;
	for (int i = 0; i < 4; i++)
	{
		const Sweep c = world.Move(at + off, RADIUS, h, motion);
		at += c.moved;
		if (!c.ok) break;
		V n = c.n;
		if (grounded || std::abs(n.y) < 0.3) n = flat(n).norm();
		if (n.len2() == 0) break;
		const double into = vel.dot(n);
		if (into < 0)
		{
			if (into < -3.5 && std::abs(n.y) < 0.4) Emit(Ev::Bump, surface, -into);
			vel -= n * into;
		}
		motion = c.rest.slide(n);
		if (motion.len2() < 1e-8) break;
	}
	pos = V(at.x, grounded ? pos.y : at.y, at.z);
}

// ---------------------------------------------------------------- земля
void Parkour::Ground(double dt)
{
	V v = flat(vel); const double sp = v.len(); bool early = false; const bool low = Low();
	if (time - crouchAt < 0.12 && !low)
	{
		if (sp > 4.2) { Set(Mode::Slide); Event e; e.k = Ev::Slide; e.speed = sp; e.s = surface; Emit(e); v *= (sp + 0.5) / sp; }
		else Set(Mode::Crouch);
	}
	if (mode == Mode::Roll && modeT > 0.62) Set(CanStand() && !inp.crouch ? Mode::Run : Mode::Crouch);
	if (mode == Mode::Slide && (sp < 2.1 || (!inp.crouch && modeT > 0.25))) Set(Mode::Crouch);
	if (mode == Mode::Crouch && !inp.crouch && CanStand()) Set(Mode::Run);
	if (!Low() && mode != Mode::Run) Set(Mode::Run);

	const bool able = mode != Mode::Crouch && stun <= 0;
	if (able && inp.f > 0.3 && TryClimb(inp.jump ? 0.95 : 0.62)) return;
	if (able && (WantsJump() || inp.jump) && wish.dot(Fwd()) > 0.3)
	{
		if (TryLedge(0.36, MANTLE_MAX, (0.42 + sp * 0.17) * tune.grab)) return;
		if (inp.jump && !WantsJump() && CanStand())
		{
			if (TryLedge(MANTLE_MAX, 3.02, 0.3 + sp * 0.06, true)) { Jump(v); return; }
			const Hit w = Ray(pos + UP * 0.7, Fwd(), RADIUS + 0.35); // карниз выше вытянутой руки: прыжок и шаг по стене
			if (w && std::abs(w.n.y) < 0.2 && w.n.dot(Fwd()) < -0.7 && Above(V(w.p.x, pos.y, w.p.z), flat(w.n).norm(), 3.0, 3.75)) { Jump(v); return; }
		}
		if (WantsJump() && sp > 2 && LedgeAhead((0.42 + sp * 0.5) * tune.grab)) { jumpAt = time; early = true; } // нажато чуть рано: добегаем
	}
	if (inp.jump_p && TryZip(1.8)) return;
	if (!early && WantsJump() && stun <= 0 && CanStand()) { Jump(v); return; }

	if (mode == Mode::Slide)
	{
		v += flat(groundN) * (17.0 * groundN.y * dt);
		const double s = v.len();
		if (s > 0.01) v *= std::max(0.0, s - 4.6 * dt) / s;
		if (v.len() > 0.1) v += wish.slide(v.norm()) * (5.0 * dt);
	}
	else
	{
		double top = mode == Mode::Crouch ? CROUCH : mode == Mode::Roll ? std::max(3.6, sp) : inp.walk ? WALK : inp.sprint && inp.f > 0.3 ? SPRINT : JOG;
		if (mode == Mode::Run) top *= tune.speed;
		if (inp.f < -0.1) top = std::min(top, 2.6);
		if (stun > 0) top = std::min(top, 1.2);
		const double rise = sp > 0.5 ? -(v.x * groundN.x + v.z * groundN.z) / sp / groundN.y : 0;
		top *= clampd(1 - rise * 0.45, 0.6, 1.12) * slow;
		const V dv = wish * top - v, dir = sp > 0.3 ? v.norm() : wish.norm(); const double along = dv.dot(dir); const V side = dv - dir * along;
		const double k = clampd(sp / (SPRINT * tune.speed), 0, 1), acc = along > 0 ? lerp(ACCEL_LOW, ACCEL_HIGH, std::sqrt(k)) * tune.accel : BRAKE * tune.grip;
		v += dir * clampd(along, -acc * dt, acc * dt);
		const double sl = side.len(), g = GRIP * tune.grip * dt;
		if (sl > 1e-4)
		{
			v += side * std::min(1.0, g / sl);
			const double s = v.len();
			if (s > 0.1) v *= std::max(0.0, s - std::min(sl, g) * 0.22 * k) / s;
		}
	}
	vel = flat(v);
	SlideMove(vel * dt);
	const Hit g = Probe(STEP + 0.06);
	if (g && time > noGround) { pos.y = g.p.y; groundN = g.n; surface = g.s; lastGround = time; peakY = pos.y; }
	else { grounded = false; jumped = false; peakY = pos.y; Set(Mode::Air); }
	const double s2 = Speed();
	if (s2 > 0.4 && mode != Mode::Slide && mode != Mode::Roll)
	{
		const int before = int(std::floor(stride)); stride += s2 * dt / StepLen(s2);
		if (int(std::floor(stride)) != before) { Event e; e.k = Ev::Step; e.s = surface; e.speed = s2; e.foot = before & 1; e.quiet = mode == Mode::Crouch; Emit(e); }
	}
}

void Parkour::Jump(const V& v)
{
	const double sp = v.len();
	vel = V(v.x, (JUMP + std::min(0.25, sp * 0.03)) * std::sqrt(tune.jump), v.z);
	if (sp < 2) vel += wish * 1.6;
	LeaveGround(); jumped = true; Event e; e.k = Ev::Jump; e.speed = sp; e.s = surface; Emit(e);
}

void Parkour::LeaveGround() { aim = Aim(); grounded = jumped = kicked = false; Set(Mode::Air); jumpAt = lastGround = -9; noGround = time + 0.12; peakY = pos.y; }

// ---------------------------------------------------------------- воздух
void Parkour::Air(double dt)
{
	if (WantsJump() && time - lastGround < COYOTE) { Jump(flat(vel)); return; }
	mode = Mode::Air;
	V v = flat(vel); const double before = v.len();
	v = (v + wish * (AIR_ACCEL * tune.air * dt)).limit(std::max(before, 3.2));
	const double vy = vel.y; vel = V(v.x, std::max(-32.0, vy - (vy > 0 ? G_UP : G_DOWN * tune.grav) * dt), v.z);
	const Hit dn = Ray(pos + UP * 0.3, DOWN, 4); clearH = dn ? dn.d - 0.3 : 9;
	if (time > grabBlock && !inp.crouch && TryZip(0.75)) return;
	const bool want = inp.jump || time - pressAt < 0.32; // хват по пробелу: нажать у края или держать
	if (aim.on && AimTick(dt, want)) return;
	if (!aim.on && (inp.f > 0.1 || inp.jump) && time > grabBlock && !inp.crouch)
	{
		if (want && TryClimb(0.8 * tune.grab)) return;
		if (TryLedge(0.25, want ? REACH : 1.15, (0.5 + before * 0.05) * tune.grab)) return;
		if (want && Catch()) return;
		if (inp.jump && !kicked && vel.y < 2.6 && vel.y > -1.5) WallKick();
		if (TryWallRun()) return;
	}
	if (vel.y < -4 && peakY - pos.y > 2) // летит рядом с мягким местом: слегка подводит к середине
		for (const Box& b : soft)
		{
			const V o((b.lo.x + b.hi.x) * 0.5 - pos.x, 0, (b.lo.z + b.hi.z) * 0.5 - pos.z), half = (b.hi - b.lo) * 0.5;
			const double past = std::hypot(std::max(0.0, std::abs(o.x) - half.x + 0.4), std::max(0.0, std::abs(o.z) - half.z + 0.4)), up = pos.y - b.hi.y;
			if (up > -0.4 && past > 0 && past < 2.4 * tune.grab && !Ray(pos, DOWN, std::max(0.1, up)))
			{
				const V need = (o / std::max(0.12, up / std::max(4.0, -vel.y))).limit(6.5);
				vel = V(lerp(vel.x, need.x, dt * 7), vel.y, lerp(vel.z, need.z, dt * 7));
			}
		}
	SlideMove(V(vel.x, (vy + vel.y) * 0.5, vel.z) * dt);
	peakY = std::max(peakY, pos.y);
	const Hit g = Probe(0.02);
	if (g && vel.y <= 0 && time > noGround && pos.y <= g.p.y + 0.02) Landed(g);
}

void Parkour::Landed(const Hit& g)
{
	Event e; e.k = Ev::Land; e.s = g.s; e.vy = -vel.y; e.drop = std::max(0.0, peakY - g.p.y); const double drop = e.drop; bool cushion = g.s == Surf::Foliage;
	for (const Box& b : soft) cushion = cushion || (pos.x > b.lo.x - 0.5 && pos.x < b.hi.x + 0.5 && pos.y > b.lo.y - 0.5 && pos.y < b.hi.y + 0.5 && pos.z > b.lo.z - 0.5 && pos.z < b.hi.z + 0.5);
	kicked = false; pos.y = g.p.y; vel.y = 0; grounded = true; lastGround = time; groundN = g.n; surface = g.s; lastWallOn = false;
	const bool rolling = (time - crouchAt < 0.4 || inp.crouch) && drop > 1.4;
	if (cushion) { vel *= 0.35; e.land = drop > 2.5 ? Land::Cushion : Land::Soft; stun = drop > 4 ? 0.95 : 0; Set(Mode::Run); }
	else if (drop > DEAD_DROP * tune.fall || (drop > 8.5 * tune.fall && !rolling)) { e.land = Land::Dead; vel = V(); stun = 2; Set(Mode::Run); }
	else if (rolling) { e.land = Land::Roll; const V d = Speed() > 1 ? flat(vel).norm() : Fwd(); double sp = std::max(4.4, Speed() * 0.92); if (!Ray(pos + d * 0.7 + UP * 0.4, DOWN, 1.1)) sp = Speed(); vel = d * sp; Set(Mode::Roll); crouchAt = -9; }
	else if (drop > ROLL_DROP * tune.fall) { const bool hard = drop < 5.6 * tune.fall; e.land = hard ? Land::Hard : Land::Fall; vel *= hard ? 0.25 : 0.12; stun = hard ? 0.7 : 1.65; Set(Mode::Run); }
	else { vel *= clampd(1 - drop * 0.055, 0.8, 1); Set(inp.crouch ? Mode::Crouch : Mode::Run); }
	e.damage = rolling || cushion ? 0 : std::max(0.0, (drop - 4.6 * tune.fall) * 14); Emit(e);
}

// ---------------------------------------------------------------- поиск опоры
bool Parkour::LedgeAhead(double dist)
{
	const Edge r = TryLedge(0.36, MANTLE_MAX, dist, true);
	if (!r) return false;
	for (double k : {0.35, 0.65, 0.92}) if (!Ray(lerp(pos, V(r.e.x, pos.y, r.e.z), k) + UP * 0.5, DOWN, 0.95)) return false;
	return true;
}

Edge Parkour::TryLedge(double lo, double hi, double dist, bool peek)
{
	const V dir = wish.len2() > 0.1 ? wish.norm() : Fwd(); Hit w;
	for (double h : {0.3, 0.55, 0.85, 1.15, 1.5, 1.9, 2.25})
	{
		if (h > hi) break;
		const Hit c = Ray(pos + UP * h, dir, dist + RADIUS);
		if (c && std::abs(c.n.y) < 0.35 && c.n.dot(dir) < -0.5 && (!w || c.d < w.d - 0.03)) w = c;
	}
	if (!w) return Edge();
	const V n = flat(w.n).norm(), into = -n;
	for (double off : {0.14, -0.16}) // сначала верх самой стены, потом карниз, который торчит из неё
	{
		const std::vector<Hit> tops = RayAll(V(w.p.x, pos.y + hi + 0.4, w.p.z) + into * off, DOWN, hi + 0.4 - lo);
		for (auto c = tops.rbegin(); c != tops.rend(); ++c)
		{
			const double h = c->p.y - pos.y;
			if (c->n.y < 0.72 || h < lo || h > hi) continue;
			V edge(w.p.x, c->p.y, w.p.z);
			if (off < 0 && !Lip(c->p.y, w.p, n, edge)) continue;
			if (off > 0 && Ray(V(pos.x, c->p.y + 0.16, pos.z), into, w.d + 0.3)) continue;
			if (Ray(pos + UP * 1.2, UP, std::max(0.0, h - 1.2) + 0.45)) continue;
			Edge r; r.ok = true; r.e = edge; r.s = c->s;
			if (peek || StartLedge(edge, n, into, h, c->s)) return r;
		}
	}
	return Edge();
}

bool Parkour::Lip(double y, const V& wall, const V& n, V& out) const // передняя кромка карниза на высоте y
{
	const Hit h = Ray(V(wall.x, y - 0.07, wall.z) + n * 0.95, -n, 1);
	if (!h || h.n.dot(n) < 0.7) return false;
	out = V(h.p.x, y, h.p.z); return true;
}

Edge Parkour::Above(const V& from, const V& n, double lo, double hi) const // ближайшая кромка над точкой на стене
{
	for (double off : {0.3, 0.16, -0.08, -0.14, -0.45})
	{
		const std::vector<Hit> tops = RayAll(V(from.x, from.y + hi, from.z) + n * off, DOWN, hi - lo);
		for (auto c = tops.rbegin(); c != tops.rend(); ++c)
		{
			V e;
			if (c->n.y < 0.72 || !Lip(c->p.y, from + n * off, n, e)) continue;
			V hug = e + n * (RADIUS + 0.1); hug.y = from.y;
			if (Ray(hug, UP, e.y - from.y + 0.5)) continue;
			Edge r; r.ok = true; r.e = e; r.s = c->s; return r;
		}
	}
	return Edge();
}

void Parkour::WallKick() // упёрся в стену с зажатым прыжком: шаг ногой, если есть до чего дотянуться
{
	const Hit w = Ray(pos + UP * 0.7, Fwd(), RADIUS + 0.45);
	if (!w || std::abs(w.n.y) > 0.2 || w.n.dot(Fwd()) > -0.7) return;
	const V n = flat(w.n).norm(); const Edge a = Above(V(w.p.x, pos.y, w.p.z), n, 2.2, 3.75);
	if (!a) return;
	const double need = a.e.y - 2.2 - pos.y;
	if (need < 0.05) return;
	kicked = true; vel = V(vel.x * 0.2, std::sqrt(2 * G_UP * need) + 0.35, vel.z * 0.2) - n * 0.6; Emit(Ev::WallKick, w.s);
}

bool Parkour::StartLedge(const V& edge, const V& n, const V& into, double h, Surf s)
{
	const double sp = std::max(0.0, vel.dot(into)); const bool was = grounded; V along(-n.z, 0, n.x);
	if (along.dot(Rgt()) < 0) along = -along;
	hands = Hands(); hands.on = true; hands.l = edge - along * 0.24; hands.r = edge + along * 0.24; hands.n = n;
	if (h <= VAULT_MAX && sp > 1.6) // 1. перемах
		for (double d = 0.2; d <= VAULT_DEPTH;)
		{
			const Hit g = Ray(edge + into * (d + 0.02) + UP * 0.3, DOWN, h + 1);
			if (g && g.p.y > edge.y - 0.3) { d += 0.1; continue; }
			V land = edge + into * (d + RADIUS + 0.12); const Hit fl = Ray(V(land.x, edge.y + 0.3, land.z), DOWN, h + 1.2);
			const bool deep = !fl; land.y = deep ? edge.y - 0.25 : fl.p.y;
			const V mid = edge + into * (d * 0.5) + UP * 0.06;
			if (!Fits(land) || !Fits(mid, 0.12, 1.0, 0.28)) break;
			const double v = std::max(3.4, sp * 0.95); const V out = into * v;
			return StartTraverse(Kind::Vault, {
				{mid, into * (v * 0.96) + UP * 0.2, clampd(flat(mid - pos).len() / ((sp + v) * 0.5), 0.17, 0.42)},
				{land, out + DOWN * std::min(3.2, (mid.y - land.y) * 2.6 + 0.4), clampd(flat(land - mid).len() / v, 0.13, 0.34)}}, out, h, s, 0, deep);
		}
	const V stand = edge + into * (RADIUS + 0.1);
	if (!Room(edge, n)) { hands = Hands(); return CanHang(edge, n, h, was, s); }
	if (h <= VAULT_MAX) // 2. запрыгнуть
	{
		const V out = into * clampd(sp * 0.84, 2.2, 5.8), close = edge + n * 0.16 + UP * 0.03, nv = into * std::max(1.8, sp * 0.7) + UP * 1.3;
		return StartTraverse(Kind::Hop, {{close, nv, clampd(std::max(h * 0.24, flat(close - pos).len() / std::max(2.0, sp * 0.8)), 0.16, 0.36)}, {stand, out, 0.17}}, out, h, s, 0, false);
	}
	if (!was && !inp.jump && inp.f <= 0.1) return CanHang(edge, n, h, was, s); // 3. забраться
	return StartMantle(edge, n, into, h, s, sp, was);
}

bool Parkour::StartMantle(const V& edge, const V& n, const V& into, double h, Surf s, double sp, bool fromGround)
{
	const V hug = edge + n * (RADIUS + 0.1); const double effort = clampd((h - 1.2) / 1.2, 0, 1), impact = std::max(0.0, sp) + std::max(0.0, -vel.y) * 0.6; std::vector<Key> ks;
	V c = hug; c.y = std::min(edge.y - 0.9, pos.y + (fromGround ? 0.42 + effort * 0.35 : -0.05 - std::min(0.22, impact * 0.025)));
	ks.push_back({c, V(0, fromGround ? 2.3 : 0.25, 0), clampd(flat(c - pos).len() / std::max(3.0, sp), 0.13, 0.24)});
	V pull = hug; pull.y = edge.y - 0.62;
	if (pull.y - c.y > 0.12) ks.push_back({pull, V(0, 1.75, 0), lerp(0.2, 0.42, clampd((pull.y - c.y) / 1.3, 0, 1))});
	ks.push_back({edge + n * 0.2 + UP * 0.02, into * 1.5 + UP * 0.9, 0.33});
	const V out = into * (inp.f > 0.1 ? 3.1 : 0.9); ks.push_back({edge + into * (RADIUS + 0.12), out, 0.22});
	return StartTraverse(Kind::Mantle, std::move(ks), out, h, s, impact, false);
}

bool Parkour::StartTraverse(Kind k, std::vector<Key> ks, const V& exit, double h, Surf s, double impact, bool air)
{
	kind = k; keys = std::move(ks); key = 0; moveT = 0; p0 = pos; v0 = vel; exitV = exit; moveH = h; moveAir = air; grounded = false; Set(Mode::Traverse); jumpAt = -9;
	Emit(k == Kind::Vault ? Ev::Vault : k == Kind::Hop ? Ev::Hop : Ev::Mantle, s, impact, h); return true;
}

void Parkour::Traverse(double dt)
{
	moveT += dt * tune.tempo;
	while (moveT >= keys[key].t)
	{
		const Key k = keys[key]; moveT -= k.t; p0 = k.p; v0 = k.v; key++;
		if (key < int(keys.size())) continue;
		pos = k.p; vel = exitV; kind = Kind::None; hands = Hands(); noGround = 0; peakY = pos.y; lastWallOn = false;
		const Hit fl = Ray(pos + UP * 0.95, DOWN, 1.35); if (fl && fl.n.y > 0.45 && pos.y < fl.p.y) pos.y = fl.p.y; // не уходить под пол
		const Hit g = Probe(0.3);
		if (g && !moveAir)
		{
			grounded = true; pos.y = g.p.y; surface = g.s; groundN = g.n; lastGround = time; Set(CanStand() ? Mode::Run : Mode::Crouch);
			Event e; e.k = Ev::Step; e.s = g.s; e.speed = 4 + moveH; Emit(e);
		}
		else { grounded = false; Set(Mode::Air); vel.y = -0.6; }
		return;
	}
	const Key& k = keys[key]; const double T = k.t, u = moveT / T, u2 = u * u, u3 = u2 * u;
	pos = p0 * (2 * u3 - 3 * u2 + 1) + v0 * (T * (u3 - 2 * u2 + u)) + k.p * (-2 * u3 + 3 * u2) + k.v * (T * (u3 - u2));
	vel = (p0 * (6 * u2 - 6 * u) + k.p * (-6 * u2 + 6 * u)) / T + v0 * (3 * u2 - 4 * u + 1) + k.v * (3 * u2 - 2 * u);
	const Hit fl = Ray(pos + UP * 0.95, DOWN, 1.35); if (fl && fl.n.y > 0.45 && pos.y < fl.p.y) pos.y = fl.p.y; // сплайн перемаха не режет склон
}

// ---------------------------------------------------------------- вис
bool Parkour::CanHang(const V& edge, const V& n, double h, bool fromGround, Surf s)
{
	if (h < 1.5 || fromGround) return false;
	V hang = edge + n * (RADIUS + 0.08) + DOWN * 2.02; const Hit fl = Ray(hang + UP * 0.6, DOWN, 0.62); // низкий край: ноги на полу, а не под ним
	if (fl && fl.n.y > 0.5) hang.y = std::max(hang.y, fl.p.y); if (edge.y - hang.y < 1.5 || !Fits(hang, 0.5, 1.7, 0.22)) return false;
	ledgeE = edge; ledgeN = n; ledgeT = hang; ledgeS = s; jumpAt = -9; Set(Mode::Hang);
	hands = Hands(); hands.on = true; hands.l = hands.r = edge; hands.n = n; Emit(Ev::Catch, s, vel.len()); return true;
}

void Parkour::Hang(double dt)
{
	if (const Hit fl = Ray(ledgeT + UP * 0.6, DOWN, 0.62); fl && fl.n.y > 0.5) ledgeT.y = std::max(ledgeT.y, fl.p.y); // перебирая руками, не уйти в ступени
	vel += ((ledgeT - pos) * 150.0 - vel * 17.0) * dt; pos += vel * dt; aim = Aim();
	const V n = ledgeN, ax(-n.z, 0, n.x); const double face = ax.dot(Rgt()) >= 0 ? 1 : -1; double go = 0;
	if (std::abs(inp.r) > 0.3 && modeT > 0.2 && Fwd().dot(n) < 0.3)
	{
		const double s = (inp.r > 0 ? 1 : -1) * face, c0 = std::abs(fposmod1(shim / SHIM * 2) - 0.5) * 2, step = dt * tune.tempo * (0.75 + 1.35 * (1 - c0 * c0)); const V next = ledgeE + ax * (s * step);
		const Hit g = Ray(next + ax * (s * 0.3) - n * 0.12 + UP * 0.2, DOWN, 0.35);
		if (g && std::abs(g.p.y - next.y) < 0.1 && !Ray(pos + UP * 1.2, ax * s, RADIUS + 0.1))
		{
			ledgeE = next; ledgeT = next + n * (RADIUS + 0.08) + DOWN * 2.02; go = s; const int b0 = int(std::floor(shim / SHIM * 2)); shim += s * step;
			if (int(std::floor(shim / SHIM * 2)) != b0) { Event e; e.k = Ev::Rung; e.s = ledgeS; e.foot = b0 & 1; Emit(e); }
		}
		else if (modeT > 0.4 && Corner(ax * s, n)) return;
	}
	shimW = toward(shimW, std::abs(go), dt * 7); ShimHands(n, ax, face);
	const bool away = Fwd().dot(n) > 0.2, back = inp.f < -0.5 && !away; backT = back ? backT + dt : 0;
	if (inp.crouch_p || backT > 0.2) { mode = Mode::Air; grabBlock = time + 0.45; peakY = pos.y; hands = Hands(); return; }
	if (modeT > 0.1 && WantsJump())
	{
		if (away || back) PushOff(n, ledgeS);
		else if (std::abs(inp.r) > 0.5 && inp.f < 0.3) SideJump(n, ledgeS);
		else if (!PullUp()) JumpUp(ledgeE, n, ledgeS);
	}
}

void Parkour::ShimHands(const V& n, const V& ax, double face) // рука за рукой: одна держит край, другая переставляется
{
	V o[2];
	for (int i = 0; i < 2; i++)
	{
		const double fr = fposmod1(shim / SHIM + i * 0.5), sw = smooth(0.5, 0.95, fr), lift = std::sin(clampd((fr - 0.5) / 0.45, 0, 1) * PI_) * shimW;
		o[i] = ledgeE + ax * ((i ? 0.23 : -0.23) + SHIM * (sw - fr + 0.25) * (0.35 + 0.65 * shimW)) + UP * (0.075 * lift) + n * (0.05 * lift);
	}
	hands = Hands(); hands.on = true; hands.n = n; hands.l = face > 0 ? o[0] : o[1]; hands.r = face > 0 ? o[1] : o[0];
}

bool Parkour::Catch() // любой край на расстоянии вытянутых рук прямо перед героем
{
	if (vel.y > 2.5) return false;
	for (double h : {1.5, 0.8, 2.1})
	{
		const Hit w = Ray(pos + UP * h, Fwd(), RADIUS + 0.55 * tune.grab);
		if (!w || std::abs(w.n.y) > 0.3 || w.n.dot(Fwd()) > -0.5) continue;
		const V n = flat(w.n).norm(); const Edge a = Above(V(w.p.x, pos.y, w.p.z), n, 1.25, REACH);
		if (!a || flat(a.e - pos).len() > 0.95) continue;
		vel = V(0, vel.y, 0);
		return Room(a.e, n) ? StartMantle(a.e, n, -n, a.e.y - pos.y, a.s, 0, false) : CanHang(a.e, n, 2, false, a.s);
	}
	return false;
}

bool Parkour::Corner(const V& d, const V& n) // карниз уходит за угол, наружный или внутренний
{
	const V e = ledgeE, at(e.x, e.y - 0.05, e.z); const V from[2] = {at + d - n * 0.42, at + n * 0.5}, dir[2] = {-d, d}; const double len[2] = {1.0, 0.95};
	for (int i = 0; i < 2; i++)
	{
		const Hit h = Ray(from[i], dir[i], len[i]);
		if (!h || std::abs(h.n.y) > 0.3 || h.n.dot(-dir[i]) < 0.8) continue;
		const V m = flat(h.n).norm(); const Hit top = Ray(h.p - m * 0.1 + UP * 0.3, DOWN, 0.45);
		if (!top || std::abs(top.p.y - e.y) > 0.1) continue;
		const V ne(h.p.x, e.y, h.p.z), body = ne + m * (RADIUS + 0.08) + DOWN * 2.02;
		if (!Fits(body, 0.5, 1.7, 0.22)) continue;
		Event ev; ev.k = Ev::Corner; ev.s = ledgeS; ev.turn = std::atan2(n.z * m.x - n.x * m.z, n.dot(m)); // поворот вокруг оси вверх
		ledgeE = ne; ledgeN = m; ledgeT = body; modeT = 0; Emit(ev); return true;
	}
	return false;
}

void Parkour::JumpUp(const V& edge, const V& n, Surf s) // настоящий прыжок вверх из виса; за край выше цепляется пробел
{
	const V ax(-n.z, 0, n.x); Edge a;
	for (double k : {0.0, 0.45, -0.45, 0.9, -0.9}) { a = Above(edge - n * 0.02 + ax * k, n, 0.45, 3.5); if (a) break; }
	const V from = pos;
	if (!a) { HopUp(n, s); aim.on = true; aim.edge = edge; aim.n = n; aim.s = s; aim.from = from; return; }
	const double need = a.e.y - 2.12 - pos.y; hands = Hands(); LeaveGround(); jumped = true; grabBlock = time + 0.12;
	vel = UP * std::max(3.6, std::sqrt(2 * G_UP * std::max(0.2, need)) + 0.35); aim.on = true; aim.edge = a.e; aim.n = n; aim.s = a.s; aim.from = from; Emit(Ev::Leap, s, 0, need);
}

bool Parkour::AimTick(double dt, bool want) // полёт к намеченному краю
{
	const V o = flat(aim.edge + aim.n * (RADIUS + 0.1) - pos); const double dy = aim.edge.y - pos.y;
	if (vel.y < -6.5 || dy > 6.2 || inp.crouch || Fwd().dot(aim.n) > 0.3 || inp.f < -0.5) { aim = Aim(); return false; }
	const V v = (o * 9.0).limit(4.6); vel.x = toward(vel.x, v.x, 40 * dt); vel.z = toward(vel.z, v.z, 40 * dt);
	if (time > grabBlock && dy > 0.3 && dy < REACH && o.len() < 0.55 && vel.y < (aim.edge.y - aim.from.y > 2.3 ? 3.4 : -0.2)) // после прыжка вверх короткий тап ловит край до конца полёта
	{
		const Aim a = aim; aim = Aim(); vel = V(0, vel.y, 0);
		return Room(a.edge, a.n) && dy < 2.2 ? StartMantle(a.edge, a.n, -a.n, dy, a.s, 0, false) : CanHang(a.edge, a.n, 2, false, a.s);
	}
	return false;
}

void Parkour::PushOff(const V& n, Surf s) // оттолкнуться: куда смотришь, туда и летишь, но всегда прочь от стены
{
	const V d = ((Fwd().dot(n) > 0.2 ? Fwd() : n) + n * 0.35).norm();
	vel = d * 5.0 + UP * (4.1 * std::sqrt(tune.jump)); hands = Hands(); LeaveGround(); jumped = true; grabBlock = time + 0.22; lastWallOn = false; Emit(Ev::WallJump, s);
}
void Parkour::SideJump(const V& n, Surf s) { V ax(-n.z, 0, n.x); if (ax.dot(Rgt()) < 0) ax = -ax; vel = ax * (inp.r > 0 ? 3.9 : -3.9) + n * 0.5 + UP * (3.7 * std::sqrt(tune.jump)); hands = Hands(); LeaveGround(); jumped = true; grabBlock = time + 0.28; Emit(Ev::WallJump, s); }
void Parkour::HopUp(const V& n, Surf s) { vel = UP * (4.3 * std::sqrt(tune.jump)) - n * 0.3; hands = Hands(); LeaveGround(); jumped = true; grabBlock = time + 0.3; Emit(Ev::WallKick, s); }
bool Parkour::PullUp() { const V e = ledgeE, n = ledgeN; return Room(e, n) && StartMantle(e, n, -n, 2, ledgeS, 0, false); }

// ---------------------------------------------------------------- трубы и лестницы
bool Parkour::TryClimb(double dist)
{
	if (time < grabBlock) return false;
	for (const Pipe& c : pipes)
	{
		if (pos.y < c.a.y - 0.7 || pos.y > c.edge.y - 1.3) continue;
		const V d = flat(c.a - pos);
		if (d.len() > dist || Fwd().dot(c.n) > -0.35 || d.dot(c.n) > 0.1) continue;
		if (!jumped && !inp.jump && time - jumpAt > 0.35 && (d - c.n * d.dot(c.n)).len() > 0.36) continue; // просто прошёл мимо
		grip = &c; grounded = false; hands = Hands(); Set(Mode::Climb); jumpAt = -9; peakY = pos.y; stride = 0; Emit(Ev::Grab, Surf::Metal, vel.len()); vel = V(); return true;
	}
	return false;
}

void Parkour::Climb(double dt)
{
	const Pipe& g = *grip; const V n = g.n; const double top = g.edge.y; const bool away = Fwd().dot(n) > 0.2;
	double want = away && inp.f > 0 ? 0 : inp.f > 0 ? inp.f * (inp.sprint ? 3.1 : 2.5) : inp.f * 4.2;
	if (inp.f > 0.1) want *= 0.78 + 0.44 * std::abs(std::sin(stride * PI_));
	vel.y = toward(vel.y, want, (vel.y > 3.3 ? 7.0 : 16.0) * dt); const V hold = g.a + n * 0.36; const double k = decay(14, dt);
	pos.x = lerp(pos.x, hold.x, k); pos.z = lerp(pos.z, hold.z, k); vel.x = vel.z = 0; pos.y = std::min(pos.y + vel.y * dt, top - 0.7); peakY = pos.y;
	const int before = int(std::floor(stride)); stride += vel.y * dt / 0.55;
	if (int(std::floor(stride)) != before) { Event e; e.k = Ev::Rung; e.s = Surf::Metal; e.foot = before & 1; Emit(e); }
	V along(-n.z, 0, n.x); if (along.dot(Rgt()) < 0) along = -along;
	V h[2];
	for (int i = 0; i < 2; i++) { const double fr = fposmod1(stride * 0.5 + i * 0.5), y = pos.y + 1.62 + 0.5 * (smooth(0.5, 1, fr) - fr) * 1.1 + 0.1; h[i] = V(g.a.x, std::min(y, top), g.a.z) + n * 0.03 + along * ((g.ladder ? 0.17 : 0.03) * (i ? 1 : -1)); }
	hands = Hands(); hands.on = true; hands.l = h[0]; hands.r = h[1]; hands.n = n;
	if (inp.crouch_p) { Off(0.4); return; }
	if (WantsJump() && modeT > 0.1)
	{
		if (away || inp.f < -0.3) { PushOff(n, Surf::Metal); grabBlock = time + 0.35; return; }
		if (std::abs(inp.r) > 0.5 && inp.f < 0.3) { SideJump(n, Surf::Metal); return; }
		if (pos.y > top - 2.3) // у самого верха: на крышу, на карниз выше или просто вверх
		{
			if (Room(g.edge, n)) StartMantle(g.edge, n, -n, 2, Surf::Concrete, 0, false); else JumpUp(g.edge, n, Surf::Metal);
			return;
		}
		if (time - burstAt > 0.38) { burstAt = time; jumpAt = -9; vel.y = 5.6; Emit(Ev::Leap, Surf::Metal, 0, 0.8); } // рывок вверх по трубе
	}
	if (vel.y > 0 && pos.y > top - 1.75)
	{
		if (Room(g.edge, n)) { StartMantle(g.edge, n, -n, 2, Surf::Concrete, 0, false); return; }
		vel.y = 0;
	}
	if (vel.y < 0) { const Hit f = Ray(pos + UP * 0.5, DOWN, 0.56); if (f) { pos.y = f.p.y; Off(0.3); } }
}

void Parkour::Off(double block) { Set(Mode::Air); grabBlock = time + block; peakY = pos.y; hands = Hands(); vel.y = std::min(vel.y, 0.0); }

// ---------------------------------------------------------------- трос
bool Parkour::NearLine() const
{
	if (!grounded) return false;
	const V h = pos + UP * 2.1;
	for (const Line& l : lines) { const V d = l.b - l.a; const double L = d.len(), s = clampd((h - l.a).dot(d) / (L * L), 0, 1) * L; if ((l.a + d * (s / L)).dist(h) < 1.8 && s < L - 3) return true; }
	return false;
}
bool Parkour::TryZip(double dist)
{
	const V h = pos + UP * 2.1;
	for (const Line& l : lines)
	{
		const V ab = l.b - l.a; const double L = ab.len(); const V d = ab / L, c = l.a + d * clampd((h - l.a).dot(d), 0, L);
		if (c.dist(h) > dist || l.a.dist(c) > L - 3) continue;
		zipA = l.a; zipD = d; zipLen = L; zipS = std::max(0.3, l.a.dist(c)); zipV = clampd(vel.dot(d), 2, 9); zipOff = pos - (c - UP * 1.92);
		grounded = false; peakY = pos.y; Set(Mode::Zip); jumpAt = -9; Emit(Ev::Zip, Surf::Metal); return true;
	}
	return false;
}

void Parkour::ZipTick(double dt)
{
	zipV = clampd(zipV + (-zipD.y * 13 - 0.012 * zipV * zipV) * dt, 2, 15); zipS += zipV * dt; zipOff *= std::exp(-7 * dt);
	const V p = zipA + zipD * zipS, f = flat(zipD).norm(); const double sag = std::sin(clampd(zipS / zipLen, 0, 1) * PI_) * zipLen * 0.012;
	pos = p + zipOff - UP * (1.92 + sag); vel = zipD * zipV; peakY = pos.y; hands = Hands(); hands.on = true; hands.l = p - UP * sag + f * 0.4; hands.r = p - UP * sag + f * 0.56; hands.n = -f;
	if (zipS > zipLen - 1.1 || (modeT > 0.25 && (WantsJump() || inp.crouch_p)))
	{ vel = f * std::min(7.5, zipV * 0.7) + UP * (WantsJump() ? 3.2 : 0.6); hands = Hands(); LeaveGround(); grabBlock = time + 0.6; Emit(Ev::Unzip, Surf::Metal); }
}

// ---------------------------------------------------------------- бег по стене
bool Parkour::TryWallRun()
{
	const V v = flat(vel); const double sp = v.len();
	if (sp < 4 || inp.f < 0.3 || vel.y < -4.5 || Ray(pos + UP * 0.1, DOWN, 0.35)) return false;
	const V d = v.norm(), side(-d.z, 0, d.x);
	for (double s : {1.0, -1.0})
	{
		const V dir = (side * s + d * 0.25).norm(); const Hit a = Ray(pos + UP * 0.5, dir, 0.8), b = Ray(pos + UP * 1.5, dir, 0.8);
		if (!a || !b || std::abs(a.n.y) > 0.15 || a.n.dot(b.n) < 0.95) continue;
		const V n = flat(a.n).norm();
		if ((lastWallOn && lastWall.dot(n) > 0.8) || !Ray(pos + UP * 0.9, -n, 1)) continue;
		const V run = v.slide(n);
		if (run.len() < 3.7 || -d.dot(n) > 0.75) continue;
		wallN = n; wallDir = run.norm(); wallSpeed = std::min(6.6, lerp(run.len(), sp, 0.6)); wallS = a.s; wallSide = s;
		vel.y = clampd(vel.y, 0.9, 2.5); stride = std::floor(stride) + 0.4; Set(Mode::WallRun); Emit(Ev::WallRun, a.s); return true;
	}
	return false;
}

void Parkour::QuitWall() { mode = Mode::Air; lastWall = wallN; lastWallOn = true; hands = Hands(); peakY = pos.y; }

void Parkour::WallRunTick(double dt)
{
	const V n = wallN; const Hit hit = Ray(pos + UP * 0.9, -n, 1.1);
	if (WantsJump() && modeT > 0.1)
	{
		const double look = std::max(0.0, Fwd().dot(n)); vel = wallDir * (wallSpeed * (0.93 - look * 0.25)) + n * (3.3 + look * 1.6) + UP * 4.5;
		LeaveGround(); lastWall = n; lastWallOn = true; hands = Hands(); grabBlock = time + 0.1; Emit(Ev::WallJump, wallS); return;
	}
	if (!hit || inp.f < 0.2 || modeT > WALL_TIME || wallSpeed < 3.2 || inp.crouch_p) { QuitWall(); return; }
	wallSpeed -= 1.1 * dt; const double vy = vel.y - lerp(2.6, 7.5, modeT / WALL_TIME) * dt;
	vel = wallDir * wallSpeed - n * ((hit.d - RADIUS - 0.06) * 9) + UP * vy;
	hands = Hands(); hands.wallOn = true; hands.wall = hit.p + wallDir * 0.5 + UP * 0.72; hands.side = wallSide; hands.n = n;
	const int before = int(std::floor(stride)); stride += wallSpeed * dt / 1.6;
	if (int(std::floor(stride)) != before) { Event e; e.k = Ev::Step; e.s = wallS; e.speed = wallSpeed; e.foot = before & 1; Emit(e); }
	if (modeT > 0.15) { const V w = wish; wish = wallDir; const Edge got = TryLedge(0.25, REACH, 0.6); wish = w; if (got) return; }
	SlideMove(vel * dt); peakY = std::max(pos.y, peakY - 3 * dt);
	const Hit g = Probe(0.02);
	if (g && vy < 0 && pos.y <= g.p.y + 0.03) { QuitWall(); Landed(g); }
}
}
