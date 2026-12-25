// Место для проверок боя: не зависит от того, чем заставили улицу.
#pragma once
#include "Core/Town.h"
namespace qd
{
inline V Arena(const TriWorld& w, const Nav& nav, double* got = nullptr) // самое просторное место на улице: бой и слух проверяются там, где ничего не мешает
{
	V best = nav.Closest(V(0, 0.2, 20)); double top = -1;
	for (int x = -46; x <= 46; x += 2) for (int z = -56; z <= 60; z += 2)
	{
		const V p = nav.Closest(V(x, 0.2, z)); const Hit g = w.Ray(V(p.x, 1.5, p.z), DOWN, 3); if (!g || std::abs(g.p.y - 0.05) > 0.08 || std::abs(p.y) > 0.6 || p.dist(V(x, p.y, z)) > 1) continue; // высота карты путей грубая, землю меряет луч
		double sum = 0, low = 99; for (int i = 0; i < 16; i++) { const V d(std::cos(i * PI_ / 8), 0, std::sin(i * PI_ / 8)); double s = 0; while (s < 13 && !w.Overlap(p + d * (s + 0.5) + UP * 1.0, 0.34, 1.6) && w.Ray(p + d * (s + 0.5) + UP, DOWN, 1.7)) s += 0.5; sum += i == 8 ? s * 9 : s; low = std::min(low, s); }
		const double q = low * 4 + sum / 16; if (q > top) { const auto way = nav.Path(V(0, 0.2, 68), p); if (!way.empty() && way.back().dist(p) < 1) { top = q; best = p; } } // пустота внутри запертого дома не годится
	}
	if (got) *got = top; return best;
}
}
