/*
 * Vertex shader parameters, { u16 byte offset, u16 bytes } (no bytes: the shader does not have it): what 008B4E20 and
 * 008B4D64 do for one, without a call.
 *
 *   set<M>(ctx, frame, shader, parameter, most, data)   `most` bytes at most, from guest memory. `frame`: the r1 that
 *                                                       008B4E20 is called with when there is no room
 */
#pragma once
#include "d3/vertex_constants.h"

namespace vparam {
/* 008B4E20(shader, -, byte offset, byte count, data) */
template <class M> inline void put(ppu_context* ctx, uint64_t frame, uint32_t shader, uint32_t offset, uint32_t size, uint32_t data)
{
    const uint32_t c = M::r32(gcm::kContext);
    const uint32_t count = (size + 15) >> 4, n = count * 4;
    const uint32_t at = M::r32(c + gcm::kCurrent);
    if (__builtin_expect(gcm::room<M>(c, at, gcm::vp_block_words(n) * 4), 1)) {
        uint32_t from = data;
        bool ok = true;
        if (size & 15) {
            ok = size <= 64 && !(size & 3);
            if (ok) {
                from = vertex_constants::kBufferLast + 4 - size;
                for (uint32_t i = size; i; i -= 4) M::w32(from + i - 4, M::r32(data + i - 4));
            }
        }
        if (ok) {
            M::w32(c + gcm::kCurrent, gcm::vp_block<M>(at, offset >> 4, n, from));
            return;
        }
    }
    const uint64_t r1 = ctx->gpr[1];
    ctx->gpr[1] = frame;
    ctx->gpr[3] = shader;
    ctx->gpr[4] = 0;
    ctx->gpr[5] = offset;
    ctx->gpr[6] = size;
    ctx->gpr[7] = data;
    ctx->gpr[8] = 0xFFFFFFFFFFFFFFFFull;
    D3_CALL(M, ctx, 008B4E20);
    ctx->gpr[1] = r1;
}
template <class M> inline uint32_t bytes_of(uint32_t parameter) { return M::r16(parameter + 2); }
template <class M> inline void set(ppu_context* ctx, uint64_t frame, uint32_t shader, uint32_t parameter, uint32_t most, uint32_t data)
{
    const uint32_t bytes = bytes_of<M>(parameter);
    if (bytes) put<M>(ctx, frame, shader, M::r16(parameter), bytes < most ? bytes : most, data);
}
}  // namespace vparam
