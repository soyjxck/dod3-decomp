// D3FN 0013D9C0 MemStackAllocateNewChunk ret=r3 depth=2 state=wip
// FMemStack::AllocateNewChunk (stack, min size) (92 callers): the first unused chunk (list at 0x14) whose data size (4)
// is at least min size is taken off that list; failing that a new one is allocated, min size + 12 rounded up to the
// default chunk size (8) (unsigned division), through GMalloc (0197FFA0, created first by 008EBD40 when null) slot 8
// with alignment 8, its data size set. The chunk goes on top (0xC), Top (0) and End (4) to its data and data + size.
// Returns the chunk's data.
// D3ALSO 008EBD40
#include "cpu/decomp.h"

template <class M> void d3_MemStackAllocateNewChunk(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const int32_t min = (int32_t)ctx->gpr[4];
    uint64_t chunk = 0;
    for (uint32_t link = s + 0x14, c; (c = M::r32(link)) != 0; link = c)
        if ((int32_t)M::r32(c + 4) >= min) {
            M::w32(link, M::r32(c));
            chunk = c;
            break;
        }
    if (!chunk) {
        const uint32_t cs = M::r32(s + 8);
        const uint32_t sum = (uint32_t)min + cs + 11;
        const uint32_t size = (cs ? sum / cs : 0) * cs;
        const uint64_t entry = ctx->gpr[1];
        ctx->gpr[1] = entry - 0x90;
        uint32_t g = M::r32(0x0197FFA0);
        if (!g) {
            ctx->gpr[3] = 0;
            D3_CALL(M, ctx, 008EBD40);
            g = M::r32(0x0197FFA0);
        }
        ctx->gpr[3] = g;
        ctx->gpr[4] = size;
        ctx->gpr[5] = 8;
        d3_icall<M>(ctx, M::r32(M::r32(M::r32(g) + 8)));
        ctx->gpr[1] = entry;
        chunk = ctx->gpr[3];
        M::w32((uint32_t)chunk + 4, size - 12);
    }
    const uint32_t c = (uint32_t)chunk;
    M::w32(c, M::r32(s + 0xC));
    M::w32(s + 0xC, c);
    const uint64_t top = chunk + 8;
    M::w32(s, (uint32_t)top);
    M::w32(s + 4, (uint32_t)(top + M::r32(c + 4)));
    ctx->gpr[3] = top;
}
template void d3_MemStackAllocateNewChunk<MemDirect>(ppu_context*);
template void d3_MemStackAllocateNewChunk<MemOverlay>(ppu_context*);
