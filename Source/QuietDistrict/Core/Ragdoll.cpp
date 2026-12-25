#include "Ragdoll.h"
namespace qd
{
static double Thick(int i) { switch (i) { case HIPS: return 0.12; case SPINE: case CHEST: return 0.12; case NECK: return 0.08; case HEAD: case BONES: return 0.09; case THIGH_L: case THIGH_R: return 0.09; case SHIN_L: case SHIN_R: return 0.07; case SHOULDER_L: case SHOULDER_R: case UARM_L: case UARM_R: return 0.075; default: return 0.05; } }
void Ragdoll::Start(const X w[BONES], const V& top, const V& push, const V& at, const V& moving)
{
	for (int i = 0; i < BONES; i++) p[i] = w[i].p;
	p[BONES] = top; bars.clear(); active = true; settled = false; still = time = 0; last = 1.0 / 60;
	const auto add = [&](int a, int b, int k, double m) { bars.push_back({a, b, p[a].dist(p[b]) * m, k}); };
	const int hip[4] = {HIPS, SPINE, THIGH_L, THIGH_R}, ch[6] = {CHEST, NECK, SHOULDER_L, SHOULDER_R, UARM_L, UARM_R};
	for (int i = 0; i < 4; i++) for (int j = i + 1; j < 4; j++) add(hip[i], hip[j], 0, 1);
	for (int i = 0; i < 6; i++) for (int j = i + 1; j < 6; j++) add(ch[i], ch[j], 0, 1);
	for (const auto& b : {std::pair<int, int>{SPINE, CHEST}, {NECK, HEAD}, {HEAD, BONES}, {UARM_L, FARM_L}, {FARM_L, HAND_L}, {UARM_R, FARM_R}, {FARM_R, HAND_R}, {THIGH_L, SHIN_L}, {SHIN_L, FOOT_L}, {FOOT_L, TOE_L}, {THIGH_R, SHIN_R}, {SHIN_R, FOOT_R}, {FOOT_R, TOE_R}, {SHIN_L, TOE_L}, {SHIN_R, TOE_R}}) add(b.first, b.second, 0, 1);
	const auto lim = [&](int a, int b, double len, int k) { bars.push_back({a, b, len, k}); };
	const double torso = p[HIPS].dist(p[SPINE]) + p[SPINE].dist(p[CHEST]) + p[CHEST].dist(p[NECK]), arm = p[UARM_L].dist(p[FARM_L]) + p[FARM_L].dist(p[HAND_L]), leg = p[THIGH_L].dist(p[SHIN_L]) + p[SHIN_L].dist(p[FOOT_L]);
	lim(HIPS, NECK, torso * 0.86, 1); lim(CHEST, BONES, (p[CHEST].dist(p[NECK]) + p[NECK].dist(p[HEAD]) + p[HEAD].dist(p[BONES])) * 0.82, 1);
	for (int s = 0; s < 2; s++)
	{
		const int ua = s ? UARM_R : UARM_L, ha = s ? HAND_R : HAND_L, th = s ? THIGH_R : THIGH_L, sh = s ? SHIN_R : SHIN_L, ft = s ? FOOT_R : FOOT_L; lim(ua, ha, arm * 0.4, 1); lim(th, ft, leg * 0.45, 1); lim(ua, th, torso * 0.72, 1); lim(ua, th, torso * 1.12, 2); lim(CHEST, sh, torso * 0.7, 1); lim(HEAD, ua, 0.13, 1); lim(BONES, ua, 0.2, 1);
	}
	lim(SHIN_L, SHIN_R, 0.14, 1); lim(FOOT_L, FOOT_R, 0.12, 1); lim(FARM_L, FARM_R, 0.2, 1); lim(HAND_L, CHEST, 0.17, 1); lim(HAND_R, CHEST, 0.17, 1); lim(FARM_L, HIPS, 0.16, 1); lim(FARM_R, HIPS, 0.16, 1);
	for (int i = 0; i < N; i++) { const double near = std::exp(-(p[i] - at).len2() / 0.12), leg_ = i >= THIGH_L && i <= TOE_R ? 0.62 : 1; old[i] = p[i] - (moving + push * ((0.8 + 0.9 * near) * leg_)) * last; }
}
void Ragdoll::Tick(const TriWorld& w, double dt)
{
	if (!active || settled) return;
	time += dt; const int sub = 3; const double h = dt / sub; double fast = 0;
	for (int n = 0; n < sub; n++)
	{
		V was[N];
		for (int i = 0; i < N; i++) { was[i] = p[i]; V v = (p[i] - old[i]) / last; v = (v * (1 - 0.9 * h)).limit(16); v.y -= 9.8 * h; old[i] = p[i]; p[i] += v * h; }
		last = h;
		for (int it = 0; it < 10; it++) for (const Bar& b : bars)
		{
			V d = p[b.b] - p[b.a]; const double l = d.len(); if (l < 1e-6 || (b.kind == 1 && l >= b.len) || (b.kind == 2 && l <= b.len)) continue;
			d *= (l - b.len) / l * (b.kind ? 0.25 : 0.5); p[b.a] += d; p[b.b] -= d;
		}
		for (int i = 0; i < N; i++)
		{
			const double r = Thick(i); const V go = p[i] - was[i]; const double l = go.len(); V nrm; bool on = false;
			if (l > r * 0.5) if (const Hit hit = w.Ray(was[i], go / l, l + r)) { p[i] = was[i] + go / l * std::max(0.0, hit.d - r); nrm = hit.n; on = true; }
			for (int k = 0; k < 2; k++) if (w.Push(p[i], r, &nrm)) on = true;
			if (on) { const V v = p[i] - old[i]; const double vn = v.dot(nrm); const V t = v - nrm * vn; old[i] = p[i] - t * std::max(0.0, 1 - 9 * h - 0.02) - nrm * std::max(0.0, std::min(vn, 0.0) * -0.05); }
		}
	}
	for (int i = 0; i < N; i++) fast = std::max(fast, (p[i] - old[i]).len() / h);
	still = fast < 0.45 ? still + dt : 0; settled = still > 0.35 || time > 5;
}
Q Ragdoll::Frame(const Rig* r, bool chest) const
{
	const int a = chest ? CHEST : HIPS, b = chest ? NECK : SPINE, l = chest ? UARM_L : THIGH_L, k = chest ? UARM_R : THIGH_R; const auto at = [&](int i) { return r ? r->restG[i].p : p[i]; };
	const V y = (at(b) - at(a)).norm(), x = (at(l) - at(k)).slide(y).norm(); return Q::basis(x, y, cross(x, y));
}
bool Ragdoll::FaceDown(const Rig& r) const { return (Frame(nullptr, true) * Frame(&r, true).inv()).rot(V(0, 0, 1)).y < 0; }
void Ragdoll::Apply(const Rig& r, const X& toModel, const V& sc, Pose& o) const
{
	const auto M = [&](int i) { const V q = toModel.at(p[i]); return V(q.x / sc.x, q.y / sc.y, q.z / sc.z); }; const auto aim = [&](int b, int to) { o.Aim(b, (to == BONES ? o.g[HEAD].q.rot(r.restG[HEAD].q.inv().rot(UP)) : o.g[to].p - o.g[b].p), M(to) - o.g[b].p, 1); };
	o.Set(HIPS, X{(toModel.q * Frame(nullptr, false) * Frame(&r, false).inv() * r.restG[HIPS].q).norm(), M(HIPS)}); aim(SPINE, CHEST);
	X c = o.g[CHEST]; c.q = (toModel.q * Frame(nullptr, true) * Frame(&r, true).inv() * r.restG[CHEST].q).norm(); o.Set(CHEST, c); aim(NECK, HEAD); aim(HEAD, BONES);
	for (const auto& b : {std::pair<int, int>{UARM_L, FARM_L}, {FARM_L, HAND_L}, {UARM_R, FARM_R}, {FARM_R, HAND_R}, {THIGH_L, SHIN_L}, {SHIN_L, FOOT_L}, {FOOT_L, TOE_L}, {THIGH_R, SHIN_R}, {SHIN_R, FOOT_R}, {FOOT_R, TOE_R}}) aim(b.first, b.second);
}
}
