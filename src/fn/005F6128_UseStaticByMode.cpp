// D3FN 005F6128 UseStaticByMode ret=r3 depth=2 state=wip
// (mode) (1 caller): one of seven static objects by the mode (0; 1, 6, 7; 2, 8, 9; 3; 4; 5; 10), made on first use
// (flag at the object's 0x18; words 8, 0xC, 0x14 cleared, the top bit of 0x10 cleared, its vtable set, 002684C4 called
// with the registers the original passes), then 008B25D0 (its word at 0x14). Other modes do nothing.
// D3ALSO 002684C4 008B25D0
#include "cpu/decomp.h"

template <class M> void d3_UseStaticByMode(ppu_context* ctx)
{
    static const uint32_t kObj[7][2] = {
        { 0x01AD8818, 0x0165BD34 }, { 0x01AE2E08, 0x016CF174 }, { 0x01AE2E28, 0x016CF1A4 }, { 0x01AD88A0, 0x0165CC6C },
        { 0x01AE2E48, 0x016CF1D4 }, { 0x01AE2E68, 0x016CF204 }, { 0x01AE2E88, 0x016CF234 },
    };
    static const int8_t kByMode[11] = { 0, 1, 2, 3, 4, 5, 1, 1, 2, 2, 6 };
    const int32_t mode = (int32_t)ctx->gpr[3];
    if (mode < 0 || mode > 10) return;
    const uint32_t o = kObj[kByMode[mode]][0], vt = kObj[kByMode[mode]][1];
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x80;
    if (!M::r8(o + 0x18)) {
        const uint32_t w = M::r32(o + 0x10) & 0x7FFFFFFFu;
        M::w32(o + 8, 0);
        M::w32(o + 0xC, 0);
        M::w32(o + 0x14, 0);
        M::w32(o + 0x10, w);
        M::w32(o, vt);
        ctx->gpr[3] = o;
        ctx->gpr[4] = 0;
        ctx->gpr[5] = 0x01AE0000;
        ctx->gpr[6] = vt;
        ctx->gpr[7] = w;
        D3_CALL(M, ctx, 002684C4);
        ctx->gpr[4] = 1;
        M::w8(o + 0x18, 1);
    }
    ctx->gpr[3] = M::r32(o + 0x14);
    D3_CALL(M, ctx, 008B25D0);
    ctx->gpr[1] = sp;
}
template void d3_UseStaticByMode<MemDirect>(ppu_context*);
template void d3_UseStaticByMode<MemOverlay>(ppu_context*);
