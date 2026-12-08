// D3FN 0060BBC4 TrackPrimitive ret=none depth=2 state=wip
// (proxy, -, removing) (3 callers): for a proxy whose primitive (4) and scene info (8) are set and whose primitive has
// bit 26 of 0x74: when adding, the proxy is appended to the global array at 01A2242C (TArray growth as the engine
// does it: CalculateSlack 00010390 (count, max, 4) and appRealloc (data, max * 4, 8)); when removing, the 96-byte
// entry of the scene info's index (0xD0) in the table at 01A22414 (count 01A22418) gets 1 at 0x54, and every slot of
// the global array holding the proxy is cleared.
// D3ALSO 00010390 0001028C
#include "cpu/decomp.h"

template <class M> void d3_TrackPrimitive(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3], removing = (uint32_t)ctx->gpr[5];
    const uint32_t a = M::r32(p + 4), b = M::r32(p + 8);
    const uint64_t entry = ctx->gpr[1];
    if (a && b && (M::r32(a + 0x74) >> 26 & 1)) {
        if (!removing) {
            uint32_t data = M::r32(0x01A2242C);
            const uint32_t n = M::r32(0x01A22430), max = M::r32(0x01A22434);
            M::w32(0x01A22430, n + 1);
            if ((int32_t)(n + 1) > (int32_t)max) {
                ctx->gpr[1] = entry - 0x90;
                ctx->gpr[3] = (uint64_t)(int64_t)(int32_t)(n + 1);
                ctx->gpr[4] = (uint64_t)(int64_t)(int32_t)max;
                ctx->gpr[5] = 4;
                D3_CALL(M, ctx, 00010390);
                const uint32_t nmax = (uint32_t)ctx->gpr[3];
                data = M::r32(0x01A2242C);
                M::w32(0x01A22434, nmax);
                if (data | nmax) {
                    ctx->gpr[3] = data;
                    ctx->gpr[4] = nmax << 2;
                    ctx->gpr[5] = 8;
                    D3_CALL(M, ctx, 0001028C);
                    data = (uint32_t)ctx->gpr[3];
                    M::w32(0x01A2242C, data);
                }
                ctx->gpr[1] = entry;
            }
            const uint32_t slot = data + (n << 2);
            if (slot) M::w32(slot, p);
        } else {
            const int32_t idx = (int32_t)M::r32(b + 0xD0);
            if (idx >= 0 && idx < (int32_t)M::r32(0x01A22418)) M::w32(M::r32(0x01A22414) + (uint32_t)idx * 96u + 0x54, 1);
        }
    }
    if (!removing) return;
    for (int32_t i = 0; i < (int32_t)M::r32(0x01A22430); i++) {
        const uint32_t slot = M::r32(0x01A2242C) + (uint32_t)i * 4u;
        if (M::r32(slot) == p) M::w32(slot, 0);
    }
}
template void d3_TrackPrimitive<MemDirect>(ppu_context*);
template void d3_TrackPrimitive<MemOverlay>(ppu_context*);
