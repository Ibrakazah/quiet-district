#include "Loot.h"
#include "Town.h"
namespace qd
{
const char* ItemName(int i) { static const char* N[ITEMS] = {"Ткань", "Железо", "Спирт", "Батарейка", "Порох", "Аптечка"}; return N[i]; }
const std::vector<Recipe>& Recipes()
{
	static const std::vector<Recipe> R = {
		{"Аптечка", "возвращает 45 здоровья", {2, 0, 1, 0, 0, 0}, 1.5}, {"Две петарды", "отвлекают заражённых шумом", {1, 0, 0, 0, 1, 0}, 1.3}, {"Зарядить ультрафиолет", "ультрафиолет снова полный", {0, 0, 0, 1, 0, 0}, 1.1},
		{"Починить трубу", "удар снова в полную силу", {1, 2, 0, 0, 0, 0}, 1.7}, {"Провести ток", "десять сильных ударов с разрядом", {0, 1, 0, 2, 0, 0}, 1.7}};
	return R;
}

// ------------------------------------------------------------------ раскладка
Loot PlaceLoot(const TriWorld& w, const Nav& nav, const std::vector<Home>& homes)
{
	Loot l; std::mt19937 g(29); const auto R = [&](double a, double b) { return a + (b - a) * (double(g()) / 4294967296.0); };
	const auto flatAt = [&](const V& p, double r) { double lo = 99, hi = -99; for (int i = 0; i < 9; i++) { const Hit h = w.Ray(p + V((i % 3 - 1) * r, 0.5, (i / 3 - 1) * r), DOWN, 1); if (!h) return false; lo = std::min(lo, h.p.y); hi = std::max(hi, h.p.y); } return hi - lo < 0.05; };
	const auto place = [&](double y0, double y1, V& p) { const V q(R(-74, 74), R(y0, y1), R(-76, 76)); p = nav.Closest(q); if (flat(p - q).len() > 1.5 || p.y < y0 - 0.5 || p.y > y1 + 0.5) return false; const Hit h = w.Ray(p + UP * 0.6, DOWN, 1.2); if (!h) return false; p = h.p; for (const Home& m : homes) if (m.In(p, 3)) return false; return true; };
	struct Band { double y0, y1; int boxes, drops; }; const Band B[] = {{-6.2, -5.8, 7, 10}, {0, 0.3, 26, 26}, {3, 8, 7, 14}, {8.5, 13, 12, 16}, {13, 26, 7, 12}};
	for (const Band& b : B)
	{
		int n = 0;
		for (int t = 0; t < 9000 && n < b.boxes; t++) // ящик: две опоры стены на разной высоте, ровный пол, сверху свободно
		{
			V p; if (!place(b.y0, b.y1, p)) continue;
			const double a = R(0, 2 * PI_); const V d(std::cos(a), 0, std::sin(a)); const Hit h = w.Ray(p + UP * 0.4, d, 2.2); if (!h || std::abs(h.n.y) > 0.1) continue;
			Stash s; const double k = R(0, 1); s.kind = k < 0.36 ? Crate::Chest : k < 0.56 ? Crate::Locker : k < 0.8 ? Crate::Bag : Crate::Tools; const V z = s.Size(), nn = flat(h.n).norm(), side = cross(UP, nn);
			s.yaw = std::atan2(nn.x, nn.z); s.p = V(h.p.x, p.y, h.p.z) + nn * (z.z * 0.5 + 0.03); bool ok = flatAt(s.p + nn * 0.1, 0.32);
			for (double u : {-0.5, 0.0, 0.5}) for (double v : {0.15, 0.9}) { const Hit q = w.Ray(s.p + side * (u * z.x) + UP * (z.y * v + 0.02) + nn * 0.3, -nn, 1); ok = ok && q && std::abs(q.d - 0.3 - z.z * 0.5 - 0.03) < 0.05; }
			const V c = s.p + nn * (z.z * 0.5 + 0.5); ok = ok && flatAt(c, 0.3) && !w.Overlap(c + UP * 0.95, 0.32, 1.7) && nav.Closest(c).dist(V(c.x, nav.Closest(c).y, c.z)) < 0.6;
			for (const Stash& o : l.boxes) ok = ok && o.p.dist(s.p) > (b.y0 < -1 ? 4 : 8);
			if (ok) { l.boxes.push_back(s); n++; }
		}
		n = 0;
		for (int t = 0; t < 9000 && n < b.drops; t++)
		{
			V p; if (!place(b.y0, b.y1, p) || !flatAt(p, 0.14)) continue;
			bool near = false; for (int i = 0; i < 6; i++) near = near || w.Ray(p + UP * 0.35, V(std::cos(i * 1.05), 0, std::sin(i * 1.05)), 1.3);
			if (!near) continue;
			for (const Drop& o : l.drops) near = near && o.p.dist(p) > 5;
			for (const Stash& o : l.boxes) near = near && o.p.dist(p) > 1.5;
			if (near) { Drop d; d.what = Item(int(R(0, 4.999))); d.p = p; d.yaw = R(0, 2 * PI_); l.drops.push_back(d); n++; }
		}
	}
	return l;
}
void Solid(TriWorld& w, const Loot& l, const std::vector<Home>& homes)
{
	for (const Home& h : homes) for (int i = 0; i < 8; i++) { const double a = i * PI_ / 4, b = a + PI_ / 4; const V p = h.man + V(std::cos(a), 0, std::sin(a)) * 0.27, q = h.man + V(std::cos(b), 0, std::sin(b)) * 0.27; w.Add(p, p + UP * 1.75, q, Surf::Cloth); w.Add(p + UP * 1.75, q + UP * 1.75, q, Surf::Cloth); } // жилец
	for (const Stash& s : l.boxes)
	{
		if (s.kind == Crate::Bag || s.kind == Crate::Tools) continue;
		const V z = s.Size(), f = s.Front(), r = cross(UP, f); V c[8]; for (int i = 0; i < 8; i++) c[i] = s.p + r * ((i & 1 ? 0.5 : -0.5) * z.x) + f * ((i & 2 ? 0.5 : -0.5) * z.z) + UP * (i & 4 ? z.y : 0);
		const V mid = s.p + UP * (z.y * 0.5); const int F[6][4] = {{0, 1, 3, 2}, {4, 5, 7, 6}, {0, 1, 5, 4}, {2, 3, 7, 6}, {0, 2, 6, 4}, {1, 3, 7, 5}};
		for (const auto& q : F) { V a = c[q[0]], b = c[q[1]], d = c[q[2]], e = c[q[3]]; if (cross(b - a, d - a).dot(a - mid) < 0) std::swap(b, e); w.Add(a, b, d, s.kind == Crate::Locker ? Surf::Metal : Surf::Wood); w.Add(a, d, e, s.kind == Crate::Locker ? Surf::Metal : Surf::Wood); }
	}
}

// ------------------------------------------------------------------ руки: обыск, подбор, сборка, сон
void Town::Give(const int (&n)[ITEMS])
{
	std::string s; for (int i = 0; i < ITEMS; i++) if (n[i]) { bag[i] += n[i]; s += (s.empty() ? "" : ",  ") + std::string(ItemName(i)) + " +" + std::to_string(n[i]); }
	Toast(s.empty() ? "Пусто" : s.c_str()); Sfx("pickup", -5);
}
void Town::Roll(double rich) // ночью в тех же ящиках добычи больше
{
	int n[ITEMS] = {}; const double P[ITEMS] = {0.75, 0.7, 0.5, 0.42, 0.4, 0.13}; for (int i = 0; i < ITEMS; i++) { if (R(0, 1) < P[i] * rich) n[i]++; if (i < 2 && R(0, 1) < 0.45 * rich) n[i]++; }
	if (Night()) for (int i = 0; i < 5; i++) n[i] += n[i] > 0 && R(0, 1) < 0.6;
	Give(n);
}
void Town::Restock() { for (Stash& s : loot.boxes) s.open = false; for (Drop& d : loot.drops) d.taken = false; }
bool Town::CanMake(int i) const { const Recipe& r = Recipes()[size_t(i)]; for (int k = 0; k < ITEMS; k++) if (bag[k] < r.need[k]) return false; return !(i == 2 && uv > 98) && !(i == 3 && hero.wear > 99); }
bool Town::Make(int i)
{
	if (hero.Doing() || hero.dead) return false;
	if (!CanMake(i)) { Toast(i == 2 && uv > 98 ? "Ультрафиолет и так полный" : i == 3 && hero.wear > 99 ? "Труба цела" : "Не хватает материалов"); return false; }
	if (!hero.Do(i == 2 ? Act::Cell : Act::Craft, V(), Recipes()[size_t(i)].time)) return false;
	job = {Job::Make, i}; Sfx("step_metal", -14, 1.4); return true;
}
bool Town::Heal()
{
	if (hero.Doing() || hero.dead) return false;
	if (!bag[int(Item::Med)]) { Toast("Аптечек нет"); return false; } if (hero.hp > 99) { Toast("Ты цел"); return false; }
	if (!hero.Do(Act::Heal, V(), 1.7)) return false;
	job = {Job::Heal, 0}; Sfx("tape_on", -8); return true;
}
Focus Town::Look() const
{
	Focus o; const Hero& h = hero; if (h.dead || h.frozen || h.Doing() || !h.pk.grounded || (h.pk.mode != Mode::Run && h.pk.mode != Mode::Crouch)) return o;
	const V me = h.pk.pos + UP * 0.9, f = h.camQ.rot(V(0, 0, -1)), ff = h.pk.Fwd(); double best = 0.35;
	const auto See = [&](Focus::Kind k, int i, const V& p, double reach, bool wall) { const V d = p - h.camP; if (flat(p - me).len() > reach || std::abs(p.y - me.y) > 1.2) return; const double s = std::max(d.norm().dot(f), flat(d).len() < 0.5 ? 0.7 : flat(d).norm().dot(ff) * 0.8) - flat(p - me).len() * 0.12; if (s > best && !(wall && Ray(h.camP, d.norm(), d.len() - 0.35))) { best = s; o.kind = k; o.i = i; o.p = p; } };
	for (size_t i = 0; i < loot.boxes.size(); i++) if (!loot.boxes[i].open) See(Focus::Box, int(i), loot.boxes[i].Hand(), 1.5, true);
	for (size_t i = 0; i < loot.drops.size(); i++) if (!loot.drops[i].taken) See(Focus::Item, int(i), loot.drops[i].p + UP * 0.08, 1.5, true);
	for (size_t i = 0; i < foes.size(); i++) if (foes[i]->dead && !foes[i]->searched && foes[i]->dieT > 1.2) See(Focus::Body, foes[i]->id, foes[i]->Hips(), 1.5, true);
	if (Evening() && !Chased()) for (size_t i = 0; i < homes.size(); i++) See(Focus::Bed, int(i), homes[i].bed, 2, true);
	return o;
}
void Town::Hands(double dt)
{
	const bool press = use && !useWas; useWas = use; focus = Look();
	for (Stash& s : loot.boxes) s.lid = toward(s.lid, s.open || (job.kind == Job::Box && &s == &loot.boxes[size_t(job.i)] && hero.actT > hero.actLen * 0.14) ? 1 : 0, dt * 2.6);
	if (job.kind != Job::None && !hero.Doing()) { if (job.kind == Job::Box || job.kind == Job::Body) Sfx("step_cloth", -10, 0.8); job = {}; } // сбили ударом
	if (press && job.kind == Job::None && !hero.dead && !hero.frozen)
	{
		if (hero.SneakKill()) return;
		switch (focus.kind)
		{
		case Focus::Box: if (hero.Do(Act::Search, focus.p, 1.7)) { job = {Job::Box, focus.i}; Sfx(loot.boxes[size_t(focus.i)].kind == Crate::Chest ? "step_wood" : loot.boxes[size_t(focus.i)].kind == Crate::Bag ? "step_cloth" : "step_metal", -5, 0.7); } break;
		case Focus::Body: if (hero.Do(Act::Search, focus.p, 1.4)) { job = {Job::Body, focus.i}; Sfx("step_cloth", -5, 0.8); } break;
		case Focus::Item: if (hero.Do(Act::Take, focus.p, 0.62)) job = {Job::Item, focus.i}; break;
		case Focus::Bed: if (hero.Do(Act::Sleep, focus.p, 3.4)) { job = {Job::Bed, focus.i}; hero.frozen = true; uvOn = false; } break;
		default: break;
		}
		return;
	}
	if (job.kind == Job::None) return;
	if (!use && (job.kind == Job::Box || job.kind == Job::Body)) { hero.act = Act::None; job = {}; return; } // отпустил клавишу
	const double u = hero.actT / hero.actLen, was = u - dt / hero.actLen; const auto at = [&](double q) { return u >= q && was < q; };
	if (job.kind == Job::Box || job.kind == Job::Body) { hero.held = -1; for (double q : {0.3, 0.52, 0.74}) if (at(q)) { Sfx("step_cloth", -9, R(0.9, 1.4)); Noise(hero.pk.pos, 4); } }
	if (job.kind == Job::Make) for (double q : {0.2, 0.45, 0.7}) if (at(q)) Sfx(job.i == 0 ? "step_cloth" : "step_metal", -10, R(1.2, 1.7));
	if (job.kind == Job::Heal) hero.held = u > 0.12 && u < 0.9 ? ITEMS : -1; else if (job.kind == Job::Make) { static const int In[5] = {0, 4, 3, 1, 3}; hero.held = u > 0.1 && u < 0.92 ? In[job.i] : -1; } // бинт или деталь в кулаке
	if (job.kind == Job::Heal && at(0.55)) Sfx("step_cloth", -7, 1.1);
	if (job.kind == Job::Item && at(0.42)) { Drop& d = loot.drops[size_t(job.i)]; d.taken = true; hero.held = int(d.what); int n[ITEMS] = {}; n[int(d.what)] = 1; Give(n); }
	if (job.kind == Job::Bed && at(0.5)) { hour = 6.6; foes.clear(); blobs.clear(); Rebuild(); hero.hp = hero.stamina = uv = 100; immune = IMMUNE; Restock(); if (populate) Fill(); }
	if (u < 1) return;
	const Job j = job; job = {}; hero.act = Act::None;
	switch (j.kind)
	{
	case Job::Box: loot.boxes[size_t(j.i)].open = true; Roll(1); break;
	case Job::Body: for (auto& f : foes) if (f->id == j.i) { f->searched = true; Roll(f->breed == Breed::Walker ? 0.5 : 0.95); } break;
	case Job::Heal: bag[int(Item::Med)]--; hero.hp = std::min(100.0, hero.hp + 45); Toast("Здоровье +45"); break;
	case Job::Bed: hero.frozen = false; Toast("Утро. Охотники ушли"); break;
	case Job::Make:
	{
		const Recipe& r = Recipes()[size_t(j.i)]; for (int k = 0; k < ITEMS; k++) bag[k] -= r.need[k];
		if (j.i == 0) bag[int(Item::Med)]++; else if (j.i == 1) lures += 2; else if (j.i == 2) uv = 100; else if (j.i == 3) hero.wear = 100; else hero.volts = 10;
		Toast(j.i == 0 ? "Аптечка готова" : j.i == 1 ? "Петарды +2" : j.i == 2 ? "Ультрафиолет заряжен" : j.i == 3 ? "Труба как новая" : "Труба под током"); Sfx("pickup", -4, 1.2); break;
	}
	default: break;
	}
}

// ------------------------------------------------------------------ заражение и ночь
void Town::Infect(double dt)
{
	const V me = hero.pk.pos; const double was = immune; const bool lamps = Safe(me), sun = !Night() && me.y > -2;
	immune = clampd(immune + (lamps ? 40 : sun ? 10 : uvOn ? 0 : -1) * dt, 0, IMMUNE); // лампы убежища лечат быстро, солнце медленнее, свой фонарь только держит
	if (was >= 60 && immune < 60) { Toast("Заражение подступает. Нужен ультрафиолет"); Sfx("night_hit", -6); }
	if (immune <= 0 && !uvOn && !hero.god && !hero.dead && !hero.frozen) { hero.hp -= 9 * dt; if (hero.hp <= 0) hero.Hurt(999, V()); }
	if (Night() != dark) { dark = Night(); if (dark) { Toast("Ночь. Охотники вышли, их жжёт ультрафиолет: V"); Sfx("night_hit", 0); howlT = 4; } else { Restock(); if (job.kind != Job::Bed) Toast("Утро. Охотники ушли"); } }
	if (dark && (howlT -= dt) < 0) { howlT = R(13, 28); for (const auto& f : foes) if (f->breed == Breed::Hunter && !f->dead && f->pos.dist(me) > 18) { At("howl", f->Head(), 6, R(0.85, 1.05)); break; } }
}
}
