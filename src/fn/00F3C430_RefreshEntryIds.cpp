// D3FN 00F3C430 RefreshEntryIds ret=r3 depth=2 state=wip
// (list, owner) (2 callers): for each 32-byte entry with a GUID (0x10..0x1C), the first of the owner's objects (0x654,
// count 0x658, each through 00F1E380) whose GUID (0xDC..0xE8) is set and equal; when its 64-bit id (0xD4) differs
// from the entry's (0), the entry takes it. 1 when any entry changed, else 0.
// D3ALSO 00F1E380
#include "cpu/decomp.h"

template <class M> void d3_RefreshEntryIds(ppu_context* ctx)
{
    const uint32_t l = (uint32_t)ctx->gpr[3], o = (uint32_t)ctx->gpr[4];
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0xC0;
    uint32_t changed = 0;
    for (int32_t i = 0; i < (int32_t)M::r32(l + 4); i++) {
        const uint32_t e = M::r32(l) + (uint32_t)i * 32u;
        if (!(M::r32(e + 0x10) | M::r32(e + 0x14) | M::r32(e + 0x18) | M::r32(e + 0x1C))) continue;
        uint32_t found = 0;
        for (int32_t j = 0; j < (int32_t)M::r32(o + 0x658); j++) {
            ctx->gpr[3] = M::r32(M::r32(o + 0x654) + (uint32_t)j * 4u);
            D3_CALL(M, ctx, 00F1E380);
            const uint32_t g = (uint32_t)ctx->gpr[3];
            if (!g) continue;
            const uint32_t a = M::r32(g + 0xDC), b = M::r32(g + 0xE0), c = M::r32(g + 0xE4), d = M::r32(g + 0xE8);
            if (!(a | b | c | d)) continue;
            if ((a ^ M::r32(e + 0x10)) | (b ^ M::r32(e + 0x14)) | (c ^ M::r32(e + 0x18)) | (d ^ M::r32(e + 0x1C))) continue;
            found = g;
            break;
        }
        if (!found || M::r64(e) == M::r64(found + 0xD4)) continue;
        changed = 1;
        M::w32(e, M::r32(found + 0xD4));
        M::w32(e + 4, M::r32(found + 0xD8));
    }
    ctx->gpr[1] = sp;
    ctx->gpr[3] = changed;
}
template void d3_RefreshEntryIds<MemDirect>(ppu_context*);
template void d3_RefreshEntryIds<MemOverlay>(ppu_context*);
