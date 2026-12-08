// D3FN 00E99C54 ShuffledRand ret=r3 state=wip
// (76 callers) A random number from the thread's own generator (thread-local, r13): a linear congruential step
// (x * 1664525 + 1013904223) through a 32-entry shuffle table (Bays-Durham). The first call warms the seed up by 8
// steps and fills the table. Returns the low 30 bits of the drawn entry.
#include "cpu/decomp.h"

template <class M> void d3_ShuffledRand(ppu_context* ctx)
{
    const uint32_t tls = (uint32_t)ctx->gpr[13];
    const uint32_t init = tls - 28384, seed = tls - 28672, last = tls - 28380, table = tls - 28376;
    const auto step = [](uint32_t x) { return x * 1664525u + 1013904223u; };
    if (!M::r8(init)) {
        uint32_t s = M::r32(seed);
        for (int k = 0; k < 8; k++) s = step(s);
        M::w32(seed, s);
        for (uint32_t k = 0; k < 128; k += 4) M::w32(table + k, s = step(s));
        const uint32_t l = M::r32(table + 0x7C);
        M::w8(init, 1);
        M::w32(seed, s);
        M::w32(last, l);
    }
    const uint32_t s = step(M::r32(seed));
    const uint32_t at = table + ((M::r32(last) & 31) << 2);
    M::w32(seed, s);
    const uint32_t v = M::r32(at);
    M::w32(last, v);
    M::w32(at, s);
    ctx->gpr[3] = v & 0x3FFFFFFFu;
}
template void d3_ShuffledRand<MemDirect>(ppu_context*);
template void d3_ShuffledRand<MemOverlay>(ppu_context*);
