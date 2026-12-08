/*
 * The pointer hash of UE3's TSet / TMap as the game's code computes it: Bob Jenkins' mix, unrolled and folded by the
 * compiler, one instruction at a time (32-bit wrap-around arithmetic). round1(a) is the hash of one key; a pair (a, b)
 * hashes as round2(round1(a), b). They equal UE3's PointerHash(a) and PointerHash(b, PointerHash(a)) (mix of
 * A = 0x9E3779B9 + key, B = 0x9E3779B9, C): compared on 20,000 random keys, no difference.
 */
#pragma once
#include <stdint.h>

namespace phash {
inline uint32_t round1(uint32_t a)
{
    uint32_t r9 = 0x9E3779B9u, r10 = 0, r11 = a << 8, r12 = r9 - a, r31;
    r10 = r10 - a;
    r11 = r12 ^ r11;
    r10 = r10 - r11;
    r31 = r11 >> 13;
    r12 = a - r11;
    r10 ^= r31;
    r12 = r12 - r10;
    r31 = r10 >> 12;
    r11 = r11 - r10;
    r12 ^= r31;
    r11 = r11 - r12;
    r31 = r12 << 16;
    r10 = r10 - r12;
    r11 ^= r31;
    r10 = r10 - r11;
    r31 = r11 >> 5;
    r12 = r12 - r11;
    r10 ^= r31;
    r12 = r12 - r10;
    r31 = r10 >> 3;
    r11 = r11 - r10;
    r12 ^= r31;
    r11 = r11 - r12;
    r10 = r10 - r12;
    r12 = r12 << 10;
    r11 ^= r12;
    r10 = r10 - r11;
    r11 = r11 >> 15;
    r10 ^= r11;
    return r10;
}
inline uint32_t round2(uint32_t r10, uint32_t b)
{
    uint32_t r9 = 0x9E3779B9u, r11, r12;
    r11 = b - r10;
    r12 = r10 >> 13;
    r9 = r9 - r10;
    r11 ^= r12;
    r9 = r9 - r11;
    r12 = r11 << 8;
    r10 = r10 - r11;
    r9 ^= r12;
    r10 = r10 - r9;
    r12 = r9 >> 13;
    r11 = r11 - r9;
    r10 ^= r12;
    r11 = r11 - r10;
    r12 = r10 >> 12;
    r9 = r9 - r10;
    r11 ^= r12;
    r9 = r9 - r11;
    r12 = r11 << 16;
    r10 = r10 - r11;
    r9 ^= r12;
    r10 = r10 - r9;
    r12 = r9 >> 5;
    r11 = r11 - r9;
    r10 ^= r12;
    r11 = r11 - r10;
    r12 = r10 >> 3;
    r9 = r9 - r10;
    r11 ^= r12;
    r9 = r9 - r11;
    r10 = r10 - r11;
    r11 = r11 << 10;
    r9 ^= r11;
    r10 = r10 - r9;
    r9 = r9 >> 15;
    return r10 ^ r9;
}
inline uint32_t pair(uint32_t a, uint32_t b) { return round2(round1(a), b); }
}  // namespace phash
