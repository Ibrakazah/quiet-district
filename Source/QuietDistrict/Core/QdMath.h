#pragma once
// Математика ядра: метры, Y вверх, как в исходной игре. Без типов Unreal, чтобы паркур можно было проверять отдельно.
#include <cmath>
#include <algorithm>
namespace qd
{
constexpr double PI_ = 3.14159265358979323846;
struct V
{
	double x = 0, y = 0, z = 0;
	V() = default;
	V(double X, double Y, double Z) : x(X), y(Y), z(Z) {}
	V operator+(const V& o) const { return V(x + o.x, y + o.y, z + o.z); }
	V operator-(const V& o) const { return V(x - o.x, y - o.y, z - o.z); }
	V operator-() const { return V(-x, -y, -z); }
	V operator*(double k) const { return V(x * k, y * k, z * k); }
	V operator/(double k) const { return V(x / k, y / k, z / k); }
	V& operator+=(const V& o) { x += o.x; y += o.y; z += o.z; return *this; }
	V& operator-=(const V& o) { x -= o.x; y -= o.y; z -= o.z; return *this; }
	V& operator*=(double k) { x *= k; y *= k; z *= k; return *this; }
	double dot(const V& o) const { return x * o.x + y * o.y + z * o.z; }
	double len2() const { return dot(*this); }
	double len() const { return std::sqrt(len2()); }
	double dist(const V& o) const { return (*this - o).len(); }
	V norm() const { const double l = len(); return l > 1e-12 ? *this / l : V(); }
	V slide(const V& n) const { return *this - n * dot(n); }
	V limit(double m) const { const double l = len(); return l > m && l > 0 ? *this * (m / l) : *this; }
};
const V UP(0, 1, 0), DOWN(0, -1, 0);
inline V flat(const V& v) { return V(v.x, 0, v.z); }
inline double lerp(double a, double b, double t) { return a + (b - a) * t; }
inline V lerp(const V& a, const V& b, double t) { return a + (b - a) * t; }
inline double clampd(double x, double a, double b) { return x < a ? a : x > b ? b : x; }
inline double toward(double c, double t, double d) { return std::abs(t - c) <= d ? t : c + (t > c ? d : -d); }
inline double smooth(double a, double b, double x) { const double t = clampd((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
inline double fposmod1(double x) { return x - std::floor(x); }
inline double decay(double rate, double dt) { return 1.0 - std::exp(-rate * dt); }
}
