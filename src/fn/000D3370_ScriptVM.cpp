// D3FN 000D3370 ScriptCallFunction ret=none unused=r3 depth=1
// D3FN 000D2E80 ScriptProcessInternal ret=none unused=r3 depth=1
// D3FN 000D0160 ScriptProcessEvent ret=none unused=r3 depth=1
// D3FN 000D439C ScriptLocalVariable ret=r3 depth=1
// D3FN 000D4428 ScriptInstanceVariable ret=r3 depth=1
// D3FN 000DAB60 ScriptJumpIfNot ret=none unused=r3 depth=1
// D3FN 000DBE88 ScriptContext ret=none unused=r3 depth=1
// D3FN 000DD394 ScriptStructMember ret=none unused=r3 depth=1
// D3FN 000DA1E4 ScriptBoolVariable ret=r3 depth=1
// D3FN 000DC3B4 ScriptVirtualFunction ret=r3 depth=1
// D3FN 000DC46C ScriptFinalFunction ret=r3 depth=1
// D3FN 000DB038 ScriptLet ret=none unused=r3 depth=1
// D3FN 000DB6C8 ScriptLetBool ret=none unused=r3 depth=1
// D3FN 000DE4F8 ScriptDynamicCast ret=none unused=r3 depth=1
// D3FN 000E9D2C ScriptAndAnd ret=r3 depth=1
// D3FN 000EA030 ScriptOrOr ret=r3 depth=1
// D3FN 000E9968 ScriptNot ret=r3 depth=1
// D3FN 000EBF78 ScriptEqualObject ret=r3 depth=1
// D3FN 000EC0C0 ScriptNotEqualObject ret=r3 depth=1
// D3FN 000DEA28 ScriptPrimitiveCast ret=none unused=r3 depth=1
//
// r3 stays unused=, not proven, for ProcessInternal, ProcessEvent, JumpIfNot, Context, StructMember, Let, LetBool,
// DynamicCast and PrimitiveCast: the original leaves a nested opcode's or a callee's leftover there, which the
// interpreter in d3/script_vm.h runs inline and does not track. Their callers are the interpreter and natives' parameter
// steps; none is known to read r3.
//
// CallFunction, ProcessInternal, Context, VirtualFunction and FinalFunction: try.py cannot say PASS for four of them
// (FinalFunction passes), and the game's check finds some calls differ. Every differing byte is a leftover of the stack:
// a test ran the native body with two different fillings of the dead stack, and over both sets of
// recordings (7,671 calls of the four in the newer set, 634 of them differing) 12,480 of the 12,504 differing bytes
// followed the filling in both runs, the other 24 in one run (there the leftover was the filling's byte by chance), and
// nothing else differed. The lifted code writes them in the canvas's transform stack: 0063E0CC (pushing a transform),
// 005F8FC4 and 005FA958 (copying one into a batch) copy 80 bytes of which the last 12 are what the frame held (canvas.h:
// "12 bytes nobody sets"). Nothing reads them: a transform is its matrix and its checksum.
//
// The script interpreter in one piece: UObject::CallFunction, ProcessInternal and ProcessEvent, and the opcodes that are
// run most. Inside, one calls the other directly (src/d3/script_vm.h); the functions here are the ways in from code that
// is not in it: native functions that work out their parameters, and the engine's ProcessEvent calls.
//
// An opcode is called with its object (r3), the script frame (r4) and where the result goes (r5, 0: not wanted).
// The functions the header calls, for try.py, which looks for them here:
//   D3_CALL(M, ctx, 000C8ED4) D3_CALL(M, ctx, 000D3114) D3_CALL(M, ctx, 000D2D1C) D3_CALL(M, ctx, 000179BC)
//   D3_CALL(M, ctx, 0002F0D4) D3_CALL(M, ctx, 00012538) D3_CALL(M, ctx, 008EBD40) D3_CALL(M, ctx, 00E9A588)
//   D3_CALL(M, ctx, 00E99F54) D3_CALL(M, ctx, 00011C30) D3_CALL(M, ctx, 000CF9F0)
#include "d3/script_vm.h"

using namespace d3vm;

namespace {
// For the check only: the dead stack is filled with junk. Some lifted natives load 16 bytes of their stack to use 4 of
// them, and the other 12 were left there by the frames of the original interpreter, which are not written here.
template <class M> inline void junk_stack(uint32_t sp)
{
    if constexpr (M::overlay) M::fill(sp - 0x3000, 0x5A, 0x3000);
}
// An opcode's way in: `f` takes (stack pointer, object, frame, place in the bytecode, result) and gives the place after.
template <class M, class F> inline void entry(ppu_context* ctx, F f)
{
    const uint64_t sp = ctx->gpr[1];
    junk_stack<M>((uint32_t)sp);
    const uint32_t obj = (uint32_t)ctx->gpr[3], fr = (uint32_t)ctx->gpr[4];
    ToMem out{ (uint32_t)ctx->gpr[5] };
    const uint32_t code = f((uint32_t)sp, obj, fr, M::r32(fr + fCode), out);
    M::w32(fr + fCode, code);
    ctx->gpr[1] = sp;
}
// r3 as the original's LocalVariable and InstanceVariable leave it, read after the opcode: with no result wanted the
// property; else what the property's CopyCompleteValue left: the result's place (int, float, byte, a struct without a
// constructor: memcpy's answer), the count (object, class, string), the name's number (one name) or the property (more).
// Any other kind was copied by the guest's own call, and the r3 it left stays.
template <class M> inline void r3_variable(ppu_context* ctx, uint32_t out)
{
    const uint32_t prop = M::r32(kGProperty), vt = M::r32(prop), dim = M::r32(prop + pDim);
    if (!out) ctx->gpr[3] = prop;
    else if (vt == kVtInt || vt == kVtFloat || vt == kVtByte || (vt == kVtStruct && !(M::r32(prop + pFlags) & CPF_NeedCtor))) ctx->gpr[3] = out;
    else if (vt == kVtObject || vt == kVtClass || vt == kVtStr) ctx->gpr[3] = dim;
    else if (vt == kVtName) ctx->gpr[3] = dim == 1 ? M::r32(M::r32(kGPropAddr) + 4) : prop;
}
// r3 as the original's BoolVariable leaves it: 0x01980000 (the globals' high half) with no result wanted, else the
// variable's word masked by its bit (not made 0 or 1), or 0 when there is no variable.
template <class M> inline void r3_bool_variable(ppu_context* ctx, uint32_t out)
{
    const uint32_t at = M::r32(kGPropAddr);
    ctx->gpr[3] = !out ? 0x01980000u : at ? M::r32(at) & M::r32(M::r32(kGProperty) + pMask) : 0u;
}
}  // namespace

template <class M> void d3_ScriptCallFunction(ppu_context* ctx)
{
    const uint64_t sp = ctx->gpr[1];
    junk_stack<M>((uint32_t)sp);
    const uint32_t fr = (uint32_t)ctx->gpr[4];
    const uint32_t code = call_function<M>(ctx, (uint32_t)sp, (uint32_t)ctx->gpr[3], fr, M::r32(fr + fCode), (uint32_t)ctx->gpr[5], (uint32_t)ctx->gpr[6]);
    M::w32(fr + fCode, code);
    ctx->gpr[1] = sp;
}
template <class M> void d3_ScriptProcessInternal(ppu_context* ctx)
{
    const uint64_t sp = ctx->gpr[1];
    junk_stack<M>((uint32_t)sp);
    process_internal<M>(ctx, (uint32_t)sp, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], (uint32_t)ctx->gpr[5]);
    ctx->gpr[1] = sp;
}
template <class M> void d3_ScriptProcessEvent(ppu_context* ctx)
{
    const uint64_t sp = ctx->gpr[1];
    junk_stack<M>((uint32_t)sp);
    process_event<M>(ctx, (uint32_t)sp, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], (uint32_t)ctx->gpr[5]);
    ctx->gpr[1] = sp;
}

// After CALL, the statements given after it (if any) set r3 as the original leaves it; in_fr and in_out are the frame
// (r4) and where the result goes (r5) as they came in.
#define OPCODE(NAME, CALL, ...)                                                                                                  \
    template <class M> void d3_##NAME(ppu_context* ctx)                                                                          \
    {                                                                                                                            \
        [[maybe_unused]] const uint32_t in_fr = (uint32_t)ctx->gpr[4], in_out = (uint32_t)ctx->gpr[5];                         \
        entry<M>(ctx, [ctx](uint32_t sp, uint32_t obj, uint32_t fr, uint32_t code, ToMem& out) -> uint32_t { return CALL; });     \
        __VA_ARGS__                                                                                                              \
    }                                                                                                                            \
    template void d3_##NAME<MemDirect>(ppu_context*);                                                                            \
    template void d3_##NAME<MemOverlay>(ppu_context*);

// LocalVariable, InstanceVariable: r3 is the property, or what its copy left (r3_variable above).
OPCODE(ScriptLocalVariable, op_local<M>(ctx, sp, obj, fr, code, out), r3_variable<M>(ctx, in_out);)
OPCODE(ScriptInstanceVariable, op_instance<M>(ctx, sp, obj, fr, code, out), r3_variable<M>(ctx, in_out);)
OPCODE(ScriptJumpIfNot, op_jump_if_not<M>(ctx, sp, obj, fr, code, out))
OPCODE(ScriptContext, op_context<M>(ctx, sp, obj, fr, code, out))
OPCODE(ScriptStructMember, op_struct_member<M>(ctx, sp, obj, fr, code, out))
// BoolVariable: r3 is 0x01980000, or the variable's masked word (r3_bool_variable above).
OPCODE(ScriptBoolVariable, op_bool_variable<M>(ctx, sp, obj, fr, code, out), r3_bool_variable<M>(ctx, in_out);)
// VirtualFunction, FinalFunction: r3 is what CallFunction leaves, always 0x019B0000 (GRuntimeUCFlags' high half).
OPCODE(ScriptVirtualFunction, op_virtual_function<M>(ctx, sp, obj, fr, code, out), ctx->gpr[3] = 0x019B0000;)
OPCODE(ScriptFinalFunction, op_final_function<M>(ctx, sp, obj, fr, code, out), ctx->gpr[3] = 0x019B0000;)
OPCODE(ScriptLet, op_let<M>(ctx, sp, fr, code))
OPCODE(ScriptLetBool, op_let_bool<M>(ctx, sp, fr, code))
OPCODE(ScriptDynamicCast, op_dynamic_cast<M>(ctx, sp, obj, fr, code, out))
// AndAnd: r3 is the place in the bytecode after it, as written to the frame.
OPCODE(ScriptAndAnd, (op_and_or<M, ToMem, false>(ctx, sp, obj, fr, code, out)), ctx->gpr[3] = M::r32(in_fr + fCode);)
// OrOr, Not, EqualObject, NotEqualObject: r3 is the result (0 or 1), as written to where the result goes.
OPCODE(ScriptOrOr, (op_and_or<M, ToMem, true>(ctx, sp, obj, fr, code, out)), ctx->gpr[3] = M::r32(in_out);)
OPCODE(ScriptNot, op_not<M>(ctx, sp, obj, fr, code, out), ctx->gpr[3] = M::r32(in_out);)
OPCODE(ScriptEqualObject, op_binary<M>(ctx, sp, fr, code, out, [](uint32_t a, uint32_t b) -> uint32_t { return a == b; }), ctx->gpr[3] = M::r32(in_out);)
OPCODE(ScriptNotEqualObject, op_binary<M>(ctx, sp, fr, code, out, [](uint32_t a, uint32_t b) -> uint32_t { return a != b; }), ctx->gpr[3] = M::r32(in_out);)
OPCODE(ScriptPrimitiveCast, op_cast<M>(ctx, sp, obj, fr, code, out))

template void d3_ScriptCallFunction<MemDirect>(ppu_context*);
template void d3_ScriptCallFunction<MemOverlay>(ppu_context*);
template void d3_ScriptProcessInternal<MemDirect>(ppu_context*);
template void d3_ScriptProcessInternal<MemOverlay>(ppu_context*);
template void d3_ScriptProcessEvent<MemDirect>(ppu_context*);
template void d3_ScriptProcessEvent<MemOverlay>(ppu_context*);
