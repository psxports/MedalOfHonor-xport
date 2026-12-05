#include "batch.h"

/* full original 169-word MIPS and complete Ghidra used as the structural baseline */
uint32 sub_8005E7B0(uint32 instance, uint32 data)
{
    uint32 resource, owner, value, counter, intensity;
    sint32 extent;
    sint16 lower[4], upper[4];
    FUNCTION_MARKER(0x8005E7B0, "LEVEL.BIN");
    resource = r_u32(instance + 4);
    owner = level_sub_8006B5B8(0, 0, 0xFFFFFFFF, 0, 0, 0, 6, 0);
    if (!owner) return 0;
    value = r_u32(data + 0xFC);
    counter = r_u8(0x80099ECC);
    w_u32(owner + 8, value);
    value = r_s16(resource + 0x5E);
    w_u32(owner + 0x294, value); w_u32(owner + 0x290, value);
    intensity = r_u8(resource + 0x5C);
    w_u8(0x80099ECC, counter + 1); w_u8(owner + 0x35, counter);
    intensity <<= 16;
    w_u32(owner + 0xF0, intensity); w_u32(owner + 0xF4, intensity);
    value = r_s16(resource + 0x10); w_u32(owner + 0x20C, value << 16);
    value = r_s16(resource + 0x12); w_u32(owner + 0x210, value << 16);
    value = r_s16(resource + 0x14); w_u32(owner + 0x214, value << 16);
    value = r_s16(resource + 0x18); w_u32(owner + 0x264, value << 16);
    value = r_s16(resource + 0x1A); w_u32(owner + 0x268, value << 16);
    value = r_s16(resource + 0x1C); w_u32(owner + 0x26C, value << 16);
    value = r_s16(resource + 0x10); w_u32(owner + 0x258, value << 16);
    value = r_s16(resource + 0x12); w_u32(owner + 0x25C, value << 16);
    value = r_s16(resource + 0x14);
    w_u32(owner + 0x294, 5); w_u32(owner + 0x290, 5);
    w_u16(owner + 0x2EC, 0); w_u16(owner + 0x36, 0);
    w_u32(owner + 0x260, value << 16);
    w_u32(owner + 0x36C, 0); w_u32(owner + 0x370, 0x8005E760);
    w_u32(owner + 0x374, 0); w_u32(owner + 0x378, 0); w_u32(owner + 0x384, 0x8006A37C);
    extent = r_s16(resource + 0x2A); if (extent < 0) extent = -extent;
    lower[0] = (sint16)-(extent >> 1);
    extent = r_s16(resource + 0x2C); if (extent < 0) extent = -extent;
    lower[1] = (sint16)-(extent >> 1);
    extent = r_s16(resource + 0x2E); if (extent < 0) extent = -extent;
    lower[2] = (sint16)-(extent >> 1);
    extent = r_s16(resource + 0x2A); if (extent < 0) extent = -extent;
    upper[0] = (sint16)(extent >> 1);
    extent = r_s16(resource + 0x2C); if (extent < 0) extent = -extent;
    upper[1] = (sint16)(extent >> 1);
    extent = r_s16(resource + 0x2E); if (extent < 0) extent = -extent;
    upper[2] = (sint16)(extent >> 1);
    /* legacy repair: define the two previously unproduced escaping halfwords */
    lower[3] = 0; upper[3] = 0;
    if (r_u32(owner + 8) == 0x1779) {
        w_u32(owner + 0x14, 0); w_u32(owner + 0xC, 0x13028000); w_u32(owner + 0x10, 0x40213);
        level_instance_sphere_bounds_native(owner, lower, upper);
        w_u32(owner + 0x37C, 0); w_u16(owner + 0x2EE, 0);
    } else {
        w_u32(owner + 0x10, 0x44011); w_u32(owner + 0x14, 0x88214051); w_u32(owner + 0xC, 0x13028400);
        w_u32(owner + 0x37C, 0x8005D32C);
        level_instance_box_bounds_native(owner, lower, upper, 0xFFFFFFFF);
    }
    return owner;
}
