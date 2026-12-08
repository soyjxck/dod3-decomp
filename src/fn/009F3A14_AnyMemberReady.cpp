// D3FN 009F3A14 AnyMemberReady ret=r3 state=wip
// (slot 0x184 of vtable 01740FE0) (group): 1 when a member of its list (0xB4, count 0xB8) has the byte 0xB4 clear, the
// byte 0xB0 set and neither 0x10000000 nor 0x400000 of 0x124, else 0.
#include "cpu/decomp.h"

template <class M> void d3_AnyMemberReady(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const int32_t n = (int32_t)M::r32(s + 0xB8);
    const uint32_t a = M::r32(s + 0xB4);
    for (int32_t i = 0; i < n; i++) {
        const uint32_t e = M::r32(a + (uint32_t)i * 4u);
        if (M::r8(e + 0xB4) || !M::r8(e + 0xB0)) continue;
        if (M::r32(e + 0x124) & 0x10400000u) continue;
        ctx->gpr[3] = 1;
        return;
    }
    ctx->gpr[3] = 0;
}
template void d3_AnyMemberReady<MemDirect>(ppu_context*);
template void d3_AnyMemberReady<MemOverlay>(ppu_context*);
