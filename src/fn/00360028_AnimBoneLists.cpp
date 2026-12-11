// D3FN 00360028 AnimBoneLists ret=f1 unused=r3,v2 depth=3
// UAnimNodeSequence::GetAnimationPose: which bones of the animation have keys, and the reference pose for the others; then
// the keys in one go (00167DA4). Animations that are not read in lists (a switch of the component, or no keys) go to the
// lifted body.
// f1 is the original's on every path: as it came in, or what the last call (00167DA4, 005505B8, the root's motion) left.
#include "d3/v4.h"
D3_LIFTED_DECL(00360028);

namespace {
constexpr uint32_t kZero = 0x01A18B90, kIdentity = 0x01A0C4B0, kOrigin = 0x01A0C494, kOnes = 0x015FBED0, kMaskW = 0x01A57110;
constexpr uint32_t kTurns = 0x01A19B70, kMoves = 0x01A1A378;    // the two lists: 256 pairs (bone, track), then the number
constexpr uint32_t kTurnsOnce = 0x01A19B60, kMovesOnce = 0x01A19B68;

// x y z of a place that need not be aligned to 16
template <class M> inline V4 place(uint32_t ea)
{
    uint64_t a;
    uint32_t b;
    M::rd(ea, &a, 8);
    M::rd(ea + 8, &b, 4);
    const V4b v = (V4b)(V4u){(uint32_t)a, (uint32_t)(a >> 32), b, 0};
    return (V4)v4_swap(v);
}
}  // namespace

template <class M> void d3_AnimBoneLists(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3], seq = (uint32_t)ctx->gpr[4], track_set = (uint32_t)ctx->gpr[5], atoms_array = (uint32_t)ctx->gpr[6];
    const uint32_t desired = (uint32_t)ctx->gpr[7], root_out = (uint32_t)ctx->gpr[8];
    const uint64_t found_out = ctx->gpr[9], curves = ctx->gpr[10], sp = ctx->gpr[1];
    const uint32_t component = M::r32(self + 0x3C);
    const uint32_t which = seq ? M::r32(track_set) : 0xFFFFFFFFu;
    const int32_t n = (int32_t)M::r32(desired + 4);
    if (which != 0xFFFFFFFFu && ((M::r32(component + 0x3A8) >> 3 & 1) || n <= 0 || (int32_t)M::r32(seq + 0xBC) <= 0)) {
        D3_LIFTED(M, ctx, 00360028);
        return;
    }
    const V4 zero = v4_ld<M>(kZero);
    v4_st<M>(root_out, zero);
    v4_st<M>(root_out + 16, zero);
    M::w32((uint32_t)found_out, 0);
    const uint32_t mesh = M::r32(component + 0x1E4);

    uint32_t ref = 0;
    V4 ones = {}, idq = {};
    V4u w = {};
    // what the reference pose needs, read when it is needed first
    const auto ref_ready = [&] {
        if (ref) return;
        ref = M::r32(mesh + 0xAC);
        ones = v4_ld<M>(kOnes);
        w = (V4u)v4_ld<M>(kMaskW);
    };
    const auto ref_place = [&](uint32_t bone) { return v4_sel(place<M>(ref + bone * 80 + 32), ones, w); };

    if (which == 0xFFFFFFFFu) {                             // no animation: the reference pose
        if (n <= 0) return;
        const uint32_t bones = M::r32(desired), atoms = M::r32(atoms_array);
        ref_ready();
        for (int32_t i = 0; i < n; i++) {
            const uint32_t bone = M::r8(bones + (uint32_t)i), to = atoms + bone * 32;
            v4_st<M>(to, v4_ld<M>(ref + bone * 80 + 16));
            v4_st<M>(to + 16, ref_place(bone));
        }
        return;
    }

    const uint32_t set = M::r32(seq + 0x28);
    const uint32_t tracks_array = M::r32(set + 0x94) + which * 12;
    const uint32_t flags = M::r32(self + 0xC0);
    const uint8_t retarget = M::r8(component + 0x59D);
    const bool only_turns = retarget ? retarget == 1 : M::r32(set + 0x3C) >> 31 != 0;
    const bool root_motion = M::r8(self + 0x100) || M::r8(self + 0x101) || M::r8(self + 0x102) || M::r8(self + 0x103) || M::r8(self + 0x104) || M::r8(self + 0x105);
    const uint32_t looped = flags >> 30 & 1 && !(M::r32(seq + 0x74) >> 31) ? 1 : 0;
    const int32_t count = n < 256 ? n : 256;

    if (!M::r8(kTurnsOnce)) M::w8(kTurnsOnce, 1);
    if (!M::r8(kMovesOnce)) M::w8(kMovesOnce, 1);
    uint32_t turns = 0, moves = 0;
    bool any = false;
    M::w32(kTurns + 0x800, 0);
    M::w32(kMoves + 0x800, 0);

    const uint32_t frame = (uint32_t)sp - 0x130;
    uint32_t bones = M::r32(desired), atoms = M::r32(atoms_array), tracks = M::r32(tracks_array);
    uint32_t no_move = 0, no_turn_only = 0;                 // the set's byte arrays by track: +E8, +DC
    bool additive = M::r32(seq + 0x74) >> 30 & 1;
    bool identity_ready = false;
    for (int32_t i = 0; i < count; i++) {
        const uint32_t bone = M::r8(bones + (uint32_t)i), track = M::r32(tracks + bone * 4), to = atoms + bone * 32;
        if (track == 0xFFFFFFFFu) {
            if (additive) {
                v4_st<M>(to, zero);
                v4_st<M>(to + 16, zero);
            } else {
                ref_ready();
                v4_st<M>(to, v4_ld<M>(ref + bone * 80 + 16));
                v4_st<M>(to + 16, ref_place(bone));
            }
            continue;
        }
        if (bone) {
            any = true;
            M::w64(kTurns + turns * 8, (uint64_t)bone << 32 | track);
            turns++;
            bool from_ref = false;
            if (!additive) {
                if (only_turns) {
                    if (!no_turn_only) no_turn_only = M::r32(set + 0xDC);
                    from_ref = M::r8(no_turn_only + track) == 0;
                }
                if (!from_ref) {
                    if (!no_move) no_move = M::r32(set + 0xE8);
                    from_ref = M::r8(no_move + track) != 0;
                }
            }
            if (from_ref) {
                if (!identity_ready) {
                    idq = v4_ld<M>(kIdentity);
                    identity_ready = true;
                }
                ref_ready();
                v4_st<M>(to, idq);
                v4_st<M>(to + 16, ref_place(bone));
            } else {
                v4_st<M>(to, zero);
                v4_st<M>(to + 16, zero);
                M::w64(kMoves + moves * 8, (uint64_t)bone << 32 | track);
                moves++;
            }
            continue;
        }

        // the root: its own key, the curves, the root's motion
        M::w32(kTurns + 0x800, turns);
        M::w32(kMoves + 0x800, moves);
        ctx->gpr[1] = sp - 0x130;
        M::w32(frame + 0x70, track);
        ctx->fpr[1] = d3_rf<M>(self + 0xC4);
        ctx->gpr[3] = atoms;
        ctx->gpr[4] = seq;
        ctx->gpr[5] = (uint64_t)(int64_t)(int32_t)track;
        ctx->gpr[7] = looped && !root_motion;
        D3_CALL(M, ctx, 00167D60);
        ctx->fpr[1] = d3_rf<M>(self + 0xC4);
        ctx->gpr[3] = seq;
        ctx->gpr[5] = M::r32(self + 0xC0) >> 30 & 1;
        ctx->gpr[6] = curves;
        D3_CALL(M, ctx, 005505B8);
        if (root_motion) {
            ctx->gpr[3] = self;
            ctx->gpr[4] = seq;
            ctx->gpr[5] = frame + 0x70;
            ctx->gpr[6] = atoms;
            ctx->gpr[7] = root_out;
            ctx->gpr[8] = found_out;
            d3_icall<M>(ctx, M::r32(M::r32(M::r32(self) + 0x1E4)));
        }
        ctx->gpr[1] = sp;
        if (M::r32(self + 0xC0) >> 27 & 1) v4_st<M>(atoms, v4_ld<M>(kIdentity));
        if (M::r32(self + 0xC0) >> 26 & 1) v4_st<M>(atoms + 16, v4_sel(place<M>(kOrigin), v4_ld<M>(atoms + 16), (V4u)v4_ld<M>(kMaskW)));
        // (the calls may have changed what was read before them)
        turns = M::r32(kTurns + 0x800);
        moves = M::r32(kMoves + 0x800);
        bones = M::r32(desired), atoms = M::r32(atoms_array), tracks = M::r32(tracks_array);
        additive = M::r32(seq + 0x74) >> 30 & 1;
        ref = no_move = no_turn_only = 0;
    }
    M::w32(kTurns + 0x800, turns);
    M::w32(kMoves + 0x800, moves);
    if (!any) return;
    ctx->gpr[1] = sp - 0x130;
    ctx->gpr[3] = atoms_array;
    ctx->gpr[4] = kTurns;
    ctx->gpr[5] = kMoves;
    ctx->gpr[6] = seq;
    ctx->gpr[8] = looped;
    ctx->fpr[1] = d3_rf<M>(self + 0xC4);
    D3_CALL(M, ctx, 00167DA4);
    ctx->gpr[1] = sp;
}
template void d3_AnimBoneLists<MemDirect>(ppu_context*);
template void d3_AnimBoneLists<MemOverlay>(ppu_context*);
