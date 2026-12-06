// D3FN 008B4038 EndDrawPrimitiveUP ret=none unused=r3 depth=2
// The second half of a draw whose vertices the caller has just written into the ring (at 0199E794, stride 0199E79C): the
// one stream, the state, the draw (type 0199E7A4, primitives 0199E7A8), and the counters after it.
// D3ALSO 0140E6A0 00E21244 00E1C9EC 00E1C7E8 008B08F4 00E1C67C 008B0BB0 0157EB60 00E1F2B4 00E1E134
#include "d3/draw_up.h"

template <class M> void d3_EndDrawPrimitiveUP(ppu_context* ctx)
{
    const uint64_t entry = ctx->gpr[1], sp = entry - 0xD0;
    ctx->gpr[1] = sp;
    d3up::to_offset<M>(ctx, M::r32(0x0199E794), (uint32_t)sp + 0x70);
    const uint32_t base = M::r32((uint32_t)sp + 0x70);
    d3up::stream_and_state<M>(ctx, base, M::r32(0x0199E79C) & 0xFF);
    const uint32_t type = M::r32(0x0199E7A4), primitives = M::r32(0x0199E7A8);
    const uint32_t count = primitives * M::r32(d3up::kPerPrimitive + type * 8) + M::r32(d3up::kPerPrimitive + 4 + type * 8);
    if (primitives) {
        const uint32_t mode = M::r32(d3up::kMode + type * 4) & 0xFF;
        ctx->gpr[3] = M::r32(gcm::kContext);
        ctx->gpr[4] = mode;
        ctx->gpr[5] = 0;
        ctx->gpr[6] = count;
        D3_CALL(M, ctx, 00E21244);
    }
    d3up::after_draw<M>(ctx);
    M::w32(0x0199E794, 0);
    ctx->gpr[1] = entry;
}
template void d3_EndDrawPrimitiveUP<MemDirect>(ppu_context*);
template void d3_EndDrawPrimitiveUP<MemOverlay>(ppu_context*);
