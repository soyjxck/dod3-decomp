// D3FN 000DA5C8 ExecEmptyParmValue ret=none state=wip
// UObject::execEmptyParmValue (script opcode 0x4A): the three words of the script VM's last property (0197FFD8,
// 0197FFD4, 0197FFB4) cleared and flag 2 set in its flags at 019AD608.
#include "cpu/decomp.h"

template <class M> void d3_ExecEmptyParmValue(ppu_context* ctx)
{
    const uint32_t f = M::r32(0x019AD608);
    M::w32(0x0197FFD8, 0);
    M::w32(0x0197FFD4, 0);
    M::w32(0x0197FFB4, 0);
    M::w32(0x019AD608, f | 2);
}
template void d3_ExecEmptyParmValue<MemDirect>(ppu_context*);
template void d3_ExecEmptyParmValue<MemOverlay>(ppu_context*);
