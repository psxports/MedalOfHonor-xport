#include "batch.h"

void sub_800404E8(uint32 owner, uint32 target, uint32 property, uint32 reverse)
{
    uint16 forward[3], direction[4];
    uint32 state, step, flags;
    sint32 first, second, x, z, distance;
    FUNCTION_MARKER(0x800404E8, "LEVEL.BIN");

    state = r_u32(owner + 0x38C);
    step = r_u16(state + 0xD4);
    if (!target || (r_u32(target + 0xC) & 0x180000)) {
        flags = r_u32(owner + 0x38);
        w_u32(owner + 0x38, flags | 0x10);
        return;
    }
    forward[0] = r_u16(owner + 0x344);
    forward[1] = 0;
    forward[2] = r_u16(owner + 0x350);
    if (reverse) {
        forward[0] = (uint16)(0 - forward[0]);
        forward[2] = (uint16)(0 - forward[2]);
    }
    first = r_s16(target + 0x20E);
    second = r_s16(owner + 0x20E);
    direction[0] = (uint16)(first - second);
    direction[1] = 0;
    first = r_s16(target + 0x216);
    second = r_s16(owner + 0x216);
    direction[2] = (uint16)(first - second);
    /* approved legacy repair: private direction R21 is zero; later GTE observers remain unverified */
    direction[3] = 0;
    x = (sint16)direction[0];
    z = (sint16)direction[2];
    if (x < 0) x = -x;
    if (z < 0) z = -z;
    distance = x < z ? z + (x >> 2) : x + (z >> 2);
    steer_vectors_native(owner, xport_host_ref(forward), xport_host_ref(direction),
        (uint32)(sint32)(sint16)step, (uint32)distance, 0x3C8, level_sub_8003FFA4);
}
