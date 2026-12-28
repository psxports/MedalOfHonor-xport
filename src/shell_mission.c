#include "shell_mission.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "shell_audio.h"
#include "shell_callbacks.h"
#include "shell_input.h"
#include "shell_progress.h"
#include "shell_render.h"
#include "shell_screens.h"
#include "shell_session.h"
#include "shell_video.h"

static void mission_set_page(SCREEN_STATE *scr, uint32 mode, uint32 mission);
static void mission_show_stages(SCREEN_STATE *scr, uint32 mission, uint32 show);

MISSION_MENU mission_menu;

void mission_enter(SCREEN_STATE *scr)
{
    SHELL_GROUP *node;
    FUNCTION_MARKER(0x8004FDAC, "SHELL.BIN");
    mission_set_page(scr, 1, 0);
    shell_load_scr_res(scr, "data\\scr1\\mmission.rsc", 0);
    mission_menu.launch = 0;
    mission_menu.choosing_mission = 1;
    node = shell_find_grp(scr, "m_mission_mission_boxes");
    if (node->image->disabled == 1)
        node->image = node->first_image;
}

void mission_leave(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x8004FF0C, "SHELL.BIN");
    shell_release_scr_res(scr);
}

void mission_release(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x8004FF30, "SHELL.BIN");
    mission_leave(scr);
}

void mission_event(SCREEN_STATE *scr, uint32 event)
{
    SHELL_GROUP *node;
    SHELL_IMAGE *image;
    uint32 mission, level, value, forward;
    char name[64];
    SCREEN_STATE *dst;
    FUNCTION_MARKER(0x8004FF60, "SHELL.BIN");
    if (!scr_transition.complete)
        return;
    if (scr_transition.dir == 2)
    {
        scr->leave = 1;
        if (!mission_menu.launch)
        {
            shell_scrs.active = scr->sel->target;
            return;
        }
        if (!mission_menu.stage)
        {
            value = mission_menu.mission;
            snprintf(name, sizeof(name), "m_movie_b%d", (sint32)(value + 1));
            dst = shell_find_scr(name);
            shell_scrs.active = dst;
            movie_route.return_to_title = 0;
        }
        else
        {
            dst = shell_find_scr("m_brief");
            shell_scrs.active = dst;
        }
        mission = mission_menu.mission;
        player_progress.mission = mission;
        if (mission == 6)
            player_progress.mission = 7;
        mission = player_progress.mission;
        level = mission_menu.stage;
        missions[mission].stage = level;
        shell_prepare_level(1);
        return;
    }
    if (event == 2)
    {
        shell_fade_out();
        return;
    }
    if (event == 5)
    {
        node = shell_find_grp(scr, "m_mission_mission_boxes");
        mission_menu.mission = node->image->idx;
        node = shell_find_grp(scr, "m_mission_level_boxes");
        image = node->image;
        mission_menu.launch = 1;
        mission_menu.stage = image->idx;
        shell_fade_out();
        return;
    }
    if (event == 3 || event == 4)
    {
        node = scr->sel;
        if (node)
        {
            forward = event == 4;
            shell_cycle_image(node, forward, NULL);
        }
        return;
    }
    if (event == 6)
        mission_set_page(scr, 1, 0);
    if (event == 7)
    {
        mission_set_page(scr, 2, scr->sel->image->idx + 1);
    }
}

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
    uint32 grp;
    if (mission == 7)
        mission = 8;
    grp = missions[mission - 1].record;
    return &campaign[grp].stages[level - 1];
}

static void mission_hide_detail_images(SCREEN_STATE *scr)
{
    static const char *const names[5] = {"m_mission_mission_boxes", "m_mission_level_boxes", "m_mission_mission_heading", "m_mission_level_text", "m_mission_mission_text"};
    SHELL_GROUP *grp;
    uint32 idx;
    FUNCTION_MARKER(0x800506A4, "SHELL.BIN");
    for (idx = 0; idx < 5; ++idx)
    {
        grp = shell_find_grp(scr, names[idx]);
        mission_hide_images(grp->first_image);
    }
    mission_hide_images(shell_find_image(scr->layers[0], 3));
}

static uint32 mission_stage_available(uint32 mission, uint32 level)
{
    FUNCTION_MARKER(0x80050C38, "SHELL.BIN");
    return mission_stage(mission, level)->available;
}

static sint32 mission_medal_count(uint32 mission, uint32 level)
{
    FUNCTION_MARKER(0x80050CAC, "SHELL.BIN");
    return mission_stage(mission, level)->score + 1;
}

/* original snapshot tail reads 80040000/4, rather than the Ghidra table tail */
static void mission_show_missions(SCREEN_STATE *scr, uint32 show)
{
    FUNCTION_MARKER(0x80051568, "SHELL.BIN");

    static const struct
    {
        uint32 x, y;
    } positions[7] = {
        {313, 68 },
        {430, 81 },
        {331, 93 },
        {448, 106},
        {420, 120},
        {446, 133},
        {365, 147},
    };

    SHELL_GROUP *grp;
    uint32 hidden;
    uint32 i;
    grp = shell_find_grp(scr, "m_mission_mission_text");
    hidden = (show & 0xFF) == 0;
    for (i = 0; i < 14; ++i)
    {
        SHELL_IMAGE *image = shell_find_image(grp, i);
        uint32 available = mission_stage_available((i >> 1) + 1, 1) & 0xFF;
        image->hidden = available != 0 ? hidden : 1;
    }
    grp = shell_find_grp(scr, "m_mission_mission_boxes");
    if ((show & 0xFF) != 0)
        scr->sel = grp;
    for (i = 0; i < 7; ++i)
    {
        SHELL_IMAGE *image = shell_find_image(grp, i);
        uint32 available = mission_stage_available(i + 1, 1) & 0xFF;
        uint32 mission_hidden = available != 0 ? hidden : 1;
        image->hidden = mission_hidden;
        image->disabled = mission_hidden;
    }
    for (i = 0; i < 7; ++i)
    {
        SHELL_IMAGE *image = shell_find_image(scr->layers[0], i + 15);
        if ((player_progress.awards & 1u << (i == 6u ? 7u : i)) == 0u)
        {
            image->hidden = 1;
        }
        else
        {
            uint32 available = mission_stage_available(i + 1, 1) & 0xFF;
            if (available != 0)
            {
                image->hidden = hidden;
                image->x = positions[i].x;
                image->y = positions[i].y;
            }
        }
    }
}

static void mission_set_page(SCREEN_STATE *scr, uint32 mode, uint32 mission)
{
    FUNCTION_MARKER(0x800519EC, "SHELL.BIN");
    mission_hide_detail_images(scr);
    if (mode == 1)
        mission_show_missions(scr, 1);
    else
        mission_show_stages(scr, mission, 1);
}

void mission_draw(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80051A50, "SHELL.BIN");
    shell_draw_scr(scr, 0);
}

uint32 mission_input(SCREEN_STATE *scr)
{
    uint32 primary, alternate = 0, confirm;
    FUNCTION_MARKER(0x80051A74, "SHELL.BIN");
    if (!scr_transition.input_enabled)
        return 0;
    primary = shell_consume_button(0x16) & 255;
    if (primary)
        confirm = 1;
    else if (shell_consume_button(0x1E) & 255)
        confirm = 1;
    else
    {
        alternate = shell_consume_button(0x18) & 255;
        if (alternate)
            confirm = 1;
        else
            confirm = shell_consume_button(0x20) & 255;
    }
    if (confirm)
    {
        if (mission_menu.choosing_mission)
        {
            shell_play_sample(6);
            mission_menu.choosing_mission = 0;
            return 7;
        }
        if (primary || alternate)
        {
            shell_play_sample(6);
            return 5;
        }
        shell_play_sample(0x17);
        return 0;
    }
    if (shell_consume_button(6) & 255)
    {
        shell_play_sample(7);
        if (mission_menu.choosing_mission)
            return 2;
        mission_menu.choosing_mission = 1;
        return 6;
    }
    if (shell_consume_button(0) & 255 || shell_consume_button(0x10) & 255 || shell_consume_button(2) & 255 || shell_consume_button(0x0E) & 255)
    {
        shell_play_sample(5);
        return 3;
    }
    if (shell_consume_button(1) & 255 || shell_consume_button(0x11) & 255 || shell_consume_button(3) & 255 || shell_consume_button(0x0F) & 255)
    {
        shell_play_sample(5);
        return 4;
    }
    return 0;
}

static void mission_show_stages(SCREEN_STATE *scr, uint32 mission, uint32 show)
{
    static const uint32 stage_counts[7] = {3, 4, 4, 3, 4, 3, 3};

    static const struct
    {
        uint32 x, y;
    } medals_by_stage[7][4] = {
        {{340, 81}, {274, 93}, {231, 106}, {0, 0}    },
        {{402, 79}, {338, 93}, {232, 106}, {253, 119}},
        {{308, 79}, {372, 92}, {285, 105}, {169, 118}},
        {{331, 81}, {308, 93}, {349, 106}, {0, 0}    },
        {{343, 79}, {383, 93}, {372, 106}, {236, 119}},
        {{254, 80}, {317, 93}, {286, 106}, {0, 0}    },
        {{299, 79}, {331, 92}, {278, 107}, {0, 0}    },
    };

    static const struct
    {
        uint32 x, y;
    } awards[7] = {
        {313, 68},
        {430, 68},
        {331, 68},
        {448, 68},
        {420, 68},
        {446, 68},
        {365, 68},
    };

    SHELL_GROUP *grp;
    SHELL_IMAGE *image, *next;
    uint32 idx;
    uint32 chapter, chapter_base, stage_image_id, level, image_id;
    uint32 x, y, hidden;
    sint32 medals, mark;
    FUNCTION_MARKER(0x80050D20, "SHELL.BIN");
    hidden = (show & 255) == 0;
    grp = shell_find_grp(scr, "m_mission_mission_heading");
    image = shell_find_image(grp, (mission << 1) - 2);
    next = image->next;
    image->hidden = hidden;
    next->hidden = hidden;

    grp = shell_find_grp(scr, "m_mission_level_text");
    chapter = mission - 1;
    chapter_base = chapter << 3;
    image_id = 3;
    for (stage_image_id = chapter_base; (sint32)stage_image_id < (sint32)(chapter_base + 8); ++stage_image_id)
    {
        image = shell_find_image(grp, stage_image_id);
        level = ((sint32)(stage_image_id - chapter_base) >> 1) + 1;
        if (chapter >= 7)
            abort();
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
        if ((stage_image_id & 1) == 0)
            continue;
        medals = mission_medal_count(mission, level);
        x = medals_by_stage[chapter][level - 1].x;
        y = medals_by_stage[chapter][level - 1].y;
        for (mark = 0; mark < medals; ++mark)
        {
            image = shell_find_image(scr->layers[0], image_id);
            ++image_id;
            image->x = x;
            x += 20;
            image->y = y;
            image->hidden = hidden;
        }
    }

    grp = shell_find_grp(scr, "m_mission_level_boxes");
    grp->hidden = hidden;
    grp->disabled = hidden;
    grp->image = shell_find_image(grp, 0);
    for (idx = 0; idx < 4; ++idx)
    {
        image = shell_find_image(grp, idx);
        if (mission_stage_available(mission, idx + 1) & 255)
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
    image = shell_find_image(grp, 3);
    if (chapter >= 7)
        abort();
    if ((sint32)stage_counts[chapter] < 4)
    {
        image->hidden = 1;
        image->disabled = 1;
    }
    if (show & 255)
        scr->sel = grp;

    image = shell_find_image(scr->layers[0], mission + 14);
    if (player_progress.awards & 1u << ((mission == 7 ? 8 : mission) - 1 & 31))
    {
        image->hidden = hidden;
        image->x = awards[chapter].x;
        image->y = awards[chapter].y;
    }
    else
        image->hidden = 1;
}

sint32 mission_create(void)
{
    SCREEN_STATE *scr;
    FUNCTION_MARKER(0x8004FB30, "SHELL.BIN");
    shell_parse_script("global\\script\\mmission.sst");
    scr = shell_find_scr("m_mission");
    shell_bind_scr(scr, shell_play_anim_sound);
    if (!shell_enable_scr(scr, 20))
        return -1;
    return 0;
}

void briefing_release(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x8003F038, "SHELL.BIN");
    briefing_leave(scr);
}

static SHELL_GROUP *shell_brief_grp(SCREEN_STATE *scr, uint32 wanted)
{
    SHELL_GROUP *grp;
    if (!scr || (sint32)(scr->grp_count - 1) < (sint32)wanted)
        return NULL;
    grp = scr->first_grp;
    while (grp && grp->idx != wanted)
    {
        grp = grp->next;
    }
    return grp;
}

static void briefing_set_image_names(SCREEN_STATE *scr)
{
    static const uint32 image_indices[3] = {0, 2, 1};
    static const char sides[] = "lrs";
    SHELL_GROUP *grp;
    SHELL_IMAGE *image;
    uint32 panel, pos, mission, level, len;
    char filename[64];
    FUNCTION_MARKER(0x8003F068, "SHELL.BIN");
    for (panel = 0; panel < 3; ++panel)
    {
        grp = shell_brief_grp(scr, panel);
        for (pos = 0; pos < 3; ++pos)
        {
            image = shell_find_image(grp, image_indices[pos]);
            mission = player_progress.mission;
            level = missions[mission].stage;
            snprintf(filename, sizeof(filename), "mbrief\\m%d\\l%d\\%u%c.tim", (sint32)(mission + 1), (sint32)(level + 1), panel + 1, sides[pos]);
            len = (uint32)strlen(filename) + 1u;
            if (image)
            {
                if (len > sizeof(image->name))
                    abort();
                memcpy(image->name, filename, len);
            }
        }
    }
}

void briefing_enter(SCREEN_STATE *scr)
{
    uint32 mission, level;
    char filename[64];
    FUNCTION_MARKER(0x8003EF24, "SHELL.BIN");
    if (player_progress.mission == 6)
        player_progress.mission = 7;
    mission = player_progress.mission;
    level = missions[mission].stage;
    snprintf(filename, sizeof(filename), "data\\scr2\\mbrief\\m%d\\%d.rsc", (sint32)(mission + 1), (sint32)(level + 1));
    briefing_set_image_names(scr);
    shell_load_scr_res(scr, filename, 1);
    scr->launch_mission = 0;
    scr->sel = shell_brief_grp(scr, 0);
}

void briefing_leave(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x8003F014, "SHELL.BIN");
    shell_release_scr_res(scr);
}

void briefing_event(SCREEN_STATE *scr, uint32 event)
{
    SCREEN_STATE *target;
    FUNCTION_MARKER(0x8003F6EC, "SHELL.BIN");
    if (!scr_transition.complete)
        return;
    if (scr_transition.dir == 2)
    {
        scr->leave = 1;
        if (!scr->launch_mission)
        {
            target = scr->sel->target;
            if (target)
            {
                shell_scrs.active = target;
                return;
            }
        }
        shell_scrs.exit_requested = 1;
        return;
    }
    if (event == 6)
    {
        shell_fade_out();
        return;
    }
    if (event == 3)
    {
        if (!scr->sel->next)
        {
            scr->launch_mission = 1;
            shell_fade_out();
            return;
        }
        shell_move_selection(scr, 1);
    }
    if (event == 2)
    {
        scr->launch_mission = 1;
        shell_fade_out();
        return;
    }
    if (event == 4 && scr->sel->next)
    {
        shell_play_sample(5);
        shell_move_selection(scr, 1);
    }
    if (event != 5 || !scr->sel->prev)
        return;
    shell_play_sample(5);
    shell_move_selection(scr, 0);
}

void briefing_draw(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x8003FA7C, "SHELL.BIN");
    shell_draw_scr(scr, 0);
}

uint32 briefing_input(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x8003FAA0, "SHELL.BIN");
    if (!scr_transition.input_enabled)
        return 0;
    if (shell_consume_button(6) & 255)
    {
        if (scr->sel->prev)
        {
            shell_play_sample(5);
            return 5;
        }
        shell_play_sample(7);
        return 6;
    }
    if (shell_consume_button(12) & 255)
    {
        shell_play_sample(6);
        return 2;
    }
    if (shell_consume_button(7) & 255)
    {
        shell_play_sample(5);
        return 3;
    }
    if (shell_consume_button(2) & 255 || shell_consume_button(14) & 255)
        return 5;
    if (shell_consume_button(3) & 255 || shell_consume_button(15) & 255)
        return 4;
    return 0;
}

sint32 briefing_create(void)
{
    SCREEN_STATE *scr;
    FUNCTION_MARKER(0x8003ECE0, "SHELL.BIN");
    shell_parse_script("global\\script\\mbrief.sst");
    scr = shell_find_scr("m_brief");
    shell_bind_scr(scr, NULL);
    if (!shell_enable_scr(scr, 28))
        return -1;
    return 0;
}
