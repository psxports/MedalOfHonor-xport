#include "batch.h"

static uint32 peer_control_axis(uint32 controller, uint32 axis, uint32 fallback, uint32 state)
{
    uint32 value = level2p_sub_8007013C(controller, axis, 1);
    if (!value && r_s8(0x8008FE58 + controller)) {
        value = sub_800706F4(controller, axis, 1);
        if (!value && fallback && (fallback == 1 || (r_u32(state) & 0x20)))
            value = level2p_sub_80070748(controller, 0, 2, 1);
    }
    return value;
}

static uint32 peer_control_precision(uint32 value, uint32 flags)
{
    uint32 half = (uint32)((sint32)value >> 1);
    if (flags & 0x80000) return half - (uint32)((sint32)value >> 3);
    return half + (uint32)((sint32)value >> 4);
}

static uint32 peer_control_attenuate(uint32 value, uint32 flags)
{
    if (flags & 0x100000) value = (uint32)((sint32)value >> ((sint32)flags < 0 ? 2 : 1));
    return value;
}

static uint32 peer_control_scale(uint32 state, uint32 value)
{
    uint32 flags = r_u32(state);
    if (flags & 0x100) return (uint32)((sint32)value >> 3);
    if (r_u32(state + 0x844) < 2) {
        value = peer_control_precision(value, flags);
        flags = r_u32(state);
    }
    return peer_control_attenuate(value, flags);
}

static uint32 peer_control_divide(uint32 numerator, uint32 divisor, uint32 zero_pc, uint32 overflow_pc)
{
    if (!divisor) draft_fail_fast("Original input division BREAK 7", zero_pc);
    if (divisor == 0xFFFFFFFF && numerator == 0x80000000)
        draft_fail_fast("Original input division BREAK 6", overflow_pc);
    return (uint32)((sint32)numerator / (sint32)divisor);
}

static void peer_control_pitch(uint32 state, uint32 value)
{
    if (value) {
        value = r_u32(state + 0x7F4) - (uint32)((sint32)value >> 1);
        if ((sint32)value > 0x02AA0000) value = 0x02AA0000;
        if ((sint32)value < -0x02AA0000) value = 0xFD560000;
        w_u32(state + 0x7F4, value);
    }
}

static void peer_control_recenter(uint32 state)
{
    uint32 value, magnitude;
    value = r_u32(state + 0x7F4);
    magnitude = sub_8001DB60((uint32)((sint32)value >> 2));
    value = r_u32(state + 0x7F4);
    if ((sint32)magnitude > 0x27FFFF) value = (uint32)((sint32)(value * 7 + 1) >> 3);
    else value = (uint32)((sint32)(value * 3 + 1) >> 2);
    w_u32(state + 0x7F4, value);
}

void level2p_sub_8007BED8(uint32 owner, uint32 controller)
{
    uint32 state, handle, related, related_state, flags, value, first, second, third, handled = 0;
    uint32 mode, divisor, accumulator, numerator, quotient, magnitude, raw_limit, product, half, pitch, control_mode;
    sint32 signed_limit;
    FUNCTION_MARKER(0x8007BED8, "LEVEL2P.BIN");
    state = r_u32(owner + 0x388);
    handle = r_u32(state + 0xA0);
    related = handle ? r_u32(0x80099460 + (handle & 0xFFFF) * 4) : 0;
    flags = r_u32(state); related_state = r_u32(related + 0x388);
    w_u32(state, flags & 0xFFFFFFF3);
    if (!(flags & 0x20)) {
        if (r_u32(state + 4) & 0x20) {
            first = r_u32(state + 0x90); second = r_u32(state + 0x94); third = r_u32(state + 0x98);
            w_u32(owner + 0x20C, first); w_u32(owner + 0x210, second); w_u32(owner + 0x214, third);
            w_u32(state + 0x9C, 0);
            flags = r_u32(owner + 0xC); w_u32(owner + 0xC, flags | 0x20);
            flags = r_u32(owner + 0x10); w_u32(owner + 0x10, flags & 0xFFFFFFEF);
        }
        if (r_u32(state + 0x70)) handled = level2p_sub_8007BD98(owner, state, controller);
        if (!handled) {
            value = peer_control_axis(controller, 0, 0, state);
            flags = r_u32(state + 0x72C);
            if (flags & 0x800) {
                first = r_s16(state + 0x76A);
                value = (uint32)((sint32)value >> (first & 31));
            }
            w_u32(owner + 0x200, 0 - value);
        }
        value = peer_control_axis(controller, 1, 0, state);
        flags = r_u32(state + 0x72C);
        if (flags & 0x800) {
            first = r_s16(state + 0x76A);
            value = (uint32)((sint32)value >> (first & 31));
        }
        if (value && r_u32(state + 0x70)) {
            first = r_u32(owner + 0x21C); w_u32(owner + 0x21C, first + 0x1000);
        }
        w_u32(owner + 0x218, value);
    } else {
        if (!(r_u32(state + 4) & 0x20)) {
            first = r_u32(owner + 0x20C); second = r_u32(owner + 0x210); third = r_u32(owner + 0x214);
            w_u32(state + 0x90, first); w_u32(state + 0x94, second); w_u32(state + 0x98, third);
            first = r_u32(owner + 0xC); second = r_u32(owner + 0x10);
            w_u32(owner + 0xC, first & 0xFFFFFFDF); w_u32(owner + 0x10, second | 0x10);
        }
        w_u32(owner + 0x200, 0);
        value = peer_control_axis(controller, 1, 0, state);
        first = r_u32(state + 0x90); second = r_u32(owner + 0x20C); third = r_u32(owner + 0x1F0);
        w_u32(owner + 0x1F0, third + first - second);
        first = r_u32(state + 0x94); second = r_u32(owner + 0x214);
        w_u32(owner + 0x1F4, 0); w_u32(owner + 0x210, first);
        first = r_u32(state + 0x98); third = r_u32(owner + 0x1F8);
        w_u32(owner + 0x1F8, third + first - second);
        first = r_u32(state + 0x9C);
        value = (uint32)((sint32)(value * 2 + first * 3) >> 2);
        w_u32(owner + 0x218, value); w_u32(state + 0x9C, value);
    }
    flags = r_u32(state + 0x72C);
    if (flags & 0x400) { w_u32(owner + 0x218, 0); w_u32(owner + 0x200, 0); }
    mode = r_u32(state + 0x844);
    if (mode < 2) {
        if (mode != r_u32(state + 0x848)) {
            flags = r_u32(state); w_u32(state + 0x804, 0); w_u32(state, flags & 0x7FEFFFFF);
            w_u32(owner + 0x238, 0); w_u32(state + 0x7F8, 0); w_u32(owner + 0x234, 0);
        }
        if (level2p_sub_8006FDCC(controller, 7)) level2p_sub_8007BC3C(owner, state, controller);
        else {
            divisor = level2p_sub_800700F8(controller, 3);
            value = peer_control_axis(controller, 3, 0, state);
            flags = r_u32(state); value = peer_control_precision(value, flags);
            flags = r_u32(state); value = peer_control_attenuate(value, flags);
            first = r_u32(state + 0x804); accumulator = first + (uint32)((sint32)value >> 3);
            quotient = peer_control_divide(accumulator << 8, divisor, 0x8007C364, 0x8007C37C);
            w_u32(state + 0x804, accumulator);
            magnitude = sub_8001573C((uint32)(sint32)(sint16)quotient);
            signed_limit = r_s16(state + 0x688); raw_limit = r_u16(state + 0x688);
            if (signed_limit < (sint32)magnitude) {
                first = r_u32(state + 0x804); signed_limit = r_s16(state + 0x688);
                product = (uint32)signed_limit * divisor;
                if ((sint32)first > 0) w_u16(state + 0x80C, raw_limit + 256);
                else { w_u16(state + 0x80C, 256 - raw_limit); product = 0 - product; }
                if ((sint32)product < 0) product += 255;
                w_u32(state + 0x804, (uint32)((sint32)product >> 8));
                first = r_u32(state + 0x800); w_u32(state + 0x800, first + value);
                first = r_u32(owner + 0x22C); w_u32(owner + 0x22C, first + value);
            } else w_u16(state + 0x80C, quotient + 256);
            divisor = level2p_sub_800700F8(controller, 2);
            value = peer_control_axis(controller, 2, 1, state);
            flags = r_u32(state); value = peer_control_precision(value, flags);
            flags = r_u32(state); value = peer_control_attenuate(value, flags);
            first = r_u32(state + 0x7F8); accumulator = first + (uint32)((sint32)value >> 3);
            w_u32(state + 0x7F8, accumulator);
            numerator = accumulator * 60;
            quotient = peer_control_divide(numerator, divisor, 0x8007C55C, 0x8007C574);
            half = (uint32)((sint32)value >> 1);
            magnitude = sub_8001573C((uint32)(sint32)(sint16)quotient);
            signed_limit = r_s16(state + 0x68A); raw_limit = r_u16(state + 0x68A);
            if (signed_limit < (sint32)magnitude) {
                first = r_u32(state + 0x7F8); signed_limit = r_s16(state + 0x68A);
                product = (uint32)signed_limit * divisor;
                if ((sint32)first > 0) w_u16(state + 0x80E, raw_limit + 71);
                else { product = 0 - product; w_u16(state + 0x80E, 71 - raw_limit); }
                w_u32(state + 0x7F8, (uint32)((sint32)product / 60));
                first = r_u32(state + 0x7F4); w_u32(state + 0x7F4, first - half);
                first = r_u32(owner + 0x228); pitch = first - half; w_u32(owner + 0x228, pitch);
                first = r_u32(state + 0x7F4);
                if ((sint32)first > 0x02AA0000) {
                    w_u32(owner + 0x228, pitch + 0x02AA0000 - first);
                    w_u32(state + 0x7F4, 0x02AA0000); first = r_u32(state + 0x7F4);
                }
                if ((sint32)first < -0x02AA0000) {
                    second = r_u32(owner + 0x228);
                    w_u32(owner + 0x228, second - 0x02AA0000 - first); w_u32(state + 0x7F4, 0xFD560000);
                }
                level2p_sub_80078060(owner, state, related_state);
            } else w_u16(state + 0x80E, quotient + 71);
        }
        level2p_sub_8007ABB4(owner, state);
        w_u32(state + 0x848, mode);
        return;
    }
    if (mode != r_u32(state + 0x848)) {
        flags = r_u32(state); w_u32(state + 0x804, 0); w_u32(state, flags & 0x7FEFFFFF);
        w_u32(owner + 0x238, 0); w_u32(state + 0x7F8, 0); w_u32(owner + 0x234, 0);
        w_u16(state + 0x80C, mode == 5 ? 270 : 256); w_u16(state + 0x80E, mode == 5 ? 55 : 71);
    }
    value = peer_control_axis(controller, 3, 0, state);
    value = peer_control_scale(state, value);
    first = r_u32(state + 0x804);
    if (value + 0x10000 <= 0x20000) first = (uint32)((sint32)(first + 1) >> 4);
    else first = (uint32)((sint32)(first * 3 + value) >> 2);
    w_u32(state + 0x804, first);
    first = r_u32(state + 0x800); w_u32(state + 0x800, first + value);
    control_mode = level2p_sub_800707EC(controller);
    if (control_mode == 1) {
        if (level2p_sub_8006FDCC(controller, 7)) peer_control_recenter(state);
        else {
            value = peer_control_axis(controller, 2, 2, state);
            value = peer_control_scale(state, value);
            peer_control_pitch(state, value);
        }
    } else if (control_mode == 0) {
        if (level2p_sub_8006FE38(controller, 7)) {
            flags = r_u32(state); w_u32(state, flags ^ 0x10);
        }
        flags = r_u32(state);
        if (!(flags & 0x10)) {
            value = peer_control_axis(controller, 2, 2, state);
            first = r_u32(state + 0x7F4); w_u32(state + 0x7F4, (uint32)((sint32)(first * 3 - value) >> 2));
        }
    } else if (control_mode == 2) {
        if (level2p_sub_8006FE38(controller, 7)) {
            flags = r_u32(state); w_u32(state, flags ^ 0x10);
        }
        flags = r_u32(state);
        if (!(flags & 0x10)) {
            if (flags & 0x20) {
                value = peer_control_axis(controller, 2, 1, state);
                value = peer_control_scale(state, value);
                peer_control_pitch(state, value);
            } else peer_control_recenter(state);
        }
    }
    if (mode - 7 < 2) level2p_sub_8007ABB4(owner, state);
    else {
        first = r_u32(state + 0x7F4); w_u32(owner + 0x228, first);
        first = r_u32(state + 0x800); w_u32(owner + 0x22C, first);
    }
    level2p_sub_80078060(owner, state, related_state);
    w_u32(state + 0x848, mode);
}
