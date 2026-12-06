// D3FN 002ABF68 UpdateStreamingTextures ret=none unused=r3,f1 depth=3
// FStreamingManagerTexture::UpdateStreamingTextures(this, stats, stage, stages): brings a part of the list of streamed
// textures (a quarter of it a frame) up to date with the textures' own fields, and counts. 002A9F58 (one texture's
// status) and the short way out of UTexture2D::UpdateStreamingStatus are written in. The fields of the textures further
// on are fetched early (the original's dcbt; the lifted code has none). The clock is read once, not once a texture.
#include "cpu/decomp.h"
#include "cpu/ppu.h"
// D3ALSO 0030D9D8

extern "C" uint64_t ppu_timebase_now(void);

namespace {
enum : uint32_t {
    kList = 0xD8,               // TArray of 160 bytes each; count at 0xDC, room at 0xE0
    kNext = 0xE4,               // where the next stage begins
    kSize = 160,
    kTexture = 0x00,            // of an element
    kMemory = 0x1C,             // by number of mips
    kTexFlags = 0x3C,           // of a texture
    kTexResource = 0xA8,
    kTexBits = 0x138,
    kTexForced = 0x13C,         // kept whole until this time
    kTexRequested = 0x158,
    kTexResident = 0x15C,
    kTexStatus = 0x164,
    kTexIndex = 0x180,          // its place in the list
    kUpdateStatus = 0x0030D9D8, // UTexture2D's slot 0x15C
};

inline uint32_t bits_of(float f)
{
    uint32_t v;
    memcpy(&v, &f, 4);
    return v;
}
template <class M> inline double rf64(uint32_t ea)
{
    const uint64_t v = M::r64(ea);
    double d;
    memcpy(&d, &v, 8);
    return d;
}

// Seconds, as the game's clock gives them.
template <class M> inline float seconds()
{
    uint64_t t;
    if constexpr (M::overlay) t = 0x123456789ull;      // the copies' clock stands still (tools/lift.py)
    else do t = ppu_timebase_now();
    while ((uint32_t)t == 0);
    const double hi = (double)(int64_t)(t >> 32), lo = (double)(int64_t)(t & 0xFFFFFFFFu);
    const double ticks = __builtin_fma(hi, rf64<M>(0x01580410), lo);
    return (float)__builtin_fma(ticks, rf64<M>(0x019AD610), -rf64<M>(0x019BD6F0));
}

// The element is taken out, the last one moved to its place.
template <class M> void take_out(ppu_context* ctx, uint32_t self, uint32_t idx)
{
    uint32_t data = M::r32(self + kList), n = M::r32(self + kList + 4);
    const int32_t after = (int32_t)(n - idx - 1);
    if (after != 0) {
        const uint32_t k = after >= 1 ? 1u : (uint32_t)after;
        ctx->gpr[3] = (uint32_t)(data + idx * kSize);
        ctx->gpr[4] = (uint32_t)(data + (n - k) * kSize);
        ctx->gpr[5] = (uint32_t)(k * kSize);
        D3_CALL(M, ctx, 00E9740C);
        n = M::r32(self + kList + 4);
    }
    M::w32(self + kList + 4, n - 1);
    ctx->gpr[3] = (uint64_t)(int64_t)(int32_t)(n - 1);
    ctx->gpr[4] = (uint64_t)(int64_t)(int32_t)M::r32(self + kList + 8);
    ctx->gpr[5] = kSize;
    D3_CALL(M, ctx, 00010390);
    const uint32_t room = (uint32_t)ctx->gpr[3];
    data = M::r32(self + kList);
    if (room != M::r32(self + kList + 8)) {
        M::w32(self + kList + 8, room);
        if (data | room) {
            ctx->gpr[3] = data;
            ctx->gpr[4] = (uint32_t)(room * kSize);
            ctx->gpr[5] = 8;
            D3_CALL(M, ctx, 0001028C);
            data = (uint32_t)ctx->gpr[3];
            M::w32(self + kList, data);
        }
    }
    if (idx != M::r32(self + kList + 4))
        if (const uint32_t t = M::r32(data + idx * kSize)) M::w32(t + kTexIndex, idx);
}

template <class M> inline void fetch_ahead(uint32_t e, int32_t left)
{
    if constexpr (!M::overlay) {
        __builtin_prefetch(M::at(e + 12 * kSize), 1);
        __builtin_prefetch(M::at(e + 12 * kSize + 64), 1);
        __builtin_prefetch(M::at(e + 12 * kSize + 128), 1);
        if (left > 8)
            if (const uint32_t t = M::r32(e + 8 * kSize)) {
                __builtin_prefetch(M::at(t + kTexFlags));
                __builtin_prefetch(M::at(t + 0xA0));
                __builtin_prefetch(M::at(t + 0xCC));
                __builtin_prefetch(M::at(t + kTexBits));
                __builtin_prefetch(M::at(t + kTexStatus));
            }
        if (left > 4)
            if (const uint32_t t = M::r32(e + 4 * kSize)) __builtin_prefetch(M::at(M::r32(t + kTexResource) + 0x20));
    }
}
}  // namespace

template <class M> void d3_UpdateStreamingTextures(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3], stats = (uint32_t)ctx->gpr[4];
    const int32_t stage = (int32_t)ctx->gpr[5], stages = (int32_t)ctx->gpr[6];
    const uint64_t sp = ctx->gpr[1];
    int32_t idx = (int32_t)M::r32(self + kNext);
    if (stage == 0) {
        idx = 0;
        M::w32(self + kNext, 0);
    }
    const int32_t whole_list = (int32_t)(M::r32(self + kList + 4) * ((uint32_t)stage + 1));
    int32_t end = stages == 0 || (whole_list == INT32_MIN && stages == -1) ? 0 : whole_list / stages;
    if (end > idx) {
        ctx->gpr[1] = sp - 0xB0;
        const double now = rf64<M>(0x019BD690);
        const uint32_t never = M::r32(0x00051B70);
        float clock = 0;
        bool read = false;
        do {
            const uint32_t e = M::r32(self + kList) + (uint32_t)idx * kSize;
            fetch_ahead<M>(e, end - idx);
            const uint32_t tex = M::r32(e);
            if (__builtin_expect(!tex, 0)) {
                take_out<M>(ctx, self, (uint32_t)idx);
                idx--;
                end--;
                continue;
            }
            uint32_t resident = M::r32(tex + kTexResident), requested = M::r32(tex + kTexRequested);
            M::w32(e + 0x18, 1);
            M::w32(e + 0x1C, M::r32(e + 4));
            const double drawn = rf64<M>(M::r32(tex + kTexResource) + 0x20);
            M::w32(e + 0x70, now <= drawn ? never : bits_of((float)(now - drawn)));
            M::w32(e + 0x74, 0x461C4000);
            const uint32_t bits = M::r32(tex + kTexBits);
            uint32_t whole = 1;
            if (!(bits & 0x18000000u)) {
                if (!read) {
                    read = true;
                    clock = seconds<M>();
                }
                if (!(d3_rf<M>(tex + kTexForced) >= clock)) whole = (int32_t)M::r32(e + 0x5C) > 0;
            }
            M::w32(e + 0x64, M::r32(tex + 0xA0));
            const uint32_t flags = M::r32(tex + kTexFlags);
            const bool streams = (bits & 0x80000000u) && !(flags & 0x00800000u) && (int32_t)M::r32(tex + 0xCC) > (int32_t)M::r32(0x01991248) &&
                                 M::r32(tex + kTexStatus) != 0xFFFFFFFFu;
            uint32_t state = (M::r32(e + 0x98) & 0x1FFFFFFFu) | whole << 31 | (streams ? 0x40000000u : 0u);
            M::w32(e + 0x6C, flags & 0x4000u ? M::r32(tex + 0xA4) : 0u);
            if (streams) {
                const uint32_t code = M::r32(M::r32(M::r32(tex) + 0x15C));
                if (code == kUpdateStatus && resident == requested) {
                    M::w32(e + 8, resident);
                    M::w32(e + 0xC, requested);
                } else {
                    M::w32(e + 0x98, state);
                    M::w32(e + 8, resident);
                    M::w32(e + 0xC, requested);
                    ctx->gpr[1] = sp - 0xB0 - 0x90;
                    ctx->gpr[3] = tex;
                    ctx->gpr[4] = 1;
                    if (code == kUpdateStatus) D3_CALL(M, ctx, 0030D9D8);
                    else d3_icall<M>(ctx, code);
                    ctx->gpr[1] = sp - 0xB0;
                    state = (M::r32(e + 0x98) & ~0x20000000u) | ((uint32_t)ctx->gpr[3] & 1) << 29;
                    resident = M::r32(tex + kTexResident);
                    requested = M::r32(tex + kTexRequested);
                    M::w32(e + 8, resident);
                    M::w32(e + 0xC, requested);
                }
                M::w32(e + 0x98, state);
                const int32_t status = (int32_t)M::r32(tex + kTexStatus);
                if (M::r32(tex + kTexBits) & 0x40000000u) M::w32(stats + 0x28, M::r32(stats + 0x28) + 1);
                else if (status >= 2) M::w32(stats + 0x2C, M::r32(stats + 0x2C) + 1);
                else if (status == 1) M::w32(stats + 0x30, M::r32(stats + 0x30) + 1);
                if (status > 0) {
                    M::w32(stats + 0x38, M::r32(stats + 0x38) + 1);
                    M::w32(stats + 0x34, M::r32(stats + 0x34) + M::r32(e + requested * 4 + kMemory));
                    if ((int32_t)requested > (int32_t)resident) M::w32(stats + 0x4C, M::r32(stats + 0x4C) + 1);
                }
            } else {
                M::w32(e + 8, resident);
                M::w32(e + 0xC, requested);
                M::w32(e + 0x98, state);
            }
        } while (++idx < end);
        ctx->gpr[1] = sp;
    }
    M::w32(self + kNext, (uint32_t)end);
}
template void d3_UpdateStreamingTextures<MemDirect>(ppu_context*);
template void d3_UpdateStreamingTextures<MemOverlay>(ppu_context*);
