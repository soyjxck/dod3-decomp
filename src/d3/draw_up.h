// What the draws from memory (8B4860 DrawIndexedPrimitiveUP, 8B4038 EndDrawPrimitiveUP) share: the words of their one
// vertex stream, and what follows each draw (as in DrawIndexed, 8B5C58).
#pragma once
#include "d3/commit_draw.h"

namespace d3up {
enum : uint32_t {
    kPerPrimitive = 0x0199E63C,     // [type]: indices (or corners) for each primitive, and how many more
    kMode = 0x0199E624,
    kFlushEvery = 0x0199E780,
    kDraws = 0x01A2A7FC,
    kLabelA = 0x01A2A7F4, kLabelB = 0x01A2A7F8,
    kInvalidate = 0x01A2A7F0, kFence = 0x01A2A7EC, kToFlush = 0x01A2A7E8,
};

// cellGcmSetVertexDataArray (E1F2B4) with frequency 0.
template <class M> inline void vertex_array(ppu_context* ctx, uint32_t slot, uint32_t stride, uint32_t size, uint32_t type, uint32_t location, uint32_t offset)
{
    const uint32_t c = M::r32(gcm::kContext), at = M::r32(c + gcm::kCurrent), a = slot << 2 & 0x3FC;
    if (!gcm::room<M>(c, at, 16)) {
        ctx->gpr[3] = c;
        ctx->gpr[4] = slot & 0xFF;
        ctx->gpr[5] = 0;
        ctx->gpr[6] = stride;
        ctx->gpr[7] = size;
        ctx->gpr[8] = type;
        ctx->gpr[9] = location;
        ctx->gpr[10] = offset;
        D3_CALL(M, ctx, 00E1F2B4);
        return;
    }
    M::w32(at, 0x00040000 | (a + 0x1740));
    M::w32(at + 4, stride << 8 | (size & 0xFF) << 4 | (type & 0xFF));
    M::w32(at + 8, 0x00040000 | (a + 0x1680));
    M::w32(at + 12, location << 31 | offset);
    M::w32(c + gcm::kCurrent, at + 16);
}

// The one stream, at `base`, for every element of the declaration the shader reads; all attributes set before and not
// now are turned off. Then the rest of the state (0140E6A0).
template <class M> inline void stream_and_state(ppu_context* ctx, uint32_t base, uint32_t stride)
{
    for (uint32_t i = 0;; i++) {
        const uint32_t decl = M::r32(draw::kDeclaration);
        if (i >= M::r32(decl + 0x108)) break;
        const uint32_t el = decl + 8 + i * 16;
        const uint32_t slot = M::r32(draw::kUsage + M::r8(el + 3) * 4u) + M::r8(el + 4);
        if (!M::r8(M::r32(draw::kVertexShader) + 0x38 + slot)) continue;
        M::w32(draw::kAge + slot * 4, 2);
        const uint32_t type = M::r8(el + 2) * 4u;
        const uint32_t offset = base + M::r8(el + 1);
        vertex_array<M>(ctx, slot, stride, M::r32(draw::kSize + type), M::r32(draw::kType + (type & 0x3FC)), 1, offset);
    }
    {
        const uint32_t c = M::r32(gcm::kContext), at = M::r32(c + gcm::kCurrent);
        if (gcm::room<M>(c, at, 8)) {
            M::w32(at, 0x00041FC0);
            M::w32(at + 4, 0xFFFF);
            M::w32(c + gcm::kCurrent, at + 8);
        } else {
            ctx->gpr[3] = c;
            ctx->gpr[4] = 0xFFFF;
            D3_CALL(M, ctx, 00E1E134);
        }
    }
    for (uint32_t i = 0; i < 16; i++) {
        uint32_t age = M::r32(draw::kAge + i * 4);
        if (age == 1) {
            vertex_array<M>(ctx, i, 0, 0, 2, 0, 0);
            age = M::r32(draw::kAge + i * 4);
        }
        const int32_t left = (int32_t)(age - 1);
        M::w32(draw::kAge + i * 4, left < 0 ? 0 : (uint32_t)left);
    }
    M::w64(draw::kDirty, M::r64(draw::kDirty) & ~3ull);
    D3_CALL(M, ctx, 0140E6A0);
}

// The counters after a draw: a label, a new vertex cache, a fence with its wait, a flush every so many draws.
template <class M> inline void after_draw(ppu_context* ctx)
{
    const auto context = [] { return M::r32(gcm::kContext); };
    const uint32_t draws = M::r32(kDraws) + 1;
    M::w32(kDraws, draws);
    if (M::r32(kLabelA) && M::r32(kLabelB)) {
        ctx->gpr[3] = context();
        ctx->gpr[4] = 252;
        ctx->gpr[5] = draws;
        D3_CALL(M, ctx, 00E1C9EC);
    }
    if (M::r32(kInvalidate)) {
        ctx->gpr[3] = context();
        ctx->gpr[4] = 0xFFFFFFFFu;
        D3_CALL(M, ctx, 00E1C7E8);
        M::w32(kInvalidate, 0);
    }
    const auto label = [&](uint32_t device) {
        const uint32_t v = M::r32(device + 0x4C) + 1;
        const uint32_t every = M::r32(kFlushEvery);
        M::w32(device + 0x4C, v);
        M::w32(kToFlush, every);
        ctx->gpr[3] = context();
        ctx->gpr[4] = 255;
        ctx->gpr[5] = v;
        D3_CALL(M, ctx, 00E1C9EC);
    };
    if (M::r32(kFence)) {
        const uint32_t device = M::r32(d3px::kDevice);
        D3_CALL(M, ctx, 008B08F4);
        label(device);
        ctx->gpr[3] = context();
        D3_CALL(M, ctx, 00E1C67C);
        ctx->gpr[4] = M::r32(device + 0x4C);
        ctx->gpr[3] = M::r32(d3px::kDevice);
        D3_CALL(M, ctx, 008B0BB0);
    }
    const uint32_t to_flush = M::r32(kToFlush);
    M::w32(kToFlush, to_flush - 1);
    if (!to_flush) {
        const uint32_t device = M::r32(d3px::kDevice);
        D3_CALL(M, ctx, 008B08F4);
        label(device);
    }
}

// 8B0F60: a place in the ring the device keeps at +0x24C.
template <class M> inline uint32_t ring(ppu_context* ctx, uint32_t bytes)
{
    const uint32_t r = M::r32(M::r32(d3px::kDevice) + 0x24C);
    uint32_t next;
    if (const uint32_t at = d3px::ring_place<M>(r, bytes, &next)) {
        M::w32(r + 8, next);
        return at;
    }
    ctx->gpr[3] = r;
    ctx->gpr[4] = (uint64_t)(int64_t)(int32_t)bytes;
    D3_CALL(M, ctx, 008B0F60);
    return (uint32_t)ctx->gpr[3];
}
// cellGcmAddressToOffset, its answer at `out` of the frame.
template <class M> inline void to_offset(ppu_context* ctx, uint32_t address, uint32_t out)
{
    ctx->gpr[3] = address;
    ctx->gpr[4] = out;
    D3_CALL(M, ctx, 0157EB60);
}
template <class M> inline void copy(ppu_context* ctx, uint32_t to, uint32_t from, uint32_t n)
{
    (void)ctx;
    M::move(to, from, n);
}
}  // namespace d3up
