#include "batch.h"

void sub_80025CB8(uint32 state)
{
    uint8 command;
    FUNCTION_MARKER(0x80025CB8, "SLUS_009.74");
    command = r_u8(state + 55);
    w_u8(state + 55, 0);
    w_u8(state + 56, command);
}
