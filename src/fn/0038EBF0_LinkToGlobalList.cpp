// D3FN 0038EBF0 LinkToGlobalList ret=r3 state=wip
// (slot 0x8 of vtable 01678870) (command { -, object 4 }): the object's link (0x20: next 0x24, previous-next 0x28)
// put at the head of the list at 01999680; returns the command's size, 8.
#include "cpu/decomp.h"

template <class M> void d3_LinkToGlobalList(ppu_context* ctx)
{
    const uint32_t o = M::r32((uint32_t)ctx->gpr[3] + 4);
    uint32_t head = M::r32(0x01999680);
    if (head) {
        M::w32(head + 8, o + 36);
        head = M::r32(0x01999680);
    }
    M::w32(o + 0x24, head);
    M::w32(o + 0x28, 0x01999680u);
    M::w32(0x01999680, o + 32);
    ctx->gpr[3] = 8;
}
template void d3_LinkToGlobalList<MemDirect>(ppu_context*);
template void d3_LinkToGlobalList<MemOverlay>(ppu_context*);
