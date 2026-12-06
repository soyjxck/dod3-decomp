// D3FN 007765F4 InitShadows ret=none depth=8
// FSceneRenderer::InitDynamicShadows: for each light some view sees, the shadows of the whole scene, then the shadow of
// each object it lights (00771D88, through the tests of 00776318, here in place), then what falls into them (00775260).
//
// What made the original slow: for each of some 110 lights it read the light's own record before it looked at the two bits
// that rule most of them out, and those bits are in the dense list.
//
//   a light's entry (64 bytes) +0 light, +30 flags (bit 29, 30: casts, bit 31: on what is static)
//   an object's entry +C light, +10 scene info, +14 flags, +1C children, +2C the light's next
#include "d3/shadow_gather.h"

namespace {
using namespace shadows;

// TArray::AddItem on the render thread's memory stack: the array is three words of guest memory.
template <class M> void push(ppu_context* ctx, uint32_t array, uint32_t value)
{
    const uint32_t n = M::r32(array + 4);
    M::w32(array + 4, n + 1);
    if ((int32_t)(n + 1) > (int32_t)M::r32(array + 8)) {
        uint32_t data = M::r32(array);
        int32_t max = (int32_t)M::r32(array + 8);
        resize<M>(ctx, data, max, slack((int32_t)(n + 1), max, 4), (int32_t)n, 4, 8);
        M::w32(array + 8, (uint32_t)max);
        M::w32(array, data);
    }
    const uint32_t at = M::r32(array) + n * 4;
    if (at) M::w32(at, value);
}

inline bool dominant(uint8_t type) { return type == 3 || type == 5 || type == 7; }
// a cvar of shadow size, held to what the graphics can do
inline int32_t held(int32_t v, int32_t most) { return v < 1 ? 1 : most > v ? v : most; }
}  // namespace

template <class M> void d3_InitShadows(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3];
    const uint64_t sp = ctx->gpr[1], frame = sp - 0x2C0;
    const uint32_t f = (uint32_t)frame;
    ctx->gpr[1] = frame;
    const uint64_t r25 = ctx->gpr[25];
    for (uint32_t a = 0x1A8; a <= 0x1C8; a += 4) M::w32(f + a, 0);     // three arrays
    ctx->gpr[3] = 0, ctx->gpr[4] = 16, ctx->gpr[5] = 8;                 // the list of one, on the heap
    D3_CALL(M, ctx, 0001028C);
    const uint32_t one = (uint32_t)ctx->gpr[3];
    M::w32(f + 0x1CC, one), M::w32(f + 0x1D0, 1), M::w32(f + 0x1D4, 4);

    const uint32_t scene = M::r32(self), known = M::r32(scene + 0x3FE4);
    M::w32(self + 0xDC, 0);
    if (M::r32(self + 0xE0) != known) {
        M::w32(self + 0xE0, known);
        if (known) M::w32(self + 0xD8, stack_bytes<M>(ctx, known * 4, 8));
    }
    const uint32_t entries = M::r32(scene + 0x3FE0), words = M::r32(scene + 0x3FFC) ? M::r32(scene + 0x3FFC) : scene + 0x3FEC;
    const int32_t bits = (int32_t)M::r32(scene + 0x4000);
    for (int32_t w = 0; w == 0 || w <= (bits - 1) / 32; w++) {
        uint32_t word = M::r32(words + w * 4);
        for (; word; word &= word - 1) {
            const int32_t index = w * 32 + __builtin_ctz(word);
            if (index >= bits) goto lights_done;
            const uint32_t entry = entries + (uint32_t)index * 64, casts = M::r32(entry + 0x30);
            if (!(casts >> 29 & 3)) continue;
            const uint32_t light = M::r32(entry), id = M::r32(light + 0x118);
            const uint32_t lists = M::r32(self + 0x64) + id * 36;
            // A function called from here makes a word of flags out of this register, and leaves its low five bits as they were.
            ctx->gpr[25] = lists;
            uint32_t seen = 0;
            for (int32_t v = 0; !seen && v < (int32_t)M::r32(self + 0x5C); v++) seen = M::r32(M::r32(M::r32(self + 0x58) + v * 4256 + 0x7E4) + id * 156);
            if (!seen) continue;
            push<M>(ctx, self + 0xD8, light);
            const uint32_t flags = M::r32(light + 0x144);
            if (!(flags >> 24 & 3)) {
                const uint32_t now = M::r32(entry + 0x30);
                if ((now >> 30 & 1) && !(now >> 31) && M::r8(light + 0x159) == 0) {
                    ctx->gpr[3] = self, ctx->gpr[4] = light;
                    D3_CALL(M, ctx, 00773C10);
                    if ((uint32_t)ctx->gpr[3]) continue;
                }
            }
            for (uint32_t a = 0x1D8; a <= 0x1E0; a += 4) M::w32(f + a, 0);
            if (M::r32(0x01A1313C)) {                                   // shadows of the whole scene, for the first view
                M::w32(f + 0x1F8, 0), M::w32(f + 0x1FC, 0), M::w32(f + 0x200, 0);
                const int32_t views = (int32_t)M::r32(self + 0x5C);
                for (int32_t v = 0; v < views && v < 2; v++) {          // the second only adds its 1.0 to the list
                    const uint32_t view = M::r32(self + 0x58) + v * 4256;
                    M::w32(f + 0x1FC, v + 1), M::w32(f + 0x200, 2);
                    M::w32(f + 0x1F0 + v * 4, 0x3F800000);
                    if (v > 0) break;
                    if ((M::r32(entry + 0x30) >> 31) && !(M::r32(view + 0x524) >> 30 & 1)) break;
                    ctx->gpr[3] = light;
                    d3_icall<M>(ctx, M::r32(M::r32(M::r32(light) + 0x3C)));
                    const int32_t splits = (int32_t)ctx->gpr[3];
                    for (int32_t s = 0; s < splits; s++) {
                        ctx->gpr[3] = light, ctx->gpr[4] = view, ctx->gpr[5] = (uint64_t)(int64_t)s, ctx->gpr[6] = frame + 112;
                        d3_icall<M>(ctx, M::r32(M::r32(M::r32(light) + 0x44)));
                        if (!(uint32_t)ctx->gpr[3]) continue;
                        const int32_t want = (int32_t)M::r32(s ? 0x01A1311C : 0x01A13120);
                        const int32_t x = held(want, (int32_t)M::r32(s ? 0x01991258 : 0x01991260)), y = held(want, (int32_t)M::r32(s ? 0x0199125C : 0x01991260));
                        const uint32_t made = stack_bytes<M>(ctx, 1344, 16);
                        if (made) {
                            ctx->gpr[3] = made, ctx->gpr[4] = light, ctx->gpr[5] = view, ctx->gpr[6] = frame + 112;
                            ctx->gpr[7] = (uint32_t)(x - 10), ctx->gpr[8] = (uint32_t)(y - 10), ctx->gpr[9] = frame + 496;
                            D3_CALL(M, ctx, 0076AA88);
                        }
                        push<M>(ctx, lists, made);
                        push<M>(ctx, lists + 12, made);
                        push<M>(ctx, f + 0x1C0, made);
                        push<M>(ctx, f + 0x1D8, made);
                    }
                }
            }
            for (uint32_t it = M::r32(light + 0xD8); it; it = M::r32(it + 0x2C)) {
                const uint32_t thing = M::r32(it + 0x10);
                if (dominant(M::r8(light + 0x158))) {
                    const uint32_t other = M::r32(thing + 0xC4);
                    if (other && other != M::r32(it + 0xC)) continue;
                }
                M::w32(one, it);
                if ((int32_t)M::r32(it + 0x1C) > 0) {                   // it has children: the original's way
                    const uint32_t view = M::r32(self + 0x58);
                    for (uint32_t a = 0; a < 12; a += 4) d3_wf<M>(f + 0x1E4 + a, d3_rf<M>(view + 0x370 + a));
                    ctx->gpr[3] = self, ctx->gpr[4] = frame + 460, ctx->gpr[5] = lists, ctx->gpr[6] = frame + 424;
                    ctx->gpr[7] = frame + 436, ctx->gpr[8] = frame + 472, ctx->gpr[9] = frame + 484;
                    D3_CALL(M, ctx, 00776318);
                    continue;
                }
                const uint32_t how = M::r32(it + 0x14);
                if ((how >> 26 & 1) || !(how >> 31)) continue;
                if (M::r32(thing + 0x34) >> 31) {
                    const uint32_t by = M::r32(it + 0xC);
                    if (!(M::r32(by + 0x144) >> 21 & 1) || !dominant(M::r8(by + 0x158))) continue;
                }
                const uint32_t by = M::r32(it + 0xC);
                if (dominant(M::r8(by + 0x158)) && !(M::r32(by + 0x144) >> 29 & 1)) continue;
                ctx->gpr[1] = frame - 0x120;
                ctx->gpr[3] = self, ctx->gpr[4] = it, ctx->gpr[5] = frame + 424, ctx->gpr[6] = frame + 472;
                D3_CALL(M, ctx, 00771D88);
                ctx->gpr[1] = frame;
            }
        }
    }
lights_done:
    ctx->gpr[3] = self;
    D3_CALL(M, ctx, 00775B1C);
    if (M::r32(0x01A24CD4)) M::w32(0x01A24CD4, 0);
    if (one) {
        ctx->gpr[3] = one;
        D3_CALL(M, ctx, 00010230);
    }
    ctx->gpr[3] = self;
    D3_CALL(M, ctx, 00772ECC);
    ctx->gpr[3] = self;
    D3_CALL(M, ctx, 00222E10);
    ctx->gpr[3] = self, ctx->gpr[4] = frame + 424, ctx->gpr[5] = frame + 436, ctx->gpr[6] = frame + 448;
    D3_CALL(M, ctx, 00775260);
    ctx->gpr[25] = r25;
    ctx->gpr[1] = sp;
}
template void d3_InitShadows<MemDirect>(ppu_context*);
template void d3_InitShadows<MemOverlay>(ppu_context*);
