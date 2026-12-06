// D3FN 008B5C58 DrawIndexed ret=none unused=r3 depth=2
// The render thread's indexed draw: (index buffer, primitive type, base vertex, -, -, first index, number of primitives).
// One draw for each lot of instances; before each, what changed is written (0140E6A0); after each, the counters that
// make the game write a label and wait, or flush, every so many draws.
// D3ALSO 0140E6A0 00E21580 00E1C9EC 00E1C7E8 008B08F4 00E1C67C 008B0BB0
#include "d3/draw.h"

namespace {
enum : uint32_t {
    kPerPrimitive = 0x0199E63C,     // [type]: indices for each primitive, and how many more
    kMode = 0x0199E624,
    kInstances = 0x0199E75C,
    kDevice = 0x0199E594,
    kFlushEvery = 0x0199E780,
    kDraws = 0x01A2A7FC,
    kLabelA = 0x01A2A7F4,           // both set: a label after each draw
    kLabelB = 0x01A2A7F8,
    kInvalidate = 0x01A2A7F0,
    kFence = 0x01A2A7EC,
    kToFlush = 0x01A2A7E8,          // draws until the next flush
};
}  // namespace

template <class M> void d3_DrawIndexed(ppu_context* ctx)
{
    const uint32_t ib = (uint32_t)ctx->gpr[3], type = (uint32_t)ctx->gpr[4], base = (uint32_t)ctx->gpr[5];
    const uint32_t first = (uint32_t)ctx->gpr[8], primitives = (uint32_t)ctx->gpr[9];
    const uint32_t count = primitives * M::r32(kPerPrimitive + type * 8) + M::r32(kPerPrimitive + 4 + type * 8);
    uint32_t left = M::r32(kInstances), done = 0;
    const uint32_t most = M::r32(ib + 0x34);
    const uint32_t offset = M::r32(ib + 0xC) + (M::r8(ib + 0x38) == 1 ? 2 : 4) * first;
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0xF0;
    const auto context = [] { return M::r32(gcm::kContext); };
    const auto call3 = [&](uint64_t a, uint64_t b, uint64_t c) {
        ctx->gpr[3] = a;
        ctx->gpr[4] = b;
        ctx->gpr[5] = c;
    };
    do {
        uint64_t dirty = M::r64(draw::kDirty);
        uint64_t now = dirty;
        if (M::r32(draw::kBaseVertex) != base) {
            M::w32(draw::kBaseVertex, base);
            now |= 1;
        }
        if (M::r32(draw::kBaseInstance) != done) {
            M::w32(draw::kBaseInstance, done);
            now |= 2;
        }
        if (now & 3) {
            if (!draw::streams<M>(now)) {
                if (now != dirty) M::w64(draw::kDirty, now);
                D3_CALL(M, ctx, 0140E6A0);
                now = 0;
            }
        }
        if (now & 0xC) D3_CALL(M, ctx, 0140E6A0);
        const uint32_t n = left > most ? most : left;
        uint32_t c = context();
        if (primitives) {
            const uint32_t index_type = M::r8(ib + 0x38), location = M::r32(ib + 0x10);
            const uint32_t mode = M::r32(kMode + type * 4);
            if (!draw::index_array<M>(c, mode, n * count, index_type, location, offset)) {
                call3(c, mode & 0xFF, n * count);
                ctx->gpr[6] = index_type;
                ctx->gpr[7] = location & 0xFF;
                ctx->gpr[8] = offset;
                D3_CALL(M, ctx, 00E21580);
                c = context();
            }
        }
        const uint32_t draws = M::r32(kDraws) + 1;
        M::w32(kDraws, draws);
        if (M::r32(kLabelA) && M::r32(kLabelB)) {
            call3(c, 252, draws);
            D3_CALL(M, ctx, 00E1C9EC);
        }
        if (M::r32(kInvalidate)) {
            call3(context(), 0xFFFFFFFFu, ctx->gpr[5]);
            D3_CALL(M, ctx, 00E1C7E8);
            M::w32(kInvalidate, 0);
        }
        if (const uint32_t fence = M::r32(kFence)) {
            const uint32_t device = M::r32(kDevice);
            ctx->gpr[3] = fence;
            D3_CALL(M, ctx, 008B08F4);
            const uint32_t v = M::r32(device + 0x4C) + 1;
            const uint32_t every = M::r32(kFlushEvery);
            M::w32(device + 0x4C, v);
            M::w32(kToFlush, every);
            call3(context(), 255, v);
            D3_CALL(M, ctx, 00E1C9EC);
            ctx->gpr[3] = context();
            D3_CALL(M, ctx, 00E1C67C);
            ctx->gpr[4] = M::r32(device + 0x4C);
            ctx->gpr[3] = M::r32(kDevice);
            D3_CALL(M, ctx, 008B0BB0);
        }
        const uint32_t to_flush = M::r32(kToFlush);
        M::w32(kToFlush, to_flush - 1);
        if (!to_flush) {
            const uint32_t device = M::r32(kDevice);
            ctx->gpr[3] = 0x019A0000;
            D3_CALL(M, ctx, 008B08F4);
            const uint32_t v = M::r32(device + 0x4C) + 1;
            const uint32_t every = M::r32(kFlushEvery);
            M::w32(device + 0x4C, v);
            M::w32(kToFlush, every);
            call3(context(), 255, v);
            D3_CALL(M, ctx, 00E1C9EC);
        }
        left -= n;
        done += n;
    } while (left);
    ctx->gpr[1] = sp;
}
template void d3_DrawIndexed<MemDirect>(ppu_context*);
template void d3_DrawIndexed<MemOverlay>(ppu_context*);
