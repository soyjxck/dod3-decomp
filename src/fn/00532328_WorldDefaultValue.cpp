// D3FN 00532328 WorldDefaultValue ret=f1
// AWorldInfo slot 0x14C, GetGravityZ: when the float at 0x43C equals the constant at 0008B6F0 (0), it takes the one
// at 0x444, or the one at 0x440 when that too equals 0 (a NaN is not equal); the value at 0x43C is returned in f1.
// (Without the return the callers took whatever f1 held as the world's gravity: swords, fragments and coins stayed
// in the air and nothing dropped, issue #60.)
#include "cpu/decomp.h"

template <class M> void d3_WorldDefaultValue(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const float z = d3_rf<M>(0x0008B6F0);
    if (d3_rf<M>(s + 0x43C) == z)
        M::w32(s + 0x43C, d3_rf<M>(s + 0x444) == z ? M::r32(s + 0x440) : M::r32(s + 0x444));
    ctx->fpr[1] = (double)d3_rf<M>(s + 0x43C);
}
template void d3_WorldDefaultValue<MemDirect>(ppu_context*);
template void d3_WorldDefaultValue<MemOverlay>(ppu_context*);
