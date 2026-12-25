#pragma once
#include "Parkour.h"
#include <cstdint>
namespace qd
{
/** Город из треугольников: лучи видят только лицевую сторону, капсула упирается в обе. */
class TriWorld final : public IWorld
{
public:
	void Add(const V& a, const V& b, const V& c, Surf s);
	bool Load(const void* data, size_t bytes); // collision.bin
	void Build();
	size_t Count() const { return tris.size(); }
	Hit Ray(const V& o, const V& dir, double len) const override;
	bool Overlap(const V& centre, double radius, double height) const override;
	bool Push(V& centre, double radius, V* n = nullptr) const; // вытолкнуть шар из стены
	Sweep Move(const V& centre, double radius, double height, const V& motion) const override;
private:
	struct Tri { V a, b, c, n; Surf s; };
	struct Node { V lo, hi; int left = -1, right = -1, from = 0, to = 0; };
	std::vector<Tri> tris; std::vector<Node> nodes;
	int Split(int from, int to);
	void Gather(const V& lo, const V& hi, std::vector<int>& out) const;
	double Near(const std::vector<int>& set, const V& p, double half, V& n, const V* going) const; // расстояние от отрезка капсулы до ближайшего треугольника
};
}
