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
    uint32 file_id, size, offset, consumed, remaining;
    uint8 *buffer;
    uint32 capacity, written;
    uint8 active, failed;
} LEVEL_STREAM;

typedef struct
{
    FILE_ENTRY *first;
    LEVEL_STREAM streams[2];
    uint32 resume_level;
} LEVEL_FILES;

typedef void (*STREAM_CALLBACK)(void);

typedef enum
{
    FILE_MODULE_ANY,
    FILE_MODULE_LEVEL,
    FILE_MODULE_MULTIPLAYER
} FILE_MODULE;

typedef void (*FILE_READ_CALLBACK)(void);

typedef struct
{
    FILE_READ_CALLBACK callback;
    FILE_MODULE owner;
    uint32 ready, pending;
    sint32 status;
} ASSET_READER;

extern LEVEL_FILES level_files;
extern ASSET_READER asset_reader;

void clear_file_cache(void);
FILE_ENTRY *file_cache_lookup(const char *path, uint32 path_bytes);
uint8 *begin_asset_stream(uint32 peer_overlay, const char *filename, uint32 filename_bytes, uint32 slot, uint32 count, uint8 *buffer, TSP_REGION *region);
FILE_READ_CALLBACK file_set_read_callback(FILE_MODULE owner, FILE_READ_CALLBACK callback);
sint32 asset_copy_path(uint32 file_id, char *name, uint32 capacity, uint32 *byte_count);
PsxInterruptCallback stop_disc_service(void);
void cancel_asset_reads(void);
FILE_ENTRY *file_list_add_path(const char *path, uint32 path_bytes);
uint32 build_disc_path(char *path, uint32 capacity, const char *filename, uint32 filename_bytes, uint32 cdrom_prefix);
sint32 file_poll_read(void);
uint32 initialize_asset_reader(void);
uint32 reset_asset_reader(void);
void music_stream_start_path(uint32 image, const char *path, uint32 path_bytes);
void music_stream_poll(void);
void music_stream_close(void);
size_t asset_read(FILE *file, void *buffer, uint32 bytes);
void asset_name_host(const char *filename, char name[128]);
FILE *open_host_asset(const char *filename);
uint8 *read_asset_bytes(const char *filename, uint32 *size);
void file_read_complete(void);
void file_stream_read(uint32 image, uint32 offset, uint32 bytes, uint32 slot);
uint32 allocate_scene_variant(const uint32 header[512], uint32 *sel);

#endif
