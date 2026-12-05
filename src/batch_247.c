#include "batch.h"

void level2p_sub_8007BC3C(uint32 unused_owner, uint32 state, uint32 controller)
{
    uint32 axis, field, bound, center, divisor, value, decay, numerator, quotient, magnitude, raw_limit, result;
    sint32 signed_limit;
    FUNCTION_MARKER(0x8007BC3C, "LEVEL2P.BIN");

    for (axis = 0; axis < 2; ++axis) {
        field = axis ? 0x7F8 : 0x804;
        bound = axis ? 0x68A : 0x688;
        center = axis ? 71 : 256;
        divisor = level2p_sub_800700F8(controller, axis ? 2 : 3);
        value = r_u32(state + field);
        decay = (uint32)((sint32)(value * 3) >> 2);
        numerator = axis ? decay * 60 : decay << 8;
        if (!divisor) {
            draft_fail_fast("Original reticle division BREAK 7", axis ? 0x8007BD20 : 0x8007BC88);
            return;
        }
        if (divisor == 0xFFFFFFFF && numerator == 0x80000000) {
            draft_fail_fast("Original reticle division BREAK 6", axis ? 0x8007BD38 : 0x8007BCA0);
            return;
        }
        quotient = (uint32)((sint32)numerator / (sint32)divisor);
        w_u32(state + field, decay);
        magnitude = sub_8001573C((uint32)(sint32)(sint16)quotient);
        signed_limit = r_s16(state + bound);
        raw_limit = r_u16(state + bound);
        result = quotient + center;
        if (signed_limit < (sint32)magnitude) {
            value = r_u32(state + field);
            result = (sint32)value > 0 ? raw_limit + center : center - raw_limit;
        }
        w_u16(state + (axis ? 0x80E : 0x80C), result);
    }
}

uint32 level2p_sub_8007BD98(uint32 owner, uint32 state, uint32 controller)
{
    uint32 flags, value, shift, current, ceiling, gap;
    FUNCTION_MARKER(0x8007BD98, "LEVEL2P.BIN");
    flags = r_u32(owner + 0xC);
    w_u32(owner + 0x21C, 0);
    w_u32(owner + 0x200, 0);
    w_u32(owner + 0xC, flags & 0xFFFFFFDF);
    value = level2p_sub_8007013C(controller, 0, 1);
    value = (uint32)((sint32)value >> 1);
    if (!value && r_s8(0x8008FE58 + controller)) {
        value = sub_800706F4(controller, 0, 1);
        value = (uint32)((sint32)value >> 1);
    }
    flags = r_u32(state + 0x72C);
    if (flags & 0x800) {
        shift = r_s16(state + 0x76A);
        value = (uint32)((sint32)value >> (shift & 31));
    }
    if ((sint32)value < 0) {
        level2p_sub_8006F44C(owner);
        w_u32(owner + 0x21C, value);
        flags = r_u32(state);
        w_u32(state, flags | 4);
        return 1;
    }
    if ((sint32)value > 0) {
        current = r_u32(owner + 0x210);
        ceiling = r_u32(owner + 0x208);
        if ((sint32)current < (sint32)ceiling) {
            gap = ceiling - current;
            if ((sint32)value < (sint32)gap) gap = value;
            w_u32(owner + 0x21C, gap);
            flags = r_u32(state);
            w_u32(state, flags | 8);
            return 1;
        }
    }
    w_u32(owner + 0x21C, 0);
    return 0;
}
