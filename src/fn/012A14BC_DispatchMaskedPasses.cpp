// D3FN 012A14BC DispatchMaskedPasses ret=r3 depth=2 state=wip
// (set, a, masks) (3 callers, render thread): for each index of the set's list (0, count 4), its 100-byte entry (at
// 0xC) with a zeroed word in the frame at 0x70; each of the entry's tests ({ word index, mask } at 0, count 0x10)
// whose word of the masks (their 0x10, or the masks themselves when 0) has a bit of the mask calls 012A0D58 (set, a,
// the entry's 20-byte item (0xC), the entry, the frame word). Returns 1 when anything was called, else 0.
// D3ALSO 012A0D58
#include "cpu/decomp.h"

template <class M> void d3_DispatchMaskedPasses(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3], a = (uint32_t)ctx->gpr[4], m = (uint32_t)ctx->gpr[5];
    const uint64_t sp = ctx->gpr[1];
    const uint32_t w = (uint32_t)(sp - 0xD0) + 0x70;
    uint64_t r = 0;
    for (uint32_t i = 0; (int32_t)i < (int32_t)M::r32(s + 4); i++) {
        const uint32_t e = M::r32(s + 0xC) + M::r32(M::r32(s) + i * 4u) * 100u;
        M::w32(w, 0);
        const uint32_t tests = M::r32(e);
        const int32_t n = (int32_t)M::r32(e + 0x10);
        for (int32_t j = 0; j < n; j++) {
            const uint32_t b = M::r32(m + 0x10), base = b ? b : m, t = tests + (uint32_t)j * 8u;
            if (!(M::r32(base + (M::r32(t) << 2)) & M::r32(t + 4))) continue;
            ctx->gpr[1] = sp - 0xD0;
            ctx->gpr[3] = s;
            ctx->gpr[4] = a;
            ctx->gpr[5] = M::r32(e + 0xC) + (uint32_t)j * 20u;
            ctx->gpr[6] = e;
            ctx->gpr[7] = w;
            D3_CALL(M, ctx, 012A0D58);
            ctx->gpr[1] = sp;
            r = 1;
        }
    }
    ctx->gpr[3] = r;
}
template void d3_DispatchMaskedPasses<MemDirect>(ppu_context*);
template void d3_DispatchMaskedPasses<MemOverlay>(ppu_context*);
