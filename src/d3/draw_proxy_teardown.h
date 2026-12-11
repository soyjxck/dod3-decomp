/*
 * The teardown 012A49C0 and 0129FF18 share (render thread), differing only in the vtable they set first: with a
 * source (8) 005F6DE8 (object + 0x20, source + 0x270, fctiwz of its 0x40 and 0x44, 0, f1 = the 1 at 0008C3F0); each
 * object of 0x1B0 (count 0x1B4) gets slot 1, count and max cleared; then the arrays of 006E73E8's object at + 0x20
 * emptied and freed (00010230). A 0xC0 frame.
 */
#pragma once
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

namespace draw_proxy {
template <class M> inline void teardown(ppu_context* ctx, uint32_t o, uint32_t vtable)
{
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0xC0;
    M::w32(o, vtable);
    const uint32_t src = M::r32(o + 8);
    if (src) {
        ctx->gpr[3] = o + 0x20;
        ctx->gpr[4] = src + 0x270;
        ctx->gpr[5] = (uint32_t)ppud::f2i32((double)d3_rf<M>(src + 0x40));
        ctx->gpr[6] = (uint32_t)ppud::f2i32((double)d3_rf<M>(src + 0x44));
        ctx->gpr[7] = 0;
        ctx->fpr[1] = (double)d3_rf<M>(0x0008C3F0);
        D3_CALL(M, ctx, 005F6DE8);
    }
    const auto slot1 = [&](uint32_t p) {
        const uint32_t code = M::r32(M::r32(M::r32(p) + 4));
        ctx->gpr[3] = p;
        ctx->gpr[4] = code;
        d3_icall<M>(ctx, code);
    };
    for (uint32_t i = 0; (int32_t)i < (int32_t)M::r32(o + 0x1B4); i++) slot1(M::r32(M::r32(o + 0x1B0) + i * 4u));
    M::w32(o + 0x1B8, 0);
    M::w32(o + 0x1B4, 0);
    const auto release = [&](uint32_t p) {
        if (!p) return;
        const uint32_t n = M::r32(p + 4) - 1;
        M::w32(p + 4, n);
        if (!n) slot1(p);
    };
    const auto empty = [&](uint32_t data, uint32_t count, uint32_t max) {
        const uint32_t d = M::r32(data);
        M::w32(max, 0);
        M::w32(count, 0);
        ctx->gpr[3] = d;            // the original leaves the word in r3 (appFree's answer replaces it when it is freed)
        if (!d) return;
        D3_CALL(M, ctx, 00010230);
        M::w32(data, 0);
    };
    const int32_t n1 = (int32_t)M::r32(o + 0x1A4);
    for (int32_t i = 0; i < n1; i++) {
        const uint32_t e = M::r32(o + 0x1A0) + (uint32_t)i * 20u;
        empty(e, e + 4, e + 8);
    }
    empty(o + 0x1A0, o + 0x1A4, o + 0x1A8);
    empty(o + 0x180, o + 0x190, o + 0x194);
    const int32_t n2 = (int32_t)M::r32(o + 0xAC);
    for (int32_t i = 0; i < n2; i++) {
        const uint32_t b = M::r32(o + 0xA8), e = (b ? b : o + 0x58) + (uint32_t)i * 80u;
        release(M::r32(e + 0x24));
        empty(e + 0x14, e + 0x18, e + 0x1C);
    }
    empty(o + 0xA8, o + 0xAC, o + 0xB0);
    empty(o + 0x44, o + 0x48, o + 0x4C);
    empty(o + 0x38, o + 0x3C, o + 0x40);
    empty(o + 0x2C, o + 0x30, o + 0x34);
    empty(o + 0x20, o + 0x24, o + 0x28);
    ctx->gpr[1] = sp;
}
}  // namespace draw_proxy
