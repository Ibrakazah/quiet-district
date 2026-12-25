#include "Foe.h"
#include "Town.h"
namespace qd
{
static Stats Of(Breed b) // здоровье, скорость, разгон, урон, чутьё, рост, до удара, весь удар, отдых, стойкость, вес
{
	switch (b)
	{
	case Breed::Runner: return {70, 6.0, 9, 11, 5, 0.98, 0.58, 1.15, 0.5, 0, 0.9};
	case Breed::Brute: return {430, 2.1, 5, 30, 5, 1.32, 1.0, 1.95, 0.9, 1, 2.6};
	case Breed::Screamer: return {55, 2.3, 6, 7, 7.5, 1.06, 0.75, 1.4, 1, 0, 0.8};
	case Breed::Hunter: return {210, 6.5, 14, 22, 7, 1.07, 0.5, 1, 0.3, 0.4, 1.35};
	case Breed::Spitter: return {80, 1.7, 4, 10, 9, 1.02, 0.8, 1.5, 1, 0, 1};
	default: return {95, 1.15, 3, 13, 2.6, 1, 0.8, 1.55, 0.7, 0, 1};
	}
}
static Q Euler(const V& e) { return Q::axis(V(0, 1, 0), e.y) * Q::axis(V(1, 0, 0), e.x) * Q::axis(V(0, 0, 1), e.z); } // порядок YXZ
static double SegSeg(const V& p, const V& q, const V& a, const V& b)
{
	double best = 1e9; const V d = b - a; // кость короткая: хватает пяти точек вдоль неё
	for (int i = 0; i <= 4; i++) { const V x = lerp(p, q, i / 4.0); const double t = clampd((x - a).dot(d) / std::max(d.len2(), 1e-9), 0, 1); best = std::min(best, x.dist(a + d * t)); }
	return best;
}
static const char* Voice(Breed b, const char* other) { return b == Breed::Brute ? "roar" : other; }

Foe::Foe(Town& t, Breed b, const V& p, int n) : breed(b), id(n), pos(p), goal(p), town(t), k(Of(b)), rng(unsigned(n) * 7919u + 17u)
{
	static const char* All[5] = {"civ_male_a", "civ_male_b", "civ_female_a", "civ_female_b", "police"}; const int r = int(R(0, 4.999));
	who = b == Breed::Hunter ? "civ_male_b" : b == Breed::Brute || b == Breed::Spitter ? "civ_male_a" : b == Breed::Screamer ? "civ_female_b" : b == Breed::Runner ? (r < 2 ? "civ_male_b" : "civ_female_a") : All[r];
	const Rig& rig = town.People().at(who); pose.rig = &rig; anim.rig = &rig; const double s = R(0.91, 1.09) * k.tall; sc = b == Breed::Brute ? V(1.28, 1, 1.3) * s : V(s, s, s);
	hp = hp0 = k.hp * R(0.85, 1.15); top = k.speed * (b == Breed::Hunter ? R(0.94, 1.06) : R(0.85, 1.15)); gore = b == Breed::Screamer ? 0.04 : R(0.05, 0.3); fallY = p.y; yaw = R(0, 2 * PI_); groan = R(0, 8); phase = int(R(0, 3.999));
	body.hunch = b == Breed::Hunter ? 0.75 : b == Breed::Brute ? 0.62 : b == Breed::Runner ? 0.45 : b == Breed::Screamer ? -0.12 : R(0.22, 0.6); body.tilt = R(0.25, 0.65) * (R(0, 1) < 0.5 ? 1 : -1) * (b == Breed::Brute ? 0.4 : 1); body.twitch = b == Breed::Hunter ? 1 : b == Breed::Runner ? 0.7 : b == Breed::Screamer ? 1.3 : R(0, 0.3); body.smallHead = b == Breed::Brute;
	body.t = R(0, 50); body.lean = V(R(-0.05, 0.16), R(-0.3, 0.3), R(-0.28, 0.28)); body.arm[0] = R(0.15, 1); body.arm[1] = R(0.15, 1); body.hip = R(-0.1, 0.1);
	Play("idle", R(0.6, 0.9), 0); anim.Tick(R(0, 2), pose);
}
V Foe::Head() const { return World(HEAD) + UP * 0.1; }
void Foe::Act(const char* n, double dur, double blend) { const Clip* c = anim.rig->Find(n); if (c) anim.Play(n, c->len / std::max(dur, 0.05), blend, true); }

void Foe::Hear(const V& p, double s)
{
	if (dead || Down() || fear > 0) return;
	if (s > interest * 0.8 || Is({St::Idle, St::Wander}))
	{
		const bool busy = Is({St::Chase, St::Seek, St::Attack, St::Climb, St::Hop, St::Land, St::Notice, St::Spit}); if (!busy) town.At(breed == Breed::Hunter && s > 0.4 ? "howl" : "alert", pos, breed == Breed::Hunter ? 2 : -4, breed == Breed::Hunter ? 0.85 : 1);
		goal = p + V(R(-1, 1), 0, R(-1, 1)) * ((1 - s) * 3); interest = std::max(interest, s); repath = 0;
		if (Is({St::Idle, St::Wander})) Notice(); else if (!Is({St::Attack, St::Dodge, St::Stagger, St::Climb, St::Hop, St::Land, St::Notice, St::Scream, St::Windup, St::Charge, St::Spit, St::Burn})) Go(St::Seek);
	}
}
void Foe::Notice() { Go(St::Notice); Act("notice", Nimble() ? 0.42 : 0.8, 0.06); }

void Foe::Hit(double dmg, const V& dir, double power, HitKind how)
{
	if (dead) return;
	const bool asleep = Is({St::Idle, St::Wander}), head = how == HitKind::Head || how == HitKind::Stomp, kick = how == HitKind::Kick, hunter = breed == Breed::Hunter; hp -= dmg * (hunter ? 0.75 : 1) * (asleep ? 1.6 : opened > 0 ? 1.45 : 1); gore = clampd(gore + dmg / 130, 0, 1); const V at = head ? Head() : pos + UP * 1.15;
	town.Blood(at, dir, head ? 1.6 : 1); town.At("pain", at, -1, breed == Breed::Brute ? 0.6 : hunter ? 0.8 : breed == Breed::Screamer ? 1.35 : 1);
	const V l = Q::axis(UP, -yaw).rot(dir); body.flinch = V(l.z, l.x, -l.x) * ((breed == Breed::Brute ? 0.45 : 1) * (head ? 1.4 : 0.9));
	if (hp <= 0) { Die(dir, power + 2, at); return; }
	if (breed == Breed::Screamer && state == St::Scream && scream > 0) town.Toast("Крик сорван");
	goal = town.hero.pk.pos; interest = 1;
	const bool heavy = how == HitKind::Heavy || power > 11, open = state == St::Stagger || opened > 0 || asleep || power > 8.2 || Ledge(dir); // пинок валит оглушённого, с разбега или у края
	if ((heavy && (breed != Breed::Brute || R(0, 1) < 0.4)) || (kick && open && (k.tough < 0.3 || (hunter && R(0, 1) < 0.45)))) { Knock(dir * power, at); return; }
	if (Down()) return;
	if (Is({St::Climb, St::Hop}) && (breed == Breed::Runner || kick)) { Knock(dir * std::max(power, 4.0), at); return; } // сорвался со стены
	if (breed == Breed::Brute && !heavy) return;
	if (state == St::Charge || !hunter || R(0, 1) < 0.55) { body.swing = -1; Go(St::Stagger); atkDone = true; scream = 0; hold = (head ? 0.8 : how == HitKind::Body ? 0.62 : 1.0) * (hunter ? 0.55 : 1); Act(kick ? "hit_gut" : head ? "hit_head" : l.x > 0 ? "hit_right" : "hit_left", hold * 1.15, 0.05); vel = dir * (power * (kick ? 0.6 : 0.5) / k.weight); }
}
void Foe::SeeSwing(bool strong) // быстрые видят замах и уходят от него
{
	if (!Nimble() || dead || !onGround || dodgeCool > 0 || opened > 0 || shocked > 0 || state == St::Burn || !(state == St::Chase || (state == St::Attack && atk < k.wind * 0.35))) return;
	const V d = flat(town.hero.pk.pos - pos); if (d.len() > 3.2 || d.len() < 0.4) return;
	const bool h = breed == Breed::Hunter; dodgeCool = h ? R(1.6, 2.6) : R(2.4, 4); if (R(0, 1) <= (h ? 0.62 : 0.42) + (strong ? 0.2 : 0)) Dodge(d.norm());
}
bool Foe::Dodge(const V& d)
{
	const V s = cross(d, UP), o = pos + UP * 0.8; const double g = R(0, 1) < 0.5 ? 1 : -1; V w[3] = {s * g, s * -g, -d}; const bool backFirst = R(0, 1) < 0.25; if (backFirst) { const V b = w[2]; w[2] = w[1]; w[1] = w[0]; w[0] = b; }
	for (const V& v : w)
	{
		if (town.Ray(o, v, 2) || !town.Ray(o + v * 1.7, DOWN, 1.3)) continue;
		const bool back = v.dot(-d) > 0.9; dodgeD = v; body.swing = -1; atkDone = true; lunge = false; Go(St::Dodge); Act(back ? "dodge_back" : Q::axis(UP, yaw).rot(V(1, 0, 0)).dot(v) > 0 ? "dodge_l" : "dodge_r", 0.55, 0.05); town.At("swing", pos + UP, -9, 0.8); return true;
	}
	return false;
}
void Foe::Parried() { body.swing = -1; atkDone = true; lunge = false; opened = 1.7; hold = breed == Breed::Hunter ? 1.1 : breed == Breed::Brute ? 1.2 : 1.6; Go(St::Stagger); vel = V(); Act("parried", hold, 0.05); cool = std::max(cool, 0.5); }
void Foe::Takedown() { hp = 0; gore = std::max(gore, 0.6); town.At("thud", pos, -12, 1); Die(Facing() * -0.2 + DOWN * 0.3, 0.2, Head()); }
void Foe::Shock(double s, double dmg) { if (dead) return; if (dmg > 0) Hit(dmg, UP, 0.5, HitKind::Body); if (!dead) shocked = s; }
void Foe::Scorch(double dt, bool beam) // свет жжёт: пятится, прикрывается, потом бежит в темноту
{
	if (dead || Down()) return;
	lit = 0; burn += dt; hp -= 15 * dt; gore = std::min(1.0, gore + dt * 0.05); if (hp <= 0) { Die(flat(pos - town.hero.pk.pos).norm(), 1, Head()); return; }
	const bool air = Is({St::Climb, St::Hop}); if (burn > 0.16 && state != St::Burn && (beam || (!air && fear <= 0))) { body.swing = -1; atkDone = true; lunge = false; Go(St::Burn); Play("burn", 1.6, 0.1); town.At("pain", Head(), 2, 0.75); if (air) { onGround = false; climbN = V(); planned = false; way.ok = false; } } // ультрафиолет срывает лазание и прыжок
}
bool Foe::Ledge(const V& dir) const { const V d = flat(dir).norm(); return !town.Ray(pos + d + UP * 0.6, DOWN, 2.8) || !town.Ray(pos + d * 1.9 + UP * 0.6, DOWN, 2.8); }
bool Foe::Touch() const // предплечье или кисть за этот шаг прошли через тело героя
{
	const Parkour& p = town.hero.pk; const V a = p.pos + UP * 0.3, b = a + UP * (p.mode == Mode::Crouch || p.mode == Mode::Slide || p.mode == Mode::Roll ? 0.55 : 1.2); const double r = breed == Breed::Brute ? 0.42 : 0.36;
	for (int s = 0; s < 2; s++) { if (!body.over && s != (body.side < 0 ? 0 : 1)) continue; if (SegSeg(body.elbows[s], body.tips[s], a, b) < r || SegSeg(tipOn ? tip[s] : body.tips[s], body.tips[s], a, b) < r) return true; }
	return false;
}
void Foe::Knock(const V& v0, const V& at)
{
	shocked = 0; body.swing = -1; body.swingW = 0; V v = v0.limit(1.2 + v0.len() * 0.14) / k.weight; // тяжёлое тело валится рядом, а не улетает
	if (Ledge(v) && flat(v).len() < 3) v = flat(v).norm() * 3 + UP * 0.4;
	X w[BONES]; const X m = Model(); for (int i = 0; i < BONES; i++) { const V p = pose.g[i].p; w[i].p = m.at(V(p.x * sc.x, p.y * sc.y, p.z * sc.z)); }
	const V crown = pose.g[HEAD].p + (pose.g[HEAD].q * pose.rig->restG[HEAD].q.inv()).rot(UP * 0.2); rag.Start(w, m.at(V(crown.x * sc.x, crown.y * sc.y, crown.z * sc.z)), v, at, flat(vel) * 0.8); downY = pos.y; Go(St::Down);
}
void Foe::Die(const V& dir, double power, const V& at) { dead = true; dieT = 0; town.Killed(*this); Knock(dir * power, at); }

void Foe::DownTick()
{
	const V h = rag.p[HIPS]; if (!dead && downY - h.y > 5 && st > 0.4 && rag.settled) { hp = 0; dead = true; town.Killed(*this); return; }
	if (h.y < -11) { if (!dead) { dead = true; town.Killed(*this); } gone = true; return; }
	if (dead || st < (breed == Breed::Hunter ? 0.9 : 1.8) || !rag.settled) return;
	const bool face = rag.FaceDown(*pose.rig); const char* n = face ? "getup_front" : "getup_back"; V d = flat(rag.p[HEAD] - h); d = d.len() < 0.05 ? Facing() : d.norm(); if (!face) d = -d;
	const X was = Model() * X{pose.g[HIPS].q, V(pose.g[HIPS].p.x * sc.x, pose.g[HIPS].p.y * sc.y, pose.g[HIPS].p.z * sc.z)}; X first[BONES]; const Clip* c = pose.rig->Find(n); if (c) pose.rig->Sample(*c, 0, first); const qd::Hit g = town.Ray(h + UP * 0.3, DOWN, 1.6);
	pos = V(h.x, g ? g.p.y : h.y - 0.1, h.z) - (c ? d * (first[HIPS].p.z * sc.z) : V()); yaw = std::atan2(d.x, d.z); for (int i = 0; i < BONES; i++) snap[i] = pose.local[i];
	const X nw = Model().inv() * was; snap[HIPS] = X{nw.q, V(nw.p.x / sc.x, nw.p.y / sc.y, nw.p.z / sc.z)}; blendT = 0; rag.active = false; fallY = pos.y; vy = 0; vel = V(); onGround = true; Go(St::Getup); Act(n, breed == Breed::Hunter ? 0.95 : 1.95, 0);
}

void Foe::Tick(double dt)
{
	st += dt; const Hero& pl = town.hero; const V me = pl.pk.pos; const double dist = pos.dist(me); const bool hunter = breed == Breed::Hunter, brute = breed == Breed::Brute;
	if (dead) { dieT += dt; rag.Tick(town.World(), dt); if (rag.p[HIPS].y < -11 || (dieT > 28 && (dist > 22 || dieT > 80))) gone = true; return; }
	if (state == St::Down) { shocked = std::max(0.0, shocked - dt); rag.Tick(town.World(), dt); DownTick(); return; }
	phase = (phase + 1) % 4; if (dist > 45 && !hunter) { if (phase) return; dt *= 4; } // дальние думают реже
	groan -= dt; opened -= dt; cool -= dt; lit += dt; fear -= dt; dodgeCool -= dt; atk += dt; chargeCool -= dt; if (state != St::Attack) body.swing = -1; if (lit > 0.3) burn = std::max(0.0, burn - dt);
	body.lock = dist < 18 && onGround && Is({St::Attack, St::Stagger, St::Notice, St::Idle, St::Windup, St::Scream, St::Spit}) && !lunge && !(state == St::Stagger && vel.len() > 2.2); interest = std::max(0.0, interest - dt * (hunter ? 0.06 : 0.09));
	if (shocked > 0) { shocked -= dt; vel = V(); body.flinch = V(R(-0.5, 0.5), R(-0.5, 0.5), R(-0.4, 0.4)); Move(dt); return; }
	if (groan < 0) { groan = R(6, 16); if (dist < 32 && breed != Breed::Screamer) town.At(Voice(breed, "groan"), pos + UP * 1.6, -9, hunter ? 0.8 : brute ? 1.1 : breed == Breed::Runner ? 1.18 : breed == Breed::Spitter ? 0.72 : R(0.88, 1.12)); }
	Sense(dist); V want; double sp = 0;
	switch (state)
	{
	case St::Idle: Play(id % 2 ? "idle_var" : "idle", 0.7); if (st > 3 + id % 4 * 1.7) { goal = town.Map().Closest(pos + V(R(-9, 9), 0, R(-9, 9))); repath = 0; Go(St::Wander); } break;
	case St::Wander: case St::Seek: case St::Chase:
	{
		sp = state != St::Wander ? (state == St::Chase || (hunter && interest > 0.25) || fear > 0 ? top : top * 0.7) : std::min(top, 1.6) * 0.6; want = Steer(dt); if (state != St::Wander && state != St::Seek && state != St::Chase) break;
		if ((flat(goal - pos).len() < 0.8 && std::abs(goal.y - pos.y) < 1.6) || (st > (state == St::Wander ? 25 : 40) && !(state == St::Chase && dist < (hunter ? 26 : breed == Breed::Spitter ? 20 : breed != Breed::Walker ? 14 : 8)))) { Go(St::Idle); interest = 0; } break; // погоню не срывать, пока цель в радиусе следа
	}
	case St::Attack:
	{
		const double u = atk / k.wind; body.swing = u;
		if (lunge) { if (onGround && atk > 0.24 && atk < 0.4) { vy = 2.3; onGround = false; } }
		else if (anim.name != "miss") anim.rate = u < 0.7 ? 0.4 / (0.7 * k.wind) : u < 1.2 ? 0.2 / (0.5 * k.wind) : 0.4 / std::max(0.1, k.all - 1.2 * k.wind); // тело идёт в такт руке
		const double near = flat(me - pos).len(); want = u < (brute ? 0.38 : 0.5) ? Face(me, dt * 6) : Facing(); // замахнулся и дальше бьёт туда, где ты был
		if (u > 0.7 && !tipOn) town.At("swing", Head(), -5, brute ? 0.7 : 1);
		if (u > 0.7 && u < 1.3 && !atkDone && pl.SinceDodge() > 0.34 && Touch() && !town.Safe(me)) { atkDone = true; town.hero.Hurt(k.dmg, pos, brute ? 7 : 2, this); }
		if (state != St::Attack) return; // отбили
		tipOn = u > 0.7; for (int s = 0; s < 2; s++) tip[s] = body.tips[s];
		if (!atkDone && u >= 1.3) { atkDone = true; opened = 0.9; if (!lunge) Act("miss", k.all + 0.35 - atk, 0.12); if (near < 2.6 && pl.SinceDodge() < 0.9) town.Slow(0.5, 0.3); } // рука прошла мимо: открыт для ответа
		vel = want * (u < 0.95 && near > (brute ? 1.2 : 0.75) ? (lunge ? 6.5 : u < 0.6 ? 1.3 : k.speed > 4 ? 2.2 : brute ? 0 : 1.2) : 0); want = V();
		if (atk > k.all + (opened > 0 ? 0.35 : 0)) { cool = k.rest * R(0.6, 1.4); lunge = false; Go(St::Chase); }
		break;
	}
	case St::Scream:
		vel = V(); Play("idle", 0.8); body.hunch = lerp(body.hunch, -0.55, dt * 5); body.twitch = 2.5; Face(me, dt * 4); body.weep = toward(body.weep, 0, dt * 5); body.wail = toward(body.wail, 1, dt * 2.6);
		if (scream > 0 && st > 1.15) { scream = 0; Call(); }
		if (st > 2.7) { body.hunch = -0.12; chargeCool = 13; Go(St::Chase); }
		break;
	case St::Windup: vel = V(); Play("fight_idle", 2.2); chargeD = Face(me, dt * 6); body.hunch = lerp(body.hunch, 1, dt * 6); if (st > 0.75) { Go(St::Charge); atkDone = false; } break;
	case St::Charge:
	{
		const V dv = chargeD * 8.2 - vel; vel += dv.limit(22 * dt); Face(pos + chargeD, dt * 8); Play("sprint", std::max(vel.len(), 0.1) / 6.6); const V e = me - pos;
		if (!atkDone && flat(e).len() < 1.05 && std::abs(e.y) < 1.7 && !town.Safe(me)) { atkDone = true; town.hero.Hurt(38, pos, 10, this); town.At("thud", pos, 3, 1); }
		if (stuck > 0.12) { town.At("thud", pos, 6, 0.6); town.hero.Jolt(-1.2, 0, 0); Hit(45, -chargeD, 3, HitKind::Body); body.hunch = 0.62; chargeCool = 7; if (!dead) { Go(St::Stagger); st = -1.4; hold = 0.62; Act("hit_head", 2, 0.1); } }
		else if (st > 1.7) { body.hunch = 0.62; chargeCool = 7; Go(St::Chase); }
		if (dead) return;
		break;
	}
	case St::Spit:
		vel = V(); Face(me, dt * (st < 0.8 ? 6 : 1)); if (!atkDone && st > 0.95) { atkDone = true; if (!town.Safe(me)) town.Spit(Head() + Facing() * 0.25, me + UP * 1.1 + pl.pk.vel * 0.35); }
		if (st > 1.7) { chargeCool = R(2.4, 4.2); Go(St::Chase); }
		break;
	case St::Burn: vel = flat(pos - me).norm() * 1.3; Face(me, dt * 3); if (lit > 0.35 || (stuck > 0.25 && town.Lamps(pos)))
	{
		fear = R(3.5, 5.5); burn = 0; stuck = 0; const V away = flat(pos - me).norm(); goal = town.Map().Closest(pos + away * 16); double best = 1e9; // бежит туда, где темно и куда есть короткий путь
		for (double q : {0.0, 0.7, -0.7, 1.4, -1.4}) { const V to = town.Map().Closest(pos + Q::axis(UP, q).rot(away) * 14); const std::vector<V> r = town.Map().Path(pos, to); if (r.size() < 2 || r.back().dist(to) > 0.6 || town.Lamps(to)) continue; double l = 0; for (size_t i = 1; i < r.size(); i++) l += r[i].dist(r[i - 1]); if (l < best - 0.5) { best = l; goal = to; } }
		repath = 0; interest = 0.8; Go(St::Seek);
	} break;
	case St::Stagger: vel *= std::exp(-5 * dt); if (st > hold) Go(St::Chase); break;
	case St::Dodge: vel = dodgeD * (st > 0.06 && st < 0.34 ? 5.6 : 0.5); Face(me, dt * 9); if (st > 0.52) { vel = V(); Go(St::Chase); cool = std::min(cool, hunter ? 0 : 0.25); } break;
	case St::Notice: vel = V(); Face(goal, dt * 4); if (st > (Nimble() ? 0.42 : 0.8)) Go(St::Seek); break;
	case St::Land: vel *= std::exp(-6 * dt); if (st > hold) Go(St::Seek); break;
	case St::Hop: Hopping(dt); return;
	case St::Getup: vel = V(); if (st > (hunter ? 0.9 : 1.9)) Go(St::Seek); break;
	case St::Climb: Climb(dt); return;
	default: break;
	}
	if (Is({St::Wander, St::Seek, St::Chase, St::Idle}))
	{
		vel += (want * sp - vel).limit(k.acc * dt); if (want.len2() > 0) Face(pos + want, dt * (k.speed > 4 ? 9 : 3));
		const double v = vel.len();
		if (state != St::Idle || v > 0.2)
		{
			airT = onGround ? 0 : airT + dt;
			if (airT > 0.14) Play(vy < -5 ? "fall" : "jump_air", 1, 0.15); else if (v > 4.6) Play("sprint", v / 6.6); else if (v > 2.2) Play("run", v / 3.9);
			else if (v > 0.12) { if (breed == Breed::Walker || breed == Breed::Screamer || breed == Breed::Spitter) Play("shamble", v / 0.85); else Play("walk", v / 1.45 * 1.1); } else Play("idle", 0.8);
		}
	}
	if (breed == Breed::Screamer) { body.weep = toward(body.weep, Is({St::Idle, St::Wander}) ? 1 : 0, dt * 2); if (state != St::Scream) body.wail = toward(body.wail, 0, dt * 2); }
	body.reach = toward(body.reach, Is({St::Chase, St::Seek}) && dist < 9 && breed == Breed::Walker ? 1 : 0, dt * 2); Move(dt);
}

void Foe::Sense(double dist)
{
	const Hero& pl = town.hero; if (!pl.dead && !pl.frozen && town.Safe(pl.pk.pos) && Is({St::Attack, St::Spit, St::Windup, St::Charge})) { body.swing = -1; body.hunch = 0; atkDone = true; lunge = false; Go(St::Seek); } // в доме удар и плевок срываются
	if (pl.dead || pl.frozen || fear > 0 || Is({St::Stagger, St::Dodge, St::Getup, St::Attack, St::Climb, St::Scream, St::Windup, St::Charge, St::Hop, St::Land, St::Notice, St::Spit, St::Burn})) return;
	const V me = pl.pk.pos, d = me - pos; const double h = flat(d).len(); const bool hunter = breed == Breed::Hunter;
	if (town.Safe(me)) { if (const Home* hm = town.Shelter(me, 0)) { if (goal.y <= pos.y + 1.2) { goal = hm->out; repath = 0; } } if (state == St::Chase) Go(St::Seek); return; } // цель у порога, внутрь не идти; крышу не сбрасывать
	const double feel = k.feel * (pl.pk.mode == Mode::Crouch ? 0.42 : 1); // вблизи чуют и так; охотник держит след дальше
	if (dist < feel || (state == St::Chase && dist < (hunter ? 26 : breed == Breed::Spitter ? 20 : breed != Breed::Walker ? 14 : 8)))
	{
		goal = me; interest = 1; if (Is({St::Idle, St::Wander})) { Notice(); town.At("alert", Head(), -4, 1); return; } if (state != St::Chase) Go(St::Chase);
	}
	else if (state == St::Chase) Go(St::Seek);
	if (breed == Breed::Screamer && chargeCool > 3 && dist < 7) { goal = pos + (pos - me).norm() * 9; repath = 0; if (state != St::Chase) Go(St::Chase); } // после крика отступает
	if (state != St::Chase) return;
	const auto sees = [&] { const V e = me + UP * 1.3 - (pos + UP * 1.4); return !town.Ray(pos + UP * 1.4, e.norm(), e.len()); };
	if (breed == Breed::Screamer && chargeCool <= 0 && dist < 17) { scream = 1; Go(St::Scream); town.At("effort", Head(), 6, 0.6); return; }
	if (breed == Breed::Spitter)
	{
		if (chargeCool <= 0 && dist > 3.5 && dist < 18 && sees()) { atkDone = false; Go(St::Spit); Act("spit", 1.7, 0.12); town.At("groan", Head(), 0, 0.55); return; }
		if (dist < 5) goal = pos + (pos - me).norm() * 7; else if (dist < 15 && sees()) goal = pos; // держит расстояние
	}
	if (breed == Breed::Brute && chargeCool <= 0 && h > 4 && h < 13 && std::abs(d.y) < 1.2 && !town.Ray(pos + UP * 1.2, flat(d).norm(), h)) { Go(St::Windup); town.At("roar", Head(), 3, 0.9); return; }
	const double reach = breed == Breed::Runner && cool < -0.6 ? 2.9 : breed == Breed::Brute ? 1.95 : 1.45;
	if (h < reach && std::abs(d.y) < 1.5 && cool <= 0 && (town.Attackers() < 3 || breed == Breed::Brute))
	{
		lunge = h > 1.6 && breed == Breed::Runner; Go(St::Attack); atk = 0; atkDone = false; opened = 0; tipOn = false; body.side = R(0, 1) < 0.5 ? 1 : -1; body.over = lunge || R(0, 1) < (breed == Breed::Brute ? 0.75 : 0.3); Act(lunge ? "lunge" : body.over ? "atk_over" : body.side < 0 ? "atk_right" : "atk_left", lunge ? 0.9 : k.all, 0.1); town.At("alert", Head(), -3, 1.1);
	}
}
void Foe::Plan() // ищет край крыши под целью и место внизу, куда можно дойти пешком
{
	way.ok = false; way.goal = goal; way.t = R(2.5, 3.5); double best = 1e9; const auto below = [&](const V& q) { return town.Ray(V(q.x, goal.y + 2.2, q.z), DOWN, 60); };
	for (int i = 0; i < 16; i++)
	{
		const double a = i * PI_ / 8; const V d(std::cos(a), 0, std::sin(a)); V last = goal; bool edge = false;
		for (double q = 0.4; q < 18; q += 0.4) { const qd::Hit h = below(goal + d * q); if (!h) break; if (h.p.y > goal.y - 1.2) { last = h.p; continue; } edge = true; break; }
		if (!edge) continue;
		for (int j = 0; j < 4; j++) { const qd::Hit h = below(last + d * 0.1); if (!h || h.p.y < goal.y - 1.2) break; last = h.p; }
		V up = last - d * 0.2; up.y = last.y; for (double q = 0.2; q < 1.3; q += 0.15) if (const qd::Hit h = below(last - d * q); h && h.p.y > up.y + 0.25 && h.p.y < goal.y + 1.9) up = h.p; // через бортик крыши
		const V see = goal + UP * 1.1 - (up + UP * 0.9); if (town.Ray(up + UP * 0.9, see.norm(), see.len())) { const std::vector<V> r = town.Map().Path(up, goal); if (r.empty() || r.back().dist(goal) > 1.6 || r[0].dist(up) > 2) continue; } // стена между краем и целью
		for (double off : {0.45, 0.95, 1.5})
		{
			const qd::Hit g = below(last + d * off); if (!g || g.n.y < 0.6 || last.y - g.p.y < 1.8) continue;
			const V f = town.Map().Closest(g.p); if (flat(f - g.p).len() > 0.9 || std::abs(f.y - g.p.y) > 0.9) continue;
			const std::vector<V> r = town.Map().Path(pos, g.p); if (r.empty() || r.back().dist(f) > 0.6 || std::abs(r[0].y - pos.y) > 1.2) continue;
			double l = (last.y - g.p.y) * 0.7; for (size_t k_ = 1; k_ < r.size(); k_++) l += r[k_].dist(r[k_ - 1]);
			if (l < best) { best = l; way.ok = true; way.foot = g.p; way.top = up; way.n = d; } break;
		}
	}
}
V Foe::Steer(double dt)
{
	repath -= dt; way.t -= dt; const bool hunter = breed == Breed::Hunter, may = hunter || (breed == Breed::Runner && interest > 0.3 && town.CanClimb(*this));
	if (way.ok && (!may || way.goal.dist(goal) > 4 || pos.y > way.top.y - 1.5)) way.ok = false;
	if (repath <= 0)
	{
		repath = k.speed > 4 ? R(0.35, 0.6) : R(0.8, 1.4); path = town.Map().Path(pos, way.ok ? way.foot : goal); pi = 1; cut = false; lost = path.size() < 2 || path.back().dist(goal) > 1.8 || (Nimble() && std::abs(path[0].y - pos.y) > 1.2); // пешком не дойти
		if (lost && may && !way.ok && way.t <= 0 && Is({St::Chase, St::Seek}) && goal.y > pos.y + 1.8) { Plan(); if (way.ok) path = town.Map().Path(pos, way.foot); }
		if (!way.ok && Nimble() && noCut <= 0 && Is({St::Chase, St::Seek}) && interest > 0.25) // обход заметно длиннее, а путь выше свободен: напрямик
		{
			const V g = goal - pos; const double l = flat(g).len(); double len = 0; for (size_t i = 1; i < path.size(); i++) len += path[i].dist(path[i - 1]);
			cut = l > 1.5 && l < 18 && std::abs(g.y) < 2.6 && (len > l * 1.22 + 0.6 || lost) && !town.Ray(pos + UP * 2.6, flat(g).norm(), l);
		}
	}
	V t = goal; if (path.size() > 1) { const double turn = 0.2 + std::min(0.3, vel.len() * 0.05); while (pi + 1 < path.size() && flat(path[pi] - pos).len() < turn) pi++; /* медленный доходит до угла, иначе срезает его и упирается */ t = path[std::min(pi, path.size() - 1)]; }
	if (lost && Nimble() && !way.ok && !path.empty() && std::abs(path[0].y - pos.y) > 1.2) t = goal; // на крыше карты путей нет: идёт прямо
	if (way.ok) { const V o = way.foot - pos; if (flat(o).len() < 0.7 && std::abs(o.y) < 1) { climbN = way.n; planned = true; loose = 0; Go(St::Climb); return V(); } }
	noCut -= dt; probe -= dt; if (cut) t = goal;
	if (Nimble() && onGround && probe <= 0 && Is({St::Chase, St::Seek}) && (cut || stuck > 0.2 || lost))
	{
		probe = 0.1; const V f = flat(t - pos); if (f.len() > 0.7 && Obstacle(f.norm())) return V();
		if (cut && stuck > 0.5) { noCut = 3; repath = 0; }
	}
	if (!way.ok && may && (lost || path.size() > 14)) // цель выше: лезет по стене
	{
		t = goal; const V f = flat(goal - pos);
		if (goal.y > pos.y + 1 || stuck > 0.4)
		{
			V n; bool w = false; for (const V& q : {f.len() > 0.4 ? f.norm() : -climbN, -climbN}) for (double hh : {0.9, 1.7, 0.4}) if (!w && q.len2() > 0) if (const qd::Hit r = town.Ray(pos + UP * hh, q, stuck < 0.3 ? 0.95 : 1.5)) { w = true; n = r.n; }
			if (w && std::abs(n.y) >= 0.3) w = false; // скат или отлив, а не стена
			if (!w && stuck > 0.45 && bumpN.len2() > 0) { w = true; n = bumpN; bumpN = V(); } // лезет по тому, во что упёрся
			if (!w && stuck > 0.3 && climbN.len2() > 0) return cross(climbN, UP) * (std::fmod(st, 5) < 2.5 ? 1 : -1); // напротив окно: шаг вбок по карнизу
			if (w) { climbN = flat(n).norm(); planned = false; loose = 0; Go(St::Climb); return V(); }
		}
	}
	skirt -= dt; if (stuck > (Nimble() ? 0.6 : 0.4)) { hand = -hand; skirt = 0.8; stuck = 0; repath = 0; } // упёрся: обходит то с одной, то с другой стороны
	V d = flat(t - pos); if (d.len() < 0.15) return V();
	d = d.norm(); if (skirt > 0) d = d * 0.15 + cross(d, UP) * hand; for (const auto& z : town.foes) { if (z.get() == this || z->dead || z->Down()) continue; const V o = flat(pos - z->pos); const double l = o.len(); if (l < 0.95 && l > 0.01) d += o / l * ((0.95 - l) * 1.8); } // не слипаться
	return d.norm();
}
void Foe::Call() { town.hero.Jolt(0, 1, 0.8); town.At("shriek", Head(), 9, 1); town.Noise(pos, 60); town.Toast("Крикунья подняла квартал"); if (++calls < 3) town.Reinforce(calls == 1 ? 3 : 1, town.hero.pk.pos); }

// ------------------------------------------------------------------ паркур бегунов и охотников
void Foe::Hop(const V& to, double topY, double dur, const char* clip, bool up) { hop.a = pos; hop.b = to; hop.h = std::max(0.15, topY - (pos.y + to.y) * 0.5); hop.d = dur; hop.up = up; const V d = to - pos; yaw = std::atan2(d.x, d.z); vel = V(); Go(St::Hop); Act(clip, dur, 0.08); town.At("effort", Head(), -8, breed == Breed::Hunter ? 0.7 : 0.85); }
void Foe::Hopping(double dt)
{
	const double u = clampd(st / hop.d, 0, 1); const V a = hop.a, b = hop.b;
	if (hop.up) { const double q = smooth(0.78, 0.95, u); pos = V(lerp(a.x, b.x, q), lerp(a.y, b.y, smooth(0.05, 0.78, u)), lerp(a.z, b.z, q)); } else pos = lerp(a, b, u) + UP * (4 * hop.h * u * (1 - u));
	if (Door(dt)) return; // прыжок не заносит в жилой дом
	if (u < 1) return;
	vy = 0; onGround = true; fallY = b.y; repath = 0; stuck = 0; vel = Facing() * (hop.up ? 1.5 : top * 0.75); town.At("step_dirt", b, -2, 0.8);
	if (a.y - b.y > 2.2) { hold = 0.35; Go(St::Land); Act("jump_land", 0.4); } else { Go(St::Seek); interest = std::max(interest, 0.7); }
}
bool Foe::Obstacle(const V& d) // перемахнуть, залезть на край или перепрыгнуть провал
{
	const V o = pos; qd::Hit w = town.Ray(o + UP * 0.45, d, 1.15); if (!w) w = town.Ray(o + UP * 0.95, d, 1.15); if (!w) return Gap(d);
	if (std::abs(w.n.y) > 0.5) return false;
	const V n = flat(w.n).norm(); const qd::Hit f = town.Ray(V(w.p.x, o.y + 3.1, w.p.z) - n * 0.3, DOWN, 2.9); if (!f || f.n.y < 0.6) return false;
	const double rise = f.p.y - o.y; const bool h = breed == Breed::Hunter;
	if (rise < 0.35 || rise > 2.75 || town.Ray(f.p + UP * 0.1, UP, 1.1) || town.Ray(o + UP * 1.4, UP, std::max(0.1, rise - 0.1))) return false;
	if (rise < 1.45) for (double q : {1.0, 1.5, 2.0}) { const qd::Hit g = town.Ray(V(w.p.x, f.p.y + 0.5, w.p.z) - n * q, DOWN, rise + 2.4); if (g && g.n.y > 0.6 && g.p.y < f.p.y - 0.35 && !town.Ray(f.p + UP * 0.45, -n, q)) { Hop(g.p, f.p.y + 0.2, h ? 0.62 : 0.74, "climb", false); return true; } }
	Hop(f.p - n * 0.2, f.p.y, 0.55 + rise * (h ? 0.17 : 0.26), rise > 1.2 ? "climb_high" : "climb", true); return true;
}
bool Foe::Gap(const V& d)
{
	const V o = pos; if (town.Ray(o + d * 0.75 + UP * 0.5, DOWN, 2.4)) { edgeT = 0; return false; }
	for (double q : {1.8, 2.4, 3.0, 3.6, 4.2, 4.8}) { const qd::Hit g = town.Ray(o + d * q + UP * 1.2, DOWN, 4.4); if (g && g.n.y > 0.6 && !town.Ray(o + UP * 1.7, d, q)) { Hop(g.p + d * 0.1, std::max(o.y, g.p.y) + 0.55, q / 6.4 + 0.16, "jump_air", false); return true; } }
	if (goal.y > o.y + 1) return false;
	const bool deep = !town.Ray(o + d * 0.9 + UP * 0.5, DOWN, 7.5); edgeT += 0.1; if (breed == Breed::Hunter || (!deep && edgeT > 0.9)) return false; // постоит на краю и спрыгнет, если невысоко
	vel = V(); return true;
}
void Foe::Climb(double dt)
{
	const bool hunter = breed == Breed::Hunter; const double cs = hunter ? 4.4 : 2.7; Play("wallclimb", cs / 2.6);
	if (Door(dt)) return; // лазание не заносит в жилой дом
	if (planned)
	{
		Face(pos - climbN, dt * 12); pos += flat(way.foot - pos) * std::min(1.0, dt * 6); const bool lip = bool(town.Ray(pos + UP * 1.5, UP, 0.7)); if (!lip) pos += UP * (cs * dt); fallY = pos.y; vy = 0; vel = V(); // вверх только без выступа
		if (Door(dt)) return;
		if (pos.y > way.top.y - (lip ? 2.4 : 1.4)) { planned = way.ok = false; way.t = 1; Hop(way.top, way.top.y, hunter ? 0.55 : 0.8, "climb_high", true); } else if (st > 25) { way.ok = false; onGround = false; Go(St::Seek); }
		return;
	} const qd::Hit w = town.Ray(pos + UP * 0.5, -climbN, 1.1); Face(pos - climbN, dt * 12);
	if (st > (hunter ? 9 : 13) || pos.y > goal.y + 2.5) { Go(St::Seek); climbN = V(); fallY = pos.y; return; }
	if (w) { loose = 0; if (!town.Ray(pos + UP * 1.5, UP, 0.7)) pos += UP * (cs * dt) - climbN * ((w.d - 0.42) * 6 * dt); else { const V side = cross(climbN, UP); V m = side * (3 * dt); Sweep s = town.World().Move(pos + UP * 1.08, 0.3, 1.35, m); if (s.moved.len() < m.len() * 0.25) { m = -side * (3 * dt); s = town.World().Move(pos + UP * 1.08, 0.3, 1.35, m); } pos += s.moved; } } // обходит балкон сбоку, в стену не входит
	else if ((loose += dt) > 0.7) { fallY = pos.y; vy = 0; vel = climbN * -2; onGround = false; Go(St::Seek); } // стена кончилась, а опоры нет
	else { const V m = (climbN * (st > 0.4 ? -3.6 : -2.4) + UP * (st > 0.4 ? 0.8 : 2.2)) * dt; const Sweep s = town.World().Move(pos + UP * 1.08, 0.3, 1.35, m); pos += s.moved; if (st > 0.4 && town.Ray(pos + UP * 0.6, DOWN, 1.3)) { vel = climbN * -3; vy = 0; fallY = pos.y; Go(St::Seek); repath = 0; } }
	Door(dt);
}
V Foe::Face(const V& p, double w) { const V d = flat(p - pos); if (d.len() < 0.05) return V(); double a = std::atan2(d.x, d.z) - yaw; a -= 2 * PI_ * std::round(a / (2 * PI_)); yaw += a * clampd(w, 0, 1); return d.norm(); }
void Foe::Move(double dt)
{
	const V v = vel, o = pos; vel = flat(v); const double r = breed == Breed::Brute ? 0.42 : 0.3;
	if (vel.len2() > 0.001) { V m = vel * dt; for (int i = 0; i < 2; i++) { const Sweep s = town.World().Move(pos + UP * 1.08, r, 1.35, m); pos += s.moved; if (!s.ok) break; const V n = flat(s.n); if (n.len() > 0.2) bumpN = n.norm(); m = s.rest.slide(n.norm()); } }
	Door(dt); // порог жилого дома не переступают
	stuck = vel.len() > 0.25 && flat(pos - o).len() < vel.len() * dt * 0.3 ? stuck + dt : 0; const bool h = breed == Breed::Hunter; const double safe = h ? 9 : breed == Breed::Runner ? 7.6 : 3.2;
	if (breed == Breed::Walker) for (const auto& z : town.foes) if (z.get() != this && !z->dead && !z->Down() && z->breed == Breed::Walker && std::abs(z->pos.y - pos.y) < 1.2) { const V away = flat(pos - z->pos); const double gap = away.len(); if (gap < 0.58) { const V off = gap > 1e-4 ? away / gap : V(std::cos(id * 2.4), 0, std::sin(id * 2.4)); V m = off * (0.58 - gap); for (int i = 0; i < 2; i++) { const Sweep s = town.World().Move(pos + UP * 1.08, r, 1.35, m); pos += s.moved; if (!s.ok) break; const V wall = flat(s.n); m = s.rest.slide(wall.len() > 0.2 ? wall.norm() : off); } } } // бродяги стоя и на ходу не входят друг в друга
	if (breed == Breed::Walker) Door(dt); // толпа не проталкивает соседа внутрь
	const qd::Hit g = town.Ray(pos + UP * 0.55, DOWN, 0.55 + (onGround ? 0.45 : std::max(0.05, -vy * dt)));
	if (g && vy <= 0)
	{
		const double fell = fallY - g.p.y;
		if (!onGround && fell > 1.3 && fell <= safe && Is({St::Chase, St::Seek, St::Wander, St::Idle})) { hold = fell < 3.5 ? 0.35 : h ? 0.6 : 1; Go(St::Land); Act(fell < 3.5 ? "jump_land" : "land_hard", hold * 1.2, 0.05); vel *= 0.4; town.At("thud", g.p, -8, 1); }
		if (!onGround && fell > safe) { hp -= fell * 9; if (hp <= 0) { Die(UP * 0.1, 0.5, pos); return; } if (!h) { Knock(V(v.x, -1, v.z), pos); return; } }
		pos.y = g.p.y; vy = 0; onGround = true; fallY = g.p.y;
	}
	else { onGround = false; vy -= 15 * dt; pos.y += vy * dt; if (pos.y < -12) { dead = true; town.Killed(*this); gone = true; } }
}
bool Foe::Door(double dt) // выталкивает быстрее бега охотника и срывает путь внутрь
{
	const bool air = Is({St::Hop, St::Climb}); const Home* hm = town.Shelter(pos, air ? 0.0 : 0.35); if (!hm || pos.y > hm->lo.y + 2.35) return false; // крыша дома не комната; лазание по наружной стене не считать входом
	const V q(clampd(pos.x, hm->lo.x, hm->hi.x), pos.y, clampd(pos.z, hm->lo.z, hm->hi.z)); const V d = flat(hm->out - q); if (d.len2() > 1e-12) pos += d.norm() * std::min(d.len(), 12 * dt);
	repath = 0; if (Is({St::Chase, St::Hop, St::Climb})) { planned = false; climbN = V(); Go(St::Seek); } return true;
}

// ------------------------------------------------------------------ поза
void Foe::Frame(double dt)
{
	if (rag.active) { if (!rag.settled || dieT < 0.1) { const X m = Model(); rag.Apply(*pose.rig, m.inv(), sc, pose); } return; }
	anim.Tick(shocked > 0 ? 0 : dt, pose);
	if (blendT < 1) { blendT = std::min(1.0, blendT + dt / 0.45); const double q = smooth(0, 1, blendT); for (int i = 0; i < BONES; i++) pose.local[i].q = slerp(snap[i].q, pose.local[i].q, q); pose.local[HIPS].p = lerp(snap[HIPS].p, pose.local[HIPS].p, q); pose.Solve(); if (state == St::Getup && st < 1.2) return; }
	if (state == St::Getup) return; // сутулость не включать, пока клип вставания не кончился
	body.Apply(pose, Model(), sc, dt);
}
static const double HOOK[3][7] = {{0.95, 0.12, -0.35, 0.35, 0.9, 0.1, 0.6}, {0.5, 0.42, 0.85, 0.05, 0.25, 1, -0.1}, {-0.55, 0.05, 0.75, -0.95, 0, 0.35, -0.65}}, CHOP[3][7] = {{0.35, 0.95, 0.05, 0.1, 0.75, -0.65, 0}, {0.05, 0.12, 1, 0, -0.05, 1, 0}, {-0.05, -0.75, 0.65, -0.1, -0.85, 0.5, 0}};
static V BoneDir(const Pose& p, int b) { const int e = b == UARM_L ? FARM_L : b == UARM_R ? FARM_R : b == FARM_L ? HAND_L : HAND_R; return p.g[e].p - p.g[b].p; }
void FoePose::Apply(Pose& p, const X& model, const V& sc, double dt)
{
	if (!active) return;
	t += dt; const double keep = hunch; if (swingW > 0 && !over && !smallHead) hunch = lerp(hunch, -0.06, swingW); // для крюка распрямляется
	Bend(p, dt); hunch = keep; Feet(p, model, sc, dt); swingW = toward(swingW, swing >= 0 && swing < 1.6 ? 1 : 0, dt * (swing >= 0 ? 9 : 4)); if (swingW > 0 && swing >= 0) Swing(p);
	if (swing >= 0) for (int s = 0; s < 2; s++) { const auto W = [&](const V& q) { return model.at(V(q.x * sc.x, q.y * sc.y, q.z * sc.z)); }; const V e = p.g[s ? FARM_R : FARM_L].p, h = p.g[s ? HAND_R : HAND_L].p; elbows[s] = W(e); tips[s] = W(h + (h - e).norm() * 0.13); }
}
void FoePose::Swing(Pose& p)
{
	const double a = swing / 0.7, rest = swing < 0.7 ? smooth(0, 0.55, a) : 1; const double (*key)[7] = over ? CHOP : HOOK; int i = 0; double f = 0; if (swing >= 0.98) { i = 1; f = smooth(0.98, 1.25, swing); } else if (swing >= 0.7) f = std::pow(clampd((swing - 0.7) / 0.28, 0, 1), 1.4);
	const double w = swingW * rest;
	for (int s = -1; s <= 1; s += 2)
	{
		if (!over && s != side) continue;
		const int ua = s < 0 ? UARM_L : UARM_R, fa = s < 0 ? FARM_L : FARM_R; const double sd = p.g[ua].p.x >= 0 ? 1 : -1;
		if (s == side) p.Turn(CHEST, Euler(V((over ? 0.34 : 0.06) * (i == 0 ? f : 1), sd * lerp(key[i][6], key[i + 1][6], f), 0) * w));
		for (int q = 0; q < 2; q++) { const double *m = key[i] + q * 3, *n = key[i + 1] + q * 3; V d = slerpDir(V(m[0], m[1], m[2]).norm(), V(n[0], n[1], n[2]).norm(), f); d.x *= sd; if (smallHead && !over) d.y -= 0.34 * (i == 0 ? f : 1 - f); const int b = q ? fa : ua; p.Aim(b, BoneDir(p, b), d, w); }
	}
}
void FoePose::Feet(Pose& p, const X& model, const V& sc, double dt) // стопы стоят на месте и переставляются шагом, а не едут
{
	const double was = lockW; lockW = toward(lockW, lock ? 1 : 0, dt * 7); if (lockW <= 0) return;
	const X inv = model.inv();
	for (int s = 0; s < 2; s++)
	{
		const int fi = s ? FOOT_R : FOOT_L; const X g = p.g[fi]; const V a = model.at(V(g.p.x * sc.x, g.p.y * sc.y, g.p.z * sc.z)); V to = a; if (was <= 0 || a.dist(pin[s]) > 1.2) { pin[s] = a; step[s] = 1; }
		if (step[s] < 1) { step[s] = std::min(1.0, step[s] + dt / 0.19); const double k = smooth(0, 1, step[s]); to = lerp(from[s], a, k); to.y = a.y + 0.09 * std::sin(k * PI_); if (step[s] >= 1) pin[s] = a; }
		else if (a.y - model.p.y > 0.19) pin[s] = a; // нога и так поднята движением
		else { if (flat(a - pin[s]).len() > 0.2 && step[1 - s] >= 1) { from[s] = pin[s]; step[s] = 0; } to = pin[s]; to.y = a.y; }
		const V l = inv.at(to); p.Ik(s ? THIGH_R : THIGH_L, s ? SHIN_R : SHIN_L, fi, V(l.x / sc.x, l.y / sc.y, l.z / sc.z), V(s ? -0.1 : 0.1, 0.2, 1), lockW, false); X n = p.g[fi]; n.q = g.q; p.Set(fi, n);
	}
}
void FoePose::Bend(Pose& p, double dt)
{
	flinch = lerp(flinch, V(), decay(7, dt)); const double lz = 1 - reach * 0.5; const auto rot = [&](int b, double x, double y, double z) { p.Turn(b, Euler(V(x, y, z))); };
	rot(HIPS, 0, 0, hip); rot(SPINE, hunch * 0.6 + flinch.x * 0.5 + lean.x, flinch.y * 0.6 + lean.y * lz, std::sin(t * 0.9) * 0.05 + lean.z * lz); rot(CHEST, hunch * 0.7 + flinch.x, flinch.y, flinch.z + std::sin(t * 1.3) * 0.04);
	rot(NECK, -hunch * 0.6, -lean.y * 0.8 * lz, tilt * 0.4 - lean.z * 0.6 * lz); rot(HEAD, -hunch * 0.5 + flinch.x * 1.5 + std::sin(t * 23) * twitch * 0.12, flinch.y * 1.4 + std::sin(t * 0.7) * 0.25 * (1 - reach), tilt + std::sin(t * 31) * twitch * 0.1);
	if (weep > 0.01) { rot(CHEST, 0.28 * weep + std::sin(t * 5.2) * 0.035 * weep, 0, 0); rot(HEAD, 0.42 * weep, 0, 0); }
	if (wail > 0.01) { rot(CHEST, -0.3 * wail, 0, 0); rot(HEAD, -0.5 * wail + std::sin(t * 40) * 0.05 * wail, 0, 0); }
	if (weep > 0.01 || wail > 0.01) // руки к лицу, когда плачет; разведены, когда кричит
	{
		const V hd = p.g[HEAD].p; const double k = std::max(weep, wail);
		for (int s = 0; s < 2; s++) { const int a = s ? UARM_R : UARM_L, f = s ? FARM_R : FARM_L; const double sd = p.g[a].p.x >= 0 ? 1 : -1; p.Aim(a, BoneDir(p, a), lerp(V(sd * 0.3, -0.72, 0.62), V(sd * 0.85, -0.45, -0.1), wail), k); const V face = (hd + V(sd * 0.05, 0.05, 0.13) - p.g[f].p).norm(); p.Aim(f, BoneDir(p, f), lerp(face, V(sd * 0.35, 0.8, 0.45).norm(), wail), k); }
		return;
	}
	const double t0 = tilt; const double rc0 = std::max(reach, 0.3 + std::sin(t * 0.6) * 0.06); // даже в покое руки висят впереди
	for (int i = 0; i < 2; i++) { const double s = i ? 1 : -1, rc = rc0 * lerp(arm[i], 1, reach); const int a = i ? UARM_R : UARM_L, f = i ? FARM_R : FARM_L; p.Aim(a, BoneDir(p, a), V(-s * 0.12, (s > 0) == (t0 > 0) ? -0.05 : -0.55, 1) + V(std::sin(t * 1.7 + s) * 0.12, std::sin(t * 2.3 + s * 1.4) * 0.16, 0), rc * 0.62); p.Aim(f, BoneDir(p, f), V(s * 0.08, 0.28 + std::sin(t * 2.9 + s * 2) * 0.26, 1), rc * 0.55); }
}
}
