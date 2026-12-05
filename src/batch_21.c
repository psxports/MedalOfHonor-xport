#include "batch.h"

void sub_8006F7AC(uint32 object, uint32 first, uint32 second, uint32 third)
{
    FUNCTION_MARKER(0x8006F7AC, "LEVEL.BIN");
    w_u32(object + 4, first);
    w_u32(object + 8, second);
    w_u32(object + 12, third);
}
