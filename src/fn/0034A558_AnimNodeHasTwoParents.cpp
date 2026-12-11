// D3FN 0034A558 AnimNodeHasTwoParents ret=r3,f1
// UAnimNode slot 0x178 (7 classes) (node): with more than one parent (0x5C, count 0x60), the global search tag at
// 01A185AC goes up by one and the parents are walked (each visited once, marked with the tag at 0xB0; only those with
// the top bit of 0x40): a parent counts when the node is among its children (24-byte entries at 0xB4, count 0xB8; the
// child at 8) and that child's weight (0xC) times the parent's weight (0x58) is above the constant at 0034A550. Returns
// 1 when two parents count, else 0. f1 is left as it came with one parent or none, else the constant at 0034A550.
#include "cpu/decomp.h"

template <class M> void d3_AnimNodeHasTwoParents(ppu_context* ctx)
{
    const uint32_t node = (uint32_t)ctx->gpr[3];
    ctx->gpr[3] = 0;
    if ((int32_t)M::r32(node + 0x60) <= 1) return;
    M::w32(0x01A185AC, M::r32(0x01A185AC) + 1);
    const float k0 = d3_rf<M>(0x0034A550);
    ctx->fpr[1] = (double)k0;
    int32_t count = 0;
    for (int32_t i = 0; i < (int32_t)M::r32(node + 0x60) && count < 2; i++) {
        const uint32_t p = M::r32(M::r32(node + 0x5C) + (uint32_t)i * 4u);
        const uint32_t tag = M::r32(0x01A185AC);
        if (M::r32(p + 0xB0) == tag) continue;
        M::w32(p + 0xB0, tag);
        if (!(M::r32(p + 0x40) >> 31)) continue;
        for (int32_t j = 0; j < (int32_t)M::r32(p + 0xB8); j++) {
            const uint32_t e = M::r32(p + 0xB4) + (uint32_t)j * 24u;
            if (M::r32(e + 8) != node) continue;
            const float w = d3_rf<M>(e + 0xC) * d3_rf<M>(p + 0x58);
            if (!(w < k0 || w == k0)) count++;
            break;
        }
    }
    ctx->gpr[3] = count >= 2 ? 1 : 0;
}
template void d3_AnimNodeHasTwoParents<MemDirect>(ppu_context*);
template void d3_AnimNodeHasTwoParents<MemOverlay>(ppu_context*);
