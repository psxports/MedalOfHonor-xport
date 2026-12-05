#include <stdio.h>
#include "batch.h"

static uint32 movie_item_name_matches(uint32 item, const char *name)
{
    uint32 index = 0u, left, right;
    sint32 comparison = 0;
    while (r_u8(item + index)) {
        left = draft_missing_call(0x8001E2ACu, (uint32)r_u8(item + index)) & 255u;
        right = draft_missing_call(0x8001E2ACu, (uint32)(uint8)name[index]) & 255u;
        if (right < left) { comparison = 1; break; }
        if (left < right) { comparison = -1; break; }
        ++index;
    }
    if (name[index]) comparison = -1;
    return comparison == 0;
}

uint32 sub_80042710(uint32 screen)
{
    uint32 item;
    sint32 index;
    char name[16];
    FUNCTION_MARKER(0x80042710u, "SHELL.BIN");

    for (index = 0; index < 8; ++index) {
        snprintf(name, sizeof(name), (const char *)psx_addr(0x8003A178u, 8u), index + 1);
        item = r_u32(screen + 0x20u);
        while (item) {
            if (movie_item_name_matches(item, name)) return 1u;
            item = r_u32(item + 0xB4u);
        }
    }
    return 0u;
}

uint32 sub_80042858(uint32 screen)
{
    uint32 item;
    sint32 index;
    char name[16];
    FUNCTION_MARKER(0x80042858u, "SHELL.BIN");

    for (index = 0; index < 8; ++index) {
        snprintf(name, sizeof(name), (const char *)psx_addr(0x8003A180u, 8u), index + 1);
        item = r_u32(screen + 0x20u);
        while (item) {
            if (movie_item_name_matches(item, name)) return 1u;
            item = r_u32(item + 0xB4u);
        }
    }
    return 0u;
}

