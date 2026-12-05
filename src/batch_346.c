#include "batch.h"

void sub_800408B4(uint32 owner, uint32 target, uint32 property, uint32 threshold)
{
    uint16 forward[3], direction[4];
    uint32 coordinate, flags;
    sint32 origin, x, z, distance;
    FUNCTION_MARKER(0x800408B4, "LEVEL.BIN");
    origin = r_s16(owner + 0x20E);
    coordinate = r_u16(target);
    direction[0] = (uint16)(coordinate - (uint32)origin);
    direction[1] = 0;
    origin = r_s16(owner + 0x216);
    coordinate = r_u16(target + 4);
    direction[2] = (uint16)(coordinate - (uint32)origin);
    forward[0] = r_u16(owner + 0x344);
    forward[1] = 0;
    forward[2] = r_u16(owner + 0x350);
    /* approved legacy repair: private direction R21 is zero; later GTE observers remain unverified */
    direction[3] = 0;
    x = (sint16)direction[0];
    z = (sint16)direction[2];
    if (x < 0) x = -x;
    if (z < 0) z = -z;
    distance = x < z ? z + (x >> 2) : x + (z >> 2);
    sub_8005C97C(owner, property, (uint32)distance);
    if (distance < (sint16)threshold) {
        sub_8005C97C(owner, property, 0);
        flags = r_u32(owner + 0x38);
        w_u32(owner + 0x38, flags | 0x400000);
    }
    steer_vectors_native(owner, xport_host_ref(forward), xport_host_ref(direction),
        0x100, (uint32)distance, 0x3C8, level_sub_8003FFA4);
}
