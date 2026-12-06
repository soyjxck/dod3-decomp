// D3FN 01294EA0 LightOctreeAdvance ret=none unused=r3,f1,v2 depth=3
// The next light of the scene's light octree whose sphere's box meets the iterator's box. The iterator: +0 the box's
// centre, +10 its extent, +20 the node being looked at with its box (64 bytes), +60 a stack of such nodes (block,
// how many, room), +70 the node and +74 the index of the light. With 01294AE8 (a node's children onto the stack) in it.
// A node: 16 elements of 64 bytes inside it (+400 a block on the heap or 0, +410 how many), +424 children, +444 lights
// at or under it << 1.
#include "d3/v4.h"

namespace {
enum : uint32_t {
    kRadius = 0x00FDB1F0,       // a point light's radius: lfs f1,2C4(r3)
    kMemStack = 0x01A12A34,     // top, end
    kSigns = 0x0199B960,        // -1, 1
    kLoose = 0x00F29668,
    kAbs = 0x01294E80,          // 80000000
    kRef = 64,                  // a node and its box
};
inline float fma2(float a, float c, float b) { return (float)__builtin_fma((double)a, (double)c, (double)b); }

// TArray's "how much room for num": 00010390
inline int32_t slack(int32_t num, int32_t max, int32_t size)
{
    if (max > num) {
        const uint32_t more = (uint32_t)max - (uint32_t)num;
        const bool much = more * (uint32_t)size >= 0x4000u || (int32_t)(3u * (uint32_t)num) < (int32_t)(2u * (uint32_t)max);
        return much && (more > 64 || num == 0) ? num : max;
    }
    if (num <= 0) return 0;
    if (max == 0 && num <= 4) return 4;
    if (max == 0 && num <= 6) return 6;
    const int32_t r = (int32_t)((uint32_t)num + (uint32_t)((int32_t)(3u * (uint32_t)num) / 8) + 16);
    return num > r ? 0x7FFFFFFF : r;
}

// The stack's block for `room` nodes, `num` of the old ones kept.
template <class M> void resize(ppu_context* ctx, uint32_t sp, uint32_t stack, int32_t room, int32_t num)
{
    const uint32_t old = M::r32(stack), size = (uint32_t)room << 6;
    uint32_t p = (M::r32(kMemStack) + 15) & ~15u;
    if (p + size > M::r32(kMemStack + 4)) {
        ctx->gpr[1] = sp;
        ctx->gpr[3] = kMemStack;
        ctx->gpr[4] = (uint64_t)(int64_t)(int32_t)(size + 16);
        D3_CALL(M, ctx, 0013D9C0);
        p = (M::r32(kMemStack) + 15) & ~15u;
    }
    M::w32(kMemStack, p + size);
    M::w32(stack, p);
    if (old && num) M::move(p, old, (uint32_t)(room > num ? num : room) << 6);
}
}  // namespace

template <class M> void d3_LightOctreeAdvance(ppu_context* ctx)
{
    const uint32_t it = (uint32_t)ctx->gpr[3];
    const uint64_t r1 = ctx->gpr[1];
    const uint32_t sp = (uint32_t)r1 - 0x110;
    V4 centre = {}, extent = {};
    bool have = false;
    const auto box_of = [&] {
        if (have) return;
        have = true;
        centre = v4_ld<M>(it);
        extent = v4_ld<M>(it + 16);
    };
    uint32_t node = M::r32(it + 0x70);
    int32_t i = (int32_t)M::r32(it + 0x74);
    double f1 = ctx->fpr[1];        // what the register holds: it ends up in the iterator
    uint32_t left = it;             // and r3
    for (;;) {
        for (; i >= 0; i++) {
            left = M::r32(node + 0x410);
            if (i >= (int32_t)left) break;
            const uint32_t heap = M::r32(node + 0x400), light = M::r32((heap ? heap : node) + (uint32_t)i * 64);
            const uint32_t code = M::r32(M::r32(M::r32(light) + 0x14));
            float r;
            if (code == kRadius) f1 = r = d3_rf<M>(light + 0x2C4);
            else {
                ctx->gpr[1] = sp;
                ctx->gpr[3] = light;
                d3_icall<M>(ctx, code);
                f1 = ctx->fpr[1];
                r = (float)f1;
            }
            box_of();
            const V4u sign = (V4u){1, 1, 1, 1} * (M::overlay ? M::r32(kAbs) : 0x80000000u);
            const V4 at = {d3_rf<M>(light + 0xA0), d3_rf<M>(light + 0xA4), d3_rf<M>(light + 0xA8), 0.0f};
            const V4 reach = (V4){r, r, r, 0.0f} + extent;
            if (!v4_bits((V4u)(v4_andc(at - centre, sign) > reach))) {
                M::w32(it + 0x70, node);
                M::w32(it + 0x74, (uint32_t)i);
                ctx->gpr[1] = r1;
                return;
            }
        }
        // the next node
        const uint32_t num = M::r32(it + 0x64);
        if (!num) {
            M::w32(it + 0x20, 0);
            M::fill(it + 0x30, 0, 12);
            M::w32(it + 0x3C, 0x3F800000);
            M::fill(it + 0x40, 0, 12);
            M::w32(it + 0x4C, 0x3F800000);
            d3_wf<M>(it + 0x50, (float)f1);
            d3_wf<M>(it + 0x54, (float)f1);
            M::w32(it + 0x58, left);
            M::w32(it + 0x5C, left);
        } else {
            const uint32_t max = M::r32(it + 0x68);
            M::w32(it + 0x64, num - 1);
            M::move(it + 0x20, M::r32(it + 0x60) + ((num - 1) << 6), kRef);
            const int32_t room = slack((int32_t)(num - 1), (int32_t)max, kRef);
            if (room != (int32_t)max) {
                M::w32(it + 0x68, (uint32_t)room);
                if (room) resize<M>(ctx, sp, it + 0x60, room, (int32_t)(num - 1));
            }
        }
        const uint32_t at = M::r32(it + 0x20);
        if (!at) {
            M::w32(it + 0x70, node);
            M::w32(it + 0x74, (uint32_t)i);
            ctx->gpr[1] = r1;
            return;
        }
        // its children that the box meets: 01294AE8
        box_of();
        const V4 box = v4_ld<M>(it + 0x30), off = v4_splat(d3_rf<M>(it + 0x54)), ce = v4_splat(d3_rf<M>(it + 0x50));
        const uint32_t over = v4_bits((V4u)(centre + extent > (box + off) - ce));       // lanes 0 to 2: x, y, z
        const uint32_t under = v4_bits((V4u)(centre - extent > (box - off) + ce));
        for (uint32_t child = 0; child < 8; child++) {
            const uint32_t x = child >> 2, y = child >> 1 & 1, z = child & 1;
            if (!(x ? over & 1 : !(under & 1)) || !(y ? over & 2 : !(under & 2)) || !(z ? over & 4 : !(under & 4))) continue;
            const uint32_t c = M::r32(at + 0x424 + child * 4);
            if (!c || (int32_t)(M::r32(c + 0x444) >> 1) <= 0) continue;
            const uint32_t n = M::r32(it + 0x64), max = M::r32(it + 0x68);
            M::w32(it + 0x64, n + 1);
            if ((int32_t)(n + 1) > (int32_t)max) {
                const int32_t room = slack((int32_t)(n + 1), (int32_t)max, kRef);
                M::w32(it + 0x68, (uint32_t)room);
                if (room) resize<M>(ctx, sp - 0x170, it + 0x60, room, (int32_t)n);
            }
            const uint32_t e = M::r32(it + 0x60) + (n << 6);
            if (!e) continue;
            const float o = d3_rf<M>(it + 0x54), half = d3_rf<M>(it + 0x50);
            const float small = half * d3_rf<M>(kLoose) * d3_rf<M>(kLoose + 4);
            M::w32(e, c);
            d3_wf<M>(e + 0x10, fma2(o, d3_rf<M>(kSigns + x * 4), box[0]));
            d3_wf<M>(e + 0x14, fma2(o, d3_rf<M>(kSigns + y * 4), box[1]));
            d3_wf<M>(e + 0x18, fma2(o, d3_rf<M>(kSigns + z * 4), box[2]));
            M::w32(e + 0x1C, 0);
            d3_wf<M>(e + 0x20, half);
            d3_wf<M>(e + 0x24, half);
            d3_wf<M>(e + 0x28, half);
            M::w32(e + 0x2C, 0);
            d3_wf<M>(e + 0x30, small);
            d3_wf<M>(e + 0x34, half - small);
            f1 = half - small;
        }
        node = M::r32(it + 0x20);
        i = 0;
        left = it + 0x70;
    }
}
template void d3_LightOctreeAdvance<MemDirect>(ppu_context*);
template void d3_LightOctreeAdvance<MemOverlay>(ppu_context*);
