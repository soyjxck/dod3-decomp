// D3FN 000B4474 RingReserve ret=r3 state=wip
// (out, ring, bytes): reserves `bytes` in a ring buffer shared with another thread (174 callers). Marks the ring busy
// (0xC = 1), rounds the size up to the ring's alignment (0x14), and takes the space after the write position (8) or, when
// that equals the end of the used part (4), from the start (0); out = { ring, start, end (no further than 4) }. Then it
// waits, reading the reader's position (0x10) again and again, while that lies within [start, end] and is not the write
// position: the original's own spin, kept step for step (each read is a fresh load). Returns the last position read.
// The ring is UE3's render command ring (FRingBuffer::AllocateSpace; callers enqueue render commands): it is shared
// between two PPU threads, the game and the rendering thread, and no SPU job reserves its lines, so direct stores
// are safe here.
#include "cpu/decomp.h"

template <class M> void d3_RingReserve(ppu_context* ctx)
{
    const uint32_t out = (uint32_t)ctx->gpr[3], ring = (uint32_t)ctx->gpr[4];
    const uint32_t bytes = (uint32_t)ctx->gpr[5];
    const uint32_t align = M::r32(ring + 0x14);
    M::w32(ring + 0xC, 1);
    M::w32(out, ring);
    const uint32_t size = (bytes + align - 1) & ~(align - 1);
    const uint32_t used_end = M::r32(ring + 4);
    const uint32_t start = M::r32(ring + 8) == used_end ? M::r32(ring) : M::r32(ring + 8);
    uint32_t end = start + size;
    M::w32(out + 4, start);
    if (!(used_end > end)) end = used_end;
    M::w32(out + 8, end);
    uint32_t pos;
    do pos = M::r32(ring + 0x10);
    while (pos != M::r32(ring + 8) && !(start > pos) && pos <= end);
    ctx->gpr[3] = pos;
}
template void d3_RingReserve<MemDirect>(ppu_context*);
template void d3_RingReserve<MemOverlay>(ppu_context*);
