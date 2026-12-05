#include "batch.h"

void sub_800475C4(uint32 owner)
{
    uint32 resource;
    FUNCTION_MARKER(0x800475C4, "LEVEL.BIN");
    resource = r_u32(r_u32(owner + 0x388) + 0xC8);
    if (resource) sub_8008D050(resource, 3);
    sub_8006A37C(owner);
}
