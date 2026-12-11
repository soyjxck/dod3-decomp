// D3FN 005601A4 SkelProxyDraw ret=none unused=r3 depth=3
// FSkeletalMeshSceneProxy::DrawDynamicElements: every section of the level of detail, with 0055FC90 and the mesh object's
// small functions (005D0C84, 005D0F98, 011FE790) inside.
// r3 stays unused=: on the depth group return the original's is the owner loop's last word or index, which it does not keep.
#include "d3/skel_proxy.h"

template <class M> void d3_SkelProxyDraw(ppu_context* ctx)
{
    const uint64_t sp = ctx->gpr[1];
    const uint32_t self = (uint32_t)ctx->gpr[3], pdi = (uint32_t)ctx->gpr[4], view = (uint32_t)ctx->gpr[5], group = (uint32_t)ctx->gpr[6];
    uint32_t object = M::r32(self + 0x9C);
    if (!object) return;
    const uint64_t inner = sp - 0x110;
    ctx->gpr[1] = inner;
    uint32_t code = M::r32(M::r32(M::r32(object) + 0x38));
    int32_t lod;
    if (code == 0x011FE790) {
        const uint32_t dynamic = M::r32(object + 0x5C);
        lod = dynamic ? (int32_t)M::r32(dynamic + 0x1C) : 0;
    } else {
        ctx->gpr[3] = object;
        d3_icall<M>(ctx, code);
        lod = (int32_t)ctx->gpr[3];
    }
    ctx->gpr[1] = sp;

    /* the depth group: another one for a view of an owner */
    const uint32_t flags = M::r32(self + 0x74);
    uint32_t mine = flags >> 18 & 7;
    if (flags >> 22 & 1) {
        const uint32_t owners = M::r32(self + 0x78), end = owners + M::r32(self + 0x7C) * 4;
        const uint32_t viewer = M::r32(view + 0x14);
        for (uint32_t p = owners; p < end; p += 4)
            if (M::r32(p) == viewer) {
                if ((int32_t)(p - owners) / 4 != -1) mine = flags >> 15 & 7;
                break;
            }
    }
    if (mine != group) return;
    if ((M::r32(M::r32(view) + 0x18) | 1) & M::r32(0x01A1E310)) return;
    if ((int32_t)M::r32(self + 0xB8) <= 0) return;
    const uint32_t lod_model = M::r32(M::r32(M::r32(self + 0x98) + 0xF8) + (uint32_t)lod * 4);
    object = M::r32(self + 0x9C);
    const uint32_t infos = M::r32(self + 0xB4) + (uint32_t)lod * 24, object_lod = M::r32(object + 4) + (uint32_t)lod * 24;

    /* bones may have an index buffer of their own, with other sections */
    uint32_t other = 0, sections = lod_model, chunks = lod_model + 12, which = 0;
    if (M::r32(object_lod + 0x14) && M::r32(object_lod + 0xC) == 1) {
        which = M::r32(object_lod + 0x10);
        if ((int32_t)which >= 0 && (int32_t)which < (int32_t)M::r32(lod_model + 0xD8)) {
            const uint32_t x = M::r32(lod_model + 0xD4) + which * 156;
            if ((int32_t)M::r32(x + 0x6C) > 0) other = x, sections = x + 104, chunks = x + 116;
        }
    }
    for (int32_t i = 0; i < (int32_t)M::r32(sections + 4); i++) {
        const uint32_t at = (uint32_t)i * 4;
        int32_t s = i;
        if (other) s = (int32_t)M::r32(M::r32(M::r32(infos + 0xC) + which * 12) + at);
        if (s < 0 || s >= (int32_t)M::r32(infos + 4)) return;
        const uint32_t section = M::r32(sections) + (uint32_t)i * 16;
        const uint32_t chunk = M::r32(chunks) + (uint32_t)M::r16(section + 2) * 52;
        const uint32_t info = M::r32(infos) + (uint32_t)s * 16;
        int32_t axis = i;
        if (other) {
            const uint32_t x = M::r32(lod_model + 0xD4) + which * 156;
            if (M::r32(x + 0x94)) axis = (int32_t)M::r32(M::r32(x + 0x90) + at);
        }
        code = M::r32(M::r32(M::r32(object) + 0x5C));
        uint32_t axes;
        const uint32_t dynamic = code == 0x005D0F98 ? M::r32(object + 0x5C) : 0;
        if (dynamic && axis >= 0 && axis < (int32_t)M::r32(dynamic + 0x14)) axes = M::r32(dynamic + 0x10) + (uint32_t)axis * 24;
        else {
            ctx->gpr[1] = inner;
            ctx->gpr[3] = object;
            ctx->gpr[4] = (uint64_t)(int64_t)axis;
            d3_icall<M>(ctx, code);
            ctx->gpr[1] = sp;
            axes = (uint32_t)ctx->gpr[3];
        }
        if (d3_skel_hidden<M>(M::r32(self + 0x9C), (uint32_t)lod, info)) continue;
        if (M::r8(section + 0xC) == 5) {
            ctx->gpr[1] = inner;
            M::w64((uint32_t)inner + 0x70, info);
            M::w64((uint32_t)inner + 0x78, axes);
            ctx->gpr[3] = self;
            ctx->gpr[4] = pdi;
            ctx->gpr[5] = view;
            ctx->gpr[6] = group;
            ctx->gpr[7] = lod_model;
            ctx->gpr[8] = (uint64_t)(int64_t)lod;
            ctx->gpr[9] = section;
            ctx->gpr[10] = chunk;
            D3_CALL(M, ctx, 0055FC90);
        } else
            d3_skel_draw_section<M>(ctx, self, pdi, view, group, lod_model, (uint64_t)(int64_t)lod, section, chunk, info, inner);
        ctx->gpr[1] = sp;
    }
}
template void d3_SkelProxyDraw<MemDirect>(ppu_context*);
template void d3_SkelProxyDraw<MemOverlay>(ppu_context*);
