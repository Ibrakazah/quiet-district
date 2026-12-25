// Проверка заражённых, боя и жизни города без Unreal, на настоящей карте.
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
static int bad = 0;
static void Say(bool ok, const char* what, const std::string& more = "") { bad += !ok; printf("%s %s%s%s\n", ok ? "ok  " : "FAIL", what, more.empty() ? "" : ": ", more.c_str()); }
template <class... A> static std::string F(const char* f, A... a) { char b[400]; snprintf(b, sizeof b, f, a...); return b; }
static std::vector<char> Read(const char* n) { std::ifstream f(n, std::ios::binary); return {(std::istreambuf_iterator<char>(f)), {}}; }
static bool Fin(const V& v) { return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z); }
static const double DT = 1.0 / 60;
static int Count(const Town& t, Cue::Kind k, const char* n = nullptr) { int c = 0; for (const Cue& q : t.cues) c += q.kind == k && (!n || q.name == n); return c; }
static void Go(Town& t, double secs, const std::function<bool()>& f = nullptr) { for (double s = 0; s < secs; s += DT) { t.Tick(DT); if (f && f()) break; } }
static void LookAt(Town& t, const V& p) { const V d = p - t.hero.camP; const double y = std::atan2(-d.x, -d.z), e = std::atan2(d.y, flat(d).len()); double a = y - t.hero.yaw; a -= 2 * PI_ * std::round(a / (2 * PI_)); t.hero.yaw += a; t.hero.pitch = e; t.hero.pk.yaw = t.hero.yaw; }

int main(int, char** a)
{
	TriWorld w; auto b = Read(a[1]); w.Load(b.data(), b.size()); Nav nav; b = Read(a[2]); if (!nav.Load(b.data(), b.size())) { puts("нет карты путей"); return 1; }
	const auto kb = Read(a[3]); std::vector<float> keys(kb.size() / 4); std::memcpy(keys.data(), kb.data(), keys.size() * 4);
	std::ifstream g(a[4]); double fps; int np; g >> fps >> np; int par[BONES]; for (int& i : par) g >> i;
	std::map<std::string, Rig> people;
	for (int i = 0; i < np; i++)
	{
		std::string who; int nc; g >> who >> nc; Rig& r = people[who]; r.keys = &keys; r.fps = fps;
		for (int k = 0; k < BONES; k++) { r.parent[k] = par[k]; X& x = r.rest[k]; g >> x.q.x >> x.q.y >> x.q.z >> x.q.w >> x.p.x >> x.p.y >> x.p.z; }
		for (int k = 0; k < nc; k++) { std::string n; Clip c; int l; g >> n >> c.at >> c.frames >> c.len >> l; c.loop = l; r.clips[n] = c; }
		r.Finish();
	}
	V spawn, safe; double yaw; g >> spawn.x >> spawn.y >> spawn.z >> yaw >> safe.x >> safe.y >> safe.z; if (!g) { puts("не прочитаны люди"); return 1; }
	Town t(w, nav, people, safe); t.populate = false; const V street = Arena(w, nav); printf("улица %.1f %.1f %.1f, убежище %.1f %.1f %.1f\n", street.x, street.y, street.z, safe.x, safe.y, safe.z);
	int nh = 0; g >> nh; for (int i = 0; i < nh; i++) { Home h; for (V* q : {&h.lo, &h.hi, &h.out, &h.bed, &h.man}) g >> q->x >> q->y >> q->z; t.homes.push_back(h); }
	{ const auto t0 = std::chrono::steady_clock::now(); const Loot l = PlaceLoot(w, nav, t.homes); const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(); Solid(w, l, t.homes); w.Build(); const double all = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(); t.loot = l; std::map<int, int> k; int low = 0, high = 0, under = 0; for (const Stash& q : l.boxes) { k[int(q.kind)]++; under += q.p.y < -2; low += std::abs(q.p.y) < 0.5; high += q.p.y > 8; } Say(l.boxes.size() >= 45 && l.drops.size() >= 60, "добыча разложена", F("ящиков %d шкафов %d сумок %d инструментов %d, внизу %d, на земле %d, на крышах %d, мелочи %d, %.0f мс, с пересборкой %.0f", k[0], k[1], k[2], k[3], under, low, high, int(l.drops.size()), ms, all)); }
	const auto around = [&](const V& c, double r) { for (int i = 0; i < 64; i++) { const V q = c + V(std::cos(i * 0.4), 0, std::sin(i * 0.4)) * r, p = nav.Closest(q); if (p.dist(q) < 1 && !w.Ray(c + UP * 1.4, (p - c).norm(), p.dist(c)) && w.Ray(p + UP, DOWN, 1.5)) return p + UP * 0.05; } printf("нет места в %.0f м\n", r); return c; };
	const auto clear = [&](double h = 15.5) { t.Respawn(street, 0); t.cues.clear(); t.hour = h; t.hero.god = false; Go(t, 0.3); };

	// 1. бродяга слышит, приходит и бьёт рукой
	clear(); { Foe& f = t.Spawn(Breed::Walker, around(street, 9)); Go(t, 0.5); t.Noise(t.hero.pk.pos, 30); double hit = -1, s = 0; Go(t, 25, [&] { s += DT; if (t.hero.hp < 100) hit = s; return hit > 0; }); Say(hit > 0, "бродяга дошёл и ударил", F("через %.1f с, здоровье %.0f, до него %.2f м", hit, t.hero.hp, f.pos.dist(t.hero.pk.pos))); }
	// 2. удар мимо, если отойти
	{ int att = 0, hurt = 0; for (int i = 0; i < 8; i++) { clear(); Foe& f = t.Spawn(i % 2 ? Breed::Runner : Breed::Walker, around(street, 3)); double hp = 100; Go(t, 0.2); t.Noise(t.hero.pk.pos, 20); bool on = false; Go(t, 14, [&] { if (f.state == St::Attack && !on) { on = true; att++; } if (on) t.hero.want.f = -1, t.hero.want.sprint = true, t.hero.pk.yaw = t.hero.yaw; LookAt(t, f.Head()); return on && f.state != St::Attack; }); hurt += t.hero.hp < hp && f.breed == Breed::Walker; t.hero.want = Input(); } Say(att >= 7 && !hurt, "отошёл назад: рука бродяги проходит мимо", F("атак %d, попаданий %d", att, hurt)); }
	// 3. бой: герой убивает бродягу, бегуна и громилу
	for (Breed br : {Breed::Walker, Breed::Runner, Breed::Brute}) { clear(); t.hero.god = true; Foe& f = t.Spawn(br, around(street, 3)); double s = 0; int swings = 0, dodges = 0; St was = f.state; Go(t, 60, [&] { s += DT; if (f.dead) return true; LookAt(t, f.Head()); const double d = f.pos.dist(t.hero.pk.pos); t.hero.want = Input(); t.hero.want.f = d > 1.5 ? 1 : 0; if (d < 2.3 && std::fmod(s, 0.6) < DT) { t.hero.Attack(); t.hero.Release(); swings++; } if (f.state == St::Dodge && was != St::Dodge) dodges++; was = f.state; return false; }); t.hero.want = Input(); Say(f.dead, br == Breed::Walker ? "герой убил бродягу" : br == Breed::Runner ? "герой убил бегуна" : "герой убил громилу", F("%.1f с, ударов %d, увернулся %d, осталось %.0f", s, swings, dodges, f.hp)); }
	// 4. падение и подъём
	{ int up = 0, n = 0; double worst = 0, sunk = 0, flew = 0, down = 0; for (int i = 0; i < 12; i++) { clear(); Foe& f = t.Spawn(i % 3 == 2 ? Breed::Hunter : Breed::Walker, around(street, 6)); Go(t, 0.3); const V p0 = f.pos; const V d = V(std::cos(i * 1.7), 0, std::sin(i * 1.7)); f.Hit(12, d, 9.5, HitKind::Heavy); n++; double s = 0; bool fell = f.state == St::Down; double low = 9; Go(t, 9, [&] { s += DT; if (f.state == St::Down) { low = std::min(low, f.Hips().y); down = std::max(down, s); } if (f.state == St::Getup) flew = std::max(flew, flat(f.pos - p0).len()); return f.state != St::Down && f.state != St::Getup; }); up += fell && !f.dead && f.onFeet(); worst = std::max(worst, s); sunk = std::max(sunk, p0.y - low); } Say(up == n && sunk < 0.05 && flew < 2.6, "сбитые падают рядом и встают", F("%d из %d, лежат до %.1f с, встают за %.1f с, отлетают до %.1f м, ниже земли %.2f", up, n, down, worst, flew, sunk)); }
	// 5. кости не растягиваются в падении
	{ clear(); Foe& f = t.Spawn(Breed::Walker, around(street, 6)); Go(t, 0.3); const auto L = [&](int p, int c) { return f.pose.g[p].p.dist(f.pose.g[c].p); }; const double l0 = L(THIGH_L, SHIN_L), l1 = L(UARM_R, FARM_R), l2 = L(SPINE, CHEST); f.Hit(999, V(1, 0, 0), 6, HitKind::Heavy); double e = 0; bool fin = true; Go(t, 5, [&] { e = std::max({e, std::abs(L(THIGH_L, SHIN_L) - l0), std::abs(L(UARM_R, FARM_R) - l1), std::abs(L(SPINE, CHEST) - l2)}); for (int i = 0; i < BONES; i++) fin = fin && Fin(f.pose.g[i].p); return false; }); Say(e < 0.02 && fin && f.dead, "тело цело после смерти", F("разница длины %.3f м, голова над землёй %.2f", e, f.Head().y - street.y)); }
	// 6. бегун добирается до крыши
	{ int ok = 0; std::string more; for (const V& r : {V(35, 25.2, -35), V(-40.4, 12.8, -30.6), V(-13, 12.6, 53)}) for (Breed br : {Breed::Runner, Breed::Hunter}) { clear(22); t.safe = V(500, 0, 500); t.hero.god = true; t.hero.Spawn(r, 0); Go(t, 0.5); const V at = t.hero.pk.pos; V q = nav.Closest(V(r.x, 0.2, r.z) + V(14, 0, 9)); Foe& f = t.Spawn(br, q + UP * 0.05); double s = 0, best = 99; std::set<int> st; Go(t, 60, [&] { s += DT; if (std::fmod(s, 1) < DT) f.Hear(at, 1); st.insert(int(f.state)); best = std::min(best, f.pos.dist(t.hero.pk.pos)); return best < 2.2; }); ok += best < 2.2; more += F("%s%s %.0fс/%.1fм%s", more.empty() ? "" : ", ", br == Breed::Runner ? "бегун" : "охотник", s, best, st.count(int(St::Climb)) ? " стена" : ""); t.safe = safe; } Say(ok >= 5, "добираются до крыши", more); }
	// 7. ультрафиолет
	{ clear(22); t.hero.god = true; Foe& f = t.Spawn(Breed::Hunter, around(street, 9)); Go(t, 0.4); t.Noise(street, 40); double s = 0; Go(t, 6, [&] { s += DT; LookAt(t, f.Head()); return f.pos.dist(t.hero.pk.pos) < 4; }); const double d0 = f.pos.dist(t.hero.pk.pos); t.ToggleUv(); bool burn = false; Go(t, 2, [&] { LookAt(t, f.pos + UP * 1.2); burn = burn || f.state == St::Burn; return false; }); if (t.uvOn) t.ToggleUv(); double far = 0; Go(t, 3, [&] { far = std::max(far, f.pos.dist(t.hero.pk.pos)); return false; }); Say(burn && far > d0 + 3, "охотник бежит от ультрафиолета", F("был в %.1f м, ушёл на %.1f м, заряд %.0f, здоровье %.0f", d0, far, t.uv, f.hp)); }
	// 8. плевун
	{ clear(); Foe& f = t.Spawn(Breed::Spitter, around(street, 11)); Go(t, 0.4); t.Noise(street, 40); int fly = 0; double close = 99; Go(t, 14, [&] { fly = std::max(fly, int(t.blobs.size())); close = std::min(close, f.pos.dist(t.hero.pk.pos)); return t.hero.hp < 100; }); Say(t.hero.hp < 100 && fly > 0 && close > 3, "плевун попадает издалека", F("здоровье %.0f, ближе %.1f м не подходил, брызг %d", t.hero.hp, close, Count(t, Cue::Splash))); }
	// 9. крикунья зовёт
	{ clear(); t.hero.god = true; t.Spawn(Breed::Screamer, around(street, 11)); Go(t, 0.4); t.Noise(street, 40); Go(t, 12, [&] { return t.foes.size() > 1; }); Say(t.foes.size() > 1, "крикунья подняла подмогу", F("заражённых %d", int(t.foes.size()))); }
	// 10. убежище: внутри не трогают
	{ clear(22); t.hero.Spawn(safe, 0); Go(t, 0.5); int n = 0; for (int i = 0; i < 3; i++) { Foe& f = t.Spawn(Breed::Hunter, nav.Closest(V(safe.x + 12 + i, 0.2, safe.z + 8)) + UP * 0.05); f.Hear(safe, 1); n++; } Go(t, 25); Say(t.hero.hp > 99, "в убежище не достают", F("охотников %d, здоровье %.0f", n, t.hero.hp)); }
	// 11. три минуты живого города
	for (double h : {15.0, 22.0})
	{
		t.populate = true; t.hour = h; t.Respawn(street, 0); t.hero.god = true; int nan = 0, fell = 0, inwall = 0, peak = 0, all = 0; double ms = 0, worst = 0; std::map<int, int> kinds; double s = 0;
		Go(t, 180, [&] { return false; }); (void)all;
		for (; s < 60; s += DT)
		{
			t.hero.want.f = 1; t.hero.want.sprint = std::fmod(s, 9) < 5; if (std::fmod(s, 2.5) < DT) t.hero.pk.yaw = t.hero.yaw = s * 0.9; const auto t0 = std::chrono::steady_clock::now(); t.Tick(DT); const double m = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(); ms += m; worst = std::max(worst, m); peak = std::max(peak, int(t.foes.size())); t.cues.clear();
			for (const auto& f : t.foes) { nan += !Fin(f->pos) || !Fin(f->pose.g[HEAD].p); fell += f->pos.y < -8; if (!f->dead && !f->Down() && f->state != St::Climb && f->state != St::Hop) { V c = f->pos + UP * 0.9; inwall += w.Push(c, 0.12); } }
		}
		for (const auto& f : t.foes) kinds[int(f->breed)] += !f->dead; t.hero.want = Input();
		Say(!nan && !fell && inwall < 60 && peak >= 18, h < 20 ? "день: город живёт" : "ночь: город живёт", F("до %d заражённых (бродяг %d бегунов %d громил %d крикуний %d охотников %d плевунов %d), кадр %.2f мс, худший %.1f, в стене %d, NaN %d", peak, kinds[0], kinds[1], kinds[2], kinds[3], kinds[4], kinds[5], ms / (60 / DT), worst, inwall, nan)); t.populate = false;
	}
	// 12. добыча: до каждого ящика дотягиваются руки, обыск держится на клавише
	{
		int got = 0, seen = 0; double far = 0; std::string miss; const auto front = [&](const Stash& b) { t.Respawn(b.p + b.Front() * (b.Size().z * 0.5 + 0.55) + UP * 0.05, std::atan2(b.Front().x, b.Front().z)); t.hour = 14; t.hero.god = false; Go(t, 0.25); LookAt(t, b.Hand()); Go(t, 0.1); };
		for (size_t i = 0; i < t.loot.boxes.size(); i++) { Stash& x = t.loot.boxes[i]; front(x); const bool on = t.focus.kind == Focus::Box && t.focus.i == int(i); seen += on; t.use = true; double hand = 9; Go(t, 2.2, [&] { for (int h : {HAND_L, HAND_R}) hand = std::min(hand, t.hero.model.at(t.hero.pose.g[h].p).dist(x.Hand())); return x.open; }); t.use = false; Go(t, 0.3); got += x.open; far = std::max(far, hand); if (!x.open) miss += F(" %d(%.0f %.1f %.0f)", int(x.kind), x.p.x, x.p.y, x.p.z); }
		Say(got == int(t.loot.boxes.size()) && far < 0.35, "все ящики открываются", F("видно %d, открыто %d из %d, руки не дальше %.2f м%s", seen, got, int(t.loot.boxes.size()), far, miss.c_str()));
		t.Restock(); Stash& x = t.loot.boxes[0]; front(x); t.use = true; Go(t, 0.7); t.use = false; Go(t, 0.5); Say(!x.open && !t.hero.Doing(), "отпустил клавишу, обыск прервался");
		int took = 0; for (Drop& d : t.loot.drops) { const V n = d.p; V at = n; bool ok = false; for (int i = 0; i < 12 && !ok; i++) { at = nav.Closest(n + V(std::cos(i * 0.52), 0, std::sin(i * 0.52)) * 0.8); ok = std::abs(at.y - n.y) < 0.3 && flat(at - n).len() > 0.35 && !w.Overlap(at + UP * 0.95, 0.33, 1.7); } t.Respawn(at + UP * 0.05, 0); t.hero.god = false; Go(t, 0.25); LookAt(t, d.p + UP * 0.08); Go(t, 0.1); t.use = true; Go(t, 0.8); t.use = false; Go(t, 0.2); took += d.taken; }
		Say(took >= int(t.loot.drops.size()) * 9 / 10, "мелочь подбирается", F("%d из %d", took, int(t.loot.drops.size())));
	}
	// 13. сборка, лечение, износ, ток
	{
		clear(); for (int& q : t.bag) q = 5; t.uv = 20; t.hero.wear = 10; t.hero.hp = 40; int made = 0; const int l0 = t.lures; for (int i = 0; i < int(Recipes().size()); i++) { if (i == 2) t.uv = 20; made += t.Make(i); Go(t, 2.1); }
		Say(made == 5 && t.bag[5] == 6 && t.lures == l0 + 2 && t.hero.wear > 99 && t.hero.volts == 10 && t.bag[0] == 1 && !t.Make(3), "сборка работает", F("рецептов %d, ткани %d, ток %d", made, t.bag[0], t.hero.volts));
		t.hero.hp = 40; t.Heal(); Go(t, 2); Say(t.hero.hp > 80 && t.bag[5] == 5, "аптечка лечит", F("здоровье %.0f", t.hero.hp));
		t.hero.wear = 100; t.hero.volts = 0; double d0 = 0, d1 = 0; for (double* q : {&d0, &d1}) { clear(); Foe& f = t.Spawn(Breed::Walker, t.hero.pk.pos + t.hero.pk.Fwd() * 1.2); Go(t, 0.1); LookAt(t, f.Hips() - UP * 0.25); const double h0 = f.hp; t.hero.Attack(); t.hero.Release(); Go(t, 0.4); *q = h0 - f.hp; t.hero.wear = 1; } Say(d0 > 0 && d1 > 0 && d1 < d0 * 0.7, "гнутая труба бьёт слабее", F("%.0f против %.0f", d0, d1)); t.hero.wear = 100;
	}
	// 14. обыск тела, удар сбивает обыск
	{ clear(); Foe& f = t.Spawn(Breed::Walker, t.hero.pk.pos + t.hero.pk.Fwd() * 1.3); Go(t, 0.1); f.Hit(999, V(0, 0, 1) * 0, 0.5, HitKind::Body); Go(t, 3); t.hero.pk.Reset(f.Hips() + V(0.9, 0.1, 0) - UP * f.Hips().y, 0); Go(t, 0.2); LookAt(t, f.Hips()); Go(t, 0.1); const bool on = t.focus.kind == Focus::Body; t.use = true; Go(t, 0.6); t.hero.Hurt(5, t.hero.pk.pos + V(1, 0, 0)); Go(t, 0.2); const bool broke = !f.searched && !t.hero.Doing(); t.use = false; Go(t, 0.8); LookAt(t, f.Hips()); t.use = true; Go(t, 2); t.use = false; Say(on && broke && f.searched, "тело обыскивается, удар сбивает", F("видно %d, сбило %d, обыскано %d", on, broke, f.searched)); }
	// 15. заражение в темноте
	{ clear(23); t.immune = 65; const double hp = t.hero.hp; Go(t, 10); const double a0 = t.immune; t.immune = 1; Go(t, 6); const double a1 = t.hero.hp; t.hero.Spawn(safe, 0); Go(t, 7); Say(std::abs(a0 - 55) < 1 && a1 < hp - 10 && t.immune > 200, "иммунитет тает ночью, лампы возвращают", F("%.0f с, здоровье %.0f, после убежища %.0f с", a0, a1, t.immune)); }
	// 16. жилые дома: войти, запереться от охотников, поспать до утра
	for (const Home& h : t.homes)
	{
		clear(22); t.hero.god = false; const V mid = (h.lo + h.hi) * 0.5; t.hero.Spawn(h.out + (h.out - V(mid.x, h.out.y, mid.z)).norm() * 1.5 + UP * 0.1, 0); Go(t, 0.3); double s = 0; Go(t, 6, [&] { s += DT; LookAt(t, V(mid.x, h.lo.y + 1.5, mid.z)); t.hero.want = Input(); t.hero.want.f = 1; return h.In(t.hero.pk.pos, -0.6); }); t.hero.want = Input(); const bool in = h.In(t.hero.pk.pos);
		for (int i = 0; i < 3; i++) t.Spawn(i ? Breed::Hunter : Breed::Runner, nav.Closest(h.out + (h.out - mid).norm() * 9 + V(i, 0, i)) + UP * 0.05).Hear(h.out, 1); double near = 9; int inside = 0; Go(t, 20, [&] { for (auto& f : t.foes) { near = std::min(near, f->pos.dist(h.out)); inside += h.In(f->pos, -0.2); } if (std::fmod(s += DT, 2) < DT) for (auto& f : t.foes) f->Hear(h.out, 1); return false; }); const double hp = t.hero.hp;
		t.foes.clear(); t.hero.Spawn(nav.Closest(V(h.bed.x, h.lo.y, h.bed.z)), 0); { V q = V(mid.x, h.lo.y + 0.05, mid.z) - h.bed; q.y = 0; t.hero.Spawn(V(h.bed.x, h.lo.y + 0.05, h.bed.z) + q.norm() * 1.25, 0); } t.Respawn(t.hero.pk.pos, 0); Go(t, 0.3); LookAt(t, h.bed); Go(t, 0.1); const bool on = t.focus.kind == Focus::Bed; t.use = true; Go(t, 0.1); t.use = false; Go(t, 4); Say(in && hp > 99 && !inside && on && t.hour > 6.5 && t.hour < 7, "жилой дом", F("вошёл %d, здоровье %.0f, ближе %.1f м не подошли, внутри %d, кровать %d, час %.1f", in, hp, near, inside, on, t.hour));
	}
	Say(t.homes.size() >= 4, "жилых домов хватает", F("%d", int(t.homes.size())));
	printf("ИТОГ: %s\n", bad ? "есть провалы" : "всё прошло"); return bad;
}
