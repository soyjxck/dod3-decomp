// D3FN 00EC21DC ClearRecord ret=none state=wip
// (record) (35 callers): the words at 0, 4, 8, 0x1C, 0x24, 0x20, 0x28, 0x2C, 0x34 and 0x38 set to 0.
#include "cpu/decomp.h"

template <class M> void d3_ClearRecord(ppu_context* ctx)
{
    const uint32_t r = (uint32_t)ctx->gpr[3];
    static const uint32_t kWords[] = { 0x0, 0x4, 0x8, 0x1C, 0x24, 0x20, 0x28, 0x2C, 0x34, 0x38 };
    for (const uint32_t k : kWords) M::w32(r + k, 0);
}
template void d3_ClearRecord<MemDirect>(ppu_context*);
template void d3_ClearRecord<MemOverlay>(ppu_context*);
