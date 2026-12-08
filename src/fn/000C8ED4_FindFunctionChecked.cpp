// D3FN 000C8ED4 FindFunctionChecked ret=r3 depth=2
// UObject::FindFunctionChecked(FName, UBOOL Global): FindFunction, and the error "Failed to find function %s in %s" if
// there is none (the lifted body's work: nothing is written before it). The engine's event functions call it before each
// ProcessEvent.
// The functions the header calls, for try.py, which looks for them here:
//   D3_CALL(M, ctx, 00012538) D3_CALL(M, ctx, 008EBD40) D3_CALL(M, ctx, 00E9A588) D3_CALL(M, ctx, 00E99F54)
//   D3_CALL(M, ctx, 00011C30) D3_CALL(M, ctx, 0002F0D4) D3_CALL(M, ctx, 000179BC) D3_CALL(M, ctx, 000CF9F0)
#include "d3/gcm.h"
#include "d3/script_vm.h"
D3_LIFTED_DECL(000C8ED4);

template <class M> void d3_FindFunctionChecked(ppu_context* ctx)
{
    const uint32_t obj = (uint32_t)ctx->gpr[3];
    const uint64_t name = ctx->gpr[4];
    uint32_t f = 0;
    if (!(uint32_t)ctx->gpr[5]) {
        const d3vm::Kept* kept;
        f = d3vm::find_function<M>(obj, name, kept);
    } else if (const uint32_t cls = M::r32(obj + d3vm::oClass)) {
        f = d3vm::find_in<M>(cls, name);
    }
    if (__builtin_expect(!f, 0)) return D3_LIFTED(M, ctx, 000C8ED4);
    ctx->gpr[3] = f;
}
template void d3_FindFunctionChecked<MemDirect>(ppu_context*);
template void d3_FindFunctionChecked<MemOverlay>(ppu_context*);
