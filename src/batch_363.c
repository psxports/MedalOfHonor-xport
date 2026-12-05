#include "batch.h"

void sub_80083058(uint32 object, uint32 mode, uint32 geometry, uint32 state)
{
    sint32 index;
    FUNCTION_MARKER(0x80083058, "LEVEL.BIN");

    index = r_s32(state);
    if (index == 1) w_u32(state + 0x14, 0x200000);
    else if (index < 2) {
        if (index == 0) w_u32(state + 0x14, 0xD0000);
    } else if (index == 2) w_u32(state + 0x14, 0x400000);
}

void sub_800832B8(uint32 object, uint32 mode, uint32 geometry, uint32 state)
{
    FUNCTION_MARKER(0x800832B8, "LEVEL.BIN");

}
