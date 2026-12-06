// D3FN 001BD470 InterpolateLightVolume ret=none unused=r3,v2 depth=4
// FPrecomputedLightVolume: the light at a point. Walks the octree of samples (00F38E18 and 00F39190, the octree's box
// iterator, written out here) and adds up those whose sphere holds the point, by their distance.
#include "d3/light_volume.h"

namespace {
enum : uint32_t {
    kRootNode = 0x30,       // FPrecomputedLightVolume
    kRootCentre = 0x70,
    kRootChildExtent = 0x90, // then the offset of a child's centre
    kChildren = 0x10,       // octree node: TArray of elements, 12 bytes; eight children; the count, its low bit apart
    kCount = 0x30,
};
struct Node {
    V4 centre;
    uint32_t node;
    float extent, offset;   // of its children
};
// The children's octants that a point can be in: by the first test's result and the second's, for x, y, z (lanes 0 to 2).
inline uint32_t octants(int above, int below)
{
    uint32_t m = (above & 1 ? 0xF0 : 0) | (below & 1 ? 0 : 0x0F);
    m &= (above & 2 ? 0xCC : 0) | (below & 2 ? 0 : 0x33);
    return m & ((above & 4 ? 0xAA : 0) | (below & 4 ? 0 : 0x55));
}
}  // namespace

template <class M> void d3_InterpolateLightVolume(ppu_context* ctx)
{
    const uint32_t volume = (uint32_t)ctx->gpr[3];
    const uint32_t weight_at = (uint32_t)ctx->gpr[9], to = (uint32_t)ctx->gpr[10];
    if (!volume || !M::r32(volume)) {
        M::w32(weight_at, 0);
        for (int i = 0; i < 9; i++) v4_st<M>(to + i * 16, (V4){0, 0, 0, 0});
        return;
    }
    const uint32_t flag = (uint32_t)ctx->gpr[6], keep = (uint32_t)ctx->gpr[7], list = (uint32_t)ctx->gpr[8];
    uint32_t xyz[3] = {(uint32_t)(ctx->gpr[4] >> 32), (uint32_t)ctx->gpr[4], (uint32_t)(ctx->gpr[5] >> 32)};
    float px, py, pz;
    memcpy(&px, &xyz[0], 4);
    memcpy(&py, &xyz[1], 4);
    memcpy(&pz, &xyz[2], 4);
    const V4 p = {px, py, pz, 0};
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x1D70;

    V4 sum[9] = {};
    float total = 0;
    uint32_t info = 0;
    bool asked = false;
    const V4u wmask = (V4u)v4_ld<M>(0x01A57110);
    const V4u sign = (V4u)v4_ldsplat<M>(0x0017E170);

    // The original's stack holds 99 nodes (7 for each level of at most 14, and 8): more do not fit there either.
    Node stack[128];
    int depth = 0;
    Node at = {v4_ld<M>(volume + kRootCentre), volume + kRootNode, d3_rf<M>(volume + kRootChildExtent),
               d3_rf<M>(volume + kRootChildExtent + 4)};
    for (;;) {
        // push the children that the point is in
        const V4 off = v4_splat(at.offset), ext = v4_splat(at.extent);
        const V4 up = (at.centre + off) - ext, down = (at.centre - off) + ext;
        uint32_t todo = octants(v4_bits((V4u)(p > up)), v4_bits((V4u)(p > down)));
        for (; todo; todo &= todo - 1) {
            const uint32_t i = (uint32_t)__builtin_ctz(todo);
            const uint32_t child = M::r32(at.node + kChildren + i * 4);
            if (!child || M::r32(child + kCount) >> 1 == 0 || depth == 128) continue;
            Node& n = stack[depth++];
            const float minus = d3_rf<M>(0x0199B960), plus = d3_rf<M>(0x0199B964);
            n.node = child;
            n.centre = (V4){d3v::fma1(at.offset, i & 4 ? plus : minus, at.centre[0]),
                            d3v::fma1(at.offset, i & 2 ? plus : minus, at.centre[1]),
                            d3v::fma1(at.offset, i & 1 ? plus : minus, at.centre[2]), 0};
            n.extent = at.extent * d3_rf<M>(0x00F29668) * d3_rf<M>(0x00F2966C);
            n.offset = at.extent - n.extent;
        }
        // this node's samples
        const int32_t samples = (int32_t)M::r32(at.node + 4);
        uint32_t s = M::r32(at.node) - 36;
        for (int32_t e = 0; e < samples; e++) {
            s += 36;
            V4b raw;
            M::rd(s, &raw, 16);
            const V4 c = (V4)v4_swap(raw);
            const V4 d = v4_andc(c, wmask) - p;
            const V4 radius = v4_andc(V4_SPLAT(c, 3), wmask);
            if (v4_bits((V4u)(v4_andc(d, sign) > radius))) continue;
            const float dx = c[0] - px, dy = c[1] - py, dz = c[2] - pz;
            const float d2 = __builtin_fmaf(dz, dz, __builtin_fmaf(dx, dx, dy * dy)), r2 = c[3] * c[3];
            if (d2 >= r2) continue;
            if (!asked) {
                asked = true;
                ctx->gpr[3] = M::r32(0x0199B880);
                ctx->gpr[4] = 1;
                D3_CALL(M, ctx, 005E54E8);
                info = (uint32_t)ctx->gpr[3];
            }
            const float two = d3_rf<M>(0x001BD430), one = d3_rf<M>(0x001BD434);
            float w = 1.0f / r2;                        // vrefp, then three steps of vnmsubfp: one rounding
            for (int i = 0; i < 3; i++) w = w * -__builtin_fmaf(w, r2, -two);
            w = w * -__builtin_fmaf(w, d2, -one);
            V4 sh[9] = {};
            d3_light_sample<M>(ctx, s, flag, info, sh);
            const V4 wv = v4_splat(w);
            for (int i = 0; i < 9; i++) sum[i] = sum[i] + sh[i] * wv;
            total = w + total;
            if (keep) {
                const uint32_t n = M::r32(list + 4), max = M::r32(list + 8);
                uint32_t data = M::r32(list);
                M::w32(list + 4, n + 1);
                if ((int32_t)(n + 1) > (int32_t)max) {
                    ctx->gpr[3] = (uint64_t)(int64_t)(int32_t)(n + 1);
                    ctx->gpr[4] = (uint64_t)(int64_t)(int32_t)max;
                    ctx->gpr[5] = 36;
                    D3_CALL(M, ctx, 00010390);
                    const uint32_t room = (uint32_t)ctx->gpr[3];
                    data = M::r32(list);
                    M::w32(list + 8, room);
                    if (data | room) {
                        ctx->gpr[3] = data;
                        ctx->gpr[4] = (uint32_t)(room * 36);
                        ctx->gpr[5] = 8;
                        D3_CALL(M, ctx, 0001028C);
                        data = (uint32_t)ctx->gpr[3];
                        M::w32(list, data);
                    }
                }
                if (const uint32_t d36 = data + n * 36) M::move(d36, s, 36);
            }
        }
        if (!depth) break;
        at = stack[--depth];
    }
    d3_wf<M>(weight_at, total);
    for (int i = 0; i < 9; i++) v4_st<M>(to + i * 16, v4_fix(sum[i]));
    ctx->gpr[1] = sp;
}
template void d3_InterpolateLightVolume<MemDirect>(ppu_context*);
template void d3_InterpolateLightVolume<MemOverlay>(ppu_context*);
