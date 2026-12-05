#include <stdio.h>
#include <string.h>
#include "psx.h"
#include "batch.h"

uint32 file_cache_lookup_refs_native(uint32 peer_overlay, XportMemoryRef filename, uint32 filename_bytes)
{
    uint32 record, basename = 0xFFFFFFFF, cursor = 0, length, index, left, first, second;
    uint8 value;
    const char *path = (const char *)filename.host_pointer;
    if (filename.kind == XPORT_MEMORY_REF_GUEST) value = r_u8(filename.guest_address);
    else {
        if (filename.kind != XPORT_MEMORY_REF_HOST || !path || !filename_bytes ||
            !xport_memory_readable(path, filename_bytes) ||
            memchr(path, 0, filename_bytes) != path + filename_bytes - 1)
            draft_fail_fast("Invalid native file-cache path", peer_overlay);
        memcpy(&value, path, sizeof(value));
    }
    record = r_u32(peer_overlay ? 0x8008FDF0 : 0x80093B10);
    if (value) {
        if (filename.kind == XPORT_MEMORY_REF_GUEST) value = r_u8(filename.guest_address);
        else memcpy(&value, path, sizeof(value));
        do {
            if (value == 0x5C) basename = cursor + 1;
            ++cursor;
            if (filename.kind == XPORT_MEMORY_REF_GUEST) value = r_u8(filename.guest_address + cursor);
            else memcpy(&value, path + cursor, sizeof(value));
        } while (value);
    }
    while (record) {
        if (basename == 0xFFFFFFFF)
            draft_fail_fast("File-cache path has no basename separator", peer_overlay);
        left = record + 12;
        length = strlen_guest_bounded(left, 16);
        /* byte bounds avoid the original short-name length-minus-four wrap */
        for (index = 0; index < length; ++index) {
            first = r_u8(left + index);
            if (filename.kind == XPORT_MEMORY_REF_GUEST)
                second = r_u8(filename.guest_address + basename + index);
            else {
                if (index >= filename_bytes - basename)
                    draft_fail_fast("File-cache prefix exceeds native path", peer_overlay);
                memcpy(&value, path + basename + index, sizeof(value));
                second = value;
            }
            if (first != second) break;
        }
        if (index == length) {
            if (filename.kind == XPORT_MEMORY_REF_GUEST) {
                printf((const char *)psx_addr(0x8003A10C, 26),
                    (const char *)psx_addr(filename.guest_address, cursor + 1));
            } else printf((const char *)psx_addr(0x8003A10C, 26), path);
            return record + 4;
        }
        record = r_u32(record);
    }
    return 0;
}

uint32 sub_8004A194(uint32 filename)
{
    FUNCTION_MARKER(0x8004A194, "LEVEL.BIN");
    return file_cache_lookup_refs_native(0, xport_guest_ref(filename), 0);
}
