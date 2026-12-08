// D3FN 009CD63C DragonLevelByte ret=r3 depth=2 state=wip
// USqex03GamePawnPlayerDragon_Lv1 slot 0xA68 (8 classes): the low byte of the word at 0x300 plus the byte at 0x308 of
// what its slot 0xA64 returns, or 0.
#include "cpu/decomp.h"

template <class M> void d3_DragonLevelByte(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint32_t code = M::r32(M::r32(M::r32(s) + 0xA64));
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x80;
    ctx->gpr[3] = s;
    ctx->gpr[4] = code;
    d3_icall<M>(ctx, code);
    ctx->gpr[1] = sp;
    const uint32_t r = (uint32_t)ctx->gpr[3];
    ctx->gpr[3] = r ? (M::r32(r + 0x300) + M::r8(r + 0x308)) & 0xFF : 0;
}
template void d3_DragonLevelByte<MemDirect>(ppu_context*);
template void d3_DragonLevelByte<MemOverlay>(ppu_context*);
