// D3FN 004D5944 IterAllActors ret=r3 depth=2
// D3FN 004D601C IterDynamicActors ret=r3 depth=2
// AActor's script loops `foreach AllActors(class, variable, interface)` and `foreach DynamicActors(...)`: every actor of
// every level in order (DynamicActors: only those after the level's first dynamic one, and not those that cannot change).
//
// As in the original, the actor after the present one is chosen before the present one is looked at, and is kept while the
// script of the loop's body runs. Nothing else is: after a body the world, the levels and their lists are read again.
// About 600 actors of 58 classes, and one or two of them wanted. Most of the time went into waiting for memory: two lines of
// each actor. They are fetched early here, over the ends of the levels too. A class's line of parents is walked once
// between two bodies, not for every actor.
#include "cpu/decomp.h"

namespace {
enum : uint32_t {
    kNatives = 0x019BF2F0,       // { function descriptor, this adjust } by opcode
    kGProperty = 0x0197FFB4, kGPropAddr = 0x0197FFD4, kGPropObject = 0x0197FFD8, kRuntimeFlags = 0x019AD608,
    kGWorld = 0x0199B880,
    kShowHidden = 0x019BD6EC,    // when 0, levels with a word at 0x388 are left out
    kActorClass = 0x01999194, kInterfaceClass = 0x01990BE8,
    fNode = 0x10, fObject = 0x14, fCode = 0x18,
    wLevels = 0x44, wLevelsNum = 0x48, wPersistent = 0x50,
    lActors = 0x3C, lActorsNum = 0x40, lFirstDynamic = 0x164, lHidden = 0x388,
    oClass = 0x34, sSuper = 0x40, sScript = 0x4C, aFlags = 0xAC,
    cClassFlags = 0xBC, cInterfaces = 0x140, cInterfacesNum = 0x144,
    kDeleted = 0x08000000, kStatic = 0xC0000000,
    kAhead = 32,
};

template <class M> inline void fetch(uint32_t ea)
{
    if constexpr (!M::overlay) __builtin_prefetch(vm_base + ea);
}

// FFrame::Step
template <class M> inline void step(ppu_context* ctx, uint32_t fr, uint32_t out)
{
    const uint32_t code = M::r32(fr + fCode), obj = M::r32(fr + fObject);
    M::w32(fr + fCode, code + 1);
    const uint32_t entry = kNatives + M::r8(code) * 8;
    uint32_t d = M::r32(entry);
    const uint32_t self = obj + M::r32(entry + 4);
    if (d & 1) d = M::r32(M::r32(self) + d - 1);
    ctx->gpr[3] = self;
    ctx->gpr[4] = fr;
    ctx->gpr[5] = out;
    d3_icall<M>(ctx, M::r32(d));
}

// The classes met lately, only to fetch them early
uint32_t s_met[256];
inline void met(uint32_t cls) { s_met[(cls >> 4 ^ cls >> 12) & 255] = cls; }
template <class M> inline void fetch_met()
{
    if constexpr (!M::overlay)
        for (uint32_t c : s_met) fetch<M>(c + sSuper);
}

// Is an object of this class wanted? The answers are kept until the next body.
template <class M> struct ClassTest {
    ppu_context* ctx;
    uint32_t want, interface_class;
    uint32_t key[128];
    bool yes[128];
    void forget() { memset(key, 0, sizeof key); }
    bool look(uint32_t cls)
    {
        if (want) {
            uint32_t c = cls;
            while (c && c != want) {
                met(c);
                c = M::r32(c + sSuper);
            }
            if (!c) return false;
        }
        const uint32_t iface = interface_class;
        if (!iface) return true;
        if (!(M::r32(iface + cClassFlags) & 0x4000)) return false;
        uint32_t base = M::r32(kInterfaceClass);
        if (!base) {                                     // UInterface's class is made
            ctx->gpr[3] = 0x01584A9C;
            D3_CALL(M, ctx, 000720A0);
            M::w32(kInterfaceClass, (uint32_t)ctx->gpr[3]);
            D3_CALL(M, ctx, 000702B8);
            base = M::r32(kInterfaceClass);
        }
        if (iface == base) return false;
        for (uint32_t c = cls; c; c = M::r32(c + sSuper))
            for (int32_t i = 0; i < (int32_t)M::r32(c + cInterfacesNum); i++)
                for (uint32_t k = M::r32(M::r32(c + cInterfaces) + (uint32_t)i * 8); k; k = M::r32(k + sSuper))
                    if (k == iface) return true;
        return false;
    }
    inline bool operator()(uint32_t cls)
    {
        const uint32_t k = (cls >> 4 ^ cls >> 11) & 127;
        if (__builtin_expect(key[k] != cls || !cls, 0)) {
            const bool y = look(cls);
            key[k] = cls;
            yes[k] = y;
        }
        return yes[k];
    }
};

// Where the loop is: the level and the place in its list
template <class M, bool Dynamic> struct Walk {
    int32_t level_i, index;
    // the present level, read again after every body
    uint32_t world, levels, level, data;
    int32_t num;
    bool hidden, have_data;
    // what is fetched early: a place further on
    int32_t ahead_level, ahead_index, ahead_num;
    uint32_t ahead_data;

    static inline int32_t first(uint32_t world, uint32_t level)
    {
        if (Dynamic) return (int32_t)M::r32(level + lFirstDynamic);
        return M::r32(world + wPersistent) != level;
    }
    inline void enter(uint32_t l)
    {
        level = l;
        num = (int32_t)M::r32(l + lActorsNum);
        hidden = M::r32(l + lHidden) && !M::r32(kShowHidden);
        have_data = false;
    }
    void refresh()
    {
        world = M::r32(kGWorld);
        levels = M::r32(world + wLevels);
        enter(M::r32(levels + (uint32_t)level_i * 4));
        if constexpr (!M::overlay) {
            if (ahead_level < level_i || (ahead_level == level_i && ahead_index <= index)) {
                ahead_level = level_i;
                ahead_index = index + 1;
            }
            ahead_open();
        }
    }
    void ahead_open()
    {
        ahead_num = 0;
        if (ahead_level < (int32_t)M::r32(world + wLevelsNum)) {
            const uint32_t l = M::r32(levels + (uint32_t)ahead_level * 4);
            if (!l) return;
            ahead_num = (int32_t)M::r32(l + lActorsNum);
            ahead_data = M::r32(l + lActors);
        }
    }
    inline void ahead()
    {
        if constexpr (!M::overlay) {
            if (__builtin_expect(ahead_index >= ahead_num, 0)) {
                if (ahead_level >= (int32_t)M::r32(world + wLevelsNum)) return;
                ahead_level++;
                ahead_open();
                ahead_index = Dynamic && ahead_num ? (int32_t)M::r32(M::r32(levels + (uint32_t)ahead_level * 4) + lFirstDynamic) : 0;
                if (ahead_index < 0) ahead_index = 0;
                return;
            }
            const uint32_t a = M::r32(ahead_data + (uint32_t)ahead_index++ * 4);
            fetch<M>(a + oClass);
        }
    }
    void start()
    {
        world = M::r32(kGWorld);
        levels = M::r32(world + wLevels);
        const uint32_t l = M::r32(levels);
        level_i = 0;
        index = Dynamic ? (int32_t)(M::r32(l + lFirstDynamic) - 1) : -1;
        ahead_level = ahead_index = -1;
        if constexpr (!M::overlay) {
            const int32_t n = (int32_t)M::r32(world + wLevelsNum);
            for (int32_t i = 1; i < n; i++) {
                const uint32_t q = M::r32(levels + (uint32_t)i * 4);
                fetch<M>(q + lActors);
                fetch<M>(q + lHidden);
                if (Dynamic) fetch<M>(q + lFirstDynamic);
            }
            for (int32_t i = 1; i < n; i++) {
                const uint32_t q = M::r32(levels + (uint32_t)i * 4);
                if (q) fetch<M>(M::r32(q + lActors) + (Dynamic ? M::r32(q + lFirstDynamic) * 4 : 0));
            }
        }
        refresh();
        for (uint32_t i = 0; i < kAhead; i++) ahead();
    }
    // the next actor, or 0 at the end; Any: also one that DynamicActors leaves out
    template <bool Any> inline uint32_t advance()
    {
        ahead();
        for (;;) {
            if (__builtin_expect(hidden || ++index >= num, 0)) {
                if (!next_level()) return 0;
            }
            if (__builtin_expect(!have_data, 0)) {
                data = M::r32(level + lActors);
                have_data = true;
            }
            const uint32_t a = M::r32(data + (uint32_t)index * 4);
            if (!a) continue;
            if (Dynamic && !Any && (M::r32(a + aFlags) & kStatic) == kStatic) continue;
            return a;
        }
    }
    __attribute__((noinline)) bool next_level()
    {
        for (;;) {
            level_i++;
            if (level_i >= (int32_t)M::r32(world + wLevelsNum)) {
                return false;
            }
            enter(M::r32(levels + (uint32_t)level_i * 4));
            if (hidden) continue;
            index = first(world, level);
            if (num > index) return true;
            if (++index < num) return true;              // (not possible: only to be as the original)
        }
    }
};

template <class M, bool Dynamic> inline void iterate(ppu_context* ctx)
{
    const uint64_t sp = ctx->gpr[1];
    const uint32_t r1 = (uint32_t)sp - 0x150, fr = (uint32_t)ctx->gpr[4];
    ctx->gpr[1] = r1;
    ClassTest<M> test;
    Walk<M, Dynamic> w;

    // the arguments: the class, the variable, an interface
    M::w32(r1 + 0x70, 0);
    step<M>(ctx, fr, r1 + 0x70);
    M::w32(r1 + 0x74, 0);
    M::w32(kGPropAddr, 0);
    step<M>(ctx, fr, r1 + 0x74);
    if (const uint32_t o = M::r32(kGPropObject)) {
        ctx->gpr[3] = o;
        ctx->gpr[4] = M::r32(kGProperty);
        d3_icall<M>(ctx, M::r32(M::r32(M::r32(o) + 0xC4)));
    }
    uint32_t out = M::r32(kGPropAddr);
    if (!out) out = r1 + 0x74;
    M::w32(r1 + 0x78, 0);
    M::w32(kRuntimeFlags, M::r32(kRuntimeFlags) & ~2u);
    step<M>(ctx, fr, r1 + 0x78);
    uint32_t code = M::r32(fr + fCode) + 1;              // EX_EndFunctionParms
    M::w32(fr + fCode, code);
    uint32_t want = M::r32(r1 + 0x70);
    if (!want) {                                         // AActor's class, which is made when first wanted
        want = M::r32(kActorClass);
        if (!want) {
            ctx->gpr[3] = 0x01634960;
            D3_CALL(M, ctx, 00261C28);
            M::w32(kActorClass, (uint32_t)ctx->gpr[3]);
            D3_CALL(M, ctx, 00261B84);
            code = M::r32(fr + fCode);
            want = M::r32(kActorClass);
        }
        M::w32(r1 + 0x70, want);
    }
    test.ctx = ctx;
    test.want = want;
    test.interface_class = M::r32(r1 + 0x78);
    test.forget();
    const uint32_t skip = M::r16(code);

    // Only the class is read of most actors: whether one is deleted or static is asked of those of the right class. The
    // original asks first, and the check has only what the original read, so there it is done in that order; as it is
    // when asking the class could mean making UInterface's.
    const bool class_first = !M::overlay && (!test.interface_class || M::r32(kInterfaceClass));

    w.start();
    fetch_met<M>();
    uint32_t next = w.template advance<false>();
    code += 2;
    M::w32(fr + fCode, code);
    for (;;) {
        M::w32(out, 0);
        uint32_t found = 0;
        if (class_first) {
            bool chosen = true;                          // `next`, before the body, so it is not static
            while (next) {
                if (test(M::r32(next + oClass))) {
                    const uint32_t f = M::r32(next + aFlags);
                    if (!(f & kDeleted) && (!Dynamic || chosen || (f & kStatic) != kStatic)) {
                        found = next;
                        next = w.template advance<false>();
                        break;
                    }
                }
                chosen = false;
                next = w.template advance<true>();
            }
        } else {
            while (next && !found) {
                const uint32_t a = next;
                next = w.template advance<false>();
                if (!(M::r32(a + aFlags) & kDeleted) && test(M::r32(a + oClass))) found = a;
            }
        }
        if (found) M::w32(out, found);
        if (!found) {                                    // after the loop
            M::w32(fr + fCode, M::r32(M::r32(fr + fNode) + sScript) + skip + 1);
            ctx->gpr[3] = (uint64_t)M::r32(M::r32(fr + fNode) + sScript) + skip + 1;   // r3 as the original leaves it: that code place
            break;
        }
        uint32_t at, op;                                 // the body, to EX_IteratorNext or EX_IteratorPop
        for (;;) {
            at = M::r32(fr + fCode);
            op = M::r8(at);
            if (op == 0x31 || op == 0x30) break;
            step<M>(ctx, fr, r1 + 0x80);
        }
        M::w32(fr + fCode, op == 0x31 ? code : at + 1);
        if (op == 0x30) ctx->gpr[3] = op;              // r3 as the original leaves it: the EX_IteratorPop opcode it read
        if (op == 0x30) break;
        test.forget();
        if (next) w.refresh();
    }
    ctx->gpr[1] = sp;
}
}  // namespace

template <class M> void d3_IterAllActors(ppu_context* ctx) { iterate<M, false>(ctx); }
template <class M> void d3_IterDynamicActors(ppu_context* ctx) { iterate<M, true>(ctx); }

template void d3_IterAllActors<MemDirect>(ppu_context*);
template void d3_IterAllActors<MemOverlay>(ppu_context*);
template void d3_IterDynamicActors<MemDirect>(ppu_context*);
template void d3_IterDynamicActors<MemOverlay>(ppu_context*);
