// D3FN 012A49C0 DrawProxyTeardown ret=none unused=r3 depth=2
// (object) (4 callers, render thread): d3/draw_proxy_teardown.h with vtable 016CACB8.
// D3ALSO 005F6DE8 00010230
#include "d3/draw_proxy_teardown.h"

template <class M> void d3_DrawProxyTeardown(ppu_context* ctx)
{
    draw_proxy::teardown<M>(ctx, (uint32_t)ctx->gpr[3], 0x016CACB8u);
}
template void d3_DrawProxyTeardown<MemDirect>(ppu_context*);
template void d3_DrawProxyTeardown<MemOverlay>(ppu_context*);
