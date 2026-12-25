#include <stdio.h>
#include <string.h>
#include "psx.h"
#include "batch.h"

FILE_ENTRY *file_cache_lookup(const char *path, uint32 path_bytes)
{
    const char *basename;
    FILE_ENTRY *record;
    if (!path || !path_bytes || !xport_memory_readable(path, path_bytes) ||
        memchr(path, 0, path_bytes) != path + path_bytes - 1)
        draft_fail_fast("Invalid file-cache path", 0);
    basename = strrchr(path, '\\');
    for (record = level_files.first; record; record = record->next) {
        if (!basename)
            draft_fail_fast("File-cache path has no basename separator", 0);
        if (!strncmp(record->name, basename + 1, strlen(record->name))) {
            printf("Found %s in the FileList\n", path);
            return record;
        }
    }
    return NULL;
}

FILE_ENTRY *level_find_cached_file(const char *filename, uint32 bytes)
{
    FUNCTION_MARKER(0x8004A194, "LEVEL.BIN");
    return file_cache_lookup(filename, bytes);
}
