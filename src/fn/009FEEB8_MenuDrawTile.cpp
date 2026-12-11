// D3FN 009FEEB8 menu_draw_tile ret=none unused=r3 depth=6
// USqex03Menu's drawing of one tile (slot 134): scale it for the screen (slots 124 and 128, which look up the HUD's scale),
// set the canvas' place and colour, and draw a material or a texture, turned about a point. Everything below it is in
// d3/canvas.h: the turning matrix, its checksum, the batch, four vertices, two triangles.
//
// The tile comes by value: 17 words, 12 in r5 to r10, the rest on the stack: +00 x y, +08 scale x y, +10 colour (r g b a
// bytes), +14 angle, +18 turning point, +20 place in the texture, +28 size, +30 texture number, +34 mode, +40 flags (top
// bit: a material). Then on the stack: the canvas, and three words for slot 128.
#include "d3/canvas.h"
// r3: on a drawn tile the original leaves the r3 of 0063ECB0/0063E410/0063DEB8's deep callees (005FA510, 0063DE2C, ...),
// which d3/canvas.h never computes; not reachable natively (Mac's liveness pass to prove unused)

namespace {

enum : uint32_t {
    kEngine = 0x0199B880, kInfoClass = 0x019A7218, kHudClass = 0x019A73E4,
    kScale = 0x009FE0F0, kPlace = 0x009FE528,
    kConst = 0x009FEEA8,      // 0, 1, 0.5, 1/255
};

// the menu's array of textures +40, of materials +4C (count +50)

template <class M> inline bool is_a(uint32_t object, uint32_t cls)
{
    for (uint32_t c = M::r32(object + 0x34); c; c = M::r32(c + 0x40))
        if (c == cls) return true;
    return false;
}

// The HUD whose scale applies, or 0 when slots 124 and 128 would do anything more than read it.
template <class M> inline uint32_t hud()
{
    const uint32_t engine = M::r32(kEngine);
    if (!engine) return 0;
    const uint32_t world = M::r32(M::r32(M::r32(engine + 0x50) + 0x3C));
    if (!world) return 0;
    const uint32_t info = M::r32(world + 0x434);
    if (!info) return 0;
    const uint32_t info_class = M::r32(kInfoClass);
    if (!info_class || !is_a<M>(info, info_class)) return 0;
    const uint32_t pawn = M::r32(info + 0x410);
    if (!pawn) return 0;
    const uint32_t h = M::r32(pawn + 0x3AC);
    if (!h) return 0;
    const uint32_t hud_class = M::r32(kHudClass);
    if (!hud_class || !is_a<M>(h, hud_class)) return 0;
    const float least = d3_rf<M>(0x009FE0D8);
    const float a = d3_rf<M>(h + 0x760);
    if (a < least || a == least) return 0;
    return d3_rf<M>(h + 0x764) > least ? h : 0;
}

inline float as_float(uint32_t v) { float f; memcpy(&f, &v, 4); return f; }
inline uint32_t as_word(float f) { uint32_t v; memcpy(&v, &f, 4); return v; }
inline uint32_t to_int(float f)
{
    if (f != f) return 0x80000000u;
    if (f >= 2147483648.0f) return 0x7FFFFFFFu;
    if (f < -2147483648.0f) return 0x80000000u;
    return (uint32_t)(int32_t)f;
}

}  // namespace

template <class M> void d3_menu_draw_tile(ppu_context* ctx)
{
    const uint64_t r1 = ctx->gpr[1];
    const uint32_t s = (uint32_t)r1, f = s - 0x120, menu = (uint32_t)ctx->gpr[3];
    const uint32_t cv = M::r32(s + 0x8C);
    if (!cv) return;
    uint32_t w[17];
    w[12] = M::r32(s + 0x70);
    const int32_t index = (int32_t)w[12];
    if (index < 0) return;
    for (int i = 0; i < 6; i++) {
        w[2 * i] = (uint32_t)(ctx->gpr[5 + i] >> 32);
        w[2 * i + 1] = (uint32_t)ctx->gpr[5 + i];
    }
    for (int i = 13; i < 17; i++) w[i] = M::r32(s + 0x40 + 4 * (uint32_t)i);
    const uint32_t how = M::r32(s + 0x94), keep_place = M::r32(s + 0x9C), keep_scale = M::r32(s + 0xA4), angle = to_int(as_float(w[5]));

    const uint32_t vt = M::r32(menu), scale_code = M::r32(M::r32(vt + 0x124));
    uint32_t place_code = 0, h = 0;
    if (scale_code == kScale) {
        h = hud<M>();
        if (h) place_code = M::r32(M::r32(vt + 0x128));
    }
    if (h && place_code == kPlace) {
        const float zoom = d3_rf<M>(h + 0x760);
        float k = d3_rf<M>(0x0099BEF8), x = as_float(w[0]), y = as_float(w[1]);
        if (keep_place) k = zoom;
        if (how & 0x800) {
            x = canvas::nmsub1(as_float(w[6]), k, x);
            y = canvas::nmsub1(as_float(w[7]), k, y);
        } else {
            const float dx = as_float(w[6]) * as_float(w[2]), dy = as_float(w[7]) * as_float(w[3]);
            if (how & 0x1000) {
                x = canvas::fma1(dx, k, x);
                y = canvas::fma1(dy, k, y);
            } else {
                x = canvas::nmsub1(dx, k, x);
                y = canvas::nmsub1(dy, k, y);
            }
        }
        if (!keep_scale) {
            w[2] = as_word(as_float(w[2]) * zoom);
            w[3] = as_word(as_float(w[3]) * zoom);
        }
        if (!keep_place) {
            x = x * zoom;
            y = y * zoom;
        }
        w[0] = as_word(x);
        w[1] = as_word(y);
    } else {
        for (uint32_t i = 0; i < 12; i++) M::w32(s + 0x40 + 4 * i, w[i]);
        ctx->gpr[1] = r1 - 0x120;
        ctx->gpr[3] = menu;
        d3_icall<M>(ctx, scale_code);
        const uint32_t code = M::r32(M::r32(M::r32(menu) + 0x128));
        for (uint32_t i = 0; i < 17; i++) M::w32(f + 0x40 + 4 * i, w[i]);
        M::w64(f + 0x88, (uint64_t)(int64_t)(int32_t)how);
        M::w64(f + 0x90, keep_place);
        M::w64(f + 0x98, keep_scale);
        ctx->gpr[1] = r1 - 0x120;
        ctx->gpr[3] = s + 0x40;
        ctx->gpr[4] = menu;
        for (int i = 0; i < 6; i++) ctx->gpr[5 + i] = (uint64_t)w[2 * i] << 32 | w[2 * i + 1];
        d3_icall<M>(ctx, code);
        for (uint32_t i = 0; i < 17; i++) w[i] = M::r32(s + 0x40 + 4 * i);
    }
    const float x = as_float(w[0]), y = as_float(w[1]), zero = d3_rf<M>(kConst);
    M::w32(cv + 0x50, w[0]);
    M::w32(cv + 0x54, w[1]);
    const float z0 = d3_rf<M>(0x0041EE60), z1 = d3_rf<M>(0x0041EE64);
    d3_wf<M>(cv + 0x58, (double)z0 - (double)zero >= 0.0 ? z1 : zero);
    const uint32_t number = w[12], mode = w[13];
    const float sx = as_float(w[10]), sy = as_float(w[11]);
    if (w[16] >> 31) {
        if ((int32_t)number >= (int32_t)M::r32(menu + 0x50)) goto out;
        const float one = d3_rf<M>(kConst + 4), half = d3_rf<M>(kConst + 8);
        const uint32_t mat = M::r32(M::r32(menu + 0x4C) + number * 4);
        canvas::turned_material_tile<M>(ctx, f, cv, mat, 0, angle, 0, sx * as_float(w[2]), sy * as_float(w[3]), zero, zero, one, one, half, half);
    } else if (mode == 0) {
        const float ax = as_float(w[6]) / sx, ay = as_float(w[7]) / sy;
        M::w32(cv + 0x60, w[4] >> 8 | w[4] << 24);          // a r g b
        const uint32_t tex = M::r32(M::r32(menu + 0x40) + number * 4);
        canvas::turned_tile<M>(ctx, f, cv, tex, 0, angle, 0, sx * as_float(w[2]), sy * as_float(w[3]), as_float(w[8]), as_float(w[9]), sx, sy, ax, ay);
    } else if (mode == 1) {
        M::w32(cv + 0x60, 0xFFFFFFFFu);
        const float k = d3_rf<M>(kConst + 12), one = d3_rf<M>(kConst + 4);
        const canvas::Colour c = { (float)(w[4] >> 24) * k, (float)(w[4] >> 16 & 255) * k, (float)(w[4] >> 8 & 255) * k, (float)(w[4] & 255) * k };
        const uint32_t tex = M::r32(M::r32(menu + 0x40) + number * 4);
        canvas::texture_tile<M>(ctx, f, cv, tex, x, y, one, sx * as_float(w[2]), sy * as_float(w[3]), as_float(w[8]), as_float(w[9]), sx, sy, &c, 0, 3);
    }
out:
    ctx->gpr[1] = r1;
}
template void d3_menu_draw_tile<MemDirect>(ppu_context*);
template void d3_menu_draw_tile<MemOverlay>(ppu_context*);
