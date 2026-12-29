"""Find the D3D library's entry points in this executable from The Beatles: Rock Band's map (the same XDK, 2.0.8276).

  python scripts/map_d3d.py

The library's objects are linked whole, so inside each one every function keeps its distance to the others: each entry
point is looked for at its Beatles address less a displacement that is the same for its neighbours. A candidate must be a
function's start and store or load the device fields its function does.
"""
import collections
import re
import sys

sys.argv = ["x", "--none"]
import ppc_find as p

# name: (address in The Beatles: Rock Band, what its instructions must have)
MAP = {
    "DrawIndexedVertices": (0x8266C3D8, []), "DrawVertices": (0x8266BFE8, []), "DrawVerticesUP": (0x8266BA88, [r"lwz r\d+,13444\(", r"stw r\d+,48\("]),
    "BeginVertices": (0x8266B5F0, [r"stw r\d+,13444\("]), "EndVertices*": (0x8266B5E0, [r"lwz r\d+,13444\(", r"stw r\d+,48\("]),
    "BeginIndexedVertices": (0x8266BAD0, [r"stw r\d+,13444\("]),
    "SetRenderTarget": (0x82669C18, [r"12448"]), "SetDepthStencilSurface": (0x82669F68, [r",12464\("]),
    "Clear": (0x8266B520, []), "ClearF": (0x8266B3F8, []), "Resolve": (0x82678D40, []),
    "BeginTiling": (0x82677D48, [r"12756"]), "EndTiling": (0x826780B8, []), "SetPredication": (0x82677BD8, [r"stw r\d+,12716\("]),
    "SetViewport": (0x82669AE8, []), "SetScissorRect": (0x826692B8, []),
    "SetVertexShader": (0x8266E6B0, [r",12704\("]), "SetPixelShader": (0x8266E4F0, [r",12700\("]),
    "SetVertexDeclaration": (0x8266E880, [r"stw r\d+,11824\("]), "SetStreamSource": (0x826693B0, []), "SetIndices": (0x826694D0, [r"12444"]),
    "SetTexture": (0x82676AF8, []), "SetVertexShaderConstantF": (0x8266E158, []), "SetPixelShaderConstantF": (0x8266E230, []),
    "VertexBufferLock": (0x826749B8, []), "VertexBufferUnlock": (0x826739C8, []), "IndexBufferLock": (0x82674A08, []),
    "IndexBufferUnlock": (0x82673A88, []), "TextureUnlock": (0x82674B88, []), "TextureLock": (0x82675D78, []), "CommonLock*": (0x826745F0, []),
    "CommonUnlock*": (0x826735B8, []), "LockRect*": (0x82675E50, []), "SurfaceLockRect*": (0x82676A68, []), "CubeLockRect*": (0x82675EE0, []),
    "FlushCpuRange": (0x8267BB58, []), "KickSegment": (0x8267B1D8, []), "NewSegment": (0x8267A710, []), "SetShaderGPRAllocation": (0x8266EA08, []),
    "QueryIssue": (0x826646A0, []), "QueryGetData": (0x82664928, []), "Swap": (0x82677058, []), "Synchronize*": (0x82677480, [r"li r4,0"]), "Present": (0x82677488, []),
    "GpuWaitCheck*": (0x826665D8, [r"cmplwi cr6,r11,5000"]), "WaitRecord*": (0x826664C8, []), "FenceWait*": (0x8267A3F8, []), "Wait1*": (0x82679CC0, []),
    "Wait2*": (0x82679D58, []), "Wait3*": (0x8267C410, []), "Wait4*": (0x8267BE20, []), "Worker*": (0x8267CF28, []), "SetRenderTargetThunk*": (0x8266A240, []),
    "ViewportStore*": (0x82669880, [r"12656"]),
}
starts = {int(n[-8:], 16): n for n in p.fn if re.fullmatch(r"sub_[0-9A-F]{8}", n)}
LOW, HIGH = 0x82496000, 0x824C4000


def fits(name, at):
    if at not in starts:
        return False
    text = "\n".join(i for _, i in p.fn[starts[at]])
    return all(re.search(r, text) for r in MAP[name][1])


votes = collections.Counter()
for name, (t, _) in MAP.items():
    for at in starts:
        if LOW <= at < HIGH and fits(name, at):
            votes[t - at] += 1
if __name__ == "__main__":
    print("displacements:", [(hex(d), n) for d, n in votes.most_common(12)])
    for name, (t, sig) in sorted(MAP.items(), key=lambda e: e[1][0]):
        c = sorted(((votes[t - at], at) for at in starts if LOW <= at < HIGH and fits(name, at)), reverse=True)[:3]
        out = [f"{at:08X}(d={t - at:X},{n},{len(p.fn[starts[at]])}i)" for n, at in c]
        print(f"{name:24} {t:08X} {'signature' if sig else '         '} -> {'  '.join(out)}")
