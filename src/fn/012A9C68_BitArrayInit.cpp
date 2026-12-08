// D3FN 012A9C68 BitArrayInit ret=none depth=2 state=wip
// TBitArray's constructor (bits, value, count) (2 callers) with an allocator that keeps up to four words inline (at the
// array) and takes more from the memory stack at 01A12A34 (d3/mem_stack.h): data 0x10, count 0x14, max 0x18. With a
// count: max = count; more than four words are pushed on that stack; the words are zeroed (00EA3AD8), the count set,
// and the words filled with 0xFF or 0 by value (00EA3AD8 again).
// D3ALSO 0013D9C0 00EA3AD8
#include "d3/mem_stack.h"

template <class M> void d3_BitArrayInit(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3], value = (uint32_t)ctx->gpr[4], n = (uint32_t)ctx->gpr[5];
    M::w32(s + 0x10, 0);
    M::w32(s + 0x18, 0);
    M::w32(s + 0x14, 0);
    if (!n) return;
    M::w32(s + 0x18, n);
    const int32_t words = ((int32_t)n + 31) / 32;
    uint32_t data = 0;
    if ((uint32_t)words > 4) {
        data = memstack::push_on<M>(ctx, 0x01A12A34, (uint32_t)words << 2, 0xA0);
        M::w32(s + 0x10, data);
    }
    const uint64_t entry = ctx->gpr[1];
    const auto fill = [&](uint32_t at, uint32_t byte, uint32_t bytes) {
        ctx->gpr[1] = entry - 0xA0;
        ctx->gpr[3] = at;
        ctx->gpr[4] = byte;
        ctx->gpr[5] = bytes;
        D3_CALL(M, ctx, 00EA3AD8);
        ctx->gpr[1] = entry;
    };
    if (words) {
        fill(data ? data : s, 0, (uint32_t)words << 2);
        data = M::r32(s + 0x10);
    }
    M::w32(s + 0x14, n);
    fill(data ? data : s, value ? 255 : 0, (uint32_t)(((int32_t)n + 31) / 32) << 2);
}
template void d3_BitArrayInit<MemDirect>(ppu_context*);
template void d3_BitArrayInit<MemOverlay>(ppu_context*);
