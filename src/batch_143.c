#include "batch.h"
#include "xport_trace.h"

/* original snapshot tail reads 80040000/4, rather than the Ghidra table tail */
void mission_menu_show_missions(SCREEN_STATE *screen, uint32 show)
{
    FUNCTION_MARKER(0x80051568u, "SHELL.BIN");
    static const struct { uint32 x, y; } positions[7] = {
        {313, 68}, {430, 81}, {331, 93}, {448, 106}, {420, 120}, {446, 133}, {365, 147}
    };
    SHELL_GROUP *group;
    uint32 hidden;
    uint32 i;
    group = shell_find_group(screen, "m_mission_mission_text");
    hidden = (show & 0xFFu) == 0u;
    for (i = 0u; i < 14u; ++i) {
        SHELL_IMAGE *image = shell_find_image(group, i);
        uint32 available = mission_stage_available((i >> 1) + 1u, 1u) & 0xFFu;
        image->hidden = available != 0u ? hidden : 1u;
    }
    group = shell_find_group(screen, "m_mission_mission_boxes");
    if ((show & 0xFFu) != 0u)
        screen->selected = group;
    for (i = 0u; i < 7u; ++i) {
        SHELL_IMAGE *image = shell_find_image(group, i);
        uint32 available = mission_stage_available(i + 1u, 1u) & 0xFFu;
        uint32 value = available != 0u ? hidden : 1u;
        image->hidden = value;
        image->disabled = value;
    }
    for (i = 0u; i < 7u; ++i) {
        SHELL_IMAGE *image = shell_find_image(screen->layers[0], i + 15u);
        uint32 bit = i == 6u ? 7u : i;
        uint32 unlocked = player_progress.awards & (1u << bit);
        if (unlocked == 0u) {
            image->hidden = 1u;
        } else {
            uint32 available = mission_stage_available(i + 1u, 1u) & 0xFFu;
            if (available != 0u) {
                image->hidden = hidden;
                image->x = positions[i].x;
                image->y = positions[i].y;
            }
        }
    }
}

void mission_menu_set_page(SCREEN_STATE *screen, uint32 mode, uint32 mission)
{
    FUNCTION_MARKER(0x800519ECu, "SHELL.BIN");
    mission_hide_detail_images(screen);
    if (mode == 1u)
        mission_menu_show_missions(screen, 1u);
    else
        mission_menu_show_stages(screen, mission, 1u);
}

void mission_menu_draw(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x80051A50u, "SHELL.BIN");
    shell_draw_screen(screen, 0u);
}
