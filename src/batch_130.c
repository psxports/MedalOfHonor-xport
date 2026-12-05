#include "batch.h"

static uint32 enigma_event_image(uint32 screen, sint32 id)
{
    uint32 group = r_u32(screen + 0x40), image;
    if (!group || (sint32)(r_u32(group + 0x80) - 1) < id)
        return 0;
    for (image = r_u32(group + 0x78); image; image = r_u32(image + 0xD0))
        if (r_u32(image + 0xD8) == id)
            return image;
    return 0;
}

static uint32 enigma_event_scene(uint32 node)
{
    while (node) {
        uint32 offset = 0, left, right;
        sint32 comparison = 0;
        while (r_u8(node + offset)) {
            left = draft_missing_call(0x8001E2AC, (uint32)r_u8(node + offset)) & 255;
            right = draft_missing_call(0x8001E2AC, (uint32)r_u8(0x8003A2E0 + offset)) & 255;
            if (right < left) { comparison = 1; break; }
            if (left < right) { comparison = -1; break; }
            ++offset;
        }
        if (r_u8(0x8003A2E0 + offset))
            comparison = -1;
        if (!comparison)
            return node;
        node = r_u32(node + 0x80);
    }
    return 0;
}

static void enigma_event_blink(uint32 screen, const sint32 *ids)
{
    uint32 image, cycles;
    sint32 index;
    w_u8(0x8007BA58, !r_u8(0x8007BA58));
    for (index = 0; index < 3; ++index) {
        image = enigma_event_image(screen, ids[index]);
        w_u8(image + 0x39, !r_u8(0x8007BA58));
    }
    cycles = r_u32(0x8007BA5C);
    w_u32(0x8007BA54, 5);
    w_u32(0x8007BA5C, cycles + 1);
}

static void enigma_event_cycle(uint32 item, uint32 reverse, uint32 cached_image, uint32 use_cached)
{
    uint32 image, output, next;
    sint32 count, visited;
    if (!item)
        return;
    if (r_u32(item + (reverse ? 0x7C : 0x78))) {
        count = r_s32(item + 0x80);
        image = use_cached ? cached_image : r_u32(item + 0x74);
        visited = 0;
        if (count > 0) {
            do {
                image = r_u32(image + (reverse ? 0xCC : 0xD0));
                if (!image)
                    image = r_u32(item + (reverse ? 0x7C : 0x78));
                ++visited;
                if (!r_u8(image + 0x3A)) {
                    output = r_u32(item + 0x84);
                    w_u32(item + 0x74, image);
                    if (output)
                        w_u32(output, r_u32(image + 0xD8));
                    return;
                }
            } while (visited < r_s32(item + 0x80));
        }
    }
    if (!reverse) {
        output = r_u32(item + 0x84);
        if (output) {
            image = r_u32(item + 0x74);
            w_u32(output, r_u32(image + 0xD8));
        }
    }
    next = r_u32(item + 0x8C);
    if (next) {
        next = r_u32(next + (reverse ? 0x134 : 0x138));
        w_u32(item + 0x8C, next);
        if (!next)
            w_u32(item + 0x8C, r_u32(item + (reverse ? 0x94 : 0x90)));
    }
    output = r_u32(item + 0x9C);
    if (output) {
        next = r_u32(item + 0x8C);
        w_u32(output, r_u32(next + 0x130));
    }
    next = r_u32(item + 0x60);
    if (next) {
        next = r_u32(next + (reverse ? 0x7C : 0x80));
        w_u32(item + 0x60, next);
        if (!next)
            w_u32(item + 0x60, r_u32(item + (reverse ? 0x68 : 0x64)));
    }
}

void sub_80046D5C(uint32 screen, uint32 event)
{
    static const sint32 accepted_ids[3] = {29, 31, 30};
    static const sint32 rejected_ids[3] = {32, 34, 33};
    uint32 timer, image, item;
    sint32 index;
    FUNCTION_MARKER(0x80046D5C, "SHELL.BIN");
    if (!r_u8(0x8007BB10))
        return;
    if (r_u32(0x8007BB14) == 2) {
        w_u8(screen + 0x75, 1);
        if (r_u8(0x8007B67F))
            w_u32(0x8007BA68, enigma_event_scene(r_u32(0x8007BA6C)));
        else {
            item = r_u32(screen + 0x1C);
            w_u32(0x8007BA68, r_u32(item + 0x3C));
        }
        return;
    }
    if (r_u8(0x8007BA61)) {
        timer = r_u32(0x8007BA54);
        w_u32(0x8007BA54, timer - 1);
        if ((sint32)timer <= 0)
            enigma_event_blink(screen, accepted_ids);
        if (r_s32(0x8007BA5C) >= 5) {
            sub_80048658(screen);
            shell_sub_8004DE14();
        }
        return;
    }
    if (r_u8(0x8007BA60)) {
        timer = r_u32(0x8007BA54);
        w_u32(0x8007BA54, timer - 1);
        if ((sint32)timer <= 0)
            enigma_event_blink(screen, rejected_ids);
        if (r_s32(0x8007BA5C) >= 5) {
            for (index = 0; index < 3; ++index) {
                image = enigma_event_image(screen, rejected_ids[index]);
                w_u8(image + 0x39, 1);
            }
            w_u8(0x8007BA60, 0);
        }
    }
    if (event == 2) {
        shell_sub_8004DE14();
        return;
    }
    if (event == 5) {
        enigma_event_cycle(r_u32(screen + 0x1C), 0, 0, 0);
        return;
    }
    if (event == 6) {
        enigma_event_cycle(r_u32(screen + 0x1C), 1, 0, 0);
        return;
    }
    if (event == 8) {
        item = r_u32(screen + 0x1C);
        image = r_u32(item + 0x74);
        if (!r_u32(image + 0xD0)) {
            for (index = 0; index < 9; ++index)
                enigma_event_cycle(r_u32(screen + 0x1C), 0, 0, 0);
        } else {
            for (index = 0; index < 9; ++index)
                enigma_event_cycle(r_u32(screen + 0x1C), 0, 0, 0);
            item = r_u32(screen + 0x1C);
            image = r_u32(item + 0x74);
            if (r_s32(image + 0xD8) < 9 || !r_u32(image + 0xD0))
                enigma_event_cycle(item, 0, image, 1);
        }
        return;
    }
    if (event == 10) {
        sub_80047EE4(screen);
        return;
    }
    if (event == 7) {
        item = r_u32(screen + 0x1C);
        image = r_u32(item + 0x74);
        if (!r_u32(image + 0xD0)) {
            for (index = 0; index < 9; ++index)
                enigma_event_cycle(r_u32(screen + 0x1C), 1, 0, 0);
            enigma_event_cycle(r_u32(screen + 0x1C), 1, 0, 0);
        } else {
            if (r_s32(image + 0xD8) < 9)
                enigma_event_cycle(item, 1, image, 1);
            for (index = 0; index < 9; ++index)
                enigma_event_cycle(r_u32(screen + 0x1C), 1, 0, 0);
        }
    }
}
