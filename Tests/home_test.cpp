// Жилые дома: герой входит и выходит, заражённые любого вида внутрь не попадают.
#include "kit.h"
int main(int, char** a)
{
	Kit k(a); Town& t = *k.tp; const Breed ALL[6] = {Breed::Walker, Breed::Runner, Breed::Brute, Breed::Screamer, Breed::Hunter, Breed::Spitter};
	const auto mid = [](const Home& h) { return (h.lo + h.hi) * 0.5; };
	const auto away = [&](const Home& h) { const V m = mid(h); return (h.out - V(m.x, h.out.y, m.z)).norm(); };
	const auto side = [&](const Home& h) { return cross(UP, away(h)); };
	const auto at = [&](const Home& h, double u, double s) { const V q = h.out + away(h) * u + side(h) * s, p = k.nav.Closest(q); return (flat(p - q).len() < 2.2 && std::abs(p.y - h.out.y) < 1.2 ? p : q) + UP * 0.05; };
	const auto roof = [&](const Home& h) { const V m = mid(h); const Hit g = k.w.Ray(V(m.x, h.hi.y + 2.4, m.z), DOWN, 4); return g ? g.p : V(m.x, h.hi.y, m.z); };
	const auto room = [](const Home& h, const V& p) { return h.In(p, -0.2) && p.y < h.lo.y + 2.35; }; // комната, не крыша hi.y=3.3
	const auto enter = [&](const Home& h) { const V m = mid(h); t.hero.Spawn(h.out + away(h) * 1.6 + UP * 0.12, 0); Go(t, 0.25); bool in = false; Go(t, 6, [&] { LookAt(t, V(m.x, h.lo.y + 1.4, m.z)); t.hero.want = Input(); t.hero.want.f = 1; t.hero.want.sprint = true; in = h.In(t.hero.pk.pos, -0.45); return in; }); t.hero.want = Input(); return in && h.In(t.hero.pk.pos); };
	const auto leave = [&](const Home& h) { bool out = false; Go(t, 6, [&] { LookAt(t, h.out + away(h) * 2.2); t.hero.want = Input(); t.hero.want.f = 1; t.hero.want.sprint = true; out = !h.In(t.hero.pk.pos) && flat(t.hero.pk.pos - h.out).len() < 2.4; return out; }); t.hero.want = Input(); return out && !h.In(t.hero.pk.pos); };
	const auto mark = [&](const Home& h, int& inn, int& hop, int& climb, std::string& who) { for (auto& f : t.foes) { hop += f->state == St::Hop; climb += f->state == St::Climb; if (room(h, f->pos)) { inn++; if (who.size() < 200) who += F(" %d ст%d:%.2f,%.2f,%.2f", int(f->breed), int(f->state), f->pos.x, f->pos.y, f->pos.z); } } };
	Say(t.homes.size() == 5, "пять жилых домов", F("%d", int(t.homes.size())));

	// 1. герой свободно входит в каждый дом
	{ int n = 0; std::string more; for (const Home& h : t.homes) { k.clear(15.5); t.hero.god = false; const bool in = enter(h); n += in; more += F("%s%d", more.empty() ? "" : " ", in); } Say(n == 5, "герой входит во все дома", F("вошёл %d из 5 [%s]", n, more.c_str())); }

	// 2. герой свободно выходит
	{ int n = 0; std::string more; for (const Home& h : t.homes) { k.clear(15.5); t.hero.god = false; const bool in = enter(h), out = in && leave(h); n += out; more += F("%s%d", more.empty() ? "" : " ", out); } Say(n == 5, "герой выходит из всех домов", F("вышел %d из 5 [%s]", n, more.c_str())); }

	// 3. внутри дом безопасен: шум изнутри не слышен, иммунитет растёт на 40/с
	{ int n = 0; for (const Home& h : t.homes) { k.clear(23); t.hero.god = true; if (!enter(h)) continue; t.immune = 80; const double a0 = t.immune; Foe& f = t.Spawn(Breed::Walker, at(h, 8, 0)); Go(t, 0.3); t.Noise(t.hero.pk.pos, 40); Go(t, 1.2); n += t.Safe(t.hero.pk.pos) && t.immune > a0 + 30 && f.interest < 0.2; } Say(n == 5, "внутри тихо и иммунитет растёт", F("%d из 5", n)); }

	// 4. порог: оказавшийся в доме любого вида выталкивается к двери, запас 0.35 м, скорость 4 м/с
	{ int n = 0, all = 0; std::string miss; for (const Home& h : t.homes) for (Breed br : ALL) { k.clear(15.5); t.hero.god = true; enter(h); const V m = mid(h); Foe& f = t.Spawn(br, V(m.x, h.lo.y + 0.08, m.z)); Go(t, 1.1); all++; const bool ok = !h.In(f.pos) && !t.Shelter(f.pos, 0.35); n += ok; if (!ok) miss += F(" %d@%.2f %.2f", int(br), f.pos.x, f.pos.z); } Say(n == all, "с порога выталкивает любой вид", F("%d из %d%s", n, all, miss.c_str())); }

	// 5. погоня: герой убегает в дом, все виды остаются снаружи
	{ int n = 0; std::string more; for (const Home& h : t.homes) { k.clear(15.5); t.hero.god = true; t.hero.Spawn(at(h, 3.2, 0), 0); Go(t, 0.2); for (int b = 0; b < 6; b++) t.Spawn(ALL[b], at(h, 8.5, (b - 2.5) * 0.7)).Hear(t.hero.pk.pos, 1); const bool in = enter(h); int inn = 0, hop = 0, climb = 0; std::string who; double s = 0; Go(t, 12, [&] { s += DT; mark(h, inn, hop, climb, who); if (std::fmod(s, 1.5) < DT) for (auto& f : t.foes) f->Hear(t.hero.pk.pos, 1); return inn > 0; }); const bool ok = in && !inn && t.hero.hp > 99 && t.Safe(t.hero.pk.pos); n += ok; more += F("%s%.0f%s", more.empty() ? "" : " ", t.hero.hp, inn ? who.c_str() : ""); } Say(n == 5, "погоня: внутрь никто не вошёл", F("%d из 5, здоровье [%s]", n, more.c_str())); }

	// 6. прыжок: бегуны и охотники бегут издалека и перемахивают у дома
	{ int n = 0, hops = 0; std::string more; for (const Home& h : t.homes) { k.clear(15.5); t.hero.god = true; t.hero.Spawn(at(h, 2.4, 0), 0); Go(t, 0.2); for (int b = 0; b < 4; b++) t.Spawn(b % 2 ? Breed::Hunter : Breed::Runner, at(h, 11 + b * 0.5, (b - 1.5) * 1.3)).Hear(t.hero.pk.pos, 1); enter(h); int inn = 0, hop = 0, climb = 0; std::string who; double s = 0; Go(t, 12, [&] { s += DT; mark(h, inn, hop, climb, who); if (std::fmod(s, 1.2) < DT) for (auto& f : t.foes) f->Hear(t.hero.pk.pos, 1); return inn > 0; }); hops += hop; const bool ok = !inn; n += ok; more += F("%s%d/%d%s", more.empty() ? "" : " ", hop, inn, inn ? who.c_str() : ""); } Say(n == 5 && hops > 0, "прыжок у двери не заносит внутрь", F("%d из 5, прыжков [%s], всего %d", n, more.c_str(), hops)); }

	// 7. лазание: бегун и охотник лезут к крыше, в комнату не попадают
	{ int n = 0, climbs = 0; std::string more; for (const Home& h : t.homes) { k.clear(22); t.hero.god = true; enter(h); const V top = roof(h); t.Spawn(Breed::Runner, at(h, 5.5, -1.4)).Hear(top, 1); t.Spawn(Breed::Hunter, at(h, 5.5, 1.4)).Hear(top, 1); int inn = 0, hop = 0, climb = 0; std::string who; double s = 0; Go(t, 14, [&] { s += DT; mark(h, inn, hop, climb, who); if (std::fmod(s, 1.4) < DT) for (auto& f : t.foes) f->Hear(top, 1); return inn > 0; }); climbs += climb; const bool ok = !inn && climb > 0; n += ok; more += F("%s%d/%d%s", more.empty() ? "" : " ", climb, inn, inn ? who.c_str() : ""); } Say(n == 5, "лазание по дому не пускает внутрь", F("%d из 5, лазаний [%s], всего %d", n, more.c_str(), climbs)); }

	// 8. толпа у двери: десяток разных видов давит ко входу
	{ int n = 0; std::string more; for (const Home& h : t.homes) { k.clear(15.5); t.hero.god = true; enter(h); for (int b = 0; b < 12; b++) t.Spawn(ALL[b % 6], at(h, 1.3 + (b % 3) * 0.45, (b / 3 - 1.5) * 0.55)).Hear(h.out, 1); int inn = 0, hop = 0, climb = 0; std::string who; double s = 0; Go(t, 10, [&] { s += DT; mark(h, inn, hop, climb, who); if (std::fmod(s, 1) < DT) for (auto& f : t.foes) f->Hear(h.out, 1); return inn > 0; }); const bool ok = !inn && t.hero.hp > 99; n += ok; more += F("%s%d%s", more.empty() ? "" : " ", inn, inn ? who.c_str() : ""); } Say(n == 5, "толпа у двери не врывается", F("%d из 5 [%s]", n, more.c_str())); }

	// 9. из толпы у двери герой всё равно выходит
	{ int n = 0; std::string more; for (const Home& h : t.homes) { k.clear(15.5); t.hero.god = true; enter(h); for (int b = 0; b < 8; b++) t.Spawn(ALL[b % 6], at(h, 1.6 + (b % 2) * 0.5, (b / 2 - 1.5) * 0.6)).Hear(h.out, 1); Go(t, 1.2); const bool out = leave(h); int inn = 0, hop = 0, climb = 0; std::string who; mark(h, inn, hop, climb, who); const bool ok = out && !inn; n += ok; more += F("%s%d%d", more.empty() ? "" : " ", out, inn); } Say(n == 5, "сквозь толпу у двери можно выйти", F("%d из 5 [%s]", n, more.c_str())); }

	// 10. ночью охотник ближе 4.5 м к двери горит на лампах и в комнату не заходит
	{ int n = 0; std::string more; for (const Home& h : t.homes) { k.clear(22); t.hero.god = true; enter(h); Foe& u = t.Spawn(Breed::Hunter, h.out + away(h) * 2.1 + UP * 0.08); u.Hear(h.out, 1); const double hp0 = u.hp; const bool lit = t.Lamps(u.pos); int inn = 0, hop = 0, climb = 0; std::string who; Go(t, 6, [&] { mark(h, inn, hop, climb, who); return inn > 0; }); const bool burn = u.hp < hp0 - 20 || u.dead || u.state == St::Burn; const bool ok = !inn && lit && burn && t.hero.hp > 99; n += ok; more += F("%s%.0f/%.0f%s", more.empty() ? "" : " ", hp0, u.hp, inn ? who.c_str() : ""); } Say(n == 5, "охотник у ламп дома горит снаружи", F("%d из 5 [%s]", n, more.c_str())); }

	puts(bad ? "ИТОГ: есть ошибки" : "ИТОГ: всё прошло"); return bad != 0;
}
