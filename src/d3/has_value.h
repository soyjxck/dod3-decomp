// UProperty::HasValue(Value, PortFlags) for every kind of property: is this value anything but zero? A struct asks each of
// its properties, and the structs inside it, here without a call. The port flag 0x80 (a localized text) is asked for with
// the game's own functions.
#pragma once
#include "d3/script_vm.h"

namespace d3hv {

enum : uint32_t {
    kVtBool = 0x01636BA0, kVtComponent = 0x01637080, kVtInterface = 0x016373C0, kVtStr = 0x01637700, kVtArray = 0x016378A0,
    kVtMap = 0x01637A40, kVtDelegate = 0x01637D80,
    pPropertyLink = 0x58,         // UProperty: the next property of the struct,
    sPropertyLink = 0x60,         // UStruct: the first
    kZero = 0x0008B6F0,           // 0.0f, beside the code
    vHasValue = 0x160,
    kLocalized = 0x80,
};

// The struct of property `prop`, at `at`. `sp` is r1 in the function that asks.
template <class M> bool struct_has_value(ppu_context* ctx, uint32_t sp, uint32_t prop, uint32_t at, uint64_t flags)
{
    const uint32_t nsp = sp - 0x90;
    uint32_t p = M::r32(M::r32(prop + d3vm::pStruct) + sPropertyLink);
    for (; p; p = M::r32(p + pPropertyLink)) {
        int32_t dim = (int32_t)M::r32(p + d3vm::pDim);
        uint32_t v = at + M::r32(p + d3vm::pOffset);
        for (int32_t i = 0;;) {
            switch (flags & kLocalized ? 0u : M::r32(p)) {
            case d3vm::kVtFloat:
                if (!(d3_rf<M>(v) == d3_rf<M>(kZero))) return true;
                break;
            case d3vm::kVtInt: case d3vm::kVtObject: case kVtComponent: case d3vm::kVtClass:
                if (M::r32(v)) return true;
                break;
            case kVtBool:
                if (M::r32(v) & M::r32(p + d3vm::pMask)) return true;
                break;
            case d3vm::kVtByte:
                if (M::r8(v)) return true;
                break;
            case d3vm::kVtName:
                if (M::r64(v)) return true;
                break;
            case kVtArray:
                if ((int32_t)M::r32(v + 4) > 0) return true;
                break;
            case kVtStr:
                if (const uint32_t n = M::r32(v + 4))
                    if ((int32_t)(n - 1) > 0) return true;
                break;
            case kVtInterface:
                if (M::r32(v) && M::r32(v + 4)) return true;
                break;
            case kVtDelegate:
                if (M::r64(v + 4)) return true;
                break;
            case kVtMap:
                break;
            case d3vm::kVtStruct:
                if (struct_has_value<M>(ctx, nsp, p, v, flags)) return true;
                break;
            default:
                ctx->gpr[3] = p;
                ctx->gpr[4] = v;
                ctx->gpr[5] = flags;
                d3vm::call_code<M>(ctx, nsp, d3vm::slot_code<M>(p, vHasValue));
                if ((uint32_t)ctx->gpr[3]) return true;
                if (dim > 0) dim = (int32_t)M::r32(p + d3vm::pDim);
            }
            if (++i >= dim) break;                           // a property with no elements counts as one of one
            v = at + M::r32(p + d3vm::pOffset) + (uint32_t)i * M::r32(p + d3vm::pElementSize);
        }
    }
    return false;
}

}  // namespace d3hv
