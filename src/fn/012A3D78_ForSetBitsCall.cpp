// D3FN 012A3D78 ForSetBitsCall ret=r3 depth=2 state=wip
// (a, b, mask) (3 callers): for each index in a's list (words at 0, count 4 read each time), its 96-byte group in a's
// table at 0xC: a word in the frame at 0x70 is set to 0, then for each of the group's entries (count 0x10; 8-byte
// { bit index, bit mask } pairs at 0, the entries themselves 96 bytes each at 0xC) whose bit is set in the mask's
// words (0x10, or inline at the mask itself), 012A3B5C (a, b, the entry, the group, &word) is called. Returns 1 when
// a call was made, else 0.
// D3ALSO 012A3B5C
#include "cpu/decomp.h"

template <class M> void d3_ForSetBitsCall(ppu_context* ctx)
{
    const uint32_t a = (uint32_t)ctx->gpr[3], b = (uint32_t)ctx->gpr[4], mask = (uint32_t)ctx->gpr[5];
    const uint64_t entry = ctx->gpr[1];
    const uint32_t sp = (uint32_t)(entry - 0xD0);
    uint64_t ret = 0;
    for (int32_t i = 0; i < (int32_t)M::r32(a + 4); i++) {
        const uint32_t g = M::r32(a + 0xC) + M::r32(M::r32(a) + (uint32_t)i * 4u) * 96u;
        M::w32(sp + 0x70, 0);
        uint32_t pair = M::r32(g);
        const int32_t n = (int32_t)M::r32(g + 0x10);
        for (int32_t j = 0; j < n; j++, pair += 8) {
            uint32_t bits = M::r32(mask + 0x10);
            if (!bits) bits = mask;
            if (!(M::r32(bits + (M::r32(pair) << 2)) & M::r32(pair + 4))) continue;
            ctx->gpr[1] = sp;
            ctx->gpr[3] = a;
            ctx->gpr[4] = b;
            ctx->gpr[5] = M::r32(g + 0xC) + (uint32_t)j * 96u;
            ctx->gpr[6] = g;
            ctx->gpr[7] = (uint64_t)sp + 0x70;
            D3_CALL(M, ctx, 012A3B5C);
            ctx->gpr[1] = entry;
            ret = 1;
        }
    }
    ctx->gpr[3] = ret;
}
template void d3_ForSetBitsCall<MemDirect>(ppu_context*);
template void d3_ForSetBitsCall<MemOverlay>(ppu_context*);
