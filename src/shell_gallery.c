#include "shell_gallery.h"

#include <stddef.h>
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

void gallery_enter(SCREEN_STATE *scr)
{
    uint32 valid = 0;
    sint32 idx;
    FUNCTION_MARKER(0x8004E664, "SHELL.BIN");
    shell_load_scr_res(scr, "data\\scr1\\mgal.rsc", 0);
    scr->back_requested = 0;
    scr->sel = shell_find_grp(scr, "m_gallery_i_mission");
    if (scr->gallery_selection < 10)
    {
        if (scr->gallery_selection == 9 && player_progress.awards & 0x100)
            valid = 1;
        else if (scr->gallery_selection == 8 && player_progress.awards & 0x800)
            valid = 1;
        else
        {
            if (scr->gallery_selection == 6)
            {
                if (campaign[missions[7].record].stages[2].available || campaign[6].gallery)
                    valid = 1;
            }
            if (!valid)
            {
                /* locked bonus items have no mission row */
                if (scr->gallery_selection < 8)
                {
                    if (campaign[missions[scr->gallery_selection].record].gallery)
                        valid = 1;
                }
            }
        }
    }
    if (valid)
        return;
    scr->gallery_selection = -1;
    if (player_progress.awards & 0x100)
        scr->gallery_selection = 9;
    if (player_progress.awards & 0x800)
        scr->gallery_selection = 8;
    for (idx = 7; idx >= 0; --idx)
    {
        if (idx == 6)
        {
            if (campaign[missions[7].record].stages[2].available || campaign[6].gallery)
                scr->gallery_selection = idx;
        }
        else
        {
            if (campaign[missions[idx].record].gallery)
                scr->gallery_selection = idx;
        }
    }
}

void gallery_leave(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x8004E980, "SHELL.BIN");
    shell_release_scr_res(scr);
}

void gallery_release(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x8004E9A4, "SHELL.BIN");
    gallery_leave(scr);
}

static uint32 gallery_event_mission_available(uint32 sel)
{
    uint32 available;
    if ((sint32)sel < 8)
    {
        if (sel == 6)
        {
            available = campaign[missions[7].record].stages[2].available;
            if (available)
                return available;
            return campaign[6].gallery;
        }
        return campaign[missions[sel].record].gallery;
    }
    if (sel == 8)
        return player_progress.awards & 0x800;
    return player_progress.awards & 0x100;
}

void gallery_event(SCREEN_STATE *scr, uint32 event)
{
    SHELL_GROUP *selected_grp;
    uint32 sel, attempts;
    char name[64];
    SCREEN_STATE *dst;
    FUNCTION_MARKER(0x8004E9D4, "SHELL.BIN");
    if (!scr_transition.complete)
        return;
    if (scr_transition.dir == 2)
    {
        scr->leave = 1;
        if (scr->back_requested)
        {
            dst = shell_find_scr("m_title");
            shell_scrs.active = dst;
            return;
        }
        selected_grp = scr->sel;
        if (selected_grp->idx != 1)
        {
            shell_scrs.active = selected_grp->target;
            return;
        }
        sel = scr->gallery_selection;
        if ((sint32)sel < 8)
        {
            memset(name, 0, sizeof(name));
            sel = scr->gallery_selection;
            snprintf(name, sizeof(name), "m_movie_g%d", (sint32)(sel + 1));
            dst = shell_find_scr(name);
            shell_scrs.active = dst;
            return;
        }
        if (sel == 8)
        {
            movie_route.medals = 1;
            dst = shell_find_scr("m_movie_moh_medal");
        }
        else
        {
            movie_route.medals = 2;
            dst = shell_find_scr("m_movie_mov_medal");
        }
        shell_scrs.active = dst;
        movie_route.from_gallery = 1;
        return;
    }
    if (event == 7)
    {
        scr->back_requested = 1;
        shell_fade_out();
        return;
    }
    if (event == 8 || event == 9)
    {
        scr->sel = shell_find_grp(scr, event == 8 ? "m_gallery_i_mission" : "m_gallery_i_history");
        return;
    }
    if (event == 10)
    {
        shell_move_selection(scr, scr->sel->idx == 1);
        return;
    }
    if (event == 2)
    {
        if (!scr->sel->idx)
            return;
        if (scr->sel->idx == 2 && scr->gallery_selection - 7 < 3)
        {
            shell_play_sample(23);
            return;
        }
        shell_play_sample(26);
        shell_fade_out();
        return;
    }
    if (event == 3 || event == 4)
    {
        shell_move_selection(scr, event == 4);
        return;
    }
    if (event == 5 || event == 6)
    {
        for (attempts = 0; attempts < 10; ++attempts)
        {
            sel = scr->gallery_selection;
            if (event == 5)
            {
                ++sel;
                scr->gallery_selection = sel;
                if ((sint32)sel >= 10)
                    scr->gallery_selection = 0;
            }
            else
            {
                --sel;
                scr->gallery_selection = sel;
                if ((sint32)sel < 0)
                    scr->gallery_selection = 9;
            }
            shell_scrs.slides.page = 1;
            sel = scr->gallery_selection;
            shell_scrs.slides.mission = sel + 1;
            if (gallery_event_mission_available(sel))
                return;
        }
    }
}

void gallery_draw(SCREEN_STATE *scr)
{
    SHELL_GROUP *grp;
    SHELL_IMAGE *image, *next;
    uint32 idx, hidden, text_value;
    FUNCTION_MARKER(0x8004F5A8, "SHELL.BIN");
    grp = scr->layers[0];
    image = shell_find_image(grp, 3);
    for (idx = 0; idx < 10; ++idx)
    {
        hidden = 1;
        if (scr->gallery_selection != 0xFFFFFFFF && image->idx == scr->gallery_selection + 3)
            hidden = 0;
        image->hidden = hidden;
        image = image->next;
    }
    image = shell_find_image(grp, 13);
    if (scr->sel->idx == 0 && scr->gallery_selection != 0xFFFFFFFF)
        text_value = 10;
    else
        text_value = 0xFFFFFFFF;
    next = image->next;
    image->color.duration = text_value;
    next->color.duration = text_value;
    shell_draw_scr(scr, 0);
}

uint32 gallery_input(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x8004F72C, "SHELL.BIN");
    if (!scr_transition.input_enabled)
        return 0;
    if (shell_consume_button(6) & 255)
    {
        if (!scr->sel->idx)
        {
            shell_play_sample(7);
            return 7;
        }
        shell_play_sample(5);
        return 8;
    }
    if ((shell_consume_button(12) & 255 || shell_consume_button(7) & 255) && scr->gallery_selection != 0xFFFFFFFF)
    {
        if (!scr->sel->idx)
        {
            shell_play_sample(5);
            return 9;
        }
        return 2;
    }
    if ((shell_consume_button(1) & 255 || shell_consume_button(17) & 255 || shell_consume_button(3) & 255 || shell_consume_button(15) & 255) && scr->gallery_selection != 0xFFFFFFFF)
    {
        shell_play_sample(5);
        return scr->sel->idx ? 10 : 6;
    }
    if ((shell_consume_button(0) & 255 || shell_consume_button(16) & 255 || shell_consume_button(2) & 255 || shell_consume_button(14) & 255) && scr->gallery_selection != 0xFFFFFFFF)
    {
        shell_play_sample(5);
        return scr->sel->idx ? 10 : 5;
    }
    return 0;
}

sint32 gallery_create(void)
{
    SCREEN_STATE *scr;
    FUNCTION_MARKER(0x8004E3E0, "SHELL.BIN");
    shell_parse_script("global\\script\\mgal.sst");
    scr = shell_find_scr("m_gallery");
    shell_bind_scr(scr, shell_play_anim_sound);
    if (!shell_enable_scr(scr, 28))
        return -1;
    scr->gallery_selection = -1;
    return 0;
}

void slide_leave(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x8006CA5C, "SHELL.BIN");
    shell_release_scr_res(scr);
}

void slide_release(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x8006CA80, "SHELL.BIN");
    slide_leave(scr);
}

void slide_event(SCREEN_STATE *scr, uint32 event)
{
    SCREEN_STATE *target;
    FUNCTION_MARKER(0x8006CAB0, "SHELL.BIN");
    if (!scr_transition.complete)
        return;
    if (scr_transition.dir == 2)
    {
        scr->leave = 1;
        if (!scr->back_requested && (sint32)shell_scrs.slides.page < 11)
        {
            shell_scrs.active = scr->sel->target;
        }
        else
        {
            target = shell_find_scr("m_gallery");
            shell_scrs.active = target;
            shell_scrs.slides.page = 1;
        }
        return;
    }
    if (event == 2)
    {
        shell_scrs.slides.page += 1;
        shell_fade_out();
    }
    else if (event == 3)
    {
        scr->back_requested = 1;
        shell_fade_out();
    }
}

void slide_draw(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x8006CC78, "SHELL.BIN");
    shell_draw_scr(scr, 0);
}

void shell_load_slide(SCREEN_STATE *scr, const char *prefix, sint32 chapter, sint32 page)
{
    static const uint8 image_ids[] = {0, 2, 1};
    static const char panels[] = "lrs";
    char folder[48], path[64];
    int len = snprintf(folder, sizeof(folder), "%s%d\\%d", prefix, chapter, page);
    if (len < 0 || (size_t)len >= sizeof(folder))
        abort();
    len = snprintf(path, sizeof(path), "data\\scr3\\%s.rsc", folder);
    if (len < 0 || (size_t)len >= sizeof(path))
        abort();
    for (uint32 i = 0; i < 3; ++i)
    {
        SHELL_IMAGE *image = shell_find_image(scr->layers[0], image_ids[i]);
        if (!image)
            abort();
        len = snprintf(image->name, sizeof(image->name), "%s\\%c.tim", folder, panels[i]);
        if (len < 0 || (size_t)len >= sizeof(image->name))
            abort();
    }
    shell_load_scr_res(scr, path, 1);
    scr->back_requested = 0;
}

void slide_enter(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x8006C858, "SHELL.BIN");
    shell_load_slide(scr, "mslide\\m", (sint32)shell_scrs.slides.mission, (sint32)shell_scrs.slides.page);
}

uint32 slide_input(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x8006CC9C, "SHELL.BIN");
    if (!scr_transition.input_enabled)
        return 0;
    if ((uint8)shell_consume_button(12) || (uint8)shell_consume_button(7))
    {
        shell_play_sample(6);
        return 2;
    }
    if ((uint8)shell_consume_button(6))
    {
        shell_play_sample(7);
        return 3;
    }
    return 0;
}

sint32 slide_create(void)
{
    SCREEN_STATE *scr;
    FUNCTION_MARKER(0x8006C600, "SHELL.BIN");
    shell_parse_script("global\\script\\mslide.sst");
    scr = shell_find_scr("m_slide");
    shell_bind_scr(scr, NULL);
    if (!shell_enable_scr(scr, 28))
        return -1;
    shell_scrs.slides.mission = 1;
    shell_scrs.slides.page = 1;
    return 0;
}

UNIFORM_CHOICE uniform_choices[2];

static void uniform_apply_unlocks(SHELL_GROUP *grp)
{
    SHELL_IMAGE *item = grp->first_image;
    uint32 idx = 0, hidden;
    FUNCTION_MARKER(0x8005ACA4, "SHELL.BIN");
    while (item != 0)
    {
        hidden = (player_progress.characters & 1u << (idx & 31)) == 0;
        item->disabled = hidden;
        item->hidden = hidden;
        item = item->next;
        ++idx;
    }
    item = grp->image;
    if (item->disabled == 1)
    {
        for (item = grp->last_image; item != 0; item = item->prev)
        {
            if (item->disabled == 0)
                grp->image = item;
        }
    }
}

void uniform_enter(SCREEN_STATE *scr)
{
    SHELL_GROUP *grp;
    SHELL_IMAGE *object;
    uint32 player;
    FUNCTION_MARKER(0x8005A99C, "SHELL.BIN");
    shell_load_scr_res(scr, "data\\scr2\\munif.rsc", 0);
    for (player = 0; player < 2; ++player)
    {
        grp = shell_find_grp(scr, player == 0 ? "m_uniform_player1" : "m_uniform_player2");
        object = grp->single_image;
        grp->highlight = 1;
        object->color.duration = 10;
        grp->image = shell_find_image(grp, ((sint32)shell_session.uniform[player != 0]));
        uniform_apply_unlocks(grp);
    }
    uniform_choices[0] = (UNIFORM_CHOICE){0};
    uniform_choices[1] = (UNIFORM_CHOICE){0};
}

void uniform_leave(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x8005AD4C, "SHELL.BIN");
    shell_release_scr_res(scr);
}

void uniform_release(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x8005AD70, "SHELL.BIN");
    uniform_leave(scr);
}

void uniform_draw(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x8005BE70, "SHELL.BIN");
    shell_draw_scr(scr, 0);
}

void uniform_event(SCREEN_STATE *scr, uint32 event)
{
    uint32 active = scr_transition.complete;
    SHELL_GROUP *grp;
    SHELL_IMAGE *current, *object;
    uint32 player;
    const char *name;
    FUNCTION_MARKER(0x8005ADA0, "SHELL.BIN");
    if (active == 0)
        return;
    if (scr_transition.dir == 2)
    {
        scr->leave = 1;
        shell_scrs.active = scr->sel->target;
        return;
    }
    if (event == 2)
    {
        shell_fade_out();
        return;
    }
    if (event >= 5 && event <= 8)
    {
        player = event < 7 ? 0 : 1;
        if (uniform_choices[player].confirmed == 0)
        {
            name = player == 0 ? "m_uniform_player1" : "m_uniform_player2";
            grp = shell_find_grp(scr, name);
            shell_cycle_image(grp, event & 1, NULL);
            shell_play_sample(41);
        }
    }
    if (event == 9 || event == 10)
    {
        player = event == 9 ? 0 : 1;
        if (uniform_choices[player].confirmed == 0)
        {
            name = player == 0 ? "m_uniform_player1" : "m_uniform_player2";
            grp = shell_find_grp(scr, name);
            if (uniform_choices[1 - player].confirmed != 0)
            {
                if (grp->image->idx == uniform_choices[1 - player].character)
                {
                    shell_play_sample(23);
                    return;
                }
            }
            shell_play_sample(42);
            grp->highlight = 0;
            uniform_choices[player].confirmed = 1;
            object = grp->single_image;
            object->color.duration = 0xFFFFFFFF;
            current = grp->image;
            uniform_choices[player].character = current->idx;
        }
    }
    if (event == 11 || event == 12)
    {
        player = event == 11 ? 0 : 1;
        name = player == 0 ? "m_uniform_player1" : "m_uniform_player2";
        grp = shell_find_grp(scr, name);
        object = grp->single_image;
        grp->highlight = 1;
        uniform_choices[player].confirmed = 0;
        object->color.duration = 10;
        uniform_choices[player].character = 0;
        shell_play_sample(7);
    }
    if (uniform_choices[0].confirmed == 0)
        return;
    if (uniform_choices[1].confirmed == 0)
        return;
    shell_session.uniform[0] = uniform_choices[0].character;
    shell_session.uniform[1] = uniform_choices[1].character;
    shell_fade_out();
}

uint32 uniform_input(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x8005BE94, "SHELL.BIN");
    if (!scr_transition.input_enabled)
        return 0;
    if (shell_consume_button(23) & 255)
    {
        if (uniform_choices[0].confirmed)
            return 11;
        if (!uniform_choices[1].confirmed)
        {
            shell_play_sample(7);
            return 2;
        }
    }
    if (shell_consume_button(31) & 255)
    {
        if (uniform_choices[1].confirmed)
            return 12;
        if (!uniform_choices[0].confirmed)
        {
            shell_play_sample(7);
            return 2;
        }
    }
    if (shell_consume_button(22) & 255)
        return 9;
    if (shell_consume_button(30) & 255)
        return 10;
    if ((shell_consume_button(18) & 255 || shell_consume_button(20) & 255) && !uniform_choices[0].confirmed)
        return 6;
    if ((shell_consume_button(19) & 255 || shell_consume_button(21) & 255) && !uniform_choices[0].confirmed)
        return 5;
    if ((shell_consume_button(26) & 255 || shell_consume_button(28) & 255) && !uniform_choices[1].confirmed)
        return 8;
    if ((shell_consume_button(27) & 255 || shell_consume_button(29) & 255) && !uniform_choices[1].confirmed)
        return 7;
    return 0;
}

sint32 uniform_create(void)
{
    SCREEN_STATE *scr;
    FUNCTION_MARKER(0x8005A720, "SHELL.BIN");
    shell_parse_script("global\\script\\munif.sst");
    scr = shell_find_scr("m_uniform");
    shell_bind_scr(scr, shell_play_anim_sound);
    if (!shell_enable_scr(scr, 20))
        return -1;
    return 0;
}

static void commendation_refresh_page(SCREEN_STATE *scr);
static void commendation_show_awards(SCREEN_STATE *scr, SHELL_GROUP *grp);

void commendation_enter(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x800722C8, "SHELL.BIN");
    shell_load_scr_res(scr, "data\\scr2\\mcommend.rsc", 0);
    scr->back_requested = 0;
    commendation_refresh_page(scr);
}

void commendation_leave(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80072310, "SHELL.BIN");
    shell_release_scr_res(scr);
}

void commendation_release(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80072334, "SHELL.BIN");
    commendation_leave(scr);
}

static void commendation_refresh_page(SCREEN_STATE *scr)
{
    uint32 id;
    const char *name;
    FUNCTION_MARKER(0x80072364, "SHELL.BIN");
    id = scr->sel->idx;
    name = id == 0 ? "m_commend_medals" : "m_commend_eval";
    commendation_show_awards(scr, shell_find_grp(scr, name));
}

static void commendation_show_awards(SCREEN_STATE *scr, SHELL_GROUP *grp)
{
    SHELL_IMAGE *image;
    uint32 id, mask = 1;
    FUNCTION_MARKER(0x80072554, "SHELL.BIN");

    for (id = 0; id < 11; ++id)
    {
        if (id == 6)
            mask <<= 1;
        image = shell_find_image(grp, id);
        image->hidden = (player_progress.awards & mask) == 0;
        mask <<= 1;
    }
    if (player_progress.awards & 0x800)
    {
        image = shell_find_image(grp, 8);
        image->hidden = 1;
        image = shell_find_image(grp, 9);
        image->hidden = 1;
    }
    else if (player_progress.awards & 0x400)
    {
        image = shell_find_image(grp, 8);
        image->hidden = 1;
    }
}

void commendation_event(SCREEN_STATE *scr, uint32 event)
{
    SCREEN_STATE *sel;
    FUNCTION_MARKER(0x80072754, "SHELL.BIN");
    if (!scr_transition.complete)
        return;
    if (scr_transition.dir == 2)
    {
        scr->leave = 1;
        if (scr->back_requested)
        {
            sel = shell_find_scr("m_war");
        }
        else
        {
            sel = scr->sel->target;
        }
        shell_scrs.active = sel;
        return;
    }
    if (event == 2)
    {
        shell_play_sample((scr->sel->idx == 0 ? 6 : 31));
        shell_fade_out();
        return;
    }
    if (event == 7)
    {
        scr->back_requested = 1;
        shell_fade_out();
        return;
    }
    if (event == 3)
    {
        shell_move_selection(scr, 0);
        commendation_refresh_page(scr);
    }
    if (event == 4)
    {
        shell_move_selection(scr, 1);
        commendation_refresh_page(scr);
    }
}

void commendation_draw(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80072AE4, "SHELL.BIN");
    shell_draw_scr(scr, 0);
}

uint32 commendation_input(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80072B08, "SHELL.BIN");
    if (!scr_transition.input_enabled)
        return 0;
    if ((uint8)shell_consume_button(12) || (uint8)shell_consume_button(7))
        return 2;
    if ((uint8)shell_consume_button(6))
    {
        shell_play_sample(7);
        return 7;
    }
    if ((uint8)shell_consume_button(2) || (uint8)shell_consume_button(14))
    {
        shell_play_sample(5);
        return 3;
    }
    if ((uint8)shell_consume_button(3) || (uint8)shell_consume_button(15))
    {
        shell_play_sample(5);
        return 4;
    }
    return 0;
}

sint32 commendation_create(void)
{
    SCREEN_STATE *scr;
    FUNCTION_MARKER(0x80072038, "SHELL.BIN");
    shell_parse_script("global\\script\\mcommend.sst");
    scr = shell_find_scr("m_commend");
    shell_bind_scr(scr, shell_play_anim_sound);
    if (!shell_enable_scr(scr, 24))
        return -1;
    scr->sel = scr->first_grp->next;
    return 0;
}

static SHELL_GROUP *medals_find_id(SCREEN_STATE *scr, uint32 grp_id)
{
    SHELL_GROUP *medal_grp;
    if (!scr || (sint32)grp_id < 0)
        return NULL;
    if ((sint32)(scr->grp_count - 1) < (sint32)grp_id)
        return NULL;
    medal_grp = scr->first_grp;
    while (medal_grp)
    {
        if (medal_grp->idx == grp_id)
            return medal_grp;
        medal_grp = medal_grp->next;
    }
    return NULL;
}

void medals_enter(SCREEN_STATE *scr)
{
    SHELL_GROUP *medal_grp;
    uint32 grp_id, mask = 1, disabled;
    FUNCTION_MARKER(0x80069EE4, "SHELL.BIN");
    shell_load_scr_res(scr, "data\\scr2\\mmedals.rsc", 0);
    scr->back_requested = 0;
    for (grp_id = 0; grp_id < 11; ++grp_id)
    {
        if (grp_id == 6)
            mask <<= 1;
        medal_grp = medals_find_id(scr, grp_id);
        disabled = (player_progress.awards & mask) == 0;
        medal_grp->disabled = disabled;
        medal_grp->hidden = disabled;
        mask <<= 1;
    }
    if (player_progress.awards & 0x800)
    {
        medal_grp = shell_find_grp(scr, "m_medals_brz");
        medal_grp->disabled = 1;
        medal_grp->hidden = 1;
        medal_grp = shell_find_grp(scr, "m_medals_sil");
        medal_grp->disabled = 1;
        medal_grp->hidden = 1;
    }
    else if (player_progress.awards & 0x400)
    {
        medal_grp = shell_find_grp(scr, "m_medals_brz");
        medal_grp->disabled = 1;
        medal_grp->hidden = 1;
    }
    medal_grp = scr->first_grp;
    while (medal_grp)
    {
        if (!medal_grp->disabled)
            break;
        medal_grp = medal_grp->next;
    }
    if (!medal_grp)
        medal_grp = scr->first_grp;
    scr->sel = medal_grp;
}

void medals_leave(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x8006A2D8, "SHELL.BIN");
    shell_release_scr_res(scr);
}

void medals_release(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x8006A2FC, "SHELL.BIN");
    medals_leave(scr);
}

void medals_event(SCREEN_STATE *scr, uint32 event)
{
    SCREEN_STATE *target;
    FUNCTION_MARKER(0x8006A32C, "SHELL.BIN");
    if (!scr_transition.complete)
        return;
    if (scr_transition.dir == 2)
    {
        scr->leave = 1;
        if (scr->back_requested)
            target = shell_find_scr("m_title");
        else
        {
            target = scr->sel->target;
        }
        shell_scrs.active = target;
        return;
    }
    if (event == 2)
    {
        shell_fade_out();
        return;
    }
    if (event == 7)
    {
        scr->back_requested = 1;
        shell_fade_out();
        return;
    }
    if (event == 3)
        shell_move_selection(scr, 0);
    if (event == 4)
        shell_move_selection(scr, 1);
}

void medals_draw(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x8006A5DC, "SHELL.BIN");
    shell_draw_scr(scr, 0);
}

uint32 medals_input(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x8006A600, "SHELL.BIN");
    if (!scr_transition.input_enabled)
        return 0;
    if (shell_consume_button(12) || shell_consume_button(7))
    {
        shell_play_sample(6);
        return 2;
    }
    if (shell_consume_button(6))
    {
        shell_play_sample(7);
        return 2;
    }
    if (shell_consume_button(2) || shell_consume_button(14))
    {
        shell_play_sample(5);
        return 3;
    }
    if (shell_consume_button(3) || shell_consume_button(15))
    {
        shell_play_sample(5);
        return 4;
    }
    return 0;
}

sint32 medals_create(void)
{
    SCREEN_STATE *scr;
    FUNCTION_MARKER(0x80069C68, "SHELL.BIN");
    shell_parse_script("global\\script\\mmedals.sst");
    scr = shell_find_scr("m_medals");
    shell_bind_scr(scr, shell_play_anim_sound);
    if (!shell_enable_scr(scr, 24))
        return -1;
    return 0;
}
