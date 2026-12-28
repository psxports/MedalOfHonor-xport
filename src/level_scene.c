#include "level_scene.h"

#include <stdio.h>
#include <stdlib.h>

#include "actors.h"
#include "assets.h"
#include "audio.h"
#include "callbacks.h"
#include "diagnostics.h"
#include "game_main.h"
#include "graphics.h"
#include "hud.h"
#include "level_actors.h"
#include "level_animation.h"
#include "level_body.h"
#include "level_contacts.h"
#include "level_controls.h"
#include "level_display.h"
#include "level_hud.h"
#include "level_messages.h"
#include "level_models.h"
#include "level_music.h"
#include "level_pickups.h"
#include "level_steering.h"
#include "level_terrain.h"
#include "level_world.h"
#include "models.h"
#include "render.h"
#include "shell_progress.h"
#include "shell_session.h"
#include "sound.h"
#include "terrain.h"
#include "triangles.h"

static uint32 level_upload_return_images(const uint8 *tim_data, uint32 readable_bytes);
static void level_initialize_services(void);
static void level_run_scene_loop(void);
static uint32 level_spawn_model_actor(uint32 material_id, SCENE_DESCRIPTOR *trigger);
static uint32 level_spawn_pickup(uint32 pickup_id, SCENE_DESCRIPTOR *trigger);
static void level_defer_spawn(SCENE_DESCRIPTOR *trigger);

static void level_service_frame(void)
{
    FUNCTION_MARKER(0x80090A30, "LEVEL.BIN");
    switch ((level_disp.service_phase))
    {
        case 0:
            level_process_message();
            break;
        case 1:
            level_process_message();
            level_retry_spawn();
            break;
        case 2:
            level_process_message();
            level_sweep_actor_slots();
            /* fall through to the second service stage */
        case 3:
            level_process_message();
            level_update_compartments();
            level_disp.service_phase = 0xFFFFFFFF;
            break;
        default:
            level_disp.service_phase = 0xFFFFFFFF;
            break;
    }
    level_disp.service_phase += 1;
}

static void level_service_idle(void)
{
    FUNCTION_MARKER(0x80090AEC, "LEVEL.BIN");
    switch ((level_disp.idle_phase))
    {
        case 0:
            level_process_messages();
            break;
        case 1:
            level_retry_pending_spawns();
            break;
        case 2:
            level_service_frame();
            break;
        default:
            level_disp.idle_phase = 0xFFFFFFFF;
            break;
    }
    level_disp.idle_phase += 1;
}

void level_wait_for_frame(void)
{
    uint32 time, toggle, front_idx;
    sint32 skipped;
    FUNCTION_MARKER(0x80090B80, "LEVEL.BIN");
    level_disp.swap_complete = 0;
    level_disp.swap_armed = 1;
    level_service_frame();
    time = VSync(-1);
    if (level_disp.prev_vblank == time)
    {
        do
        {
            level_service_idle();
            time = VSync(-1);
        } while (level_disp.prev_vblank == time);
    }
    if (level_disp.prev_vblank == time - 1)
    {
        do
        {
            level_service_frame();
            time = VSync(-1);
        } while (level_disp.prev_vblank == time - 1);
    }
    toggle = 1 - level_disp.skip_phase;
    skipped = (sint32)(time - level_disp.prev_vblank + toggle) >> 1;
    level_disp.skip_phase = toggle;
    level_timing.remaining_skips = skipped > 0 ? (uint32)skipped - 1 : 0;
    level_disp.swap_armed = 0;
    if (!level_disp.swap_complete)
    {
        front_idx = level_disp.front_idx;
        level_disp.swap_complete = 1;
        front_idx = front_idx == 0;
        level_disp.front_idx = front_idx;
        present_frame(&level_disp.disp[front_idx]);
    }
    front_idx = level_disp.front_idx;
    game_put_draw_env(&level_disp.draw[front_idx * 2]);
    level_disp.prev_vblank = time;
}

static void level_vblank(void)
{
    uint32 front_idx;
    FUNCTION_MARKER(0x80090D38, "LEVEL.BIN");
    level_timing.vblank_balance += 1;
    if (!level_disp.swap_complete && level_disp.swap_armed & 1)
    {
        level_disp.swap_complete = 1;
        level_disp.swap_armed = 0;
        front_idx = level_disp.front_idx == 0;
        level_disp.front_idx = front_idx;
        present_frame(&level_disp.disp[front_idx]);
    }
}

void level_vsync_callback(void)
{
    if (active_module != 1)
        runtime_error("Expired LEVEL VBlank callback", 0x80090D38);
    level_vblank();
}

static void debug_wire_vertices(TSP_REGION *region, uint32 pair, uint16 third_index)
{
    TSP_VERTEX *vertex_a = tsp_vertex(region, (uint16)pair);
    TSP_VERTEX *vertex_b = tsp_vertex(region, pair >> 16);
    TSP_VERTEX *vertex_c = tsp_vertex(region, third_index);
    xport_gte_write_data(0, vertex_a->xy);
    xport_gte_write_data(1, vertex_a->z_pad);
    xport_gte_write_data(2, vertex_b->xy);
    xport_gte_write_data(3, vertex_b->z_pad);
    xport_gte_write_data(4, vertex_c->xy);
    xport_gte_write_data(5, vertex_c->z_pad);
}

static uint32 debug_wire_outcode(sint32 x, sint32 y, sint32 width, sint32 height)
{
    uint32 code = x < 0 ? 1 : (x >= width ? 2 : 0);
    if (y < 0)
        code += 4;
    else if (y >= height)
        code += 8;
    return code;
}

uint32 level_draw_debug_triangles(uint32 packet, uint32 end, TSP_REGION *region, uint32 *ordering_table, uint32 channel)
{
    const TSP_FACE *triangle;
    uint32 proj[3], cur_pair;
    uint16 cur_vertex2;
    uint32 grp_count, grp_idx = 0;
    uint32 near_plane, width, height;
    uint32 word, flag, draw, depth = 0, threshold, near_flags;
    uint32 z0, z1, z2, minimum, maximum, eligible, code0, code1;
    uint32 sxy0, sxy1, sxy2;
    uint32 mask, target, found, bit, sel, quotient, remainder, color, *slot, header, head;
    sint32 halfword, remaining, x1, y1, x2, y2;
    FUNCTION_MARKER(0x80089D68, "LEVEL.BIN");
    grp_count = terrain.count;
    near_plane = terrain.near_depth;
    width = level_disp.clip_width;
    height = level_disp.clip_height;
    model_sort_word = actors.light;
    while (grp_idx < grp_count && packet < end)
    {
        triangle = terrain.leaves[grp_idx]->faces;
        word = triangle->vertex[0] | (uint32)triangle->vertex[1] << 16;
        halfword = (sint16)triangle->vertex[2];
        xport_gte_read_control(31);
        debug_wire_vertices(region, word, (uint16)halfword);
        remaining = terrain.leaves[grp_idx]->face_count;
        xport_gte_execute(0x280030);
        while (remaining > 0 && packet < end)
        {
            --remaining;
            cur_pair = word;
            cur_vertex2 = (uint16)halfword;
            if (remaining > 0)
                ++triangle;
            flag = xport_gte_read_control(31);
            xport_gte_execute(0x1400006);
            word = triangle->vertex[0] | (uint32)triangle->vertex[1] << 16;
            halfword = (sint16)triangle->vertex[2];
            debug_wire_vertices(region, word, (uint16)halfword);
            draw = 0;
            if ((sint32)flag >= 0 || !(flag & 0x7FF98000))
            {
                if ((sint32)xport_gte_read_data(24) > 0)
                {
                    proj[0] = xport_gte_read_data(12);
                    proj[1] = xport_gte_read_data(13);
                    proj[2] = xport_gte_read_data(14);
                    z0 = xport_gte_read_data(17);
                    z1 = xport_gte_read_data(18);
                    z2 = xport_gte_read_data(19);
                    minimum = z0 < z1 ? z0 : z1;
                    if (z2 < minimum)
                        minimum = z2;
                    maximum = z0 > z1 ? z0 : z1;
                    if (z2 > maximum)
                        maximum = z2;
                    depth = (minimum + maximum * 3) >> 4;
                    threshold = near_plane;
                    threshold <<= 2;
                    near_flags = 0;
                    if ((sint32)z0 < (sint32)threshold)
                        near_flags |= z0 < 200 ? 9 : 1;
                    if ((sint32)z1 < (sint32)threshold)
                        near_flags |= z1 < 200 ? 0x12 : 2;
                    if ((sint32)z2 < (sint32)threshold)
                        near_flags |= z2 < 200 ? 0x24 : 4;
                    eligible = 1;
                    if (depth < 16)
                    {
                        z0 = xport_gte_read_data(17);
                        z1 = xport_gte_read_data(18);
                        z2 = xport_gte_read_data(19);
                        maximum = z0 > z1 ? z0 : z1;
                        if (z2 > maximum)
                            maximum = z2;
                        eligible = maximum >= 10;
                    }
                    if (eligible && depth >> 2 < 512)
                    {
                        x1 = (sint16)proj[1];
                        y1 = (sint16)(proj[1] >> 16);
                        x2 = (sint16)proj[2];
                        y2 = (sint16)(proj[2] >> 16);
                        code0 = debug_wire_outcode((sint32)((sint16)proj[0]), (sint32)((sint16)(proj[0] >> 16)), (sint32)width, (sint32)height);
                        code1 = debug_wire_outcode(x1, y1, (sint32)width, (sint32)height);
                        if (!(code0 & code1 & debug_wire_outcode(x2, y2, (sint32)width, (sint32)height)))
                            draw = near_flags ? near_flags << 1 : 1;
                    }
                }
            }
            if (draw)
            {
                sxy1 = proj[1];
                sxy2 = proj[2];
                tsp_vertex(region, ((uint16)cur_pair));
                tsp_vertex(region, cur_pair >> 16);
                tsp_vertex(region, cur_vertex2);
                sxy0 = proj[0];
                LINE_G4 *line = packet_span(packet, sizeof(*line));
                line->p[0].xy.xy = sxy0;
                line->p[3].xy.xy = sxy0;
                line->p[1].xy.xy = sxy1;
                line->p[2].xy.xy = sxy2;
                if (terrain.debug_mode == 1)
                {
                    line->p[0].rgbc.rgbc = 0;
                    line->p[1].rgbc.rgbc = 0;
                    line->p[2].rgbc.rgbc = 0;
                    line->p[3].rgbc.rgbc = 0;
                    if (channel == 0 || channel == 3)
                    {
                        line->p[0].rgbc.r = (uint8)255;
                        line->p[1].rgbc.r = (uint8)255;
                        line->p[2].rgbc.r = (uint8)255;
                        line->p[3].rgbc.r = (uint8)255;
                    }
                    if (channel == 1 || channel == 3)
                    {
                        line->p[0].rgbc.g = (uint8)255;
                        line->p[1].rgbc.g = (uint8)255;
                        line->p[2].rgbc.g = (uint8)255;
                        line->p[3].rgbc.g = (uint8)255;
                    }
                    if (channel == 2)
                    {
                        line->p[0].rgbc.b = (uint8)255;
                        line->p[1].rgbc.b = (uint8)255;
                        line->p[2].rgbc.b = (uint8)255;
                        line->p[3].rgbc.b = (uint8)255;
                    }
                }
                else
                {
                    mask = terrain.debug_mode == 2 ? terrain.leaves[grp_idx]->visibility : terrain.leaves[grp_idx]->regions;
                    if (!mask)
                        color = 0xFFFFFF00;
                    else
                    {
                        target = (level_timing.ticks >> 5 & 31) + 1;
                        found = 0;
                        bit = 0;
                        sel = 0;
                        do
                        {
                            if (mask & 1u << bit)
                            {
                                ++found;
                                sel = bit;
                            }
                            bit = bit + 1 & 31;
                        } while (found < target);
                        quotient = (sel + 1) / 6;
                        remainder = (sel + 1) % 6;
                        line->p[0].rgbc.r = (uint8)sel;
                        line->p[0].rgbc.code = (uint8)0;
                        line->p[0].rgbc.b = (uint8)(quotient * 51);
                        line->p[0].rgbc.g = (uint8)(remainder * 51);
                        color = line->p[0].rgbc.rgbc;
                        if (color != sel + remainder * 0x3300 + quotient * 0x330000)
                            fputs("Color mismatch  ", stdout);
                    }
                    line->p[0].rgbc.rgbc = color;
                    line->p[1].rgbc.rgbc = color;
                    line->p[2].rgbc.rgbc = color;
                    line->p[3].rgbc.rgbc = color;
                }
                slot = ordering_table + (depth >> 2);
                header = line->tag;
                head = *slot;
                line->tag = header & 0xFF000000 | head;
                *slot = gpu_packet_link((uintptr)line);
                xport_gte_execute(0x280030);
                setLineG4(line);
                packet += 40;
            }
            else
            {
                xport_gte_execute(0x280030);
            }
        }
        ++grp_idx;
    }
    return packet;
}

void level_fatal_gradient(uint32 category, uint32 code)
{
    FUNCTION_MARKER(0x80089B04, "LEVEL.BIN");
    fatal_gradient_scr(category, code);
}

static sint32 level_load_return_image(const char *filename)
{
    uint32 bytes;
    FUNCTION_MARKER(0x80086728, "LEVEL.BIN");
    uint8 *tim_data = read_asset_bytes(filename, &bytes);
    if (!tim_data)
    {
        fputs("Unable to load texture!\n", stdout);
        return -1;
    }
    uint32 upload_status = level_upload_return_images(tim_data, bytes);
    DrawSync(0);
    free(tim_data);
    return upload_status;
}

static uint32 level_upload_return_images(const uint8 *tim_data, uint32 readable_bytes)
{
    FUNCTION_MARKER(0x80086670, "LEVEL.BIN");
    return upload_tim_sequence(tim_data, readable_bytes, NULL);
}

void level_before_exit_mode_three(void)
{
    FUNCTION_MARKER(0x8008B3C4, "LEVEL.BIN");
}

void level_before_exit_mode_four(void)
{
    FUNCTION_MARKER(0x8008B3CC, "LEVEL.BIN");
}

void level_show_return_scr(uint32 mode)
{
    PSX_RECT area = {0, 0, 512, 240}, rect;
    uint32 r, g, b;
    sint32 load_status = 0;
    FUNCTION_MARKER(0x8006463C, "LEVEL.BIN");
    DrawSync(0);
    level_fade_scr(512, 240, 5, 1, 0, 0);
    mode &= 0xFF;
    if (mode == 2)
    {
        load_status = level_load_return_image("\\return.tim");
        loading_colors.to_shell[0] = 0x4F;
        loading_colors.to_shell[1] = 0x4C;
        loading_colors.to_shell[2] = 0x5E;
    }
    else if (mode == 4)
    {
        if (!level_text.primary_complete)
        {
            load_status = level_load_return_image("\\failure.tim");
            loading_colors.to_shell[0] = 0xA3;
            loading_colors.to_shell[1] = 0x3F;
            loading_colors.to_shell[2] = 0x30;
        }
        else if (level_parameters.mission == 9 && level_parameters.stage == 4)
        {
            load_status = level_load_return_image("\\victory.tim");
            loading_colors.to_shell[0] = 0x9B;
            loading_colors.to_shell[1] = 0x60;
            loading_colors.to_shell[2] = 0x27;
        }
        else
        {
            load_status = level_load_return_image("\\success.tim");
            loading_colors.to_shell[0] = 0xC5;
            loading_colors.to_shell[1] = 0x58;
            loading_colors.to_shell[2] = 10;
        }
    }
    if (load_status <= 0)
        return;
    r = loading_colors.to_shell[0];
    g = loading_colors.to_shell[1];
    b = loading_colors.to_shell[2];
    rect.x = 142;
    rect.y = 207;
    rect.w = 30;
    rect.h = 6;
    ClearImage(&rect, r, g, b);
    MoveImage(&area, 0, 240);
    MoveImage(&area, 512, 0);
    DrawSync(0);
}

static void level_publish_result(void)
{
    uint32 player, count, idx;
    uint32 reserve, loaded, weapon, ammo, score_count, health, complete, comparison;
    FUNCTION_MARKER(0x8006210C, "LEVEL.BIN");
    player = actors.players[0];
    count = level_loadout.count;
    for (idx = 0; (sint32)idx < (sint32)count; ++idx)
    {
        reserve = registered_actor_slot(player)->inventory.reserve[idx];
        loaded = registered_actor_slot(player)->inventory.loaded[idx];
        weapon = level_loadout.kinds[idx];
        level_weapons[weapon].ammo = (uint16)(reserve + loaded);
    }
    for (idx = 0; idx < 13; ++idx)
    {
        ammo = level_weapons[idx].ammo;
        mission_result.weapons[idx].ammo = (uint16)ammo;
        score_count = level_weapons[idx].score_count;
        mission_result.weapons[idx].count = (uint16)score_count;
    }
    count = level_text.objective_count;
    mission_result.completed = 0;
    for (idx = 0; (sint32)idx < (sint32)count; ++idx)
    {
        if (level_text.objectives[idx].complete)
        {
            mission_result.completed = (uint8)(mission_result.completed + 1);
        }
    }
    complete = mission_result.completed;
    comparison = level_text.objective_count;
    mission_result.objectives = ((uint8)level_text.objective_count);
    if (complete == comparison && !level_text.primary_complete)
    {
        printf("Screwed by bloody designers! g_bPrimaryObjectivesComplete not set to TRUE when all objectives are complete");
        level_text.primary_complete = 1;
    }
    player = actors.players[0];
    mission_result.success = level_text.primary_complete;
    health = registered_actor_slot(player)->health;
    mission_result.health = health;
}

void level_exit(uint32 mode)
{
    FUNCTION_MARKER(0x80062298, "LEVEL.BIN");
    level_parameters.mode = (uint8)mode;
    mode &= 0xFF;
    switch (mode)
    {
        case 1:
            shell_session.flow = 3;
            level_publish_result();
            break;
        case 2:
            shell_session.flow = 1;
            break;
        case 3:
            shell_session.flow = 2;
            break;
        case 4:
            shell_session.flow = 0;
            level_publish_result();
            break;
    }
    level_stop_music();
    level_unload_scene(mode);
    level_shutdown();
}

void level_shutdown(void)
{
    FUNCTION_MARKER(0x80061600, "LEVEL.BIN");
    printf("Stopping root counter...\n");
    psx_root_counter_stop(0xF2000002);
    printf("Disabling debug counter event...\n");
    DisableEventPSX(0);
    printf("Resetting GPU...\n");
    ResetGraph(3);
    printf("Stopping callbacks...\n");
    stop_game_callbacks();
    printf("Closing resource files...\n");
    reset_asset_reader();
    level_stop_controllers();
    sound_quit_vm();
    VSync(0);
    VSync(0);
    printf("Done shutting down.\n");
}

static void level_scene_denied(void)
{
    FUNCTION_MARKER(0x8008B3DC, "LEVEL.BIN");
}

static void level_before_graphics(void)
{
    FUNCTION_MARKER(0x80061590, "LEVEL.BIN");
}

static void level_reset_graphics(void)
{
    FUNCTION_MARKER(0x80061568, "LEVEL.BIN");
    ResetGraph(3);
    SetGraphDebug(0);
}

static void level_initialize_scene(void)
{
    uint32 mission, level;
    FUNCTION_MARKER(0x8006240C, "LEVEL.BIN");
    printf("InitLevel()...\n");
    mission = level_parameters.mission;
    level = level_parameters.stage;
    level_timing.frames = 0;
    level_timing.ticks = 0;
    level_load_scene(mission, level);
    level_disp.draw[0].isbg = 1;
    level_disp.draw[2].isbg = 1;
    level_disp.draw[0].dtd = 1;
    level_disp.draw[2].dtd = 1;
    level_disp.draw[1].isbg = 1;
    level_disp.draw[3].isbg = 1;
    level_disp.draw[1].dtd = 1;
    level_disp.draw[3].dtd = 1;
    level_disp.scene_flags &= 0xFFFFFFFB;
    level_set_clear_color();
    level_disp.scene_flags &= 0xFFFFFEFF;
}

static uint32 level_can_run_scene(void)
{
    FUNCTION_MARKER(0x8008B3D4, "LEVEL.BIN");
    return 1;
}

uint32 run_single_player(void)
{
    PSX_RECT rect;
    uint32 idx;
    uint8 r, g, b;
    FUNCTION_MARKER(0x80064374, "LEVEL.BIN");
    if (player_progress.active_cheats & 8)
        terrain.debug_mode = 1;
#ifdef _DEBUG
    printf("Entering main()...%d\n", 20);
    fflush(stdout);
#endif
    reset_game_callbacks();
    for (idx = 0; idx < 4; ++idx)
    {
        start_root_counter(0xF2000000 | idx);
    }
    level_read_parameters();
    level_initialize_services();
    level_after_services();
    r = loading_colors.to_level[0];
    g = loading_colors.to_level[1];
    b = loading_colors.to_level[2];
    rect.x = 142;
    rect.y = 207;
    rect.w = 60;
    rect.h = 6;
    ClearImage(&rect, r, g, b);
    set_game_vblank(level_vsync_callback);
    while (!(level_disp.scene_flags & 32))
    {
        level_initialize_disp(level_disp.width, level_disp.height, 400);
        level_assets.tex_variant = (player_progress.active_cheats & 2) != 0;
        level_run_scene_loop();
    }
    set_game_vblank(NULL);
    return 0;
}

static void level_initialize_services(void)
{
    FUNCTION_MARKER(0x80061598, "LEVEL.BIN");
    level_reset_deferred_releases();
    level_reset_actor_pools();
    level_init_controllers();
    level_before_graphics();
    level_reset_graphics();
    level_initialize_files();
    level_initialize_audio();
    level_clear_text();
    level_init_health_ring(0);
    level_print_control_layouts();
}

static void level_run_frame(void)
{
    uint32 frame, bypass, active, count, head;
    FUNCTION_MARKER(0x800616D4, "LEVEL.BIN");
    bypass = level_audio.paused_clock;
    level_timing.frames += 1;
    if (!bypass)
    {
        if (!(sint8)level_files.streams[0].active)
        {
            active = compartments.reading;
            if (active != 0xFFFFFFFF)
                level_finish_compartment_read(active);
        }
        music_stream_poll();
        if (level_audio.transfer_pending)
            music_upload_pending();
    }
    level_tick_deferred_releases();
    level_tick_actor_pools();
    level_sample_controllers();
    if (level_pause.active)
    {
        count = level_timing.remaining_skips;
        level_timing.vblank_balance = 0;
        if ((sint32)count > 3)
            count = 3;
        level_timing.remaining_skips = count;
        level_timing.frame_skips = count;
        do
        {
            if ((sint32)count > 0)
                level_sample_controllers();
            count--;
        } while ((sint32)count >= 0);
    }
    else
    {
        count = level_timing.remaining_skips;
        if ((sint32)count > 3)
            count = 3;
        level_timing.remaining_skips = count;
        level_timing.frame_skips = count;
        do
        {
            frame = level_timing.ticks;
            head = actor_id(actors.head);
            level_timing.ticks = frame + 1;
            level_update_actor_list(head);
            level_process_actor_contacts(actor_id(actors.head));
            level_update_text();
            if ((sint32)level_timing.remaining_skips > 0)
                level_sample_controllers();
            if ((sint32)level_timing.vblank_balance >= 10)
            {
                level_timing.vblank_balance -= 20;
                level_send_without_receiver(0x59, 0, 0, 0);
            }
            count = level_timing.remaining_skips - 1;
            level_timing.remaining_skips = count;
        } while ((sint32)count >= 0);
        level_timing.remaining_skips = 0;
    }
    level_draw_scene();
    level_update_voices();
    level_scene_tick_hook();
}

static void level_run_scene_loop(void)
{
    uint32 mode;
    FUNCTION_MARKER(0x800640B4, "LEVEL.BIN");
    if (!level_can_run_scene())
    {
        level_scene_denied();
        return;
    }
outer:;
    if (level_disp.scene_flags & 0xF1)
        goto exit_level;
level_check:;
    if (level_disp.scene_flags & 0xF9)
        goto change_level;
    level_initialize_scene();
    loading_bar(60);
    level_scene_tick_hook();
    loading_bar(180);
life_check:;
    if (level_disp.scene_flags & 0xF5)
        goto level_check;
    if (level_disp.scene_flags & 2)
    {
        PSX_RECT rect = {0, 0, 512, 480};
        level_restart_life();
        ClearImage(&rect, 0, 0, 0);
        DrawSync(0);
    }
    else
    {
        level_start_life();
        loading_bar(241);
    }
    if (level_disp.scene_flags & 0xF7)
        goto life_check;
frame_loop:
    if (!level_update_pause())
    {
        level_run_frame();
        if (level_disp.scene_flags & 0xF5)
            level_process_messages();
    }
    else
    {
        level_update_voices();
    }
    if (!(level_disp.scene_flags & 0xF7))
        goto frame_loop;
    goto life_check;
change_level:;
    if (level_disp.scene_flags & 8)
        mode = 1;
    else if (level_disp.scene_flags & 4)
        mode = 4;
    else
        goto outer;
    level_exit(mode);
    level_disp.scene_flags |= 0x20;
    goto outer;
exit_level:;
    if (level_disp.scene_flags & 1)
    {
        level_before_exit_mode_three();
        mode = 3;
    }
    else if (level_disp.scene_flags & 0x10)
    {
        level_before_exit_mode_four();
        mode = 4;
    }
    else
    {
        if (!(level_disp.scene_flags & 0xC0))
            return;
        mode = 2;
    }
    level_exit(mode);
    level_disp.scene_flags |= 0x60;
}

const uint32 *level_read_scene_point(uint32 object, const uint32 *command, uint32 flags)
{
    uint32 idx, field, property, opcode;
    uint32 link, player;
    uint32 axis_y, axis_z, angular_distance;
    uint16 pos_x, pos_y, pos_z;
    sint16 delta[3];
    sint32 coord, vertical, distance, player_distance, first_angle, angle;
    const SCENE_POINT *point;
    FUNCTION_MARKER(0x8005B32C, "LEVEL.BIN");
    idx = level_anim_operand(1, flags, command[1], object);
    field = level_anim_operand(2, flags, command[2], object);
    if (idx >= level_scene.point_count)
    {
        property = 0xFFFFFFFF;
        goto store_value;
    }
    opcode = (uint8)command[0];
    if (opcode < 1 || opcode > 7)
        return command + 3;
    point = scene_point(idx);
    if (opcode <= 5)
    {
        property = point->properties[opcode - 1];
        goto store_value;
    }
    if (opcode == 6)
    {
        property = resolve_actor_handle(point->actor_handle);
        goto store_value;
    }
    if (point->properties[1])
    {
        link = point->link;
        if ((sint32)link >= 0)
        {
            if (scene_desc(link)->flags & 2)
            {
                property = 0x7FFF;
                goto store_value;
            }
        }
    }
    if (registered_actor_slot(object)->steering.bearing.idx == (sint16)idx)
    {
        const SVECTOR *target = &registered_actor_slot(object)->steering.bearing.pos;
        pos_x = target->vx;
        pos_y = target->vy;
        pos_z = target->vz;
    }
    else
    {
        pos_x = point->pos.vx;
        pos_y = point->pos.vy;
        pos_z = point->pos.vz;
    }
    coord = (sint16)(registered_actor_slot(object)->motion.pos.wrap.x >> 16);
    delta[0] = (sint16)(coord - pos_x);
    coord = (sint16)(registered_actor_slot(object)->motion.pos.wrap.y >> 16);
    delta[1] = (sint16)(coord - pos_y);
    coord = (sint16)(registered_actor_slot(object)->motion.pos.wrap.z >> 16);
    delta[2] = (sint16)(coord - pos_z);
    if ((sint32)point->properties[1] >= 500)
    {
        vertical = delta[1];
        if (vertical < 0)
            vertical = -vertical;
        if (vertical >= 201)
        {
            property = 0x7FFE;
            goto store_value;
        }
        xport_gte_write_control(0, ((uint16)delta[0]) | (uint32)(uint16)delta[1] << 16);
        /* approved legacy repair: unproduced R21 is zero; later GTE observers remain unverified */
        xport_gte_write_control(1, (uint16)delta[2]);
        axis_y = (uint16)point->dir.vy;
        axis_z = (uint16)point->dir.vz;
        xport_gte_write_data(9, ((uint16)point->dir.vx));
        xport_gte_write_data(10, axis_y);
        xport_gte_write_data(11, axis_z);
        xport_gte_execute(0x41E012);
        if ((sint32)xport_gte_read_data(25) >> 12 >= 101)
        {
            property = 0x7FFE;
            goto store_value;
        }
    }
    distance = level_approximate_distance(delta[0], delta[1], delta[2]);
    player = actors.players[0];
    coord = (sint16)(registered_actor_slot(player)->motion.pos.wrap.x >> 16);
    delta[0] = (sint16)(coord - pos_x);
    coord = (sint16)(registered_actor_slot(player)->motion.pos.wrap.y >> 16);
    delta[1] = (sint16)(coord - pos_y);
    coord = (sint16)(registered_actor_slot(player)->motion.pos.wrap.z >> 16);
    delta[2] = (sint16)(coord - pos_z);
    player_distance = level_approximate_distance(delta[0], delta[1], delta[2]);
    if (player_distance < 600)
    {
        property = 0x7FFE;
        goto store_value;
    }
    first_angle = point->dir.vx;
    first_angle = ratan2(first_angle, point->dir.vz);
    angle = (sint16)((uint32)ratan2(delta[0], delta[2]) - (uint32)first_angle);
    if ((sint16)level_wrap_angle(angle) < 0)
        angular_distance = 0 - (uint32)level_wrap_angle(angle);
    else
        angular_distance = level_wrap_angle(angle);
    if (player_distance < (point->properties[3] == 0x10 ? 7000 : 3500) && distance < player_distance && (sint16)angular_distance < 1024)
        property = (sint32)(sint16)angular_distance;
    else
        property = 0x7FFD;
store_value:
    level_set_actor_property(object, field, property);
    return command + 3;
}

const uint32 *level_write_scene_point(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 idx, operand, mode;
    FUNCTION_MARKER(0x8005B7F0, "LEVEL.BIN");
    idx = level_anim_operand(1, flags, command[1], owner);
    operand = level_anim_operand(2, flags, command[2], owner);
    if (idx < level_scene.point_count)
    {
        mode = (uint8)command[0];
        if (mode == 1)
            scene_point(idx)->properties[0] = operand;
        else if (mode == 6)
            scene_point(idx)->actor_handle = operand ? actor_slot_handle(registered_actor_slot(operand)) : 0;
    }
    return command + 3;
}

const uint32 *level_apply_scene_point(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 idx, field, mode, link_enabled, bounds_radius, contact_threshold, bearing_x, bearing_z, yaw, roles;
    sint32 half;
    FUNCTION_MARKER(0x8005B8EC, "LEVEL.BIN");
    idx = level_anim_operand(1, flags, command[1], owner);
    field = level_anim_operand(2, flags, command[2], owner);
    mode = level_anim_operand(3, flags, command[3], owner);
    if (idx >= level_scene.point_count)
        return command + 4;
    link_enabled = scene_point(idx)->properties[1];
    if (link_enabled)
    {
        bounds_radius = (uint16)registered_actor_slot(owner)->steering.bounds_radius;
        half = (sint16)bounds_radius;
        registered_actor_slot(owner)->bounds_radius = (uint16)(half >> 1);
        contact_threshold = (uint16)registered_actor_slot(owner)->steering.contact_threshold;
        half = (sint16)contact_threshold;
        registered_actor_slot(owner)->motion.contact_threshold = (uint16)(half >> 1);
    }
    if (!mode || mode & 1)
    {
        bearing_x = registered_actor_slot(owner)->steering.bearing.pos.vx;
        registered_actor_slot(owner)->motion.pos.wrap.x = bearing_x << 16;
        bearing_z = registered_actor_slot(owner)->steering.bearing.pos.vz;
        registered_actor_slot(owner)->motion.pos.wrap.z = bearing_z << 16;
    }
    if (!mode || mode & 2)
    {
        yaw = scene_point(idx)->yaw;
        yaw <<= 16;
        registered_actor_slot(owner)->motion.rot.wrap.y = yaw;
        level_set_actor_property(owner, field, yaw);
    }
    else if (mode & 4)
    {
        const SCENE_POINT *point = scene_point(idx);
        yaw = ratan2(point->dir.vx, point->dir.vz);
        yaw <<= 16;
        registered_actor_slot(owner)->motion.rot.wrap.y = yaw;
        level_set_actor_property(owner, field, yaw);
    }
    roles = registered_actor_slot(owner)->roles;
    registered_actor_slot(owner)->roles = roles | 0x80;
    return command + 4;
}

const uint32 *level_anim_find_scene_point(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 range, excluded_idx, mask, point_idx;
    FUNCTION_MARKER(0x8005B23C, "LEVEL.BIN");
    range = level_anim_operand(2, flags, command[2], owner);
    excluded_idx = level_anim_operand(3, flags, command[3], owner);
    mask = level_anim_operand(4, flags, command[4], owner);
    level_anim_operand(5, flags, command[5], owner);
    point_idx = level_nearest_scene_point(owner, range, excluded_idx, mask);
    level_set_actor_property(owner, level_anim_operand(1, flags, command[1], owner), point_idx);
    return command + 6;
}

void level_deactivate_scene_desc(SCENE_DESCRIPTOR *packet)
{
    FUNCTION_MARKER(0x80074DC4, "LEVEL.BIN");
    if (packet->identity == 0x3011B913)
        level_defer_height_limit_removal(packet);
}

void level_reset_spawn_queue(void)
{
    FUNCTION_MARKER(0x80074EA8, "LEVEL.BIN");
    level_scene.spawns = (SPAWN_QUEUE){0};
}

void level_spawn_desc(SCENE_DESCRIPTOR *trigger)
{
    uint32 pending = 0;
    FUNCTION_MARKER(0x8007505C, "LEVEL.BIN");
    switch (trigger->kind)
    {
        case 2:
        case 3:
        case 6:
            pending = level_spawn_model_actor(trigger->models[0], trigger);
            break;
        case 4:
            pending = level_spawn_pickup(trigger->models[0], trigger);
            break;
        default:
            break;
    }
    if (pending)
        level_defer_spawn(trigger);
}

static uint32 level_spawn_model_actor(uint32 material_id, SCENE_DESCRIPTOR *trigger)
{
    sint32 material_idx;
    SCENE_MATERIAL *material;
    uint32 object;
    FUNCTION_MARKER(0x80074C54, "LEVEL.BIN");
    material_idx = level_find_material(material_id);
    if (material_idx < 0)
        level_fatal_gradient(2, 24);
    material = level_material_at(material_idx);
    object = level_start_model_actor(material, trigger);
    if (!object)
        return 1;
    level_insert_after_cameras(object);
    trigger->flags |= 1;
    registered_actor_slot(object)->desc = trigger;
    level_send_initialize(object, 0);
    level_place_actor(object, trigger);
    return 0;
}

static uint32 level_spawn_pickup(uint32 pickup_id, SCENE_DESCRIPTOR *trigger)
{
    uint32 object, material;
    sint32 anim;
    FUNCTION_MARKER(0x80074CE8, "LEVEL.BIN");
    object = level_create_desc_pickup(trigger, pickup_id, 0xFFFFFFFF);
    if (!object)
        return 1;
    level_place_actor(object, trigger);
    material = registered_actor_slot(object)->playback.present;
    if (material && registered_actor_slot(object)->playback.material)
    {
        level_build_actor_matrix(object);
        anim = registered_actor_slot(object)->playback.material->initial_anim;
        if (anim >= 0)
        {
            level_start_anim_stream(object, anim, 1, 0);
            level_update_anim_streams(object);
        }
    }
    level_insert_after_cameras(object);
    trigger->flags |= 1;
    registered_actor_slot(object)->desc = trigger;
    level_send_initialize(object, 0);
    return 0;
}

static void level_defer_spawn(SCENE_DESCRIPTOR *trigger)
{
    FUNCTION_MARKER(0x80074EE8, "LEVEL.BIN");
    SPAWN_QUEUE *queue = &level_scene.spawns;
    if (queue->count >= 64)
    {
        level_fatal_gradient(4, 40);
        return;
    }
    ++queue->count;
    queue->descs[queue->tail] = trigger;
    queue->tail = queue->tail + 1 & 63;
}

void level_retry_pending_spawns(void)
{
    FUNCTION_MARKER(0x80075034, "LEVEL.BIN");
    while (level_retry_spawn())
    {
    }
}

uint32 level_retry_spawn(void)
{
    FUNCTION_MARKER(0x80074F9C, "LEVEL.BIN");
    SPAWN_QUEUE *queue = &level_scene.spawns;
    uint32 count = queue->count;
    if (!count)
        return 0;
    SCENE_DESCRIPTOR *desc = queue->descs[queue->head];
    queue->descs[queue->head] = 0;
    queue->head = queue->head + 1 & 63;
    queue->count = count - 1;
    if (count == 1)
    {
        queue->head = 0;
        queue->tail = 0;
    }
    level_spawn_desc(desc);
    return queue->count < count;
}

void level_place_actor(uint32 object, SCENE_DESCRIPTOR *desc)
{
    uint32 x, y, z;
    FUNCTION_MARKER(0x80074AD8, "LEVEL.BIN");
    if (desc)
    {
        registered_actor_slot(object)->motion.rot.wrap.x = (uint32)(sint16)(uint16)desc->placement.rot.x << 16;
        registered_actor_slot(object)->motion.rot.wrap.y = (uint32)(sint16)(uint16)desc->placement.rot.y << 16;
        registered_actor_slot(object)->motion.rot.wrap.z = (uint32)(sint16)(uint16)desc->placement.rot.z << 16;
        registered_actor_slot(object)->motion.pos.wrap.x = (uint32)(sint16)(uint16)desc->placement.pos.x << 16;
        registered_actor_slot(object)->motion.pos.wrap.y = (uint32)(sint16)(uint16)desc->placement.pos.y << 16;
        registered_actor_slot(object)->motion.pos.wrap.z = (uint32)(sint16)(uint16)desc->placement.pos.z << 16;
        x = registered_actor_slot(object)->motion.pos.wrap.x;
        y = registered_actor_slot(object)->motion.pos.wrap.y;
        z = registered_actor_slot(object)->motion.pos.wrap.z;
        registered_actor_slot(object)->motion.frame_pos.wrap.x = x;
        registered_actor_slot(object)->motion.frame_pos.wrap.y = y;
        registered_actor_slot(object)->motion.frame_pos.wrap.z = z;
    }
    else
    {
        registered_actor_slot(object)->motion.pos.wrap.z = 0;
        registered_actor_slot(object)->motion.pos.wrap.y = 0;
        registered_actor_slot(object)->motion.pos.wrap.x = 0;
        registered_actor_slot(object)->motion.rot.wrap.z = 0;
        registered_actor_slot(object)->motion.rot.wrap.y = 0;
        registered_actor_slot(object)->motion.rot.wrap.x = 0;
    }
    x = registered_actor_slot(object)->motion.pos.wrap.x;
    y = registered_actor_slot(object)->motion.pos.wrap.y;
    z = registered_actor_slot(object)->motion.pos.wrap.z;
    registered_actor_slot(object)->motion.prev_pos.wrap.x = x;
    registered_actor_slot(object)->motion.prev_pos.wrap.y = y;
    registered_actor_slot(object)->motion.prev_pos.wrap.z = z;
}

void level_activate_scene_desc(SCENE_DESCRIPTOR *desc)
{
    FUNCTION_MARKER(0x80074E10, "LEVEL.BIN");
    if (desc->identity == 0x4D078F23)
        level_request_compartments(desc);
    else if (desc->identity < 0x4D078F24)
    {
        if (desc->identity != 0x271BD574 && desc->identity == 0x3011B913)
            level_spawn_actor(0x4C, desc);
    }
    else if (desc->identity == 0xD1BA7D1E)
        level_disp.scene_flags |= 0x24;
}

uint32 level_spawn_actor(uint32 type, SCENE_DESCRIPTOR *desc)
{
    uint32 scene;
    FUNCTION_MARKER(0x80074BB8, "LEVEL.BIN");
    if (desc->flags & 1)
        return 0;
    scene = level_start_typed_actor(type, desc);
    if (!scene)
        return 0;
    level_insert_after_cameras(scene);
    desc->flags |= 1;
    registered_actor_slot(scene)->desc = desc;
    if (desc->kind)
        level_send_initialize(scene, 0);
    level_place_actor(scene, desc);
    return scene;
}
