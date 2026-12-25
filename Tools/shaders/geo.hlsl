float3 wp = WSDemote(GetWorldPosition(Parameters)).xzy * 0.01, cam = WSDemote(GetWorldCameraOrigin(Parameters)).xzy * 0.01;
float3 N = normalize(Parameters.TangentToWorld[2]).xzy, T = Parameters.TangentToWorld[0].xzy, B = Parameters.TangentToWorld[1].xzy; // B смотрит туда, куда растёт V
bool ortho = ResolvedView.ViewToClip[3][3] > 0.5;
float3 fwd = ResolvedView.ViewForward.xzy, eye = cam - wp; float dist = ortho ? 40.0 : length(eye); float3 V = ortho ? -fwd : eye / max(dist, 1e-3);
float px = 2.0 / (ResolvedView.ViewToClip[0][0] * ResolvedView.ViewSizeAndInvSize.x) * (ortho ? 0.01 : max(dot(-eye, fwd), 0.02)) * ResolvedView.MaterialTextureDerivativeMultiply;
float3 dPx, dPy; qd_foot(wp - cam, -V, N, ResolvedView.ViewRight.xzy, ResolvedView.ViewUp.xzy, px, dPx, dPy);
float daylight = world0.w, wetness = world1.x, relief = ortho ? 0.0 : world1.y; float3 sun_dir = world0.xyz;
float3 a = abs(N); float2 gx = qd_plane(a, dPx), gy = qd_plane(a, dPy);
