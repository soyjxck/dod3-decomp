// D3FN 009FFA20 MenuLayerAt ret=r3,f1 depth=2
// USqex03Menu's layer (68 bytes) at a time of its animation: a copy of the layer, with place, size and colour blended
// between two keys (28 bytes each). A time below 0 means the menu's own time (+0x58).
//   the data: +0x50 layers, +0x5C keys. A layer: +0 place, +8 size, +0x10 colour, +0x14 depth, +0x38 first key, +0x3C keys
//   a key: +0 place, +8 depth, +0xC colour, +0x10 size
// A NaN, or a time below 0 or past 2^24, goes to the lifted body; nothing is written before that is known.
#include "d3/gcm.h"
#include "d3/v4.h"

D3_LIFTED_DECL(009FFA20);

namespace {
inline uint32_t be(const uint8_t* p)
{
    uint32_t v;
    memcpy(&v, p, 4);
    return __builtin_bswap32(v);
}
inline void put(uint8_t* p, uint32_t v)
{
    v = __builtin_bswap32(v);
    memcpy(p, &v, 4);
}
inline float bef(const uint8_t* p) { const uint32_t v = be(p); float f; memcpy(&f, &v, 4); return f; }
inline void putf(uint8_t* p, float f) { uint32_t v; memcpy(&v, &f, 4); put(p, v); }
inline V4 four(const uint8_t* xy, const uint8_t* wh)
{
    V4b b = {};
    memcpy(&b, xy, 8);
    memcpy((uint8_t*)&b + 8, wh, 8);
    return (V4)v4_swap(b);
}
}  // namespace

template <class M> void d3_MenuLayerAt(ppu_context* ctx)
{
    const uint32_t out = (uint32_t)ctx->gpr[3], menu = (uint32_t)ctx->gpr[4], data = M::r32(menu + 0x3C);
    uint8_t layer[68];
    M::rd(M::r32(data + 0x50) + (uint32_t)ctx->gpr[5] * 68, layer, 68);
    const int32_t keys = (int32_t)be(layer + 0x3C), first = (int32_t)be(layer + 0x38);
    float depth = bef(layer + 0x14);
    if (keys > 0) {
        double time = ctx->fpr[1];
        if (!(time >= (double)d3_rf<M>(0x009FFA08))) time = d3_rf<M>(menu + 0x58);
        if (!(time >= 0.0 && time < 16777216.0)) return D3_LIFTED(M, ctx, 009FFA20);
        const int32_t whole = (int32_t)time, last = (int32_t)((uint32_t)first + (uint32_t)keys - 1);
        int32_t i = (int32_t)((uint32_t)first + (uint32_t)whole), j = last;
        if (last <= i) i = last;
        else j = i + 1;
        const float t = (float)(time - (double)whole);
        const uint32_t list = M::r32(data + 0x5C);
        uint8_t a[24], b[24];
        M::rd(list + (uint32_t)i * 28, a, 24);
        V4 place = four(a, a + 16);
        depth = bef(a + 8);
        if (t == d3_rf<M>(0x009FFA08)) memcpy(layer + 0x10, a + 12, 4);
        else {
            M::rd(list + (uint32_t)j * 28, b, 24);
            place = v4_madd2(four(b, b + 16) - place, v4_splat(t), place);
            const float d = bef(b + 8) - depth;
            depth = (float)__builtin_fma((double)d, (double)t, (double)depth);
            for (int k = 12; k < 16; k++)
                layer[4 + k] = (uint8_t)(a[k] + (int32_t)((float)((int)b[k] - (int)a[k]) * t));
        }
        if (v4_bits((V4u)(place != place))) return D3_LIFTED(M, ctx, 009FFA20);
        const V4b s = v4_swap((V4b)place);
        memcpy(layer, &s, 16);
    }
    depth = (float)((double)depth * ({ const uint64_t u = M::r64(0x009FFA00); double k; memcpy(&k, &u, 8); k; }));
    if (depth != depth) return D3_LIFTED(M, ctx, 009FFA20);
    putf(layer + 0x14, depth);
    M::wr(out, layer, 68);
    // a pointer target: hand back the original's f1, the depth it stored (r3 is still the copy's address, as there)
    ctx->fpr[1] = (double)depth;
}
template void d3_MenuLayerAt<MemDirect>(ppu_context*);
template void d3_MenuLayerAt<MemOverlay>(ppu_context*);
