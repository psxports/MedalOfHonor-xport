#include "hd.h"
#include "lan.h"
#include "effects.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "psx_gpu.h"
#include "psx_gte.h"

#include "actors.h"
#include "callbacks.h"
#include "controls.h"
#include "diagnostics.h"
#include "game_main.h"
#include "graphics.h"
#include "hud.h"
#include "level2p_actors.h"
#include "level2p_collision.h"
#include "level2p_contacts.h"
#include "level2p_controls.h"
#include "level2p_effects.h"
#include "level2p_explosions.h"
#include "level2p_music.h"
#include "level2p_particles.h"
#include "level2p_world.h"
#include "level_actors.h"
#include "level_collision.h"
#include "level_contacts.h"
#include "level_controls.h"
#include "level_effects.h"
#include "level_explosions.h"
#include "level_music.h"
#include "level_particles.h"
#include "level_world.h"
#include "models.h"
#include "render.h"
#include "surfaces.h"

typedef struct
{
    SPRT sprs[2][50];
    DR_MODE pages[2][25];
} SCREEN_FADE_PACKETS;

static SCREEN_FADE_PACKETS scr_fade_packet_storage;
static uint32 scr_fade_packet_owner;

IMPACT_MARKS impact_marks;

void aim_from_points(uint32 origin[3], uint32 angles[3], const SVECTOR *target, const SVECTOR *start_point, const SVECTOR *end_point)
{
    uint32 start[3], end[3];
    const SVECTOR *point = target ? target : end_point;
    end[0] = (uint32)point->vx << 16;
    end[1] = (uint32)point->vy << 16;
    end[2] = (uint32)point->vz << 16;
    if (target)
    {
        calculate_aim_angles(origin, end, angles, 0);
        angles[2] = 0;
    }
    else
    {
        start[0] = (uint32)start_point->vx << 16;
        start[1] = (uint32)start_point->vy << 16;
        start[2] = (uint32)start_point->vz << 16;
        calculate_aim_angles(start, end, angles, 0);
    }
}

void calculate_aim_angles(const uint32 origin[3], const uint32 target[3], uint32 angles[3], sint32 height)
{
    uint32 x_sq, sum, encoded_angle;
    sint32 x, z, y, len;
    z = (sint32)(target[2] - origin[2]) >> 16;
    encoded_angle = (uint32)ratan2((sint32)(target[0] - origin[0]) >> 16, z) << 16;
    angles[1] = encoded_angle;
    x = (sint32)(target[0] - origin[0]) >> 16;
    xport_gte_write_data(9, x);
    xport_gte_write_data(10, x);
    xport_gte_write_data(11, z);
    xport_gte_execute(0xA00428);
    y = (sint32)(target[1] - origin[1] - (height >> 1)) >> 16;
    x_sq = xport_gte_read_data(25);
    xport_gte_read_data(26);
    sum = x_sq + xport_gte_read_data(27);
    /* retain the original sqrt call's lzcs side effect */
    xport_gte_write_data(30, sum);
    len = SquareRoot0((sint32)sum);
    encoded_angle = 0 - ((uint32)ratan2(y, len) << 16);
    angles[0] = encoded_angle;
}

static ACTOR_SLOT *weapon_camera(uint32 owner, uint32 multiplayer)
{
    uint32 camera = player_camera(owner, multiplayer);
    return camera ? registered_actor_slot(camera) : NULL;
}

static SVECTOR muzzle_offset(const MODEL_INSTANCE *model)
{
    uint32 bone = model->material->anchor_bones[1];
    SVECTOR tip = model->material->anchor_offsets[1];
    /* some aim anchors sit beside the barrel, on the same end plane */
    if (!model->mesh_vertices || bone >= model->mesh_vertices->count)
        return tip;
    const MESH_GROUP *group = &model->mesh_vertices->grps[bone];
    sint32 left = 32767, right = -32768, top = 32767, bottom = -32768;
    for (uint32 i = 0; i < group->count; ++i)
    {
        const MESH_POINT *p = &group->points[i];
        sint32 x = (sint16)p->xy, y = (sint16)(p->xy >> 16);
        if ((sint16)p->z_pad != tip.vz || abs(x - tip.vx) > 24 || abs(y - tip.vy) > 24)
            continue;
        if (x < left)
            left = x;
        if (x > right)
            right = x;
        if (y < top)
            top = y;
        if (y > bottom)
            bottom = y;
    }
    if (left < right && top < bottom)
    {
        tip.vx = (sint16)((left + right) / 2);
        tip.vy = (sint16)((top + bottom) / 2);
    }
    return tip;
}

uint32 aimed_muzzle(uint32 owner, uint32 multiplayer, SVECTOR *point)
{
    if (!modern_active || !owner)
        return 0;
    ACTOR_SLOT *player = registered_actor_slot(owner);
    if (player->kind != 1 || (player->player.flags & 0x4000) || !player->player.proj)
        return 0;
    ACTOR_SLOT *camera = weapon_camera(owner, multiplayer);
    const MODEL_INSTANCE *model = &player->playback;
    if (!camera || (camera->camera.mode & 0x1800) || !model->present || !model->skeleton || !model->material)
        return 0;
    MATRIX pose;
    modern_viewmodel(owner, &pose);
    /* transform_slot_point adds the player eye height after the matrix */
    pose.t[1] -= camera->camera.eye_height;
    SVECTOR tip, offset = muzzle_offset(model);
    transform_slot_point(owner, model, model->material->anchor_bones[1], &tip, &offset, &pose, multiplayer);
    const CAMERA_VIEW *view = &camera->camera.view;
    MATRIX basis = view->matrix;
    modern_camera(owner, &basis);
    /* invert the doubled view basis and its five-eighths vertical scale */
    sint16 world[3];
    /* match the weapon lens to the zoomed world projection */
    float lens = 133.0f / (player->player.proj + 40 * modern_aim(owner));
    for (uint32 i = 0; i < 3; ++i)
    {
        float delta = lens * (tip.vx * (float)basis.m[0][i] + tip.vy * 2.56f * basis.m[1][i]) + tip.vz * (float)basis.m[2][i];
        world[i] = (sint16)roundf((sint32)camera->motion.pos.axis[i] / 65536.0f + delta / 16384.0f);
    }
    *point = (SVECTOR){world[0], world[1], world[2], 0};
    return 1;
}

uint32 aimed_projectile(uint32 owner, uint32 projectile, uint32 multiplayer)
{
    SVECTOR muzzle;
    // a remote viewmodel may be culled or interpolated on a different frame
    uint32 coop = lan_coop() && owner && registered_actor_slot(owner)->kind == 1;
    if (!coop && !aimed_muzzle(owner, multiplayer, &muzzle))
        return 0;
    ACTOR_SLOT *camera = weapon_camera(owner, multiplayer);
    if (!camera || (coop && (camera->camera.mode & 0x1800)))
        return 0;
    ACTOR_SLOT *shot = registered_actor_slot(projectile);
    const uint32 *eye = camera->motion.pos.axis;
    MATRIXF basis;
    uint32 direct = modern_look(owner, 0, &basis);
    uint32 target[3], distance;
    SVECTOR normal, hit;
    ACTOR_IMPACT impact = {0};
    for (uint32 i = 0; i < 3; ++i)
        target[i] = eye[i] + (direct ? (uint32)(sint32)(basis.m[2][i] * (8192.0f * 65536.0f)) : (uint32)camera->camera.view.matrix.m[2][i] << 16);
    if (coop)
    {
        uint32 *origin = shot->motion.pos.axis;
        memcpy(origin, eye, sizeof(target));
        calculate_aim_angles(origin, target, shot->motion.rot.axis, 0);
        return 1;
    }
    if ((sint32)trace_world(target, eye, &normal, &hit, &distance, &impact, 0, multiplayer) >= 0)
    {
        target[0] = (uint32)hit.vx << 16;
        target[1] = (uint32)hit.vy << 16;
        target[2] = (uint32)hit.vz << 16;
    }
    uint32 *origin = shot->motion.pos.axis;
    /* the oversized first-person mesh can extend through the ground or past a nearby enemy
       keep the launch on the projected barrel tip, within the player's reach */
    const sint16 tip[3] = {muzzle.vx, muzzle.vy, muzzle.vz};
    for (uint32 i = 0; i < 3; ++i)
        origin[i] = eye[i] + ((sint32)(((uint32)tip[i] << 16) - eye[i]) >> 2);
    /* a wall closer than the barrel must still stop the shot */
    if ((sint32)trace_world(origin, eye, &normal, &hit, &distance, &impact, 0, multiplayer) >= 0)
        memcpy(origin, eye, sizeof(target));
    calculate_aim_angles(origin, target, shot->motion.rot.axis, 0);
    return 1;
}

static SCREEN_FADE_PACKETS *scr_fade_packets_acquire(uint32 original_address)
{
    if (original_address != 0x8008ABF8 && original_address != 0x800896A8)
        runtime_error("Unknown native screen fade packet owner", original_address);
    if (scr_fade_packet_owner)
        runtime_error("Native screen fade packet storage already in use", original_address);
    if (!gpu_register_packet_range(&scr_fade_packet_storage, sizeof(scr_fade_packet_storage)))
        runtime_error("Cannot register native screen fade packets", original_address);
    scr_fade_packet_owner = original_address;
    return &scr_fade_packet_storage;
}

static void scr_fade_packets_release(SCREEN_FADE_PACKETS *packets)
{
    if (packets != &scr_fade_packet_storage || !scr_fade_packet_owner)
        runtime_error("Invalid native screen fade packet release", scr_fade_packet_owner);
    scr_fade_packet_owner = 0;
}

uint32 scr_fade(uint32 x, uint32 y, uint32 width, uint32 height, uint32 fade_in, uint32 fade_out, sint32 duration, sint32 input_delay, uint32 brightness, uint32 fade_target, uint32 input_mask, uint32 peer_overlay)
{
    DRAWENV draw[2];
    DISPENV disp[2];
    SCREEN_FADE_PACKETS *packets;
    SPRT *spr;
    DR_MODE *page;
    uint32 *ordering;
    uint32 packet_idx, columns, rows, initial_brightness, fade_phase = 0, ticks = 0, settled = 0, pressed_buttons = 0;
    uint32 idx, row, column, tex_page, cur_x, original_address;
    original_address = peer_overlay ? 0x800896A8 : 0x8008ABF8;
    packet_idx = level_disp.packet_idx;
    columns = (width >> 7) + 1;
    rows = (height >> 8) + 1;
    fade_in &= 0xFF;
    fade_out &= 0xFF;
    initial_brightness = brightness & 0xFF;
    fade_target &= 0xFF;
    DrawSync(0);
    /* legacy repair: reject private bank overflow and repeated packet identities */
    if (packet_idx > 1 || (rows - 1) * 10 + columns > 50 || (rows - 1) * 5 + columns > 25 || rows > 1 && columns > 5)
        runtime_error("screen fade packet grid or buffer index", original_address);
    /* legacy repair: define command tails that the SDK copies into its environment cache */
    memset(&draw[0].dr_env, 0, sizeof(draw[0].dr_env));
    memset(&draw[1].dr_env, 0, sizeof(draw[1].dr_env));
    SetDefDrawEnv(&draw[0], 0, 0, (sint32)width, (sint32)height);
    SetDefDrawEnv(&draw[1], 0, height == 240 ? 240 : 0, (sint32)width, (sint32)height);
    draw[0].dtd = 0;
    draw[1].dtd = 0;
    draw[0].dfe = 0;
    draw[1].dfe = 0;
    draw[0].isbg = 0;
    draw[1].isbg = 0;
    SetDefDispEnv(&disp[0], 0, height == 240 ? 240 : 0, (sint32)width, (sint32)height);
    SetDefDispEnv(&disp[1], 0, 0, (sint32)width, (sint32)height);
    disp[0].isinter = height > 256;
    disp[1].isinter = height > 256;
    PutDrawEnv(&draw[packet_idx]);
    PutDispEnv(&disp[packet_idx]);
    packets = scr_fade_packets_acquire(original_address);
    if (!packets)
        runtime_error("screen fade native packet lease", original_address);
    for (idx = 0; idx < 2; ++idx)
    {
        for (row = 0; row < rows; ++row)
        {
            for (column = 0; column < columns; ++column)
            {
                spr = &packets->sprs[idx][row * 10 + column];
                /* define the tag before the SDK initializer preserves its link bits */
                spr->tag = 0;
                SetSprt(spr);
                spr->p[0].xy.x = (sint16)(column << 7);
                spr->p[0].xy.y = (sint16)(row << 8);
                spr->p[0].uv.u = 0;
                spr->p[0].uv.v = 0;
                spr->w = (sint16)(column == columns - 1 ? width & 0x7F : 128);
                spr->h = (sint16)(row == rows - 1 ? height & 0xFF : 256);
                spr->p[0].attr = 0;
            }
        }
    }
    SetDispMask(1);
    uint64 cursor = xport_frame();
    if (!fade_in)
        fade_phase = 1;
    for (;;)
    {
        if (fade_phase == 3)
        {
            DrawSync(0);
            ClearOTagR(level_disp.tables[packet_idx][0], 512);
            ClearOTagR(level_disp.tables[1 - packet_idx][0], 512);
            hd_leave_scene();
            scr_fade_packets_release(packets);
            return pressed_buttons;
        }
        gpu_frame_begin();
        psx_native_poll_events();
        uint64 now = xport_frame();
        if (now < cursor || now - cursor > 8)
            cursor = now;
        if (now == cursor)
        {
            present_game_frame();
            continue;
        }
        ++cursor;
        if (peer_overlay)
        {
            multiplayer_poll_controllers();
        }
        else
        {
            level_poll_controllers();
        }
        if (fade_phase == 1)
        {
            if (!duration)
                fade_phase = 3;
            else if (input_delay < (sint32)ticks && level_input.ports[0].buttons & input_mask || duration < (sint32)ticks && duration > 0)
            {
                fade_phase = 2;
                pressed_buttons = level_input.ports[0].buttons & input_mask;
            }
        }
        else if (!fade_phase)
        {
            if (initial_brightness & 0x80)
            {
                if ((sint32)((brightness & 0xFF) - fade_in) < 129)
                {
                    brightness = 128;
                    ++settled;
                    if ((sint32)settled >= 3)
                        fade_phase = 1;
                }
                else
                    brightness -= fade_in;
            }
            else
            {
                if ((brightness & 0xFF) + fade_in < 128)
                    brightness += fade_in;
                else
                {
                    brightness = 128;
                    ++settled;
                    if ((sint32)settled >= 3)
                        fade_phase = 1;
                }
            }
        }
        else if (fade_phase == 2)
        {
            if (fade_target & 0x80)
            {
                if ((brightness & 0xFF) + fade_out < fade_target)
                    brightness += fade_out;
                else
                {
                    brightness = fade_target;
                    fade_phase = 3;
                }
            }
            else
            {
                if ((sint32)fade_target < (sint32)((brightness & 0xFF) - fade_out))
                    brightness -= fade_out;
                else
                {
                    brightness = fade_target;
                    fade_phase = 3;
                }
            }
        }
        ordering = level_disp.tables[packet_idx][0];
        ClearOTagR(ordering, 512);
        if (hd_fade_scene(brightness))
        {
            present_game_frame();
            ++ticks;
            continue;
        }
        hd_select();
        if (fade_phase != 1 || xport_hd)
        {
            for (row = 0; row < rows; ++row)
            {
                cur_x = x;
                for (column = 0; column < columns; ++column)
                {
                    page = &packets->pages[packet_idx][row * 5 + column];
                    if (!xport_hd && fade_phase - 2 < 2)
                        tex_page = GetTPage(2, 1, (sint32)(column << 7), (sint32)(row << 8));
                    else
                        tex_page = GetTPage(2, 1, (sint32)cur_x, (sint32)(y + (row << 8)));
                    cur_x += 128;
                    page->tag = 0;
                    SetDrawMode(page, 0, 1, tex_page, NULL);
                    spr = &packets->sprs[packet_idx][row * 10 + column];
                    spr->rgbc.r = (uint8)brightness;
                    spr->rgbc.g = (uint8)brightness;
                    spr->rgbc.b = (uint8)brightness;
                    AddPrim(ordering, spr);
                    AddPrim(ordering, page);
                }
            }
        }
        DrawSync(0);
        psx_native_poll_events();
        packet_idx = packet_idx == 0;
        PutDrawEnv(&draw[packet_idx]);
        PutDispEnv(&disp[!packet_idx]);
        hd_ordering_table(level_disp.tables[1 - packet_idx][0], &draw[packet_idx], 0);
        present_game_frame();
        ++ticks;
    }
}

void advance_fade_color(ACTOR_FADE *fade)
{
    fade->r = (uint8)(fade->r + fade->r_step);
    fade->g = (uint8)(fade->g + fade->g_step);
    fade->b = (uint8)(fade->b + fade->b_step);
}

void initialize_fade_packets(ACTOR_FADE *fade, const PSX_RECT *rect)
{
    uint32 i;
    for (i = 0; i < 2; ++i)
    {
        POLY_FT4 *packet = &fade->packets.textured[i];
        SetPolyFT4(packet);
        setRGB0(packet, fade->r, fade->g, fade->b);
        setUV4(packet, 252, 0, 255, 0, 252, 3, 255, 3);
        packet->p[1].attr = GetTPage(0, 1, 960, 0) & 0xFF9F | 0x40;
        SetSemiTrans(packet, 1);
        packet->p[0].attr = GetClut(992, 253);
        if (rect)
        {
            sint32 x = rect->x, y = rect->y;
            sint32 right = x + rect->w, bottom = y + rect->h;
            setXY4(packet, x, y, right, y, x, bottom, right, bottom);
        }
        else
        {
            setXY4(packet, 0, 0, 0, 240, 512, 0, 512, 240);
        }
    }
}

void initialize_flash_packets(ACTOR_FADE *fade)
{
    uint32 i;
    sint32 right = (uint16)level_disp.clip_width - 1;
    sint32 bottom = (uint16)level_disp.clip_height - 1;
    for (i = 0; i < 2; ++i)
    {
        POLY_F4 *packet = &fade->packets.solid.fill[i];
        SetPolyF4(packet);
        SetSemiTrans(packet, 1);
        setRGB0(packet, fade->r, fade->g, fade->b);
        setXY4(packet, 0, 0, right, 0, 0, bottom, right, bottom);
        SetDrawMode1(&fade->packets.solid.mode[i], level_disp.draw[0].dfe, level_disp.draw[0].dtd, GetTPage(2, 1, 0, 0));
    }
}

uint32 create_particle_streaks(uint32 peer_overlay, uint32 x, uint32 y, uint32 z, const SVECTOR *dir, uint32 r, uint32 g, uint32 b, uint32 end_r, uint32 end_g, uint32 end_b, sint32 count, uint32 lifetime, uint32 width_shift)
{
    SVECTOR vector = {0};
    MATRIX matrix = {0};
    PARTICLE_BANK *particle_bank;
    PARTICLE_STREAK *streak;
    uint32 owner, raw_count = count;
    uint32 random, scale, scaled_x, scaled_y, scaled_z, end_z, bank;
    sint32 idx;
    uint8 start_r = r, start_g = g, start_b = b;
    uint8 last_r = end_r, last_g = end_g, last_b = end_b;
    if (raw_count > 5)
        runtime_error("Invalid streak count", raw_count);
    if (peer_overlay)
        owner = multiplayer_allocate_actor(0, raw_count * 72 + 0x30, 0xFFFFFFFF, 0, 0, 0, 0, 0);
    else
        owner = level_allocate_actor(0, raw_count * 72 + 0x30, 0xFFFFFFFF, 0, 0, 0, 0, 0);
    if (!owner)
        return 0;
    particle_bank = &registered_actor_slot(owner)->particle_bank;
    particle_bank->lifetime = lifetime;
    particle_bank->count = raw_count * 2;
    particle_bank->shift = width_shift;
    registered_actor_slot(owner)->kind = 0x23;
    registered_actor_slot(owner)->roles = 0x203;
    registered_actor_slot(owner)->update = peer_overlay ? multiplayer_update_particle_bank : level_update_particle_bank;
    registered_actor_slot(owner)->draw = peer_overlay ? multiplayer_draw_particle_bank : level_draw_particle_bank;
    registered_actor_slot(owner)->flags = 0;
    registered_actor_slot(owner)->hit = NULL;
    registered_actor_slot(owner)->events = NULL;
    registered_actor_slot(owner)->destroy = peer_overlay ? multiplayer_release_actor : level_release_actor;
    registered_actor_slot(owner)->motion.pos.wrap.x = x;
    registered_actor_slot(owner)->motion.pos.wrap.y = y;
    registered_actor_slot(owner)->scale.wrap.x = 0x10000;
    registered_actor_slot(owner)->scale.wrap.y = 0x10000;
    registered_actor_slot(owner)->scale.wrap.z = 0x10000;
    registered_actor_slot(owner)->motion.rot.wrap.x = 0;
    registered_actor_slot(owner)->motion.rot.wrap.y = 0;
    registered_actor_slot(owner)->motion.rot.wrap.z = 0;
    registered_actor_slot(owner)->motion.grounded = 0;
    registered_actor_slot(owner)->motion.pos.wrap.z = z;
    for (uint32 i = 0; i < 2; ++i)
    {
        particle_bank->texs[i].width = 31;
        particle_bank->texs[i].height = 31;
        particle_bank->texs[i].tex_x = 0x3F0;
        particle_bank->texs[i].tex_y = (uint16)(0x20 + 0x20 * i);
        particle_bank->texs[i].clut_x = 0x3F0;
        particle_bank->texs[i].clut_y = (uint16)(0xFC + i);
        particle_bank->texs[i].mode = 2;
    }
    for (idx = 0; idx < count; ++idx)
    {
        for (bank = 1; bank <= 2; ++bank)
        {
            streak = &particle_bank->streaks[bank == 1 ? idx : idx + count];
            random = random_next();
            streak->start.wrap.x = x + (((random & 15) - 8) << 16);
            streak->start.wrap.y = y + (((random >> 4 & 15) - 8) << 16);
            streak->start.wrap.z = z + (((random >> 8 & 15) - 8) << 16);
            scale = ((random_next() & 255) + 32) * 4;
            random = random_next();
            vector.vx = (random & 31) << 7;
            vector.vy = random << 2 & 0xF80;
            vector.vz = random >> 3 & 0xF80;
            RotMatrix(&vector, &matrix);
            ApplyMatrixSV(&matrix, (SVECTOR *)dir, &vector);
            xport_gte_write_data(8, scale);
            xport_gte_write_data(9, (uint16)vector.vx);
            xport_gte_write_data(10, (uint16)vector.vy);
            xport_gte_write_data(11, (uint16)vector.vz);
            xport_gte_execute(0x198003D);
            scaled_x = xport_gte_read_data(9);
            scaled_y = xport_gte_read_data(10);
            scaled_z = xport_gte_read_data(11);
            vector.vx = scaled_x;
            vector.vy = scaled_y;
            vector.vz = scaled_z;
            streak->end.wrap.x = streak->start.wrap.x + ((uint32)vector.vx << 16);
            streak->end.wrap.y = streak->start.wrap.y + ((uint32)vector.vy << 16);
            streak->start_rgb[0] = start_r;
            streak->start_rgb[1] = start_g;
            streak->start_rgb[2] = start_b;
            streak->end_rgb[0] = last_r;
            streak->end_rgb[1] = last_g;
            streak->kind = bank;
            end_z = streak->start.wrap.z;
            streak->end_rgb[2] = last_b;
            streak->end.wrap.z = end_z + ((uint32)vector.vz << 16);
        }
    }
    return owner;
}

uint32 emit_particle_streaks(uint32 peer_overlay, uint32 pos[3], const SVECTOR *dir, uint32 scale, sint32 count, uint32 lifetime, uint32 width_shift, const uint8 *start_color, const uint8 *end_color)
{
    SVECTOR input, n;
    uint32 x, y, z, nx, ny, nz, owner;
    sint32 r, g, b, end_r, end_g, end_b;
    input.vx = dir->vx;
    input.vy = dir->vy;
    input.vz = dir->vz;
    input.pad = 0;
    game_bind_normalization();
    VectorNormalSS(&input, &n);
    xport_gte_write_data(8, scale);
    xport_gte_write_data(9, (uint16)n.vx);
    xport_gte_write_data(10, (uint16)n.vy);
    xport_gte_write_data(11, (uint16)n.vz);
    xport_gte_execute(0x198003D);
    nx = xport_gte_read_data(9);
    ny = xport_gte_read_data(10);
    nz = xport_gte_read_data(11);
    n.vx = (sint16)nx;
    n.vy = (sint16)ny;
    n.vz = (sint16)nz;
    n.pad = 0;
    r = (sint8)start_color[0];
    g = (sint8)start_color[1];
    b = (sint8)start_color[2];
    end_r = (sint8)end_color[0];
    end_g = (sint8)end_color[1];
    end_b = (sint8)end_color[2];
    x = pos[0];
    y = pos[1];
    z = pos[2];
    if (peer_overlay)
        owner = multiplayer_create_particle_bank(x, y, z, &n, r, g, b, end_r, end_g, end_b, count, lifetime, width_shift);
    else
        owner = level_create_particle_bank(x, y, z, &n, r, g, b, end_r, end_g, end_b, count, lifetime, width_shift);
    if (owner)
    {
        if (peer_overlay)
            multiplayer_insert_after_cameras(owner);
        else
            level_insert_after_cameras(owner);
    }
    return owner;
}

uint32 draw_billboard_quad(uint32 image, const uint32 *pos, uint32 scale, uint32 angle, const uint8 *color, struct EFFECT_TEXTURE *tex, POLY_FT4 *poly, uint32 period, uint32 depth_bias, uint32 vertical_scale, uint32 centered)
{
    uint32 proj_depth, scr_xy[4];
    uint16 center[3], corner_a[3], corner_b[3], vertical[3];
    MATRIX matrix;
    VECTOR scale_vector = {0};
    SVECTOR edge_a = {0}, edge_b = {0};
    PsxGteContext gte_ctx;
    uint32 *ordering_table, width, height, center_x, center_y, ticks, frame, corner_b_x, u, v, u_span, v_span, depth, page, visible = 0;
    sint32 x, y, z, edge_b_x, edge_a_y, edge_b_y, sx, sy, dx_a, dx_b, dy_a, dy_b;
    period &= 0xFF;
    if (!poly)
        return 0;
    if (image > 1)
        runtime_error("Unknown native effect image", image);
    ordering_table = level_disp.ordering;
    width = tex->width;
    if (centered)
        width >>= 1;
    edge_b.vx = width;
    edge_a.vx = width;
    height = tex->height;
    if (centered)
        height >>= 1;
    edge_b.vy = height;
    edge_a.vy = centered ? 0 - height : 0;
    scale_vector.vx = scale;
    scale_vector.vy = vertical_scale ? vertical_scale : scale;
    /* define private SDK object bytes without recreating a guest frame */
    memset(&matrix, 0, sizeof(matrix));
    matrix.m[2][2] = 0x1000;
    matrix.m[1][1] = 0x1000;
    matrix.m[0][0] = 0x1000;
    /* original scalar rotation does not alter GTE state */
    psx_gte_save_context(&gte_ctx);
    RotMatrixZ(angle, &matrix);
    psx_gte_restore_context(&gte_ctx);
    ScaleMatrix(&matrix, &scale_vector);
    SetRotMatrix(&matrix);
    xport_gte_write_data(0, (uint16)edge_a.vx | (uint32)(uint16)edge_a.vy << 16);
    xport_gte_write_data(1, edge_a.vz);
    xport_gte_execute(0x486012);
    setPolyFT4(poly);
    edge_a.vx = xport_gte_read_data(9);
    edge_a.vy = xport_gte_read_data(10);
    edge_a.vz = xport_gte_read_data(11);
    xport_gte_write_data(0, (uint16)edge_b.vx | (uint32)(uint16)edge_b.vy << 16);
    xport_gte_write_data(1, edge_b.vz);
    xport_gte_execute(0x486012);
    if (tex->blend)
        setSemiTrans(poly, 1);
    edge_b.vx = xport_gte_read_data(9);
    edge_b.vy = xport_gte_read_data(10);
    edge_b.vz = xport_gte_read_data(11);
    edge_a_y = edge_a.vy * 1536 / 960;
    edge_b_y = edge_b.vy * 1536 / 960;
    edge_b_x = edge_b.vx;
    quad_axis(edge_a.vx, level_disp.camera.m[0], corner_a);
    quad_axis(edge_a_y, level_disp.camera.m[1], vertical);
    quad_axis_sum(corner_a, vertical);
    quad_axis(edge_b_x, level_disp.camera.m[0], corner_b);
    quad_axis(edge_b_y, level_disp.camera.m[1], vertical);
    quad_axis_sum(corner_b, vertical);
    x = (sint32)pos[0] >> 16;
    y = (sint32)pos[1] >> 16;
    z = (sint32)pos[2] >> 16;
    center[0] = (uint16)x;
    center[1] = (uint16)y;
    center[2] = (uint16)z;
    corner_a[0] = (uint16)((uint32)corner_a[0] + x);
    corner_a[1] = (uint16)((uint32)corner_a[1] + y);
    corner_b_x = corner_b[0];
    corner_a[2] = (uint16)((uint32)corner_a[2] + z);
    corner_b[0] = (uint16)(corner_b_x + x);
    corner_b[1] = (uint16)((uint32)corner_b[1] + y);
    corner_b[2] = (uint16)((uint32)corner_b[2] + z);
    SetRotMatrix(&level_disp.camera);
    SetTransMatrix(&level_disp.camera);
    xport_gte_write_data(0, center[0] | (uint32)center[1] << 16);
    xport_gte_write_data(1, center[2]);
    xport_gte_write_data(2, corner_a[0] | (uint32)corner_a[1] << 16);
    xport_gte_write_data(3, corner_a[2]);
    xport_gte_write_data(4, corner_b[0] | (uint32)corner_b[1] << 16);
    xport_gte_write_data(5, corner_b[2]);
    xport_gte_execute(0x280030);
    if ((uint32)tex->frames >= 2)
    {
        u = (tex->x + tex->frame * (uint32)tex->stride & 0x3F) << 2;
        poly->p[0].uv.u = (uint8)u;
        v = (uint8)tex->y;
        poly->p[0].uv.v = (uint8)v;
        u_span = (uint8)tex->u_span;
        poly->p[1].uv.u = (uint8)(u_span + u);
        v = (uint8)tex->y;
        poly->p[2].uv.u = (uint8)u;
        poly->p[1].uv.v = (uint8)v;
        v = (uint8)tex->y;
        v_span = (uint8)tex->v_span;
        poly->p[2].uv.v = (uint8)(v + v_span);
        u_span = (uint8)tex->u_span;
        poly->p[3].uv.u = (uint8)(u_span + u);
    }
    else
    {
        u = ((uint8)tex->x & 0x3F) << 2;
        poly->p[0].uv.u = (uint8)u;
        v = (uint8)tex->y;
        poly->p[0].uv.v = (uint8)v;
        u = (uint8)tex->x;
        u_span = (uint8)tex->u_span;
        poly->p[1].uv.u = (uint8)(u_span + ((u & 0x3F) << 2));
        v = (uint8)tex->y;
        poly->p[1].uv.v = (uint8)v;
        u = ((uint8)tex->x & 0x3F) << 2;
        poly->p[2].uv.u = (uint8)u;
        v = (uint8)tex->y;
        v_span = (uint8)tex->v_span;
        poly->p[2].uv.v = (uint8)(v + v_span);
        u = (uint8)tex->x;
        u_span = (uint8)tex->u_span;
        poly->p[3].uv.u = (uint8)(u_span + ((u & 0x3F) << 2));
    }
    v = (uint8)tex->y;
    v_span = (uint8)tex->v_span;
    poly->p[3].uv.v = (uint8)(v + v_span);
    poly->p[0].attr = tex_clut_id(tex->clut_x, tex->clut_y);
    if ((sint32)xport_gte_read_control(31) >= 0)
    {
        depth = xport_gte_read_data(19);
        depth -= depth_bias + 128;
        proj_depth = depth;
        scr_xy[0] = xport_gte_read_data(12);
        scr_xy[1] = xport_gte_read_data(13);
        scr_xy[2] = xport_gte_read_data(14);
        depth = proj_depth;
        if ((sint32)depth >= 0)
        {
            if (depth >> 4 >= 512)
                proj_depth = 0x1FD0;

            page = (((uint32)tex->blend ? (uint32)tex->blend - 1 : 1) & 3) << 5 | ((uint32)tex->y & 0x100) >> 4 | ((uint32)tex->x & 0x3C0) >> 6 | ((uint32)tex->y & 0x200) << 2;
            poly->p[1].attr = (uint16)page;
            dx_a = (sint16)scr_xy[1];
            sx = (sint16)scr_xy[0];
            dx_b = (sint16)scr_xy[2];
            dy_a = (sint16)(scr_xy[1] >> 16);
            sy = (sint16)(scr_xy[0] >> 16);
            dy_b = (sint16)(scr_xy[2] >> 16);
            dx_a -= sx;
            dx_b -= sx;
            poly->rgbc.r = color[0];
            poly->rgbc.g = color[1];
            dy_a -= sy;
            poly->rgbc.b = color[2];
            dy_b -= sy;
            if (centered)
            {
                center_x = (uint16)scr_xy[0];
                poly->p[0].xy.x = (sint16)(center_x + dx_a);
                center_y = (uint16)(scr_xy[0] >> 16);
                poly->p[0].xy.y = (sint16)(center_y + dy_a);
                center_x = (uint16)scr_xy[0];
                poly->p[1].xy.x = (sint16)(center_x + dx_b);
                center_y = (uint16)(scr_xy[0] >> 16);
                poly->p[1].xy.y = (sint16)(center_y + dy_b);
                center_x = (uint16)scr_xy[0];
                poly->p[2].xy.x = (sint16)(center_x - dx_b);
                center_y = (uint16)(scr_xy[0] >> 16);
                poly->p[2].xy.y = (sint16)(center_y - dy_b);
                center_x = (uint16)scr_xy[0];
                poly->p[3].xy.x = (sint16)(center_x - dx_a);
                center_y = (uint16)(scr_xy[0] >> 16);
                poly->p[3].xy.y = (sint16)(center_y - dy_a);
            }
            else
            {
                center_x = (uint16)scr_xy[0];
                poly->p[0].xy.x = (sint16)center_x;
                center_y = (uint16)(scr_xy[0] >> 16);
                poly->p[0].xy.y = (sint16)center_y;
                center_x = (uint16)scr_xy[0];
                poly->p[1].xy.x = (sint16)(center_x + dx_a);
                center_y = (uint16)(scr_xy[0] >> 16);
                poly->p[1].xy.y = (sint16)center_y;
                center_x = (uint16)scr_xy[0];
                poly->p[2].xy.x = (sint16)center_x;
                center_y = (uint16)(scr_xy[0] >> 16);
                poly->p[2].xy.y = (sint16)(center_y + dy_b);
                center_x = (uint16)scr_xy[0];
                poly->p[3].xy.x = (sint16)(center_x + dx_b);
                center_y = (uint16)(scr_xy[0] >> 16);
                poly->p[3].xy.y = (sint16)(center_y + dy_b);
            }
            if (centered && !vertical_scale)
                hd_quad(poly, period ? (const void *)pos : tex, pos, angle, scale, width, height, tex);
            AddPrim(ordering_table + (proj_depth >> 4), poly);
            visible = 1;
        }
    }
    if ((uint32)tex->frames >= 2)
    {
        if (!level_pause.active)
        {
            ticks = tex->ticks + 1;
            tex->ticks = (uint8)ticks;
            if ((ticks & 0xFF) == period)
            {
                frame = tex->frame;
                tex->ticks = (uint8)0;
                frame += 1;
                tex->frame = (uint8)frame;
                if ((frame & 0xFF) == (uint32)tex->frames)
                    tex->frame = (uint8)0;
            }
        }
    }
    return visible;
}

uint32 create_impact_sparks(uint32 peer_overlay, uint32 x, uint32 y, uint32 z, const SVECTOR *dir, uint32 r, uint32 g, uint32 b, uint32 unused_r, uint32 unused_g, uint32 unused_b, sint32 count, uint32 lifetime)
{
    SVECTOR vector = {0};
    MATRIX matrix = {0};
    PARTICLE_BANK *particle_bank;
    PARTICLE_STREAK *streak;
    uint32 owner, random, scale, scaled_x, scaled_y, scaled_z, end_z;
    sint32 idx;
    uint8 start_r = r, start_g = g, start_b = b;
    if ((uint32)count > 8)
        runtime_error("Invalid spark count", count);
    owner = peer_overlay ? multiplayer_allocate_actor(0, 0x130, 0xFFFFFFFF, 0, 0, 0, 0, 0) : level_allocate_actor(0, 0x130, 0xFFFFFFFF, 0, 0, 0, 0, 0);
    if (!owner)
        return 0;
    particle_bank = &registered_actor_slot(owner)->particle_bank;
    particle_bank->lifetime = (uint8)lifetime;
    particle_bank->count = (uint8)count;
    registered_actor_slot(owner)->kind = 0x23;
    registered_actor_slot(owner)->roles = 0x203;
    registered_actor_slot(owner)->update = peer_overlay ? multiplayer_update_fixed_particles : level_update_fixed_particles;
    registered_actor_slot(owner)->draw = peer_overlay ? multiplayer_draw_fixed_particles : level_draw_fixed_particles;
    registered_actor_slot(owner)->col_mask = 0;
    registered_actor_slot(owner)->flags = 0;
    registered_actor_slot(owner)->hit = NULL;
    registered_actor_slot(owner)->events = NULL;
    registered_actor_slot(owner)->destroy = peer_overlay ? multiplayer_release_actor : level_release_actor;
    registered_actor_slot(owner)->motion.pos.wrap.x = x;
    registered_actor_slot(owner)->motion.pos.wrap.y = y;
    registered_actor_slot(owner)->scale.wrap.x = 0x10000;
    registered_actor_slot(owner)->scale.wrap.y = 0x10000;
    registered_actor_slot(owner)->scale.wrap.z = 0x10000;
    registered_actor_slot(owner)->motion.rot.wrap.x = 0;
    registered_actor_slot(owner)->motion.rot.wrap.y = 0;
    registered_actor_slot(owner)->motion.rot.wrap.z = 0;
    registered_actor_slot(owner)->motion.grounded = 0;
    registered_actor_slot(owner)->motion.pos.wrap.z = z;
    particle_bank->texs[0].tex_x = 0x3FF;
    particle_bank->texs[0].width = 1;
    particle_bank->texs[0].height = 1;
    particle_bank->texs[0].clut_x = 0x3E0;
    particle_bank->texs[0].tex_y = 0;
    particle_bank->texs[0].clut_y = 0xFD;
    particle_bank->texs[0].mode = 4;
    for (idx = 0; idx < count; ++idx)
    {
        streak = &particle_bank->streaks[idx];
        random = random_next();
        streak->start.wrap.x = x + (((random & 15) - 8) << 16);
        streak->start.wrap.y = y + (((random >> 4 & 15) - 8) << 16);
        streak->start.wrap.z = z + (((random >> 8 & 15) - 8) << 16);
        scale = (random_next() & 0x4B) + 0x10;
        random = random_next();
        vector.vx = ((sint32)(random & 31) - 16) * 32;
        vector.vy = ((sint32)(random >> 5 & 31) - 16) * 32;
        vector.vz = ((sint32)(random >> 10 & 31) - 16) * 32;
        RotMatrix(&vector, &matrix);
        ApplyMatrixSV(&matrix, (SVECTOR *)dir, &vector);
        xport_gte_write_data(8, scale);
        xport_gte_write_data(9, (uint16)vector.vx);
        xport_gte_write_data(10, (uint16)vector.vy);
        xport_gte_write_data(11, (uint16)vector.vz);
        xport_gte_execute(0x198003D);
        scaled_x = xport_gte_read_data(9);
        scaled_y = xport_gte_read_data(10);
        scaled_z = xport_gte_read_data(11);
        vector.vx = scaled_x;
        vector.vy = scaled_y;
        vector.vz = scaled_z;
        streak->end.wrap.x = streak->start.wrap.x + ((uint32)vector.vx << 16);
        streak->end.wrap.y = streak->start.wrap.y + ((uint32)vector.vy << 16);
        end_z = streak->start.wrap.z;
        streak->start_rgb[0] = start_r;
        streak->start_rgb[2] = start_b;
        streak->start_rgb[1] = start_g;
        streak->end_rgb[0] = start_r;
        streak->end_rgb[2] = start_b;
        streak->end.wrap.z = end_z + ((uint32)vector.vz << 16);
        streak->end_rgb[1] = start_g;
    }
    return owner;
}

uint32 emit_impact_sparks(uint32 peer_overlay, uint32 pos[3], const SVECTOR *n, uint32 strength, const uint8 *start_color, const uint8 *end_color)
{
    SVECTOR vector = {0};
    uint32 scaled_x, scaled_y, scaled_z, x, y, z, owner, idx;
    const uint8 *color;
    sint32 colors[6];
    vector.vx = n->vx;
    vector.vy = n->vy;
    vector.vz = n->vz;
    slot_normalize(&vector);
    xport_gte_write_data(8, strength);
    xport_gte_write_data(9, (uint16)vector.vx);
    xport_gte_write_data(10, (uint16)vector.vy);
    xport_gte_write_data(11, (uint16)vector.vz);
    xport_gte_execute(0x198003D);
    scaled_x = xport_gte_read_data(9);
    scaled_y = xport_gte_read_data(10);
    scaled_z = xport_gte_read_data(11);
    vector.vx = scaled_x;
    vector.vy = scaled_y;
    vector.vz = scaled_z;
    for (idx = 0; idx < 6; ++idx)
    {
        color = idx < 3 ? start_color : end_color;
        colors[idx] = (sint8)color[idx % 3];
    }
    x = pos[0];
    y = pos[1];
    z = pos[2];
    if (peer_overlay)
    {
        owner = multiplayer_create_fixed_particles(x, y, z, &vector, colors[0], colors[1], colors[2], colors[3], colors[4], colors[5], 8, 4);
    }
    else
    {
        owner = level_create_fixed_particles(x, y, z, &vector, colors[0], colors[1], colors[2], colors[3], colors[4], colors[5], 8, 4);
    }
    if (owner)
    {
        if (peer_overlay)
            multiplayer_insert_after_cameras(owner);
        else
            level_insert_after_cameras(owner);
    }
    return owner;
}

uint32 actor_reaction(uint32 owner, uint32 events, uint32 peer_overlay)
{
    PROJECTILE_STATE *shot;
    sint16 axis[3];
    uint32 flags, mark_placed, actor_flags, next_y, sample_roll, vel_y, prev_speed, action_mask, proj_z, yaw, pos_y, delta_y, rot_x, rot_y, vel_step, floor_y, angular_vel_y, resting_yaw, rot_z, x, y, z, kind, candidate, nearest, best, matches;
    uint32 distance, proj[3];
    sint32 speed, count, smoke_count, sample;
    flags = registered_actor_slot(owner)->roles;
    shot = actor_projectile(owner);
    if (flags & 4)
    {
        if (!(flags & 8))
        {
            registered_actor_slot(owner)->roles = flags | 8;
            shot->events = events;
            return 1;
        }
        registered_actor_slot(owner)->roles = flags & 0xFFFFFFF7;
        events = shot->events;
        if (flags & 0x20)
        {
            if (peer_overlay)
                mark_placed = multiplayer_place_impact_mark(&registered_actor_slot(owner)->impact);
            else
                mark_placed = level_place_impact_mark(&registered_actor_slot(owner)->impact);
            if (mark_placed)
            {
                x = registered_actor_slot(owner)->impact.point.vx;
                z = registered_actor_slot(owner)->impact.point.vz;
                registered_actor_slot(owner)->motion.pos.wrap.x = x << 16;
                y = registered_actor_slot(owner)->impact.point.vy;
                registered_actor_slot(owner)->motion.pos.wrap.z = z << 16;
                registered_actor_slot(owner)->motion.pos.wrap.y = y << 16;
            }
            if (!(shot->flags & 0x200))
            {
                count = ((sint32)(random_next() * 3) >> 15) + 2;
                smoke_count = ((sint32)(random_next() << 2) >> 15) + 6;
                if (peer_overlay)
                    multiplayer_create_particle_burst(registered_actor_slot(owner)->motion.pos.axis, 1, count, 0x1E, 0x19, 15, 100, 0x3F4, 0xE0, 0x3E0, 0xFE, 15, 0x10000, 1, smoke_count);
                else
                    level_create_particle_burst(registered_actor_slot(owner)->motion.pos.axis, 1, count, 0x1E, 0x19, 15, 100, 0x3F4, 0xE0, 0x3E0, 0xFE, 15, 0x10000, 1, smoke_count);
            }
        }
    }
    if (!(events & 3) && !(shot->flags & 0x200))
        goto finish;
    flags = shot->flags;
    flags |= 2;
    shot->flags = (uint16)flags;
    if (flags & 4 && events & 1)
    {
        actor_flags = registered_actor_slot(owner)->flags;
        registered_actor_slot(owner)->flags = actor_flags & 0xFFFFFF7F;
    }
    else if (shot->flags & 0x208 && !((flags = shot->flags) & 0x400))
    {
        if (!(flags & 0x800))
        {
            speed = registered_actor_slot(owner)->motion.speed;
            speed -= speed / 3;
            registered_actor_slot(owner)->motion.speed = speed;
            if (speed < 0)
                registered_actor_slot(owner)->motion.speed = 0;
            if (events & 1)
            {
                pos_y = registered_actor_slot(owner)->motion.pos.wrap.y;
                vel_step = registered_actor_slot(owner)->motion.vel.wrap.y;
                next_y = pos_y + vel_step + shot->acceleration_y;
                delta_y = registered_actor_slot(owner)->motion.delta.wrap.y;
                floor_y = registered_actor_slot(owner)->motion.floor_y;
                next_y += delta_y;
                if ((sint32)floor_y < (sint32)next_y)
                {
                    shot->flags = (uint16)(shot->flags & 0xFFF6 | 0x400);
                    registered_actor_slot(owner)->motion.grounded = 1;
                    flags = registered_actor_slot(owner)->flags;
                    registered_actor_slot(owner)->motion.vel.wrap.y = 0;
                    registered_actor_slot(owner)->motion.rot.wrap.x = 0;
                    registered_actor_slot(owner)->flags = flags & 0xFFFFFF7F | 0x28;
                    shot->angular_vel.wrap.x = 0;
                    if ((sint32)registered_actor_slot(owner)->motion.speed < 0x1E0000)
                    {
                        shot->prev_speed = 0x1E0000;
                        registered_actor_slot(owner)->motion.speed = 0x1E0000;
                    }
                }
            }
        }
        kind = registered_actor_slot(owner)->kind;
        sample_roll = random_next();
        if (kind == 0x13F3)
        {
            sample = ((sint32)(sample_roll << 1) >> 15) + 7;
            if (peer_overlay)
                multiplayer_play_voice(1, sample, owner, 0x40000, 0, 0x10000, 0x40AC, 0, 0, 0, 0);
            else
                level_play_voice(1, sample, owner, 0x40000, 0, 0x10000, 0x40AC, 0, 0, 0, 0);
        }
        else
        {
            sample = (sint32)(sample_roll * 7) >> 15;
            if (peer_overlay)
                multiplayer_play_voice(0, sample, owner, 0x30000, 0, 0x10000, 0x7FFF, 0, 0, 3, 0);
            else
                level_play_voice(0, sample, owner, 0x30000, 0, 0x10000, 0x7FFF, 0, 0, 3, 0);
        }
        if (!(shot->flags & 0x800))
        {
            shot->acceleration_y = 0xA0000;
            vel_y = registered_actor_slot(owner)->motion.vel.wrap.y;
            registered_actor_slot(owner)->motion.vel.wrap.y = (sint32)vel_y >> 2;
        }
    }
    if (shot->flags & 0x10 && events & 1)
    {
        PARTICLE_EMITTER *emitter = &actor_billboards(owner)->emitter;
        emitter->dir.x = 0;
        emitter->dir.y = -100;
        emitter->dir.z = 0;
    }
    if (!(shot->flags & 0x200))
        goto finish;
    if (!(registered_actor_slot(owner)->flags & 0x80))
    {
        prev_speed = shot->prev_speed;
        registered_actor_slot(owner)->motion.speed = prev_speed;
    }
    flags = shot->flags;
    if (!(flags & 0x800))
    {
        if (flags & 0x400)
        {
            speed = registered_actor_slot(owner)->motion.speed;
            speed -= speed >> 1;
            registered_actor_slot(owner)->motion.speed = speed;
            if (speed < 0)
                registered_actor_slot(owner)->motion.speed = 0;
            if (shot->flags & 0x4000)
            {
                candidate = actor_id(actors.head);
                nearest = 0;
                best = 0x7FFFFFFF;
                matches = 0;
                while (candidate)
                {
                    kind = registered_actor_slot(candidate)->kind;
                    if ((kind == 0x1402 || kind == 0x1405) && !(registered_actor_slot(candidate)->flags & 0x20080000))
                    {
                        if (peer_overlay)
                            distance = multiplayer_approximate_distance_xz(owner, candidate);
                        else
                            distance = level_approximate_distance_xz(owner, candidate);
                        if (distance < 0x4B0)
                        {
                            flags = registered_actor_slot(candidate)->action_flags;
                            ++matches;
                            registered_actor_slot(candidate)->action_flags = flags | 0x40;
                            if (!nearest || distance < best)
                            {
                                nearest = candidate;
                                best = distance;
                            }
                        }
                    }
                    candidate = actor_id(registered_actor_slot(candidate)->next);
                }
                if (nearest)
                {
                    kind = registered_actor_slot(nearest)->kind;
                    if (kind == 0x1405 || (matches & 0xFF) >= 3 || best < 1000)
                    {
                        action_mask = (kind != 0x1405 && (matches & 0xFF) >= 3) ? 0x20 : 0x80;
                        flags = registered_actor_slot(nearest)->action_flags;
                        registered_actor_slot(nearest)->action_flags = flags | action_mask;
                        if (peer_overlay)
                            multiplayer_configure_hit_shapes(owner, 0xFFFF, 7, -1, -1);
                        else
                            level_configure_hit_shapes(owner, 0xFFFF, 7, -1, -1);
                    }
                }
                shot->flags = (uint16)(shot->flags & 0xBFFF);
            }
        }
        else if (events & 2)
        {
            speed = registered_actor_slot(owner)->motion.speed;
            speed -= speed / 3;
            registered_actor_slot(owner)->motion.speed = speed;
            if (speed < 0)
                registered_actor_slot(owner)->motion.speed = 0;
        }
        angular_vel_y = shot->angular_vel.wrap.y;
        shot->angular_vel.wrap.x = (sint32)shot->angular_vel.wrap.x >> 1;
        shot->angular_vel.wrap.y = (sint32)angular_vel_y >> 1;
    }
    x = (uint16)registered_actor_slot(owner)->matrix.m[0][2];
    axis[1] = 0;
    axis[0] = (sint16)x;
    z = (uint16)registered_actor_slot(owner)->matrix.m[2][2];
    axis[2] = (sint16)z;
    xport_gte_write_control(0, x);
    /* approved legacy repair: define only the private matrix row R21 */
    xport_gte_write_control(1, z);
    x = (uint16)registered_actor_slot(owner)->contact_n.vx;
    y = (uint16)registered_actor_slot(owner)->contact_n.vy;
    z = (uint16)registered_actor_slot(owner)->contact_n.vz;
    xport_gte_write_data(9, x);
    xport_gte_write_data(10, y);
    xport_gte_write_data(11, z);
    xport_gte_execute(0x41E012);
    xport_gte_write_data(8, 0 - (uint32)((sint32)xport_gte_read_data(25) >> 17));
    x = (uint16)registered_actor_slot(owner)->contact_n.vx;
    y = (uint16)registered_actor_slot(owner)->contact_n.vy;
    z = (uint16)registered_actor_slot(owner)->contact_n.vz;
    xport_gte_write_data(9, x);
    xport_gte_write_data(10, y);
    xport_gte_write_data(11, z);
    xport_gte_execute(0x198003D);
    proj[0] = xport_gte_read_data(9);
    proj[1] = xport_gte_read_data(10);
    proj[2] = xport_gte_read_data(11);
    proj_z = (uint16)proj[2];
    axis[0] = (sint16)((uint32)((uint16)axis[0]) + (uint32)((uint16)proj[0]));
    axis[2] = (sint16)((uint32)((uint16)axis[2]) + proj_z);
    calculate_vector_angles(axis, &registered_actor_slot(owner)->motion.rot.wrap.x, &registered_actor_slot(owner)->motion.rot.wrap.y);
    rot_x = registered_actor_slot(owner)->motion.rot.wrap.x;
    registered_actor_slot(owner)->motion.rot.wrap.z = 0;
    if ((sint32)(rot_x ^ shot->rot.wrap.x) >= 0)
    {
        shot->angular_vel.wrap.x = 0 - shot->angular_vel.wrap.x;
    }
    rot_y = registered_actor_slot(owner)->motion.rot.wrap.y;
    if ((sint32)(rot_y ^ shot->rot.wrap.y) >= 0)
    {
        shot->angular_vel.wrap.y = 0 - shot->angular_vel.wrap.y;
    }
    if (!shot->angular_vel.wrap.x && !shot->angular_vel.wrap.y)
    {
        rot_x = registered_actor_slot(owner)->motion.rot.wrap.x;
        resting_yaw = registered_actor_slot(owner)->motion.rot.wrap.y;
        rot_z = registered_actor_slot(owner)->motion.rot.wrap.z;
        shot->rot.wrap.x = rot_x;
        shot->rot.wrap.y = resting_yaw;
        shot->rot.wrap.z = rot_z;
    }
    if (registered_actor_slot(owner)->motion.rot.x > 0)
    {
        vel_y = registered_actor_slot(owner)->motion.vel.wrap.y;
        if ((sint32)vel_y < 0)
            vel_y = 0 - vel_y;
        registered_actor_slot(owner)->motion.vel.wrap.y = vel_y;
    }
finish:
    flags = shot->flags;
    if (flags & 0x40)
        return 1;
    if (flags & 0x100)
    {
        if (peer_overlay)
            multiplayer_create_explosion(owner, 10, 12, 0x82, 0x10000, 0x1000, 0x40000, 5, 0);
        else
            level_create_explosion(owner, 10, 12, 0x82, 0x10000, 0x1000, 0x40000, 5, 0);
        count = ((sint32)(random_next() * 5) >> 15) + 15;
        if (peer_overlay)
            multiplayer_create_particle_burst(registered_actor_slot(owner)->motion.pos.axis, 5, count, 0x28, 0x19, 0x50, 0x1E, 0x3FF, 0x3F, 0x3E0, 0xFF, 1, 0x17FFF, 0, 0);
        else
            level_create_particle_burst(registered_actor_slot(owner)->motion.pos.axis, 5, count, 0x28, 0x19, 0x50, 0x1E, 0x3FF, 0x3F, 0x3E0, 0xFF, 1, 0x17FFF, 0, 0);
        if (peer_overlay)
            multiplayer_play_projectile_sounds(owner);
        else
            level_play_projectile_sounds(owner);
    }
    else
    {
        if (peer_overlay)
            multiplayer_play_impact_sparks(owner);
        else
            level_play_impact_sparks(owner);
    }
    yaw = (((random_next() & 0x3FF) - 0x200) << 16) + 0x8000000;
    rot_y = registered_actor_slot(owner)->motion.rot.wrap.y;
    yaw += rot_y;
    registered_actor_slot(owner)->motion.rot.wrap.y = yaw;
    if ((sint32)yaw > 0x10000000)
        registered_actor_slot(owner)->motion.rot.wrap.y = yaw - 0x10000000;
    if (peer_overlay)
        multiplayer_remove_actor(owner);
    else
        level_remove_actor(owner);
    return 1;
}

uint32 test_actor_visibility(uint32 owner, uint32 target, uint32 property, uint32 range, uint32 check_actors, uint32 store_result, uint32 multiplayer)
{
    SVECTOR origin, tip, offset, dir, relative;
    uint32 start[3], end[3], t[3];
    uint32 height, flags, steering_allocation, bone, target_y, center_x, center_y, center_z, view_angle, x, y, z, dx, dz;
    uint32 heading, delta, angle, sign, distance, current, candidate, radius, trace_status, axis;
    sint32 limit;
    static const SVECTOR sight_offset = {-100, 0, 15, 0};
    if (!live_actor(owner))
        return 0;
    if (!live_actor(target))
        goto rejected;
    height = registered_actor_slot(target)->col_height;
    flags = registered_actor_slot(target)->roles;
    steering_allocation = registered_actor_slot(owner)->steering.allocation;
    if (flags & 0x800)
        height = (sint32)height >> 1;
    if (!steering_allocation)
        goto rejected;
    offset = sight_offset;
    bone = registered_actor_slot(owner)->steering.sight_bone;
    MODEL_INSTANCE *model = &registered_actor_slot(owner)->playback;
    if (!model->present)
        goto rejected;
    if (multiplayer)
    {
        multiplayer_model_slot(owner, model, bone, &origin, NULL, NULL);
        multiplayer_model_slot(owner, model, bone, &tip, &offset, NULL);
    }
    else
    {
        level_model_slot(owner, model, bone, &origin, NULL, NULL);
        level_model_slot(owner, model, bone, &tip, &offset, NULL);
    }
    dx = ((uint16)tip.vx) - (uint16)origin.vx;
    dz = ((uint16)tip.vz) - (uint16)origin.vz;
    offset.vx = (sint16)dx;
    offset.vz = (sint16)dz;
    offset.vy = (sint16)((uint16)tip.vy - (uint16)origin.vy);
    heading = ratan2((sint16)dx, (sint16)dz);
    x = (uint32)(sint16)(registered_actor_slot(target)->motion.pos.wrap.x >> 16);
    dx = x - (uint16)origin.vx;
    dir.vx = (sint16)dx;
    target_y = registered_actor_slot(target)->motion.pos.wrap.y;
    dir.vy = (sint16)(((uint32)((sint32)(target_y - height) >> 16)) - (uint16)origin.vy);
    z = (uint32)(sint16)(registered_actor_slot(target)->motion.pos.wrap.z >> 16);
    dz = z - (uint16)origin.vz;
    dir.vz = (sint16)dz;
    delta = (sint32)(sint16)(ratan2((sint16)dx, (sint16)dz) - heading);
    sign = multiplayer ? multiplayer_wrap_angle(delta) : (uint32)level_wrap_angle(delta);
    angle = sign;
    if ((sint16)sign < 0)
        angle = 0 - angle;
    distance = approximate_distance(dir.vx, dir.vy, dir.vz);
    limit = (sint16)range;
    if ((sint32)distance >= limit)
        goto rejected;
    view_angle = registered_actor_slot(owner)->steering.view_angle;
    if ((sint16)angle >= (sint32)view_angle)
        goto rejected;
    if (check_actors)
    {
        VectorNormalSS(&dir, &dir);
        for (current = actor_id(actors.head); current; current = actor_id(registered_actor_slot(current)->next))
        {
            flags = registered_actor_slot(current)->roles;
            if (!(flags & 0x4000))
                continue;
            flags = registered_actor_slot(current)->flags;
            if (flags & 0x20080000)
                continue;
            center_x = (uint16)registered_actor_slot(current)->centers.world.x;
            relative.vx = (sint16)(center_x - (uint16)origin.vx);
            center_y = (uint16)registered_actor_slot(current)->centers.world.y;
            relative.vy = (sint16)(center_y - (uint16)origin.vy);
            center_z = (uint16)registered_actor_slot(current)->centers.world.z;
            relative.vz = (sint16)(center_z - (uint16)origin.vz);
            candidate = approximate_distance(relative.vx, relative.vy, relative.vz);
            if ((sint32)candidate > limit || (sint32)candidate >= (sint32)distance)
                continue;
            xport_gte_write_control(0, (uint16)relative.vx | (uint32)(uint16)relative.vy << 16);
            /* approved legacy repair: define only the private matrix row R21 */
            xport_gte_write_control(1, (uint16)relative.vz);
            y = (uint16)dir.vy;
            z = (uint16)dir.vz;
            xport_gte_write_data(9, ((uint16)dir.vx));
            xport_gte_write_data(10, y);
            xport_gte_write_data(11, z);
            xport_gte_execute(0x41E012);
            if ((sint32)xport_gte_read_data(25) <= 0)
                continue;
            y = relative.vy;
            xport_gte_write_control(0, relative.vx);
            z = relative.vz;
            xport_gte_write_control(2, y);
            xport_gte_write_control(4, z);
            y = dir.vy;
            z = dir.vz;
            xport_gte_write_data(9, dir.vx);
            xport_gte_write_data(10, y);
            xport_gte_write_data(11, z);
            xport_gte_execute(0x178000C);
            for (axis = 0; axis < 3; ++axis)
            {
                t[axis] = xport_gte_read_data(9 + axis);
            }
            relative.vx = (sint16)t[0];
            relative.vy = (sint16)t[1];
            relative.vz = (sint16)t[2];
            y = (uint16)relative.vy;
            z = (uint16)relative.vz;
            xport_gte_write_data(9, ((uint16)relative.vx));
            xport_gte_write_data(10, y);
            xport_gte_write_data(11, z);
            xport_gte_execute(0xA00428);
            radius = registered_actor_slot(current)->bounds_radius;
            radius *= radius;
            x = xport_gte_read_data(25);
            y = xport_gte_read_data(26);
            if ((sint32)(x + y + xport_gte_read_data(27)) <= (sint32)radius)
                goto rejected;
        }
    }
    start[0] = (uint32)origin.vx << 16;
    start[2] = (uint32)origin.vz << 16;
    start[1] = (uint32)origin.vy << 16;
    end[0] = registered_actor_slot(target)->motion.pos.wrap.x;
    target_y = registered_actor_slot(target)->motion.pos.wrap.y;
    end[1] = target_y - height;
    end[2] = registered_actor_slot(target)->motion.pos.wrap.z;
    trace_status = multiplayer ? multiplayer_trace_world(start, end, &offset, &tip, &distance, &registered_actor_slot(owner)->impact, 0) : level_trace_world(start, end, &offset, &tip, &distance, &registered_actor_slot(owner)->impact, 0);
    if ((sint32)trace_status < 0)
    {
        if (store_result)
        {
            if (multiplayer)
                multiplayer_set_actor_property(owner, property, 1);
            else
                level_set_actor_property(owner, property, 1);
        }
        return 1;
    }
rejected:
    if (store_result)
    {
        if (multiplayer)
            multiplayer_set_actor_property(owner, property, 0);
        else
            level_set_actor_property(owner, property, 0);
    }
    return 0;
}

sint32 route_planar_distance(uint32 x, uint32 z)
{
    sint32 dx = (sint16)x, dz = (sint16)z, swap;
    if (dx < 0)
        dx = -dx;
    if (dz < 0)
        dz = -dz;
    if (dx < dz)
    {
        swap = dx;
        dx = dz;
        dz = swap;
    }
    return dx + (dz >> 2);
}

void steer_actor_heading(uint32 object, const uint16 forward[3], const uint16 dir[4], uint32 turn, uint32 distance, uint32 (*update)(uint32))
{
    uint32 vy, vz, dy, dz, cross[3], idx;
    uint32 numerator, ratio, col_radius, bounds_radius, default_limit, contact_threshold, limit_idx, contact_flags, scale, element, amount = turn, angle;
    sint32 divisor, cross_y;
    vy = (sint32)(sint16)forward[1];
    xport_gte_write_control(0, ((uint32)(sint32)(sint16)forward[0]));
    vz = (sint32)(sint16)forward[2];
    xport_gte_write_control(2, vy);
    xport_gte_write_control(4, vz);
    dy = (sint32)(sint16)dir[1];
    dz = (sint32)(sint16)dir[2];
    xport_gte_write_data(9, ((uint32)(sint32)(sint16)dir[0]));
    xport_gte_write_data(10, dy);
    xport_gte_write_data(11, dz);
    xport_gte_execute(0x178000C);
    cross[0] = xport_gte_read_data(25);
    cross[1] = xport_gte_read_data(26);
    cross[2] = xport_gte_read_data(27);
    divisor = registered_actor_slot(object)->steering.slow_distance;
    if (divisor)
    {
        if (divisor < (sint32)distance)
        {
            registered_actor_slot(object)->motion.stride_scale = 0x10000;
            ratio = registered_actor_slot(object)->steering.default_ratio;
            col_radius = (uint16)registered_actor_slot(object)->steering.col_radius;
            registered_actor_slot(object)->steering.stride_ratio = ratio;
            registered_actor_slot(object)->col_radius = (uint16)col_radius;
            bounds_radius = (uint16)registered_actor_slot(object)->steering.bounds_radius;
            registered_actor_slot(object)->bounds_radius = (uint16)bounds_radius;
            element = registered_actor_slot(object)->steering.limit_idx;
            if (element >= 2)
                runtime_error("Invalid steering limit", element);
            default_limit = (uint16)registered_actor_slot(object)->steering.default_limit[element];
        }
        else
        {
            numerator = distance << 16;
            ratio = (uint32)((sint64)(sint32)numerator / divisor);
            registered_actor_slot(object)->motion.stride_scale = ratio;
            col_radius = registered_actor_slot(object)->steering.col_radius;
            registered_actor_slot(object)->steering.stride_ratio = ratio;
            scale = registered_actor_slot(object)->motion.stride_scale;
            col_radius *= scale;
            registered_actor_slot(object)->col_radius = (uint16)((uint32)((sint32)col_radius >> 16));
            contact_threshold = registered_actor_slot(object)->steering.contact_threshold;
            scale = registered_actor_slot(object)->motion.stride_scale;
            contact_threshold *= scale;
            registered_actor_slot(object)->motion.contact_threshold = (uint16)(contact_threshold >> 16);
            limit_idx = registered_actor_slot(object)->steering.limit_idx;
            scale = registered_actor_slot(object)->motion.stride_scale;
            element = limit_idx;
            if (element >= 2)
                runtime_error("Invalid steering limit", element);
            default_limit = registered_actor_slot(object)->steering.default_limit[element];
            default_limit *= scale;
            default_limit = (sint32)default_limit >> 16;
        }
        registered_actor_slot(object)->steering.limit[element] = (sint16)default_limit;
    }
    for (idx = 0; idx < 3; ++idx)
    {
        cross[idx] = (sint32)cross[idx] >> ((sint32)distance < 2001 ? 1 : 2);
    }
    cross_y = cross[1];
    if (cross_y < -32)
    {
        contact_flags = registered_actor_slot(object)->steering.contact_flags;
        registered_actor_slot(object)->steering.contact_flags = contact_flags | 2;
        amount = 0 - amount;
        if (((sint32)((uint32)cross_y + (uint32)(sint32)(sint16)turn)) >= 0)
            amount = (uint16)cross_y;
    }
    else if (cross_y > 32)
    {
        contact_flags = registered_actor_slot(object)->steering.contact_flags;
        registered_actor_slot(object)->steering.contact_flags = contact_flags | 1;
        if (((sint32)((uint32)cross_y - (uint32)(sint32)(sint16)turn)) <= 0)
            amount = (uint16)cross_y;
    }
    else
    {
        dy = dir[2] | (uint32)dir[3] << 16;
        xport_gte_write_control(0, dir[0] | (uint32)dir[1] << 16);
        xport_gte_write_control(1, dy);
        vy = forward[1];
        vz = forward[2];
        xport_gte_write_data(9, forward[0]);
        xport_gte_write_data(10, vy);
        xport_gte_write_data(11, vz);
        xport_gte_execute(0x41E012);
        if ((sint32)xport_gte_read_data(25) < 0)
        {
            contact_flags = registered_actor_slot(object)->steering.contact_flags;
            if (cross_y < 0)
            {
                amount = 0 - amount;
                registered_actor_slot(object)->steering.contact_flags = contact_flags | 2;
            }
            else
            {
                registered_actor_slot(object)->steering.contact_flags = contact_flags | 1;
            }
        }
        else
        {
            amount = 0;
        }
    }
    if (registered_actor_slot(object)->steering.modes & 4)
    {
        (void)registered_actor_slot(object)->steering.stride_ratio;
        (void)registered_actor_slot(object)->steering.limit_idx;
        (void)update(object);
    }
    if (registered_actor_slot(object)->steering.contact_flags & 3)
    {
        angle = registered_actor_slot(object)->motion.rot.wrap.y + (amount << 16);
        registered_actor_slot(object)->motion.rot.wrap.y = angle;
        while ((sint32)angle < -0x8000000)
        {
            angle += 0x10000000;
        }
        while ((sint32)angle > 0x8000000)
        {
            angle -= 0x10000000;
        }
        registered_actor_slot(object)->motion.rot.wrap.y = angle;
    }
}

uint32 trigger_box_contains(const sint16 *point, SCENE_DESCRIPTOR *desc)
{
    SVECTOR angles = {0};
    MATRIX matrix = {0};
    PsxGteContext context;
    uint32 local_x, local_y, local_z;
    uint16 center_x, center_y, center_z, angle_x, angle_y, angle_z, z_word;
    sint32 extent_x, extent_y, extent_z, point_y, point_z, x, y, z;
    extent_x = desc->placement.extents.x;
    extent_y = desc->placement.extents.y;
    extent_z = desc->placement.extents.z;
    center_x = desc->placement.pos.x;
    center_y = desc->placement.pos.y;
    center_z = desc->placement.pos.z;
    point_y = point[1];
    point_z = point[2];
    x = abs(point[0] - (sint16)center_x);
    y = abs(point_y - (sint16)center_y);
    z = abs(point_z - (sint16)center_z);
    extent_x = abs(extent_x) >> 1;
    extent_y = abs(extent_y) >> 1;
    extent_z = abs(extent_z) >> 1;
    if (x > extent_x || y > extent_y || z > extent_z)
        return 0;
    angle_x = (uint16)-desc->placement.rot.x;
    angle_y = (uint16)-desc->placement.rot.y;
    angle_z = (uint16)-desc->placement.rot.z;
    if (!(angle_x || angle_y || angle_z))
        return 1;
    angles.vx = (sint16)angle_x;
    angles.vy = (sint16)angle_y;
    angles.vz = (sint16)angle_z;
    /* original scalar SDK leaves GTE untouched */
    psx_gte_save_context(&context);
    RotMatrixYXZ(&angles, &matrix);
    psx_gte_restore_context(&context);
    SetRotMatrix(&matrix);
    z_word = (uint16)(center_z - point[2]);
    xport_gte_write_data(0, ((uint16)(center_x - (uint16)point[0])) | (uint32)((uint16)(center_y - (uint16)point[1])) << 16);
    xport_gte_write_data(1, z_word);
    xport_gte_execute(0x486012);
    local_x = xport_gte_read_data(25);
    local_y = xport_gte_read_data(26);
    local_z = xport_gte_read_data(27);
    /* sf12 bounds these MACs to786432, so abs cannot receive INT_MIN */
    x = abs((sint32)local_x);
    y = abs((sint32)local_y);
    z = abs((sint32)local_z);
    return x <= extent_x && y <= extent_y && z <= extent_z;
}

uint32 trigger_sphere_contains(const sint16 *point, uint32 extra, const sint16 *center, uint32 radius)
{
    sint32 py, pz, cy, cz;
    uint32 sum, combined;
    py = point[1];
    pz = point[2];
    cy = center[1];
    cz = center[2];
    xport_gte_write_data(9, point[0] - center[0]);
    xport_gte_write_data(10, (uint32)(py - cy));
    xport_gte_write_data(11, (uint32)(pz - cz));
    xport_gte_execute(0xA00428);
    combined = extra + radius;
    {
        uint32 x_sq, y_sq;
        x_sq = xport_gte_read_data(25);
        y_sq = xport_gte_read_data(26);
        sum = x_sq + y_sq + xport_gte_read_data(27);
    }
    return (sint32)(combined * combined - sum) > 0;
}

uint32 trigger_cylinder_contains(const sint16 *point, const sint16 *center, uint32 radius, uint32 lower, uint32 upper)
{
    uint32 swap, dx, dz;
    sint32 dy;
    lower = 0 - lower;
    upper = 0 - upper;
    if ((sint32)upper < (sint32)lower)
    {
        swap = upper;
        upper = lower;
        lower = swap;
    }
    dy = point[1] - center[1];
    if (dy < (sint32)lower || (sint32)upper < dy)
        return 0;
    dx = point[0] - center[0];
    dz = point[2] - center[2];
    if ((sint32)radius < (sint32)(0 - dx) || (sint32)radius < (sint32)dx || (sint32)radius < (sint32)(0 - dz) || (sint32)radius < (sint32)dz)
        return 0;
    return (sint32)(radius * radius - (dx * dx + dz * dz)) > 0;
}

uint32 trigger_contains_point(const sint16 *point, uint32 extra, SCENE_DESCRIPTOR *desc)
{
    uint32 inside;
    if (desc->placement.shape == 0)
    {
        inside = trigger_sphere_contains(point, extra, desc->placement.pos.axis, desc->placement.extents.x);
    }
    else if (desc->placement.shape == 1)
    {
        inside = trigger_cylinder_contains(point, desc->placement.pos.axis, desc->placement.extents.x, desc->placement.extents.y, desc->placement.extents.z);
    }
    else if (desc->placement.shape == 2)
        inside = trigger_box_contains(point, desc);
    else
        return 0;
    return inside != 0;
}

const TRIGGER_LIST *scene_trigger_list(uint32 idx)
{
    if (idx >= level_scene.triggers.count)
        runtime_error("Invalid trigger list", idx);
    return &level_scene.triggers.lists[idx];
}
