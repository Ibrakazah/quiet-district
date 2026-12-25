// Случайная игра: зёрна 1..12, по 90 с ввода, разное время суток, живое население.
#include "kit.h"
#include <random>
int main(int, char** a)
{
	Kit k(a); Town& t = *k.tp; t.hero.killY = -12; t.dayLen = 24 * 60; // как в оболочке: сутки за 24 минуты
	const double hours[12] = {1.5, 5.2, 6.4, 9.0, 12.0, 15.5, 17.8, 19.2, 20.6, 22.0, 23.1, 3.4};
	int nan = 0, under = 0, stuck = 0, hpBad = 0, poseH = 0, poseF = 0, still = 0, lim = 0, crowd = 0, movedN = 0, nightN = 0, dayN = 0;
	double worstY = 9, worstHp = 100, hiHp = 0, worstBone = 0, worstJump = 0, far = 0, peak = 0;
	std::string nanAt, underAt, stuckAt, hpAt, poseAt, limAt;
	const auto fin1 = [](double x) { return std::isfinite(x); };
	const auto poseFin = [&](const Pose& p) { for (int b = 0; b < BONES; b++) if (!Fin(p.g[b].p) || !fin1(p.g[b].q.x) || !fin1(p.g[b].q.w)) return false; return true; };
	const int SEG[][2] = {{SPINE, CHEST}, {CHEST, NECK}, {NECK, HEAD}, {UARM_L, FARM_L}, {FARM_L, HAND_L}, {UARM_R, FARM_R}, {FARM_R, HAND_R}, {THIGH_L, SHIN_L}, {SHIN_L, FOOT_L}, {THIGH_R, SHIN_R}, {SHIN_R, FOOT_R}};
	const auto bones = [&](const Pose& p, const X& m, const V& sc, V* prev, double& jump, double& stretch, bool first) {
		bool ok = poseFin(p); const Rig& r = *p.rig; // плечи герой сам сдвигает, длину смотрим у звеньев рук и ног
		for (int b = 0; b < BONES; b++) { const V w = m.at(V(p.g[b].p.x * sc.x, p.g[b].p.y * sc.y, p.g[b].p.z * sc.z)); ok = ok && Fin(w); if (!first) jump = std::max(jump, w.dist(prev[b])); prev[b] = w; }
		for (const auto& e : SEG) stretch = std::max(stretch, std::abs(p.g[e[0]].p.dist(p.g[e[1]].p) - r.restG[e[0]].p.dist(r.restG[e[1]].p)));
		stretch = std::max(stretch, std::max(0.0, p.g[HEAD].p.dist(p.g[HIPS].p) - 1.15));
		return ok;
	};
	const auto through = [&](const V& p, double lastY) { // луч сверху вниз: изнанку пола луч не видит
		const Hit g = k.w.Ray(p + UP * 0.55, DOWN, 1.15); if (g && g.n.y > 0.45 && p.y < g.p.y - 0.22) return true;
		if (p.y < lastY - 0.4) { const Hit h = k.w.Ray(V(p.x, lastY + 0.55, p.z), DOWN, lastY - p.y + 1.2); if (h && h.n.y > 0.45 && p.y < h.p.y - 0.22 && lastY - h.p.y < 0.45) return true; }
		return p.y < t.hero.killY;
	};

	for (int seed = 1; seed <= 12; seed++)
	{
		std::mt19937 rng(unsigned(seed) * 1664525u + 1013904223u); const auto U = [&](double lo, double hi) { return std::uniform_real_distribution<double>(lo, hi)(rng); };
		const auto I = [&](int n) { return int(rng() % unsigned(n)); };
		t.populate = true; t.dayLen = 24 * 60; t.hour = hours[seed - 1]; t.Restock(); t.Respawn(k.street, 0); t.hero.god = false; t.hero.Guard(false); t.hero.want = Input(); t.use = false; t.cues.clear(); Go(t, 0.35);
		(t.Night() ? nightN : dayN)++;
		V prevH[BONES], prevF[40][BONES]; int prevId[40]; for (int z = 0; z < 40; z++) prevId[z] = -1;
		bool firstH = true; double s = 0, hold = 0, lastY = t.hero.pk.pos.y, freeze = 0, wall = 0, hang = 0, gone = 0, travel = 0; V mark = t.hero.pk.pos; int peak1 = 0, live = 0;
		double yawT = t.hero.yaw, pitT = 0; bool atk = false, jumping = false, crouch = false, guarding = false;
		while (s < 90)
		{
			hold -= DT; if (hold <= 0) // пачка случайных клавиш на доли секунды
			{
				hold = U(0.12, 0.55); t.hero.want = Input(); t.hero.want.f = U(-1, 1); t.hero.want.r = U(-1, 1);
				t.hero.want.sprint = I(3) == 0; t.hero.want.walk = I(7) == 0; jumping = I(5) == 0; crouch = I(6) == 0; t.hero.want.jump = jumping; t.hero.want.crouch = crouch;
				yawT += U(-1.2, 1.2); pitT = clampd(pitT + U(-0.35, 0.35), -1.2, 1.2); t.use = I(8) == 0;
				guarding = I(7) == 0; t.hero.Guard(guarding);
				if (atk) { t.hero.Release(); atk = false; } else if (I(6) == 0) { t.hero.hold = I(4) == 0; t.hero.Attack(); atk = true; }
				if (I(9) == 0) t.hero.Kick(); if (I(14) == 0) t.hero.Lure(); if (I(11) == 0) t.ToggleUv(); if (I(16) == 0) t.Heal();
			}
			t.hero.yaw = yawT; t.hero.pitch = pitT; t.hero.pk.yaw = yawT;
			if (t.hero.dead) { gone += DT; if (gone > 1.1) { t.Respawn(t.Night() ? t.safe + UP * 0.1 : k.spawn + UP * 0.1, 0); t.hero.god = false; lastY = t.hero.pk.pos.y; firstH = true; gone = 0; freeze = wall = hang = 0; mark = t.hero.pk.pos; } }
			t.Tick(DT); t.cues.clear(); s += DT;
			const Hero& h = t.hero; const Parkour& p = h.pk; peak1 = std::max(peak1, int(t.foes.size())); live = 0; for (const auto& f : t.foes) live += !f->dead;
			const bool nums = Fin(p.pos) && Fin(p.vel) && Fin(h.camP) && fin1(h.hp) && fin1(h.stamina) && fin1(h.yaw) && fin1(h.pitch) && fin1(t.hour) && fin1(t.immune) && fin1(t.uv) && fin1(h.fov);
			if (!nums) { nan++; if (nanAt.empty()) nanAt = F("зерно %d t=%.1f", seed, s); }
			if (h.hp < -1e-6 || h.hp > 100 + 1e-6) { hpBad++; if (hpAt.empty()) hpAt = F("зерно %d hp=%.2f t=%.1f", seed, h.hp, s); }
			worstHp = std::min(worstHp, h.hp); hiHp = std::max(hiHp, h.hp);
			if (h.stamina < -1e-6 || h.stamina > 100 + 1e-6 || t.immune < -1e-6 || t.immune > IMMUNE + 1e-6 || t.uv < -1e-6 || t.uv > 100 + 1e-6 || h.wear < -1e-6 || h.wear > 100 + 1e-6) { lim++; if (limAt.empty()) limAt = F("зерно %d t=%.1f силы %.2f иммун %.1f уф %.1f труба %.1f", seed, s, h.stamina, t.immune, t.uv, h.wear); }
			if (!h.dead && through(p.pos, lastY)) { under++; worstY = std::min(worstY, p.pos.y); if (underAt.empty()) underAt = F("зерно %d поз %.1f %.2f %.1f t=%.1f", seed, p.pos.x, p.pos.y, p.pos.z, s); }
			if (p.grounded) lastY = p.pos.y;
			travel += flat(p.pos - mark).len(); mark = p.pos;
			const bool busy = p.mode == Mode::Hang || p.mode == Mode::Climb || p.mode == Mode::Traverse || p.mode == Mode::Zip || p.mode == Mode::WallRun || p.mode == Mode::Roll;
			if (!h.dead && !h.frozen && p.grounded && !busy && p.stun <= 0 && !h.Doing() && (std::abs(h.want.f) + std::abs(h.want.r) > 0.35) && p.Speed() < 0.22)
			{
				const V wish = (p.Fwd() * h.want.f + p.Rgt() * h.want.r).norm();
				const bool open = wish.len2() > 0 && !k.w.Ray(p.pos + UP * 0.9, wish, 0.75) && k.w.Ray(p.pos + wish * 0.55 + UP * 0.5, DOWN, 1.4);
				freeze = open ? freeze + DT : 0;
			} else freeze = 0;
			wall = (!h.dead && k.w.Overlap(p.pos + UP * (p.mode == Mode::Crouch || p.mode == Mode::Slide ? 0.6 : 1.05), 0.14, p.mode == Mode::Crouch || p.mode == Mode::Slide ? 0.5 : 0.7)) ? wall + DT : 0; // торс, ступени у ног не считаем
			hang = (p.mode == Mode::Zip && p.modeT > 8) || (p.mode == Mode::Traverse && p.modeT > 4) || (p.mode == Mode::WallRun && p.modeT > 2.4) || (p.mode == Mode::Roll && p.modeT > 1.6) ? hang + DT : 0;
			if (freeze > 2.4 || wall > 0.45 || hang > 0.2) { stuck++; if (stuckAt.empty()) stuckAt = F("зерно %d поз %.1f %.2f %.1f режим %d t=%.1f freeze %.1f wall %.2f", seed, p.pos.x, p.pos.y, p.pos.z, int(p.mode), s, freeze, wall); freeze = wall = hang = 0; }
			double jump = 0, stretch = 0; const bool pok = bones(h.pose, h.model, V(1, 1, 1), prevH, jump, stretch, firstH); firstH = false;
			worstBone = std::max(worstBone, stretch); worstJump = std::max(worstJump, jump);
			if (!pok || stretch > 0.04 || jump > 2.4) { poseH++; if (poseAt.empty()) poseAt = F("зерно %d герой кость %.3f скачок %.2f t=%.1f", seed, stretch, jump, s); }
			int slot = 0; for (const auto& f : t.foes)
			{
				if (!Fin(f->pos) || !Fin(f->vel) || !fin1(f->hp) || !fin1(f->yaw) || f->pos.y < -12) { nan++; if (nanAt.empty()) nanAt = F("зерно %d враг %d t=%.1f y=%.1f", seed, f->id, s, f->pos.y); }
				if (slot < 40)
				{
					const bool neu = prevId[slot] != f->id || f->state == St::Down; double fj = 0, fs = 0; const bool fok = bones(f->pose, f->Model(), f->sc, prevF[slot], fj, fs, neu); prevId[slot] = f->id;
					far = std::max(far, fj); if (!fok || fs > 0.08 || (!neu && fj > 3.2)) { poseF++; if (poseAt.empty()) poseAt = F("зерно %d враг кость %.3f скачок %.2f t=%.1f", seed, fs, fj, s); }
				}
				slot++;
			}
			for (const Blob& b : t.blobs) if (!Fin(b.p) || !Fin(b.v)) nan++;
		}
		t.hero.want = Input(); t.hero.Guard(false); t.use = false; if (atk) t.hero.Release();
		peak = std::max(peak, double(peak1)); crowd += peak1 >= 8 && live >= 4; movedN += travel > 25; still += travel <= 25;
		printf("зерно %d час %.1f путь %.0f м пик %d живых %d hp %.0f\n", seed, t.hour, travel, peak1, live, t.hero.hp);
	}
	t.populate = false;
	Say(!nan, "нет бесконечностей и не-чисел", nan ? F("%d, %s", nan, nanAt.c_str()) : "12 зёрен по 90 с");
	Say(!under, "герой не проваливается под землю", under ? F("%d, худшая высота %.2f, %s", under, worstY, underAt.c_str()) : "ноги не ниже опоры");
	Say(!stuck, "герой не застревает", stuck ? F("%d, %s", stuck, stuckAt.c_str()) : "свободный путь, стены и режимы");
	Say(!hpBad && worstHp >= 0 && hiHp <= 100, "здоровье героя 0..100", F("мин %.1f макс %.1f сбоев %d%s%s", worstHp, hiHp, hpBad, hpAt.empty() ? "" : ", ", hpAt.c_str()));
	Say(!poseH, "поза героя без разрывов", poseH ? F("%d, кость %.3f скачок %.2f, %s", poseH, worstBone, worstJump, poseAt.c_str()) : F("звено до %.3f м, скачок до %.2f м", worstBone, worstJump));
	Say(!poseF, "позы заражённых без разрывов", poseF ? F("%d, скачок до %.2f, %s", poseF, far, poseAt.c_str()) : F("скачок кости до %.2f м", far));
	Say(!lim, "силы, иммунитет, фонарь и труба в пределах", lim ? F("сбоев %d, %s", lim, limAt.c_str()) : "все в своих рамках");
	Say(crowd == 12 && dayN >= 4 && nightN >= 4, "население днём и ночью", F("зёрен с толпой %d, дневных %d, ночных %d, пик %.0f", crowd, dayN, nightN, peak));
	Say(movedN >= 10, "случайный ввод двигает героя", F("прошли больше 25 м: %d из 12, стояли %d", movedN, still));
	puts(bad ? "ИТОГ: есть ошибки" : "ИТОГ: всё прошло"); return bad != 0;
}
