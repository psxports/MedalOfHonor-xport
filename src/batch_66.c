#include "batch.h"

uint32 sub_800592A0(uint32 owner, uint32 command, uint32 flags)
{
    uint32 value, index, destination;
    FUNCTION_MARKER(0x800592A0, "LEVEL.BIN");
    value = r_u16(command);
    index = sub_8005D148(1, flags, value, owner);
    value = r_u32(command + 4);
    value = sub_8005D148(2, flags, value, owner);
    destination = owner + (index << 4) + 0x2A4;
    w_u16(destination, value);
    value = r_u32(command + 8);
    value = sub_8005D148(3, flags, value, owner);
    w_u16(destination + 2, value);
    value = r_u32(command + 12);
    value = sub_8005D148(4, flags, value, owner);
    w_u16(destination + 4, value);
    return command + 16;
}

uint32 sub_80059350(uint32 owner, uint32 command, uint32 flags)
{
    uint32 value, index, destination;
    FUNCTION_MARKER(0x80059350, "LEVEL.BIN");
    value = r_u16(command);
    index = sub_8005D148(1, flags, value, owner);
    value = r_u32(command + 4);
    value = sub_8005D148(2, flags, value, owner);
    destination = owner + (index << 4) + 0x2AC;
    w_u16(destination, value);
    value = r_u32(command + 8);
    value = sub_8005D148(3, flags, value, owner);
    w_u16(destination + 2, value);
    value = r_u32(command + 12);
    value = sub_8005D148(4, flags, value, owner);
    w_u16(destination + 4, value);
    return command + 16;
}

uint32 sub_80059400(uint32 owner, uint32 command, uint32 flags)
{
    uint32 value;
    FUNCTION_MARKER(0x80059400, "LEVEL.BIN");
    value = r_u32(command + 4);
    value = sub_8005D148(1, flags, value, owner);
    w_u8(owner + 0x2A0, value);
    value = r_u32(command + 8);
    value = sub_8005D148(2, flags, value, owner);
    w_u8(owner + 0x2A1, value);
    value = r_u32(command + 12);
    value = sub_8005D148(3, flags, value, owner);
    w_u8(owner + 0x2A2, value);
    return command + 16;
}
