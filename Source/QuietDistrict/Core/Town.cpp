#include "Town.h"
namespace qd
{
Town::Town(const TriWorld& w, const Nav& n, const std::map<std::string, Rig>& pp, const V& s) : hero(w, *this, pp.at("player")), safe(s), world(w), nav(n), people(pp) {}
void Town::Rebuild() { list.clear(); for (const auto& f : foes) list.push_back(f.get()); }
Foe& Town::Spawn(Breed b, const V& p) { foes.push_back(std::make_unique<Foe>(*this, b, p, nextId++)); Rebuild(); return *foes.back(); }
void Town::Respawn(const V& p, double y) { foes.clear(); blobs.clear(); thrown.clear(); Rebuild(); hero.Spawn(p, y); hero.frozen = false; uv = 100; uvOn = false; slowT = stopT = 0; immune = IMMUNE; job = {}; dark = Night(); Restock(); for (Stash& s : loot.boxes) s.lid = 0; if (populate) Fill(); }
void Town::Fresh() { const int b[ITEMS] = {2, 1, 1, 1, 0, 1}; for (int i = 0; i < ITEMS; i++) bag[i] = b[i]; lures = 3; kills = 0; hero.wear = 100; hero.volts = 0; } // обычная смерть сумку не трогает
int Town::Attackers() const { int n = 0; for (const auto& f : foes) n += f->state == St::Attack; return n; }
bool Town::CanClimb(const Foe& f) const { int n = 0; for (const auto& q : foes) n += q.get() != &f && q->breed == Breed::Runner && (q->state == St::Climb || q->pos.y > f.pos.y + 2.5); return n < 2; } // на крышу разом лезут не больше двух бегунов
void Town::Killed(Foe& f)
{
	kills++;
	switch (f.breed)
	{
	case Breed::Brute: Toast("Громила убит"); break; case Breed::Screamer: Toast("Крикунья замолчала"); break; case Breed::Hunter: Toast("Охотник убит"); break; case Breed::Spitter: Toast("Плевун убит"); return; case Breed::Runner: Toast("Бегун убит"); return; default: Toast("Бродяга убит"); return;
	}
	Slow(0.3, 0.9); hero.hp = std::min(100.0, hero.hp + 15);
}
void Town::Noise(const V& p, double r) { noiseShow = std::max(noiseShow, r); if (Safe(p)) return; if (Night()) r *= 1.35; for (const auto& f : foes) { const double d = f->pos.dist(p); if (d < r * (f->breed == Breed::Hunter ? 1.5 : 1)) f->Hear(p, 1 - d / (r * 1.5)); } }
void Town::ParkourSfx(const Event& e)
{
	static const char* Step[7] = {"step_concrete", "step_concrete", "step_cloth", "step_dirt", "step_foliage", "step_metal", "step_wood"}; const char* s = Step[int(e.s)];
	switch (e.k)
	{
	case Ev::Step: Sfx(s, e.quiet ? -26 : lerp(-19, -9, clampd(e.speed / 7, 0, 1))); break;
	case Ev::Land:
		Sfx(s, -7); if (e.drop > 1) Sfx("thud", clampd(-18 + e.drop * 2.6, -18, -3)); if (e.drop > 2.2) Sfx("effort", -8);
		if (e.land == Land::Cushion) { Sfx("step_foliage", -3, 0.6); Sfx("step_cloth", 0, 0.5); } break;
	case Ev::Jump: case Ev::WallJump: case Ev::Hop: case Ev::WallRun: Sfx(s, -10); break;
	case Ev::Vault: Sfx(s, -9); Sfx("step_cloth", -8); break;
	case Ev::Mantle: case Ev::Catch: Sfx("thud", -14); Sfx(s, -11); Sfx("effort", -10); break;
	case Ev::Grab: Sfx("step_metal", -12, 1.3); Sfx("step_cloth", -8); break;
	case Ev::Rung: Sfx("step_metal", -20, 1.3); break;
	case Ev::WallKick: Sfx(s, -7, 0.9); Sfx("effort", -11); break;
	case Ev::Leap: Sfx("step_cloth", -8, 0.8); Sfx(s, -14); break;
	case Ev::Slide: Sfx("step_dirt", -7, 0.7); Sfx("step_cloth", -8, 0.6); break;
	case Ev::Zip: Sfx("step_metal", -8, 1.5); break;
	case Ev::Bump: Sfx("thud", -10); break; default: break;
	}
}
void Town::Reinforce(int n, const V& c)
{
	for (int i = 0; i < n && foes.size() <= 32; i++) for (int tr = 0; tr < 24; tr++)
	{
		const double an = R(0, 2 * PI_), r = R(22, 40); const V q(c.x + std::cos(an) * r, c.y > -2 ? 0.1 : c.y, c.z + std::sin(an) * r), p = nav.Closest(q); if (std::abs(p.y - q.y) > 1 || p.dist(q) > 5 || p.dist(hero.pk.pos) < 10 || Seen(p)) continue; // в кадр не ставить
		Spawn(i < 2 ? Breed::Runner : Breed::Walker, p + UP * 0.05).Hear(c, 1); break;
	}
}
bool Town::Seen(const V& p) const { const V h = p + UP * 1.3 - hero.camP; return h.norm().dot(hero.camQ.rot(V(0, 0, -1))) > 0.45 && !Ray(hero.camP, h.norm(), h.len() - 0.4); }
Foe* Town::Ring(Breed b, double lo, double hi, bool hidden)
{
	const V me = hero.pk.pos;
	for (int i = 0; i < 40; i++)
	{
		const double an = R(0, 2 * PI_); V q = me + V(std::cos(an), 0, std::sin(an)) * R(lo, hi); q.y = me.y < -2 ? -6 : R(0, 1) < 0.8 || me.y < 3 ? 0.2 : me.y - R(0, 4); const V p = nav.Closest(q); const double d = p.dist(me);
		if (d < lo || d > hi * 1.3 || std::abs(p.x) > 78 || std::abs(p.z) > 78 || p.dist(safe) < 11 || Shelter(p, 8) || !Ray(p + UP * 0.5, DOWN, 1) || (hidden && Seen(p))) continue; // скрытый не встаёт в кадр
		return &Spawn(b, p + UP * 0.05);
	}
	return nullptr;
}
void Town::Fill() { for (int i = 0; i < 7; i++) Ring(Breed::Walker, 13, 34, false); for (int i = 0; i < 9; i++) Ring(R(0, 1) < 0.85 ? Breed::Walker : Breed::Runner, 28, 60, false); }
void Town::Populate(double dt)
{
	spawnT -= dt; bruteT -= dt; if (spawnT > 0 || !populate) return;
	spawnT = 0.35; const V me = hero.pk.pos; const bool night = Night(); int n[6] = {}, plain = 0, all = 0;
	for (auto& f : foes) { if (f->dead) continue; const double d = f->pos.dist(me); if (d > 95 || (f->breed == Breed::Hunter && !night && d > 18)) { f->gone = true; continue; } if (d > 78) continue; n[int(f->breed)]++; all++; plain += f->breed != Breed::Hunter; } // тела рисуют до 95 м
	if (all > 34) return;
	if (plain < 20) { Ring(R(0, 1) < (night ? 0.58 : 0.8) ? Breed::Walker : Breed::Runner, plain < 9 ? 18 : 30, 62, true); return; }
	if (me.y < -2) return;
	if (n[int(Breed::Runner)] < (night ? 5 : 2) && R(0, 1) < 0.2) { Ring(Breed::Runner, 30, 60, true); return; }
	if (night && n[int(Breed::Hunter)] < 4) { Ring(Breed::Hunter, 34, 60, true); return; }
	if (!n[int(Breed::Screamer)] && R(0, 1) < 0.02) { Ring(Breed::Screamer, 30, 60, true); return; }
	if (n[int(Breed::Spitter)] < 2 && R(0, 1) < 0.03) { Ring(Breed::Spitter, 26, 55, true); return; }
	if (bruteT < 0 && !n[int(Breed::Brute)]) { bruteT = 75; Ring(Breed::Brute, 30, 60, true); }
}

// ------------------------------------------------------------------ плевки, петарды, ультрафиолет
void Town::Spit(const V& a, const V& b) { const V d = b - a; const double T = clampd(flat(d).len() / 14, 0.18, 1.3); blobs.push_back({a, V(d.x / T, d.y / T + 4.9 * T, d.z / T)}); At("swing", a, 0, 0.55); }
void Town::Blobs(double dt)
{
	for (size_t i = 0; i < blobs.size();)
	{
		Blob& b = blobs[i]; b.t += dt; b.v.y -= 9.8 * dt; const V go = b.v * dt; const double l = go.len(); const Hit h = Ray(b.p, go / std::max(l, 1e-9), l + 0.05); bool end = b.t > 4;
		const Parkour& p = hero.pk; const V a = p.pos + UP * 0.25, c = a + UP * (p.mode == Mode::Crouch || p.mode == Mode::Slide || p.mode == Mode::Roll ? 0.6 : 1.4); const V q = b.p + go * 0.5, s = c - a; const double u = clampd((q - a).dot(s) / s.len2(), 0, 1);
		if (q.dist(a + s * u) < 0.42 && hero.SinceDodge() > 0.34) { const V from = b.p - b.v.norm() * 2; if (!Safe(p.pos)) hero.Hurt(14, from, 1.5); p.grounded ? void(hero.pk.slow = 0.45) : void(); cues.push_back({Cue::Splash, "", q, -b.v.norm(), 1, 1, true}); end = true; }
		else if (h) { cues.push_back({Cue::Splash, "", h.p, h.n}); At("step_dirt", h.p, 0, 0.6); end = true; }
		b.p += go; if (end) blobs.erase(blobs.begin() + long(i)); else i++;
	}
}
bool Town::Throw(const V& p, const V& v) { if (lures <= 0) { Toast("Петарды кончились"); return false; } lures--; thrown.push_back({p, v}); Sfx("swing", -9); return true; }
void Town::Lures(double dt)
{
	for (size_t i = 0; i < thrown.size();)
	{
		Lure& l = thrown[i]; l.t += dt; l.v.y -= 9.8 * dt; const V go = l.v * dt; const double n = go.len(); if (const Hit h = Ray(l.p, go / std::max(n, 1e-9), n + 0.05)) { l.p = h.p + h.n * 0.05; l.v = (l.v - h.n * (l.v.dot(h.n) * 1.35)) * 0.6; } else l.p += go;
		if (l.t > 2.1 + l.bangs * 0.27) { At("bang", l.p, 8, 1); Sparks(l.p, UP); Noise(l.p, 42); if (!Safe(l.p)) { const double rad = 42 * (Night() ? 1.35 : 1); for (const auto& z : foes) { const double dist = z->pos.dist(l.p); if (dist < rad * (z->breed == Breed::Hunter ? 1.5 : 1)) z->Hear(l.p, 1); } } l.bangs++; } // хлопок срывает и погоню
		if (l.bangs >= 4) thrown.erase(thrown.begin() + long(i)); else i++;
	}
}
bool Town::ToggleUv() { if (!uvOn && uv < 12) { Toast("Ультрафиолет разряжен"); return false; } uvOn = !uvOn; Sfx("ui", -4, uvOn ? 1.5 : 1.2); return uvOn; }
void Town::Light(double dt)
{
	uvLock -= dt; if (uvOn) { uv -= 20 * dt; uvLock = 1; if (uv <= 0) { uv = 0; uvOn = false; uvLock = 2.5; Sfx("ui", -4, 0.8); } } else if (uvLock <= 0) uv = std::min(100.0, uv + (Safe(hero.pk.pos) ? 40 : 9) * dt);
	const V f = hero.camQ.rot(V(0, 0, -1)); const bool night = Night();
	for (const auto& z : foes)
	{
		if (z->dead || !(z->breed == Breed::Hunter || (night && z->breed == Breed::Runner))) continue;
		const V d = z->pos + UP * 1.2 - hero.camP; const double l = d.len(); const bool beam = uvOn && l < 13 && (l < 0.8 || d.norm().dot(f) > 0.92) && !Ray(hero.camP, d.norm(), l - 0.3), home = Lamps(z->pos); // у убежища свои лампы
		if (beam || home) z->Scorch(dt, beam);
	}
}

void Town::Step(double dt)
{
	hour += dayLen > 0 ? dt * 24 / dayLen : 0; if (hour >= 24) hour -= 24;
	if (before) before(dt);
	noiseShow = std::max(0.0, noiseShow - dt * 16); hero.Tick(dt); Hands(dt); Light(dt); Infect(dt);
	for (size_t i = 0; i < foes.size(); i++) foes[i]->Tick(dt); // во время обхода могут появиться новые
	Blobs(dt); Lures(dt); Populate(dt);
	const size_t n = foes.size(); foes.erase(std::remove_if(foes.begin(), foes.end(), [](const std::unique_ptr<Foe>& f) { return f->gone; }), foes.end()); if (n != foes.size()) Rebuild();
}
void Town::Tick(double real)
{
	double dt = std::min(real, 0.1); if (stopT > 0) { stopT -= dt; dt *= 0.06; } else if (slowT > 0) { slowT -= dt; dt *= slowK; }
	constexpr double S = 1.0 / 60; acc += dt; while (acc >= S) { acc -= S; Step(S); }
	hero.Frame(dt, acc / S); for (const auto& f : foes) if (f->pos.dist(hero.pk.pos) < 100) f->Frame(dt);
}
}
