#include "Rig.h"
namespace qd
{
Q Q::arc(const V& a0, const V& b0)
{
	const V a = a0.norm(), b = b0.norm(); const double d = a.dot(b);
	if (d < -0.99999) { const V n = cross(std::abs(a.x) < 0.9 ? V(1, 0, 0) : V(0, 1, 0), a).norm(); return axis(n, PI_); }
	const V c = cross(a, b); return Q(c.x, c.y, c.z, 1 + d).norm();
}
Q Q::basis(const V& a, const V& b, const V& c)
{
	const double t = a.x + b.y + c.z;
	if (t > 0) { const double s = std::sqrt(t + 1) * 2; return Q((b.z - c.y) / s, (c.x - a.z) / s, (a.y - b.x) / s, s / 4).norm(); }
	if (a.x > b.y && a.x > c.z) { const double s = std::sqrt(1 + a.x - b.y - c.z) * 2; return Q(s / 4, (b.x + a.y) / s, (c.x + a.z) / s, (b.z - c.y) / s).norm(); }
	if (b.y > c.z) { const double s = std::sqrt(1 + b.y - a.x - c.z) * 2; return Q((b.x + a.y) / s, s / 4, (c.y + b.z) / s, (c.x - a.z) / s).norm(); }
	const double s = std::sqrt(1 + c.z - a.x - b.y) * 2; return Q((c.x + a.z) / s, (c.y + b.z) / s, s / 4, (a.y - b.x) / s).norm();
}
Q slerp(const Q& a, const Q& b0, double t)
{
	Q b = b0; double d = a.dot(b);
	if (d < 0) { b = Q(-b.x, -b.y, -b.z, -b.w); d = -d; }
	double u = 1 - t, v = t;
	if (d < 0.9999) { const double th = std::acos(d), s = std::sin(th); u = std::sin((1 - t) * th) / s; v = std::sin(t * th) / s; }
	return Q(a.x * u + b.x * v, a.y * u + b.y * v, a.z * u + b.z * v, a.w * u + b.w * v).norm();
}

void Rig::Finish() { for (int i = 0; i < BONES; i++) restG[i] = parent[i] < 0 ? rest[i] : restG[parent[i]] * rest[i]; }
void Rig::Sample(const Clip& c, double t, X out[BONES]) const
{
	const double f = c.len > 0 ? clampd(t / c.len, 0, 1) * (c.frames - 1) : 0; const int a = std::min(int(f), c.frames - 1), b = std::min(a + 1, c.frames - 1); const double u = f - a;
	const float *ka = keys->data() + c.at + a * (BONES * 4 + 3), *kb = keys->data() + c.at + b * (BONES * 4 + 3);
	for (int i = 0; i < BONES; i++) { const float *p = ka + i * 4, *q = kb + i * 4; out[i].q = slerp(Q(p[0], p[1], p[2], p[3]), Q(q[0], q[1], q[2], q[3]), u); out[i].p = rest[i].p; }
	const float *p = ka + BONES * 4, *q = kb + BONES * 4; out[HIPS].p = lerp(V(p[0], p[1], p[2]), V(q[0], q[1], q[2]), u);
}

void Pose::Solve(int from) { for (int i = from; i < BONES; i++) g[i] = rig->parent[i] < 0 ? local[i] : g[rig->parent[i]] * local[i]; }
void Pose::Set(int b, const X& x)
{
	const int p = rig->parent[b]; local[b] = p < 0 ? x : g[p].inv() * x; g[b] = x; bool moved[BONES] = {}; moved[b] = true;
	for (int i = b + 1; i < BONES; i++) { const int q = rig->parent[i]; if (q >= 0 && moved[q]) { moved[i] = true; g[i] = g[q] * local[i]; } } // родитель всегда раньше детей
}
void Pose::Aim(int b, const V& from, const V& to, double w)
{
	if (from.len2() < 1e-8 || to.len2() < 1e-8) return;
	Turn(b, slerp(Q(), Q::arc(from, to), w));
}
void Pose::Ik(int a, int m, int e, const V& target, const V& pole, double w, bool stretch, double reach)
{
	X pa = g[a]; const double l1 = pa.p.dist(g[m].p), l2 = g[m].p.dist(g[e].p), mx = l1 + l2 - 0.004; V d = target - pa.p; double len = d.len();
	if (len > mx)
	{
		if (stretch) { pa.p += d.norm() * (std::min(len - mx, reach) * w); Set(a, pa); d = target - pa.p; }
		len = std::min(d.len(), mx);
	}
	d = d.norm(); const double al = clampd((l1 * l1 - l2 * l2 + len * len) / (2 * std::max(len, 0.01)), -l1, l1), out = std::sqrt(std::max(0.0, l1 * l1 - al * al));
	const V joint = pa.p + d * al + pole.slide(d).norm() * out, tip = pa.p + d * len;
	Aim(a, g[m].p - pa.p, joint - pa.p, w); const V gm = g[m].p; Aim(m, g[e].p - gm, tip - gm, w);
}

void Player::Play(const std::string& n, double speed, double blend, bool restart)
{
	if (n == name && !restart) { rate = speed; return; }
	const Clip* c = rig->Find(n);
	if (!c) return;
	old = cur; told = t; rold = rate; cur = c; name = n; t = 0; rate = speed; fade = blend; mix = old && blend > 0 ? 0 : 1;
}
void Player::Tick(double dt, Pose& out)
{
	const auto step = [dt](const Clip& c, double& at, double r) { at += dt * r; if (c.loop && c.len > 0) at -= std::floor(at / c.len) * c.len; else at = clampd(at, 0, c.len); };
	if (!cur) { for (int i = 0; i < BONES; i++) out.local[i] = rig->rest[i]; out.Solve(); return; }
	step(*cur, t, rate); rig->Sample(*cur, t, out.local);
	if (mix < 1 && old)
	{
		X o[BONES]; step(*old, told, rold); rig->Sample(*old, told, o); mix = std::min(1.0, mix + dt / std::max(fade, 1e-3));
		for (int i = 0; i < BONES; i++) out.local[i].q = slerp(o[i].q, out.local[i].q, mix);
		out.local[HIPS].p = lerp(o[HIPS].p, out.local[HIPS].p, mix);
	}
	out.Solve();
}
}
