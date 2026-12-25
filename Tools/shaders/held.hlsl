// Труба в руке: оцинковка в царапинах и ржавчине, обмотка из грязной изоленты, засохшая кровь у конца. Рисунок привязан к предмету, а не к миру.
float3 p = SKINPOS * size * 0.01; float an = atan2(p.y, p.x) / 6.2831853, lod = clamp(log2(max(dist, 0.3) * 1.6), 0.0, 5.0), end = saturate(p.z / max(size.z, 0.01) + 0.5);
float2 u = float2(an, p.z * 2.2 + seed); float n1 = QD_L(noise_tex, u, lod).r, n2 = QD_L(noise_tex, u * float2(3.0, 3.0) + 0.37, lod).r, n3 = QD_L(noise_tex, u * float2(9.0, 9.0) + 0.11, lod).r;
float s1 = QD_L(noise_tex, float2(an * 2.0 + 0.2, p.z * 23.0 + an * 5.0), lod).r, s2 = QD_L(noise_tex, float2(an * 5.0, p.z * 1.7 + 0.6), clamp(log2(512.0 * 5.0 * px / (3.14159 * max(size.x, 0.01))), 0.0, 6.0)).r; float3 bump = 0.0, c;
if (wrap > 0.5) {
	float t = p.z * 34.0 + an + (n1 - 0.5) * 0.07, f = frac(t), lap = smoothstep(0.0, 0.16, f), turn = qd_hash(floor(t)); float weave = 0.5 + 0.5 * sin(p.z * 5200.0) * sin(an * 420.0);
	c = float3(0.085, 0.074, 0.060) * lerp(0.7, 1.35, turn) * lerp(0.55, 1.0, lap) * lerp(0.6, 1.25, n2) * lerp(0.88, 1.0, weave); c = lerp(c, float3(0.045, 0.032, 0.022), smoothstep(0.48, 0.62, n1) * 0.75); // засалено ладонью
	bump = float3(0.0, 0.0, (1.0 - lap) * 0.9 + (f - 0.5) * 0.18); Rough = lerp(0.95, 0.62, smoothstep(0.5, 0.65, n1)); Metal = 0.0;
} else {
	float scr = max(smoothstep(0.66, 0.70, s1), smoothstep(0.64, 0.70, s2)), rst = smoothstep(0.47, 0.60, n1 * 0.6 + n2 * 0.28 + n3 * 0.12 + rust * 0.12 - 0.02), pit = smoothstep(0.55, 0.7, n3) * rst;
	float2 sd = p.xy / max(length(p.xy), 1e-4); sd *= sd; float sl = clamp(log2(max(dist, 0.2) * 3.2), 0.0, 8.0); float3 st = QD_L(steel_tex, p.zy * 3.0 + seed, sl).rgb * sd.x + QD_L(steel_tex, p.zx * 3.0 + seed + 0.4, sl).rgb * sd.y;
	c = st * 1.25 * lerp(0.75, 1.1, n2); rst = max(rst * 0.8, smoothstep(0.02, 0.09, st.r - st.b)); c = lerp(c, float3(0.36, 0.345, 0.32), scr * 0.45); float3 rc = lerp(float3(0.085, 0.032, 0.014), float3(0.27, 0.115, 0.04), n3) * lerp(0.6, 1.25, n2); c = lerp(c, lerp(rc, st * 2.0, 0.55), rst);
	Rough = lerp(lerp(0.46, 0.68, n2), 0.93, rst) - scr * (1.0 - rst) * 0.12; Metal = (1.0 - rst) * 0.25; bump = float3((n3 - 0.5) * rst, (n2 - 0.5) * rst, (n3 - 0.5) * rst + (scr - 0.3) * 0.12) * 0.7; c *= 1.0 - pit * 0.55;
}
float bl = blood * smoothstep(0.50, 0.60, n1 * 0.45 + n2 * 0.35 + n3 * 0.2 + (end - 0.62) * 0.55); c = lerp(c, float3(0.050, 0.007, 0.005) * (0.55 + n3), bl * 0.94); Rough = lerp(Rough, lerp(0.42, 0.8, n3), bl); Metal *= 1.0 - bl;
Rough = clamp(lerp(Rough, Rough * 0.6, wetness * 0.7), 0.08, 1.0); Normal = normalize(N + T * bump.x + B * (bump.z + bump.y * 0.3)).xzy; return c;