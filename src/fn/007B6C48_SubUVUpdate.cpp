// D3FN 007B6C48 SubUVUpdate ret=r3,f1 depth=3
// D3ALSO 007B6FA0
// UParticleModuleSubUV::Update(Owner, Offset, DeltaTime): which picture each particle shows, and the next one and how much of
// it; 007B6FA0 (the module's slot 0x198, which picture) written into it. The picture's number out of a table, or random.
// A particle's payload at inst + 0x1C: the time of the last choice, x and y of the picture, how much of the next, its x, y.
// r3, f1 handed back as the PPC leaves them (virtual slot): r3 0 when there is nothing to do, else the type data's slot 0x1B0
// result (0 with none), then one's address 0008C3F0 (the rows with a share of each), then particle 0's: 1 frozen, 0 too late,
// its next x; f1 dt or the type data's calls' f1, then the rows as a float, then the last time too late or the last next y
// written (its fmuls, as stored).
#include "d3/emitter_tick.h"
#include "d3/distribution_table.h"

namespace {
enum : uint32_t { kWorld = 0x0199B880, kSeed = 0x019BD6A0, kZero = 0x0008B6F0 };

// 00108DC0: FRawDistributionFloat::GetValue
template <class M> inline float value(ppu_context* ctx, uint32_t d, float time, uint32_t comp)
{
    if (d3p_has_table<M>(d)) {
        d3p_table t;
        d3p_load<M>(t, d);
        return w3at::value<M>(t, time);
    }
    ctx->gpr[3] = d;
    ctx->gpr[5] = comp;
    ctx->gpr[6] = 0;
    ctx->fpr[1] = time;
    D3_CALL(M, ctx, 00108DC0);
    return (float)ctx->fpr[1];
}

// 007B6FA0, with r1 as at its entry; the two results go to guest memory (one of them is sometimes left alone)
template <class M> inline bool picture(ppu_context* ctx, uint32_t module, uint32_t inst, uint32_t p, uint32_t method, uint32_t payload,
                                       uint32_t out_index, uint32_t out_part)
{
    const uint64_t sp = ctx->gpr[1];
    const uint32_t lod = M::r32(inst + kInstLod), req = M::r32(lod + 0x44);
    const uint32_t across = M::r32(req + 0x90), total = across * M::r32(req + 0x94);
    const float last = d3_rf<M>(payload), x = d3_rf<M>(payload + 4), y = d3_rf<M>(payload + 8);
    M::w32(out_index, (uint32_t)d3p_fctiwz(d3p_fmadds(y, (float)(double)(int32_t)across, x)));
    if (method == 1 || method == 2) {
        ctx->gpr[1] = sp - 0xD0;
        float time = d3_rf<M>(p + kPRelativeTime);
        if (M::r32(module + 0x60) >> 31)
            if (const uint32_t w = M::r32(kWorld))
                if (const uint32_t info = M::r32(M::r32(M::r32(w + 0x50) + 0x3C))) time = w3at::div(time, d3_rf<M>(info + 0x3C0));
        const float v = value<M>(ctx, module + 68, time, M::r32(inst + kInstComponent));
        ctx->gpr[1] = sp;
        const int32_t i = d3p_fctiwz(v), most = (int32_t)(total - 1);
        const int32_t n = i < 0 ? 0 : most <= i ? most : i;
        M::w32(out_index, (uint32_t)n);
        const float f = (float)n;
        const double d = (double)f - (double)v;
        const double less = d >= 0.0 ? (double)v : (double)f, more = d >= 0.0 ? (double)f : (double)v;
        if (method == 1) M::w32(out_part, 0);
        else d3_wf<M>(out_part, (float)(more - less));
        return true;
    }
    if (method != 3 && method != 4) {
        M::w32(out_part, 0);
        M::w32(out_index, 0);
        return true;
    }
    const float zero = d3_rf<M>(kZero), every = d3_rf<M>(req + 0x98);
    bool choose = every == zero;
    if (!choose) choose = d3_rf<M>(p + kPRelativeTime) - last > every || last == zero;
    if (choose) {
        const uint32_t seed = M::r32(kSeed) * 0x0BB38435u + 0x3619636Bu;
        M::w32(kSeed, seed);
        const uint32_t b = (seed & 0x007FFFFF) | 0x3F800000;
        float f;
        memcpy(&f, &b, 4);
        f = f - 1.0f;
        d3_wf<M>(out_part, f);
        M::w32(payload, M::r32(p + kPRelativeTime));
        M::w32(out_index, (uint32_t)d3p_fctiwz(f * (float)(double)(int32_t)total));
    }
    if (method == 3) M::w32(out_part, 0);
    return choose;
}
// a number times one over how many there are; none at all: no number, the PPC's positive one
template <class M> inline void put(uint32_t at, int32_t n, float by)
{
    d3_wf<M>(at, w3at::mul((float)n, by));
}
inline int32_t divide(int32_t a, int32_t b) { return b == 0 || (b == -1 && a == INT32_MIN) ? 0 : a / b; }
}  // namespace

template <class M> void d3_SubUVUpdate(ppu_context* ctx)
{
    const uint32_t module = (uint32_t)ctx->gpr[3], inst = (uint32_t)ctx->gpr[4];
    const uint64_t at = ctx->gpr[5];
    const double dt = ctx->fpr[1];
    const uint32_t lod = M::r32(inst + kInstLod);
    uint32_t req = M::r32(lod + 0x44);
    uint32_t method = M::r8(req + 0x4B);
    if (!method || !M::r32(inst + 0x1C)) { ctx->gpr[3] = 0; return; }
    if ((method == 3 || method == 4) && !M::r32(req + 0x9C)) { ctx->gpr[3] = 0; return; }
    const uint64_t entry = ctx->gpr[1], sp = entry - 0x120;
    ctx->gpr[1] = sp;
    const uint32_t f = (uint32_t)sp;
    uint32_t wanted = 1, shares = 0;
    if (const uint32_t type = d3em::cast_type_data<M>(ctx, M::r32(lod + 0x54))) {
        uint32_t code = d3em::slot_code<M>(M::r32(type), 0x1AC);
        ctx->gpr[3] = type;
        d3_icall<M>(ctx, code);
        wanted = (uint32_t)ctx->gpr[3];
        code = d3em::slot_code<M>(M::r32(type), 0x1B0);
        ctx->gpr[3] = type;
        d3_icall<M>(ctx, code);
        shares = (uint32_t)ctx->gpr[3];
    }
    ctx->gpr[1] = entry;
    if (wanted != 1) return;
    req = M::r32(lod + 0x44);
    M::w32(req + 0x50, M::r32(req + 0x50) & ~0x80000u);
    const uint32_t off = M::r32(inst + 0x1C);
    method = M::r8(req + 0x4B);
    if (!method || !off) { ctx->gpr[3] = shares; return; }
    float by_x = d3_rf<M>(0x0008C3F0), by_y = by_x;
    const float one = by_x;
    uint32_t r3v = 0x0008C3F0;
    if (shares == 1) {
        by_x = one / (float)(double)(int32_t)M::r32(req + 0x90);
        by_y = one / (float)(double)(int32_t)M::r32(req + 0x94);
        r3v = M::r32(req + 0x94);
        ctx->fpr[1] = (double)(float)(double)(int32_t)r3v;
    }
    const uint32_t indices = M::r32(inst + kInstIndices), stride = M::r32(inst + kInstStride), data = M::r32(inst + kInstData);
    ctx->gpr[1] = sp;
    double f1v = ctx->fpr[1];
    for (int32_t i = (int32_t)M::r32(inst + kInstCount) - 1; i >= 0; i--) {
        const uint32_t p = data + stride * M::r16(indices + (uint32_t)i * 2);
        if (M::r32(p + kPFlags) & 1) { r3v = 1; continue; }
        if (d3_rf<M>(p + kPRelativeTime) > one) { r3v = 0; f1v = d3_rf<M>(p + kPRelativeTime); continue; }
        const uint32_t payload = p + off;
        const uint32_t code = d3em::slot_code<M>(M::r32(module), 0x198);
        bool next;
        if (code == 0x007B6FA0) next = picture<M>(ctx, module, inst, p, method, payload, f + 0x84, f + 0x80);
        else {
            ctx->gpr[3] = module;
            ctx->gpr[4] = inst;
            ctx->gpr[5] = at;
            ctx->gpr[6] = p;
            ctx->gpr[7] = method;
            ctx->gpr[8] = payload;
            ctx->gpr[9] = f + 0x84;
            ctx->gpr[10] = f + 0x80;
            ctx->fpr[1] = dt;
            d3_icall<M>(ctx, code);
            next = (uint32_t)ctx->gpr[3] != 0;
        }
        req = M::r32(lod + 0x44);
        const int32_t index = (int32_t)M::r32(f + 0x84), across = (int32_t)M::r32(req + 0x90);
        const int32_t y = divide(index, across), x = (int32_t)((uint32_t)index - (uint32_t)y * (uint32_t)across);
        int32_t x2 = x, y2 = y;
        if (next) {
            if (x == (int32_t)((uint32_t)across - 1)) {
                x2 = 0;
                y2 = y == (int32_t)(M::r32(req + 0x94) - 1) ? 0 : (int32_t)((uint32_t)y + 1);
            } else x2 = (int32_t)((uint32_t)x + 1);
        }
        M::w32(payload + 0xC, M::r32(f + 0x80));
        put<M>(payload + 4, x, by_x);
        put<M>(payload + 8, y, by_y);
        put<M>(payload + 0x10, x2, by_x);
        put<M>(payload + 0x14, y2, by_y);
        r3v = (uint32_t)x2;
        f1v = d3_rf<M>(payload + 0x14);
    }
    ctx->gpr[1] = entry;
    ctx->gpr[3] = r3v;
    ctx->fpr[1] = f1v;
}
template void d3_SubUVUpdate<MemDirect>(ppu_context*);
template void d3_SubUVUpdate<MemOverlay>(ppu_context*);
