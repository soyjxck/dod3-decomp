// D3FN 000CC6EC ObjectFlag40 ret=r3 state=wip
// UAICommandBase slot 0xD8 (1,283 classes): 1 when the object's flags (the 64-bit word at 8) have 0x40, else 0.
#include "cpu/decomp.h"

template <class M> void d3_ObjectFlag40(ppu_context* ctx)
{
    ctx->gpr[3] = M::r32((uint32_t)ctx->gpr[3] + 0xC) & 0x40 ? 1 : 0;
}
template void d3_ObjectFlag40<MemDirect>(ppu_context*);
template void d3_ObjectFlag40<MemOverlay>(ppu_context*);
