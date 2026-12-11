// D3FN 000DEC5C ExecByteToFloat ret=r3,f1 depth=2
// UObject::execByteToFloat (-, stack, result): the byte expression evaluated as the original does it, through GNatives
// (019BF2F0: { function, this adjust } by opcode; an odd function value is a virtual slot + 1 of the stack's object)
// into a byte in the frame at 0x70, then *result = that byte as a float. As the original leaves them: r3 = the byte,
// f1 = the byte as a float.
#include "cpu/decomp.h"

template <class M> void d3_ExecByteToFloat(ppu_context* ctx)
{
    const uint32_t st = (uint32_t)ctx->gpr[4], result = (uint32_t)ctx->gpr[5];
    const uint64_t entry = ctx->gpr[1];
    const uint32_t sp = (uint32_t)(entry - 0x90);
    M::w8(sp + 0x70, 0);
    const uint32_t code = M::r32(st + 0x18);
    M::w32(st + 0x18, code + 1);
    const uint32_t op = M::r8(code);
    uint32_t fn = M::r32(0x019BF2F0 + op * 8u);
    const uint32_t obj = M::r32(st + 0x14) + M::r32(0x019BF2F4 + op * 8u);
    if (fn & 1) fn = M::r32(M::r32(obj) + fn - 1);
    ctx->gpr[1] = sp;
    ctx->gpr[3] = obj;
    ctx->gpr[4] = st;
    ctx->gpr[5] = (uint64_t)sp + 0x70;
    d3_icall<M>(ctx, M::r32(fn));
    ctx->gpr[1] = entry;
    const uint32_t b = M::r8(sp + 0x70);
    d3_wf<M>(result, (float)b);
    ctx->gpr[3] = b;
    ctx->fpr[1] = (double)(float)b;
}
template void d3_ExecByteToFloat<MemDirect>(ppu_context*);
template void d3_ExecByteToFloat<MemOverlay>(ppu_context*);
