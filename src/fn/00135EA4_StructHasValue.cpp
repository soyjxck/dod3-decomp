// D3FN 00135EA4 StructHasValue ret=r3 depth=4
// UStructProperty::HasValue: is any property of the struct anything but zero? The script interpreter asks it for every
// struct that is a parameter or a local of a function it calls.
// The functions the header calls, for try.py, which looks for them here:
//   D3_CALL(M, ctx, 00012538) D3_CALL(M, ctx, 008EBD40) D3_CALL(M, ctx, 00E9A588) D3_CALL(M, ctx, 00E99F54)
//   D3_CALL(M, ctx, 00011C30) D3_CALL(M, ctx, 0002F0D4) D3_CALL(M, ctx, 000179BC) D3_CALL(M, ctx, 000CF9F0)
#include "d3/has_value.h"

template <class M> void d3_StructHasValue(ppu_context* ctx)
{
    const uint32_t r1 = (uint32_t)ctx->gpr[1];
    const bool r = d3hv::struct_has_value<M>(ctx, r1, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], ctx->gpr[5]);
    ctx->gpr[1] = r1;
    ctx->gpr[3] = r;
}
template void d3_StructHasValue<MemDirect>(ppu_context*);
template void d3_StructHasValue<MemOverlay>(ppu_context*);
