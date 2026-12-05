#include "batch.h"

uint32 sub_80078B20(void)
{
    uint32 status_address;
    FUNCTION_MARKER(0x80078B20u, "SHELL.BIN");
    status_address = r_u32(0x8007EB64u);
    return r_u32(status_address);
}
