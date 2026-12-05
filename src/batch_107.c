#include "batch.h"
#include "xport_trace.h"

void sub_80042DF8(uint32 owner)
{
    uint32 kind, random, pitch = 0x10000u;
    sint32 choice;
    FUNCTION_MARKER(0x80042DF8u, "LEVEL.BIN");
    kind = r_u32(owner + 8u);
    if (kind == 0x13F1u || kind == 0x13F3u) {
        random = sub_8001552C();
        choice = (sint16)(((sint32)(random << 1) >> 15) + 9);
        level_sub_80041CE8(0u, choice, owner, 0x40000u, 0u, 0x10000u, 0x40ACu, 0u, 0u, 3u, 0u);
        if (kind == 0x13F1u) pitch = 0x7FFFu;
    }
    random = sub_8001552C();
    choice = (sint16)(((sint32)(random << 1) >> 15) + 9);
    level_sub_80041CE8(0u, choice, owner, 0x40000u, 0u, pitch, 0x40ACu, 0u, 0u, 3u, 0u);
    level_sub_80041CE8(0u, choice, owner, 0x40000u, 0u, 0x10000u, 0x40ACu, 0u, 0u, 3u, 0u);
}
