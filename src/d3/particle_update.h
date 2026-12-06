// The render thread gets a particle system's new data (007DFD10, the command 0072108C queued): the proxy gives its vertex
// factories back (slot 0x74, 00720FDC), the old data goes (0136CEBC), the new data gets factories (slot 0x38, 00720F2C).
//   00708A1C, 00709EB4  a sprite, a SubUV emitter gives its factory back to its pool; 007089A8, 00709E40 takes one (00705704)
//   0070ADD8            a mesh emitter: only the part that is ever taken, the rest stays a call
#pragma once
#include "d3/particle_free.h"

namespace w3au {
using w3ad::bit;
using w3ad::Frame;
using w3ad::slot_code;

enum : uint32_t { kPools = 0x01A24E8C };

template <class M> inline void give_back(ppu_context* ctx, uint32_t p, uint32_t factory_at)
{
    const uint32_t factory = M::r32(p + factory_at);
    if (!factory) return;
    Frame f(ctx, 0x90);
    const uint32_t pool = kPools + M::r8(factory + 0x1C7) * 12;
    M::w32(factory + 0x1F8, M::r32(factory + 0x1F8) & 0x7FFFFFFF);
    const uint32_t at = w3ad::add_one<M>(ctx, pool, 4), to = M::r32(pool) + at * 4;
    if (to) M::w32(to, factory);
    M::w32(p + factory_at, 0);
}
template <class M> inline void take_one(ppu_context* ctx, uint32_t p, uint32_t factory_at)
{
    if (M::r32(p + factory_at)) return;
    Frame f(ctx, 0x80);
    const uint32_t kind = bit(M::r32(p + 0x6C), 31) + (factory_at == 0x130 ? 2 : 0), pool = kPools + kind * 12;
    uint32_t factory;
    if (const uint32_t n = M::r32(pool + 4)) {
        Frame g(ctx, 0x90);
        const uint32_t data = M::r32(pool), max = M::r32(pool + 8);
        factory = M::r32(data + (n - 1) * 4);
        M::w32(pool + 4, n - 1);
        const uint32_t room = (uint32_t)w3ad::slack((int32_t)(n - 1), (int32_t)max, 4);
        if (room != max) {
            M::w32(pool + 8, room);
            if (data | room) M::w32(pool, w3ad::app_realloc<M>(ctx, data, room * 4));
        }
        M::w32(factory + 0x1F8, M::r32(factory + 0x1F8) | 0x80000000u);
    } else {
        ctx->gpr[3] = kPools;
        ctx->gpr[4] = kind;
        D3_CALL(M, ctx, 00705704);
        factory = (uint32_t)ctx->gpr[3];
    }
    M::w32(p + factory_at, factory);
}

// an emitter's slot, with the proxy in r4
template <class M> inline void call_emitter(ppu_context* ctx, uint32_t code, uint32_t e, uint32_t proxy)
{
    ctx->gpr[3] = e;
    ctx->gpr[4] = proxy;
    d3_icall<M>(ctx, code);
}
// 00720FDC, r1 as its caller has it
template <class M> inline void release(ppu_context* ctx, uint32_t proxy)
{
    uint32_t d = M::r32(proxy + 0xA4);
    if (!d) return;
    Frame f(ctx, 0x90);
    for (uint32_t i = 0; (int32_t)i < (int32_t)M::r32(d + 8); i++) {
        const uint32_t e = M::r32(M::r32(d + 4) + i * 4);
        if (!e) continue;
        const uint32_t code = slot_code<M>(e, 0x14);
        if (code == 0x00708A1C) give_back<M>(ctx, e, 0x120);
        else if (code == 0x00709EB4) give_back<M>(ctx, e, 0x130);
        else if (code != 0x00049D20) call_emitter<M>(ctx, code, e, proxy);
        d = M::r32(proxy + 0xA4);
    }
}
// 00720F2C, r1 as its caller has it
template <class M> inline void create(ppu_context* ctx, uint32_t proxy)
{
    uint32_t d = M::r32(proxy + 0xA4);
    if (!d) return;
    Frame f(ctx, 0x90);
    for (uint32_t i = 0; (int32_t)i < (int32_t)M::r32(d + 8); i++) {
        const uint32_t e = M::r32(M::r32(d + 4) + i * 4);
        if (!e) continue;
        const uint32_t code = slot_code<M>(e, 0x10);
        if (code == 0x007089A8) take_one<M>(ctx, e, 0x120);
        else if (code == 0x00709E40) take_one<M>(ctx, e, 0x130);
        else if (code == 0x0070ADD8 && !M::r32(e + 0x15C)) {
            if (M::r32(0x01A12AE4))
                if (const uint32_t mesh = M::r32(e + 0x14C)) M::w32(e + 0x15C, M::r32(M::r32(M::r32(M::r32(mesh + 0x3C)) + 0xE4)));
        } else call_emitter<M>(ctx, code, e, proxy);
        d = M::r32(proxy + 0xA4);
    }
}

// 007DFD10, r1 as its caller has it
template <class M> inline void update(ppu_context* ctx, uint32_t command)
{
    Frame f(ctx, 0x80);
    const uint32_t proxy = M::r32(command + 4), data = M::r32(command + 8);
    uint32_t code = slot_code<M>(proxy, 0x74);
    if (code == 0x00720FDC) release<M>(ctx, proxy);
    else {
        ctx->gpr[3] = proxy;
        d3_icall<M>(ctx, code);
    }
    const uint32_t old = M::r32(proxy + 0xA4);
    if (old != data && old) {
        code = slot_code<M>(old, 4);
        if (code == 0x0136CEBC) w3af::delete_data<M>(ctx, old);
        else {
            ctx->gpr[3] = old;
            d3_icall<M>(ctx, code);
        }
    }
    code = slot_code<M>(proxy, 0x38);
    M::w32(proxy + 0xA4, data);
    if (code == 0x00720F2C) create<M>(ctx, proxy);
    else {
        ctx->gpr[3] = proxy;
        d3_icall<M>(ctx, code);
    }
    ctx->gpr[3] = 12;                   // the command's size
}

}  // namespace w3au
