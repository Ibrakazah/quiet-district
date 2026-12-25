// Съёмка движений без Unreal: сцена по имени, на каждый кадр камера, кости героя, труба и заражённые. Рисует render.py
#include "../../Tests/kit.h"
#include "Core/Bot.h"
static FILE* out;
static void W(std::initializer_list<double> l) { for (double d : l) { const float f = float(d); fwrite(&f, 4, 1, out); } }
static void WX(const X& x) { W({x.q.x, x.q.y, x.q.z, x.q.w, x.p.x, x.p.y, x.p.z}); }
static int Who(const Town& t, const std::string& n) { int i = 0; for (const auto& [k, r] : t.People()) { if (k == n) return i; i++; } return 0; }
static void Skin(const X& m, const Pose& p) { WX(m); for (int b = 0; b < BONES; b++) WX(p.g[b] * p.rig->restG[b].inv()); }
static void Shot(Town& t)
{
	const Hero& h = t.hero; std::vector<const Foe*> l; for (const auto& f : t.foes) if (f->pos.dist(h.pk.pos) < 25) l.push_back(f.get());
	W({double(l.size()), h.pipeShown ? 1.0 : 0.0, h.fov}); WX(X{h.camQ, h.camP}); WX(h.pipe); W({h.pk.pos.x, h.pk.pos.y, h.pk.pos.z}); Skin(h.model, h.pose);
	for (const Foe* f : l) { W({double(Who(t, f->who)), f->sc.x, f->sc.y, f->sc.z}); Skin(f->Model(), f->pose); }
}
int main(int, char** a)
{
	Kit k(a); Town& t = *k.tp; Hero& h = t.hero; const std::string s = a[5]; out = fopen(a[6], "wb"); const double every = atof(a[7]); int left = atoi(a[8]); double shot = 0;
	{ std::ofstream f(std::string(a[6]) + ".txt"); for (const auto& [n, r] : t.People()) f << n << "\n"; }
	k.clear(15.5); h.god = true; { double far = 0, y = 0; for (int i = 0; i < 32; i++) { const V d(-std::sin(i * PI_ / 16), 0, -std::cos(i * PI_ / 16)); double q = 0; while (q < 24 && !k.w.Overlap(h.pk.pos + d * (q + 0.5) + UP * 1.1, 0.34, 1.5)) q += 0.5; if (q > far) { far = q; y = i * PI_ / 16; } } h.yaw = h.pk.yaw = y; } /* смотрит туда, где дальше всего свободно */ double clock = 0, was = 0, skip = 0.2; const double FD = 1.0 / 60; Bot bot; Route rt; std::function<void(double)> play = [](double) {};
	const auto foe = [&](Breed b, double d) -> Foe& { return t.Spawn(b, h.pk.pos + h.pk.Fwd() * d + UP * 0.05); };
	const auto at = [&](double now) { return was < now && clock >= now; };
	if (s == "swing") play = [&](double) { if (at(0.2) || at(0.7) || at(1.2)) h.Attack(); };
	else if (s == "hits") { foe(Breed::Walker, 1.5); play = [&](double) { if (at(0.2) || at(0.8) || at(1.4)) h.Attack(); }; }
	else if (s == "heavy") play = [&](double) { if (at(0.2)) h.hold = true; if (at(1.0)) h.Release(); };
	else if (s == "kick") { foe(Breed::Walker, 1.5); play = [&](double) { if (at(0.25)) h.Kick(); }; }
	else if (s == "block") play = [&](double) { h.Guard(clock > 0.2 && clock < 1.2); };
	else if (s == "walk" || s == "run" || s == "sprint") { skip = 1.5; play = [&](double) { h.want = Input(); h.want.f = 1; h.want.walk = s == "walk"; h.want.sprint = s == "sprint"; }; }
	else if (s == "jump") play = [&](double) { h.want = Input(); h.want.f = 1; h.want.sprint = true; if (at(0.6)) h.tap = true; h.want.jump = clock > 0.6 && clock < 0.7; };
	else if (s == "slide") play = [&](double) { h.want = Input(); h.want.f = 1; h.want.sprint = true; h.want.crouch = clock > 1.1; };
	else if (s == "dodge") play = [&](double) { h.want = Input(); h.want.r = clock > 0.2 && clock < 0.6 ? 1 : 0; if (at(0.25)) h.tap = true; };
	else if (s == "crouch") play = [&](double) { h.want = Input(); h.want.f = 1; h.want.crouch = clock > 0.3; };
	else if (s.rfind("fall", 0) == 0) { const double up = atof(s.c_str() + 4); h.god = false; t.Respawn(h.pk.pos + UP * up, 0); skip = std::max(0.0, std::sqrt(2 * up / 18) - 0.2); }
	else if (s.rfind("route:", 0) == 0) // route:имя:с какой точки
	{
		std::ifstream f(a[9]); std::string n; const size_t c = s.find(':', 6); const std::string want = s.substr(6, c - 6); const int from = c == std::string::npos ? 0 : atoi(s.c_str() + c + 1); int cnt;
		while (f >> n >> cnt) { Route r; r.name = n; r.how = {""}; for (int i = 0; i < cnt; i++) { V p; f >> p.x >> p.y >> p.z; r.at.push_back(p); } for (int i = 1; i < cnt; i++) { std::string m; f >> m; r.how.push_back(m); } if (n == want) rt = r; }
		if (rt.at.empty()) { puts("нет маршрута"); return 1; }
		bot.Start(rt); bot.i = size_t(from + 1); const V d = rt.at[size_t(from) + 1] - rt.at[size_t(from)]; t.Respawn(rt.at[size_t(from)] + UP * 0.1, std::atan2(-d.x, -d.z)); h.god = true; skip = 0;
		play = [&](double dt) { if (bot.Done()) { h.want = Input(); return; } double y = h.yaw; h.want = bot.Think(h.pk, dt, y); double q = y - h.yaw; q -= 2 * PI_ * std::round(q / (2 * PI_)); h.yaw += q * decay(14, dt); if (bot.Check(h.pk)) { h.pk.Reset(rt.at[bot.i] + UP * 0.1, y); bot.i++; bot.leg = 0; printf("застрял\n"); } };
	}
	else // заражённые, порода:что
	{
		const std::string b = s.substr(0, s.find(':')), w = s.substr(s.find(':') + 1); const char* B[6] = {"walker", "runner", "brute", "screamer", "hunter", "spitter"}; int n = 0; while (n < 5 && b != B[n]) n++;
		if (n == 4) t.hour = 23;
		Foe* p = &foe(Breed(n), w == "attack" ? 5 : w == "walk" ? 9 : 2.4); skip = w == "attack" ? 0.6 : 0.3; p->yaw = h.yaw;
		if (w != "idle") p->Hear(h.pk.pos, 40);
		play = [&, p, w](double) { if (!at(0.4)) return; if (w == "body") p->Hit(20, h.pk.Fwd(), 3.4, HitKind::Body); if (w == "head") p->Hit(20, h.pk.Fwd(), 3.4, HitKind::Head); if (w == "die") p->Hit(900, h.pk.Fwd(), 4, HitKind::Body); if (w == "down") p->Hit(5, h.pk.Fwd(), 10, HitKind::Kick); if (w == "parry") p->Parried(); };
	}
	while (left > 0 && clock < 60) { was = clock; clock += FD; play(FD); t.Tick(FD); if (clock < skip) continue; if ((shot -= FD) <= 1e-9) { shot += every; Shot(t); left--; } }
	fclose(out); printf("снято до %.2f с\n", clock); return 0;
}
