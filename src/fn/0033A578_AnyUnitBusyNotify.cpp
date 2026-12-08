// D3FN 0033A578 AnyUnitBusyNotify ret=none depth=2 state=wip
// (owner) (1 caller): when any 4256-byte entry of the owner's array (0x58, count 0x5C) has its 0x508 set and the
// object at 01A130FC is there, 00762AC8 (01A247F0).
// D3ALSO 00762AC8
#include "cpu/decomp.h"

template <class M> void d3_AnyUnitBusyNotify(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const int32_t n = (int32_t)M::r32(s + 0x5C);
    const uint32_t d = M::r32(s + 0x58);
    bool any = false;
    for (int32_t i = 0; i < n; i++)
        if (M::r32(d + (uint32_t)i * 4256u + 0x508)) any = true;
    if (!any || !M::r32(0x01A130FC)) return;
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x70;
    ctx->gpr[3] = 0x01A247F0;
    D3_CALL(M, ctx, 00762AC8);
    ctx->gpr[1] = sp;
}
template void d3_AnyUnitBusyNotify<MemDirect>(ppu_context*);
template void d3_AnyUnitBusyNotify<MemOverlay>(ppu_context*);
