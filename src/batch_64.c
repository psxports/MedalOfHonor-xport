#include "batch.h"

uint32 sub_80059008(uint32 owner, uint32 command, uint32 flags)
{
    uint32 offset, value, current;
    FUNCTION_MARKER(0x80059008, "LEVEL.BIN");
    offset = r_u8(command) ? 0x10 : 0xC;
    value = r_u32(command + 4);
    value = sub_8005D148(1, flags, value, owner);
    current = r_u32(owner + offset);
    w_u32(owner + offset, current & ~value);
    return command + 8;
}

uint32 sub_8005908C(uint32 owner, uint32 command)
{
    FUNCTION_MARKER(0x8005908C, "LEVEL.BIN");
    level_sub_80075118(owner);
    return command + 4;
}

uint32 sub_80059484(uint32 owner, uint32 command)
{
    FUNCTION_MARKER(0x80059484, "LEVEL.BIN");
    sub_8006D544(owner);
    return command + 4;
}
