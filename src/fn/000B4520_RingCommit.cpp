// D3FN 000B4520 RingCommit ret=none state=wip
// (allocation) (174 callers): when the allocation (ring 0, end 8) is still open (4), publish it: the ring's write
// position (8) set to its end and the busy word (0xC) cleared after the original's lwsync, so the reader sees the
// command's bytes first; then the allocation closed.
#include "cpu/decomp.h"

template <class M> void d3_RingCommit(ppu_context* ctx)
{
    const uint32_t a = (uint32_t)ctx->gpr[3];
    if (!M::r32(a + 4)) return;
    __atomic_thread_fence(__ATOMIC_RELEASE);    // lwsync
    const uint32_t end = M::r32(a + 8), ring = M::r32(a);
    M::w32(ring + 8, end);
    M::w32(ring + 0xC, 0);
    M::w32(a + 4, 0);
}
template void d3_RingCommit<MemDirect>(ppu_context*);
template void d3_RingCommit<MemOverlay>(ppu_context*);
