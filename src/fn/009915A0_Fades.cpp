// D3FN 009915A0 Fades ret=none unused=r3,f1 depth=3
// A pawn's fades (28 bytes each, at + 0x2194; count at + 0x2198): each has a delay, a step and a value; their product is
// the pawn's opacity (+ 0x21C8). What happens when the opacity starts or ends to be below 1, or a fade starts again, is
// the game's own code: it is called before anything is written.
#include "d3/pawn.h"
D3_LIFTED_DECL(009915A0);

namespace {
template <class M> __attribute__((noinline)) void original(ppu_context* ctx) { D3_LIFTED(M, ctx, 009915A0); }
struct Change { uint32_t at; float v; uint32_t zero_at; };      // a value to store, and a word to clear (0: none)
}

template <class M> void d3_Fades(ppu_context* ctx)
{
    using namespace d3pawn;
    const uint32_t p = (uint32_t)ctx->gpr[3];
    const uint32_t list = M::r32(p + 0x2194), state = M::r8(p + 0x10DC);
    const float before = d3_rf<M>(p + 0x21C8), zero = d3_rf<M>(0x00991590);
    Change ch[34];
    uint32_t n_ch = 0;
    bool first_changed = false;
    float first = 0;
    if (state == 3) {
        first = d3_rf<M>(list + 0x10) - d3_rf<M>(list + 4);
        if (!(first >= zero)) first = 0.0f;
        first_changed = true;
    } else if (M::r32(p + 0x2C6C) & 0x80000000) {
        const uint32_t mode = M::r8(p + 0x5E0);
        if (mode - 7u < 3u && M::r8(p + 0x5E1) == 2 && !(d3_rf<M>(p + 0x2C7C) <= zero) && M::r8(p + 0x2C68) - 1u < 2u)
            return original<M>(ctx);
    }
    const int32_t n = (int32_t)M::r32(p + 0x2198);
    if (n > 32) return original<M>(ctx);
    float product = d3_rf<M>(0x00991594);
    const float one = product;
    for (int32_t i = 0; i < n; i++) {
        const uint32_t e = list + (uint32_t)i * 28;
        float value;
        if (i == 0 || i == 5) value = i == 0 && first_changed ? first : d3_rf<M>(e + 0x10);
        else {
            const float delay = d3_rf<M>(e + 8);
            value = d3_rf<M>(e + 0x10);
            if (!(delay <= zero)) {
                const float left = delay - d3_rf<M>(p + 0x51C);
                ch[n_ch++] = { e + 8, -left >= 0.0f ? zero : left, 0 };
            } else {
                const float step = d3_rf<M>(e + 4);
                if (!(__builtin_fabsf(step) <= zero)) {
                    float v = value + step;
                    const float end = d3_rf<M>(e + 0x14);
                    if (step > zero ? end > v : v > end) ch[n_ch++] = { e + 0x10, v, 0 };
                    else {
                        v = end;
                        ch[n_ch++] = { e + 0x10, v, e + 4 };
                    }
                    value = v;
                } else {
                    const float hold = d3_rf<M>(e + 0xC);
                    if (!(hold <= zero)) {
                        const float left = hold - d3_rf<M>(p + 0x51C);
                        ch[n_ch++] = { e + 0xC, -left >= 0.0f ? zero : left, 0 };
                    } else if (!(d3_rf<M>(e + 0x18) < zero)) return original<M>(ctx);      // starts again
                }
            }
        }
        product *= value;
    }
    const bool below = !(product >= one), starts = M::r8(p + 0x21C4) == 1;
    if ((below && !starts) || (starts && !(product < one))) return original<M>(ctx);
    if (__builtin_fabsf(before - product) > d3_rf<M>(0x0099159C) && product < one) return original<M>(ctx);
    if (first_changed) d3_wf<M>(list + 0x10, first);
    for (uint32_t i = 0; i < n_ch; i++) {
        d3_wf<M>(ch[i].at, ch[i].v);
        if (ch[i].zero_at) M::w32(ch[i].zero_at, 0);
    }
    d3_wf<M>(p + 0x21C8, product);
}
template void d3_Fades<MemDirect>(ppu_context*);
template void d3_Fades<MemOverlay>(ppu_context*);
