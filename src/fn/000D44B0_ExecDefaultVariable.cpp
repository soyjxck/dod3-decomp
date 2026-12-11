// D3FN 000D44B0 ExecDefaultVariable ret=r3 depth=2
// UObject::execDefaultVariable (script opcode 0x02) (object, stack, result): the property (the 8-byte reference at the
// stack's code pointer 0x18, which moves past it) becomes GProperty (0197FFB4); its data is read from the object itself
// when the object is a class default (flag 0x200 of its 64-bit flags at 8), else from its archetype (0x38) when the
// property's offset (0x54) lies within that one's class size (0x34 -> 0x48), else from the class's default object
// (00031748 (class 0x34, 0)). GPropObject (0197FFD8) = 0, GPropAddr (0197FFD4) = the data's address, and with a result
// the property's CopyCompleteValue (virtual 0x15C: property, result, address, 0, 0, 0).
// r3 is left with that call's r3, or without a result with the property (GProperty as last read), as the original.
// D3ALSO 00031748
#include "cpu/decomp.h"

template <class M> void d3_ExecDefaultVariable(ppu_context* ctx)
{
    const uint32_t obj = (uint32_t)ctx->gpr[3], st = (uint32_t)ctx->gpr[4], result = (uint32_t)ctx->gpr[5];
    const uint32_t code = M::r32(st + 0x18);
    const uint32_t prop0 = M::r32(code + 4);
    M::w32(st + 0x18, code + 8);
    M::w32(0x0197FFB4, prop0);
    const uint64_t entry = ctx->gpr[1];
    uint32_t base, prop = prop0;
    if (M::r32(obj + 0xC) & 0x200) base = obj;
    else {
        const uint32_t arch = M::r32(obj + 0x38);
        if ((int32_t)M::r32(prop + 0x54) < (int32_t)M::r32(M::r32(arch + 0x34) + 0x48)) base = arch;
        else {
            ctx->gpr[1] = entry - 0x80;
            ctx->gpr[3] = M::r32(obj + 0x34);
            ctx->gpr[4] = 0;
            D3_CALL(M, ctx, 00031748);
            ctx->gpr[1] = entry;
            base = (uint32_t)ctx->gpr[3];
            prop = M::r32(0x0197FFB4);
        }
    }
    const uint32_t addr = base + M::r32(prop + 0x54);
    M::w32(0x0197FFD8, 0);
    M::w32(0x0197FFD4, addr);
    if (!result) {
        ctx->gpr[3] = prop;
        return;
    }
    const uint32_t f = M::r32(M::r32(M::r32(prop) + 0x15C));
    ctx->gpr[1] = entry - 0x80;
    ctx->gpr[3] = prop;
    ctx->gpr[4] = result;
    ctx->gpr[5] = addr;
    ctx->gpr[6] = 0;
    ctx->gpr[7] = 0;
    ctx->gpr[8] = 0;
    d3_icall<M>(ctx, f);
    ctx->gpr[1] = entry;
}
template void d3_ExecDefaultVariable<MemDirect>(ppu_context*);
template void d3_ExecDefaultVariable<MemOverlay>(ppu_context*);
