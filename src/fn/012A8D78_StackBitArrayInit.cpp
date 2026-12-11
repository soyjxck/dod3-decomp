// D3FN 012A8D78 StackBitArrayInit ret=none unused=r3 depth=2
// TBitArray::Init (bits, value, count) (1 caller) for a bit array on the second memory stack (01A12A34; data 0x10,
// inline words at 0, count 0x14, max 0x18): a new max over 4 words takes a fresh block from that stack
// (d3/mem_stack.h) and is zeroed; then the count's words are set to 0xFF bytes or zero (00EA3AD8).
// D3ALSO 0013D9C0 00EA3AD8
#include "d3/mem_stack.h"

template <class M> void d3_StackBitArrayInit(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3], value = (uint32_t)ctx->gpr[4], n = (uint32_t)ctx->gpr[5];
    const uint64_t sp = ctx->gpr[1];
    const auto memset_ = [&](uint32_t p, uint32_t byte, uint32_t bytes) {
        ctx->gpr[1] = sp - 0xA0;
        ctx->gpr[3] = p;
        ctx->gpr[4] = byte;
        ctx->gpr[5] = bytes;
        D3_CALL(M, ctx, 00EA3AD8);
        ctx->gpr[1] = sp;
    };
    M::w32(s + 0x14, 0);
    if (M::r32(s + 0x18) != n) {
        M::w32(s + 0x18, n);
        const int32_t words = ((int32_t)n + 31) / 32;
        uint32_t p = M::r32(s + 0x10);
        if ((uint32_t)words > 4) {
            p = memstack::push_on<M>(ctx, 0x01A12A34, (uint32_t)words << 2, 0xA0);
            M::w32(s + 0x10, p);
        }
        if (words) memset_(p ? p : s, 0, (uint32_t)words << 2);
    }
    if (!n) return;
    const uint32_t p = M::r32(s + 0x10);
    M::w32(s + 0x14, n);
    memset_(p ? p : s, value ? 255 : 0, (uint32_t)(((int32_t)n + 31) / 32) << 2);
}
template void d3_StackBitArrayInit<MemDirect>(ppu_context*);
template void d3_StackBitArrayInit<MemOverlay>(ppu_context*);
