#include <string.h>
#include <stdlib.h>
#include "batch.h"



uint32 upload_tim_sequence(const uint8 *resource, uint32 readable_bytes, uint32 *end)
{
    uint32 cursor = 0, available = readable_bytes, count = 0;
    uint32 mode, block_bytes;
    GpuTimImage image;
    if (!resource || ((uintptr)resource & 3u) || readable_bytes < 4)
        abort();
    for (;;)
    {
        /* complete file extent ends the sequence without a synthetic header */
        if (!available)
            break;
        if ((cursor & 3) || available < 4)
            abort();
        uint32 magic;
        memcpy(&magic, resource + cursor, sizeof(magic));
        if (magic != 0x10)
            break;
        if (available < 8 || !gpu_read_tim_body(resource + cursor + 4, available - 4, &image))
            abort();
        tim_upload_payload_native(resource, readable_bytes, &image.pixels, image.pixel_data);
        cursor += 8;
        available -= 8;
        mode = image.mode;
        ++count;
        if (mode & 8)
        {
            tim_upload_payload_native(resource, readable_bytes, &image.clut, image.clut_data);
            memcpy(&block_bytes, resource + cursor, sizeof(block_bytes));
            if (block_bytes > available)
                abort();
            cursor += block_bytes;
            available -= block_bytes;
        }
        if ((cursor & 3) || available < 4)
            abort();
        memcpy(&block_bytes, resource + cursor, sizeof(block_bytes));
        if (block_bytes > available)
            abort();
        cursor += block_bytes;
        available -= block_bytes;
    }
    if (end) *end = cursor;
    return count;
}

/* original sha256: 014a29438aa05d3d570bd1f3519672e36ef7dc5a8ec8e58cbd4175ddc3087939 */
uint32 level_upload_return_images(const uint8 *resource, uint32 readable_bytes)
{
    FUNCTION_MARKER(0x80086670, "LEVEL.BIN");
    return upload_tim_sequence(resource, readable_bytes, NULL);
}
