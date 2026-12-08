// D3FN 0135D968 DrawProxyTeardownC ret=none depth=2 state=wip
// (object) (1 caller, 0076B160; render thread): d3/draw_proxy_teardown.h with vtable 016D3788 (the drawing policy
// factory of 01363B04).
// D3ALSO 005F6DE8 00010230
#include "d3/draw_proxy_teardown.h"

template <class M> void d3_DrawProxyTeardownC(ppu_context* ctx)
{
    draw_proxy::teardown<M>(ctx, (uint32_t)ctx->gpr[3], 0x016D3788u);
}
template void d3_DrawProxyTeardownC<MemDirect>(ppu_context*);
template void d3_DrawProxyTeardownC<MemOverlay>(ppu_context*);
