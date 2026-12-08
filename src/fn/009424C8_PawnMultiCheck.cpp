// D3FN 009424C8 PawnMultiCheck ret=r3 unused=f1 depth=3
// The pawns' own world check along a line (or with a box): the level's first, then the octree's up to where that hit, the
// hits sorted by time and put on the memory stack as a list. A hit is 76 bytes: +0 the next, +4 the actor, +8 the place,
// +0x20 the time. The original clears 64 hits on its stack each time; each is overwritten whole before it is read.
// D3ALSO 01163A08
#include "d3/vec3_exact.h"
#include "d3/world_info.h"
#include <math.h>

template <class M> void d3_PawnMultiCheck(ppu_context* ctx)
{
    enum : uint32_t { kK = 0x009424B0, kWorld = 0x0199B880, kHit = 76 };
    const uint64_t self = ctx->gpr[3], source = ctx->gpr[9], last = ctx->gpr[10];
    const uint32_t stack = (uint32_t)ctx->gpr[4], end = (uint32_t)ctx->gpr[5], start = (uint32_t)ctx->gpr[6];
    const uint64_t extent = ctx->gpr[7], flags64 = ctx->gpr[8];
    const uint32_t flags = (uint32_t)flags64;
    const uint64_t sp = ctx->gpr[1], r1 = sp - 0x13F0;
    const uint32_t frame = (uint32_t)r1, hits = frame + 0x7C;
    ctx->gpr[1] = r1;
    float ex = d3_rf<M>(end), ey = d3_rf<M>(end + 4), ez = d3_rf<M>(end + 8), reach = d3_rf<M>(kK);
    uint32_t n = 0;
    if (flags & 4) {
        M::fill(hits, 0, kHit);
        M::w32(hits + 0x24, 0xFFFFFFFFu);
        M::w32(hits + 0x44, 0xFFFFFFFFu);
        ctx->gpr[3] = M::r32(kWorld);
        ctx->gpr[4] = hits;
        ctx->gpr[5] = 0;
        ctx->gpr[6] = end;
        ctx->gpr[7] = start;
        ctx->gpr[8] = extent;
        ctx->gpr[9] = flags64;
        D3_CALL(M, ctx, 003B3808);
        if (!(uint32_t)ctx->gpr[3]) {                   // the level is in the way
            ctx->gpr[3] = M::r32(kWorld);
            ctx->gpr[4] = 0;
            ctx->gpr[3] = world_info<M>((uint32_t)ctx->gpr[3]);   // 005E54E8 (world, 0) inlined
            M::w32(hits + 4, (uint32_t)ctx->gpr[3]);
            const float sx = d3_rf<M>(start), sy = d3_rf<M>(start + 4), sz = d3_rf<M>(start + 8);
            const float dy = d3_rf<M>(hits + 0xC) - sy, dx = d3_rf<M>(hits + 8) - sx, dz = d3_rf<M>(hits + 0x10) - sz;
            const float length = (float)sqrt((double)d3v::fma1(dz, dz, d3v::fma1(dx, dx, dy * dy)));
            const float t = d3_rf<M>(hits + 0x20) * (length + d3_rf<M>(kK + 4)) / (length + d3_rf<M>(kK + 8));
            reach = reach - t >= 0.0f ? t : reach;
            ex = d3v::fma1(reach, ex - sx, sx);
            ey = d3v::fma1(reach, ey - sy, sy);
            ez = d3v::fma1(reach, ez - sz, sz);
            n = 1;
        }
    }
    double least;
    const uint64_t lb = M::r64(kK + 0x10);
    memcpy(&least, &lb, 8);
    if (!((double)reach <= least) && !(n && (flags & 0x200)) && (flags & 0x209B) && M::r32(M::r32(kWorld) + 0x128)) {
        d3_wf<M>(frame + 0x70, ex);
        d3_wf<M>(frame + 0x74, ey);
        d3_wf<M>(frame + 0x78, ez);
        ctx->gpr[3] = self;
        ctx->gpr[4] = stack;
        ctx->gpr[5] = frame + 0x70;
        ctx->gpr[6] = start;
        ctx->gpr[7] = extent;
        ctx->gpr[8] = flags64;
        ctx->gpr[9] = source;
        ctx->gpr[10] = last;
        D3_CALL(M, ctx, 00941F10);
        for (uint32_t node = (uint32_t)ctx->gpr[3]; node && n < 64; n++) {
            d3_wf<M>(node + 0x20, d3_rf<M>(node + 0x20) * reach);
            M::move(hits + n * kHit, node, kHit);
            node = M::r32(node);
        }
    }
    uint32_t out = 0;
    if (n) {
        if (n > 1) {
            ctx->gpr[3] = hits;
            ctx->gpr[4] = n;
            ctx->gpr[5] = kHit;
            ctx->gpr[6] = 0x01946C20;                   // by time; of two alike, the one that starts inside
            D3_CALL(M, ctx, 000600E4);
        }
        const uint32_t size = n * kHit;
        out = (M::r32(stack) + 7) & ~7u;
        uint32_t top = out + size;
        if (top > M::r32(stack + 4)) {
            ctx->gpr[3] = stack;
            ctx->gpr[4] = size + 8;
            D3_CALL(M, ctx, 0013D9C0);
            out = (M::r32(stack) + 7) & ~7u;
            top = out + size;
        }
        M::w32(stack, top);
        M::move(out, hits, size);
        for (uint32_t i = 0; i < n; i++) M::w32(out + i * kHit, i + 1 < n ? out + (i + 1) * kHit : 0);
    }
    ctx->gpr[1] = sp;
    ctx->gpr[3] = out;
}
template void d3_PawnMultiCheck<MemDirect>(ppu_context*);
template void d3_PawnMultiCheck<MemOverlay>(ppu_context*);
