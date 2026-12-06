/* Vertex shader constants into the command buffer: what 00E1EFD4, 008B4D64 and 008B4E20 share. */
#pragma once
#include "d3/gcm.h"

namespace vertex_constants {
enum : uint32_t { kBufferLast = 0x01A12D40 };     /* the last word of the small buffer for odd sizes */

/* cellGcmSetVertexProgramParameterBlock(context, first constant, count, data). False where the lifted body has to do
 * it: nothing is written then. */
template <class M> inline bool put(uint32_t c, uint32_t first, uint32_t count, uint32_t data)
{
    const uint32_t n = count * 4;
    const uint32_t at = M::r32(c + gcm::kCurrent);
    if (!gcm::room<M>(c, at, gcm::vp_block_words(n) * 4)) return false;
    M::w32(c + gcm::kCurrent, gcm::vp_block<M>(at, first, n, data));
    return true;
}

/* The game's "set vertex shader constants": (shader, -, byte offset, byte count, data). */
template <class M> inline bool set(ppu_context* ctx)
{
    const uint32_t size = (uint32_t)ctx->gpr[6];
    uint32_t data = (uint32_t)ctx->gpr[7];
    const uint32_t c = M::r32(gcm::kContext);
    const uint32_t first = (uint32_t)ctx->gpr[5] >> 4, count = (uint32_t)(size + 15) >> 4;
    if (size & 15) {
        if (size > 64 || (size & 3)) return false;
        if (!gcm::room<M>(c, M::r32(c + gcm::kCurrent), gcm::vp_block_words(count * 4) * 4)) return false;
        const uint32_t to = kBufferLast + 4 - size;
        for (uint32_t i = size; i; i -= 4) M::w32(to + i - 4, M::r32(data + i - 4));
        data = to;
    }
    return put<M>(c, first, count, data);
}
}  // namespace vertex_constants
