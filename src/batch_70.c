#include "batch.h"

uint32 sub_80059FBC(uint32 owner, uint32 command, uint32 flags)
{
    uint32 operand, field, destination, value, current;
    FUNCTION_MARKER(0x80059FBC, "LEVEL.BIN");
    operand = r_u32(command + 4);
    field = sub_8005D148(1, flags, operand, owner);
    destination = sub_8005D138(field, owner);
    operand = r_u32(command + 8);
    value = sub_8005D148(2, flags, operand, owner);
    current = r_u32(destination);
    w_u32(destination, current - value);
    return command + 12;
}

uint32 sub_8005A040(uint32 owner, uint32 command, uint32 flags)
{
    uint32 operand, field, destination, value, current;
    FUNCTION_MARKER(0x8005A040, "LEVEL.BIN");
    operand = r_u32(command + 4);
    field = sub_8005D148(1, flags, operand, owner);
    destination = sub_8005D138(field, owner);
    operand = r_u32(command + 8);
    value = sub_8005D148(2, flags, operand, owner);
    current = r_u32(destination);
    w_u32(destination, current * value);
    return command + 12;
}
