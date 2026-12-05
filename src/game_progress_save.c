#include "batch.h"
#include <stdio.h>
#include <stdlib.h>

enum { PROGRESS_SIZE = 0x780 };

/* the original payload has two four-byte marker fields */
static sint32 progress_magic_valid(const uint8 *bytes)
{
    static const uint8 magic[4] = { 'M', 'O', 'H', 0 };
    uint32 index;
    for (index = 0; index < 4; ++index)
    {
        uint32 left;
        uint32 right;
        if (bytes[index] == 0)
            return magic[index] == 0;
        left = draft_missing_call(0x8001E2AC, (uint32)bytes[index]) & 255;
        right = draft_missing_call(0x8001E2AC, (uint32)magic[index]) & 255;
        if (left != right)
            return 0;
    }
    return 0;
}

static sint32 progress_payload_valid(const uint8 *bytes)
{
    uint32 group, cached_group, cached_stage;
    if (!progress_magic_valid(bytes) || !progress_magic_valid(bytes + 0x77C))
        return 0;
    group = bytes[0x98];
    group |= bytes[0x99] << 8;
    group |= bytes[0x9A] << 16;
    group |= (uint32)bytes[0x9B] << 24;
    if (group >= 8) return 0;
    cached_group = bytes[0xA8];
    cached_group |= bytes[0xA9] << 8;
    cached_group |= bytes[0xAA] << 16;
    cached_group |= (uint32)bytes[0xAB] << 24;
    if (cached_group >= 8) return 0;
    cached_stage = bytes[0xAC];
    cached_stage |= bytes[0xAD] << 8;
    cached_stage |= bytes[0xAE] << 16;
    cached_stage |= (uint32)bytes[0xAF] << 24;
    return cached_stage < r_u32(0x80038D98 + cached_group * 12u);
}

/* called on the game thread after the owner's pre-save updates */
sint32 progress_save(void)
{
    uint8 payload[PROGRESS_SIZE];
    uint32 index;
    for (index = 0; index < PROGRESS_SIZE; ++index)
        payload[index] = r_u8(0x800385CC + index);
    return xport_save(payload, PROGRESS_SIZE);
}

/* the caller applies settings and post-load game effects after success */
sint32 progress_load(void)
{
    uint8 payload[PROGRESS_SIZE];
    uint32 index;
    sint32 size = xport_load(payload, PROGRESS_SIZE);
    if (size == 0)
        return 0;
    if (size != PROGRESS_SIZE)
        return -1;
    if (!progress_payload_valid(payload))
        return -1;
    for (index = 0; index < PROGRESS_SIZE; ++index)
        w_u8(0x800385CC + index, payload[index]);
    return 1;
}

/* storage failure preserves the original unsaved-state flags */
sint32 progress_save_action(void)
{
    sint32 result;
    if (r_u8(0x8007E859) != 0)
        sub_800622D8(1);
    result = progress_save();
    if (result == 1)
    {
        w_u32(0x80039C8C, 0);
        w_u8(0x8007E858, 1);
    }
    return result;
}

/* apply game effects only after a validated payload was loaded */
sint32 progress_load_action(void)
{
    sint32 result = progress_load();
    if (result == 1)
    {
        shell_sub_8004DC40();
        w_u8(0x8007E895, 1);
        sub_8006EB8C();
        w_u32(0x80039C58, 5);
    }
    return result;
}

/* retain named menu destinations without card screens or resources */
uint32 progress_register_screen(uint32 load)
{
    const char *name = load ? "m_load" : "m_save";
    uint32 screen = shell_sub_80048E98();
    uint32 index;
    if (!screen)
        return (uint32)-1;
    for (index = 0; index < 7; ++index)
        w_u8(screen + index, name[index]);
    w_u32(screen + 0x5C, load ? 0x8006D9D0 : 0x800640A0);
    w_u8(screen + 0x74, 1);
    return 0;
}

/* the dispatcher captures this node for the rest of the current frame */
void progress_enter_screen(uint32 screen, uint32 load)
{
    const char *destination;
    uint32 target;
    sint32 result;
    w_u8(screen + 0x74, 0);
    if (load)
    {
        w_u8(0x8007E895, 0);
        result = progress_load_action();
        destination = result == 1 ? "m_title" : "m_war";
    }
    else
    {
        result = progress_save_action();
        if (r_u8(0x8007E859))
        {
            w_u8(0x8007E859, 0);
            destination = "m_postmis";
        }
        else
            destination = "m_war";
    }
    if (result < 0)
        fprintf(stderr, "MOH: progress %s failed\n", load ? "load" : "save");
    target = shell_title_find_screen(0, destination);
    if (!target)
        abort();
    w_u32(0x8007BA68, target);
    /* allow another action when the menu selects this node again */
    w_u8(screen + 0x74, 1);
}
