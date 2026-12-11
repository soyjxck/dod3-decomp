// D3FN 0071F740 TrailFillVertices ret=r3,f1 depth=1
// A trail emitter's vertices: (emitter data, vertex buffer description). Each trail is walked from its head particle
// along the chain (the low 14 bits of a payload's first word: the next particle, 0x3FFF none). A particle of one step
// writes its two edge points as they are; one of N > 1 steps writes N pairs along a cubic Hermite curve from the
// previous particle to it (the two points with their tangents), colour, size, the V coordinate and the extra colour
// moving linearly. Vertices are 76 bytes, or 92 with the extra colour; U grows by 1 / (vertices / 2) a pair. Returns 0.
// f1 is left as the original leaves it: the U step once a particle has been written, else the 1 at 0071F728.
#include "d3/vec3_exact.h"

namespace {
using d3v::fma1;

template <class M> inline void copy(uint32_t to, uint32_t from) { M::w32(to, M::r32(from)); }
}  // namespace

template <class M> void d3_TrailFillVertices(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3], desc = (uint32_t)ctx->gpr[4];
    const uint32_t kc = 0x0071F728;                           // 1, 0, 2, 3, -2
    const float one = d3_rf<M>(kc);
    const int32_t half = (int32_t)M::r32(desc + 4) / 2;
    const float step = one / (float)(double)(int64_t)half;
    uint32_t out = M::r32(desc + 0xC);
    const uint32_t base = M::r32(self + 0xA8);
    const uint32_t k1 = 0x3F800000u;

    bool wrote = false;
    for (int32_t i = 0; i < (int32_t)M::r32(self + 0xA0); i++) {
        const uint32_t list = M::r32(self + 0xB4), each = M::r32(self + 0xA4), at = M::r32(self + 0x148);
        uint32_t part = each * M::r16(list + 2u * (uint32_t)i) + base;
        uint32_t pay = part + at;
        const uint32_t head = M::r32(pay);
        if ((head & 0xF0000000u) != 0x40000000u && (head & 0xF0000000u) != 0x10000000u) continue;
        if ((head & 0x3FFF) == 0x3FFF) continue;
        uint32_t stride = 0x4C;
        bool lerp_extra = false;
        if (M::r32(self + 0x6C) >> 31) {
            stride = 0x5C;
            lerp_extra = (int32_t)M::r32(self + 0x110) > 0;
        }
        const float zero = d3_rf<M>(kc + 4);
        float u = zero;
        uint32_t prev_pay = 0, prev_part = 0, ex_cur = 0, ex_prev = 0;
        while (pay) {
            wrote = true;
            const float scale = d3_rf<M>(self + 0xC8);
            const float size = d3_rf<M>(part + 0x50) * scale;
            const int32_t n = (int32_t)M::r32(pay + 0x1C);
            if (n > 1) {
                float P[12], Q[12];
                for (uint32_t k = 0; k < 12; k++) P[k] = d3_rf<M>(pay + 0x28 + 4 * k);
                const float seg = one / (float)(double)(int64_t)n;
                for (uint32_t k = 0; k < 12; k++) Q[k] = d3_rf<M>(prev_pay + 0x28 + 4 * k);
                const float c60 = d3_rf<M>(part + 0x60), c64 = d3_rf<M>(part + 0x64);
                const float c68 = d3_rf<M>(part + 0x68), c6C = d3_rf<M>(part + 0x6C);
                const float d60 = d3_rf<M>(prev_part + 0x60) - c60, d64 = d3_rf<M>(prev_part + 0x64) - c64;
                const float d68 = d3_rf<M>(prev_part + 0x68) - c68, d6C = d3_rf<M>(prev_part + 0x6C) - c6C;
                const float psize = d3_rf<M>(prev_part + 0x50);
                if (lerp_extra) {
                    const uint32_t off = M::r32(self + 0x110);
                    ex_cur = part + off;
                    ex_prev = prev_part + off;
                }
                const float c2 = d3_rf<M>(kc + 8), c3 = d3_rf<M>(kc + 0xC), c4 = d3_rf<M>(kc + 0x10);
                const float dsize = fma1(psize, scale, -size);
                float x0 = one, x1 = one, x2 = one, x3 = one;
                for (int32_t r = n - 1; r >= 0; r--) {
                    const float s = d3_rf<M>(self + 0x158);
                    const float t = seg * (float)(double)(int64_t)r;
                    const float t2 = t * t, t3 = t2 * t;
                    const float a = t2 * c3;
                    const float h10 = -fma1(t2, c2, -t3) + t;     // t^3 - 2t^2 + t
                    const float h00 = fma1(t3, c2, -a) + one;     // 2t^3 - 3t^2 + 1
                    const float h01 = fma1(t3, c4, a);            // -2t^3 + 3t^2
                    const float h11 = t3 - t2;                    // t^3 - t^2
                    const float x = fma1(Q[0], h01, fma1(Q[3] * s, h11, fma1(P[0], h00, P[3] * s * h10)));
                    const float y = fma1(Q[1], h01, fma1(Q[4] * s, h11, fma1(P[1], h00, P[4] * s * h10)));
                    const float z = fma1(Q[2], h01, fma1(Q[5] * s, h11, fma1(P[2], h00, P[5] * s * h10)));
                    const float x_ = fma1(Q[6], h01, fma1(Q[9] * s, h11, fma1(P[6], h00, P[9] * s * h10)));
                    const float y_ = fma1(Q[7], h01, fma1(Q[10] * s, h11, fma1(P[7], h00, P[10] * s * h10)));
                    const float z_ = fma1(Q[8], h01, fma1(Q[11] * s, h11, fma1(P[8], h00, P[11] * s * h10)));
                    const float r60 = fma1(d60, t, c60), r64 = fma1(d64, t, c64);
                    const float r68 = fma1(d68, t, c68), r6C = fma1(d6C, t, c6C);
                    const float sz = fma1(t, dsize, size);
                    if (ex_cur && ex_prev) {
                        const float e0 = d3_rf<M>(ex_cur), e1 = d3_rf<M>(ex_cur + 4);
                        const float e2 = d3_rf<M>(ex_cur + 8), e3 = d3_rf<M>(ex_cur + 12);
                        x0 = fma1(d3_rf<M>(ex_prev) - e0, t, e0);
                        x1 = fma1(d3_rf<M>(ex_prev + 4) - e1, t, e1);
                        x2 = fma1(d3_rf<M>(ex_prev + 8) - e2, t, e2);
                        x3 = fma1(d3_rf<M>(ex_prev + 12) - e3, t, e3);
                    }
                    float v = u;
                    if ((M::r32(self + 0x88) >> 26) & 1) {
                        const float vc = d3_rf<M>(pay + 0x14);
                        v = fma1(t, d3_rf<M>(prev_pay + 0x14) - vc, vc);
                    }
                    for (int side = 0; side < 2; side++) {
                        const float px = side ? x_ : x, py = side ? y_ : y, pz = side ? z_ : z;
                        d3_wf<M>(out + 0x00, px);
                        d3_wf<M>(out + 0x04, py);
                        d3_wf<M>(out + 0x08, pz);
                        d3_wf<M>(out + 0x0C, px);
                        d3_wf<M>(out + 0x10, py);
                        d3_wf<M>(out + 0x14, pz);
                        d3_wf<M>(out + 0x18, sz);
                        d3_wf<M>(out + 0x1C, sz);
                        d3_wf<M>(out + 0x20, sz);
                        d3_wf<M>(out + 0x3C, u);
                        if (side) M::w32(out + 0x40, k1); else d3_wf<M>(out + 0x40, zero);
                        d3_wf<M>(out + 0x44, v);
                        if (side) M::w32(out + 0x48, k1); else d3_wf<M>(out + 0x48, zero);
                        copy<M>(out + 0x24, part + 0x2C);
                        d3_wf<M>(out + 0x2C, r60);
                        d3_wf<M>(out + 0x30, r64);
                        d3_wf<M>(out + 0x34, r68);
                        d3_wf<M>(out + 0x38, r6C);
                        if (M::r32(self + 0x6C) >> 31) {
                            d3_wf<M>(out + 0x4C, x0);
                            d3_wf<M>(out + 0x50, x1);
                            d3_wf<M>(out + 0x54, x2);
                            d3_wf<M>(out + 0x58, x3);
                        }
                        out += stride;
                    }
                    u = u + step;
                }
            } else {
                if (lerp_extra) ex_cur = part + M::r32(self + 0x110);
                const float v = (M::r32(self + 0x88) >> 26) & 1 ? d3_rf<M>(pay + 0x14) : u;
                for (int side = 0; side < 2; side++) {
                    const uint32_t from = pay + (side ? 0x40 : 0x28);
                    copy<M>(out + 0x00, from);
                    copy<M>(out + 0x04, from + 4);
                    copy<M>(out + 0x08, from + 8);
                    copy<M>(out + 0x0C, part);
                    copy<M>(out + 0x10, part + 4);
                    copy<M>(out + 0x14, part + 8);
                    d3_wf<M>(out + 0x18, size);
                    d3_wf<M>(out + 0x1C, size);
                    d3_wf<M>(out + 0x20, size);
                    d3_wf<M>(out + 0x3C, u);
                    if (side) M::w32(out + 0x40, k1); else d3_wf<M>(out + 0x40, zero);
                    d3_wf<M>(out + 0x44, v);
                    if (side) M::w32(out + 0x48, k1); else d3_wf<M>(out + 0x48, zero);
                    copy<M>(out + 0x24, part + 0x2C);
                    copy<M>(out + 0x2C, part + 0x60);
                    copy<M>(out + 0x30, part + 0x64);
                    copy<M>(out + 0x34, part + 0x68);
                    copy<M>(out + 0x38, part + 0x6C);
                    if (M::r32(self + 0x6C) >> 31) {
                        for (uint32_t k = 0; k < 16; k += 4) {
                            if (ex_cur) copy<M>(out + 0x4C + k, ex_cur + k);
                            else M::w32(out + 0x4C + k, k1);
                        }
                    }
                    out += stride;
                }
                u = u + step;
            }
            // The next particle of the chain.
            prev_pay = pay;
            prev_part = part;
            pay = part = 0;
            const uint32_t next = M::r32(prev_pay) & 0x3FFF;
            if (next != 0x3FFF) {
                part = M::r32(self + 0xA4) * next + base;
                pay = part + M::r32(self + 0x148);
            }
        }
    }
    ctx->gpr[3] = 0;
    ctx->fpr[1] = wrote ? step : one;
}
template void d3_TrailFillVertices<MemDirect>(ppu_context*);
template void d3_TrailFillVertices<MemOverlay>(ppu_context*);
