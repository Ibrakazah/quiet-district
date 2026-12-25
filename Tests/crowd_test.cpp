// Толпа из 25 заражённых и шум: не стоят друг в друге, не проходят сквозь стены, доходят по путям, шаг мира не дольше 2 мс.
#include "kit.h"
int main(int, char** a)
{
	Kit k(a); Town& t = *k.tp; t.hero.god = true;
	const auto hide = [&] { t.hero.Spawn(k.safe, 0); t.hero.god = true; Go(t, 0.25); }; // в убежище чутьё молчит, толпа идёт на шум
	const auto free = [&](const V& p, const V& c) { return p.dist(c) < 1.6 && std::abs(p.y - k.street.y) < 1.2 && !k.w.Overlap(p + UP * 1.08, 0.32, 1.35) && k.w.Ray(p + UP, DOWN, 1.5); };
	const auto linked = [&](const V& p, const V& to) { const auto path = k.nav.Path(p, to); return path.size() >= 2 && path.back().dist(to) < 1.8; };
	const auto pad = [&](const V& c, int i, int n, double r0, const std::vector<V>& taken, const V* to = nullptr) {
		for (int u = 0; u < 120; u++)
		{
			const double ang = (i + u * 0.41) * 2 * PI_ / std::max(n, 1), r = r0 + (u % 10) * 0.5; const V q = c + V(std::cos(ang), 0, std::sin(ang)) * r, p = k.nav.Closest(q);
			if (!free(p, q) || (to && !linked(p, *to))) continue; bool ok = true; for (const V& o : taken) ok = ok && flat(p - o).len() > 1.05; if (ok) return p + UP * 0.05;
		}
		return k.around(c, r0 + i * 0.15);
	};
	const auto crowd = [&](const V& c, double r0, const V* to = nullptr) { std::vector<Foe*> z; std::vector<V> taken; for (int i = 0; i < 25; i++) { const V p = pad(c, i, 25, r0, taken, to); taken.push_back(p); z.push_back(&t.Spawn(Breed::Walker, p)); } return z; };
	const auto near = [&](const std::vector<Foe*>& z) { double m = 9; for (size_t i = 0; i < z.size(); i++) for (size_t j = i + 1; j < z.size(); j++) if (!z[i]->dead && !z[j]->dead && !z[i]->Down() && !z[j]->Down() && std::abs(z[i]->pos.y - z[j]->pos.y) < 1.2) m = std::min(m, flat(z[i]->pos - z[j]->pos).len()); return m; };
	const auto pair = [&](const std::vector<Foe*>& z) { double m = 9; int ia = 0, ib = 1; for (size_t i = 0; i < z.size(); i++) for (size_t j = i + 1; j < z.size(); j++) if (!z[i]->dead && !z[j]->dead && !z[i]->Down() && !z[j]->Down() && std::abs(z[i]->pos.y - z[j]->pos.y) < 1.2) { const double d = flat(z[i]->pos - z[j]->pos).len(); if (d < m) { m = d; ia = int(i); ib = int(j); } } return F("%.2f м #%d/%d сост %d/%d v %.2f/%.2f (%.1f %.1f)/(%.1f %.1f)", m, ia, ib, int(z[ia]->state), int(z[ib]->state), z[ia]->vel.len(), z[ib]->vel.len(), z[ia]->pos.x, z[ia]->pos.z, z[ib]->pos.x, z[ib]->pos.z); };
	const auto wall = [&](const Foe& f) { if (f.dead || f.Down() || f.state == St::Climb || f.state == St::Hop) return false; V c = f.pos + UP * 0.9; return k.w.Push(c, 0.12); };
	const auto hunt = [&](V& lure, V& from, double& plen) {
		plen = 0; for (int i = 0; i < 36; i++) for (int j = 0; j < 36; j++)
		{
			const double aa = i * 0.31, bb = j * 0.29; const V qa = k.street + V(std::cos(aa), 0, std::sin(aa)) * (6 + i % 7), qb = k.street + V(std::cos(bb), 0, std::sin(bb)) * (12 + j % 9);
			const V pa = k.nav.Closest(qa), pb = k.nav.Closest(qb); if (!free(pa, qa) || !free(pb, qb)) continue;
			const V d = pb - pa; const double L = flat(d).len(); if (L < 8 || L > 22 || !k.w.Ray(pa + UP * 1.2, flat(d).norm(), L)) continue;
			const auto path = k.nav.Path(pa, pb); if (path.size() < 2 || path.back().dist(pb) > 1.6) continue;
			double len = 0; for (size_t u = 1; u < path.size(); u++) len += path[u].dist(path[u - 1]); if (len < L * 1.18) continue;
			lure = pb + UP * 0.05; from = pa + UP * 0.05; plen = len; return true;
		}
		lure = k.street; from = k.around(k.street, 11); return false;
	};

	// 1. шум поднимает толпу: 25 бродяг слышат и идут
	k.clear(15.5); hide(); { auto z = crowd(k.street, 8); Go(t, 0.4); t.Noise(k.street, 36); int heard = 0; Go(t, 1.1); for (Foe* f : z) heard += f->state == St::Notice || f->state == St::Seek || f->state == St::Chase; Say(heard >= 23, "шум поднимает толпу", F("услышали %d из 25", heard)); }

	// 2. слабый шум: ближний слышит, дальний нет (радиус r)
	k.clear(15.5); hide(); { std::vector<V> taken; Foe& lo = t.Spawn(Breed::Walker, pad(k.street, 0, 8, 6, taken)); taken.push_back(lo.pos); Foe& hi = t.Spawn(Breed::Walker, pad(k.street, 4, 8, 14, taken)); Go(t, 0.35); const double da = lo.pos.dist(k.street), db = hi.pos.dist(k.street); t.Noise(k.street, 10); Go(t, 0.9); Say(da < 10 && lo.state != St::Idle && lo.state != St::Wander && db > 10 && (hi.state == St::Idle || hi.state == St::Wander), "шум слышен в радиусе r", F("ближний %.1f м %d, дальний %.1f м %d", da, int(lo.state), db, int(hi.state))); }

	// 3. ночью шум дальше: r * 1.35
	k.clear(22); hide(); { std::vector<V> taken; Foe& f = t.Spawn(Breed::Walker, pad(k.street, 2, 8, 12, taken)); Go(t, 0.35); const double d = f.pos.dist(k.street); t.Noise(k.street, 10); Go(t, 0.9); Say(d > 10 && d < 13.5 && f.state != St::Idle && f.state != St::Wander, "ночью шум слышен дальше", F("до шума %.1f м, состояние %d", d, int(f.state))); }

	// 4. шум в убежище никого не зовёт
	k.clear(15.5); hide(); { Foe& f = t.Spawn(Breed::Walker, k.around(k.safe, 12)); Go(t, 0.35); t.Noise(k.safe, 40); Go(t, 1.0); Say(f.state == St::Idle || f.state == St::Wander, "шум в убежище не зовёт", F("состояние %d, до героя %.1f", int(f.state), f.pos.dist(t.hero.pk.pos))); }

	k.street = k.nav.Closest(V(0, 0.2, 20)); // толпу дальше гоняем по заставленной главной улице, а не по пустому углу
	// 5–9. толпа идёт на шум за стеной: пути, стены, не стоят друг в друге, шаг мира
	k.clear(15.5); hide();
	{
		V lure, from; double plen = 0; const bool blocked = hunt(lure, from, plen); auto z = crowd(from, 3.4, &lure); const double gap0 = near(z); int ready = 0; std::vector<V> born(z.size()); for (size_t i = 0; i < z.size(); i++) { born[i] = z[i]->pos; ready += linked(z[i]->pos, lure); } Go(t, 0.4); t.Noise(lure, 42);
		int inwall = 0, through = 0, nan = 0, fell = 0, came = 0, ticks = 0, stand = 0; double gap = 9, gapWalk = 9, gapStand = 9, ms = 0, worst = 0, s = 0; std::string tight, tightStand; std::vector<V> was(z.size()); std::vector<char> seen(z.size()); for (size_t i = 0; i < z.size(); i++) was[i] = z[i]->pos;
		for (; s < 50; s += DT)
		{
			if (std::fmod(s, 6) < DT) t.Noise(lure, 42); // повтор шума, иначе Seek сбрасывается через 40 с
			const auto t0 = std::chrono::steady_clock::now(); t.Tick(DT); const double m = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(); if (s > 0.4) { ms += m; worst = std::max(worst, m); ticks++; }
			gap = std::min(gap, near(z)); int walking = 0, still = 0; for (Foe* f : z) { walking += f->state == St::Seek || f->state == St::Chase || f->state == St::Wander; still += f->vel.len() < 0.15; } if (walking >= 8) { const double g = near(z); if (g < gapWalk) { gapWalk = g; tight = pair(z); } }
			if (still >= 10) { const double g = near(z); if (g < gapStand) { gapStand = g; tightStand = pair(z); } stand += g < 0.30; } t.cues.clear();
			for (size_t i = 0; i < z.size(); i++)
			{
				Foe& f = *z[i]; nan += !Fin(f.pos); fell += f.pos.y < k.street.y - 3; inwall += wall(f); seen[i] = seen[i] || f.pos.dist(lure) < 4.2;
				const V d = f.pos - was[i]; const double L = d.len(); if (L > 0.04 && L < 1.2) { const Hit h = k.w.Ray(was[i] + UP * 1.1, d.norm(), L); through += h && std::abs(h.n.y) < 0.45; } was[i] = f.pos;
			}
			came = 0; for (char v : seen) came += v; if (came >= 25 && s > 8) break;
		}
		came = 0; std::string miss; for (size_t i = 0; i < z.size(); i++) { came += seen[i]; if (!seen[i]) { const auto path = k.nav.Path(z[i]->pos, lure); double plen2 = 0; for (size_t u = 1; u < path.size(); u++) plen2 += path[u].dist(path[u - 1]); miss += F(" %d: старт %.1f %.1f, сейчас %.1f %.1f, %.0fм, путь ещё %.0f, v %.2f", int(i), born[i].x, born[i].z, z[i]->pos.x, z[i]->pos.z, z[i]->pos.dist(lure), plen2, z[i]->vel.len()); } }
		Say(blocked && plen > 8 && ready == 25 && came == 25, "толпа доходит по путям", F("стена %d, путь есть у %d, пришло %d из 25 за %.1f с, путь %.1f м%s", blocked, ready, came, s, plen, miss.c_str()));
		Say(gap0 > 0.9 && gap > 0.45 && gapStand > 0.45, "не стоят друг в друге", F("на старте %.2f м, за путь %.2f, стоя %s, кадров ближе 0.30: %d, на ходу %s", gap0, gap, tightStand.c_str(), stand, tight.c_str()));
		Say(inwall < 20 && through < 12 && !nan && !fell, "не проходят сквозь стены", F("в стене %d, сквозь стену %d, NaN %d, упали %d", inwall, through, nan, fell));
		Say(ticks > 60 && ms / ticks <= 2.0, "шаг мира не дольше 2 мс", F("среднее %.2f мс, худший %.1f, шагов %d", ticks ? ms / ticks : 0, worst, ticks));
	}

	// 10. вокруг героя бьют не больше трёх сразу
	k.clear(15.5); t.hero.god = true; { auto z = crowd(k.street, 5); Go(t, 0.3); t.Noise(t.hero.pk.pos, 28); int peak = 0; Go(t, 16, [&] { peak = std::max(peak, t.Attackers()); t.cues.clear(); return false; }); Say(peak <= 3 && peak >= 1, "бьют не больше трёх сразу", F("пик атак %d, рядом %d", peak, int(z.size()))); }

	// 11. без шума бродяга чует героя ближе 2.6 м и не чует дальше
	k.clear(15.5); { Foe& lo = t.Spawn(Breed::Walker, t.hero.pk.pos + t.hero.pk.Fwd() * 2.0); Foe& hi = t.Spawn(Breed::Walker, t.hero.pk.pos + t.hero.pk.Fwd() * -5.2); Go(t, 0.45); Say(!lo.Unaware() && hi.Unaware(), "чуют героя ближе 2.6 м", F("ближний %d, дальний %d, до дальнего %.1f", int(lo.state), int(hi.state), hi.pos.dist(t.hero.pk.pos))); }

	// 12. сходятся к шуму на улице
	k.clear(15.5); hide(); { auto z = crowd(k.street, 9, &k.street); Go(t, 0.3); t.Noise(k.street, 40); int came = 0, stuck = 0, lost = 0; double left = 0, s = 0; std::string miss; std::vector<char> seen(z.size()); for (; s < 40; s += DT) { if (std::fmod(s, 6) < DT) t.Noise(k.street, 40); t.Tick(DT); came = 0; stuck = 0; for (size_t i = 0; i < z.size(); i++) { seen[i] = seen[i] || z[i]->pos.dist(k.street) < 4.2; came += seen[i]; stuck += wall(*z[i]); } t.cues.clear(); if (came >= 25) break; } came = 0; stuck = 0; lost = 0; left = 0; for (size_t i = 0; i < z.size(); i++) { came += seen[i]; stuck += wall(*z[i]); if (!seen[i]) { const auto path = k.nav.Path(z[i]->pos, k.street); double plen2 = 0; for (size_t u = 1; u < path.size(); u++) plen2 += path[u].dist(path[u - 1]); lost++; left += z[i]->pos.dist(k.street); miss += F(" %.0fм/%d v%.2f путь%.0f (%.0f %.0f)", z[i]->pos.dist(k.street), int(z[i]->state), z[i]->vel.len(), plen2, z[i]->pos.x, z[i]->pos.z); } } Say(came >= 23 && stuck == 0, "сходятся к шуму и стоят не в стене", F("у шума %d из 25 за %.1f с, в стене %d, не дошли %d ещё %.1f м%s", came, s, stuck, lost, lost ? left / lost : 0, miss.c_str())); }

	puts(bad ? "ИТОГ: есть ошибки" : "ИТОГ: всё прошло"); return bad != 0;
}
