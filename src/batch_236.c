#include "batch.h"

void level2p_sub_8006EB64(uint32 owner, uint32 render)
{
    uint32 data, x, y, z;
    FUNCTION_MARKER(0x8006EB64, "LEVEL2P.BIN");
    data = r_u32(owner + 0x388);
    x = r_s16(owner + 0x20E);
    y = r_s16(owner + 0x212);
    z = r_s16(owner + 0x216);
    w_u16(0x1F8001CC, x);
    w_u16(0x1F8001CE, y);
    w_u16(0x1F8001D0, z);
    bone_install_controls(render + 0x21E4);
    level2p_sub_8006E544(data, render, 0x1F800190);
}

void level2p_sub_8006EBF4(uint32 owner)
{
    uint32 data, x, y, z;
    FUNCTION_MARKER(0x8006EBF4, "LEVEL2P.BIN");
    data = r_u32(owner + 0x388);
    x = r_u32(owner + 0x20C);
    y = r_u32(owner + 0x210);
    z = r_u32(owner + 0x214);
    level2p_sub_8006A9C4(data, x, y, z);
    level2p_sub_80069CD8(data);
}
