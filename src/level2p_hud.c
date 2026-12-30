#include "hd.h"
#include "lan.h"
#include "level2p_hud.h"

#include "psx_gpu.h"

#include "actors.h"
#include "controls.h"
#include "diagnostics.h"
#include "effects.h"
#include "game_main.h"
#include "graphics.h"
#include "hud.h"
#include "level2p_actors.h"
#include "level2p_controls.h"
#include "level2p_display.h"
#include "level2p_models.h"
#include "level2p_music.h"
#include "models.h"
#include "render.h"
#include "terrain.h"

static void multiplayer_draw_fade(uint32 owner);
static uint32 multiplayer_fade_rect(uint32 x, uint32 y, uint32 width, uint32 height, uint32 fade_in, uint32 fade_out, sint32 duration, sint32 input_delay, uint32 brightness, uint32 fade_target, uint32 input_mask);
static void multiplayer_move_panel(uint32 idx, uint32 x, uint32 y);
static void multiplayer_resize_panel(uint32 idx, uint32 width, uint32 height);
static void multiplayer_tint_panel(uint32 idx, uint32 r, uint32 g, uint32 b);
static void multiplayer_remove_text_at(uint32 idx);

static void multiplayer_update_fade(uint32 owner)
{
    ACTOR_FADE *fade;
    FUNCTION_MARKER(0x800501F0, "LEVEL2P.BIN");
    fade = actor_fade(owner);
    if ((sint32)fade->delay > 0)
    {
        if (!--fade->delay && fade->flags & 1)
            registered_actor_slot(owner)->draw = multiplayer_draw_fade;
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
        multiplayer_remove_actor(owner);
}

uint32 multiplayer_find_fade(void)
{
    uint32 candidate;
    FUNCTION_MARKER(0x800504E0, "LEVEL2P.BIN");
    candidate = actor_id(actors.head);
    while (candidate)
    {
        if (registered_actor_slot(candidate)->kind == 0x32)
            return candidate;
        candidate = actor_id(registered_actor_slot(candidate)->next);
    }
    return 0;
}

uint32 multiplayer_create_fade(uint32 flags, uint32 delay, uint32 duration, uint32 hold, uint32 r, uint32 g, uint32 b, uint32 target_r, uint32 target_g, uint32 target_b, const PSX_RECT *rect)
{
    uint32 owner;
    ACTOR_FADE *fade;
    sint32 divisor, r_step, g_step, b_step;
    FUNCTION_MARKER(0x80050528, "LEVEL2P.BIN");
    r = (uint8)r;
    g = (uint8)g;
    b = (uint8)b;
    target_r = (uint8)target_r;
    target_g = (uint8)target_g;
    target_b = (uint8)target_b;
    owner = multiplayer_allocate_actor(0, 0x74, 0xFFFFFFFF, 0, 0, 0, 0, 0);
    if (!owner)
        return 0;
    registered_actor_slot(owner)->kind = 0x32;
    registered_actor_slot(owner)->flags = 0x20000;
    registered_actor_slot(owner)->roles = 0x203;
    registered_actor_slot(owner)->col_mask = 0;
    registered_actor_slot(owner)->update = multiplayer_update_fade;
    if (delay)
        registered_actor_slot(owner)->draw = NULL;
    else if (flags & 1)
        registered_actor_slot(owner)->draw = multiplayer_draw_fade;
    registered_actor_slot(owner)->destroy = multiplayer_release_actor;
    registered_actor_slot(owner)->hit = NULL;
    registered_actor_slot(owner)->events = NULL;
    if (!(flags & 0x18))
        flags |= 0x18;
    divisor = (sint16)duration;
    if (!divisor)
    {
        runtime_error("Original fade division BREAK 0x1C00", 0x80050648);
    }
    /* byte differences cannot reach the original INT_MIN divided by -1 trap */
    r_step = ((sint32)target_r - (sint32)r) / divisor;
    g_step = ((sint32)target_g - (sint32)g) / divisor;
    b_step = ((sint32)target_b - (sint32)b) / divisor;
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
    fade->scale = flags & 4 ? 0x300000 : 0;
    fade->scale_step = flags & 4 ? 0x300000 / duration : 0;
    initialize_fade_packets(fade, rect);
    multiplayer_insert_after_cameras(owner);
    return owner;
}

static void multiplayer_update_scr_flash(uint32 owner)
{
    ACTOR_FADE *fade;
    FUNCTION_MARKER(0x80050A08, "LEVEL2P.BIN");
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
        multiplayer_remove_actor(owner);
}

static void multiplayer_draw_fade(uint32 owner)
{
    ACTOR_FADE *fade;
    FUNCTION_MARKER(0x800503D8, "LEVEL2P.BIN");
    fade = actor_fade(owner);
    uint32 channel = registered_actor_slot(actors.active_player)->player.port & 1;
    if (!(fade->flags & 8u << (channel & 31)))
        return;
    if (!(fade->flags & 1))
        return;
    setRGB0(&fade->packets.textured[level_disp.packet_idx], fade->r, fade->g, fade->b);
    hd_style(&fade->packets.textured[level_disp.packet_idx], HD_FILL);
    AddPrim(level_disp.ordering, &fade->packets.textured[level_disp.packet_idx]);
}

static void multiplayer_draw_scr_flash(uint32 owner)
{
    ACTOR_FADE *fade;
    FUNCTION_MARKER(0x80050B9C, "LEVEL2P.BIN");
    fade = actor_fade(owner);
    if (fade->delay)
        return;
    hd_style(&fade->packets.solid.fill[level_disp.packet_idx], HD_FILL);
    AddPrim(level_disp.ordering, &fade->packets.solid.fill[level_disp.packet_idx]);
    AddPrim(level_disp.ordering, &fade->packets.solid.mode[level_disp.packet_idx]);
}

uint32 multiplayer_fade_scr(uint32 width, uint32 height, uint32 fade_out, sint32 duration, sint32 input_delay, uint32 fade_target)
{
    FUNCTION_MARKER(0x80089E0C, "LEVEL2P.BIN");
    return multiplayer_fade_rect(0, 0, width, height, 0, fade_out & 0xFF, duration, input_delay, 0x80, fade_target & 0xFF, 0x800);
}

static uint32 multiplayer_fade_rect(uint32 x, uint32 y, uint32 width, uint32 height, uint32 fade_in, uint32 fade_out, sint32 duration, sint32 input_delay, uint32 brightness, uint32 fade_target, uint32 input_mask)
{
    FUNCTION_MARKER(0x800896A8, "LEVEL2P.BIN");
    return scr_fade(x, y, width, height, fade_in, fade_out, duration, input_delay, brightness, fade_target, input_mask, 1);
}

uint32 multiplayer_create_scr_flash(uint32 flags, uint32 delay, uint32 duration, uint32 hold, uint32 r, uint32 g, uint32 b, uint32 target_r, uint32 target_g, uint32 target_b)
{
    uint32 owner;
    ACTOR_FADE *fade;
    sint32 divisor, r_step, g_step, b_step;
    FUNCTION_MARKER(0x80050C78, "LEVEL2P.BIN");
    owner = multiplayer_allocate_actor(0, 100, 0xFFFFFFFF, 0, 0, 0, 0, 0);
    if (!owner)
        return owner;
    divisor = (sint16)duration;
    if (!divisor)
    {
        runtime_error("Original color division BREAK 0x1C00", 0x80050D2C);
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
    registered_actor_slot(owner)->update = multiplayer_update_scr_flash;
    registered_actor_slot(owner)->draw = multiplayer_draw_scr_flash;
    registered_actor_slot(owner)->destroy = multiplayer_release_actor;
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
    multiplayer_insert_after_cameras(owner);
    return owner;
}

void multiplayer_draw_scope(uint32 owner)
{
    static const uint32 controls[8] = {0x800, 0, 0x400, 0, 0x1000, 0, 0, 201};
    uint32 kind, *ordering_table, remaining;
    uint32 packet, limit, vertex_indices, color_a, color_b, color_c, idx, left;

    FUNCTION_MARKER(0x800777C8, "LEVEL2P.BIN");
    kind = level_disp.packet_idx;
    const SCENE_MATERIAL *model = registered_actor_slot(owner)->player.scope_material;
    ordering_table = level_disp.ordering;
    const MODEL_INDEX_LIST *faces = model->untextured;
    const uint32 *colors = model->colors;
    const uint32 *cursor = faces->packed;
    remaining = faces->count;
    packet = multiplayer_packet_cursor(kind, &limit);
    limit -= 28;
    if (limit < packet + remaining * 28)
        return;
    for (idx = 0; idx < 8; ++idx)
    {
        xport_gte_write_control(idx, controls[idx]);
    }
    xport_gte_write_control(26, 400);
    vertex_indices = *cursor;
    load_triangle_vertices(model, vertex_indices);
    while ((sint32)remaining > 0 && packet < limit)
    {
        xport_gte_execute(0x280030);
        vertex_indices = *cursor;
        ++cursor;
        --remaining;
        color_a = colors[vertex_indices & 1023];
        color_b = colors[vertex_indices >> 10 & 1023];
        color_c = colors[vertex_indices >> 20 & 1023];
        POLY_G3 *poly = packet_span(packet, sizeof(*poly));
        poly->p[0].xy.xy = xport_gte_read_data(12);
        poly->p[1].xy.xy = xport_gte_read_data(13);
        poly->p[2].xy.xy = xport_gte_read_data(14);
        poly->p[0].rgbc.rgbc = color_a;
        poly->p[1].rgbc.rgbc = color_b;
        poly->p[2].rgbc.rgbc = color_c;
        setPolyG3(poly);
        AddPrim(ordering_table + 1, poly);
        packet += sizeof(*poly);
        if ((sint32)remaining <= 0)
            break;
        vertex_indices = *cursor;
        load_triangle_vertices(model, vertex_indices);
    }
    xport_gte_write_control(26, level_disp.proj);
    left = 0;
    for (idx = 0; idx < 2; ++idx)
    {
        POLY_F4 *poly = packet_span(packet, sizeof(*poly));
        setPolyF4(poly);
        setRGB0(poly, 12, 4, 0);
        setXY4(poly, left, 0, left + 128, 0, left, 120, left + 128, 120);
        left += 384;
        AddPrim(ordering_table + 1, poly);
        packet += sizeof(*poly);
    }
    for (idx = 0; idx < 2; ++idx)
    {
        LINE_F2 *line = packet_span(packet, sizeof(*line));
        setLineF2(line);
        setRGB0(line, 128, 128, 128);
        line->p[0].x = idx ? 128 : 256;
        line->p[0].y = idx ? 60 : 0;
        line->p[1].x = idx ? 384 : 256;
        line->p[1].y = idx ? 60 : 120;
        AddPrim(ordering_table + 1, line);
        packet += sizeof(*line);
    }
    multiplayer_commit_packets(packet);
}

void multiplayer_draw_hud_packets(void)
{
    FUNCTION_MARKER(0x8005F45C, "LEVEL2P.BIN");
    for (uint32 idx = 0; idx < 12; ++idx)
    {
        HUD_PACKET_SLOT *slot = &level_panels.slots[idx];
        if (!slot->active || slot->flags & 8)
            continue;
        HUD_PACKET *packet = &slot->packet[level_disp.packet_idx];
        AddPrim(level_disp.ordering + slot->depth, packet);
    }
}

void multiplayer_draw_player_overlay(uint32 owner)
{
    uint32 channel;
    FUNCTION_MARKER(0x8007CE34, "LEVEL2P.BIN");
    channel = registered_actor_slot(owner)->player.port & 1;
    multiplayer_draw_panels(channel);
    hd_style(&actor_ammo_icons(owner)[level_disp.packet_idx], HD_RIGHT);
    AddPrim(level_disp.ordering, &actor_ammo_icons(owner)[level_disp.packet_idx]);
}

void multiplayer_draw_health_ring(uint32 owner)
{
    FUNCTION_MARKER(0x8005C624, "LEVEL2P.BIN");
    uint32 disabled = level_pause.active;
    uint32 channel = registered_actor_slot(owner)->player.port & 1;
    if (disabled)
        return;
    uint32 *ordering_table = level_disp.ordering;
    uint32 packet_idx = level_disp.packet_idx;
    sint32 empty = 32 - (sint16)(registered_actor_slot(owner)->health >> 16);
    multiplayer_draw_radar(owner, channel, ordering_table, packet_idx);
    uint32 r = 0, g = 64;
    uint32 idx = 0;
    while (idx < 32 && (sint32)idx < empty)
    {
        POLY_F4 *seg = &level_panels.ring[channel][packet_idx][idx];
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
        POLY_F4 *seg = &level_panels.ring[channel][packet_idx][idx];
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
}

void multiplayer_init_health_ring(uint32 channel)
{
    FUNCTION_MARKER(0x8005BF8C, "LEVEL2P.BIN");
    _Static_assert(sizeof(POLY_F4) == 24, "paired ring segments");
    for (sint32 angle = 0; angle < 4096; angle += 128)
    {
        sint32 c_a = rcos(angle);
        sint32 s_a = rsin(angle);
        sint32 c_b = rcos(angle + 128);
        sint32 s_b = rsin(angle + 128);
        for (uint32 packet_idx = 0; packet_idx < 2; ++packet_idx)
        {
            uint32 idx = angle / 128;
            POLY_F4 *seg = &level_panels.ring[channel][packet_idx][idx];
            /* one DMA tag spans two consecutive quads and the intervening zero word */
            if (idx & 1)
                seg->tag = 0;
            else
                setlen(seg, 11);
            setcode(seg, 0x28);
            setXY4(seg, ((s_a * 16 + 2048) >> 12) * 2 + 60, 44 - ((c_a * 16 + 2048) >> 12), ((s_a * 12 + 2048) >> 12) * 2 + 60, 44 - ((c_a * 12 + 2048) >> 12), ((s_b * 16 + 2048) >> 12) * 2 + 60, 44 - ((c_b * 16 + 2048) >> 12), ((s_b * 12 + 2048) >> 12) * 2 + 60, 44 - ((c_b * 12 + 2048) >> 12));
        }
    }
    multiplayer_init_radar(channel);
}

void multiplayer_clear_hud_packets(void)
{
    FUNCTION_MARKER(0x8005F418, "LEVEL2P.BIN");
    for (uint32 idx = 0; idx < 12; ++idx)
    {
        level_panels.slots[idx].active = 0;
    }
}

PLAYER_HUD *player_hud(uint32 port)
{
    if (port >= online_capacity())
        runtime_error("Invalid HUD port", port);
    return &level_text.players[port];
}

uint32 multiplayer_create_panel(uint32 x, uint32 y, uint32 width, uint32 height, uint32 border, uint32 r, uint32 g, uint32 b, uint32 count, uint32 blend, uint32 mask)
{
    FUNCTION_MARKER(0x8004F500, "LEVEL2P.BIN");
    uint32 idx = hud_allocate_panel(count, border);
    HUD_PANEL *panel = &level_panels.panels[idx];
    multiplayer_move_panel(idx, x, y);
    multiplayer_resize_panel(idx, width, height);
    multiplayer_tint_panel(idx, r, g, b);
    panel->blend = (uint8)blend;
    panel->mask = mask;
    panel->active = 1;
    return idx;
}

void multiplayer_draw_panels(uint32 channel)
{
    uint32 limit, cursor, kind, slot, idx, count;
    uint16 page;
    DR_MODE *draw_mode;
    FUNCTION_MARKER(0x8004F664, "LEVEL2P.BIN");
    kind = level_disp.packet_idx;
    cursor = multiplayer_packet_cursor(kind, &limit);
    limit -= 12;
    for (slot = 0; slot < 9; ++slot)
    {
        HUD_PANEL *panel = &level_panels.panels[slot];
        if (!panel->active || !(panel->mask & 1u << (channel & 31)))
            continue;
        if (limit < cursor)
        {
            multiplayer_commit_packets(limit);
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
    multiplayer_commit_packets(cursor);
}

void multiplayer_remove_panel(uint32 idx)
{
    FUNCTION_MARKER(0x8004F900, "LEVEL2P.BIN");
    level_panels.panels[idx].active = 0;
}

static void multiplayer_move_panel(uint32 idx, uint32 x, uint32 y)
{
    FUNCTION_MARKER(0x8004F928, "LEVEL2P.BIN");
    hud_move_panel(&level_panels.panels[idx], x, y);
}

static void multiplayer_resize_panel(uint32 idx, uint32 width, uint32 height)
{
    FUNCTION_MARKER(0x8004FB74, "LEVEL2P.BIN");
    hud_resize_panel(&level_panels.panels[idx], width, height);
}

static void multiplayer_tint_panel(uint32 idx, uint32 r, uint32 g, uint32 b)
{
    FUNCTION_MARKER(0x8004FF84, "LEVEL2P.BIN");
    hud_tint_panel(&level_panels.panels[idx], r, g, b);
}

static uint32 multiplayer_radar_distance_fixed(uint32 owner, uint32 other)
{
    uint32 x, z, other_x, owner_x, owner_z;
    FUNCTION_MARKER(0x8006888C, "LEVEL2P.BIN");
    other_x = registered_actor_slot(other)->motion.pos.wrap.x;
    owner_x = registered_actor_slot(owner)->motion.pos.wrap.x;
    z = registered_actor_slot(other)->motion.pos.wrap.z;
    x = other_x - owner_x;
    owner_z = registered_actor_slot(owner)->motion.pos.wrap.z;
    if ((sint32)x < 0)
        x = 0 - x;
    z -= owner_z;
    if ((sint32)z < 0)
        z = 0 - z;
    return x + z - ((sint32)((sint32)z < (sint32)x ? z : x) >> 1);
}

uint32 multiplayer_draw_radar(uint32 owner, uint32 channel, uint32 *ordering_table, uint32 buffer)
{
    uint32 saved_transform[8];
    VECTOR translation = {0};
    MATRIX matrix = {0};
    SVECTOR point;
    uint32 idx, other, inverse_yaw, control, other_x, other_z, other_y, next_control, owner_x, owner_z, owner_y;
    uint32 delta, mac_x, mac_z, scr_x, scr_y, color;
    sint32 distance, height;
    FUNCTION_MARKER(0x8005C1A8, "LEVEL2P.BIN");
    for (idx = 0; idx < 8; idx += 2)
    {
        control = xport_gte_read_control(idx);
        next_control = xport_gte_read_control(idx + 1);
        saved_transform[idx] = control;
        saved_transform[idx + 1] = next_control;
    }
    LINE_F2 *lines = level_panels.radar[channel][buffer];
    for (idx = 0; idx < 2; ++idx)
    {
        LINE_F2 *line = &lines[idx];
        hd_style(line, HD_LEFT);
        AddPrim(ordering_table, line);
    }
    uint32 marker = 2;
    for (uint32 i = 0; i < online_capacity(); ++i)
    {
        other = actors.players[i];
        if (!online_present(i) || other == owner)
            continue;
        distance = (sint32)multiplayer_radar_distance_fixed(owner, other) >> 16;
        other_x = registered_actor_slot(other)->motion.pos.wrap.x;
        owner_x = registered_actor_slot(owner)->motion.pos.wrap.x;
        delta = other_x - owner_x;
        point.vy = 0;
        if (distance >= 0x1401)
        {
            point.vx = (sint16)(((sint32)delta >> 16) * 0x1400 / distance);
            other_z = registered_actor_slot(other)->motion.pos.wrap.z;
            owner_z = registered_actor_slot(owner)->motion.pos.wrap.z;
            point.vz = (sint16)(((sint32)(other_z - owner_z) >> 16) * 0x1400 / distance);
        }
        else
        {
            point.vx = (sint16)((sint32)delta >> 16);
            other_z = registered_actor_slot(other)->motion.pos.wrap.z;
            owner_z = registered_actor_slot(owner)->motion.pos.wrap.z;
            point.vz = (sint16)((sint32)(other_z - owner_z) >> 16);
        }
        matrix.m[2][2] = 0x1000;
        matrix.m[1][1] = 0x1000;
        matrix.m[0][0] = 0x1000;
        inverse_yaw = 0 - registered_actor_slot(owner)->motion.rot.wrap.y;
        RotMatrixY((sint32)inverse_yaw >> 16, &matrix);
        TransMatrix(&matrix, &translation);
        SetRotMatrix(&matrix);
        SetTransMatrix(&matrix);
        xport_gte_write_data(0, ((uint16)point.vx) | (uint32)(uint16)point.vy << 16);
        xport_gte_write_data(1, point.vz);
        xport_gte_execute(0x486012);
        mac_x = xport_gte_read_data(25);
        xport_gte_read_data(26);
        mac_z = xport_gte_read_data(27);
        other_y = registered_actor_slot(other)->motion.pos.wrap.y;
        owner_y = registered_actor_slot(owner)->motion.pos.wrap.y;
        height = (sint32)(owner_y - other_y) >> 18;
        if (height > 100)
            height = 100;
        else if (height < -100)
            height = -100;
        scr_x = (mac_x >> 8) + 60;
        scr_y = ((0 - mac_z) >> 9) + 44;
        color = 100 - (uint32)height;
        for (idx = marker; idx < marker + 2; ++idx)
        {
            LINE_F2 *line = &lines[idx];
            if (idx & 1)
                setXY2(line, scr_x, scr_y - 1, scr_x, scr_y + 1);
            else
                setXY2(line, scr_x - 1, scr_y, scr_x + 1, scr_y);
            line->rgbc.r = (uint8)~color;
            line->rgbc.g = (uint8)(color + 32);
            hd_style(line, HD_LEFT);
            AddPrim(ordering_table, line);
        }
        marker += 2;
    }
    next_control = saved_transform[1];
    control = saved_transform[0];
    xport_gte_write_control(0, control);
    xport_gte_write_control(1, next_control);
    for (idx = 2; idx < 8; idx += 2)
    {
        next_control = saved_transform[idx + 1];
        control = saved_transform[idx];
        xport_gte_write_control(idx, control);
        xport_gte_write_control(idx + 1, next_control);
    }
    return control;
}

void multiplayer_init_radar(uint32 channel)
{
    FUNCTION_MARKER(0x8005BE40, "LEVEL2P.BIN");
    for (uint32 buffer = 0; buffer < 2; ++buffer)
    {
        LINE_F2 *lines = level_panels.radar[channel][buffer];
        for (uint32 idx = 0; idx < 2; ++idx)
        {
            game_init_line(&lines[idx]);
            setRGB0(&lines[idx], 64, 64, 220);
            if (idx == 0)
                setXY2(&lines[idx], 59, 44, 61, 44);
            else
                setXY2(&lines[idx], 60, 43, 60, 45);
        }
        for (uint32 idx = 2; idx < 8; ++idx)
        {
            game_init_line(&lines[idx]);
            setRGB0(&lines[idx], 255, 32, 32);
        }
    }
}

static void multiplayer_project_reticle(uint32 owner)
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

    FUNCTION_MARKER(0x80079290, "LEVEL2P.BIN");
    ordering_table = level_disp.ordering;
    packet = multiplayer_packet_cursor(level_disp.packet_idx, &end);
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
    /* data register 1 ignores the original private padding above z */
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
    multiplayer_commit_packets(packet);
}

void multiplayer_draw_reticle(uint32 object, uint32 first_bone, uint32 second_bone)
{
    uint32 *ordering, limit, packet, mode, flags, x, y, idx, header, tag;
    uint32 x0[4], y0[4], x1[4], y1[4];
    FUNCTION_MARKER(0x8007966C, "LEVEL2P.BIN");

    if (!classic_controls())
        return;
    ordering = level_disp.ordering;
    packet = multiplayer_packet_cursor(level_disp.packet_idx, &limit);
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
        multiplayer_project_reticle(object);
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
    multiplayer_commit_packets(packet + 64);
}

void multiplayer_center_reticle(uint32 owner, uint32 pad_idx)
{
    uint32 axis, center, divisor, input_axis, decay, numerator, quotient, mag, raw_limit, scr_coord;
    FUNCTION_MARKER(0x8007BC3C, "LEVEL2P.BIN");

    PLAYER_SIGHT *sight = &registered_actor_slot(owner)->player.sight;
    for (axis = 0; axis < 2; ++axis)
    {
        uint32 *input = axis ? &sight->pitch_input : &sight->yaw_input;
        uint16 *pos = axis ? &sight->y : &sight->x;
        uint16 bound = axis ? sight->limit_y : sight->limit_x;
        center = axis ? 71 : 256;
        divisor = multiplayer_digital_gain(pad_idx, axis ? 2 : 3);
        input_axis = *input;
        decay = (sint32)(input_axis * 3) >> 2;
        numerator = axis ? decay * 60 : decay << 8;
        if (!divisor)
        {
            runtime_error("Original reticle division BREAK 7", axis ? 0x8007BD20 : 0x8007BC88);
            return;
        }
        if (divisor == 0xFFFFFFFF && numerator == 0x80000000)
        {
            runtime_error("Original reticle division BREAK 6", axis ? 0x8007BD38 : 0x8007BCA0);
            return;
        }
        quotient = (sint32)numerator / (sint32)divisor;
        *input = decay;
        mag = control_mag((uint32)(sint32)(sint16)quotient);
        raw_limit = bound;
        scr_coord = quotient + center;
        if (((sint16)bound) < (sint32)mag)
        {
            input_axis = *input;
            scr_coord = (sint32)input_axis > 0 ? raw_limit + center : center - raw_limit;
        }
        *pos = (uint16)scr_coord;
    }
}

void multiplayer_update_ammo_icon(uint32 owner)
{
    uint32 pal, left, right, top, bottom, quad;
    sint32 weapon_slot;
    FUNCTION_MARKER(0x8004696C, "LEVEL2P.BIN");
    weapon_slot = (sint8)registered_actor_slot(owner)->inventory.selection.active.slot;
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
    POLY_FT4 *icons = actor_ammo_icons(owner);
    for (quad = 0; quad < 2; ++quad)
    {
        icons[quad].p[0].attr = (uint16)pal;
        setUV4(&icons[quad], left, top, right, top, left, bottom, right, bottom);
    }
    multiplayer_update_ammo_text(owner);
}

void multiplayer_register_ammo_text(uint32 owner)
{
    PLAYER_HUD *hud;
    uint32 mask;
    FUNCTION_MARKER(0x80046C6C, "LEVEL2P.BIN");
    if (online_playing() && registered_actor_slot(owner)->player.port != lan_slot())
        return;
    hud = player_hud(registered_actor_slot(owner)->player.port);
    POLY_FT4 *icons = actor_ammo_icons(owner);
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
    multiplayer_update_ammo_text(owner);
    mask = 1u << (registered_actor_slot(owner)->player.port & 1);
    multiplayer_add_text(hud->reserve, 0x1C5, 0x12, 100, 100, 100, 0, 0xFFFFFFFF, 0xFF, mask, 0);
    mask = 1u << (registered_actor_slot(owner)->player.port & 1);
    multiplayer_add_text(hud->loaded, 0x17C, 0x12, 100, 100, 100, 0, 0xFFFFFFFF, 0xFF, mask, 0);
    multiplayer_update_ammo_icon(owner);
}

void multiplayer_init_ammo_labels(void)
{
    static const uint16 label_bits[13] = {0xCDC8, 0xCDD8, 0xCDE4, 0xCDF4, 0xCE00, 0xCE10, 0xCDD8, 0xCE78, 0xCDC8, 0xCDC8, 0xCE20, 0xCDD8, 0xCE10};
    FUNCTION_MARKER(0x80046DD8, "LEVEL2P.BIN");
    set_ammo_labels(label_bits);
}

void multiplayer_add_ammo(uint32 owner, uint32 idx, uint32 amount)
{
    uint32 active, voice_flags;
    sint32 reserve, maximum, sum, kind_idx, sample, bank;
    FUNCTION_MARKER(0x800433C4, "LEVEL2P.BIN");
    reserve = (sint16)registered_actor_slot(owner)->inventory.reserve[idx];
    if (reserve < 0)
        registered_actor_slot(owner)->inventory.reserve[idx] = (uint16)amount;
    else
    {
        maximum = (sint16)registered_actor_slot(owner)->inventory.ceiling[idx];
        sum = reserve + amount;
        registered_actor_slot(owner)->inventory.reserve[idx] = (uint16)(sum < maximum ? sum : maximum);
    }
    multiplayer_update_ammo_text(owner);
    kind_idx = (sint8)level_loadout.kinds[idx];
    sample = level_weapons[kind_idx].reload.sample;
    if (sample < 0)
        return;
    active = registered_actor_slot(owner)->inventory.selection.active.kind;
    voice_flags = level_weapons[active].flags;
    bank = level_weapons[kind_idx].reload.bank;
    voice_flags = voice_flags >> 3 & 2;
    if (bank < 0)
    {
        uint32 material_number = level_weapons[kind_idx].material_number;
        bank = (sint16)multiplayer_material_at(material_number - 1)->sound_bank;
    }
    multiplayer_play_voice(bank, sample, owner, 0x10000, 0, 0x7FFF, 0, 0, 0, 0, voice_flags);
}

static void multiplayer_format_ammo(char *output, sint32 rounds, uint32 offset, uint32 width)
{
    uint32 prev;
    FUNCTION_MARKER(0x80046AF8, "LEVEL2P.BIN");
    if (width == 3)
    {
        if (rounds < 100)
            output[offset] = (char)0x20;
        else
        {
            output[offset] = (char)(rounds / 100 + 0x30);
            rounds %= 100;
        }
        ++offset;
    }
    if (rounds >= 10)
    {
        output[offset] = (char)(rounds / 10 + 0x30);
        rounds %= 10;
    }
    else
    {
        prev = offset ? (uint8)output[offset - 1] : 0;
        output[offset] = (char)(prev == 0x20 || width == 2 ? 0x20 : 0x30);
    }
    output[offset + 1] = (char)(rounds + 0x30);
}

void multiplayer_update_ammo_text(uint32 owner)
{
    PLAYER_HUD *hud;
    sint32 idx, loaded, weapon_kind, reserve;
    FUNCTION_MARKER(0x80046BE4, "LEVEL2P.BIN");
    hud = player_hud(registered_actor_slot(owner)->player.port);
    idx = (sint8)registered_actor_slot(owner)->inventory.selection.active.slot;
    loaded = (sint16)*weapon_magazine(&registered_actor_slot(owner)->inventory, idx);
    weapon_kind = (sint8)equipped_weapon_kind(idx);
    reserve = (sint16)*weapon_reserve(&registered_actor_slot(owner)->inventory, idx);
    if (weapon_kind == 7)
    {
        hud->loaded[0] = 0;
        hud->reserve[0] = 0;
    }
    else
    {
        multiplayer_format_ammo(hud->loaded, loaded, 0, 2);
        multiplayer_format_ammo(hud->reserve, reserve, 0, 3);
    }
}

void multiplayer_remove_text_id(uint32 text_id)
{
    LEVEL_TEXT_ROW *text_row;
    uint32 idx = 0;
    FUNCTION_MARKER(0x8005AF7C, "LEVEL2P.BIN");
    if ((sint32)level_text.count <= 0)
        return;
    text_row = level_text.rows;
    text_id &= 0xFF;
    do
    {
        if (text_row->id == text_id)
            multiplayer_remove_text_at(idx);
        else
        {
            ++text_row;
            ++idx;
        }
    } while ((sint32)idx < (sint32)level_text.count);
}

static void multiplayer_remove_text_at(uint32 idx)
{
    uint32 count;
    FUNCTION_MARKER(0x8005AF10, "LEVEL2P.BIN");
    count = level_text.count - 1;
    level_text.count = count;
    level_text.rows[idx] = level_text.rows[count];
}

sint32 multiplayer_draw_text(uint32 *ordering_table, uint32 packet_idx, uint32 channel)
{
    LEVEL_TEXT_ROW *text_row;
    uint32 limit, reserved, cursor, clut, page, count = 0, row = 0;
    const char *text;
    uint32 mask, offset, character, row_count;
    SPRT *spr;
    DR_MODE *draw_mode;
    FUNCTION_MARKER(0x8005B1DC, "LEVEL2P.BIN");
    clut = GetClut(0x3F0, 0xFA);
    reserved = text_buffer_begin(1, packet_idx, &limit);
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
                            multiplayer_commit_packets(limit);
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
    multiplayer_commit_packets(cursor);
    return count;
}

void multiplayer_clear_text(void)
{
    uint32 remaining = 50;
    FUNCTION_MARKER(0x8005ABD0, "LEVEL2P.BIN");
    do
    {
        --remaining;
        level_text.rows[remaining].text = 0;
    } while (remaining);
    level_text.count = 0;
}

uint32 multiplayer_add_fading_text(const char *text, uint32 x, uint32 y, uint32 r, uint32 g, uint32 b, uint32 kind, uint32 lifetime, uint32 identifier, uint32 mask, uint32 fade_timer, uint32 hold_duration, uint32 r_step, uint32 g_step, uint32 b_step, uint8 *id_out)
{
    LEVEL_TEXT_ROW *text_row;
    uint32 idx, mag;
    sint32 b_duration, g_duration, r_duration;
    FUNCTION_MARKER(0x8005AD58, "LEVEL2P.BIN");
    r &= 255;
    g &= 255;
    b &= 255;
    kind &= 255;
    identifier &= 255;
    r_step &= 255;
    g_step &= 255;
    b_step &= 255;
    idx = multiplayer_add_text(text, x, y, r, g, b, kind, lifetime, identifier, mask, id_out) & 255;
    /* original byte truncation makes the word sentinel check unreachable */
    if ((sint32)hold_duration < 0)
    {
        mag = 0 - hold_duration;
        if (!b_step)
        {
            runtime_error("original division BREAK 0x1c00", 0x8005AE0C);
            return idx;
        }
        b_duration = (sint32)(mag - b) / (sint32)b_step;
        if (!g_step)
        {
            runtime_error("original division BREAK 0x1c00", 0x8005AE40);
            return idx;
        }
        g_duration = (sint32)(mag - g) / (sint32)g_step;
        if (!r_step)
        {
            runtime_error("original division BREAK 0x1c00", 0x8005AE74);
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

void multiplayer_update_text(void)
{
    LEVEL_TEXT_ROW *text_row;
    uint32 idx = 0, timer, hold, green, green_step;
    sint32 r, g, b;
    FUNCTION_MARKER(0x8005B00C, "LEVEL2P.BIN");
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
                    multiplayer_remove_text_at(idx);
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

void multiplayer_before_text_cleanup(void)
{
    FUNCTION_MARKER(0x80085F78, "LEVEL2P.BIN");
}

sint32 multiplayer_add_text(const char *text, uint32 x, uint32 y, uint32 r, uint32 g, uint32 b, uint32 kind, uint32 duration, uint32 identifier, uint32 mask, uint8 *id_out)
{
    LEVEL_TEXT_ROW *text_row;
    uint32 row_idx, scan, generated, existing_id, count;
    FUNCTION_MARKER(0x8005ABFC, "LEVEL2P.BIN");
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
    return row_idx;
}
