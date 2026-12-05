#include "batch.h"

void level_sub_800493A8(void)
{
    uint32 offset;
    FUNCTION_MARKER(0x800493A8, "LEVEL.BIN");
    if (!r_u8(0x80093B30)) return;
    if (!r_u32(0x800939F0)) return;
    w_u32(0x800939F0, 0);
    offset = r_u32(0x80093B18);
    level_sub_8004977C(offset, 0x19000, 0);
}

void level_sub_8004977C(uint32 offset, uint32 bytes, uint32 slot)
{
    FUNCTION_MARKER(0x8004977C, "LEVEL.BIN");
    file_stream_read_native(0, offset, bytes, slot);
}

void level_sub_80049854(uint32 slot, uint32 bytes)
{
    uint32 state = 0x80093B14 + slot * 32;
    FUNCTION_MARKER(0x80049854, "LEVEL.BIN");
    w_u8(state + 0x1D, 0);
    w_u32(state + 0x10, bytes);
    w_u32(state + 0x14, r_u32(state + 0x18));
    level_sub_8004977C(r_u32(state + 4), 0xA000, 1);
    w_u32(0x800939F0, 1);
    file_read_complete_native();
}

uint32 file_stream_begin_refs_native(uint32 peer_overlay, XportMemoryRef filename, uint32 filename_bytes, uint32 slot, uint32 count, uint32 buffer)
{
    char path[128];
    const char *basename = NULL;
    uint32 record, found = 0, cursor = 0, value, state, size, capacity, path_bytes;
    uint32 head, state_base;
    if (peer_overlay > 1) draft_fail_fast("Invalid file-stream overlay", peer_overlay);
    head = peer_overlay ? 0x8008FDF0 : 0x80093B10;
    state_base = peer_overlay ? 0x8008FDF4 : 0x80093B14;
    record = r_u32(head);
    if (filename.kind == XPORT_MEMORY_REF_GUEST)
        path_bytes = file_list_path_refs_native(xport_host_ref(path), sizeof(path), filename.guest_address);
    else if (filename.kind == XPORT_MEMORY_REF_HOST)
        path_bytes = file_name_path_native(path, sizeof(path),
            (const char *)filename.host_pointer, filename_bytes);
    else {
        draft_fail_fast("Invalid file-stream name reference", peer_overlay);
        return 0;
    }
    while (record && !found)
    {
        while (path[cursor])
        {
            if (path[cursor] == '\\') basename = path + cursor + 1;
            ++cursor;
        }
        if (basename && !strcmp_guest_native(record + 12, 16, basename,
            path_bytes - (uint32)(basename - path))) found = 1;
        else record = r_u32(record);
    }
    if (!found)
    {
        if (filename.kind == XPORT_MEMORY_REF_GUEST)
            record = peer_overlay ? level2p_sub_80049F28(filename.guest_address) :
                level_sub_80049540(filename.guest_address);
        else record = file_list_add_path_native(head, r_u32(head), path, path_bytes);
        if (!record) return 0;
    }
    if (slot > 1) draft_fail_fast("Invalid file stream slot", slot);
    state = state_base + slot * 32;
    w_u32(state, record + 4);
    size = r_u32(record + 8);
    if (!size || size > 0x7FFFF000u) return 0;
    capacity = slot ? 0xA000 : size;
    if (buffer && slot == 0 && size > r_u32(peer_overlay ? 0x80094C40 : 0x80098960))
        draft_fail_fast("TSP file exceeds its allocated input buffer", size);
    value = buffer ? buffer : sub_80036BF0(capacity);
    if (!value) return 0;
    w_u32(state + 0x14, value);
    w_u32(state + 0x18, value);
    w_u32(state + 4, 0);
    w_u32(state + 8, size);
    w_u32(state + 12, 0);
    w_u32(state + 0x10, slot ? count : size);
    w_u8(state + 0x1C, 1);
    w_u8(state + 0x1D, 0);
    w_u32(peer_overlay ? 0x8008FCD0 : 0x800939F0, 0);
    if (peer_overlay) level2p_sub_8004A164(0, slot ? 0xA000 : size, slot);
    else level_sub_8004977C(0, slot ? 0xA000 : size, slot);
    return r_u32(state + 0x18);
}

uint32 level_sub_800498B4(uint32 filename, uint32 slot, uint32 count, uint32 buffer)
{
    FUNCTION_MARKER(0x800498B4, "LEVEL.BIN");
    return file_stream_begin_refs_native(0, xport_guest_ref(filename), 0, slot, count, buffer);
}
