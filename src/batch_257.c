#include "batch.h"

uint32 level_load_cached_file(uint32 filename, uint32 size_output, uint32 supplied_buffer)
{
    FILE_ENTRY *cached;
    uint32 size, result;
    FUNCTION_MARKER(0x80049AC4, "LEVEL.BIN");
    cached = cached_file_info_native(0, filename);
    if (cached)
    {
        result = read_cached_asset(cached->id, cached->size, supplied_buffer, &size);
    }
    else
    {
        result = read_asset(filename, supplied_buffer, &size);
    }
    if (size_output) w_u32(size_output, size);
    return result;
}
