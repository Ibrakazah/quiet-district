#pragma once
#include "Nav.h"
#include "TriWorld.h"
#include <vector>
namespace qd
{
enum class Item { Cloth, Metal, Spirit, Cell, Powder, Med }; constexpr int ITEMS = 6;
enum class Crate { Chest, Locker, Bag, Tools }; constexpr int CRATES = 4;
/** Что можно обыскать: стоит спиной к стене, лицом в сторону yaw. */
struct Stash
{
	Crate kind = Crate::Chest; V p; double yaw = 0; bool open = false; double lid = 0;
	V Size() const { static const V S[CRATES] = {V(0.92, 0.56, 0.56), V(0.62, 1.74, 0.44), V(0.44, 0.46, 0.3), V(0.5, 0.27, 0.25)}; return S[int(kind)]; }
	V Front() const { return V(std::sin(yaw), 0, std::cos(yaw)); }
	V Hand() const { const V s = Size(); return p + UP * (kind == Crate::Locker ? 1.12 : s.y * 0.85) + Front() * (kind == Crate::Locker ? s.z * 0.5 : 0.04); } // куда тянутся руки
};
struct Drop { Item what = Item::Cloth; V p; double yaw = 0; bool taken = false; };
struct Loot { std::vector<Stash> boxes; std::vector<Drop> drops; };
/** Жилой дом: комната с ультрафиолетом у двери. */
struct Home { V lo, hi, out, bed, lamp, uv, man; double yaw = 0; bool In(const V& p, double m = 0) const { return p.x > lo.x - m && p.x < hi.x + m && p.z > lo.z - m && p.z < hi.z + m && p.y > lo.y - 0.6 - m && p.y < hi.y; } };
struct Recipe { const char *name, *note; int need[ITEMS]; double time; };
const std::vector<Recipe>& Recipes();
const char* ItemName(int i);

/** Раскладывает добычу по настоящей карте: ящики вдоль стен, мелочь рядом с укрытиями. Всегда одинаково. */
Loot PlaceLoot(const TriWorld& w, const Nav& nav, const std::vector<Home>& homes);
void Solid(TriWorld& w, const Loot& l, const std::vector<Home>& homes); // столкновения ящиков, после этого нужен Build
}
