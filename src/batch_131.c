#include "batch.h"

static uint32 enigma_feedback_letters(uint32 node)
{
    while (node) {
        uint32 offset = 0, left, right;
        sint32 comparison = 0;
        while (r_u8(node + offset)) {
            left = draft_missing_call(0x8001E2AC, (uint32)r_u8(node + offset)) & 255;
            right = draft_missing_call(0x8001E2AC, (uint32)r_u8(0x8003A2D0 + offset)) & 255;
            if (right < left) { comparison = 1; break; }
            if (left < right) { comparison = -1; break; }
            ++offset;
        }
        if (r_u8(0x8003A2D0 + offset))
            comparison = -1;
        if (!comparison)
            return node;
        node = r_u32(node + 0xB4);
    }
    return 0;
}

static uint32 enigma_feedback_image(uint32 screen, sint32 id)
{
    uint32 group = r_u32(screen + 0x40), image;
    if (!group || (sint32)(r_u32(group + 0x80) - 1) < id)
        return 0;
    for (image = r_u32(group + 0x78); image; image = r_u32(image + 0xD0))
        if (r_s32(image + 0xD8) == id)
            return image;
    return 0;
}

static uint32 enigma_feedback_slot(uint32 item)
{
    sint32 index = r_s32(0x8007B670);
    uint32 image;
    if (!item || index < 0 || (sint32)(r_u32(item + 0x80) - 1) < index)
        return 0;
    for (image = r_u32(item + 0x78); image; image = r_u32(image + 0xD0))
        if (r_s32(image + 0xD8) == index)
            return image;
    return 0;
}

static void enigma_feedback_sound(uint32 data, sint32 sample)
{
    uint32 bank = r_u32(data), voice, table, left, right, rate, variation;
    sint32 bank_id;
    if (!bank) {
        w_u32(0x8007C218, (uint32)-2);
        return;
    }
    voice = shell_sub_8006349C();
    table = r_u32(bank + 0x0C);
    w_u32(0x8007C374, voice);
    w_u32(table + (uint32)sample * 4, voice);
    bank_id = r_s16(bank);
    left = r_u8(bank + 0x10);
    right = r_u8(bank + 0x11);
    rate = r_u32(bank + 4);
    variation = r_u32(bank + 8);
    shell_sub_80063510(bank_id, sample, voice, left, right, rate, variation);
}

void sub_80047EE4(uint32 screen)
{
    static const sint32 accepted_ids[3] = {29, 31, 30};
    static const sint32 rejected_ids[3] = {32, 34, 33};
    uint32 selected, image, data, id, item, target, group, glyph, next_index;
    sint32 index, result, position;
    sint16 character;
    FUNCTION_MARKER(0x80047EE4, "SHELL.BIN");
    selected = r_u32(screen + 0x1C);
    image = r_u32(selected + 0x74);
    data = r_u32(screen + 0x50);
    id = r_u32(image + 0xD8);
    if (id == 18) {
        index = r_s32(0x8007B670);
        if (index < 9 || !r_u8(0x8007B674 + (uint32)index))
            w_u32(0x8007B670, index > 0 ? (uint32)index - 1 : 0);
        w_u8(0x8007B674 + r_u32(0x8007B670), 0);
        item = enigma_feedback_letters(r_u32(screen + 0x20));
        target = enigma_feedback_slot(item);
        w_u32(target + 0x1C, 0);
        return;
    }
    if (id == 27) {
        result = sub_800486A8(screen, 0x8007B674);
        if (result >= 0) {
            for (position = 0; position < 3; ++position) {
                target = enigma_feedback_image(screen, accepted_ids[position]);
                w_u8(target + 0x39, 0);
            }
            enigma_feedback_sound(data, 16);
            w_u8(0x8007BA61, 1);
            w_u8(0x8007BA60, 0);
        } else {
            for (position = 0; position < 3; ++position) {
                target = enigma_feedback_image(screen, rejected_ids[position]);
                w_u8(target + 0x39, 0);
            }
            enigma_feedback_sound(data, 22);
            w_u8(0x8007BA61, 0);
            w_u8(0x8007BA60, 1);
            w_u8(0x8007BA62, 0);
        }
        w_u32(0x8007BA54, 5);
        w_u8(0x8007BA58, 1);
        w_u32(0x8007BA5C, 0);
        return;
    }

    group = r_u32(screen + 0x40);
    index = r_s32(0x8007B670);
    character = r_s16(image + 0x32);
    w_u8(0x8007B674 + (uint32)index, character);
    for (glyph = r_u32(group + 0x78); glyph; glyph = r_u32(glyph + 0xD0)) {
        if (r_s16(glyph + 0x34) == 0x309 && r_s16(glyph + 0x32) == character) {
            item = enigma_feedback_letters(r_u32(screen + 0x20));
            target = enigma_feedback_slot(item);
            w_u32(target + 0x1C, r_u32(glyph + 0x1C));
            break;
        }
    }
    next_index = r_u32(0x8007B670) + 1;
    w_u32(0x8007B670, next_index);
    if ((sint32)next_index >= 10)
        w_u32(0x8007B670, 9);
}

void sub_80048658(uint32 screen)
{
    sint32 index;
    uint32 target;
    FUNCTION_MARKER(0x80048658, "SHELL.BIN");
    index = sub_800486A8(screen, 0x8007B674);
    /* legacy repair: an unmatched name must not dispatch preceding data */
    if (index < 0) return;
    target = r_u32(0x8007B680 + ((uint32)index << 4));
    shell_cheat_callback_native(target, screen, (uint32)index);
}

sint32 sub_800486A8(uint32 screen, uint32 name)
{
    sint32 index, row, column;
    uint32 candidate = 0x8007B684, entry, record;
    FUNCTION_MARKER(0x800486A8, "SHELL.BIN");
    for (index = 0; index < 61; ++index) {
        if (!strcmp_guest_pair_native(name, candidate)) {
            if (index == 60) {
                for (row = 0; row < 8; ++row) {
                    entry = r_u32(0x80038D90 + row * 12);
                    record = 0x800385CC + entry * 152;
                    for (column = 0; column < 4; ++column) {
                        if (r_s16(record + 0x1A6) >= 0)
                            return -1;
                        record += 36;
                    }
                }
                return 60;
            }
            if (index != 59 || r_u8(0x8007BA62))
                return index;
        }
        candidate += 16;
    }
    return -1;
}
