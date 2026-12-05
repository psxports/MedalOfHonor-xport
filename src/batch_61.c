#include "batch.h"

uint32 sub_80058AB4(uint32 owner, uint32 command, uint32 flags)
{
    uint32 mode, first = 0, second = 0, third = 0, value;
    FUNCTION_MARKER(0x80058AB4, "LEVEL.BIN");
    mode = r_u32(command);
    if (mode & 2) first = 0xFFFFFFFF;
    else {
        if (mode & 1) {
            value = r_u32(command + 8); first = sub_8005D148(2, flags, value, owner);
        }
        mode = r_u32(command);
    }
    if (mode & 8) second = 0xFFFFFFFF;
    else if (mode & 4) {
        value = r_u32(command + 0xC); second = sub_8005D148(3, flags, value, owner);
    }
    mode = r_u32(command);
    if (mode & 0x20) third = 0xFFFFFFFF;
    else if (mode & 0x10) {
        value = r_u32(command + 0x10); third = sub_8005D148(4, flags, value, owner);
    }
    value = r_u32(command + 4); value = sub_8005D148(1, flags, value, owner);
    sub_8004C64C(owner, value, (sint32)first, (sint32)second, (sint32)(third << 16));
    if (r_u32(owner + 8) == 1) {
        if (first == 9 || first == 5 || first == 6) sub_8008034C(owner);
        else {
            value = r_u32(owner + 0xC); w_u32(owner + 0xC, value & 0xEFFFFFFF);
        }
    }
    return command + 0x14;
}
