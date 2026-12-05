#include "batch.h"

uint32 sub_800448E0(uint32 screen)
{
    uint32 enabled, data, selected, image, primary, secondary = 0, alternate, table_index;
    FUNCTION_MARKER(0x800448E0, "SHELL.BIN");
    enabled = r_u8(0x8007BA88);
    data = r_u32(screen + 0x50);
    if (!enabled) return 0;
    selected = r_u32(screen + 0x1C);
    selected = r_u32(selected + 0x38);
    if (!selected) {
        primary = shell_sub_8005F258(30) & 255;
        if (!primary) secondary = shell_sub_8005F258(22) & 255;
        if (primary || secondary) {
            selected = r_u32(screen + 0x1C);
            image = r_u32(selected + 0x74);
            image = r_u32(image + 0xD8);
            if (!image && !r_u8(0x8007BDF8) && secondary) {
                shell_ui_sound_native(data, 13, 0x34);
                return 4;
            }
            selected = r_u32(screen + 0x1C);
            image = r_u32(selected + 0x74);
            image = r_u32(image + 0xD8);
            if (image == 1 && !r_u8(0x8007BE20) && primary) {
                shell_ui_sound_native(data, 13, 0x34);
                return 4;
            }
            shell_ui_sound_native(data, 23, 0x5C);
            return 0;
        }
        if ((shell_sub_8005F258(2) & 255) || (shell_sub_8005F258(14) & 255)) {
            shell_ui_sound_native(data, 13, 0x34);
            return 6;
        }
        if ((shell_sub_8005F258(3) & 255) || (shell_sub_8005F258(15) & 255)) {
            shell_ui_sound_native(data, 13, 0x34);
            return 5;
        }
        if (shell_sub_8005F258(6) & 255) {
            shell_ui_sound_native(data, 7, 0x1C);
            return 2;
        }
        return 0;
    }

    alternate = r_u32(0x8007A258);
    if ((shell_sub_8005F258(alternate ? 26 : 18) & 255) ||
        (shell_sub_8005F258(alternate ? 28 : 20) & 255)) {
        shell_ui_sound_native(data, 5, 0x14);
        return 3;
    }
    if ((shell_sub_8005F258(alternate ? 27 : 19) & 255) ||
        (shell_sub_8005F258(alternate ? 29 : 21) & 255)) {
        shell_ui_sound_native(data, 5, 0x14);
        return 4;
    }
    if (shell_sub_8005F258(alternate ? 31 : 23) & 255) {
        shell_ui_sound_native(data, 7, 0x1C);
        return 7;
    }
    selected = r_u32(screen + 0x1C);
    selected = r_u32(selected + 0x38);
    if (selected == 1 || selected == 6) {
        if (!(shell_sub_8005F258(alternate ? 30 : 22) & 255)) return 0;
        selected = r_u32(screen + 0x1C);
        selected = r_u32(selected + 0x38);
        if (selected == 6) {
            table_index = r_u32(0x8007A258);
            if (r_u32(0x8007BE48 + table_index * 4) != 1) {
                shell_ui_sound_native(data, 7, 0x1C);
                return 0;
            }
            shell_ui_sound_native(data, 6, 0x18);
        } else {
            shell_ui_sound_native(data, alternate ? 6 : 13, alternate ? 0x18 : 0x34);
        }
        return 2;
    }
    if (!(shell_sub_8005F258(alternate ? 30 : 22) & 255)) return 0;
    shell_ui_sound_native(data, 11, 0x2C);
    return 5;
}
