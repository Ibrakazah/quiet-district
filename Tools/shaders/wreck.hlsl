float3 pw = pow(a, 4.0); pw /= pw.x + pw.y + pw.z; float ld = clamp(log2(dist * 0.25), 0.0, 6.0);
#define QD_TRI(s) (QD_L(noise_tex, wp.zy * s, max(ld + log2(s), 0.0)).r * pw.x + QD_L(noise_tex, wp.xz * s, max(ld + log2(s), 0.0)).r * pw.y + QD_L(noise_tex, wp.xy * s, max(ld + log2(s), 0.0)).r * pw.z)
float big = QD_TRI(0.35), mid = QD_TRI(1.6), fine = QD_TRI(7.0); float3 c = base * paint; float l = dot(c, float3(0.3, 0.6, 0.1)); c = lerp(float3(l, l, l), c, 0.55) * lerp(0.66, 0.96, mid);
if (rust > 0.9) { // настоящая облезлая краска, спроецированная с трёх сторон
	float cl = clamp(log2(max(dist, 0.3) * 0.9), 0.0, 8.0); float3 cp = QD_L(coat_tex, wp.zy * float2(0.85, -0.85), cl).rgb * pw.x + QD_L(coat_tex, wp.xz * 0.85, cl).rgb * pw.y + QD_L(coat_tex, wp.xy * float2(0.85, -0.85), cl).rgb * pw.z;
	float bare = smoothstep(0.10, 0.28, cp.r - cp.b); c = lerp(c * pow(cp / float3(0.60, 0.585, 0.54), 1.6), cp * 0.6, bare);
}
float r = smoothstep(0.56, 0.72, big * 0.62 + mid * 0.2 + fine * 0.18 + (1.0 - smoothstep(0.05, 0.75, wp.y)) * 0.16) * rust; float3 rc = lerp(float3(0.16, 0.055, 0.02), float3(0.36, 0.15, 0.05), fine) * lerp(0.6, 1.3, mid);
float dust = smoothstep(0.35, 0.95, N.y) * lerp(0.35, 0.75, smoothstep(0.3, 0.75, mid * 0.5 + fine * 0.5)) * 0.8; float3 dc = lerp(float3(0.17, 0.15, 0.12), float3(0.1, 0.12, 0.045), smoothstep(0.45, 0.6, big));
c = lerp(lerp(c, rc, r), dc, dust); Rough = lerp(lerp(rough, 0.92, r), 0.95, dust); Metal = metal * (1.0 - r) * (1.0 - dust); return c;
