#pragma once
// Проходит маршрут сам: для проверок и для съёмки
#include "Parkour.h"
#include <string>
namespace qd
{
struct Route { std::string name; std::vector<V> at; std::vector<std::string> how; bool named = false; };
struct Bot
{
	const Route* route = nullptr; size_t i = 1; double leg = 0; bool pj = false; int stuck = 0;
	void Start(const Route& r) { route = &r; i = 1; leg = 0; pj = false; stuck = 0; }
	bool Done() const { return !route || i >= route->at.size(); }
	Input Think(const Parkour& p, double dt, double& yaw)
	{
		const V d = route->at[i] - p.pos; const double h = std::hypot(d.x, d.z); yaw = std::atan2(-d.x, -d.z); const std::string& m = route->how[i]; const V f(-std::sin(yaw), 0, -std::cos(yaw));
		const bool edge = p.grounded && !p.Look(p.pos + f * 0.7 + UP * 0.4, DOWN, 1), gentle = d.y < -1.2 && h < 3;
		const bool j = (m == "zip" && p.NearLine()) || (d.y > 0.4 && h < 3.2) || (edge && d.y > -1.2 && h > 1.2) || p.mode == Mode::Traverse || (h > 1 && p.grounded && p.Speed() < 1 && leg > 0.6 && !gentle), over = gentle && !p.grounded && h < 0.5;
		Input q; q.f = over ? 0 : 1; q.sprint = h > 2.5 || i + 1 == route->at.size() || (route->named && m == "jump"); q.walk = gentle; q.jump = j; q.jump_p = j && !pj; q.crouch = !p.grounded && p.vel.y < -7;
		if (gentle && !p.grounded) q.f = clampd(h * 1.2 - p.Speed() * 0.4, -0.4, 1);
		pj = j && std::fmod(leg, 0.5) > dt; leg += dt; return q;
	}
	/** Дошёл ли до точки; true, если застрял и пора переставить. */
	bool Check(const Parkour& p)
	{
		const V d = route->at[i] - p.pos; const std::string& m = route->how[i];
		if (std::hypot(d.x, d.z) < 0.75 && std::abs(d.y) < 0.9 && p.mode != Mode::Traverse) { i++; leg = 0; return false; }
		if (leg > (m == "zip" || m == "climb" ? 16 : 7) || p.pos.y < -12) { stuck++; return true; }
		return false;
	}
};
}
