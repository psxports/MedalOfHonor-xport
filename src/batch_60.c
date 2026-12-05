#include "batch.h"

uint32 sub_800587FC(uint32 owner, uint32 command, uint32 flags)
{
    uint32 value, current, maximum;
    FUNCTION_MARKER(0x800587FC, "LEVEL.BIN");
    if (!(r_u32(command) & 2)) return command + 0x10;
    value = r_u32(command + 8); value = sub_8005D148(2, flags, value, owner);
    current = r_u32(owner + 0x21C); w_u32(owner + 0x21C, current + value);
    value = r_u32(command + 4); value = sub_8005D148(1, flags, value, owner);
    current = r_u32(owner + 0x200); maximum = r_u32(owner + 0x204);
    current += value;
    if (maximum && (sint32)current >= (sint32)maximum) current = maximum;
    w_u32(owner + 0x200, current);
    return command + 0xC;
}

uint32 sub_800588B4(uint32 owner, uint32 command, uint32 flags)
{
    uint32 mode, subtract = 0, value, current;
    FUNCTION_MARKER(0x800588B4, "LEVEL.BIN");
    mode = r_u32(command);
    if (!(mode & 2)) return command + 0x10;
    if (mode & 1) subtract = r_s32(owner + 0x288) < 0;
    value = r_u32(command + 4); value = sub_8005D148(1, flags, value, owner);
    current = r_u32(owner + 0x20C);
    w_u32(owner + 0x20C, subtract ? current - value : current + value);
    value = r_u32(command + 8); value = sub_8005D148(2, flags, value, owner);
    current = r_u32(owner + 0x210); w_u32(owner + 0x210, current + value);
    return command + 0xC;
}
