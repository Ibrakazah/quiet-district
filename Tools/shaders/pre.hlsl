#ifndef QD_PRE
#define QD_PRE
// Вся математика города идёт в метрах и осях Godot (Y вверх): перенос оттуда строка в строку.
#define QD_G(t, uv, k) t.SampleGrad(t##Sampler, (uv), gx * (k), gy * (k))
#define QD_L(t, uv, l) t.SampleLevel(t##Sampler, (uv), (l))
float2 qd_plane(float3 a, float3 p) { return a.y > a.x && a.y > a.z ? p.xz : a.x > a.z ? p.zy : p.xy; }
float qd_hash(float n) { return frac(sin(n) * 43758.5453); }
float3 qd_lin(float3 c) { return lerp(c / 12.92, pow((max(c, 0.0) + 0.055) / 1.055, 2.4), step(0.04045, c)); } // цвет вершин хранится в sRGB
float4 qd_slab(float3 o, float3 d, float3 lo, float3 hi) {
	float3 i = 1.0 / d, a = (lo - o) * i, b = (hi - o) * i, n = min(a, b), f = max(a, b); float t0 = max(n.x, max(n.y, n.z)), t1 = min(f.x, min(f.y, f.z));
	return t0 > t1 || t0 < 0.0 ? float4(1e6, 0, 0, 0) : float4(t0, step(n.yzx, n.xyz) * step(n.zxy, n.xyz));
}
// след пикселя на поверхности без аппаратных производных: так верно и для Nanite, где их нет
void qd_foot(float3 rel, float3 ray, float3 N, float3 R, float3 U, float px, out float3 dx, out float3 dy) {
	float c = dot(ray, N); c = abs(c) < 0.03 ? (c < 0.0 ? -0.03 : 0.03) : c;
	dx = R * px; dx -= ray * (dot(dx, N) / c); dy = U * px; dy -= ray * (dot(dy, N) / c);
}
#endif
