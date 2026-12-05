#include "batch.h"

void sub_800702A4(uint32 object)
{
    uint32 component, remaining;
    FUNCTION_MARKER(0x800702A4, "LEVEL.BIN");
    component = r_u32(object + 0x388);
    remaining = r_u32(component + 4) - 1;
    w_u32(component + 4, remaining);
    if ((sint32)remaining <= 0)
        level_sub_8006B8F0(object);
}

void sub_8007485C(uint32 object)
{
    uint32 component, first, second, third;
    FUNCTION_MARKER(0x8007485C, "LEVEL.BIN");
    component = r_u32(object + 0x388);
    first = r_u32(object + 0x20C);
    second = r_u32(object + 0x210);
    third = r_u32(object + 0x214);
    sub_8006F7AC(component, first, second, third);
    sub_8006EAC0(component);
}

void sub_80074A38(uint32 object)
{
    uint32 component;
    FUNCTION_MARKER(0x80074A38, "LEVEL.BIN");
    component = r_u32(object + 0x388);
    w_u16(component + 0x504, 0x7FFF);
    sub_8007485C(object);
}
