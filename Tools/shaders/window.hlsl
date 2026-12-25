// За каждым окном своя комната: луч взгляда идёт внутрь и находит стены, пол, дверь и мебель
float2 ux = float2(dot(dPx, T), dot(dPx, B)) * 0.33, uy = float2(dot(dPy, T), dot(dPy, B)) * 0.33; float3 vc = qd_lin(COL.rgb);
float3 tex = albedo_tex.SampleGrad(albedo_texSampler, UV, ux, uy).rgb; float2 l = frac(UV * 2.0); l.y = 1.0 - l.y;
float luma = dot(tex, 0.33), seed = floor(vc.r * 255.0 + 0.5) * 7.13 + floor(vc.g * 255.0 + 0.5) * 1.71 + 3.0;
float open = 1.0 - smoothstep(0.0, 0.055, luma); bool left = UV.x < 0.5, boards = UV.y < 0.5; float film = left && !boards ? 1.0 : 0.0;
float see = left && boards ? open * 0.8 : max(open, film * lerp(0.72, 0.18, smoothstep(0.04, 0.16, luma))); float3 room = 0.0;
if (see > 0.0) {
	float3 R = normalize(cross(float3(0, 1, 0), N)), d = float3(dot(-V, R), -V.y, max(dot(V, N), 0.02)); d += (d == 0.0) * 1e-4;
	float hw = lerp(1.5, 2.1, qd_hash(seed)), dep = lerp(2.6, 4.6, qd_hash(seed + 1.0)); bool wide = vc.b > 0.75; float2 win = wide ? float2(1.55, 1.45) : float2(0.9, 1.0); float sill = wide ? 0.9 : 1.35;
	float3 o = float3((l.x - 0.5) * win.x + (qd_hash(seed + 2.0) - 0.5) * 0.7, sill + l.y * win.y, 0.0);
	float3 wt = (float3(sign(d.x) * hw, d.y > 0.0 ? 2.62 : 0.0, dep) - o) / d; float t = min(wt.x, min(wt.y, wt.z)); float3 p = o + d * t;
	float pick = qd_hash(seed + 3.0); float3 paper = pick < 0.25 ? float3(0.30, 0.36, 0.30) : pick < 0.5 ? float3(0.42, 0.34, 0.24) : pick < 0.75 ? float3(0.27, 0.33, 0.40) : float3(0.44, 0.30, 0.27);
	float lod = clamp(log2(dist * 0.3), 0.0, 6.0); float3 c; float2 w;
	if (t == wt.y) { w = p.xz; c = d.y > 0.0 ? float3(0.42, 0.41, 0.38) : lerp(float3(0.17, 0.11, 0.07), float3(0.24, 0.17, 0.11), step(0.5, frac(p.x * 4.0))); c *= lerp(0.55, 1.1, QD_L(noise_tex, w * 0.3 + pick, lod).r); }
	else {
		w = t == wt.x ? p.zy : p.xy; c = paper * lerp(0.86, 1.06, step(0.5, frac(w.x * 3.3)));
		c = lerp(c, float3(0.38, 0.36, 0.33), smoothstep(0.52, 0.6, QD_L(noise_tex, w * 0.22 + pick * 3.0, lod).r)); c *= lerp(0.6, 1.1, QD_L(noise_tex, w * float2(0.5, 0.1), lod).r);
		c = lerp(c, float3(0.2, 0.16, 0.12), step(w.y, 0.1));
		if (t == wt.z) { float dx = (qd_hash(seed + 4.0) - 0.5) * hw; float2 e = abs(float2(p.x - dx, p.y - 1.0)); if (e.x < 0.5 && e.y < 1.07) c = e.x < 0.42 && p.y < 2.0 ? float3(0.012, 0.012, 0.012) : float3(0.32, 0.28, 0.22); }
	}
	float sx = qd_hash(seed + 5.0) < 0.5 ? -1.0 : 1.0; float3 a0 = float3(sx > 0.0 ? hw - 0.6 : -hw, 0.0, dep * 0.35), a1 = float3(sx > 0.0 ? hw : -hw + 0.6, lerp(1.5, 2.2, qd_hash(seed + 6.0)), dep * 0.35 + 1.3);
	float4 s1 = qd_slab(o, d, a0, a1); float3 b0 = float3(-sx * hw * 0.55 - 0.7, 0.0, dep - 1.1), b1 = float3(-sx * hw * 0.55 + 0.7, lerp(0.5, 1.0, qd_hash(seed + 7.0)), dep - 0.2); float4 s2 = qd_slab(o, d, b0, b1);
	if (s1.x < t && qd_hash(seed + 8.0) < 0.75) { t = s1.x; p = o + d * t; c = float3(0.20, 0.13, 0.08) * lerp(0.7, 1.2, qd_hash(floor(p.y * 2.4) + floor(p.z * 1.5) * 7.0)) * (0.7 + 0.3 * abs(s1.y)); }
	if (s2.x < t && qd_hash(seed + 9.0) < 0.8) { t = s2.x; p = o + d * t; c = lerp(float3(0.28, 0.12, 0.10), float3(0.14, 0.18, 0.16), qd_hash(seed + 10.0)) * (0.55 + 0.7 * s2.z); }
	float fall = 1.0 / (1.0 + p.z * p.z * 0.55) + 0.05, side = 0.55 + 0.45 * (1.0 - smoothstep(0.0, 1.6, abs(p.x))); room = c * fall * side * (0.25 + 0.75 * smoothstep(0.0, 1.0, p.z + 0.2));
}
// свет в чужих окнах не рисуем: светятся только дома, куда можно войти
Emit = room * daylight * float3(0.92, 1.0, 1.05) * 0.5 * see; Rough = lerp(rough_tex.SampleGrad(rough_texSampler, UV, ux, uy).g, 0.12, film * 0.7); Spec = lerp(0.35 * (1.0 - open), 0.75, film);
float2 n1 = (normal_tex.SampleGrad(normal_texSampler, UV, ux, uy).rg * 2.0 - 1.0) * (1.0 - max(see, film * 0.6)); Normal = normalize(N + T * n1.x - B * n1.y).xzy;
return lerp(tex * (film > 0.5 ? 0.8 : 1.0), room * 0.35, see);
