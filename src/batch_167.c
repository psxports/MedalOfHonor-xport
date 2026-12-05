#include "batch.h"
#include <stdlib.h>

typedef struct SLIDE_FORMAT_ARGUMENTS {
    uint32 values[2];
    uint32 cursor;
} SLIDE_FORMAT_ARGUMENTS;

static sint32 slide_read_format_argument(void *context, PsxFormatArgumentKind kind, PsxFormatArgument *argument)
{
    SLIDE_FORMAT_ARGUMENTS *input = context;
    if (kind != PSX_FORMAT_SIGNED_WORD || input->cursor >= 2) return 0;
    argument->value = input->values[input->cursor++];
    return 1;
}

static char *slide_format_name(uint32 format, uint32 mission, uint32 page, uint32 *length)
{
    uint32 defaults[3], width, field, count;
    uint64 capacity;
    SLIDE_FORMAT_ARGUMENTS arguments;
    char *name;
    defaults[0] = r_u32(0x8002E168);
    defaults[1] = r_u32(0x8002E16C);
    defaults[2] = r_u32(0x8002E170);
    width = (sint32)defaults[1] > 0 ? defaults[1] : 0;
    field = width > 528 ? width : 528;
    capacity = (uint64)field * 2 + 32;
    if (capacity > 0xFFFFFFFF || capacity > (size_t)-1) abort();
    name = malloc((size_t)capacity);
    if (!name) abort();
    arguments.values[0] = mission;
    arguments.values[1] = page;
    arguments.cursor = 0;
    count = psx_format_arguments(xport_host_ref(name), xport_guest_ref(format),
        xport_host_ref(defaults), slide_read_format_argument, &arguments);
    if (length) *length = count;
    return name;
}

static uint32 slide_find_image(uint32 group, uint32 id)
{
    uint32 count, image;
    if (!group) return 0;
    count = r_u32(group + 0x80) - 1;
    if ((sint32)count < (sint32)id) return 0;
    image = r_u32(group + 0x78);
    while (image) {
        if (r_u32(image + 0xD8) == id) return image;
        image = r_u32(image + 0xD0);
    }
    return 0;
}

static void slide_copy_image_name(uint32 image, char *name, uint32 length)
{
    if (image && !xport_guest_copy(xport_guest_ref(image), xport_host_ref(name), length + 1)) abort();
    free(name);
}

void sub_8006C858(uint32 screen)
{
    uint32 mission, page, data, group, image, length;
    char *resource_name, *image_name;
    FUNCTION_MARKER(0x8006C858, "SHELL.BIN");
    mission = r_u32(0x8007E868);
    page = r_u32(0x8007E86C);
    data = r_u32(screen + 0x50);
    resource_name = slide_format_name(0x8003B614, mission, page, NULL);
    group = r_u32(screen + 0x40);
    image = slide_find_image(group, 0);
    mission = r_u32(0x8007E868);
    page = r_u32(0x8007E86C);
    image_name = slide_format_name(0x8003B630, mission, page, &length);
    slide_copy_image_name(image, image_name, length);
    group = r_u32(screen + 0x40);
    image = slide_find_image(group, 2);
    mission = r_u32(0x8007E868);
    page = r_u32(0x8007E86C);
    image_name = slide_format_name(0x8003B644, mission, page, &length);
    slide_copy_image_name(image, image_name, length);
    group = r_u32(screen + 0x40);
    image = slide_find_image(group, 1);
    mission = r_u32(0x8007E868);
    page = r_u32(0x8007E86C);
    image_name = slide_format_name(0x8003B658, mission, page, &length);
    slide_copy_image_name(image, image_name, length);
    shell_load_screen_resource_host(data, resource_name);
    free(resource_name);
    w_u8(data + 0x18, 0);
}
