#!/usr/bin/env python3
"""Exercise the actual librw clearCamera body with a recording D3D9 device.
No game disc, Windows SDK, GPU or driver is required."""
from pathlib import Path
import os
import re
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
source = (root / "vendor/librw/src/d3d/d3ddevice.cpp").read_text()
match = re.search(r"static void\s+clearCamera\(Camera \*cam, RGBA \*col, uint32 mode\)\s*\{.*?^\}", source, re.S | re.M)
assert match, "clearCamera not found"
harness = r"""
#include <cassert>
#include <cstdint>
using DWORD = uint32_t;
using uint32 = uint32_t;
using D3DCOLOR = uint32_t;
#define nil nullptr
#define D3DCLEAR_TARGET 1
#define D3DCLEAR_ZBUFFER 2
#define D3DCLEAR_STENCIL 4
#define D3DCOLOR_RGBA(r,g,b,a) ((uint32(a)<<24)|(uint32(r)<<16)|(uint32(g)<<8)|uint32(b))
struct RGBA { unsigned char red, green, blue, alpha; };
struct Camera {
    enum { CLEARIMAGE=1, CLEARZ=2, CLEARSTENCIL=4 };
    int *frameBuffer;
};
static int targetCalls, viewportCalls;
static void setRenderSurfaces(Camera *cam) { assert(cam); ++targetCalls; }
static void setViewport(int *fb) { assert(fb); ++viewportCalls; }
struct Device {
    unsigned calls=0, flags=0, colour=0;
    void Clear(unsigned count, void *rect, DWORD f, D3DCOLOR c, float z, DWORD s) {
        assert(count==0 && !rect && z==1.0f && s==0);
        ++calls; flags=f; colour=c;
    }
} device;
static Device *d3ddevice=&device;
""" + match.group(0) + r"""
int main() {
    int fb=0;
    Camera camera{&fb};
    RGBA colour{0x12,0x34,0x56,0x78};
    // Reproduce picture 20 from the reported Windows crash.
    clearCamera(&camera,nullptr,Camera::CLEARZ);
    assert(device.calls==1 && device.flags==2 && device.colour==0);
    clearCamera(&camera,nullptr,Camera::CLEARSTENCIL);
    assert(device.calls==2 && device.flags==4 && device.colour==0);
    clearCamera(&camera,nullptr,Camera::CLEARZ|Camera::CLEARSTENCIL);
    assert(device.calls==3 && device.flags==6 && device.colour==0);
    clearCamera(&camera,&colour,Camera::CLEARIMAGE|Camera::CLEARZ);
    assert(device.calls==4 && device.flags==3 && device.colour==0x78123456);
    clearCamera(&camera,&colour,Camera::CLEARIMAGE);
    assert(device.calls==5 && device.flags==1 && device.colour==0x78123456);
    clearCamera(&camera,&colour,Camera::CLEARZ);
    assert(device.calls==6 && device.flags==2 && device.colour==0);
    clearCamera(&camera,nullptr,Camera::CLEARIMAGE);
    assert(device.calls==7 && device.flags==1 && device.colour==0);
    clearCamera(&camera,nullptr,0);
    assert(device.calls==7 && targetCalls==7 && viewportCalls==7);
}
"""
with tempfile.TemporaryDirectory() as tmp:
    cpp = Path(tmp) / "clear.cpp"
    exe = Path(tmp) / "clear"
    cpp.write_text(harness)
    subprocess.run([os.environ.get("CXX", "c++"), "-std=c++17", "-Wall", "-Wextra", "-Werror", str(cpp), "-o", str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
print("8/8 D3D9 camera clear cases passed (including null-colour depth clear).")
