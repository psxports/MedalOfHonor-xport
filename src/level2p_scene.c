#include "level2p_scene.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "actors.h"
#include "assets.h"
#include "audio.h"
#include "callbacks.h"
#include "controls.h"
#include "diagnostics.h"
#include "game_main.h"
#include "graphics.h"
#include "hud.h"
#include "level2p_actors.h"
#include "level2p_animation.h"
#include "level2p_body.h"
#include "level2p_contacts.h"
#include "level2p_controls.h"
#include "level2p_display.h"
#include "level2p_effects.h"
#include "level2p_hud.h"
#include "level2p_match.h"
#include "level2p_messages.h"
#include "level2p_models.h"
#include "level2p_music.h"
#include "level2p_pickups.h"
#include "level2p_steering.h"
#include "level2p_terrain.h"
#include "level2p_world.h"
#include "models.h"
#include "render.h"
#include "shell_session.h"
#include "sound.h"
#include "terrain.h"
#include "triangles.h"

static void multiplayer_initialize_scene(void);
static uint32 multiplayer_can_run_scene(void);
static void multiplayer_scene_denied(void);
static uint32 multiplayer_spawn_model_actor(uint32 material_id, SCENE_DESCRIPTOR *desc);
static uint32 multiplayer_spawn_pickup(uint32 pickup_id, SCENE_DESCRIPTOR *desc);
static void multiplayer_defer_spawn(SCENE_DESCRIPTOR *desc);

static void multiplayer_vblank(void)
{
    uint32 front_idx;
    FUNCTION_MARKER(0x8008D008, "LEVEL2P.BIN");
    level_timing.vblank_balance += 1;
    if (level_disp.swap_complete == 0 && level_disp.swap_armed & 1)
    {
        level_disp.swap_complete = 1;
        level_disp.swap_armed = 0;
        front_idx = level_disp.front_idx;
        front_idx = front_idx == 0;
        level_disp.front_idx = front_idx;
        multiplayer_present(&level_disp.disp[front_idx]);
    }
}

static void multiplayer_service_frame(void)
{
    uint32 phase;
    FUNCTION_MARKER(0x8008CD00, "LEVEL2P.BIN");
    phase = level_disp.service_phase;
    if (phase == 0)
        multiplayer_process_message();
    else if (phase == 1)
    {
        multiplayer_process_message();
        multiplayer_retry_spawn();
    }
    else
    {
        if (phase == 2)
        {
            multiplayer_process_message();
            multiplayer_sweep_actor_slots();
        }
        if (phase == 2 || phase == 3)
        {
            multiplayer_process_message();
            multiplayer_update_compartments();
        }
        level_disp.service_phase = 0xFFFFFFFF;
    }
    level_disp.service_phase += 1;
}

static void multiplayer_service_idle(void)
{
    FUNCTION_MARKER(0x8008CDBC, "LEVEL2P.BIN");
    if (level_disp.idle_phase == 0)
        multiplayer_process_messages();
    else if (level_disp.idle_phase == 1)
        multiplayer_retry_pending_spawns();
    else if (level_disp.idle_phase == 2)
        multiplayer_service_frame();
    else
        level_disp.idle_phase = 0xFFFFFFFF;
    level_disp.idle_phase += 1;
}

void multiplayer_wait_for_frame(void)
{
    uint32 tick, phase, elapsed, front_idx;
    FUNCTION_MARKER(0x8008CE50, "LEVEL2P.BIN");
    level_disp.swap_complete = 0;
    level_disp.swap_armed = 1;
    multiplayer_service_frame();
    tick = VSync(-1);
    if (level_disp.prev_vblank == tick)
    {
        do
        {
            multiplayer_service_idle();
            tick = VSync(-1);
        } while (level_disp.prev_vblank == tick);
    }
    if (level_disp.prev_vblank == tick - 1)
    {
        do
        {
            multiplayer_service_frame();
            tick = VSync(-1);
        } while (level_disp.prev_vblank == tick - 1);
    }
    phase = level_disp.skip_phase;
    phase = 1 - phase;
    elapsed = (sint32)(tick - level_disp.prev_vblank + phase) >> 1;
    level_disp.skip_phase = phase;
    level_timing.remaining_skips = (sint32)elapsed > 0 ? elapsed - 1 : 0;
    level_disp.swap_armed = 0;
    if (!level_disp.swap_complete)
    {
        front_idx = level_disp.front_idx;
        level_disp.swap_complete = 1;
        front_idx = front_idx == 0;
        level_disp.front_idx = front_idx;
        multiplayer_present(&level_disp.disp[front_idx]);
    }
    front_idx = level_disp.front_idx;
    game_put_draw_env(&level_disp.draw[front_idx * 2]);
    level_disp.prev_vblank = tick;
}

void multiplayer_vsync_callback(void)
{
    if (active_module != 2)
        runtime_error("Expired LEVEL2P VBlank callback", 0x8008D008);
    multiplayer_vblank();
}

static void debug_triangle_input(TSP_REGION *region, uint32 pair, uint16 third_index)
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

static uint32 debug_triangle_visible(uint32 flags, uint32 width, uint32 height, uint32 near_plane, uint32 proj[3], uint32 *depth_out)
{
    uint32 depth, near_depth, mask = 0, code0, code1, code2;
    sint32 a, b, c, minimum, maximum, x0, y0, x1, y1, x2, y2;
    if ((sint32)flags < 0 && flags & 0x7FF98000 || (sint32)xport_gte_read_data(24) <= 0)
        return 0;
    proj[0] = xport_gte_read_data(12);
    proj[1] = xport_gte_read_data(13);
    proj[2] = xport_gte_read_data(14);
    a = xport_gte_read_data(17);
    b = xport_gte_read_data(18);
    c = xport_gte_read_data(19);
    minimum = a < b ? a : b;
    if (c < minimum)
        minimum = c;
    maximum = a < b ? b : a;
    if (maximum < c)
        maximum = c;
    depth = (sint32)((uint32)maximum * 3 + (uint32)minimum) >> 4;
    near_depth = near_plane << 2;
    if (a < (sint32)near_depth)
    {
        mask |= 1;
        if (a < 200)
            mask |= 8;
    }
    if (b < (sint32)near_depth)
    {
        mask |= 2;
        if (b < 200)
            mask |= 16;
    }
    if (c < (sint32)near_depth)
    {
        mask |= 4;
        if (c < 200)
            mask |= 32;
    }
    if ((sint32)depth < 16)
    {
        a = xport_gte_read_data(17);
        b = xport_gte_read_data(18);
        c = xport_gte_read_data(19);
        maximum = a < b ? b : a;
        if (maximum < c)
            maximum = c;
        if (maximum < 10)
            return 0;
    }
    if (depth >> 2 >= 512)
        return 0;
    x0 = (sint16)proj[0];
    y0 = (sint16)(proj[0] >> 16);
    x1 = (sint16)proj[1];
    *depth_out = depth;
    y1 = (sint16)(proj[1] >> 16);
    x2 = (sint16)proj[2];
    y2 = (sint16)(proj[2] >> 16);
    code0 = effect_clip_code(x0, y0, (sint32)width, (sint32)height);
    if (code0)
    {
        code1 = effect_clip_code(x1, y1, (sint32)width, (sint32)height);
        if (code1)
        {
            code2 = effect_clip_code(x2, y2, (sint32)width, (sint32)height);
            if (code2 && code0 & code1 & code2)
                return 0;
        }
    }
    return mask ? mask << 1 : 1;
}

static void debug_triangle_color(LINE_G4 *line, const TSP_NODE *node, uint32 mode, uint32 idx)
{
    uint32 i, bits, wanted, found = 0, bit = 0, sel = 0, quotient, remainder, color;
    if (mode == 1)
    {
        line->p[0].rgbc.rgbc = 0;
        line->p[1].rgbc.rgbc = 0;
        line->p[2].rgbc.rgbc = 0;
        line->p[3].rgbc.rgbc = 0;
        if (idx == 0 || idx == 3)
            for (i = 0; i < 4; ++i)
            {
                line->p[i].rgbc.r = 255;
            }
        if (idx == 1 || idx == 3)
            for (i = 0; i < 4; ++i)
            {
                line->p[i].rgbc.g = 255;
            }
        if (idx == 2)
            for (i = 0; i < 4; ++i)
            {
                line->p[i].rgbc.b = 255;
            }
        return;
    }
    bits = mode == 2 ? node->visibility : node->regions;
    color = 0xFFFFFF00;
    if (bits)
    {
        wanted = (level_timing.ticks >> 5 & 31) + 1;
        do
        {
            if (bits & 1u << bit)
            {
                ++found;
                sel = bit;
            }
            bit = bit + 1 & 31;
        } while (found < wanted);
        line->p[0].rgbc.r = (uint8)sel;
        line->p[0].rgbc.code = (uint8)0;
        quotient = (sel + 1) / 6;
        remainder = (sel + 1) % 6;
        line->p[0].rgbc.b = (uint8)(quotient * 51);
        line->p[0].rgbc.g = (uint8)(remainder * 51);
        color = line->p[0].rgbc.rgbc;
        if (color != sel + ((remainder * 51) << 8) + ((quotient * 51) << 16))
            fputs("Color mismatch  ", stdout);
    }
    line->p[0].rgbc.rgbc = color;
    line->p[1].rgbc.rgbc = color;
    line->p[2].rgbc.rgbc = color;
    line->p[3].rgbc.rgbc = color;
}

uint32 multiplayer_draw_debug_triangles(uint32 cursor, uint32 limit, TSP_REGION *region, uint32 *ordering_table, uint32 idx)
{
    const TSP_FACE *triangle;
    uint32 proj[3], cur_pair;
    uint16 cur_vertex2;
    uint32 total, row = 0, near_depth, width, height, remaining;
    const TSP_NODE *node;
    uint32 start_xy, pair, z, flags, packet_tag, prev_head, depth, *slot;
    FUNCTION_MARKER(0x80088818, "LEVEL2P.BIN");
    total = terrain.count;
    near_depth = terrain.near_depth;
    width = level_disp.clip_width;
    height = level_disp.clip_height;
    model_sort_word = actors.light;
    /* the compartment renderer has already reserved a full line */
    while (row < total && cursor < limit)
    {
        node = terrain.leaves[row];
        triangle = node->faces;
        pair = triangle->vertex[0] | (uint32)triangle->vertex[1] << 16;
        z = (sint16)triangle->vertex[2];
        xport_gte_read_control(31);
        debug_triangle_input(region, pair, (uint16)z);
        remaining = node->face_count;
        xport_gte_execute(0x280030);
        while ((sint32)remaining > 0 && cursor < limit)
        {
            --remaining;
            cur_pair = pair;
            cur_vertex2 = (uint16)z;
            if ((sint32)remaining > 0)
                ++triangle;
            flags = xport_gte_read_control(31);
            xport_gte_execute(0x1400006);
            pair = triangle->vertex[0] | (uint32)triangle->vertex[1] << 16;
            z = (sint16)triangle->vertex[2];
            debug_triangle_input(region, pair, (uint16)z);
            if (!debug_triangle_visible(flags, width, height, near_depth, proj, &depth))
            {
                xport_gte_execute(0x280030);
                continue;
            }
            tsp_vertex(region, ((uint16)cur_pair));
            tsp_vertex(region, cur_pair >> 16);
            tsp_vertex(region, cur_vertex2);
            start_xy = proj[0];
            LINE_G4 *line = packet_span(cursor, sizeof(*line));
            line->p[0].xy.xy = start_xy;
            line->p[3].xy.xy = start_xy;
            line->p[1].xy.xy = proj[1];
            line->p[2].xy.xy = proj[2];
            debug_triangle_color(line, node, terrain.debug_mode, idx);
            slot = ordering_table + (depth >> 2);
            packet_tag = line->tag;
            prev_head = *slot;
            line->tag = packet_tag & 0xFF000000 | prev_head;
            *slot = gpu_packet_link((uintptr)line);
            xport_gte_execute(0x280030);
            setLineG4(line);
            cursor += 40;
        }
        ++row;
    }
    return cursor;
}

void multiplayer_fatal_gradient(uint32 category, uint32 code)
{
    FUNCTION_MARKER(0x800885B8, "LEVEL2P.BIN");
    fatal_gradient_scr(category, code);
}

static uint32 multiplayer_upload_return_images(const uint8 *tim_data, uint32 readable_bytes)
{
    FUNCTION_MARKER(0x80085AD0, "LEVEL2P.BIN");
    return upload_tim_sequence(tim_data, readable_bytes, NULL);
}

static sint32 multiplayer_load_return_image(const char *filename)
{
    uint32 bytes;
    FUNCTION_MARKER(0x80085B88, "LEVEL2P.BIN");
    uint8 *tim_data = read_asset_bytes(filename, &bytes);
    if (!tim_data)
    {
        fputs("Unable to load texture!\n", stdout);
        return -1;
    }
    uint32 upload_status = multiplayer_upload_return_images(tim_data, bytes);
    DrawSync(0);
    free(tim_data);
    return upload_status;
}

void multiplayer_show_return_scr(uint32 mode)
{
    PSX_RECT area = {0, 0, 512, 240}, rect;
    uint32 r, g, b;
    sint32 load_status = 0;
    FUNCTION_MARKER(0x8005F548, "LEVEL2P.BIN");
    DrawSync(0);
    multiplayer_fade_scr(512, 240, 5, 1, 0, 0);
    mode &= 0xFF;
    if (mode == 2)
    {
        load_status = multiplayer_load_return_image("\\return.tim");
        loading_colors.to_shell[0] = 0x4F;
        loading_colors.to_shell[1] = 0x4C;
        loading_colors.to_shell[2] = 0x5E;
    }
    else if (mode == 4)
    {
        if (!level_text.primary_complete)
        {
            load_status = multiplayer_load_return_image("\\failure.tim");
            loading_colors.to_shell[0] = 0xA3;
            loading_colors.to_shell[1] = 0x3F;
            loading_colors.to_shell[2] = 0x30;
        }
        else if (level_parameters.mission == 9 && level_parameters.stage == 4)
        {
            load_status = multiplayer_load_return_image("\\victory.tim");
            loading_colors.to_shell[0] = 0x9B;
            loading_colors.to_shell[1] = 0x60;
            loading_colors.to_shell[2] = 0x27;
        }
        else
        {
            load_status = multiplayer_load_return_image("\\success.tim");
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

void multiplayer_exit(uint32 mode)
{
    FUNCTION_MARKER(0x8005D790, "LEVEL2P.BIN");
    level_parameters.mode = (uint8)mode;
    mode &= 0xFF;
    switch (mode)
    {
        case 1:
            shell_session.flow = 3;
            multiplayer_exit_mode_one_or_four();
            break;
        case 2:
            shell_session.flow = 1;
            break;
        case 3:
            shell_session.flow = 2;
            break;
        case 4:
            shell_session.flow = 0;
            multiplayer_exit_mode_one_or_four();
            break;
    }
    multiplayer_stop_music();
    multiplayer_unload_scene(mode);
    multiplayer_shutdown();
}

void multiplayer_before_exit_mode_three(void)
{
    FUNCTION_MARKER(0x80089E74, "LEVEL2P.BIN");
}

void multiplayer_before_exit_mode_four(void)
{
    FUNCTION_MARKER(0x80089E7C, "LEVEL2P.BIN");
}

static void multiplayer_reset_graphics(void)
{
    FUNCTION_MARKER(0x8005CB80, "LEVEL2P.BIN");
    ResetGraph(3);
    SetGraphDebug(0);
}

void multiplayer_shutdown(void)
{
    FUNCTION_MARKER(0x8005CC20, "LEVEL2P.BIN");
    printf("Stopping root counter...\n");
    psx_root_counter_stop(0xF2000002);
    printf("Disabling debug counter event...\n");
    DisableEventPSX(0);
    printf("Resetting GPU...\n");
    ResetGraph(3);
    printf("Stopping callbacks...\n");
    StopCallback();
    printf("Closing resource files...\n");
    reset_asset_reader();
    multiplayer_stop_controllers();
    SpuQuit();
    VSync(0);
    VSync(0);
    printf("Done shutting down.\n");
}

void multiplayer_initialize_services(void)
{
    FUNCTION_MARKER(0x8005CBB8, "LEVEL2P.BIN");
    multiplayer_reset_deferred_releases();
    multiplayer_init_controllers();
    multiplayer_set_viewport_height();
    multiplayer_reset_graphics();
    multiplayer_initialize_files();
    multiplayer_initialize_audio();
    multiplayer_clear_text();
    multiplayer_init_health_ring(0);
    multiplayer_init_health_ring(1);
    multiplayer_log_control_layouts();
}

static void multiplayer_run_frame(void)
{
    uint32 frame, gate, reading, count, player, mode;
    FUNCTION_MARKER(0x8005CCF4, "LEVEL2P.BIN");
    gate = level_audio.paused_clock;
    level_timing.frames += 1;
    if (!gate)
    {
        if (!((sint8)level_files.streams[0].active))
        {
            reading = compartments.reading;
            if (reading != 0xFFFFFFFF)
                multiplayer_finish_compartment_read(reading);
        }
        music_stream_poll();
        if (level_audio.transfer_pending)
            music_upload_pending();
    }
    multiplayer_tick_deferred_releases();
    multiplayer_sample_controllers();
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
            multiplayer_process_voice_queue();
            if ((sint32)count > 0)
                multiplayer_sample_controllers();
            --count;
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
            multiplayer_process_voice_queue();
            frame = level_timing.ticks;
            player = actor_id(actors.head);
            level_timing.ticks = frame + 1;
            multiplayer_update_actor_list(player);
            multiplayer_process_actor_contacts(actor_id(actors.head));
            multiplayer_update_text();
            if ((sint32)level_timing.remaining_skips > 0)
                multiplayer_sample_controllers();
            if ((sint32)level_timing.vblank_balance >= 10)
            {
                level_timing.vblank_balance -= 20;
                multiplayer_send_without_receiver(0x59, 0, 0, 0);
            }
            count = level_timing.remaining_skips;
            --count;
            level_timing.remaining_skips = count;
        } while ((sint32)count >= 0);
        mode = multiplayer_match.finished;
        level_timing.remaining_skips = 0;
        if (mode)
        {
            if (level_input.ports[0].buttons & 0x100)
                multiplayer_request_exit();
            else
            {
                if (((uint8)(level_input.ports[1].buttons >> 8)) & 1)
                    multiplayer_request_exit();
            }
        }
        else
        {
            if (multiplayer_match.limits.time_limit != 0xFFFFFFFF)
            {
                if (level_timing.ticks >= multiplayer_match.limits.time_limit)
                    multiplayer_finish_match();
            }
        }
    }
    multiplayer_draw_scene();
    multiplayer_update_voices();
    multiplayer_scene_tick_hook();
}

void multiplayer_run_scene_loop(void)
{
    uint32 mode;
    FUNCTION_MARKER(0x8005F088, "LEVEL2P.BIN");
    /* the original A0 value30 is not consumed by 89E84 */
    if (!multiplayer_can_run_scene())
    {
        multiplayer_scene_denied();
        return;
    }
    if (level_disp.scene_flags & 0xF1)
        goto finish;
scene_check:;
    if (level_disp.scene_flags & 0xF9)
        goto scene_finished;
    multiplayer_initialize_scene();
    multiplayer_scene_tick_hook();
    multiplayer_queue_start_voices();
    if (level_disp.scene_flags & 0xF5)
        goto scene_check;
life:;
    if (level_disp.scene_flags & 2)
        multiplayer_respawn_flagged_players();
    else
        multiplayer_start_life();
frame_check:;
    if (!(level_disp.scene_flags & 0xF7))
    {
        if (multiplayer_update_pause())
            multiplayer_update_voices();
        else
        {
            multiplayer_run_frame();
            if (level_disp.scene_flags & 0xF5)
                multiplayer_process_messages();
        }
        goto frame_check;
    }
    if (!(level_disp.scene_flags & 0xF5))
        goto life;
    goto scene_check;
scene_finished:;
    mode = 0;
    if (level_disp.scene_flags & 8)
        mode = 1;
    else if (level_disp.scene_flags & 4)
        mode = 4;
    if (mode)
    {
        multiplayer_exit(mode);
        level_disp.scene_flags |= 0x20;
    }
    if (!(level_disp.scene_flags & 0xF1))
        goto scene_check;
finish:;
    if (level_disp.scene_flags & 1)
    {
        multiplayer_before_exit_mode_three();
        mode = 3;
    }
    else if (level_disp.scene_flags & 0x10)
    {
        multiplayer_before_exit_mode_four();
        mode = 4;
    }
    else if (level_disp.scene_flags & 0xC0)
        mode = 2;
    else
        return;
    multiplayer_exit(mode);
    level_disp.scene_flags |= 0x60;
}

static void multiplayer_initialize_scene(void)
{
    uint32 mission, level;
    FUNCTION_MARKER(0x8005D944, "LEVEL2P.BIN");
    fputs("InitLevel()...\n", stdout);
    mission = level_parameters.mission;
    level = level_parameters.stage;
    level_timing.frames = 0;
    level_timing.ticks = 0;
    multiplayer_load_scene(mission, level);
    level_disp.draw[0].isbg = 1;
    level_disp.draw[2].isbg = 1;
    level_disp.draw[0].dtd = 1;
    level_disp.draw[2].dtd = 1;
    level_disp.draw[1].isbg = 1;
    level_disp.draw[3].isbg = 1;
    level_disp.draw[1].dtd = 1;
    level_disp.draw[3].dtd = 1;
    level_disp.scene_flags &= 0xFFFFFFFB;
    multiplayer_set_clear_color();
    level_disp.scene_flags &= 0xFFFFFEFF;
    multiplayer_set_motion_impulse(0);
    multiplayer_set_match_limits();
}

static uint32 multiplayer_can_run_scene(void)
{
    FUNCTION_MARKER(0x80089E84, "LEVEL2P.BIN");
    return 1;
}

static void multiplayer_scene_denied(void)
{
    FUNCTION_MARKER(0x80089E8C, "LEVEL2P.BIN");
}

const uint32 *multiplayer_anim_find_scene_point(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 range, excluded_idx, mask, point_idx;
    FUNCTION_MARKER(0x80058C78, "LEVEL2P.BIN");
    range = multiplayer_anim_operand(2, flags, command[2], owner);
    excluded_idx = multiplayer_anim_operand(3, flags, command[3], owner);
    mask = multiplayer_anim_operand(4, flags, command[4], owner);
    multiplayer_anim_operand(5, flags, command[5], owner);
    point_idx = multiplayer_nearest_scene_point(owner, range, excluded_idx, mask);
    multiplayer_set_actor_property(owner, multiplayer_anim_operand(1, flags, command[1], owner), point_idx);
    return command + 6;
}

static uint32 saved_pos_delta(uint32 object, const uint32 pos[2], sint16 vector[3], uint32 pos_x_first)
{
    uint32 actor_x, actor_y, actor_z, saved_x, dy;
    if (pos_x_first)
    {
        saved_x = (uint16)pos[0];
        actor_x = (uint32)(sint16)(registered_actor_slot(object)->motion.pos.wrap.x >> 16);
    }
    else
    {
        actor_x = (uint32)(sint16)(registered_actor_slot(object)->motion.pos.wrap.x >> 16);
        saved_x = (uint16)pos[0];
    }
    vector[0] = (sint16)(actor_x - saved_x);
    actor_y = (uint32)(sint16)(registered_actor_slot(object)->motion.pos.wrap.y >> 16);
    dy = actor_y - (pos[0] >> 16);
    vector[1] = (sint16)dy;
    actor_z = (uint32)(sint16)(registered_actor_slot(object)->motion.pos.wrap.z >> 16);
    vector[2] = (sint16)(actor_z - (uint32)((uint16)pos[1]));
    return dy;
}

const uint32 *multiplayer_read_scene_point(uint32 owner, const uint32 *command, uint32 flags)
{
    sint16 vector[3];
    uint32 pos[2];
    uint32 idx, field, mode, property, actor_handle, desc_idx, desc_flags, bearing_idx, dy;
    uint32 y, z, heading, delta, sign, angle;
    sint32 owner_distance, first_distance, minimum;
    const SCENE_POINT *point;
    FUNCTION_MARKER(0x80058D68, "LEVEL2P.BIN");
    idx = multiplayer_anim_operand(1, flags, command[1], owner);
    field = multiplayer_anim_operand(2, flags, command[2], owner);
    if (idx >= level_scene.point_count)
    {
        property = 0xFFFFFFFF;
        goto store_value;
    }
    mode = (uint8)command[0];
    if (mode < 1 || mode > 7)
        return command + 3;
    point = scene_point(idx);
    if (mode <= 5)
    {
        property = point->properties[mode - 1];
        goto store_value;
    }
    if (mode == 6)
    {
        actor_handle = point->actor_handle;
        property = 0;
        if (actor_handle)
            property = actor_id(actor_slot(actor_handle & 0xFFFF));
        goto store_value;
    }
    if (point->properties[1])
    {
        desc_idx = point->link;
        if ((sint32)desc_idx >= 0)
        {
            desc_flags = scene_desc(desc_idx)->flags;
            if (desc_flags & 2)
            {
                property = 0x7FFF;
                goto store_value;
            }
        }
    }
    bearing_idx = registered_actor_slot(owner)->steering.bearing.idx;
    if ((sint32)bearing_idx == (sint16)idx)
    {
        memcpy(pos, &registered_actor_slot(owner)->steering.bearing.pos, sizeof(pos));
    }
    else
    {
        memcpy(pos, &point->pos, sizeof(pos));
    }
    dy = saved_pos_delta(owner, pos, vector, 0);
    if ((sint32)point->properties[1] >= 500)
    {
        dy = (sint32)(sint16)dy;
        if ((sint32)dy < 0)
            dy = 0 - dy;
        if (dy >= 201)
        {
            property = 0x7FFE;
            goto store_value;
        }
        xport_gte_write_control(0, (uint16)vector[0] | (uint32)(uint16)vector[1] << 16);
        /* approved legacy repair: define the private row coefficient R21 */
        xport_gte_write_control(1, (uint16)vector[2]);
        y = (uint16)point->dir.vy;
        z = (uint16)point->dir.vz;
        xport_gte_write_data(9, ((uint16)point->dir.vx));
        xport_gte_write_data(10, y);
        xport_gte_write_data(11, z);
        xport_gte_execute(0x41E012);
        if ((sint32)xport_gte_read_data(25) >> 12 >= 101)
        {
            property = 0x7FFE;
            goto store_value;
        }
    }
    owner_distance = multiplayer_approximate_distance(vector[0], vector[1], vector[2]);
    saved_pos_delta(actors.players[0], pos, vector, 1);
    first_distance = multiplayer_approximate_distance(vector[0], vector[1], vector[2]);
    if (first_distance < 600)
    {
        property = 0x7FFE;
        goto store_value;
    }
    saved_pos_delta(actors.players[1], pos, vector, 1);
    minimum = multiplayer_approximate_distance(vector[0], vector[1], vector[2]);
    if (first_distance < minimum)
        minimum = first_distance;

    heading = ratan2(point->dir.vx, point->dir.vz);
    delta = (sint32)(sint16)(ratan2(vector[0], vector[2]) - heading);
    sign = multiplayer_wrap_angle(delta);
    angle = multiplayer_wrap_angle(delta);
    if ((sint16)sign < 0)
        angle = 0 - angle;
    property = 0x7FFD;
    if (minimum < (point->properties[3] == 16 ? 7000 : 3500) && owner_distance < minimum && (sint16)angle < 1024)
        property = (sint32)(sint16)angle;
store_value:
    multiplayer_set_actor_property(owner, field, property);
    return command + 3;
}

const uint32 *multiplayer_write_scene_point(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 idx, operand, mode;
    FUNCTION_MARKER(0x80059288, "LEVEL2P.BIN");
    idx = multiplayer_anim_operand(1, flags, command[1], owner);
    operand = multiplayer_anim_operand(2, flags, command[2], owner);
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

const uint32 *multiplayer_apply_scene_point(uint32 owner, const uint32 *command, uint32 flags)
{
    uint32 idx, field, mode, link_enabled, bounds_radius, contact_threshold, bearing_x, bearing_z, yaw, roles;
    sint32 half;
    FUNCTION_MARKER(0x80059384, "LEVEL2P.BIN");
    idx = multiplayer_anim_operand(1, flags, command[1], owner);
    field = multiplayer_anim_operand(2, flags, command[2], owner);
    mode = multiplayer_anim_operand(3, flags, command[3], owner);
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
        multiplayer_set_actor_property(owner, field, yaw);
    }
    else if (mode & 4)
    {
        const SCENE_POINT *point = scene_point(idx);
        yaw = ratan2(point->dir.vx, point->dir.vz);
        yaw <<= 16;
        registered_actor_slot(owner)->motion.rot.wrap.y = yaw;
        multiplayer_set_actor_property(owner, field, yaw);
    }
    roles = registered_actor_slot(owner)->roles;
    registered_actor_slot(owner)->roles = roles | 0x80;
    return command + 4;
}

uint32 multiplayer_retry_spawn(void)
{
    FUNCTION_MARKER(0x8006F2D0, "LEVEL2P.BIN");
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
    multiplayer_spawn_desc(desc);
    return queue->count < count;
}

void multiplayer_retry_pending_spawns(void)
{
    FUNCTION_MARKER(0x8006F368, "LEVEL2P.BIN");
    while (multiplayer_retry_spawn())
    {
    }
}

void multiplayer_deactivate_scene_desc(SCENE_DESCRIPTOR *desc)
{
    FUNCTION_MARKER(0x8006F0F8, "LEVEL2P.BIN");
    if (desc->identity != 0x8877B646 && desc->identity < 0x8877B646 && desc->identity == 0x3011B913)
        multiplayer_defer_height_limit_removal(desc);
}

void multiplayer_activate_scene_desc(SCENE_DESCRIPTOR *desc)
{
    FUNCTION_MARKER(0x8006F144, "LEVEL2P.BIN");
    if (desc->identity == 0x4D078F23)
        multiplayer_request_compartments(desc);
    else if (desc->identity < 0x4D078F23)
    {
        if (desc->identity != 0x271BD574 && desc->identity == 0x3011B913)
            multiplayer_spawn_actor(0x4C, desc);
    }
    else if (desc->identity == 0xD1BA7D1E)
    {
        level_disp.scene_flags |= 0x24;
    }
}

uint32 multiplayer_spawn_actor(uint32 kind, SCENE_DESCRIPTOR *desc)
{
    uint32 owner;
    FUNCTION_MARKER(0x8006EF50, "LEVEL2P.BIN");
    /* TODO: Original descriptor and resource pointers are unchecked */
    if (desc->flags & 1)
        return 0;
    owner = multiplayer_start_typed_actor(kind, desc);
    if (!owner)
        return 0;
    multiplayer_insert_after_cameras(owner);
    desc->flags |= 1;
    registered_actor_slot(owner)->desc = desc;
    if (desc->kind)
        multiplayer_send_initialize(owner, 0);
    multiplayer_place_actor(owner, desc);
    return owner;
}

void multiplayer_reset_spawn_queue(void)
{
    FUNCTION_MARKER(0x8006F1DC, "LEVEL2P.BIN");
    level_scene.spawns = (SPAWN_QUEUE){0};
}

void multiplayer_spawn_desc(SCENE_DESCRIPTOR *desc)
{
    uint32 pending = 0;
    FUNCTION_MARKER(0x8006F390, "LEVEL2P.BIN");
    switch (desc->kind)
    {
        case 2:
        case 3:
        case 6:
            pending = multiplayer_spawn_model_actor(desc->models[0], desc);
            break;
        case 4:
            pending = multiplayer_spawn_pickup(desc->models[0], desc);
            break;
        default:
            break;
    }
    if (pending)
        multiplayer_defer_spawn(desc);
}

static uint32 multiplayer_spawn_model_actor(uint32 material_id, SCENE_DESCRIPTOR *desc)
{
    SCENE_MATERIAL *material;
    uint32 owner;
    sint32 idx;
    FUNCTION_MARKER(0x8006EFEC, "LEVEL2P.BIN");
    idx = multiplayer_find_material(material_id);
    if (idx < 0)
        multiplayer_fatal_gradient(2, 0x18);
    material = multiplayer_material_at(idx);
    owner = multiplayer_start_model_actor(material, desc);
    if (!owner)
        return 1;
    multiplayer_insert_after_cameras(owner);
    desc->flags |= 1;
    registered_actor_slot(owner)->desc = desc;
    multiplayer_send_initialize(owner, 0);
    multiplayer_place_actor(owner, desc);
    return 0;
}

static uint32 multiplayer_spawn_pickup(uint32 pickup_id, SCENE_DESCRIPTOR *desc)
{
    uint32 owner;
    FUNCTION_MARKER(0x8006F080, "LEVEL2P.BIN");
    owner = multiplayer_create_weapon_set_pickup(desc, pickup_id, 0xFFFFFFFF);
    if (owner)
    {
        multiplayer_place_actor(owner, desc);
        multiplayer_insert_after_cameras(owner);
        desc->flags |= 1;
        registered_actor_slot(owner)->desc = desc;
        multiplayer_send_initialize(owner, 0);
    }
    return 0;
}

static void multiplayer_defer_spawn(SCENE_DESCRIPTOR *desc)
{
    FUNCTION_MARKER(0x8006F21C, "LEVEL2P.BIN");
    SPAWN_QUEUE *queue = &level_scene.spawns;
    if (queue->count >= 64)
    {
        multiplayer_fatal_gradient(4, 40);
        return;
    }
    ++queue->count;
    queue->descs[queue->tail] = desc;
    queue->tail = queue->tail + 1 & 63;
}

void multiplayer_place_actor(uint32 owner, SCENE_DESCRIPTOR *desc)
{
    uint32 x, y, z;
    FUNCTION_MARKER(0x8006EE70, "LEVEL2P.BIN");
    if (desc)
    {
        registered_actor_slot(owner)->motion.rot.wrap.x = (uint32)desc->placement.rot.x << 16;
        registered_actor_slot(owner)->motion.rot.wrap.y = (uint32)desc->placement.rot.y << 16;
        registered_actor_slot(owner)->motion.rot.wrap.z = (uint32)desc->placement.rot.z << 16;
        registered_actor_slot(owner)->motion.pos.wrap.x = (uint32)desc->placement.pos.x << 16;
        registered_actor_slot(owner)->motion.pos.wrap.y = (uint32)desc->placement.pos.y << 16;
        registered_actor_slot(owner)->motion.pos.wrap.z = (uint32)desc->placement.pos.z << 16;
        x = registered_actor_slot(owner)->motion.pos.wrap.x;
        y = registered_actor_slot(owner)->motion.pos.wrap.y;
        z = registered_actor_slot(owner)->motion.pos.wrap.z;
        registered_actor_slot(owner)->motion.frame_pos.wrap.x = x;
        registered_actor_slot(owner)->motion.frame_pos.wrap.y = y;
        registered_actor_slot(owner)->motion.frame_pos.wrap.z = z;
    }
    else
    {
        registered_actor_slot(owner)->motion.pos.wrap.z = 0;
        registered_actor_slot(owner)->motion.pos.wrap.y = 0;
        registered_actor_slot(owner)->motion.pos.wrap.x = 0;
        registered_actor_slot(owner)->motion.rot.wrap.z = 0;
        registered_actor_slot(owner)->motion.rot.wrap.y = 0;
        registered_actor_slot(owner)->motion.rot.wrap.x = 0;
    }
    x = registered_actor_slot(owner)->motion.pos.wrap.x;
    y = registered_actor_slot(owner)->motion.pos.wrap.y;
    z = registered_actor_slot(owner)->motion.pos.wrap.z;
    registered_actor_slot(owner)->motion.prev_pos.wrap.x = x;
    registered_actor_slot(owner)->motion.prev_pos.wrap.y = y;
    registered_actor_slot(owner)->motion.prev_pos.wrap.z = z;
}
