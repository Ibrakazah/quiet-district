float3 d = -Parameters.CameraVector.xzy, L = world0.xyz; float y = max(d.y, 0.0), night = world1.z, day = world0.w, s = max(dot(d, L), 0.0), tm = ResolvedView.GameTime, cover = glow.w, energy = sunc.w;
float3 c = lerp(horizon.rgb, top.rgb, 1.0 - pow(1.0 - y, 3.0)); c += glow.rgb * (pow(s, 6.0) * 0.35 + pow(s, 60.0) * 0.6);
if (energy > 0.01) c += sunc.rgb * energy * smoothstep(0.99955, 0.9998, s) * 6.0;
float stars = horizon.w; if (stars > 0.01) { float3 q = frac(floor(d * 260.0) * 0.3183 + 0.1) * 17.0; float v = frac(q.x * q.y * q.z * (q.x + q.y + q.z)); c += float3(0.8, 0.9, 1.0) * step(0.9975, v) * stars * y * 1.2; }
if (d.y > 0.015) {
	float2 uv = d.xz / (d.y + 0.12) * 0.11 + tm * 0.0012, ux = ddx(uv), uy = ddy(uv); float n = noise_tex.SampleGrad(noise_texSampler, uv, ux, uy).r * 0.65 + noise_tex.SampleGrad(noise_texSampler, uv * 3.1 + 0.3, ux * 3.1, uy * 3.1).r * 0.35;
	float k = smoothstep(1.0 - cover, 1.25 - cover, n + 0.18) * smoothstep(0.015, 0.16, d.y), thick = noise_tex.SampleGrad(noise_texSampler, uv + L.xz * 0.02, ux, uy).r;
	c = lerp(c, lerp(cloud_lit.rgb + glow.rgb * pow(s, 3.0) * 0.6, cloud_dark.rgb, smoothstep(0.35, 0.75, thick)), k * 0.88);
}
float2 huv = d.xz / (abs(d.y) + 0.2) * 0.2; c += float3(0.5, 0.6, 0.85) * cloud_lit.w * (0.35 + 0.9 * noise_tex.SampleGrad(noise_texSampler, huv, ddx(huv), ddy(huv)).r) * smoothstep(-0.05, 0.2, d.y) + float3(0.030, 0.034, 0.046) * top.w * exp(-y * 4.5);
if (d.y < 0.0) c = lerp(c, horizon.rgb * float3(0.16, 0.14, 0.11), smoothstep(0.0, 0.06, -d.y)); return c;
