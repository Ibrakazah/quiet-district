#pragma once
// Перевод осей: ядро считает в метрах с Y вверх, Unreal в сантиметрах с Z вверх
#include "CoreMinimal.h"
#include "Core/Rig.h"
namespace QdAxes
{
inline FVector Pos(const qd::V& v) { return FVector(v.x, v.z, v.y) * 100.0; }
inline FVector Dir(const qd::V& v) { return FVector(v.x, v.z, v.y); }
inline FQuat Rot(const qd::Q& q) { return FQuat(-q.x, -q.z, -q.y, q.w); }
inline FTransform Xf(const qd::X& x) { return FTransform(Rot(x.q), Pos(x.p)); }
}
