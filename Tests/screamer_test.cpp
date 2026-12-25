// Крикунья и громила: срыв крика, предел подмоги, удар, таран и промах. Без Unreal, на настоящей карте.
#include "kit.h"
int main(int, char** a)
{
	Kit k(a); Town& t = *k.tp;
	const auto who = [&](Breed b) -> Foe* { for (auto& f : t.foes) if (!f->dead && f->breed == b) return f.get(); return nullptr; };
	const auto extra = [&] { int n = 0; for (auto& f : t.foes) n += !f->dead && f->breed != Breed::Screamer; return n; };
	const auto dash = [&](double f, double r) { t.hero.want = Input(); t.hero.want.f = f; t.hero.want.r = r; t.hero.want.jump = true; t.Tick(DT); t.hero.want = Input(); };

	// 1. крик поднимает не больше трёх, тост и шум на весь квартал
	k.clear(15.5); t.hero.god = true; t.Spawn(Breed::Screamer, k.around(k.street, 11)); Go(t, 0.4); t.Noise(k.street, 40);
	bool yelled = false; Go(t, 8, [&] { Foe* s = who(Breed::Screamer); yelled = yelled || (s && s->state == St::Scream); return extra() > 0 || Count(t, Cue::Toast, "Крикунья подняла квартал") > 0; });
	Go(t, 0.5); const int n1 = extra(); int run = 0, walk = 0; for (auto& f : t.foes) { run += !f->dead && f->breed == Breed::Runner; walk += !f->dead && f->breed == Breed::Walker; }
	Say(yelled && n1 >= 1 && n1 <= 3 && Count(t, Cue::Toast, "Крикунья подняла квартал") && Count(t, Cue::Sound, "shriek"), "крик зовёт не больше трёх", F("крик %d, подмога %d, бегунов %d бродяг %d", yelled, n1, run, walk));

	// 2. второй крик добавляет не больше одного, всего не больше четырёх; третий уже никого
	int screams = 0, n2 = n1, n3 = n1; St was = St::Idle; double quiet = 0;
	Go(t, 36, [&] { Foe* s = who(Breed::Screamer); if (s) { if (s->state == St::Scream && was != St::Scream) screams++; was = s->state; } if (screams >= 2) n2 = extra(); if (screams >= 3) { n3 = extra(); quiet += DT; } return screams >= 3 && quiet > 1.4; });
	Say(screams >= 2 && n2 - n1 <= 1 && n2 <= 4, "второй крик зовёт не больше одного", F("криков %d, после первого %d, после второго %d", screams, n1, n2));
	Say(screams >= 3 && n3 == n2 && n3 <= 4, "третий крик никого не зовёт", F("криков %d, подмога %d", screams, n3));

	// 3. удар до зова срывает крик: тост есть, подмоги нет
	k.clear(15.5); t.hero.god = true; { Foe& s = t.Spawn(Breed::Screamer, k.around(k.street, 8)); Go(t, 0.3); t.Noise(k.street, 40); double wait = 0; Go(t, 8, [&] { wait += DT; return s.state == St::Scream; }); const bool on = s.state == St::Scream; s.Hit(12, (t.hero.pk.pos - s.pos).norm(), 3.4, HitKind::Body); const bool torn = Count(t, Cue::Toast, "Крик сорван") > 0 && s.state != St::Scream && !s.dead; Go(t, 1.25); Say(on && torn && extra() == 0 && Count(t, Cue::Toast, "Крикунья подняла квартал") == 0, "удар срывает крик", F("крик %d, сорван %d, подмога %d, ждали %.1f с", on, torn, extra(), wait)); }

	// 4. после крика крикунья отходит, если герой ближе 7 м
	k.clear(15.5); t.hero.god = true; t.Spawn(Breed::Screamer, k.around(k.street, 5.2)); Go(t, 0.3); t.Noise(k.street, 30); Go(t, 8, [&] { Foe* s = who(Breed::Screamer); return s && s->state == St::Scream; }); Foe* sc = who(Breed::Screamer); const bool on = sc && sc->state == St::Scream; Go(t, 2.8, [&] { Foe* s = who(Breed::Screamer); return !s || s->state != St::Scream; }); sc = who(Breed::Screamer); const double d0 = sc ? sc->pos.dist(t.hero.pk.pos) : 0; Go(t, 6, [&] { Foe* s = who(Breed::Screamer); return s && s->pos.dist(t.hero.pk.pos) > d0 + 1.5; }); sc = who(Breed::Screamer); const double d1 = sc ? sc->pos.dist(t.hero.pk.pos) : 0; Say(on && sc && d0 < 7.2 && d1 > d0 + 1.5, "после крика крикунья отходит", F("было %.1f м, стало %.1f м", d0, d1));

	// 5. рука громилы снимает 30
	k.clear(15.5); { Foe& b = t.Spawn(Breed::Brute, k.around(k.street, 2.2)); Go(t, 0.25); const double hp = t.hero.hp; Go(t, 8, [&] { LookAt(t, b.Head()); return t.hero.hp < hp; }); Say(std::abs((hp - t.hero.hp) - 30) < 0.1, "рука громилы снимает 30", F("здоровье %.1f, до него %.2f м", t.hero.hp, b.pos.dist(t.hero.pk.pos))); }

	// 6. отойти от замаха: рука громилы мимо, он открыт на 0.9 с
	k.clear(15.5); { Foe& b = t.Spawn(Breed::Brute, k.around(k.street, 2.4)); Go(t, 0.25); const double hp = t.hero.hp; bool swung = false, opened = false; Go(t, 8, [&] { LookAt(t, b.Head()); if (b.state == St::Attack) { swung = true; t.hero.want.f = -1; t.hero.want.sprint = true; t.hero.pk.yaw = t.hero.yaw; } opened = opened || b.Opened() > 0.5; return swung && b.state != St::Attack; }); t.hero.want = Input(); Say(swung && t.hero.hp == hp && opened, "отошёл: рука громилы мимо", F("замах %d, здоровье %.0f, открыт %d", swung, t.hero.hp, opened)); }

	// 7. таран громилы снимает 38
	k.clear(15.5); { Foe& b = t.Spawn(Breed::Brute, k.around(k.street, 10)); Go(t, 0.3); t.Noise(k.street, 40); bool rush = false; const double hp = t.hero.hp; Go(t, 10, [&] { LookAt(t, b.Head()); rush = rush || b.state == St::Charge; return t.hero.hp < hp; }); Say(rush && std::abs((hp - t.hero.hp) - 38) < 0.1, "таран громилы снимает 38", F("таран %d, здоровье %.1f", rush, t.hero.hp)); }

	// 8. рывок в сторону от тарана: удар мимо
	k.clear(15.5); { Foe& b = t.Spawn(Breed::Brute, k.around(k.street, 10)); Go(t, 0.3); t.Noise(k.street, 40); bool rush = false, slipped = false; const double hp = t.hero.hp; Go(t, 10, [&] { LookAt(t, b.Head()); if (b.state == St::Charge) { rush = true; if (!slipped && b.pos.dist(t.hero.pk.pos) < 3.4) { dash(0, 1); slipped = true; } if (slipped) { t.hero.want.f = 0; t.hero.want.r = 1; t.hero.want.sprint = true; } } return rush && b.state != St::Charge && b.state != St::Windup; }); t.hero.want = Input(); Say(rush && slipped && t.hero.hp == hp, "рывок уводит от тарана", F("таран %d, рывок %d, здоровье %.0f", rush, slipped, t.hero.hp)); }

	// 9. обычный удар трубой громилу не валит и не сбивает с ног
	k.clear(15.5); t.hero.god = true; { Foe& b = t.Spawn(Breed::Brute, t.hero.pk.pos + t.hero.pk.Fwd() * 1.6); Go(t, 0.15); LookAt(t, b.Hips() + UP * 0.3); const double hp = b.hp; t.hero.Attack(); t.hero.Release(); Go(t, 0.45); Say(b.hp < hp && !b.dead && !b.Down() && b.state != St::Stagger, "труба не валит громилу", F("здоровье %.0f из %.0f, состояние %d", b.hp, hp, int(b.state))); }

	// 10. пока крик на откате, рука крикуньи снимает 7
	k.clear(15.5); { Foe& s = t.Spawn(Breed::Screamer, t.hero.pk.pos + t.hero.pk.Fwd() * 1.35); Go(t, 0.15); const double hp = t.hero.hp; Go(t, 1.8, [&] { LookAt(t, s.Head()); return t.hero.hp < hp; }); Say(std::abs((hp - t.hero.hp) - 7) < 0.1, "рука крикуньи снимает 7", F("здоровье %.1f, состояние %d, до неё %.2f м", t.hero.hp, int(s.state), s.pos.dist(t.hero.pk.pos))); }

	puts(bad ? "ИТОГ: есть ошибки" : "ИТОГ: всё прошло"); return bad != 0;
}
