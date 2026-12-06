// D3FN 00775260 GatherShadows ret=none unused=r3,f1,v2 depth=6
// Walks the scene's octree with the frustums of all shadows that belong to one object each (r4: a list of them) and adds
// every object that casts into one to its list; sorts the lists at the end. Calls with other shadows (r5, r6, and the list
// at +70 of r3) go to the lifted body.
//
// What made the original slow: for each object it called 00774BB8, which first looked the object up in every view's bits.
// That answer is only used for an object's children, which hardly any has.
#include "d3/shadow_gather.h"
#include "d3/vec3_exact.h"

D3_LIFTED_DECL(00775260);

// Does an object have children to look at? The original reads their number only for an object some view sees, so the
// recordings lack it for the others: the check (and only the check) asks the views first, as it does.
template <class M> inline bool children(uint32_t self, uint32_t comp)
{
    if constexpr (M::overlay) {
        const uint32_t views = M::r32(self + 0x58), index = M::r32(M::r32(comp) + 0x1C);
        bool seen = false;
        for (int32_t v = 0; v < (int32_t)M::r32(self + 0x5C) && v < 8 && !seen; v++) {
            const uint32_t view = views + v * 4256, word = (uint32_t)((int32_t)index / 32) * 4, bit = 1u << (index & 31);
            const uint32_t a = M::r32(view + 0x538), b = M::r32(view + 0x554);
            if (M::r32((a ? a : view + 1320) + word) & bit) continue;
            seen = (M::r32((b ? b : view + 1348) + word) & bit) != 0;
        }
        if (!seen) return false;
    }
    return M::r32(comp + 0x4C) != 0;
}

template <class M> void d3_GatherShadows(ppu_context* ctx)
{
    using namespace shadows;
    const uint32_t self = (uint32_t)ctx->gpr[3], list = (uint32_t)ctx->gpr[4], l2 = (uint32_t)ctx->gpr[5], l3 = (uint32_t)ctx->gpr[6];
    const int32_t n = (int32_t)M::r32(list + 4), n2 = (int32_t)M::r32(l2 + 4), n3 = (int32_t)M::r32(l3 + 4), np = (int32_t)M::r32(self + 0x74);
    if (n == 0 && n2 <= 0 && n3 == 0 && np == 0) return;
    enum { kMost = 32 };
    Caster s[kMost];
    const uint32_t lists = n > 0 && n <= kMost ? M::r32(list) : 0;
    bool common = n > 0 && n <= kMost && n2 == 0 && n3 == 0 && np == 0;
    for (int32_t i = 0; common && i < n; i++) common = load<M>(s[i], M::r32(lists + i * 4));
    if (!common) {
        D3_LIFTED(M, ctx, 00775260);
        return;
    }
    const uint64_t sp = ctx->gpr[1], frame = sp - 0x1E0;
    const uint32_t scene = M::r32(self), table = 0x0199B960;
    uint32_t node = scene + 18528;
    const V4 at = v4_ld<M>(scene + 19936), sizes = v4_ld<M>(scene + 19968);
    float cx = at[0], cy = at[1], cz = at[2], size = sizes[0], off = sizes[1];
    uint32_t open = 0;                  // the nodes still to see, in the memory stack
    int32_t count = 0, room = 0;
    for (;;) {
        for (int child = 0; child < 8; child++) {
            const uint32_t to = M::r32(node + 0x550 + child * 4);
            if (!to || !(M::r32(to + 0x570) >> 1)) continue;
            const float x = d3v::fma1(off, d3_rf<M>(table + (child & 4)), cx), y = d3v::fma1(off, d3_rf<M>(table + (child & 2) * 2), cy),
                        z = d3v::fma1(off, d3_rf<M>(table + (child & 1) * 4), cz);
            const float e = __builtin_fabsf(size);
            bool any = false;
            for (int32_t i = 0; i < n && !any; i++) any = touches(s[i], x + s[i].offset[0], y + s[i].offset[1], z + s[i].offset[2], e, e, e);
            if (!any) continue;
            const int32_t had = count++;
            if (count > room) {
                ctx->gpr[1] = frame - 0xA0;
                resize<M>(ctx, open, room, slack(count, room, 64), had, 64, 16);
                ctx->gpr[1] = frame;
            }
            const uint32_t p = open + (uint32_t)had * 64;
            if (!p) continue;
            const float inner = size * d3_rf<M>(0x00F29668) * d3_rf<M>(0x00F2966C);
            M::w32(p, to);
            d3_wf<M>(p + 0x10, x), d3_wf<M>(p + 0x14, y), d3_wf<M>(p + 0x18, z), M::w32(p + 0x1C, 0);
            d3_wf<M>(p + 0x20, size), d3_wf<M>(p + 0x24, size), d3_wf<M>(p + 0x28, size), M::w32(p + 0x2C, 0);
            d3_wf<M>(p + 0x30, inner), d3_wf<M>(p + 0x34, size - inner);
        }
        const int32_t objects = (int32_t)M::r32(node + 0x544);
        uint32_t comp = objects > 0 ? M::r32(node + 0x540) : 0;
        if (!comp) comp = node;
        for (int32_t o = 0; o < objects; o++, comp += 84) {
            const uint32_t flags = M::r32(comp + 0x44);
            if (children<M>(self, comp)) {      // children: the original's way
                M::w32((uint32_t)frame + 0xC0, comp);
                ctx->gpr[1] = frame;
                ctx->gpr[3] = self, ctx->gpr[4] = frame + 0xC0, ctx->gpr[5] = 1, ctx->gpr[6] = 255;
                ctx->gpr[7] = list, ctx->gpr[8] = l2, ctx->gpr[9] = l3;
                D3_CALL(M, ctx, 00775168);
                continue;
            }
            if (!(flags >> 26 & 1)) continue;
            // The scene info's flags come last when the game runs (it is seldom in the cache), first in the check, as in
            // the original: its recordings have no box of an object these rule out.
            if constexpr (M::overlay) {
                const uint32_t f = M::r32(M::r32(comp) + 0x34);
                if (!(f >> 26 & 1) || !(f >> 31)) continue;
            }
            const float ox = d3_rf<M>(comp + 16), oy = d3_rf<M>(comp + 20), oz = d3_rf<M>(comp + 24);
            const float ex = __builtin_fabsf(d3_rf<M>(comp + 28)), ey = __builtin_fabsf(d3_rf<M>(comp + 32)), ez = __builtin_fabsf(d3_rf<M>(comp + 36));
            uint32_t prim = 0;
            for (int32_t i = 0; i < n; i++) {
                if (!touches(s[i], ox + s[i].offset[0], oy + s[i].offset[1], oz + s[i].offset[2], ex, ey, ez)) continue;
                if (!prim) {
                    prim = M::r32(comp);
                    const uint32_t f = M::r32(prim + 0x34);
                    if (!(f >> 26 & 1) || !(f >> 31)) break;
                }
                const uint64_t deep = frame - 0xC0 - 0xE0;
                ctx->gpr[1] = deep;
                if (!lit_by<M>(ctx, deep, s[i].ea + 16, comp, flags)) continue;
                ctx->gpr[3] = s[i].ea, ctx->gpr[4] = prim, ctx->gpr[5] = self + 88;
                D3_CALL(M, ctx, 0076DE50);
            }
        }
        if (!count) break;
        ctx->gpr[1] = frame;
        const uint32_t p = open + (uint32_t)--count * 64;
        node = M::r32(p);
        cx = d3_rf<M>(p + 0x10), cy = d3_rf<M>(p + 0x14), cz = d3_rf<M>(p + 0x18), size = d3_rf<M>(p + 0x30), off = d3_rf<M>(p + 0x34);
        const int32_t to = slack(count, room, 64);
        if (to != room) resize<M>(ctx, open, room, to, count, 64, 16);
    }
    ctx->gpr[1] = frame;
    for (int32_t i = 0; i < n; i++) {
        const uint32_t of = M::r32(lists + i * 4), items = M::r32(of + 0x534);
        if ((int32_t)items < 2) continue;
        ctx->gpr[3] = M::r32(of + 0x530);
        ctx->gpr[4] = (uint64_t)(int64_t)(int32_t)items;
        D3_CALL(M, ctx, 0135372C);
    }
    ctx->gpr[1] = sp;
}
template void d3_GatherShadows<MemDirect>(ppu_context*);
template void d3_GatherShadows<MemOverlay>(ppu_context*);
