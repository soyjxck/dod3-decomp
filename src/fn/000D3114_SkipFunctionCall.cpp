// D3FN 000D3114 SkipFunctionCall ret=none depth=2 state=wip
// (-, stack, result, function): a script call that is not made (a delegate with nothing bound): its parameters are
// still evaluated, into a zeroed frame of the function's parameter size made on the guest stack (alloca, as the
// original), each by its opcode's native (GNatives; GPropAddr and GPropObject cleared first; an out parameter gets no
// address), up to EX_EndFunctionParms, which is skipped. The parameters needing destruction (the constructor link,
// all but out parameters) are destroyed (vtable slot 0x168), then the return value: destroyed when it needs it, and
// zeroed (element size times array size).
// D3ALSO 000D2D1C 00EA3AD8
#include "cpu/decomp.h"

namespace {
enum : uint32_t {
    kNatives = 0x019BF2F0,              // { function, adjust } per opcode
    kPropAddr = 0x0197FFD4, kPropObject = 0x0197FFD8,
    kEndFunctionParms = 22,
    fSize = 0x48, fChildren = 0x44, fConstructorLink = 0x64,       // the function
    pNext = 0x3C, pFlags = 0x48, pOffset = 0x54, pConstructorNext = 0x5C, pElementSize = 0x40, pArrayDim = 0x44,
    sObject = 0x14, sCode = 0x18,       // the stack frame
};
}  // namespace

template <class M> void d3_SkipFunctionCall(ppu_context* ctx)
{
    const uint32_t stack = (uint32_t)ctx->gpr[4], result = (uint32_t)ctx->gpr[5], func = (uint32_t)ctx->gpr[6];
    const uint64_t entry = ctx->gpr[1];
    uint64_t sp = entry - 0xD0;
    uint32_t frame = 0;
    const uint32_t size = M::r32(func + fSize);
    if (size) {
        sp = (uint32_t)(sp - ((((size + 7) & ~7u) + 127) & ~15u));
        M::w64((uint32_t)sp, entry);
        frame = (uint32_t)sp + 112;
        M::fill(frame, 0, size);
    }
    uint32_t code = M::r32(stack + sCode);
    for (uint32_t prop = M::r32(func + fChildren); M::r8(code) != kEndFunctionParms; prop = M::r32(prop + pNext)) {
        M::w32(kPropAddr, 0);
        M::w32(kPropObject, 0);
        const uint32_t addr = M::r64(prop + pFlags) & 0x100 ? 0 : M::r32(prop + pOffset) + frame;
        M::w32(stack + sCode, code + 1);
        const uint32_t op = M::r8(code);
        const uint32_t self = M::r32(stack + sObject) + M::r32(kNatives + 4 + op * 8), fn = M::r32(kNatives + op * 8);
        const uint32_t desc = fn & 1 ? M::r32(M::r32(self) + fn - 1) : fn;
        ctx->gpr[1] = sp;
        ctx->gpr[3] = self;
        ctx->gpr[4] = stack;
        ctx->gpr[5] = addr;
        d3_icall<M>(ctx, M::r32(desc));
        code = M::r32(stack + sCode);
    }
    M::w32(stack + sCode, code + 1);
    for (uint32_t p = M::r32(func + fConstructorLink); p; p = M::r32(p + pConstructorNext)) {
        if (M::r64(p + pFlags) & 0x100) continue;
        ctx->gpr[1] = sp;
        ctx->gpr[3] = p;
        ctx->gpr[4] = (uint32_t)(M::r32(p + pOffset) + frame);
        d3_icall<M>(ctx, M::r32(M::r32(M::r32(p) + 0x168)));
    }
    ctx->gpr[1] = sp;
    ctx->gpr[3] = func;
    D3_CALL(M, ctx, 000D2D1C);
    if (const uint32_t ret = (uint32_t)ctx->gpr[3]) {
        if (M::r64(ret + pFlags) & 0x400000) {
            ctx->gpr[1] = sp;
            ctx->gpr[3] = ret;
            ctx->gpr[4] = result;
            d3_icall<M>(ctx, M::r32(M::r32(M::r32(ret) + 0x168)));
        }
        M::fill(result, 0, M::r32(ret + pElementSize) * M::r32(ret + pArrayDim));
    }
    ctx->gpr[1] = entry;
}
template void d3_SkipFunctionCall<MemDirect>(ppu_context*);
template void d3_SkipFunctionCall<MemOverlay>(ppu_context*);
