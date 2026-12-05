#include "batch.h"

void sub_8006450C(void)
{
    uint32 index;
    FUNCTION_MARKER(0x8006450C, "LEVEL.BIN");
    for (index = 0; index < 12; ++index)
        w_u8(0x8009C848 + index * 88, 0);
}
