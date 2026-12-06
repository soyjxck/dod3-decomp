// D3FN 0097ABC4 NextRequest ret=none unused=r3 depth=3
// A pawn's queue of ten requests (256 bytes each, from + 0x1610; the request at work is at + 0x14E0): the one at work is
// cleared, then the first in the queue that may start becomes it. Most frames the queue is empty.
#include "d3/pawn.h"
// D3ALSO 0097BB20

namespace {
// a request as it is when none is there; what the original leaves alone stays (+0x8C, +0x91 to +0x93, +0xA4 to +0xEF)
template <class M> void clear(uint32_t b)
{
    M::w32(b, M::r32(b) & 0x7FFFFFFF);
    M::fill(b + 4, 0, 80);
    M::w32(b + 0x54, 0xFFFFFFFF);
    M::fill(b + 0x58, 0, 16);
    M::w64(b + 0x68, 0x0000040000010101ull);
    M::w32(b + 0x70, 0x00000001);
    M::w32(b + 0x74, (M::r32(b + 0x74) & 0x00033FFF) | 0x00080000);
    M::w64(b + 0x78, 0xFFFFFFFF00000000ull);
    M::w64(b + 0x80, 0);
    M::w32(b + 0x88, 0);
    M::w8(b + 0x90, 0);
    M::w32(b + 0x94, 0);
    M::w64(b + 0x98, 0);
    M::w32(b + 0xA0, M::r32(b + 0xA0) & 0x7FFFFFFF);
    M::w64(b + 0xF0, 0);
}
}  // namespace

template <class M> void d3_NextRequest(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3];
    clear<M>(p + 0x14E0);
    for (uint32_t i = 0; i < 10; i++) {
        const uint32_t b = p + 0x1610 + i * 256;
        if (!(M::r32(b) & 0x80000000)) continue;
        bool take = (M::r32(b + 0x74) & 0x40000) != 0;
        const uint64_t sp = ctx->gpr[1];
        ctx->gpr[1] = sp - 0xB0;
        if (!take) {
            ctx->gpr[3] = p;
            ctx->gpr[4] = (uint64_t)(int64_t)(int32_t)M::r32(b + 0x54);
            d3pawn::vcall<M>(ctx, d3pawn::slot<M>(p, 0x9F8));
            take = (uint32_t)ctx->gpr[3] != 0;
        }
        if (take) {
            ctx->gpr[3] = p + 0x14E0;
            ctx->gpr[4] = b;
            D3_CALL(M, ctx, 01454F38);
        }
        ctx->gpr[1] = sp;
        clear<M>(b);
        if (take) return;
    }
}
template void d3_NextRequest<MemDirect>(ppu_context*);
template void d3_NextRequest<MemOverlay>(ppu_context*);
