// Блок, пробитие, парирование, рывки и силы: без Unreal, на настоящей карте.
#include "kit.h"
int main(int, char** a)
{
	Kit k(a); Town& t = *k.tp; const auto ready = [&] { k.clear(15.5); t.hero.Guard(false); t.hero.want = Input(); t.hero.hold = false; Go(t, 0.45); }; // Spawn не сбрасывает dodgeT и guard
	const auto front = [&] { return t.hero.pk.pos + t.hero.pk.Fwd() * 1.5; }; const auto back = [&] { return t.hero.pk.pos - t.hero.pk.Fwd() * 1.5; };
	const auto dash = [&](double f, double r) { t.hero.want = Input(); t.hero.want.f = f; t.hero.want.r = r; t.hero.want.jump = true; t.Tick(DT); t.hero.want = Input(); };
	const auto late = [&] { t.hero.Guard(true); Go(t, 0.4); }; // blockT уже больше окна парирования 0.26 с
	const auto open = [&] { for (int i = 0; i < 64; i++) { const V p = k.around(k.street, 0.8 + i * 0.35); bool free = k.w.Ray(p + UP, DOWN, 1.6).ok && !k.w.Overlap(p + UP * 0.95, 0.34, 1.7); for (const V& d : {V(1, 0, 0), V(-1, 0, 0), V(0, 0, 1), V(0, 0, -1)}) for (double s : {0.6, 1.2, 1.8, 2.4}) free = free && !k.w.Overlap(p + d * s + UP * 0.95, 0.34, 1.7); if (free) return p; } return k.street; };

	// 1. без блока рука бродяги снимает полные 13
	ready(); { const double hp = t.hero.hp; t.hero.Hurt(13, front(), 2); Say(std::abs(t.hero.hp - (hp - 13)) < 0.01, "без блока удар снимает 13", F("здоровье %.1f", t.hero.hp)); }

	// 2. поздний блок: чип 12%, силы 13*1.1, здоровье не ниже 1
	ready(); { Foe& z = t.Spawn(Breed::Walker, k.around(k.street, 6)); late(); const double hp = t.hero.hp, st = t.hero.stamina; t.hero.Hurt(13, front(), 2, &z); Say(std::abs(t.hero.hp - (hp - 13 * 0.12)) < 0.05 && std::abs(t.hero.stamina - (st - 13 * 1.1)) < 0.05 && t.hero.hp > 90, "поздний блок держит удар", F("здоровье %.2f, силы %.2f", t.hero.hp, t.hero.stamina)); }

	// 3. мало сил: блок пробит, оглушение, следующий удар полный
	ready(); { Foe& z = t.Spawn(Breed::Walker, k.around(k.street, 6)); t.hero.stamina = 10; late(); t.hero.Hurt(13, front(), 2, &z); const bool broke = t.hero.stamina == 0 && t.hero.pk.stun >= 0.49 && Count(t, Cue::Toast, "Блок пробит"); const double hp = t.hero.hp; t.hero.Hurt(13, front(), 2, &z); Say(broke && std::abs(t.hero.hp - (hp - 13)) < 0.01, "блок пробит при малых силах", F("силы %.0f, оглушение %.2f, здоровье %.1f", t.hero.stamina, t.hero.pk.stun, t.hero.hp)); }

	// 4. блок прямо перед ударом: парирование, силы +30, заражённый открыт
	ready(); { Foe& z = t.Spawn(Breed::Walker, k.around(k.street, 6)); t.hero.stamina = 40; t.hero.Guard(true); t.Tick(DT); const double hp = t.hero.hp; t.hero.Hurt(13, front(), 2, &z); Say(t.hero.hp == hp && std::abs(t.hero.stamina - 70) < 0.05 && z.state == St::Stagger && z.Opened() > 1.5, "ранний блок парирует", F("здоровье %.0f, силы %.0f, открыт %.2f", t.hero.hp, t.hero.stamina, z.Opened())); }

	// 5. со спины блок не закрывает
	ready(); { late(); const double hp = t.hero.hp; t.hero.Hurt(13, back(), 2); Say(std::abs(t.hero.hp - (hp - 13)) < 0.01, "со спины блок не держит", F("здоровье %.1f", t.hero.hp)); }

	// 6. таран громилы с толчком 10 блок не держит
	ready(); { Foe& z = t.Spawn(Breed::Brute, k.around(k.street, 6)); late(); const double hp = t.hero.hp; t.hero.Hurt(38, front(), 10, &z); Say(std::abs(t.hero.hp - (hp - 38)) < 0.01 && t.hero.stamina == 0, "таран проходит сквозь блок", F("здоровье %.1f, силы %.0f", t.hero.hp, t.hero.stamina)); }

	// 7. рывки влево, вправо, назад; вперёд пробел — прыжок
	ready(); { int n = 0; std::string more; const V o = open(); const double dirs[3][2] = {{0, -1}, {0, 1}, {-1, 0}}; const char* nm[3] = {"влево", "вправо", "назад"};
		for (int i = 0; i < 3; i++) { ready(); t.Respawn(o, 0); t.hero.Guard(false); Go(t, 0.35); const V p0 = t.hero.pk.pos, wish = (t.hero.pk.Fwd() * dirs[i][0] + t.hero.pk.Rgt() * dirs[i][1]).norm(); dash(dirs[i][0], dirs[i][1]); const bool went = t.hero.SinceDodge() < 0.1; Go(t, 0.28); const V d = flat(t.hero.pk.pos - p0); const bool ok = went && d.dot(wish) > 1.0 && t.hero.pk.grounded; n += ok; more += F("%s%s %.2fм", more.empty() ? "" : ", ", nm[i], d.dot(wish)); }
		ready(); t.Respawn(o, 0); t.hero.Guard(false); Go(t, 0.35); const double y0 = t.hero.pk.pos.y; dash(1, 0); const bool jumped = t.hero.SinceDodge() > 1 && (!t.hero.pk.grounded || t.hero.pk.vel.y > 1 || t.hero.pk.pos.y > y0 + 0.15); Say(n == 3 && jumped, "рывки в стороны и назад, вперёд прыжок", F("%s, прыжок %d, место %.1f %.1f", more.c_str(), jumped, o.x, o.z)); }

	// 8. рывок стоит 10 сил; у замаха рядом возвращает 20
	ready(); { const double st = t.hero.stamina; dash(0, 1); Say(std::abs(t.hero.stamina - (st - 10)) < 0.05, "рывок тратит 10 сил", F("силы %.1f", t.hero.stamina)); }
	ready(); { Foe& z = t.Spawn(Breed::Walker, t.hero.pk.pos + t.hero.pk.Fwd() * 1.35); Go(t, 0.15); t.Noise(t.hero.pk.pos, 20); bool wind = false; Go(t, 8, [&] { LookAt(t, z.Head()); wind = z.Winding() && z.pos.dist(t.hero.pk.pos) < 3; return wind; }); t.hero.stamina = 50; dash(-1, 0); Say(wind && std::abs(t.hero.stamina - 60) < 0.2, "рывок от замаха возвращает силы", F("замах %d, силы %.1f, до врага %.2f", wind, t.hero.stamina, z.pos.dist(t.hero.pk.pos))); }

	// 9. в рывке удар мимо 0.34 с, потом проходит
	ready(); { dash(0, 1); const double hp = t.hero.hp; t.hero.Hurt(13, front(), 2); const bool early = t.hero.hp == hp && t.hero.SinceDodge() < 0.34; Go(t, 0.4, [&] { return t.hero.SinceDodge() >= 0.28; }); t.hero.Hurt(13, front(), 2); const bool mid = t.hero.hp == hp && t.hero.SinceDodge() < 0.34; Go(t, 0.2, [&] { return t.hero.SinceDodge() >= 0.35; }); t.hero.Hurt(13, front(), 2); Say(early && mid && std::abs(t.hero.hp - (hp - 13)) < 0.01, "неуязвимость рывка 0.34 с", F("рано %d, на %.2f с ещё цел %d, потом здоровье %.1f", early, 0.28, mid, t.hero.hp)); }

	// 10. блок не даёт силам восстанавливаться
	ready(); { t.hero.stamina = 50; t.hero.Guard(true); Go(t, 0.8); Say(t.hero.stamina < 51, "в блоке силы не растут", F("силы %.1f", t.hero.stamina)); }

	puts(bad ? "ИТОГ: есть ошибки" : "ИТОГ: всё прошло"); return bad != 0;
}
