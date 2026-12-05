#include <stdlib.h>
#include "batch.h"

static void tim_count_upload(const uint8 *resource, uint32 readable_bytes, PSX_RECT *rectangle, const uint8 *pixels)
{
    size_t offset = pixels - resource;
    uint32 count, bytes;
    if (rectangle->w < 0 || rectangle->h < 0)
        abort();
    count = (uint32)rectangle->w * rectangle->h;
    bytes = ((count + 1) / 2) * 4;
    if (offset > readable_bytes || bytes > readable_bytes - offset)
        abort();
    /* the SDK borrows the source without modifying it */
    LoadImagePSX(rectangle, (uint32 *)pixels);
}

/* original sha256: 014a29438aa05d3d570bd1f3519672e36ef7dc5a8ec8e58cbd4175ddc3087939 */
uint32 sub_80086670(uint32 data, uint32 readable_bytes)
{
    const uint8 *resource;
    uint32 cursor = data, available = readable_bytes, count = 0;
    uint32 mode, block_bytes;
    GpuTimImage image;
    FUNCTION_MARKER(0x80086670, "LEVEL.BIN");
    if ((data & 3) || readable_bytes < 4 || readable_bytes > 0xFFFFFFFF - data)
        abort();
    resource = psx_addr(data, readable_bytes);
    if (!resource)
        abort();
    for (;;)
    {
        /* complete file extent ends the sequence without a synthetic header */
        if (!available)
            break;
        if ((cursor & 3) || available < 4)
            abort();
        if (r_u32(cursor) != 0x10)
            break;
        if (available < 8 || !gpu_read_tim_body(resource + (cursor - data) + 4, available - 4, &image))
            abort();
        tim_count_upload(resource, readable_bytes, &image.pixels, image.pixel_data);
        cursor += 8;
        available -= 8;
        mode = image.mode;
        ++count;
        if (mode & 8)
        {
            tim_count_upload(resource, readable_bytes, &image.clut, image.clut_data);
            block_bytes = r_u32(cursor);
            if (block_bytes > available)
                abort();
            cursor += block_bytes;
            available -= block_bytes;
        }
        if ((cursor & 3) || available < 4)
            abort();
        block_bytes = r_u32(cursor);
        if (block_bytes > available)
            abort();
        cursor += block_bytes;
        available -= block_bytes;
    }
    return count;
}
