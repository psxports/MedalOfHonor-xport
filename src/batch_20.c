#include "batch.h"

void sub_8006D2D4(uint32 object, uint32 x, uint32 y, uint32 z)
{
    FUNCTION_MARKER(0x8006D2D4, "LEVEL.BIN");
    w_u32(object + 0x20C, x);
    w_u32(object + 0x210, y);
    w_u32(object + 0x214, z);
}
