float2 n1 = Texture2DSample(normal_tex, normal_texSampler, UV).rg * 2.0 - 1.0; float3 nn = N + T * n1.x - B * n1.y; float3 c = base * paint * lerp(float3(1, 1, 1), qd_lin(COL.rgb), vcol); Rough = rough; Metal = metal;
if (grime > 0.0) { // пыль сверху, грязь в разводах, царапины до металла, ржавчина
	float3 pw = pow(a, 4.0); pw /= pw.x + pw.y + pw.z; float ld = clamp(log2(dist * 0.4), 0.0, 6.0);
#define QD_TRI(s) (vcol > 0.5 ? QD_L(noise_tex, UV * s, max(ld + log2(s), 0.0)).r : QD_L(noise_tex, wp.zy * s, max(ld + log2(s), 0.0)).r * pw.x + QD_L(noise_tex, wp.xz * s, max(ld + log2(s), 0.0)).r * pw.y + QD_L(noise_tex, wp.xy * s, max(ld + log2(s), 0.0)).r * pw.z)
	float big = QD_TRI(0.55), mid = QD_TRI(2.1), fine = QD_TRI(9.0), l = dot(c, float3(0.3, 0.6, 0.1)); float2 q = vcol > 0.5 ? UV : qd_plane(a, wp); float run = (vcol > 0.5 || a.y < 0.7) ? QD_L(noise_tex, float2((q.x) * 1.9, q.y * 0.16), ld).r : 0.5, scr = smoothstep(0.69, 0.73, QD_L(noise_tex, float2(q.x * 0.9 + q.y * 0.5, q.y * 11.0 - q.x * 3.0), max(ld, 1.0)).r);
	c = lerp(l.xxx, c, 0.5) * lerp(0.62, 1.12, mid) * lerp(0.62, 1.05, smoothstep(0.32, 0.6, run)); float dirt = smoothstep(0.45, 0.68, big * 0.55 + mid * 0.3 + fine * 0.15) * grime;
	c = lerp(c, float3(0.075, 0.058, 0.040) * lerp(0.6, 1.3, fine), dirt * 0.72); float metalish = step(0.4, metal), rst = metalish * smoothstep(0.50, 0.62, mid * 0.55 + fine * 0.2 + big * 0.25) * grime;
	c = lerp(c, lerp(float3(0.12, 0.045, 0.018), float3(0.33, 0.14, 0.05), fine) * lerp(0.6, 1.3, mid), rst); c = lerp(c, lerp(c * 1.5 + 0.03, float3(0.24, 0.23, 0.21), metalish), scr * 0.45 * (1.0 - rst) * grime);
	float dust = smoothstep(0.4, 0.95, N.y) * lerp(0.3, 0.8, smoothstep(0.35, 0.65, mid * 0.6 + fine * 0.4)) * grime * 0.8; c = lerp(c, float3(0.17, 0.152, 0.122), dust);
	Rough = lerp(lerp(lerp(rough, 0.86, dirt), 0.93, rst), 0.95, dust); Metal = metal * (1.0 - rst) * (1.0 - dust) * (1.0 - dirt * 0.7); nn += ((T * (fine - 0.5) + B * (mid - 0.5)) * 0.35) * grime * (1.0 - smoothstep(6.0, 14.0, dist));
}
Normal = normalize(nn).xzy; return c * lerp(1.0, 0.72, wetness * 0.6);