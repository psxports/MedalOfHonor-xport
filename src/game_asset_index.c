#include "batch.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

typedef struct {
    char name[128];
    uint32 bytes;
} AssetFile;

static AssetFile *asset_files;
static uint32 asset_file_count, asset_file_capacity;

static sint32 asset_name_normalize(const char *source, char name[128])
{
    uint32 count = 0;
    uint8 c;
    if (!source) return 0;
    while (*source == '/' || *source == '\\') ++source;
    while ((c = (uint8)*source++) != 0 && c != ';') {
        if (count == 127) return 0;
        if (c == '\\') c = '/';
        if (c >= 'a' && c <= 'z') c -= 'a' - 'A';
        name[count++] = (char)c;
    }
    name[count] = 0;
    return count && !strstr(name, "..");
}

uint32 native_asset_info(const char *source, uint32 *byte_count)
{
    char name[128], path[133];
    FILE *file;
    long bytes;
    uint32 index, capacity;
    AssetFile *resized;
    if (!byte_count || !asset_name_normalize(source, name)) return 0;
    snprintf(path, sizeof(path), "DATA/%s", name);
    file = xport_fopen(path, "rb");
    if (!file) return 0;
    if (fseek(file, 0, SEEK_END) || (bytes = ftell(file)) < 0 || (uint64)bytes > 0xFFFFFFFFu) {
        fclose(file);
        return 0;
    }
    if (fclose(file)) return 0;
    for (index = 0; index < asset_file_count; ++index)
        if (!strcmp(asset_files[index].name, name)) break;
    if (index == asset_file_count) {
        if (asset_file_count == asset_file_capacity) {
            capacity = asset_file_capacity ? asset_file_capacity * 2u : 32u;
            if (capacity <= asset_file_capacity || capacity > (size_t)-1 / sizeof(*asset_files)) return 0;
            resized = realloc(asset_files, capacity * sizeof(*asset_files));
            if (!resized) return 0;
            asset_files = resized;
            asset_file_capacity = capacity;
        }
        strcpy(asset_files[index].name, name);
        ++asset_file_count;
    }
    asset_files[index].bytes = (uint32)bytes;
    *byte_count = (uint32)bytes;
    return index + 1u;
}

sint32 native_asset_path(uint32 file_id, char *name, uint32 capacity, uint32 *byte_count)
{
    AssetFile *file;
    if (!file_id || file_id > asset_file_count || !name || !byte_count) return 0;
    file = &asset_files[file_id - 1u];
    if (strlen(file->name) >= capacity) return 0;
    strcpy(name, file->name);
    *byte_count = file->bytes;
    return 1;
}

sint32 asset_read_bytes_native(uint32 file_id, uint32 offset, uint32 bytes, void *output)
{
    char name[128], path[133];
    uint32 size;
    FILE *file;
    sint32 complete;
    if (!native_asset_path(file_id, name, sizeof(name), &size) ||
        offset > size || bytes > size - offset || offset > LONG_MAX || (!output && bytes)) return 0;
    snprintf(path, sizeof(path), "DATA/%s", name);
    file = xport_fopen(path, "rb");
    if (!file) return 0;
    complete = !fseek(file, (long)offset, SEEK_SET) && xport_fread(output, 1, bytes, file) == bytes && !ferror(file);
    if (fclose(file)) complete = 0;
    return complete;
}
