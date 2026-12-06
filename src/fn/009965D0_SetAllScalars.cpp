// D3FN 009965D0 SetAllScalars ret=none unused=r3,f1 depth=3
// One scalar parameter of all the material instances of a pawn (src/d3/pawn_fx.h).
#include "d3/pawn_fx.h"
// D3ALSO 0020A788 00F21610
template <class M> void d3_SetAllScalars(ppu_context* ctx) { d3pawn::set_all_scalars<M>(ctx, (uint32_t)ctx->gpr[3], ctx->gpr[4], ctx->fpr[1]); }
template void d3_SetAllScalars<MemDirect>(ppu_context*);
template void d3_SetAllScalars<MemOverlay>(ppu_context*);
