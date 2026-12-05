#include "batch.h"

uint32 sub_80058A84(uint32 command)
{
    FUNCTION_MARKER(0x80058A84, "LEVEL.BIN");
    return command;
}

uint32 sub_80058A8C(uint32 owner, uint32 command)
{
    uint32 angle, previous;
    FUNCTION_MARKER(0x80058A8C, "LEVEL.BIN");
    angle = r_u32(owner + 0x22C);
    previous = r_u32(owner + 0x288);
    w_u32(owner + 0x22C, angle + 0x08000000);
    w_u32(owner + 0x28C, previous);
    return command + 4;
}

uint32 sub_80058AAC(uint32 command)
{
    FUNCTION_MARKER(0x80058AAC, "LEVEL.BIN");
    return command;
}

uint32 sub_800564C0(uint32 command)
{
    FUNCTION_MARKER(0x800564C0, "LEVEL2P.BIN");
    return command;
}

uint32 sub_800564C8(uint32 owner, uint32 command)
{
    uint32 angle, previous;
    FUNCTION_MARKER(0x800564C8, "LEVEL2P.BIN");
    angle = r_u32(owner + 0x22C);
    previous = r_u32(owner + 0x288);
    w_u32(owner + 0x22C, angle + 0x08000000);
    w_u32(owner + 0x28C, previous);
    return command + 4;
}

uint32 sub_800564E8(uint32 command)
{
    FUNCTION_MARKER(0x800564E8, "LEVEL2P.BIN");
    return command;
}
