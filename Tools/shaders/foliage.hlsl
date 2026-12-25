float2 uv = UV; float4 t = Texture2DSampleBias(albedo_tex, albedo_texSampler, uv, -0.5); float v = QD_L(noise_tex, wp.xz * 0.04, 1.0).r;
if (ground > 0.5) { float2 g = float2(uv.x * 2.0 - 0.5, 1.0 - uv.y * 2.0); t.a *= 1.0 - smoothstep(-0.03, 0.03, abs(g.x) - 0.09 - g.y * 1.7 + 0.05 * sin(g.x * 70.0)); t.rgb *= lerp(0.45, 1.0, smoothstep(0.0, 0.35, g.y)); }
float3 c = t.rgb * qd_lin(COL.rgb); float l = dot(c, float3(0.3, 0.6, 0.1)); c = lerp(c, l * float3(1.15, 1.0, 0.55), 0.55 + v * 0.35) * lerp(0.6, 0.98, v);
Mask = t.a; Sub = c * float3(0.9, 1.0, 0.4); Emit = c * float3(0.95, 1.0, 0.75) * 0.16 * daylight * (1.0 - ground * 0.6);
Normal = normalize(lerp(N, float3(0, 1, 0), ground * 0.7)).xzy; return c;
