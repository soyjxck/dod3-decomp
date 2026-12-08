// D3FN 006B4E60 PairMapFindTest ret=r3 depth=2 state=wip
// (object, a, b, c) (2 callers): looks up the key (a, b, c) in the object's map (24-byte pairs at 0x24 { a, b, c,
// value, next, - }, hash heads at 0x58 or inline at 0x54, hash size 0x5C; the hash is the original's two rounds of
// Bob Jenkins' mix over a and b, c is only compared). Not found: 0. Found: 008B6CB8 (value, &out, 1, 0) with out = 0
// in the frame; 1 when that returns non-zero and leaves out at 0, else 0.
// D3ALSO 008B6CB8
#include "cpu/decomp.h"
#include "d3/pointer_hash.h"

template <class M> void d3_PairMapFindTest(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3], a = (uint32_t)ctx->gpr[4], b = (uint32_t)ctx->gpr[5], c = (uint32_t)ctx->gpr[6];
    const uint32_t size = M::r32(s + 0x5C), pairs = M::r32(s + 0x24);
    uint32_t found = 0xFFFFFFFFu;
    if (size) {
        uint32_t heads = M::r32(s + 0x58);
        if (!heads) heads = s + 0x54;
        for (uint32_t i = M::r32(heads + ((phash::pair(a, b) & (size - 1)) << 2)); i != 0xFFFFFFFFu;) {
            const uint32_t e = pairs + i * 24u;
            if (M::r32(e) == a && M::r32(e + 4) == b && M::r32(e + 8) == c) {
                found = i;
                break;
            }
            i = M::r32(e + 0x10);
        }
    }
    ctx->gpr[3] = 0;
    if (found == 0xFFFFFFFFu) return;
    const uint64_t e = (uint64_t)pairs + (uint64_t)found * 24u;
    if (!(uint32_t)e) return;
    const uint32_t value = (uint32_t)(e + 12);
    const uint64_t entry = ctx->gpr[1];
    const uint32_t sp = (uint32_t)(entry - 0x80);
    M::w32(sp + 0x70, 0);
    ctx->gpr[1] = sp;
    ctx->gpr[3] = M::r32(value);
    ctx->gpr[4] = (uint64_t)sp + 0x70;
    ctx->gpr[5] = 1;
    ctx->gpr[6] = 0;
    D3_CALL(M, ctx, 008B6CB8);
    ctx->gpr[1] = entry;
    ctx->gpr[3] = (int32_t)ctx->gpr[3] && !M::r32(sp + 0x70) ? 1 : 0;
}
template void d3_PairMapFindTest<MemDirect>(ppu_context*);
template void d3_PairMapFindTest<MemOverlay>(ppu_context*);
