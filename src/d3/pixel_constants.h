/*
 * Pixel shader constants, as 008AF3D4 and 008B4EF8 set them: into the block the
 * next draw takes, and marked. Here as plain C++, so that a body that sets
 * several of them does it without a call for each.
 *
 * A shader parameter is { u16 byte offset, u16 bytes }; no bytes: the shader
 * does not have it. Callers of the guest's routine pass the smaller of `bytes`
 * and the size of what they have.
 */
#pragma once
#include "cpu/decomp.h"

namespace pxc {
enum : uint32_t { kConstants = 0x01A53C00, kDirty = 0x01A2A7E0 /* draw.h */ };

template <class M> inline void mark() { M::w64(kDirty, M::r64(kDirty) | 8); }

/* From guest memory: `offset` and `bytes` as the parameter has them, `most` the size of the value. Not marked. */
template <class M> inline void copy(uint32_t offset, uint32_t bytes, uint32_t most, uint32_t from)
{
    uint32_t to = kConstants + (offset & ~15u);
    uint32_t n = bytes < most ? bytes : most;
    for (; n > 12; n = n > 16 ? n - 16 : 0, to += 16, from += 16) M::move(to, from, 16);
    for (; n; n = n > 4 ? n - 4 : 0, to += 4, from += 4) M::w32(to, M::r32(from));
}
/* The same for a value held here: `words` in the host's order. */
template <class M> inline void put(uint32_t offset, uint32_t bytes, uint32_t most, const uint32_t* words)
{
    uint32_t to = kConstants + (offset & ~15u);
    const uint32_t n = ((bytes < most ? bytes : most) + 3) >> 2;
    for (uint32_t i = 0; i < n; i++, to += 4) M::w32(to, words[i]);
}
template <class M> inline uint32_t bytes_of(uint32_t parameter) { return M::r16(parameter + 2); }
/* Whole parameters. True: the shader has it, and it was set (but not marked). */
template <class M> inline bool set(uint32_t parameter, uint32_t most, uint32_t from)
{
    const uint32_t n = bytes_of<M>(parameter);
    if (!n) return false;
    copy<M>(M::r16(parameter), n, most, from);
    return true;
}
template <class M> inline bool set(uint32_t parameter, uint32_t most, const uint32_t* words)
{
    const uint32_t n = bytes_of<M>(parameter);
    if (!n) return false;
    put<M>(M::r16(parameter), n, most, words);
    return true;
}
inline uint32_t bits(float f) { uint32_t u; memcpy(&u, &f, 4); return u; }
}  // namespace pxc
