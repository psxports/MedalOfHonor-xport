#include "shell_postmission.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_main.h"
#include "shell_archive.h"
#include "shell_audio.h"
#include "shell_callbacks.h"
#include "shell_input.h"
#include "shell_progress.h"
#include "shell_render.h"
#include "shell_screens.h"
#include "shell_session.h"
#include "shell_video.h"

static void postmission_set_prompt(SCREEN_STATE *scr, uint8 hidden, uint32 mode);

void postmission_enter(SCREEN_STATE *scr)
{
    uint32 stage;
    sint32 limit;
    FUNCTION_MARKER(0x8006AB0C, "SHELL.BIN");
    shell_load_scr_res(scr, "data\\scr2\\mpostmis.rsc", 0);
    scr->back_requested = 0;
    shell_scrs.postmission.saving = 0;
    stage = shell_session.stage;
    limit = missions[shell_session.mission].stage_count;
    ++stage;
    shell_scrs.postmission.final_stage = (sint32)stage >= limit;
    postmission_set_prompt(scr, 0, 0);
}

void postmission_leave(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x8006ABA4, "SHELL.BIN");
    shell_release_scr_res(scr);
}

void postmission_release(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x8006ABC8, "SHELL.BIN");
    postmission_leave(scr);
}

static void postmission_enable_grp(SCREEN_STATE *scr, SHELL_GROUP *group, uint8 enabled)
{
    uint32 disabled = enabled == 0;
    FUNCTION_MARKER(0x8006ABF8, "SHELL.BIN");

    group->disabled = disabled;
    group->hidden = disabled;
}

static void postmission_set_prompt(SCREEN_STATE *scr, uint8 hidden, uint32 mode)
{
    SHELL_GROUP *save_prompt, *continue_prompt, *exit_prompt, *sel;
    SHELL_IMAGE *image;
    uint32 id;
    FUNCTION_MARKER(0x8006AC0C, "SHELL.BIN");
    for (id = 3; id < 11; ++id)
    {
        image = shell_find_image(scr->layers[0], id);
        image->hidden = hidden;
        if (id == 3 || id == 7)
        {
            if (!shell_session.unsaved)
                image->hidden = 1;
        }
        else if (id == 4 || id == 8)
        {
            if (!mission_result.success || shell_scrs.postmission.final_stage)
                image->hidden = 1;
        }
        else if (id == 5 || id == 9)
        {
            if (mission_result.success && shell_scrs.postmission.saved)
                image->hidden = 1;
        }
    }
    for (id = 11; id < 14; ++id)
    {
        image = shell_find_image(scr->layers[0], id);
        image->hidden = hidden == 0;
    }
    save_prompt = shell_find_grp(scr, "m_postmis_save");
    postmission_enable_grp(scr, save_prompt, hidden == 0);
    if (!shell_session.unsaved)
        postmission_enable_grp(scr, save_prompt, 0);
    save_prompt = shell_find_grp(scr, "m_postmis_continue");
    postmission_enable_grp(scr, save_prompt, hidden == 0);
    if (!mission_result.success || shell_scrs.postmission.final_stage)
        postmission_enable_grp(scr, save_prompt, 0);
    save_prompt = shell_find_grp(scr, "m_postmis_replay");
    postmission_enable_grp(scr, save_prompt, hidden == 0);
    if (mission_result.success && shell_scrs.postmission.saved)
        postmission_enable_grp(scr, save_prompt, 0);
    postmission_enable_grp(scr, shell_find_grp(scr, "m_postmis_warroom"), hidden == 0);
    continue_prompt = shell_find_grp(scr, "m_postmis_contyesno");
    exit_prompt = shell_find_grp(scr, "m_postmis_exityesno");
    if (mode == 0)
    {
        postmission_enable_grp(scr, continue_prompt, 0);
        postmission_enable_grp(scr, exit_prompt, 0);
        id = scr->sel->idx;
        if (id == 4 || id == 5)
        {
            scr->sel = shell_find_grp(scr, id == 4 ? "m_postmis_continue" : "m_postmis_warroom");
        }
        else
        {
            save_prompt = scr->last_grp;
            while (save_prompt)
            {
                if (!save_prompt->disabled)
                    scr->sel = save_prompt;
                save_prompt = save_prompt->prev;
            }
        }
        return;
    }
    if (mode == 2)
    {
        postmission_enable_grp(scr, continue_prompt, 1);
        postmission_enable_grp(scr, exit_prompt, 0);
        scr->sel = continue_prompt;
        return;
    }
    postmission_enable_grp(scr, continue_prompt, 0);
    postmission_enable_grp(scr, exit_prompt, 1);
    scr->sel = exit_prompt;
    image = shell_find_image(exit_prompt, 1);
    sel = scr->sel;
    sel->image = image;
}

void postmission_draw(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x8006C018, "SHELL.BIN");
    shell_draw_scr(scr, 0);
}

static SCREEN_STATE *postmis_find_brief_movie(uint32 number)
{
    char name[24];
    snprintf(name, sizeof(name), "m_movie_b%d", (sint32)number);
    return shell_find_scr(name);
}

void postmission_event(SCREEN_STATE *scr, uint32 event)
{
    SHELL_GROUP *selection;
    SCREEN_STATE *target;
    uint32 profile;
    FUNCTION_MARKER(0x8006B664, "SHELL.BIN");
    if (!scr_transition.complete)
        return;
    if (scr_transition.dir == 2)
    {
        scr->leave = 1;
        if (shell_scrs.postmission.action == 6)
        {
            if (mission_result.success)
                progress_apply_result(0);
            if (!shell_session.stage)
            {
                target = postmis_find_brief_movie(shell_session.mission + 1);
                shell_scrs.active = target;
                movie_route.return_to_title = 0;
            }
            else
            {
                target = shell_find_scr("m_brief");
                shell_scrs.active = target;
            }
            shell_prepare_level(1);
            return;
        }
        if (shell_scrs.postmission.action == 2)
        {
            profile = shell_session.has_profile;
            shell_scrs.postmission.saving = 1;
            if (!profile)
                target = shell_find_scr("m_pname");
            else
            {
                target = scr->sel->target;
            }
            shell_scrs.active = target;
            return;
        }
        if (shell_scrs.postmission.action == 9)
        {
            if (!shell_scrs.postmission.saved && mission_result.success)
                progress_apply_result(1);
            target = shell_find_scr("m_title");
            shell_scrs.active = target;
            return;
        }
        if (shell_scrs.postmission.action == 12)
        {
            if (!shell_scrs.postmission.saved)
                progress_apply_result(1);
            shell_prepare_level(1);
            target = shell_find_scr("m_brief");
            shell_scrs.active = target;
        }
        return;
    }
    if (event == 2 || event == 6 || event == 9 || event == 12)
    {
        shell_scrs.postmission.action = event;
        shell_fade_out();
        return;
    }
    if (event == 3)
        shell_move_selection(scr, 0);
    if (event == 4)
        shell_move_selection(scr, 1);
    if (event == 5)
        postmission_set_prompt(scr, 1, 2);
    if (event == 7)
        postmission_set_prompt(scr, 1, 1);
    if (event == 8)
        postmission_set_prompt(scr, 0, 0);
    if (event == 10 || event == 11)
    {
        selection = scr->sel;
        if (selection)
            shell_cycle_image(selection, event != 11, NULL);
    }
}

uint32 postmission_input(SCREEN_STATE *scr)
{
    SHELL_GROUP *selection;
    uint32 id;
    FUNCTION_MARKER(0x8006C03C, "SHELL.BIN");
    if (!scr_transition.input_enabled)
        return 0;
    if (shell_consume_button(12) || shell_consume_button(7))
    {
        selection = scr->sel;
        id = selection->idx;
        if (id == 0)
        {
            shell_play_sample(6);
            return 2;
        }
        if (id == 1)
        {
            shell_play_sample(6);
            return 12;
        }
        if (id == 2)
        {
            shell_play_sample(6);
            return 6;
        }
        if (id == 3)
        {
            shell_play_sample(6);
            return shell_session.unsaved ? 7 : 9;
        }
        if (!selection->image->idx)
        {
            shell_play_sample(6);
            return id == 4 ? 12 : 9;
        }
        shell_play_sample(7);
        return 8;
    }
    if (shell_consume_button(6))
    {
        if (scr->sel->idx == 4 || scr->sel->idx == 5)
        {
            shell_play_sample(7);
            return 8;
        }
    }
    if (shell_consume_button(2) || shell_consume_button(14) || shell_consume_button(0) || shell_consume_button(16))
    {
        shell_play_sample(5);
        return scr->sel->idx - 4 < 2 ? 11 : 3;
    }
    if (shell_consume_button(3) || shell_consume_button(15) || shell_consume_button(1) || shell_consume_button(17))
    {
        shell_play_sample(5);
        return scr->sel->idx - 4 < 2 ? 10 : 4;
    }
    return 0;
}

sint32 postmission_create(void)
{
    SCREEN_STATE *scr;
    FUNCTION_MARKER(0x8006A888, "SHELL.BIN");
    shell_parse_script("global\\script\\mpostmis.sst");
    scr = shell_find_scr("m_postmis");
    shell_bind_scr(scr, shell_play_anim_sound);
    if (!shell_enable_scr(scr, 24))
        return -1;
    shell_scrs.postmission.saving = 0;
    return 0;
}

static void postmission_show_awards(SCREEN_STATE *scr);
static void postmission_show_failure(SCREEN_STATE *scr);
static void postmission_show_cheat(SCREEN_STATE *scr);
static void postmission_show_hit_grp(SCREEN_STATE *scr);
static void postmission_show_stage(SCREEN_STATE *scr);
static void postmission_show_favorite_weapon(SCREEN_STATE *scr);
static void postmission_format_stats(SCREEN_STATE *scr);
static void postmission_init_stat_packets(SCREEN_STATE *scr);
static void postmission_layout_stat_frame(SCREEN_STATE *scr, uint32 frame);
static void postmission_layout_digits(SCREEN_STATE *scr, uint32 row, uint32 frame, uint32 x, uint32 y);
static void postmission_submit_stat_packets(SCREEN_STATE *scr);
static void postmission_show_rating(SCREEN_STATE *scr);

void postmission_evaluation_enter(SCREEN_STATE *scr)
{
    SHELL_IMAGE *image;
    uint32 player;
    FUNCTION_MARKER(0x80072FBC, "SHELL.BIN");
    SCREEN_STATE *state = scr;
    state->statistics = shell_allocate_statistics(15);
    if (!state->statistics)
        abort();
    shell_load_scr_res(scr, "data\\scr2\\mpmeval.rsc", 0);
    state->back_requested = 0;
    if (shell_session.mode != 3)
    {
        player = mission_result.success;
        shell_scrs.postmission.saved = 0;
        if (player)
            shell_session.unsaved = 1;
    }
    postmission_format_stats(scr);
    postmission_init_stat_packets(scr);
    postmission_show_favorite_weapon(scr);
    postmission_show_stage(scr);
    postmission_show_hit_grp(scr);
    postmission_show_rating(scr);
    postmission_show_cheat(scr);
    postmission_show_failure(scr);
    postmission_show_awards(scr);
    /* calculate the award display before committing the new progress */
    progress_autosave();
    image = shell_find_image(scr->layers[0], 3);
    image->x = (uint16)((((uint32)strlen(state->statistics->text[4])) << 3) + 0xA7);
}

void postmission_evaluation_leave(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x800730F4, "SHELL.BIN");
    SCREEN_STATE *state = scr;
    shell_release_scr_res(scr);
    if (state->statistics)
    {
        shell_release_statistics(state->statistics);
        state->statistics = NULL;
    }
}

void postmission_evaluation_release(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80073138, "SHELL.BIN");
    postmission_evaluation_leave(scr);
}

static void postmission_show_awards(SCREEN_STATE *scr)
{
    SHELL_IMAGE *image;
    uint32 player, flags = 0;
    FUNCTION_MARKER(0x80073168, "SHELL.BIN");
    player = mission_result.success;
    movie_route.medals = 0;
    if (player)
    {
        flags = progress_new_awards(0);
        if ((flags & 0x900) == 0x900)
            movie_route.medals = 3;
        else if (flags & 0x100)
            movie_route.medals = 2;
        else if (flags & 0x800)
            movie_route.medals = 1;
    }
    image = shell_find_image(scr->layers[0], 4);
    image->hidden = flags == 0;
}

static void postmission_show_failure(SCREEN_STATE *scr)
{
    uint8 hidden;
    SHELL_IMAGE *failure_image, *paired_image;
    FUNCTION_MARKER(0x80073264, "SHELL.BIN");
    hidden = mission_result.success != 0;
    failure_image = shell_find_image(scr->layers[0], 6);
    paired_image = shell_find_image(scr->layers[0], 7);
    failure_image->hidden = hidden;
    paired_image->hidden = hidden;
}

static void postmission_show_cheat(SCREEN_STATE *scr)
{
    SHELL_IMAGE *image;
    uint32 earned, flags;
    uint8 enabled;
    FUNCTION_MARKER(0x8007336C, "SHELL.BIN");
    earned = progress_earned_cheat(0);
    image = shell_find_image(scr->layers[0], 5);
    enabled = earned;
    if (!enabled)
    {
        flags = progress_new_awards(0);
        if (flags & 0x800 && !(player_progress.unlocked_cheats & 0x80))
            enabled = 1;
    }
    image->hidden = enabled == 0;
}

static void postmission_show_hit_grp(SCREEN_STATE *scr)
{
    uint32 counts[5];
    uint32 special_count;
    uint32 maximum = 0;
    uint32 best = 0;
    uint32 idx;
    SHELL_GROUP *hit_group;
    uint32 remainder = 0;
    uint32 first_image = 13;
    FUNCTION_MARKER(0x80073690, "SHELL.BIN");
    counts[0] = mission_stats.hit_grps[0];
    special_count = mission_stats.part_hits[7];
    counts[3] = mission_stats.hit_grps[3];
    counts[4] = mission_stats.hit_grps[2];
    counts[1] = mission_stats.hit_grps[1] - special_count;
    counts[2] = special_count;
    for (idx = 0; idx < 5; ++idx)
    {
        if (counts[idx] >= maximum)
        {
            maximum = counts[idx];
            best = idx;
        }
    }
    hit_group = shell_find_grp(scr, "m_pmeval_gun_pmeval");
    if (maximum == 0)
    {
        hit_group->hidden = 1;
        return;
    }
    /* the existing RNG boundary returns a value in 0..32767 */
    switch (best)
    {
        case 0:
            remainder = random_next() % 5;
            first_image = 13;
            break;
        case 1:
            remainder = random_next() % 4;
            first_image = 5;
            break;
        case 2:
            remainder = random_next() % 4;
            first_image = 9;
            break;
        case 3:
            remainder = random_next() % 3;
            first_image = 2;
            break;
        case 4:
            remainder = random_next() % 2;
            first_image = 0;
            break;
    }
    hit_group->hidden = 0;
    hit_group->image = shell_find_image(hit_group, remainder + first_image);
}

static void postmission_show_stage(SCREEN_STATE *scr)
{
    uint32 mission;
    uint32 stage;
    SHELL_GROUP *mission_group;
    SHELL_IMAGE *image;
    FUNCTION_MARKER(0x800739A4, "SHELL.BIN");
    mission = shell_session.mission + 1;
    stage = shell_session.stage + 1;
    mission_group = shell_find_grp(scr, "m_pmeval_mission");
    image = mission_group->first_image;
    while (image != 0)
    {
        uint8 hidden = 1;
        if ((uint32)(sint16)image->width == mission)
        {
            if ((uint32)(sint16)image->height == stage)
                hidden = 0;
        }
        image->hidden = hidden;
        image = image->next;
    }
}

static void postmission_show_favorite_weapon(SCREEN_STATE *scr)
{
    uint16 maximum = 0;
    uint32 best = 0;
    uint32 idx;
    SHELL_GROUP *weapon_group;
    FUNCTION_MARKER(0x80073B1C, "SHELL.BIN");
    for (idx = 0; idx < 14; ++idx)
    {
        /* the final sample overlaps the high half of the first mission record */
        sint32 greater = (sint16)maximum < (sint16)(idx < 13 ? (sint16)mission_result.weapons[idx].count : (sint16)(missions[0].record >> 16));
        uint16 raw_count = idx < 13 ? mission_result.weapons[idx].count : (uint16)(missions[0].record >> 16);
        if (greater)
        {
            maximum = raw_count;
            best = idx;
        }
    }
    weapon_group = shell_find_grp(scr, "m_pmeval_fav_weapon");
    if ((sint32)((uint32)maximum << 16) <= 0)
    {
        weapon_group->hidden = 1;
        return;
    }
    weapon_group->hidden = 0;
    weapon_group->image = shell_find_image(weapon_group, best);
}

static void postmission_format_number(SCREEN_STATE *scr, uint32 stat, uint32 row)
{
    FUNCTION_MARKER(0x80073CEC, "SHELL.BIN");
    shell_write_stat(scr->statistics, row, stat);
}

static void postmission_format_stats(SCREEN_STATE *scr)
{
    uint32 numerator;
    uint32 denominator;
    uint32 quotient;
    sint32 percentage = 0;
    FUNCTION_MARKER(0x80073D40, "SHELL.BIN");
    postmission_format_number(scr, mission_result.completed, 0);
    postmission_format_number(scr, mission_result.objectives, 1);
    postmission_format_number(scr, mission_stats.shots, 2);
    postmission_format_number(scr, mission_stats.hits, 3);
    if (mission_stats.shots != 0)
    {
        numerator = shell_stat_float_bits(mission_stats.hits);
        denominator = shell_stat_float_bits(mission_stats.shots);
        quotient = psx_float_bits(__divsf3(psx_float_value(numerator), psx_float_value(denominator)));
        percentage = __fixsfsi(psx_float_value(__mulsf3PSX(quotient, 0x42C80000)));
    }
    if (percentage > 100)
        percentage = 100;
    postmission_format_number(scr, percentage, 4);
    postmission_format_number(scr, mission_stats.hits_taken, 5);
    postmission_format_number(scr, mission_stats.objects_destroyed, 6);
    postmission_format_number(scr, mission_stats.score, 7);
    postmission_format_number(scr, mission_stats.hit_grps[0], 8);
    postmission_format_number(scr, mission_stats.hit_grps[1] - mission_stats.part_hits[7], 9);
    postmission_format_number(scr, mission_stats.part_hits[7], 10);
    postmission_format_number(scr, mission_stats.part_hits[9] + mission_stats.part_hits[11] + mission_stats.part_hits[13] + mission_stats.part_hits[15], 11);
    postmission_format_number(scr, mission_stats.part_hits[8] + mission_stats.part_hits[10] + mission_stats.part_hits[12] + mission_stats.part_hits[14], 12);
    postmission_format_number(scr, mission_stats.part_hits[5] + mission_stats.part_hits[1], 13);
    postmission_format_number(scr, mission_stats.part_hits[4] + mission_stats.part_hits[0], 14);
}

static void postmission_init_stat_packets(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x800740C0, "SHELL.BIN");
    shell_init_stat_grid(scr->statistics);
    postmission_layout_stat_frame(scr, 0);
    postmission_layout_stat_frame(scr, 1);
}

static void postmission_layout_stat_frame(SCREEN_STATE *scr, uint32 frame)
{
    static const struct
    {
        uint32 x, y;
    } positions[15] = {
        {285, 61 },
        {371, 61 },
        {288, 71 },
        {224, 81 },
        {167, 91 },
        {280, 110},
        {347, 121},
        {319, 132},
        {125, 159},
        {134, 169},
        {134, 178},
        {165, 188},
        {175, 198},
        {333, 187},
        {344, 198},
    };

    FUNCTION_MARKER(0x800741A4, "SHELL.BIN");
    for (uint32 row = 0; row < 15; ++row)
    {
        postmission_layout_digits(scr, row, frame, positions[row].x, positions[row].y);
    }
}

static void postmission_layout_digits(SCREEN_STATE *scr, uint32 row, uint32 frame, uint32 x, uint32 y)
{
    FUNCTION_MARKER(0x80074260, "SHELL.BIN");
    shell_layout_stat_row(scr, "m_pmeval_dummy_numbers", row, frame, x, y);
}

void postmission_evaluation_event(SCREEN_STATE *scr, uint32 event)
{
    FUNCTION_MARKER(0x8007452C, "SHELL.BIN");
    if (scr_transition.complete == 0)
        return;
    if (scr_transition.dir == 2)
    {
        SCREEN_STATE *next;
        scr->leave = 1;
        if (scr->back_requested != 0 || shell_session.mode == 3)
        {
            next = shell_find_scr("m_title");
            shell_scrs.active = next;
            return;
        }
        if (movie_route.medals == 0)
        {
            shell_scrs.active = scr->sel->target;
            return;
        }
        if (movie_route.medals == 2)
            next = shell_find_scr("m_movie_mov_medal");
        else
            next = shell_find_scr("m_movie_moh_medal");
        shell_scrs.active = next;
        movie_route.from_gallery = 0;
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
    else if (event == 4)
        shell_move_selection(scr, 1);
}

void postmission_evaluation_draw(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80074A98, "SHELL.BIN");
    postmission_submit_stat_packets(scr);
    shell_draw_scr(scr, 0);
}

static void postmission_submit_stat_packets(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80074ACC, "SHELL.BIN");
    shell_submit_stat_grid(scr->statistics);
}

uint32 postmission_evaluation_input(SCREEN_STATE *scr)
{
    sint32 sample = 6;
    FUNCTION_MARKER(0x80074BD0, "SHELL.BIN");
    if (scr_transition.input_enabled == 0)
        return 0;
    if ((shell_consume_button(12) & 255) == 0)
    {
        if ((shell_consume_button(7) & 255) == 0)
        {
            if ((shell_consume_button(6) & 255) == 0)
                return 0;
            sample = 7;
        }
    }
    shell_play_sample(sample);
    return 2;
}

static void postmission_show_rating(SCREEN_STATE *scr)
{
    static const uint32 thresholds[32] = {21, 49, 40, 9999, 5, 9, 35, 17, 29, 24, 37, 25, 68, 64, 51, 9999, 49, 40, 46, 43, 49, 32, 30, 51, 45, 53, 26, 26, 45, 53, 26, 26};
    uint32 offset, score;
    SHELL_GROUP *rating_group;
    uint32 rating = 0, bits;
    uint64 widened;
    FUNCTION_MARKER(0x8007344C, "SHELL.BIN");
    if (mission_result.success)
    {
        offset = (shell_session.stage << 2) + (shell_session.mission << 4);
        score = mission_stats.score;
        /* fail fast if the wrapped index leaves the copied table */
        if (offset > 124)
            abort();
        if (score >= thresholds[offset >> 2])
        {
            rating = 1;
            bits = psx_float_bits(__floatsisf((sint32)mission_result.health));
            bits = __mulsf3PSX(bits, 0x34000000);
            widened = psx_double_bits(__extendsfdf2(psx_float_value(bits)));
            if ((sint32)((uint32)__gtdf2PSX(widened, 0x3FE8000000000000ull)) > 0)
                rating = 2;
        }
    }
    rating_group = shell_find_grp(scr, "m_pmeval_overall");
    rating_group->image = shell_find_image(rating_group, rating);
    shell_scrs.rating = (uint16)rating;
}

sint32 postmission_evaluation_create(void)
{
    SCREEN_STATE *scr;
    FUNCTION_MARKER(0x80072D38, "SHELL.BIN");
    shell_parse_script("global\\script\\mpmeval.sst");
    scr = shell_find_scr("m_pmeval");
    shell_bind_scr(scr, shell_play_anim_sound);
    shell_res.arena_used += 28;
    if ((sint32)shell_res.arena_used >= (sint32)shell_res.arena_capacity)
        return -1;
    shell_enable_scr(scr, 0);
    return 0;
}

static void evaluation_select_gun_image(SCREEN_STATE *scr);
static void evaluation_show_weapon(SCREEN_STATE *scr);
static void evaluation_format_stats(SCREEN_STATE *scr);
static void evaluation_init_stat_packets(SCREEN_STATE *scr);
static void evaluation_layout_stat_frame(SCREEN_STATE *scr, uint32 frame);
static void evaluation_layout_digits(SCREEN_STATE *scr, uint32 row, uint32 frame, uint32 x, uint32 y);
static void evaluation_submit_stat_packets(SCREEN_STATE *scr);

void evaluation_enter(SCREEN_STATE *scr)
{
    SHELL_IMAGE *image;
    FUNCTION_MARKER(0x80070BDC, "SHELL.BIN");
    SCREEN_STATE *state = scr;
    state->statistics = shell_allocate_statistics(13);
    if (!state->statistics)
        abort();
    shell_load_scr_res(scr, "data\\scr2\\meval.rsc", 0);
    state->back_requested = 0;
    evaluation_format_stats(scr);
    evaluation_init_stat_packets(scr);
    evaluation_show_weapon(scr);
    evaluation_select_gun_image(scr);
    image = shell_find_image(scr->layers[0], 3);
    image->x = (uint16)((((uint32)strlen(state->statistics->text[2])) << 3) + 0xA7);
}

void evaluation_leave(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80070CBC, "SHELL.BIN");
    SCREEN_STATE *state = scr;
    shell_release_scr_res(scr);
    if (state->statistics)
    {
        shell_release_statistics(state->statistics);
        state->statistics = NULL;
    }
}

void evaluation_release(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80070D00, "SHELL.BIN");
    evaluation_leave(scr);
}

static void evaluation_select_gun_image(SCREEN_STATE *scr)
{
    uint32 counts[5], idx, maximum = 0, best = 0;
    SHELL_GROUP *item;
    sint32 id;
    FUNCTION_MARKER(0x80070D30, "SHELL.BIN");
    counts[0] = player_progress.evaluation_totals[3];
    counts[1] = player_progress.evaluation_totals[4];
    counts[2] = player_progress.evaluation_totals[5];
    counts[4] = player_progress.evaluation_totals[7] + player_progress.evaluation_totals[9];
    counts[3] = player_progress.evaluation_totals[6] + player_progress.evaluation_totals[8];
    for (idx = 0; idx < 5; ++idx)
    {
        if (counts[idx] >= maximum)
        {
            maximum = counts[idx];
            best = idx;
        }
    }
    item = shell_find_grp(scr, "m_eval_gun_eval");
    if (!maximum)
    {
        item->hidden = 1;
        return;
    }
    if (!player_progress.refresh_evaluation)
    {
        item = shell_find_grp(scr, "m_eval_gun_eval");
        item->hidden = 0;
        item->image = shell_find_image(item, ((sint32)player_progress.evaluation_image));
        return;
    }
    player_progress.refresh_evaluation = 0;
    switch (best)
    {
        case 0:
            id = (sint32)random_next() % 5 + 13;
            break;
        case 1:
            id = (sint32)random_next() % 4 + 5;
            break;
        case 2:
            id = (sint32)random_next() % 4 + 9;
            break;
        case 3:
            id = (sint32)random_next() % 3 + 2;
            break;
        case 4:
            id = (sint32)random_next() % 2;
            break;
        default:
            id = 13;
            break;
    }
    player_progress.evaluation_image = id;
    item->hidden = 0;
    item->image = shell_find_image(item, id);
}

void evaluation_event(SCREEN_STATE *scr, uint32 event)
{
    SCREEN_STATE *sel;
    FUNCTION_MARKER(0x80071B00, "SHELL.BIN");
    if (!scr_transition.complete)
        return;
    if (scr_transition.dir == 2)
    {
        scr->leave = 1;
        if (scr->back_requested)
        {
            sel = shell_find_scr("m_title");
        }
        else
        {
            sel = scr->sel->target;
        }
        shell_scrs.active = sel;
        return;
    }
    if (event == 2 || event == 7)
    {
        if (event == 7)
            scr->back_requested = 1;
        shell_fade_out();
        return;
    }
    if (event == 3)
        shell_move_selection(scr, 0);
    if (event == 4)
        shell_move_selection(scr, 1);
}

void evaluation_draw(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80071DB0, "SHELL.BIN");
    evaluation_submit_stat_packets(scr);
    shell_draw_scr(scr, 0);
}

static void evaluation_show_weapon(SCREEN_STATE *scr)
{
    SHELL_GROUP *weapon_grp;
    uint32 maximum = 0, best = 0, idx, weapon_total;
    FUNCTION_MARKER(0x800711B0, "SHELL.BIN");
    for (idx = 0; idx < 13; ++idx)
    {
        weapon_total = player_progress.weapon_totals[idx];
        if (weapon_total >= maximum)
        {
            maximum = weapon_total;
            best = idx;
        }
    }
    weapon_grp = shell_find_grp(scr, "m_eval_fav_weapon");
    if (!maximum)
    {
        weapon_grp->hidden = 1;
    }
    else
    {
        weapon_grp->hidden = 0;
        weapon_grp->image = shell_find_image(weapon_grp, best);
    }
}

static void evaluation_format_number(SCREEN_STATE *scr, uint32 value, uint32 row)
{
    FUNCTION_MARKER(0x80071374, "SHELL.BIN");
    shell_write_stat(scr->statistics, row, value);
}

static void evaluation_format_stats(SCREEN_STATE *scr)
{
    static const uint8 disp_order[10] = {0, 1, 2, 3, 4, 5, 6, 8, 7, 9};
    uint32 numerator, denominator, quotient, product, idx;
    sint32 percent;
    FUNCTION_MARKER(0x800713C8, "SHELL.BIN");
    evaluation_format_number(scr, player_progress.shots, 0);
    evaluation_format_number(scr, player_progress.hits, 1);
    if (!player_progress.shots)
    {
        percent = 0;
    }
    else
    {
        numerator = shell_stat_float_bits(player_progress.hits);
        denominator = shell_stat_float_bits(player_progress.shots);
        quotient = psx_float_bits(__divsf3(psx_float_value(numerator), psx_float_value(denominator)));
        product = __mulsf3PSX(quotient, 0x42C80000);
        percent = __fixsfsi(psx_float_value(product));
    }
    if (percent > 100)
        percent = 100;
    if (percent < 0)
        percent = 0;
    evaluation_format_number(scr, percent, 2);
    for (idx = 0; idx < 10; ++idx)
    {
        evaluation_format_number(scr, player_progress.evaluation_totals[disp_order[idx]], 3 + idx);
    }
}

static void evaluation_init_stat_packets(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80071694, "SHELL.BIN");
    shell_init_stat_grid(scr->statistics);
    evaluation_layout_stat_frame(scr, 0);
    evaluation_layout_stat_frame(scr, 1);
}

static void evaluation_layout_stat_frame(SCREEN_STATE *scr, uint32 frame)
{
    static const struct
    {
        uint32 x, y;
    } positions[13] = {
        {288, 71 },
        {224, 81 },
        {167, 91 },
        {280, 110},
        {347, 121},
        {319, 132},
        {125, 159},
        {134, 169},
        {134, 178},
        {165, 188},
        {175, 198},
        {333, 187},
        {344, 198},
    };

    FUNCTION_MARKER(0x80071778, "SHELL.BIN");
    for (uint32 row = 0; row < 13; ++row)
    {
        evaluation_layout_digits(scr, row, frame, positions[row].x, positions[row].y);
    }
}

static void evaluation_layout_digits(SCREEN_STATE *scr, uint32 row, uint32 frame, uint32 x, uint32 y)
{
    FUNCTION_MARKER(0x80071834, "SHELL.BIN");
    shell_layout_stat_row(scr, "m_eval_dummy_numbers", row, frame, x, y);
}

uint32 evaluation_input(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80071EE8, "SHELL.BIN");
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
        return 2;
    }
    return 0;
}

static void evaluation_submit_stat_packets(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80071DE4, "SHELL.BIN");
    shell_submit_stat_grid(scr->statistics);
}

uint32 shell_stat_float_bits(uint32 value)
{
    if ((sint32)value >= 0)
        return psx_float_bits(__floatsisf((sint32)value));
    uint32 half = value >> 1 | value & 1;
    uint32 bits = psx_float_bits(__floatsisf((sint32)half));
    return psx_float_bits(psx_float_value(bits) + psx_float_value(bits));
}

void shell_write_stat(SHELL_STATISTICS *stats, uint32 row, uint32 value)
{
    if (row >= stats->rows)
        abort();
    /* both screens have six glyphs and no minus sign */
    if (value > 999999)
        value = 999999;
    int len = snprintf(stats->text[row], sizeof(stats->text[row]), "%u", value);
    if (len < 1 || len > 6)
        abort();
}

void shell_init_stat_grid(SHELL_STATISTICS *stats)
{
    for (uint32 frame = 0; frame < 2; ++frame)
    {
        for (uint32 row = 0; row < stats->rows; ++row)
        {
            for (uint32 column = 0; column < 6; ++column)
            {
                POLY_FT4 *poly = &stats->digits[row][frame][column];
                setPolyFT4(poly);
                setSemiTrans(poly, 0);
            }
        }
    }
}

void shell_layout_stat_row(SCREEN_STATE *scr, const char *grp, uint32 row, uint32 frame, uint32 x, uint32 y)
{
    SHELL_STATISTICS *stats = scr->statistics;
    if (row >= stats->rows || frame >= 2)
        abort();
    SHELL_GROUP *digits = shell_find_grp(scr, grp);
    for (uint32 column = 0; column < 6 && stats->text[row][column]; ++column)
    {
        uint32 glyph = stats->text[row][column] - '0';
        if (glyph >= 10)
            abort();
        SHELL_IMAGE *image = shell_find_image(digits, glyph);
        if (!image || !image->tex || !image->tex->first)
            abort();
        const SHELL_TEXTURE *tex = image->tex->first;
        POLY_FT4 *poly = &stats->digits[row][frame][column];
        for (uint32 vertex = 0; vertex < 4; ++vertex)
        {
            poly->p[vertex].uv.u = tex->uv[vertex * 2];
            poly->p[vertex].uv.v = tex->uv[vertex * 2 + 1];
        }
        poly->p[1].attr = tex->page;
        poly->p[0].attr = tex->clut;
        uint32 right = x + (uint16)tex->width - 1;
        uint32 bottom = y + (uint16)tex->height - 1;
        setXY4(poly, x, y, right, y, x, bottom, right, bottom);
        uint32 color = image->color.start;
        setRGB0(poly, (uint8)color, (uint8)(color >> 8), (uint8)(color >> 16));
        x += tex->width;
    }
}

void shell_submit_stat_grid(SHELL_STATISTICS *stats)
{
    uint32 frame = shell_disp.page;
    if (frame >= 2)
        abort();
    uint32 *ot_bucket = &shell_disp.current->primary_ot[1020];
    for (uint32 row = 0; row < stats->rows; ++row)
    {
        for (uint32 column = 0; column < 6 && stats->text[row][column]; ++column)
        {
            AddPrim(ot_bucket, &stats->digits[row][frame][column]);
        }
    }
}

sint32 evaluation_create(void)
{
    SCREEN_STATE *scr;
    FUNCTION_MARKER(0x80070960, "SHELL.BIN");
    shell_parse_script("global\\script\\meval.sst");
    scr = shell_find_scr("m_eval");
    shell_bind_scr(scr, shell_play_anim_sound);
    if (!shell_enable_scr(scr, 28))
        return -1;
    return 0;
}
