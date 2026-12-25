float3 w = WSDemote(GetWorldPosition(Parameters)).xzy * 0.01, o = origin.xzy * 0.01;
float h = lerp(1.0, saturate(w.y - o.y), ground), g = noise_tex.SampleLevel(noise_texSampler, o.xz * 0.02 + tm * float2(0.035, 0.02), 0.0).r;
float3 off = float3(sin(tm * 1.9 + o.x + w.y * 1.7), 0.35 * sin(tm * 2.6 + o.z), cos(tm * 1.5 + o.z + w.x)) * sway * (0.3 + g * 1.6) * h;
float3 away = o - player.xyz; float nearK = ground * (1.0 - smoothstep(0.2, 1.1, length(away)));
off += normalize(float3(away.x, 0.0, away.z) + 0.001) * nearK * 0.35 * h - float3(0.0, nearK * 0.2 * h, 0.0); return off.xzy * 100.0;
