#include "batch.h"

uint32 shell_read_mdec_status(void)
{
    FUNCTION_MARKER(0x80078B20u, "SHELL.BIN");
    return r_u32(0x1F801824u);
}
