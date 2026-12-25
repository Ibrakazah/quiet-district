// Проверка паркура без Unreal: приёмы на полигоне и маршруты по настоящему городу. Перенос tests/test.gd.
#include "Core/Rig.h"
#include "Core/TriWorld.h"
#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <iterator>
#include <string>
using namespace qd;
static const double DT = 1.0 / 120; static int bad = 0; static std::vector<Event> ev;
static bool Has(Ev k) { for (const Event& e : ev) if (e.k == k) return true; return false; }
static bool HasL(Land k) { for (const Event& e : ev) if (e.k == Ev::Land && e.land == k) return true; return false; }
static void Tick(Parkour& p) { p.Tick(DT); for (const Event& e : p.events) ev.push_back(e); p.events.clear(); }
static void Slab(TriWorld& w, Surf s, double x, double y, double z, double a, double h, double d)
{
	const V c(x, y + h / 2, z), u[3] = {V(a / 2, 0, 0), V(0, h / 2, 0), V(0, 0, d / 2)};
	for (int i = 0; i < 3; i++) for (int g = -1; g <= 1; g += 2)
	{
		const V n = u[i] * g, p = u[(i + 1) % 3] * g, q = u[(i + 2) % 3]; const V A = c + n - p - q, B = c + n + p - q, C = c + n + p + q, E = c + n - p + q; w.Add(A, B, C, s); w.Add(A, C, E, s);
	}
}
struct C { double f = 1; bool jump = false, crouch = false, sprint = true; };
static void Run(Parkour& p, const char* t, const V& at, double secs, const std::function<C(double)>& ctl, const std::function<bool(double)>& ok)
{
	p.Reset(at); ev.clear(); bool pj = false, pc = false; double top = -99;
	for (int i = 0; i < int(secs / DT); i++) { const C c = ctl(i * DT); Input n; n.f = c.f; n.sprint = c.sprint; n.jump = c.jump; n.crouch = c.crouch; n.jump_p = c.jump && !pj; n.crouch_p = c.crouch && !pc; pj = c.jump; pc = c.crouch; p.inp = n; Tick(p); top = std::max(top, p.pos.y); }
	const bool g = ok(top); bad += !g; printf("%s %s  поз %.2f %.2f %.2f  v %.1f\n", g ? "ok  " : "FAIL", t, p.pos.x, p.pos.y, p.pos.z, p.Speed());
}
static void Gym()
{
	TriWorld w; const Surf K = Surf::Concrete, M = Surf::Metal; Slab(w, K, 0, -1, 0, 160, 1, 160); Slab(w, K, 0, 0, -12, 4, .9, .4); Slab(w, Surf::Wood, 8, 0, -12, 4, .9, 5); Slab(w, K, 16, 0, -12, 4, 2.1, 6); Slab(w, M, 24, 0, -12, 4, 2.95, 6);
	Slab(w, K, -10, 0, -8, 4, 3, 10); Slab(w, K, -10, 0, -21.8, 4, 3, 10); Slab(w, K, -20, 0, -8, 4, 5, 10); Slab(w, M, -31, 0, -14, .4, 5, 16); Slab(w, K, 32, 1.15, -12, 4, .5, 2);
	for (int i = 0; i < 10; i++) Slab(w, K, 40, 0, -8 - i * .32, 3, .18 * (i + 1), .32);
	Slab(w, K, 60, 0, -20, 12, 9.6, 8); Slab(w, K, 60, 3.44, -15.85, 12, .16, .3); Slab(w, K, 60, 6.44, -15.85, 12, .16, .3); w.Build();
	Parkour p(w); p.pipes.push_back({V(64, 0, -15.56), V(64, 9.6, -15.56), V(0, 0, 1), V(64, 9.6, -16), false});
	const auto z = [&] { return p.pos.z; }; const auto y = [&] { return p.pos.y; }; const auto band = [&] { return z() < -14.0 && z() > -14.6; }; const auto near = [&](double q) { return [&p, q](double) { C c; c.jump = p.pos.z < q; return c; }; }; const auto up = [&] { return y() > 9.5 && p.grounded ? 0.0 : 1.0; };
	Run(p, "дом по карнизам", V(58, 0, -10), 9, [&](double t) { return C{up(), z() < -14.2 && y() < 9.5 && std::fmod(t, .4) < .3}; }, [&](double) { return y() > 9.5 && Has(Ev::WallKick) && Has(Ev::Leap); });
	Run(p, "труба", V(64, 0, -10), 9, [&](double) { return C{up(), band()}; }, [&](double) { return y() > 9.5 && Has(Ev::Grab); });
	Run(p, "слезть с трубы", V(64, 0, -10), 9, [&](double t) { return C{t < 3.2 ? 1.0 : -1.0, band() && t < 3}; }, [&](double) { return y() < .1 && Has(Ev::Grab); });
	Run(p, "труба: спиной", V(64, 0, -10), 5, [&](double t) { if (t > 3 && z() < -14) p.yaw = PI_; return C{t < 3 ? 1.0 : 0.0, (band() && t < 2.5) || (t > 3.3 && t < 3.4)}; }, [&](double) { return Has(Ev::WallJump) && z() > -13.6; });
	Run(p, "труба: спиной и W", V(64, 0, -10), 5, [&](double t) { p.yaw = t > 3 ? PI_ : 0; return C{1, (band() && t < 2.5) || (t > 3.3 && t < 3.4)}; }, [&](double) { return Has(Ev::WallJump) && z() > -13; });
	Run(p, "труба: S и пробел", V(64, 0, -10), 5, [&](double t) { p.yaw = 0; return C{t < 3 ? 1.0 : -1.0, (band() && t < 2.5) || (t > 3.05 && t < 3.15)}; }, [&](double) { return Has(Ev::WallJump) && z() > -13.8; });
	Run(p, "труба: рывками", V(64, 0, -10), 4.6, [&](double t) { return C{up(), std::fmod(t, .45) < .1 && z() < -13.9}; }, [&](double) { return y() > 9.5; });
	Run(p, "разгон", V(50, 0, 30), 3, [](double) { return C(); }, [&](double) { return std::abs(p.Speed() - Parkour::SPRINT) < .2; });
	Run(p, "остановка", V(50, 0, 30), 4, [](double t) { return C{t < 2 ? 1.0 : 0.0}; }, [&](double) { return p.Speed() < .05; });
	Run(p, "перемах", V(), 2.6, near(-9), [&](double) { return Has(Ev::Vault) && z() < -13 && p.Speed() > 5; });
	Run(p, "запрыгнуть", V(8, 0, 0), 1.95, near(-7.5), [&](double) { return Has(Ev::Hop) && y() > .8; });
	Run(p, "забраться 2.1", V(16, 0, 0), 3, near(-7), [&](double m) { return Has(Ev::Mantle) && m > 2.05; });
	Run(p, "забраться 2.95", V(24, 0, 0), 3.2, near(-6.6), [&](double m) { return Has(Ev::Mantle) && m > 2.9; });
	Run(p, "держу пробел 2.95", V(24, 0, -3), 3.2, [](double) { return C{1, true}; }, [&](double m) { return Has(Ev::Mantle) && m > 2.9; });
	Run(p, "зазор 3.8", V(-10, 3, -4), 2.6, near(-12.3), [&](double) { return y() > 2.9 && z() < -17; });
	Run(p, "перекат 5 м", V(-20, 5, -4), 3, [&](double) { return C{1, false, p.vel.y < -7 && y() < 3}; }, [&](double) { return HasL(Land::Roll) && p.Speed() > 4; });
	Run(p, "жёстко с 5 м", V(-20, 5, -4), 3, [](double) { return C(); }, [&](double) { return HasL(Land::Hard); });
	Run(p, "бег по стене", V(-30.2, 0, 2), 2.9, near(-5), [&](double) { return Has(Ev::WallRun); });
	Run(p, "прыжок от стены", V(-30.2, 0, 2), 2.9, [&](double) { return C{1, p.mode == Mode::WallRun ? p.modeT > .4 : z() < -5 && z() > -5.6}; }, [&](double) { return Has(Ev::WallJump) && p.pos.x > -29.5; });
	Run(p, "подкат", V(32, 0, 0), 2.8, [&](double) { return C{1, false, z() < -8}; }, [&](double) { return Has(Ev::Slide) && z() < -12.5; });
	Run(p, "лестница", V(40, 0, -4), 2.2, [](double) { return C{1, false, false, false}; }, [](double m) { return m > 1.75; });
	Run(p, "упор в стену", V(16, 0, 0), 3, [](double) { return C(); }, [&](double) { return z() > -9.1 && y() < .1; });
}
static void City(const char* bin, const char* txt)
{
	std::ifstream f(bin, std::ios::binary); std::vector<char> b((std::istreambuf_iterator<char>(f)), {}); TriWorld w; if (!w.Load(b.data(), b.size())) { puts("FAIL collision.bin"); bad++; return; }
	Parkour p(w); std::ifstream in(txt); std::string k; const auto v = [&] { V o; in >> o.x >> o.y >> o.z; return o; }; int legs = 0, stuck = 0;
	while (in >> k)
	{
		if (k == "pipe") { Pipe q; q.a = v(); q.b = v(); in >> q.n.x >> q.n.z; q.edge = v(); int l; in >> l; q.ladder = l; p.pipes.push_back(q); continue; }
		if (k == "line") { const V a = v(), c = v(); p.lines.push_back({a, c}); continue; }
		if (k == "soft") { const V a = v(), c = v(); p.soft.push_back({a, c}); continue; }
		std::string name; int n, hm = 0; in >> name >> n; std::vector<V> pt; std::vector<std::string> mv; for (int i = 0; i < n; i++) { pt.push_back(v()); std::string m; in >> m >> hm; mv.push_back(m); }
		p.Reset(pt[0] + UP * .1); double leg = 0, t = 0; bool pj = false; int i = 1, fail = 0; std::string out;
		while (i < n && t < 260)
		{
			const V d = pt[i] - p.pos; const double h = std::hypot(d.x, d.z); p.yaw = std::atan2(-d.x, -d.z); const std::string& m = mv[i];
			const bool edge = p.grounded && !p.Look(p.pos + p.Fwd() * .7 + UP * .4, DOWN, 1), gentle = d.y < -1.2 && h < 3;
			const bool j = (m == "zip" && p.NearLine()) || (d.y > .4 && h < 3.2) || (edge && d.y > -1.2 && h > 1.2) || p.mode == Mode::Traverse || (h > 1 && p.grounded && p.Speed() < 1 && leg > .6 && !gentle), over = gentle && !p.grounded && h < .5;
			Input q; q.f = over ? 0 : 1; q.sprint = h > 2.5 || i == n - 1 || (hm && m == "jump"); q.walk = gentle; q.jump = j; q.jump_p = j && !pj; q.crouch = !p.grounded && p.vel.y < -7;
			if (gentle && !p.grounded) q.f = clampd(h * 1.2 - p.Speed() * .4, -.4, 1);
			p.inp = q; pj = j && std::fmod(leg, .5) > DT; Tick(p); t += DT; leg += DT;
			if (h < .75 && std::abs(d.y) < .9 && p.mode != Mode::Traverse) { i++; leg = 0; }
			else if (leg > (m == "zip" || m == "climb" ? 16 : 7) || p.pos.y < -12) { char s[200]; snprintf(s, 200, "    застрял %d->%d %s бот %.1f %.1f %.1f цель %.1f %.1f %.1f\n", i - 1, i, m.c_str(), p.pos.x, p.pos.y, p.pos.z, pt[i].x, pt[i].y, pt[i].z); out += s; fail++; p.Reset(pt[i] + UP * .1); i++; leg = 0; }
		}
		legs += n - 1; stuck += fail; bad += fail; printf("%s: %d/%d отрезков за %.0f с\n%s", name.c_str(), n - 1 - fail, n - 1, t, out.c_str());
	}
	printf("город: %d отрезков, застрял на %d\n", legs, stuck);
}
int main(int n, char** a) { Gym(); if (n > 2) City(a[1], a[2]); printf("ИТОГ: %s %d\n", bad ? "провалено" : "всё прошло", bad); return bad != 0; }
