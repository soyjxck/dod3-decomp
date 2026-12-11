// D3FN 0041C02C WorldPausedOrStalled ret=r3,f1 depth=2
// (world) (6 callers): 1 when the world info (005E54E8 (world, 0), done in place) has a pauser (0x3E0) with 0x3C8 at
// least 0x3D8, or flag 0x01000000 of 0x330 in net mode 3 (byte 0x408), or when GEngine (01999164) is a UGameEngine
// (class at 019994BC, registered on first use: 00261AA8 ('Engine'), 002618F8) with 0x08000000 of its 0x6F0, or with
// 019BD6D8 set and 0x2000 but not 0x1000 of the info's 0x330; else 0. f1: the info's 0x3C8 when there is a pauser,
// else as it came (then what 00261AA8 / 002618F8 leave when they run).
// D3ALSO 00261AA8 002618F8
#include "cpu/decomp.h"
#include "d3/world_info.h"

template <class M> void d3_WorldPausedOrStalled(ppu_context* ctx)
{
    const uint32_t info = world_info<M>((uint32_t)ctx->gpr[3]);
    const auto done = [&](uint32_t r) { ctx->gpr[3] = r; };
    if (M::r32(info + 0x3E0)) {
        const double a = (double)d3_rf<M>(info + 0x3C8), b = (double)d3_rf<M>(info + 0x3D8);
        ctx->fpr[1] = a;
        if (a > b || a == b) return done(1);
    }
    if ((M::r32(info + 0x330) >> 24 & 1) && M::r8(info + 0x408) == 3) return done(1);
    uint32_t cls = M::r32(0x019994BC);
    if (!cls) {
        const uint64_t sp = ctx->gpr[1];
        ctx->gpr[1] = sp - 0x90;
        ctx->gpr[3] = 0x01634960;
        D3_CALL(M, ctx, 00261AA8);
        M::w32(0x019994BC, (uint32_t)ctx->gpr[3]);
        D3_CALL(M, ctx, 002618F8);
        ctx->gpr[1] = sp;
        cls = M::r32(0x019994BC);
    }
    const uint32_t eng = M::r32(0x01999164);
    bool is_game = !cls;
    if (cls)
        for (uint32_t c = M::r32(eng + 0x34); c; c = M::r32(c + 0x40))
            if (c == cls) {
                is_game = true;
                break;
            }
    if (is_game && (M::r32(eng + 0x6F0) >> 27 & 1)) return done(1);
    if (M::r32(0x019BD6D8)) {
        const uint32_t f = M::r32(info + 0x330);
        if ((f >> 13 & 1) && !(f >> 12 & 1)) return done(1);
    }
    done(0);
}
template void d3_WorldPausedOrStalled<MemDirect>(ppu_context*);
template void d3_WorldPausedOrStalled<MemOverlay>(ppu_context*);
