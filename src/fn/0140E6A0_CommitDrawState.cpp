// D3FN 0140E6A0 CommitDrawState ret=none unused=r3 depth=2
// Before each draw: writes what changed since the last one (draw::kDirty). The vertex streams, the references and the
// pixel shader are done here, without the SPU job the game hands the pixel shader to (pixel_program.h says why that is the
// same); where there is no room, or anything is out of the ordinary, the lifted body does the rest, job and all.
#include "d3/commit_draw.h"
#include "d3/pixel_program_check.h"

D3_LIFTED_DECL(0140E6A0);

template <class M> void d3_CommitDrawState(ppu_context* ctx)
{
    if constexpr (!M::overlay)
        if (__builtin_expect(d3px::checking(), 0)) return d3px::checked_call(ctx, func_0140E6A0_lifted);
    if (!d3px::commit_draw_state<M>()) D3_LIFTED(M, ctx, 0140E6A0);
}
template void d3_CommitDrawState<MemDirect>(ppu_context*);
template void d3_CommitDrawState<MemOverlay>(ppu_context*);
