// D3FN 0008F6B8 ParseToken ret=r3 state=wip
// ParseToken (&text, result, max length, use escapes) (9 callers): spaces and tabs skipped; a quoted token is copied
// up to the closing quote (a backslash with escapes on takes the next character, even past a NUL, as the original
// does), its closing quote skipped; else characters up to a space or tab outside quotes, quotes toggling, a backslash
// inside quotes kept with the character after it. At most max length - 1 characters are stored, the rest still read
// past in the unquoted form; the text pointer is written back at each step the original writes it. Returns whether
// anything was stored.
#include "cpu/decomp.h"

template <class M> void d3_ParseToken(ppu_context* ctx)
{
    const uint32_t tp = (uint32_t)ctx->gpr[3], res = (uint32_t)ctx->gpr[4];
    const int32_t max = (int32_t)ctx->gpr[5];
    const bool esc = (uint32_t)ctx->gpr[6] != 0;
    int32_t len = 0;
    uint32_t p = M::r32(tp);
    for (uint32_t c; (c = M::r16(p)) == 32 || c == 9;) {
        p += 2;
        M::w32(tp, p);
    }
    if (M::r16(p) == 34) {
        p += 2;
        M::w32(tp, p);
        for (;;) {
            const uint32_t q = p;
            uint32_t c = M::r16(q);
            if (c == 34 || c == 0) break;
            const int32_t n = len + 1;
            if (n >= max) break;
            p = q + 2;
            M::w32(tp, p);
            if (c == 92 && esc) {
                p = q + 4;
                M::w32(tp, p);
                c = M::r16(q + 2);
                if (!c) break;
            }
            M::w16(res + (uint32_t)len * 2u, (uint16_t)c);
            len = n;
            p = M::r32(tp);
        }
        if (M::r16(p) == 34) M::w32(tp, p + 2);
    } else {
        bool inq = false;
        uint32_t q = p;
        for (;;) {
            uint32_t c = M::r16(q);
            if (!c || ((c == 32 || c == 9) && !inq)) break;
            q += 2;
            M::w32(tp, q);
            if (c == 92 && esc && inq) {
                if (len + 1 < max) {
                    M::w16(res + (uint32_t)len * 2u, (uint16_t)c);
                    len++;
                    q = M::r32(tp);
                }
                c = M::r16(q);
                if (!c) break;
                q += 2;
                M::w32(tp, q);
            } else if (c == 34)
                inq = !inq;
            if (len + 1 >= max) continue;
            M::w16(res + (uint32_t)len * 2u, (uint16_t)c);
            len++;
            q = M::r32(tp);
        }
    }
    M::w16(res + (uint32_t)len * 2u, 0);
    ctx->gpr[3] = len != 0 ? 1 : 0;
}
template void d3_ParseToken<MemDirect>(ppu_context*);
template void d3_ParseToken<MemOverlay>(ppu_context*);
