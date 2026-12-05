#include "batch.h"

/* shell uniform events, original mips and ghidra reviewed */
static uint32 uniform_event_group(uint32 screen, uint32 name)
{
    uint32 group = r_u32(screen + 0x20), offset, equal;
    uint8 left, right;
    while (group != 0) {
        offset = 0;
        equal = 1;
        while (r_u8(group + offset) != 0) {
            left = draft_missing_call(0x8001E2AC, (uint32)r_u8(group + offset));
            right = draft_missing_call(0x8001E2AC, (uint32)r_u8(name + offset));
            if (left != right) {
                equal = 0;
                break;
            }
            ++offset;
        }
        if (r_u8(name + offset) != 0) equal = 0;
        if (equal != 0) return group;
        group = r_u32(group + 0xB4);
    }
    return 0;
}

static void uniform_event_sound(uint32 sound, uint32 sample)
{
    uint32 voice, table, bank, left, right, rate, variation;
    if (sound == 0) {
        w_u32(0x8007C218, 0xFFFFFFFE);
        return;
    }
    voice = shell_sub_8006349C();
    table = r_u32(sound + 0xC);
    w_u32(0x8007C374, voice);
    w_u32(table + sample * 4, voice);
    bank = (uint32)r_s16(sound);
    left = r_u8(sound + 0x10);
    right = r_u8(sound + 0x11);
    rate = r_u32(sound + 4);
    variation = r_u32(sound + 8);
    shell_sub_80063510(bank, (sint32)sample, voice, left, right, rate, variation);
}

static void uniform_event_cycle(uint32 group, uint32 backward)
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

void sub_8005ADA0(uint32 screen, uint32 event)
{
    uint32 active = r_u8(0x8007BB10);
    uint32 data = r_u32(screen + 0x50);
    uint32 player, group, current, other, current_id, other_id, object, sound;
    uint32 flag, saved, name, first, second, first_id, second_id;
    FUNCTION_MARKER(0x8005ADA0, "SHELL.BIN");
    if (active == 0) return;
    if (r_u32(0x8007BB14) == 2) {
        group = r_u32(screen + 0x1C);
        w_u8(screen + 0x75, 1);
        w_u32(0x8007BA68, r_u32(group + 0x3C));
        return;
    }
    if (event == 2) {
        draft_missing_call(0x8004DE14);
        return;
    }
    if (event >= 5 && event <= 8) {
        player = event < 7 ? 0 : 1;
        flag = 0x8007BBDC + player;
        if (r_u8(flag) == 0) {
            name = player == 0 ? 0x8003A840 : 0x8003A854;
            group = uniform_event_group(screen, name);
            uniform_event_cycle(group, (event & 1) == 0);
            uniform_event_sound(r_u32(data), 41);
        }
    }
    if (event == 9 || event == 10) {
        player = event == 9 ? 0 : 1;
        flag = 0x8007BBDC + player;
        saved = 0x8007BBE0 + player * 4;
        if (r_u8(flag) == 0) {
            name = player == 0 ? 0x8003A840 : 0x8003A854;
            group = uniform_event_group(screen, name);
            if (r_u8(0x8007BBDC + (1 - player)) != 0) {
                current = r_u32(group + 0x74);
                other = r_u32(0x8007BBE0 + (1 - player) * 4);
                current_id = r_u32(current + 0xD8);
                other_id = r_u32(other + 0xD8);
                if (current_id == other_id) {
                    uniform_event_sound(r_u32(data), 23);
                    return;
                }
            }
            uniform_event_sound(r_u32(data), 42);
            w_u8(group + 0x58, 0);
            w_u8(flag, 1);
            object = r_u32(group + 0x70);
            w_u32(object + 0xBC, 0xFFFFFFFF);
            current = r_u32(group + 0x74);
            w_u32(saved, current);
        }
    }
    if (event == 11 || event == 12) {
        player = event == 11 ? 0 : 1;
        flag = 0x8007BBDC + player;
        saved = 0x8007BBE0 + player * 4;
        name = player == 0 ? 0x8003A840 : 0x8003A854;
        group = uniform_event_group(screen, name);
        object = r_u32(group + 0x70);
        w_u8(group + 0x58, 1);
        w_u8(flag, 0);
        w_u32(object + 0xBC, 10);
        sound = r_u32(data);
        w_u32(saved, 0);
        uniform_event_sound(sound, 7);
    }
    if (r_u8(0x8007BBDC) == 0) return;
    if (r_u8(0x8007BBDD) == 0) return;
    first = r_u32(0x8007BBE0);
    second = r_u32(0x8007BBE4);
    first_id = r_u32(first + 0xD8);
    second_id = r_u32(second + 0xD8);
    w_u32(0x80039C78, first_id);
    w_u32(0x80039C7C, second_id);
    draft_missing_call(0x8004DE14);
}
