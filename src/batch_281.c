#include "batch.h"

void sub_8001B634(uint32 state)
{
    uint32 buffer;
    FUNCTION_MARKER(0x8001B634, "SLUS_009.74");
    buffer = r_u32(state + 32);
    sub_80024880(state, 0x4D, buffer, 6);
}

void sub_8001B7C4(uint32 state)
{
    uint8 phase;
    FUNCTION_MARKER(0x8001B7C4, "SLUS_009.74");
    phase = r_u8(state + 70);
    if (phase == 2)
        sub_80024880(state, 0x44, state + 81, 2);
    else if (phase == 3)
        sub_80024880(state, 0x4D, state + 93, 6);
}
