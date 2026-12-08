/*
 * TSet::FindId for an FString key, as the game's code inlines it, one copy per element type. The hash is the engine's
 * case-insensitive CRC of the 16-bit characters (table 019C7CE0, low byte then high byte; a-z and 224..254 folded down
 * by 32, 255 to 159, 156 to 140, 208/223/240/247 kept); an empty FString hashes its L"" (01584588). Candidates (key
 * FString first in the element, next index at `next`; heads at 0x34 or inline at 0x30, size 0x38) are compared with
 * appStricmp (008AEDF0), called in the caller's frame. *out = the element's index, or -1.
 */
#pragma once
#include "cpu/decomp.h"

namespace fstrset {
enum : uint32_t { kEmpty = 0x01584588, kTable = 0x019C7CE0 };

template <class M> inline uint32_t text(uint32_t fstring) { return M::r32(fstring + 4) ? M::r32(fstring) : kEmpty; }

template <class M> inline uint32_t hash(uint32_t p)
{
    uint32_t h = 0;
    for (uint32_t c; (c = M::r16(p)) != 0; p += 2) {
        if (c == 255) c = 159;
        else if (c == 156) c = 140;
        else if (c != 247 && c != 240 && c != 223 && c != 208 && ((c >= 97 && c <= 122) || (c > 223 && c < 255)))
            c = (c - 32) & 0xFFFF;
        h = (h >> 8) ^ M::r32(kTable + (((h ^ c) & 0xFF) << 2));
        h = (h >> 8) ^ M::r32(kTable + (((h ^ (c >> 8)) & 0xFF) << 2));
    }
    return h;
}

template <class M>
inline void find_id(ppu_context* ctx, uint32_t out, uint32_t set, uint32_t key, uint32_t elem, uint32_t next, uint32_t frame)
{
    const uint32_t size = M::r32(set + 0x38);
    if (!size) {
        M::w32(out, 0xFFFFFFFFu);
        return;
    }
    const uint32_t h = hash<M>(text<M>(key));
    uint32_t heads = M::r32(set + 0x34);
    if (!heads) heads = set + 0x30;
    const uint64_t entry = ctx->gpr[1];
    for (uint32_t i = M::r32(heads + ((h & (size - 1)) << 2)); i != 0xFFFFFFFFu;) {
        const uint32_t e = M::r32(set) + i * elem;
        ctx->gpr[1] = entry - frame;
        ctx->gpr[3] = text<M>(e);
        ctx->gpr[4] = text<M>(key);
        D3_CALL(M, ctx, 008AEDF0);
        ctx->gpr[1] = entry;
        if (!(int32_t)ctx->gpr[3]) {
            M::w32(out, i);
            return;
        }
        i = M::r32(M::r32(set) + i * elem + next);
    }
    M::w32(out, 0xFFFFFFFFu);
}
}  // namespace fstrset
