// D3FN 00EC4B74 StringSetFindId ret=none depth=2 state=wip
// (out id, set, string) (3 callers): TSet::FindId for an FString key. The hash is the engine's case-insensitive CRC
// of the 16-bit characters (table 019C7CE0, low byte then high byte; a-z and 224..254 folded down by 32, 255 to 159,
// 156 to 140, 208/223/240/247 kept); an empty FString hashes its L"" (01584588). Candidates (92-byte elements at 0,
// key FString first, next at 0x54; heads 0x34 or inline 0x30, size 0x38) are compared with appStricmp (008AEDF0).
// *out = the element's index, or -1.
// D3ALSO 008AEDF0
#include "cpu/decomp.h"

template <class M> void d3_StringSetFindId(ppu_context* ctx)
{
    const uint32_t out = (uint32_t)ctx->gpr[3], set = (uint32_t)ctx->gpr[4], key = (uint32_t)ctx->gpr[5];
    const uint32_t kEmpty = 0x01584588, kTable = 0x019C7CE0;
    const uint32_t size = M::r32(set + 0x38);
    if (!size) {
        M::w32(out, 0xFFFFFFFFu);
        return;
    }
    uint32_t h = 0;
    for (uint32_t p = M::r32(key + 4) ? M::r32(key) : kEmpty, c; (c = M::r16(p)) != 0; p += 2) {
        if (c == 255) c = 159;
        else if (c == 156) c = 140;
        else if (c != 247 && c != 240 && c != 223 && c != 208 && ((c >= 97 && c <= 122) || (c > 223 && c < 255)))
            c = (c - 32) & 0xFFFF;
        h = (h >> 8) ^ M::r32(kTable + (((h ^ c) & 0xFF) << 2));
        h = (h >> 8) ^ M::r32(kTable + (((h ^ (c >> 8)) & 0xFF) << 2));
    }
    uint32_t heads = M::r32(set + 0x34);
    if (!heads) heads = set + 0x30;
    const uint64_t entry = ctx->gpr[1];
    for (uint32_t i = M::r32(heads + ((h & (size - 1)) << 2)); i != 0xFFFFFFFFu;) {
        const uint32_t e = M::r32(set) + i * 92u;
        ctx->gpr[1] = entry - 0xA0;
        ctx->gpr[3] = M::r32(e + 4) ? M::r32(e) : kEmpty;
        ctx->gpr[4] = M::r32(key + 4) ? M::r32(key) : kEmpty;
        D3_CALL(M, ctx, 008AEDF0);
        ctx->gpr[1] = entry;
        if (!(int32_t)ctx->gpr[3]) {
            M::w32(out, i);
            return;
        }
        i = M::r32(M::r32(set) + i * 92u + 0x54);
    }
    M::w32(out, 0xFFFFFFFFu);
}
template void d3_StringSetFindId<MemDirect>(ppu_context*);
template void d3_StringSetFindId<MemOverlay>(ppu_context*);
