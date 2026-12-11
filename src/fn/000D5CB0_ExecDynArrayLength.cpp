// D3FN 000D5CB0 ExecDynArrayLength ret=r3 depth=2
// UObject::execDynArrayLength (object, stack, result): GProperty (0197FFB4) cleared, the array expression evaluated
// for the object through GNatives (019BF2F0: { function, this adjust } by opcode; an odd function value is a virtual
// slot + 1) with no result, GPropObject (0197FFD8) = the object; with an array at GPropAddr (0197FFD4), *result = its
// count, or without a result flag 1 of 019AD608 set. r3 is left as the original leaves it: 0x01980000 with no array,
// the count when written, else 0x019B0000.
#include "cpu/decomp.h"

template <class M> void d3_ExecDynArrayLength(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3], st = (uint32_t)ctx->gpr[4], result = (uint32_t)ctx->gpr[5];
    M::w32(0x0197FFB4, 0);
    const uint32_t code = M::r32(st + 0x18);
    M::w32(st + 0x18, code + 1);
    const uint32_t op = M::r8(code);
    uint32_t fn = M::r32(0x019BF2F0 + op * 8u);
    const uint32_t obj = self + M::r32(0x019BF2F4 + op * 8u);
    if (fn & 1) fn = M::r32(M::r32(obj) + fn - 1);
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x80;
    ctx->gpr[3] = obj;
    ctx->gpr[4] = st;
    ctx->gpr[5] = 0;
    d3_icall<M>(ctx, M::r32(fn));
    ctx->gpr[1] = sp;
    M::w32(0x0197FFD8, self);
    const uint32_t a = M::r32(0x0197FFD4);
    if (!a) {
        ctx->gpr[3] = 0x01980000;
        return;
    }
    if (result) {
        const uint32_t n = M::r32(a + 4);
        M::w32(result, n);
        ctx->gpr[3] = n;
    } else {
        M::w32(0x019AD608, M::r32(0x019AD608) | 1);
        ctx->gpr[3] = 0x019B0000;
    }
}
template void d3_ExecDynArrayLength<MemDirect>(ppu_context*);
template void d3_ExecDynArrayLength<MemOverlay>(ppu_context*);
