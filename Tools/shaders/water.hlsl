float tm = ResolvedView.GameTime, n = QD_G(noise_tex, wp.xz * 0.16, 0.16).r * 0.65 + QD_G(noise_tex, wp.xz * 0.6, 0.6).r * 0.35, d = length(UV - 0.5) * 2.0, k = 1.0 - d + (n - 0.5) * 1.1, wa = smoothstep(0.24, 0.32, k);
Rough = lerp(0.55, 0.05, wa); Alpha = (smoothstep(0.08, 0.26, k) * 0.45 + wa * 0.42) * (1.0 - smoothstep(0.85, 1.0, d));
float2 r = float2(QD_L(noise_tex, wp.xz * 0.35 + tm * 0.01, 1.0).r, QD_L(noise_tex, wp.zx * 0.35 - tm * 0.013, 1.0).r) - 0.5; Normal = normalize(float3(r.x * 0.05, 1.0, r.y * 0.05)).xzy; return float3(0.02, 0.026, 0.024);
