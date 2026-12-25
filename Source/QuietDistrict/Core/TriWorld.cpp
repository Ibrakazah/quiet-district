#include "TriWorld.h"
#include "Rig.h"
#include <cstring>
namespace qd
{
static V Lo(const V& a, const V& b) { return V(std::min(a.x, b.x), std::min(a.y, b.y), std::min(a.z, b.z)); }
static V Hi(const V& a, const V& b) { return V(std::max(a.x, b.x), std::max(a.y, b.y), std::max(a.z, b.z)); }
static double Axis(const V& v, int i) { return i == 0 ? v.x : i == 1 ? v.y : v.z; }
static bool Touch(const V& alo, const V& ahi, const V& blo, const V& bhi) { return alo.x <= bhi.x && ahi.x >= blo.x && alo.y <= bhi.y && ahi.y >= blo.y && alo.z <= bhi.z && ahi.z >= blo.z; }

void TriWorld::Add(const V& a, const V& b, const V& c, Surf s) { const V n = cross(b - a, c - a); if (n.len2() > 1e-14) tris.push_back({a, b, c, n.norm(), s}); }
bool TriWorld::Load(const void* data, size_t bytes)
{
	const char* p = static_cast<const char*>(data); if (!p || bytes == 0 || bytes % 40) return false;
	tris.reserve(bytes / 40);
	for (size_t i = 0; i < bytes; i += 40) { float f[9]; uint32_t s; std::memcpy(f, p + i, 36); std::memcpy(&s, p + i + 36, 4); if (s > 6) return false; Add(V(f[0], f[1], f[2]), V(f[3], f[4], f[5]), V(f[6], f[7], f[8]), static_cast<Surf>(s)); }
	Build(); return true;
}
void TriWorld::Build() { nodes.clear(); if (!tris.empty()) { nodes.reserve(tris.size()); Split(0, int(tris.size())); } }
int TriWorld::Split(int from, int to)
{
	const int id = int(nodes.size()); nodes.push_back(Node()); V lo = tris[from].a, hi = lo;
	for (int i = from; i < to; i++) for (const V* v : {&tris[i].a, &tris[i].b, &tris[i].c}) { lo = Lo(lo, *v); hi = Hi(hi, *v); }
	nodes[id].lo = lo; nodes[id].hi = hi; nodes[id].from = from; nodes[id].to = to;
	if (to - from <= 4) return id;
	const V d = hi - lo; const int ax = d.x > d.y && d.x > d.z ? 0 : d.y > d.z ? 1 : 2, mid = (from + to) / 2;
	std::nth_element(tris.begin() + from, tris.begin() + mid, tris.begin() + to, [ax](const Tri& p, const Tri& q) { return Axis(p.a + p.b + p.c, ax) < Axis(q.a + q.b + q.c, ax); });
	const int l = Split(from, mid), r = Split(mid, to); nodes[id].left = l; nodes[id].right = r; return id;
}
void TriWorld::Gather(const V& lo, const V& hi, std::vector<int>& out) const
{
	if (nodes.empty()) return;
	int st[64], n = 0; st[n++] = 0;
	while (n)
	{
		const Node& k = nodes[st[--n]]; if (!Touch(lo, hi, k.lo, k.hi)) continue;
		if (k.left >= 0) { st[n++] = k.left; st[n++] = k.right; continue; }
		for (int i = k.from; i < k.to; i++) { const Tri& t = tris[i]; if (Touch(lo, hi, Lo(Lo(t.a, t.b), t.c), Hi(Hi(t.a, t.b), t.c))) out.push_back(i); }
	}
}
Hit TriWorld::Ray(const V& o, const V& d, double len) const
{
	Hit best; best.d = len; if (nodes.empty()) return best;
	const V iv(1 / (std::abs(d.x) < 1e-12 ? 1e-12 : d.x), 1 / (std::abs(d.y) < 1e-12 ? 1e-12 : d.y), 1 / (std::abs(d.z) < 1e-12 ? 1e-12 : d.z)); int st[64], n = 0; st[n++] = 0;
	while (n)
	{
		const Node& k = nodes[st[--n]]; double t0 = 0, t1 = best.d;
		for (int i = 0; i < 3; i++) { const double p = (Axis(k.lo, i) - Axis(o, i)) * Axis(iv, i), q = (Axis(k.hi, i) - Axis(o, i)) * Axis(iv, i); t0 = std::max(t0, std::min(p, q)); t1 = std::min(t1, std::max(p, q)); }
		if (t0 > t1 + 1e-9) continue;
		if (k.left >= 0) { st[n++] = k.left; st[n++] = k.right; continue; }
		for (int i = k.from; i < k.to; i++)
		{
			const Tri& t = tris[i]; if (t.n.dot(d) >= -1e-9) continue; // изнанка не видна
			const V e1 = t.b - t.a, e2 = t.c - t.a, p = cross(d, e2); const double det = e1.dot(p); if (std::abs(det) < 1e-14) continue;
			const V s = o - t.a; const double u = s.dot(p) / det; if (u < -1e-9 || u > 1 + 1e-9) continue;
			const V q = cross(s, e1); const double v = d.dot(q) / det; if (v < -1e-9 || u + v > 1 + 1e-9) continue;
			const double r = e2.dot(q) / det; if (r >= 0 && r <= best.d) { best.ok = true; best.d = r; best.n = t.n; best.s = t.s; }
		}
	}
	if (best.ok) best.p = o + d * best.d;
	return best;
}

V TriClosest(const V& p, const V& a, const V& b, const V& c) // ближайшая точка треугольника
{
	const V ab = b - a, ac = c - a, ap = p - a; const double d1 = ab.dot(ap), d2 = ac.dot(ap); if (d1 <= 0 && d2 <= 0) return a;
	const V bp = p - b; const double d3 = ab.dot(bp), d4 = ac.dot(bp); if (d3 >= 0 && d4 <= d3) return b;
	const double vc = d1 * d4 - d3 * d2; if (vc <= 0 && d1 >= 0 && d3 <= 0) return a + ab * (d1 / (d1 - d3));
	const V cp = p - c; const double d5 = ab.dot(cp), d6 = ac.dot(cp); if (d6 >= 0 && d5 <= d6) return c;
	const double vb = d5 * d2 - d1 * d6; if (vb <= 0 && d2 >= 0 && d6 <= 0) return a + ac * (d2 / (d2 - d6));
	const double va = d3 * d6 - d5 * d4; if (va <= 0 && d4 >= d3 && d5 >= d6) return b + (c - b) * ((d4 - d3) / ((d4 - d3) + (d5 - d6)));
	const double k = 1 / (va + vb + vc); return a + ab * (vb * k) + ac * (vc * k);
}
static void Segs(const V& p, const V& q, const V& a, const V& b, V& x, V& y) // ближайшие точки двух отрезков
{
	const V d1 = q - p, d2 = b - a, r = p - a; const double A = d1.len2(), E = d2.len2(), f = d2.dot(r); double s = 0, t = 0;
	if (A < 1e-12) t = clampd(f / E, 0, 1);
	else { const double c = d1.dot(r), B = d1.dot(d2), den = A * E - B * B; s = den > 1e-12 ? clampd((B * f - c * E) / den, 0, 1) : 0; t = (B * s + f) / E; if (t < 0) { t = 0; s = clampd(-c / A, 0, 1); } else if (t > 1) { t = 1; s = clampd((B - c) / A, 0, 1); } }
	x = p + d1 * s; y = a + d2 * t;
}
double TriWorld::Near(const std::vector<int>& set, const V& p, double half, V& n, const V* going) const
{
	const V lo = p - UP * half, hi = p + UP * half; double best = 1e9;
	for (int i : set)
	{
		const Tri& t = tris[i]; V x = lo, y = TriClosest(lo, t.a, t.b, t.c); double d = x.dist(y); const auto take = [&](const V& u, const V& v) { const double e = u.dist(v); if (e < d) { d = e; x = u; y = v; } };
		take(hi, TriClosest(hi, t.a, t.b, t.c)); V u, v; const V* e[4] = {&t.a, &t.b, &t.c, &t.a}; for (int k = 0; k < 3; k++) { Segs(lo, hi, *e[k], *e[k + 1], u, v); take(u, v); }
		const double a = t.n.dot(lo - t.a), b = t.n.dot(hi - t.a); // ось капсулы протыкает треугольник насквозь
		if (a * b < 0) { const V c = lerp(lo, hi, a / (a - b)); if (TriClosest(c, t.a, t.b, t.c).dist(c) < 1e-6) { d = 0; x = c; y = c; } }
		const V m = d > 1e-7 ? (x - y) / d : t.n;
		if (going && m.dot(*going) > -1e-9) continue; // от этой стены мы и так уходим
		if (d < best) { best = d; n = m; }
	}
	return best;
}
bool TriWorld::Push(V& c, double r, V* n) const
{
	std::vector<int> set; const V e(r, r, r); Gather(c - e, c + e, set); V m; if (set.empty()) return false;
	const double d = Near(set, c, 0, m, nullptr); if (d >= r) return false;
	c += m * (r - d); if (n) *n = m;
	return true;
}
bool TriWorld::Overlap(const V& c, double r, double h) const
{
	std::vector<int> set; const V e(r, h * 0.5, r); Gather(c - e, c + e, set); V n; return !set.empty() && Near(set, c, std::max(0.0, h * 0.5 - r), n, nullptr) < r;
}
Sweep TriWorld::Move(const V& c0, double r, double h, const V& motion) const
{
	Sweep out; const double half = std::max(0.0, h * 0.5 - r), margin = 0.002, len = motion.len(); std::vector<int> set; const V e(r + 0.1, h * 0.5 + 0.1, r + 0.1); Gather(Lo(c0, c0 + motion) - e, Hi(c0, c0 + motion) + e, set);
	V c = c0, n;
	if (set.empty()) { out.moved = motion; return out; }
	for (int i = 0; i < 4; i++) { const double d = Near(set, c, half, n, nullptr); if (d >= r) break; c += n * std::min(0.05, r - d + 1e-4); } // выйти из стены, если задело
	if (len < 1e-9) { out.moved = c - c0; return out; }
	const V dir = motion / len; double t = 0;
	for (int i = 0; i < 48 && t < len; i++)
	{
		const double gap = Near(set, c + dir * t, half, n, &dir) - r;
		if (gap <= margin) { out.ok = true; out.n = n; break; }
		t += std::max(gap - margin * 0.5, 1e-4);
	}
	t = std::min(t, len); out.moved = c + dir * t - c0; out.rest = dir * (len - t); return out;
}
}
