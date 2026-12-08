// D3FN 00E244D8 NormalizeSafe ret=none state=wip
// (-, vector) (2 callers): the vector divided by its length (fsqrts of y*y, then x*x, then z*z added), or set to the
// constant at 0197F11C (0) when the length equals it; y and z read again after each store. Steps as the lifted code.
#include "cpu/decomp.h"
#include "d3/ppu_double.h"
#include <math.h>

template <class M> void d3_NormalizeSafe(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t v = (uint32_t)ctx->gpr[4];
    const double x = (double)d3_rf<M>(v), k = (double)d3_rf<M>(0x0197F11C);
    const double len = single(sqrt(madds((double)d3_rf<M>(v + 8), (double)d3_rf<M>(v + 8),
                                         madds(x, x, muls((double)d3_rf<M>(v + 4), (double)d3_rf<M>(v + 4))))));
    if (len == k) {
        for (uint32_t o = 0; o < 12; o += 4) d3_wf<M>(v + o, (float)k);
        return;
    }
    d3_wf<M>(v, (float)divs(x, len));
    d3_wf<M>(v + 4, (float)divs((double)d3_rf<M>(v + 4), len));
    d3_wf<M>(v + 8, (float)divs((double)d3_rf<M>(v + 8), len));
}
template void d3_NormalizeSafe<MemDirect>(ppu_context*);
template void d3_NormalizeSafe<MemOverlay>(ppu_context*);
