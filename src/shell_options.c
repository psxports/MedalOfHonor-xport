#include "shell_options.h"

#include <stdlib.h>

#include "shell_audio.h"
#include "shell_callbacks.h"
#include "shell_input.h"
#include "shell_progress.h"
#include "shell_render.h"
#include "shell_screens.h"
#include "shell_session.h"

void options_enter(SCREEN_STATE *scr)
{
    SHELL_GROUP *grp;
    FUNCTION_MARKER(0x800564AC, "SHELL.BIN");
    shell_load_scr_res(scr, "data\\scr1\\moption.rsc", 0);
    scr->back_requested = 0;
    grp = shell_find_grp(scr, "m_option_video");
    grp->disabled = 1;
    grp->hidden = 1;
}

void options_leave(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x800565D8, "SHELL.BIN");
    shell_release_scr_res(scr);
}

void options_release(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x800565FC, "SHELL.BIN");
    options_leave(scr);
}

void options_event(SCREEN_STATE *scr, uint32 event)
{
    uint32 gate = scr_transition.complete;
    FUNCTION_MARKER(0x8005662C, "SHELL.BIN");
    if (gate == 0)
        return;
    if (scr_transition.dir == 2)
    {
        SCREEN_STATE *next;
        scr->leave = 1;
        if (scr->back_requested == 0)
        {
            next = scr->sel->target;
        }
        else
        {
            next = shell_find_scr("m_title");
        }
        shell_scrs.active = next;
        return;
    }
    if (event == 2)
    {
        uint32 option_idx = scr->sel->idx;
        shell_play_sample((option_idx == 0 ? 21 : option_idx == 1 ? 31 : 20));
        shell_fade_out();
    }
    else if (event == 7)
    {
        scr->back_requested = 1;
        shell_fade_out();
    }
    else if (event == 3)
    {
        shell_move_selection(scr, 0);
    }
    else if (event == 4)
    {
        shell_move_selection(scr, 1);
    }
}

void options_draw(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80056A04, "SHELL.BIN");
    shell_draw_scr(scr, 0);
}

uint32 options_input(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80056A28, "SHELL.BIN");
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

sint32 options_create(void)
{
    SCREEN_STATE *scr;
    FUNCTION_MARKER(0x80056230, "SHELL.BIN");
    shell_parse_script("global\\script\\moption.sst");
    scr = shell_find_scr("m_option");
    shell_bind_scr(scr, shell_play_anim_sound);
    if (!shell_enable_scr(scr, 24))
        return -1;
    return 0;
}

static void video_select_sequence(const SHELL_GROUP *desc)
{
    static const uint8 still[] = {16, 255};
    static const uint8 shake[] = {16, 17, 18, 19, 255};
    static const uint8 flash[] = {14, 15, 255};
    static const uint8 camera_a[] = {9, 10, 11, 12, 13, 255};
    static const uint8 camera_b[] = {3, 4, 5, 6, 7, 8, 255};
    static const uint8 *const sequences[3][2] = {
        {still,    shake   },
        {NULL,     flash   },
        {camera_a, camera_b},
    };
    VIDEO_PREVIEW *preview = &shell_scrs.preview;
    preview->sequence = NULL;
    if (desc->idx < 3)
    {
        uint32 id = desc->image->idx;
        if (id >= 2)
            abort();
        preview->sequence = sequences[desc->idx][id];
    }
    preview->frame = 0;
}

void video_enter(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80066E08, "SHELL.BIN");
    shell_load_scr_res(scr, "data\\scr2\\mvideo.rsc", 0);
    scr->back_requested = 0;
    video_select_sequence(scr->sel);
}

void video_leave(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80066EA4, "SHELL.BIN");
    shell_release_scr_res(scr);
}

void video_release(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80066EC8, "SHELL.BIN");
    video_leave(scr);
}

void video_event(SCREEN_STATE *scr, uint32 event)
{
    SCREEN_STATE *target;
    FUNCTION_MARKER(0x80066EF8, "SHELL.BIN");
    if (!scr_transition.complete)
        return;
    if (scr_transition.dir == 2)
    {
        scr->leave = 1;
        if (!scr->back_requested)
        {
            target = scr->sel->target;
        }
        else
            target = shell_find_scr("m_title");
        shell_scrs.active = target;
        return;
    }
    if (event == 2)
    {
        shell_fade_out();
        return;
    }
    if (event == 3)
        shell_move_selection(scr, 0);
    if (event == 4)
        shell_move_selection(scr, 1);
    if (event == 5 || event == 6)
    {
        shell_cycle_image(scr->sel, event == 5, &video_options);
    }
    if (event - 3 < 4)
    {
        video_select_sequence(scr->sel);
    }
}

void video_draw(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x8006743C, "SHELL.BIN");
    VIDEO_PREVIEW *preview = &shell_scrs.preview;
    SHELL_IMAGE *sel = NULL;
    if (preview->sequence)
    {
        sel = shell_find_image(scr->layers[0], preview->sequence[preview->frame]);
        if (sel)
            sel->hidden = 0;
        if (!preview->timer)
        {
            preview->timer = 3;
            if (preview->sequence[++preview->frame] == 255)
                preview->frame = 0;
        }
        else
            --preview->timer;
    }
    else
        preview->timer = 3;
    shell_draw_scr(scr, 0);
    if (preview->sequence && sel)
        sel->hidden = 1;
}

uint32 video_input(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80067584, "SHELL.BIN");
    if (!scr_transition.input_enabled)
        return 0;
    if (shell_consume_button(12) || shell_consume_button(7))
    {
        shell_play_sample(6);
        return 6;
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

sint32 video_create(void)
{
    SCREEN_STATE *scr;
    SHELL_IMAGE *image;
    FUNCTION_MARKER(0x80066830, "SHELL.BIN");
    shell_parse_script("global\\script\\mvideo.sst");
    scr = shell_find_scr("m_video");
    shell_bind_scr(scr, shell_play_anim_sound);
    if (!shell_enable_scr(scr, 24))
        return -1;
    image = scr->layers[0]->first_image;
    while (image)
    {
        if (image->width < 4)
            image->hidden = 1;
        image = image->next;
    }
    video_select_sequence(scr->sel);
    return 0;
}

void audio_event(SCREEN_STATE *scr, uint32 event)
{
    SHELL_GROUP *sel;
    uint32 selection_id;
    FUNCTION_MARKER(0x8003DFBC, "SHELL.BIN");

    if (!scr_transition.complete)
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
    if (event == 3 || event == 4)
    {
        shell_move_selection(scr, event == 4);
        return;
    }
    if (event != 5)
        return;

    sel = scr->sel;
    selection_id = sel->idx;
    uint32 forward = 1;
    if (selection_id < 2)
    {
        uint8 *dir = &scr->volume_forward[selection_id];
        forward = *dir == 1;
        SHELL_IMAGE *image = sel->image;
        if (!(forward ? image->next : image->prev))
        {
            forward = !forward;
            *dir = (uint8)forward;
        }
    }
    shell_cycle_image(sel, forward, &audio_options);
    if (selection_id < 2)
        shell_apply_audio();
}

uint32 audio_input(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x8003E9B8, "SHELL.BIN");
    if (!scr_transition.input_enabled)
        return 0;
    if (shell_consume_button(12) & 255 || shell_consume_button(7) & 255)
    {
        if (scr->sel->idx - 2 < 2)
            shell_play_sample(11);
        else if (scr->sel->idx < 2)
            shell_play_sample(14);
        return 5;
    }
    if (shell_consume_button(6) & 255)
    {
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

void audio_enter(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x8003DF34, "SHELL.BIN");
    shell_load_scr_res(scr, "data\\scr2\\maudio.rsc", 0);
    scr->back_requested = 0;
}

void audio_leave(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x8003DF68, "SHELL.BIN");
    shell_release_scr_res(scr);
}

void audio_release(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x8003DF8C, "SHELL.BIN");
    audio_leave(scr);
}

void audio_draw(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x8003E994, "SHELL.BIN");
    shell_draw_scr(scr, 0);
}

sint32 audio_create(void)
{
    SHELL_GROUP *grp;
    SCREEN_STATE *scr;
    SHELL_IMAGE *option_image;
    uint32 idx;
    FUNCTION_MARKER(0x8003D9D8, "SHELL.BIN");
    shell_parse_script("global\\script\\maudio.sst");
    scr = shell_find_scr("m_audio");
    shell_bind_scr(scr, shell_play_anim_sound);
    if (!shell_enable_scr(scr, 24))
        return -1;
    SCREEN_STATE *audio_menu = scr;
    shell_scrs.audio_menu_initialized = 1;
    SHELL_GROUP *option = shell_grp_by_idx(scr, 3);
    grp = scr->layers[0];
    option->disabled = 0;
    for (idx = 3; idx < 5; ++idx)
    {
        option_image = shell_find_image(grp, idx);
        option_image->hidden = 1;
    }
    audio_menu->volume_forward[0] = 1;
    audio_menu->volume_forward[1] = 1;
    return 0;
}

static void controls_bind_player(SCREEN_STATE *scr);

static void controls_update_visibility(SCREEN_STATE *scr)
{
    SHELL_GROUP *option_grp;
    uint32 device, calibration_disabled, vibration_disabled;
    SHELL_IMAGE *suppressed_options[2], *standard_pad_image, *vibration_on, *vibration_off;
    uint32 vibration;
    FUNCTION_MARKER(0x80044284, "SHELL.BIN");
    device = shell_pad_mode(shell_calibration.player);
    calibration_disabled = device != 1;
    vibration_disabled = device != 2;

    option_grp = shell_find_grp(scr, "m_ctrl_i_player_config");
    option_grp->single_image->hidden = 0;
    suppressed_options[0] = shell_find_image(scr->layers[0], 6);
    suppressed_options[1] = shell_find_image(scr->layers[0], 7);
    suppressed_options[0]->hidden = 1;
    suppressed_options[1]->hidden = 1;

    option_grp = shell_find_grp(scr, "m_ctrl_i_calb");
    option_grp->hidden = calibration_disabled;
    option_grp->disabled = calibration_disabled;
    option_grp = shell_find_grp(scr, "m_ctrl_vibration");
    option_grp->hidden = vibration_disabled;
    option_grp->disabled = vibration_disabled;

    standard_pad_image = shell_find_image(scr->layers[0], 3);
    standard_pad_image->hidden = !vibration_disabled || !calibration_disabled;
    vibration_on = shell_find_image(scr->layers[0], 4);
    vibration_off = shell_find_image(scr->layers[0], 5);
    if (vibration_disabled)
    {
        vibration_on->hidden = 1;
        vibration_off->hidden = 1;
    }
    else
    {
        if (!shell_calibration.player)
            vibration = game_settings.controls[0].vibration;
        else
            vibration = game_settings.controls[1].vibration;
        if (vibration == 1)
        {
            vibration_on->hidden = 0;
            vibration_off->hidden = 1;
        }
        else
        {
            vibration_on->hidden = 1;
            vibration_off->hidden = 0;
        }
    }

    if (scr->sel->disabled)
        shell_move_selection(scr, 0);
}

uint32 controls_input(SCREEN_STATE *scr)
{
    uint32 player_image_idx, player2_confirm, player1_confirm = 0, player_idx;
    FUNCTION_MARKER(0x800448E0, "SHELL.BIN");
    if (!scr_transition.input_enabled)
        return 0;
    if (!scr->sel->idx)
    {
        player2_confirm = shell_consume_button(30) & 255;
        if (!player2_confirm)
            player1_confirm = shell_consume_button(22) & 255;
        if (player2_confirm || player1_confirm)
        {
            player_image_idx = scr->sel->image->idx;
            if (!player_image_idx && shell_pad_connected(0) && player1_confirm)
            {
                shell_play_sample(13);
                return 4;
            }
            player_image_idx = scr->sel->image->idx;
            if (player_image_idx == 1 && shell_pad_connected(1) && player2_confirm)
            {
                shell_play_sample(13);
                return 4;
            }
            shell_play_sample(23);
            return 0;
        }
        if (shell_consume_button(2) & 255 || shell_consume_button(14) & 255)
        {
            shell_play_sample(13);
            return 6;
        }
        if (shell_consume_button(3) & 255 || shell_consume_button(15) & 255)
        {
            shell_play_sample(13);
            return 5;
        }
        if (shell_consume_button(6) & 255)
        {
            shell_play_sample(7);
            return 2;
        }
        return 0;
    }

    player_idx = shell_calibration.player;
    if (shell_consume_button(player_idx ? 26 : 18) & 255 || shell_consume_button(player_idx ? 28 : 20) & 255)
    {
        shell_play_sample(5);
        return 3;
    }
    if (shell_consume_button(player_idx ? 27 : 19) & 255 || shell_consume_button(player_idx ? 29 : 21) & 255)
    {
        shell_play_sample(5);
        return 4;
    }
    if (shell_consume_button(player_idx ? 31 : 23) & 255)
    {
        shell_play_sample(7);
        return 7;
    }
    if (scr->sel->idx == 1 || scr->sel->idx == 6)
    {
        if (!(shell_consume_button(player_idx ? 30 : 22) & 255))
            return 0;
        if (scr->sel->idx == 6)
        {
            if (shell_pad_mode(shell_calibration.player) != 1)
            {
                shell_play_sample(7);
                return 0;
            }
            shell_play_sample(6);
        }
        else
        {
            shell_play_sample(player_idx ? 6 : 13);
        }
        return 2;
    }
    if (!(shell_consume_button(player_idx ? 30 : 22) & 255))
        return 0;
    shell_play_sample(11);
    return 5;
}

void controls_event(SCREEN_STATE *scr, uint32 event)
{
    SHELL_GROUP *sel, *next;
    uint32 extra;
    FUNCTION_MARKER(0x800438A4, "SHELL.BIN");
    if (!scr_transition.complete)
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
    if (event == 7)
    {
        scr->sel = scr->first_grp;
        controls_bind_player(scr);
        goto refresh;
    }
    if (event == 3)
    {
        shell_move_selection(scr, 0);
        if (!scr->sel->idx)
            shell_move_selection(scr, 0);
        goto refresh;
    }
    if (event == 4)
    {
        sel = scr->sel;
        extra = sel->idx - 6 < 2;
        if (!extra && sel->idx == 5)
        {
            next = sel->next;
            if (next->disabled)
            {
                next = next->next;
                extra = next->disabled != 0;
            }
        }
        if (extra)
            shell_move_selection(scr, 1);
        shell_move_selection(scr, 1);
        goto refresh;
    }
    if (event == 5 || event == 6)
    {
        shell_cycle_image(scr->sel, event == 5, control_options);
        if (!scr->sel->idx)
            controls_bind_player(scr);
    }
refresh:
    controls_update_visibility(scr);
}

void controls_leave(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80043850, "SHELL.BIN");
    shell_release_scr_res(scr);
}

void controls_release(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80043874, "SHELL.BIN");
    controls_leave(scr);
}

void controls_draw(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x800448BC, "SHELL.BIN");
    shell_draw_scr(scr, 0);
}

void controls_enter(SCREEN_STATE *scr)
{
    SHELL_GROUP *player_grp = 0;
    FUNCTION_MARKER(0x800437A4, "SHELL.BIN");
    controls_bind_player(scr);
    shell_load_scr_res(scr, "data\\scr1\\mctrl.rsc", 0);
    if (scr && (sint32)(scr->grp_count - 1) >= 0)
        for (player_grp = scr->first_grp; player_grp && player_grp->idx; player_grp = player_grp->next)
        {
        }
    shell_calibration.player = player_grp->image->idx != 0;
}

static void controls_bind_player(SCREEN_STATE *scr)
{
    static const MENU_SETTINGS players[2] = {
        {{&game_settings.cur_player, &game_settings.controls[0].layout, &game_settings.controls[0].invert_y, &game_settings.controls[0].auto_aim, &game_settings.controls[0].zoom, &game_settings.controls[0].auto_center, NULL, &game_settings.controls[0].vibration}},
        {{&game_settings.cur_player, &game_settings.controls[1].layout, &game_settings.controls[1].invert_y, &game_settings.controls[1].auto_aim, &game_settings.controls[1].zoom, &game_settings.controls[1].auto_center, NULL, &game_settings.controls[1].vibration}},
    };
    SHELL_GROUP *player_grp = 0;
    uint32 player;
    FUNCTION_MARKER(0x80043DF0, "SHELL.BIN");
    if (scr && (sint32)(scr->grp_count - 1) >= 0)
    {
        for (player_grp = scr->first_grp; player_grp && player_grp->idx; player_grp = player_grp->next)
        {
        }
    }
    player = player_grp->image->idx != 0;
    control_options = &players[player];
    shell_calibration.player = player;
    shell_select_settings(scr);
}

sint32 controls_create(void)
{
    SCREEN_STATE *scr;
    FUNCTION_MARKER(0x80043518, "SHELL.BIN");
    shell_parse_script("global\\script\\mctrl.sst");
    scr = shell_find_scr("m_ctrl");
    shell_bind_scr(scr, shell_play_anim_sound);
    if (!shell_enable_scr(scr, 20))
        return -1;
    controls_bind_player(scr);
    return 0;
}

void layout_event(SCREEN_STATE *scr, uint32 event)
{
    FUNCTION_MARKER(0x80042F94, "SHELL.BIN");
    if (!scr_transition.complete)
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
    if (event == 5)
    {
        SCREEN_STATE *state = scr;
        *state->selection = state->saved_layout;
        shell_fade_out();
        return;
    }
    if (event == 3 || event == 4)
        shell_move_selection(scr, event == 4);
}

uint32 layout_input(SCREEN_STATE *scr)
{
    uint32 alternate;
    FUNCTION_MARKER(0x8004315C, "SHELL.BIN");
    if (!scr_transition.input_enabled)
        return 0;
    alternate = shell_calibration.player;
    if (shell_consume_button(alternate ? 32 : 24) & 255 || shell_consume_button(alternate ? 30 : 22) & 255)
    {
        shell_play_sample(6);
        return 2;
    }
    if (shell_consume_button(alternate ? 31 : 23) & 255)
    {
        shell_play_sample(7);
        return 5;
    }
    if (shell_consume_button(alternate ? 26 : 18) & 255 || shell_consume_button(alternate ? 28 : 20) & 255)
    {
        shell_play_sample(31);
        return 3;
    }
    if (shell_consume_button(alternate ? 27 : 19) & 255 || shell_consume_button(alternate ? 29 : 21) & 255)
    {
        shell_play_sample(31);
        return 4;
    }
    return 0;
}

void layout_enter(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80042ED4, "SHELL.BIN");
    SCREEN_STATE *state = scr;
    state->selection = &game_settings.controls[game_settings.cur_player != 0].layout;
    state->saved_layout = *state->selection;
    shell_load_scr_res(scr, "data\\scr1\\mconfig.rsc", 0);
}

void layout_leave(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80042F40, "SHELL.BIN");
    shell_release_scr_res(scr);
}

void layout_release(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80042F64, "SHELL.BIN");
    layout_leave(scr);
}

void layout_draw(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80043138, "SHELL.BIN");
    shell_draw_scr(scr, 0);
}

sint32 layout_create(void)
{
    SCREEN_STATE *scr;
    FUNCTION_MARKER(0x80042C58, "SHELL.BIN");
    shell_parse_script("global\\script\\mconfig.sst");
    scr = shell_find_scr("m_config");
    shell_bind_scr(scr, shell_play_anim_sound);
    if (!shell_enable_scr(scr, 28))
        return -1;
    return 0;
}
