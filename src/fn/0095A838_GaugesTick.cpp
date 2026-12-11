// D3FN 0095A838 GaugesTick ret=none unused=r3,f1 depth=4
// A pawn's gauges over time (src/d3/pawn_status.h).
// f1: scratch of the gauge checks/virtuals the original ends on, inside pawn_status.h's gauges_tick; not reachable natively (Mac's liveness pass to prove unused)
#include "d3/pawn_status.h"
// D3ALSO 009981E0 00959CAC 0095B308 0095B400 00A63E20 00A63E6C 0093A430
template <class M> void d3_GaugesTick(ppu_context* ctx) { d3pawn::gauges_tick<M>(ctx, (uint32_t)ctx->gpr[3]); }
template void d3_GaugesTick<MemDirect>(ppu_context*);
template void d3_GaugesTick<MemOverlay>(ppu_context*);
