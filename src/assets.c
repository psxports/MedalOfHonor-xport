#include "assets.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(AP_WEB)
    #include "psx_spu.h"
    #include "audio.h"
#endif

#include "diagnostics.h"
#include "game_main.h"
#include "heap.h"
#include "level2p_music.h"
#include "level2p_world.h"
#include "level_music.h"
#include "level_world.h"
#include "terrain.h"

static uint32 asset_find_file(FILE_ENTRY *file_info, const char *path, uint32 path_bytes);

LEVEL_FILES level_files;

#if defined(AP_WEB)
static struct
{
    XportVagStream *source;
    char path[128];
    uint32 image, size;
} music;
#endif

typedef struct
{
    char name[128];
    uint32 bytes;
} ASSET_FILE;

static ASSET_FILE *asset_files;
static uint32 asset_file_count, asset_file_capacity;

void clear_file_cache(void)
{
    while (level_files.first)
    {
        FILE_ENTRY *entry = level_files.first;
        level_files.first = entry->next;
        free(entry);
    }
}

FILE_ENTRY *file_cache_lookup(const char *path, uint32 path_bytes)
{
    const char *basename;
    FILE_ENTRY *cached_file;
    if (!path || !path_bytes || !xport_memory_readable(path, path_bytes) || memchr(path, 0, path_bytes) != path + path_bytes - 1)
        runtime_error("Invalid file-cache path", 0);
    basename = strrchr(path, '\\');
    for (cached_file = level_files.first; cached_file; cached_file = cached_file->next)
    {
        if (!basename)
            runtime_error("File-cache path has no basename separator", 0);
        if (!strncmp(cached_file->name, basename + 1, strlen(cached_file->name)))
        {
            printf("Found %s in the FileList\n", path);
            return cached_file;
        }
    }
    return NULL;
}

uint8 *begin_asset_stream(uint32 peer_overlay, const char *filename, uint32 filename_bytes, uint32 slot, uint32 count, uint8 *buffer, TSP_REGION *region)
{
    char path[128];
    const char *basename = NULL;
    FILE_ENTRY *cached_file;
    LEVEL_STREAM *stream;
    uint32 size, capacity, path_bytes;
    if (peer_overlay > 1)
        runtime_error("Invalid file-stream overlay", peer_overlay);
#if defined(AP_WEB)
    if (slot == 1)
    {
        if (!music.source || !music.size || peer_overlay != music.image || buffer != level_audio.samples || count != sizeof(level_audio.samples))
            runtime_error("Invalid music stream", peer_overlay);
        level_files.streams[1] = (LEVEL_STREAM){.size = music.size, .buffer = buffer, .capacity = count, .active = 1};
        file_stream_read(peer_overlay, 1);
        return buffer;
    }
#endif
    cached_file = level_files.first;
    path_bytes = asset_cache_path(path, sizeof(path), filename, filename_bytes);
    basename = strrchr(path, '\\');
    if (basename)
        ++basename;
    while (cached_file && (!basename || strcmp(cached_file->name, basename)))
    {
        cached_file = cached_file->next;
    }
    if (!cached_file)
    {
        cached_file = file_list_add_path(path, path_bytes);
        if (!cached_file)
            return 0;
    }
    if (slot > 1)
        runtime_error("Invalid file stream slot", slot);
    stream = &level_files.streams[slot];
    size = cached_file->size;
    if (!size || size > 0x7FFFF000)
        return 0;
    capacity = slot ? count : size;
    if (region)
    {
        if (slot || size >= sizeof(region->file) || region->reservation && size > compartments.largest_file)
            runtime_error("TSP file exceeds its allocated input buffer", size);
        region->allocation = region->reservation ? region->reservation : game_heap_allocate(capacity);
        if (!region->allocation)
            return NULL;
        buffer = region->file;
    }
    else if (!buffer)
    {
        buffer = malloc(capacity);
        if (!buffer)
            return NULL;
    }
    *stream = (LEVEL_STREAM){.file_id = cached_file->id, .size = size, .buffer = buffer, .capacity = capacity, .active = 1};
    file_stream_read(peer_overlay, slot);
    return stream->buffer;
}

static sint32 asset_name_normalize(const char *src, char name[128])
{
    uint32 count = 0;
    uint8 c;
    if (!src)
        return 0;
    while (*src == '/' || *src == '\\')
    {
        ++src;
    }
    while ((c = (uint8)*src++) != 0 && c != ';')
    {
        if (count == 127)
            return 0;
        if (c == '\\')
            c = '/';
        if (c >= 'a' && c <= 'z')
            c -= 'a' - 'A';
        name[count++] = (char)c;
    }
    name[count] = 0;
    return count && !strstr(name, "..");
}

void music_stream_close(void)
{
    level_files.streams[1].active = 0;
#if defined(AP_WEB)
    xport_vag_close(music.source);
    memset(&music, 0, sizeof(music));
#endif
}

void music_stream_poll(void)
{
#if defined(AP_WEB)
    XportVagInfo info;
    sint32 ready;
    if (!music.source || music.size)
        return;
    if (active_module != music.image + 1)
        runtime_error("Unexpected music overlay", active_module);
    ready = xport_vag_info(music.source, &info);
    if (!ready)
        return;
    if (ready < 0 || info.channels != 1 || info.sample_rate != 22050 || info.frames % 28)
        runtime_error("Invalid music format", music.image);
    uint32 bytes = info.frames / 28 * 16;
    if (bytes < 2 * sizeof(level_audio.samples))
        runtime_error("Short music track", bytes);
    /* prime both the spu blocks and the next transfer before key-on */
    ready = xport_vag_available(music.source);
    if (ready < 0)
        runtime_error("Cannot buffer music", music.image);
    if ((uint32)ready < 2 * sizeof(level_audio.samples) / 16)
        return;
    music.size = bytes;
    uint32 length = (uint32)strlen(music.path) + 1;
    if (music.image)
        multiplayer_start_music_stream(music.path, length);
    else
        level_start_music_stream(music.path, length);
#endif
}

void music_stream_start_path(uint32 image, const char *path, uint32 path_bytes)
{
    if (image > 1 || active_module != image + 1)
        runtime_error("Invalid music overlay", image);
#if defined(AP_WEB)
    char name[128];
    if (!path || !path_bytes || !xport_memory_readable(path, path_bytes) || memchr(path, 0, path_bytes) != path + path_bytes - 1 || !asset_name_normalize(path, name))
        runtime_error("Invalid music path", image);
    char *base = strrchr(name, '/');
    char *ext = strrchr(name, '.');
    if (!base || !ext || ext <= base + 1 || strcmp(ext, ".VB"))
        runtime_error("Invalid music filename", image);
    *ext = 0;
    music_stream_close();
    int length = snprintf(music.path, sizeof(music.path), "MUSIC/%s.VAG", base + 1);
    if (length < 0 || length >= sizeof(music.path))
        runtime_error("Music path too long", image);
    music.image = image;
    music.source = xport_vag_open(music.path);
    if (!music.source)
        runtime_error("Cannot open music", image);
    music_stream_poll();
#else
    if (image)
        multiplayer_start_music_stream(path, path_bytes);
    else
        level_start_music_stream(path, path_bytes);
#endif
}

#if defined(AP_WEB)
static uint32 read_music_blocks(uint32 offset, uint8 *output, uint32 bytes)
{
    if (!offset)
        xport_vag_rewind(music.source);
    sint32 available = xport_vag_available(music.source);
    if (available < 0 || bytes % 16)
        runtime_error("Invalid music data", offset);
    if ((uint32)available < bytes / 16)
    {
        /* keep the spu running without advancing the track during a network stall */
        memset(output, 0, bytes);
        level_audio.remaining += bytes;
        return 0;
    }
    if (xport_vag_read(music.source, output, NULL, bytes / 16) != (sint32)(bytes / 16))
        runtime_error("Cannot read music blocks", offset);
    return bytes;
}
#endif

static uint32 asset_register_file(const char *src, uint32 *byte_count)
{
    char name[128], path[133];
    FILE *file;
    long bytes;
    uint32 idx, capacity;
    ASSET_FILE *resized;
    if (!byte_count || !asset_name_normalize(src, name))
        return 0;
    snprintf(path, sizeof(path), "DATA/%s", name);
    file = xport_fopen(path, "rb");
    if (!file)
        return 0;
    if (fseek(file, 0, SEEK_END) || (bytes = ftell(file)) < 0 || (uint64)bytes > 0xFFFFFFFF)
    {
        fclose(file);
        return 0;
    }
    if (fclose(file))
        return 0;
    for (idx = 0; idx < asset_file_count; ++idx)
    {
        if (!strcmp(asset_files[idx].name, name))
            break;
    }
    if (idx == asset_file_count)
    {
        if (asset_file_count == asset_file_capacity)
        {
            capacity = asset_file_capacity ? asset_file_capacity * 2 : 32;
            if (capacity <= asset_file_capacity || capacity > (size_t)-1 / sizeof(*asset_files))
                return 0;
            resized = realloc(asset_files, capacity * sizeof(*asset_files));
            if (!resized)
                return 0;
            asset_files = resized;
            asset_file_capacity = capacity;
        }
        strcpy(asset_files[idx].name, name);
        ++asset_file_count;
    }
    asset_files[idx].bytes = (uint32)bytes;
    *byte_count = (uint32)bytes;
    return idx + 1;
}

sint32 asset_copy_path(uint32 file_id, char *name, uint32 capacity, uint32 *byte_count)
{
    ASSET_FILE *file;
    if (!file_id || file_id > asset_file_count || !name || !byte_count)
        return 0;
    file = &asset_files[file_id - 1];
    if (strlen(file->name) >= capacity)
        return 0;
    strcpy(name, file->name);
    *byte_count = file->bytes;
    return 1;
}

static sint32 asset_read_bytes(uint32 file_id, uint32 offset, uint32 bytes, void *output)
{
    char name[128], path[133];
    uint32 size;
    FILE *file;
    sint32 complete;
    if (!asset_copy_path(file_id, name, sizeof(name), &size) || offset > size || bytes > size - offset || offset > LONG_MAX || !output && bytes)
        return 0;
    snprintf(path, sizeof(path), "DATA/%s", name);
    file = xport_fopen(path, "rb");
    if (!file)
        return 0;
    complete = !fseek(file, (long)offset, SEEK_SET) && xport_fread(output, 1, bytes, file) == bytes && !ferror(file);
    if (fclose(file))
        complete = 0;
    return complete;
}

FILE_ENTRY *file_list_add_path(const char *path, uint32 path_bytes)
{
    FILE_ENTRY **tail = &level_files.first;
    FILE_ENTRY *node;
    const char *basename;
    uint32 basename_bytes;
    while (*tail)
    {
        tail = &(*tail)->next;
    }
    node = malloc(sizeof(*node));
    if (!node)
    {
        printf("FILELIST Malloc Failed!\n");
        return NULL;
    }
    if (!asset_find_file(node, path, path_bytes))
    {
        free(node);
        return NULL;
    }
    basename = strrchr(path, '\\') + 1;
    basename_bytes = path_bytes - (uint32)(basename - path);
    if (basename_bytes > sizeof(node->name))
        runtime_error("File-list basename exceeds capacity", basename_bytes);
    memcpy(node->name, basename, basename_bytes);
    node->next = NULL;
    *tail = node;
    return node;
}

uint32 asset_cache_path(char *path, uint32 capacity, const char *filename, uint32 filename_bytes)
{
    uint32 input, output = 0;
    uint8 byte;
    if (!path || capacity < 4 || !filename || !filename_bytes || filename_bytes > capacity || !xport_memory_readable(filename, filename_bytes) || memchr(filename, 0, filename_bytes) != filename + filename_bytes - 1)
        runtime_error("Invalid native file-list name", 0);
    if (filename[0] != '\\')
        path[output++] = '\\';
    for (input = 0; input + 1 < filename_bytes; ++input)
    {
        if (output >= capacity - 3)
            runtime_error("Native file-list path exceeds capacity", 0);
        byte = (uint8)filename[input];
        path[output++] = byte < 0x61 ? byte : (uint8)(byte - 0x20);
    }
    if (capacity - output < 3)
        runtime_error("Native file-list path exceeds capacity", 0);
    memcpy(path + output, ";1", 3);
    return output + 3;
}

void asset_name_host(const char *filename, char name[128])
{
    uint32 idx;
    uint8 byte;
    if (!filename)
        runtime_error("Missing native resource name", 0);
    while (*filename == '\\' || *filename == '/')
    {
        ++filename;
    }
    for (idx = 0; idx < 127; ++idx)
    {
        byte = filename[idx];
        if (!byte || byte == ';')
            break;
        if (byte >= 0x61)
            byte -= 0x20;
        name[idx] = byte == 0x5C ? '/' : byte;
    }
    if (idx == 127 && filename[idx] && filename[idx] != ';')
        runtime_error("Asset name exceeds native path capacity", 0);
    name[idx] = 0;
    if (!idx || strstr(name, ".."))
        runtime_error("Invalid native asset name", 0);
}

static uint32 asset_find_file(FILE_ENTRY *file_info, const char *path, uint32 path_bytes)
{
    char name[128];
    if (!path || !path_bytes || !xport_memory_readable(path, path_bytes) || memchr(path, 0, path_bytes) != path + path_bytes - 1)
        runtime_error("Invalid bounded native metadata path", 0);
    if (path[0] != 0x5C || path_bytes == 2 || path[1] == 0x5C)
        return 0;
    asset_name_host(path, name);
    file_info->id = asset_register_file(name, &file_info->size);
    return file_info->id && file_info->size;
}

FILE *open_host_asset(const char *filename)
{
    char name[128], path[133];
    asset_name_host(filename, name);
    memcpy(path, "DATA/", 5);
    memcpy(path + 5, name, strlen(name) + 1);
    return xport_fopen(path, "rb");
}

uint8 *read_asset_bytes(const char *filename, uint32 *size)
{
    long len;
    *size = 0;
    FILE *file = open_host_asset(filename);
    if (!file)
        return NULL;
    if (fseek(file, 0, SEEK_END) || (len = ftell(file)) < 0 || (uint64)len > 0xFFFFFFFE || fseek(file, 0, SEEK_SET))
    {
        fclose(file);
        return NULL;
    }
    *size = (uint32)len;
    uint8 *contents = malloc(*size + 1);
    if (!contents)
    {
        fclose(file);
        return NULL;
    }
    size_t received = xport_fread(contents, 1, *size, file);
    uint32 failed = received != *size || ferror(file);
    if (fclose(file) || failed)
    {
        free(contents);
        return NULL;
    }
    contents[*size] = 0;
    return contents;
}

void file_stream_read(uint32 image, uint32 slot)
{
    LEVEL_STREAM *stream;
    uint32 bytes;
    if (image > 1 || slot > 1 || active_module != image + 1)
        runtime_error("Invalid native file stream", image);
    stream = &level_files.streams[slot];
    if (!stream->buffer || !stream->capacity || stream->offset > stream->size)
        runtime_error("Invalid asset stream", slot);
    bytes = stream->size - stream->offset;
    if (bytes > stream->capacity)
        bytes = stream->capacity;
    if (bytes < stream->capacity)
        memset(stream->buffer + bytes, 0, stream->capacity - bytes);
    if (!bytes)
    {
        stream->active = 0;
        return;
    }
#if defined(AP_WEB)
    if (slot == 1)
    {
        bytes = read_music_blocks(stream->offset, stream->buffer, bytes);
    }
    else
#endif
    {
        if (!asset_read_bytes(stream->file_id, stream->offset, bytes, stream->buffer))
            runtime_error("File stream read failed", stream->file_id);
    }
    stream->offset += bytes;
    stream->active = stream->offset < stream->size;
}

uint32 allocate_scene_variant(const uint32 header[512], uint32 *sel)
{
    uint32 count = header[0];
    *sel = 0;
    while ((sint32)count > 0)
    {
        uint32 allocation = game_heap_allocate(header[count]);
        if (allocation)
        {
            *sel = count;
            return allocation;
        }
        --count;
    }
    return 0;
}
