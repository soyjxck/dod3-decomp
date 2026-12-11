// D3FN 012A82E8 UpdateOcclusion ret=r3 unused=f1 depth=3
// f1: scratch of the callees the native replaces (00E9740C, 00613870, 0061CE34 on a batch with room) and of the eye/near-plane compares; not reachable natively (Mac's liveness pass to prove unused)
// Is this primitive occluded in this view? (view state, the primitive's compact record, view, -, -, &is it proven
// visible; f1: the time.) Takes the result of its occlusion query, gives the query back to the pool and asks for the next one:
// the primitive's box goes into the batch of boxes the view draws as queries.
#include "d3/ptr_map.h"

namespace {
enum : uint32_t {
    kFrozen = 0x01A21C40,       // occlusion is not to be looked at
    kGiven = 0x01A21C38,        // queries in pools; +4 those in use
    kEngine = 0x01999164,
    kRandomAt = 0x01A1E44C,     // where in the table of random numbers that follows
    kNumbers = 0x0118E010,      // 0; +8 (double) 1; +10 1
};
inline float fma2(float a, float c, float b) { return (float)__builtin_fma((double)a, (double)c, (double)b); }

// TArray's "how much room for num" (00010390), for words
inline int32_t slack4(int32_t num, int32_t max)
{
    if (max > num) return max;          // (one more element: it never shrinks here)
    if (num <= 0) return 0;
    if (max == 0 && num <= 4) return 4;
    if (max == 0 && num <= 6) return 6;
    const int32_t r = (int32_t)((uint32_t)num + (uint32_t)((int32_t)(3u * (uint32_t)num) / 8) + 16);
    return num > r ? 0x7FFFFFFF : r;
}

template <class M> inline void destroy(ppu_context* ctx, uint32_t sp, uint32_t object)
{
    ctx->gpr[1] = sp;
    ctx->gpr[3] = object;
    d3_icall<M>(ctx, M::r32(M::r32(M::r32(object) + 4)));
}

// 00613870: the query goes back to the pool, unless somebody else holds it too
template <class M> inline void release(ppu_context* ctx, uint32_t sp, uint32_t pool, uint32_t holder)
{
    const uint32_t q = M::r32(holder);
    if (!q) return;
    if (M::r32(q + 4) == 1) {
        const int32_t n = (int32_t)M::r32(pool + 8), max = (int32_t)M::r32(pool + 12);
        M::w32(pool + 8, n + 1);
        if (n + 1 > max) {
            const int32_t room = slack4(n + 1, max);
            const uint32_t p = M::r32(pool + 4);
            M::w32(pool + 12, room);
            if (p | (uint32_t)room) {
                ctx->gpr[1] = sp;
                ctx->gpr[3] = p;
                ctx->gpr[4] = (uint32_t)room << 2;
                ctx->gpr[5] = 8;
                D3_CALL(M, ctx, 0001028C);
                M::w32(pool + 4, (uint32_t)ctx->gpr[3]);
            }
        }
        if (const uint32_t at = M::r32(pool + 4) + ((uint32_t)n << 2)) {
            M::w32(at, q);
            M::w32(q + 4, M::r32(q + 4) + 1);
        }
        M::w32(kGiven, M::r32(kGiven) + 1);
        M::w32(kGiven + 4, M::r32(kGiven + 4) - 1);
        if (const uint32_t batch = M::r32(q + 8)) {         // 008B6C7C: not waited for any more
            const uint32_t index = M::r32(q + 12);
            M::w32(q + 12, 0);
            M::w32(q + 16, 0);
            M::w32(batch + index * 4 + 0xC80, 0);
            M::w32(q + 8, 0);
        }
    }
    M::w32(holder, 0);
    const uint32_t left = M::r32(q + 4) - 1;
    M::w32(q + 4, left);
    if (!left) destroy<M>(ctx, sp, q);
}

// 0061CE34: the box into the batch; the batch's query
template <class M> inline uint32_t batch_box(ppu_context* ctx, uint32_t sp, uint32_t batch, uint32_t at, const float* origin, uint32_t extent)
{
    const uint32_t count = M::r32(batch + 0x20);
    ctx->gpr[1] = sp;
    if (!count || count >= M::r32(batch + 0x1C)) {          // a new batch
        for (int i = 0; i < 3; i++) d3_wf<M>(at + i * 4, origin[i]);
        ctx->gpr[3] = batch;
        ctx->gpr[4] = at;
        ctx->gpr[5] = extent;
        D3_CALL(M, ctx, 0061CE34);
        return (uint32_t)ctx->gpr[3];
    }
    const uint32_t n = M::r32(batch + 0x10);
    uint32_t to;
    if ((int32_t)(n + 1) <= (int32_t)M::r32(batch + 0x14)) {
        M::w32(batch + 0x10, n + 1);
        to = M::r32(batch + 0xC) + n * 24;
    } else {
        ctx->gpr[1] = sp - 0xB0;
        ctx->gpr[3] = 24;
        ctx->gpr[4] = batch + 0xC;
        D3_CALL(M, ctx, 0129D300);
        to = (uint32_t)ctx->gpr[3];
    }
    for (int i = 0; i < 3; i++) d3_wf<M>(to + i * 4, origin[i]);
    M::move(to + 12, extent, 12);
    M::w32(batch + 0x20, count + 1);
    return M::r32(batch + 0x18);
}
}  // namespace

template <class M> void d3_UpdateOcclusion(ppu_context* ctx)
{
    const uint32_t state = (uint32_t)ctx->gpr[3], prim = (uint32_t)ctx->gpr[4], view = (uint32_t)ctx->gpr[5], out = (uint32_t)ctx->gpr[8];
    const double now = ctx->fpr[1];
    const uint64_t r1 = ctx->gpr[1];
    const uint32_t sp = (uint32_t)r1 - 0x140;
    uint32_t info = M::r32(prim);

    // the depth priority group; a primitive in the world's can be occluded
    uint32_t group = M::r32(info + 0x44);
    if (group >> 28 & 1) {
        const uint32_t proxy = M::r32(info + 4);
        const uint32_t w = M::r32(proxy + 0x74);
        group = w >> 18;
        if (w >> 22 & 1) {
            const uint32_t list = M::r32(proxy + 0x78), end = list + (M::r32(proxy + 0x7C) << 2), me = M::r32(view + 0x14);
            for (uint32_t p = list; p < end; p += 4)
                if (M::r32(p) == me) {
                    group = w >> 15;
                    break;
                }
        }
    } else group >>= 21;
    bool can = false;
    if ((group & 7) == 1) {
        const uint32_t proxy = M::r32(info + 4), code = M::r32(M::r32(M::r32(proxy) + 0x44));
        if (code == 0x00049D20) can = true;                 // return 1
        else if (code != 0x000C4800) {                      // return 0
            ctx->gpr[1] = sp;
            ctx->gpr[3] = proxy;
            ctx->gpr[4] = view;
            d3_icall<M>(ctx, code);
            can = (uint32_t)ctx->gpr[3] != 0;
            info = M::r32(prim);
        }
    }
    if (can)
        if (const uint32_t known = M::r32(view + 0x1040)) {
            const int32_t id = (int32_t)M::r32(info + 0x40);
            if (id >= 0 && !(M::r8(known + (id >> 3)) >> (id & 7) & 1)) {
                ctx->gpr[1] = r1;
                ctx->gpr[3] = 1;
                return;
            }
        }
    if (M::r32(kFrozen)) {
        M::w32(out, 1);
        ctx->gpr[1] = r1;
        ctx->gpr[3] = 0;
        return;
    }

    const uint32_t map = state + 0x340, key = M::r32(info + 8), h = ptr_map::hash(key);
    const uint32_t index = ptr_map::find<M, 32>(map, key, h);
    uint32_t e;
    bool occluded = false, certain = false;
    if (index == 0xFFFFFFFFu) {                             // first seen
        const ptr_map::Place p = ptr_map::add<M, 32>(map, [&] {
            ctx->gpr[1] = sp;
            ctx->gpr[3] = sp + 0x74;
            ctx->gpr[4] = map;
            D3_CALL(M, ctx, 00F11E34);
            return ptr_map::Place{ M::r32(sp + 0x74), M::r32(sp + 0x78) };
        });
        if (p.at) {
            M::w32(p.at, key);
            M::fill(p.at + 4, 0, 20);
            M::w32(p.at + 24, 0xFFFFFFFFu);
        }
        ptr_map::link<M, 32>(map, p, h, [&](uint32_t n) {
            ctx->gpr[1] = sp;
            ctx->gpr[3] = map;
            ctx->gpr[4] = (uint64_t)(int64_t)(int32_t)n;
            ctx->gpr[5] = 0;
            D3_CALL(M, ctx, 012A7E94);
            return (uint32_t)ctx->gpr[3] != 0;
        });
        e = M::r32(map) + p.index * 32;
        certain = !can;
    } else {
        e = M::r32(map) + index * 32;
        const uint32_t w = M::r32(view + 0xF38);
        const uint32_t q = M::r32(e + 4);
        if (w >> 27 & 1) certain = w >> 26 & 1;
        else if (!can) certain = true;
        else if (q) {
            uint32_t pixels;
            bool ready = true;
            if (!M::r32(q + 8)) pixels = M::r32(q + 16);
            else {
                M::w32(sp + 0x70, 0);
                ctx->gpr[1] = sp;
                ctx->gpr[3] = q;
                ctx->gpr[4] = sp + 0x70;
                ctx->gpr[5] = 1;
                D3_CALL(M, ctx, 008B6CB8);
                ready = (uint32_t)ctx->gpr[3] != 0;
                pixels = ready ? M::r32(sp + 0x70) : 0;
            }
            if (ready) {
                occluded = !pixels;
                d3_wf<M>(e + 16, pixels ? (float)(double)pixels * d3_rf<M>(view + 0x1098) : d3_rf<M>(kNumbers));
                certain = !M::r32(e + 20);
            }
        } else {
            const uint32_t engine = M::r32(kEngine);
            occluded = !((double)(d3_rf<M>(e + 8) + d3_rf<M>(engine + 0x55C)) >= now);
            d3_wf<M>(e + 16, occluded || (M::r32(info + 0x44) >> 30 & 1) ? d3_rf<M>(kNumbers) : d3_rf<M>(engine + 0x564));
            certain = true;
        }
        release<M>(ctx, sp - 0x90, state + 0x60, e + 4);
    }
    d3_wf<M>(e + 12, (float)now);

    bool seen;      // proven visible: the time goes into the entry
    if (can && !(M::r32(view + 0xF38) >> 26 & 1)) {
        const float ox = d3_rf<M>(prim + 4), oy = d3_rf<M>(prim + 8), oz = d3_rf<M>(prim + 12);
        info = M::r32(prim);
        bool ask;
        if (M::r32(view + 0x4A0)) {
            const float x = d3_rf<M>(prim + 16), y = d3_rf<M>(prim + 20), z = d3_rf<M>(prim + 24);
            if (M::r32(info + 0x44) >> 24 & 1) {            // is the eye outside the box?
                const float vx = d3_rf<M>(view + 0x370), vy = d3_rf<M>(view + 0x374), vz = d3_rf<M>(view + 0x378);
                ask = vx <= ox - x || vx >= ox + x || vy <= oy - y || vy >= oy + y || vz <= oz - z || !(vz < oz + z);
            } else {                                        // is the box beyond the near plane?
                const float a = d3_rf<M>(view + 0x4B0), b = d3_rf<M>(view + 0x4B4), c = d3_rf<M>(view + 0x4B8);
                const float d = fma2(c, oz, fma2(a, ox, b * oy)) - d3_rf<M>(view + 0x4BC);
                const float push = __builtin_fabsf(a * x) + __builtin_fabsf(b * y) + __builtin_fabsf(c * z);
                ask = !(d >= -push);
            }
        } else {
            double one;
            const uint64_t bits = M::r64(kNumbers + 8);
            memcpy(&one, &bits, 8);
            ask = !((double)d3_rf<M>(prim + 0x1C) >= one);
        }
        if (!ask) {
            occluded = false;
            seen = true;
        } else {
            uint32_t grouped = 0;
            bool query = true;
            if (M::r32(info + 0x44) >> 31) {
                if (occluded) grouped = 1;
                else if (certain) {                         // the fewer pixels, the more often
                    const float least = d3_rf<M>(M::r32(kEngine) + 0x564), part = d3_rf<M>(e + 16) / least, one = d3_rf<M>(kNumbers + 16);
                    uint32_t at = M::r32(kRandomAt);
                    if (at >= 0xDF3) at = 0;
                    M::w32(kRandomAt, at + 1);
                    query = !((part - one >= 0.0f ? part : one) * d3_rf<M>(kRandomAt + 4 + at * 4) >= least);
                }
            }
            if (query) {
                const float origin[3] = { ox + d3_rf<M>(view + 0x250), oy + d3_rf<M>(view + 0x254), oz + d3_rf<M>(view + 0x258) };
                const uint32_t q = batch_box<M>(ctx, sp, view + (grouped ? 0x106C : 0x1044), sp + (grouped ? 0x7C : 0x88), origin, prim + 16);
                const uint32_t old = M::r32(e + 4);
                M::w32(e + 4, q);
                if (q) M::w32(q + 4, M::r32(q + 4) + 1);
                if (old) {
                    const uint32_t left = M::r32(old + 4) - 1;
                    M::w32(old + 4, left);
                    if (!left) destroy<M>(ctx, sp, old);
                }
            }
            M::w32(e + 20, grouped);
            seen = certain && !occluded;
        }
    } else seen = certain && !occluded;
    if (seen) d3_wf<M>(e + 8, (float)now);
    M::w32(out, seen);
    ctx->gpr[1] = r1;
    ctx->gpr[3] = occluded;
}
template void d3_UpdateOcclusion<MemDirect>(ppu_context*);
template void d3_UpdateOcclusion<MemOverlay>(ppu_context*);
