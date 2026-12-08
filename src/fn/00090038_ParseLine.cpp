// D3FN 00090038 ParseLine ret=r3 state=wip
// UE3's ParseLine (stream cursor, result, max length, exact) (4 callers) for 16-bit characters: copies the line up to
// CR, LF or the end (and, outside quotes and unless exact, up to '|'), at most max - 1 characters; from a // outside
// quotes on (unless exact) the characters are skipped, not copied. Then exactly one CR and one LF are eaten when exact,
// else every CR, LF and '|'. The result is ended with 0. Returns 1 when the stream goes on or anything was read.
#include "cpu/decomp.h"

template <class M> void d3_ParseLine(ppu_context* ctx)
{
    const uint32_t pp = (uint32_t)ctx->gpr[3];
    uint32_t out = (uint32_t)ctx->gpr[4];
    int32_t max = (int32_t)ctx->gpr[5];
    const bool exact = (uint32_t)ctx->gpr[6] != 0;
    bool got = false, quoted = false, ignore = false;
    M::w16(out, 0);
    for (;;) {
        const uint32_t at = M::r32(pp), c = M::r16(at);
        if (c == 0 || c == 10 || c == 13 || --max <= 0) break;
        if (!quoted && !exact) {
            if (c == '/' && M::r16(at + 2) == '/') ignore = true;
            if (c == '|') break;
        }
        quoted ^= c == 34;
        got = true;
        M::w32(pp, at + 2);
        if (!ignore) {
            M::w16(out, (uint16_t)M::r16(at));
            out += 2;
        }
    }
    if (exact) {
        if (M::r16(M::r32(pp)) == 13) M::w32(pp, M::r32(pp) + 2);
        if (M::r16(M::r32(pp)) == 10) M::w32(pp, M::r32(pp) + 2);
    } else
        for (uint32_t c; (c = M::r16(M::r32(pp))) == 10 || c == 13 || c == '|';) M::w32(pp, M::r32(pp) + 2);
    M::w16(out, 0);
    ctx->gpr[3] = M::r16(M::r32(pp)) || got ? 1 : 0;
}
template void d3_ParseLine<MemDirect>(ppu_context*);
template void d3_ParseLine<MemOverlay>(ppu_context*);
