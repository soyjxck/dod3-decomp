// Text on the canvas: how long it is, where it is cut into lines, and the rectangles of its letters.
//
// UFont: +3C letters (24 bytes: +0 u, +4 v, +8 width, +C height, +10 its texture's number, +14 how far down), +40 how
//   many, +48 +4C textures, +84.. (+54 pairs, +88 +8C) a map from character to letter, +90 is there one, +A4 space between
//   letters, +13C letters a page, +140 +144 the highest letter of each page, +14C scale; virtual +124 the first letter of
//   the page for a screen height, +128 the scale for it, +130 the height of the highest letter.
// Sizing: +0 x, +4 y, +8 width, +C height, +10 +14 scale, +18 font, +1C +20 space between letters and lines, +24 height of
//   the screen or 0.
// Line: 20 bytes: a string (data, length, room), +C its width, +10 its height.
//
// Every function takes the caller's stack pointer, as in canvas.h, whose batches these fill.
#pragma once
#include "d3/canvas.h"

namespace text {

enum : uint32_t {
    kConst = 0x006415F4,               // 0, the largest float, 768, 0.25
    kZeroOne = 0x00089B90,             // 0, 1
    kEmptyText = 0x01584588, kSpaces = 0x019AD168 /* the character tables */, kEngine = 0x01999164,
    kFnZero = 0x000C4800, kFnScale = 0x003FA928, kFnHighest = 0x003FA948,
    kMultiPage = 0x003FC704, kMultiScale = 0x003FC7D4,
};

inline int32_t fctiwz(float f)
{
    if (f != f || f <= -2147483648.0f) return (int32_t)0x80000000;
    return f >= 2147483648.0f ? 0x7FFFFFFF : (int32_t)f;
}
inline float fsel(double a, float c, float b) { return a >= 0.0 ? c : b; }

// ---- calls ----
template <class M> inline void realloc_(ppu_context* ctx, uint32_t sp, uint32_t& p, uint32_t bytes) { p = canvas::app_realloc<M>(ctx, sp, p, bytes); }
template <class M> inline void free_(ppu_context* ctx, uint32_t sp, uint32_t p)
{
    ctx->gpr[1] = sp;
    ctx->gpr[3] = p;
    D3_CALL(M, ctx, 00010230);
}
// the height of what is drawn to, whole: object's slot 10
template <class M> inline float view_height(ppu_context* ctx, uint32_t sp, uint32_t view)
{
    ctx->gpr[1] = sp;
    ctx->gpr[3] = view;
    d3_icall<M>(ctx, M::r32(M::r32(M::r32(view) + 0x10)));
    return (float)(uint32_t)ctx->gpr[3];
}

template <class M> inline uint32_t font_code(uint32_t font, uint32_t slot) { return M::r32(M::r32(M::r32(font) + slot)); }
template <class M> inline int32_t first_letter(ppu_context* ctx, uint32_t sp, uint32_t font, float height)
{
    const uint32_t code = font_code<M>(font, 0x124);
    if (code == kFnZero) return 0;
    ctx->gpr[1] = sp;
    ctx->gpr[3] = font;
    ctx->fpr[1] = height;
    d3_icall<M>(ctx, code);
    return (int32_t)ctx->gpr[3];
}
template <class M> inline float font_scale(ppu_context* ctx, uint32_t sp, uint32_t font, float height)
{
    const uint32_t code = font_code<M>(font, 0x128);
    if (code == kFnScale) return d3_rf<M>(font + 0x14C);
    ctx->gpr[1] = sp;
    ctx->gpr[3] = font;
    ctx->fpr[1] = height;
    d3_icall<M>(ctx, code);
    return (float)ctx->fpr[1];
}
template <class M> inline float highest_letter(ppu_context* ctx, uint32_t sp, uint32_t font)
{
    const uint32_t code = font_code<M>(font, 0x130);
    if (code == kFnHighest) {
        const int32_t n = (int32_t)M::r32(font + 0x144);
        const uint32_t p = M::r32(font + 0x140);
        int32_t h = 1;
        for (int32_t i = 0; i < n; i++) {
            const int32_t v = (int32_t)M::r32(p + (uint32_t)i * 4);
            if (v > h) h = v;
        }
        return (float)h;
    }
    ctx->gpr[1] = sp;
    ctx->gpr[3] = font;
    d3_icall<M>(ctx, code);
    return (float)ctx->fpr[1];
}

// ---- letters ----
// The letter of a character, before the page is added.
template <class M> inline uint32_t letter_of(uint32_t font, uint32_t c)
{
    if (M::r32(font + 0x90)) {
        const uint32_t size = M::r32(font + 0x8C);
        if (!size) return 127;
        const uint32_t far_table = M::r32(font + 0x88);
        uint32_t i = M::r32((far_table ? far_table : font + 0x84) + (c & (size - 1)) * 4);
        if (i == 0xFFFFFFFFu) return 127;
        const uint32_t pairs = M::r32(font + 0x54);
        for (;;) {
            const uint32_t p = pairs + i * 12;
            if (M::r16(p) == c) return p ? M::r16(p + 2) : 127;
            i = M::r32(p + 4);
            if (i == 0xFFFFFFFFu) return 127;
        }
    }
    if ((int32_t)c >= (int32_t)M::r32(font + 0x13C)) return 127;
    if (M::r32(M::r32(font + 0x3C) + c * 24 + 0xC) || c < 32) return c;
    return 127;
}
// The place of letter `g` if it has a texture, else 0; and the texture.
template <class M> inline uint32_t letter_at(uint32_t font, int32_t g, uint32_t& tex)
{
    if (g >= (int32_t)M::r32(font + 0x40)) return 0;
    const uint32_t p = M::r32(font + 0x3C) + (uint32_t)g * 24, t = M::r8(p + 0x10);
    if ((int32_t)t >= (int32_t)M::r32(font + 0x4C)) return 0;
    tex = M::r32(M::r32(font + 0x48) + t * 4);
    return tex ? p : 0;
}
// A letter's width and the height of its page's highest; `size`: are they there?
template <class M> inline bool letter_size(uint32_t font, int32_t g, float& w, float& h)
{
    uint32_t tex;
    const uint32_t p = letter_at<M>(font, g, tex);
    if (!p) return false;
    const int32_t per = (int32_t)M::r32(font + 0x13C);
    const int32_t page = per == 0 || (g == (int32_t)0x80000000 && per == -1) ? 0 : g / per;
    w = (float)(int32_t)M::r32(p + 8);
    h = (float)(int32_t)M::r32(M::r32(font + 0x140) + (uint32_t)page * 4);
    return true;
}

// 005FBAB8: the usual size of a letter: of `*like`, or of 0; of A if that has none.
template <class M> inline void usual_size(ppu_context* ctx, uint32_t sp, uint32_t font, float height, uint32_t like, float& w, float& h)
{
    const int32_t first = first_letter<M>(ctx, sp - 0x90, font, height);
    const float zero = d3_rf<M>(0x0008B6F0);
    w = h = 0.0f;
    float now = zero;
    if (letter_size<M>(font, (int32_t)(letter_of<M>(font, like ? M::r16(like) : 48) + (uint32_t)first), w, h)) now = w;
    if (!(now == zero)) return;
    w = h = 0.0f;
    letter_size<M>(font, (int32_t)(letter_of<M>(font, 65) + (uint32_t)first), w, h);
}

// ---- where a line may be cut ----
// 00243D14
template <class M> inline bool line_end(uint32_t str, int32_t i, uint32_t mark)
{
    if (i < 0) return false;
    const uint32_t c = M::r16(str + (uint32_t)i * 2);
    return (mark && c == M::r16(mark)) || c == 10;
}
// 00E9DC2C: the first thing the table of this kind says about a character, in ranges of three words
template <class M> inline uint32_t in_table(uint32_t c, uint32_t kind)
{
    const uint32_t t = M::r32(kSpaces), data = M::r32(t), at = t + kind * 8;
    uint32_t p = data + M::r32(at + 4) * 2;
    const uint32_t end = data + M::r32(at + 12) * 2;
    for (; p < end; p += 6)
        if (M::r16(p) <= c && M::r16(p + 2) >= c) return M::r16(p + 4);
    return 0;
}
// 008EE768: may a line be cut between these two? After a sign, but not after '; before a space or a tab.
template <class M> inline bool may_cut(uint32_t before, uint32_t after)
{
    return (before != 39 && in_table<M>(before, 8)) || after == 32 || after == 9;
}
// 00243BE8: the place after the next word, and after the signs and the spaces behind it; -1: none
template <class M> inline int32_t next_break(uint32_t str, int32_t from)
{
    if (!str || from < 0) return -1;
    uint32_t before = M::r16(str + (uint32_t)from * 2);
    if (!before) return -1;
    int32_t i = from + 1;
    uint32_t c = M::r16(str + (uint32_t)i * 2);
    while (c && !may_cut<M>(before, c)) {
        before = c;
        c = M::r16(str + (uint32_t)++i * 2);
    }
    while (c && in_table<M>(c, 8)) c = M::r16(str + (uint32_t)++i * 2);
    while (c == 32 || c == 9) c = M::r16(str + (uint32_t)++i * 2);
    return i;
}

// ---- lines ----
struct Sizing { float x, y, width, height, sx, sy; uint32_t font; float letters, lines, screen; };
struct Lines { uint32_t data, num, max; };

// One more line; its address.
template <class M> inline uint32_t add_line(ppu_context* ctx, uint32_t f, Lines& l)
{
    const uint32_t n = l.num++;
    if ((int32_t)l.num > (int32_t)l.max) {
        l.max = (uint32_t)canvas::slack((int32_t)l.num, (int32_t)l.max, 20);
        if (l.data | l.max) realloc_<M>(ctx, f, l.data, l.max * 20);
    }
    return l.data + n * 20;
}
template <class M> inline void empty_line(uint32_t e, float w, float h)
{
    if (!e) return;
    M::w32(e, 0);
    M::w32(e + 4, 0);
    M::w32(e + 8, 0);
    d3_wf<M>(e + 12, w);
    d3_wf<M>(e + 16, h);
}
// 00E9A588
template <class M> inline uint32_t length(uint32_t s)
{
    uint32_t n = 0;
    while (M::r16(s + n * 2)) n++;
    return n;
}
// A string's copy into a new FString at `e`.
template <class M> inline void put_string(ppu_context* ctx, uint32_t f, uint32_t e, uint32_t s)
{
    const uint32_t n = s && M::r16(s) ? length<M>(s) + 1 : 0;
    M::w32(e, 0);
    M::w32(e + 4, n);
    M::w32(e + 8, n);
    if (!n) return;
    uint32_t p = 0;
    realloc_<M>(ctx, f, p, n * 2);
    M::w32(e, p);
    M::move(p, s, n * 2);
}

// 00641608: the lines of a text. `start`: where the first letter goes; `mark`: a character that ends a line (or 0).
template <class M> __attribute__((noinline)) void wrap(ppu_context* ctx, uint32_t sp, Sizing& z, float start, uint32_t str, Lines& l, uint32_t mark, int32_t most)
{
    const uint32_t f = sp - 0x1B0;
    if (!M::r16(str)) return;
    const float zero = d3_rf<M>(kConst);
    const float bottom0 = z.y + z.height;
    const float bottom = fsel((double)z.height - (double)zero, fsel((double)zero - (double)z.height, d3_rf<M>(kConst + 4), bottom0), bottom0);
    float screen = z.screen;
    if (screen <= zero) {
        uint32_t v = M::r32(kEngine);
        if (v) v = M::r32(v + 0x4C0);
        if (v) v = M::r32(v + 0x44);
        screen = v ? view_height<M>(ctx, f, v) : d3_rf<M>(kConst + 8);
    }
    const uint32_t font = z.font;
    const int32_t first = first_letter<M>(ctx, f, font, screen);
    const float scale = font_scale<M>(ctx, f, font, screen);
    const float sx = z.sx * scale, sy = z.sy * scale;
    float w, h;
    usual_size<M>(ctx, f, font, screen, mark, w, h);
    w *= sx;
    h *= sy;
    bool moved = !(start == z.x);                              // is this line's start not at the left?
    const float gap = z.lines * sy, kern = (float)(int32_t)M::r32(font + 0xA4) + z.letters;
    int32_t from = 0, i = 0;                                   // the line's first character, and the next one
    int32_t word = next_break<M>(str, 0);
    uint32_t at = str;
    float fill = start;
    while (M::r16(at)) {
        if ((int32_t)l.num >= most) return;
        const float limit = bottom + d3_rf<M>(kConst + 12);
        while (line_end<M>(str, (int32_t)(at - str) / 2, mark) && (int32_t)l.num < most) {
            if (z.y + h + gap > limit) return;
            empty_line<M>(add_line<M>(ctx, f, l), w, h + gap);
            z.y = (h + gap) + z.y;
            i++;
            moved = false;
            fill = z.x;
            at += 2;
            from++;
        }
        float tall = zero, x = fill, last = zero, tall_before = zero, line_h = zero, line_w = zero;
        bool some = false;
        int32_t fit = 0;
        bool over = false;
        while (word != -1 && !over) {                          // word by word, as long as they fit
            bool ended = false;
            int32_t k = i;
            tall_before = tall;
            for (; k < word; k++) {
                tall_before = tall;
                if (line_end<M>(str, k, mark)) {
                    i = k;
                    ended = true;
                    break;
                }
                const uint32_t c = M::r16(str + (uint32_t)k * 2);
                float lw = zero, lh = zero;
                letter_size<M>(font, (int32_t)(letter_of<M>(font, c) + (uint32_t)first), lw, lh);
                last = lw * sx;
                const uint32_t next = M::r16(str + (uint32_t)k * 2 + 2);
                if (next != 0 && next != 32 && next != 9) last = canvas::fma1(kern, sx, last);
                const float high = canvas::fma1(lh, sy, gap);
                x = last + x;
                tall = fsel((double)(tall - high), tall, high);
                if (!(z.width >= x) && c != 32 && c != 9) {
                    over = true;
                    break;
                }
                fit++;
                tall_before = tall;
            }
            if (over) break;
            line_w = x - fill;
            some = true;
            line_h = tall;
            if (ended) {
                if (line_h == zero) line_h = h + gap;
                break;
            }
            i = word;
            word = next_break<M>(str, i);
        }
        if (z.y + line_h + gap > limit) return;
        int32_t n = i - from;
        if (!some && moved) {                                  // nothing fits behind what is there: a line for that
            empty_line<M>(add_line<M>(ctx, f, l), 0.0f, h + gap);
            z.y = (h + gap) + z.y;
            n = 0;
        } else if (!some && !fit) {                            // not one letter fits: a line for it all the same
            const uint32_t c = M::r16(at);
            if (!c) return;
            const uint32_t e = add_line<M>(ctx, f, l);
            if (e) {
                at += 2;
                ctx->gpr[1] = f;
                ctx->gpr[3] = f + 0x78;
                ctx->gpr[4] = 0x015E3394;                      // "%c"
                ctx->gpr[5] = c;
                D3_CALL(M, ctx, 00019594);
                put_string<M>(ctx, f, e, M::r32(f + 0x7C) ? M::r32(f + 0x78) : kEmptyText);
                d3_wf<M>(e + 12, x);
                d3_wf<M>(e + 16, tall);
                if (const uint32_t s = M::r32(f + 0x78)) free_<M>(ctx, f, s);
            }
            z.y += tall;
            i++;
        } else {
            if (n == 0) {                                      // not a whole word: what fits of it
                n = fit;
                line_w = x - last;
                line_h = tall_before;
                i += n;
            }
            uint32_t part = 0;
            if (at) {
                if (n + 1 > 0) {
                    const uint32_t room = (uint32_t)canvas::slack(n + 1, 0, 2);
                    if (room) realloc_<M>(ctx, f, part, room * 2);
                }
                // 00010D84: at most n characters, the rest zeros
                int32_t k = 0;
                for (uint32_t c; k < n && (c = M::r16(at + (uint32_t)k * 2)); k++) M::w16(part + (uint32_t)k * 2, (uint16_t)c);
                for (; k <= n; k++) M::w16(part + (uint32_t)k * 2, 0);
                if (const uint32_t e = add_line<M>(ctx, f, l)) {
                    put_string<M>(ctx, f, e, n + 1 ? part : kEmptyText);
                    d3_wf<M>(e + 12, line_w);
                    d3_wf<M>(e + 16, line_h);
                }
            }
            z.y += tall;
            if (part) free_<M>(ctx, f, part);
        }
        at += (uint32_t)n * 2;
        fill = z.x;
        moved = false;
        if (M::r16(at) && line_end<M>(str, (int32_t)(at - str) / 2, mark)) {
            i++;
            at += 2;
        }
        from = i;
    }
}

// ---- letters drawn ----
struct Style {
    float x, y, w, sx, sy, space, wider, higher;               // place, scale, space between letters, the glow's room
    uint32_t screen, blend, draw, info;                        // a height of the screen (or 0), and the depth field's words
    canvas::Colour c;
};

template <class M> inline void letter_corner(uint32_t at, float x, float y, float z, float w, float u, float v, const canvas::Colour& c, uint32_t hit)
{
    if (!at) return;
    const V4 a = { x, y, z, w }, b = { u, v, c.r, c.g };
    const V4b k[2] = { v4_swap((V4b)a), v4_swap((V4b)b) };
    M::wr(at, k, 32);
    uint32_t t[3];
    memcpy(t, &c.b, 8);
    t[2] = hit;
    for (uint32_t& i : t) i = __builtin_bswap32(i);
    M::wr(at + 32, t, 12);
}

// 005FB040: a line of text drawn, or only measured. Its width, cut.
template <class M> __attribute__((noinline)) int32_t draw_string(ppu_context* ctx, uint32_t sp, uint32_t el, uint32_t str, uint32_t font, const Style& in)
{
    using namespace canvas;
    const uint32_t f = sp - 0x1F0;
    if (!font || !str) return 0;
    float height;
    const float zero = d3_rf<M>(kZeroOne);
    if (in.screen && !((height = d3_rf<M>(in.screen)) == zero)) {
    } else {
        height = view_height<M>(ctx, f, M::r32(el + 8));
    }
    const int32_t first = first_letter<M>(ctx, f, font, height);
    const float scale = font_scale<M>(ctx, f, font, height);
    const float one = d3_rf<M>(kZeroOne + 4), bright = d3_rf<M>(0x0199B944);
    const float sx = scale * in.sx, sy = scale * in.sy;
    const auto lit = [&](float v) {
        const float t = v * bright, u = (double)one - (double)bright >= 0.0 ? v : t;
        return (double)bright - (double)one >= 0.0 ? u : t;
    };
    const Colour c = { lit(in.c.r), lit(in.c.g), lit(in.c.b), in.c.a * d3_rf<M>(el) };
    uint32_t blend = in.blend;
    if (M::r32(font + 0x130) >> 31) {
        if (blend == 2) blend = 8 + (M::r32(in.info) >> 30 & 1);
        else if (blend == 1) blend = 6 + (M::r32(in.info) >> 30 & 1);
    }
    const uint32_t proxy = M::r32(el + 0x18), hit = (proxy ? M::r32(proxy + 0x10) : 0xFFFFFFFFu) & 0xFFFFFF;
    const float kern = (float)(int32_t)M::r32(font + 0xA4) + in.space;
    const bool glow = blend == 7 || blend == 9;
    const float wider = glow ? in.wider : zero, higher = glow ? in.higher : zero;
    const uint32_t n = length<M>(str);
    float at = zero;
    const DepthField df = { in.info + 4 };
    uint32_t now = 0, batch = 0;
    for (uint32_t k = 0; k < n; k++) {
        const uint32_t ch = M::r16(str + k * 2);
        const int32_t g = (int32_t)(letter_of<M>(font, ch) + (uint32_t)first);
        if (g < 0) continue;
        uint32_t tex;
        const uint32_t p = letter_at<M>(font, g, tex);
        if (!p) continue;
        uint32_t res = M::r32(tex + 0xA8);
        if (!res) continue;
        const float wide = (float)(int32_t)M::r32(p + 8) + wider;
        float step = wide * sx;
        if (in.draw) {
            if (now != res || !batch) batch = triangle_batch<M>(ctx, f, el, 1, 0, res, blend, df), res = M::r32(tex + 0xA8);
            now = res;
            const float left = at + in.x, top = fma1((float)(int32_t)M::r32(p + 0x14), sy, in.y);
            const float tall = (float)(int32_t)M::r32(p + 0xC) + higher;
            const float x0 = in.w * left, y0 = in.w * top, x1 = (step + left) * in.w, y1 = fma1(tall, sy, top) * in.w;
            const float tw = (float)(int32_t)M::r32(tex + 0x12C), th = (float)(int32_t)M::r32(tex + 0x130);
            const float u0 = (float)(int32_t)M::r32(p) / tw, u1 = wide / tw + u0;
            const float v0 = (float)(int32_t)M::r32(p + 4) / th, v1 = tall / th + v0;
            const uint32_t va = batch + 0xA0;
            const int32_t i0 = (int32_t)M::r32(batch + 0x170), room = (int32_t)M::r32(batch + 0x174);
            const uint32_t q = M::r32(batch + 0x160);
            int32_t i[4] = { i0, i0 + 1, i0 + 2, i0 + 3 };
            uint32_t to[4];
            if (i0 >= 0 && ((int32_t)((uint32_t)i0 + 4) <= room || (i0 == 0 && !q))) {
                const uint32_t base = (q ? q : va) + (uint32_t)i0 * 48;
                if (room < i0 + 4) M::w32(batch + 0x174, 4);
                M::w32(batch + 0x170, (uint32_t)i0 + 4);
                for (uint32_t j = 0; j < 4; j++) to[j] = base + j * 48;
                letter_corner<M>(to[0], x0, y0, zero, in.w, u0, v0, c, hit);
                letter_corner<M>(to[1], x1, y0, zero, in.w, u1, v0, c, hit);
                letter_corner<M>(to[2], x0, y1, zero, in.w, u0, v1, c, hit);
                letter_corner<M>(to[3], x1, y1, zero, in.w, u1, v1, c, hit);
            } else {
                letter_corner<M>(add_vertex<M>(ctx, f, va), x0, y0, zero, in.w, u0, v0, c, hit);
                i[1] = (int32_t)M::r32(batch + 0x170);
                letter_corner<M>(add_vertex<M>(ctx, f, va), x1, y0, zero, in.w, u1, v0, c, hit);
                i[2] = (int32_t)M::r32(batch + 0x170);
                letter_corner<M>(add_vertex<M>(ctx, f, va), x0, y1, zero, in.w, u0, v1, c, hit);
                i[3] = (int32_t)M::r32(batch + 0x170);
                letter_corner<M>(add_vertex<M>(ctx, f, va), x1, y1, zero, in.w, u1, v1, c, hit);
            }
            add_triangle<M>(ctx, f, batch, i[0], i[1], i[3], 0, M::r32(tex + 0xA8), blend, df);
            add_triangle<M>(ctx, f, batch, i[0], i[3], i[2], 0, M::r32(tex + 0xA8), blend, df);
        }
        const uint32_t next = M::r16(str + k * 2 + 2);
        if (next != 0 && next != 32 && next != 9) step = fma1(kern, sx, step);
        at += step;
    }
    return fctiwz(at);
}

// 001027C0: a colour's four bytes as floats (the first three through a table)
template <class M> inline canvas::Colour linear(uint32_t at)
{
    const uint32_t table = 0x019907D4;
    return { d3_rf<M>(table + 4 * M::r8(at + 1)), d3_rf<M>(table + 4 * M::r8(at + 2)), d3_rf<M>(table + 4 * M::r8(at + 3)),
             (float)M::r8(at) * d3_rf<M>(0x001027B8) };
}

// 00642168: a text drawn in lines, or only measured. How many lines; its size at `wide` and `high`.
template <class M> int32_t wrapped(ppu_context* ctx, uint32_t sp, uint32_t canvas, uint32_t draw, uint32_t wide, uint32_t high, uint32_t font,
                                   float sx, float sy, uint32_t str, uint32_t info)
{
    const uint32_t f = sp - 0x1C0;
    const float zero = d3_rf<M>(kZeroOne), right = d3_rf<M>(canvas + 0x48);
    if (right < zero || !(d3_rf<M>(canvas + 0x4C) >= zero) || !font) return 0;
    const float one = d3_rf<M>(kZeroOne + 4);
    Sizing z = { 0.0f, 0.0f, right - (d3_rf<M>(canvas + 0x40) + d3_rf<M>(canvas + 0x50)), 0.0f, sx, sy, font, 0.0f, 0.0f, 0.0f };
    Lines l = { 0, 0, 0 };
    wrap<M>(ctx, f, z, zero, str, l, 0, 0x7FFFFFFF);
    const float x = d3_rf<M>(canvas + 0x40) + d3_rf<M>(canvas + 0x50);
    float y = d3_rf<M>(canvas + 0x44) + d3_rf<M>(canvas + 0x54), widest = zero, height = zero;
    for (uint32_t k = 0; (int32_t)k < (int32_t)l.num; k++) {
        const uint32_t e = l.data + k * 20;
        Style s = { x, y, d3_rf<M>(canvas + 0x58), sx, sy, zero, zero, one, 0, 2, draw, info, linear<M>(canvas + 0x60) };
        const uint32_t el = M::r32(canvas + 0x70);
        const float w = (float)draw_string<M>(ctx, f, el, M::r32(e + 4) ? M::r32(e) : kEmptyText, font, s);
        widest = fsel((double)(widest - w), widest, w);
        const float h = highest_letter<M>(ctx, f, font);
        y = canvas::fma1(h, sy, y);
        height = canvas::fma1(font_code<M>(font, 0x130) == kFnHighest ? h : highest_letter<M>(ctx, f, font), sy, height);
    }
    M::w32(wide, (uint32_t)fctiwz(widest));
    M::w32(high, (uint32_t)fctiwz(height));
    for (uint32_t k = 0; (int32_t)k < (int32_t)l.num; k++) {
        const uint32_t e = l.data + k * 20, p = M::r32(e);
        M::w32(e + 8, 0);
        M::w32(e + 4, 0);
        if (p) {
            free_<M>(ctx, f, p);
            M::w32(e, 0);
        }
    }
    if (l.data) free_<M>(ctx, f, l.data);
    return (int32_t)l.num;
}

// 006424A4, UCanvas::WrappedStrLenf: a text's size in lines. The format is "%s".
template <class M> int32_t measure(ppu_context* ctx, uint32_t s, uint32_t canvas, uint32_t font, float sx, float sy, uint32_t wide, uint32_t high,
                                   uint32_t format, uint64_t text)
{
    const uint32_t f = s - 0x20E0, f2 = f - 0xB0, f3 = f2 - 0xE0;
    uint32_t str = (uint32_t)text;
    M::w32(s + 0x64, format);
    M::w64(s + 0x68, text);
    const uint32_t m = M::r32(0x0197FFA0);
    if (str && format && M::r32(format) == 0x00250073 && !M::r16(format + 4) && m && length<M>(str) < 4000) {
        // what the original does to make "%ls" of the format, its blocks of memory too; the text needs no copy
        uint32_t in = 0, tmp, out;
        realloc_<M>(ctx, f2, in, 6);
        M::move(in, format, 6);
        const auto block = [&] {
            ctx->gpr[1] = f3;
            ctx->gpr[3] = m;
            ctx->gpr[4] = 0;
            ctx->gpr[5] = 8;
            ctx->gpr[6] = 8;
            d3_icall<M>(ctx, M::r32(M::r32(M::r32(m) + 0xC)));
            return (uint32_t)ctx->gpr[3];
        };
        tmp = block();
        M::move(tmp, 0x015FE2EC, 8);               // "%ls"
        out = block();
        M::move(out, tmp, 8);
        if (tmp) {
            ctx->gpr[1] = f3;
            ctx->gpr[3] = m;
            ctx->gpr[4] = tmp;
            d3_icall<M>(ctx, M::r32(M::r32(M::r32(m) + 0x10)));
        }
        if (out) free_<M>(ctx, f2, out);
        if (in) free_<M>(ctx, f2, in);
    } else {
        ctx->gpr[1] = f;
        ctx->gpr[3] = f + 168;
        ctx->gpr[4] = 4096;
        ctx->gpr[5] = 4095;
        ctx->gpr[6] = s + 0x64;
        ctx->gpr[7] = s + 0x68;
        D3_CALL(M, ctx, 008AF27C);
        str = f + 168;
    }
    for (uint32_t i = 0; i < 5; i++) M::w64(f + 0x80 + i * 8, 0);
    return wrapped<M>(ctx, f, canvas, 0, wide, high, font, sx, sy, str, f + 0x80);
}

}  // namespace text
