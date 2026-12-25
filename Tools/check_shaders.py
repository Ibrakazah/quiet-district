"""Проверка кода материалов тем же разборщиком HLSL, что внутри Unreal. Запуск: python3 check_shaders.py"""
import ctypes as C, uuid
from matdefs import *
lib = C.CDLL('/Users/Shared/Epic Games/UE_5.9/Engine/Binaries/ThirdParty/ShaderConductor/Mac/libdxcompiler.dylib')
def G(s): return (C.c_ubyte * 16)(*uuid.UUID(s).bytes_le)
def call(o, i, res, types, *a): vt = C.cast(o, C.POINTER(C.POINTER(C.c_void_p)))[0]; return C.CFUNCTYPE(res, C.c_void_p, *types)(vt[i])(o, *a)
class Buf(C.Structure): _fields_ = [('p', C.c_void_p), ('n', C.c_size_t), ('e', C.c_uint)]
comp = C.c_void_p(); assert lib.DxcCreateInstance(G('73e22d93-e6ce-47f3-b5bf-f0664f39c1b0'), G('228B4687-5A6A-4730-900C-9702B2203F54'), C.byref(comp)) == 0
def compile(src, prof='ps_6_6'):
    b = src.encode(); buf = Buf(C.cast(C.c_char_p(b), C.c_void_p), len(b), 65001); args = ['-E', 'main', '-T', prof, '-HV', '2021', '-no-warnings']; arr = (C.c_wchar_p * len(args))(*args); r = C.c_void_p()
    hr = call(comp, 3, C.c_int, [C.c_void_p, C.c_void_p, C.c_uint, C.c_void_p, C.c_void_p, C.c_void_p], C.addressof(buf), C.cast(arr, C.c_void_p), len(args), None, C.cast(G('58346CDA-DDE7-4497-9461-6F87AF5E0659'), C.c_void_p), C.addressof(r)); assert hr == 0, hr
    st = C.c_int(); call(r, 3, C.c_int, [C.c_void_p], C.addressof(st)); e = C.c_void_p(); call(r, 5, C.c_int, [C.c_void_p], C.addressof(e)); t = ''
    if e.value: t = C.string_at(call(e, 3, C.c_void_p, []), call(e, 4, C.c_size_t, [])).decode(errors='replace')
    return st.value, t
STUB = '''#define BRANCH [branch]
#define LOOP [loop]
#define WSDemote(x) (x)
#define Texture2DSample(t,s,u) t.Sample(s,u)
#define Texture2DSampleBias(t,s,u,b) t.SampleBias(s,u,b)
struct FP { float3x3 TangentToWorld; float3 wp, cam, CameraVector; };
struct FV { float4x4 ViewToClip; float3 ViewForward, ViewRight, ViewUp; float4 ViewSizeAndInvSize; float MaterialTextureDerivativeMultiply, GameTime; };
cbuffer X { FV ResolvedView; FP PP; }
float3 GetWorldPosition(FP p) { return p.wp; } float3 GetWorldCameraOrigin(FP p) { return p.cam; }
'''
def wrap(ins, outs, code):
    ty = {S: 'float', V: 'float3', 'mpc': 'float4', 'uv': 'float2', 'vcol': 'float4', 'origin': 'float3', 'time': 'float', 'skinpos': 'float3', 'texsample': 'float3'}; par, glob, arg = ['FP Parameters'], '', ['PP']
    for n, k in ins:
        if k == T: glob += f'Texture2D g_{n}; SamplerState s_{n};\n'; par += [f'Texture2D {n}', f'SamplerState {n}Sampler']; arg += [f'g_{n}', f's_{n}']
        else: glob += f'cbuffer c_{n} {{ {ty[k]} g_{n}; }}\n'; par.append(f'{ty[k]} {n}'); arg.append(f'g_{n}')
    decl = ''
    for n, k in outs: t = 'float' if k == 1 else f'float{k}'; par.append(f'inout {t} {n}'); decl += f'{t} o_{n} = 0; '; arg.append(f'o_{n}')
    return STUB + read('pre') + glob + f'float3 F({", ".join(par)}) {{\n{code}\n}}\nfloat4 main() : SV_Target {{ {decl} float3 c = F({", ".join(arg)}); return float4(c' + ''.join(f' + o_{n}' for n, k in outs) + ', 1); }'
bad = 0
for m, d in MATS.items():
    for tag, src in [('цвет', wrap(d['ins'], d['outs'], body(m)))] + ([('ветер', wrap(d['wpo'], [], read('sway')))] if 'wpo' in d else []):
        ok, t = compile(src); print(m, tag, 'ошибка' if ok else 'разобран'); bad += ok != 0
        if ok: print(t[:1500])
print('ИТОГ:', 'есть ошибки' if bad else 'все шейдеры разбираются')
