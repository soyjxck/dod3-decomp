// D3FN 0070E26C MeshMaterialProxies ret=r3 depth=2
// vt_016D0328 slot 0x20 (scene proxy, -, -, -, frame) (render thread): with flag 0x40000000 of 0x4 and a frame not yet
// done (0x148), and no 0xEC: for each element of the mesh's LOD (0x14C -> 0x3C -> 0: count 0xE8, 64-byte sections at
// 0xE4) two 172-byte entries, from the arrays at 0x170 and 0x17C (counts 0x174/0x180, max 0x178/0x184; a missing one
// added: slack through 00010390, APP_REALLOC, then 0x8 and 0x30 -1, 0x4..0x58 0 and vtable 016D0278), get at 0x58 the
// render proxies of the element's material (0x150, count 0x154; else the section's at 0): slot 0x174 (material, 0, 0)
// and, unless 019BD6DC is set (then the same), (material, 1, 0). Then 0x148 = the frame.
// r3 is left as the original leaves it: 0 without the flag, else the word read last (0x148, 0xEC or the count).
// D3ALSO 00010390 0001028C
#include "cpu/decomp.h"

template <class M> void d3_MeshMaterialProxies(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3], frame = (uint32_t)ctx->gpr[7];
    if (!(M::r32(p + 4) >> 30 & 1)) {
        ctx->gpr[3] = 0;
        return;
    }
    const uint32_t done = M::r32(p + 0x148);
    if (done == frame) {
        ctx->gpr[3] = done;
        return;
    }
    if (const uint32_t ec = M::r32(p + 0xEC)) {
        M::w32(p + 0x148, frame);
        ctx->gpr[3] = ec;
        return;
    }
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0xD0;
    const uint32_t lod = M::r32(M::r32(M::r32(p + 0x14C) + 0x3C));
    const auto entry = [&](uint32_t arr, uint32_t i) -> uint32_t {   // arr: data, count 4, max 8
        const uint32_t n = M::r32(arr + 4);
        if ((int32_t)i < (int32_t)n) return M::r32(arr) + i * 172u;
        const uint32_t max = M::r32(arr + 8);
        M::w32(arr + 4, n + 1);
        if ((int32_t)(n + 1) > (int32_t)max) {
            ctx->gpr[3] = (uint64_t)(int64_t)(int32_t)(n + 1);
            ctx->gpr[4] = (uint64_t)(int64_t)(int32_t)max;
            ctx->gpr[5] = 172;
            D3_CALL(M, ctx, 00010390);
            const uint32_t nm = (uint32_t)ctx->gpr[3], d = M::r32(arr);
            M::w32(arr + 8, nm);
            if (d | nm) {
                ctx->gpr[3] = d;
                ctx->gpr[4] = nm * 172u;
                ctx->gpr[5] = 8;
                D3_CALL(M, ctx, 0001028C);
                M::w32(arr, (uint32_t)ctx->gpr[3]);
            }
        }
        const uint32_t e = M::r32(arr) + n * 172u;
        if (!e) return 0;
        M::w32(e + 8, 0xFFFFFFFFu);
        for (uint32_t k = 0xC; k < 0x30; k += 4) M::w32(e + k, 0);
        M::w32(e + 0x30, 0xFFFFFFFFu);
        for (uint32_t k = 0x34; k < 0x58; k += 4) M::w32(e + k, 0);
        M::w32(e, 0x016D0278);
        M::w32(e + 0x58, 0);
        M::w32(e + 4, 0);
        return e;
    };
    const auto proxy = [&](uint32_t mat, uint32_t sel) -> uint32_t {
        const uint32_t code = M::r32(M::r32(M::r32(mat) + 0x174));
        ctx->gpr[3] = mat;
        ctx->gpr[4] = sel;
        ctx->gpr[5] = 0;
        ctx->gpr[6] = code;
        d3_icall<M>(ctx, code);
        return (uint32_t)ctx->gpr[3];
    };
    uint32_t count = 0;
    for (uint32_t i = 0; (int32_t)i < (int32_t)(count = M::r32(lod + 0xE8)); i++) {
        const uint32_t a = entry(p + 0x170, i), b = entry(p + 0x17C, i);
        M::w32(a + 0x58, 0);
        M::w32(b + 0x58, 0);
        if ((int32_t)i < (int32_t)M::r32(p + 0x154)) {
            const uint32_t at = M::r32(p + 0x150) + i * 4u;
            if (const uint32_t mat = M::r32(at)) {
                const uint32_t r = proxy(mat, 0);
                M::w32(a + 0x58, r);
                M::w32(b + 0x58, M::r32(0x019BD6DC) ? r : proxy(M::r32(at), 1));
            }
        }
        if (M::r32(a + 0x58)) continue;
        const uint32_t mat = M::r32(M::r32(lod + 0xE4) + i * 64u);
        const uint32_t r = mat ? proxy(mat, 0) : 0;
        M::w32(a + 0x58, r);
        M::w32(b + 0x58, M::r32(0x019BD6DC) ? r : (mat ? proxy(mat, 1) : 0));
    }
    ctx->gpr[1] = sp;
    M::w32(p + 0x148, frame);
    ctx->gpr[3] = count;
}
template void d3_MeshMaterialProxies<MemDirect>(ppu_context*);
template void d3_MeshMaterialProxies<MemOverlay>(ppu_context*);
