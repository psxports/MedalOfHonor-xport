#include "shell_play.h"

#include "shell_audio.h"
#include "shell_callbacks.h"
#include "shell_input.h"
#include "shell_progress.h"
#include "shell_render.h"
#include "shell_screens.h"
#include "shell_session.h"

static void multiplayer_refresh_maps(SCREEN_STATE *scr);

void multiplayer_options_enter(SCREEN_STATE *scr)
{
    SHELL_GROUP *option_grp;
    FUNCTION_MARKER(0x80068C9C, "SHELL.BIN");
    shell_load_scr_res(scr, "data\\scr2\\mmultopt.rsc", 0);
    scr->back_requested = 0;
    option_grp = shell_find_grp(scr, "m_multopt_gametype");
    option_grp->image = shell_find_image(option_grp, multiplayer_settings.game_type);
    option_grp = shell_find_grp(scr, "m_multopt_level");
    option_grp->image = shell_find_image(option_grp, multiplayer_settings.map);
    option_grp = shell_find_grp(scr, "m_multopt_weapons");
    option_grp->image = shell_find_image(option_grp, multiplayer_settings.weapons);
    multiplayer_refresh_maps(scr);
}

static void multiplayer_refresh_maps(SCREEN_STATE *scr)
{
    SHELL_GROUP *map_grp;
    SHELL_IMAGE *image;
    uint32 idx = 0, disabled;
    FUNCTION_MARKER(0x80069084, "SHELL.BIN");
    map_grp = shell_find_grp(scr, "m_multopt_level");
    image = map_grp->first_image;
    while (image)
    {
        disabled = (player_progress.maps & 1u << (idx & 31)) == 0;
        image->disabled = disabled;
        image->hidden = disabled;
        image = image->next;
        ++idx;
    }
    image = map_grp->image;
    if (image->disabled == 1)
    {
        image = map_grp->last_image;
        while (image)
        {
            if (!image->disabled)
                map_grp->image = image;
            image = image->prev;
        }
    }
}

void multiplayer_options_leave(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80069230, "SHELL.BIN");
    shell_release_scr_res(scr);
}

void multiplayer_options_release(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80069254, "SHELL.BIN");
    multiplayer_options_leave(scr);
}

void multiplayer_options_draw(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80069924, "SHELL.BIN");
    shell_draw_scr(scr, 0);
}

sint32 multiplayer_options_create(void)
{
    SCREEN_STATE *scr;
    FUNCTION_MARKER(0x800687A0, "SHELL.BIN");
    shell_parse_script("global\\script\\mmultopt.sst");
    scr = shell_find_scr("m_multopt");
    shell_bind_scr(scr, shell_play_anim_sound);
    if (!shell_enable_scr(scr, 24))
        return -1;
    return 0;
}

void multiplayer_options_event(SCREEN_STATE *scr, uint32 event)
{
    SHELL_GROUP *selected_grp;
    SCREEN_STATE *target;
    sint32 sample;
    FUNCTION_MARKER(0x80069284, "SHELL.BIN");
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
    if (event == 5 || event == 6)
    {
        selected_grp = scr->sel;
        if (selected_grp)
            shell_cycle_image(selected_grp, event != 6, &multiplayer_options);
        selected_grp = scr->sel;
        if (selected_grp->idx == 1)
            sample = 46;
        else if (selected_grp->idx == 2)
            sample = 44;
        else
        {
            sample = (sint32)selected_grp->image->idx < 5 ? 45 : 43;
        }
        shell_play_sample(sample);
    }
}

uint32 multiplayer_options_input(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80069948, "SHELL.BIN");
    if (!scr_transition.input_enabled)
        return 0;
    if (shell_consume_button(6))
    {
        shell_play_sample(7);
        return 2;
    }
    if (shell_consume_button(18) || shell_consume_button(20))
    {
        shell_play_sample(5);
        return 3;
    }
    if (shell_consume_button(19) || shell_consume_button(21))
    {
        shell_play_sample(5);
        return 4;
    }
    if (shell_consume_button(22) || shell_consume_button(24))
        return 5;
    if (shell_consume_button(30) || shell_consume_button(26) || shell_consume_button(28) || shell_consume_button(27) || shell_consume_button(29) || shell_consume_button(32))
    {
        shell_play_sample(23);
    }
    return 0;
}

void play_enter(SCREEN_STATE *scr)
{
    PLAY_MENU *play = &scr->play;
    SHELL_IMAGE *item, *hidden_left, *hidden_right;
    uint32 idx;
    FUNCTION_MARKER(0x80057DCC, "SHELL.BIN");
    shell_load_scr_res(scr, "data\\scr1\\mplay.rsc", 0);
    item = shell_find_image(scr->layers[0], 3);
    play->frame = 0;
    play->ticks = 1;
    for (idx = 0; idx < 6; ++idx)
    {
        play->images[idx] = item;
        item = item->next;
    }
    hidden_left = shell_find_image(scr->layers[0], 10);
    hidden_right = shell_find_image(scr->layers[0], 9);
    hidden_left->hidden = 1;
    hidden_right->hidden = 1;
}

void play_leave(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80057F64, "SHELL.BIN");
    shell_release_scr_res(scr);
}

void play_release(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80057F88, "SHELL.BIN");
    play_leave(scr);
}

void play_event(SCREEN_STATE *scr, uint32 event)
{
    SHELL_GROUP *grp;
    FUNCTION_MARKER(0x80057FB8, "SHELL.BIN");
    if (scr_transition.complete == 0)
        return;
    if (scr_transition.dir == 2)
    {
        grp = scr->sel;
        scr->leave = 1;
        if (grp->idx == 0)
        {
            shell_scrs.exit_requested = 1;
            shell_prepare_level(2);
        }
        else
        {
            shell_scrs.active = grp->target;
        }
        return;
    }
    if (event == 2)
    {
        shell_fade_out();
        return;
    }
    if (event == 3 || event == 4)
    {
        shell_move_selection(scr, event != 3);
        return;
    }
    if (event != 5 && event != 6)
        return;
    grp = scr->sel;
    shell_cycle_image(grp, event == 5, NULL);
}

void play_draw(SCREEN_STATE *scr)
{
    PLAY_MENU *play = &scr->play;
    SHELL_IMAGE *item;
    uint32 ticks, frame, idx;
    FUNCTION_MARKER(0x800583A8, "SHELL.BIN");
    ticks = play->ticks - 1;
    play->ticks = ticks;
    if ((sint32)ticks < 0)
    {
        frame = play->frame;
        play->ticks = 1;
        ++frame;
        play->frame = frame;
        if ((sint32)frame >= 6)
            play->frame = 0;
    }
    for (idx = 0; idx < 6; ++idx)
    {
        item = play->images[idx];
        item->hidden = 1;
    }
    item = play->images[play->frame];
    item->hidden = 0;
    shell_draw_scr(scr, 0);
}

uint32 play_input(SCREEN_STATE *scr)
{
    SHELL_GROUP *grp, *item;
    SHELL_IMAGE *node, *image10 = 0, *image9 = 0;
    uint32 visible, sel_kind;
    FUNCTION_MARKER(0x80058444, "SHELL.BIN");
    if (!scr_transition.input_enabled)
        return 0;
    grp = scr->layers[0];
    if (!grp)
        grp = scr->layers[0];
    else if ((sint32)(grp->image_count - 1) >= 10)
    {
        node = grp->first_image;
        while (node)
        {
            if (node->idx == 10)
            {
                image10 = node;
                break;
            }
            node = node->next;
        }
        grp = scr->layers[0];
    }
    if (grp && (sint32)(grp->image_count - 1) >= 9)
    {
        node = grp->first_image;
        while (node)
        {
            if (node->idx == 9)
            {
                image9 = node;
                break;
            }
            node = node->next;
        }
    }
    visible = (shell_pad_mode(0) == 3 || shell_pad_mode(1) == 3) ? 0 : 1;
    image10->hidden = visible;
    image9->hidden = visible;
    if (shell_consume_button(12) & 255 || shell_consume_button(7) & 255)
    {
        sel_kind = scr->sel->idx;
        if (sel_kind == 3)
            shell_play_sample(47);
        else if (!sel_kind && (shell_pad_mode(0) == 3 || shell_pad_mode(1) == 3))
        {
            shell_play_sample(23);
            return 0;
        }
        else
            shell_play_sample(6);
        return 2;
    }
    if (shell_consume_button(6) & 255)
    {
        item = 0;
        if (scr && (sint32)(scr->grp_count - 1) >= 2)
        {
            item = scr->first_grp;
            while (item && item->idx != 2)
            {
                item = item->next;
            }
        }
        scr->sel = item;
        shell_play_sample(7);
        return 2;
    }
    if (shell_consume_button(2) & 255 || shell_consume_button(14) & 255)
    {
        shell_play_sample(5);
        return 3;
    }
    if (shell_consume_button(3) & 255 || shell_consume_button(15) & 255)
    {
        shell_play_sample(5);
        return 4;
    }
    return 0;
}

sint32 play_create(void)
{
    SCREEN_STATE *scr;
    FUNCTION_MARKER(0x80057B50, "SHELL.BIN");
    shell_parse_script("global\\script\\mplay.sst");
    scr = shell_find_scr("m_play");
    shell_bind_scr(scr, shell_play_anim_sound);
    if (!shell_enable_scr(scr, 52))
        return -1;
    return 0;
}
