#include "batch.h"

uint32 sub_8005B1B8(uint32 owner, uint32 command, uint32 flags)
{
    uint32 operand, field, kind, target;
    FUNCTION_MARKER(0x8005B1B8, "LEVEL.BIN");
    operand = r_u32(command + 4);
    field = sub_8005D148(1, flags, operand, owner);
    operand = r_u32(command + 8);
    kind = sub_8005D148(2, flags, operand, owner);
    target = sub_80057768(owner, kind);
    sub_8005C97C(owner, field, target);
    return command + 12;
}
