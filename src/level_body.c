#include "level_body.h"
#include "lan.h"

#include <string.h>

#include "actors.h"
#include "assets.h"
#include "audio.h"
#include "diagnostics.h"
#include "game_main.h"
#include "hud.h"
#include "level_actors.h"
#include "level_camera.h"
#include "level_contacts.h"
#include "level_controls.h"
#include "level_display.h"
#include "level_effects.h"
#include "level_hud.h"
#include "level_messages.h"
#include "level_models.h"
#include "level_movement.h"
#include "level_music.h"
#include "level_parts.h"
#include "level_scene.h"
#include "level_view.h"
#include "level_weapons.h"
#include "level_world.h"
#include "maps.h"
#include "models.h"
#include "render.h"
#include "shell_progress.h"
#include "sound.h"
#include "triangles.h"

static void level_count_hit_taken(uint32 object);
static void level_count_hit_landed(uint32 object);
static void level_reset_player_life(uint32 player, uint32 mode);
static void level_after_life_start(void);
static void level_initialize_player(uint32 player);
static void level_reset_statistics(void);
static void level_bind_player_callbacks(uint32 object);
static void level_restore_player_controls(uint32 player, uint32 mode);
static uint32 level_place_player_at_spawn(uint32 player);

void level_draw_player(uint32 object)
{
    uint32 weapon, flags;
    FUNCTION_MARKER(0x8007B8F4, "LEVEL.BIN");

    if (lan_coop() && object != actors.players[0])
    {
        if (registered_actor_slot(object)->playback.clips)
            level_refresh_pose_once(object);
        return;
    }
    if (registered_actor_slot(object)->player.proj == 400 && !(registered_actor_slot(object)->player.flags & 0xC000))
    {
        flags = registered_actor_slot(object)->roles;
        MODEL_INSTANCE *render = &registered_actor_slot(object)->playback;
        if (!level_pause.active)
        {
            if (flags & 0x400)
            {
                if (render->tint >= 65)
                    render->tint -= 2;
            }
            else
                render->tint = render->tint < 128 ? render->tint + 2 : 128;
        }
        level_draw_muzzle_flash(actor_muzzle_flash(object));
        level_draw_model_actor(object);
    }
    if (registered_actor_slot(object)->player.flags & 0x100)
        level_draw_scope(object);
    else
    {
        weapon = registered_actor_slot(object)->inventory.selection.active.kind;

        level_draw_reticle(object, level_weapons[weapon].first_bone, level_weapons[weapon].second_bone);
    }
}

uint32 level_count_scripted_action(uint32 owner)
{
    uint32 flags, total, count;
    FUNCTION_MARKER(0x8008034C, "LEVEL.BIN");
    flags = registered_actor_slot(owner)->flags;
    registered_actor_slot(owner)->flags = flags | 0x10000000;
    total = mission_stats.scripted_actions;
    count = registered_actor_slot(owner)->player.scripted_actions;
    total += 1;
    mission_stats.scripted_actions = total;
    registered_actor_slot(owner)->player.scripted_actions = count + 1;
    return total;
}

static void mark_hit(uint32 object, uint32 direction)
{
    uint32 slot = registered_actor_slot(object)->player.port;
    if (online_playing())
        online_hit(slot, direction);
    else if (!lan_coop() || slot == lan_slot())
        level_panels.damage_ticks[direction] = 40;
}

static void level_mark_damage_dir(uint32 object, uint32 src)
{
    SVECTOR rot, vector;
    MATRIX matrix;
    PsxGteContext gte_ctx;
    uint32 frame_x, frame_y, frame_z, pos_x, pos_y, pos_z, x, z;
    sint32 angle;
    FUNCTION_MARKER(0x80060FC4, "LEVEL.BIN");
    angle = (sint16)(registered_actor_slot(object)->motion.rot.wrap.x >> 16);
    rot.vx = -angle;
    rot.vy = -(sint16)(registered_actor_slot(object)->player.sight.yaw >> 16);
    rot.vz = -(sint16)(registered_actor_slot(object)->motion.rot.wrap.z >> 16);
    rot.pad = 0;
    memset(&matrix, 0, sizeof(matrix));
    /* original scalar SDK leaves GTE untouched */
    psx_gte_save_context(&gte_ctx);
    RotMatrixYXZ(&rot, &matrix);
    psx_gte_restore_context(&gte_ctx);
    SetRotMatrix(&matrix);
    frame_x = registered_actor_slot(src)->motion.frame_pos.wrap.x;
    pos_x = registered_actor_slot(src)->motion.pos.wrap.x;
    vector.vx = (sint16)((frame_x - pos_x) >> 16);
    frame_y = registered_actor_slot(src)->motion.frame_pos.wrap.y;
    pos_y = registered_actor_slot(src)->motion.pos.wrap.y;
    vector.vy = (sint16)((frame_y - pos_y) >> 16);
    frame_z = registered_actor_slot(src)->motion.frame_pos.wrap.z;
    pos_z = registered_actor_slot(src)->motion.pos.wrap.z;
    vector.vz = (sint16)((frame_z - pos_z) >> 16);
    xport_gte_write_data(0, (uint16)vector.vx | (uint32)(uint16)vector.vy << 16);
    xport_gte_write_data(1, (uint16)vector.vz);
    xport_gte_execute(0x486012);
    x = xport_gte_read_data(25);
    xport_gte_read_data(26);
    z = xport_gte_read_data(27);
    if ((sint32)((sint32)z < 0 ? 0 - z : z) < (sint32)((sint32)x < 0 ? 0 - x : x))
    {
        if ((sint32)x < 0)
            mark_hit(object, 0);
        if ((sint32)x > 0)
            mark_hit(object, 1);
    }
    else
    {
        if ((sint32)z < 0)
            mark_hit(object, 3);
        if ((sint32)z > 0)
            mark_hit(object, 2);
    }
}

void level_add_score(uint32 object, uint32 delta)
{
    uint32 total, amount;
    sint32 weapon;
    FUNCTION_MARKER(0x80080240, "LEVEL.BIN");
    if (!delta)
        return;
    PLAYER_STATE *player = &registered_actor_slot(actors.players[0])->player;
    total = mission_stats.score + delta;
    amount = ((uint16)player->score) + delta;
    player->score = (sint16)amount;
    mission_stats.score = total;
    if ((sint16)amount < 0)
    {
        mission_stats.score = 0;
        player->score = 0;
    }
    weapon = registered_actor_slot(object)->score_weapon;
    if (weapon == -1)
    {
        if (!(registered_actor_slot(object)->flags & 1))
            return;
        weapon = registered_actor_slot(actors.players[0])->inventory.selection.active.kind;
    }
    else if (weapon >= 13)
        return;
    ++level_weapons[weapon].score_count;
}

void level_apply_damage(uint32 victim, uint32 damage, uint32 attacker)
{
    uint32 flags, health, frame_flags, victim_flags, attacker_roles;
    FUNCTION_MARKER(0x8004AC58, "LEVEL.BIN");
    if (lan_coop() && registered_actor_slot(victim)->kind == 1 && !online_present(registered_actor_slot(victim)->player.port))
        return;
    if ((sint32)registered_actor_slot(victim)->damage_delay > 0)
        return;
    flags = attacker ? registered_actor_slot(attacker)->flags : 0;
    if (flags & 1)
    {
        if (registered_actor_slot(attacker)->player.flags & 0x20000000)
            damage <<= 2;
    }
    health = registered_actor_slot(victim)->health - damage;
    registered_actor_slot(victim)->health = health;
    if ((sint32)health <= 0)
    {
        flags = registered_actor_slot(victim)->flags;
        if ((flags & 0x20000001) != 0x20000000)
        {
            if (attacker && !(flags & 1) && registered_actor_slot(victim)->roles & 0x8000)
                level_add_score(attacker, 1);
            frame_flags = registered_actor_slot(victim)->frame_flags;
            registered_actor_slot(victim)->frame_flags = frame_flags | 0x4000;
            victim_flags = registered_actor_slot(victim)->flags;
            registered_actor_slot(victim)->flags = victim_flags | 0x20000000;
        }
        registered_actor_slot(victim)->health = 0;
        if (registered_actor_slot(victim)->steering.allocation)
            online_kill_npc(victim);
    }
    flags = registered_actor_slot(victim)->flags;
    if (flags & 1)
    {
        if (attacker)
            level_mark_damage_dir(victim, attacker);
        level_count_hit_taken(victim);
        return;
    }
    if (!attacker || !(flags & 0x4440))
        return;
    if (registered_actor_slot(attacker)->flags & 1)
        return;
    if (registered_actor_slot(attacker)->roles & 0x100000)
        return;
    if (registered_actor_slot(attacker)->score_weapon == -1)
        return;
    level_count_hit_landed(actors.players[0]);
    attacker_roles = registered_actor_slot(attacker)->roles;
    registered_actor_slot(attacker)->roles = attacker_roles | 0x100000;
}

static void level_count_hit_taken(uint32 object)
{
    uint32 global, count;
    FUNCTION_MARKER(0x80080304, "LEVEL.BIN");
    global = mission_stats.hits_taken;
    count = registered_actor_slot(object)->player.hits_taken;
    mission_stats.hits_taken = global + 1;
    registered_actor_slot(object)->player.hits_taken = count + 1;
}

static void level_count_hit_landed(uint32 object)
{
    FUNCTION_MARKER(0x80080328, "LEVEL.BIN");
    ++mission_stats.hits;
    ++registered_actor_slot(object)->player.spawn_count;
}

static void level_release_player(uint32 owner)
{
    FUNCTION_MARKER(0x8007BA00, "LEVEL.BIN");
    level_release_model_actor(owner);
}

void level_after_graphics_reset(void)
{
    FUNCTION_MARKER(0x80061160, "LEVEL.BIN");
}

uint32 level_restart_life(void)
{
    FUNCTION_MARKER(0x800624AC, "LEVEL.BIN");
    level_start_life();
    return 0;
}

SCENE_DESCRIPTOR *level_find_player_desc(sint32 id)
{
    SCENE_DESCRIPTOR *desc;
    sint32 count, idx;
    FUNCTION_MARKER(0x800754CC, "LEVEL.BIN");
    count = level_scene.desc_count;
    desc = level_scene.descs;
    for (idx = 0; idx < count; ++idx, ++desc)
    {
        if (desc->identity == 0x8877B646 && desc->placement.selector == id)
            return desc;
    }
    level_fatal_gradient(4, 56);
    return 0;
}

void level_start_life(void)
{
    uint32 channel, node, next, type, active;
    FUNCTION_MARKER(0x80061E14, "LEVEL.BIN");
    log_message("InitNewLife()...\n");
    log_message("Turning off all sounds including looping ones...\n");
    for (channel = 1; channel < 24; ++channel)
    {
        level_stop_voice(channel);
    }
    level_audio.pending_keys = 0;
    terrain.near_depth = 250;
    level_audio.paused_clock = 0;
    level_audio.voices_saved = 0;
    level_audio.music_requested = 0;
    level_audio.starting_life = 1;
    level_audio.music_deferred = 0;
    level_audio.music_started = 0;
    level_text.objective_count = 0;
    DrawSync(0);
    for (node = actor_id(actors.head); node; node = next)
    {
        type = registered_actor_slot(node)->kind;
        next = actor_id(registered_actor_slot(node)->next);
        if (!type || type >= 4 && type != 8)
            level_remove_actor(node);
    }
    level_stop_music();
    level_release_scripts();
    level_flush_deferred_releases();
    level_reset_actor_pools();
    level_reset_player_life(actors.players[0], 0);
    level_reset_camera(actors.cameras[0]);
    for (uint32 i = 1; lan_coop() && i < online_capacity(); ++i)
    {
        level_reset_player_life(actors.players[i], 0);
        level_reset_camera(actors.cameras[i]);
    }
    level_reset_spawn_queue();
    level_reset_compartment_request();
    level_initialize_scripts();
    level_reset_face_animations();
    level_send_initialize(actors.players[0], 0);
    for (uint32 i = 1; lan_coop() && i < online_capacity(); ++i)
    {
        level_send_initialize(actors.players[i], 0);
    }
    level_reset_desc_flags();
    online_reset_npcs();
    level_initialize_desc_events();
    level_disp.scene_flags &= 0xFFFFFFFD;
    level_after_life_start();
    if (level_parameters.mission == 9 && level_parameters.stage == 4)
        level_play_voice_zero(0, 81, actors.players[0], 0x10000, 0, 0x10000, 0, 0, 0, 0, 0);
    level_reset_actor_alerts();
    level_prepare_night_sky();
    level_prepare_sky_gradient();
    level_clear_impact_marks();
    level_load_initial_compartments();
    if (level_audio.music_deferred)
    {
        active = level_audio.music_started;
        level_audio.music_requested = 1;
        if (!active)
        {
            level_audio.music_started = 1;
            sound_set_irq_callback(spu_level_irq_callback);
            music_start_cur_path();
        }
        else
            log_message("\nWARNING: Tried to reactivate music a second time. Ayo needs to know...\n");
    }
    level_audio.starting_life = 0;
    level_create_fade(1, 0, 15, 0, 255, 255, 255, 0, 0, 0, 0);
}

static void level_reset_player_life(uint32 player, uint32 mode)
{
    uint32 count, configured, health;
    FUNCTION_MARKER(0x80061D08, "LEVEL.BIN");

    level_initialize_player(player);
    level_panels.damage_ticks[0] = 0;
    level_panels.damage_ticks[1] = 0;
    count = registered_actor_slot(player)->player.spawn_count;
    registered_actor_slot(player)->player.score = (uint16)0;
    registered_actor_slot(player)->player.hits_taken = 0;
    registered_actor_slot(player)->player.hits_landed = 0;
    registered_actor_slot(player)->player.scripted_actions = 0;
    level_panels.damage_ticks[2] = 0;
    registered_actor_slot(player)->player.spawn_count = (uint16)(count + 1);
    configured = player_progress.captain_dye;
    level_panels.damage_ticks[3] = 0;
    if (configured)
    {
        health = campaign[level_selection.mission].stages[level_selection.level].health;
    }
    else
        health = 0x800000;
    registered_actor_slot(player)->health = health;
    level_place_player_at_spawn(player);
    level_build_actor_matrix(player);
}

static void level_after_life_start(void)
{
    FUNCTION_MARKER(0x80061158, "LEVEL.BIN");
}

static void level_initialize_player(uint32 player)
{
    LEVEL_WEAPON *weapon_desc;
    uint32 idx, count, weapon, amount, initial_health, unlimited;
    sint32 available_slot = -1, special_slot = -1;
    FUNCTION_MARKER(0x80061A2C, "LEVEL.BIN");
    level_reset_statistics();
    initial_health = registered_actor_slot(player)->initial_health;
    registered_actor_slot(player)->frame_flags = 0;
    registered_actor_slot(player)->action_flags = 0;
    registered_actor_slot(player)->script_flags = 0;
    registered_actor_slot(player)->motion.grounded = 0;
    registered_actor_slot(player)->health = initial_health;
    level_restore_player_controls(player, 1);
    count = level_loadout.count;
    for (idx = 0; (sint32)idx < (sint32)count; ++idx)
    {
        weapon = level_loadout.kinds[idx];
        weapon_desc = &level_weapons[weapon];
        if (weapon_desc->flags & 1)
        {
            weapon_desc->ammo = 0;
            level_weapons[weapon].reserve_limit = 0;
        }
        unlimited = player_progress.active_cheats & 64;
        amount = level_weapons[weapon].reserve_limit;
        registered_actor_slot(player)->inventory.ceiling[idx] = ((uint16)amount);
        if (!unlimited)
            amount = level_weapons[weapon].ammo;
        registered_actor_slot(player)->inventory.reserve[idx] = ((uint16)amount);
        amount = registered_actor_slot(player)->inventory.reserve[idx];
        registered_actor_slot(player)->inventory.loaded[idx] = (uint16)0;
        if ((sint16)amount != -1)
        {
            if ((sint16)available_slot == -1)
                available_slot = idx;
            if ((sint16)special_slot == -1 && level_weapons[weapon].flags & 8)
                special_slot = idx;
        }
    }
    if ((sint16)special_slot == -1)
    {
        count = level_loadout.count;
        for (idx = 0; (sint32)idx < (sint32)count; ++idx)
        {
            if (level_weapons[level_loadout.kinds[idx]].flags & 8)
            {
                registered_actor_slot(player)->inventory.reserve[idx] = (uint16)0;
                break;
            }
        }
    }
    if ((sint16)available_slot == -1)
    {
        registered_actor_slot(player)->inventory.reserve[0] = (uint16)0;
        registered_actor_slot(player)->inventory.selection.active.slot = (uint8)0;
    }
    else
        registered_actor_slot(player)->inventory.selection.active.slot = ((uint8)available_slot);
    level_bind_player_callbacks(player);
    registered_actor_slot(player)->frame_flags = registered_actor_slot(player)->frame_flags | 0x20000;
    level_check_anim_conditions(player);
    level_update_anim_streams(player);
    registered_actor_slot(player)->motion.dir = 1;
    registered_actor_slot(player)->motion.prev_dir = 1;
    registered_actor_slot(player)->motion.vel.wrap.y = 0;
    level_equip_weapon(player);
    level_add_score(player, 0);
}

static void level_reset_statistics(void)
{
    uint32 idx;
    FUNCTION_MARKER(0x8006192C, "LEVEL.BIN");
    mission_stats = (MISSION_STATS){0};
    for (idx = 0; idx < 13; ++idx)
    {
        level_weapons[12 - idx].score_count = 0;
    }
}

static void level_bind_player_callbacks(uint32 object)
{
    FUNCTION_MARKER(0x8007BD1C, "LEVEL.BIN");
    registered_actor_slot(object)->update = level_update_player;
    registered_actor_slot(object)->draw = level_draw_player;
    registered_actor_slot(object)->hit = level_player_hit;
    registered_actor_slot(object)->events = level_player_events;
    registered_actor_slot(object)->touch = level_player_touch;
    registered_actor_slot(object)->destroy = level_release_player;
}

static void level_restore_player_controls(uint32 player, uint32 mode)
{
    uint32 roles, player_flags, active_port, camera;
    FUNCTION_MARKER(0x8007BC0C, "LEVEL.BIN");
    registered_actor_slot(player)->flags = 0x29;
    registered_actor_slot(player)->roles = 0x20000;
    roles = registered_actor_slot(player)->player.port ? 0x22000 : 0x21000;
    registered_actor_slot(player)->roles = roles;
    registered_actor_slot(player)->player.prev_grounded = 1;
    player_flags = registered_actor_slot(player)->player.flags;
    registered_actor_slot(player)->inventory.selection.active.slot = (uint8)0;
    player_flags &= 0x30480000;
    registered_actor_slot(player)->player.flags = player_flags;
    registered_actor_slot(player)->player.prev_flags = player_flags;
    registered_actor_slot(player)->player.fire_interval = level_weapons[0].recoil;
    active_port = mode ? registered_actor_slot(player)->player.port : 0xFFFFFFFF;
    level_stand_player(player, (sint32)active_port);
    registered_actor_slot(player)->player.damage_kind = 0xFFFFFFFF;
    registered_actor_slot(player)->player.switching_weapon = 0;
    registered_actor_slot(player)->player.kick_step = 0;
    registered_actor_slot(player)->player.kick = 0;
    registered_actor_slot(player)->recovery_stamp = 0;
    registered_actor_slot(player)->centers.local.y = (sint16)0xFF9Cu;
    registered_actor_slot(player)->bounds_radius = (uint16)200;
    registered_actor_slot(player)->col_radius = (uint16)100;
    camera = actors.cameras[registered_actor_slot(player)->player.port];
    registered_actor_slot(player)->motion.contact_threshold = (uint16)128;
    if (camera)
    {
        ACTOR_CAMERA *tracking = &registered_actor_slot(camera)->camera;
        registered_actor_slot(player)->motion.rot.wrap.x = 0;
        registered_actor_slot(player)->player.sight.pitch = 0;
        registered_actor_slot(player)->player.sight.pitch_input = 0;
        registered_actor_slot(player)->player.sight.pitch_error = 0;
        level_apply_camera_pitch(player, tracking);
    }
}

void level_register_players_ammo(void)
{
    FUNCTION_MARKER(0x80061130, "LEVEL.BIN");
    level_register_ammo_text(actors.players[lan_coop() ? lan_slot() : 0]);
}

static uint32 level_place_player_at_spawn(uint32 player)
{
    SCENE_DESCRIPTOR *spawn_desc;
    uint32 x, y, z, rx, ry, rz;
    FUNCTION_MARKER(0x8007555C, "LEVEL.BIN");
    spawn_desc = level_find_player_desc(0);

    registered_actor_slot(player)->motion.pos.wrap.x = (uint32)(sint16)(uint16)spawn_desc->placement.pos.x << 16;

    registered_actor_slot(player)->motion.pos.wrap.y = (uint32)(sint16)(uint16)spawn_desc->placement.pos.y << 16;

    registered_actor_slot(player)->motion.pos.wrap.z = (uint32)(sint16)(uint16)spawn_desc->placement.pos.z << 16;

    if (lan_coop())
    {
        uint32 slot = registered_actor_slot(player)->player.port;
        registered_actor_slot(player)->motion.pos.wrap.x += (slot & 1) * (220u << 16);
        registered_actor_slot(player)->motion.pos.wrap.z += (slot >> 1) * (220u << 16);
    }
    rx = (uint32)(sint16)(uint16)spawn_desc->placement.rot.x << 16;
    y = registered_actor_slot(player)->motion.pos.wrap.y;
    registered_actor_slot(player)->motion.rot.wrap.x = rx;

    z = registered_actor_slot(player)->motion.pos.wrap.z;
    ry = (uint32)(sint16)(uint16)spawn_desc->placement.rot.y << 16;
    rx = registered_actor_slot(player)->motion.rot.wrap.x;
    registered_actor_slot(player)->motion.rot.wrap.y = ry;

    x = registered_actor_slot(player)->motion.pos.wrap.x;
    ry = registered_actor_slot(player)->motion.rot.wrap.y;
    rz = (uint32)(sint16)(uint16)spawn_desc->placement.rot.z << 16;
    registered_actor_slot(player)->motion.frame_pos.wrap.x = x;
    registered_actor_slot(player)->motion.frame_pos.wrap.y = y;
    registered_actor_slot(player)->motion.frame_pos.wrap.z = z;
    registered_actor_slot(player)->motion.frame_rot.wrap.x = rx;
    registered_actor_slot(player)->motion.frame_rot.wrap.y = ry;
    registered_actor_slot(player)->motion.rot.wrap.z = rz;
    registered_actor_slot(player)->motion.frame_rot.wrap.z = rz;
    registered_actor_slot(player)->player.sight.pitch = rx;
    registered_actor_slot(player)->player.sight.yaw = registered_actor_slot(player)->motion.rot.wrap.y;
    x = registered_actor_slot(player)->motion.rot.wrap.x;
    y = registered_actor_slot(player)->motion.angular_vel.wrap.x;
    z = registered_actor_slot(player)->player.sight.pitch;
    registered_actor_slot(player)->player.sight.pitch_error = x + y - z;
    x = registered_actor_slot(player)->motion.rot.wrap.y;
    y = registered_actor_slot(player)->motion.angular_vel.wrap.y;
    z = registered_actor_slot(player)->player.sight.yaw;
    registered_actor_slot(player)->player.sight.yaw_error = x + y - z;
    return 1;
}

uint32 level_create_player(void)
{
    uint32 object;
    FUNCTION_MARKER(0x8007BD68, "LEVEL.BIN");
    object = level_allocate_actor(3, 0x310, level_weapons[level_loadout.kinds[0]].model_id, 0x147, 0, 20, 0, 0);
    if (object)
    {
        registered_actor_slot(object)->kind = 1;
        registered_actor_slot(object)->flags = 1;
        registered_actor_slot(object)->col_mask = 0x88204650;
        registered_actor_slot(object)->identifier = (uint8)0;
        registered_actor_slot(object)->motion.speed_limit = 0x240000;
        level_bind_player_callbacks(object);
    }
    return object;
}

void level_setup_player(uint32 player)
{
    uint32 kind, lives, pad_idx, rot_x, rot_y, pitch_vel, yaw_vel, pitch_input, yaw_input, prev;
    sint32 idx;
    FUNCTION_MARKER(0x8007BE04, "LEVEL.BIN");
    uint32 slot = 0;
    while (lan_coop() && slot + 1 < online_capacity() && actors.players[slot] != player)
    {
        ++slot;
    }
    registered_actor_slot(player)->player.port = (uint8)slot;
    registered_actor_slot(player)->identifier = registered_actor_slot(player)->player.port;
    registered_actor_slot(player)->initial_health = 0x800000;
    registered_actor_slot(player)->health = 0x800000;
    level_restore_player_controls(player, 0);
    registered_actor_slot(player)->col_height = 0xF00000;
    registered_actor_slot(player)->player.standing_height = 0xF00000;
    lives = level_parameters.lives;
    pad_idx = registered_actor_slot(player)->player.port;
    registered_actor_slot(player)->player.flags = 0x400000;
    registered_actor_slot(player)->player.sight.limit_x = (uint16)0xD0;
    registered_actor_slot(player)->player.analog_mode = -1;
    registered_actor_slot(player)->player.sight.limit_y = (uint16)0x56;
    registered_actor_slot(player)->player.initial_lives = lives;
    level_configure_pad(player, pad_idx);
    registered_actor_slot(player)->player.charge_ticks = 0;
    registered_actor_slot(player)->player.throw_ticks = 0;
    registered_actor_slot(player)->player.kick = 0;
    registered_actor_slot(player)->player.kick_step = 0;
    registered_actor_slot(player)->player.trigger_held = 0;
    registered_actor_slot(player)->player.control_delay = 0;
    level_set_actor_property(player, 14, 0);
    level_set_actor_property(player, 2, 0);
    registered_actor_slot(player)->motion.camera_rot.wrap.x = 0;
    registered_actor_slot(player)->motion.camera_rot.wrap.y = 0;
    registered_actor_slot(player)->motion.camera_rot.wrap.z = 0;
    registered_actor_slot(player)->motion.grounded = 1;
    registered_actor_slot(player)->player.spawn_count = (uint16)0;
    level_init_ammo_labels();
    level_place_player_at_spawn(player);
    if (registered_actor_slot(player)->player.sight.mode < 2)
    {
        rot_x = registered_actor_slot(player)->motion.rot.wrap.x;
        pitch_vel = registered_actor_slot(player)->motion.angular_vel.wrap.x;
        pitch_input = registered_actor_slot(player)->player.sight.pitch_input;
        prev = registered_actor_slot(player)->player.sight.pitch;
        registered_actor_slot(player)->player.sight.pitch_error = rot_x + pitch_vel - (prev - (pitch_input << 2));
        rot_y = registered_actor_slot(player)->motion.rot.wrap.y;
        yaw_vel = registered_actor_slot(player)->motion.angular_vel.wrap.y;
        yaw_input = registered_actor_slot(player)->player.sight.yaw_input;
        prev = registered_actor_slot(player)->player.sight.yaw;
        registered_actor_slot(player)->player.sight.yaw_error = rot_y + yaw_vel - (prev + (yaw_input << 3));
    }
    else
    {
        rot_x = registered_actor_slot(player)->motion.rot.wrap.x;
        pitch_vel = registered_actor_slot(player)->motion.angular_vel.wrap.x;
        prev = registered_actor_slot(player)->player.sight.pitch;
        registered_actor_slot(player)->player.sight.pitch_error = rot_x + pitch_vel - prev;
        rot_y = registered_actor_slot(player)->motion.rot.wrap.y;
        yaw_vel = registered_actor_slot(player)->motion.angular_vel.wrap.y;
        prev = registered_actor_slot(player)->player.sight.yaw;
        registered_actor_slot(player)->player.sight.yaw_error = rot_y + yaw_vel - prev;
    }
    level_build_actor_matrix(player);
    idx = level_find_material(0x3C8662);
    if (idx < 1)
        registered_actor_slot(player)->player.scope_material = 0;
    else
        registered_actor_slot(player)->player.scope_material = level_material_at(idx);
    registered_actor_slot(player)->saved_draw = registered_actor_slot(player)->draw;
    registered_actor_slot(player)->player.proj = 400;
    registered_actor_slot(player)->player.proj_step = 1;
    kind = level_weapon_aim_mode(player);
    registered_actor_slot(player)->player.sight.mode = kind;
    registered_actor_slot(player)->player.sight.x = (uint16)(kind == 5 ? 0x10E : 0x100);
    registered_actor_slot(player)->player.sight.y = (uint16)(kind == 5 ? 0x73 : 0x83);
    registered_actor_slot(player)->player.sight.offset_x = (uint16)0;
    registered_actor_slot(player)->player.sight.offset_y = (uint16)0;
    registered_actor_slot(player)->player.sight.prev_mode = kind;
}
