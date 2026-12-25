float2 uv = UV, q = qd_plane(a, wp); float D = gen_depth + det_depth, nv = max(dot(N, V), 0.02);
float2 ux = float2(dot(dPx, T) / tile.x, dot(dPx, B) / tile.y), uy = float2(dot(dPy, T) / tile.x, dot(dPy, B) / tile.y);
float up = smoothstep(0.55, 0.95, N.y), detail = 1.0 - smoothstep(20.0, 34.0, dist), mid = QD_G(noise_tex, q * 0.13 + 0.37, 0.13).r;
float pudn = 0.0; if (puddles > 0.0 && up > 0.0) pudn = QD_G(noise_tex, wp.xz * 0.045 + 0.11, 0.045).r * 0.75 + mid * 0.25 + wetness * 0.12;
float dry = 1.0 - up * puddles * smoothstep(0.585, 0.64, pudn), nearK = relief * (1.0 - smoothstep(8.0, 14.0, dist)) * dry, h = 0.75, shade = 1.0;
BRANCH if (nearK > 0.01 && D > 0.0005) {
	float3 tang = -(V - N * nv) / max(nv, 0.28); float2 dq = qd_plane(a, tang) * det_scale, du = float2(dot(tang, T) / tile.x, dot(tang, B) / tile.y);
	float lod = clamp(log2(dist * 0.55 / nv), 0.0, 5.0), wg = gen_depth / D;
	float count = ceil(lerp(13.0, 5.0, nv) * lerp(0.55, 1.0, relief) * lerp(0.5, 1.0, 1.0 - dist / 14.0)), st = D / count, d = 0.0, pd = 0.0, ph = 1.0; float2 q0 = q * det_scale;
	LOOP for (int i = 0; i < 14; i++) {
		if (float(i) >= count) break;
		h = wg > 0.01 ? QD_L(gen_height, uv + du * d, lod).r * wg : 0.0; if (wg < 0.99) h += QD_L(det_height, q0 + dq * d, lod).r * (1.0 - wg);
		float surf = (1.0 - h) * D;
		if (surf <= d) { float prev = (1.0 - ph) * D - pd, now = d - surf; d = lerp(pd, d, saturate(prev / max(prev + now, 1e-5))); break; }
		pd = d; ph = h; d += st;
	}
	d = min(d, D) * nearK; uv += du * d; q += qd_plane(a, tang) * d; h = lerp(0.75, h, nearK);
	float nl = dot(N, sun_dir);
	if (nl > 0.03 && dist < 9.0 && relief > 0.6) {
		float3 ls = (sun_dir - N * nl) / max(nl, 0.25); float2 lq = qd_plane(a, ls) * det_scale, lu = float2(dot(ls, T) / tile.x, dot(ls, B) / tile.y); float occ = 0.0, room = (1.0 - h) * D;
		LOOP for (int j = 1; j <= 3; j++) { float e = room * j * 0.3, hh = wg > 0.01 ? QD_L(gen_height, uv + lu * e, lod).r * wg : 0.0; if (wg < 0.99) hh += QD_L(det_height, q * det_scale + lq * e, lod).r * (1.0 - wg); occ = max(occ, (hh - h) * D - e); }
		shade = 1.0 - 0.55 * smoothstep(0.0, D * 0.35, occ) * nearK * (1.0 - smoothstep(5.0, 9.0, dist));
	}
}
float2 dq2 = q * det_scale; float3 tint = min(qd_lin(COL.rgb), 1.35); { float lum = dot(tint, float3(0.3, 0.55, 0.15)), hi = max(tint.r, max(tint.g, tint.b)), sat = (hi - min(tint.r, min(tint.g, tint.b))) / max(hi, 0.01); tint = lerp(tint, lum.xxx * float3(1.04, 1.0, 0.92), smoothstep(0.35, 1.0, sat) * 0.62); } // краска выгорела: чем ярче цвет, тем сильнее
float rusty = 0.0; bool own = photo < 0.99;
float3 gen = det_mean, d3 = QD_G(det_albedo, dq2, det_scale).rgb, arm = QD_G(det_arm, dq2, det_scale).rgb; if (own) gen = albedo_tex.SampleGrad(albedo_texSampler, uv, ux, uy).rgb;
if (dist > 6.0 && dist < 60.0) d3 *= lerp(1.0, QD_L(det_albedo, dq2 * 0.23 + 0.41, 3.0).rgb / det_mean, 0.55 * smoothstep(6.0, 30.0, dist));
float macro = QD_G(noise_tex, q * 0.021, 0.021).r; if (stain < 0.99 && own) gen = lerp(QD_L(albedo_tex, uv, 7.0).rgb, gen, 0.35);
float gl = dot(gen, float3(0.3, 0.5, 0.2));
float3 col = lerp(gen * lerp(1.0, d3 / det_mean, det_amount), d3 * lerp(1.0, clamp(gl / det_mean, 0.45, 1.6), 0.45), photo) * tint;
col *= lerp(1.0, lerp(0.72, 1.18, macro) * lerp(0.9, 1.08, mid), stain);
if (a.y < 0.9 && stain > 0.0) { float streak = QD_G(noise_tex, float2(q.x * 0.16, q.y * 0.03), 0.16).r; col *= lerp(1.0, lerp(0.55, 1.05, smoothstep(0.3, 0.62, streak)), (1.0 - a.y) * 0.8 * stain); }
if (a.y < 0.5 && peel > 0.5) { // штукатурка отвалилась кусками
	float hole = QD_G(noise_tex, q * 0.09 + 0.63, 0.09).r * 0.7 + QD_G(noise_tex, q * 0.41 + 0.17, 0.41).r * 0.3, bare = smoothstep(0.60, 0.615, hole), rim = smoothstep(0.585, 0.60, hole) * (1.0 - bare);
	col = lerp(col, float3(0.20, 0.185, 0.165) * (0.55 + 0.6 * d3.g / det_mean), bare * 0.9) * (1.0 - rim * 0.45);
}
if (metal > 0.3 && stain > 0.995) { // листы ржавеют пятнами и подтёками
	float rs = QD_G(noise_tex, float2(q.x * 0.55, q.y * 0.17) + 0.29, 0.55).r, rm = smoothstep(0.5, 0.63, macro * 0.25 + mid * 0.4 + rs * 0.42); col = lerp(col, lerp(float3(0.13, 0.055, 0.026), float3(0.33, 0.15, 0.06), rs) * (0.35 + 0.75 * d3.g / det_mean), rm * 0.75); rusty = rm;
}
if (a.y < 0.6 && stain > 0.995) { // грязь от земли, копоть и высолы
	float band = QD_G(noise_tex, float2(q.x * 0.21, q.y * 0.4) + 0.71, 0.4).r, low = (1.0 - smoothstep(0.1, 1.1 + band * 1.3, wp.y)) * smoothstep(-0.6, 0.1, wp.y); col = lerp(col, float3(0.070, 0.056, 0.040) * (0.6 + 0.4 * d3.g / det_mean), low * lerp(0.35, 0.85, band)); col *= lerp(1.0, 0.62, smoothstep(0.52, 0.66, band * 0.55 + macro * 0.5));
	if (salt > 0.5) col = lerp(col, float3(0.30, 0.285, 0.26) * (0.5 + 0.5 * d3.g / det_mean), smoothstep(0.55, 0.7, mid * 0.6 + band * 0.45) * 0.42); // кирпич белеет
}
{ float lc = dot(col, float3(0.3, 0.55, 0.15)); col = lerp(lc.xxx, col, 0.80); }
float m = moss * smoothstep(0.48, 0.66, macro * 0.6 + mid * 0.45 + (0.6 - h) * 0.12) * lerp(0.35, 1.0, up); col = lerp(col, float3(0.085, 0.105, 0.04) * (0.6 + d3.g / det_mean * 0.5), m);
float cavity = lerp(0.42, 1.12, smoothstep(0.05, 0.75, h)); col *= lerp(1.0, cavity, nearK) * shade;
float r = arm.g; float2 n1 = 0.0, n2 = 0.0;
if (detail > 0.0) {
	if (own) { r = lerp(r, lerp(rough_tex.SampleGrad(rough_texSampler, uv, ux, uy).g, r, max(photo, 0.6 * det_amount)), detail); n1 = (normal_tex.SampleGrad(normal_texSampler, uv, ux, uy).rg * 2.0 - 1.0) * detail; }
	n2 = (QD_G(det_normal, dq2, det_scale).rg * 2.0 - 1.0) * detail;
}
bool flatUp = a.y > a.x && a.y > a.z; float3 qu = !flatUp && a.x > a.z ? float3(0, 0, 1) : float3(1, 0, 0), qv = flatUp ? float3(0, 0, 1) : float3(0, 1, 0);
float pud = up * puddles * smoothstep(0.57, 0.64, pudn - (h - 0.75) * 0.05);
r = lerp(r, r * 0.72, wetness * 0.8); col *= lerp(1.0, 0.72, wetness * 0.6); r = lerp(r, 0.04, pud); col *= lerp(1.0, 0.45, pud);
// карты нормалей в записи OpenGL: зелёный смотрит вверх картинки, то есть против роста V
float3 nw = N + ((T * n1.x - B * n1.y) * (1.0 - photo) + (qu * n2.x - qv * n2.y) * max(det_amount, photo) * 1.25) * (1.0 - pud);
r = lerp(r, 0.93, rusty); Rough = clamp(r, 0.04, 1.0); Metal = metal * (1.0 - m) * (1.0 - rusty) * smoothstep(0.25, 0.75, 1.0 - r + 0.2); Normal = normalize(nw).xzy; AO = arm.r * lerp(1.0, cavity, nearK * 0.7);
Emit = col * thin * daylight * (1.0 - wetness * 0.7) * (0.12 + 1.5 * max(dot(-N, sun_dir), 0.0)) * float3(1.0, 0.9, 0.7);
return col * lerp(1.0, AO, 0.4);
