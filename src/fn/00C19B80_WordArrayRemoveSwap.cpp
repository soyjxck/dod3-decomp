// D3FN 00C19B80 WordArrayRemoveSwap ret=r3 depth=1
// Takes a word out of the {begin, end} array of words at self+0x80, the last word moved into its place: 1 when it
// was there (the first one equal), else 0. Its one caller, 00C45F58, is called from eight places.
#include "cpu/decomp.h"

namespace {
enum : uint32_t {
    kArray = 0x80,   // begin; end at +4
};
}  // namespace

template <class M> void d3_WordArrayRemoveSwap(ppu_context* ctx)
{
    const uint32_t arr = (uint32_t)ctx->gpr[3] + kArray;
    const uint32_t value = (uint32_t)ctx->gpr[4];
    uint32_t end = M::r32(arr + 4);
    const uint32_t begin = M::r32(arr);
    const uint32_t count = (uint32_t)((int32_t)(end - begin) >> 2);
    ctx->gpr[3] = 0;
    for (uint32_t k = 0; k < count; k++) {
        const uint32_t at = begin + 4 * k;
        if (M::r32(at) != value) continue;
        if (k != count - 1) {   // not the last: the last word into its place, the end read again after
            M::w32(at, M::r32(end - 4));
            end = M::r32(arr + 4);
        }
        M::w32(arr + 4, end - 4);
        ctx->gpr[3] = 1;
        return;
    }
}
template void d3_WordArrayRemoveSwap<MemDirect>(ppu_context*);
template void d3_WordArrayRemoveSwap<MemOverlay>(ppu_context*);
