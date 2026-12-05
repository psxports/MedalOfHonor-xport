#include "batch.h"

static void multopt_nav_item(uint32 screen, uint32 reverse)
{
    uint32 item, binding, count, visited = 0;
    uint32 head = reverse ? 0x20 : 0x24;
    uint32 next = reverse ? 0xB4 : 0xB0;
    if (!screen || !r_u32(screen + head)) return;
    count = r_u32(screen + 0x28);
    item = r_u32(screen + 0x1C);
    if ((sint32)count <= 0) return;
    do {
        item = r_u32(item + next);
        if (!item) item = r_u32(screen + head);
        ++visited;
        if (!r_u8(item + 0x51)) {
            binding = r_u32(screen + 0x2C);
            w_u32(screen + 0x1C, item);
            if (binding) w_u32(binding, r_u32(item + 0x38));
            return;
        }
        count = r_u32(screen + 0x28);
    } while ((sint32)visited < (sint32)count);
}

static void multopt_nav_image(uint32 item, uint32 reverse)
{
    uint32 image, count, visited = 0, binding, animation;
    uint32 head = reverse ? 0x7C : 0x78;
    uint32 next = reverse ? 0xCC : 0xD0;
    if (r_u32(item + head)) {
        count = r_u32(item + 0x80);
        image = r_u32(item + 0x74);
        if ((sint32)count > 0) {
            do {
                image = r_u32(image + next);
                if (!image) image = r_u32(item + head);
                ++visited;
                if (!r_u8(image + 0x3A)) {
                    binding = r_u32(item + 0x84);
                    w_u32(item + 0x74, image);
                    if (binding) w_u32(binding, r_u32(image + 0xD8));
                    return;
                }
                count = r_u32(item + 0x80);
            } while ((sint32)visited < (sint32)count);
        }
    }
    if (!reverse) {
        binding = r_u32(item + 0x84);
        if (binding) {
            image = r_u32(item + 0x74);
            w_u32(binding, r_u32(image + 0xD8));
        }
    }
    animation = r_u32(item + 0x8C);
    if (animation) {
        animation = r_u32(animation + (reverse ? 0x134 : 0x138));
        w_u32(item + 0x8C, animation);
        if (!animation) {
            animation = r_u32(item + (reverse ? 0x94 : 0x90));
            w_u32(item + 0x8C, animation);
        }
    }
    binding = r_u32(item + 0x9C);
    if (binding) {
        animation = r_u32(item + 0x8C);
        w_u32(binding, r_u32(animation + 0x130));
    }
    animation = r_u32(item + 0x60);
    if (animation) {
        animation = r_u32(animation + (reverse ? 0x7C : 0x80));
        w_u32(item + 0x60, animation);
        if (!animation) {
            animation = r_u32(item + (reverse ? 0x68 : 0x64));
            w_u32(item + 0x60, animation);
        }
    }
}

static void multopt_nav_sample(uint32 data, sint32 sample)
{
    uint32 bank, voice, table, left, right, rate, variation;
    sint32 bank_id;
    bank = r_u32(data);
    if (!bank) {
        w_u32(0x8007C218, 0xFFFFFFFE);
        return;
    }
    voice = shell_sub_8006349C();
    table = r_u32(bank + 0xC);
    w_u32(0x8007C374, voice);
    w_u32(table + sample * 4, voice);
    bank_id = r_s16(bank);
    left = r_u8(bank + 0x10);
    right = r_u8(bank + 0x11);
    rate = r_u32(bank + 4);
    variation = r_u32(bank + 8);
    shell_sub_80063510(bank_id, sample, voice, left, right, rate, variation);
}

void sub_80069284(uint32 screen, uint32 event)
{
    uint32 active, data, target, item, image, id;
    sint32 sample;
    FUNCTION_MARKER(0x80069284, "SHELL.BIN");
    active = r_u8(0x8007BB10);
    data = r_u32(screen + 0x50);
    if (!active) return;
    if (r_u32(0x8007BB14) == 2) {
        w_u8(screen + 0x75, 1);
        if (r_u8(data + 0x14)) target = shell_title_find_screen(0x8003B4A8, NULL);
        else {
            item = r_u32(screen + 0x1C);
            target = r_u32(item + 0x3C);
        }
        w_u32(0x8007BA68, target);
        return;
    }
    if (event == 2) {
        shell_sub_8004DE14();
        return;
    }
    if (event == 7) {
        w_u8(data + 0x14, 1);
        shell_sub_8004DE14();
        return;
    }
    if (event == 3) multopt_nav_item(screen, 0);
    if (event == 4) multopt_nav_item(screen, 1);
    if (event == 5 || event == 6) {
        item = r_u32(screen + 0x1C);
        if (item) multopt_nav_image(item, event == 6);
        item = r_u32(screen + 0x1C);
        id = r_u32(item + 0x38);
        if (id == 1) sample = 46;
        else if (id == 2) sample = 44;
        else {
            image = r_u32(item + 0x74);
            sample = r_s32(image + 0xD8) < 5 ? 45 : 43;
        }
        multopt_nav_sample(data, sample);
    }
}

uint32 sub_80069948(uint32 screen)
{
    uint32 active, data;
    FUNCTION_MARKER(0x80069948, "SHELL.BIN");
    active = r_u8(0x8007BA88);
    data = r_u32(screen + 0x50);
    if (!active) return 0;
    if (shell_sub_8005F258(6)) {
        multopt_nav_sample(data, 7);
        return 2;
    }
    if (shell_sub_8005F258(18) || shell_sub_8005F258(20)) {
        multopt_nav_sample(data, 5);
        return 3;
    }
    if (shell_sub_8005F258(19) || shell_sub_8005F258(21)) {
        multopt_nav_sample(data, 5);
        return 4;
    }
    if (shell_sub_8005F258(22) || shell_sub_8005F258(24)) return 5;
    if (shell_sub_8005F258(30) || shell_sub_8005F258(26) ||
        shell_sub_8005F258(28) || shell_sub_8005F258(27) ||
        shell_sub_8005F258(29) || shell_sub_8005F258(32)) {
        multopt_nav_sample(data, 23);
    }
    return 0;
}
