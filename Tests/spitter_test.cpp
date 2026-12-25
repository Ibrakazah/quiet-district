// Плевун: дистанция, полёт плевка, уход в сторону, стена, один удар, смерть во время плевка.
#include "kit.h"
int main(int, char** argv)
{
	Kit k(argv); Town& t = *k.tp;
	const auto los = [&](const V& from, const V& to) { const V e = to + UP * 1.3 - (from + UP * 1.4); return e.len() < 0.2 || !k.w.Ray(from + UP * 1.4, e.norm(), e.len()); };
	const auto stand = [&](const V& p) { return k.w.Ray(p + UP, DOWN, 1.6).ok && !k.w.Overlap(p + UP * 0.95, 0.34, 1.7); };
	const auto clearPath = [&](const V& a, const V& b) { const V d = flat(b - a); const double L = d.len(); if (L < 1) return false; const V u = d / L; for (double h : {0.85, 1.15, 1.45, 1.8, 2.2}) { const V p = a + UP * h, q = b + UP * (h - 0.1), e = q - p; if (k.w.Ray(p, e.norm(), e.len())) return false; } for (double s = 0.5; s < L - 0.3; s += 0.45) { const V p = a + u * s; if (!stand(p) || k.w.Ray(p + UP * 1.1, UP, 1.4)) return false; } return true; };
	const auto sideFree = [&](const V& p, const V& along) { const V s = cross(flat(along).norm(), UP); for (double m : {1.5, 3.0, 4.2}) if (!stand(p + s * m) || !stand(p - s * m)) return false; return true; };
	V yard = k.street, perch = k.around(k.street, 11); bool lane = false;
	for (int i = 0; i < 80 && !lane; i++)
	{
		const V h = i ? k.around(k.street, 1.0 + (i % 10) * 0.55) : k.street; if (!stand(h)) continue;
		for (int j = 0; j < 64 && !lane; j++)
		{
			const V dir(std::cos(j * 0.1), 0, std::sin(j * 0.1)), f = k.nav.Closest(h + dir * 11); if (flat(f - h).len() < 9.5 || flat(f - h).len() > 12.5 || !stand(f) || !clearPath(f, h) || !sideFree(h, f - h)) continue;
			yard = h; perch = f + UP * 0.05; lane = true;
		}
	}
	const auto place = [&](const V& heroAt, const V& foeAt) { k.clear(15.5); t.Respawn(heroAt, 0); t.hour = 15.5; t.hero.god = false; t.hero.want = Input(); Go(t, 0.35); Foe& f = t.Spawn(Breed::Spitter, foeAt); Go(t, 0.25); t.Noise(t.hero.pk.pos, 40); return &f; };
	const auto wake = [&](Foe& f) { Go(t, 12, [&] { LookAt(t, f.Head()); return f.state == St::Spit || f.dead; }); };
	Say(lane, "есть открытая линия для плевка", F("герой %.1f %.1f, плевун %.1f %.1f, %.1f м", yard.x, yard.z, perch.x, perch.z, flat(perch - yard).len()));

	// 1. держит 3.5–18 м, плюёт издалека, ближе 3.5 не подходит
	{ Foe& f = *place(yard, perch); double close = 99, far = 0; int fly = 0, spitFar = 0; Go(t, 12, [&] { LookAt(t, f.Head()); const double d = f.pos.dist(t.hero.pk.pos); close = std::min(close, d); far = std::max(far, d); fly = std::max(fly, int(t.blobs.size())); if (f.state == St::Spit) spitFar += d > 3.5 && d < 18; return t.hero.hp < 100; }); Say(t.hero.hp < 100 && fly > 0 && close > 3.5 && spitFar > 0, "плевун попадает издалека и держит дистанцию", F("здоровье %.0f, ближе %.1f м, дальше %.1f м, кадров плевка %d", t.hero.hp, close, far, spitFar)); }

	// 2. плевок летит: замах ~0.95 с, потом дуга, не мгновенное попадание
	{ Foe& f = *place(yard, perch); wake(f); double wind = 0; Go(t, 1.3, [&] { wind += DT; LookAt(t, f.Head()); return !t.blobs.empty() || f.dead; }); const bool born = !t.blobs.empty(); const V p0 = born ? t.blobs[0].p : V(); const double d0 = born ? flat(p0 - t.hero.pk.pos).len() : 0; double fly = 0, near = d0, top = born ? p0.y : 0; Go(t, 2.0, [&] { fly += DT; if (!t.blobs.empty()) { near = std::min(near, flat(t.blobs[0].p - t.hero.pk.pos).len()); top = std::max(top, t.blobs[0].p.y); } return t.hero.hp < 100 || (born && t.blobs.empty() && fly > 0.15); }); Say(born && wind > 0.7 && wind < 1.25, "замах плевка около секунды", F("замах %.2f с, вылет %d", wind, born)); Say(born && fly > 0.25 && fly < 1.6 && d0 > 4 && near < d0 - 2 && top > p0.y + 0.05, "плевок летит дугой не мгновенно", F("полёт %.2f с, старт %.1f м, ближе %.1f м, верх %.2f", fly, d0, near, top)); }

	// 3. стоя на месте: ровно 14, брызги, замедление, тот же плевок второй раз не бьёт
	{ Foe& f = *place(yard, perch); const double hp0 = t.hero.hp; Go(t, 12, [&] { LookAt(t, f.Head()); return t.hero.hp < hp0; }); const double hp1 = t.hero.hp, slow = t.hero.pk.slow; const int splash = Count(t, Cue::Splash); Go(t, 0.7); Say(std::abs(hp1 - (hp0 - 14)) < 0.01 && splash >= 1 && slow < 0.5 && std::abs(t.hero.hp - hp1) < 0.01 && t.blobs.empty(), "попадание снимает 14 один раз", F("здоровье %.0f→%.0f→%.0f, брызг %d, замедление %.2f", hp0, hp1, t.hero.hp, splash, slow)); }

	// 4. уход в сторону после вылета: плевок летит в старую точку
	{ Foe& f = *place(yard, perch); wake(f); Go(t, 1.3, [&] { LookAt(t, f.Head()); return !t.blobs.empty(); }); const bool flew = !t.blobs.empty(); const V side0 = t.hero.pk.pos; Go(t, 1.6, [&] { LookAt(t, f.Head()); t.hero.want = Input(); t.hero.want.r = 1; return t.blobs.empty() && flew && t.hero.hp > 99; }); t.hero.want = Input(); Go(t, 0.4); const double moved = flat(t.hero.pk.pos - side0).len(); Say(flew && t.hero.hp > 99 && moved > 1.4, "ушёл в сторону: плевок мимо", F("здоровье %.0f, сдвиг %.2f м, плевок был %d", t.hero.hp, moved, flew)); }

	// 5. стена на пути: целимся в героя за стеной, плевок бьёт в стену
	{
		V from, wall, hide; bool found = false;
		for (int i = 0; i < 48 && !found; i++)
		{
			const V o = k.around(k.street, 2.0 + (i % 8) * 0.7);
			for (int j = 0; j < 48 && !found; j++)
			{
				const V dir(std::cos(j * 0.13), 0, std::sin(j * 0.13)); const qd::Hit hit = k.w.Ray(o + UP * 1.25, dir, 9); if (!hit || std::abs(hit.n.y) > 0.35 || hit.d < 1.4) continue;
				const V n = flat(hit.n).norm(); if (n.len() < 0.5) continue; const V A = V(hit.p.x, o.y, hit.p.z) + n * 1.6, B = V(hit.p.x, o.y, hit.p.z) - n * 1.5;
				const V near = k.nav.Closest(A), back = k.nav.Closest(B); if (!stand(near) || flat(near - A).len() > 1.2) continue;
				if (!(stand(back) && flat(back - hit.p).len() > 0.7 && !los(near, back))) continue;
				from = near; wall = hit.p; hide = back; found = true;
			}
		}
		k.clear(15.5); t.Respawn(hide, 0); t.hero.god = false; Go(t, 0.3); t.hero.hp = 100; const double hp = t.hero.hp; t.Spit(from + UP * 1.45, hide + UP * 1.1); int splash = 0; double hitWall = 9; Go(t, 2.0, [&] { splash = std::max(splash, Count(t, Cue::Splash)); for (const Cue& q : t.cues) if (q.kind == Cue::Splash) hitWall = std::min(hitWall, flat(q.p - wall).len()); return t.blobs.empty() && splash > 0; });
		Say(found && t.hero.hp == hp && splash >= 1 && t.blobs.empty() && hitWall < 1.2, "стена держит плевок", F("нашёл %d, здоровье %.0f, брызг %d, до стены %.2f м", found, t.hero.hp, splash, hitWall));
	}

	// 6. смерть во время замаха: плевок не вылетает
	{ Foe& f = *place(yard, perch); wake(f); const bool wind = f.state == St::Spit; Go(t, 0.35); f.Hit(999, V(1, 0, 0), 4, HitKind::Body); int fly = 0; Go(t, 2.2, [&] { fly = std::max(fly, int(t.blobs.size())); return false; }); Say(wind && f.dead && fly == 0 && t.hero.hp > 99, "убит на замахе: плевка нет", F("замах %d, мёртв %d, плевков %d, здоровье %.0f", wind, f.dead, fly, t.hero.hp)); }

	// 7. смерть после вылета: плевок в воздухе живёт сам
	{ Foe& f = *place(yard, perch); wake(f); Go(t, 1.3, [&] { LookAt(t, f.Head()); return !t.blobs.empty(); }); const bool flew = !t.blobs.empty(); f.Hit(999, V(0, 0, 1), 4, HitKind::Body); Go(t, 2.0, [&] { return t.hero.hp < 100 || t.blobs.empty(); }); Say(flew && f.dead && t.hero.hp < 100, "убит после плевка: сгусток долетает", F("вылетел %d, мёртв %d, здоровье %.0f", flew, f.dead, t.hero.hp)); }

	// 8. вблизи отходит и в упор не плюёт, пока ближе 3.5 м
	{ const V closeAt = stand(yard + flat(perch - yard).norm() * 2.8) ? yard + flat(perch - yard).norm() * 2.8 : k.around(yard, 2.8); Foe& f = *place(yard, closeAt + UP * 0.05); const double d0 = f.pos.dist(t.hero.pk.pos); int spitNear = 0; double far = d0; Go(t, 3.2, [&] { LookAt(t, f.Head()); const double d = f.pos.dist(t.hero.pk.pos); far = std::max(far, d); spitNear += f.state == St::Spit && d < 3.5; return false; }); Say(d0 < 3.6 && far > d0 + 0.6 && spitNear == 0, "вблизи отходит и не плюёт в упор", F("было %.1f м, стало до %.1f м, плевков вблизи %d", d0, far, spitNear)); }

	// 9. дальше 18 м сразу не плюёт
	{ const V farAt = k.nav.Closest(yard + flat(perch - yard).norm() * 20); Foe& f = *place(yard, farAt + UP * 0.05); int spitFar = 0; double dMin = 99; Go(t, 2.6, [&] { LookAt(t, f.Head()); const double d = f.pos.dist(t.hero.pk.pos); dMin = std::min(dMin, d); spitFar += f.state == St::Spit && d >= 18; return false; }); Say(spitFar == 0 && dMin > 16, "дальше 18 м не плюёт", F("ближайшая дистанция %.1f м, плевков издалека %d", dMin, spitFar)); }

	puts(bad ? "ИТОГ: есть ошибки" : "ИТОГ: всё прошло"); return bad != 0;
}
