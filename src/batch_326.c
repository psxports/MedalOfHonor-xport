#include "batch.h"
#include "psx_gpu.h"
#include <stdlib.h>

/* original SLUS_009.74:8001DBF4 sha256 55d7c704513dae68d1b1145d7786cb735796ed16bf68e9b16ef30e9e01dd73e8 */
uint32 sub_8001DBF4(uint32 data, uint32 metadata)
{
    const uint8 *resource, *output;
    uint32 readable_bytes, pixel_offset, image_words;
    uintptr resource_base, output_base;
    GpuTimImage image;
    FUNCTION_MARKER(0x8001DBF4, "SLUS_009.74");
    if ((data & 3) || !psx_addr(data, 4))
        abort();
    if (r_u32(data) != 0x10)
        return -1;
    /* native span: TODO bind the actual immutable resource extent */
    readable_bytes = tim_resource_extent_native(data);
    if (readable_bytes < 8 || readable_bytes > 0xFFFFFFFF - data)
        abort();
    resource = psx_addr(data, readable_bytes);
    if (!resource || (metadata & 3) || metadata > 0xFFFFFFFF - 20)
        abort();
    output = psx_addr(metadata, 20);
    if (!output)
        abort();
    resource_base = (uintptr)resource;
    output_base = (uintptr)output;
    if ((output_base >= resource_base && output_base - resource_base < readable_bytes)
        || (resource_base > output_base && resource_base - output_base < 20))
        abort();
    if (!gpu_read_tim_body(resource + 4, readable_bytes - 4, &image))
        abort();
    pixel_offset = image.pixel_data - resource;
    image_words = r_u32(data + pixel_offset - 12) >> 2;
    w_u32(metadata, image.mode);
    if (image.mode & 8)
    {
        w_u32(metadata + 4, data + 12);
        w_u32(metadata + 8, data + 20);
    }
    else
    {
        w_u32(metadata + 4, 0);
        w_u32(metadata + 8, 0);
    }
    w_u32(metadata + 12, data + pixel_offset - 8);
    w_u32(metadata + 16, data + pixel_offset);
    return (pixel_offset - 12) / 4 + image_words;
}
