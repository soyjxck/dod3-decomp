// D3FN 000B43A4 RingReadable ret=r3 state=wip
// (ring, &start, &bytes): the render command ring's reader (the rendering thread): what can be read now. The writer's
// position (8) is read before the reader's own (0x10), with the original's lwsync between them. When the reader is at
// the end of the used part (4) behind the writer, it goes back to the start (0). 1 and { position, bytes up to the
// writer or the used end } when there is something, else 0.
#include "cpu/decomp.h"

template <class M> void d3_RingReadable(ppu_context* ctx)
{
    const uint32_t ring = (uint32_t)ctx->gpr[3], at = (uint32_t)ctx->gpr[4], bytes = (uint32_t)ctx->gpr[5];
    const uint32_t write = M::r32(ring + 8);
    __atomic_thread_fence(__ATOMIC_ACQUIRE);    // lwsync
    uint32_t end;
    if (!(write < M::r32(ring + 0x10))) end = write;
    else {
        end = M::r32(ring + 4);
        if (M::r32(ring + 0x10) == end) {
            end = write;
            M::w32(ring + 0x10, M::r32(ring));
        }
    }
    if (!(M::r32(ring + 0x10) < end)) {
        ctx->gpr[3] = 0;
        return;
    }
    M::w32(at, M::r32(ring + 0x10));
    M::w32(bytes, end - M::r32(ring + 0x10));
    ctx->gpr[3] = 1;
}
template void d3_RingReadable<MemDirect>(ppu_context*);
template void d3_RingReadable<MemOverlay>(ppu_context*);
