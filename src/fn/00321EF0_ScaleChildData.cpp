// D3FN 00321EF0 ScaleChildData ret=r3 unused=f1 depth=2
// (owner) (2 callers): for each 28-byte entry of the owner's node (0x230: entries 0x68, count 0x6C, both read each
// time): with the entry's top bit of 0x14, 00321C88 (owner, entry, entry + 4); otherwise the entry's 64-bit key (4) is
// looked up in the owner's second map (48-byte elements at 0x1AC { key, data 8, next 0x28 }, heads 0x1E0 or inline
// 0x1DC, size 0x1E4; the hash is the key's high word) and that data's floats at 8, 0xC and 0x18 are scaled by the
// entry's at 0xC, 0x10 and 0x18 (the entry read again for each; PPC NaN steps).
// r3 is left as the original leaves it: the owner with no node, else the count as read by the loop's last test.
// D3ALSO 00321C88
#include "d3/ppc_fp.h"

template <class M> void d3_ScaleChildData(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint32_t node = M::r32(s + 0x230);
    if (!node) return;
    const uint64_t entry = ctx->gpr[1];
    uint32_t n = 0;
    for (int32_t i = 0; i < (int32_t)(n = M::r32(node + 0x6C)); i++) {
        const uint32_t off = (uint32_t)i * 28u;
        const uint32_t e = M::r32(node + 0x68) + off;
        if (M::r32(e + 0x14) >> 31) {
            ctx->gpr[1] = entry - 0xA0;
            ctx->gpr[3] = s;
            ctx->gpr[4] = e;
            ctx->gpr[5] = e + 4;
            D3_CALL(M, ctx, 00321C88);
            ctx->gpr[1] = entry;
            continue;
        }
        const uint32_t size = M::r32(s + 0x1E4);
        if (!size) continue;
        const uint64_t key = M::r64(e + 4);
        uint32_t heads = M::r32(s + 0x1E0);
        if (!heads) heads = s + 0x1DC;
        uint32_t found = 0xFFFFFFFFu;
        for (uint32_t k = M::r32(heads + (((uint32_t)(key >> 32) & (size - 1)) << 2)); k != 0xFFFFFFFFu;) {
            const uint32_t el = M::r32(s + 0x1AC) + k * 48u;
            if (M::r64(el) == M::r64(e + 4)) {
                found = k;
                break;
            }
            k = M::r32(el + 0x28);
        }
        if (found == 0xFFFFFFFFu) continue;
        const uint64_t d64 = (uint64_t)M::r32(s + 0x1AC) + (uint64_t)found * 48u;
        if (!(uint32_t)d64 || !(uint32_t)(d64 + 8)) continue;
        const uint32_t d = (uint32_t)d64;
        const float a = d3_rf<M>(d + 8), b = d3_rf<M>(d + 0xC), c = d3_rf<M>(d + 0x18);
        d3_wf<M>(d + 8, fp::Ppc::mul(a, d3_rf<M>(M::r32(node + 0x68) + off + 0xC)));
        d3_wf<M>(d + 0xC, fp::Ppc::mul(b, d3_rf<M>(M::r32(node + 0x68) + off + 0x10)));
        d3_wf<M>(d + 0x18, fp::Ppc::mul(c, d3_rf<M>(M::r32(node + 0x68) + off + 0x18)));
    }
    ctx->gpr[3] = n;
}
template void d3_ScaleChildData<MemDirect>(ppu_context*);
template void d3_ScaleChildData<MemOverlay>(ppu_context*);
