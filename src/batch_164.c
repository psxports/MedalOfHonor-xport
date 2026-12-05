#include "batch.h"

void sub_8006C018(uint32 screen)
{
    uint32 data;
    FUNCTION_MARKER(0x8006C018, "SHELL.BIN");
    data = r_u32(screen + 0x50);
    shell_sub_8004E1B8(data, 0);
}
