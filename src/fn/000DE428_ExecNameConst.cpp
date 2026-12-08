// D3FN 000DE428 ExecNameConst ret=none state=wip
// UObject::execNameConst (script opcode 0x21) (object, stack, result): the 8-byte FName at the stack's code pointer
// (0x18; read a byte at a time, as it need not be aligned) to the result, and the code pointer moved past it.
#include "cpu/decomp.h"

template <class M> void d3_ExecNameConst(ppu_context* ctx)
{
    const uint32_t st = (uint32_t)ctx->gpr[4], res = (uint32_t)ctx->gpr[5], code = M::r32(st + 0x18);
    const auto word = [&](uint32_t at) {
        return (uint32_t)M::r8(at) << 24 | (uint32_t)M::r8(at + 1) << 16 | (uint32_t)M::r8(at + 2) << 8 | M::r8(at + 3);
    };
    const uint32_t lo = word(code), hi = word(code + 4);
    M::w32(st + 0x18, code + 8);
    M::w32(res, lo);
    M::w32(res + 4, hi);
}
template void d3_ExecNameConst<MemDirect>(ppu_context*);
template void d3_ExecNameConst<MemOverlay>(ppu_context*);
