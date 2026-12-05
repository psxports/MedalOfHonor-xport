#include "batch.h"
#include <stdlib.h>
#include <string.h>

void sub_8006D050(uint32 screen)
{
    static const uint32 image_ids[3] = {0, 2, 1};
    static const uint32 image_formats[3] = {0x8003B6CC, 0x8003B6DC, 0x8003B6EC};
    char resource_name[64], prefix[16], image_name[64];
    uint32 mode, data, raw_page, prefix_format, prefix_bytes, index, group, image;
    sint32 chapter, page;
    FUNCTION_MARKER(0x8006D050, "SHELL.BIN");
    mode = r_u32(0x8007E874);
    data = r_u32(screen + 0x50);
    if (mode == 1)
    {
        chapter = 15;
        page = 1;
    }
    else if (mode == 2)
    {
        chapter = 15;
        page = 2;
    }
    else
    {
        raw_page = r_u32(0x8007E870);
        chapter = (sint32)(raw_page - 1) / 10 + 1;
        page = (sint32)raw_page % 10;
        if (page == 0) page = 10;
    }
    prefix_format = mode == 3 ? 0x8003B6A8 : 0x8003B6A0;
    /* retain only the bytes actually initialized by the formatter */
    prefix_bytes = format_no_arguments_native(prefix, sizeof(prefix), prefix_format, 0x8002E168) + 1;
    format_indexed_path_native(resource_name, sizeof(resource_name), 0x8003B6B4, 0x8002E168, prefix, prefix_bytes, chapter, page);
    for (index = 0; index < 3; ++index)
    {
        image = 0;
        group = r_u32(screen + 0x40);
        if (group && (sint32)(r_u32(group + 0x80) - 1) >= (sint32)image_ids[index])
        {
            image = r_u32(group + 0x78);
            while (image)
            {
                if (r_u32(image + 0xD8) == image_ids[index])
                    break;
                image = r_u32(image + 0xD0);
            }
        }
        format_indexed_path_native(image_name, sizeof(image_name), image_formats[index], 0x8002E168, prefix, prefix_bytes, chapter, page);
        if (!xport_guest_copy(xport_guest_ref(image), xport_host_ref(image_name), strlen(image_name) + 1))
            abort();
    }
    shell_load_screen_resource_host(data, resource_name);
    w_u8(data + 0x18, 0);
}
