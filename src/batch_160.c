#include "batch.h"

static uint32 multopt_find_item(uint32 item, uint32 name)
{
    while (item) {
        uint32 index = 0, equal = 1;
        uint8 left, right;
        while (r_u8(item + index)) {
            left = draft_missing_call(0x8001E2AC, (uint32)r_u8(item + index));
            right = draft_missing_call(0x8001E2AC, (uint32)r_u8(name + index));
            if (left != right) { equal = 0; break; }
            ++index;
        }
        right = r_u8(name + index);
        if (equal && !right) return item;
        item = r_u32(item + 0xB4);
    }
    return 0;
}

static uint32 multopt_image_from_id(uint32 item, uint32 id)
{
    uint32 count, image;
    if (!item || (sint32)id < 0) return 0;
    count = r_u32(item + 0x80) - 1;
    if ((sint32)count < (sint32)id) return 0;
    image = r_u32(item + 0x78);
    while (image) {
        if (r_u32(image + 0xD8) == id) return image;
        image = r_u32(image + 0xD0);
    }
    return 0;
}

void sub_80068C9C(uint32 screen)
{
    uint32 data, head, item, id, image;
    FUNCTION_MARKER(0x80068C9C, "SHELL.BIN");
    data = r_u32(screen + 0x50);
    shell_sub_8004E0BC(data, 0x8003B490);
    w_u8(data + 0x14, 0);
    head = r_u32(screen + 0x20);
    item = multopt_find_item(head, 0x8003B458);
    id = r_u32(0x80039C6C);
    image = multopt_image_from_id(item, id);
    w_u32(item + 0x74, image);
    head = r_u32(screen + 0x20);
    item = multopt_find_item(head, 0x8003B480);
    id = r_u32(0x80039C74);
    image = multopt_image_from_id(item, id);
    w_u32(item + 0x74, image);
    head = r_u32(screen + 0x20);
    item = multopt_find_item(head, 0x8003B46C);
    id = r_u32(0x80039C70);
    image = multopt_image_from_id(item, id);
    w_u32(item + 0x74, image);
    sub_80069084(screen);
}

void sub_80069084(uint32 screen)
{
    uint32 head, item, image, index = 0, available, disabled;
    FUNCTION_MARKER(0x80069084, "SHELL.BIN");
    head = r_u32(screen + 0x20);
    item = multopt_find_item(head, 0x8003B480);
    image = r_u32(item + 0x78);
    while (image) {
        available = r_u32(0x80038648);
        disabled = (available & (1u << (index & 31))) == 0;
        w_u8(image + 0x3A, disabled);
        w_u8(image + 0x39, disabled);
        image = r_u32(image + 0xD0);
        ++index;
    }
    image = r_u32(item + 0x74);
    if (r_u8(image + 0x3A) == 1) {
        image = r_u32(item + 0x7C);
        while (image) {
            if (!r_u8(image + 0x3A)) w_u32(item + 0x74, image);
            image = r_u32(image + 0xCC);
        }
    }
}

void sub_80069230(uint32 screen)
{
    uint32 data;
    FUNCTION_MARKER(0x80069230, "SHELL.BIN");
    data = r_u32(screen + 0x50);
    shell_sub_8004E16C(data);
}

void sub_80069254(uint32 screen)
{
    uint32 data;
    FUNCTION_MARKER(0x80069254, "SHELL.BIN");
    sub_80069230(screen);
    data = r_u32(screen + 0x50);
    shell_sub_80045328(data);
}

void sub_80069924(uint32 screen)
{
    uint32 data;
    FUNCTION_MARKER(0x80069924, "SHELL.BIN");
    data = r_u32(screen + 0x50);
    shell_sub_8004E1B8(data, 0);
}
