#include "batch.h"
#include <stdlib.h>

/* original SLUS_009.74, full Ghidra baseline and five MIPS instructions reviewed */
uint32 sub_8001573C(uint32 value)
{
    FUNCTION_MARKER(0x8001573Cu, "SLUS_009.74");
    return (sint32)value < 0 ? 0u - value : value;
}

/* original LEVEL.BIN, full Ghidra baseline and 87 MIPS instructions reviewed */
void level_sub_8007F084(uint32 object, uint32 state, uint32 controller)
{
    uint32 axis, divisor, value, decay, numerator, quotient, magnitude, limit, output;
    sint32 signed_limit;
    static const uint32 values[2][5] = {
        {3u, 0x188u, 256u, 0xB4u, 0x190u},
        {2u, 0x17Cu, 131u, 0xB6u, 0x192u}
    };

    FUNCTION_MARKER(0x8007F084u, "LEVEL.BIN");

    for (axis = 0u; axis < 2u; ++axis) {
        divisor = level_sub_800759EC(controller, values[axis][0]);
        value = r_u32(state + values[axis][1]);
        decay = (uint32)((sint32)(value * 3u) >> 2);
        numerator = decay * (axis ? 120u : 256u);
        if (!divisor || (divisor == 0xFFFFFFFFu && numerator == 0x80000000u)) abort();
        quotient = (uint32)((sint32)numerator / (sint32)divisor);
        w_u32(state + values[axis][1], decay);
        magnitude = sub_8001573C((uint32)(sint32)(sint16)quotient);
        signed_limit = r_s16(state + values[axis][3]);
        limit = r_u16(state + values[axis][3]);
        output = quotient + values[axis][2];
        if (signed_limit < (sint32)magnitude) {
            value = r_u32(state + values[axis][1]);
            output = (sint32)value > 0 ? limit + values[axis][2] : values[axis][2] - limit;
        }
        w_u16(state + values[axis][4], (uint16)output);
    }
}

/* original LEVEL.BIN, full Ghidra baseline and 72 MIPS instructions reviewed */
uint32 level_sub_8007F1E0(uint32 object, uint32 state, uint32 controller)
{
    uint32 flags, velocity, current, ceiling, difference;
    FUNCTION_MARKER(0x8007F1E0u, "LEVEL.BIN");
    flags = r_u32(object + 0xCu);
    w_u32(object + 0x21Cu, 0u);
    w_u32(object + 0x200u, 0u);
    w_u32(object + 0xCu, flags & 0xFFFFFFDFu);
    velocity = level_sub_80075A30(controller, 0u, 1u);
    velocity = (uint32)((sint32)velocity >> 1);
    if (!velocity && r_s8(0x80093B78u + controller)) {
        velocity = sub_80075FB4(controller, 0u, 1u);
        velocity = (uint32)((sint32)velocity >> 1);
    }
    if ((sint32)velocity < 0) {
        level_sub_80075118(object);
        w_u32(object + 0x21Cu, velocity);
        flags = r_u32(state);
        w_u32(state, flags | 4u);
        return 1u;
    }
    if ((sint32)velocity > 0) {
        current = r_u32(object + 0x210u);
        ceiling = r_u32(object + 0x208u);
        if ((sint32)current < (sint32)ceiling) {
            difference = ceiling - current;
            if ((sint32)velocity < (sint32)difference) difference = velocity;
            w_u32(object + 0x21Cu, difference);
            flags = r_u32(state);
            w_u32(state, flags | 8u);
            return 1u;
        }
    }
    w_u32(object + 0x21Cu, 0u);
    return 0u;
}
