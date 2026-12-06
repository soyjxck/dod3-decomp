// D3FN 000D3370 ScriptCallFunction ret=none unused=r3 depth=1 state=wip
// D3FN 000D2E80 ScriptProcessInternal ret=none unused=r3 depth=1 state=wip
// D3FN 000D0160 ScriptProcessEvent ret=none unused=r3 depth=1
// D3FN 000D439C ScriptLocalVariable ret=none unused=r3 depth=1
// D3FN 000D4428 ScriptInstanceVariable ret=none unused=r3 depth=1
// D3FN 000DAB60 ScriptJumpIfNot ret=none unused=r3 depth=1
// D3FN 000DBE88 ScriptContext ret=none unused=r3 depth=1 state=wip
// D3FN 000DD394 ScriptStructMember ret=none unused=r3 depth=1
// D3FN 000DA1E4 ScriptBoolVariable ret=none unused=r3 depth=1
// D3FN 000DC3B4 ScriptVirtualFunction ret=none unused=r3 depth=1 state=wip
// D3FN 000DC46C ScriptFinalFunction ret=none unused=r3 depth=1 state=wip
// D3FN 000DB038 ScriptLet ret=none unused=r3 depth=1
// D3FN 000DB6C8 ScriptLetBool ret=none unused=r3 depth=1
// D3FN 000DE4F8 ScriptDynamicCast ret=none unused=r3 depth=1
// D3FN 000E9D2C ScriptAndAnd ret=none unused=r3 depth=1
// D3FN 000EA030 ScriptOrOr ret=none unused=r3 depth=1
// D3FN 000E9968 ScriptNot ret=none unused=r3 depth=1
// D3FN 000EBF78 ScriptEqualObject ret=none unused=r3 depth=1
// D3FN 000EC0C0 ScriptNotEqualObject ret=none unused=r3 depth=1
// D3FN 000DEA28 ScriptPrimitiveCast ret=none unused=r3 depth=1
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

#define OPCODE(NAME, CALL)                                                                                                       \
    template <class M> void d3_##NAME(ppu_context* ctx)                                                                          \
    {                                                                                                                            \
        entry<M>(ctx, [ctx](uint32_t sp, uint32_t obj, uint32_t fr, uint32_t code, ToMem& out) -> uint32_t { return CALL; });     \
    }                                                                                                                            \
    template void d3_##NAME<MemDirect>(ppu_context*);                                                                            \
    template void d3_##NAME<MemOverlay>(ppu_context*);

OPCODE(ScriptLocalVariable, op_local<M>(ctx, sp, obj, fr, code, out))
OPCODE(ScriptInstanceVariable, op_instance<M>(ctx, sp, obj, fr, code, out))
OPCODE(ScriptJumpIfNot, op_jump_if_not<M>(ctx, sp, obj, fr, code, out))
OPCODE(ScriptContext, op_context<M>(ctx, sp, obj, fr, code, out))
OPCODE(ScriptStructMember, op_struct_member<M>(ctx, sp, obj, fr, code, out))
OPCODE(ScriptBoolVariable, op_bool_variable<M>(ctx, sp, obj, fr, code, out))
OPCODE(ScriptVirtualFunction, op_virtual_function<M>(ctx, sp, obj, fr, code, out))
OPCODE(ScriptFinalFunction, op_final_function<M>(ctx, sp, obj, fr, code, out))
OPCODE(ScriptLet, op_let<M>(ctx, sp, fr, code))
OPCODE(ScriptLetBool, op_let_bool<M>(ctx, sp, fr, code))
OPCODE(ScriptDynamicCast, op_dynamic_cast<M>(ctx, sp, obj, fr, code, out))
OPCODE(ScriptAndAnd, (op_and_or<M, ToMem, false>(ctx, sp, obj, fr, code, out)))
OPCODE(ScriptOrOr, (op_and_or<M, ToMem, true>(ctx, sp, obj, fr, code, out)))
OPCODE(ScriptNot, op_not<M>(ctx, sp, obj, fr, code, out))
OPCODE(ScriptEqualObject, op_binary<M>(ctx, sp, fr, code, out, [](uint32_t a, uint32_t b) -> uint32_t { return a == b; }))
OPCODE(ScriptNotEqualObject, op_binary<M>(ctx, sp, fr, code, out, [](uint32_t a, uint32_t b) -> uint32_t { return a != b; }))
OPCODE(ScriptPrimitiveCast, op_cast<M>(ctx, sp, obj, fr, code, out))

template void d3_ScriptCallFunction<MemDirect>(ppu_context*);
template void d3_ScriptCallFunction<MemOverlay>(ppu_context*);
template void d3_ScriptProcessInternal<MemDirect>(ppu_context*);
template void d3_ScriptProcessInternal<MemOverlay>(ppu_context*);
template void d3_ScriptProcessEvent<MemDirect>(ppu_context*);
template void d3_ScriptProcessEvent<MemOverlay>(ppu_context*);
