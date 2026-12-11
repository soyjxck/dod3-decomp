// D3FN 00359E18 TickBlend ret=none unused=r3,f1 depth=3
// UAnimNodeBlend::TickAnim: the blend between the two children goes on, then the children's weights.
// r3 and f1 stay unused=, not proven: the last child-weight call's leftovers, inlined in d3/anim_tree.h. Its callers are virtual; none is known to read it.
#include "d3/anim_tree.h"
// D3ALSO 0034F9B0
template <class M> void d3_TickBlend(ppu_context* ctx) { d3_tick_blend<M>(ctx, (uint32_t)ctx->gpr[3], (float)ctx->fpr[1]); }
template void d3_TickBlend<MemDirect>(ppu_context*);
template void d3_TickBlend<MemOverlay>(ppu_context*);
