#include "hd.h"
#include "lan.h"
#include "level_hud.h"

#include <stdlib.h>
#include <string.h>

#include "psx_gpu.h"

#include "actors.h"
#include "callbacks.h"
#include "controls.h"
#include "diagnostics.h"
#include "effects.h"
#include "game_main.h"
#include "hud.h"
#include "level_actors.h"
#include "level_controls.h"
#include "level_display.h"
#include "level_models.h"
#include "level_music.h"
#include "models.h"
#include "render.h"
#include "terrain.h"

static void level_draw_scr_flash(uint32 owner);
static uint32 level_fade_rect(uint32 x, uint32 y, uint32 width, uint32 height, uint32 fade_in, uint32 fade_out, sint32 duration, sint32 input_delay, uint32 brightness, uint32 fade_target, uint32 input_mask);
static void level_draw_fade(uint32 owner);
static void level_init_compass(uint32 packet_idx);
static void level_init_damage_arcs(void);
static void level_move_panel(uint32 idx, uint32 x, uint32 y);
static void level_resize_panel(uint32 idx, uint32 width, uint32 height);
static void level_tint_panel(uint32 idx, uint32 r, uint32 g, uint32 b);
static void level_format_ammo(char *dst, sint32 rounds, uint32 offset, uint32 width);
static void level_remove_text_at(uint32 idx);

uint32 level_fade_scr(uint32 width, uint32 height, uint32 fade_out, sint32 duration, sint32 input_delay, uint32 fade_target)
{
    FUNCTION_MARKER(0x8008B35C, "LEVEL.BIN");
    return level_fade_rect(0, 0, width, height, 0, fade_out & 0xFF, duration, input_delay, 0x80, fade_target & 0xFF, 0x800);
}

static void level_update_scr_flash(uint32 owner)
{
    ACTOR_FADE *fade;
    FUNCTION_MARKER(0x8004FC14, "LEVEL.BIN");
    fade = actor_fade(owner);
    if ((sint32)fade->delay > 0)
    {
        --fade->delay;
        return;
    }
    if ((sint32)fade->duration > 0)
    {
        if (fade->flags & 1)
        {
            advance_fade_color(fade);
            setRGB0(&fade->packets.solid.fill[level_disp.packet_idx], fade->r, fade->g, fade->b);
        }
        --fade->duration;
        return;
    }
    setRGB0(&fade->packets.solid.fill[level_disp.packet_idx], fade->r, fade->g, fade->b);
    if ((sint32)fade->hold > 0)
        --fade->hold;
    else
        level_remove_actor(owner);
}

uint32 level_create_scr_flash(uint32 flags, uint32 delay, uint32 duration, uint32 hold, uint32 r, uint32 g, uint32 b, uint32 target_r, uint32 target_g, uint32 target_b)
{
    uint32 owner;
    ACTOR_FADE *fade;
    sint32 divisor, r_step, g_step, b_step;
    FUNCTION_MARKER(0x8004FE84, "LEVEL.BIN");
    owner = level_allocate_actor(0, 100, 0xFFFFFFFF, 0, 0, 0, 0, 0);
    if (!owner)
        return owner;
    divisor = (sint16)duration;
    if (!divisor)
    {
        runtime_error("Original color division BREAK 0x1C00", 0x8004FF38);
    }
    r_step = ((sint32)(target_r & 255) - (sint32)(r & 255)) / divisor;
    g_step = ((sint32)(target_g & 255) - (sint32)(g & 255)) / divisor;
    b_step = ((sint32)(target_b & 255) - (sint32)(b & 255)) / divisor;
    registered_actor_slot(owner)->kind = 0;
    registered_actor_slot(owner)->col_mask = 0;
    registered_actor_slot(owner)->hit = NULL;
    registered_actor_slot(owner)->events = NULL;
    registered_actor_slot(owner)->flags = 0x20000;
    registered_actor_slot(owner)->roles = 0x203;
    registered_actor_slot(owner)->update = level_update_scr_flash;
    registered_actor_slot(owner)->draw = level_draw_scr_flash;
    registered_actor_slot(owner)->destroy = level_release_actor;
    fade = actor_fade(owner);
    fade->flags = flags;
    fade->delay = delay;
    fade->duration = duration;
    fade->hold = hold;
    fade->r = (uint8)r;
    fade->g = (uint8)g;
    fade->b = (uint8)b;
    fade->r_step = (sint16)r_step;
    fade->g_step = (sint16)g_step;
    fade->b_step = (sint16)b_step;
    initialize_flash_packets(fade);
    level_insert_after_cameras(owner);
    return owner;
}

static void level_draw_scr_flash(uint32 owner)
{
    ACTOR_FADE *fade;
    FUNCTION_MARKER(0x8004FDA8, "LEVEL.BIN");
    fade = actor_fade(owner);
    if (fade->delay)
        return;
    hd_style(&fade->packets.solid.fill[level_disp.packet_idx], HD_FILL);
    AddPrim(level_disp.ordering, &fade->packets.solid.fill[level_disp.packet_idx]);
    AddPrim(level_disp.ordering, &fade->packets.solid.mode[level_disp.packet_idx]);
}

static uint32 level_fade_rect(uint32 x, uint32 y, uint32 width, uint32 height, uint32 fade_in, uint32 fade_out, sint32 duration, sint32 input_delay, uint32 brightness, uint32 fade_target, uint32 input_mask)
{
    FUNCTION_MARKER(0x8008ABF8, "LEVEL.BIN");
    return scr_fade(x, y, width, height, fade_in, fade_out, duration, input_delay, brightness, fade_target, input_mask, 0);
}

static void level_update_fade(uint32 owner)
{
    ACTOR_FADE *fade;
    FUNCTION_MARKER(0x8004F488, "LEVEL.BIN");
    fade = actor_fade(owner);
    if ((sint32)fade->delay > 0)
    {
        if (!--fade->delay && fade->flags & 1)
            registered_actor_slot(owner)->draw = level_draw_fade;
        return;
    }
    if ((sint32)fade->duration > 0)
    {
        if (fade->flags & 1)
            advance_fade_color(fade);
        if (fade->flags & 4)
        {
            fade->scale -= fade->scale_step;
            if ((sint32)fade->scale < 0)
                fade->scale = 0;
        }
        --fade->duration;
        return;
    }
    setRGB0(&fade->packets.textured[level_disp.packet_idx], fade->r, fade->g, fade->b);
    setRGB0(&fade->packets.textured[1 - level_disp.packet_idx], fade->r, fade->g, fade->b);
    if ((sint32)fade->hold > 0)
        --fade->hold;
    else
        level_remove_actor(owner);
}

uint32 level_create_fade(uint32 flags, uint32 delay, uint32 duration, uint32 hold, uint32 r, uint32 g, uint32 b, uint32 end_r, uint32 end_g, uint32 end_b, const PSX_RECT *rect)
{
    uint32 object;
    ACTOR_FADE *fade;
    sint32 divisor, r_step, g_step, b_step;
    FUNCTION_MARKER(0x8004F748, "LEVEL.BIN");
    r &= 255;
    g &= 255;
    b &= 255;
    end_r &= 255;
    end_g &= 255;
    end_b &= 255;
    object = level_allocate_actor(0, 0x74, 0xFFFFFFFF, 0, 0, 0, 0, 0);
    if (!object)
        return 0;
    registered_actor_slot(object)->kind = 50;
    registered_actor_slot(object)->flags = 0x20000;
    registered_actor_slot(object)->roles = 0x203;
    registered_actor_slot(object)->col_mask = 0;
    registered_actor_slot(object)->update = level_update_fade;
    if (delay)
        registered_actor_slot(object)->draw = NULL;
    else if (flags & 1)
        registered_actor_slot(object)->draw = level_draw_fade;
    divisor = (sint16)duration;
    if (!divisor)
        runtime_error("Original fade duration divide trap", 0x8004F844);
    r_step = ((sint32)end_r - (sint32)r) / divisor;
    g_step = ((sint32)end_g - (sint32)g) / divisor;
    b_step = ((sint32)end_b - (sint32)b) / divisor;
    registered_actor_slot(object)->hit = NULL;
    registered_actor_slot(object)->events = NULL;
    registered_actor_slot(object)->destroy = level_release_actor;
    fade = actor_fade(object);
    fade->flags = flags;
    fade->delay = delay;
    fade->duration = duration;
    fade->hold = hold;
    fade->r = (uint8)r;
    fade->g = (uint8)g;
    fade->b = (uint8)b;
    fade->r_step = (sint16)r_step;
    fade->g_step = (sint16)g_step;
    fade->b_step = (sint16)b_step;
    fade->scale = flags & 4 ? 0x300000 : 0;
    fade->scale_step = flags & 4 ? 0x300000 / duration : 0;
    initialize_fade_packets(fade, rect);
    level_insert_after_cameras(object);
    return object;
}

uint32 level_find_fade(void)
{
    uint32 object = actor_id(actors.head);
    FUNCTION_MARKER(0x8004F700, "LEVEL.BIN");
    while (object)
    {
        if (registered_actor_slot(object)->kind == 50)
            return object;
        object = actor_id(registered_actor_slot(object)->next);
    }
    return 0;
}

static void level_draw_fade(uint32 owner)
{
    ACTOR_FADE *fade;
    FUNCTION_MARKER(0x8004F670, "LEVEL.BIN");
    fade = actor_fade(owner);
    if (!(fade->flags & 1))
        return;
    hd_style(&fade->packets.textured[level_disp.packet_idx], HD_FILL);
    AddPrim(level_disp.ordering, &fade->packets.textured[level_disp.packet_idx]);
}

uint32 level_draw_scope(uint32 owner)
{
    uint32 count;
    uint32 *ordering_table;
    POLY_G3 *packet;
    uint32 vertex_indices;
    uint32 color_a;
    uint32 color_b;
    uint32 color_c;
    uint32 depth;

    FUNCTION_MARKER(0x8007B534, "LEVEL.BIN");
    const SCENE_MATERIAL *model = registered_actor_slot(owner)->player.scope_material;
    const MODEL_INDEX_LIST *faces = model->untextured;
    const uint32 *colors = model->colors;
    const uint32 *cursor = faces->packed;
    count = faces->count;
    ordering_table = level_disp.ordering;
    if ((sint32)count > SCOPE_TRIANGLES)
    {
        runtime_error("Scope triangle count", count);
        return 0;
    }
    packet = level_panels.scope[level_disp.packet_idx != 0];
    xport_gte_write_control(0, 0x1000);
    xport_gte_write_control(1, 0);
    xport_gte_write_control(2, 0x780);
    xport_gte_write_control(3, 0);
    xport_gte_write_control(4, 0x1000);
    xport_gte_write_control(5, 0);
    xport_gte_write_control(6, 0);
    xport_gte_write_control(7, 0xC9);
    xport_gte_write_control(26, 400);
    do
    {
        vertex_indices = *cursor;
        load_triangle_vertices(model, vertex_indices);
        if ((sint32)count <= 0)
            break;
        xport_gte_execute(0x280030);
        count -= 1;
        vertex_indices = *cursor;
        ++cursor;
        color_a = colors[vertex_indices & 1023];
        color_b = colors[vertex_indices >> 10 & 1023];
        color_c = colors[vertex_indices >> 20 & 1023];
        packet->p[0].xy.xy = xport_gte_read_data(12);
        packet->p[1].xy.xy = xport_gte_read_data(13);
        packet->p[2].xy.xy = xport_gte_read_data(14);
        packet->p[0].rgbc.rgbc = color_a;
        packet->p[1].rgbc.rgbc = color_b;
        packet->p[2].rgbc.rgbc = color_c;
        setPolyG3(packet);
        AddPrim(ordering_table + 1, packet);
        ++packet;
    } while ((sint32)count > 0);
    depth = level_disp.proj;
    xport_gte_write_control(26, depth);
    return depth;
}

void level_clear_hud_packets(void)
{
    FUNCTION_MARKER(0x8006450C, "LEVEL.BIN");
    for (uint32 idx = 0; idx < 12; ++idx)
    {
        level_panels.slots[idx].active = 0;
    }
}

void level_draw_player_overlay(uint32 object)
{
    FUNCTION_MARKER(0x8008019C, "LEVEL.BIN");
    level_draw_panels(lan_coop() ? 0 : registered_actor_slot(object)->player.port);
    hd_style(&actor_ammo_icons(object)[level_disp.packet_idx], HD_RIGHT);
    AddPrim(level_disp.ordering, &actor_ammo_icons(object)[level_disp.packet_idx]);
}

void level_draw_hud_packets(void)
{
    FUNCTION_MARKER(0x80064550, "LEVEL.BIN");
    for (uint32 idx = 0; idx < 12; ++idx)
    {
        HUD_PACKET_SLOT *slot = &level_panels.slots[idx];
        if (!slot->active || slot->flags & 8)
            continue;
        HUD_PACKET *packet = &slot->packet[level_disp.packet_idx];
        AddPrim(level_disp.ordering + slot->depth, packet);
    }
}

void level_init_health_ring(uint32 color)
{
    FUNCTION_MARKER(0x800606E0, "LEVEL.BIN");
    _Static_assert(sizeof(POLY_F4) == 24, "paired ring segments");
    for (sint32 angle = 0; angle < 4096; angle += 128)
    {
        sint32 c_a = rcos(angle);
        sint32 s_a = rsin(angle);
        sint32 c_b = rcos(angle + 128);
        sint32 s_b = rsin(angle + 128);
        for (uint32 buffer = 0; buffer < 2; ++buffer)
        {
            uint32 idx = angle / 128;
            POLY_F4 *seg = &level_panels.ring[0][buffer][idx];
            /* one DMA tag spans two consecutive quads and the intervening zero word */
            if (idx & 1)
                seg->tag = 0;
            else
                setlen(seg, 11);
            setcode(seg, 0x28);
            setXY4(seg, ((s_a * 20 + 2048) >> 12) * 2 + 60, 44 - ((c_a * 20 + 2048) >> 12), ((s_a * 14 + 2048) >> 12) * 2 + 60, 44 - ((c_a * 14 + 2048) >> 12), ((s_b * 20 + 2048) >> 12) * 2 + 60, 44 - ((c_b * 20 + 2048) >> 12), ((s_b * 14 + 2048) >> 12) * 2 + 60, 44 - ((c_b * 14 + 2048) >> 12));
        }
    }
    level_init_damage_arcs();
    for (uint32 buffer = 0; buffer < 2; ++buffer)
    {
        level_init_compass(buffer);
    }
}

static void level_init_compass(uint32 packet_idx)
{
    FUNCTION_MARKER(0x800604D0, "LEVEL.BIN");
    POLY_FT4 *compass = &level_panels.compass[packet_idx];
    setPolyFT4(compass);
    setSemiTrans(compass, 1);
    compass->p[1].attr = 0xF;
    compass->p[0].attr = 0x3E3E;
    setUV4(compass, 128, 96, 191, 96, 128, 159, 191, 159);
    setRGB0(compass, 128, 128, 128);
}

static uint32 level_rotate_compass(uint32 object, uint32 buffer_idx)
{
    MATRIX matrix;
    POLY_FT4 *packet = &level_panels.compass[buffer_idx];
    uint32 idx, scr[3], proj;
    uint16 base_x, base_y;
    sint32 angle, x, y, dx1, dx2, dy1, dy2, adjusted_x;
    FUNCTION_MARKER(0x80060924, "LEVEL.BIN");
    memset(&matrix, 0, sizeof(matrix));
    matrix.m[0][0] = 4096;
    matrix.m[1][1] = 4096;
    matrix.m[2][2] = 4096;
    matrix.t[2] = 201;
    angle = -(sint16)(registered_actor_slot(object)->player.sight.yaw >> 16);
    RotMatrixZ(angle, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    xport_gte_write_control(26, 400);
    static const uint32 compass_points[6] = {0, 320, 0xFFE90017, 320, 0x00170017, 320};
    for (idx = 0; idx < 6; ++idx)
    {
        xport_gte_write_data(idx, compass_points[idx]);
    }
    xport_gte_execute(0x280030);
    scr[0] = xport_gte_read_data(12);
    scr[1] = xport_gte_read_data(13);
    scr[2] = xport_gte_read_data(14);
    x = (sint16)scr[0];
    y = (sint16)(scr[0] >> 16);
    dx1 = ((sint16)scr[1] - x) * 2;
    dx2 = ((sint16)scr[2] - x) * 2;
    dy1 = (sint16)(scr[1] >> 16) - y;
    dy2 = (sint16)(scr[2] >> 16) - y;
    adjusted_x = (uint16)scr[0] - 197;
    base_x = adjusted_x;
    base_y = (uint16)(scr[0] >> 16) - 76;
    setXY4(packet, adjusted_x + dx1, base_y + dy1, base_x + dx2, base_y + dy2, base_x - dx2, base_y - dy2, base_x - dx1, base_y - dy1);
    proj = level_disp.proj;
    xport_gte_write_control(26, proj);
    return proj;
}

void level_draw_health_ring(uint32 object)
{
    FUNCTION_MARKER(0x80060AFC, "LEVEL.BIN");
    static const uint8 arc_idx[4] = {2, 0, 3, 1};
    uint32 r = 0, g = 64;
    if (level_pause.active)
        return;
    uint32 packet_idx = level_disp.packet_idx;
    sint32 health = (sint16)(registered_actor_slot(object)->health >> 16);
    uint32 *ordering_table = level_disp.ordering;
    level_rotate_compass(object, packet_idx);
    uint32 idx = 0;
    while ((sint32)idx < ((sint32)(32 - ((uint32)health >> 2))))
    {
        POLY_F4 *seg = &level_panels.ring[0][packet_idx][idx];
        setRGB0(seg, 1, 1, 1);
        if (idx < 16)
        {
            g++;
            r += 5;
        }
        else
        {
            g -= 5;
            r--;
        }
        if (!(idx & 1))
        {
            hd_style(seg, HD_LEFT);
            AddPrim(ordering_table, seg);
        }
        ++idx;
    }
    while (idx < 32)
    {
        POLY_F4 *seg = &level_panels.ring[0][packet_idx][idx];
        setRGB0(seg, r, g, 0);
        if (idx < 16)
        {
            g++;
            r += 5;
        }
        else
        {
            g -= 5;
            r--;
        }
        if (!(idx & 1))
        {
            hd_style(seg, HD_LEFT);
            AddPrim(ordering_table, seg);
        }
        ++idx;
    }
    for (idx = 0; idx < 4; ++idx)
    {
        uint32 timer = level_panels.damage_ticks[idx];
        if (!timer)
            continue;
        --timer;
        level_panels.damage_ticks[idx] = timer;
        if ((sint32)timer < 0)
            timer = 0;
        POLY_F3 *arc = &level_panels.damage_arcs[packet_idx][arc_idx[idx]];
        level_panels.damage_ticks[idx] = timer;
        hd_style(arc, HD_LEFT);
        AddPrim(ordering_table, arc);
        setSemiTrans(arc, timer < 25);
    }
    POLY_FT4 *compass = &level_panels.compass[packet_idx];
    hd_style(compass, HD_COMPASS);
    AddPrim(ordering_table, compass);
}

static void level_init_damage_arcs(void)
{
    FUNCTION_MARKER(0x80060548, "LEVEL.BIN");
    for (sint32 angle = 0; angle < 4096; angle += 1024)
    {
        sint32 c_a = rcos(angle + 512);
        sint32 s_a = rsin(angle + 512);
        sint32 c_b = rcos(angle + 1536);
        sint32 s_b = rsin(angle + 1536);
        for (uint32 packet_idx = 0; packet_idx < 2; ++packet_idx)
        {
            POLY_F3 *arc = &level_panels.damage_arcs[packet_idx][angle / 1024];
            setPolyF3(arc);
            setRGB0(arc, 64, 0, 0);
            setSemiTrans(arc, 1);
            setXY3(arc, 60, 44, ((s_a * 20) >> 12) * 2 + 60, 44 - ((c_a * 20) >> 12), ((s_b * 20) >> 12) * 2 + 60, 44 - ((c_b * 20) >> 12));
        }
    }
}

uint32 level_create_panel(uint32 x, uint32 y, uint32 width, uint32 height, uint32 border, uint32 r, uint32 g, uint32 b, uint32 count, uint32 blend, uint32 mask)
{
    FUNCTION_MARKER(0x8004E798, "LEVEL.BIN");
    uint32 idx = hud_allocate_panel(count, border);
    HUD_PANEL *panel = &level_panels.panels[idx];
    level_move_panel(idx, x, y);
    level_resize_panel(idx, width, height);
    level_tint_panel(idx, r, g, b);
    panel->blend = (uint8)blend;
    panel->mask = mask;
    panel->active = 1;
    return idx;
}

void level_remove_panel(uint32 idx)
{
    FUNCTION_MARKER(0x8004EB98, "LEVEL.BIN");
    level_panels.panels[idx].active = 0;
}

static void level_move_panel(uint32 idx, uint32 x, uint32 y)
{
    FUNCTION_MARKER(0x8004EBC0, "LEVEL.BIN");
    hud_move_panel(&level_panels.panels[idx], x, y);
}

static void level_resize_panel(uint32 idx, uint32 width, uint32 height)
{
    FUNCTION_MARKER(0x8004EE0C, "LEVEL.BIN");
    hud_resize_panel(&level_panels.panels[idx], width, height);
}

static void level_tint_panel(uint32 idx, uint32 r, uint32 g, uint32 b)
{
    FUNCTION_MARKER(0x8004F21C, "LEVEL.BIN");
    hud_tint_panel(&level_panels.panels[idx], r, g, b);
}

void level_draw_panels(uint32 channel)
{
    uint32 limit, cursor, kind, slot, idx, count;
    uint16 page;
    DR_MODE *draw_mode;
    FUNCTION_MARKER(0x8004E8FC, "LEVEL.BIN");
    kind = level_disp.packet_idx;
    cursor = level_packet_cursor(kind, &limit);
    limit -= 12;
    for (slot = 0; slot < 9; ++slot)
    {
        HUD_PANEL *panel = &level_panels.panels[slot];
        if (!panel->active || !(panel->mask & 1u << (channel & 31)))
            continue;
        if (limit < cursor)
        {
            level_commit_packets(limit);
            break;
        }
        count = panel->layers * (panel->border ? 5 : 1);
        for (idx = 0; idx < count; ++idx)
        {
            POLY_F4 *quad = &panel->quads[idx][kind];
            if (level_pause.active && slot == level_panels.pause_panel[channel])
                hd_style(quad, HD_FILL);
            AddPrim(level_disp.ordering, quad);
        }
        page = GetTPage(0, panel->blend, 0, 0);
        draw_mode = (DR_MODE *)packet_span(cursor, sizeof(*draw_mode));
        SetDrawMode(draw_mode, 1, 0, page, 0);
        AddPrim(level_disp.ordering, draw_mode);
        cursor += 12;
    }
    level_commit_packets(cursor);
}

static void level_project_reticle(uint32 owner)
{
    uint32 saved_transform[8];
    uint32 *ordering_table, packet, end;
    uint32 control, sight_x, next_control, sight_y, x, y, z, proj, idx, tag, head;
    static const sint32 coords[4][4] = {
        {0,   -12, 0,  -5},
        {0,   12,  0,  5 },
        {-18, 0,   -8, 0 },
        {18,  0,   8,  0 },
    };

    FUNCTION_MARKER(0x8007C71C, "LEVEL.BIN");
    ordering_table = level_disp.ordering;
    packet = level_packet_cursor(level_disp.packet_idx, &end);
    end -= 16;
    if (packet + 64 > end)
        return;

    for (idx = 0; idx < 8; idx += 2)
    {
        control = xport_gte_read_control(idx);
        next_control = xport_gte_read_control(idx + 1);
        saved_transform[idx] = control;
        saved_transform[idx + 1] = next_control;
    }

    SetRotMatrix(&level_disp.camera);
    SetTransMatrix(&level_disp.camera);

    x = (uint16)(registered_actor_slot(owner)->player.sight.target.wrap.x >> 16);
    y = (uint16)(registered_actor_slot(owner)->player.sight.target.wrap.y >> 16);
    z = (uint16)(registered_actor_slot(owner)->player.sight.target.wrap.z >> 16);
    xport_gte_write_data(0, x | y << 16);
    /* data register 1 consumes only z; original private padding is not an input */
    xport_gte_write_data(1, z);
    xport_gte_execute(0x180001);
    proj = xport_gte_read_data(14);
    x = proj & 0xFFFF;
    y = proj >> 16;
    sight_x = registered_actor_slot(owner)->player.sight.x;
    registered_actor_slot(owner)->player.sight.offset_x = ((uint16)(x - sight_x));
    sight_y = registered_actor_slot(owner)->player.sight.y;
    registered_actor_slot(owner)->player.sight.offset_y = ((uint16)(y - sight_y));
    for (idx = 0; idx < 8; idx += 2)
    {
        next_control = saved_transform[idx + 1];
        xport_gte_write_control(idx, saved_transform[idx]);
        xport_gte_write_control(idx + 1, next_control);
    }

    for (idx = 0; idx < 4; ++idx)
    {
        /* SDK 8001DB40 sets a LINE_F2, despite the Ghidra triangle annotation */
        LINE_F2 *line = packet_span(packet, sizeof(*line));
        setLineF2(line);
        line->rgbc.r = (uint8)0x80;
        line->rgbc.g = (uint8)0x20;
        line->rgbc.b = (uint8)0x20;
        line->p[0].x = (sint16)((uint16)((sint32)x + coords[idx][0]));
        line->p[0].y = (sint16)((uint16)((sint32)y + coords[idx][1]));
        if (idx >= 2)
            tag = line->tag;
        line->p[1].x = (sint16)((uint16)((sint32)x + coords[idx][2]));
        if (idx < 2)
            tag = line->tag;
        line->p[1].y = (sint16)((uint16)((sint32)y + coords[idx][3]));
        head = *ordering_table;
        line->tag = tag & 0xFF000000 | head & 0xFFFFFF;
        head = *ordering_table;
        *ordering_table = head & 0xFF000000 | gpu_packet_link((uintptr)line);
        packet += 16;
    }
    level_commit_packets(packet);
}

void level_center_reticle(uint32 object, uint32 pad_idx)
{
    uint32 axis, divisor, input_axis, decay, numerator, quotient, mag, limit, scr_coord;
    FUNCTION_MARKER(0x8007F084, "LEVEL.BIN");

    PLAYER_SIGHT *sight = &registered_actor_slot(object)->player.sight;
    for (axis = 0; axis < 2; ++axis)
    {
        uint32 *input = axis ? &sight->pitch_input : &sight->yaw_input;
        uint16 *pos = axis ? &sight->y : &sight->x;
        uint16 bound = axis ? sight->limit_y : sight->limit_x;
        divisor = level_digital_gain(pad_idx, axis ? 2 : 3);
        input_axis = *input;
        decay = (sint32)(input_axis * 3) >> 2;
        numerator = decay * (axis ? 120 : 256);
        if (!divisor || divisor == 0xFFFFFFFF && numerator == 0x80000000)
            abort();
        quotient = (sint32)numerator / (sint32)divisor;
        *input = decay;
        mag = control_mag((uint32)(sint32)(sint16)quotient);
        limit = bound;
        scr_coord = quotient + (axis ? 131 : 256);
        if (((sint16)bound) < (sint32)mag)
        {
            input_axis = *input;
            scr_coord = (sint32)input_axis > 0 ? limit + (axis ? 131 : 256) : (axis ? 131 : 256) - limit;
        }
        *pos = (uint16)scr_coord;
    }
}

void level_draw_reticle(uint32 object, uint32 first_bone, uint32 second_bone)
{
    uint32 *ordering, limit, packet, mode, flags, x, y, idx, header, tag;
    uint32 x0[4], y0[4], x1[4], y1[4];
    FUNCTION_MARKER(0x8007CAF8, "LEVEL.BIN");

    if (!classic_controls())
        return;
    ordering = level_disp.ordering;
    packet = level_packet_cursor(level_disp.packet_idx, &limit);
    limit -= 16;
    if (packet + 64 > limit)
        return;
    mode = registered_actor_slot(object)->player.sight.mode;
    if (mode == 6)
        return;
    flags = registered_actor_slot(object)->player.flags;
    if (!(flags & 0x20))
        return;
    if (!mode && !(flags & 0x1800000))
    {
        level_project_reticle(object);
        return;
    }
    x = registered_actor_slot(object)->player.sight.x;
    if (!mode)
        x += registered_actor_slot(object)->player.sight.offset_x;
    y = registered_actor_slot(object)->player.sight.y;
    if (!mode)
        y += registered_actor_slot(object)->player.sight.offset_y;
    mode = registered_actor_slot(object)->player.sight.mode;
    x0[0] = x;
    x1[0] = x;
    if (mode == 5)
    {
        y0[0] = y - 8;
        y1[0] = y + 6;
        x0[1] = x - 24;
        y0[1] = y - 18;
        x1[1] = x + 24;
        y1[1] = y - 18;
        x0[2] = x - 32;
        y0[2] = y - 12;
        x1[2] = x - 8;
        y1[2] = y + 16;
        x0[3] = x + 32;
        y0[3] = y - 12;
        x1[3] = x + 8;
        y1[3] = y + 16;
    }
    else
    {
        y0[0] = y - 12;
        y1[0] = y - 5;
        x0[1] = x;
        y0[1] = y + 12;
        x1[1] = x;
        y1[1] = y + 5;
        x0[2] = x - 18;
        y0[2] = y;
        x1[2] = x - 8;
        y1[2] = y;
        x0[3] = x + 18;
        y0[3] = y;
        x1[3] = x + 8;
        y1[3] = y;
    }
    for (idx = 0; idx < 4; ++idx)
    {
        LINE_F2 *line = packet_span(packet + idx * 16, sizeof(*line));
        setLineF2(line);
        if (!idx)
            line->p[0].y = (sint16)((uint16)y0[idx]);
        header = 0;
        if (!idx || mode != 5)
            header = line->tag;
        if (idx)
        {
            if (idx == 1 && mode != 5)
                line->p[0].y = (sint16)((uint16)y0[idx]);
            else
                line->p[0].x = (sint16)((uint16)x0[idx]);
        }
        line->rgbc.r = (uint8)0x80;
        line->rgbc.g = (uint8)0x20;
        line->rgbc.b = (uint8)0x20;
        if (!idx || idx == 1 && mode != 5)
            line->p[0].x = (sint16)((uint16)x0[idx]);
        else
            line->p[0].y = (sint16)((uint16)y0[idx]);
        line->p[1].x = (sint16)((uint16)x1[idx]);
        line->p[1].y = (sint16)((uint16)y1[idx]);
        if (idx && mode == 5)
            header = line->tag;
        line->tag = header & 0xFF000000 | ordering[1] & 0xFFFFFF;
        tag = ordering[1];
        ordering[1] = tag & 0xFF000000 | gpu_packet_link((uintptr)line);
    }
    level_commit_packets(packet + 64);
}

void level_update_ammo_text(uint32 owner)
{
    sint32 idx, loaded, weapon_kind, reserve;
    FUNCTION_MARKER(0x800467EC, "LEVEL.BIN");
    if (lan_coop() && registered_actor_slot(owner)->player.port != lan_slot())
        return;
    idx = (sint8)registered_actor_slot(owner)->inventory.selection.active.slot;
    loaded = (sint16)*weapon_magazine(&registered_actor_slot(owner)->inventory, idx);
    weapon_kind = (sint8)equipped_weapon_kind(idx);
    reserve = (sint16)*weapon_reserve(&registered_actor_slot(owner)->inventory, idx);
    if (weapon_kind == 7)
    {
        level_text.players[0].loaded[0] = 0;
        level_text.players[0].reserve[0] = 0;
    }
    else
    {
        level_format_ammo(level_text.players[0].loaded, loaded, 0, 2);
        level_format_ammo(level_text.players[0].reserve, reserve, 0, 3);
    }
}

void level_register_ammo_text(uint32 player)
{
    PLAYER_HUD *hud;
    uint32 mask;
    FUNCTION_MARKER(0x80046874, "LEVEL.BIN");
    hud = &level_text.players[0];
    POLY_FT4 *icons = actor_ammo_icons(player);
    for (uint32 i = 0; i < 2; ++i)
    {
        POLY_FT4 *packet = &icons[i];
        SetPolyFT4(packet);
        setRGB0(packet, 128, 128, 128);
        setXY4(packet, 415, 15, 447, 15, 415, 35, 447, 35);
        packet->p[1].attr = 15;
    }
    hud->loaded[2] = 0;
    hud->reserve[3] = 0;
    level_update_ammo_text(player);
    mask = lan_coop() ? 1 : 1u << (registered_actor_slot(player)->player.port & 31);
    level_add_text(hud->reserve, 0x1C5, 0x12, 100, 100, 100, 0, 0xFFFFFFFF, 0xFF, mask, 0);
    level_add_text(hud->loaded, 0x17C, 0x12, 100, 100, 100, 0, 0xFFFFFFFF, 0xFF, mask, 0);
    level_update_ammo_icon(player);
}

static void level_format_ammo(char *dst, sint32 rounds, uint32 offset, uint32 width)
{
    FUNCTION_MARKER(0x80046700, "LEVEL.BIN");
    if (width == 3)
    {
        if (rounds < 100)
        {
            dst[offset] = (char)0x20u;
        }
        else
        {
            dst[offset] = (char)(rounds / 100 + 0x30u);
            rounds %= 100;
        }
        offset += 1;
    }
    if (rounds < 10)
    {
        if ((uint32)(offset ? (uint8)dst[offset - 1] : 0) == 0x20u || width == 2)
            dst[offset] = (char)0x20u;
        else
            dst[offset] = (char)0x30u;
    }
    else
    {
        dst[offset] = (char)(rounds / 10 + 0x30u);
        rounds %= 10;
    }
    dst[offset + 1] = (char)(rounds + 0x30u);
}

void level_add_ammo(uint32 object, uint32 idx, uint32 amount)
{
    uint32 active, voice_flags;
    sint32 reserve, maximum, sum, kind_idx, sample, bank;
    FUNCTION_MARKER(0x8004301C, "LEVEL.BIN");
    reserve = (sint16)registered_actor_slot(object)->inventory.reserve[idx];
    if (reserve < 0)
        registered_actor_slot(object)->inventory.reserve[idx] = (uint16)amount;
    else
    {
        maximum = (sint16)registered_actor_slot(object)->inventory.ceiling[idx];
        sum = reserve + amount;
        registered_actor_slot(object)->inventory.reserve[idx] = (uint16)(sum < maximum ? sum : maximum);
    }
    level_update_ammo_text(object);
    kind_idx = (sint8)level_loadout.kinds[idx];
    sample = level_weapons[kind_idx].reload.sample;
    if (sample < 0)
        return;
    active = registered_actor_slot(object)->inventory.selection.active.kind;
    voice_flags = level_weapons[active].flags;
    bank = level_weapons[kind_idx].reload.bank;
    voice_flags = voice_flags >> 3 & 2;
    if (bank < 0)
    {
        uint32 material_number = level_weapons[kind_idx].material_number;
        bank = (sint16)level_material_at(material_number - 1)->sound_bank;
    }
    level_play_voice(bank, sample, object, 0x10000, 0, 0x7FFF, 0, 0, 0, 0, voice_flags);
}

void level_init_ammo_labels(void)
{
    static const uint16 label_bits[13] = {0xCF50, 0xCF60, 0xCF6C, 0xCF7C, 0xCF88, 0xCF98, 0xCF60, 0xD000, 0xCF50, 0xCF50, 0xCFA8, 0xCF60, 0xCF98};
    FUNCTION_MARKER(0x800469E0, "LEVEL.BIN");
    set_ammo_labels(label_bits);
}

void level_update_ammo_icon(uint32 player)
{
    uint32 pal, left, right, top, bottom, quad;
    sint32 weapon_slot;
    FUNCTION_MARKER(0x80046574, "LEVEL.BIN");
    weapon_slot = (sint8)registered_actor_slot(player)->inventory.selection.active.slot;
    if (weapon_slot == 1)
    {
        pal = 0x3DFF;
        left = 0xA0;
        right = 0xC0;
        top = 0xA0;
        bottom = 0xB4;
    }
    else if (weapon_slot == 2)
    {
        pal = 0x3FFF;
        left = 0xC0;
        right = 0xE0;
        top = 0xA0;
        bottom = 0xB4;
    }
    else if (weapon_slot == 3)
    {
        pal = 0x3E7F;
        left = 0xA0;
        right = 0xC0;
        top = 0xC0;
        bottom = 0xD4;
    }
    else
    {
        pal = 0x3DFE;
        left = 0x80;
        right = 0xA0;
        top = 0xA0;
        bottom = 0xB4;
    }
    POLY_FT4 *icons = actor_ammo_icons(player);
    for (quad = 0; quad < 2; ++quad)
    {
        icons[quad].p[0].attr = (uint16)pal;
        setUV4(&icons[quad], left, top, right, top, left, bottom, right, bottom);
    }
    level_update_ammo_text(player);
}

void level_before_text_cleanup(void)
{
    FUNCTION_MARKER(0x80086B18, "LEVEL.BIN");
}

void level_clear_text(void)
{
    uint32 idx;
    FUNCTION_MARKER(0x8005F260, "LEVEL.BIN");
    for (idx = 0; idx < 50; ++idx)
    {
        level_text.rows[49 - idx].text = 0;
    }
    level_text.count = 0;
}

void level_remove_text_id(uint32 text_id)
{
    LEVEL_TEXT_ROW *text_row;
    uint32 idx = 0;
    FUNCTION_MARKER(0x8005F60C, "LEVEL.BIN");
    text_row = level_text.rows;
    text_id &= 0xFF;
    while ((sint32)idx < (sint32)level_text.count)
    {
        if (text_row->id == text_id)
            level_remove_text_at(idx);
        else
        {
            ++text_row;
            ++idx;
        }
    }
}

uint32 level_add_fading_text(const char *text, uint32 x, uint32 y, uint32 r, uint32 g, uint32 b, uint32 kind, uint32 lifetime, uint32 identifier, uint32 mask, uint32 fade_timer, uint32 hold_duration, uint32 r_step, uint32 g_step, uint32 b_step, uint8 *id_out)
{
    LEVEL_TEXT_ROW *text_row;
    uint32 idx, mag;
    sint32 b_duration, g_duration, r_duration;
    FUNCTION_MARKER(0x8005F3E8, "LEVEL.BIN");
    r &= 255;
    g &= 255;
    b &= 255;
    kind &= 255;
    identifier &= 255;
    r_step &= 255;
    g_step &= 255;
    b_step &= 255;
    idx = level_add_text(text, x, y, r, g, b, kind, lifetime, identifier, mask, id_out) & 255;
    /* original byte truncation makes the word sentinel check unreachable */
    if ((sint32)hold_duration < 0)
    {
        mag = 0 - hold_duration;
        if (!b_step)
        {
            runtime_error("original division BREAK 0x1c00", 0x8005F49C);
            return idx;
        }
        b_duration = (sint32)(mag - b) / (sint32)b_step;
        if (!g_step)
        {
            runtime_error("original division BREAK 0x1c00", 0x8005F4D0);
            return idx;
        }
        g_duration = (sint32)(mag - g) / (sint32)g_step;
        if (!r_step)
        {
            runtime_error("original division BREAK 0x1c00", 0x8005F504);
            return idx;
        }
        r_duration = (sint32)(mag - r) / (sint32)r_step;
        if (g_duration < b_duration)
            b_duration = g_duration;
        if (r_duration < b_duration)
            b_duration = r_duration;
        hold_duration = b_duration;
    }
    if (idx >= 50)
        return idx;
    text_row = &level_text.rows[idx];
    text_row->hold = hold_duration;
    text_row->r_step = (uint8)r_step;
    text_row->g_step = (uint8)g_step;
    text_row->b_step = (uint8)b_step;
    text_row->fade_timer = fade_timer;
    return idx;
}

static void level_remove_text_at(uint32 idx)
{
    uint32 count;
    FUNCTION_MARKER(0x8005F5A0, "LEVEL.BIN");
    count = level_text.count - 1;
    level_text.count = count;
    level_text.rows[idx] = level_text.rows[count];
}

void level_update_text(void)
{
    LEVEL_TEXT_ROW *text_row;
    uint32 idx = 0, timer, hold, green, green_step;
    sint32 r, g, b;
    FUNCTION_MARKER(0x8005F69C, "LEVEL.BIN");
    if ((sint32)level_text.count > 0)
    {
        do
        {
            text_row = &level_text.rows[idx];
            timer = text_row->lifetime;
            if (timer == 0xFFFFFFFF)
                idx++;
            else
            {
                timer--;
                text_row->lifetime = timer;
                if ((sint32)timer > 0)
                    idx++;
                else
                    level_remove_text_at(idx);
            }
        } while ((sint32)idx < (sint32)level_text.count);
    }
    idx = 0;
    text_row = level_text.rows;
    while ((sint32)idx < (sint32)level_text.count)
    {
        timer = text_row->fade_timer;
        if ((sint32)timer < 0)
            goto next_rec;
        if ((sint32)timer > 0)
        {
            hold = text_row->hold;
            text_row->fade_timer = timer - 1;
            if ((sint32)hold <= 0)
                goto next_rec;
            if (hold != 0x7FFF)
                text_row->hold = hold - 1;
            r = text_row->r + text_row->r_step;
            if (r > 255)
                r = 255;
            green = text_row->g;
            green_step = text_row->g_step;
            text_row->r = (uint8)r;
            g = green + green_step;
            if (g > 255)
                g = 255;
            b = text_row->b + text_row->b_step;
            text_row->g = (uint8)g;
            if (b > 255)
                b = 255;
        }
        else
        {
            r = text_row->r - text_row->r_step;
            if (r <= 0)
                r = 0;
            green = text_row->g;
            green_step = text_row->g_step;
            text_row->r = (uint8)r;
            g = (sint32)green - (sint32)green_step;
            if (g <= 0)
                g = 0;
            b = text_row->b - text_row->b_step;
            text_row->g = (uint8)g;
            if (b <= 0)
                b = 0;
        }
        text_row->b = (uint8)b;
    next_rec:
        ++text_row;
        idx++;
    }
}

sint32 level_add_text(const char *text, uint32 x, uint32 y, uint32 r, uint32 g, uint32 b, uint32 kind, uint32 duration, uint32 identifier, uint32 mask, uint8 *id_out)
{
    LEVEL_TEXT_ROW *text_row;
    uint32 row_idx, scan, generated, existing_id, count;
    FUNCTION_MARKER(0x8005F28C, "LEVEL.BIN");
    row_idx = level_text.count;
    if ((sint32)row_idx >= 50)
        return -1;
    text_row = &level_text.rows[row_idx];
    text_row->text = text;
    text_row->x = (uint16)x;
    text_row->y = (uint16)y;
    text_row->r = (uint8)r;
    text_row->g = (uint8)g;
    text_row->b = (uint8)b;
    text_row->kind = (uint8)kind;
    text_row->lifetime = duration;
    if ((identifier & 255) == 0xFE)
    {
        scan = 0;
        generated = (random_next() & 0x7F) + 120;
        if ((sint32)level_text.count > 0)
        {
            do
            {
                existing_id = level_text.rows[scan].id;
                scan++;
                if (existing_id == (generated & 255))
                {
                    scan = 0;
                    generated = (random_next() & 0x7F) + 120;
                }
            } while ((sint32)scan < (sint32)level_text.count);
        }
        if (!id_out)
            runtime_error("Missing text identifier output", identifier);
        *id_out = (uint8)generated;
        /* original uses the final scan index for this store */
        level_text.rows[scan].id = (uint8)generated;
    }
    else
        text_row->id = (uint8)identifier;
    count = level_text.count;
    text_row->fade_timer = 0xFFFFFFFE;
    text_row->mask = mask;
    level_text.count = count + 1;
    return (sint32)row_idx;
}

sint32 level_draw_text(uint32 *ordering_table, uint32 packet_idx, uint32 channel)
{
    LEVEL_TEXT_ROW *text_row;
    uint32 limit, reserved, cursor, clut, page, count = 0, row = 0;
    const char *text;
    uint32 mask, offset, character, row_count;
    SPRT *spr;
    DR_MODE *draw_mode;
    FUNCTION_MARKER(0x8005F86C, "LEVEL.BIN");
    clut = GetClut(0x3F0, 0xFA);
    reserved = text_buffer_begin(0, packet_idx, &limit);
    cursor = reserved + 12;
    row_count = level_text.count;
    limit -= 20;
    if ((sint32)row_count > 0)
    {
        mask = 1u << (channel & 31);
        text_row = level_text.rows;
        do
        {
            if (text_row->mask & mask)
            {
                text = text_row->text;
                character = (uint8)*text;
                offset = 0;
                if (character)
                {
                    do
                    {
                        if (limit < cursor)
                        {
                            level_commit_packets(limit);
                            return -1;
                        }
                        character = (uint8)*text;
                        if (character != 0x20)
                        {
                            spr = packet_span(cursor, sizeof(*spr));
                            SetSprt(spr);
                            if (text_row->kind)
                                spr->rgbc.code += 2;
                            spr->p[0].xy.x = (sint16)(text_row->x + offset);
                            spr->p[0].xy.y = (sint16)text_row->y;
                            spr->w = 10;
                            spr->h = 7;
                            if (character < 33 || character > 92)
                                runtime_error("Invalid level text glyph", character);
                            spr->p[0].uv.u = level_glyphs[character - 33].u;
                            spr->p[0].uv.v = level_glyphs[character - 33].v;
                            spr->rgbc.r = text_row->r;
                            spr->rgbc.g = text_row->g;
                            spr->rgbc.b = text_row->b;
                            spr->p[0].attr = (uint16)clut;
                            ++count;
                            if (online_playing() && text_row->id >= 240 && text_row->id < 244 && text_row->y == 32)
                                hd_style(spr, HD_NAME + text_row->id - 240);
                            else if (text_row->text == level_text.players[channel].loaded || text_row->text == level_text.players[channel].reserve)
                                hd_style(spr, HD_RIGHT);
                            AddPrim(ordering_table, spr);
                            cursor += 20;
                        }
                        text++;
                        character = (uint8)*text;
                        offset += 12;
                    } while (character);
                }
            }
            row_count = level_text.count;
            row++;
            ++text_row;
        } while ((sint32)row < (sint32)row_count);
    }
    page = GetTPage(0, 1, 0x3F8, 0);
    draw_mode = packet_span(reserved, sizeof(*draw_mode));
    SetDrawMode(draw_mode, 0, 1, page, 0);
    AddPrim(ordering_table, draw_mode);
    level_commit_packets(cursor);
    return (sint32)count;
}
