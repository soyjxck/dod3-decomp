/*
 * The render thread's command buffer, as the game's own libgcm keeps it, and
 * two helpers the functions that fill it share.
 *
 * The guest's small emitting routines (E1xxxx, E2xxxx) all work alike: the
 * words go in at `current`; where they would not fit before `end`, they call
 * the callback, which may move everything. A native body that writes several
 * of those routines' words in one go tests the room for all of them first,
 * and hands the whole call to the lifted body where there is not enough: it
 * has written nothing yet, so the lifted body does all of it, callback
 * included.
 *
 * `current` is the thread's own: nobody reads the words before the PUT
 * register moves, and that is written elsewhere (the kick).
 */
#pragma once
#include "cpu/decomp.h"

/* The lifted body of a hooked function, for the calls a native body does not
 * take. D3_LIFTED_DECL(008B5308) at file scope, then D3_LIFTED(M, ctx, 008B5308)
 * with the registers as they came. */
/* v4.h has the same two, as a statement; where both headers are included these are the ones used, as before. */
#undef D3_LIFTED_DECL
#undef D3_LIFTED
#define D3_LIFTED_DECL(ADDR) void func_##ADDR##_lifted(ppu_context*)
#define D3_LIFTED(M, ctx, ADDR) d3_lifted<M, func_##ADDR##_lifted>((ctx), 0x##ADDR##u)
template <class M, void (*F)(ppu_context*)> inline void d3_lifted(ppu_context* ctx, uint32_t code)
{
    if constexpr (M::overlay) dod3_ovl_call(ctx, code);
    else {
        F(ctx);
        dod3_drain(ctx);
    }
}

namespace gcm {
enum : uint32_t {
    kContext = 0x01AC3E38,      /* where the game keeps the context's address */
    kEnd = 0x4,                 /* the context: begin 0, end 4, current 8, callback 0xC */
    kCurrent = 0x8,
};

/* Is there room for `bytes` at `cur`? As the guest tests it, in 32 bits. */
template <class M> inline bool room(uint32_t c, uint32_t cur, uint32_t bytes) { return (uint32_t)(cur + bytes) <= M::r32(c + kEnd); }

/* cellGcmSetVertexProgramParameterBlock's words (00E1EFD4) at cur: `count`
 * constants of 16 bytes from `data`, to constant `base`. The room for
 * vp_block_bytes(count) is tested. Returns the new current. */
inline uint32_t vp_block_words(uint32_t n /* count * 4 */)
{
    const uint32_t rest = n & 31, blocks = n >> 5;
    return blocks * 34 + (rest ? rest + 2 : 0);
}
template <class M> inline uint32_t vp_block(uint32_t cur, uint32_t base, uint32_t n, uint32_t data)
{
    uint32_t rest = n & 31, blocks = n >> 5;
    for (; blocks; blocks--) {
        M::w32(cur, 0x00841EFC);
        M::w32(cur + 4, base);
        M::move(cur + 8, data, 128);
        cur += 136;
        data += 128;
        base += 8;
    }
    if (rest) {                 /* (n is a multiple of 4) */
        M::w32(cur, ((rest + 1) << 18) | 0x1EFC);
        M::w32(cur + 4, base);
        cur += 8;
        rest *= 4;
        for (; rest; rest -= 16) {
            M::move(cur, data, 16);
            cur += 16;
            data += 16;
        }
    }
    return cur;
}
}  // namespace gcm
