// D3FN 000179BC NameInit ret=r3 depth=2
// FName::Init(text, number, what to do, split): finds the name of a text. "Text_12" is the name "Text" with number 13,
// unless told not to split. The text's bytes are hashed, upper case, and the list of that hash is searched without
// regard to case. Done here: texts of up to 63 letters, all of them below 256, that are found, or not found with the
// order only to look (0). The rest, where memory is taken or names are changed, goes to the lifted body, which starts
// anew: nothing is written before that is known.
#include "d3/gcm.h"

D3_LIFTED_DECL(000179BC);

namespace {
enum : uint32_t {
    kReady = 0x01990CB8,        // not 0: the name table has been made
    kCrc = 0x019C7CE0,          // 256 words
    kHash = 0x019C81F4,         // 4096 lists; an entry: +0 index * 2 + (1 if wide letters), +4 next, +8 the text
    kUpper = 0x0199E958,        // 256 bytes
    kMost = 96,
};
inline bool digit(uint8_t c) { return c >= '0' && c <= '9'; }
}  // namespace

template <class M> void d3_NameInit(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3], text = (uint32_t)ctx->gpr[4];
    const uint32_t find = (uint32_t)ctx->gpr[6], split = (uint32_t)ctx->gpr[7];
    uint32_t number = (uint32_t)ctx->gpr[5];
    if (!M::r32(kReady)) return D3_LIFTED(M, ctx, 000179BC);
    uint8_t b[kMost + 1];
    uint32_t n = 0;
    for (;; n++) {
        const uint32_t c = M::r16(text + n * 2);
        if (!c) break;
        if (c > 255 || n == kMost) return D3_LIFTED(M, ctx, 000179BC);
        b[n] = (uint8_t)c;
    }
    if (!number && split == 1 && n && digit(b[n - 1])) {
        uint32_t p = n - 1;
        while (p && digit(b[p])) p--;
        const uint32_t digits = n - 1 - p;
        if (b[p] == '_' && (b[p + 1] != '0' || digits == 1)) {
            if (digits > 18) return D3_LIFTED(M, ctx, 000179BC);        // (it may not fit into 64 bits: errno)
            uint64_t v = 0;
            for (uint32_t i = p + 1; i < n; i++) v = v * 10 + (b[i] - '0');
            if (v <= 0x7FFFFFFF) {
                number = (uint32_t)v + 1;
                n = p;
            }
        }
    }
    if (!n) {
        M::w32(self, 0);
        M::w32(self + 4, 0);
        ctx->gpr[3] = 0;        // r3 as the original leaves it: 0 for no name, the index stored for a found one
        return;
    }
    if (n > 63) return D3_LIFTED(M, ctx, 000179BC);
    b[n] = 0;
    uint32_t crc = 0;
    for (uint32_t i = 0; i < n; i++) {
        uint8_t c = b[i];
        if (c >= 'a' && c <= 'z') c -= 32;
        crc = crc >> 8 ^ M::r32(kCrc + ((crc ^ c) & 0xFF) * 4);
    }
    uint32_t e = M::r32(kHash + (crc & 0xFFF) * 4);
    for (; e; e = M::r32(e + 4)) {
        const uint32_t index = M::r32(e);
        if (index & 1) continue;
        uint32_t i = 0;
        for (; i < n; i++) {
            const uint8_t c = M::r8(e + 8 + i);
            if (c != b[i] && M::r8(kUpper + c) != M::r8(kUpper + b[i])) break;
        }
        if (i < n) continue;
        if (const uint8_t c = M::r8(e + 8 + n)) {       // the entry is longer
            if (M::r8(kUpper + c) == M::r8(kUpper)) return D3_LIFTED(M, ctx, 000179BC);
            continue;
        }
        if (find == 2) return D3_LIFTED(M, ctx, 000179BC);      // the entry's text is written anew
        M::w32(self + 4, number);
        M::w32(self, (uint32_t)((int32_t)index >> 1));
        ctx->gpr[3] = (uint64_t)(int64_t)((int32_t)index >> 1);
        return;
    }
    if (find) return D3_LIFTED(M, ctx, 000179BC);               // a new name
    M::w32(self, 0);
    M::w32(self + 4, 0);
    ctx->gpr[3] = 0;
}
template void d3_NameInit<MemDirect>(ppu_context*);
template void d3_NameInit<MemOverlay>(ppu_context*);
