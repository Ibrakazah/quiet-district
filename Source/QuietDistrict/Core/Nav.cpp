#include "Nav.h"
#include "Rig.h"
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <map>
#include <queue>
#include <tuple>
namespace qd
{
V TriClosest(const V& p, const V& a, const V& b, const V& c); // TriWorld.cpp

bool Nav::Load(const void* data, size_t bytes)
{
	const char* p = static_cast<const char*>(data); size_t at = 0; const auto u = [&](uint32_t& o) { if (at + 4 > bytes) return false; std::memcpy(&o, p + at, 4); at += 4; return true; };
	uint32_t nv, np; if (!p || !u(nv) || !u(np) || nv > 1000000 || np > 1000000 || at + size_t(nv) * 12 > bytes) return false;
	std::vector<int> same(nv); std::map<std::tuple<long, long, long>, int> seen;
	for (uint32_t i = 0; i < nv; i++) { float f[3]; std::memcpy(f, p + at, 12); at += 12; const V v(f[0], f[1], f[2]); const auto k = std::make_tuple(std::lround(v.x * 50), std::lround(v.y * 50), std::lround(v.z * 50)); const auto r = seen.emplace(k, int(pts.size())); if (r.second) pts.push_back(v); same[i] = r.first->second; }
	V lo(1e9, 0, 1e9), hi(-1e9, 0, -1e9); std::map<std::pair<int, int>, std::pair<int, int>> edge;
	for (uint32_t i = 0; i < np; i++)
	{
		uint32_t n, k; if (!u(n) || n > 64) return false;
		Poly q; for (uint32_t j = 0; j < n; j++) { if (!u(k) || k >= nv) return false; q.v.push_back(same[k]); }
		if (n < 3) continue;
		for (int j : q.v) { q.mid += pts[j]; lo.x = std::min(lo.x, pts[j].x); lo.z = std::min(lo.z, pts[j].z); hi.x = std::max(hi.x, pts[j].x); hi.z = std::max(hi.z, pts[j].z); }
		q.mid *= 1.0 / n; const int id = int(polys.size()); polys.push_back(q);
		for (uint32_t j = 0; j < n; j++)
		{
			const int a = q.v[j], b = q.v[(j + 1) % n]; if (a == b) continue;
			const auto key = std::minmax(a, b); const auto it = edge.find(key);
			if (it == edge.end()) edge[key] = {id, 0}; else if (it->second.first != id) { polys[id].links.push_back({it->second.first, a, b}); polys[it->second.first].links.push_back({id, b, a}); }
		}
	}
	if (polys.empty()) return false;
	x0 = lo.x; z0 = lo.z; gw = int((hi.x - lo.x) / CELL) + 1; gh = int((hi.z - lo.z) / CELL) + 1; grid.assign(size_t(gw) * gh, {});
	for (size_t i = 0; i < polys.size(); i++)
	{
		V a(1e9, 0, 1e9), b(-1e9, 0, -1e9); for (int j : polys[i].v) { a.x = std::min(a.x, pts[j].x); a.z = std::min(a.z, pts[j].z); b.x = std::max(b.x, pts[j].x); b.z = std::max(b.z, pts[j].z); }
		for (int gz = int((a.z - z0) / CELL); gz <= int((b.z - z0) / CELL); gz++) for (int gx = int((a.x - x0) / CELL); gx <= int((b.x - x0) / CELL); gx++) if (gx < gw && gz < gh) grid[size_t(gz) * gw + gx].push_back(int(i));
	}
	return true;
}
V Nav::On(const Poly& q, const V& p) const { V best; double d = 1e18; for (size_t i = 2; i < q.v.size(); i++) { const V c = TriClosest(p, pts[q.v[0]], pts[q.v[i - 1]], pts[q.v[i]]); const double e = (c - p).len2(); if (e < d) { d = e; best = c; } } return best; }
V Nav::Closest(const V& p, int* poly) const
{
	V best = p; double d = 1e18; int id = -1; const int cx = int(clampd((p.x - x0) / CELL, 0, gw - 1)), cz = int(clampd((p.z - z0) / CELL, 0, gh - 1));
	for (int r = 0; r < std::max(gw, gh); r++)
	{
		for (int gz = cz - r; gz <= cz + r; gz++) for (int gx = cx - r; gx <= cx + r; gx++)
		{
			if (gx < 0 || gz < 0 || gx >= gw || gz >= gh || std::max(std::abs(gx - cx), std::abs(gz - cz)) != r) continue;
			for (int i : grid[size_t(gz) * gw + gx]) { const V c = On(polys[i], p); const double e = (c - p).len2(); if (e < d) { d = e; best = c; id = i; } }
		}
		if (id >= 0 && std::sqrt(d) <= r * CELL) break; // дальше ничего ближе не будет
	}
	if (poly) *poly = id;
	return best;
}
std::vector<V> Nav::Path(const V& from, const V& to) const
{
	int a, b; const V s = Closest(from, &a), e = Closest(to, &b); if (a < 0 || b < 0) return {};
	if (a == b) return {s, e};
	struct N { double g = 1e18; int from = -1, link = -1; V at; bool done = false; }; static thread_local std::vector<N> n; n.assign(polys.size(), N()); std::priority_queue<std::pair<double, int>, std::vector<std::pair<double, int>>, std::greater<>> open;
	n[a].g = 0; n[a].at = s; open.push({s.dist(e), a}); int best = a; double bd = s.dist(e); int steps = 0;
	while (!open.empty() && steps++ < 6000)
	{
		const int i = open.top().second; open.pop(); if (n[i].done) continue;
		n[i].done = true; const double h = On(polys[i], e).dist(e); if (h < bd) { bd = h; best = i; } if (i == b) { best = b; break; }
		for (size_t l = 0; l < polys[i].links.size(); l++)
		{
			const Link& k = polys[i].links[l]; if (n[k.to].done) continue;
			const V A = pts[k.a], B = pts[k.b], D = B - A; const double t = clampd((n[i].at - A).dot(D) / std::max(D.len2(), 1e-9), 0.08, 0.92); const V m = A + D * t; const double g = n[i].g + n[i].at.dist(m);
			if (g < n[k.to].g) { n[k.to].g = g; n[k.to].from = i; n[k.to].link = int(l); n[k.to].at = m; open.push({g + m.dist(e), k.to}); }
		}
	}
	const V end = best == b ? e : On(polys[best], e); std::vector<std::pair<V, V>> gate; // ворота слева и справа по ходу
	for (int i = best; n[i].from >= 0; i = n[i].from) { const Link& k = polys[n[i].from].links[n[i].link]; gate.push_back({pts[k.a], pts[k.b]}); }
	std::reverse(gate.begin(), gate.end());
	const auto area = [](const V& p, const V& q, const V& r) { return (q.x - p.x) * (r.z - p.z) - (q.z - p.z) * (r.x - p.x); };
	V in = s; for (size_t i = 0; i < gate.size(); i++) { const V m = (gate[i].first + gate[i].second) * 0.5; const V nx = i + 1 < gate.size() ? (gate[i + 1].first + gate[i + 1].second) * 0.5 : end; const V dir = nx - in; if (cross(UP, dir).dot(gate[i].first - m) < 0) std::swap(gate[i].first, gate[i].second); in = m; }
	gate.push_back({end, end}); std::vector<V> out{s}; V apex = s, L = s, R = s; int li = 0, ri = 0; // first лежит слева (cross(UP, ход))
	for (int i = 0, guard = 0; i < int(gate.size()) && guard < 4000; i++, guard++)
	{
		const V l = gate[i].first, r = gate[i].second;
		if (area(apex, R, r) <= 1e-12) { if (apex.dist(R) < 1e-6 || area(apex, L, r) > -1e-12) { R = r; ri = i; } else { out.push_back(L); apex = L; i = li; L = R = apex; ri = li; continue; } }
		if (area(apex, L, l) >= -1e-12) { if (apex.dist(L) < 1e-6 || area(apex, R, l) < 1e-12) { L = l; li = i; } else { out.push_back(R); apex = R; i = ri; L = R = apex; li = ri; continue; } }
	}
	if (out.back().dist(end) > 1e-4) out.push_back(end);
	return out;
}
}
