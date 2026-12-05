#include "batch.h"

uint32 level2p_sub_80074F84(uint32 owner, uint32 state, uint32 previous, uint32 output, uint32 source_third, uint32 source_first, uint32 source_second)
{
    uint32 current;
    uint32 descriptor;
    uint32 flags;
    uint16 value;
    sint32 scalar;

    FUNCTION_MARKER(0x80074F84, "LEVEL2P.BIN");
    current = r_u32(state + 0x1F0);
    if (previous != current) {
        descriptor = 0x8009A738 + current * 24;
        flags = r_u32(descriptor);
        w_u32(state + 0x4A8, flags);
        value = r_u16(descriptor + 4);
        w_u16(output, value);
        current = r_u32(state + 0x1F0);
        descriptor = 0x8009A738 + current * 24;
        scalar = level2p_sub_80074E9C(owner, state, descriptor, source_first, source_second, source_third);
        w_u32(state + 0x178, scalar);
        return 1;
    }
    flags = r_u32(state + 0x4A8);
    if ((flags & 2) != 0) {
        w_u32(state + 0x178, 0);
        return 0;
    }
    descriptor = 0x8009A738 + previous * 24;
    scalar = level2p_sub_80074E9C(owner, state, descriptor, source_first, source_second, source_third);
    w_u32(state + 0x178, scalar);
    return 0;
}

void level2p_sub_80075074(uint32 owner, uint32 state, uint32 first, uint32 second)
{
    uint32 moving;
    uint32 flags;
    uint32 selection;
    sint32 magnitude;
    sint32 first_magnitude;
    sint32 second_magnitude;

    FUNCTION_MARKER(0x80075074, "LEVEL2P.BIN");

    moving = 0;
    magnitude = (sint32)sub_8001DB60(first);
    if (magnitude > 0x20000) {
        moving = 1;
    } else {
        magnitude = (sint32)sub_8001DB60(second);
        if (magnitude > 0x20000)
            moving = 1;
    }
    if (moving != 0) {
        first_magnitude = (sint32)sub_8001DB60(first);
        second_magnitude = (sint32)sub_8001DB60(second);
        if (second_magnitude < first_magnitude) {
            flags = r_u32(state);
            if ((flags & 2) != 0)
                selection = (sint32)first > 0x20000 ? 0x1C : 0x1D;
            else
                selection = (sint32)first > 0x20000 ? 0x17 : 0x18;
        } else {
            flags = r_u32(state);
            if ((flags & 2) != 0)
                selection = (sint32)second > 0x20000 ? 0x1F : 0x1E;
            else
                selection = (sint32)second > 0x20000 ? 0x1A : 0x19;
        }
    } else {
        flags = r_u32(state);
        if ((flags & 2) != 0) {
            selection = 0x1B;
            if ((flags & 0x200) == 0) {
                w_u32(state + 0x1F0, selection);
                return;
            }
        } else {
            selection = 0x16;
        }
    }
    w_u32(state + 0x1F0, selection);
}
