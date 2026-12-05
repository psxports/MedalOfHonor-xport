#include "batch.h"

static void level_command_mask_update(uint32 owner, uint32 command, uint32 flags, uint32 offset, uint32 set)
{
    uint32 operand, mask, state, value;
    operand = r_u32(command + 4); mask = sub_8005D148(1, flags, operand, owner);
    state = r_u32(0x80099EC4); value = r_u32(state + offset);
    w_u32(state + offset, set ? value | mask : value & ~mask);
}

uint32 sub_800580D0(uint32 owner, uint32 command, uint32 flags)
{
    uint32 mode, first, offset;
    FUNCTION_MARKER(0x800580D0, "LEVEL.BIN");
    mode = r_u8(command);
    if (mode >= 5) return command + 8;
    first = mode ? (mode - 1) * 4 : 0;
    level_command_mask_update(owner, command, flags, first, mode != 0);
    for (offset = 0; offset < 0x10; offset += 4)
        if (offset != first) level_command_mask_update(owner, command, flags, offset, 0);
    return command + 8;
}

uint32 sub_800586EC(uint32 owner, uint32 command, uint32 flags)
{
    uint32 value;
    FUNCTION_MARKER(0x800586EC, "LEVEL.BIN");
    value = r_u32(command + 4); value = sub_8005D148(1, flags, value, owner);
    w_u32(owner + 0x1FC, value);
    return command + 8;
}
