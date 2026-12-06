// D3FN 0004F930 NameInitPlain ret=none unused=r3 depth=2
// FName's constructor from a narrow string: looks the text up in the table of names (without regard to upper and lower
// case) and writes { index, number }. A name that is new, the empty table and a name to be rewritten are left to the
// lifted body; until then only the number is written, as there.
//
// Names are never taken out of the table and their text never changes (but for its case, when how is 2), so what was found
// for a text stays right. The game makes the same few names from the same literals again and again: the entry found last
// for a text's address is kept, and used if its text is still the one asked for. Not in the check, which must be without
// memory of earlier calls.
#include "d3/gcm.h"
D3_LIFTED_DECL(0004F930);

namespace {
enum : uint32_t {
    kReady = 0x01990CB8,       // FName's table is made
    kCrc = 0x019C7CE0,         // 256 words
    kBuckets = 0x019C81F4,     // 4096 chains of entries { index * 2 + wide, next, text }
    kLower = 0x0199E958,       // 256 bytes
};

// Are the two narrow strings equal, without regard to case? (008C82BC)
template <class M> inline bool same_text(uint32_t a, uint32_t b)
{
    for (;; a++, b++) {
        const uint32_t x = M::r8(a), y = M::r8(b);
        if (x == y) {
            if (!x) return true;
            continue;
        }
        if (M::r8(kLower + x) != M::r8(kLower + y)) return false;
    }
}
// equal but for the case of a to z: then the place in the table (which folds only these) is the same too
template <class M> inline bool same_text_az(uint32_t a, uint32_t b)
{
    for (;; a++, b++) {
        const uint32_t x = M::r8(a), y = M::r8(b);
        if (x == y) {
            if (!x) return true;
        } else if ((x ^ y) != 0x20 || (x | 0x20) - 'a' >= 26u) {
            return false;
        }
    }
}
// text address << 32 | entry
uint64_t s_found[256];
inline uint64_t& found(uint32_t text) { return s_found[(text ^ text >> 8) & 0xFF]; }
}  // namespace

template <class M> void d3_NameInitPlain(ppu_context* ctx)
{
    const uint32_t out = (uint32_t)ctx->gpr[3], text = (uint32_t)ctx->gpr[4], number = (uint32_t)ctx->gpr[5], how = (uint32_t)ctx->gpr[6];
    if (__builtin_expect(how > 1 || !M::r32(kReady), 0)) return D3_LIFTED(M, ctx, 0004F930);
    uint32_t c = M::r8(text), h = 0;
    if (!c) {
        M::w32(out, 0);
        M::w32(out + 4, 0);
        return;
    }
    M::w32(out + 4, number);
    if constexpr (!M::overlay) {
        const uint64_t k = __atomic_load_n(&found(text), __ATOMIC_RELAXED);
        if ((uint32_t)(k >> 32) == text && same_text_az<M>((uint32_t)k + 8, text)) {
            M::w32(out, (uint32_t)((int32_t)M::r32((uint32_t)k) >> 1));
            return;
        }
    }
    for (uint32_t s = text; c; c = M::r8(++s)) {
        if (c - 'a' < 26u) c -= 32;
        h = h >> 8 ^ M::r32(kCrc + ((h ^ c) & 0xFF) * 4);
    }
    uint32_t e = M::r32(kBuckets + (h & 0xFFF) * 4);
    for (; e; e = M::r32(e + 4)) {
        const uint32_t f = M::r32(e);
        if (f & 1) continue;
        if (same_text<M>(e + 8, text)) {
            M::w32(out, (uint32_t)((int32_t)f >> 1));
            if constexpr (!M::overlay) __atomic_store_n(&found(text), (uint64_t)text << 32 | e, __ATOMIC_RELAXED);
            return;
        }
    }
    if (how) return D3_LIFTED(M, ctx, 0004F930);
    M::w32(out, 0);
    M::w32(out + 4, 0);
}
template void d3_NameInitPlain<MemDirect>(ppu_context*);
template void d3_NameInitPlain<MemOverlay>(ppu_context*);
