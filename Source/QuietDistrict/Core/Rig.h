#pragma once
#include "QdMath.h"
#include <map>
#include <string>
#include <vector>
namespace qd
{
struct Q
{
	double x = 0, y = 0, z = 0, w = 1;
	Q() = default;
	Q(double X, double Y, double Z, double W) : x(X), y(Y), z(Z), w(W) {}
	Q operator*(const Q& b) const { return Q(w * b.x + x * b.w + y * b.z - z * b.y, w * b.y - x * b.z + y * b.w + z * b.x, w * b.z + x * b.y - y * b.x + z * b.w, w * b.w - x * b.x - y * b.y - z * b.z); }
	Q inv() const { return Q(-x, -y, -z, w); }
	double dot(const Q& b) const { return x * b.x + y * b.y + z * b.z + w * b.w; }
	Q norm() const { const double l = std::sqrt(dot(*this)); return l > 1e-12 ? Q(x / l, y / l, z / l, w / l) : Q(); }
	V rot(const V& v) const { const V u(x, y, z); return v + (cross(u, v) * w + cross(u, cross(u, v))) * 2.0; }
	static V cross(const V& a, const V& b) { return V(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
	static Q axis(const V& n, double a) { const double s = std::sin(a * 0.5); return Q(n.x * s, n.y * s, n.z * s, std::cos(a * 0.5)); }
	static Q arc(const V& from, const V& to); // кратчайший поворот
	static Q basis(const V& x, const V& y, const V& z); // столбцы ортонормированной матрицы
};
Q slerp(const Q& a, const Q& b, double t);
inline V cross(const V& a, const V& b) { return Q::cross(a, b); }
inline V slerpDir(const V& a, const V& b, double t) { return slerp(Q(), Q::arc(a, b), t).rot(a); }
struct X { Q q; V p; X operator*(const X& c) const { return X{(q * c.q).norm(), p + q.rot(c.p)}; } V at(const V& v) const { return p + q.rot(v); } X inv() const { const Q i = q.inv(); return X{i, i.rot(-p)}; } };

enum Bone { HIPS, SPINE, CHEST, NECK, HEAD, SHOULDER_L, UARM_L, FARM_L, HAND_L, SHOULDER_R, UARM_R, FARM_R, HAND_R, THIGH_L, SHIN_L, FOOT_L, TOE_L, THIGH_R, SHIN_R, FOOT_R, TOE_R, BONES };

struct Clip { int at = 0, frames = 1; double len = 0; bool loop = false; };
/** Скелет человека и его движения (people.json и people.bin, готовит Tools/bake_people.py). */
struct Rig
{
	int parent[BONES] = {}; X rest[BONES]; X restG[BONES]; std::map<std::string, Clip> clips; const std::vector<float>* keys = nullptr; double fps = 30;
	void Finish(); // посчитать покой в осях модели
	const Clip* Find(const std::string& n) const { const auto i = clips.find(n); return i == clips.end() ? nullptr : &i->second; }
	void Sample(const Clip& c, double t, X out[BONES]) const;
};

/** Поза: повороты относительно родителя и готовые места в осях модели. */
struct Pose
{
	const Rig* rig = nullptr; X local[BONES], g[BONES];
	void Solve(int from = 0);
	void Set(int b, const X& x); // поставить кость в осях модели, дети едут следом
	void Aim(int b, const V& from, const V& to, double w);
	void Ik(int a, int m, int e, const V& target, const V& pole, double w, bool stretch, double reach = 0.45);
	void Turn(int b, const Q& r) { X x = g[b]; x.q = (r * x.q).norm(); Set(b, x); }
};

/** Проигрыватель с плавной сменой движений. */
struct Player
{
	const Rig* rig = nullptr; std::string name; const Clip* cur = nullptr; const Clip* old = nullptr; double t = 0, told = 0, rate = 1, rold = 1, mix = 1, fade = 0.18;
	void Play(const std::string& n, double speed, double blend = 0.18, bool restart = false);
	void Tick(double dt, Pose& out);
	bool Done() const { return !cur || (!cur->loop && t >= cur->len); }
};
}
