#include "batch.h"

void sub_8004893C(uint32 screen, uint32 code)
{
    uint32 index, target;
    FUNCTION_MARKER(0x8004893C, "SHELL.BIN");
    if (code == 58) {
        w_u8(0x8007BA62, 1);
        return;
    }
    if (code == 59 && !r_u8(0x8007BA62))
        return;
    for (index = 0; index < 58; ++index) {
        target = r_u32(0x8007B680 + (index << 4));
        shell_cheat_callback_native(target, screen, index);
    }
}
