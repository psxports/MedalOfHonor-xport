#include "batch.h"

uint32 sub_80058444(uint32 screen)
{
    uint32 enabled, data, group, node, image10 = 0, image9 = 0, visible, selected_item, selected_kind, item;
    FUNCTION_MARKER(0x80058444, "SHELL.BIN");
    enabled = r_u8(0x8007BA88);
    data = r_u32(screen + 0x50);
    if (!enabled) return 0;
    group = r_u32(screen + 0x40);
    if (!group) group = r_u32(screen + 0x40);
    else if ((sint32)(r_u32(group + 0x80) - 1) >= 10) {
        node = r_u32(group + 0x78);
        while (node) {
            if (r_u32(node + 0xD8) == 10) {
                image10 = node;
                break;
            }
            node = r_u32(node + 0xD0);
        }
        group = r_u32(screen + 0x40);
    }
    if (group && (sint32)(r_u32(group + 0x80) - 1) >= 9) {
        node = r_u32(group + 0x78);
        while (node) {
            if (r_u32(node + 0xD8) == 9) {
                image9 = node;
                break;
            }
            node = r_u32(node + 0xD0);
        }
    }
    visible = (r_u32(0x8007BE48) == 3 || r_u32(0x8007BE4C) == 3) ? 0 : 1;
    w_u8(image10 + 0x39, visible);
    w_u8(image9 + 0x39, visible);
    if ((shell_sub_8005F258(12) & 255) || (shell_sub_8005F258(7) & 255)) {
        selected_item = r_u32(screen + 0x1C);
        selected_kind = r_u32(selected_item + 0x38);
        if (selected_kind == 3) shell_ui_sound_native(data, 47, 0xBC);
        else if (!selected_kind && (r_u32(0x8007BE48) == 3 || r_u32(0x8007BE4C) == 3)) {
            shell_ui_sound_native(data, 23, 0x5C);
            return 0;
        } else shell_ui_sound_native(data, 6, 0x18);
        return 2;
    }
    if (shell_sub_8005F258(6) & 255) {
        item = 0;
        if (screen && (sint32)(r_u32(screen + 0x28) - 1) >= 2) {
            item = r_u32(screen + 0x20);
            while (item && r_u32(item + 0x38) != 2) item = r_u32(item + 0xB4);
        }
        w_u32(screen + 0x1C, item);
        shell_ui_sound_native(data, 7, 0x1C);
        return 2;
    }
    if ((shell_sub_8005F258(2) & 255) || (shell_sub_8005F258(14) & 255)) {
        shell_ui_sound_native(data, 5, 0x14);
        return 3;
    }
    if ((shell_sub_8005F258(3) & 255) || (shell_sub_8005F258(15) & 255)) {
        shell_ui_sound_native(data, 5, 0x14);
        return 4;
    }
    return 0;
}

uint32 sub_8005BE94(uint32 screen)
{
    uint32 enabled, data;
    FUNCTION_MARKER(0x8005BE94, "SHELL.BIN");
    enabled = r_u8(0x8007BA88);
    data = r_u32(screen + 0x50);
    if (!enabled) return 0;
    if (shell_sub_8005F258(23) & 255) {
        if (r_u8(0x8007BBDC)) return 11;
        if (!r_u8(0x8007BBDD)) {
            shell_ui_sound_native(data, 7, 0x1C);
            return 2;
        }
    }
    if (shell_sub_8005F258(31) & 255) {
        if (r_u8(0x8007BBDD)) return 12;
        if (!r_u8(0x8007BBDC)) {
            shell_ui_sound_native(data, 7, 0x1C);
            return 2;
        }
    }
    if (shell_sub_8005F258(22) & 255) return 9;
    if (shell_sub_8005F258(30) & 255) return 10;
    if (((shell_sub_8005F258(18) & 255) || (shell_sub_8005F258(20) & 255)) && !r_u8(0x8007BBDC)) return 6;
    if (((shell_sub_8005F258(19) & 255) || (shell_sub_8005F258(21) & 255)) && !r_u8(0x8007BBDC)) return 5;
    if (((shell_sub_8005F258(26) & 255) || (shell_sub_8005F258(28) & 255)) && !r_u8(0x8007BBDD)) return 8;
    if (((shell_sub_8005F258(27) & 255) || (shell_sub_8005F258(29) & 255)) && !r_u8(0x8007BBDD)) return 7;
    return 0;
}

uint32 sub_8005CDCC(uint32 screen)
{
    uint32 enabled, data, primary, secondary = 0, pressed, selected_item, selected_kind;
    FUNCTION_MARKER(0x8005CDCC, "SHELL.BIN");
    enabled = r_u8(0x8007BA88);
    data = r_u32(screen + 0x50);
    if (!enabled) return 0;
    if (r_u8(0x8007BBF0)) {
        if (shell_sub_8005F258(6) & 255) {
            shell_ui_sound_native(data, 7, 0x1C);
            return 11;
        }
        if ((shell_sub_8005F258(2) & 255) || (shell_sub_8005F258(14) & 255) ||
            (shell_sub_8005F258(3) & 255) || (shell_sub_8005F258(15) & 255)) {
            shell_ui_sound_native(data, 5, 0x14);
            return 12;
        }
        if (!((shell_sub_8005F258(22) & 255) || (shell_sub_8005F258(24) & 255) ||
              (shell_sub_8005F258(30) & 255) || (shell_sub_8005F258(32) & 255))) return 0;
        if (r_u32(0x8007BBEC) == 5) {
            shell_ui_sound_native(data, 6, 0x18);
            return 13;
        }
        shell_ui_sound_native(data, 7, 0x1C);
        return 11;
    }
    if (shell_sub_8005F258(6) & 255) {
        shell_ui_sound_native(data, 7, 0x1C);
        return 7;
    }
    primary = shell_sub_8005F258(22) & 255;
    pressed = primary;
    if (!pressed) {
        secondary = shell_sub_8005F258(24) & 255;
        pressed = secondary;
    }
    if (!pressed) pressed = shell_sub_8005F258(30) & 255;
    if (!pressed) pressed = shell_sub_8005F258(32) & 255;
    if (pressed) {
        selected_item = r_u32(screen + 0x1C);
        selected_kind = r_u32(selected_item + 0x38);
        switch (selected_kind) {
        case 0: shell_ui_sound_native(data, 34, 0x88); return 2;
        case 1: shell_ui_sound_native(data, 33, 0x84); return 2;
        case 2: shell_ui_sound_native(data, 31, 0x7C); return 2;
        case 3: shell_ui_sound_native(data, 32, 0x80); return 2;
        }
        if (primary || secondary) {
            if (r_u32(0x80039C8C)) {
                shell_ui_sound_native(data, 32, 0x80);
                w_u8(0x8007BBF0, 1);
                return 10;
            }
            shell_ui_sound_native(data, 6, 0x18);
            return 2;
        }
        shell_ui_sound_native(data, 23, 0x5C);
        return 0;
    }
    if ((shell_sub_8005F258(2) & 255) || (shell_sub_8005F258(14) & 255)) {
        shell_ui_sound_native(data, 5, 0x14);
        return 3;
    }
    if ((shell_sub_8005F258(3) & 255) || (shell_sub_8005F258(15) & 255)) {
        shell_ui_sound_native(data, 5, 0x14);
        return 4;
    }
    return 0;
}
