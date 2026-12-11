// D3FN 00258428 SetKeyedFloatOnTargets ret=r3,f1 depth=2
// (slot 0x8 of vtable 0165AAF4) (command { -, owner 4, key 8/0xC, value 0x10 }): for the owner's three targets
// (0x1F8, always there; 0x1FC and 0x200 when set), the 12-byte entry of the target's array (0x80, count 0x84, max 0x88)
// with the 64-bit key gets the value, or a new entry is added (TArray growth through 00010390 and APP_REALLOC).
// Returns the command's size, 20. f1 is left as the original leaves it: the value, from the last target whose key was
// found, or what a later growth call (00010390, APP_REALLOC) left; unchanged when neither happened.
// D3ALSO 00010390 0001028C
#include "cpu/decomp.h"

template <class M> void d3_SetKeyedFloatOnTargets(ppu_context* ctx)
{
    const uint32_t c = (uint32_t)ctx->gpr[3];
    const uint64_t sp = ctx->gpr[1];
    const auto update = [&](uint32_t t) {
        const uint32_t k0 = M::r32(c + 8), k1 = M::r32(c + 0xC);
        const uint64_t key = (uint64_t)k0 << 32 | k1;
        const int32_t n = (int32_t)M::r32(t + 0x84);
        for (int32_t i = 0; i < n; i++) {
            const uint32_t e = M::r32(t + 0x80) + (uint32_t)i * 12u;
            if (M::r64(e) == key) {
                const float v = d3_rf<M>(c + 0x10);
                d3_wf<M>(e + 8, v);
                ctx->fpr[1] = (double)v;
                return true;
            }
        }
        const float v = d3_rf<M>(c + 0x10);
        const uint32_t max = M::r32(t + 0x88);
        M::w32(t + 0x84, (uint32_t)(n + 1));
        if (n + 1 > (int32_t)max) {
            ctx->gpr[1] = sp - 0xC0;
            ctx->gpr[3] = (uint64_t)(int64_t)(n + 1);
            ctx->gpr[4] = (uint64_t)(int64_t)(int32_t)max;
            ctx->gpr[5] = 12;
            D3_CALL(M, ctx, 00010390);
            const uint32_t nm = (uint32_t)ctx->gpr[3], d = M::r32(t + 0x80);
            M::w32(t + 0x88, nm);
            if (d | nm) {
                ctx->gpr[3] = d;
                ctx->gpr[4] = nm * 12u;
                ctx->gpr[5] = 8;
                D3_CALL(M, ctx, 0001028C);
                M::w32(t + 0x80, (uint32_t)ctx->gpr[3]);
            }
            ctx->gpr[1] = sp;
        }
        const uint32_t e = M::r32(t + 0x80) + (uint32_t)n * 12u;
        if (e) {
            M::w32(e, k0);
            M::w32(e + 4, k1);
            d3_wf<M>(e + 8, v);
        }
        return false;
    };
    update(M::r32(M::r32(c + 4) + 0x1F8));
    static const uint32_t kMore[] = { 0x1FC, 0x200 };
    for (const uint32_t off : kMore) {
        const uint32_t t = M::r32(M::r32(c + 4) + off);
        if (t) update(t);
    }
    ctx->gpr[3] = 20;
}
template void d3_SetKeyedFloatOnTargets<MemDirect>(ppu_context*);
template void d3_SetKeyedFloatOnTargets<MemOverlay>(ppu_context*);
