// D3FN 002A6780 AddOrUpdatePoint ret=f1 unused=r3 depth=2
// (array, &point, f1 = a, f2 = b, f3 = c, f4 = d, key in r8) (2 callers): every 32-byte entry (point 0, a 0xC, b 0x10,
// c 0x14, d 0x18, key 0x1C) whose point is within the constant at 002A6774 and a, b within the one at 002A6778, with
// the key, takes d, and c unless c is within that of the one at 002A677C; with none, a new entry is added (TArray
// growth through 00010390 and APP_REALLOC). Differences as the lifted fsubs compute them.
// f1, as the original leaves it: each test puts |difference| in f1, so after the search it holds the last one tested
// (|c - k3| when there are no entries); a growth call may leave its own; a new entry leaves the point's z in it.
// D3ALSO 00010390 0001028C
#include "cpu/decomp.h"
#include "d3/ppu_double.h"
#include <math.h>

template <class M> void d3_AddOrUpdatePoint(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t arr = (uint32_t)ctx->gpr[3], pt = (uint32_t)ctx->gpr[4], key = (uint32_t)ctx->gpr[8];
    const double a = ctx->fpr[1], b = ctx->fpr[2], c = ctx->fpr[3], d = ctx->fpr[4];
    const auto f = [](uint32_t at) { return (double)d3_rf<M>(at); };
    const double near_p = f(0x002A6774), near_v = f(0x002A6778), k3 = f(0x002A677C);
    const double cdiff = fabs(subs(c, k3));
    double last = cdiff;    // what f1 holds
    const auto far_ = [&last](double x, double lim) {
        const double v = fabs(x);
        last = v;
        return v > lim || v == lim;
    };
    const bool keep_c = cdiff < near_v;
    bool add = true;
    for (int32_t i = 0; i < (int32_t)M::r32(arr + 4); i++) {
        const uint32_t e = M::r32(arr) + (uint32_t)i * 32u;
        if (far_(subs(f(pt), f(e)), near_p) || far_(subs(f(pt + 4), f(e + 4)), near_p) || far_(subs(f(pt + 8), f(e + 8)), near_p))
            continue;
        if (far_(subs(a, f(e + 0xC)), near_v) || far_(subs(b, f(e + 0x10)), near_v)) continue;
        if (M::r32(e + 0x1C) != key) continue;
        d3_wf<M>(e + 0x18, (float)d);
        const float nc = keep_c ? d3_rf<M>(e + 0x14) : (float)c;
        add = false;
        d3_wf<M>(e + 0x14, nc);
    }
    ctx->fpr[1] = last;
    if (!add) return;
    const uint32_t n = M::r32(arr + 4), max = M::r32(arr + 8);
    M::w32(arr + 4, n + 1);
    if ((int32_t)(n + 1) > (int32_t)max) {
        const uint64_t sp = ctx->gpr[1];
        ctx->gpr[1] = sp - 0xB0;
        ctx->gpr[3] = (uint64_t)(int64_t)(int32_t)(n + 1);
        ctx->gpr[4] = (uint64_t)(int64_t)(int32_t)max;
        ctx->gpr[5] = 32;
        D3_CALL(M, ctx, 00010390);
        const uint32_t nm = (uint32_t)ctx->gpr[3], data = M::r32(arr);
        M::w32(arr + 8, nm);
        if (data | nm) {
            ctx->gpr[3] = data;
            ctx->gpr[4] = nm << 5;
            ctx->gpr[5] = 8;
            D3_CALL(M, ctx, 0001028C);
            M::w32(arr, (uint32_t)ctx->gpr[3]);
        }
        ctx->gpr[1] = sp;
    }
    const uint32_t e = M::r32(arr) + (n << 5);
    if (!e) return;
    d3_wf<M>(e, d3_rf<M>(pt));
    d3_wf<M>(e + 4, d3_rf<M>(pt + 4));
    const float z = d3_rf<M>(pt + 8);
    ctx->fpr[1] = (double)z;
    d3_wf<M>(e + 0xC, (float)a);
    d3_wf<M>(e + 8, z);
    d3_wf<M>(e + 0x10, (float)b);
    d3_wf<M>(e + 0x14, (float)c);
    d3_wf<M>(e + 0x18, (float)d);
    M::w32(e + 0x1C, key);
}
template void d3_AddOrUpdatePoint<MemDirect>(ppu_context*);
template void d3_AddOrUpdatePoint<MemOverlay>(ppu_context*);
