// The UnrealScript interpreter: the opcodes, the function call and the two loops, in one piece.
//
// An opcode calls the next one directly (step), not through the table and the guest's calling convention. The place in
// the bytecode (FFrame::Code) goes from call to call in a register; it is written to the frame before anything outside
// this file is called (a native function, a property's virtual) and read again after it. A value of four bytes that only
// the caller wants comes back in a register too (ToWord), and goes through the guest's stack only for outside calls.
//
// The guest's r1 is the same at every call as in the original: the addresses of parameters are kept in globals.
//
// GNatives (0x019BF2F0) is filled once, when the program starts (0x000899D0). Each opcode below looks whether its place
// there still holds the function it stands for; if not, and for every other opcode, the call goes through the table.
//
// Class objects of UBoolProperty, UArrayProperty and UInterface are taken as made: they are when the first script runs.
// A float is copied as it is; the lifted code makes a signalling NaN quiet on the way.
#pragma once
#include "cpu/decomp.h"
#include "d3/locked_malloc.h"
#include <stdio.h>
#include <stdlib.h>
#include <thread>

#ifdef DOD3_SCRIPT_POST_DEC
#include <atomic>
extern std::atomic<uint32_t> dod3_gc_epoch;
extern bool dod3_keep_post_dec(uint32_t property);
#endif

namespace d3vm {

enum : uint32_t {
    kNatives = 0x019BF2F0,       // { function descriptor, this adjust } by opcode
    kCasts = 0x019C72F4,         // the same, for the primitive casts
    kGProperty = 0x0197FFB4,     // the last variable evaluated: the property,
    kGPropAddr = 0x0197FFD4,     //   its address,
    kGPropObject = 0x0197FFD8,   //   the object it is in, or 0
    kRuntimeFlags = 0x019AD608,  // GRuntimeUCFlags: 1 array length set, 2 optional parameter left out, 4 no bounds check
    kGMalloc = 0x0197FFA0,
    kGError = 0x0197FF84,
    kGWorld = 0x0199B880,
    kNameTable = 0x019C81E8,     // FName::Names, its data
    kBoolClass = 0x01990C34,     // UBoolProperty's class
    kArrayClass = 0x01990C54,    // UArrayProperty's class
    kInterfaceClass = 0x01990BE8,
    kDebugger = 0x01980268,
    kEmptyString = 0x01584588,
    kUninitialized = 0x016349A4, // "<uninitialized>"
    kDummyVar = 0x01A0F8C8,
    kEventDepth = 0x01990D0C,    // how deep ProcessEvent is

    // FFrame
    fVtable = 0, fNode = 0x10, fObject = 0x14, fCode = 0x18, fLocals = 0x1C, fPrevious = 0x20, fOutParms = 0x24,
    // UObject
    oFlags = 8, oStateFrame = 0x14, oIndex = 0x20, oOuter = 0x28, oName = 0x2C, oClass = 0x34, oArchetype = 0x38,
    // UStruct
    sNext = 0x3C, sSuper = 0x40, sChildren = 0x44, sSize = 0x48, sScript = 0x4C, sAlign = 0x58, sConstructorLink = 0x64,
    sDefaults = 0x84, sDefaultsNum = 0x88,
    // UFunction
    uFlags = 0x74, uNative = 0x78, uParmsSize = 0x7E, uReturnOffset = 0x80, uFirstStruct = 0x84, uFunc = 0x88, uFuncAdjust = 0x8C,
    // UState
    tElements = 0x80, tInlineHash = 0xB0, tHash = 0xB4, tHashSize = 0xB8,
    // UClass
    cClassFlags = 0xBC, cCastFlags = 0xC0, cInterfaces = 0x140, cInterfacesNum = 0x144,
    // UProperty
    pDim = 0x40, pElementSize = 0x44, pFlags = 0x4C /* the low word */, pOffset = 0x54, pNextLink = 0x5C, pMask = 0x64, pStruct = 0x64,
    // property flags
    CPF_Const = 2, CPF_Optional = 0x10, CPF_Net = 0x20, CPF_Parm = 0x80, CPF_Out = 0x100, CPF_Return = 0x400, CPF_NeedCtor = 0x00400000,
    // vtable slots
    vIsPendingKill = 0x30, vNotify = 0xC4, vRemote = 0x10C, vCopyOne = 0x158, vCopy = 0x15C, vHasValue = 0x160, vDestroy = 0x168,
    // vtables of properties
    kVtByte = 0x01636860, kVtInt = 0x01636A00, kVtFloat = 0x01636D40, kVtObject = 0x01636EE0, kVtClass = 0x01637220, kVtName = 0x01637560,
    kVtStruct = 0x01637BE0, kVtStr = 0x01637700,
    // functions reached through vtables
    kFnNothing = 0x00018EF0, kFnFalse = 0x000C4800, kFnTrue = 0x00049D20, kFnActorRemote = 0x004DBE2C, kFnActorNotify = 0x002DF2A4,
    kFnObjectPendingKill = 0x00EF9200, kFnActorPendingKill = 0x00F5FD34, kFnProcessInternal = 0x000D2E80,
    kFnStrCopy = 0x001208AC, kFnStrCopyOne = 0x0012F1AC, kFnStrDestroy = 0x0012F3C4,
};

// ---- calls to the outside ----
template <class M> inline void call_code(ppu_context* ctx, uint32_t sp, uint32_t code)
{
    ctx->gpr[1] = sp;
    d3_icall<M>(ctx, code);
}
template <class M> inline uint32_t slot_code(uint32_t obj, uint32_t slot) { return M::r32(M::r32(M::r32(obj) + slot)); }

// ---- where a result goes ----
struct ToMem {                     // to the guest's memory; 0: not wanted
    static constexpr bool word = false;
    uint32_t ea;
    bool wanted() const { return ea != 0; }
    template <class M> void w32(uint32_t v) { M::w32(ea, v); }
    template <class M> void w8(uint8_t v) { M::w8(ea, v); }
    template <class M> void stvewx(uint32_t v) { M::w32(ea & ~3u, v); }
    template <class M> void spill() {}
    template <class M> void reload() {}
};
struct ToWord {                    // the first four bytes, in a register; the buffer in the guest's frame is used only for outside calls
    static constexpr bool word = true;
    uint32_t v, ea;
    bool wanted() const { return true; }
    template <class M> void w32(uint32_t x) { v = x; }
    template <class M> void w8(uint8_t x) { v = (v & 0x00FFFFFFu) | (uint32_t)x << 24; }
    template <class M> void stvewx(uint32_t x) { v = x; }
    template <class M> void spill() { M::w32(ea, v); }
    template <class M> void reload() { v = M::r32(ea); }
};

template <class M, class S> uint32_t step(ppu_context* ctx, uint32_t sp, uint32_t obj, uint32_t fr, uint32_t code, S& out);
struct Kept;
template <class M> uint32_t call_function(ppu_context* ctx, uint32_t sp, uint32_t obj, uint32_t fr, uint32_t code, uint32_t out, uint32_t func, const Kept* k = nullptr);
struct Known { bool yes; uint32_t flags, name; int remote; };          // what is known of a function already
template <class M> void process_internal(ppu_context* ctx, uint32_t sp, uint32_t obj, uint32_t nf, uint32_t out, Known known = { false, 0, 0, 0 });

// GMalloc's Realloc (slot C) and Free (slot 10)
template <class M> __attribute__((noinline)) uint32_t guest_realloc(ppu_context* ctx, uint32_t sp, uint32_t p, uint32_t n)
{
    ctx->gpr[1] = sp;
    if (__builtin_expect(!M::r32(kGMalloc), 0)) D3_CALL(M, ctx, 008EBD40);
    const uint32_t m = M::r32(kGMalloc), f = slot_code<M>(m, 0xC);
    if (__builtin_expect(f == d3mem::kReallocCode, 1)) {
        d3mem::locked_realloc<M>(ctx, m, p, n, 8);
        return (uint32_t)ctx->gpr[3];
    }
    ctx->gpr[3] = m;
    ctx->gpr[4] = p;
    ctx->gpr[5] = n;
    ctx->gpr[6] = 8;
    call_code<M>(ctx, sp, f);
    return (uint32_t)ctx->gpr[3];
}
template <class M> __attribute__((noinline)) void guest_free(ppu_context* ctx, uint32_t sp, uint32_t p)
{
    ctx->gpr[1] = sp;
    if (__builtin_expect(!M::r32(kGMalloc), 0)) D3_CALL(M, ctx, 008EBD40);
    const uint32_t m = M::r32(kGMalloc), f = slot_code<M>(m, 0x10);
    if (__builtin_expect(f == d3mem::kFreeCode, 1)) {
        d3mem::locked_free<M>(ctx, m, p);
        return;
    }
    ctx->gpr[3] = m;
    ctx->gpr[4] = p;
    call_code<M>(ctx, sp, f);
}

// ---- strings ----
// FString::operator=, `n` characters (the end's 0 counted) at `s`
template <class M> inline void set_string(ppu_context* ctx, uint32_t sp, uint32_t dst, uint32_t n, uint32_t s)
{
    const uint32_t had = M::r32(dst);
    M::w32(dst + 8, n);
    M::w32(dst + 4, n);
    if (!(had | n)) return;
    const uint32_t p = guest_realloc<M>(ctx, sp, had, n * 2);
    M::w32(dst, p);
    if (n) M::move(p, s, n * 2);
}
template <class M> inline void copy_string(ppu_context* ctx, uint32_t sp, uint32_t dst, uint32_t src)
{
    if (dst == src) return;
    const uint32_t n = M::r32(src + 4);
    const uint32_t had = M::r32(dst);
    M::w32(dst + 8, n);
    M::w32(dst + 4, n);
    if (!(had | n)) return;
    const uint32_t p = guest_realloc<M>(ctx, sp, had, n * 2);
    M::w32(dst, p);
    if (n) M::move(p, M::r32(src + 4) ? M::r32(src) : (uint32_t)kEmptyString, n * 2);
}
// 0012F3C4: UStrProperty::DestroyValue
template <class M> __attribute__((noinline)) void destroy_strings(ppu_context* ctx, uint32_t sp, uint32_t prop, uint32_t at)
{
    const uint32_t f = sp - 0xA0;
    for (int32_t i = 0; i < (int32_t)M::r32(prop + pDim); i++) {
        const uint32_t s = at + (uint32_t)i * M::r32(prop + pElementSize), p = M::r32(s);
        M::w32(s + 8, 0);
        M::w32(s + 4, 0);
        if (!p) continue;
        guest_free<M>(ctx, f, p);
        M::w32(s, 0);
    }
}

// ---- properties ----
template <class M> inline void move_small(uint32_t d, uint32_t s, uint32_t n)
{
    if (n == 12) {
        uint8_t b[12];
        M::rd(s, b, 12);
        M::wr(d, b, 12);
    } else if (n == 4) {
        M::w32(d, M::r32(s));
    } else {
        M::move(d, s, n);
    }
}

// UProperty::CopyCompleteValue(dest, src, 0, 0, 0)
template <class M, class S> inline void copy_value(ppu_context* ctx, uint32_t sp, uint32_t prop, S& out, uint32_t src)
{
    const uint32_t vt = M::r32(prop);
    switch (vt) {
    case kVtInt:
    case kVtFloat: {
        const uint32_t dim = M::r32(prop + pDim);
        if (dim == 1) return out.template w32<M>(M::r32(src));
        out.template spill<M>();
        M::move(out.ea, src, dim * M::r32(prop + pElementSize));
        out.template reload<M>();
        return;
    }
    case kVtObject:
    case kVtClass: {
        const int32_t dim = (int32_t)M::r32(prop + pDim);
        if (dim == 1) return out.template w32<M>(M::r32(src));
        out.template spill<M>();
        for (int32_t i = 0; i < dim; i++) {
            const uint32_t o = (uint32_t)i * M::r32(prop + pElementSize);
            M::w32(out.ea + o, M::r32(src + o));
        }
        out.template reload<M>();
        return;
    }
    case kVtByte: {
        const uint32_t dim = M::r32(prop + pDim);
        if (dim == 1) return out.template w8<M>(M::r8(src));
        out.template spill<M>();
        M::move(out.ea, src, dim);
        out.template reload<M>();
        return;
    }
    case kVtName: {
        const int32_t dim = (int32_t)M::r32(prop + pDim);
        out.template spill<M>();
        for (int32_t i = 0; i < dim; i++) {
            M::w32(out.ea + (uint32_t)i * 8, M::r32(src + (uint32_t)i * 8));
            M::w32(out.ea + (uint32_t)i * 8 + 4, M::r32(src + (uint32_t)i * 8 + 4));
        }
        out.template reload<M>();
        return;
    }
    case kVtStr: {                                           // 001208AC, 0012F1AC
        out.template spill<M>();
        for (int32_t i = 0; i < (int32_t)M::r32(prop + pDim); i++) {
            const uint32_t o = (uint32_t)i * M::r32(prop + pElementSize);
            copy_string<M>(ctx, sp - 0x140, out.ea + o, src + o);
        }
        out.template reload<M>();
        return;
    }
    case kVtStruct:
        if (!(M::r32(prop + pFlags) & CPF_NeedCtor)) {
            const uint32_t n = M::r32(prop + pDim) * M::r32(prop + pElementSize);
            out.template spill<M>();
            move_small<M>(out.ea, src, n);
            out.template reload<M>();
            return;
        }
        break;
    }
    out.template spill<M>();
    const uint32_t f = M::r32(M::r32(vt + vCopy));
    ctx->gpr[3] = prop;
    ctx->gpr[4] = out.ea;
    ctx->gpr[5] = src;
    ctx->gpr[6] = ctx->gpr[7] = ctx->gpr[8] = 0;
    call_code<M>(ctx, sp, f);
    out.template reload<M>();
}

template <class M> inline void destroy_value(ppu_context* ctx, uint32_t sp, uint32_t prop, uint32_t at)
{
    const uint32_t f = slot_code<M>(prop, vDestroy);
    if (f == kFnNothing) return;
    if (f == kFnStrDestroy) return destroy_strings<M>(ctx, sp, prop, at);
    ctx->gpr[3] = prop;
    ctx->gpr[4] = at;
    call_code<M>(ctx, sp, f);
}

// A replicated variable is about to be written: its object is told.
template <class M> inline void notify(ppu_context* ctx, uint32_t sp, uint32_t obj, uint32_t prop)
{
    const uint32_t f = slot_code<M>(obj, vNotify);
    if (f == kFnNothing) return;
    if (f == kFnActorNotify) {                  // AActor: bNetDirty
        M::w32(obj + 0xAC, M::r32(obj + 0xAC) | 0x400);
        return;
    }
    ctx->gpr[3] = obj;
    ctx->gpr[4] = prop;
    call_code<M>(ctx, sp, f);
}
template <class M> inline bool notify_if_net(ppu_context* ctx, uint32_t sp)
{
    const uint32_t o = M::r32(kGPropObject);
    if (!o) return false;
    const uint32_t p = M::r32(kGProperty);
    if (!p || !(M::r32(p + pFlags) & CPF_Net)) return false;
    notify<M>(ctx, sp, o, p);
    return true;
}

// The defaults of a struct put into a parameter or a local of it, if they are not all zero.
template <class M> __attribute__((noinline)) void struct_defaults(ppu_context* ctx, uint32_t sp, uint32_t prop, uint32_t dst)
{
    const uint32_t st = M::r32(prop + pStruct);
    if (!st || !M::r32(st + sDefaultsNum)) return;
    ctx->gpr[3] = prop;
    ctx->gpr[4] = M::r32(st + sDefaults);
    ctx->gpr[5] = 0;
    call_code<M>(ctx, sp, slot_code<M>(prop, vHasValue));
    if (!(uint32_t)ctx->gpr[3]) return;
    for (int32_t i = 0; i < (int32_t)M::r32(prop + pDim); i++) {
        ctx->gpr[3] = prop;
        ctx->gpr[4] = dst + (uint32_t)i * M::r32(prop + pElementSize);
        ctx->gpr[5] = M::r32(M::r32(prop + pStruct) + sDefaults);
        ctx->gpr[6] = ctx->gpr[7] = ctx->gpr[8] = 0;
        call_code<M>(ctx, sp, slot_code<M>(prop, vCopyOne));
    }
}
template <class M> inline bool is_struct_property(uint32_t prop) { return M::r32(M::r32(prop + oClass) + cCastFlags) & 0x00100000; }

template <class M> inline void struct_defaults_list(ppu_context* ctx, uint32_t sp, uint32_t prop, uint32_t locals)
{
    for (; prop; prop = M::r32(prop + sNext))
        if (is_struct_property<M>(prop)) struct_defaults<M>(ctx, sp, prop, locals + M::r32(prop + pOffset));
}

// FFrame::Logf, the kind is NAME_ScriptWarning (769): for what goes wrong in a script
template <class M> inline void warn(ppu_context* ctx, uint32_t sp, uint32_t fr, uint32_t format, uint32_t text, uint32_t kind = 769)
{
    ctx->gpr[1] = sp;
    ctx->gpr[3] = fr;
    ctx->gpr[4] = kind;
    ctx->gpr[5] = format;
    ctx->gpr[6] = text;
    D3_CALL(M, ctx, 0002F0D4);
}
// FFrame::ReadVariableSize: the size of the property named at `code`, or of the type there
template <class M> inline uint32_t variable_size(ppu_context* ctx, uint32_t sp, uint32_t prop, uint32_t type)
{
    if (prop) {
        const uint32_t cast = M::r32(M::r32(prop + oClass) + cCastFlags);
        if (cast & 0x8000) return (M::r32(prop + pDim) * M::r32(prop + pElementSize)) & 0xFFFF;
        if (cast & 4) return 1;
        return cast & 0x80000 ? 8 : 0;
    }
    switch (type) {
    case 0: return 0;
    case 1: return 1;
    case 2: case 3: case 4: return 4;
    case 6: return 8;
    case 7: case 11: case 12: return 12;
    }
    ctx->gpr[1] = sp;
    ctx->gpr[3] = M::r32(kGError);
    ctx->gpr[4] = 0x01637F20;
    ctx->gpr[5] = type;
    D3_CALL(M, ctx, 00012538);
    return 0;
}

// ---- functions ----
// UObject::FindFunction
template <class M> inline uint32_t find_in(uint32_t state, uint64_t name)
{
    const uint32_t index = (uint32_t)(name >> 32);
    do {
        if (const uint32_t size = M::r32(state + tHashSize)) {
            const uint32_t h = M::r32(state + tHash);
            const uint32_t table = h ? h : state + tInlineHash;
            for (uint32_t e = M::r32(table + (index & (size - 1)) * 4); e != 0xFFFFFFFFu;) {
                const uint32_t el = M::r32(state + tElements) + e * 20;
                if (M::r64(el) == name) {
                    if (el)
                        if (const uint32_t f = M::r32(el + 8)) return f;
                    break;
                }
                e = M::r32(el + 12);
            }
        }
        state = M::r32(state + sSuper);
    } while (state);
    return 0;
}
template <class M> inline uint32_t find_function(uint32_t self, uint64_t name)
{
    uint32_t f = 0;
    if (const uint32_t frame = M::r32(self + oStateFrame))
        if (const uint32_t state = M::r32(frame + 0x28)) f = find_in<M>(state, name);
    if (!f)
        if (const uint32_t cls = M::r32(self + oClass)) f = find_in<M>(cls, name);
    return f;
}

// A function once found is kept, by state, class and name, with all that a call needs to know of it: one line of 64 bytes
// instead of the class, its table, the element and three lines of the function, each of them far away in memory.
//
// None of it changes while the class and the function live, and nothing else can take their place before the garbage
// collector has destroyed them (0009B230 alone destroys objects). The collector counts what it visits (0 at the start of
// each collection) and what it destroys (the same): when either number has changed, everything kept is forgotten. Both 0
// (before the first collection): nothing is kept. Only the main thread runs scripts, and looks for functions to call.
//
// Over real memory only. DOD3_FOUND_CHECK=1 compares every answer with the lookup and the memory, and says what differs,
// and whether a second thread looked.
enum : uint32_t { kGcVisited = 0x019C80EC, kGcDestroyed = 0x019C80F0 };
struct alignas(64) Kept {
    uint64_t name;
    uint32_t state, cls, f, era, flags, fname, vtable;       // (of the object it was called with first,
    uint16_t native;
    uint16_t remote;                                          //  and what its ProcessRemoteFunction is: 1 "no", 2 an actor's)
    union {
        struct { uint32_t script, size, children, first_struct, constructors; };      // of a script's function
        struct { uint32_t code, adjust; };                                              // of a native one; code 0: not known
    };
};
static_assert(sizeof(Kept) == 64, "a line");
struct KeptFunctions {
    uint32_t visited = 0, destroyed = 0, collection = 0, era = 1;
    Kept e[2048] = {};
};
inline KeptFunctions g_kept;
inline const bool g_kept_check = getenv("DOD3_FOUND_CHECK") != nullptr;
// The test programs run calls of many missions one after another in the same memory: there nothing may be kept (guard.py
// sets D3_SLOT_HELD for them), unless a test of this asks for it (D3_KEEP). DOD3_FOUND=0 in the game: nothing kept.
inline const bool g_keep = getenv("D3_SLOT_HELD") ? getenv("D3_KEEP") != nullptr : !(getenv("DOD3_FOUND") && *getenv("DOD3_FOUND") == '0');
inline bool script_function(uint16_t native, uint32_t flags) { return !native && (flags & 0x402) == 2; }

template <class M> inline void keep(Kept& k, uint64_t name, uint32_t state, uint32_t cls, uint32_t f, uint32_t self)
{
    k.era = 0;
    if (M::r32(f + oIndex) == 0xFFFFFFFFu) return;
    k.name = name;
    k.state = state;
    k.cls = cls;
    k.f = f;
    k.flags = M::r32(f + uFlags);
    k.fname = M::r32(f + oName);
    k.native = M::r16(f + uNative);
    k.vtable = M::r32(self);
    const uint32_t r = M::r32(M::r32(k.vtable + vRemote));
    k.remote = r == kFnFalse ? 1 : r == kFnActorRemote ? 2 : 0;
    if (script_function(k.native, k.flags)) {
        k.script = M::r32(f + sScript);
        k.size = M::r32(f + sSize);
        k.children = M::r32(f + sChildren);
        k.first_struct = M::r32(f + uFirstStruct);
        k.constructors = M::r32(f + sConstructorLink);
    } else {
        const uint32_t d = M::r32(f + uFunc);
        k.code = d & 1 ? 0 : M::r32(d);
        k.adjust = M::r32(f + uFuncAdjust);
    }
    k.era = g_kept.era;
}
template <class M> __attribute__((noinline)) void check_kept(const Kept& k, uint32_t f, uint32_t self)
{
    Kept now;
    keep<M>(now, k.name, k.state, k.cls, f, self);
    static unsigned said, looked;
    const bool same = f == k.f && now.flags == k.flags && now.fname == k.fname && now.native == k.native &&
                      (now.vtable != k.vtable || now.remote == k.remote) && now.script == k.script && now.size == k.size &&
                      (!script_function(k.native, k.flags) ||
                       (now.children == k.children && now.first_struct == k.first_struct && now.constructors == k.constructors));
    if (!same && said++ < 20) {          // out at once: what follows may be a crash
        fprintf(stderr, "[found] %016llX of %08X: kept %08X, found %08X\n", (unsigned long long)k.name, k.cls, k.f, f);
        fflush(stderr);
    }
    if (!(++looked & 0xFFFFF)) fprintf(stderr, "[found] %u answers compared, %u different\n", looked, said);
}
// The four lines a key may be in (a set), the one used last first. One place for each key, as it was, lost a tenth of the
// answers in a fight to two keys of the same place, called in turn; and the hash spreads every bit of the key, since
// keys alike but for the high bits of a class's address fell into the same few sets.
enum : uint32_t { kWays = 4 };
inline Kept* kept_set(uint32_t a)
{
    a ^= a >> 16;
    a *= 0x85EBCA6Bu;
    a ^= a >> 13;
    a *= 0xC2B2AE35u;
    a ^= a >> 16;
    return &g_kept.e[(a & (2048 / kWays - 1)) * kWays];
}
// The line of a key found in its set, now the first of them, or none.
template <class F> inline Kept* kept_find(Kept* s, F same)
{
    if (__builtin_expect(same(s[0]), 1)) return &s[0];
    for (uint32_t w = 1; w < kWays; w++)
        if (same(s[w])) {
            const Kept t = s[w];
            memmove(&s[1], &s[0], w * sizeof(Kept));
            s[0] = t;
            return &s[0];
        }
    return nullptr;
}
// The line for a key not in its set: the first, the others moved down (the last used longest ago is forgotten).
inline Kept& kept_new(Kept* s)
{
    memmove(&s[1], &s[0], (kWays - 1) * sizeof(Kept));
    return s[0];
}
// DOD3_FOUND_CHECK=1: whether only one thread looks (the first to look is the one).
__attribute__((noinline)) inline void check_kept_thread()
{
    static const std::thread::id first = std::this_thread::get_id();
    static bool said;
    if (!said && first != std::this_thread::get_id()) {
        said = true;
        fprintf(stderr, "[found] looked for on a second thread\n");
        fflush(stderr);
    }
}
// Whether anything may be kept now.
template <class M> inline bool may_keep()
{
    if (!g_keep) return false;
    if (__builtin_expect(g_kept_check, 0)) check_kept_thread();
    const uint32_t visited = M::r32(kGcVisited), destroyed = M::r32(kGcDestroyed);
    KeptFunctions& t = g_kept;
#ifdef DOD3_SCRIPT_POST_DEC
    const uint32_t collection = dod3_gc_epoch.load(std::memory_order_acquire);
#else
    const uint32_t collection = 0;
#endif
    if (__builtin_expect(t.collection != collection || t.visited != visited || t.destroyed != destroyed, 0)) {
        t.collection = collection;
        t.visited = visited;
        t.destroyed = destroyed;
        if (!++t.era) {
            memset(t.e, 0, sizeof t.e);
            t.era = 1;
        }
    }
    return visited | destroyed;
}
template <class M> __attribute__((noinline)) uint32_t find_and_keep(Kept& k, uint32_t self, uint64_t name, uint32_t state, uint32_t cls, const Kept*& kept)
{
    const uint32_t f = find_function<M>(self, name);
    if (f) {
        keep<M>(k, name, state, cls, f, self);
        if (k.era) kept = &k;
    }
    return f;
}
// FindFunction; `kept`: what is known of the answer, or none. It may be overwritten when anything is called.
template <class M> inline uint32_t find_function(uint32_t self, uint64_t name, const Kept*& kept)
{
    kept = nullptr;
    if constexpr (M::overlay) {
        return find_function<M>(self, name);
    } else {
        if (__builtin_expect(!may_keep<M>(), 0)) return find_function<M>(self, name);
        const uint32_t frame = M::r32(self + oStateFrame), state = frame ? M::r32(frame + 0x28) : 0, cls = M::r32(self + oClass);
        Kept* const set = kept_set(cls ^ state << 3 ^ (uint32_t)(name >> 32) * 0x85EBCA6Bu ^ (uint32_t)name);
        const uint32_t era = g_kept.era;
        if (Kept* const k = kept_find(set, [&](const Kept& e) { return e.name == name && e.cls == cls && e.state == state && e.era == era; })) {
            if (__builtin_expect(g_kept_check, 0)) check_kept<M>(*k, find_function<M>(self, name), self);
            kept = k;
            return k->f;
        }
        return find_and_keep<M>(kept_new(set), self, name, state, cls, kept);
    }
}
// The same for a function known already.
template <class M> inline const Kept* kept_function(uint32_t self, uint32_t f)
{
    if constexpr (M::overlay) {
        return nullptr;
    } else {
        if (__builtin_expect(!may_keep<M>(), 0)) return nullptr;
        Kept* const set = kept_set(f);
        const uint64_t name = 0xFFFFFFFF00000000ull | f;
        const uint32_t era = g_kept.era;
        if (Kept* const k = kept_find(set, [&](const Kept& e) { return e.name == name && e.f == f && e.era == era; })) {
            if (__builtin_expect(g_kept_check, 0)) check_kept<M>(*k, f, self);
            return k;
        }
        Kept& k = kept_new(set);
        keep<M>(k, name, 0, 0, f, self);
        return k.era ? &k : nullptr;
    }
}

// UObject::ProcessRemoteFunction (a virtual): is this call another machine's?
template <class M> inline bool remote(ppu_context* ctx, uint32_t sp, uint32_t obj, uint32_t func, uint32_t parms, uint32_t frame,
                                      Known known = { false, 0, 0, 0 })
{
    if (known.remote == 1) return false;
    const uint32_t f = known.remote == 2 ? (uint32_t)kFnActorRemote : slot_code<M>(obj, vRemote);
    if (f == kFnFalse) return false;
    if (f == kFnActorRemote) {
        if ((known.yes ? known.flags : M::r32(func + uFlags)) & 0x2000) return false;      // a static function
        if (M::r32(obj + 0xAC) & 0x08000000) return false;
        if (M::r32(obj + oFlags) & 0x20000000) return false;                // pending kill
        if (!M::r32(M::r32(kGWorld) + 0x120) &&                             // no net driver,
            !M::r8(M::r32(obj + 0xD4) + 0x408))                             // and NM_Standalone
            return false;
    }
    ctx->gpr[3] = obj;
    ctx->gpr[4] = func;
    ctx->gpr[5] = parms;
    ctx->gpr[6] = frame;
    call_code<M>(ctx, sp, f);
    return (uint32_t)ctx->gpr[3] != 0;
}

// Func of a UFunction: its code and the object it is called with
template <class M> inline uint32_t function_code(uint32_t func, uint32_t& obj)
{
    uint32_t d = M::r32(func + uFunc);
    obj += M::r32(func + uFuncAdjust);
    if (d & 1) d = M::r32(M::r32(obj) + d - 1);
    return M::r32(d);
}

// Is the object listening to this function? (The probe names, 300 to 331; others always.)
template <class M> inline bool probing(uint32_t obj, uint32_t name)
{
    if (name - 300u >= 32u) return true;
    const uint32_t sf = M::r32(obj + oStateFrame);
    return !sf || (M::r32(sf + 0x2C) >> (name - 300u) & 1);
}
template <class M> inline uint32_t function_name(ppu_context* ctx, uint32_t sp, uint32_t buffer, uint32_t func)
{
    if (__builtin_expect(M::r32(func + oIndex) != 0xFFFFFFFFu, 1)) return M::r32(func + oName);
    ctx->gpr[1] = sp;
    ctx->gpr[3] = buffer;
    ctx->gpr[4] = kUninitialized;
    ctx->gpr[5] = 0;
    ctx->gpr[6] = 1;
    ctx->gpr[7] = 1;
    D3_CALL(M, ctx, 000179BC);
    return M::r32(buffer);
}

// A bool parameter is 0 or 0x80000000
template <class M> inline void normal_bool(uint32_t prop, uint32_t at)
{
    if (prop && M::r32(prop + oClass) == M::r32(kBoolClass) && M::r32(at)) M::w32(at, 0x80000000u);
}

// UObject::CallFunction, the script function's part
template <class M>
__attribute__((noinline)) uint32_t call_script(ppu_context* ctx, uint32_t sp, uint32_t obj, uint32_t fr, uint32_t code, uint32_t out, uint32_t func, const Kept* k)
{
    const uint32_t r31 = sp - 0x960, nf = r31 + 0xAC;
    uint32_t r1 = r31, locals = 0;
    const uint32_t size = k ? k->size : M::r32(func + sSize);
    const uint32_t kept_structs = k ? k->first_struct : 0, kept_constructors = k ? k->constructors : 0;
    const bool kept = k;
    const Known known = { kept, k ? k->flags : 0, k ? k->fname : 0, k && M::r32(obj) == k->vtable ? k->remote : 0 };
    if (size) {
        r1 -= (((size + 7) & ~7u) + 159) & ~15u;
        locals = r1 + 0x90;
        M::fill(locals, 0, size);
    }
    M::w32(nf + fVtable, 0x016347D8);
    M::w32(nf + 4, 1);
    M::w32(nf + 8, 0);
    M::w32(nf + 12, 1);
    M::w32(nf + fNode, func);
    M::w32(nf + fObject, obj);
    uint32_t ncode = k ? k->script : M::r32(func + sScript);
    M::w32(nf + fCode, ncode);
    M::w32(nf + fLocals, locals);
    M::w32(nf + fPrevious, fr);
    M::w32(nf + fOutParms, 0);
    uint32_t last = nf + fOutParms;       // where the next out parameter's record is hung
    auto out_parm = [&](uint32_t prop, uint32_t at) {
        const uint32_t rec = r1 - 16;
        r1 -= 160;
        M::w32(rec, prop);
        M::w32(rec + 4, at);
        if (const uint32_t l = M::r32(last)) {
            M::w32(l + 8, rec);
            last = l + 8;
        } else {
            M::w32(last, rec);
        }
    };
    uint32_t prop = k ? k->children : M::r32(func + sChildren);
    while (M::r8(code) != 0x16) {                            // the arguments
        M::w32(kGPropAddr, 0);
        M::w32(kGPropObject, 0);
        M::w32(kRuntimeFlags, M::r32(kRuntimeFlags) & ~2u);
        uint32_t at;
        if (M::r32(prop + pFlags) & CPF_Out) {
            ToMem nothing{ 0 };
            code = step<M>(ctx, r1, M::r32(fr + fObject), fr, code, nothing);
            at = M::r32(kGPropAddr);
            if (!at) at = M::r32(prop + pOffset) + locals;
            out_parm(prop, at);
            const uint32_t o = M::r32(kGPropObject);
            if (o) {
                const uint32_t p = M::r32(kGProperty);
                if (p && (M::r32(p + pFlags) & CPF_Net) && !(M::r32(prop + pFlags) & CPF_Const)) notify<M>(ctx, r1, o, p);
            }
        } else {
            at = M::r32(nf + fLocals) + M::r32(prop + pOffset);
            ToMem to{ at };
            code = step<M>(ctx, r1, M::r32(fr + fObject), fr, code, to);
            normal_bool<M>(prop, at);
        }
        if (M::r32(prop + pFlags) & CPF_Optional) {          // its default, if it was left out
            if ((M::r32(kRuntimeFlags) & 2) && prop && is_struct_property<M>(prop)) struct_defaults<M>(ctx, r1, prop, at);
            M::w32(fr + fCode, code);
            ToMem to{ at };
            ncode = step<M>(ctx, r1, obj, nf, ncode, to);
            normal_bool<M>(prop, at);
        }
        prop = M::r32(prop + sNext);
    }
    code++;
    M::w32(fr + fCode, code);
    for (; prop && (M::r32(prop + pFlags) & CPF_Optional); prop = M::r32(prop + sNext)) {   // optional ones after the last argument
        M::w32(kGPropAddr, 0);
        M::w32(kGPropObject, 0);
        if (M::r32(prop + pFlags) & CPF_Out) out_parm(prop, locals + M::r32(prop + pOffset));
        ToMem to{ locals + M::r32(prop + pOffset) };
        ncode = step<M>(ctx, r1, obj, nf, ncode, to);
    }
    M::w32(nf + fCode, ncode);
    struct_defaults_list<M>(ctx, r1, kept ? kept_structs : M::r32(func + uFirstStruct), M::r32(nf + fLocals));
    process_internal<M>(ctx, r1, obj, nf, out, known);
    for (uint32_t p = kept ? kept_constructors : M::r32(func + sConstructorLink); p; p = M::r32(p + pNextLink)) {
        const uint32_t fl = M::r32(p + pFlags);
        if (!(fl & CPF_Out) || (fl & CPF_Optional)) destroy_value<M>(ctx, r1, p, M::r32(nf + fLocals) + M::r32(p + pOffset));
    }
    return M::r32(fr + fCode);
}

// UObject::CallFunction: `code` is at the first argument, and what comes back is after the last one
template <class M>
uint32_t call_function(ppu_context* ctx, uint32_t sp, uint32_t obj, uint32_t fr, uint32_t code, uint32_t out, uint32_t func, const Kept* k)
{
    const uint32_t r31 = sp - 0x960;
    const bool native_number = (k ? k->native : M::r16(func + uNative)) != 0;
    const uint32_t flags = native_number ? 0 : k ? k->flags : M::r32(func + uFlags);
    if (!native_number && (flags & 0x402) == 2) {
        code = call_script<M>(ctx, sp, obj, fr, code, out, func, k);
    } else {
        M::w32(fr + fCode, code);
        bool skip = false;
        const uint32_t kept_code = k ? k->code : 0, adjust = k ? k->adjust : 0;
        if (!native_number) {
            const Known known = { k != nullptr, flags, 0, k && M::r32(obj) == k->vtable ? k->remote : 0 };
            if (flags & 0x400) {                             // FUNC_Native
                skip = remote<M>(ctx, r31, obj, func, r31 + 216, fr, known);
            } else {                                         // not defined
                remote<M>(ctx, r31, obj, func, r31 + 1240, fr, known);
                skip = true;
            }
        }
        if (skip) {                                          // SkipFunction
            ctx->gpr[1] = r31;
            ctx->gpr[3] = obj;
            ctx->gpr[4] = fr;
            ctx->gpr[5] = out;
            ctx->gpr[6] = func;
            D3_CALL(M, ctx, 000D3114);
        } else {
            uint32_t self = obj + adjust;
            const uint32_t f = kept_code ? kept_code : function_code<M>(func, self = obj);
            ctx->gpr[3] = self;
            ctx->gpr[4] = fr;
            ctx->gpr[5] = out;
            call_code<M>(ctx, r31, f);
        }
        code = M::r32(fr + fCode);
    }
    M::w32(kRuntimeFlags, M::r32(kRuntimeFlags) & ~2u);
    return code;
}

// UObject::ProcessInternal: the function's bytecode, to its end
template <class M> __attribute__((noinline)) void process_internal(ppu_context* ctx, uint32_t sp, uint32_t obj, uint32_t nf, uint32_t out, Known known)
{
    const uint32_t nsp = sp - 0xE0;
    const uint32_t func = M::r32(nf + fNode);
    const bool singular = (known.yes ? known.flags : M::r32(func + uFlags)) & 0x20;
    bool run = !remote<M>(ctx, nsp, obj, func, M::r32(nf + fLocals), 0, known);
    run = run && probing<M>(obj, known.yes ? known.name : function_name<M>(ctx, nsp, nsp + 0x70, func));
    if (run && singular) {
        const uint64_t fl = M::r64(obj + oFlags);
        if (fl & 2) run = false;
        else M::w64(obj + oFlags, fl | 2);
    }
    if (run) {
        uint32_t code = M::r32(nf + fCode);
        while (M::r8(code) != 4) {
            ToMem buffer{ nsp + 0x78 };
            code = step<M>(ctx, nsp, M::r32(nf + fObject), nf, code, buffer);
        }
        ToMem to{ out };
        code = step<M>(ctx, nsp, M::r32(nf + fObject), nf, code + 1, to);
        M::w32(nf + fCode, code);
        if (singular) M::w64(obj + oFlags, M::r64(obj + oFlags) & ~2ull);
        return;
    }
    ctx->gpr[1] = nsp;
    ctx->gpr[3] = M::r32(nf + fNode);
    D3_CALL(M, ctx, 000D2D1C);                               // the property of the result
    const uint32_t p = (uint32_t)ctx->gpr[3];
    if (!p) return;
    if (M::r32(p + pFlags) & CPF_NeedCtor) destroy_value<M>(ctx, nsp, p, out);
    M::fill(out, 0, M::r32(p + pDim) * M::r32(p + pElementSize));
}

// UObject::ProcessEvent(function, parameters)
template <class M> void process_event(ppu_context* ctx, uint32_t sp, uint32_t obj, uint32_t func, uint32_t parms)
{
    const uint32_t r31 = sp - 0x120, nf = r31 + 0x8C;
    if (!(M::r32(func + uFlags) & 0x402)) return;
    if (!probing<M>(obj, function_name<M>(ctx, r31, r31 + 0x84, func))) return;
    {
        const uint32_t f = slot_code<M>(obj, vIsPendingKill);
        bool dead;
        if (f == kFnActorPendingKill) {
            dead = (M::r32(obj + 0xAC) & 0x08000000) || (M::r32(obj + oFlags) & 0x20000000);
        } else if (f == kFnObjectPendingKill) {
            dead = M::r32(obj + oFlags) & 0x20000000;
        } else {
            ctx->gpr[3] = obj;
            call_code<M>(ctx, r31, f);
            dead = (uint32_t)ctx->gpr[3] != 0;
        }
        if (dead) return;
    }
    if (M::r16(func + uNative)) return;
    if ((M::r32(func + uFlags) & 0x400) && remote<M>(ctx, r31, obj, func, parms, 0)) return;
    M::w32(kEventDepth, M::r32(kEventDepth) + 1);
    const uint32_t size = M::r32(func + sSize), parm_size = M::r16(func + uParmsSize);
    uint32_t r1 = r31, locals = 0;
    if (size) {
        r1 -= (((size + 7) & ~7u) + 127) & ~15u;
        locals = r1 + 0x70;
    }
    M::w32(nf + fVtable, 0x016347D8);
    M::w32(nf + 4, 1);
    M::w32(nf + 8, 0);
    M::w32(nf + 12, 1);
    M::w32(nf + fNode, func);
    M::w32(nf + fObject, obj);
    uint32_t ncode = M::r32(func + sScript);
    M::w32(nf + fCode, ncode);
    M::w32(nf + fLocals, locals);
    M::w32(nf + fPrevious, 0);
    M::w32(nf + fOutParms, 0);
    M::move(locals, parms, parm_size);
    M::fill(locals + parm_size, 0, size - parm_size);
    if (M::r32(func + uFlags) & 0x00404000) {
        uint32_t last = nf + fOutParms;
        for (uint32_t prop = M::r32(func + sChildren); prop; prop = M::r32(prop + sNext)) {
            const uint32_t fl = M::r32(prop + pFlags);
            if ((fl & (CPF_Parm | CPF_Return)) != CPF_Parm) break;
            const uint32_t at = parms + M::r32(prop + pOffset);
            if (fl & CPF_Out) {
                const uint32_t rec = r1 - 16;
                r1 -= 128;
                M::w32(rec, prop);
                M::w32(rec + 4, at);
                if (const uint32_t l = M::r32(last)) {
                    M::w32(l + 8, rec);
                    last = l + 8;
                } else {
                    M::w32(last, rec);
                }
            }
            if (fl & CPF_Optional) {
                M::w32(kRuntimeFlags, M::r32(kRuntimeFlags) | 2);
                ToMem to{ at };
                ncode = step<M>(ctx, r1, obj, nf, ncode, to);
            }
        }
        M::w32(nf + fCode, ncode);
    }
    struct_defaults_list<M>(ctx, r1, M::r32(func + uFirstStruct), M::r32(nf + fLocals));
    {
        uint32_t self = obj;
        const uint32_t f = function_code<M>(func, self);
        const uint32_t result = parms + M::r16(func + uReturnOffset);
        if (f == kFnProcessInternal) {
            process_internal<M>(ctx, r1, self, nf, result);
        } else {
            ctx->gpr[3] = self;
            ctx->gpr[4] = nf;
            ctx->gpr[5] = result;
            call_code<M>(ctx, r1, f);
        }
    }
    for (uint32_t p = M::r32(func + sConstructorLink); p; p = M::r32(p + pNextLink)) {
        const uint32_t off = M::r32(p + pOffset);
        if ((int32_t)off >= (int32_t)M::r16(func + uParmsSize)) {
            destroy_value<M>(ctx, r1, p, M::r32(nf + fLocals) + off);
        } else if (!(M::r32(p + pFlags) & CPF_Out)) {
            M::move(parms + off, M::r32(nf + fLocals) + off, M::r32(p + pDim) * M::r32(p + pElementSize));
        }
    }
    M::w32(kEventDepth, M::r32(kEventDepth) - 1);
    M::w32(nf + fVtable, 0x016342F8);
    M::w32(kRuntimeFlags, M::r32(kRuntimeFlags) & ~2u);
}

// ---- the opcodes. `code` is after the opcode's byte, and the result is after what the opcode takes ----
template <class M, class S> inline uint32_t op_local(ppu_context* ctx, uint32_t sp, uint32_t, uint32_t fr, uint32_t code, S& out)
{
    const uint32_t prop = M::r32(code + 4);
    M::w32(kGProperty, prop);
    const uint32_t at = M::r32(fr + fLocals) + M::r32(prop + pOffset);
    M::w32(kGPropObject, 0);
    M::w32(kGPropAddr, at);
    if (out.wanted()) copy_value<M>(ctx, sp - 0x70, prop, out, at);
    return code + 8;
}
template <class M, class S> inline uint32_t op_instance(ppu_context* ctx, uint32_t sp, uint32_t obj, uint32_t, uint32_t code, S& out)
{
    const uint32_t prop = M::r32(code + 4);
    M::w32(kGPropObject, obj);
    M::w32(kGProperty, prop);
    const uint32_t at = obj + M::r32(prop + pOffset);
    M::w32(kGPropAddr, at);
    if (out.wanted()) copy_value<M>(ctx, sp - 0x70, prop, out, at);
    return code + 8;
}
template <class M, class S> inline uint32_t op_local_out(ppu_context* ctx, uint32_t sp, uint32_t, uint32_t fr, uint32_t code, S& out)
{
    const uint32_t prop = M::r32(code + 4);
    M::w32(kGPropObject, 0);
    M::w32(kGProperty, prop);
    uint32_t rec = M::r32(fr + fOutParms);
    while (M::r32(rec) != prop) rec = M::r32(rec + 8);
    const uint32_t at = M::r32(rec + 4);
    M::w32(kGPropAddr, at);
    if (out.wanted()) copy_value<M>(ctx, sp - 0x70, prop, out, at);
    return code + 8;
}
template <class M, class S> inline uint32_t op_jump_if_not(ppu_context* ctx, uint32_t sp, uint32_t, uint32_t fr, uint32_t code, S&)
{
    const uint32_t nsp = sp - 0x90, off = M::r16(code);
    ToWord v{ 0, nsp + 0x70 };
    code = step<M>(ctx, nsp, M::r32(fr + fObject), fr, code + 2, v);
    return v.v ? code : M::r32(M::r32(fr + fNode) + sScript) + off;
}
template <class M, class S> inline uint32_t op_bool_variable(ppu_context* ctx, uint32_t sp, uint32_t obj, uint32_t fr, uint32_t code, S& out)
{
    const uint32_t prop = M::r32(code + 5);
    ToMem nothing{ 0 };
    code = step<M>(ctx, sp - 0x90, obj, fr, code, nothing);
    M::w32(kGProperty, prop);
    M::w32(kGPropObject, obj);
    if (out.wanted()) {
        uint32_t v = 0;
        if (const uint32_t at = M::r32(kGPropAddr)) v = (M::r32(at) & M::r32(prop + pMask)) != 0;
        out.template w32<M>(v);
    }
    return code;
}

// "Accessed None": the frame's script used an object that is not there
template <class M> __attribute__((noinline)) void accessed_none(ppu_context* ctx, uint32_t sp, uint32_t fr, uint32_t kind = 769, uint32_t with = 0x0159D6C8, uint32_t without = 0x0159D6F0)
{
    const uint32_t s = sp + 0x74;                            // an FString: data, length, room
    const uint32_t prop = M::r32(kGProperty);
    if (!prop) {
        warn<M>(ctx, sp, fr, without, 0, kind);
        return;
    }
    if (M::r32(prop + oIndex) == 0xFFFFFFFFu) {
        uint32_t n = 0;
        if (M::r16(kUninitialized)) {
            ctx->gpr[1] = sp;
            ctx->gpr[3] = kUninitialized;
            D3_CALL(M, ctx, 00E9A588);
            n = (uint32_t)ctx->gpr[3] + 1;
        }
        M::w32(s, 0);
        M::w32(s + 4, n);
        M::w32(s + 8, n);
        if (n) {
            const uint32_t d = guest_realloc<M>(ctx, sp, 0, n * 2);
            M::w32(s, d);
            M::move(d, kUninitialized, n * 2);
        }
    } else {
        M::w32(s, 0);
        M::w32(s + 4, 0);
        M::w32(s + 8, 0);
        const uint32_t e = M::r32(M::r32(kNameTable) + M::r32(prop + oName) * 4);
        ctx->gpr[1] = sp;
        ctx->gpr[3] = e + 8;
        if (M::r32(e) & 1) D3_CALL(M, ctx, 00E9A588);
        else D3_CALL(M, ctx, 00E99F54);
        int32_t n = (int32_t)ctx->gpr[3] + 6;
        if (n > 0) n++;
        if (n) {
            M::w32(s + 8, (uint32_t)n);
            M::w32(s, guest_realloc<M>(ctx, sp, 0, (uint32_t)n * 2));
        }
        ctx->gpr[1] = sp;
        ctx->gpr[3] = prop + oName;
        ctx->gpr[4] = s;
        D3_CALL(M, ctx, 00011C30);                           // FName::AppendString
    }
    warn<M>(ctx, sp, fr, with, M::r32(s + 4) ? M::r32(s) : kEmptyString, kind);
    const uint32_t d = M::r32(s);
    M::w32(s + 8, 0);
    M::w32(s + 4, 0);
    if (d) {
        guest_free<M>(ctx, sp, d);
        M::w32(s, 0);
    }
}
template <class M> __attribute__((noinline)) uint32_t context_none(ppu_context* ctx, uint32_t sp, uint32_t fr, uint32_t code, uint32_t out, bool cls = false)
{
    M::w32(fr + fCode, code);
    if (cls) accessed_none<M>(ctx, sp, fr, 789, 0x0159D990, 0x0159D9D8);
    else accessed_none<M>(ctx, sp, fr);
    if (const uint32_t d = M::r32(kDebugger)) {
        ctx->gpr[3] = d;
        call_code<M>(ctx, sp, slot_code<M>(d, 0x14));
    }
    code = M::r32(fr + fCode);
    const uint32_t skip = M::r16(code), prop = M::r32(code + 6), type = M::r8(code + 10);
    code += 11;
    M::w32(fr + fCode, code);
    const uint32_t size = variable_size<M>(ctx, sp, prop, type);
    M::w32(kGPropAddr, 0);
    M::w32(kGPropObject, 0);
    M::w32(kGProperty, 0);
    if (out) M::fill(out, 0, size);
    return code + skip;
}
template <class M, class S> inline uint32_t op_context(ppu_context* ctx, uint32_t sp, uint32_t obj, uint32_t fr, uint32_t code, S& out)
{
    const uint32_t nsp = sp - 0xB0;
    M::w32(kGProperty, 0);
    ToWord other{ 0, nsp + 0x70 };
    code = step<M>(ctx, nsp, obj, fr, code, other);
    if (__builtin_expect(other.v != 0, 1)) return step<M>(ctx, nsp, other.v, fr, code + 11, out);
    out.template spill<M>();
    code = context_none<M>(ctx, nsp, fr, code, out.ea);
    out.template reload<M>();
    return code;
}
template <class M, class S> inline uint32_t op_virtual_function(ppu_context* ctx, uint32_t sp, uint32_t obj, uint32_t fr, uint32_t code, S& out)
{
    const uint32_t nsp = sp - 0x90;
    const uint64_t name = M::r64(code);
    code += 8;
    const Kept* k;
    uint32_t f = find_function<M>(obj, name, k);
    if (__builtin_expect(!f, 0)) {                           // FindFunctionChecked says so, and ends the game
        M::w32(fr + fCode, code);
        ctx->gpr[1] = nsp;
        ctx->gpr[3] = obj;
        ctx->gpr[4] = name;
        ctx->gpr[5] = 0;
        D3_CALL(M, ctx, 000C8ED4);
        f = (uint32_t)ctx->gpr[3];
    }
    out.template spill<M>();
    code = call_function<M>(ctx, nsp, obj, fr, code, out.ea, f, k);
    out.template reload<M>();
    return code;
}
template <class M, class S> inline uint32_t op_final_function(ppu_context* ctx, uint32_t sp, uint32_t obj, uint32_t fr, uint32_t code, S& out)
{
    out.template spill<M>();
    const uint32_t f = M::r32(code + 4);
    code = call_function<M>(ctx, sp - 0x70, obj, fr, code + 8, out.ea, f, kept_function<M>(obj, f));
    out.template reload<M>();
    return code;
}

// `array.Length = n`: the array at `array` (property prop) made longer or shorter
template <class M> __attribute__((noinline)) void set_array_length(ppu_context* ctx, uint32_t sp, uint32_t prop, uint32_t array, uint32_t lenbuf)
{
    auto room_for = [](int32_t n, int32_t max, uint32_t es) -> int32_t {          // TArray's slack
        if (max > n) {
            const uint32_t spare = (uint32_t)max - (uint32_t)n;
            const bool big = spare * es >= 0x4000u;
            const bool third = (int32_t)((uint32_t)n * 3u) < (int32_t)((uint32_t)max << 1);
            if ((big || third) && (spare > 0x40u || n == 0)) return n;
            return max;
        }
        if (n <= 0) return 0;
        if (n <= 4 && max == 0) return 4;
        if (n <= 6 && max == 0) return 6;
        const int32_t t = (int32_t)((uint32_t)n * 3u);
        const int32_t eighth = (t >> 3) + (t < 0 && (t & 7) ? 1 : 0);
        const int32_t r = (int32_t)((uint32_t)n + (uint32_t)eighth + 16u);
        return n <= r ? r : 0x7FFFFFFF;
    };
    const int32_t n = (int32_t)M::r32(lenbuf);
    int32_t had = (int32_t)M::r32(array + 4);
    if (n > had) {
        const uint32_t es = M::r32(M::r32(prop + pStruct) + pElementSize);
        const uint32_t add = (uint32_t)n - (uint32_t)had;
        const int32_t max = (int32_t)M::r32(array + 8);
        uint32_t data = M::r32(array);
        M::w32(array + 4, (uint32_t)n);
        if (n > max) {
            const int32_t room = room_for(n, max, es);
            M::w32(array + 8, (uint32_t)room);
            if (data | (uint32_t)room) {
                data = guest_realloc<M>(ctx, sp, data, es * (uint32_t)room);
                M::w32(array, data);
            }
        }
        M::fill(data + (uint32_t)had * es, 0, add * es);
        const uint32_t inner = M::r32(prop + pStruct);
        if (inner && is_struct_property<M>(inner) && M::r32(M::r32(inner + pStruct) + sDefaultsNum))
            for (; (int32_t)M::r32(lenbuf) > had; had++)
                struct_defaults<M>(ctx, sp, inner, M::r32(array) + (uint32_t)had * M::r32(M::r32(prop + pStruct) + pElementSize));
    } else if (n < had) {
        for (int32_t i = had - 1; i >= (int32_t)M::r32(lenbuf); i--) {
            const uint32_t inner = M::r32(prop + pStruct);
            destroy_value<M>(ctx, sp, inner, M::r32(array) + M::r32(inner + pElementSize) * (uint32_t)i);
        }
        const int32_t len = (int32_t)M::r32(lenbuf), max = (int32_t)M::r32(array + 8);
        const uint32_t es = M::r32(M::r32(prop + pStruct) + pElementSize);
        M::w32(array + 4, (uint32_t)len);
        const int32_t room = room_for(len, max, es);
        if (room != max) {
            const uint32_t data = M::r32(array);
            M::w32(array + 8, (uint32_t)room);
            if (data | (uint32_t)room) M::w32(array, guest_realloc<M>(ctx, sp, data, es * (uint32_t)room));
        }
    }
}
template <class M> __attribute__((noinline)) uint32_t let_special(ppu_context* ctx, uint32_t nsp, uint32_t fr, uint32_t code, uint32_t at)
{
    if (!at) {                                               // "Attempt to assign variable through None"
        M::w32(fr + fCode, code);
        warn<M>(ctx, nsp, fr, 0x0159D678, 0);
        code = M::r32(fr + fCode);
        at = kDummyVar;
        M::w32(kGPropAddr, at);
        M::fill(at, 0, 12);
    } else if (notify_if_net<M>(ctx, nsp)) {
        at = M::r32(kGPropAddr);
    }
    if (M::r32(kRuntimeFlags) & 1) {
        M::w32(kRuntimeFlags, M::r32(kRuntimeFlags) & ~1u);
        const uint32_t prop = M::r32(kGProperty);
        M::w32(nsp + 0x70, 0);
        ToMem len{ nsp + 0x70 };
        code = step<M>(ctx, nsp, M::r32(fr + fObject), fr, code, len);
        M::w32(fr + fCode, code);
        set_array_length<M>(ctx, nsp, prop, at, nsp + 0x70);
        return code;
    }
    ToMem to{ at };
    return step<M>(ctx, nsp, M::r32(fr + fObject), fr, code, to);
}
template <class M> inline uint32_t op_let(ppu_context* ctx, uint32_t sp, uint32_t fr, uint32_t code)
{
    const uint32_t nsp = sp - 0xC0;
    M::w32(kGPropAddr, 0);
    ToMem nothing{ 0 };
    code = step<M>(ctx, nsp, M::r32(fr + fObject), fr, code, nothing);
    const uint32_t at = M::r32(kGPropAddr);
    if (!at) return let_special<M>(ctx, nsp, fr, code, at);
    const uint32_t o = M::r32(kGPropObject);
    if (o) {
        const uint32_t p = M::r32(kGProperty);
        if (p && (M::r32(p + pFlags) & CPF_Net)) return let_special<M>(ctx, nsp, fr, code, at);
    }
    if (M::r32(kRuntimeFlags) & 1) return let_special<M>(ctx, nsp, fr, code, at);
    ToMem to{ at };
    return step<M>(ctx, nsp, M::r32(fr + fObject), fr, code, to);
}
template <class M> inline uint32_t op_let_bool(ppu_context* ctx, uint32_t sp, uint32_t fr, uint32_t code)
{
    const uint32_t nsp = sp - 0xF0;
    M::w32(kGPropAddr, 0);
    M::w32(kGProperty, 0);
    M::w32(kGPropObject, 0);
    ToMem nothing{ 0 };
    code = step<M>(ctx, nsp, M::r32(fr + fObject), fr, code, nothing);
    const uint32_t prop = M::r32(kGProperty), at = M::r32(kGPropAddr);
    uint32_t b = 0;
    if (prop) {
        const uint32_t cls = M::r32(prop + oClass), bool_class = M::r32(kBoolClass);
        if (cls == bool_class) {
            b = prop;
        } else if (cls == M::r32(kArrayClass)) {
            const uint32_t inner = M::r32(prop + pStruct);
            if (inner && M::r32(inner + oClass) == bool_class) b = inner;
        }
    }
    notify_if_net<M>(ctx, nsp);
    ToWord v{ 0, nsp + 0x90 };
    code = step<M>(ctx, nsp, M::r32(fr + fObject), fr, code, v);
    if (at) {
        const uint32_t w = M::r32(at), mask = M::r32(b + pMask);
        M::w32(at, v.v ? w | mask : w & ~mask);
    }
    return code;
}
template <class M, class S> inline uint32_t op_struct_member(ppu_context* ctx, uint32_t sp, uint32_t obj, uint32_t fr, uint32_t code, S& out)
{
    const uint32_t r31 = sp - 0xE0;
    const uint32_t prop = M::r32(code + 4), st = M::r32(code + 12);
    uint32_t r1 = r31, buf = 0;
    const bool copy = M::r8(code + 16) != 0;
    code += 17;
    if (copy) {
        const uint32_t align = M::r32(st + sAlign), n = (align + M::r32(st + sSize) - 1) & ~(align - 1);
        if (n) {
            r1 -= (((n + 7) & ~7u) + 127) & ~15u;
            buf = r1 + 0x70;
        }
        M::fill(buf, 0, n);
    }
    const uint32_t modify = M::r8(code);
    code++;
    const uint32_t saved = M::r32(kRuntimeFlags);
    if (M::r8(code) == 0x10) M::w32(kRuntimeFlags, saved | 4);
    M::w32(kGPropAddr, 0);
    ToMem tmp{ buf };
    code = step<M>(ctx, r1, obj, fr, code, tmp);
    M::w32(kRuntimeFlags, saved);
    if (modify) notify_if_net<M>(ctx, r1);
    M::w32(kGPropObject, obj);
    M::w32(kGProperty, prop);
    uint32_t at = M::r32(kGPropAddr);
    if (at) {
        at += M::r32(prop + pOffset);
        M::w32(kGPropAddr, at);
    }
    if (buf) {
        if (out.wanted()) copy_value<M>(ctx, r1, prop, out, buf + M::r32(prop + pOffset));
        for (uint32_t p = M::r32(st + sConstructorLink); p; p = M::r32(p + pNextLink)) destroy_value<M>(ctx, r1, p, buf + M::r32(p + pOffset));
    } else if (out.wanted()) {
        if (at) {
            copy_value<M>(ctx, r1, prop, out, at);
        } else {
            out.template spill<M>();
            if (M::r32(prop + pFlags) & CPF_NeedCtor) destroy_value<M>(ctx, r1, prop, out.ea);
            M::fill(out.ea, 0, M::r32(prop + pDim) * M::r32(prop + pElementSize));
            out.template reload<M>();
        }
    }
    return code;
}
template <class M> __attribute__((noinline)) void cast_to_interface(ppu_context* ctx, uint32_t sp, uint32_t cls, uint32_t o, uint32_t out)
{
    uint32_t c = M::r32(o + oClass);
    if (!cls || cls == M::r32(kInterfaceClass)) return;
    for (; c; c = M::r32(c + sSuper)) {
        for (int32_t i = 0; i < (int32_t)M::r32(c + cInterfacesNum); i++) {
            uint32_t k = M::r32(M::r32(c + cInterfaces) + (uint32_t)i * 8);
            for (; k; k = M::r32(k + sSuper))
                if (k == cls) {
                    M::w32(out, o);
                    ctx->gpr[1] = sp;
                    ctx->gpr[3] = o;
                    ctx->gpr[4] = cls;
                    D3_CALL(M, ctx, 000CF9F0);               // where the interface is in the object
                    M::w32(out + 4, (uint32_t)ctx->gpr[3]);
                    return;
                }
        }
    }
}
template <class M, class S> inline uint32_t op_dynamic_cast(ppu_context* ctx, uint32_t sp, uint32_t, uint32_t fr, uint32_t code, S& out)
{
    const uint32_t nsp = sp - 0xE0, cls = M::r32(code + 4);
    ToWord v{ 0, nsp + 0x90 };
    code = step<M>(ctx, nsp, M::r32(fr + fObject), fr, code + 8, v);
    const bool interface_class = M::r32(cls + cClassFlags) & 0x4000;
    uint32_t r = 0;
    if (interface_class) {
        out.template w32<M>(0);
        out.template spill<M>();
        if (v.v) cast_to_interface<M>(ctx, nsp, cls, v.v, out.ea);
        else M::w32(out.ea + 4, 0);
        out.template reload<M>();
        return code;
    }
    if (!cls) {
        r = v.v;   // a cast to no class passes the object, as UE3's IsA(NULL) (the lifted 000DE77C -> 000DE7A8)
    } else if (v.v) {
        for (uint32_t c = M::r32(v.v + oClass); c; c = M::r32(c + sSuper))
            if (c == cls) {
                r = v.v;
                break;
            }
    }
    out.template w32<M>(r);
    return code;
}
template <class M, class S> inline uint32_t op_not(ppu_context* ctx, uint32_t sp, uint32_t, uint32_t fr, uint32_t code, S& out)
{
    const uint32_t nsp = sp - 0x90;
    ToWord v{ 0, nsp + 0x70 };
    code = step<M>(ctx, nsp, M::r32(fr + fObject), fr, code, v);
    out.template w32<M>(v.v == 0);
    return code + 1;
}
template <class M, class S, bool Or> inline uint32_t op_and_or(ppu_context* ctx, uint32_t sp, uint32_t, uint32_t fr, uint32_t code, S& out)
{
    const uint32_t nsp = sp - 0xA0;
    ToWord a{ 0, nsp + 0x70 };
    code = step<M>(ctx, nsp, M::r32(fr + fObject), fr, code, a);
    if ((a.v != 0) == Or) {                                  // the second operand is skipped
        out.template w32<M>(Or);
        return code + 3 + M::r16(code + 1);
    }
    ToWord b{ 0, nsp + 0x74 };
    code = step<M>(ctx, nsp, M::r32(fr + fObject), fr, code + 3, b);
    out.template w32<M>(b.v != 0);
    return code + 1;
}
// two operands of four bytes, and a result of four
template <class M, class S, class F> inline uint32_t op_binary(ppu_context* ctx, uint32_t sp, uint32_t fr, uint32_t code, S& out, F f)
{
    const uint32_t nsp = sp - 0xA0;
    ToWord a{ 0, nsp + 0x70 };
    code = step<M>(ctx, nsp, M::r32(fr + fObject), fr, code, a);
    ToWord b{ 0, nsp + 0x74 };
    code = step<M>(ctx, nsp, M::r32(fr + fObject), fr, code, b);
    out.template w32<M>(f(a.v, b.v));
    return code + 1;
}
inline float as_float(uint32_t v) { float f; memcpy(&f, &v, 4); return f; }
inline uint32_t as_bits(float f) { uint32_t v; memcpy(&v, &f, 4); return v; }
// A result that is no number: the first operand that is none, made quiet, or the PPU's default (x86's has the sign set)
inline uint32_t nan_rule(float a, float b, float r)
{
    if (__builtin_expect(r == r, 1)) return as_bits(r);
    return a != a ? as_bits(a) | 0x00400000u : b != b ? as_bits(b) | 0x00400000u : 0x7FC00000u;
}
template <class M, class S, class F> inline uint32_t op_binary_f(ppu_context* ctx, uint32_t sp, uint32_t fr, uint32_t code, S& out, F f)
{
    return op_binary<M>(ctx, sp, fr, code, out, [f](uint32_t a, uint32_t b) { return f(as_float(a), as_float(b)); });
}
// condition ? a : b
template <class M, class S> inline uint32_t op_conditional(ppu_context* ctx, uint32_t sp, uint32_t, uint32_t fr, uint32_t code, S& out)
{
    const uint32_t nsp = sp - 0xA0;
    ToWord c{ 0, nsp + 0x70 };
    code = step<M>(ctx, nsp, M::r32(fr + fObject), fr, code, c);
    if (!c.v) code += 2 + M::r16(code);
    code = step<M>(ctx, nsp, M::r32(fr + fObject), fr, code + 2, out);
    return c.v ? code + 2 + M::r16(code) : code;
}

// UClass::GetDefaultObject
template <class M> inline uint32_t default_object(ppu_context* ctx, uint32_t sp, uint32_t cls)
{
    if (const uint32_t d = M::r32(cls + 0xEC)) return d;
    ctx->gpr[1] = sp;
    ctx->gpr[3] = cls;
    ctx->gpr[4] = 0;
    D3_CALL(M, ctx, 00031748);
    return (uint32_t)ctx->gpr[3];
}
// class'Name'.static... and default...: the class's default object takes the object's place
template <class M, class S> inline uint32_t op_class_context(ppu_context* ctx, uint32_t sp, uint32_t obj, uint32_t fr, uint32_t code, S& out)
{
    const uint32_t nsp = sp - 0xB0;
    ToWord cls{ 0, nsp + 0x70 };
    code = step<M>(ctx, nsp, obj, fr, code, cls);
    if (__builtin_expect(cls.v != 0, 1)) return step<M>(ctx, nsp, default_object<M>(ctx, nsp, cls.v), fr, code + 11, out);
    out.template spill<M>();
    code = context_none<M>(ctx, nsp, fr, code, out.ea, true);
    out.template reload<M>();
    return code;
}
template <class M, class S> inline uint32_t op_default(ppu_context* ctx, uint32_t sp, uint32_t obj, uint32_t, uint32_t code, S& out)
{
    const uint32_t nsp = sp - 0x80;
    uint32_t prop = M::r32(code + 4), from = obj;
    M::w32(kGProperty, prop);
    if (!(M::r64(obj + oFlags) & 0x200)) {
        from = M::r32(obj + oArchetype);
        if ((int32_t)M::r32(prop + pOffset) >= (int32_t)M::r32(M::r32(from + oClass) + sSize)) {
            from = default_object<M>(ctx, nsp, M::r32(obj + oClass));
            prop = M::r32(kGProperty);
        }
    }
    const uint32_t at = from + M::r32(prop + pOffset);
    M::w32(kGPropObject, 0);
    M::w32(kGPropAddr, at);
    if (out.wanted()) copy_value<M>(ctx, nsp, prop, out, at);
    return code + 8;
}
// A result that is not wanted: worked out, and destroyed.
template <class M> __attribute__((noinline)) uint32_t op_eat_result(ppu_context* ctx, uint32_t sp, uint32_t fr, uint32_t code)
{
    const uint32_t prop = M::r32(code + 4), n = M::r32(prop + pDim) * M::r32(prop + pElementSize);
    uint32_t r1 = sp - 0xB0, buf = 0;
    if (n) {
        r1 -= (((n + 7) & ~7u) + 127) & ~15u;
        buf = r1 + 112;
        M::fill(buf, 0, n);
    }
    ToMem to{ buf };
    code = step<M>(ctx, r1, M::r32(fr + fObject), fr, code + 8, to);
    destroy_value<M>(ctx, r1, prop, buf);
    return code;
}
// "text": one byte a character. Says whether it was done (not a long one).
template <class M> __attribute__((noinline)) bool string_const(ppu_context* ctx, uint32_t sp, uint32_t& code, uint32_t out)
{
    const uint32_t f = sp - 0x1C0;
    uint8_t c[128];
    uint32_t n = 0;
    do {
        if (n == 128) return false;
        c[n] = M::r8(code + n);
    } while (c[n++]);
    const uint32_t m = n > 1 ? n : 0;                        // an empty one has no block
    code += n;
    uint32_t tmp = 0;
    uint16_t w[128];
    for (uint32_t i = 0; i < n; i++) w[i] = __builtin_bswap16(c[i]);
    if (m) {
        tmp = guest_realloc<M>(ctx, f, 0, m * 2);
        M::wr(tmp, w, m * 2);
    }
    set_string<M>(ctx, f, out, m, tmp);
    if (tmp) guest_free<M>(ctx, f, tmp);
    return true;
}
// TArray's slack for characters that did not fit
inline int32_t string_room(int32_t n, int32_t max)
{
    if (n <= 0) return 0;
    if (n <= 4 && max == 0) return 4;
    if (n <= 6 && max == 0) return 6;
    const int32_t t = (int32_t)((uint32_t)n * 3u);
    const int32_t r = (int32_t)((uint32_t)n + (uint32_t)(t / 8) + 16u);
    return n <= r ? r : 0x7FFFFFFF;
}
// A native function's argument that it changes: where it is. `buffer`: a place in its frame.
template <class M> inline uint32_t reference(ppu_context* ctx, uint32_t f, uint32_t fr, uint32_t& code, uint32_t buffer)
{
    M::w32(buffer, 0);
    M::w32(kGPropAddr, 0);
    ToMem to{ buffer };
    code = step<M>(ctx, f, M::r32(fr + fObject), fr, code, to);
    if (const uint32_t o = M::r32(kGPropObject)) {           // told always; an actor looks itself whether the variable is replicated
        const uint32_t p = M::r32(kGProperty);
        if (slot_code<M>(o, vNotify) != kFnActorNotify || (p && (M::r32(p + pFlags) & CPF_Net))) notify<M>(ctx, f, o, p);
    }
    const uint32_t at = M::r32(kGPropAddr);
    return at ? at : buffer;
}
// ++x, --x, x++, x--
template <class M, class S> inline uint32_t op_count(ppu_context* ctx, uint32_t sp, uint32_t fr, uint32_t code, S& out, uint32_t by, bool before)
{
    const uint32_t f = sp - 0x90, at = reference<M>(ctx, f, fr, code, f + 0x70), v = M::r32(at);
#ifdef DOD3_SCRIPT_POST_DEC
    // Postfix still returns the old value. Never suppress the scratch fallback.
    if (!M::overlay && !before && by == 0xFFFFFFFFu && at != f + 0x70 && dod3_keep_post_dec(M::r32(kGProperty))) {
        out.template w32<M>(v);
        return code + 1;
    }
#endif
    M::w32(at, v + by);
    out.template w32<M>(before ? v + by : v);
    return code + 1;
}
// x += y and the like, four bytes
template <class M, class S, class F> inline uint32_t op_assign(ppu_context* ctx, uint32_t sp, uint32_t fr, uint32_t code, S& out, F f)
{
    const uint32_t nsp = sp - 0xA0, at = reference<M>(ctx, nsp, fr, code, nsp + 0x70);
    ToWord v{ 0, nsp + 0x74 };
    code = step<M>(ctx, nsp, M::r32(fr + fObject), fr, code, v);
    const uint32_t r = f(M::r32(at), v.v);
    M::w32(at, r);
    out.template w32<M>(r);
    return code + 1;
}
// x / y
template <class M, class S> inline uint32_t op_divide(ppu_context* ctx, uint32_t sp, uint32_t fr, uint32_t code, S& out)
{
    const uint32_t nsp = sp - 0xA0;
    ToWord a{ 0, nsp + 0x70 };
    code = step<M>(ctx, nsp, M::r32(fr + fObject), fr, code, a);
    ToWord b{ 0, nsp + 0x74 };
    code = step<M>(ctx, nsp, M::r32(fr + fObject), fr, code, b) + 1;
    if (__builtin_expect(as_float(b.v) == 0.0f, 0)) {
        M::w32(fr + fCode, code);
        warn<M>(ctx, nsp, fr, 0x0159D7BC, 0);                // "Divide by zero"
        code = M::r32(fr + fCode);
    }
    const float x = as_float(a.v), y = as_float(b.v);
    out.template w32<M>(nan_rule(x, y, x / y));
    return code;
}
// A string argument in a frame
template <class M> inline void string_argument(ppu_context* ctx, uint32_t f, uint32_t fr, uint32_t& code, uint32_t s)
{
    M::w32(s, 0);
    M::w32(s + 4, 0);
    M::w32(s + 8, 0);
    ToMem to{ s };
    code = step<M>(ctx, f, M::r32(fr + fObject), fr, code, to);
}
template <class M> inline void drop_string(ppu_context* ctx, uint32_t f, uint32_t s)
{
    if (const uint32_t p = M::r32(s)) guest_free<M>(ctx, f, p);
}
// a == b and a != b of strings
template <class M, class S> inline uint32_t op_strings(ppu_context* ctx, uint32_t sp, uint32_t fr, uint32_t code, S& out, bool equal)
{
    const uint32_t f = sp - 0xB0, sa = f + 0x70, sb = f + 0x7C;
    string_argument<M>(ctx, f, fr, code, sa);
    string_argument<M>(ctx, f, fr, code, sb);
    uint32_t a = M::r32(sa + 4) ? M::r32(sa) : (uint32_t)kEmptyString, b = M::r32(sb + 4) ? M::r32(sb) : (uint32_t)kEmptyString;
    uint32_t x, y;
    while ((x = M::r16(a)) == (y = M::r16(b)) && x) a += 2, b += 2;
    out.template w32<M>((x == y) == equal);
    drop_string<M>(ctx, f, sb);
    drop_string<M>(ctx, f, sa);
    return code + 1;
}
template <class M, class S> inline uint32_t op_length(ppu_context* ctx, uint32_t sp, uint32_t fr, uint32_t code, S& out)
{
    const uint32_t f = sp - 0x90, s = f + 0x70;
    string_argument<M>(ctx, f, fr, code, s);
    const uint32_t n = M::r32(s + 4);
    out.template w32<M>(n ? n - 1 : 0);
    drop_string<M>(ctx, f, s);
    return code + 1;
}
// Mid(s, from, count)
template <class M> __attribute__((noinline)) uint32_t op_mid(ppu_context* ctx, uint32_t sp, uint32_t fr, uint32_t code, uint32_t out)
{
    const uint32_t f = sp - 0xC0, s = f + 0x84;
    string_argument<M>(ctx, f, fr, code, s);
    ToWord from{ 0, f + 0x70 };
    code = step<M>(ctx, f, M::r32(fr + fObject), fr, code, from);
    M::w32(kRuntimeFlags, M::r32(kRuntimeFlags) & ~2u);
    ToWord count{ 0x7FFFFFFF, f + 0x74 };
    M::w32(f + 0x74, 0x7FFFFFFF);                            // (left out: nothing is written)
    code = step<M>(ctx, f, M::r32(fr + fObject), fr, code, count) + 1;
    const uint32_t num = M::r32(s + 4), len = num ? num - 1 : 0, data = num ? M::r32(s) : (uint32_t)kEmptyString;
    const uint32_t end = count.v + from.v, a = len > from.v ? from.v : len;
    const uint32_t b = end < a ? a : end < len ? end : len, n = b - a, room = n ? n + 1 : 0;
    uint32_t part = 0;
    if (room) {
        part = guest_realloc<M>(ctx, f, 0, room * 2);
        uint32_t i = 0;
        for (uint32_t c; i < n && (c = M::r16(data + a * 2 + i * 2)); i++) M::w16(part + i * 2, (uint16_t)c);
        for (; i <= n; i++) M::w16(part + i * 2, 0);
    }
    set_string<M>(ctx, f, out, room, part);
    if (part) guest_free<M>(ctx, f, part);
    drop_string<M>(ctx, f, s);
    return code;
}
// s $= t
template <class M> __attribute__((noinline)) uint32_t op_append(ppu_context* ctx, uint32_t sp, uint32_t fr, uint32_t code, uint32_t out)
{
    const uint32_t f = sp - 0xB0, own = f + 0x70, t = f + 0x7C;
    M::w32(own + 4, 0);
    M::w32(own + 8, 0);
    const uint32_t s = reference<M>(ctx, f, fr, code, own);
    string_argument<M>(ctx, f, fr, code, t);
    code++;
    if (const uint32_t m = M::r32(t + 4)) {
        const uint32_t had = M::r32(s + 4), n = had ? had + m - 1 : m, at = had ? had - 1 : 0;
        const int32_t room = (int32_t)M::r32(s + 8);
        M::w32(s + 4, n);
        if ((int32_t)n > room) {
            const uint32_t p = M::r32(s), r = (uint32_t)string_room((int32_t)n, room);
            M::w32(s + 8, r);
            if (p | r) M::w32(s, guest_realloc<M>(ctx, f, p, r * 2));
        }
        M::move(M::r32(s) + at * 2, M::r32(t), M::r32(t + 4) * 2);
    }
    if (out != s) {
        const uint32_t n = M::r32(s + 4), had = M::r32(out);
        M::w32(out + 8, n);
        M::w32(out + 4, n);
        if (had | n) {
            const uint32_t p = guest_realloc<M>(ctx, f, had, n * 2);
            M::w32(out, p);
            if (const uint32_t k = M::r32(out + 4)) M::move(p, M::r32(s + 4) ? M::r32(s) : (uint32_t)kEmptyString, k * 2);
        }
    }
    drop_string<M>(ctx, f, t);
    drop_string<M>(ctx, f, own);
    return code;
}

// An opcode that is not in this file, by its place in a table of functions
template <class M, class S> inline uint32_t outside(ppu_context* ctx, uint32_t sp, uint32_t obj, uint32_t fr, uint32_t code, S& out, uint32_t entry)
{
    out.template spill<M>();
    M::w32(fr + fCode, code);
    uint32_t d = M::r32(entry);
    const uint32_t self = obj + M::r32(entry + 4);
    if (d & 1) d = M::r32(M::r32(self) + d - 1);
    const uint32_t f = M::r32(d);
    ctx->gpr[3] = self;
    ctx->gpr[4] = fr;
    ctx->gpr[5] = out.ea;
    call_code<M>(ctx, sp, f);
    out.template reload<M>();
    return M::r32(fr + fCode);
}
// An int written as text: FString::Printf("%i") (the format at 0x0159D774), with the blocks of memory it takes and gives back on the way.
template <class M> __attribute__((noinline)) void int_to_string(ppu_context* ctx, uint32_t sp, uint32_t v, uint32_t out)
{
    const uint32_t f = sp - 0xA0, f2 = f - 0x1A0 - 0xB0, f3 = f2 - 0xE0, format = 0x0159D774;
    uint8_t d[24];
    uint32_t n = 0, u = (int32_t)v < 0 ? 0u - v : v;
    char t[12];
    int k = 0;
    do t[k++] = (char)('0' + u % 10); while (u /= 10);
    if ((int32_t)v < 0) t[k++] = '-';
    while (k) {
        d[n++] = 0;
        d[n++] = (uint8_t)t[--k];
    }
    d[n++] = 0;
    d[n++] = 0;
    const uint32_t copy = guest_realloc<M>(ctx, f2, 0, 6);
    M::move(copy, format, 6);
    const uint32_t tmp = guest_realloc<M>(ctx, f3, 0, 8);
    M::move(tmp, copy, 6);
    const uint32_t with = guest_realloc<M>(ctx, f3, 0, 6);
    M::move(with, tmp, 6);
    guest_free<M>(ctx, f3, tmp);
    if (with) guest_free<M>(ctx, f2, with);
    if (copy) guest_free<M>(ctx, f2, copy);
    const uint32_t s = guest_realloc<M>(ctx, f - 0x1A0, 0, n);
    M::wr(s, d, n);
    set_string<M>(ctx, f, out, n / 2, s);
    if (s) guest_free<M>(ctx, f, s);
}
template <class M, class S> inline uint32_t op_cast(ppu_context* ctx, uint32_t sp, uint32_t, uint32_t fr, uint32_t code, S& out)
{
    const uint32_t entry = kCasts + M::r8(code) * 8, obj = M::r32(fr + fObject), nsp = sp - 0x70 - 0x80;
    switch (M::r64(entry)) {
    case 0x0192D6F8ull << 32: {                              // a byte to an int
        ToWord v{ 0, nsp + 0x70 };
        code = step<M>(ctx, nsp, obj, fr, code + 1, v);
        out.template w32<M>(v.v >> 24);
        return code;
    }
    case 0x0192D728ull << 32: {                              // an int to a float
        ToWord v{ 0, nsp + 0x70 };
        code = step<M>(ctx, nsp, obj, fr, code + 1, v);
        out.template stvewx<M>(as_bits((float)(int32_t)v.v));
        return code;
    }
    case 0x0192D760ull << 32: {                              // a float to an int (vctsxs: cut, limited, 0 for NaN)
        ToWord v{ 0, nsp + 0x70 };
        code = step<M>(ctx, nsp, obj, fr, code + 1, v);
        const float f = as_float(v.v);
        out.template stvewx<M>(f != f ? 0u : f >= 2147483648.0f ? 0x7FFFFFFFu : f <= -2147483648.0f ? 0x80000000u : (uint32_t)(int32_t)f);
        return code;
    }
    }
    if (!S::word && M::r64(entry) == 0x0192D730ull << 32 && out.wanted() && M::r32(0x0159D774) == 0x00250069 && !M::r16(0x0159D778)) {
        const uint32_t f = sp - 0x70 - 0xA0;
        M::w32(f + 0x70, 0);
        ToWord v{ 0, f + 0x70 };
        code = step<M>(ctx, f, obj, fr, code + 1, v);
        int_to_string<M>(ctx, sp - 0x70, v.v, out.ea);
        return code;
    }
    return outside<M>(ctx, sp - 0x70, obj, fr, code + 1, out, entry);
}
// Two names
template <class M, class S> inline uint32_t op_names(ppu_context* ctx, uint32_t sp, uint32_t fr, uint32_t code, S& out, bool equal)
{
    const uint32_t nsp = sp - 0xA0;
    M::w64(nsp + 0x70, 0);
    ToMem a{ nsp + 0x70 };
    code = step<M>(ctx, nsp, M::r32(fr + fObject), fr, code, a);
    M::w64(nsp + 0x78, 0);
    ToMem b{ nsp + 0x78 };
    code = step<M>(ctx, nsp, M::r32(fr + fObject), fr, code, b);
    out.template w32<M>((M::r64(nsp + 0x70) == M::r64(nsp + 0x78)) == equal);
    return code + 1;
}
// array.Length, or the place of an array whose length is about to be set
template <class M, class S> inline uint32_t op_array_length(ppu_context* ctx, uint32_t sp, uint32_t obj, uint32_t fr, uint32_t code, S& out)
{
    M::w32(kGProperty, 0);
    ToMem nothing{ 0 };
    code = step<M>(ctx, sp - 0x80, obj, fr, code, nothing);
    M::w32(kGPropObject, obj);
    if (const uint32_t at = M::r32(kGPropAddr)) {
        if (out.wanted()) out.template w32<M>(M::r32(at + 4));
        else M::w32(kRuntimeFlags, M::r32(kRuntimeFlags) | 1);
    }
    return code;
}
// An index that is a plain int or a number: no effects. Says whether it is; `c` moves past it.
template <class M> inline bool plain_index(uint32_t fr, uint32_t& c, int32_t& index)
{
    switch (M::r8(c)) {
    case 0x00: case 0x01: {
        const bool local = M::r8(c) == 0;
        if (M::r64(kNatives + (local ? 0 : 8)) != (uint64_t)(local ? 0x0192D4C0 : 0x0192D4C8) << 32) return false;
        const uint32_t p = M::r32(c + 5);
        if (M::r32(p) != kVtInt || M::r32(p + pDim) != 1) return false;
        index = (int32_t)M::r32((local ? M::r32(fr + fLocals) : M::r32(fr + fObject)) + M::r32(p + pOffset));
        c += 9;
        return true;
    }
    case 0x1D:
        if (M::r64(kNatives + 0x1D * 8) != 0x0192D660ull << 32) return false;
        index = (int32_t)M::r32(c + 1);
        c += 5;
        return true;
    case 0x2C:
        if (M::r64(kNatives + 0x2C * 8) != 0x0192D6D0ull << 32) return false;
        index = M::r8(c + 1);
        c += 2;
        return true;
    case 0x25: case 0x26: {
        const uint32_t op = M::r8(c);
        if (M::r64(kNatives + op * 8) != (op == 0x25 ? 0x0192D6A0ull : 0x0192D6A8ull) << 32) return false;
        index = op == 0x26;
        c += 1;
        return true;
    }
    }
    return false;
}
// One element's value. `sp`: the stack pointer at the call.
template <class M, class S> inline void copy_element(ppu_context* ctx, uint32_t sp, uint32_t prop, uint32_t at, S& out)
{
    const uint32_t vt = M::r32(prop);
    if (vt == kVtInt || vt == kVtFloat || vt == kVtObject || vt == kVtClass) return out.template w32<M>(M::r32(at));
    out.template spill<M>();
    const uint32_t f = M::r32(M::r32(vt + vCopyOne));
    if (f == kFnStrCopyOne) {
        copy_string<M>(ctx, sp - 0x90, out.ea, at);
    } else {
        ctx->gpr[3] = prop;
        ctx->gpr[4] = out.ea;
        ctx->gpr[5] = at;
        ctx->gpr[6] = ctx->gpr[7] = ctx->gpr[8] = 0;
        call_code<M>(ctx, sp, f);
    }
    out.template reload<M>();
}
// array[index], when the index is a plain int and the array a plain variable, and the index is in it. These have no
// effects, so the rest can be left to the original from the start. Says whether it was done.
template <class M, class S> inline bool array_element(ppu_context* ctx, uint32_t sp, uint32_t obj, uint32_t fr, uint32_t& code, S& out)
{
    uint32_t c = code;
    int32_t index;
    if (!plain_index<M>(fr, c, index)) return false;
    const uint32_t op = M::r8(c);
    if (op > 1 || M::r64(kNatives + op * 8) != (uint64_t)(op ? 0x0192D4C8 : 0x0192D4C0) << 32) return false;
    const uint32_t prop = M::r32(c + 5);
    const uint32_t array = (op ? obj : M::r32(fr + fLocals)) + M::r32(prop + pOffset);
    if (!array || index < 0 || index >= (int32_t)M::r32(array + 4)) return false;
    const uint32_t inner = M::r32(prop + pStruct);
    const uint32_t at = M::r32(array) + (uint32_t)index * M::r32(inner + pElementSize);
    M::w32(kGProperty, prop);
    M::w32(kGPropObject, obj);
    M::w32(kGPropAddr, at);
    code = c + 9;
    if (out.wanted()) copy_element<M>(ctx, sp - 0x110, inner, at, out);
    return true;
}
// The same for an array of a fixed size.
template <class M, class S> inline bool fixed_element(ppu_context* ctx, uint32_t sp, uint32_t obj, uint32_t fr, uint32_t& code, S& out)
{
    uint32_t c = code;
    int32_t index;
    if (!plain_index<M>(fr, c, index)) return false;
    const uint32_t op = M::r8(c);
    if (op > 1 || M::r64(kNatives + op * 8) != (uint64_t)(op ? 0x0192D4C8 : 0x0192D4C0) << 32) return false;
    const uint32_t prop = M::r32(c + 5);
    if (!prop || index < 0 || index >= (int32_t)M::r32(prop + pDim)) return false;
    const uint32_t array = (op ? obj : M::r32(fr + fLocals)) + M::r32(prop + pOffset);
    if (!array) return false;
    const uint32_t at = array + (uint32_t)index * M::r32(prop + pElementSize);
    M::w32(kGProperty, prop);
    M::w32(kGPropObject, obj);
    M::w32(kGPropAddr, at);
    code = c + 9;
    if (out.wanted()) copy_element<M>(ctx, sp - 0xD0, prop, at, out);
    return true;
}
// switch (value) { case ...: }, when the values have at most four bytes. Says whether it was done.
template <class M> inline bool switch_small(ppu_context* ctx, uint32_t sp, uint32_t fr, uint32_t& code)
{
    const uint32_t prop = M::r32(code + 4), type = M::r8(code + 8);
    uint32_t size;
    if (prop) {
        const uint32_t cast = M::r32(M::r32(prop + oClass) + cCastFlags);
        size = cast & 0x8000 ? (M::r32(prop + pDim) * M::r32(prop + pElementSize)) & 0xFFFF : cast & 4 ? 1 : cast & 0x80000 ? 8 : 0;
        if (cast & 1) {
            if (!size && (cast & 0x80)) size = 4;
            if (cast & 0x4000) return false;                 // strings
        }
    } else {
        size = type == 0 ? 0 : type == 1 ? 1 : type >= 2 && type <= 4 ? 4 : 8;
    }
    if (size != 4 && size != 1) return false;
    const uint32_t nsp = sp - 0x8C0, shift = size == 4 ? 0 : 24;
    for (int i = 0; i < 3; i++) {                            // two strings, in the original
        M::w32(nsp + 0x474 + i * 4, 0);
        M::w32(nsp + 0x74 + i * 4, 0);
    }
    ToMem value{ nsp + 0x74 };
    uint32_t c = step<M>(ctx, nsp, M::r32(fr + fObject), fr, code + 9, value);
    for (;;) {
        const uint32_t next = M::r16(c + 1);
        c += 3;
        if (next == 0xFFFF) break;                           // default
        ToMem this_one{ nsp + 0x474 };
        c = step<M>(ctx, nsp, M::r32(fr + fObject), fr, c, this_one);
        if (!((M::r32(nsp + 0x74) ^ M::r32(nsp + 0x474)) >> shift)) break;
        c = M::r32(M::r32(fr + fNode) + sScript) + next;
    }
    code = c;
    return true;
}

// FFrame::Step. An opcode whose place in GNatives does not hold the function this file stands for goes the long way.
#define OP(NUMBER, DESCRIPTOR)                                                                               case NUMBER:                                                                                                 if (__builtin_expect(M::r64(kNatives + NUMBER * 8) != (uint64_t)DESCRIPTOR << 32, 0)) break;
template <class M, class S> uint32_t step(ppu_context* ctx, uint32_t sp, uint32_t obj, uint32_t fr, uint32_t code, S& out)
{
    const uint32_t op = M::r8(code);
    code++;
    switch (op) {
    OP(0x00, 0x0192D4C0) return op_local<M>(ctx, sp, obj, fr, code, out);
    OP(0x01, 0x0192D4C8) return op_instance<M>(ctx, sp, obj, fr, code, out);
    OP(0x06, 0x0192D5B0) return M::r32(M::r32(fr + fNode) + sScript) + M::r16(code);
    OP(0x07, 0x0192D5B8) return op_jump_if_not<M>(ctx, sp, obj, fr, code, out);
    OP(0x0B, 0x0192D268) return code;
    OP(0x0F, 0x0192D5D0) return op_let<M>(ctx, sp, fr, code);
    OP(0x02, 0x0192D4D0) return op_default<M>(ctx, sp, obj, fr, code, out);
    OP(0x0E, 0x0192D5E8) return op_eat_result<M>(ctx, sp, fr, code);
    OP(0x12, 0x0192DF10) return op_class_context<M>(ctx, sp, obj, fr, code, out);
    OP(0x1F, 0x0192D670)
        if (out.wanted() && !S::word && string_const<M>(ctx, sp, code, out.ea)) return code;
        break;
    OP(0x4A, 0x0192D590) {
        M::w32(kGPropObject, 0);
        M::w32(kGPropAddr, 0);
        M::w32(kGProperty, 0);
        M::w32(kRuntimeFlags, M::r32(kRuntimeFlags) | 2);
        return code;
    }
    OP(0x05, 0x0192D5A0)
        if (switch_small<M>(ctx, sp, fr, code)) return code;
        break;
    OP(0x10, 0x0192D500)
        if (array_element<M>(ctx, sp, obj, fr, code, out)) return code;
        break;
    OP(0x1A, 0x0192D4F8)
        if (fixed_element<M>(ctx, sp, obj, fr, code, out)) return code;
        break;
    OP(0x14, 0x0192D5D8) return op_let_bool<M>(ctx, sp, fr, code);
    OP(0x16, 0x0192D568) M::w32(kGPropObject, 0); return code - 1;
    OP(0x17, 0x0192D5F0) out.template w32<M>(obj); return code;
    OP(0x19, 0x0192D5F8) return op_context<M>(ctx, sp, obj, fr, code, out);
    OP(0x1B, 0x0192D600) return op_virtual_function<M>(ctx, sp, obj, fr, code, out);
    OP(0x1C, 0x0192D608) return op_final_function<M>(ctx, sp, obj, fr, code, out);
    OP(0x1D, 0x0192D660) out.template w32<M>(M::r32(code)); return code + 4;
    OP(0x1E, 0x0192D668) out.template w32<M>(M::r32(code)); return code + 4;
    OP(0x20, 0x0192D680) out.template w32<M>(M::r32(code + 4)); return code + 8;
    OP(0x21, 0x0192D690) {
        const uint32_t a = M::r32(code), b = M::r32(code + 4);
        out.template w32<M>(a);
        M::w32(out.ea + 4, b);
        return code + 8;
    }
    OP(0x24, 0x0192D698) out.template w8<M>(M::r8(code)); return code + 1;
    OP(0x25, 0x0192D6A0) out.template w32<M>(0); return code;
    OP(0x28, 0x0192D6A0) out.template w32<M>(0); return code;
    OP(0x2A, 0x0192D6A0) out.template w32<M>(0); return code;
    OP(0x26, 0x0192D6A8) out.template w32<M>(1); return code;
    OP(0x27, 0x0192D6B0) out.template w32<M>(1); return code;
    OP(0x2C, 0x0192D6D0) out.template w32<M>(M::r8(code)); return code + 1;
    OP(0x2D, 0x0192D560) return op_bool_variable<M>(ctx, sp, obj, fr, code, out);
    OP(0x2E, 0x0192D6D8) return op_dynamic_cast<M>(ctx, sp, obj, fr, code, out);
    OP(0x35, 0x0192D638) return op_struct_member<M>(ctx, sp, obj, fr, code, out);
    OP(0x36, 0x0192D508) return op_array_length<M>(ctx, sp, obj, fr, code, out);
    OP(0x38, 0x0192D6E8) return op_cast<M>(ctx, sp, obj, fr, code, out);
    OP(0x45, 0x0192DEF8) return op_conditional<M>(ctx, sp, obj, fr, code, out);
    OP(0x48, 0x0192D4D8) return op_local_out<M>(ctx, sp, obj, fr, code, out);
    OP(0x60, 0x0192DFE0) return outside<M>(ctx, sp - 0x70, obj, fr, code + 1, out, kNatives + (0x000 | M::r8(code)) * 8);
    OP(0x61, 0x0192DFE8)
        if (M::r8(code) == 0x42 && !S::word && out.wanted() && M::r64(kNatives + 0x142 * 8) == 0x0192DD40ull << 32)
            return op_append<M>(ctx, sp - 0x70, fr, code + 1, out.ea);
        return outside<M>(ctx, sp - 0x70, obj, fr, code + 1, out, kNatives + (0x100 | M::r8(code)) * 8);
    OP(0x62, 0x0192DFF0) return outside<M>(ctx, sp - 0x70, obj, fr, code + 1, out, kNatives + (0x200 | M::r8(code)) * 8);
    OP(0x63, 0x0192DFF8) return outside<M>(ctx, sp - 0x70, obj, fr, code + 1, out, kNatives + (0x300 | M::r8(code)) * 8);
    OP(0x64, 0x0192E000) return outside<M>(ctx, sp - 0x70, obj, fr, code + 1, out, kNatives + (0x400 | M::r8(code)) * 8);
    OP(0x65, 0x0192E008) return outside<M>(ctx, sp - 0x70, obj, fr, code + 1, out, kNatives + (0x500 | M::r8(code)) * 8);
    OP(0x66, 0x0192E010) return outside<M>(ctx, sp - 0x70, obj, fr, code + 1, out, kNatives + (0x600 | M::r8(code)) * 8);
    OP(0x67, 0x0192E018) return outside<M>(ctx, sp - 0x70, obj, fr, code + 1, out, kNatives + (0x700 | M::r8(code)) * 8);
    OP(0x68, 0x0192E020) return outside<M>(ctx, sp - 0x70, obj, fr, code + 1, out, kNatives + (0x800 | M::r8(code)) * 8);
    OP(0x69, 0x0192E028) return outside<M>(ctx, sp - 0x70, obj, fr, code + 1, out, kNatives + (0x900 | M::r8(code)) * 8);
    OP(0x6A, 0x0192E030) return outside<M>(ctx, sp - 0x70, obj, fr, code + 1, out, kNatives + (0xA00 | M::r8(code)) * 8);
    OP(0x6B, 0x0192E038) return outside<M>(ctx, sp - 0x70, obj, fr, code + 1, out, kNatives + (0xB00 | M::r8(code)) * 8);
    OP(0x6C, 0x0192E040) return outside<M>(ctx, sp - 0x70, obj, fr, code + 1, out, kNatives + (0xC00 | M::r8(code)) * 8);
    OP(0x6D, 0x0192E048) return outside<M>(ctx, sp - 0x70, obj, fr, code + 1, out, kNatives + (0xD00 | M::r8(code)) * 8);
    OP(0x6E, 0x0192E050) return outside<M>(ctx, sp - 0x70, obj, fr, code + 1, out, kNatives + (0xE00 | M::r8(code)) * 8);
    OP(0x6F, 0x0192E058) return outside<M>(ctx, sp - 0x70, obj, fr, code + 1, out, kNatives + (0xF00 | M::r8(code)) * 8);
    OP(0x81, 0x0192DA28) return op_not<M>(ctx, sp, obj, fr, code, out);
    OP(0x82, 0x0192DA40) return op_and_or<M, S, false>(ctx, sp, obj, fr, code, out);
    OP(0x83, 0x0192DA48) return op_binary<M>(ctx, sp, fr, code, out, [](uint32_t a, uint32_t b) -> uint32_t { return (a != 0) != (b != 0); });
    OP(0x84, 0x0192DA50) return op_and_or<M, S, true>(ctx, sp, obj, fr, code, out);
    OP(0x72, 0x0192DB10) return op_binary<M>(ctx, sp, fr, code, out, [](uint32_t a, uint32_t b) -> uint32_t { return a == b; });
    OP(0x9A, 0x0192DB10) return op_binary<M>(ctx, sp, fr, code, out, [](uint32_t a, uint32_t b) -> uint32_t { return a == b; });
    OP(0x77, 0x0192DB18) return op_binary<M>(ctx, sp, fr, code, out, [](uint32_t a, uint32_t b) -> uint32_t { return a != b; });
    OP(0x9B, 0x0192DB18) return op_binary<M>(ctx, sp, fr, code, out, [](uint32_t a, uint32_t b) -> uint32_t { return a != b; });
    OP(0x92, 0x0192DAC8) return op_binary<M>(ctx, sp, fr, code, out, [](uint32_t a, uint32_t b) -> uint32_t { return a + b; });
    OP(0x93, 0x0192DAD0) return op_binary<M>(ctx, sp, fr, code, out, [](uint32_t a, uint32_t b) -> uint32_t { return a - b; });
    OP(0x96, 0x0192DAF0) return op_binary<M>(ctx, sp, fr, code, out, [](uint32_t a, uint32_t b) -> uint32_t { return (int32_t)a < (int32_t)b; });
    OP(0x97, 0x0192DAF8) return op_binary<M>(ctx, sp, fr, code, out, [](uint32_t a, uint32_t b) -> uint32_t { return (int32_t)a > (int32_t)b; });
    OP(0x98, 0x0192DB00) return op_binary<M>(ctx, sp, fr, code, out, [](uint32_t a, uint32_t b) -> uint32_t { return (int32_t)a <= (int32_t)b; });
    OP(0x99, 0x0192DB08) return op_binary<M>(ctx, sp, fr, code, out, [](uint32_t a, uint32_t b) -> uint32_t { return (int32_t)a >= (int32_t)b; });
    OP(0xAB, 0x0192DBB0) return op_binary_f<M>(ctx, sp, fr, code, out, [](float a, float b) { return nan_rule(a, b, a * b); });
    OP(0xAE, 0x0192DBC8) return op_binary_f<M>(ctx, sp, fr, code, out, [](float a, float b) { return nan_rule(a, b, a + b); });
    OP(0xAF, 0x0192DBD0) return op_binary_f<M>(ctx, sp, fr, code, out, [](float a, float b) { return nan_rule(a, b, a - b); });
    OP(0xB0, 0x0192DBD8) return op_binary_f<M>(ctx, sp, fr, code, out, [](float a, float b) -> uint32_t { return !(a >= b); });
    OP(0xB1, 0x0192DBE0) return op_binary_f<M>(ctx, sp, fr, code, out, [](float a, float b) -> uint32_t { return !(a <= b); });
    OP(0xB2, 0x0192DBE8) return op_binary_f<M>(ctx, sp, fr, code, out, [](float a, float b) -> uint32_t { return !(a > b); });
    OP(0xB3, 0x0192DBF0) return op_binary_f<M>(ctx, sp, fr, code, out, [](float a, float b) -> uint32_t { return !(a < b); });
    OP(0xB4, 0x0192DBF8) return op_binary_f<M>(ctx, sp, fr, code, out, [](float a, float b) -> uint32_t { return a == b; });
    OP(0xB5, 0x0192DC00) return op_binary_f<M>(ctx, sp, fr, code, out, [](float a, float b) -> uint32_t { return !(a == b); });
    OP(0xA1, 0x0192DB48) return op_assign<M>(ctx, sp, fr, code, out, [](uint32_t a, uint32_t b) { return a + b; });
    OP(0xA2, 0x0192DB50) return op_assign<M>(ctx, sp, fr, code, out, [](uint32_t a, uint32_t b) { return a - b; });
    OP(0xA3, 0x0192DB58) return op_count<M>(ctx, sp, fr, code, out, 1, true);
    OP(0xA4, 0x0192DB60) return op_count<M>(ctx, sp, fr, code, out, 0xFFFFFFFFu, true);
    OP(0xA5, 0x0192DB68) return op_count<M>(ctx, sp, fr, code, out, 1, false);
    OP(0xA6, 0x0192DB70) return op_count<M>(ctx, sp, fr, code, out, 0xFFFFFFFFu, false);
    OP(0xAC, 0x0192DBB8) return op_divide<M>(ctx, sp, fr, code, out);
    OP(0x9C, 0x0192DB20) return op_binary<M>(ctx, sp, fr, code, out, [](uint32_t a, uint32_t b) -> uint32_t { return a & b; });
    OP(0x90, 0x0192DAB0) return op_binary<M>(ctx, sp, fr, code, out, [](uint32_t a, uint32_t b) -> uint32_t { return a * b; });
    OP(0xA9, 0x0192DBA0) {
        ToWord v{ 0, sp - 0x90 + 0x70 };
        code = step<M>(ctx, sp - 0x90, M::r32(fr + fObject), fr, code, v);
        out.template w32<M>((v.v ^ 0x80000000u) | ((v.v & 0x7FFFFFFFu) > 0x7F800000u ? 0x00400000u : 0));
        return code + 1;
    }
    OP(0xB6, 0x0192DC10) return op_assign<M>(ctx, sp, fr, code, out, [](uint32_t a, uint32_t b) { return nan_rule(as_float(a), as_float(b), as_float(a) * as_float(b)); });
    OP(0xB8, 0x0192DC20) return op_assign<M>(ctx, sp, fr, code, out, [](uint32_t a, uint32_t b) { return nan_rule(as_float(a), as_float(b), as_float(a) + as_float(b)); });
    OP(0xB9, 0x0192DC28) return op_assign<M>(ctx, sp, fr, code, out, [](uint32_t a, uint32_t b) { return nan_rule(as_float(a), as_float(b), as_float(a) - as_float(b)); });
    OP(0x7A, 0x0192DD28) return op_strings<M>(ctx, sp, fr, code, out, true);
    OP(0x7B, 0x0192DD30) return op_strings<M>(ctx, sp, fr, code, out, false);
    OP(0x7F, 0x0192DD68)
        if (!S::word && out.wanted()) return op_mid<M>(ctx, sp, fr, code, out.ea);
        break;
    OP(0x7D, 0x0192DD58) return op_length<M>(ctx, sp, fr, code, out);
    OP(0xF2, 0x0192DA30) return op_binary<M>(ctx, sp, fr, code, out, [](uint32_t a, uint32_t b) -> uint32_t { return (a != 0) == (b != 0); });
    OP(0xF3, 0x0192DA38) return op_binary<M>(ctx, sp, fr, code, out, [](uint32_t a, uint32_t b) -> uint32_t { return (a != 0) != (b != 0); });
    OP(0xFE, 0x0192DED8) return op_names<M>(ctx, sp, fr, code, out, true);
    OP(0xFF, 0x0192DEE0) return op_names<M>(ctx, sp, fr, code, out, false);
    }
    return outside<M>(ctx, sp, obj, fr, code, out, kNatives + op * 8);
}
#undef OP

}  // namespace d3vm
