// D3FN 00609560 ProxySnapshot ret=none unused=f1
// (out, proxy): the render thread's copy of a light or primitive proxy: its address and words, bounds, three squared
// distances (0x5C, 0x58, 0x64), and sixteen flag bits gathered into out's word at 0x44 by the original's chain of bit
// inserts (from the proxy's flags at 0x34 and its component's at 0x74; bits 21..23 only when bit 28 came out clear).
#include "cpu/decomp.h"

namespace {
inline uint32_t rotl(uint32_t x, int n) { return n ? x << n | x >> (32 - n) : x; }
inline uint32_t mask(int mb, int me) { return (0xFFFFFFFFu >> mb) & (0xFFFFFFFFu << (31 - me)); }
inline uint32_t ins(uint32_t to, uint32_t from, int sh, int mb, int me) { const uint32_t m = mask(mb, me); return (to & ~m) | (rotl(from, sh) & m); }
}  // namespace

template <class M> void d3_ProxySnapshot(ppu_context* ctx)
{
    const uint32_t out = (uint32_t)ctx->gpr[3], p = (uint32_t)ctx->gpr[4];
    const uint32_t comp = M::r32(p + 4);
    M::w32(out, p);
    M::w32(out + 4, comp);
    M::w32(out + 8, M::r32(p + 8));
    M::w32(out + 0xC, M::r32(p + 0x80));
    for (uint32_t k = 0; k < 16; k += 4) M::w32(out + 0x10 + k, M::r32(p + 0x3C + k));
    for (uint32_t k = 0; k < 12; k += 4) M::w32(out + 0x20 + k, M::r32(p + 0x4C + k));
    uint32_t f = M::r32(out + 0x44) & 0x7FFFFFFFu;
    const float a = d3_rf<M>(p + 0x5C);
    d3_wf<M>(out + 0x2C, a * a);
    const float b = d3_rf<M>(p + 0x58);
    d3_wf<M>(out + 0x30, b * b);
    M::w32(out + 0x34, M::r32(p + 0x7C));
    M::w32(out + 0x38, M::r32(p + 0xDC));
    const float c = d3_rf<M>(p + 0x64);
    d3_wf<M>(out + 0x3C, c * c);
    M::w32(out + 0x40, M::r32(p + 0x2C));
    const uint32_t s = M::r32(p + 0x34), w = M::r32(comp + 0x74);
    f = ins(f, s, 13, 0, 0);
    f = ins(f, s, 13, 1, 1);
    f = ins(f, s, 7, 2, 2);
    f = ins(f, w, 6, 3, 3);
    f = ins(f, s, 28, 4, 4);
    f = ins(f, s, 28, 5, 5);
    f = ins(f, s, 14, 6, 6);
    f = ins(f, s, 8, 7, 7);
    const uint32_t three = (f >> 28 & 1) ? 0 : rotl(w, 14) & 7;
    f = ins(f, three, 21, 8, 10);
    f = ins(f, s, 10, 11, 11);
    f = ins(f, s, 16, 12, 12);
    f = ins(f, s, 16, 13, 13);
    f = ins(f, s, 16, 14, 14);
    M::w32(out + 0x44, f);
}
template void d3_ProxySnapshot<MemDirect>(ppu_context*);
template void d3_ProxySnapshot<MemOverlay>(ppu_context*);
