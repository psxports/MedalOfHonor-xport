#include "batch.h"

uint32 sub_80048A34(uint32 screen)
{
    uint32 enabled, data, selected;
    FUNCTION_MARKER(0x80048A34, "SHELL.BIN");
    enabled = r_u8(0x8007BA88);
    data = r_u32(screen + 0x50);
    if (!enabled) return 0;
    if (shell_sub_8005F258(6) & 255) {
        shell_ui_sound_native(data, 7, 0x1C);
        return 2;
    }
    if ((shell_sub_8005F258(7) & 255) || (shell_sub_8005F258(12) & 255)) {
        selected = r_u32(screen + 0x1C);
        selected = r_u32(selected + 0x74);
        selected = r_u32(selected + 0xD8);
        if (selected == 18) shell_ui_sound_native(data, 17, 0x44);
        else if (selected != 27) shell_ui_sound_native(data, 15, 0x3C);
        return 10;
    }
    if ((shell_sub_8005F258(0) & 255) || (shell_sub_8005F258(16) & 255)) {
        shell_ui_sound_native(data, 5, 0x14);
        return 7;
    }
    if ((shell_sub_8005F258(1) & 255) || (shell_sub_8005F258(17) & 255)) {
        shell_ui_sound_native(data, 5, 0x14);
        return 8;
    }
    if ((shell_sub_8005F258(2) & 255) || (shell_sub_8005F258(14) & 255)) {
        shell_ui_sound_native(data, 5, 0x14);
        return 6;
    }
    if ((shell_sub_8005F258(3) & 255) || (shell_sub_8005F258(15) & 255)) {
        shell_ui_sound_native(data, 5, 0x14);
        return 5;
    }
    return 0;
}
