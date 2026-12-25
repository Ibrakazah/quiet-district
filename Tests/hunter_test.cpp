// Охотники ночью: ультрафиолет, лампы, дома и утро. Без Unreal, на настоящей карте.
#include "kit.h"
int main(int, char** a)
{
	Kit k(a); Town& t = *k.tp; const auto night = [&] { k.clear(22); t.hero.god = true; };
	const auto live = [&](Breed b) -> Foe* { for (auto& z : t.foes) if (z->breed == b && !z->dead) return z.get(); return nullptr; };
	const auto shine = [&](Foe& z, double secs) { Go(t, secs, [&] { LookAt(t, z.pos + UP * 1.2); return z.dead; }); };
	const auto roof = [&](const V& c, double r) { for (int i = 0; i < 32; i++) { const V p = c + V(std::cos(i * 0.4), 0, std::sin(i * 0.4)) * r; if (k.w.Ray(p + UP, DOWN, 2) && !k.w.Overlap(p + UP * 0.95, 0.33, 1.7)) return p + UP * 0.05; } return c; };
	const Home* house = t.homes.empty() ? nullptr : &t.homes[0]; for (const Home& q : t.homes) if (!house || q.out.dist(k.street) < house->out.dist(k.street)) house = &q;

	// 1. ночью охотник слышит шум и подходит
	night(); { Foe& z = t.Spawn(Breed::Hunter, k.around(k.street, 11)); Go(t, 0.4); t.Noise(k.street, 40); double s = 0, near = 99; Go(t, 8, [&] { s += DT; near = std::min(near, z.pos.dist(t.hero.pk.pos)); return near < 2.4; }); Say(near < 2.4 && z.hp > 0, "ночью охотник подходит на шум", F("через %.1f с, ближе %.1f м, здоровье %.0f", s, near, z.hp)); }

	// 2. луч ультрафиолета жжёт: 15 в секунду, через 0.16 с состояние ожога
	night(); { Foe& z = t.Spawn(Breed::Hunter, k.around(k.street, 8)); Go(t, 0.4); LookAt(t, z.pos + UP * 1.2); Go(t, 0.05); const double hp = z.hp, uv0 = t.uv; t.ToggleUv(); shine(z, 1.0); const bool burn = z.state == St::Burn || z.burn > 0.16; const double lost = hp - z.hp; if (t.uvOn) t.ToggleUv(); Say(burn && lost > 10 && lost < 22 && t.uv < uv0 - 15, "ультрафиолет жжёт охотника", F("сняло %.1f, ожог %d, заряд %.0f, состояние %d", lost, burn, t.uv, int(z.state))); }

	// 3. луч мимо и дальше 13 м не жжёт
	night(); { Foe& z = t.Spawn(Breed::Hunter, k.around(k.street, 8)); Go(t, 0.4); const double hp = z.hp; LookAt(t, t.hero.pk.pos - (z.pos - t.hero.pk.pos) + UP * 1.2); t.ToggleUv(); Go(t, 1.0); const double side = hp - z.hp, dist = z.pos.dist(t.hero.pk.pos); const bool sideBurn = z.state == St::Burn; if (t.uvOn) t.ToggleUv();
		Foe& far = t.Spawn(Breed::Hunter, k.around(k.street, 16)); Go(t, 0.3); LookAt(t, far.pos + UP * 1.2); const double d = far.pos.dist(t.hero.camP), hp2 = far.hp; t.ToggleUv(); shine(far, 0.8); const double lost = hp2 - far.hp; if (t.uvOn) t.ToggleUv();
		Say(side < 0.2 && !sideBurn && d > 13.2 && lost < 0.2, "мимо и дальше 13 м ультрафиолет не жжёт", F("в сторону сняло %.2f при %.1f м, вдали %.1f м сняло %.2f", side, dist, d, lost)); }

	// 4. бродяга ультрафиолет не боится, ночной бегун горит
	night(); { Foe& wlk = t.Spawn(Breed::Walker, k.around(k.street, 7)); Go(t, 0.3); LookAt(t, wlk.pos + UP * 1.2); const double hp = wlk.hp; t.ToggleUv(); shine(wlk, 1.0); const double lost = hp - wlk.hp; const bool wburn = wlk.state == St::Burn; if (t.uvOn) t.ToggleUv();
		Foe& run = t.Spawn(Breed::Runner, k.around(k.street, 7)); Go(t, 0.3); LookAt(t, run.pos + UP * 1.2); const double hp2 = run.hp; t.ToggleUv(); shine(run, 0.8); const bool rburn = run.state == St::Burn || hp2 - run.hp > 6; if (t.uvOn) t.ToggleUv();
		Say(lost < 0.2 && !wburn && rburn && hp2 - run.hp > 6, "бродяга цел, ночной бегун горит", F("бродяга сняло %.2f, бегун сняло %.1f", lost, hp2 - run.hp)); }

	// 5. после ожога охотник убегает в темноту
	night(); { Foe& z = t.Spawn(Breed::Hunter, k.around(k.street, 9)); Go(t, 0.4); t.Noise(k.street, 40); Go(t, 6, [&] { LookAt(t, z.Head()); return z.pos.dist(t.hero.pk.pos) < 4; }); const double d0 = z.pos.dist(t.hero.pk.pos); t.ToggleUv(); bool burn = false; Go(t, 1.6, [&] { LookAt(t, z.pos + UP * 1.2); burn = burn || z.state == St::Burn; return false; }); if (t.uvOn) t.ToggleUv(); double far = 0; Go(t, 3.2, [&] { far = std::max(far, z.pos.dist(t.hero.pk.pos)); return false; }); Say(burn && far > d0 + 3, "охотник убегает от ультрафиолета", F("был в %.1f м, ушёл на %.1f м, здоровье %.0f", d0, far, z.hp)); }

	// 6. у ламп убежища охотник горит, героя на крыше не достаёт
	night(); { t.hero.Spawn(k.safe, 0); Go(t, 0.4); Foe& z = t.Spawn(Breed::Hunter, roof(k.safe, 5)); Go(t, 0.2); const bool lamp = t.Lamps(z.pos); const double hp = z.hp; z.Hear(k.safe, 1); bool burn = false; Go(t, 1.4, [&] { burn = burn || z.state == St::Burn; return false; }); const double lost = hp - z.hp, nearHp = t.hero.hp;
		t.foes.clear(); int n = 0; for (int i = 0; i < 3; i++) { Foe& q = t.Spawn(Breed::Hunter, k.nav.Closest(V(k.safe.x + 12 + i, 0.2, k.safe.z + 8)) + UP * 0.05); q.Hear(k.safe, 1); n++; } Go(t, 8);
		Say(lamp && burn && lost > 12 && nearHp > 99 && t.hero.hp > 99, "убежище: лампы жгут, героя не достают", F("лампа %d, ожог %d, сняло %.1f, снизу охотников %d, здоровье %.0f", lamp, burn, lost, n, t.hero.hp)); }

	// 7. в жилой дом охотник не заходит, герой внутри цел
	if (house) { const Home& h = *house; night(); t.hero.god = false; const V mid = (h.lo + h.hi) * 0.5; t.hero.Spawn(h.out + (h.out - V(mid.x, h.out.y, mid.z)).norm() * 1.5 + UP * 0.1, 0); Go(t, 0.3); Go(t, 6, [&] { LookAt(t, V(mid.x, h.lo.y + 1.5, mid.z)); t.hero.want = Input(); t.hero.want.f = 1; return h.In(t.hero.pk.pos, -0.6); }); t.hero.want = Input(); const bool in = h.In(t.hero.pk.pos);
		for (int i = 0; i < 3; i++) t.Spawn(Breed::Hunter, k.nav.Closest(h.out + (h.out - mid).norm() * 9 + V(i, 0, i)) + UP * 0.05).Hear(h.out, 1); int inside = 0; double near = 9; Go(t, 10, [&] { for (auto& z : t.foes) { near = std::min(near, z->pos.dist(h.out)); inside += h.In(z->pos, -0.2); z->Hear(h.out, 1); } return false; }); Say(in && t.hero.hp > 99 && !inside, "охотник не входит в жилой дом", F("вошёл %d, здоровье %.0f, внутри %d, ближе %.1f м к двери", in, t.hero.hp, inside, near)); }

	// 8. под лампами у двери охотник горит; где нет стены, уходит из света
	{ int burned = 0, fled = 0, n = 0; std::string more; for (const Home& h : t.homes) { night(); const V mid = (h.lo + h.hi) * 0.5; t.hero.Spawn(V(mid.x, h.lo.y + 0.05, mid.z), 0); Go(t, 0.35); if (!h.In(t.hero.pk.pos)) continue; const V away = (h.out - V(mid.x, h.out.y, mid.z)).norm(); bool wall = false; for (double q = 1.2; q < 5.4; q += 0.3) wall = wall || k.w.Overlap(h.out + away * q + UP * 1.08, 0.3, 1.35); Foe& z = t.Spawn(Breed::Hunter, k.nav.Closest(h.out + away * 1.2) + UP * 0.05); Go(t, 0.15); const bool lamp = t.Lamps(z.pos); const double hp = z.hp; bool burn = false, left = false; Go(t, 6, [&] { burn = burn || z.state == St::Burn; left = left || !t.Lamps(z.pos); return left && burn; }); n++; burned += lamp && burn && hp - z.hp > 8; fled += left; more += F("%s%.1fм%s", more.empty() ? "" : ", ", z.pos.dist(h.out), left ? " ушёл" : wall ? " стена" : " свет"); } Say(n >= 4 && burned == n && fled == n, "под лампами у двери охотник горит и уходит", F("горели %d из %d, ушли %d из %d: %s", burned, n, fled, n, more.c_str())); }

	// 9. утром дальний охотник пропадает
	night(); { t.Spawn(Breed::Hunter, k.around(k.street, 26)); Go(t, 0.3); Foe* z = live(Breed::Hunter); const double d = z ? z->pos.dist(t.hero.pk.pos) : 0; t.populate = true; t.hour = 6.2; t.cues.clear(); int left = 1; Go(t, 1.5, [&] { left = 0; for (auto& q : t.foes) left += q->breed == Breed::Hunter && !q->dead; return left == 0; }); const bool toast = Count(t, Cue::Toast, "Утро. Охотники ушли"); t.populate = false; Say(d > 18 && left == 0 && toast, "утром дальний охотник пропадает", F("был в %.1f м, осталось %d, тост %d, час %.1f", d, left, toast, t.hour)); }

	// 10. фонарь садится за 5 с и сам гаснет, без 12 заряда не включается
	night(); { t.uv = 100; t.ToggleUv(); Go(t, 2); const double mid = t.uv; Go(t, 3.2); const bool spent = !t.uvOn && t.uv <= 0; t.uv = 8; const bool refuse = !t.ToggleUv() && !t.uvOn; Say(mid < 65 && mid > 50 && spent && refuse, "фонарь садится и гаснет", F("через 2 с заряд %.0f, погас %d, отказ %d", mid, spent, refuse)); }

	puts(bad ? "ИТОГ: есть ошибки" : "ИТОГ: всё прошло"); return bad != 0;
}
