// Сон, иммунитет, смена дня и ночи, рестарт: герой не застывает, заражённые возвращаются, вещи утром один раз.
#include "kit.h"
int main(int, char** a)
{
	Kit k(a); Town& t = *k.tp; t.dayLen = 0; t.populate = false;
	const auto live = [&] { int n = 0; for (const auto& z : t.foes) n += !z->dead; return n; };
	const auto walk = [&] { const V p0 = t.hero.pk.pos; t.hero.want = Input(); t.hero.want.f = 1; Go(t, 0.45); t.hero.want = Input(); return t.hero.pk.pos.dist(p0); };
	const auto look = [&] { const double y0 = t.hero.yaw; t.hero.Look(180, 0); return std::abs(t.hero.yaw - y0) > 0.05; };
	const Home& h = t.homes[0]; const V mid = (h.lo + h.hi) * 0.5;
	const auto bed = [&](double hr) { V q = V(mid.x, h.lo.y + 0.05, mid.z) - h.bed; q.y = 0; t.Respawn(V(h.bed.x, h.lo.y + 0.05, h.bed.z) + q.norm() * 1.25, 0); t.cues.clear(); t.hour = hr; t.hero.god = true; t.use = false; Go(t, 0.3); LookAt(t, h.bed); Go(t, 0.12); };
	const auto nap = [&] { t.use = false; Go(t, 0.05); t.use = true; Go(t, 0.08); t.use = false; Go(t, 4.0); };

	// 1. днём кровать не зовёт спать
	bed(15.5); { const bool seen = t.focus.kind == Focus::Bed; t.use = true; Go(t, 0.15); t.use = false; Go(t, 0.2); Say(!seen && !t.hero.frozen && t.Asleep() < 0 && std::abs(t.hour - 15.5) < 0.01, "днём спать нельзя", F("кровать %d, застыл %d, час %.2f", seen, t.hero.frozen, t.hour)); }

	// 2. вечером сон до 6.6: герой встаёт, здоровье, иммунитет и фонарь полные, вещи снова на месте
	bed(21.5); t.loot.boxes[0].open = true; if (!t.loot.drops.empty()) t.loot.drops[0].taken = true; t.hero.hp = 37; t.hero.stamina = 20; t.uv = 18; t.immune = 40;
	{ const bool seen = t.focus.kind == Focus::Bed; nap(); const double gone = walk(); Say(seen && t.hour > 6.5 && t.hour < 7 && !t.hero.frozen && t.Asleep() < 0 && look() && gone > 0.25 && t.hero.hp > 99 && t.hero.stamina > 99 && t.uv > 99 && t.immune > IMMUNE - 1 && !t.loot.boxes[0].open && (t.loot.drops.empty() || !t.loot.drops[0].taken), "сон до утра поднимает героя", F("кровать %d, час %.2f, застыл %d, шаг %.2f м, здоровье %.0f, иммунитет %.0f, ящик %d", seen, t.hour, t.hero.frozen, gone, t.hero.hp, t.immune, t.loot.boxes[0].open)); }

	// 3. после сна город снова населён
	t.populate = true; bed(22); nap(); Go(t, 1.2); Say(live() >= 6, "после сна заражённые снова в городе", F("живых %d", live())); t.populate = false;

	// 4. рестарт во время сна: герой не застывает навсегда
	bed(22); t.use = false; Go(t, 0.05); t.use = true; Go(t, 0.08); t.use = false; Go(t, 0.45); const bool slept = t.hero.frozen && t.Asleep() > 0; t.Respawn(k.street, 0); t.hour = 15.5; Go(t, 0.3); const double step = walk(); Say(slept && !t.hero.frozen && look() && step > 0.25, "рестарт во сне отпускает героя", F("спал %d, застыл %d, взгляд %d, шаг %.2f м", slept, t.hero.frozen, look(), step));

	// 5. рестарт во сне: заражённые не пропадают навсегда
	t.hero.frozen = false; t.populate = true; bed(22); t.use = false; Go(t, 0.05); t.use = true; Go(t, 0.08); t.use = false; Go(t, 0.4); const bool asleep = t.hero.frozen; t.Respawn(k.street, 0); t.hour = 16; Go(t, 1.0); Say(asleep && live() >= 6, "рестарт возвращает заражённых", F("спал %d, живых %d", asleep, live())); t.populate = false; t.hero.frozen = false;

	// 6. утро само кладёт вещи один раз; следующее утро кладёт снова
	k.clear(5.92); t.hero.god = true; t.dayLen = 24; t.loot.boxes[0].open = true; if (!t.loot.drops.empty()) t.loot.drops[0].taken = true; Go(t, 0.2); const bool morn = t.hour >= 6 && !t.Night() && !t.loot.boxes[0].open && (t.loot.drops.empty() || !t.loot.drops[0].taken);
	t.loot.boxes[0].open = true; if (!t.loot.drops.empty()) t.loot.drops[0].taken = true; Go(t, 0.35); const bool once = t.hour < 8 && t.loot.boxes[0].open && (t.loot.drops.empty() || t.loot.drops[0].taken);
	t.hour = 21.2; t.Tick(DT); t.hour = 5.92; Go(t, 0.2); const bool again = !t.loot.boxes[0].open && (t.loot.drops.empty() || !t.loot.drops[0].taken); t.dayLen = 0;
	Say(morn && once && again, "утро пополняет вещи один раз", F("утро %d, повторно %d, следующее утро %d, час %.2f", morn, once, again, t.hour));

	// 7. сон вечером тоже пополняет, и до следующего утра вещи больше не возвращаются сами
	t.Restock(); bed(19.2); t.loot.boxes[0].open = true; nap(); const bool filled = !t.loot.boxes[0].open; t.loot.boxes[0].open = true; t.dayLen = 24; Go(t, 0.4); const bool stay = t.hour < 8 && t.loot.boxes[0].open; t.dayLen = 0;
	Say(filled && stay, "после сна вещи не сыплются второй раз тем же утром", F("пополнило %d, лежит дальше %d, час %.2f", filled, stay, t.hour));

	// 8. границы ночи: с 20.5 до 6, тосты игроку
	k.clear(20.42); t.hero.god = true; t.dayLen = 12; t.cues.clear(); Go(t, 0.12); const bool night = t.Night() && Count(t, Cue::Toast, "Ночь. Охотники вышли, их жжёт ультрафиолет: V"); t.hour = 5.94; t.cues.clear(); Go(t, 0.12); const bool dawn = !t.Night() && Count(t, Cue::Toast, "Утро. Охотники ушли"); t.dayLen = 0;
	Say(night && dawn, "ночь с 20.5 до 6", F("ночь %d, утро %d", night, dawn));
	{ t.hour = 20.49; const bool eve = t.Night(); t.hour = 20.5; const bool dusk = t.Night(); t.hour = 5.99; const bool late = t.Night(); t.hour = 6; const bool morn6 = t.Night(); Say(!eve && dusk && late && !morn6, "часы ночи 20.5 и 6", F("%d %d %d %d", eve, dusk, late, morn6)); }

	// 9. иммунитет: ночью на улице тает, солнце и лампы возвращают, фонарь ночью держит
	k.clear(23); t.immune = 90; Go(t, 2.0); const double nImm = t.immune; k.clear(12); t.immune = 90; Go(t, 2.0); const double sImm = t.immune; t.Respawn(k.safe + UP * 0.1, 0); t.hour = 23; t.immune = 90; Go(t, 0.6); const double lImm = t.immune;
	k.clear(23); t.immune = 90; t.ToggleUv(); Go(t, 2.0); const double uImm = t.immune; if (t.uvOn) t.ToggleUv();
	Say(std::abs(nImm - 88) < 0.4 && sImm > 108 && lImm > 110 && std::abs(uImm - 90) < 0.4, "иммунитет тает ночью, свет возвращает, фонарь держит", F("ночь %.1f, солнце %.1f, лампы %.1f, фонарь %.1f", nImm, sImm, lImm, uImm));

	// 10. без иммунитета здоровье тает
	k.clear(23); t.hero.frozen = false; t.hero.god = false; t.immune = 0; t.hero.hp = 100; Go(t, 2.0); Say(t.hero.hp < 85 && t.hero.hp > 78 && t.immune <= 0, "нулевой иммунитет снимает здоровье", F("здоровье %.1f, иммунитет %.1f", t.hero.hp, t.immune));

	// 11. охотники днём уходят, ночью снова выходят
	t.populate = true; k.clear(22); t.hero.god = true; t.Spawn(Breed::Hunter, k.around(k.street, 28)); int hunt = 0; for (const auto& z : t.foes) hunt += !z->dead && z->breed == Breed::Hunter; t.hour = 11; Go(t, 1.4); int dayH = 0; for (const auto& z : t.foes) dayH += !z->dead && z->breed == Breed::Hunter; t.hour = 22; Go(t, 4.0, [&] { int n = 0; for (const auto& z : t.foes) n += !z->dead && z->breed == Breed::Hunter; return n > 0; }); int nightH = 0; for (const auto& z : t.foes) nightH += !z->dead && z->breed == Breed::Hunter;
	Say(hunt > 0 && dayH == 0 && nightH > 0 && live() >= 6, "охотники уходят днём и возвращаются ночью", F("ночь %d, день %d, снова %d, живых %d", hunt, dayH, nightH, live())); t.populate = false;

	// 12. обычный рестарт: герой ходит, иммунитет полный
	k.clear(16); t.hero.frozen = false; t.hero.Hurt(40, t.hero.pk.pos + V(1, 0, 0)); t.Respawn(k.street, 0); Go(t, 0.3); Say(!t.hero.frozen && !t.hero.dead && t.hero.hp > 99 && t.immune > IMMUNE - 1 && walk() > 0.25, "рестарт поднимает героя", F("застыл %d, здоровье %.0f, иммунитет %.0f", t.hero.frozen, t.hero.hp, t.immune));

	puts(bad ? "ИТОГ: есть ошибки" : "ИТОГ: всё прошло"); return bad != 0;
}
