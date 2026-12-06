/* What the render thread does for each draw: the vertex streams' words (from 0140E6A0) and the indexed draw's (E21580). */
#pragma once
#include "d3/gcm.h"

namespace draw {
enum : uint32_t {
    kDirty = 0x01A2A7E0,            /* 64 bits: 1, 2 vertex streams (2: those stepped per instance), 4 the stencil and
                                       alpha references, 8 the pixel shader and its constants */
    kDeclaration = 0x01A2A684,      /* the vertex declaration: 16-byte elements from +8, their count at +0x108 */
    kVertexShader = 0x0199E754,     /* +0x38: a byte for each attribute, whether the shader reads it */
    kStreams = 0x01A2A688,          /* 20 bytes each: buffer, stride, offset, per instance, divider */
    kBaseVertex = 0x01A2A7CC,
    kBaseInstance = 0x01A2A7C8,
    kUsage = 0x0199E59C,            /* the first attribute of an element's usage */
    kSize = 0x0199E5BC,             /* by element type */
    kType = 0x0199E5F0,
    kAge = 0x01A2A570,              /* for each attribute: 2 set now, 1 set before and to be taken away, 0 not set */
    kInstanceBit = 0x015FBDF4,      /* [per instance][attribute]: the bit of the frequency operation mask */
};

/* The vertex streams, for bits 1 and 2 of `dirty`, which are then cleared. False: no room, and nothing is written. */
template <class M> inline bool streams(uint64_t& dirty)
{
    const uint32_t decl = M::r32(kDeclaration);
    const uint32_t n = M::r32(decl + 0x108);
    const uint32_t c = M::r32(gcm::kContext);
    uint32_t at = M::r32(c + gcm::kCurrent);
    if (n > 64 || !gcm::room<M>(c, at, n * 16 + 8 + 16 * 16)) return false;
    uint32_t mask = 0;
    const uint32_t shader = n ? M::r32(kVertexShader) : 0;
    const uint32_t base = n ? M::r32(kBaseVertex) : 0;
    for (uint32_t i = 0, el = decl + 8; i < n; i++, el += 16) {
        const uint32_t slot = M::r32(kUsage + M::r8(el + 3) * 4u) + M::r8(el + 4);
        if (!M::r8(shader + 0x38 + slot)) continue;
        const uint32_t s = kStreams + M::r8(el) * 20u;
        const uint32_t instanced = M::r32(s + 0xC);
        if (dirty & (instanced ? 2 : 1)) {
            const uint32_t first = instanced ? base + M::r32(kBaseInstance) : base;
            const uint32_t stride = M::r32(s + 4), buffer = M::r32(s);
            const uint32_t type = M::r8(el + 2) * 4u;
            const uint32_t a = slot << 2 & 0x3FC;
            M::w32(at, 0x00040000 | (a + 0x1740));
            M::w32(at + 4, M::r32(s + 0x10) << 16 | (stride & 0xFF) << 8 | (M::r32(kSize + type) & 0xFF) << 4 |
                               (M::r32(kType + type) & 0xFF));
            M::w32(at + 8, 0x00040000 | (a + 0x1680));
            M::w32(at + 12, M::r32(buffer + 0x10) << 31 |
                                (M::r32(buffer + 0xC) + M::r32(s + 8) + first * stride + M::r8(el + 1)));
            at += 16;
        }
        M::w32(kAge + slot * 4, 2);
        mask |= M::r32(kInstanceBit + slot * 4 + (instanced << 6));
    }
    M::w32(at, 0x00041FC0);
    M::w32(at + 4, mask & 0xFFFF);
    at += 8;
    for (uint32_t i = 0; i < 16; i++) {
        const uint32_t age = M::r32(kAge + i * 4);
        if (age == 1) {
            M::w32(at, 0x00041740 + i * 4);
            M::w32(at + 4, 2);
            M::w32(at + 8, 0x00041680 + i * 4);
            M::w32(at + 12, 0);
            at += 16;
        }
        const int32_t left = (int32_t)(age - 1);
        M::w32(kAge + i * 4, left < 0 ? 0 : (uint32_t)left);
    }
    M::w32(c + gcm::kCurrent, at);
    dirty &= ~3ull;
    M::w64(kDirty, dirty);
    return true;
}

/* E21580, cellGcmSetDrawIndexArray(context, mode, count, type, location, indices). False: no room, or more indices than
 * one method can draw; nothing is written. */
template <class M> inline bool index_array(uint32_t c, uint32_t mode, uint32_t count, uint32_t type, uint32_t location, uint32_t indices)
{
    indices &= 0x1FFFFFFF;
    const uint32_t to_line = ((indices + 127) & ~127u) - indices;
    const uint32_t prefix = type ? to_line >> 1 : to_line >> 2;     /* indices before the next 128-byte line */
    uint32_t at = M::r32(c + gcm::kCurrent);
    if (count > 0x7FF00 || !gcm::room<M>(c, at, 28 + 8 + 4 + ((count + 255) >> 8) * 4 + 8)) return false;
    M::w32(at, 0x00041714);
    M::w32(at + 4, 0);
    M::w32(at + 8, 0x0008181C);
    M::w32(at + 12, indices);
    M::w32(at + 16, (location & 0xFF) | type << 4);
    M::w32(at + 20, 0x00041808);
    M::w32(at + 24, mode & 0xFF);
    at += 28;
    uint32_t start = 0;
    if (prefix && prefix < count) {
        M::w32(at, 0x00041824);
        M::w32(at + 4, (prefix - 1) << 24);
        at += 8;
        start = prefix;
        count -= prefix;
    }
    M::w32(at, (count + 255) >> 8 << 18 | 0x40001824);
    at += 4;
    for (; count > 256; count -= 256, start += 256, at += 4) M::w32(at, 0xFF000000 | start);
    if (count) {
        M::w32(at, (count - 1) << 24 | start);
        at += 4;
    }
    M::w32(at, 0x00041808);
    M::w32(at + 4, 0);
    M::w32(c + gcm::kCurrent, at + 8);
    return true;
}
}  // namespace draw
