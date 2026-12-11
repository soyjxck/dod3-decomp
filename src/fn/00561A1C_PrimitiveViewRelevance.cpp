// D3FN 00561A1C PrimitiveViewRelevance ret=r3 depth=2
// vt_016A2FE8 slot 0x2C (&out, proxy, view) (render thread): a 32-bit relevance word built and stored. It starts as
// the original leaves its uninitialised bitfield struct: the out pointer's low five bits, all others clear but
// 0x00200000. When the proxy is shown in the view (0016D828): 0x40000200, a depth group (0x74 >> 18 & 7, or >> 15 & 7
// when flag 0x00400000 and the view's 0x14 is in the proxy's list at 0x78, count 0x7C) as 0x02000000 >> group for
// groups 0..3, 0x00800000 with 0x20000000 of 0xAC, and 0018E848 / 0018E884's bit 0 at 0x08000000 / 0x04000000. Then
// 0x10000000 when 0016D6E4 says so, and fourteen flags copied from the proxy's 0xB0 (see the code). r3 is left as
// 0016D6E4 leaves it (the original's early exit tests (view -> [0] -> 0x18 | 1) & 1 against 0: never taken).
// D3ALSO 0016D828 0018E848 0018E884 0016D6E4
#include "cpu/decomp.h"

template <class M> void d3_PrimitiveViewRelevance(ppu_context* ctx)
{
    const uint32_t out = (uint32_t)ctx->gpr[3], prim = (uint32_t)ctx->gpr[4], view = (uint32_t)ctx->gpr[5];
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0xA0;
    const auto call = [&](int which) {
        ctx->gpr[3] = prim;
        ctx->gpr[4] = view;
        if (which == 0) D3_CALL(M, ctx, 0016D828);
        else if (which == 1) D3_CALL(M, ctx, 0018E848);
        else if (which == 2) D3_CALL(M, ctx, 0018E884);
        else D3_CALL(M, ctx, 0016D6E4);
        return (uint32_t)ctx->gpr[3];
    };
    uint32_t r = (out & 0x1F) | 0x00200000u;
    if (call(0)) {
        const uint32_t base = r | 0x200;
        const uint32_t f74 = M::r32(prim + 0x74);
        bool found = false;
        if (f74 >> 22 & 1) {
            const uint32_t d = M::r32(prim + 0x78), end = d + (M::r32(prim + 0x7C) << 2), key = M::r32(view + 0x14);
            for (uint32_t at = d; at < end; at += 4)
                if (M::r32(at) == key) {
                    found = true;
                    break;
                }
        }
        const uint32_t group = found ? (f74 >> 15 & 7) : (f74 >> 18 & 7);
        r = base | 0x40000000u;
        if (group <= 3) r = base | 0x40000000u | (0x02000000u >> group);
        if (M::r32(prim + 0xAC) >> 29 & 1) r |= 0x00800000u;
        const uint32_t a = call(1), b = call(2);
        r = (r & ~0x08000000u) | (a & 1) << 27;
        r = (r & ~0x04000000u) | (b & 1) << 26;
    }
    if (call(3)) r |= 0x10000000u;
    const uint32_t b0 = M::r32(prim + 0xB0);
    static const uint32_t kMove[14][2] = {   // { the bit of 0xB0, the bit of the word }
        {0x80000000u, 0x00200000u}, {0x40000000u, 0x00100000u}, {0x20000000u, 0x00080000u}, {0x10000000u, 0x00010000u},
        {0x08000000u, 0x00008000u}, {0x04000000u, 0x00004000u}, {0x02000000u, 0x00002000u}, {0x01000000u, 0x00001000u},
        {0x00800000u, 0x00000800u}, {0x00400000u, 0x00040000u}, {0x00200000u, 0x00020000u}, {0x00100000u, 0x00000100u},
        {0x00080000u, 0x00000080u}, {0x00040000u, 0x00000040u}};
    for (const auto& m : kMove) r = (r & ~m[1]) | ((b0 & m[0]) ? m[1] : 0);
    ctx->gpr[1] = sp;
    M::w32(out, r);
}
template void d3_PrimitiveViewRelevance<MemDirect>(ppu_context*);
template void d3_PrimitiveViewRelevance<MemOverlay>(ppu_context*);
