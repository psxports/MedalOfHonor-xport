#include "batch.h"

/* full ghidra baseline and full original mips reviewed per overlay */
void level_sub_800845DC(uint32 owner, uint32 trigger)
{
    uint32 data, events, remaining, cursor;
    FUNCTION_MARKER(0x800845DC, "LEVEL.BIN");
    data = r_u32(trigger + 4);
    if (!r_u32(data + 12)) return;
    events = r_u32(data + 0x4C);
    if (!events) return;
    remaining = r_u32(events);
    cursor = events + 4;
    while (remaining) {
        uint32 event = r_u32(cursor);
        cursor += 4;
        sub_800662CC(event, 0, trigger, owner);
        --remaining;
    }
}

void level_sub_80084670(uint32 owner)
{
    uint32 mask, index, table, cursor, player, state, records;
    FUNCTION_MARKER(0x80084670, "LEVEL.BIN");
    mask = r_u32(owner + 0x394);
    index = r_u32(owner + 0x390);
    table = r_u32(0x8009EC5C);
    cursor = r_u32(table + index * 4) + 2;
    player = r_u32(0x8009D648);
    state = r_u32(player + 0x388);
    records = r_u32(state + 0x14);
    if (index == 0xFFFF) return;
    while (mask) {
        if (mask & 1) {
            sint32 trigger_index = r_s16(cursor);
            level_sub_800845DC(owner, records + (uint32)trigger_index * 8);
        }
        mask >>= 1;
        cursor += 2;
    }
}

void level2p_sub_80083584(uint32 owner, uint32 trigger)
{
    uint32 data, events, remaining, cursor;
    FUNCTION_MARKER(0x80083584, "LEVEL2P.BIN");
    data = r_u32(trigger + 4);
    if (!r_u32(data + 12)) return;
    events = r_u32(data + 0x4C);
    if (!events) return;
    remaining = r_u32(events);
    cursor = events + 4;
    while (remaining) {
        uint32 event = r_u32(cursor);
        cursor += 4;
        sub_80061410(event, 0, trigger, owner);
        --remaining;
    }
}

void level2p_sub_80083618(uint32 owner)
{
    uint32 mask, index, table, cursor, player, state, records;
    FUNCTION_MARKER(0x80083618, "LEVEL2P.BIN");
    mask = r_u32(owner + 0x394);
    index = r_u32(owner + 0x390);
    table = r_u32(0x8009DF9C);
    cursor = r_u32(table + index * 4) + 2;
    player = r_u32(0x80099430);
    state = r_u32(player + 0x388);
    records = r_u32(state + 0x14);
    if (index == 0xFFFF) return;
    while (mask) {
        if (mask & 1) {
            sint32 trigger_index = r_s16(cursor);
            level2p_sub_80083584(owner, records + (uint32)trigger_index * 8);
        }
        mask >>= 1;
        cursor += 2;
    }
}
