// D3FN 00607CA8 MapFindOrAdd ret=r3 depth=2 state=wip
// (object, key) (5 callers): the address of the value for `key` in the object's map (48-byte pairs at 0x4204 { key,
// value 4.., next 0x28 }, hash heads 0x4238 or inline 0x4234, size 0x423C; the hash d3/pointer_hash.h). When it is
// missing, the pair is added as the original does: a default value built in the frame (two empty arrays at 0x7C and
// 0x94, the key at 0x74 and the value's address at 0x78), TSet::Add (0128E7A8: &id at 0x70, the set, the initializer,
// 0), then the temporary arrays freed (appFree, 00010230) and the new pair's value returned.
// D3ALSO 0128E7A8 00010230
#include "cpu/decomp.h"
#include "d3/pointer_hash.h"
#include <initializer_list>

template <class M> void d3_MapFindOrAdd(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3], key = (uint32_t)ctx->gpr[4];
    const uint32_t size = M::r32(s + 0x423C), pairs = M::r32(s + 0x4204);
    uint32_t found = 0xFFFFFFFFu;
    if (size) {
        uint32_t heads = M::r32(s + 0x4238);
        if (!heads) heads = s + 0x4234;
        for (uint32_t i = M::r32(heads + ((phash::round1(key) & (size - 1)) << 2)); i != 0xFFFFFFFFu;) {
            const uint32_t e = pairs + i * 48u;
            if (M::r32(e) == key) {
                found = i;
                break;
            }
            i = M::r32(e + 0x28);
        }
    }
    if (found != 0xFFFFFFFFu) {
        const uint64_t e = (uint64_t)pairs + (uint64_t)found * 48u;
        const uint32_t v = (uint32_t)e ? (uint32_t)(e + 4) : 0;
        if (v) {
            ctx->gpr[3] = v;
            return;
        }
    }
    const uint64_t entry = ctx->gpr[1];
    const uint32_t sp = (uint32_t)(entry - 0xC0);
    for (const uint32_t at : { 0x7Cu, 0x80u, 0x84u, 0x94u, 0x98u, 0x9Cu }) M::w32(sp + at, 0);
    M::w32(sp + 0x74, key);
    M::w32(sp + 0x78, sp + 0x7C);
    ctx->gpr[1] = sp;
    ctx->gpr[3] = (uint64_t)sp + 0x70;
    ctx->gpr[4] = s + 0x4204;
    ctx->gpr[5] = (uint64_t)sp + 0x74;
    ctx->gpr[6] = 0;
    D3_CALL(M, ctx, 0128E7A8);
    const uint32_t id = M::r32(sp + 0x70);
    const uint32_t b = M::r32(sp + 0x94);
    M::w32(sp + 0x9C, 0);
    M::w32(sp + 0x98, 0);
    const uint32_t v = (uint32_t)(M::r32(s + 0x4204) + id * 48u) + 4;
    if (b) {
        ctx->gpr[3] = b;
        D3_CALL(M, ctx, 00010230);
        M::w32(sp + 0x94, 0);
    }
    const uint32_t a = M::r32(sp + 0x7C);
    if (a) {
        M::w32(sp + 0x80, 0);
        M::w32(sp + 0x84, 0);
        ctx->gpr[3] = a;
        D3_CALL(M, ctx, 00010230);
    }
    ctx->gpr[1] = entry;
    ctx->gpr[3] = v;
}
template void d3_MapFindOrAdd<MemDirect>(ppu_context*);
template void d3_MapFindOrAdd<MemOverlay>(ppu_context*);
