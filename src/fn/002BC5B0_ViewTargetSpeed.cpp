// D3FN 002BC5B0 ViewTargetSpeed ret=r3,f1
// The float at 0x44 of the engine object's view (the global at 01999164, its word at 0x4B0), set first to 2.2 when
// its size is not above the constant at 002BC5AC; the constant at 002BC5A8 when there is no such view.
// r3 is left as the original leaves it: the view (read again) when there is one, else the address 002BC5A8.
#include "cpu/decomp.h"
#include <math.h>

template <class M> void d3_ViewTargetSpeed(ppu_context* ctx)
{
    const uint32_t g = M::r32(0x01999164);
    const uint32_t v = g ? M::r32(g + 0x4B0) : 0;
    if (!v) {
        ctx->gpr[3] = 0x002BC5A8;
        ctx->fpr[1] = (double)d3_rf<M>(0x002BC5A8);
        return;
    }
    uint32_t from = g;
    if (!(fabsf(d3_rf<M>(v + 0x44)) > d3_rf<M>(0x002BC5AC))) {
        from = M::r32(0x01999164);
        M::w32(v + 0x44, 0x400CCCCDu);
    }
    const uint32_t view = M::r32(from + 0x4B0);
    ctx->gpr[3] = view;
    ctx->fpr[1] = (double)d3_rf<M>(view + 0x44);
}
template void d3_ViewTargetSpeed<MemDirect>(ppu_context*);
template void d3_ViewTargetSpeed<MemOverlay>(ppu_context*);
