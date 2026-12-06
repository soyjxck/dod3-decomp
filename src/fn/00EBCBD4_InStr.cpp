// D3FN 00EBCBD4 InStr ret=r3 depth=2
// FString::InStr(text, from the end, ignore case, start): the place of a text in a string, or -1. The two searches that
// look at case are written here (the forward one is wcsstr, 00E9A6BC). The forward search without case, 00010DDC, is
// called. From the end without case makes upper case copies of both in new memory first: that goes to the lifted body.
#include "d3/gcm.h"

D3_LIFTED_DECL(00EBCBD4);

namespace {
enum : uint32_t { kNothing = 0x01584588, kShort = 32 };
}

template <class M> void d3_InStr(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3], what = (uint32_t)ctx->gpr[4];
    const bool backward = (uint32_t)ctx->gpr[5] != 0, no_case = (uint32_t)ctx->gpr[6] != 0;
    const int32_t start = (int32_t)ctx->gpr[7];
    if (!what) {
        ctx->gpr[3] = ~0ull;
        return;
    }
    if (!backward) {
        const int32_t num = (int32_t)M::r32(self + 4);
        const uint32_t data = num ? M::r32(self) : (uint32_t)kNothing;
        uint32_t at = data;
        if (start != -1) {
            int32_t i = (num ? num - 1 : 0) - 1;
            if (start < 0) i = 0;
            else if (i > start) i = start;
            at += (uint32_t)i * 2;
        }
        uint32_t found = at;
        if (no_case) {
            const uint64_t sp = ctx->gpr[1];
            ctx->gpr[1] = sp - 0xB0;
            ctx->gpr[3] = at;
            ctx->gpr[4] = what;
            D3_CALL(M, ctx, 00010DDC);
            ctx->gpr[1] = sp;
            found = (uint32_t)ctx->gpr[3];
        } else if (const uint16_t first = M::r16(what)) {
            for (;; found += 2) {
                uint16_t c;
                while ((c = M::r16(found)) != first && c) found += 2;
                if (!c) {
                    found = 0;
                    break;
                }
                uint32_t k = 2;
                uint16_t w;
                while ((w = M::r16(what + k)) != 0 && M::r16(found + k) == w) k += 2;
                if (!w) break;
            }
        }
        ctx->gpr[3] = found ? (uint64_t)(int64_t)((int32_t)(found - data) / 2) : ~0ull;
        return;
    }
    if (no_case) return D3_LIFTED(M, ctx, 00EBCBD4);
    uint16_t w[kShort];                         // the text's first letters, with the 0 at its end
    uint32_t n = 0;
    for (;; n++) {
        const uint16_t c = M::r16(what + n * 2);
        if (n < kShort) w[n] = c;
        if (!c) break;
    }
    int32_t from = start;
    if (from == -1) {
        const int32_t num = (int32_t)M::r32(self + 4);
        from = num ? num - 1 : 0;
    }
    ctx->gpr[3] = ~0ull;
    int32_t i = from - (int32_t)(n > 1 ? n : 1);
    if (i < 0) return;
    if (!n) {
        ctx->gpr[3] = (uint64_t)i;
        return;
    }
    const uint32_t data = M::r32(self);
    for (; i >= 0; i--) {
        const uint32_t at = data + (uint32_t)i * 2;
        if (M::r16(at) != w[0]) continue;
        uint32_t k = 1;
        while (k < n && M::r16(at + k * 2) == (k < kShort ? w[k] : M::r16(what + k * 2))) k++;
        if (k == n) {
            ctx->gpr[3] = (uint64_t)i;
            return;
        }
    }
}
template void d3_InStr<MemDirect>(ppu_context*);
template void d3_InStr<MemOverlay>(ppu_context*);
