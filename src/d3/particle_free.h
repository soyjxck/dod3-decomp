// The end of a particle system's data on the render thread (Unreal Engine 3's FParticleDynamicData and what it owns):
//   0136CEBC  the data itself (slot 4 of its vtable: destroyed and freed), with each emitter's slot 8 and slot 4
//   01368D6C  a sprite emitter's, 0136929C  a SubUV emitter's, 0070A478 (0070A1F4)  a mesh emitter's
//   01368864  slot 8: gives back its sort task (00704FAC)
// The frees and the calls are the original's, in its order.
#pragma once
#include "d3/particle_dyndata.h"
#include <initializer_list>

namespace w3af {
using w3ad::Frame;
using w3ad::slot_code;

// 00010230, r1 as its caller has it
template <class M> inline void app_free(ppu_context* ctx, uint32_t mem)
{
    if (!mem) return;                   // (the allocator does nothing with it)
    const uint32_t g = M::r32(d3mem::kGMalloc);
    if (__builtin_expect(g && d3mem::slot<M>(g, 0x10) == d3mem::kFreeCode, 1)) {
        Frame f(ctx, 0x80);
        d3mem::locked_free<M>(ctx, g, mem);
    } else {
        ctx->gpr[3] = mem;
        D3_CALL(M, ctx, 00010230);
    }
}
// a block and where its address is kept
template <class M> inline void free_at(ppu_context* ctx, uint32_t at, uint32_t mem)
{
    if (!mem) return;
    app_free<M>(ctx, mem);
    M::w32(at, 0);
}
template <class M> inline void sort_task(ppu_context* ctx, uint32_t task)
{
    if (!task) return;
    ctx->gpr[3] = task;
    D3_CALL(M, ctx, 00704FAC);
}
template <class M> inline void call_slot(ppu_context* ctx, uint32_t object, uint32_t slot)
{
    const uint32_t code = slot_code<M>(object, slot);
    ctx->gpr[3] = object;
    d3_icall<M>(ctx, code);
}
// The base class's end, from its sort task on (all but freeing the block)
template <class M> inline void end_base(ppu_context* ctx, uint32_t p)
{
    const uint32_t task = M::r32(p + 0x14);
    M::w32(p, 0x016D0168);
    sort_task<M>(ctx, task);
    const uint32_t n = M::r32(p + 0x5C);
    M::w32(p + 0x14, 0);
    for (uint32_t i = 0; (int32_t)i < (int32_t)n; i++) {
        const uint32_t d = M::r32(p + 0x58), e = (d ? d : p + 0x18) + i * 32;
        app_free<M>(ctx, M::r32(e + 0xC));
        app_free<M>(ctx, M::r32(e + 0x14));
        M::fill(e, 0, 32);
    }
    const uint32_t d = M::r32(p + 0x58);
    M::w32(p + 0x60, 0);
    M::w32(p + 0x5C, 0);
    free_at<M>(ctx, p + 0x58, d);
    M::w32(p, 0x016D0128);
}
// FDynamicEmitterReplayData's end at `at`: its vtable, the order (at + 0x1C) and the particles (at + 0x10)
template <class M> inline void end_replay(ppu_context* ctx, uint32_t at)
{
    const uint32_t order = M::r32(at + 0x1C);
    M::w32(at, 0x01684FC8);
    M::w32(at + 0x24, 0);
    M::w32(at + 0x20, 0);
    free_at<M>(ctx, at + 0x1C, order);
    const uint32_t data = M::r32(at + 0x10);
    M::w32(at + 0x18, 0);
    M::w32(at + 0x14, 0);
    free_at<M>(ctx, at + 0x10, data);
}

// 01368D6C (its vertex factory at 0x120) and 0136929C (SubUV, at 0x130), r1 as their caller has it
template <class M> inline void delete_sprites(ppu_context* ctx, uint32_t p, uint32_t factory_at)
{
    if (!p) return;
    Frame f(ctx, 0xA0);
    const uint32_t factory = M::r32(p + factory_at);
    M::w32(p, factory_at == 0x120 ? 0x016D01C8 : 0x016D0228);
    if (factory) {                      // goes back to its pool
        const uint32_t pool = 0x01A24E8C + M::r8(factory + 0x1C7) * 12;
        M::w32(factory + 0x1F8, M::r32(factory + 0x1F8) & 0x7FFFFFFF);
        const uint32_t at = w3ad::add_one<M>(ctx, pool, 4), to = M::r32(pool) + at * 4;
        if (to) M::w32(to, factory);
        M::w32(p + factory_at, 0);
    }
    end_replay<M>(ctx, p + 0x80);
    end_base<M>(ctx, p);
    app_free<M>(ctx, p);
}

// 0070A478, r1 as its caller has it
template <class M> inline void delete_mesh(ppu_context* ctx, uint32_t p)
{
    if (!p) return;
    Frame f(ctx, 0x80);
    {
        Frame g(ctx, 0xB0);
        const uint32_t x = M::r32(p + 0x16C);
        M::w32(p, 0x016D0328);
        free_at<M>(ctx, p + 0x16C, x);
        for (uint32_t at : { p + 0x164, p + 0x160 })
            if (const uint32_t o = M::r32(at)) {
                call_slot<M>(ctx, o, 0x1C);
                if (const uint32_t again = M::r32(at)) call_slot<M>(ctx, again, 4);
            }
        for (uint32_t list : { p + 0x17C, p + 0x170 }) {
            const uint32_t n = M::r32(list + 4);
            for (uint32_t i = 0; (int32_t)i < (int32_t)n; i++) call_slot<M>(ctx, M::r32(list) + i * 172, 0x1C);
            const uint32_t d = M::r32(list);
            M::w32(list + 8, 0);
            M::w32(list + 4, 0);
            free_at<M>(ctx, list, d);
        }
        const uint32_t d = M::r32(p + 0x150);
        M::w32(p + 0x158, 0);
        M::w32(p + 0x154, 0);
        free_at<M>(ctx, p + 0x150, d);
        end_replay<M>(ctx, p + 0x7C);
        end_base<M>(ctx, p);
    }
    app_free<M>(ctx, p);
}

// an emitter's slots 8 and 4, r1 as their caller has it
template <class M> inline void end_emitter(ppu_context* ctx, uint32_t d)
{
    uint32_t code = slot_code<M>(d, 8);
    if (code == 0x01368864) {
        Frame f(ctx, 0x80);
        sort_task<M>(ctx, M::r32(d + 0x14));
        M::w32(d + 0x14, 0);
    } else {
        ctx->gpr[3] = d;
        d3_icall<M>(ctx, code);
    }
    if (!d) return;
    code = slot_code<M>(d, 4);
    if (code == 0x01368D6C) return delete_sprites<M>(ctx, d, 0x120);
    if (code == 0x0136929C) return delete_sprites<M>(ctx, d, 0x130);
    if (code == 0x0070A478) return delete_mesh<M>(ctx, d);
    ctx->gpr[3] = d;
    d3_icall<M>(ctx, code);
}

// 0136CEBC, r1 as its caller has it
template <class M> inline void delete_data(ppu_context* ctx, uint32_t p)
{
    if (!p) return;
    Frame f(ctx, 0xA0);
    M::w32(p, 0x016D0548);
    for (uint32_t i = 0; (int32_t)i < (int32_t)M::r32(p + 8); i++) {
        end_emitter<M>(ctx, M::r32(M::r32(p + 4) + i * 4));
        M::w32(M::r32(p + 4) + i * 4, 0);
    }
    if (M::r32(p + 0xC))
        if (const uint32_t d = M::r32(p + 4)) {
            M::w32(p + 8, 0);
            M::w32(p + 0xC, 0);
            M::w32(p + 4, w3ad::app_realloc<M>(ctx, d, 0));
        }
    const uint32_t d = M::r32(p + 4);
    M::w32(p + 0xC, 0);
    M::w32(p + 8, 0);
    free_at<M>(ctx, p + 4, d);
    app_free<M>(ctx, p);
}

}  // namespace w3af
