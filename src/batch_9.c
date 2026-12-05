#include "batch.h"
#include "psx.h"

sint32 sub_8003F858(uint32 owner, uint32 target)
{
    uint32 target_x, owner_x, target_z, owner_z, angle;
    sint32 heading, x, z;
    FUNCTION_MARKER(0x8003F858, "LEVEL.BIN");
    target_x = r_u32(target + 0x20C); owner_x = r_u32(owner + 0x20C);
    heading = r_s16(owner + 0x22E); x = (sint32)(target_x - owner_x) >> 16;
    target_z = r_u32(target + 0x214); owner_z = r_u32(owner + 0x214);
    z = (sint32)(target_z - owner_z) >> 16;
    angle = (uint32)ratan2(x, z) - (uint32)heading;
    while ((sint16)angle < -2048) angle += 4096;
    while ((sint16)angle > 2048) angle -= 4096;
    return (sint16)angle;
}
