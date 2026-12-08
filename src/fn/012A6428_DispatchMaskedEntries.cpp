// D3FN 012A6428 DispatchMaskedEntries ret=r3 depth=2 state=wip
// (list, arg, mask bits) (2 callers): for each index of the list (0, count 4) its 96-byte record (0xC + index * 96);
// for each of the record's pairs (0, count 0x10; { word, mask }) whose word of the bits (0x10 or inline at 0) shares a
// bit with the mask: 012A5CC4 (list, arg, the record's 0xC + j * 24, record, a frame word cleared per record). 1 when
// anything was called, else 0.
// D3ALSO 012A5CC4
#include "cpu/decomp.h"

template <class M> void d3_DispatchMaskedEntries(ppu_context* ctx)
{
    const uint32_t l = (uint32_t)ctx->gpr[3], arg = (uint32_t)ctx->gpr[4], bits = (uint32_t)ctx->gpr[5];
    const uint64_t sp = ctx->gpr[1];
    const uint32_t fr = (uint32_t)(sp - 0xD0);
    uint32_t any = 0;
    for (int32_t i = 0; i < (int32_t)M::r32(l + 4); i++) {
        const uint32_t rec = M::r32(l + 0xC) + M::r32(M::r32(l) + (uint32_t)i * 4u) * 96u;
        M::w32(fr + 0x70, 0);
        uint32_t pr = M::r32(rec);
        const int32_t n = (int32_t)M::r32(rec + 0x10);
        for (int32_t j = 0; j < n; j++, pr += 8) {
            const uint32_t b = M::r32(bits + 0x10);
            if (!(M::r32((b ? b : bits) + (M::r32(pr) << 2)) & M::r32(pr + 4))) continue;
            ctx->gpr[1] = fr;
            ctx->gpr[3] = l;
            ctx->gpr[4] = arg;
            ctx->gpr[5] = M::r32(rec + 0xC) + (uint32_t)j * 24u;
            ctx->gpr[6] = rec;
            ctx->gpr[7] = fr + 0x70;
            D3_CALL(M, ctx, 012A5CC4);
            ctx->gpr[1] = sp;
            any = 1;
        }
    }
    ctx->gpr[3] = any;
}
template void d3_DispatchMaskedEntries<MemDirect>(ppu_context*);
template void d3_DispatchMaskedEntries<MemOverlay>(ppu_context*);
