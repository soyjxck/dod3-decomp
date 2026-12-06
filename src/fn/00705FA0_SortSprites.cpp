// D3FN 00705FA0 SortSprites ret=none unused=r3,f1 depth=2
// FDynamicSpriteEmitterDataBase::SortSpriteParticles(this, mode, local space, count, &particles, stride, &indices, view;
// matrix, order): a key for every particle, then UE3's Sort, the largest key first. 01356010 (the sort, called only from
// here) is written into it, step for step, since it decides the order of equal keys.
#include "d3/particle.h"

void func_00705FA0_lifted(ppu_context*);

namespace {
struct Item {
    uint32_t index;             // as in memory
    float z;
};
enum : int { kMost = 2048 };

// 01356010. Quicksort with the pieces of 8 and fewer done by selection, the larger piece put aside.
inline void sort(Item* a, int n)
{
    if (n < 2) return;
    struct Range {
        int lo, hi;
    } stack[32];
    int top = 0;
    stack[0] = { 0, n - 1 };
    do {
        int lo = stack[top].lo, hi = stack[top].hi;
        for (;;) {
            const int count = hi - lo + 1;
            if (count <= 8) {
                for (; hi > lo; hi--) {
                    int m = lo;
                    for (int i = lo + 1; i <= hi; i++)
                        if (!(a[i].z >= a[m].z)) m = i;
                    const Item t = a[m];
                    a[m] = a[hi];
                    a[hi] = t;
                }
                break;
            }
            const int mid = lo + count / 2;
            Item t = a[mid];
            a[mid] = a[lo];
            a[lo] = t;
            const float pivot = t.z;
            int left = lo, right = hi + 1;
            for (;;) {
                do left++;
                while (left <= hi && a[left].z >= pivot);
                do right--;
                while (right > lo && a[right].z < pivot);
                if (left > right) break;
                t = a[left];
                a[left] = a[right];
                a[right] = t;
            }
            t = a[lo];
            a[lo] = a[right];
            a[right] = t;
            if (right - 1 - lo >= hi - left) {
                if (lo + 1 < right) stack[top++] = { lo, right - 1 };
                if (hi <= left) break;
                lo = left;
            } else {
                if (hi > left) stack[top++] = { left, hi };
                if (lo + 1 >= right) break;
                hi = right - 1;
            }
        }
    } while (--top >= 0);
}
}  // namespace

template <class M> void d3_SortSprites(ppu_context* ctx)
{
    const uint32_t mode = (uint32_t)ctx->gpr[4];
    const bool local = (uint32_t)ctx->gpr[5] != 0;
    const int32_t n = (int32_t)ctx->gpr[6];
    if (n <= 0) return;
    if (mode < 1 || mode > 4 || n > kMost) {
        if constexpr (M::overlay) dod3_ovl_call(ctx, 0x00705FA0u);
        else {
            func_00705FA0_lifted(ctx);
            dod3_drain(ctx);
        }
        return;
    }
    const uint32_t data = M::r32((uint32_t)ctx->gpr[7]), stride = (uint32_t)ctx->gpr[8], indices = M::r32((uint32_t)ctx->gpr[9]),
                   view = (uint32_t)ctx->gpr[10];
    const uint32_t sp = (uint32_t)ctx->gpr[1];
    const uint32_t order = M::r32(sp + 0x7C);
    Item a[kMost];
    if (mode <= 2) {
        const uint32_t matrix = M::r32(sp + 0x74);
        d3p_v4 m0 = d3p_zero(), m1 = m0, m2 = m0, m3 = m0;
        if (local) {
            m0 = d3p_ld3<M>(matrix);
            m1 = d3p_ld3<M>(matrix + 0x10);
            m2 = d3p_ld3<M>(matrix + 0x20);
            m3 = d3p_ld3<M>(matrix + 0x30);
        }
        float vx = 0, vy = 0, vz = 0, vw = 0;
        d3p_v4 eye = m0;
        if (mode == 1) {
            vx = d3_rf<M>(view + 0x278);
            vy = d3_rf<M>(view + 0x288);
            vz = d3_rf<M>(view + 0x298);
            vw = d3_rf<M>(view + 0x2A8);
        } else eye = d3p_ld3<M>(view + 0x370);
        for (int32_t i = 0; i < n; i++) {
            d3p_v4 pos = d3p_ld3<M>(data + stride * M::r16(indices + (uint32_t)i * 2) + kPLocation);
            if (local) {
                d3p_v4 t = d3p_mul(d3p_splat<1>(pos), m1);
                t = d3p_madds(d3p_splat<0>(pos), m0, t);
                pos = d3p_add(d3p_madds(d3p_splat<2>(pos), m2, t), m3);
            }
            a[i].index = (uint32_t)i;
            if (mode == 1) a[i].z = d3p_fmadds(d3p_y(pos), vy, d3p_fmadds(d3p_z(pos), vz, d3p_fmadds(d3p_x(pos), vx, vw)));
            else {
                const d3p_v4 d = d3p_sub(eye, pos);
                const float x = d3p_x(d), y = d3p_y(d), z = d3p_z(d);
                a[i].z = d3p_fmadds(z, z, d3p_fmadds(x, x, y * y));
            }
            if (a[i].z != a[i].z) a[i].z = __builtin_nanf("");      // as the PPU leaves one: 7FC00000
        }
    } else {
        const float one = mode == 4 ? d3_rf<M>(0x0008C3F0) : 0.0f;
        for (int32_t i = 0; i < n; i++) {
            const float t = d3_rf<M>(data + stride * M::r16(indices + (uint32_t)i * 2) + kPRelativeTime);
            a[i].index = (uint32_t)i;
            a[i].z = mode == 3 ? t : one - t;
        }
    }
    sort(a, n);
    for (int32_t i = 0; i < n; i++) {
        uint32_t z;
        memcpy(&z, &a[i].z, 4);
        M::w64(order + (uint32_t)i * 8, (uint64_t)a[i].index << 32 | z);
    }
}
template void d3_SortSprites<MemDirect>(ppu_context*);
template void d3_SortSprites<MemOverlay>(ppu_context*);
