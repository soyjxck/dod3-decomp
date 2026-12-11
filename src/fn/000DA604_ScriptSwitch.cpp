// D3FN 000DA604 ScriptSwitch ret=none unused=r3 depth=1
// r3 stays unused=, not proven: 1 on a matching case or the default marker's address, which the shared helper does not
// say; its callers are the interpreter and natives' parameter steps, none known to read r3.
// UObject::execSwitch (opcode 05). The script loop does the plain case itself (switch_small in d3/script_vm.h: values of
// one or four bytes); this is the same for calls that come from elsewhere. Strings and the rest go to the lifted body,
// before anything is written.
// The functions the header calls, for try.py, which looks for them here:
//   D3_CALL(M, ctx, 000C8ED4) D3_CALL(M, ctx, 000D3114) D3_CALL(M, ctx, 000D2D1C) D3_CALL(M, ctx, 000179BC)
//   D3_CALL(M, ctx, 0002F0D4) D3_CALL(M, ctx, 00012538) D3_CALL(M, ctx, 008EBD40) D3_CALL(M, ctx, 00E9A588)
//   D3_CALL(M, ctx, 00E99F54) D3_CALL(M, ctx, 00011C30) D3_CALL(M, ctx, 000CF9F0)
#include "d3/script_vm.h"
#include "d3/gcm.h"

D3_LIFTED_DECL(000DA604);

template <class M> void d3_ScriptSwitch(ppu_context* ctx)
{
    using namespace d3vm;
    const uint64_t sp = ctx->gpr[1];
    const uint32_t fr = (uint32_t)ctx->gpr[4];
    if constexpr (M::overlay) M::fill((uint32_t)sp - 0x3000, 0x5A, 0x3000);     // (see junk_stack in 000D3370_ScriptVM.cpp)
    uint32_t code = M::r32(fr + fCode);
    if (switch_small<M>(ctx, (uint32_t)sp, fr, code)) {
        M::w32(fr + fCode, code);
        ctx->gpr[1] = sp;
        return;
    }
    return D3_LIFTED(M, ctx, 000DA604);
}
template void d3_ScriptSwitch<MemDirect>(ppu_context*);
template void d3_ScriptSwitch<MemOverlay>(ppu_context*);
