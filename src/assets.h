#ifndef MOH_ASSETS_H
#define MOH_ASSETS_H

#include <stddef.h>
#include <stdio.h>

#include "psx.h"
#include "terrain.h"

typedef struct FILE_ENTRY
{
    struct FILE_ENTRY *next;
    uint32 id, size;
    char name[16];
} FILE_ENTRY;

typedef struct
{
    uint32 file_id, size, offset;
    uint8 *buffer;
    uint32 capacity;
    uint8 active;
} LEVEL_STREAM;

typedef struct
{
    FILE_ENTRY *first;
    LEVEL_STREAM streams[2];
} LEVEL_FILES;

extern LEVEL_FILES level_files;

void clear_file_cache(void);
FILE_ENTRY *file_cache_lookup(const char *path, uint32 path_bytes);
uint8 *begin_asset_stream(uint32 peer_overlay, const char *filename, uint32 filename_bytes, uint32 slot, uint32 count, uint8 *buffer, TSP_REGION *region);
sint32 asset_copy_path(uint32 file_id, char *name, uint32 capacity, uint32 *byte_count);
FILE_ENTRY *file_list_add_path(const char *path, uint32 path_bytes);
uint32 asset_cache_path(char *path, uint32 capacity, const char *filename, uint32 filename_bytes);
void music_stream_start_path(uint32 image, const char *path, uint32 path_bytes);
void music_stream_poll(void);
void music_stream_close(void);
void asset_name_host(const char *filename, char name[128]);
FILE *open_host_asset(const char *filename);
uint8 *read_asset_bytes(const char *filename, uint32 *size);
void file_stream_read(uint32 image, uint32 slot);
uint32 allocate_scene_variant(const uint32 header[512], uint32 *sel);

#endif
