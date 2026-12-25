// Бой: лёгкий и сильный удар, очередь, нога, разбег в воздухе, добивание, один урон за удар, срыв замаха.
#include "kit.h"
int main(int, char** a)
{
	Kit k(a); Town& t = *k.tp;
	const auto ready = [&] { k.clear(15.5); t.hero.god = true; t.hero.wear = 100; t.hero.want = Input(); t.hero.hold = false; t.hero.Guard(false); Go(t, 0.75); }; // Spawn не сбрасывает atkT и kickT
	const auto aim = [&](const V& p) { LookAt(t, p); t.Tick(DT); LookAt(t, p); }; // камера обновляется в Frame в конце Tick
	const auto put = [&](double d) { Foe& z = t.Spawn(Breed::Walker, t.hero.pk.pos + t.hero.pk.Fwd() * d); z.hp = z.hp0 = 200; Go(t, 0.12); return &z; };
	const auto tap = [&] { t.hero.Attack(); t.hero.Release(); };
	const auto waitHit = [&](Foe& z, double hp, double lim) { Go(t, lim, [&] { return z.hp < hp - 0.01; }); return hp - z.hp; };
	const auto drops = [&](Foe& z, double secs) { int n = 0; double last = z.hp; Go(t, secs, [&] { if (z.hp < last - 0.01) { n++; last = z.hp; } return false; }); return n; };
	const auto open = [&] { for (int i = 0; i < 64; i++) { const V p = k.around(k.street, 0.8 + i * 0.35); bool free = k.w.Ray(p + UP, DOWN, 1.6).ok && !k.w.Overlap(p + UP * 0.95, 0.34, 1.7); for (const V& d : {V(1, 0, 0), V(-1, 0, 0), V(0, 0, 1), V(0, 0, -1)}) for (double s : {0.6, 1.2, 1.8, 2.4}) free = free && !k.w.Overlap(p + d * s + UP * 0.95, 0.34, 1.7); if (free) return p; } return k.street; };
	const auto lane = [&](V& at, double& yaw) { for (int i = 0; i < 24; i++) { yaw = i * PI_ / 12; const V f(-std::sin(yaw), 0, -std::cos(yaw)); at = open(); bool ok = true; for (double s = 1; s <= 11; s += 1) ok = ok && !k.w.Overlap(at + f * s + UP * 0.95, 0.34, 1.7) && k.w.Ray(at + f * s + UP, DOWN, 1.6).ok; if (ok) return true; } at = k.street; yaw = 0; return false; };

	// 1. лёгкий в корпус: 27, силы −15, попадание одно
	ready(); { Foe& z = *put(1.25); aim(z.Hips() + UP * 0.2); const double hp = z.hp, st = t.hero.stamina; tap(); const int n = drops(z, 0.7); Say(n == 1 && std::abs((hp - z.hp) - 27) < 0.05 && st - t.hero.stamina > 14, "лёгкий удар в корпус снимает 27", F("урона %.2f, попаданий %d, силы %.1f→%.1f", hp - z.hp, n, st, t.hero.stamina)); }

	// 2. взгляд в голову: 42
	ready(); { Foe& z = *put(1.25); aim(z.Head()); const double hp = z.hp; tap(); waitHit(z, hp, 0.55); Say(std::abs((hp - z.hp) - 42) < 0.05, "удар в голову снимает 42", F("урона %.2f, до цели %.2f м", hp - z.hp, z.pos.dist(t.hero.pk.pos))); }

	// 3. зажать и отпустить после замаха: сильный 78, валит
	ready(); { Foe& z = *put(1.35); aim(z.Hips() + UP * 0.2); t.hero.hold = true; Go(t, 0.28); const double hp = z.hp, ch = t.hero.charge; t.hero.Release(); waitHit(z, hp, 0.6); Go(t, 0.15); Say(ch > 0.3 && std::abs((hp - z.hp) - 78) < 0.05 && z.Down(), "сильный удар снимает 78 и валит", F("заряд %.2f, урона %.2f, лежит %d", ch, hp - z.hp, z.Down())); }

	// 4. очередь: клик в замахе ставит следующий удар, третий сверху сильнее
	ready(); { Foe& z = *put(1.25); aim(z.Hips() + UP * 0.2); double hp = z.hp, d1 = 0, d2 = 0, d3 = 0; tap(); Go(t, 0.08); t.hero.Attack(); Go(t, 0.8, [&] { aim(z.Hips() + UP * 0.2); if (d1 == 0 && z.hp < hp - 0.01) d1 = hp - z.hp; if (d1 > 0 && d2 == 0 && z.hp < hp - d1 - 0.01) d2 = hp - d1 - z.hp; return d2 > 0; }); t.hero.Release(); Go(t, 0.45); hp = z.hp; tap(); waitHit(z, hp, 0.55); d3 = hp - z.hp; Say(std::abs(d1 - 27) < 0.05 && std::abs(d2 - 27) < 0.05 && std::abs(d3 - 27 * 1.35) < 0.08, "очередь из трёх, третий сверху", F("%.2f + %.2f + %.2f", d1, d2, d3)); }

	// 5. стоячий пинок: 10 + разбег, без валения на месте
	ready(); { Foe& z = *put(1.15); aim(z.Hips() + UP * 0.2); const double hp = z.hp, run = std::max(0.0, t.hero.pk.vel.dot(t.hero.pk.Fwd())); t.hero.Kick(); waitHit(z, hp, 0.45); Say(std::abs((hp - z.hp) - (10 + run * 1.2)) < 0.4 && !z.dead, "удар ногой снимает около 10", F("урона %.2f, разбег %.2f, лежит %d", hp - z.hp, run, z.Down())); }

	// 6. разбег, прыжок, пинок в воздухе: урон 8+3·скорость, валит
	ready(); { V at; double yaw = 0; const bool road = lane(at, yaw); t.Respawn(at, yaw); t.hero.god = true; t.hero.wear = 100; Go(t, 0.35); const V f = t.hero.pk.Fwd(); Foe& z = t.Spawn(Breed::Walker, at + f * 8.2); z.hp = z.hp0 = 200; Go(t, 0.1); t.hero.want.f = 1; t.hero.want.sprint = true; double spd = 0, run = 0, hp = z.hp, dmg = 0; bool air = false, kicked = false; Go(t, 3.2, [&] { LookAt(t, z.Hips() + UP * 0.3); t.hero.want.f = 1; t.hero.want.sprint = true; const double dist = flat(z.pos - t.hero.pk.pos).len(); if (!air && t.hero.pk.grounded && t.hero.pk.Speed() > 5.6 && dist < 4.1 && dist > 2.3) { t.hero.want.jump = true; air = true; } else t.hero.want.jump = false; if (air && !t.hero.pk.grounded && !kicked && dist < 2.45) { spd = t.hero.pk.Speed(); run = std::max(0.0, t.hero.pk.vel.dot(t.hero.pk.Fwd())); hp = z.hp; t.hero.Kick(); kicked = true; } if (kicked && z.hp < hp - 0.01) { dmg = hp - z.hp; return true; } return dist < 0.7; }); t.hero.want = Input(); Say(road && kicked && dmg > 20 && std::abs(dmg - (8 + run * 3)) < 1.2 && z.Down(), "удар с разбега в воздухе", F("дорога %d, пинок %d, скорость %.2f, урона %.2f, ждали %.2f, лежит %d", road, kicked, spd, dmg, 8 + run * 3, z.Down())); }

	// 7. лежачего трубой не достать, ногой добивают на 62 после 0.3 с
	ready(); { Foe& z = *put(1.4); Go(t, 0.2); z.Hit(12, t.hero.pk.Fwd(), 9.5, HitKind::Heavy); Go(t, 0.45, [&] { return z.state == St::Down && z.DownFor() >= 0.32; }); const V h = z.Hips(); t.hero.pk.Reset(V(h.x, t.hero.pk.pos.y, h.z) - t.hero.pk.Fwd() * 0.85, t.hero.yaw); Go(t, 0.2); aim(z.Hips()); const double hp = z.hp; tap(); Go(t, 0.55); const bool pipe = z.hp < hp - 0.01; t.hero.Kick(); waitHit(z, hp, 0.45); Say(!pipe && z.Down() && std::abs((hp - z.hp) - 62) < 0.05, "добивание лежачего ногой", F("труба %d, урона %.2f, лежал %.2f с", pipe, hp - z.hp, z.DownFor())); }

	// 8. один взмах — одно падение здоровья, даже если стоять рядом дольше удара
	ready(); { Foe& z = *put(1.2); aim(z.Head()); const double hp = z.hp; tap(); const int n = drops(z, 0.85); Say(n == 1 && hp - z.hp > 20, "урон ровно один раз за удар", F("попаданий %d, урона %.2f", n, hp - z.hp)); }

	// 9. попадание по герою в замахе: удар срывается, враг не получает урон; заряд тоже гаснет
	ready(); { t.hero.god = false; Foe& z = *put(1.25); aim(z.Hips() + UP * 0.2); tap(); Go(t, 0.05); const double hp = z.hp, me = t.hero.hp; t.hero.Hurt(13, t.hero.pk.pos + t.hero.pk.Fwd() * 1.4, 2); const bool hurt = t.hero.hp < me - 12; Go(t, 0.55); const bool miss = z.hp > hp - 0.01; t.hero.hold = true; Go(t, 0.28); const double ch = t.hero.charge; t.hero.Hurt(13, t.hero.pk.pos + t.hero.pk.Fwd() * 1.4, 2); const bool cut = ch > 0.3 && t.hero.charge == 0; t.hero.hold = false; t.hero.Release(); Go(t, 0.4); Say(hurt && miss && cut, "попадание срывает замах героя", F("героя ударили %d, враг цел %d, урона врагу %.2f, заряд %.2f→%.2f", hurt, miss, hp - z.hp, ch, t.hero.charge)); }

	// 10. после срыва следующий лёгкий снова первый в серии, не третий сверху
	ready(); { t.hero.god = false; Foe& z = *put(1.25); aim(z.Hips() + UP * 0.2); tap(); waitHit(z, z.hp, 0.5); Go(t, 0.42); aim(z.Hips() + UP * 0.2); tap(); waitHit(z, z.hp, 0.5); Go(t, 0.12); t.hero.Hurt(13, t.hero.pk.pos + t.hero.pk.Fwd() * 1.4, 2); Go(t, 0.55); z.hp = 200; aim(z.Hips() + UP * 0.15); const double hp = z.hp; tap(); waitHit(z, hp, 0.55); const double d = hp - z.hp; Say(std::abs(d - 27) < 0.08 || std::abs(d - 42) < 0.08, "после срыва серия начинается сначала", F("урона %.2f, ждали 27 или 42, не 36.45", d)); }

	puts(bad ? "ИТОГ: есть ошибки" : "ИТОГ: всё прошло"); return bad != 0;
}
