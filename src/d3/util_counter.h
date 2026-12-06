// USqex03UtilCounter: a list of timers. A running timer is >= 0 and counts down; one that stands is -1.
//   +0x3C  timers (floats), +0x40 how many, +0x54 a delegate (object, name at +0x58): called with a timer's number when
//   that timer ends
#pragma once
#include "d3/v4.h"

namespace d3ctr {

enum : uint32_t { kVtable = 0x0175CB18, kIsRunning = 0x00A63E20, kTick = 0x00A63C70, kZero = 0x0008B6F0, kNameNone = 0x01A82A00 };

// The first timer from i on that is not below zero (a NaN counts as running), or n.
template <class M> inline int32_t next_running(uint32_t list, int32_t i, int32_t n, float zero)
{
#if defined(__FMA__) && !defined(V4_PLAIN)
    const V4 z = v4_splat(zero);
    for (; i + 4 <= n; i += 4) {
        V4b b;
        M::rd(list + (uint32_t)i * 4, &b, 16);
        const int run = v4_bits(~(V4u)((V4)v4_swap(b) < z)) & 15;
        if (run) return i + __builtin_ctz(run);
    }
#endif
    for (; i < n; i++)
        if (!(d3_rf<M>(list + (uint32_t)i * 4) < zero)) return i;
    return n;
}

// 00A63C70 with 00A63E20 (is this timer running?) in it. r1 as the caller has it.
template <class M> inline void tick(ppu_context* ctx, uint32_t self, double dt)
{
    const float zero = d3_rf<M>(kZero);
    int32_t n = (int32_t)M::r32(self + 0x40);
    if (n <= 0) return;
    const uint64_t sp = ctx->gpr[1], frame = sp - 0xC0;
    uint32_t running = M::r32(M::r32(M::r32(self) + 0x128));
    uint32_t list = running == kIsRunning ? M::r32(self + 0x3C) : 0;
    for (int32_t i = 0; i < n; i++) {
        if (running == kIsRunning) {
            i = next_running<M>(list, i, n, zero);
            if (i >= n) break;
        } else {
            ctx->gpr[1] = frame;
            ctx->gpr[3] = self;
            ctx->gpr[4] = (uint64_t)(int64_t)i;
            d3_icall<M>(ctx, running);
            const bool on = (uint32_t)ctx->gpr[3] != 0;
            n = (int32_t)M::r32(self + 0x40);
            running = M::r32(M::r32(M::r32(self) + 0x128));
            if (!on) continue;
            list = M::r32(self + 0x3C);
        }
        const uint32_t at = list + (uint32_t)i * 4;
        const float left = (float)((double)d3_rf<M>(at) - dt);
        d3_wf<M>(at, left);
        if (left > zero) continue;
        M::w32(at, 0xBF800000u);
        if (!M::r64(self + 0x58)) continue;
        const uint32_t target = M::r32(self + 0x54), of = target ? target : self;
        if (!of) continue;
        ctx->gpr[1] = frame;
        ctx->gpr[3] = of;
        d3_icall<M>(ctx, M::r32(M::r32(M::r32(of) + 0x30)));       // IsPendingKill
        if ((uint32_t)ctx->gpr[3] == 0) {
            const uint32_t at_i = (uint32_t)frame + 0x70;
            M::w32(at_i, (uint32_t)i);
            ctx->gpr[3] = self;
            ctx->gpr[4] = (uint64_t)M::r32(kNameNone) << 32 | M::r32(kNameNone + 4);
            ctx->gpr[5] = self + 84;
            ctx->gpr[6] = at_i;
            ctx->gpr[7] = 0;
            d3_icall<M>(ctx, M::r32(M::r32(M::r32(self) + 0x104)));        // the delegate's script
        }
        n = (int32_t)M::r32(self + 0x40);
        list = M::r32(self + 0x3C);
        running = M::r32(M::r32(M::r32(self) + 0x128));
    }
    ctx->gpr[1] = sp;
}

// A counter's Tick through its vtable, as its owners call it.
template <class M> inline void tick_virtual(ppu_context* ctx, uint32_t self, double dt)
{
    const uint32_t code = M::r32(M::r32(M::r32(self) + 0x124));
    if (code == kTick) {
        tick<M>(ctx, self, dt);
        return;
    }
    ctx->gpr[3] = self;
    ctx->fpr[1] = dt;
    d3_icall<M>(ctx, code);
}
}  // namespace d3ctr
