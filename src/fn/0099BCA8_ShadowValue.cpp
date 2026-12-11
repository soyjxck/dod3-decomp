// D3FN 0099BCA8 ShadowValue ret=none unused=r3,f1 depth=4
// The strength of a pawn's shadow (src/d3/pawn_fx.h).
#include "d3/pawn_fx.h"
// D3ALSO 009965D0 0020A788
// f1: the original leaves what its slot 0xD30 call left; when that is SetAllScalars (inlined in pawn_fx.h) that is the f1
// of a skipped last 0020A788, or with no instances the value it was given: which, is known only inside pawn_fx.h (Mac's
// liveness pass to prove unused)
template <class M> void d3_ShadowValue(ppu_context* ctx) { d3pawn::shadow_value<M>(ctx, (uint32_t)ctx->gpr[3]); }
template void d3_ShadowValue<MemDirect>(ppu_context*);
template void d3_ShadowValue<MemOverlay>(ppu_context*);
