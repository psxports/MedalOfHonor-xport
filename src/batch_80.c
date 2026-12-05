#include "batch.h"

uint32 sub_8005E288(uint32 owner, uint32 other)
{
    SVECTOR normal;
    FUNCTION_MARKER(0x8005E288, "LEVEL.BIN");
    return level_contact_native_normal(owner, other, &normal, 0) != 0;
}

uint32 sub_8005E2AC(uint32 instance, uint32 data)
{
    uint32 resource, identifier, owner, state, kind, counter, value, intensity, heading;
    FUNCTION_MARKER(0x8005E2AC, "LEVEL.BIN");
    resource = r_u32(instance + 4);
    identifier = r_u32(data);
    owner = level_sub_8006B5B8(3, 0x88, identifier, 0x157, 0, 10, 0, data);
    if (!owner) return 0;
    state = level_sub_8006D670();
    w_u32(owner + 0x38C, state);
    kind = r_u32(data + 0xFC);
    w_u32(owner + 16, 0x00040211);
    w_u32(owner + 12, 0x03038000);
    counter = r_u8(0x80099EC9);
    w_u32(owner + 0x14, 0x411);
    w_u32(owner + 8, kind);
    value = r_s16(resource + 0x5E);
    w_u32(owner + 0x294, value);
    w_u32(owner + 0x290, value);
    intensity = r_u8(resource + 0x5C);
    w_u8(0x80099EC9, counter + 1);
    w_u8(owner + 0x35, counter);
    w_u32(owner + 0x5C, 0);
    w_u32(owner + 0xF0, intensity << 16);
    w_u32(owner + 0xF4, intensity << 16);
    value = r_s16(resource + 0x10);
    w_u32(owner + 0x20C, value << 16);
    value = r_s16(resource + 0x12);
    w_u32(owner + 0x210, value << 16);
    value = r_s16(resource + 0x14);
    w_u32(owner + 0x214, value << 16);
    value = r_s16(resource + 0x18);
    w_u32(owner + 0x264, value << 16);
    value = r_s16(resource + 0x1A);
    w_u32(owner + 0x268, value << 16);
    value = r_s16(resource + 0x1C);
    w_u32(owner + 0x26C, value << 16);
    value = r_s16(resource + 0x10);
    w_u32(owner + 0x258, value << 16);
    value = r_s16(resource + 0x12);
    w_u32(owner + 0x25C, value << 16);
    value = r_s16(resource + 0x14);
    w_u32(owner + 0x260, value << 16);
    w_u32(owner + 0x36C, 0x8005DA24);
    w_u32(owner + 0x370, 0x8005D8B0);
    w_u32(owner + 0x384, 0x8006A37C);
    heading = r_u32(owner + 0x268);
    w_u32(owner + 0x37C, 0x8005E288);
    w_u16(owner + 0x2EC, 0);
    w_u32(owner + 0x74, 0);
    w_u32(owner + 0x70, 0);
    w_u32(owner + 0x374, 0);
    w_u32(owner + 0x378, 0);
    w_u32(owner + 0x68, heading);
    w_u16(state + 0xAA, 13);
    w_u16(state + 0xB0, 3000);
    w_u16(state + 0xB2, 3000);
    w_u16(state + 0xB4, 0x200);
    w_u16(state + 0xB6, 0xFFFF);
    w_u16(state + 0xC0, 0);
    w_u16(state + 0xC2, 0);
    w_u32(state + 0xDC, 0x10000);
    w_u16(owner + 0x2E8, 100);
    w_u16(owner + 0x3C8, 100);
    value = r_u16(owner + 0x2EC);
    w_u16(owner + 0x2DA, 0 - 50);
    w_u16(state + 0xC4, value);
    value = r_u16(owner + 0x2E8);
    w_u16(state + 0xD2, 0);
    w_u16(state + 0xD0, 0);
    w_u16(state + 0xCE, 0);
    w_u16(state + 0xCC, 0);
    w_u16(state + 0xC6, value);
    state = r_u32(owner + 0x388);
    level_sub_8006DCAC(state, owner, 0, 0x38, 0);
    return owner;
}

void sub_8005E4E4(uint32 owner)
{
    FUNCTION_MARKER(0x8005E4E4, "LEVEL.BIN");
    level_sub_8003FBFC(owner);
    level_sub_8003F8F0(owner);
}

uint32 sub_8005E510(uint32 instance, uint32 data)
{
    uint32 resource, identifier, owner, kind, value, counter, intensity, model;
    FUNCTION_MARKER(0x8005E510, "LEVEL.BIN");
    resource = r_u32(instance + 4);
    identifier = r_u32(data);
    owner = level_sub_8006B5B8(3, 0, identifier, 0x157, 0, 5, 6, data);
    if (!owner) return 0;
    kind = r_u32(data + 0xFC);
    w_u32(owner + 12, 0x03008000);
    w_u32(owner + 0x14, 0);
    w_u32(owner + 16, 0x00040213);
    w_u32(owner + 8, kind);
    value = r_s16(resource + 0x5E);
    counter = r_u8(0x80099ECA);
    w_u32(owner + 0x294, value);
    w_u32(owner + 0x290, value);
    intensity = r_u8(resource + 0x5C);
    w_u8(0x80099ECA, counter + 1);
    w_u32(owner + 0x36C, 0x8005E4E4);
    w_u32(owner + 0x370, 0x8006A5B4);
    w_u32(owner + 0x384, 0x8006A37C);
    model = r_u32(owner + 0x100);
    w_u16(owner + 0x2EC, 0);
    w_u8(owner + 0x35, counter);
    w_u32(owner + 0x374, 0);
    w_u32(owner + 0x378, 0);
    w_u32(owner + 0xF0, intensity << 16);
    w_u32(owner + 0xF4, intensity << 16);
    model = r_u32(model + 8);
    sub_8005D238(owner, model + 0x44, model + 0x7C);
    w_u16(owner + 0x36, 0);
    return owner;
}

void sub_8005E61C(uint32 owner)
{
    FUNCTION_MARKER(0x8005E61C, "LEVEL.BIN");
    level_sub_8003FBFC(owner);
    level_sub_8003F8F0(owner);
}

uint32 sub_8005E648(uint32 instance, uint32 data)
{
    uint32 resource, identifier, owner, kind, value, counter, intensity, model;
    FUNCTION_MARKER(0x8005E648, "LEVEL.BIN");
    resource = r_u32(instance + 4);
    identifier = r_u32(data);
    owner = level_sub_8006B5B8(3, 0, identifier, 0x157, 0, 10, 6, data);
    if (!owner) return 0;
    kind = r_u32(data + 0xFC);
    w_u32(owner + 0x14, 0x88214051);
    w_u32(owner + 12, 0x03008400);
    w_u32(owner + 16, 0x00044030);
    w_u32(owner + 8, kind);
    value = r_s16(resource + 0x5E);
    counter = r_u8(0x80099ECB);
    w_u32(owner + 0x294, value);
    w_u32(owner + 0x290, value);
    intensity = r_u8(resource + 0x5C);
    w_u8(0x80099ECB, counter + 1);
    w_u32(owner + 0x36C, 0x8005E61C);
    w_u32(owner + 0x370, 0x8006A5B4);
    w_u32(owner + 0x384, 0x8006A37C);
    model = r_u32(owner + 0x100);
    w_u16(owner + 0x2EC, 0);
    w_u8(owner + 0x35, counter);
    w_u32(owner + 0x374, 0);
    w_u32(owner + 0x378, 0);
    w_u32(owner + 0xF0, intensity << 16);
    w_u32(owner + 0xF4, intensity << 16);
    model = r_u32(model + 8);
    sub_8004A8F8(owner, model + 0x44, model + 0x7C, 0xFFFFFFFF);
    w_u16(owner + 0x36, 0);
    return owner;
}
