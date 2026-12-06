// D3FN 0061A778 DepthPass ret=r3 depth=2
// The depth pass of one depth group in one view: (renderer, depth group, view). The two or three lists of static meshes
// (012A6B48, 012A67B4), then each primitive that draws itself and is near or large enough (its proxy's slot 10).
#include "d3/vec3_exact.h"

namespace {
enum : uint32_t {
    kStaticOnly = 0x01A12ADC,
    kAllDraw = 0x01A12E0C,      // a setting: the second list, and everything moving
    kNear = 0x01A21C44,         // the least size on the screen, squared
    kNearStereo = 0x01A21C48,
};
}  // namespace

template <class M> void d3_DepthPass(ppu_context* ctx)
{
    using d3v::fma1;
    const uint64_t sp0 = ctx->gpr[1], sp = sp0 - 0x280;
    const uint32_t f = (uint32_t)sp;        // the frame: the drawer the proxies are given is in it
    const uint32_t R = (uint32_t)ctx->gpr[3], group = (uint32_t)ctx->gpr[4], view = (uint32_t)ctx->gpr[5];
    const uint32_t lists = group * 4032, flags = view + 1416;
    ctx->gpr[1] = sp;
    const auto arguments = [&](uint32_t list) {
        ctx->gpr[3] = M::r32(R) + lists + list;
        ctx->gpr[4] = view;
        ctx->gpr[5] = flags;
    };
    arguments(8);
    D3_CALL(M, ctx, 012A6B48);
    uint32_t drawn = (uint32_t)ctx->gpr[3];
    arguments(80);
    D3_CALL(M, ctx, 012A67B4);
    drawn |= (uint32_t)ctx->gpr[3];
    if (!M::r32(kStaticOnly)) {
        if (M::r32(R + 0xE4) || M::r32(kAllDraw)) {
            arguments(152);
            D3_CALL(M, ctx, 012A67B4);
            drawn |= (uint32_t)ctx->gpr[3];
        }
        arguments(224);
        D3_CALL(M, ctx, 012A67B4);
        drawn |= (uint32_t)ctx->gpr[3];

        const uint32_t scene = M::r32(R);
        const float least = d3_rf<M>((int32_t)M::r32(scene + 0x4E34) > 0 || (int32_t)M::r32(scene + 0x4E38) > 0 ? kNearStereo : kNear);
        uint32_t everything = M::r32(R + 0xE4);
        const uint32_t all = everything || M::r32(kAllDraw);
        const uint32_t vertices = M::r32(0x01991264) / 48u, indices = M::r32(0x01991268) >> 2;
        M::w32(f + 0x74, view);
        M::w32(f + 0x80, all);
        M::w32(f + 0x70, 0x016CACB8);
        M::w32(f + 0x78, view);
        M::w32(f + 0x7C, group);
        M::w32(f + 0x84, 0);
        M::w32(f + 0x8C, 0xFFFFFFFFu);
        M::fill(f + 0x90, 0, 0x30);
        M::w32(f + 0xC0, indices);
        M::w32(f + 0xC4, vertices < 0xFFFF ? vertices : 0xFFFF);
        M::fill(f + 0x118, 0, 12);
        M::w32(f + 0x1F0, 0);
        M::fill(f + 0x200, 0, 8);
        M::fill(f + 0x210, 0, 12);
        M::fill(f + 0x220, 0, 12);
        M::w32(f + 0x22C, (M::r32(f + 0x22C) | 0x80000000u) & ~0x78000000u);
        for (uint32_t i = 0; (int32_t)i < (int32_t)M::r32(view + 0x5FC); i++) {
            const uint32_t info = M::r32(M::r32(view + 0x5F8) + i * 4);
            if constexpr (!M::overlay)
                if ((int32_t)(i + 1) < (int32_t)M::r32(view + 0x5FC)) {
                    const uint32_t next = M::r32(M::r32(view + 0x5F8) + (i + 1) * 4);
                    __builtin_prefetch(M::at(next + 0x1C));
                    __builtin_prefetch(M::at(next + 0x54));
                }
            if (!(M::r32(info + 0x34) >> 19 & 1)) continue;             // does it cast depth
            if (group > 3) continue;
            const uint32_t relevance = M::r32(M::r32(view + 0x560) + (M::r32(info + 0x1C) << 2));
            if (!(relevance >> (25 - group) & 1)) continue;
            if (!everything) {
                const float y = d3_rf<M>(info + 0x40) - d3_rf<M>(view + 0x374), x = d3_rf<M>(info + 0x3C) - d3_rf<M>(view + 0x370);
                const float z = d3_rf<M>(info + 0x44) - d3_rf<M>(view + 0x378);
                const float lod = d3_rf<M>(view + 0x4F0);
                const float d = fma1(z, z, fma1(x, x, y * y)) * (lod * lod);
                const float radius = d3_rf<M>(info + 0x54);
                if (radius * radius <= d * least) continue;
            }
            if (!(relevance >> 21 & 1)) continue;
            M::w32(f + 0x88, info);
            if (info) M::w32(f + 0x8C, M::r32(info + 0x78));
            const uint32_t proxy = M::r32(info + 4);
            ctx->gpr[3] = proxy;
            ctx->gpr[4] = sp + 0x70;
            ctx->gpr[5] = view;
            ctx->gpr[6] = group;
            ctx->gpr[7] = 0;
            d3_icall<M>(ctx, M::r32(M::r32(M::r32(proxy) + 0x10)));
            everything = M::r32(R + 0xE4);
        }
        drawn |= M::r32(f + 0x22C) >> 30 & 1;
        ctx->gpr[3] = sp + 0x70;
        D3_CALL(M, ctx, 012A49C0);
    }
    ctx->gpr[1] = sp0;
    ctx->gpr[3] = drawn;
}
template void d3_DepthPass<MemDirect>(ppu_context*);
template void d3_DepthPass<MemOverlay>(ppu_context*);
