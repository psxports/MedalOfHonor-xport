#include "batch.h"
#include <stdlib.h>

void mission_menu_show_stages(SCREEN_STATE *screen, uint32 mission, uint32 show)
{
    static const uint32 stage_counts[7] = {3, 4, 4, 3, 4, 3, 3};
    static const struct { uint32 x, y; } medals_by_stage[7][4] = {
        {{340, 81}, {274, 93}, {231, 106}, {0, 0}},
        {{402, 79}, {338, 93}, {232, 106}, {253, 119}},
        {{308, 79}, {372, 92}, {285, 105}, {169, 118}},
        {{331, 81}, {308, 93}, {349, 106}, {0, 0}},
        {{343, 79}, {383, 93}, {372, 106}, {236, 119}},
        {{254, 80}, {317, 93}, {286, 106}, {0, 0}},
        {{299, 79}, {331, 92}, {278, 107}, {0, 0}},
    };
    static const struct { uint32 x, y; } awards[7] = {
        {313, 68}, {430, 68}, {331, 68}, {448, 68}, {420, 68}, {446, 68}, {365, 68}
    };
    SHELL_GROUP *group;
    SHELL_IMAGE *image, *next;
    uint32 index;
    uint32 chapter, base, id, level, image_id;
    uint32 x, y, hidden, mask, bit;
    sint32 medals, mark;
    FUNCTION_MARKER(0x80050D20, "SHELL.BIN");
    hidden = (show & 255) == 0;
    group = shell_find_group(screen, "m_mission_mission_heading");
    image = shell_find_image(group, (mission << 1) - 2);
    next = image->next;
    image->hidden = hidden;
    next->hidden = hidden;

    group = shell_find_group(screen, "m_mission_level_text");
    chapter = mission - 1;
    base = chapter << 3;
    image_id = 3;
    for (id = base; (sint32)id < (sint32)(base + 8); ++id)
    {
        image = shell_find_image(group, id);
        level = ((sint32)(id - base) >> 1) + 1;
        if (chapter >= 7) abort();
        if ((sint32)stage_counts[chapter] < (sint32)level)
        {
            image->hidden = 1;
            continue;
        }
        if ((mission_stage_available(mission, level) & 255) == 0)
        {
            image->hidden = 1;
            continue;
        }
        image->hidden = hidden;
        if ((id & 1) == 0) continue;
        medals = mission_medal_count(mission, level);
        x = medals_by_stage[chapter][level - 1].x;
        y = medals_by_stage[chapter][level - 1].y;
        for (mark = 0; mark < medals; ++mark)
        {
            image = shell_find_image(screen->layers[0], image_id);
            ++image_id;
            image->x = x;
            x += 20;
            image->y = y;
            image->hidden = hidden;
        }
    }

    group = shell_find_group(screen, "m_mission_level_boxes");
    group->hidden = hidden;
    group->disabled = hidden;
    image = shell_find_image(group, 0);
    group->image = image;
    for (index = 0; index < 4; ++index)
    {
        image = shell_find_image(group, index);
        if (mission_stage_available(mission, index + 1) & 255)
        {
            image->hidden = hidden;
            image->disabled = hidden;
        }
        else
        {
            image->hidden = 1;
            image->disabled = 1;
        }
    }
    image = shell_find_image(group, 3);
    if (chapter >= 7) abort();
    if ((sint32)stage_counts[chapter] < 4)
    {
        image->hidden = 1;
        image->disabled = 1;
    }
    if (show & 255) screen->selected = group;

    image = shell_find_image(screen->layers[0], mission + 14);
    bit = (mission == 7 ? 8 : mission) - 1;
    mask = player_progress.awards;
    if (mask & (1u << (bit & 31)))
    {
        image->hidden = hidden;
        image->x = awards[chapter].x;
        image->y = awards[chapter].y;
    }
    else
        image->hidden = 1;
}
