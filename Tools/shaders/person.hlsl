// Люди: живая и мёртвая кожа, поношенная одежда, раны. lp: точка тела в позе покоя, метры, Y вверх. kind: 0 одежда, 1 кожа, 2 лицо, 3 глаза; dead: 0 живой, 1 заражённый
float3 lp = SKINPOS.xzy * 0.01, c = base * paint; float2 u = UV * 2.3 + seed; float lod = clamp(log2(max(dist, 0.5)), 0.0, 6.0);
float n1 = QD_L(noise_tex, u, lod).r, n2 = QD_L(noise_tex, u * 3.1 + 0.4, lod).r, n3 = QD_L(noise_tex, u * 9.0, lod + 1.0).r, skin = step(0.5, kind) * step(kind, 2.5), face = step(1.5, kind) * step(kind, 2.5);
float2 nt = Texture2DSample(normal_tex, normal_texSampler, UV).rg * 2.0 - 1.0; Normal = normalize(N + T * nt.x - B * nt.y).xzy; Emit = float3(0, 0, 0); Rough = 0.9;
if (kind > 2.5) { Rough = 0.25; Emit = glow * power; return lerp(c, float3(0.8, 0.79, 0.68), dead); }
float hideK = 0.0;
if (skin > 0.5) {
	float l = dot(c, float3(0.3, 0.55, 0.15)); float3 d = lerp(float3(0.60, 0.61, 0.48), float3(0.50, 0.44, 0.47), smoothstep(0.4, 0.65, n1)) * (0.24 + l * 0.85); d = lerp(c * float3(0.62, 0.58, 0.48), d, 0.72) * lerp(0.75, 1.05, n2); d = lerp(d, float3(0.20, 0.10, 0.13), smoothstep(0.55, 0.8, n1) * 0.45);
	float vein = 1.0 - smoothstep(0.0, 0.035, abs(QD_L(noise_tex, u * 1.7 + 0.2, lod).r - 0.5)); d = lerp(d, float3(0.16, 0.10, 0.17), vein * 0.5 * smoothstep(0.35, 0.6, n1 + rage * 0.3)); d = lerp(d, float3(0.5, 0.05, 0.02), rage * vein * 0.6); d *= 1.0 + face * 0.4; d = max(d, float3(0.07, 0.07, 0.06) * face);
	c = lerp(c, d, dead); Rough = lerp(0.62, lerp(0.88, 0.62, n2), dead);
	if (glove > 0.5 && abs(lp.x) > 0.4) { // перчатки без пальцев, обмотка на запястье, пальцы в грязи
		float3 h = float3(abs(lp.x), lp.y, lp.z) - float3(0.4809, 0.9681, 0.0144); float g = dot(h, float3(0.5587, -0.8284, 0.04)); c *= g < 0.0 ? float3(0.3, 0.37, 0.4) : g < 0.125 ? float3(0.0, 0.0, 0.0) : float3(0.5, 0.4, 0.33); Rough = 0.82; hideK = step(0.0, g) * step(g, 0.125);
	}
	if (hideK > 0.5) c = QD_L(hide_tex, UV * 6.0, clamp(log2(max(dist, 0.2) * 6.0), 0.0, 9.0)).rgb * 0.95; // кожаная перчатка
	if (dead < 0.5 && glove > 0.5) { c *= lerp(0.55, 1.0, smoothstep(0.36, 0.6, n2 * 0.6 + n3 * 0.4)); c = lerp(c, float3(0.06, 0.035, 0.022), smoothstep(0.52, 0.7, n1) * 0.55); }
} else {
	float dirt = clamp(0.18 + (n1 - 0.5) * 0.7 + smoothstep(0.75, 0.0, lp.y) * 0.55, 0.0, 0.85) * lerp(0.7, 1.0, dead), t = atan2(lp.x, lp.z + 0.02) * 0.35, w = QD_L(noise_tex, float2(t * 0.3 + seed, lp.y * 0.2 + seed), 4.0).r;
	float fold = 0.45 * sin(QD_L(noise_tex, float2(t * 0.25 + seed, lp.y * 0.7 + w * 0.5 + seed), 3.5).r * 21.0) + 0.42 * sin(QD_L(noise_tex, float2(t * 1.1 + lp.x * 0.7, lp.y * 0.12 + seed), 3.0).r * 11.0); // складки ткани
	c = lerp(c, dot(c, float3(0.333, 0.333, 0.333)).xxx, 0.35 * dead) * lerp(1.0, 1.45, dead) * lerp(lerp(0.86, 0.6, dead), 0.95, n1 * 0.6 + n2 * 0.4); c *= lerp(lerp(0.86, 0.78, dead), 1.08, smoothstep(-0.7, 1.0, fold)) * (0.9 + 0.2 * n3); c = lerp(c, float3(0.085, 0.066, 0.045), dirt); Rough = 0.95;
	float close = 1.0 - smoothstep(4.0, 9.0, dist);
	BRANCH if (close > 0.0) { // настоящая поношенная ткань поверх раскраски, у самых глаз видны нити и заломы
		float2 cu = UV * 4.0 + seed; float cl = clamp(log2(max(dist, 0.2) * 5.0), 0.0, 9.0); float3 fb = QD_L(cloth_tex, cu, cl).rgb; float fl = dot(fb, float3(0.3, 0.5, 0.2)), near1 = 1.0 - smoothstep(0.9, 2.2, dist);
		c *= lerp(1.0, clamp(fb / float3(0.093, 0.074, 0.046), 0.3, 2.6), 0.85 * close); float cr = QD_L(noise_tex, UV * 7.0 + seed, 1.0).r, wear = smoothstep(0.54, 0.7, n2 * 0.6 + n3 * 0.4);
		c *= lerp(1.0, lerp(0.84, 1.06, smoothstep(0.3, 0.7, cr)), 0.6 * close); c = lerp(c, c * 1.6 + 0.008, wear * 0.45 * close); c = lerp(c, float3(0.05, 0.034, 0.022), smoothstep(0.55, 0.72, n1) * 0.45 * close);
		BRANCH if (near1 > 0.0) { float e = 1.5 / 2048.0, k = 0.7; float2 hd = float2(dot(QD_L(cloth_tex, cu + float2(e, 0.0), cl).rgb, float3(0.3, 0.5, 0.2)) - fl, dot(QD_L(cloth_tex, cu + float2(0.0, e), cl).rgb, float3(0.3, 0.5, 0.2)) - fl) / 0.074, wr = float2(QD_L(noise_tex, UV * 7.0 + seed + float2(0.02, 0.0), 1.0).r, QD_L(noise_tex, UV * 7.0 + seed + float2(0.0, 0.02), 1.0).r) - cr; Normal = normalize(Normal.xzy - (T * hd.x + B * hd.y) * 0.45 * near1 - (T * wr.x + B * wr.y) * k * near1).xzy; }
	}
}
float bib = exp(-pow(abs(lp.y - 1.32) / 0.2, 2.0)) * smoothstep(0.0, 0.06, lp.z) * smoothstep(0.2, 0.05, abs(lp.x)) + exp(-pow(abs(lp.y - 1.5) / 0.05, 2.0)) * smoothstep(0.03, 0.08, lp.z);
float wound = n1 * 0.45 + n3 * 0.33 + n2 * 0.22 + saturate(bib) * dead * (0.1 + gore * 0.35), edge = 0.86 - gore * 0.36, hurt = smoothstep(edge, edge + 0.07, wound) * dead, wet = smoothstep(edge + 0.06, edge + 0.18, wound) * dead;
c = lerp(c, float3(0.055, 0.008, 0.005) * (0.6 + n3), hurt * 0.93); c = lerp(c, float3(0.085, 0.004, 0.003) * (0.4 + n2), wet * 0.8); Rough = lerp(Rough, lerp(0.7, 0.32, wet), hurt); Rough = lerp(Rough, 0.35, wetness * 0.6);
float arc = 1.0 - smoothstep(0.0, 0.03, abs(QD_L(noise_tex, u * 1.3 + floor(ResolvedView.GameTime * 24.0) * 0.137, 0.0).r - 0.5)); Emit = float3(0.25, 0.6, 1.0) * arc * shock * 9.0;
if (acid > 0.0) {
	float sac = saturate(smoothstep(0.27, 0.05, distance(lp, float3(0.0, 1.13, 0.1))) + smoothstep(0.14, 0.03, distance(lp, float3(0.0, 1.47, 0.05)))) * acid, ves = smoothstep(0.42, 0.62, n1 * 0.6 + n2 * 0.4), pulse = 0.75 + 0.25 * sin(ResolvedView.GameTime * 3.1 + seed * 6.0);
	c = lerp(c, c * float3(0.72, 1.0, 0.42) + float3(0.012, 0.022, 0.0), 0.75 * acid); c = lerp(c, float3(0.16, 0.24, 0.03), sac * 0.6); Rough = lerp(Rough, 0.28, sac * 0.8); Emit += float3(0.32, 0.8, 0.06) * sac * ves * pulse * 0.45;
}
return c;
