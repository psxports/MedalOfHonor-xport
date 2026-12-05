#include "batch.h"
#include <stdio.h>

/* shell war events, original mips and ghidra reviewed */
static void war_navigate(uint32 screen, uint32 event)
{
    uint32 item, count, index = 0, binding;
    uint32 head = event == 3 ? 0x24 : 0x20;
    uint32 link = event == 3 ? 0xB0 : 0xB4;
    if (screen == 0 || r_u32(screen + head) == 0) return;
    count = r_u32(screen + 0x28);
    item = r_u32(screen + 0x1C);
    if ((sint32)count <= 0) return;
    do {
        item = r_u32(item + link);
        if (item == 0) item = r_u32(screen + head);
        ++index;
        if (r_u8(item + 0x51) == 0) {
            binding = r_u32(screen + 0x2C);
            w_u32(screen + 0x1C, item);
            if (binding != 0) w_u32(binding, r_u32(item + 0x38));
            return;
        }
        count = r_u32(screen + 0x28);
    } while ((sint32)index < (sint32)count);
}

static void war_cycle(uint32 group, uint32 backward)
{
    uint32 item, count, index, binding;
    uint32 head = backward ? 0x7C : 0x78;
    if (group == 0) return;
    if (r_u32(group + head) != 0) {
        count = r_u32(group + 0x80);
        item = r_u32(group + 0x74);
        index = 0;
        if ((sint32)count > 0) {
            do {
                item = r_u32(item + (backward ? 0xCC : 0xD0));
                if (item == 0) item = r_u32(group + head);
                ++index;
                if (r_u8(item + 0x3A) == 0) {
                    binding = r_u32(group + 0x84);
                    w_u32(group + 0x74, item);
                    if (binding != 0) w_u32(binding, r_u32(item + 0xD8));
                    return;
                }
                count = r_u32(group + 0x80);
            } while ((sint32)index < (sint32)count);
        }
    }
    if (backward == 0) {
        binding = r_u32(group + 0x84);
        if (binding != 0) {
            item = r_u32(group + 0x74);
            w_u32(binding, r_u32(item + 0xD8));
        }
    }
    item = r_u32(group + 0x8C);
    if (item != 0) {
        item = r_u32(item + (backward ? 0x134 : 0x138));
        w_u32(group + 0x8C, item);
        if (item == 0) w_u32(group + 0x8C, r_u32(group + (backward ? 0x94 : 0x90)));
    }
    binding = r_u32(group + 0x9C);
    if (binding != 0) {
        item = r_u32(group + 0x8C);
        w_u32(binding, r_u32(item + 0x130));
    }
    item = r_u32(group + 0x60);
    if (item != 0) {
        item = r_u32(item + (backward ? 0x7C : 0x80));
        w_u32(group + 0x60, item);
        if (item == 0) w_u32(group + 0x60, r_u32(group + (backward ? 0x68 : 0x64)));
    }
}

void sub_8005C5D0(uint32 screen, uint32 event)
{
    uint32 active = r_u8(0x8007BB10);
    uint32 data = r_u32(screen + 0x50);
    uint32 selected, identifier, target, primary, mission;
    char movie_name[16];
    FUNCTION_MARKER(0x8005C5D0, "SHELL.BIN");
    if (active == 0) return;
    if (r_u32(0x8007BB14) == 2) {
        w_u8(screen + 0x75, 1);
        if (r_u8(data + 0x14) != 0) {
            w_u32(0x8007BA68, shell_title_find_screen(0x8003A89C, NULL));
            return;
        }
        selected = r_u32(screen + 0x1C);
        identifier = r_u32(selected + 0x38);
        if (identifier == 4) {
            shell_sub_80061F00();
            shell_sub_80062108(1);
            mission = r_u32(0x80038674);
            /* preparation fixes mission at zero, so the name fits these sixteen bytes */
            snprintf(movie_name, sizeof(movie_name),
                (const char *)draft_guest_pointer(0x8003A8A4, 12), (sint32)(mission + 1));
            target = shell_title_find_screen(0, movie_name);
            w_u32(0x8007BA68, target);
            w_u8(0x8007BFD0, 0);
        } else if (identifier == 3 && r_u32(0x80039C90) == 0) {
            w_u32(0x8007BA68, shell_title_find_screen(0x8003A8B0, NULL));
        } else {
            w_u32(0x8007BA68, r_u32(selected + 0x3C));
        }
        return;
    }
    if (event == 10) {
        w_u32(0x8007BBEC, 4);
        sub_8005C454(screen, 1, 1);
        return;
    }
    if (event == 11) {
        w_u8(0x8007BBF0, 0);
        w_u32(0x8007BBEC, 4);
        sub_8005C454(screen, 0, 1);
        return;
    }
    if (event == 12) {
        primary = r_u32(0x8007BBEC) != 4;
        w_u32(0x8007BBEC, primary ? 4 : 5);
        sub_8005C454(screen, 1, primary);
        return;
    }
    if (event == 13) {
        w_u32(0x8007BBEC, 4);
        sub_8005C454(screen, 0, 1);
        draft_missing_call(0x8004DE14);
        return;
    }
    if (event == 7) {
        w_u8(data + 0x14, 1);
        draft_missing_call(0x8004DE14);
        return;
    }
    if (event == 2) {
        draft_missing_call(0x8004DE14);
        return;
    }
    if (event == 3 || event == 4) {
        war_navigate(screen, event);
    } else if (event == 5 || event == 6) {
        war_cycle(r_u32(screen + 0x1C), event == 6);
    }
}
