#include "assets.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(AP_WEB)
    #include "psx_spu.h"
    #include "audio.h"
#endif

#include "callbacks.h"
#include "diagnostics.h"
#include "game_main.h"
#include "heap.h"
#include "level2p_music.h"
#include "level2p_world.h"
#include "level_music.h"
#include "level_world.h"
#include "terrain.h"

static void clear_asset_read_status(void);
static uint32 asset_find_file(FILE_ENTRY *file_info, const char *path, uint32 path_bytes);
static void file_require_module(FILE_MODULE owner);
static uint32 asset_reader_ready(void);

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

ASSET_READER asset_reader;

void clear_file_cache(void)
{
    while (level_files.first)
    {
        FILE_ENTRY **last = &level_files.first;
        while ((*last)->next)
        {
            last = &(*last)->next;
        }
        free(*last);
        *last = NULL;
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
        level_files.streams[1] = (LEVEL_STREAM){.size = music.size, .buffer = buffer, .capacity = count, .remaining = count, .active = 1};
        level_files.resume_level = 0;
        if (peer_overlay)
            multiplayer_read_stream(0, count, 1);
        else
            level_read_stream(0, count, 1);
        return buffer;
    }
#endif
    cached_file = level_files.first;
    path_bytes = build_disc_path(path, sizeof(path), filename, filename_bytes, 0);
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
    *stream = (LEVEL_STREAM){.file_id = cached_file->id, .size = size, .buffer = buffer, .capacity = capacity, .remaining = capacity, .active = 1};
    level_files.resume_level = 0;
    if (peer_overlay)
        multiplayer_read_stream(0, capacity, slot);
    else
        level_read_stream(0, capacity, slot);
    return stream->buffer;
}

FILE_READ_CALLBACK file_set_read_callback(FILE_MODULE owner, FILE_READ_CALLBACK callback)
{
    FILE_READ_CALLBACK prev = asset_reader.callback;
    FUNCTION_MARKER(0x80019640, "SLUS_009.74");
    file_require_module(owner);
    asset_reader.callback = callback;
    asset_reader.owner = callback ? owner : FILE_MODULE_ANY;
    asset_reader.pending = 0;
    return prev;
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

PsxInterruptCallback stop_disc_service(void)
{
    FUNCTION_MARKER(0x8001D180, "SLUS_009.74");
    return stop_disc_callbacks();
}

void cancel_asset_reads(void)
{
    FUNCTION_MARKER(0x8001AD98, "SLUS_009.74");
    clear_asset_read_status();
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

uint32 build_disc_path(char *path, uint32 capacity, const char *filename, uint32 filename_bytes, uint32 cdrom_prefix)
{
    uint32 input, output = 0;
    uint8 byte;
    if (!path || capacity < 4 || !filename || !filename_bytes || filename_bytes > capacity || !xport_memory_readable(filename, filename_bytes) || memchr(filename, 0, filename_bytes) != filename + filename_bytes - 1)
        runtime_error("Invalid native file-list name", 0);
    if (cdrom_prefix)
    {
        if (capacity < 10)
            runtime_error("Disc path prefix exceeds capacity", capacity);
        memcpy(path, "cdrom:", 6);
        output = 6;
    }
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

sint32 file_poll_read(void)
{
    if (!asset_reader.ready)
        return -1;
    file_read_complete();
    return asset_reader.status;
}

static void cancel_pending_read(void)
{
    asset_reader.pending = 0;
}

uint32 initialize_asset_reader(void)
{
    FILE *file;
    asset_reader = (ASSET_READER){0};
    file = xport_fopen("DATA/DATA/GLOBAL.RSC", "rb");
    if (!file)
        runtime_error("Initial GLOBAL.RSC unavailable", 0);
    if (fclose(file))
        runtime_error("Cannot close GLOBAL.RSC", 0);
    asset_reader.ready = 1;
    return 1;
}

uint32 reset_asset_reader(void)
{
    music_stream_close();
    cancel_pending_read();
    file_set_read_callback(FILE_MODULE_ANY, NULL);
    asset_reader.status = 0;
    return asset_reader_ready();
}

static void clear_asset_read_status(void)
{
    asset_reader.pending = 0;
    asset_reader.status = 0;
}

size_t asset_read(FILE *file, void *buffer, uint32 bytes)
{
    size_t received;
    asset_reader.status = 1;
    received = xport_fread(buffer, 1, bytes, file);
    asset_reader.status = received == bytes ? 0 : -1;
    return received;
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
    if (!asset_reader.ready)
        runtime_error("Native files are not initialized", 0);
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
    if (!asset_reader.ready)
        runtime_error("Native files are not initialized", 0);
    *size = 0;
    asset_reader.status = -1;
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
    asset_reader.status = 0;
    return contents;
}

static uint32 file_read_range(uint32 image, uint32 file_id, uint32 offset, uint32 bytes, uint8 *output)
{
    if (image > 1 || active_module != image + 1)
        runtime_error("File read belongs to a different overlay", image);
    if (!asset_reader.ready)
        runtime_error("Native files are not initialized", file_id);
    if (!output || !bytes)
        runtime_error("Invalid native file-read destination", file_id);
    asset_reader.status = 1;
    if (!asset_read_bytes(file_id, offset, bytes, output))
    {
        asset_reader.status = -1;
        return 0;
    }
    asset_reader.status = 0;
    asset_reader.pending = 1;
    return 1;
}

void file_read_complete(void)
{
    FILE_READ_CALLBACK callback;
    if (!asset_reader.pending)
        return;
    callback = asset_reader.callback;
    asset_reader.pending = 0;
    if (callback)
    {
        file_require_module(asset_reader.owner);
        callback();
    }
}

void file_stream_read(uint32 image, uint32 offset, uint32 bytes, uint32 slot)
{
    LEVEL_STREAM *stream;
    uint32 requested = bytes;
    sint32 complete;
    uint8 *output;
    if (image > 1 || slot > 1 || active_module != image + 1)
        runtime_error("Invalid native file stream", image);
    stream = &level_files.streams[slot];
    if (stream->consumed > stream->size || offset != stream->offset)
        runtime_error("Invalid byte cursor in file stream", offset);
    if (bytes > stream->size - stream->consumed)
        bytes = stream->size - stream->consumed;
    if (!bytes)
    {
        stream->active = 0;
        return;
    }
    if (stream->written > stream->capacity || (slot ? requested : bytes) > stream->capacity - stream->written)
        runtime_error("File stream exceeds buffer capacity", stream->file_id);
    output = stream->buffer + stream->written;
    if (slot == 1 && bytes < requested)
        memset(output, 0, requested);
#if defined(AP_WEB)
    if (slot == 1)
    {
        bytes = read_music_blocks(offset, output, bytes);
        complete = 1;
    }
    else
#endif
        complete = file_read_range(image, stream->file_id, offset, bytes, output);
    if (!complete)
    {
        stream->failed = 1;
        stream->active = 0;
        runtime_error("File stream read failed", stream->file_id);
    }
    stream->written += bytes;
    stream->offset += bytes;
    stream->consumed += bytes;
    stream->remaining = stream->remaining > bytes ? stream->remaining - bytes : 0;
    stream->active = stream->consumed < stream->size;
    file_read_complete();
}

static void file_require_module(FILE_MODULE owner)
{
    if (owner != FILE_MODULE_ANY && (uint32)owner != active_module)
        runtime_error("Inactive file-read callback module", (uint32)owner);
}

static uint32 asset_reader_ready(void)
{
    return asset_reader.ready;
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
