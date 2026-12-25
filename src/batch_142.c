#include "batch.h"

static void mission_hide_images(SHELL_IMAGE *node)
{
    while (node)
    {
        node->hidden = 1;
        node = node->next;
    }
}

static const STAGE_PROGRESS *mission_stage(uint32 mission, uint32 level)
{
    uint32 group;
    if (mission == 7) mission = 8;
    group = missions[mission - 1].record;
    return &campaign[group].stages[level - 1];
}

void mission_hide_detail_images(SCREEN_STATE *screen)
{
    static const char *const names[5] = {
        "m_mission_mission_boxes", "m_mission_level_boxes", "m_mission_mission_heading", "m_mission_level_text", "m_mission_mission_text"
    };
    SHELL_GROUP *group;
    SHELL_IMAGE *node;
    uint32 index;
    FUNCTION_MARKER(0x800506A4, "SHELL.BIN");
    for (index = 0; index < 5; ++index)
    {
        group = shell_find_group(screen, names[index]);
        mission_hide_images(group->first_image);
    }
    group = screen->layers[0];
    node = shell_find_image(group, 3);
    mission_hide_images(node);
}

uint32 mission_stage_available(uint32 mission, uint32 level)
{
    FUNCTION_MARKER(0x80050C38, "SHELL.BIN");
    return mission_stage(mission, level)->available;
}

sint32 mission_medal_count(uint32 mission, uint32 level)
{
    FUNCTION_MARKER(0x80050CAC, "SHELL.BIN");
    return mission_stage(mission, level)->score + 1;
}
