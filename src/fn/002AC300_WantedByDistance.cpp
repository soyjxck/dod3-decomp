// D3FN 002AC300 WantedByDistance ret=none unused=r3,f1 depth=2
// FStreamingManagerTexture: how large each streamed texture is wanted, from the components that move. Every element of the
// list is reset; then each component of the sparse list at 0x9C raises its textures' size and lowers their distance, over
// the views. What depends on the component and the view alone is worked out once, not for each of its textures.
#include "d3/vec3_exact.h"

namespace {
enum : uint32_t {
    kComps = 0x9C,              // sparse array: 48 bytes each
    kBits = 0xA8,               // which are in use: four words here, or at 0xB8 when there are more
    kBitsHeap = 0xB8,
    kNumBits = 0xBC,
    kViews = 0x90,              // TArray of 32 bytes; count at 0x94
    kList = 0xD8,               // TArray of streamed textures, 160 bytes each; count at 0xDC
    kElement = 160,
    kConst = 0x002AC2EC,        // least radius, 1, 0.5, 3 (as they stand in the executable)
};
constexpr int kMaxViews = 8;

struct View { float x, y, z, size; };
struct Seen {                   // one component from one view
    bool near_by;
    float dist2, rsqrt, size;
};
}  // namespace

template <class M> void d3_WantedByDistance(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3];
    const uint64_t sp = ctx->gpr[1];
    {
        const uint32_t n = M::r32(self + kList + 4), data = n && (int32_t)n > 0 ? M::r32(self + kList) : 0;
        for (int32_t i = 0; i < (int32_t)n; i++) {
            const uint32_t e = data + (uint32_t)i * kElement;
            M::w32(e + 0x14, 0);
            M::w32(e + 0x78, 0x7F7FFFFF);
        }
    }
    uint32_t word = 0, left = 0xFFFFFFFFu;      // the word of the bit array, and which of its bits are still to come
    for (;;) {
        // the next bit that is set
        const uint32_t heap = M::r32(self + kBitsHeap), bits = heap ? heap : self + kBits;
        uint32_t w = M::r32(bits + word * 4) & left;
        while (!w) {
            const int32_t last = ((int32_t)M::r32(self + kNumBits) - 1) / 32;
            word++;
            if ((int32_t)word > last) return;
            left = 0xFFFFFFFFu;
            w = M::r32(bits + word * 4);
        }
        const uint32_t low = w & (0u - w), bit = word * 32 + 31 - (uint32_t)__builtin_clz(low);
        left &= ~low;
        if ((int32_t)bit >= (int32_t)M::r32(self + kNumBits)) return;
        const uint32_t c = M::r32(self + kComps) + bit * 48;
        if ((M::r32(c + 0x24) & 0xC0000000u) != 0x80000000u) continue;
        const float radius = d3_rf<M>(c + 0x1C);
        if (__builtin_fabsf(radius) < d3_rf<M>(kConst)) continue;
        const uint32_t count = M::r32(c + 8);
        if ((int32_t)count <= 0) continue;
        const uint32_t insts = M::r32(c + 4);
        const int32_t n = (int32_t)M::r32(self + kList + 4);
        uint32_t list = 0;
        float one = 0, half = 0, three = 0;
        Seen seen[kMaxViews];
        uint32_t views = 0, nviews = 0;
        bool ready = false;
        auto look = [&](uint32_t v) {           // the component from view v
            const float vy = d3_rf<M>(v + 4), vx = d3_rf<M>(v), vz = d3_rf<M>(v + 8);
            const float dy = d3_rf<M>(c + 0x14) - vy, dx = d3_rf<M>(c + 0x10) - vx, dz = d3_rf<M>(c + 0x18) - vz;
            const float least = d3_rf<M>(0x01A15CFC);
            const float d2 = d3v::fma1(dz, dz, d3v::fma1(dx, dx, dy * dy));
            float d = -d3v::fma1(radius, radius, -d2);
            d = (double)(d - least) >= 0.0 ? d : least;
            Seen s;
            s.size = d3_rf<M>(v + 0xC) * d3_rf<M>(v + 0x14);
            s.near_by = d <= one;
            s.dist2 = d;
            s.rsqrt = 0;
            if (!s.near_by) {
                const float q = (float)(1.0 / sqrt((double)d));
                s.rsqrt = (q * half) * -d3v::fma1(q * q, d, -three);
            }
            return s;
        };
        bool valid = true;
        for (uint32_t k = 0; k < count; k++) {
            const uint32_t inst = insts + k * 12, tex = M::r32(inst);
            const int32_t at = tex ? (int32_t)M::r32(tex + 0x180) : -1;      // (the original reads through a null pointer first)
            valid = at >= 0 && at < n && M::r32(tex + 0x138) >> 31 && !(M::r32(tex + 0x3C) & 0x00800000u) &&
                    (int32_t)M::r32(tex + 0xCC) > (int32_t)M::r32(0x01991248);
            if (!valid) break;
            if (!ready) {
                ready = true;
                list = M::r32(self + kList);
                one = d3_rf<M>(kConst + 4);
                half = d3_rf<M>(kConst + 8);
                three = d3_rf<M>(kConst + 12);
                nviews = M::r32(self + kViews + 4);
                if ((int32_t)nviews < 0) nviews = 0;
                if (nviews) views = M::r32(self + kViews);
            }
            const uint32_t e = list + (uint32_t)at * kElement, state = M::r32(e + 0x98);
            valid = !(state & 0x00400000u);
            if (!valid) break;
            M::w32(e + 0x98, state | 0x04000000u);
            const int32_t group = (int32_t)M::r32(e + 0x60);
            const float boost = (group == 17 ? d3_rf<M>(0x01991340) : group == 22 ? d3_rf<M>(0x01991344) : one) * d3_rf<M>(e + 0x94);
            if (!nviews) continue;
            float wanted = d3_rf<M>(e + 0x14), nearest = d3_rf<M>(e + 0x78);
            const float b = d3_rf<M>(inst + 4), a = radius * d3_rf<M>(inst + 8), size = b * a;
            bool close = false;
            for (uint32_t v = 0; v < nviews; v++) {
                Seen s;
                if (v < kMaxViews && k) s = seen[v];
                else {
                    s = look(views + v * 32);
                    if (v < kMaxViews) seen[v] = s;
                }
                if (s.near_by) {
                    close = true;
                    break;
                }
                nearest = (double)(nearest - s.dist2) >= 0.0 ? s.dist2 : nearest;
                const float x = (size * s.rsqrt) * (s.size * boost);
                wanted = (double)(wanted - x) >= 0.0 ? wanted : x;
            }
            d3_wf<M>(e + 0x78, close ? one : nearest);
            if (close) M::w32(e + 0x14, 0x49800000);
            else d3_wf<M>(e + 0x14, wanted);
        }
        if (!valid) {
            ctx->gpr[1] = sp - 0xE0;
            ctx->gpr[3] = self;
            ctx->gpr[4] = M::r32(c);
            d3_icall<M>(ctx, M::r32(M::r32(M::r32(self) + 0x58)));
            ctx->gpr[1] = sp;
        }
    }
}
template void d3_WantedByDistance<MemDirect>(ppu_context*);
template void d3_WantedByDistance<MemOverlay>(ppu_context*);
