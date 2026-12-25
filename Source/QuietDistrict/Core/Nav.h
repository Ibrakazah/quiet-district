#pragma once
#include "QdMath.h"
#include <cstddef>
#include <vector>
namespace qd
{
/** Карта проходимости: многоугольники с общими рёбрами, поиск пути и спрямление. */
class Nav
{
public:
	bool Load(const void* data, size_t bytes); // nav.bin
	V Closest(const V& p, int* poly = nullptr) const;
	/** Путь пешком. Если до цели не дойти, ведёт к ближайшему доступному месту. */
	std::vector<V> Path(const V& from, const V& to) const;
	size_t Count() const { return polys.size(); }
private:
	struct Link { int to; int a, b; };
	struct Poly { std::vector<int> v; std::vector<Link> links; V mid; };
	std::vector<V> pts; std::vector<Poly> polys; std::vector<std::vector<int>> grid; double x0 = 0, z0 = 0; int gw = 0, gh = 0;
	static constexpr double CELL = 4;
	V On(const Poly& q, const V& p) const;
};
}
