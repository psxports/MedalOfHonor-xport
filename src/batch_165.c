#include "batch.h"
#include <stdlib.h>

typedef struct POSTMIS_FORMAT_ARGUMENT {
    uint32 value;
    uint32 consumed;
} POSTMIS_FORMAT_ARGUMENT;

static sint32 postmis_read_brief_argument(void *context, PsxFormatArgumentKind kind, PsxFormatArgument *argument)
{
    POSTMIS_FORMAT_ARGUMENT *input = context;
    if (kind != PSX_FORMAT_SIGNED_WORD || input->consumed) return 0;
    argument->value = input->value;
    input->consumed = 1;
    return 1;
}

static uint32 postmis_find_brief_movie(uint32 number)
{
    uint32 defaults[3], width, capacity, target;
    POSTMIS_FORMAT_ARGUMENT argument;
    char *name;
    defaults[0] = r_u32(0x8002E168);
    defaults[1] = r_u32(0x8002E16C);
    defaults[2] = r_u32(0x8002E170);
    width = (sint32)defaults[1] > 0 ? defaults[1] : 0;
    capacity = width > 528 ? width : 528;
    capacity += 10;
    name = malloc(capacity);
    if (!name) abort();
    argument.value = number;
    argument.consumed = 0;
    psx_format_arguments(xport_host_ref(name), xport_guest_ref(0x8003B5CC),
        xport_host_ref(defaults), postmis_read_brief_argument, &argument);
    target = shell_title_find_screen(0, name);
    free(name);
    return target;
}

static void postmis_action_cycle_item(uint32 screen, uint32 reverse)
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

static void postmis_action_cycle_image(uint32 item, uint32 reverse)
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

void sub_8006B664(uint32 screen, uint32 event)
{
    uint32 action, target, item, number, profile;
    FUNCTION_MARKER(0x8006B664, "SHELL.BIN");
    if (!r_u8(0x8007BB10)) return;
    if (r_u32(0x8007BB14) == 2) {
        w_u8(screen + 0x75, 1);
        action = r_u32(0x8007E85C);
        if (action == 6) {
            if (r_u32(0x80038D58)) sub_800622D8(0);
            if (!r_u32(0x80039C84)) {
                number = r_u32(0x80039C88) + 1;
                target = postmis_find_brief_movie(number);
                w_u32(0x8007BA68, target);
                w_u8(0x8007BFD0, 0);
            } else {
                target = shell_title_find_screen(0x8003B5D8, NULL);
                w_u32(0x8007BA68, target);
            }
            shell_sub_80062108(1);
            return;
        }
        if (action == 2) {
            profile = r_u32(0x80039C90);
            w_u8(0x8007E859, 1);
            if (!profile) target = shell_title_find_screen(0x8003B5E8, NULL);
            else {
                item = r_u32(screen + 0x1C);
                target = r_u32(item + 0x3C);
            }
            w_u32(0x8007BA68, target);
            return;
        }
        if (action == 9) {
            if (!r_u8(0x8007E858) && r_u32(0x80038D58)) sub_800622D8(1);
            target = shell_title_find_screen(0x8003B5E0, NULL);
            w_u32(0x8007BA68, target);
            return;
        }
        if (action == 12) {
            if (!r_u8(0x8007E858)) sub_800622D8(1);
            shell_sub_80062108(1);
            target = shell_title_find_screen(0x8003B5D8, NULL);
            w_u32(0x8007BA68, target);
        }
        return;
    }
    if (event == 2 || event == 6 || event == 9 || event == 12) {
        w_u32(0x8007E85C, event);
        shell_sub_8004DE14();
        return;
    }
    if (event == 3) postmis_action_cycle_item(screen, 0);
    if (event == 4) postmis_action_cycle_item(screen, 1);
    if (event == 5) sub_8006AC0C(screen, 1, 2);
    if (event == 7) sub_8006AC0C(screen, 1, 1);
    if (event == 8) sub_8006AC0C(screen, 0, 0);
    if (event == 10 || event == 11) {
        item = r_u32(screen + 0x1C);
        if (item) postmis_action_cycle_image(item, event == 11);
    }
}
