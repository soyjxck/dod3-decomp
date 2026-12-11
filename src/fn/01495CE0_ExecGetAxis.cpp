// D3FN 01495CE0 ExecGetAxis ret=r3,f1 depth=2
// USqex03GameInput::execGetAxis (input, stack, result): the byte parameter evaluated as the original does it, through
// GNatives (0x019BF2F0: { function, this adjust } by opcode; an odd function value is a virtual slot + 1 of the stack's
// object) into a byte in the frame at 0x70; the code pointer (0x18) past the parameter end; then *result = the axis
// value at 0x290 + 4 * axis for axis 0..3, else the constant at 0008B6F0.
#include "cpu/decomp.h"

template <class M> void d3_ExecGetAxis(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3], st = (uint32_t)ctx->gpr[4], result = (uint32_t)ctx->gpr[5];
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
    M::w32(st + 0x18, M::r32(st + 0x18) + 1);
    const uint32_t axis = M::r8(sp + 0x70);
    const uint32_t src = axis <= 3 ? self + 0x290 + axis * 4 : 0x0008B6F0;
    const float v = d3_rf<M>(src);
    M::w32(result, M::r32(src));
    // Virtual slot target: the original leaves the value it stored (lfs, so the single as a double) in f1.
    ctx->fpr[1] = (double)v;
    ctx->gpr[3] = axis;   // and the axis byte it chose by (lbz, so zero-extended) in r3
}
template void d3_ExecGetAxis<MemDirect>(ppu_context*);
template void d3_ExecGetAxis<MemOverlay>(ppu_context*);
