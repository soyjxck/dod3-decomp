// D3FN 00375428 AudioStartSources ret=none depth=2 state=wip
// (audio device, wave instances, first, force) (UAudioDevice slot 0x13C's helper): from the first, each wave instance
// (unless forced: only one whose 8 -> 0x78 has 0x20000000, and none while bit 1 of 01A15C40 is set) already playing
// on a source (the device's map at 0xA0: 16-byte pairs { instance, source, next, - }, its hash at 0xD4 or inline at
// 0xD0, size 0xD8; UE3's pointer hash is the pointer) has the source's slot 0xC called; any other takes the last free
// source (0x94, count 0x98, max 0x9C; popped with shrinking: 00010390, APP_REALLOC), whose slot 8 (source, instance)
// starts it: then the pair added (01049AA0 with { instance, source } in the frame at 0x74) and the source's slot 0x10;
// else the instance's 0x30 = (0x28 is not 2 and its 8 has no 0x08000000 at 0x6C) and the source pushed back.
// D3ALSO 00010390 0001028C 01049AA0
#include "cpu/decomp.h"

template <class M> void d3_AudioStartSources(ppu_context* ctx)
{
    const uint32_t d = (uint32_t)ctx->gpr[3], list = (uint32_t)ctx->gpr[4];
    const uint32_t first = (uint32_t)ctx->gpr[5], force = (uint32_t)ctx->gpr[6];
    const uint64_t sp = ctx->gpr[1];
    const uint32_t fr = (uint32_t)(sp - 0xC0);
    const auto icall = [&](uint32_t obj, uint32_t slot) {
        const uint32_t code = M::r32(M::r32(M::r32(obj) + slot));
        ctx->gpr[3] = obj;
        ctx->gpr[4] = code;
        d3_icall<M>(ctx, code);
    };
    const auto resize = [&](uint32_t n, uint32_t max) {   // the free sources' slack and storage
        ctx->gpr[3] = (uint64_t)(int64_t)(int32_t)n;
        ctx->gpr[4] = (uint64_t)(int64_t)(int32_t)max;
        ctx->gpr[5] = 4;
        D3_CALL(M, ctx, 00010390);
        return (uint32_t)ctx->gpr[3];
    };
    const auto realloc_to = [&](uint32_t nm) {
        const uint32_t data = M::r32(d + 0x94);
        M::w32(d + 0x9C, nm);
        if (!(data | nm)) return;
        ctx->gpr[3] = data;
        ctx->gpr[4] = nm << 2;
        ctx->gpr[5] = 8;
        D3_CALL(M, ctx, 0001028C);
        M::w32(d + 0x94, (uint32_t)ctx->gpr[3]);
    };
    ctx->gpr[1] = fr;
    for (uint32_t i = first; (int32_t)i < (int32_t)M::r32(list + 4); i++) {
        const uint32_t wi = M::r32(M::r32(list) + i * 4u);
        if (!force && (!(M::r32(M::r32(wi + 8) + 0x78) >> 29 & 1) || (M::r32(0x01A15C40) & 1))) continue;
        uint32_t src = 0;
        const uint32_t size = M::r32(d + 0xD8);
        if (size) {
            const uint32_t h = M::r32(d + 0xD4);
            uint32_t id = M::r32((h ? h : d + 0xD0) + ((wi & (size - 1)) << 2));
            while (id != 0xFFFFFFFFu) {
                const uint32_t pr = M::r32(d + 0xA0) + (id << 4);
                if (M::r32(pr) == wi) {
                    if (pr) src = M::r32(pr + 4);
                    break;
                }
                id = M::r32(pr + 8);
            }
        }
        if (src) {
            icall(src, 0xC);
            continue;
        }
        const uint32_t n = M::r32(d + 0x98) - 1;
        const uint32_t s = M::r32(M::r32(d + 0x94) + (n << 2));
        M::w32(d + 0x98, n);
        const uint32_t nm = resize(n, M::r32(d + 0x9C));
        if (nm != M::r32(d + 0x9C)) realloc_to(nm);
        const uint32_t code = M::r32(M::r32(M::r32(s) + 8));
        ctx->gpr[3] = s;
        ctx->gpr[4] = wi;
        ctx->gpr[5] = code;
        d3_icall<M>(ctx, code);
        if ((int32_t)ctx->gpr[3]) {
            M::w32(fr + 0x74, wi);
            M::w32(fr + 0x78, s);
            ctx->gpr[3] = fr + 0x70;
            ctx->gpr[4] = d + 0xA0;
            ctx->gpr[5] = fr + 0x74;
            ctx->gpr[6] = 0;
            D3_CALL(M, ctx, 01049AA0);
            icall(s, 0x10);
            continue;
        }
        const uint32_t w8 = M::r32(wi + 8);
        M::w32(wi + 0x30, M::r32(wi + 0x28) != 2 && (!w8 || !(M::r32(w8 + 0x6C) >> 27 & 1)) ? 1 : 0);
        const uint32_t k = M::r32(d + 0x98), max = M::r32(d + 0x9C);
        M::w32(d + 0x98, k + 1);
        if ((int32_t)(k + 1) > (int32_t)max) realloc_to(resize(k + 1, max));
        const uint32_t at = M::r32(d + 0x94) + (k << 2);
        if (at) M::w32(at, s);
    }
    ctx->gpr[1] = sp;
}
template void d3_AudioStartSources<MemDirect>(ppu_context*);
template void d3_AudioStartSources<MemOverlay>(ppu_context*);
