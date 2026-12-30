#include "level2p_display.h"
#include "lan.h"
#include "online.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "psx_gpu.h"

#include "actors.h"
#include "controls.h"
#include "callbacks.h"
#include "diagnostics.h"
#include "hd.h"
#include "hud.h"
#include "level2p_hud.h"
#include "level2p_music.h"
#include "level2p_parts.h"
#include "level2p_scene.h"
#include "models.h"
#include "render.h"

static void multiplayer_animate_colors(void)
{
    FUNCTION_MARKER(0x80053548, "LEVEL2P.BIN");
    advance_scene_colors();
}

void multiplayer_update_scene_colors(uint32 owner)
{
    FUNCTION_MARKER(0x80053688, "LEVEL2P.BIN");
    multiplayer_animate_colors();
}

uint32 multiplayer_upload_taf_images(const uint8 *taf, uint32 bytes)
{
    uint32 end;
    FUNCTION_MARKER(0x80085E40, "LEVEL2P.BIN");
    upload_tim_sequence(taf, bytes, &end);
    DrawSync(0);
    return end;
}

void multiplayer_upload_taf_banks(const uint8 *table, uint32 bytes, uint32 first_slot)
{
    uint32 count;
    FUNCTION_MARKER(0x80085EF4, "LEVEL2P.BIN");
    if (bytes < 4)
        abort();
    memcpy(&count, table, sizeof(count));
    if (first_slot > 8 || count > 8 - first_slot || count > (bytes - 4) / 4)
        abort();
    for (uint32 idx = 0; idx < count; ++idx)
    {
        uint32 offset;
        memcpy(&offset, table + 4 + idx * 4, sizeof(offset));
        if (offset > bytes || bytes - offset < 24)
            abort();
        multiplayer_upload_sample_bank(table + offset, bytes - offset, first_slot + idx);
    }
}

static void multiplayer_shade_sky(uint32 buffer_idx)
{
    FUNCTION_MARKER(0x80087E78, "LEVEL2P.BIN");
    if (buffer_idx >= 2)
        runtime_error("Sky buffer", buffer_idx);
    uint32 player = actors.players[buffer_idx];
    sint16 pitch = (sint16)(registered_actor_slot(player)->player.sight.pitch >> 16);
    shade_sky_bands(buffer_idx, pitch >> 2);
}

static void multiplayer_prepare_moon(void)
{
    FUNCTION_MARKER(0x80087A50, "LEVEL2P.BIN");
    prepare_moon_packets();
}

static void multiplayer_generate_stars(void)
{
    FUNCTION_MARKER(0x80087B60, "LEVEL2P.BIN");
    generate_sky_stars(1);
}

void multiplayer_prepare_night_sky(void)
{
    FUNCTION_MARKER(0x80087CE0, "LEVEL2P.BIN");
    sint32 y = level_scene.lighting.moon_y;
    sint32 z = level_scene.lighting.moon_z;
    if (y || z)
    {
        printf("Using Scene Y value for moon:%d (%X)\n", y, (unsigned)y);
        printf("Using Scene Z value for moon:%d (%X)\n", z, (unsigned)z);
        level_sky.corners[0].vx = 0;
        level_sky.corners[0].vy = (sint16)y;
        level_sky.moon_enabled = 1;
        level_sky.corners[0].vz = (sint16)z;
        multiplayer_prepare_moon();
    }
    else
    {
        fputs("WARNING: Scene File Has No Moon - Moon disabled!\n", stdout);
    }
    multiplayer_generate_stars();
}

void multiplayer_prepare_sky_gradient(void)
{
    FUNCTION_MARKER(0x80087D9C, "LEVEL2P.BIN");
    prepare_sky_bands();
}

static void multiplayer_set_view_bounds(uint32 *height_value)
{
    FUNCTION_MARKER(0x80050FA8, "LEVEL2P.BIN");

    level_disp.clip_width = 0x21C;
    level_disp.clip_height = 0x78;
    *height_value <<= 1;
}

static void multiplayer_setup_environments(uint32 x, uint32 y)
{
    sint32 width, height;
    DRAWENV *draw;
    DISPENV *disp;
    FUNCTION_MARKER(0x80050FCC, "LEVEL2P.BIN");
    height = level_disp.height;
    width = level_disp.width;
    draw = &level_disp.draw[0];
    SetDefDrawEnv(draw, 0, 0, width, height);
    draw = &level_disp.draw[2];
    SetDefDrawEnv(draw, (sint32)x, (sint32)y, width, height);
    draw = &level_disp.draw[1];
    SetDefDrawEnv(draw, 0, 0x78, width, height);
    draw = &level_disp.draw[3];
    SetDefDrawEnv(draw, (sint32)x, (sint32)(y + 0x78), width, height);
    level_disp.draw[0].dtd = 0;
    level_disp.draw[2].dtd = 0;
    level_disp.draw[1].dtd = 0;
    level_disp.draw[3].dtd = 0;
    level_disp.draw[0].dfe = 1;
    level_disp.draw[2].dfe = 1;
    level_disp.draw[1].dfe = 1;
    level_disp.draw[3].dfe = 1;
    disp = &level_disp.disp[0];
    SetDefDispEnv(disp, (sint32)x, (sint32)y, width, height);
    disp = &level_disp.disp[1];
    SetDefDispEnv(disp, 0, 0, width, height);
    DrawSync(0);
    SetDispMask(1);
    EnterCriticalSectionPSX();
    DrawSyncCallback(multiplayer_submit_view1);
    ExitCriticalSection();
}

void multiplayer_initialize_disp(uint32 width, uint32 height, uint32 distance)
{
    uint32 scr_x = 0, scr_y = 0;
    FUNCTION_MARKER(0x80051120, "LEVEL2P.BIN");
    fputs("\n\n==================\n", stdout);
    fputs("Initialize Display\n", stdout);
    level_disp.proj = distance;
    level_disp.width = width;
    level_disp.height = height;
    level_disp.clip_width = 0x21C;
    level_disp.clip_height = 0x78;
    fputs(" InitGeom\n", stdout);
    InitGeom();

    SetGeomOffset(((sint32)level_disp.width) / 2, ((sint32)level_disp.height) / 2);
    SetGeomScreen((sint32)level_disp.proj);
    if (level_disp.height == 0x1E0)
    {
        if ((sint32)level_disp.width < 0x141)
            scr_x = level_disp.width;
    }
    else
        scr_y = 0xF0;
    multiplayer_setup_environments(scr_x, scr_y);
    level_disp.packet_idx = 0;
    level_disp.front_idx = 0;
}

static void multiplayer_draw_divider(uint32 edge)
{
    FUNCTION_MARKER(0x80051240, "LEVEL2P.BIN");
    if (level_pause.active || online_playing())
        return;
    POLY_F4 *divider = &level_panels.divider[level_disp.packet_idx];
    setPolyF4(divider);
    setRGB0(divider, 30, 30, 34);
    if (edge > 1)
        return;
    sint16 top = edge ? 0 : 118;
    sint16 bottom = edge ? 2 : 120;
    setXY4(divider, 0, top, 512, top, 0, bottom, 512, bottom);
    hd_style(divider, HD_FILL);
    AddPrim(level_disp.ordering, divider);
}

static void multiplayer_finish_drawing(void)
{
    FUNCTION_MARKER(0x8005154C, "LEVEL2P.BIN");
    while (DrawSync(1))
    {
        ++level_timing.draw_polls;
    }
    multiplayer_advance_page();
}

static void multiplayer_submit_view0(void)
{
    FUNCTION_MARKER(0x800515A4, "LEVEL2P.BIN");
    multiplayer_finish_drawing();
    hd_ordering_table(&level_disp.tables[!level_disp.front_idx][0][511], &level_disp.draw[level_disp.front_idx * 2], 0);
}

static void multiplayer_begin_scene(uint32 owner, uint32 view_idx)
{
    uint32 target_handle, player, scr, used;
    FUNCTION_MARKER(0x800515F0, "LEVEL2P.BIN");
    target_handle = registered_actor_slot(owner)->camera.target_handle;
    actors.active_camera = owner;
    player = resolve_actor_handle(target_handle);
    if (!player)
        player = actors.players[view_idx];
    scr = registered_actor_slot(player)->player.proj + 40 * modern_aim(player);
    actors.active_player = player;
    level_disp.proj = scr;
    SetGeomScreen((sint32)scr);
    hd_start_view(view_idx);
    hd_capture_camera(view_idx, owner, scr);
    level_disp.camera = registered_actor_slot(owner)->camera.view.matrix;
    level_disp.ordering = level_disp.tables[level_disp.front_idx][view_idx];
    game_clear_ordering_table(level_disp.ordering, 512);

    used = level_packets.cursor - level_packets.prev;
    if ((sint32)level_packets.maximum < (sint32)used)
        level_packets.maximum = used;
    level_disp.packet_idx = view_idx;
    multiplayer_select_packet_buffer(view_idx);
    level_packets.prev = level_packets.cursor;
}

void multiplayer_submit_view1(void)
{
    uint32 buffer;
    FUNCTION_MARKER(0x8005173C, "LEVEL2P.BIN");
    if (!level_disp.second_view_pending)
        return;
    level_disp.second_view_pending = 0;
    buffer = level_disp.front_idx;
    PutDrawEnv(&level_disp.draw[buffer * 2 + 1]);
    buffer = level_disp.front_idx;
    hd_ordering_table(&level_disp.tables[buffer][1][511], &level_disp.draw[buffer * 2 + 1], 1);
    level_disp.second_view_sent = 1;
}

void multiplayer_draw_scene(void)
{
    uint32 gpu_busy, player1_camera, player2_camera, far_depth;
    FUNCTION_MARKER(0x8005134C, "LEVEL2P.BIN");
    if (!level_disp.second_view_sent)
    {
        if (level_disp.second_view_pending)
        {
            if (DrawSync(1))
            {
                level_disp.second_view_pending = 0;
                level_disp.second_view_sent = 1;
                while (DrawSync(1))
                {
                }
                level_disp.second_view_pending = 1;
                level_disp.second_view_sent = 0;
            }
            multiplayer_submit_view1();
        }
        while (DrawSync(1))
        {
        }
    }
    uint32 first = online_playing() && lan_slot() == 2 ? 2 : 0;
    uint32 second = online_playing() && lan_slot() == 3 ? 3 : 1;
    multiplayer_begin_scene(actors.cameras[first], 0);
    multiplayer_draw_divider(0);
    multiplayer_draw_health_ring(actors.players[first]);
    multiplayer_draw_hud_packets();
    {
        uint32 count = level_text.count;
        hd_names(0);
        multiplayer_draw_text(level_disp.ordering, level_disp.packet_idx, 0);
        level_text.count = count;
    }
    multiplayer_draw_actor_list(actor_id(actors.head));
    multiplayer_draw_player_overlay(actors.players[first]);
    multiplayer_submit_view0();
    player1_camera = actors.cameras[first];
    player2_camera = actors.cameras[second];
    far_depth = registered_actor_slot(player1_camera)->camera.far_depth;
    registered_actor_slot(player2_camera)->camera.far_depth = far_depth;
    multiplayer_begin_scene(player2_camera, 1);
    multiplayer_draw_divider(1);
    multiplayer_draw_health_ring(actors.players[second]);
    multiplayer_draw_hud_packets();
    {
        uint32 count = level_text.count;
        hd_names(1);
        multiplayer_draw_text(level_disp.ordering, level_disp.packet_idx, 1);
        level_text.count = count;
    }
    multiplayer_draw_actor_list(actor_id(actors.head));
    multiplayer_draw_player_overlay(actors.players[second]);
    SetGeomScreen(400);
    gpu_busy = DrawSync(1);
    level_disp.second_view_sent = 0;
    level_disp.second_view_pending = 1;
    if (!gpu_busy)
        multiplayer_submit_view1();
}

void multiplayer_set_clear_color(void)
{
    uint32 idx;
    FUNCTION_MARKER(0x8005D850, "LEVEL2P.BIN");
    if (level_scene.lighting.clear_override)
        return;
    for (idx = 0; idx < 4; ++idx)
    {
        DRAWENV *draw = &level_disp.draw[idx % 2 * 2 + idx / 2];
        draw->r0 = level_scene.lighting.background[0];
        draw->g0 = level_scene.lighting.background[1];
        draw->b0 = level_scene.lighting.background[2];
    }
}

void multiplayer_set_viewport_height(void)
{
    FUNCTION_MARKER(0x8005CBA8, "LEVEL2P.BIN");
    level_disp.height = 120;
}

void multiplayer_present(DISPENV *environment)
{
    GpuDisplayTiming timing;
    PSX_RECT visible;
    present_frame(environment);
    /* both viewports share the accepted full display range */
    if (gpu_get_display_timing(&timing) && gpu_get_scanout_rect(&visible))
    {
        sint32 rows = timing.vertical_end - timing.vertical_start;
        if (timing.mode & 4)
            rows *= 2;
#if USE_NET
        if (online_playing())
        {
            rows = level_disp.height;
            gpu_set_display(environment->disp.x, environment->disp.y + (online_slot() & 1) * rows, visible.w, rows);
            return;
        }
#endif
        gpu_set_display(environment->disp.x, environment->disp.y, visible.w, rows);
    }
}

void multiplayer_select_packet_buffer(uint32 buffer)
{
    FUNCTION_MARKER(0x80053614, "LEVEL2P.BIN");
    if (buffer >= 2)
        runtime_error("Packet buffer index", buffer);
    level_packets.cursor = level_packets.size * buffer;
    level_packets.limit = level_packets.cursor + level_packets.size - 1;
}

uint32 multiplayer_packet_cursor(uint32 buffer, uint32 *limit)
{
    FUNCTION_MARKER(0x8005365C, "LEVEL2P.BIN");
    *limit = level_packets.limit;
    return level_packets.cursor;
}

void multiplayer_commit_packets(uint32 cursor)
{
    FUNCTION_MARKER(0x8005367C, "LEVEL2P.BIN");
    level_packets.cursor = cursor;
}

MODEL_ORDERING *player_body_ordering(uint32 object)
{
    for (uint32 i = 0; i < online_capacity(); ++i)
    {
        if (object == actors.players[i])
            return &player_ordering[i];
    }
    runtime_error("Player body owner", object);
    return NULL;
}
