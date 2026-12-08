// D3FN 006207EC ResetViewState ret=none state=wip
// (object) (2 callers): two identity matrices (0xF40, 0xF80), a 4x4 block at 0xF00 that is 0 but for 1.0 at 0xF08
// and 0xF34, the words at 0x1000..0x1008 zero; four slots of { 0 at 0xE70/0xE80/0xE90/0xEF0, FLT_MAX at 0xEA0, the
// vector at 01A0C2F8 at 0xEB0 }; and flag 0x20000000 of 0xF38 cleared.
#include "cpu/decomp.h"
#include <initializer_list>

template <class M> void d3_ResetViewState(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    for (uint32_t m = 0xF40; m <= 0xF80; m += 0x40)
        for (uint32_t k = 0; k < 64; k += 4) M::w32(s + m + k, k % 20 == 0 ? 0x3F800000u : 0);
    for (uint32_t k = 0x1000; k <= 0x1008; k += 4) M::w32(s + k, 0);
    for (uint32_t i = 0; i < 4; i++) {
        for (const uint32_t at : { 0xE90u, 0xE80u, 0xE70u, 0xEF0u }) M::w32(s + at + 4 * i, 0);
        for (uint32_t k = 0; k < 16; k += 4) M::w32(s + 0xEB0 + 16 * i + k, M::r32(0x01A0C2F8 + k));
        M::w32(s + 0xEA0 + 4 * i, 0x7F7FFFFFu);
    }
    for (uint32_t k = 0xF00; k < 0xF38; k += 4) M::w32(s + k, k == 0xF08 || k == 0xF34 ? 0x3F800000u : 0);
    M::w32(s + 0xF38, M::r32(s + 0xF38) & ~0x20000000u);
}
template void d3_ResetViewState<MemDirect>(ppu_context*);
template void d3_ResetViewState<MemOverlay>(ppu_context*);
