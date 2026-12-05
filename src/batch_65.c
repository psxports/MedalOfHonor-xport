#include "batch.h"

uint32 sub_8005912C(uint32 owner, uint32 command, uint32 flags)
{
    uint32 model, data, index, value, table;
    FUNCTION_MARKER(0x8005912C, "LEVEL.BIN");
    model = r_u32(owner + 0x100);
    data = r_u32(model + 8);
    if (data)
    {
        value = r_u32(command + 4);
        index = sub_8005D148(1, flags, value, owner);
        value = r_u16(command);
        value = sub_8005D148(2, flags, value, owner);
        model = r_u32(owner + 0x100);
        data = r_u32(model + 8);
        table = r_u32(data + 0xB8);
        w_u16(table + (index << 4) + 4, value);
    }
    return command + 8;
}

uint32 sub_800591C4(uint32 owner, uint32 command, uint32 flags)
{
    uint32 value, object;
    FUNCTION_MARKER(0x800591C4, "LEVEL.BIN");
    value = r_u8(command);
    value = sub_8005D148(1, flags, value, owner);
    object = level_sub_8006D574(value, 0);
    if (object) level_sub_8006B834(object);
    return command + 8;
}

uint32 sub_8005926C(uint32 owner, uint32 command)
{
    FUNCTION_MARKER(0x8005926C, "LEVEL.BIN");
    level_sub_8006B8F0(owner);
    w_u32(0x80099EC0, 1);
    return command + 4;
}
