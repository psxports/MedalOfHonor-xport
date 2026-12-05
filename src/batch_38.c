#include "batch.h"
#include "xport_trace.h"

/* complete LEVEL MIPS and Ghidra: 80051408 (56 words), 800514E8 (85 words) */
void sub_80051408(uint32 attachment, uint32 angles)
{
    MATRIX transposed;
    sint32 first, second;
    uint32 length, angle;
    FUNCTION_MARKER(0x80051408, "LEVEL.BIN");
    /* transpose reads and defines only the eighteen-byte rotation prefix */
    TransposeMatrix(psx_addr(attachment + 0x74, 18), &transposed);
    first = transposed.m[1][1]; second = transposed.m[0][1];
    length = SquareRoot12PSX((first * first >> 12) + (second * second >> 12), 0x8003440C);
    angle = ratan2(-transposed.m[2][1], length);
    w_u32(angles, angle << 16);
    if (length) {
        angle = ratan2(transposed.m[2][0], transposed.m[2][2]);
        w_u32(angles + 4, angle << 16);
        angle = ratan2(transposed.m[0][1], transposed.m[1][1]);
        w_u32(angles + 8, angle << 16);
    } else {
        angle = ratan2(-transposed.m[0][2], transposed.m[0][0]);
        w_u32(angles + 4, angle << 16);
        w_u32(angles + 8, 0);
    }
}

void sub_800514E8(uint32 owner, uint32 other)
{
    sint32 direction[3], first, second, x, z, minimum, maximum, distance, product;
    uint32 data, value, axis;
    FUNCTION_MARKER(0x800514E8, "LEVEL.BIN");
    direction[0] = r_s16(owner + 0x344); data = r_u32(owner + 0x388);
    direction[1] = r_s16(owner + 0x34A); direction[2] = r_s16(owner + 0x350);
    first = r_s16(owner + 0x20E); second = r_s16(other + 0x20E);
    x = (sint16)(first - second);
    first = r_s16(owner + 0x216); second = r_s16(other + 0x216);
    if (x < 0) x = -x;
    z = (sint16)(first - second); if (z < 0) z = -z;
    maximum = x < z ? z : x; minimum = x < z ? x : z;
    distance = maximum + (minimum >> 2);
    distance -= distance >> 2;
    for (axis = 0; axis < 3; ++axis) {
        product = -direction[axis] * distance;
        value = r_u32(owner + 0x20C + axis * 4);
        w_u32(owner + 0x20C + axis * 4, value + ((uint32)(product >> 12) << 16));
    }
    w_u16(data + 0x38, r_u16(data + 0x38) | 0x2000);
}
