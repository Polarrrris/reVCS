"""Compile actual runtime HLSL variants via D3DCompile; no disc/GPU needed."""
import ctypes as C
import pathlib
import re
import sys
from ctypes import wintypes

ROOT = pathlib.Path(__file__).resolve().parents[1]
text = (ROOT / "src/rw/gs9_shaders.h").read_text()
sources = dict(re.findall(r'static const char \*(gs9VS|gs9PS) = R"\((.*?)\)";', text, re.S))
if set(sources) != {"gs9VS", "gs9PS"}:
    raise RuntimeError("Could not extract both runtime shaders")
compiler = C.WinDLL("d3dcompiler_47.dll")
compile_shader = compiler.D3DCompile
compile_shader.argtypes = [
    C.c_void_p, C.c_size_t, C.c_char_p, C.c_void_p, C.c_void_p,
    C.c_char_p, C.c_char_p, wintypes.UINT, wintypes.UINT,
    C.POINTER(C.c_void_p), C.POINTER(C.c_void_p),
]
compile_shader.restype = C.c_long
def blob_method(blob, index, restype):
    vtable = C.cast(blob, C.POINTER(C.POINTER(C.c_void_p))).contents
    return C.WINFUNCTYPE(restype, C.c_void_p)(vtable[index])
def release(blob):
    if blob:
        blob_method(blob, 2, wintypes.ULONG)(blob)
def blob_bytes(blob):
    if not blob:
        return b""
    ptr = blob_method(blob, 3, C.c_void_p)(blob)
    size = blob_method(blob, 4, C.c_size_t)(blob)
    return C.string_at(ptr, size)
def check(defines, shader, profile):
    src = ("".join("#define " + d + "\n" for d in defines) + sources[shader]).encode()
    code, errors = C.c_void_p(), C.c_void_p()
    hr = compile_shader(src, len(src), b"reVCS GS9", None, None, b"main", profile, 1 << 15, 0, C.byref(code), C.byref(errors))
    message = blob_bytes(errors).decode(errors="replace")
    try:
        if hr < 0:
            print(f"FAIL {profile.decode()} {defines}: {hr & 0xffffffff:08x}\n{message}", flush=True)
            return False
        return True
    finally:
        release(code)
        release(errors)
variants = [("COPY",), ("SCREEN",), ("SCREEN", "EXACT"), ("SCREEN", "SIMPLE", "FLAT")]
for how in range(8):
    variants.append(("SCREEN", "SIMPLE") + tuple(name for bit, name in [(1,"TEXTURED"),(2,"TEST"),(4,"DIRECT")] if how & bit))
# Representative stage combinations; full integer shader and simple variants.
for stage in [(),("COLOUR",),("LIGHTS",),("COLOUR","LIGHTS"),("SKIN","COLOUR","LIGHTS"),
              ("REFLECTION",),("FADE",),("PLAIN",),("PLAIN","WORLD","COLOUR"),("WATER",)]:
    variants.append(stage)
    for how in range(8):
        variants.append(stage + ("SIMPLE",) + tuple(name for bit,name in [(1,"TEXTURED"),(2,"TEST"),(4,"DIRECT")] if how & bit))
variants.extend([("SIMPLE","TEXTURED","DIRECT","SHINE","REFLECTION","LIGHTS"),
                 ("SIMPLE","DIRECT","SHINE","REFLECTION")])
failures = []
for v in variants:
    for shader, profile in [("gs9VS", b"vs_3_0"), ("gs9PS", b"ps_3_0")]:
        if not check(v, shader, profile):
            failures.append((v, profile))
print(f"{2*len(variants)-len(failures)} / {2*len(variants)} shader compilations passed")
sys.exit(bool(failures))
