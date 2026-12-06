// D3FN 008B4860 DrawIndexedPrimitiveUP ret=none unused=r3 depth=2
// The render thread's draw from the caller's memory: (type, -, vertices, primitives, indices, bytes of an index,
// vertices' data, stride). Both are copied into a ring the RSX reads, the one stream is set, then the state, the draw,
// and the counters after it.
// D3ALSO 0140E6A0 008B0F60 00E21580 00E1C9EC 00E1C7E8 008B08F4 00E1C67C 008B0BB0 0157EB60 00E1F2B4 00E1E134
#include "d3/draw_up.h"

template <class M> void d3_DrawIndexedPrimitiveUP(ppu_context* ctx)
{
    const uint32_t type = (uint32_t)ctx->gpr[3], primitives = (uint32_t)ctx->gpr[6], indices = (uint32_t)ctx->gpr[7];
    const uint32_t index_bytes = (uint32_t)ctx->gpr[8], data = (uint32_t)ctx->gpr[9], stride = (uint32_t)ctx->gpr[10];
    const uint32_t count = primitives * M::r32(d3up::kPerPrimitive + type * 8) + M::r32(d3up::kPerPrimitive + 4 + type * 8);
    const uint32_t bytes = (uint32_t)ctx->gpr[5] * stride, ibytes = index_bytes * count;
    const uint64_t entry = ctx->gpr[1], sp = entry - 0xF0;
    ctx->gpr[1] = sp;
    const uint32_t v = d3up::ring<M>(ctx, bytes);
    d3up::to_offset<M>(ctx, v, (uint32_t)sp + 0x70);
    const uint32_t i = d3up::ring<M>(ctx, ibytes);
    d3up::to_offset<M>(ctx, i, (uint32_t)sp + 0x74);
    d3up::copy<M>(ctx, v, data, bytes);
    d3up::copy<M>(ctx, i, indices, ibytes);
    d3up::stream_and_state<M>(ctx, M::r32((uint32_t)sp + 0x70), stride & 0xFF);
    if (primitives) {
        const uint32_t c = M::r32(gcm::kContext), mode = M::r32(d3up::kMode + type * 4), at = M::r32((uint32_t)sp + 0x74);
        const uint32_t index_type = index_bytes == 2;
        if (!draw::index_array<M>(c, mode, count, index_type, 1, at)) {
            ctx->gpr[3] = c;
            ctx->gpr[4] = mode & 0xFF;
            ctx->gpr[5] = count;
            ctx->gpr[6] = index_type;
            ctx->gpr[7] = 1;
            ctx->gpr[8] = at;
            D3_CALL(M, ctx, 00E21580);
        }
    }
    d3up::after_draw<M>(ctx);
    ctx->gpr[1] = entry;
}
template void d3_DrawIndexedPrimitiveUP<MemDirect>(ppu_context*);
template void d3_DrawIndexedPrimitiveUP<MemOverlay>(ppu_context*);
