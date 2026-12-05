#include "batch.h"

void sub_800487B4(uint32 screen, uint32 code)
{
    uint32 mode;
    FUNCTION_MARKER(0x800487B4, "SHELL.BIN");

    w_u8(0x8007B67F, 1);
    if (code == 17) mode = 2;
    else if (code == 16) mode = 1;
    else if (code == 19) mode = 3;
    else mode = 0;
    w_u32(0x8007E874, mode);
}

void sub_80048850(uint32 screen, uint32 code)
{
    uint32 entry;
    FUNCTION_MARKER(0x80048850, "SHELL.BIN");

    entry = r_u32(0x80038D90 + (code - 8) * 12);
    w_u32(0x800385CC + entry * 152 + 0x21C, 1);
}

void sub_8004889C(uint32 screen, uint32 code)
{
    uint32 index, entry;
    FUNCTION_MARKER(0x8004889C, "SHELL.BIN");

    index = code - 20;
    if (index == 6) return;
    entry = r_u32(0x80038D90 + index * 12);
    w_u32(0x800385CC + entry * 152 + 0x1AC, 1);
}

void sub_800488F4(uint32 screen, uint32 code)
{
    uint32 flags;
    FUNCTION_MARKER(0x800488F4, "SHELL.BIN");

    flags = r_u32(0x80038644);
    w_u32(0x80038644, flags | (1u << ((code - 28) & 31)));
}

void sub_80048918(uint32 screen, uint32 code)
{
    uint32 flags;
    FUNCTION_MARKER(0x80048918, "SHELL.BIN");

    flags = r_u32(0x80038648);
    w_u32(0x80038648, flags | (1u << ((code - 51) & 31)));
}

void sub_80048A00(uint32 screen, uint32 code)
{
    FUNCTION_MARKER(0x80048A00, "SHELL.BIN");

    w_u32(0x80038640, 1);
}

void shell_cheat_callback_native(uint32 callback, uint32 screen, uint32 code)
{
    switch (callback) {
    case 0x800487B4: sub_800487B4(screen, code); return;
    case 0x80048830: shell_sub_80048830(screen, code); return;
    case 0x80048850: sub_80048850(screen, code); return;
    case 0x8004889C: sub_8004889C(screen, code); return;
    case 0x800488F4: sub_800488F4(screen, code); return;
    case 0x80048918: sub_80048918(screen, code); return;
    case 0x8004893C: sub_8004893C(screen, code); return;
    case 0x80048A00: sub_80048A00(screen, code); return;
    default: draft_fail_fast("SHELL cheat callback unavailable", callback);
    }
}
