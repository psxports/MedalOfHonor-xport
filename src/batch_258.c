#include <stdlib.h>
#include "batch.h"
#include <string.h>

void level_continue_stream(void)
{
    FUNCTION_MARKER(0x800493A8, "LEVEL.BIN");
    LEVEL_STREAM *level = &level_files.streams[0];
    if (!level->active || !level_files.resume_level) return;
    level_files.resume_level = 0;
    level_read_stream(level->offset, 0x19000, 0);
}

void level_read_stream(uint32 offset, uint32 bytes, uint32 slot)
{
    FUNCTION_MARKER(0x8004977C, "LEVEL.BIN");
    file_stream_read_native(0, offset, bytes, slot);
}

void level_refill_music(uint32 slot, uint32 bytes)
{
    FUNCTION_MARKER(0x80049854, "LEVEL.BIN");
    LEVEL_STREAM *state = &level_files.streams[slot];
    state->failed = 0;
    state->remaining = bytes;
    state->written = 0;
    level_read_stream(state->offset, 0xA000, 1);
    level_files.resume_level = 1;
    file_read_complete_native();
}

uint8 *file_stream_begin_refs_native(uint32 peer_overlay, XportMemoryRef filename, uint32 filename_bytes, uint32 slot, uint32 count, uint8 *buffer, uint32 *tsp_address)
{
    char path[128];
    const char *basename = NULL;
    FILE_ENTRY *record;
    LEVEL_STREAM *state;
    uint32 size, capacity, path_bytes;
    if (peer_overlay > 1) draft_fail_fast("Invalid file-stream overlay", peer_overlay);
    record = level_files.first;
    if (filename.kind == XPORT_MEMORY_REF_GUEST)
        path_bytes = file_list_path_refs_native(xport_host_ref(path), sizeof(path), filename.guest_address);
    else if (filename.kind == XPORT_MEMORY_REF_HOST)
        path_bytes = file_name_path_native(path, sizeof(path),
            (const char *)filename.host_pointer, filename_bytes);
    else {
        draft_fail_fast("Invalid file-stream name reference", peer_overlay);
        return 0;
    }
    basename = strrchr(path, '\\');
    if (basename) ++basename;
    while (record && (!basename || strcmp(record->name, basename))) {
        record = record->next;
    }
    if (!record)
    {
        if (filename.kind == XPORT_MEMORY_REF_GUEST)
            record = peer_overlay ? multiplayer_cache_file(filename.guest_address) :
                level_cache_file(filename.guest_address);
        else record = file_list_add_path_native(path, path_bytes);
        if (!record) return 0;
    }
    if (slot > 1) draft_fail_fast("Invalid file stream slot", slot);
    state = &level_files.streams[slot];
    size = record->size;
    if (!size || size > 0x7FFFF000u) return 0;
    capacity = slot ? 0xA000 : size;
    if (tsp_address) {
        if (*tsp_address && size > compartments.largest_file)
            draft_fail_fast("TSP file exceeds its allocated input buffer", size);
        if (!*tsp_address) *tsp_address = sub_80036BF0(capacity);
        if (!*tsp_address) return NULL;
        buffer = psx_addr(*tsp_address, capacity);
        if (!buffer) draft_fail_fast("Invalid TSP buffer", *tsp_address);
    } else if (!buffer) {
        buffer = malloc(capacity);
        if (!buffer) return NULL;
    }
    *state = (LEVEL_STREAM){
        .file_id = record->id, .size = size, .buffer = buffer, .capacity = capacity,
        .remaining = slot ? count : size, .active = 1
    };
    level_files.resume_level = 0;
    if (peer_overlay) multiplayer_read_stream(0, slot ? 0xA000 : size, slot);
    else level_read_stream(0, slot ? 0xA000 : size, slot);
    return state->buffer;
}

uint8 *level_begin_stream(uint32 filename, uint32 slot, uint32 count, uint8 *buffer)
{
    FUNCTION_MARKER(0x800498B4, "LEVEL.BIN");
    return file_stream_begin_refs_native(0, xport_guest_ref(filename), 0, slot, count, buffer, NULL);
}
