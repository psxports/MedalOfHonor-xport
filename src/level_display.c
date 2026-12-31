#include "level_display.h"
#include "lan.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "actors.h"
#include "controls.h"
#include "callbacks.h"
#include "diagnostics.h"
#include "game_main.h"
#include "hd.h"
#include "hud.h"
#include "level_hud.h"
#include "level_music.h"
#include "level_parts.h"
#include "level_scene.h"
#include "models.h"
#include "render.h"

static void level_generate_stars(void);
static void level_prepare_moon(void);

static void level_animate_colors(void)
{
    FUNCTION_MARKER(0x80053AC0, "LEVEL.BIN");
    advance_scene_colors();
}

void level_update_scene_colors(uint32 object)
{
    FUNCTION_MARKER(0x80053C00, "LEVEL.BIN");

    level_animate_colors();
}

uint32 level_upload_taf_images(const uint8 *taf, uint32 bytes)
{
    uint32 end;
    FUNCTION_MARKER(0x800869E0, "LEVEL.BIN");
    upload_tim_sequence(taf, bytes, &end);
    DrawSync(0);
    return end;
}

void level_upload_taf_banks(const uint8 *table, uint32 bytes, uint32 first_slot)
{
    uint32 count;
    FUNCTION_MARKER(0x80086A94, "LEVEL.BIN");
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
        level_upload_sample_bank(table + offset, bytes - offset, first_slot + idx);
    }
}

static void level_shade_storm_sky(uint32 buffer_idx)
{
    POLY_G4 *poly;
    uint32 player, timer, next_timer, pitch, brightness, horizon;
    uint32 r, g, b, dr = 0, dg = 0, db = 0;
    uint32 full_r, full_g, full_b, half_r, half_g, half_b;
    sint32 angle, band, idx, count;
    FUNCTION_MARKER(0x80089174, "LEVEL.BIN");
    if (buffer_idx >= 2)
        runtime_error("Sky buffer", buffer_idx);
    poly = level_sky.bands[buffer_idx];
    player = actors.players[0];
    timer = level_sky.timer;
    pitch = (uint16)(registered_actor_slot(player)->player.sight.pitch >> 16);
    if (timer)
    {
        next_timer = timer - 1;
        level_sky.timer = next_timer;
        if (timer < 15)
        {
            if (next_timer == 1)
                level_play_voice(0, 11, player, 0x8000, 0, 0x8000, 0x199A, 0, 0, 0, 0);
            level_sky.brightness = (uint32)level_sky.brightness > 16 ? (uint32)level_sky.brightness - 16 : 0;
        }
        brightness = level_sky.brightness;
    }
    else if ((random_next() & 0xFF) < 2)
    {
        brightness = 255;
        level_sky.timer = 20;
        level_sky.brightness = 255;
    }
    else
    {
        brightness = 0;
    }
    angle = (sint16)pitch >> 2;
    if (angle > 0x7F)
        angle = 0x7F;
    if (angle < -0x7F)
        angle = -0x80;
    band = (angle + 1) >> 5;
    horizon = (band >= 0 ? 4 : 3) - band;
    level_sky.horizon = horizon;
    r = brightness;
    g = brightness;
    b = brightness;
    if (horizon || xport_hd)
    {
        if (horizon == 1 || horizon == 3 || horizon == 7)
        {
            half_r = level_sky.half_r;
            half_g = level_sky.half_g;
            half_b = level_sky.half_b;
        }
        else
        {
            half_r = level_sky.half_r;
            half_b = level_sky.half_b;
            half_g = level_sky.half_g;
        }
        dr = sky_step(half_r - brightness, horizon + 1);
        dg = sky_step(half_g - brightness, horizon + 1);
        db = sky_step(half_b - brightness, horizon + 1);
        idx = 0;
        do
        {
            sky_band(poly, r, g, b, dr, dg, db);
            r += dr;
            g += dg;
            b += db;
            ++idx;
            ++poly;
        } while (idx <= level_sky.horizon);
    }
    horizon = level_sky.horizon;
    if (horizon < 7)
    {
        if (horizon == 0 || horizon == 4 || horizon == 6)
        {
            full_r = level_sky.r;
            half_r = level_sky.half_r;
            full_g = level_sky.g;
            half_g = level_sky.half_g;
            half_b = level_sky.half_b;
            full_b = level_sky.b;
        }
        else if (horizon == 2)
        {
            full_r = level_sky.r;
            half_r = level_sky.half_r;
            half_g = level_sky.half_g;
            full_b = level_sky.b;
            full_g = level_sky.g;
            half_b = level_sky.half_b;
        }
        else
        {
            full_r = level_sky.r;
            half_r = level_sky.half_r;
            half_g = level_sky.half_g;
            full_g = level_sky.g;
            full_b = level_sky.b;
            half_b = level_sky.half_b;
        }
        dr = sky_step(full_r - half_r, 8 - horizon);
        dg = sky_step(full_g - half_g, 8 - horizon);
        db = sky_step(full_b - half_b, 8 - horizon);
    }
    r = level_sky.half_r;
    g = level_sky.half_g;
    b = level_sky.half_b;
    count = level_sky.horizon;
    count = 7 - count;
    for (idx = 0; idx < count; ++idx)
    {
        sky_band(poly, r, g, b, dr, dg, db);
        r += dr;
        g += dg;
        b += db;
        ++poly;
    }
}

void level_prepare_night_sky(void)
{
    FUNCTION_MARKER(0x800888C4, "LEVEL.BIN");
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
        level_prepare_moon();
    }
    else
    {
        fputs("WARNING: Scene File Has No Moon - Moon disabled!\n", stdout);
    }
    level_generate_stars();
}

void level_prepare_sky_gradient(void)
{
    FUNCTION_MARKER(0x80088980, "LEVEL.BIN");
    prepare_sky_bands();
}

static void level_generate_stars(void)
{
    FUNCTION_MARKER(0x80088744, "LEVEL.BIN");
    generate_sky_stars(0);
}

static void level_prepare_moon(void)
{
    FUNCTION_MARKER(0x80088170, "LEVEL.BIN");
    prepare_moon_packets();
}

static void level_shade_sky(uint32 buffer_idx)
{
    FUNCTION_MARKER(0x80088A5C, "LEVEL.BIN");
    if (buffer_idx >= 2)
        runtime_error("Sky buffer", buffer_idx);
    uint32 player = actors.players[0];
    sint16 pitch = (sint16)(registered_actor_slot(player)->player.sight.pitch >> 16);
    shade_sky_bands(buffer_idx, pitch >> 2);
}

void level_draw_sky_gradient(void)
{
    POLY_G4 *poly;
    uint32 buffer_idx, *ordering_table, frozen, idx;
    FUNCTION_MARKER(0x80089A0C, "LEVEL.BIN");
    buffer_idx = level_disp.packet_idx;
    if (level_sky.gradient_buffer == buffer_idx)
        return;
    if (buffer_idx >= 2)
        runtime_error("Sky buffer", buffer_idx);
    poly = level_sky.bands[buffer_idx];
    frozen = level_pause.active;
    ordering_table = level_disp.ordering;
    level_sky.gradient_buffer = buffer_idx;
    if (!frozen)
    {
        if (level_parameters.mission == 2 && level_parameters.stage == 3)
            level_shade_storm_sky(buffer_idx);
        else
            level_shade_sky(buffer_idx);
    }
    for (idx = 0; idx < 8; ++idx, ++poly)
    {
        hd_style(poly, HD_SKY);
        AddPrim(&ordering_table[511], poly);
    }
}

static void level_draw_moon(uint32 buffer_idx, uint32 *ordering_table)
{
    uint32 idx;
    POLY_FT4 *poly;
    FUNCTION_MARKER(0x80088280, "LEVEL.BIN");
    if (xport_hd && buffer_idx < 2)
    {
        poly = &level_sky.moon[buffer_idx];
        setXY4(poly, 0, 0, 1, 0, 0, 1, 1, 1);
        hd_mark(poly, level_sky.corners);
        AddPrim(&ordering_table[510], poly);
        return;
    }
    for (idx = 0; idx < 3; ++idx)
    {
        const SVECTOR *point = &level_sky.corners[idx];
        xport_gte_write_data(idx * 2, (uint16)point->vx | (uint32)(uint16)point->vy << 16);
        xport_gte_write_data(idx * 2 + 1, (uint16)point->vz);
    }
    xport_gte_execute(0x280030);
    if ((sint32)xport_gte_read_control(31) < 0)
        return;
    if (buffer_idx >= 2)
        runtime_error("Moon buffer", buffer_idx);
    poly = &level_sky.moon[buffer_idx];
    poly->p[0].xy.xy = xport_gte_read_data(12);
    poly->p[1].xy.xy = xport_gte_read_data(13);
    poly->p[2].xy.xy = xport_gte_read_data(14);
    poly->p[1].xy.y = poly->p[0].xy.y;
    poly->p[3].xy.x = poly->p[1].xy.x;
    poly->p[2].xy.x = poly->p[0].xy.x;
    poly->p[3].xy.y = poly->p[2].xy.y;
    AddPrim(&ordering_table[510], poly);
}

uint32 level_draw_background(void)
{
    uint32 saved_transform[8];
    uint32 buffer_idx, result, *ordering_table, end, packet, idx, axis;
    TILE_1 *grp = NULL;
    uint32 grp_count = 0;
    uint32 control, next_control, r, g, b;
    FUNCTION_MARKER(0x80088368, "LEVEL.BIN");
    buffer_idx = level_disp.packet_idx;
    result = level_sky.star_buffer;
    if (result == buffer_idx)
        return result;
    ordering_table = level_disp.ordering;
    packet = level_packet_cursor(buffer_idx, &end);
    level_sky.star_buffer = buffer_idx;
    for (axis = 0; axis < 8; axis += 2)
    {
        control = xport_gte_read_control(axis);
        next_control = xport_gte_read_control(axis + 1);
        saved_transform[axis] = control;
        saved_transform[axis + 1] = next_control;
    }
    SetRotMatrix(&level_disp.camera);
    xport_gte_write_control(5, 0);
    xport_gte_write_control(6, 0);
    xport_gte_write_control(7, 0);
    result = end < packet + 0xBF4;
    /* capacity failure leaves the GTE and buffer marker unchanged from setup */
    if (result)
        return result;
    for (idx = 0; idx < 255; ++idx)
    {
        const SVECTOR *star = &level_sky.stars[idx];
        xport_gte_write_data(0, (uint16)star->vx | (uint32)(uint16)star->vy << 16);
        xport_gte_write_data(1, (uint16)star->vz);
        xport_gte_execute(0x180001);
        if (xport_gte_read_control(31) & 0x01806000)
            continue;
        level_sky.phase = level_sky.phase + 1 & 7;
        TILE_1 *tile = packet_span(packet, sizeof(*tile));
        setTile1(tile);
        r = level_sky.colors[idx][0];
        g = level_sky.colors[idx][1];
        b = level_sky.colors[idx][2];
        if (random_next() & 3)
        {
            if (r > 32)
                r -= 32;
            if (g > 32)
                g -= 32;
            if (b > 32)
                b -= 32;
        }
        /* preserve the original random stream, HD submits the sky independently */
        if (xport_hd)
            continue;
        tile->p[0].xy = xport_gte_read_data(14);
        setRGB0(tile, r, g, b);
        if (!grp_count)
            grp = tile;
        else
        {
            tile->tag = 0;
            setlen(grp, 2 + grp_count * 3);
        }
        if (++grp_count == 5)
        {
            AddPrim(&ordering_table[511], grp);
            grp_count = 0;
        }
        packet += sizeof(*tile);
    }
    if (grp_count)
        AddPrim(&ordering_table[511], grp);
    level_commit_packets(packet);
    if (level_sky.moon_enabled)
        level_draw_moon(buffer_idx, ordering_table);
    next_control = saved_transform[1];
    xport_gte_write_control(0, saved_transform[0]);
    xport_gte_write_control(1, next_control);
    for (axis = 2; axis < 8; axis += 2)
    {
        next_control = saved_transform[axis + 1];
        control = saved_transform[axis];
        xport_gte_write_control(axis, control);
        xport_gte_write_control(axis + 1, next_control);
        if (axis == 6)
            result = control;
    }
    return result;
}

void level_set_clear_color(void)
{
    uint32 idx;
    FUNCTION_MARKER(0x80062358, "LEVEL.BIN");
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

static void level_set_view_bounds(void)
{
    FUNCTION_MARKER(0x800501B8, "LEVEL.BIN");
    level_disp.clip_width = 540;
    level_disp.clip_height = 240;
}

static void level_setup_environments(uint32 x, uint32 y)
{
    sint32 width, height;
    DRAWENV *draw;
    DISPENV *disp;
    FUNCTION_MARKER(0x800501CC, "LEVEL.BIN");
    height = level_disp.height;
    width = level_disp.width;
    draw = &level_disp.draw[0];
    SetDefDrawEnv(draw, 0, 0, width, height);
    draw = &level_disp.draw[2];
    SetDefDrawEnv(draw, (sint32)x, (sint32)y, width, height);
    level_disp.draw[0].dtd = 0;
    level_disp.draw[2].dtd = 0;
    level_disp.draw[0].dfe = 1;
    level_disp.draw[2].dfe = 1;
    disp = &level_disp.disp[0];
    SetDefDispEnv(disp, (sint32)x, (sint32)y, width, height);
    disp = &level_disp.disp[1];
    SetDefDispEnv(disp, 0, 0, width, height);
    DrawSync(0);
    SetDispMask(1);
}

static void level_finish_drawing(void)
{
    FUNCTION_MARKER(0x800504A0, "LEVEL.BIN");
    while (DrawSync(1))
    {
        ++level_timing.draw_polls;
    }
    level_advance_page();
}

static void level_submit_scene(void)
{
    FUNCTION_MARKER(0x800504F8, "LEVEL.BIN");
    level_finish_drawing();
    hd_ordering_table(&level_disp.tables[!level_disp.front_idx][0][511], &level_disp.draw[level_disp.front_idx * 2], 0);
}

static void level_begin_scene(uint32 view)
{
    uint32 proj, elapsed;
    FUNCTION_MARKER(0x80050548, "LEVEL.BIN");
    proj = registered_actor_slot(actors.players[0])->player.proj + 40 * modern_aim(actors.players[0]);
    level_disp.proj = proj;
    SetGeomScreen((sint32)proj);
    hd_start_view(0);
    hd_capture_camera(0, view, proj);
    level_disp.camera = registered_actor_slot(view)->camera.view.matrix;
    level_disp.ordering = level_disp.tables[level_disp.front_idx][0];
    game_clear_ordering_table(level_disp.ordering, 512);
    elapsed = level_packets.cursor;
    elapsed -= level_packets.prev;
    if ((sint32)level_packets.maximum < (sint32)elapsed)
        level_packets.maximum = elapsed;
    level_disp.packet_idx = level_disp.packet_idx == 0;
    level_select_packet_buffer(level_disp.packet_idx);
    level_packets.prev = level_packets.cursor;
}

void level_draw_scene(void)
{
    FUNCTION_MARKER(0x800503D4, "LEVEL.BIN");
    uint32 camera = actors.cameras[0], player = actors.players[0];
    if (lan_coop() && lan_slot())
    {
        actors.players[0] = actors.players[lan_slot()];
        actors.cameras[0] = actors.cameras[lan_slot()];
    }
    level_begin_scene(actors.cameras[0]);
    if (level_scene.lighting.star_bias)
        level_draw_background();
    if (level_scene.lighting.sky_r || level_scene.lighting.sky_b || level_scene.lighting.sky_g)
        level_draw_sky_gradient();
    level_draw_hud_packets();
    uint32 count = level_text.count;
    for (uint32 i = 0; lan_coop() && i < online_capacity(); ++i)
    {
        uint32 partner = i ? actors.players[i] : player;
        if (i != lan_slot() && online_present(i) && registered_actor_slot(partner)->health)
            hd_partner(partner);
    }
    actors.players[0] = player;
    hd_names(0);
    if (lan_coop() && lan_slot())
        actors.players[0] = actors.players[lan_slot()];
    level_draw_text(level_disp.ordering, level_disp.packet_idx, 0);
    level_text.count = count;
    level_draw_actor_list(actor_id(actors.head));
    level_draw_player_overlay(actors.players[0]);
    actors.players[0] = player;
    actors.cameras[0] = camera;
    level_submit_scene();
    level_disp.scene_submitted = 1;
}

void level_initialize_disp(uint32 width, uint32 height, uint32 depth)
{
    uint32 secondary_x = 0, secondary_y = 0;
    FUNCTION_MARKER(0x800502B4, "LEVEL.BIN");
    fputs("\n\n==================\n", stdout);
    fputs("Initialize Display\n", stdout);
    level_disp.proj = depth;
    level_disp.width = width;
    level_disp.height = height;
    level_set_view_bounds();
    fputs(" InitGeom\n", stdout);
    InitGeom();

    SetGeomOffset(((sint32)level_disp.width) / 2, ((sint32)level_disp.height) / 2);
    SetGeomScreen((sint32)level_disp.proj);
    if (level_disp.height == 480)
    {
        if ((sint32)level_disp.width < 321)
            secondary_x = level_disp.width;
    }
    else
    {
        secondary_y = 240;
    }
    level_setup_environments(secondary_x, secondary_y);
    level_disp.packet_idx = 0;
    level_disp.front_idx = 0;
}

uint32 level_packet_cursor(uint32 packet_idx, uint32 *limit)
{
    FUNCTION_MARKER(0x80053BD4, "LEVEL.BIN");
    *limit = level_packets.limit;
    return level_packets.cursor;
}

void level_commit_packets(uint32 cursor)
{
    FUNCTION_MARKER(0x80053BF4, "LEVEL.BIN");
    level_packets.cursor = cursor;
}

void level_select_packet_buffer(uint32 packet_idx)
{
    FUNCTION_MARKER(0x80053B8C, "LEVEL.BIN");
    if (packet_idx >= 2)
        runtime_error("Packet buffer index", packet_idx);
    level_packets.cursor = level_packets.size * packet_idx;
    level_packets.limit = level_packets.cursor + level_packets.size - 1;
}
