// D3FN 0037B1B4 ViewportFadeTimes ret=none unused=r3,f1 depth=2
// (viewport, mode, &a, &b) (1 caller): when a's flag (0x80000000) is set and its kind (byte 4) differs from the
// fader's (0x224 -> 0xC): the fader's 60-byte state moved (00E9740C) to 0x10 and stamped with the clock (the double at
// 019BD690), the kind's preset (01A185C0 + kind * 64) copied to 0x90, its end time (clock + a's 0xC) and level (a's 8,
// 0 for kind 0) set. When the mode differs from 0x258: the start (0x280) and four end times (clock + b's or the kept
// copy's durations, by b's flag) set, then the mode and b's nine words kept (0x258, 0x25C). Double sums as the lifted
// fadd computes them.
// D3ALSO 00E9740C
#include "cpu/decomp.h"
#include "d3/ppu_double.h"
#include <string.h>

template <class M> void d3_ViewportFadeTimes(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t s = (uint32_t)ctx->gpr[3], mode = (uint32_t)ctx->gpr[4], a = (uint32_t)ctx->gpr[5], b = (uint32_t)ctx->gpr[6];
    const auto rd = [](uint32_t at) {
        const uint64_t u = M::r64(at);
        double x;
        memcpy(&x, &u, 8);
        return x;
    };
    const auto wd = [](uint32_t at, double x) {
        uint64_t u;
        memcpy(&u, &x, 8);
        M::w64(at, u);
    };
    const auto dadd = [](double x, double y) {
        const double r = x + y;
        return r != r ? bin_nan(x, y) : r;
    };
    const uint32_t fd = M::r32(s + 0x224);
    if ((M::r32(a) >> 31) && M::r8(a + 4) != M::r32(fd + 0xC)) {
        const uint64_t sp = ctx->gpr[1];
        ctx->gpr[1] = sp - 0xA0;
        ctx->gpr[3] = fd + 16;
        ctx->gpr[4] = fd + 80;
        ctx->gpr[5] = 60;
        D3_CALL(M, ctx, 00E9740C);
        wd(fd + 0x10, rd(0x019BD690));
        ctx->gpr[3] = fd + 144;
        ctx->gpr[4] = 0x01A185C0u + ((uint32_t)M::r8(a + 4) << 6);
        ctx->gpr[5] = 60;
        D3_CALL(M, ctx, 00E9740C);
        ctx->gpr[1] = sp;
        const double end = dadd(rd(0x019BD690), (double)d3_rf<M>(a + 0xC));
        d3_wf<M>(fd + 0x98, d3_rf<M>(a + 8));
        wd(fd + 0x90, end);
        const uint32_t k = M::r8(a + 4);
        if (!k) M::w32(fd + 0x98, 0);
        M::w32(fd + 0xC, k);
    }
    if (mode == M::r32(s + 0x258)) return;
    const double now = rd(0x019BD690);
    wd(s + 0x280, now);
    static const uint16_t kEnd[4][3] = { { 0x288, 0x274, 0x18 }, { 0x290, 0x264, 0x08 }, { 0x298, 0x27C, 0x20 }, { 0x2A0, 0x26C, 0x10 } };
    for (const auto& e : kEnd) {
        const double dur = (double)d3_rf<M>((M::r32(b) >> 31) ? s + e[1] : b + e[2]);
        if (e[0] == 0x2A0) M::w32(s + 0x258, mode);
        wd(s + e[0], dadd(now, dur));
    }
    for (uint32_t k = 0; k < 9; k++) M::w32(s + 0x25C + k * 4, M::r32(b + k * 4));
}
template void d3_ViewportFadeTimes<MemDirect>(ppu_context*);
template void d3_ViewportFadeTimes<MemOverlay>(ppu_context*);
