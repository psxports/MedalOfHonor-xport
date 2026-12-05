#include "batch.h"

uint32 level_sub_80049AC4(uint32 filename, uint32 size_output, uint32 supplied_buffer)
{
    uint32 cached, lba, size, result;
    FUNCTION_MARKER(0x80049AC4, "LEVEL.BIN");
    /* TODO: bind original normalization and cache lookup through the native adapter */
    cached = cached_file_info_native(0, filename);
    if (cached)
    {
        lba = r_u32(cached);
        size = r_u32(cached + 4);
        result = read_cached_asset(lba, size, supplied_buffer, &size);
    }
    else
    {
        result = read_asset(filename, supplied_buffer, &size);
    }
    if (size_output) w_u32(size_output, size);
    return result;
}
