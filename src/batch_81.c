#include "batch.h"

void sub_8005E760(uint32 owner)
{
    uint32 visible, value;
    FUNCTION_MARKER(0x8005E760, "LEVEL.BIN");
    w_u32(owner + 0x298, 1);
    visible = level_sub_8008E9DC(owner);
    if (!visible) {
        sub_8006A570(owner);
    } else {
        value = r_u32(owner + 0x294);
        w_u32(owner + 0x290, value);
    }
}
