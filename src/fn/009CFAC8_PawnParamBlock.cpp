// D3FN 009CFAC8 PawnParamBlock ret=r3 depth=2
// vt_01731088 slot 0x65C (&out, pawn): a 264-byte parameter block copied to out (as words; raw copies here): with flag
// 0x80000000 of the form's (0x5E8) 0x104, or the pawn's slot 0xB50 (2) saying so, the owner's (0x460) 0x3DC -> 0x170
// table entry at the form's byte 0x108 plus 0x2A60 (when above 0); else with byte 0x2E50 above 0 that entry of 0x3C8's
// table; else with slot 0xA64 the block slot 0x660 (&frame 0x70, pawn) makes; else 0x3DC's entry 0.
#include "cpu/decomp.h"

template <class M> void d3_PawnParamBlock(ppu_context* ctx)
{
    const uint32_t out = (uint32_t)ctx->gpr[3], p = (uint32_t)ctx->gpr[4];
    const uint64_t sp = ctx->gpr[1];
    const uint32_t fr = (uint32_t)(sp - 0x190);
    ctx->gpr[1] = fr;
    const auto code_of = [&](uint32_t slot) { return M::r32(M::r32(M::r32(p) + slot)); };
    const auto table = [&](uint32_t at) { return M::r32(M::r32(M::r32(p + 0x460) + at) + 0x170); };
    uint32_t src;
    uint32_t form = M::r32(p + 0x5E8);
    bool own = M::r32(form + 0x104) >> 31;
    if (!own) {
        const uint32_t code = code_of(0xB50);
        ctx->gpr[3] = p;
        ctx->gpr[4] = 2;
        ctx->gpr[5] = code;
        d3_icall<M>(ctx, code);
        own = (uint32_t)ctx->gpr[3] != 0;
        form = M::r32(p + 0x5E8);
    }
    if (own) {
        const int32_t k = (int32_t)M::r32(p + 0x2A60);
        src = table(0x3DC) + (M::r8(form + 0x108) + (uint32_t)(k > 0 ? k : 0)) * 264u;
    } else if ((int32_t)M::r8(p + 0x2E50) > 0) src = table(0x3C8) + M::r8(p + 0x2E50) * 264u;
    else {
        const uint32_t code = code_of(0xA64);
        ctx->gpr[3] = p;
        ctx->gpr[4] = code;
        d3_icall<M>(ctx, code);
        if ((uint32_t)ctx->gpr[3]) {
            const uint32_t c2 = code_of(0x660);
            ctx->gpr[3] = fr + 0x70;
            ctx->gpr[4] = p;
            ctx->gpr[5] = c2;
            d3_icall<M>(ctx, c2);
            src = fr + 0x70;
        } else src = table(0x3DC);
    }
    M::move(out, src, 264);
    ctx->gpr[1] = sp;
    ctx->gpr[3] = M::r32(out + 0x104);   // r3 = the block's last word, the last one the original's copy loop moves
}
template void d3_PawnParamBlock<MemDirect>(ppu_context*);
template void d3_PawnParamBlock<MemOverlay>(ppu_context*);
