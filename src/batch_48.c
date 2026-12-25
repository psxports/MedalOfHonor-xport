#include "batch.h"
#include "game_draft_signatures.h"
#include "xport_trace.h"

void level_advance_face_animation(uint32 id)
{
    uint32 group = 0, index, mode, value, step, mapped_id;
    sint32 limit;
    FUNCTION_MARKER(0x80054740, "LEVEL.BIN");
    while (group < compartments.slot_count)
    {
        TSP_ANIMATIONS *animations = &compartments.animations[group];
        if (group != compartments.reading && animations->count)
        {
            index = 0;
            while (index < animations->count)
            {
                TSP_ANIMATION *entry = &animations->entries[index];
                if (entry->id == id)
                {
                    mode = entry->mode;
                    switch (mode)
                    {
                    case 0:
                        value = entry->frame; step = entry->step;
                        value += step; entry->frame = value;
                        limit = entry->frame_count;
                        if ((sint32)value >= limit)
                        {
                            entry->frame = limit - 1; entry->step = 0;
                        }
                        break;
                    case 1:
                        value = entry->frame + 23;
                        entry->frame = value;
                        limit = entry->frame_count;
                        if (!limit)
                        {
                            /* TODO: permitted native boundary for the original guest BREAK */
                            draft_fail_fast("Original animation division BREAK 0x1C00", 0x80054888);
                            return;
                        }
                        entry->frame = (sint32)value % limit;
                        break;
                    case 2:
                        value = entry->frame + 1;
                        entry->frame = value;
                        limit = entry->frame_count;
                        if ((sint32)value >= limit) entry->frame = 0;
                        break;
                    case 3:
                        value = entry->frame; step = entry->step;
                        value += step; entry->frame = value;
                        if ((sint32)value < 0)
                        {
                            entry->frame = 1; entry->step = 1;
                        }
                        else
                        {
                            limit = entry->frame_count;
                            if ((sint32)value >= limit)
                            {
                                entry->frame = limit - 2; entry->step = 0xFFFFFFFF;
                            }
                        }
                        break;
                    }
                    mapped_id = entry->id;
                    if (mapped_id < 99) compartments.frames[mapped_id] = (uint8)entry->frame;
                    level_apply_face_frame(entry, group);
                }
                ++index;
            }
        }
        ++group;
    }
}

void level_set_face_frame(uint32 id, uint32 frame)
{
    uint32 group = 0, index, mapped_id;
    FUNCTION_MARKER(0x80054990, "LEVEL.BIN");
    while (group < compartments.slot_count)
    {
        TSP_ANIMATIONS *animations = &compartments.animations[group];
        if (group != compartments.reading && animations->count)
        {
            index = 0;
            while (index < animations->count)
            {
                TSP_ANIMATION *entry = &animations->entries[index];
                if (entry->id == id)
                {
                    entry->frame = frame;
                    mapped_id = entry->id;
                    if (mapped_id < 99) compartments.frames[mapped_id] = (uint8)entry->frame;
                    level_apply_face_frame(entry, group);
                }
                ++index;
            }
        }
        ++group;
    }
}
