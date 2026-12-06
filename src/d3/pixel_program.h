// The pixel shader half of CommitDrawState (0140E6A0): before a draw whose pixel shader or constants changed, a fresh
// copy of the fragment program goes into a ring in memory, with the constants written into its instructions.
//
// The game has two ways of making that copy, chosen by the word at 0199E788 (1 in the executable, and nothing writes it):
//   1  a SPURS job ("ShaderPatching", binary 01787480). The command buffer gets a jump to itself, which holds the RSX
//      until the job has written the program and put 0 (a no-op) over the jump. In this port the job runs on the render
//      thread itself, inside cellSpursRunJobChain.
//   0  the same work on the PPU, at once (0140FA38 on): no job, no jump to itself.
// Here it is always the second way. Both put the same bytes in the same place of the ring (a test program
// compared the job, the game's PPU code and this), and what only serves the job is left alone: the
// job list and its counters (01A2A800, 01A4B880 to 01A4B908) and the ring of constants (01A4BB80, 01A53B90). Nothing
// but the job and those who queue jobs look at them, and they stay as they were, so a call that the lifted body takes
// (or another job) carries on from there.
//
// The program is stored packed (LZF). A program unpacked once is kept on the host, with the packed bytes it came from;
// it is used again only while guest memory still holds those very bytes.
#pragma once
#include "d3/gcm.h"
#include <stdlib.h>
#include <string.h>
#if defined(__x86_64__) || defined(_M_X64)
#include <immintrin.h>
#endif

namespace d3px {
enum : uint32_t {
    kDirty = 0x01A2A7E0,
    kShader = 0x01A2A680,       // +0x20 the program, packed or not, +0x24 what is unpacked of the file, +0x2C the header,
                                // +0x34 a byte for each constant: how many places it goes to, +0x38 the places (u16)
    kDevice = 0x0199E594,       // +0x248 the ring
    kConstants = 0x01A53C00,    // 16 bytes each
    kDepthOut = 0x01A2A5D8,
    kGamma = 0x01A2A61C, kOther = 0x01A2A620, kUsed = 0x01A2A5B0, kUnits = 0x01A2A5DC, kUnitBit = 0x01988378,
    // the header: +0 control, +4, u16 +8, +0xA, +0xC, +0xE registers, +0x10 bytes stored, +0x12 units used,
    // +0x16 constants, +0x1A bytes unpacked (0: not packed)
};

// LZF. False where the stream does not give exactly what the header says (the caller leaves such a program to the
// lifted body). `out` has room for n; what a stream leaves unset is 0, as both the job's and the game's buffer are.
inline bool unpack(const uint8_t* in, uint32_t in_n, uint8_t* out, uint32_t n)
{
    const uint8_t* ip = in;
    const uint8_t* const end = in + in_n;
    uint32_t op = 0;
    do {
        uint32_t c = *ip++;
        if (c < 32) {
            c++;
            if ((uint32_t)(end - ip) < c || n - op < c) return false;
            memcpy(out + op, ip, c);
            ip += c;
            op += c;
        } else {
            uint32_t len = c >> 5;
            if (len == 7) {
                if (ip >= end) return false;
                len += *ip++;
            }
            if (ip >= end) return false;
            const uint32_t back = ((c & 31) << 8) + 1 + *ip++;
            len += 2;
            if (back > op || n - op < len) return false;
            const uint8_t* from = out + op - back;
            uint8_t* to = out + op;
            if (back >= len) memcpy(to, from, len);
            else
                for (uint32_t i = 0; i < len; i++) to[i] = from[i];
            op += len;
        }
    } while (ip < end);
    memset(out + op, 0, n - op);
    return true;
}

struct Kept {                   // one program, unpacked
    uint32_t from, in_n, n;
    uint8_t* bytes;             // in_n packed bytes, then n unpacked
};
enum : uint32_t { kKept = 2048 };
inline Kept* kept()
{
    static thread_local Kept* t;
    if (!t) t = (Kept*)calloc(kKept, sizeof(Kept));
    return t;
}

// Do all constants go to whole words inside the program? (The job writes words, the game's PPU code any bytes.)
template <class M> inline bool places_ok(uint32_t n, uint32_t counts, uint32_t places, uint32_t size)
{
    for (uint32_t i = 0; i < n; i++)
        for (uint32_t times = M::r8(counts + i); times; times--, places += 2) {
            const uint32_t at = M::r16(places);
            if ((at & 3) || at + 16 > size) return false;
        }
    return true;
}

// The unpacked program of `in_n` bytes at `from`, or null. In the check it is unpacked each time. The places of the
// constants, which lie behind the packed bytes in the same file, are looked at when it is unpacked.
template <class M> inline const uint8_t* unpacked(uint32_t from, uint32_t in_n, uint32_t n, uint32_t constants, uint32_t counts, uint32_t places)
{
    if constexpr (M::overlay) {
        static thread_local uint8_t in[0x10000], out[0x10000];
        M::rd(from, in, in_n);
        return places_ok<M>(constants, counts, places, n) && unpack(in, in_n, out, n) ? out : nullptr;
    } else {
        Kept* k = kept();
        if (!k) return nullptr;
        k += (from * 2654435761u >> 16) & (kKept - 1);
        const uint8_t* guest = vm_base + from;
        if (k->from == from && k->in_n == in_n && k->n == n && k->bytes && !memcmp(k->bytes, guest, in_n)) return k->bytes + in_n;
        uint8_t* b = (uint8_t*)realloc(k->bytes, (size_t)in_n + n);
        if (!b) return nullptr;
        k->bytes = b;
        k->n = 0;               // no program, should what follows fail
        memcpy(b, guest, in_n);
        if (!places_ok<M>(constants, counts, places, n) || !unpack(b, in_n, b + in_n, n)) {
            k->from = 0;
            return nullptr;
        }
        k->from = from;
        k->in_n = in_n;
        k->n = n;
        return b + in_n;
    }
}

// 8B0F60 where the ring's current part has room (else 0: waiting and turning to the next part is the lifted body's).
template <class M> inline uint32_t ring_place(uint32_t ring, uint32_t bytes, uint32_t* next)
{
    const uint32_t part = M::r32(ring + 0x10), part_bytes = M::r32(ring + 0x18), align = M::r32(ring + 0x1C), at = M::r32(ring + 8);
    const uint32_t need = (bytes + align - 1) & ~(align - 1);
    if ((uint32_t)(at + need) > (uint32_t)(part * part_bytes + part_bytes)) return 0;
    *next = at + need;
    return M::r32(ring) + at;
}

// Constants into the program at `to`: each 16 bytes, the halves of every word swapped, to each of its places.
template <class M> inline void patch(uint32_t to, uint32_t n, uint32_t counts, uint32_t places)
{
    for (uint32_t i = 0, c = kConstants; i < n; i++, c += 16) {
        uint32_t times = M::r8(counts + i);
        if (!times) continue;
        alignas(16) uint8_t b[16];
        M::rd(c, b, 16);
#if defined(__SSSE3__)
        _mm_store_si128((__m128i*)b, _mm_shuffle_epi8(_mm_load_si128((const __m128i*)b), _mm_setr_epi8(2, 3, 0, 1, 6, 7, 4, 5, 10, 11, 8, 9, 14, 15, 12, 13)));
#else
        for (int k = 0; k < 16; k += 4) {
            const uint8_t x = b[k], y = b[k + 1];
            b[k] = b[k + 2], b[k + 1] = b[k + 3], b[k + 2] = x, b[k + 3] = y;
        }
#endif
        for (; times; times--, places += 2) M::wr(to + M::r16(places), b, 16);
    }
}

struct Plan {
    uint32_t shader, header, ring, to, next, from, stored, full, context, at, unbind;
};

// May the program be made here? Looks only. False: the lifted body does this call.
template <class M> inline bool plan(Plan& p, uint32_t words_before)
{
    p.shader = M::r32(kShader);
    if (!M::r32(p.shader + 0x24)) return false;                  // still to be unpacked as a file (8B10C4)
    p.header = M::r32(p.shader + 0x2C);
    p.full = M::r16(p.header + 0x1A);
    p.stored = M::r16(p.header + 0x10);
    p.ring = M::r32(M::r32(kDevice) + 0x248);
    p.to = ring_place<M>(p.ring, p.full ? p.full : p.stored, &p.next);
    if (!p.to || !p.stored) return false;
    p.context = M::r32(gcm::kContext);
    p.at = M::r32(p.context + gcm::kCurrent);
    p.unbind = M::r32(kUsed) & (uint32_t)~M::r16(p.header + 0x12);
    const uint32_t words = words_before + 4 + 16 * 2 + 2 + 2 + 2 * (uint32_t)__builtin_popcount(p.unbind);
    return gcm::room<M>(p.context, p.at, words * 4);
}

// The program, and the words that set it (E203F0 with E21D18, E1DEF8) and that turn off the texture units it does not
// use (E1DF8C). False: nothing is written, and the lifted body does this call.
template <class M> inline bool commit(const Plan& p, uint32_t at)
{
    const uint32_t header = p.header, to = p.to;
    const uint32_t n = M::r16(header + 0x16);
    const uint32_t counts = n ? M::r32(p.shader + 0x34) : 0, places = n ? M::r32(p.shader + 0x38) : 0;
    if (p.full) {
        const uint8_t* b = unpacked<M>(M::r32(p.shader + 0x20), p.stored, p.full, n, counts, places);
        if (!b) return false;
        M::w32(p.ring + 8, p.next);
        M::wr(to, b, p.full);
    } else {
        if (!places_ok<M>(n, counts, places, p.stored)) return false;
        M::w32(p.ring + 8, p.next);
        M::move(to, M::r32(p.shader + 0x20), p.stored);
    }
    patch<M>(to, n, counts, places);

    uint32_t registers = M::r16(header + 0xE);
    if (M::r32(kDepthOut)) {
        const uint32_t other = M::r32(kOther) ? 7 : 4, least = M::r32(kGamma) ? 14 : other;
        registers &= 0xFF;
        if (registers < least) registers = least;
    }
    registers &= 0xFF;
    M::w32(at, 0x000408E4);
    M::w32(at + 4, ((M::r32(p.ring + 4) + (to - M::r32(p.ring))) & 0x1FFFFFFF) | 1);
    M::w32(at + 8, 0x00041FF4);
    M::w32(at + 12, M::r32(header));
    at += 16;
    uint32_t used = M::r16(header + 8), flat = M::r16(header + 0xA), centre = M::r16(header + 0xC);
    for (uint32_t m = 0x00040B40; used; used >>= 1, flat >>= 1, centre >>= 1, m += 4)
        if (used & 1) {
            M::w32(at, m);
            M::w32(at + 4, (flat & 1) | (centre & 1) << 4);
            at += 8;
        }
    M::w32(at, 0x00041D60);
    M::w32(at + 4, (registers <= 1 ? 0x02000000 : registers << 24) | M::r32(header + 4));
    M::w32(at + 8, 0x00041FD8);
    M::w32(at + 12, 1);
    at += 16;

    if (p.unbind) {
        uint32_t gamma = M::r32(kGamma), other = M::r32(kOther), in_use = M::r32(kUsed);
        for (uint32_t left = p.unbind; left;) {
            const uint32_t unit = 31 - (uint32_t)__builtin_clz(left);
            const uint32_t mask = M::r32(kUnitBit + unit * 4);
            M::w32(at, 0x00040000 | (((unit << 5) & 0x1FE0) + 0x1A0C));
            M::w32(at + 4, 0x00060000);
            at += 8;
            const uint32_t f = M::r8(M::r32(kUnits + unit * 4) + 0x20) & ~0x60u;
            gamma -= f == 155 || f == 13;
            other -= f == 154;
            M::w32(kUnits + unit * 4, 0);
            in_use &= ~mask;
            left &= ~mask;
        }
        M::w32(kGamma, gamma);
        M::w32(kOther, other);
        M::w32(kUsed, in_use);
    }
    M::w32(p.context + gcm::kCurrent, at);
    return true;
}
}  // namespace d3px
