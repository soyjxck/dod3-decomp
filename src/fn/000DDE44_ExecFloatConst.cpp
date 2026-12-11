// D3FN 000DDE44 ExecFloatConst ret=r3,f1
// UObject::execFloatConst (opcode 0x1E) (object, stack, result): the four bytes after the opcode (unaligned) are the
// float, written to the result; the stack's code (0x18) moves past them. As the original leaves them: r3 = the new
// code pointer, f1 = the float (loaded as a single).
#include "cpu/decomp.h"

template <class M> void d3_ExecFloatConst(ppu_context* ctx)
{
    const uint32_t stack = (uint32_t)ctx->gpr[4], result = (uint32_t)ctx->gpr[5];
    const uint32_t code = M::r32(stack + 0x18);
    const uint32_t v = (uint32_t)M::r8(code) << 24 | (uint32_t)M::r8(code + 1) << 16 | (uint32_t)M::r8(code + 2) << 8 |
                       M::r8(code + 3);
    M::w32(stack + 0x18, code + 4);
    M::w32(result, v);
    float fv;
    memcpy(&fv, &v, 4);
    ctx->gpr[3] = (uint64_t)code + 4;
    ctx->fpr[1] = (double)fv;
}
template void d3_ExecFloatConst<MemDirect>(ppu_context*);
template void d3_ExecFloatConst<MemOverlay>(ppu_context*);
