#include "shell_title.h"
#include "online.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_main.h"
#include "shell_audio.h"
#include "shell_callbacks.h"
#include "shell_input.h"
#include "shell_models.h"
#include "shell_progress.h"
#include "shell_render.h"
#include "shell_screens.h"
#include "shell_session.h"
#include "shell_video.h"

TITLE_MENU title_menu;

void title_release(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80058FB0, "SHELL.BIN");
    title_leave(scr);
}

void title_leave(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80058F8C, "SHELL.BIN");
    shell_release_scr_res(scr);
}

void title_draw(SCREEN_STATE *scr)
{
    SHELL_GROUP *grp = scr->layers[0];
    SHELL_IMAGE *image, *next;
    uint32 sel, enabled;
    FUNCTION_MARKER(0x8005A1EC, "SHELL.BIN");
    image = shell_find_image(grp, 3);
    sel = scr->sel->idx;
    next = image->next;
    image->hidden = sel == 6;
    next->hidden = sel != 6;
    if (title_menu.variant == 1)
    {
        image = shell_find_image(grp, 6);
        image->hidden = scr->sel->idx != 2;
    }
    else if (title_menu.variant == 2)
    {
        image = shell_find_image(grp, 5);
        sel = scr->sel->idx;
        next = image->next;
        image->hidden = sel == 5;
        next->hidden = sel != 5;
    }
    else
    {
        abort();
    }
    enabled = scr->sel->idx < 2;
    for (SHELL_ANIM_ITEM *item = scr->anims.first; item; item = item->next)
    {
        item->anim->alternate = enabled;
    }
    shell_draw_scr(scr, 0);
}

void title_event(SCREEN_STATE *scr, uint32 event)
{
    SHELL_GROUP *sel;
    SCREEN_STATE *target;
    uint32 mission;
    uint32 sample, saved_rate, idx, delay_third;
    sint32 random_val;
    char movie_name[64];
    FUNCTION_MARKER(0x80059030, "SHELL.BIN");
    if (title_menu.waiting_for_voice != 0)
    {
        if ((uint8)(title_menu.selection_voice == (uint32)-1 ? shell_audio.available[15] : shell_audio.key_status[title_menu.selection_voice]) != 1 || (sint32)title_menu.voice_frames >= 41)
        {
            title_menu.waiting_for_voice = 0;
            shell_fade_out();
        }
        title_menu.voice_frames += 1;
    }
    if (scr_transition.complete == 0)
        return;
    if (scr_transition.dir == 2)
    {
        uint32 voice = title_menu.loop_voice;
        if (voice == (uint32)-1)
            shell_audio.last_voice = shell_audio.last_voice & 0x00FFFFFF | 0x01000000;
        else
            shell_audio.muted[voice] = 1;
        shell_set_voice_volume(voice, 0);
        scr->title_selection = scr->sel;
        SHELL_ANIM_ITEM *item = scr->anims.first;
        scr->leave = 1;
        while (item != 0)
        {
            shell_skip_anim_frame(item->anim);
            item = item->next;
        }
        if (title_menu.demo_requested != 0)
        {
            target = shell_find_scr("m_movie_demo");
            shell_scrs.active = target;
            title_menu.demo_toggle = title_menu.demo_toggle == 0;
            return;
        }
        if (title_menu.developer_requested != 0)
        {
            shell_scrs.active = shell_find_scr("m_dev");
            return;
        }
        memset(movie_name, 0, sizeof(movie_name));
        sel = scr->sel;
        idx = sel->idx;
        if (idx == 3)
        {
            if (player_progress.mission == 6)
                player_progress.mission = 7;
            mission = player_progress.mission;
            snprintf(movie_name, sizeof(movie_name), "m_movie_b%d", (sint32)(mission + 1));
            shell_scrs.active = shell_find_scr(movie_name);
            movie_route.return_to_title = 1;
            return;
        }
        if (idx >= 2)
        {
            shell_scrs.active = sel->target;
            return;
        }
        mission = player_progress.mission;
        if (missions[mission].stage == 0)
        {
            if (mission == 6)
                player_progress.mission = 7;
            mission = player_progress.mission;
            snprintf(movie_name, sizeof(movie_name), "m_movie_b%d", (sint32)(mission + 1));
            shell_scrs.active = shell_find_scr(movie_name);
            movie_route.return_to_title = 0;
        }
        else
        {
            shell_scrs.active = shell_find_scr("m_brief");
        }
        shell_prepare_level(1);
        return;
    }
    if ((sint16)title_menu.sample_pair_delay < 1)
    {
        sample = ((sint32)random_next()) % 2 + 1;
        shell_play_sample(sample);
        random_val = random_next();
        title_menu.sample_pair_delay = random_val % 300 + 150;
    }
    else if ((sint16)title_menu.pitch_sample_delay < 1)
    {
        sample = ((sint32)random_next()) % 2 + 8;
        SHELL_SOUND_BANK *bank = shell_audio.bank;
        saved_rate = bank ? bank->rate : 0;
        random_val = random_next();
        if (bank)
            bank->rate = random_val % 49152 + 49152;
        shell_play_sample(sample);
        random_val = random_next();
        if (bank)
            bank->rate = saved_rate;
        title_menu.pitch_sample_delay = random_val % 300 + 150;
    }
    else if ((sint16)title_menu.sample_zero_delay < 1)
    {
        shell_play_sample(0);
        random_val = random_next();
        title_menu.sample_zero_delay = random_val % 300 + 150;
    }
    title_menu.sample_pair_delay -= 1;
    delay_third = title_menu.sample_zero_delay;
    title_menu.pitch_sample_delay -= 1;
    title_menu.sample_zero_delay = delay_third - 1;
    if (event == 5)
    {
        title_menu.developer_requested = 1;
        shell_fade_out();
    }
    if (event == 10)
    {
        shell_fade_out();
        return;
    }
    if (event == 2)
    {
        static const char *const names[4] = {"m_option", "m_gallery", "m_war", "m_play"};
        static const uint32 samples[4] = {10, 25, 30, 40};
        for (idx = 0; idx < 4; ++idx)
        {
            target = scr->sel->target;
            if (target && shell_name_equal(names[idx], target->name))
                break;
        }
#if USE_NET
        if (idx == 3)
        {
            sint32 result = online_menu();
            title_menu.idle_frames = 960;
            if (result == ONLINE_BACK)
                return;
            if (result == ONLINE_START)
            {
                shell_scrs.exit_requested = 1;
                scr->leave = 1;
                return;
            }
        }
#endif
        if (idx < 4)
        {
            shell_fade_out();
            shell_play_sample(samples[idx]);
        }
        else if (scr->sel->idx == 3)
        {
            random_val = random_next();
            title_menu.waiting_for_voice = 1;
            title_menu.voice_frames = 0;
            shell_play_sample(random_val % 3 + 50);
            title_menu.selection_voice = shell_audio.last_voice;
        }
        else
        {
            shell_fade_out();
            shell_play_sample(6);
        }
    }
    if (event == 3 || event == 4)
        shell_move_selection(scr, event == 4);
}

uint32 title_input(SCREEN_STATE *scr)
{
    uint32 first_button, second_button = 0, pressed;
    FUNCTION_MARKER(0x8005A430, "SHELL.BIN");
    if (!scr_transition.input_enabled || title_menu.waiting_for_voice)
        return 0;
    if ((sint32)title_menu.idle_frames <= 0)
    {
        title_menu.demo_requested = 1;
        return 10;
    }
    if (getenv("MOH_LAN_TRACE") && scr->sel)
    {
        static sint32 last = -1;
        if (last != scr->sel->idx)
        {
            last = scr->sel->idx;
            printf("TITLE %d %s\n", last, scr->sel->target ? scr->sel->target->name : "");
            fflush(stdout);
        }
    }
    title_menu.idle_frames -= 1;
    first_button = shell_consume_button(22) & 255;
    pressed = first_button;
    if (!pressed)
    {
        second_button = shell_consume_button(24) & 255;
        pressed = second_button;
    }
    if (!pressed)
        pressed = shell_consume_button(30) & 255;
    if (!pressed)
        pressed = shell_consume_button(32) & 255;
    if (pressed)
    {
        title_menu.idle_frames = 960;
        if (first_button || second_button || scr->sel->idx >= 2)
            return 2;
        shell_play_sample(23);
        return 0;
    }
    if (shell_consume_button(2) & 255 || shell_consume_button(14) & 255)
    {
        title_menu.idle_frames = 960;
        shell_play_sample(5);
        return 3;
    }
    if (shell_consume_button(3) & 255 || shell_consume_button(15) & 255)
    {
        title_menu.idle_frames = 960;
        shell_play_sample(5);
        return 4;
    }
    return 0;
}

sint32 title_create(void)
{
    SCREEN_STATE *scr;
    uint32 sequence, variant, saved, voice;
    FUNCTION_MARKER(0x80058928, "SHELL.BIN");
    sequence = shell_advance_sequence();
    title_menu.variant = (sequence & 1) ? 1 : 2;
    variant = title_menu.variant;
    if (variant != 1 && variant != 2)
        abort();
    shell_parse_script(variant == 1 ? "global\\script\\mtitle1.sst" : "global\\script\\mtitle2.sst");
    scr = shell_find_scr("m_title");
    shell_bind_scr(scr, shell_play_anim_sound);
    if (!shell_enable_scr(scr, 28))
        return -1;
    scr->title_selection = scr->first_grp;
    SHELL_SOUND_BANK *sounds = shell_audio.bank;
    if (sounds)
    {
        saved = sounds->rate;
        sounds->rate = 0x8000;
    }
    shell_play_sample(4);
    voice = shell_audio.last_voice;
    if (sounds)
        sounds->rate = saved;
    title_menu.loop_voice = voice;
    if (voice == (uint32)-1)
        shell_audio.last_voice = shell_audio.last_voice & 0x00FFFFFF | 0x01000000;
    else
        shell_audio.muted[voice] = 1;
    shell_set_voice_volume(voice, 0);
    return 0;
}

static void title_update_availability(SCREEN_STATE *scr)
{
    uint32 mode = title_menu.initial_selection;
    SHELL_GROUP *item = scr->first_grp;
    const SCREEN_STATE *state = scr;
    FUNCTION_MARKER(0x80058FE0, "SHELL.BIN");
    if (!state || !state->has_layout || mode >= 2)
        abort();
    for (uint32 idx = 0; item; ++idx)
    {
        if (idx >= 7)
            abort();
        item->disabled = state->layout.title_enabled[mode][idx] == 0;
        item = item->next;
    }
}

void title_enter(SCREEN_STATE *scr)
{
    uint32 variant, voice;
    static const VECTOR camera_pos = {0, 0, -1000, 0};
    sint32 random;
    FUNCTION_MARKER(0x80058CC8, "SHELL.BIN");
    shell_scrs.postmission.saving = 0;
    title_menu.idle_frames = 0x3c0;
    title_menu.demo_requested = 0;
    title_menu.initial_selection = shell_session.flow == 4;
    scr->sel = shell_grp_by_idx(scr, title_menu.initial_selection);
    title_update_availability(scr);
    variant = title_menu.variant;
    if (variant != 1 && variant != 2)
        abort();
    shell_load_scr_res(scr, variant == 1 ? "data\\scr1\\mtitle1.rsc" : "data\\scr1\\mtitle2.rsc", 0);
    title_menu.developer_requested = 0;
    shell_set_camera(&camera_pos, NULL);
    voice = title_menu.loop_voice;
    if (voice == (uint32)-1)
        shell_audio.last_voice = shell_audio.last_voice & 0x00FFFFFF | 0;
    else
        shell_audio.muted[voice] = 0;
    shell_set_voice_volume(voice, (sint32)((sint16)(game_settings.effects_volume * 21)));
    random = random_next();
    title_menu.sample_pair_delay = random % 300 + 150;
    random = random_next();
    title_menu.pitch_sample_delay = random % 300 + 150;
    random = random_next();
    title_menu.waiting_for_voice = 0;
    title_menu.sample_zero_delay = random % 300 + 150;
}

WAR_MENU war_menu;

static void war_show_confirmation(SCREEN_STATE *scr, uint8 visible, uint8 primary)
{
    SHELL_GROUP *grp = scr->layers[0];
    SHELL_IMAGE *prompt = 0, *primary_image, *secondary_image, *image;
    FUNCTION_MARKER(0x8005C454, "SHELL.BIN");
    if (grp == 0)
    {
        grp = scr->layers[0];
    }
    else if ((sint32)(grp->image_count - 1) >= 3)
    {
        for (image = grp->first_image; image != 0; image = image->next)
        {
            if (image->idx == 3)
            {
                prompt = image;
                break;
            }
        }
        grp = scr->layers[0];
    }
    primary_image = shell_find_image(grp, 4);
    secondary_image = shell_find_image(scr->layers[0], 5);
    if (visible == 0)
    {
        prompt->hidden = 1;
        primary_image->hidden = 1;
        secondary_image->hidden = 1;
        return;
    }
    prompt->hidden = 0;
    if (primary != 0)
    {
        primary_image->hidden = 0;
        secondary_image->hidden = 1;
    }
    else
    {
        primary_image->hidden = 1;
        secondary_image->hidden = 0;
    }
}

void war_enter(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x8005C39C, "SHELL.BIN");
    shell_load_scr_res(scr, "data\\scr1\\mwar.rsc", 0);
    scr->back_requested = 0;
    war_menu.confirming = 0;
    war_menu.choice = 4;
    war_show_confirmation(scr, 0, 1);
}

void war_leave(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x8005C400, "SHELL.BIN");
    shell_release_scr_res(scr);
}

void war_release(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x8005C424, "SHELL.BIN");
    war_leave(scr);
}

void war_draw(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x8005CDA8, "SHELL.BIN");
    shell_draw_scr(scr, 0);
}

void war_event(SCREEN_STATE *scr, uint32 event)
{
    uint32 active = scr_transition.complete;
    SHELL_GROUP *sel;
    SCREEN_STATE *target;
    uint32 primary, mission;
    char movie_name[16];
    FUNCTION_MARKER(0x8005C5D0, "SHELL.BIN");
    if (active == 0)
        return;
    if (scr_transition.dir == 2)
    {
        scr->leave = 1;
        if (scr->back_requested != 0)
        {
            shell_scrs.active = shell_find_scr("m_title");
            return;
        }
        sel = scr->sel;
        if (sel->idx == 4)
        {
            progress_new_campaign();
            shell_prepare_level(1);
            mission = player_progress.mission;
            /* preparation fixes mission at zero, so the name fits these sixteen bytes */
            snprintf(movie_name, sizeof(movie_name), "m_movie_b%d", (sint32)(mission + 1));
            target = shell_find_scr(movie_name);
            shell_scrs.active = target;
            movie_route.return_to_title = 0;
        }
        else if (sel->idx == 3 && shell_session.has_profile == 0)
        {
            shell_scrs.active = shell_find_scr("m_pname");
        }
        else
        {
            shell_scrs.active = sel->target;
        }
        return;
    }
    if (event == 10)
    {
        war_menu.choice = 4;
        war_show_confirmation(scr, 1, 1);
        return;
    }
    if (event == 11)
    {
        war_menu.confirming = 0;
        war_menu.choice = 4;
        war_show_confirmation(scr, 0, 1);
        return;
    }
    if (event == 12)
    {
        primary = war_menu.choice != 4;
        war_menu.choice = primary ? 4 : 5;
        war_show_confirmation(scr, 1, primary);
        return;
    }
    if (event == 13)
    {
        war_menu.choice = 4;
        war_show_confirmation(scr, 0, 1);
        shell_fade_out();
        return;
    }
    if (event == 7)
    {
        scr->back_requested = 1;
        shell_fade_out();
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
    }
    else if (event == 5 || event == 6)
    {
        shell_cycle_image(scr->sel, event != 6, NULL);
    }
}

uint32 war_input(SCREEN_STATE *scr)
{
    uint32 primary, secondary = 0, pressed;
    FUNCTION_MARKER(0x8005CDCC, "SHELL.BIN");
    if (!scr_transition.input_enabled)
        return 0;
    if (war_menu.confirming)
    {
        if (shell_consume_button(6) & 255)
        {
            shell_play_sample(7);
            return 11;
        }
        if (shell_consume_button(2) & 255 || shell_consume_button(14) & 255 || shell_consume_button(3) & 255 || shell_consume_button(15) & 255)
        {
            shell_play_sample(5);
            return 12;
        }
        if (!(shell_consume_button(22) & 255 || shell_consume_button(24) & 255 || shell_consume_button(30) & 255 || shell_consume_button(32) & 255))
            return 0;
        if (war_menu.choice == 5)
        {
            shell_play_sample(6);
            return 13;
        }
        shell_play_sample(7);
        return 11;
    }
    if (shell_consume_button(6) & 255)
    {
        shell_play_sample(7);
        return 7;
    }
    primary = shell_consume_button(22) & 255;
    pressed = primary;
    if (!pressed)
    {
        secondary = shell_consume_button(24) & 255;
        pressed = secondary;
    }
    if (!pressed)
        pressed = shell_consume_button(30) & 255;
    if (!pressed)
        pressed = shell_consume_button(32) & 255;
    if (pressed)
    {
        switch ((scr->sel->idx))
        {
            case 0:
                shell_play_sample(34);
                return 2;
            case 1:
                shell_play_sample(33);
                return 2;
            case 2:
                shell_play_sample(31);
                return 2;
            case 3:
                shell_play_sample(32);
                return 2;
        }
        if (primary || secondary)
        {
            if (shell_session.unsaved)
            {
                shell_play_sample(32);
                war_menu.confirming = 1;
                return 10;
            }
            shell_play_sample(6);
            return 2;
        }
        shell_play_sample(23);
        return 0;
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

sint32 war_create(void)
{
    SCREEN_STATE *scr;
    FUNCTION_MARKER(0x8005C120, "SHELL.BIN");
    shell_parse_script("global\\script\\mwar.sst");
    scr = shell_find_scr("m_war");
    shell_bind_scr(scr, shell_play_anim_sound);
    if (!shell_enable_scr(scr, 24))
        return -1;
    return 0;
}

NAME_ENTRY name_entry;

static void name_entry_select(SCREEN_STATE *scr)
{
    SHELL_IMAGE *sel_image;
    uint32 cursor;
    SHELL_GROUP *letters;
    SHELL_IMAGE *letter_image;
    SHELL_GROUP *grp;
    SHELL_IMAGE *glyph;
    sint32 character;
    FUNCTION_MARKER(0x80075F20, "SHELL.BIN");
    sel_image = scr->sel->image;
    if (sel_image->idx == 0x12)
    {
        cursor = name_entry.cursor;
        if ((sint32)cursor < 9 || name_entry.text[cursor] == 0)
        {
            cursor = (sint32)cursor > 0 ? cursor - 1 : 0;
            name_entry.cursor = cursor;
        }
        cursor = name_entry.cursor;
        name_entry.text[cursor] = 0;
        letters = shell_find_grp(scr, "m_letters_dummy");
        letter_image = shell_find_image(letters, name_entry.cursor);
        letter_image->tex = 0;
        return;
    }
    if (sel_image->idx == 0x1B)
    {
        if (name_entry.text[0] == 0)
            return;
        shell_session.has_profile = 1;
        for (uint32 i = 0; i < sizeof(name_entry.text); ++i)
        {
            player_progress.name[i] = name_entry.text[i];
            if (!name_entry.text[i])
                break;
        }
        shell_fade_out();
        return;
    }
    grp = scr->layers[0];
    cursor = name_entry.cursor;
    character = (sint16)sel_image->width;
    name_entry.text[cursor] = (uint8)character;
    glyph = grp->first_image;
    while (glyph != 0)
    {
        if ((sint16)glyph->height == 0x309 && (sint16)glyph->width == character)
        {
            letters = shell_find_grp(scr, "m_letters_dummy");
            letter_image = shell_find_image(letters, name_entry.cursor);
            letter_image->tex = glyph->tex;
            break;
        }
        glyph = glyph->next;
    }
    cursor = name_entry.cursor + 1;
    name_entry.cursor = cursor;
    if ((sint32)cursor >= 10)
        name_entry.cursor = 9;
}

void name_entry_draw(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80076330, "SHELL.BIN");
    shell_draw_scr(scr, 0);
}

uint32 name_entry_input(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80076354, "SHELL.BIN");
    if (scr_transition.input_enabled == 0)
        return 0;
    if ((shell_consume_button(7) & 255) != 0)
    {
        uint32 image_id = scr->sel->image->idx;
        shell_play_sample((image_id == 0x12 ? 17 : image_id == 0x1B ? 24 : 15));
        return 10;
    }
    if ((shell_consume_button(6) & 255) != 0)
    {
        shell_play_sample(6);
        return 11;
    }
    if ((shell_consume_button(0) & 255) != 0 || (shell_consume_button(16) & 255) != 0)
    {
        shell_play_sample(5);
        return 7;
    }
    if ((shell_consume_button(1) & 255) != 0 || (shell_consume_button(17) & 255) != 0)
    {
        shell_play_sample(5);
        return 8;
    }
    if ((shell_consume_button(2) & 255) != 0 || (shell_consume_button(14) & 255) != 0)
    {
        shell_play_sample(5);
        return 6;
    }
    if ((shell_consume_button(3) & 255) != 0 || (shell_consume_button(15) & 255) != 0)
    {
        shell_play_sample(5);
        return 5;
    }
    return 0;
}

void name_entry_event(SCREEN_STATE *scr, uint32 event)
{
    SHELL_GROUP *grp;
    SHELL_IMAGE *image;
    uint32 at_end;
    uint32 idx;
    FUNCTION_MARKER(0x80075160, "SHELL.BIN");
    if (scr_transition.complete == 0)
        return;
    if (scr_transition.dir == 2)
    {
        SCREEN_STATE *next;
        scr->leave = 1;
        if (name_entry.cancelled == 0)
        {
            shell_scrs.active = scr->sel->target;
            return;
        }
        if (shell_scrs.postmission.saving != 0)
        {
            next = shell_find_scr("m_postmis");
            shell_scrs.active = next;
            shell_scrs.postmission.saving = 0;
        }
        else
        {
            next = shell_find_scr("m_war");
            shell_scrs.active = next;
        }
        return;
    }
    if (event == 11)
    {
        name_entry.cancelled = 1;
        shell_fade_out();
        return;
    }
    if (event == 5)
    {
        grp = scr->sel;
        shell_cycle_image(grp, 1, NULL);
        return;
    }
    if (event == 6)
    {
        grp = scr->sel;
        shell_cycle_image(grp, 0, NULL);
        return;
    }
    if (event == 8)
    {
        at_end = scr->sel->image->next == 0;
        for (idx = 0; idx < 9; ++idx)
        {
            grp = scr->sel;
            shell_cycle_image(grp, 1, NULL);
        }
        if (at_end != 0)
            return;
        grp = scr->sel;
        image = grp->image;
        if ((sint32)image->idx < 9)
        {
            shell_cycle_image(grp, 1, NULL);
            return;
        }
        if (image->next == 0)
            shell_cycle_image(grp, 1, NULL);
        return;
    }
    if (event == 10)
    {
        name_entry_select(scr);
        return;
    }
    if (event != 7)
        return;
    grp = scr->sel;
    image = grp->image;
    if (image->next == 0)
    {
        for (idx = 0; idx < 9; ++idx)
        {
            grp = scr->sel;
            shell_cycle_image(grp, 0, NULL);
        }
        grp = scr->sel;
        shell_cycle_image(grp, 0, NULL);
        return;
    }
    if ((sint32)image->idx < 9)
        shell_cycle_image(grp, 0, NULL);
    for (idx = 0; idx < 9; ++idx)
    {
        grp = scr->sel;
        shell_cycle_image(grp, 0, NULL);
    }
}

sint32 name_entry_create(void)
{
    SCREEN_STATE *scr;
    FUNCTION_MARKER(0x80074D20, "SHELL.BIN");
    shell_parse_script("global\\script\\mpname.sst");
    scr = shell_find_scr("m_pname");
    shell_bind_scr(scr, shell_play_anim_sound);
    if (!shell_enable_scr(scr, 20))
        return -1;
    return 0;
}

void name_entry_begin(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80074F9C, "SHELL.BIN");
    shell_load_scr_res(scr, "data\\scr2\\mpname.rsc", 0);
    name_entry = (NAME_ENTRY){0};
}

void name_entry_clear_images(SCREEN_STATE *scr)
{
    SHELL_GROUP *letters;
    SHELL_IMAGE *image;
    FUNCTION_MARKER(0x80074FF0, "SHELL.BIN");
    letters = shell_find_grp(scr, "m_letters_dummy");
    image = letters->first_image;
    while (image != 0)
    {
        image->tex = 0;
        image = image->next;
    }
    shell_release_scr_res(scr);
}

void name_entry_release(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80075130, "SHELL.BIN");
    name_entry_clear_images(scr);
}
