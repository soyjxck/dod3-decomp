// D3FN 000D5048 ScriptArrayElement ret=r3 depth=1
// UObject::execDynArrayElement (opcode 10): array[index]. The script loop does the plainest case itself (array_element in
// d3/script_vm.h) and calls this for the others, as do native functions that work out their parameters.
// Done here: an index and an array that are found by reading memory only (variables, also of other objects, numbers, a
// byte turned into a number), when the index is in the array. Everything else goes to the lifted body, which starts anew:
// nothing is written before that is known. The three globals that the parts of the expression set on the way are set
// again by the end, so only their last values are written.
// The functions the header calls, for try.py, which looks for them here:
//   D3_CALL(M, ctx, 000C8ED4) D3_CALL(M, ctx, 000D3114) D3_CALL(M, ctx, 000D2D1C) D3_CALL(M, ctx, 000179BC)
//   D3_CALL(M, ctx, 0002F0D4) D3_CALL(M, ctx, 00012538) D3_CALL(M, ctx, 008EBD40) D3_CALL(M, ctx, 00E9A588)
//   D3_CALL(M, ctx, 00E99F54) D3_CALL(M, ctx, 00011C30) D3_CALL(M, ctx, 000CF9F0)
#include "d3/script_vm.h"
#include "d3/gcm.h"

D3_LIFTED_DECL(000D5048);

namespace {
using namespace d3vm;

// Does the opcode still have the function it stands for?
template <class M> inline bool holds(uint32_t op, uint32_t descriptor) { return M::r64(kNatives + op * 8) == (uint64_t)descriptor << 32; }

// A variable: its property and its address. `code` moves past it.
template <class M> inline bool variable(uint32_t fr, uint32_t obj, uint32_t& code, uint32_t& prop, uint32_t& at)
{
    uint32_t c = code;
    for (int depth = 0; depth < 4; depth++) {
        switch (M::r8(c)) {
        case 0x00:
            if (!holds<M>(0x00, 0x0192D4C0)) return false;
            prop = M::r32(c + 5);
            at = M::r32(fr + fLocals) + M::r32(prop + pOffset);
            code = c + 9;
            return true;
        case 0x01:
            if (!holds<M>(0x01, 0x0192D4C8)) return false;
            prop = M::r32(c + 5);
            at = obj + M::r32(prop + pOffset);
            code = c + 9;
            return true;
        case 0x19: {                                        // of another object: that object, 11 bytes, the rest
            if (!holds<M>(0x19, 0x0192D5F8)) return false;
            c++;
            if (M::r8(c) == 0x19) {                         // (one level more: a.b.c)
                if (!holds<M>(0x01, 0x0192D4C8)) return false;
                uint32_t p, a;
                if (!variable<M>(fr, obj, c, p, a)) return false;
                const uint32_t vt = M::r32(p);
                if ((vt != kVtObject && vt != kVtClass) || M::r32(p + pDim) != 1) return false;
                if (!(obj = M::r32(a))) return false;
            } else {
                const uint32_t op = M::r8(c);
                if (op > 1 || !holds<M>(op, op ? 0x0192D4C8 : 0x0192D4C0)) return false;
                const uint32_t p = M::r32(c + 5), vt = M::r32(p);
                if ((vt != kVtObject && vt != kVtClass) || M::r32(p + pDim) != 1) return false;
                obj = M::r32((op ? obj : M::r32(fr + fLocals)) + M::r32(p + pOffset));
                if (!obj) return false;
                c += 9;
            }
            c += 11;
            continue;
        }
        default: return false;
        }
    }
    return false;
}

template <class M> inline bool number(uint32_t fr, uint32_t& code, int32_t& v)
{
    uint32_t prop, at;
    switch (M::r8(code)) {
    case 0x00: case 0x01: case 0x19:
        if (!variable<M>(fr, M::r32(fr + fObject), code, prop, at)) return false;
        if (M::r32(prop) != kVtInt || M::r32(prop + pDim) != 1) return false;
        v = (int32_t)M::r32(at);
        return true;
    case 0x1D:
        if (!holds<M>(0x1D, 0x0192D660)) return false;
        v = (int32_t)M::r32(code + 1);
        code += 5;
        return true;
    case 0x2C:
        if (!holds<M>(0x2C, 0x0192D6D0)) return false;
        v = M::r8(code + 1);
        code += 2;
        return true;
    case 0x25:
        if (!holds<M>(0x25, 0x0192D6A0)) return false;
        v = 0;
        code += 1;
        return true;
    case 0x26:
        if (!holds<M>(0x26, 0x0192D6A8)) return false;
        v = 1;
        code += 1;
        return true;
    case 0x38: {                                            // a byte as a number
        if (!holds<M>(0x38, 0x0192D6E8) || M::r64(kCasts + M::r8(code + 1) * 8) != 0x0192D6F8ull << 32) return false;
        code += 2;
        if (M::r8(code) == 0x24) {
            if (!holds<M>(0x24, 0x0192D698)) return false;
            v = M::r8(code + 1);
            code += 2;
            return true;
        }
        if (!variable<M>(fr, M::r32(fr + fObject), code, prop, at)) return false;
        if (M::r32(prop) != kVtByte || M::r32(prop + pDim) != 1) return false;
        v = M::r8(at);
        return true;
    }
    }
    return false;
}
}  // namespace

template <class M> void d3_ScriptArrayElement(ppu_context* ctx)
{
    const uint64_t sp = ctx->gpr[1];
    const uint32_t obj = (uint32_t)ctx->gpr[3], fr = (uint32_t)ctx->gpr[4], out = (uint32_t)ctx->gpr[5];
    uint32_t code = M::r32(fr + fCode), prop, array;
    int32_t index;
    if (!number<M>(fr, code, index) || !variable<M>(fr, obj, code, prop, array) || !array || index < 0 || index >= (int32_t)M::r32(array + 4))
        return D3_LIFTED(M, ctx, 000D5048);
    const uint32_t inner = M::r32(prop + pStruct), size = M::r32(inner + pElementSize);
    const uint32_t at = M::r32(array) + (uint32_t)index * size;
    M::w32(fr + fCode, code);
    M::w32(kGProperty, prop);
    M::w32(kGPropObject, obj);
    M::w32(kGPropAddr, at);
    // r3 as the original leaves it: 0x01980000, or what CopySingleValue leaves (the value; inner for a float; out for a struct)
    ctx->gpr[3] = 0x01980000;
    if (!out) return;
    const uint32_t vt = M::r32(inner);
    ctx->gpr[3] = vt == kVtFloat ? inner : vt == kVtByte ? (uint32_t)M::r8(at) : vt == kVtStruct ? out : M::r32(at);
    switch (vt) {
    case kVtInt: case kVtFloat: case kVtObject: case kVtClass: M::w32(out, M::r32(at)); return;
    case kVtByte: M::w8(out, M::r8(at)); return;
    case kVtStruct:
        if (M::r32(inner + pFlags) & CPF_NeedCtor) break;
        move_small<M>(out, at, size);
        return;
    }
    ctx->gpr[3] = inner;
    ctx->gpr[4] = out;
    ctx->gpr[5] = at;
    ctx->gpr[6] = ctx->gpr[7] = ctx->gpr[8] = 0;
    call_code<M>(ctx, (uint32_t)sp - 0x110, M::r32(M::r32(vt + vCopyOne)));
    ctx->gpr[1] = sp;
}
template void d3_ScriptArrayElement<MemDirect>(ppu_context*);
template void d3_ScriptArrayElement<MemOverlay>(ppu_context*);
