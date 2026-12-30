#include "shell_session.h"
#include "lan.h"
#include "online.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "psx_gpu.h"

#include "assets.h"
#include "callbacks.h"
#include "game_main.h"
#include "hd.h"
#include "maps.h"
#include "render.h"
#include "shell_archive.h"
#include "shell_audio.h"
#include "shell_calibration.h"
#include "shell_callbacks.h"
#include "shell_gallery.h"
#include "shell_input.h"
#include "shell_loading.h"
#include "shell_mission.h"
#include "shell_models.h"
#include "shell_options.h"
#include "shell_play.h"
#include "shell_postmission.h"
#include "shell_progress.h"
#include "shell_render.h"
#include "shell_screens.h"
#include "shell_secret.h"
#include "shell_title.h"
#include "shell_video.h"

SHELL_SESSION shell_session;
LOADING_COLORS loading_colors;
SCREEN_TRANSITION scr_transition;
MULTIPLAYER_SETTINGS multiplayer_settings;
DEVELOPER_MENU developer_menu;
const MENU_SETTINGS audio_options = {
    {&game_settings.effects_volume, &game_settings.music_volume, &game_settings.sound_mode, &game_settings.dialogue}
};
const MENU_SETTINGS video_options = {
    {&game_settings.shake, &game_settings.flash, &game_settings.camera}
};
const MENU_SETTINGS multiplayer_options = {
    {&multiplayer_settings.game_type, &multiplayer_settings.weapons, &multiplayer_settings.map}
};

static uint32 shell_release_arena(void)
{
    FUNCTION_MARKER(0x80045234, "SHELL.BIN");
    shell_res.arena_used = 0;
    shell_res.image_count = 0;
    if (!shell_res.image_packets)
        shell_res.allocation_error = -2;
    gpu_packet_free(shell_res.image_packets);
    shell_res.image_packets = NULL;
    return 0;
}

#ifdef _DEBUG
static void shell_log_setting(const char *label, sint32 value)
{
    printf("\n%s: %d", label, value);
    fflush(stdout);
}
#endif

static void shell_shutdown(void)
{
#ifdef _DEBUG
    static const struct
    {
        const char *label;
        const uint8 *setting;
    } calibration[] = {
        {"player_1_dual_shock",          &pad_calibration[0].enabled              },
        {"player_1_pad_1_center_x",      &pad_calibration[0].sticks[0].points[0].x},
        {"player_1_pad_1_center_y",      &pad_calibration[0].sticks[0].points[0].y},
        {"player_1_pad_1_upper_left_x",  &pad_calibration[0].sticks[0].points[1].x},
        {"player_1_pad_1_upper_left_y",  &pad_calibration[0].sticks[0].points[1].y},
        {"player_1_pad_1_lower_right_x", &pad_calibration[0].sticks[0].points[3].x},
        {"player_1_pad_1_lower_right_y", &pad_calibration[0].sticks[0].points[3].y},
        {"player_1_pad_2_center_x",      &pad_calibration[0].sticks[1].points[0].x},
        {"player_1_pad_2_center_y",      &pad_calibration[0].sticks[1].points[0].y},
        {"player_1_pad_2_upper_left_x",  &pad_calibration[0].sticks[1].points[1].x},
        {"player_1_pad_2_upper_left_y",  &pad_calibration[0].sticks[1].points[1].y},
        {"player_1_pad_2_lower_right_x", &pad_calibration[0].sticks[1].points[3].x},
        {"player_1_pad_2_lower_right_y", &pad_calibration[0].sticks[1].points[3].y},
        {"player_2_dual_shock",          &pad_calibration[1].enabled              },
        {"player_2_pad_1_center_x",      &pad_calibration[1].sticks[0].points[0].x},
        {"player_2_pad_1_center_y",      &pad_calibration[1].sticks[0].points[0].y},
        {"player_2_pad_1_upper_left_x",  &pad_calibration[1].sticks[0].points[1].x},
        {"player_2_pad_1_upper_left_y",  &pad_calibration[1].sticks[0].points[1].y},
        {"player_2_pad_1_lower_right_x", &pad_calibration[1].sticks[0].points[3].x},
        {"player_2_pad_1_lower_right_y", &pad_calibration[1].sticks[0].points[3].y},
        {"player_2_pad_2_center_x",      &pad_calibration[1].sticks[1].points[0].x},
        {"player_2_pad_2_center_y",      &pad_calibration[1].sticks[1].points[0].y},
        {"player_2_pad_2_upper_left_x",  &pad_calibration[1].sticks[1].points[1].x},
        {"player_2_pad_2_upper_left_y",  &pad_calibration[1].sticks[1].points[1].y},
        {"player_2_pad_2_lower_right_x", &pad_calibration[1].sticks[1].points[3].x},
        {"player_2_pad_2_lower_right_y", &pad_calibration[1].sticks[1].points[3].y},
    };

    uint32 idx;
#endif
    PSX_RECT rect = {0, 0, 1024, 512};
    SHELL_TEXTURE_LIST *loading_textures;
    uint8 r, g, b;
    FUNCTION_MARKER(0x80060D1C, "SHELL.BIN");
    if (!level_selection.level || shell_session.mode == 2)
    {
        r = 152;
        g = 80;
        b = 32;
    }
    else
    {
        r = 229;
        g = 138;
        b = 65;
    }
    shell_res.loading.exit_color[0] = r;
    loading_colors.to_level[0] = r;
    shell_res.loading.exit_color[1] = g;
    loading_colors.to_level[1] = g;
    shell_res.loading.exit_color[2] = b;
    loading_colors.to_level[2] = b;
    ClearImage(&rect, 0, 0, 0);
    DrawSync(0);
    loading_textures = shell_res.loading.images[0];
    shell_res.loading.initial = 0;
    shell_res.loading.progress = 24;
    shell_release_textures(loading_textures);
    shell_release_textures(shell_res.loading.images[1]);
    shell_res.loading.images[1] = 0;
    shell_res.loading.images[0] = 0;
    shell_update_loading(0);
    shell_close_sound_bank();
    shell_free_vab_headers();
    shell_release_shared_archive();
    shell_update_loading(3);
    shell_destroy_screens();
    shell_shutdown_audio();
    PadStopCom();
    /* retain the GPU wait from the omitted card teardown */
    DrawSync(0);
    shell_update_loading(3);
    /* retire the loading draw list before level uploads reuse its texture pages */
    hd_leave_scene();
    shell_release_textures(shell_res.loading.images[0]);
    shell_res.loading.images[0] = 0;
    shell_release_textures(shell_res.loading.images[1]);
    shell_res.loading.images[1] = 0;
    shell_release_disp(0);
    shell_release_work_buffer();
    shell_release_arena();
#ifdef _DEBUG
    printf("\n\nShell game settings after shell quits...");
    fflush(stdout);
    printf("\n========================================");
    fflush(stdout);
    shell_log_setting("game_player_mode", (sint32)player_progress.player_mode);
    shell_log_setting("difficulty", (sint32)(sint8)level_selection.difficulty);
    shell_log_setting("music_volume", (sint32)game_settings.music_volume);
    shell_log_setting("sound_fx_status", (sint32)game_settings.sound_mode);
    shell_log_setting("sound_fx_volume", (sint32)game_settings.effects_volume);
    shell_log_setting("mission", (sint32)level_selection.mission);
    shell_log_setting("level", (sint32)level_selection.level);
    shell_log_setting("lives", (sint32)level_selection.lives);
    shell_log_setting("player_1_invert_y_axis", (sint32)game_settings.controls[0].invert_y);
    shell_log_setting("player_1_auto_aim", (sint32)game_settings.controls[0].auto_aim);
    shell_log_setting("player_1_vibration", (sint32)game_settings.controls[0].vibration);
    shell_log_setting("player_2_invert_y_axis", (sint32)game_settings.controls[1].invert_y);
    shell_log_setting("player_2_auto_aim", (sint32)game_settings.controls[1].auto_aim);
    shell_log_setting("player_2_vibration", (sint32)game_settings.controls[1].vibration);
    shell_log_setting("current_player", (sint32)game_settings.cur_player);
    shell_log_setting("player_1_control_config", (sint32)game_settings.controls[0].layout);
    shell_log_setting("player_2_control_config", (sint32)game_settings.controls[1].layout);
    for (idx = 0; idx < sizeof(calibration) / sizeof(calibration[0]); ++idx)
    {
        shell_log_setting(calibration[idx].label, (sint32)*calibration[idx].setting);
    }
#endif
}

SHELL_STATISTICS *shell_allocate_statistics(uint32 rows)
{
    FUNCTION_MARKER(0x80045260, "SHELL.BIN");
    if (rows != 13 && rows != 15)
        abort();
    SHELL_STATISTICS *stats = calloc(1, sizeof(*stats));
    if (!stats)
        return NULL;
    stats->rows = rows;
    uint32 bytes = rows * sizeof(*stats->digits);
    stats->digits = gpu_packet_alloc(bytes);
    if (!stats->digits)
    {
        free(stats);
        return NULL;
    }
    memset(stats->digits, 0, bytes);
    return stats;
}

static sint32 shell_allocate_arena(uint32 bytes)
{
    FUNCTION_MARKER(0x800451F0, "SHELL.BIN");
    shell_res.arena_used = 0;
    shell_res.arena_capacity = bytes;
    shell_res.image_count = 0;
    uint32 size = bytes / 220 * sizeof(*shell_res.image_packets);
    shell_res.image_packets = gpu_packet_alloc(size);
    if (!shell_res.image_packets)
        return -1;
    memset(shell_res.image_packets, 0, size);
    return 0;
}

void shell_release_statistics(SHELL_STATISTICS *stats)
{
    FUNCTION_MARKER(0x80045328, "SHELL.BIN");
    if (!stats)
    {
        shell_res.allocation_error = -2;
        return;
    }
    stats->next_release = shell_disp.retired_stats;
    shell_disp.retired_stats = stats;
}

static uint32 shell_run_scr(void)
{
    SCREEN_STATE *scr;
    SHELL_FRAME *buffer;
    uint32 input_event;
    PSX_RECT rect;
    FUNCTION_MARKER(0x8004D9D8, "SHELL.BIN");
    scr = shell_scrs.active;
    if (!scr || !scr->callbacks)
        return 0;
    input_event = shell_run_callbacks(scr);
    if (scr->leave && scr->callbacks->leave)
    {
        DrawSync(0);
        scr->callbacks->leave(scr);
        rect.x = 0;
        rect.y = 0;
        rect.w = 512;
        rect.h = 480;
        DrawSync(0);
        ClearImage(&rect, 0, 0, 0);
        DrawSync(0);
        buffer = shell_disp.current;
        shell_disp.draw_sync = DrawSync(0);
        shell_flush_uploads();
        PutDispEnv(&shell_disp.frames[!shell_disp.page].disp);
        PutDrawEnv(&buffer->draw);
        hd_ordering_table(&buffer->primary_ot[1535], &buffer->draw, 0);
        shell_free_retired_packets();
        for (uint32 i = 0; i < 2; ++i)
        {
            game_clear_ordering_table(shell_disp.frames[i].primary_ot, 1536);
        }
        if (shell_disp.secondary_enabled)
        {
            for (uint32 i = 0; i < 2; ++i)
            {
                game_clear_ordering_table(shell_disp.frames[i].secondary_ot, 1536);
            }
        }
    }
    return input_event == 1;
}

static void shell_reset_defaults(void)
{
    FUNCTION_MARKER(0x80060B0C, "SHELL.BIN");
    game_settings = (GAME_SETTINGS){0};
    player_progress = (PLAYER_PROGRESS){0};
    level_selection = (LEVEL_SELECTION){0};
    progress_clear_metadata();
    progress_clear_records();
    level_selection.lives = 5;
    game_settings.music_volume = 4;
    game_settings.sound_mode = 0;
    game_settings.effects_volume = 4;
    level_selection.level = 0;
    level_selection.mission = 0;
    level_selection.level = 0;
    pad_calibration[0].enabled = 1;
    pad_calibration[1].enabled = 1;
    game_settings.controls[0].vibration = 1;
    game_settings.controls[0].auto_aim = 1;
    game_settings.controls[0].invert_y = 0;
    game_settings.controls[0].auto_center = 0;
    game_settings.controls[0].zoom = 0;
    game_settings.controls[1].vibration = 1;
    game_settings.controls[1].auto_aim = 1;
    game_settings.controls[1].invert_y = 0;
    game_settings.controls[1].auto_center = 0;
    game_settings.controls[1].zoom = 0;
    game_settings.controls[0].layout = 1;
    game_settings.controls[1].layout = 1;
    shell_calibration.player = 0;
    shell_calibration.stick = 0;
    calibration_reset_stick();
    shell_calibration.stick = 1;
    calibration_reset_stick();
    shell_calibration.player = 1;
    shell_calibration.stick = 0;
    calibration_reset_stick();
    shell_calibration.stick = 1;
    calibration_reset_stick();
    shell_calibration.player = 0;
    shell_calibration.stick = 0;
    progress_default_name();
    movie_route.return_to_evaluation = 0;
    movie_route.return_to_title = 0;
    shell_session.flow = 4;
    shell_session.mode = 0;
    movie_route.from_gallery = 0;
    movie_route.medals = 0;
    shell_session.has_profile = 0;
}

static void shell_select_bound_item(SHELL_GROUP *grp, sint32 sel)
{
    if (sel < 0)
        sel = 0;
    sint32 last = grp->image_count - 1;
    if (last < sel)
        sel = last;
    SHELL_IMAGE *image = shell_find_image(grp, sel);
    if (image)
        grp->image = image;
}

sint32 shell_select_settings(SCREEN_STATE *scr)
{
    const MENU_SETTINGS *options = NULL;
    SHELL_GROUP *item;
    sint32 sel, last;
    FUNCTION_MARKER(0x8004D838, "SHELL.BIN");
    if (!scr)
        return -2;
    if (!strcmp(scr->name, "m_audio"))
        options = &audio_options;
    else if (!strcmp(scr->name, "m_ctrl"))
        options = control_options;
    else if (!strcmp(scr->name, "m_multopt"))
        options = &multiplayer_options;
    else if (!strcmp(scr->name, "m_video"))
        options = &video_options;

    uint32 *selection = scr->selection;
    if (selection)
    {
        sel = *selection;
        if (sel < 0)
            sel = 0;
        last = scr->grp_count - 1;
        if (last < sel)
            sel = last;
        item = scr->first_grp;
        if (!item)
            return 0;
        do
        {
            if ((sint32)item->idx == sel)
            {
                scr->sel = item;
                break;
            }
            item = item->next;
        } while (item);
    }
    for (item = scr->first_grp; item; item = item->next)
    {
        if (options)
        {
            uint32 *setting = menu_setting(options, item->idx);
            if (setting)
                shell_select_bound_item(item, (sint32)*setting);
        }
    }
    return 0;
}

static void shell_initialize(void)
{
    PSX_RECT rect;
    char scr_name[64];
    const char *name;
    SCREEN_STATE *sel;
    uint32 mode;
    const SHELL_DIRECTORY *scripts;
    SHELL_TEXTURE_LIST *loading_image;
    FUNCTION_MARKER(0x8005FE04, "SHELL.BIN");
    mode = shell_session.first_entry;
    shell_res.loading.entry_color[0] = loading_colors.to_shell[0];
    shell_res.loading.entry_color[1] = loading_colors.to_shell[1];
    shell_res.loading.entry_color[2] = loading_colors.to_shell[2];
    if (mode)
    {
        rect.x = 0;
        rect.y = 0;
        rect.w = 1024;
        rect.h = 512;
        ClearImage(&rect, 0, 0, 0);
        DrawSync(0);
    }
    /* todo: bind pending resource and subsystem adapters during final integration */
    shell_allocate_arena(0x57800);
    shell_allocate_work_buffer(0x96000);
    shell_init_disp(0, 0);
    shell_set_disp_mode(2, 1, 0, 0, 0);
    if (shell_session.first_entry)
    {
        rect.x = 0;
        rect.y = 0;
        rect.w = 1024;
        rect.h = 512;
        ClearImage(&rect, 0, 0, 0);
        DrawSync(0);
        shell_start_pads();
        shell_clear_events();
        shell_update_loading(0);
    }
    else
    {
        shell_start_pads();
        shell_clear_events();
        if (!shell_session.first_entry)
        {
            rect = (PSX_RECT){0, 0, 512, 240};
            MoveImage(&rect, 512, 0);
            MoveImage(&rect, 0, 240);
            DrawSync(0);
        }
    }
    movie_init();
    shell_audio.cd_gain = 110;
    shell_audio.effect_gain = 110;
    shell_audio.init_stereo = 1;
    shell_audio.initial_volume = 32;
    shell_audio.effect_volume = 32;
    shell_audio.stereo = 1;
    shell_audio.mute = 0;
    shell_audio.serial_volume = 110;
    memset(shell_audio.available, 1, sizeof(shell_audio.available));
    memset(shell_audio.muted, 0, sizeof(shell_audio.muted));
    shell_init_audio();
    random_seed(shell_input_sequence());
    shell_set_camera(NULL, NULL);
    scripts = shell_open_archive("data\\global.rsc", 1);
    if (!shell_session.first_entry)
        shell_update_loading(4);
    shell_open_archive("data\\global2.rsc", 0);
    if (shell_session.first_entry)
        shell_reset_defaults();
    else
    {
        shell_update_loading(4);
        if (shell_session.first_entry)
            shell_reset_defaults();
        else
        {
            movie_route.return_to_evaluation = 0;
            movie_route.return_to_title = 0;
            movie_route.from_gallery = 0;
            movie_route.medals = 0;
        }
    }
    const SHELL_ARCHIVE_ENTRY *bank_entry = shell_res_find(scripts, "global\\sound\\Shell.VAB");
    if (!shell_session.first_entry)
        shell_update_loading(4);
    shell_audio.bank = shell_load_sound_bank(bank_entry);
    shell_apply_audio();
    if (!shell_session.first_entry)
        shell_update_loading(4);
    shell_apply_audio();
    shell_res.building_scrs = 1;
    movie_screens_create();
    title_create();
    developer_create();
    gallery_create();
    war_create();
    play_create();
    uniform_create();
    options_create();
    briefing_create();
    enigma_create();
    controls_create();
    layout_create();
    mission_create();
    calibration_create();
    audio_create();
    if (!shell_session.first_entry)
        shell_update_loading(4);
    video_create();
    secret_create();
    multiplayer_options_create();
    name_entry_create();
    save_scr_create();
    medals_create();
    evaluation_create();
    commendation_create();
    load_scr_create();
    postmission_evaluation_create();
    postmission_create();
    slide_create();
    dwiemp_create();
    mode = shell_session.first_entry;
    shell_res.building_scrs = 0;
    if (!mode)
        shell_update_loading(4);
    shell_link_screens();
    mode = shell_session.first_entry;
    if (!mode)
    {
        shell_update_loading(4);
        mode = shell_session.first_entry;
    }
    if (mode)
    {
        name = "m_movie_ea";
        goto find_initial_scr;
    }
    if (shell_session.mode == 1)
    {
        if (shell_session.flow == 0 || shell_session.flow == 3)
        {
            uint32 grp;
            if (mission_result.success == 0)
            {
                name = "m_pmeval";
                goto find_initial_scr;
            }
            grp = shell_session.mission;
            if ((sint32)(shell_session.stage + 1) < (sint32)missions[grp].stage_count)
            {
                if (shell_session.stage != 1 || grp != 7)
                {
                    name = "m_pmeval";
                    goto find_initial_scr;
                }
                name = "m_movie_g7";
                sel = shell_find_scr(name);
            }
            else
            {
                memset(scr_name, 0, sizeof(scr_name));
                grp = shell_session.mission;
                snprintf(scr_name, sizeof(scr_name), "m_movie_g%d", (sint32)(grp + 1));
                sel = shell_find_scr(scr_name);
            }
            shell_scrs.active = sel;
            movie_route.return_to_evaluation = 1;
            goto initial_scr_sel;
        }
    }
    if (shell_session.mode == 3)
    {
        if (shell_session.flow == 0 || shell_session.flow == 3)
        {
            name = "m_pmeval";
            goto find_initial_scr;
        }
    }
    if (shell_session.mode == 2)
    {
        shell_session.flow = shell_session.prev_flow;
        name = "m_play";
    }
    else
        name = "m_title";
find_initial_scr:
    sel = shell_find_scr(name);
    shell_scrs.active = sel;
initial_scr_sel:
    shell_release_work_buffer();
    shell_allocate_work_buffer(0x83400);
    if (shell_session.first_entry)
    {
        progress_new_campaign();
        if (shell_session.first_entry)
            goto force_initial_res_release;
    }
    shell_update_loading(4);
    if (shell_session.first_entry)
    {
    force_initial_res_release:
        loading_image = shell_res.loading.images[0];
        shell_session.first_entry = 0;
        shell_release_textures(loading_image);
        shell_release_textures(shell_res.loading.images[1]);
        shell_res.loading.images[1] = 0;
        shell_res.loading.images[0] = 0;
    }
    else
    {
        if (shell_res.loading.use_mgs)
        {
            shell_release_textures(shell_res.loading.images[0]);
            shell_release_textures(shell_res.loading.images[1]);
            shell_res.loading.images[1] = 0;
            shell_res.loading.images[0] = 0;
        }
        if (!shell_session.first_entry)
            shell_update_loading(4);
    }
    shell_res.loading.initial = 0;
    shell_update_loading(1);
}

static uint32 shell_step(void)
{
    SHELL_FRAME *frame;
    uint32 *ordering_table;
    uint32 alternate = shell_disp.page == 0;
    shell_disp.page = alternate;
    shell_disp.current = &shell_disp.frames[alternate];
    ClearOTagR(shell_disp.current->primary_ot, 0x600);
    if (shell_disp.secondary_enabled != 0)
    {
        ordering_table = shell_disp.current->secondary_ot;
        if (ordering_table != 0)
            ClearOTagR(ordering_table, 0x600);
    }
    shell_poll_input();
    shell_renderer.rejected_faces = 0;
    shell_renderer.submitted_faces = 0;
    uint8 stop = shell_scrs.exit_requested;
    ++shell_scrs.frames;
    if (stop || shell_run_scr() == 1)
        return 1;
    frame = shell_disp.current;
    shell_disp.draw_sync = DrawSync(0);
    shell_flush_uploads();
    PutDispEnv(&shell_disp.frames[!shell_disp.page].disp);
    PutDrawEnv(&frame->draw);
    hd_ordering_table(&frame->primary_ot[1535], &frame->draw, 0);
    shell_free_retired_packets();
    return 0;
}

uint32 shell_run(void)
{
    FUNCTION_MARKER(0x8005FC28, "SHELL.BIN");
    if (shell_session.first_entry != 0)
        shell_res.loading.use_mgs = 0;
    shell_initialize();
#if USE_NET
    if (getenv("MOH_NETWORK_MENU") && online_menu() == ONLINE_START)
    {
        shell_shutdown();
        return 0;
    }
#endif
    if (lan_start())
    {
        shell_prepare_level(lan_coop() ? 1 : 2);
        shell_shutdown();
        return 0;
    }
    shell_scrs.exit_requested = 0;
    uint64 cursor = xport_frame();
    uint32 done = 0;
    while (!done)
    {
        uint32 due = begin_game_frame(&cursor);
        for (uint32 i = 0; i < due; ++i)
        {
            SCREEN_STATE *screen = shell_scrs.active;
            done = shell_step();
            cursor += FIELDS_PER_STEP;
            if (done || screen != shell_scrs.active)
            {
                cursor = xport_frame();
                break;
            }
        }
        uint64 now;
        float fraction = xport_frame_fract(&now);
        float phase = now < cursor ? 0.0f : now - cursor >= FIELDS_PER_STEP ? 1.0f : ((float)(now - cursor) + fraction) / FIELDS_PER_STEP;
        hd_interpolate_views(phase);
        present_game_frame();
    }
    hd_leave_scene();
    shell_shutdown();
    return 0;
}

uint32 *menu_setting(const MENU_SETTINGS *options, uint32 item_id)
{
    if (!options || item_id >= 8)
        return NULL;
    return options->items[item_id];
}

void shell_restore_progress(void)
{
    uint32 mission;
    uint32 stage;
    FUNCTION_MARKER(0x8006EB8C, "SHELL.BIN");
    shell_session.flow = 5;
    shell_session.unsaved = 0;
    shell_session.has_profile = 1;
    mission = player_progress.mission;
    stage = player_progress.stage;
    shell_session.mission = mission;
    shell_session.stage = stage;
    missions[mission].stage = stage;
}

typedef struct
{
    uint32 kind;
    char name[28];
    uint8 single, reserved[3];
    uint32 values[4], parameters[3];
    uint8 flags[2], padding[2];
    uint32 order_value, repeated_value;
} SST_GROUP_ITEM;

typedef struct
{
    uint32 kind;
    char model[28], tex[28], tex1[28];
    uint32 flags;
    uint8 shared, draw_copy, reserved[2];
    uint32 copy_transform[4], depth_bias;
} SST_ANIMATION;

typedef struct
{
    uint32 kind;
    uint8 single, shared_model, shared_tex;
    char model[28], tex[28];
    uint8 reserved;
    uint32 flags, scr_x, scr_y, pos[3], rot[3];
    uint32 lighting[2][11];
    uint32 lighting_idx, options;
    uint8 tex_mode, padding[3];
    uint32 depth_bias, model_options[3], transform_words[3];
    uint16 transform_halves[3], alignment;
    uint32 transform_mode, scale[3];
    char tex1[28];
} SST_WIDGET;

_Static_assert(sizeof(WIDGET_LIGHTING) == 44, "widget lighting");
_Static_assert(offsetof(WIDGET_LIGHTING, matrix) == 22, "widget matrix");
_Static_assert(offsetof(WIDGET_LIGHTING, ambient) == 40, "widget ambient");
_Static_assert(sizeof(SST_GROUP_ITEM) == 76, "SST group item");
_Static_assert(sizeof(SST_ANIMATION) == 116, "SST animation");
_Static_assert(sizeof(SST_WIDGET) == 280, "SST widget");
_Static_assert(offsetof(SST_WIDGET, flags) == 0x40, "SST widget flags");
_Static_assert(offsetof(SST_WIDGET, lighting) == 0x64, "SST widget lighting");
_Static_assert(offsetof(SST_WIDGET, tex1) == 0xFC, "SST widget texture");
_Static_assert(offsetof(SST_ANIMATION, copy_transform) == 0x60, "SST animation transform");
_Static_assert(sizeof(CALIBRATION_BOUNDS) == 16, "SST calibration bounds");

typedef struct
{
    uint32 kind;
    char name[28];
    uint8 single, reserved[3];
    uint32 bounds[4];
} SST_IMAGE_HEADER;

typedef struct
{
    uint8 rotated, use_size, shared, reserved;
    uint32 depth, start_color, end_color, duration;
} SST_IMAGE_COLOR;

typedef struct
{
    uint32 bounds[4];
    uint8 use_size, shared, reserved[2];
    uint32 depth, color;
} SST_IMAGE_REGION;

typedef struct
{
    uint32 kind;
    char path[28];
    uint32 last_frame;
    uint8 flag, reserved[3];
} SST_MOVIE;

typedef struct
{
    uint32 kind, duration, sequence;
    sint32 mode;
    uint32 parameters[67];
    sint32 event;
    uint32 argument;
} SST_FRAME;

_Static_assert(sizeof(SST_GROUP_ITEM) == 76, "SST group item");
_Static_assert(sizeof(SST_IMAGE_HEADER) == 52, "SST image header");
_Static_assert(sizeof(SST_IMAGE_COLOR) == 20, "SST image colors");
_Static_assert(sizeof(SST_IMAGE_REGION) == 28, "SST image region");
_Static_assert(sizeof(SST_MOVIE) == 40, "SST movie");
_Static_assert(sizeof(SST_FRAME) == 292, "SST animation frame");

sint32 shell_parse_script(const char *name)
{
    static const uint16 rec_size[] = {0, 32, 64, 72, 76, 4, 80, 40, 280, 12, 116, 292, 4};
    SHELL_GROUP *grp = 0;
    SCREEN_STATE *scr = 0;
    SHELL_ANIM_ITEM *animated = NULL;
    uint32 type, idx;
    sint32 priority;
    FUNCTION_MARKER(0x80049E90, "SHELL.BIN");
    const SHELL_DIRECTORY *directory = shell_res.work.size ? &shell_res.work : NULL;
    const SHELL_ARCHIVE_ENTRY *entry = shell_res_find(directory, name);
    if (!entry)
        abort();
    const uint8 *script = entry->data;
    uint32 offset = 0;
    uint32 end = entry->size;
    do
    {
        if (end - offset < 4)
            return -6;
        const uint8 *rec_bytes = script + offset;
        memcpy(&type, rec_bytes, sizeof(type));
        if (!type || type >= sizeof(rec_size) / sizeof(rec_size[0]) || rec_size[type] > end - offset)
            return -6;
        switch (type)
        {
            case 1:
                if (!memchr(rec_bytes + 4, 0, 28))
                    return -6;
                scr = shell_create_scr((const char *)(rec_bytes + 4));
                if (!scr)
                    return -3;
                offset += 32;
                grp = 0;
                break;
            case 2:
                grp = shell_append_grp(scr);
                if (!grp)
                    return -3;
                if (!memchr(rec_bytes + 4, 0, sizeof(grp->name)) || !memchr(rec_bytes + 32, 0, sizeof(grp->dst)))
                    return -6;
                memcpy(grp->name, rec_bytes + 4, sizeof(grp->name));
                memcpy(grp->dst, rec_bytes + 32, sizeof(grp->dst));
                memcpy(&priority, rec_bytes + 0x3C, sizeof(priority));
                grp->draw_mode = priority;
                if (priority < 0)
                    grp->draw_mode = 0;
                if ((sint32)grp->draw_mode >= 16)
                    grp->draw_mode = 15;
                offset += 64;
                break;
            case 10:
            {
                SST_ANIMATION anim;
                memcpy(&anim, rec_bytes, sizeof(anim));
                animated = shell_append_anim_item(scr);
                if (!animated)
                    return -3;
                if (!memchr(anim.model, 0, sizeof(anim.model)) || !memchr(anim.tex, 0, sizeof(anim.tex)) || !memchr(anim.tex1, 0, sizeof(anim.tex1)))
                    return -6;
                memcpy(animated->model_name, anim.model, sizeof(anim.model));
                memcpy(animated->tex_name, anim.tex, sizeof(anim.tex));
                memcpy(animated->tex1_name, anim.tex1, sizeof(anim.tex1));
                animated->flags = anim.flags;
                animated->shared = anim.shared;
                animated->draw_copy = anim.draw_copy;
                memcpy(animated->copy_transform, anim.copy_transform, sizeof(anim.copy_transform));
                animated->depth_bias = anim.depth_bias;
                animated->anim = shell_create_anim(animated);
                if (!animated->anim)
                    return -3;
                offset += (uint32)sizeof(anim);
                break;
            }
            case 11:
            {
                SST_FRAME frame;
                memcpy(&frame, rec_bytes, sizeof(frame));
                if (!animated)
                    return -6;
                SHELL_KEYFRAME *key = shell_append_anim_frame(animated->anim, frame.mode);
                if (!key)
                    return -3;
                memcpy(&key->initial, frame.parameters, sizeof(key->initial));
                key->current = key->initial;
                key->duration = frame.duration;
                key->sequence = frame.sequence;
                key->event = frame.event;
                key->argument = frame.argument;
                offset += (uint32)sizeof(frame);
                break;
            }
            case 5:
            case 12:
                grp = shell_allocate_grp(scr);
                if (!grp)
                    return -3;
                scr->layers[type == 5 ? 0 : 1] = grp;
                offset += 4;
                break;
            case 3:
            case 6:
            {
                SST_IMAGE_HEADER image;
                SHELL_IMAGE *node;
                memcpy(&image, rec_bytes, sizeof(image));
                if (image.single)
                {
                    if (grp->single_image)
                        return -8;
                    node = shell_allocate_image();
                    if (!node)
                        return -3;
                    grp->single_image = node;
                }
                else
                {
                    node = shell_append_image(grp);
                    if (!node)
                        return -3;
                }
                memcpy(node->name, image.name, sizeof(node->name));
                node->x = (uint16)image.bounds[0];
                node->y = (uint16)image.bounds[1];
                node->width = (uint16)image.bounds[2];
                node->height = (uint16)image.bounds[3];
                if (type == 3)
                {
                    SST_IMAGE_COLOR color;
                    memcpy(&color, rec_bytes + sizeof(image), sizeof(color));
                    node->rotated = color.rotated;
                    node->use_size = color.use_size;
                    node->region[2] = node->region[3] = 0xFFFF;
                    node->shared = color.shared;
                    node->depth = color.depth;
                    node->color.start = color.start_color;
                    node->color.end = color.end_color;
                    node->color.current = color.start_color;
                    node->color.duration = color.duration;
                    offset += 72;
                }
                else
                {
                    SST_IMAGE_REGION region;
                    memcpy(&region, rec_bytes + sizeof(image), sizeof(region));
                    node->use_size = region.use_size;
                    for (idx = 0; idx < 4; ++idx)
                    {
                        node->region[idx] = (uint16)region.bounds[idx];
                    }
                    node->has_region = 1;
                    node->shared = region.shared;
                    node->depth = region.depth;
                    node->color.start = node->color.end = node->color.current = region.color;
                    node->color.duration = 0xFFFFFFFF;
                    offset += 80;
                }
                break;
            }
            case 4:
            {
                SST_GROUP_ITEM item;
                SHELL_GROUP_ITEM *node;
                memcpy(&item, rec_bytes, sizeof(item));
                if (item.single)
                {
                    if (grp->single_item)
                        return -8;
                    node = shell_allocate_grp_item();
                    grp->single_item = node;
                }
                else
                {
                    node = shell_append_grp_item(grp);
                }
                if (!node)
                    return -3;
                memcpy(node->name, item.name, sizeof(node->name));
                memcpy(node->values, item.values, sizeof(node->values));
                memcpy(node->parameters, item.parameters, sizeof(node->parameters));
                memcpy(node->flags, item.flags, sizeof(node->flags));
                node->order_value = item.order_value;
                node->color.start = node->color.end = node->color.current = item.repeated_value;
                node->color.duration = 0xFFFFFFFF;
                offset += (uint32)sizeof(item);
                break;
            }
            case 8:
            {
                SST_WIDGET widget_desc;
                memcpy(&widget_desc, rec_bytes, sizeof(widget_desc));
                SHELL_WIDGET *widget;
                if (widget_desc.single)
                {
                    if (grp->single_widget)
                        return -8;
                    widget = shell_allocate_widget();
                    grp->single_widget = widget;
                }
                else
                {
                    widget = shell_append_widget(grp);
                }
                if (!widget)
                    return -3;
                if (!memchr(widget_desc.model, 0, sizeof(widget_desc.model)) || !memchr(widget_desc.tex, 0, sizeof(widget_desc.tex)) || !memchr(widget_desc.tex1, 0, sizeof(widget_desc.tex1)) || widget_desc.lighting_idx >= 2)
                    return -6;
                memcpy(widget->model_name, widget_desc.model, sizeof(widget_desc.model));
                memcpy(widget->tex_name, widget_desc.tex, sizeof(widget_desc.tex));
                memcpy(widget->tex1_name, widget_desc.tex1, sizeof(widget_desc.tex1));
                widget->single = widget_desc.single;
                widget->shared_model = widget_desc.shared_model;
                widget->shared_tex = widget_desc.shared_tex;
                widget->flags = widget_desc.flags;
                widget->scr_x = widget_desc.scr_x;
                widget->scr_y = widget_desc.scr_y;
                memcpy(&widget->pos, widget_desc.pos, sizeof(widget_desc.pos));
                memcpy(&widget->rot, widget_desc.rot, sizeof(widget_desc.rot));
                memcpy(widget->lighting, widget_desc.lighting, sizeof(widget_desc.lighting));
                widget->lighting_idx = widget_desc.lighting_idx;
                widget->options = widget_desc.options;
                widget->tex_mode = widget_desc.tex_mode;
                widget->depth_bias = widget_desc.depth_bias;
                memcpy(widget->model_options, widget_desc.model_options, sizeof(widget_desc.model_options));
                memcpy(widget->transform_words, widget_desc.transform_words, sizeof(widget_desc.transform_words));
                memcpy(widget->transform_halves, widget_desc.transform_halves, sizeof(widget_desc.transform_halves));
                widget->transform_mode = widget_desc.transform_mode;
                memcpy(&widget->scale, widget_desc.scale, sizeof(widget_desc.scale));
                offset += (uint32)sizeof(widget_desc);
                break;
            }
            case 7:
            {
                if (!grp || grp != scr->layers[0])
                    return -6;
                SHELL_MOVIE *movie = shell_create_movie(scr);
                if (!movie)
                    return -3;
                SST_MOVIE clip;
                memcpy(&clip, rec_bytes, sizeof(clip));
                if (!memchr(clip.path, 0, sizeof(clip.path)))
                    return -6;
                memcpy(movie->path, clip.path, sizeof(clip.path));
                movie->last_frame = clip.last_frame;
                movie->script_flag = clip.flag;
                offset += (uint32)sizeof(clip);
                break;
            }
            case 9:
            {
                uint32 count;
                memcpy(&count, rec_bytes + 4, sizeof(count));
                if (!scr || scr->has_layout || count > (end - offset - 12) / 4)
                    return -6;
                if (shell_res.building_scrs)
                {
                    shell_res.arena_used += count * 4 + 8;
                    if ((sint32)shell_res.arena_used >= (sint32)shell_res.arena_capacity)
                        return -3;
                }
                offset += 12;
                const uint8 *values = script + offset;
                if (count == 14 && shell_name_equal("m_title", scr->name))
                {
                    memcpy(scr->layout.title_enabled, values, sizeof(scr->layout.title_enabled));
                }
                else if (count == 4 && shell_name_equal("m_calib", scr->name))
                {
                    memcpy(&scr->layout.stick, values, sizeof(scr->layout.stick));
                }
                else if (count == 30 && (shell_name_equal("m_save", scr->name) || shell_name_equal("m_load", scr->name)))
                {
                    memcpy(scr->layout.slot_positions, values, sizeof(scr->layout.slot_positions));
                }
                else
                {
                    return -6;
                }
                scr->has_layout = 1;
                offset += count * 4;
                break;
            }
            default:
                return -6;
        }
    } while (offset < end);
    return 0;
}

void shell_link_screens(void)
{
    SHELL_GROUP *grp;
    SCREEN_STATE *scr, *target;
    FUNCTION_MARKER(0x8004A8BC, "SHELL.BIN");
    for (scr = shell_scrs.first; scr; scr = scr->next)
    {
        for (grp = scr->first_grp; grp; grp = grp->next)
        {
            const char *dst = grp->dst;
            if (shell_name_equal("_no_link", dst))
                continue;
            for (target = shell_scrs.first; target; target = target->next)
            {
                if (shell_name_equal(dst, target->name))
                    grp->target = target;
            }
        }
    }
}
