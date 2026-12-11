// D3FN 00E78650 FlushChannelGains ret=none unused=r3 depth=2
// (gains, target) (4 callers): when marked (byte 0), the gains are handed to 00AB8A70 (target, ...): one channel as
// (1, 0, gains + 8), two as (0, 0, + 8) and (0, 1, + 40), more each (0, i, + 8 + 32 i); then the mark cleared and the
// 64 floats from 8 reset to 1.
// D3ALSO 00AB8A70
#include "cpu/decomp.h"

template <class M> void d3_FlushChannelGains(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3], t = (uint32_t)ctx->gpr[4];
    if (!M::r8(s)) return;
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x90;
    const auto send = [&](uint32_t a, uint32_t b, uint32_t at) {
        ctx->gpr[3] = t;
        ctx->gpr[4] = a;
        ctx->gpr[5] = b;
        ctx->gpr[6] = at;
        D3_CALL(M, ctx, 00AB8A70);
    };
    const int32_t k = (int32_t)M::r32(s + 4);
    if (k == 1) send(1, 0, s + 8);
    else if (k == 2) {
        send(0, 0, s + 8);
        send(0, 1, s + 40);
    } else if (k > 0)
        for (int32_t i = 0; i < (int32_t)M::r32(s + 4); i++) send(0, (uint32_t)i, s + 8 + (uint32_t)i * 32u);
    ctx->gpr[1] = sp;
    M::w8(s, 0);
    for (uint32_t j = 0; j < 64; j++) M::w32(s + 8 + j * 4, 0x3F800000u);
    ctx->gpr[3] = 0;
}
template void d3_FlushChannelGains<MemDirect>(ppu_context*);
template void d3_FlushChannelGains<MemOverlay>(ppu_context*);
