// D3FN 010483D8 ListPushNode ret=r3 state=wip
// (node, list) (4 callers): the node takes { list, the list's word 0, its word 0xC, 0, its head 0x10 } and becomes the
// head; the list's count (0x18) goes up by one and is returned.
#include "cpu/decomp.h"

template <class M> void d3_ListPushNode(ppu_context* ctx)
{
    const uint32_t n = (uint32_t)ctx->gpr[3], l = (uint32_t)ctx->gpr[4];
    const uint32_t w0 = M::r32(l);
    M::w32(n, l);
    M::w32(n + 4, w0);
    const uint32_t wc = M::r32(l + 0xC);
    M::w32(n + 0xC, 0);
    M::w32(n + 8, wc);
    M::w32(n + 0x10, M::r32(l + 0x10));
    const uint32_t c = M::r32(l + 0x18);
    M::w32(l + 0x10, n);
    M::w32(l + 0x18, c + 1);
    ctx->gpr[3] = (uint64_t)c + 1;
}
template void d3_ListPushNode<MemDirect>(ppu_context*);
template void d3_ListPushNode<MemOverlay>(ppu_context*);
