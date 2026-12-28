#include "level2p_pickups.h"

#include <string.h>

#include "actors.h"
#include "callbacks.h"
#include "diagnostics.h"
#include "game_main.h"
#include "hud.h"
#include "level2p_actors.h"
#include "level2p_collision.h"
#include "level2p_contacts.h"
#include "level2p_controls.h"
#include "level2p_hud.h"
#include "level2p_match.h"
#include "level2p_music.h"
#include "level2p_parts.h"
#include "level2p_scene.h"
#include "level2p_terrain.h"
#include "level2p_weapons.h"
#include "models.h"
#include "shell_progress.h"

static uint32 multiplayer_grant_effect(uint32 unused_target, const PICKUP_STATE *pickup, uint32 mode);
static void multiplayer_refresh_effect_labels(uint32 owner);
static void multiplayer_clear_effect(uint32 owner, uint32 kind);
static uint32 multiplayer_collect_health(uint32 pickup, uint32 target);
static uint32 multiplayer_collect_ammo(uint32 pickup, uint32 target);
static uint32 multiplayer_collect_dropped_ammo(uint32 pickup, uint32 target);
static void multiplayer_initialize_health_pickup(uint32 geometry, PICKUP_STATE *pickup_state);
static void multiplayer_initialize_ammo_pickup(uint32 geometry, PICKUP_STATE *pickup_state);
static void multiplayer_set_pickup_ammo(uint32 geometry, PICKUP_STATE *pickup_state);
static uint32 multiplayer_pickup_construct(SCENE_PLACEMENT *geometry, uint32 pickup_id, uint32 model_id);
static uint32 multiplayer_create_pickup(SCENE_PLACEMENT *geometry, uint32 pickup_id, uint32 model_id);
static void multiplayer_update_pickup(uint32 owner);
static void multiplayer_wait_for_pickup_floor(uint32 owner);

const MULTIPLAYER_PICKUP multiplayer_pickups[43] = {
    {0x6B5DBA36, 0x1EF3852E, 40, 1,  5,  0,  multiplayer_initialize_health_pickup,           multiplayer_collect_health,           "HEALTH",              31,         0x008080FF},
    {0x301A1D7A, 0x87D4FC7F, 40, 1,  6,  0,  multiplayer_initialize_health_pickup,           multiplayer_collect_health,           "HEALTH",              30,         0x008080FF},
    {0x0F317F32, 0x647E729C, 40, 1,  7,  0,  multiplayer_initialize_health_pickup,           multiplayer_collect_health,           "HEALTH",              30,         0x008080FF},
    {0xFE131C02, 0xD2242491, 40, 2,  0,  28, multiplayer_initialize_ammo_pickup,             multiplayer_collect_ammo,             "PISTOL AMMO",         32,         0x00808080},
    {0x9C57B5EF, 0x1F2FC14D, 40, 2,  1,  64, multiplayer_initialize_ammo_pickup,             multiplayer_collect_ammo,             "SMG AMMO",            32,         0x00808080},
    {0xE472C719, 0xBC3FE9CC, 40, 2,  2,  2,  multiplayer_initialize_ammo_pickup,             multiplayer_collect_ammo,             "BAZOOKA AMMO",        32,         0x00808080},
    {0xE36F0A61, 0xBB2224B4, 40, 2,  3,  3,  multiplayer_initialize_ammo_pickup,             multiplayer_collect_ammo,             "GRENADE AMMO",        32,         0x00808080},
    {0x6721BA31, 0x3F6C94E4, 40, 2,  4,  16, multiplayer_initialize_ammo_pickup,             multiplayer_collect_ammo,             "SHOTGUN AMMO",        32,         0x00808080},
    {0xC874D4F0, 0x4ED8A3AE, 40, 2,  5,  15, multiplayer_initialize_ammo_pickup,             multiplayer_collect_ammo,             "RIFLE AMMO",          32,         0x00808080},
    {0x26AE5624, 0x18B9CDF6, 40, 2,  6,  60, multiplayer_initialize_ammo_pickup,             multiplayer_collect_ammo,             "THOMPSON AMMO",       32,         0x00808080},
    {0x91A57BAD, 0xFFFFFFFF, 40, 2,  7,  1,  multiplayer_initialize_ammo_pickup,             multiplayer_collect_ammo,             "SALUTE AMMO",         32,         0x00808080},
    {0x1979B7FB, 0x3C1B73C6, 40, 2,  8,  28, multiplayer_initialize_ammo_pickup,             multiplayer_collect_ammo,             "COLT45 AMMO",         32,         0x00808080},
    {0xB0D383A1, 0x0B0B1B0B, 40, 2,  9,  28, multiplayer_initialize_ammo_pickup,             multiplayer_collect_ammo,             "SILENCER AMMO",       32,         0x00808080},
    {0x5614125B, 0x582CBFCB, 40, 2,  10, 3,  multiplayer_initialize_ammo_pickup,             multiplayer_collect_ammo,             "GERMAN GRENADE AMMO", 32,         0x00808080},
    {0x40DBD74F, 0x5B24050A, 40, 2,  11, 60, multiplayer_initialize_ammo_pickup,             multiplayer_collect_ammo,             "BAR AMMO",            32,         0x00808080},
    {0x6521DA6D, 0x6EB4A258, 40, 2,  12, 16, multiplayer_initialize_ammo_pickup,             multiplayer_collect_ammo,             "GARAND AMMO",         32,         0x00808080},
    {0x4EFA45A0, 0x69960D1C, 48, 0,  0,  0,  multiplayer_initialize_dropped_ammo_pickup,     multiplayer_collect_dropped_ammo,     "PLAYER AMMO",         32,         0x00808080},
    {0xE4F2812F, 0x69960D1C, 40, 3,  2,  0,  multiplayer_initialize_fire_rate_pickup,        multiplayer_collect_fire_rate,        "4X FIRE RATE",        41,         0x0000BEFF},
    {0x0BD11E86, 0x69960D1C, 40, 4,  0,  0,  multiplayer_initialize_achilles_pickup,         multiplayer_collect_achilles,         "ACHILLES MODE",       42,         0x00FFFF00},
    {0xD7D56DF3, 0x69960D1C, 40, 5,  0,  0,  multiplayer_initialize_reflecting_shots_pickup, multiplayer_collect_reflecting_shots, "REFLECTING SHOTS",    43,         0x0078F0FF},
    {0x82292D75, 0x69960D1C, 40, 6,  2,  0,  multiplayer_initialize_quad_damage_pickup,      multiplayer_collect_quad_damage,      "4X DAMAGE",           44,         0x000000FF},
    {0x7995EE22, 0x69960D1C, 40, 7,  1,  0,  multiplayer_initialize_half_damage_pickup,      multiplayer_collect_half_damage,      "HALF DAMAGE",         45,         0x0000DC00},
    {0x30C394AB, 0x69960D1C, 40, 8,  10, 0,  multiplayer_initialize_air_walking_pickup,      multiplayer_collect_air_walking,      "AIR WALKING",         46,         0x00FFFFBE},
    {0x5EDAF160, 0x69960D1C, 36, 9,  0,  0,  multiplayer_initialize_swap_ammo_pickup,        multiplayer_collect_swap_ammo,        "SWAP AMMO",           47,         0x00300060},
    {0xB669339C, 0x69960D1C, 40, 10, 0,  0,  multiplayer_initialize_frozen_pickup,           multiplayer_collect_frozen,           "FROZEN",              48,         0x00FF8000},
    {0x03929C69, 0x69960D1C, 40, 11, 2,  0,  multiplayer_initialize_slow_pickup,             multiplayer_collect_slow,             "SLOW",                49,         0x00006480},
    {0x98CD33D8, 0x69960D1C, 40, 12, 0,  0,  multiplayer_initialize_reverse_controls_pickup, multiplayer_collect_reverse_controls, "REVERSE CONTROLS",    50,         0x00606020},
    {0x839771D3, 0x69960D1C, 40, 13, 0,  0,  multiplayer_initialize_random_controls_pickup,  multiplayer_collect_random_controls,  "RANDOM CONTROLS",     51,         0x00404015},
    {0x745C9F92, 0x69960D1C, 40, 14, 0,  0,  multiplayer_initialize_force_pickup,            multiplayer_collect_force,            "FORCE",               52,         0x00404040},
    {0xC56C576D, 0x69960D1C, 40, 15, 0,  0,  multiplayer_initialize_blink_pickup,            multiplayer_collect_blink,            "BLINK",               53,         0x00F0BEE6},
    {0xC591EDBC, 0x69960D1C, 36, 16, 0,  28, multiplayer_set_pickup_ammo,                    NULL,                                 "",                    4294967295, 0x00FFFFFF},
    {0xA55A5C56, 0x69960D1C, 36, 16, 1,  32, multiplayer_set_pickup_ammo,                    NULL,                                 "",                    4294967295, 0x00FFFFFF},
    {0xC890DB63, 0x69960D1C, 36, 16, 2,  0,  multiplayer_set_pickup_ammo,                    NULL,                                 "",                    4294967295, 0x00FFFFFF},
    {0xCF8D161B, 0x69960D1C, 36, 16, 3,  1,  multiplayer_set_pickup_ammo,                    NULL,                                 "",                    4294967295, 0x00FFFFFF},
    {0x4BC3A64B, 0x69960D1C, 36, 16, 4,  8,  multiplayer_set_pickup_ammo,                    NULL,                                 "",                    4294967295, 0x00FFFFFF},
    {0x62BCCBAC, 0x69960D1C, 36, 16, 5,  15, multiplayer_set_pickup_ammo,                    NULL,                                 "",                    4294967295, 0x00FFFFFF},
    {0x1C54290D, 0x69960D1C, 36, 16, 6,  40, multiplayer_set_pickup_ammo,                    NULL,                                 "",                    4294967295, 0x00FFFFFF},
    {0xAA278A13, 0x69960D1C, 36, 16, 7,  0,  multiplayer_set_pickup_ammo,                    NULL,                                 "",                    4294967295, 0x00FFFFFF},
    {0x22FB4645, 0x69960D1C, 36, 16, 8,  28, multiplayer_set_pickup_ammo,                    NULL,                                 "",                    4294967295, 0x00FFFFFF},
    {0x728080CF, 0x69960D1C, 36, 16, 9,  28, multiplayer_set_pickup_ammo,                    NULL,                                 "",                    4294967295, 0x00FFFFFF},
    {0xD2E8DBE7, 0x69960D1C, 36, 16, 10, 1,  multiplayer_set_pickup_ammo,                    NULL,                                 "",                    4294967295, 0x00FFFFFF},
    {0x79D63EF6, 0x69960D1C, 36, 16, 11, 40, multiplayer_set_pickup_ammo,                    NULL,                                 "",                    4294967295, 0x00FFFFFF},
    {0x5EA32BD3, 0x69960D1C, 36, 16, 12, 8,  multiplayer_set_pickup_ammo,                    NULL,                                 "",                    4294967295, 0x00FFFFFF},
};

void multiplayer_pause_effects(uint32 owner)
{
    uint32 counter;
    PEER_EFFECT *effect;
    uint32 changed;
    sint32 count;

    FUNCTION_MARKER(0x80082270, "LEVEL2P.BIN");
    counter = 0;
    changed = 0;
    count = registered_actor_slot(owner)->player.effect_count;
    if (count > 0)
    {
        do
        {
            effect = &registered_actor_slot(owner)->player.effects[((sint16)counter)];
            if (effect->timer > 0)
            {
                effect->timer = (sint16)(0u - (uint16)effect->timer);
                changed = 1;
            }
            counter += 1;
            count = registered_actor_slot(owner)->player.effect_count;
        } while ((sint16)counter < count);
    }
    if (changed != 0)
        multiplayer_refresh_effect_labels(owner);
}

uint32 multiplayer_collect_fire_rate(uint32 pickup, uint32 target)
{
    PICKUP_STATE *pickup_state;
    uint32 recipient;
    FUNCTION_MARKER(0x80080B00, "LEVEL2P.BIN");
    if (!multiplayer_can_collect_pickup(pickup, target))
        return 0;
    pickup_state = &registered_actor_slot(pickup)->pickup;
    recipient = multiplayer_grant_effect(target, pickup_state, 3);
    if (!recipient)
    {
        multiplayer_show_waiting_message(pickup, target);
        return 0;
    }
    multiplayer_announce_pickup(pickup, recipient, pickup_state, 1);
    multiplayer_consume_pickup(pickup, pickup_state);
    return 1;
}

uint32 multiplayer_collect_achilles(uint32 pickup, uint32 target)
{
    PICKUP_STATE *pickup_state;
    uint32 recipient;
    FUNCTION_MARKER(0x80080B98, "LEVEL2P.BIN");
    if (!multiplayer_can_collect_pickup(pickup, target))
        return 0;
    pickup_state = &registered_actor_slot(pickup)->pickup;
    recipient = multiplayer_grant_effect(target, pickup_state, 4);
    if (!recipient)
    {
        multiplayer_show_waiting_message(pickup, target);
        return 0;
    }
    multiplayer_announce_pickup(pickup, recipient, pickup_state, 1);
    multiplayer_consume_pickup(pickup, pickup_state);
    return 1;
}

uint32 multiplayer_collect_reflecting_shots(uint32 pickup, uint32 target)
{
    PICKUP_STATE *pickup_state;
    uint32 recipient;
    FUNCTION_MARKER(0x80080C30, "LEVEL2P.BIN");
    if (!multiplayer_can_collect_pickup(pickup, target))
        return 0;
    pickup_state = &registered_actor_slot(pickup)->pickup;
    recipient = multiplayer_grant_effect(target, pickup_state, 5);
    if (!recipient)
    {
        multiplayer_show_waiting_message(pickup, target);
        return 0;
    }
    multiplayer_announce_pickup(pickup, recipient, pickup_state, 1);
    multiplayer_consume_pickup(pickup, pickup_state);
    return 1;
}

static void multiplayer_pickup_swap_larger_half(uint16 *left, uint16 *right)
{
    sint32 signed_left, signed_right;
    uint32 bits_left, bits_right;
    signed_left = (sint16)*left;
    signed_right = (sint16)*right;
    bits_left = *left;
    bits_right = *right;
    if (signed_left < signed_right)
    {
        *left = (uint16)bits_right;
        *right = (uint16)bits_left;
    }
}

uint32 multiplayer_collect_quad_damage(uint32 pickup, uint32 target)
{
    PICKUP_STATE *pickup_state;
    uint32 recipient;
    FUNCTION_MARKER(0x80080CC8, "LEVEL2P.BIN");
    if (!multiplayer_can_collect_pickup(pickup, target))
        return 0;
    pickup_state = &registered_actor_slot(pickup)->pickup;
    recipient = multiplayer_grant_effect(target, pickup_state, 6);
    if (!recipient)
    {
        multiplayer_show_waiting_message(pickup, target);
        return 0;
    }
    multiplayer_announce_pickup(pickup, recipient, pickup_state, 1);
    multiplayer_consume_pickup(pickup, pickup_state);
    return 1;
}

uint32 multiplayer_collect_half_damage(uint32 pickup, uint32 target)
{
    PICKUP_STATE *pickup_state;
    uint32 recipient;
    FUNCTION_MARKER(0x80080D60, "LEVEL2P.BIN");
    if (!multiplayer_can_collect_pickup(pickup, target))
        return 0;
    pickup_state = &registered_actor_slot(pickup)->pickup;
    recipient = multiplayer_grant_effect(target, pickup_state, 7);
    if (!recipient)
    {
        multiplayer_show_waiting_message(pickup, target);
        return 0;
    }
    multiplayer_announce_pickup(pickup, recipient, pickup_state, 1);
    multiplayer_consume_pickup(pickup, pickup_state);
    return 1;
}

uint32 multiplayer_collect_air_walking(uint32 pickup, uint32 target)
{
    PICKUP_STATE *pickup_state;
    uint32 recipient;
    FUNCTION_MARKER(0x80080DF8, "LEVEL2P.BIN");
    if (!multiplayer_can_collect_pickup(pickup, target))
        return 0;
    pickup_state = &registered_actor_slot(pickup)->pickup;
    recipient = multiplayer_grant_effect(target, pickup_state, 8);
    if (!recipient)
    {
        multiplayer_show_waiting_message(pickup, target);
        return 0;
    }
    multiplayer_announce_pickup(pickup, recipient, pickup_state, 1);
    multiplayer_consume_pickup(pickup, pickup_state);
    return 1;
}

uint32 multiplayer_collect_swap_ammo(uint32 pickup, uint32 target)
{
    PICKUP_STATE *pickup_state;
    uint32 cheats, recipient_flags, recipient, other, idx, slot;
    PLAYER_INVENTORY *recipient_inventory, *other_inventory;
    sint32 count, reserve;
    FUNCTION_MARKER(0x80080E90, "LEVEL2P.BIN");
    if (!multiplayer_can_collect_pickup(pickup, target))
        return 0;
    cheats = player_progress.active_cheats;
    pickup_state = &registered_actor_slot(pickup)->pickup;
    recipient = target;
    if (cheats & 1)
    {
        recipient = resolve_actor_handle(pickup_state->target_handle);
    }
    recipient_flags = registered_actor_slot(recipient)->flags;
    if (recipient_flags & 0x20100000)
    {
        multiplayer_show_waiting_message(pickup, target);
        return 0;
    }
    other = actors.players[0];
    if (recipient == other)
        other = actors.players[1];
    recipient_inventory = &registered_actor_slot(recipient)->inventory;
    count = level_loadout.count;
    other_inventory = &registered_actor_slot(other)->inventory;
    for (idx = 0; (sint32)idx < count; ++idx)
    {
        multiplayer_pickup_swap_larger_half(&recipient_inventory->loaded[idx], &other_inventory->loaded[idx]);
        multiplayer_pickup_swap_larger_half(&recipient_inventory->reserve[idx], &other_inventory->reserve[idx]);
    }
    slot = (sint8)recipient_inventory->selection.active.slot;
    reserve = (sint16)*weapon_reserve(recipient_inventory, (sint32)slot);
    if (reserve == -1)
        multiplayer_begin_weapon_change(target, recipient);
    else
        multiplayer_update_ammo_text(target);
    slot = (sint8)other_inventory->selection.active.slot;
    reserve = (sint16)*weapon_reserve(other_inventory, (sint32)slot);
    if (reserve == -1)
        multiplayer_begin_weapon_change(other, other);
    else
        multiplayer_update_ammo_text(other);
    multiplayer_announce_pickup(pickup, recipient, pickup_state, 0);
    multiplayer_consume_pickup(pickup, pickup_state);
    return 1;
}

uint32 multiplayer_collect_frozen(uint32 pickup, uint32 target)
{
    PICKUP_STATE *pickup_state;
    uint32 recipient;
    FUNCTION_MARKER(0x8008109C, "LEVEL2P.BIN");
    if (!multiplayer_can_collect_pickup(pickup, target))
        return 0;
    pickup_state = &registered_actor_slot(pickup)->pickup;
    recipient = multiplayer_grant_effect(target, pickup_state, 10);
    if (!recipient)
    {
        multiplayer_show_waiting_message(pickup, target);
        return 0;
    }
    multiplayer_announce_pickup(pickup, recipient, pickup_state, 1);
    multiplayer_consume_pickup(pickup, pickup_state);
    return 1;
}

uint32 multiplayer_collect_slow(uint32 pickup, uint32 target)
{
    PICKUP_STATE *pickup_state;
    uint32 recipient;
    FUNCTION_MARKER(0x80081134, "LEVEL2P.BIN");
    if (!multiplayer_can_collect_pickup(pickup, target))
        return 0;
    pickup_state = &registered_actor_slot(pickup)->pickup;
    recipient = multiplayer_grant_effect(target, pickup_state, 11);
    if (!recipient)
    {
        multiplayer_show_waiting_message(pickup, target);
        return 0;
    }
    multiplayer_announce_pickup(pickup, recipient, pickup_state, 1);
    multiplayer_consume_pickup(pickup, pickup_state);
    return 1;
}

uint32 multiplayer_collect_reverse_controls(uint32 pickup, uint32 target)
{
    PICKUP_STATE *pickup_state;
    uint32 recipient;
    FUNCTION_MARKER(0x800811CC, "LEVEL2P.BIN");
    if (!multiplayer_can_collect_pickup(pickup, target))
        return 0;
    pickup_state = &registered_actor_slot(pickup)->pickup;
    recipient = multiplayer_grant_effect(target, pickup_state, 12);
    if (!recipient)
    {
        multiplayer_show_waiting_message(pickup, target);
        return 0;
    }
    multiplayer_announce_pickup(pickup, recipient, pickup_state, 1);
    multiplayer_consume_pickup(pickup, pickup_state);
    return 1;
}

uint32 multiplayer_collect_random_controls(uint32 pickup, uint32 target)
{
    PICKUP_STATE *pickup_state;
    uint32 recipient;
    FUNCTION_MARKER(0x80081264, "LEVEL2P.BIN");
    if (!multiplayer_can_collect_pickup(pickup, target))
        return 0;
    pickup_state = &registered_actor_slot(pickup)->pickup;
    recipient = multiplayer_grant_effect(target, pickup_state, 13);
    if (!recipient)
    {
        multiplayer_show_waiting_message(pickup, target);
        return 0;
    }
    multiplayer_announce_pickup(pickup, recipient, pickup_state, 1);
    multiplayer_consume_pickup(pickup, pickup_state);
    return 1;
}

uint32 multiplayer_collect_force(uint32 pickup, uint32 target)
{
    PICKUP_STATE *pickup_state;
    uint32 recipient;
    FUNCTION_MARKER(0x800812FC, "LEVEL2P.BIN");
    if (!multiplayer_can_collect_pickup(pickup, target))
        return 0;
    pickup_state = &registered_actor_slot(pickup)->pickup;
    recipient = multiplayer_grant_effect(target, pickup_state, 14);
    if (!recipient)
    {
        multiplayer_show_waiting_message(pickup, target);
        return 0;
    }
    multiplayer_announce_pickup(pickup, recipient, pickup_state, 1);
    multiplayer_consume_pickup(pickup, pickup_state);
    return 1;
}

uint32 multiplayer_collect_blink(uint32 pickup, uint32 target)
{
    PICKUP_STATE *pickup_state;
    uint32 recipient;
    FUNCTION_MARKER(0x80081394, "LEVEL2P.BIN");
    if (!multiplayer_can_collect_pickup(pickup, target))
        return 0;
    pickup_state = &registered_actor_slot(pickup)->pickup;
    recipient = multiplayer_grant_effect(target, pickup_state, 15);
    if (!recipient)
    {
        multiplayer_show_waiting_message(pickup, target);
        return 0;
    }
    multiplayer_announce_pickup(pickup, recipient, pickup_state, 1);
    multiplayer_consume_pickup(pickup, pickup_state);
    return 1;
}

static void multiplayer_apply_timed_effect(PLAYER_STATE *player, const PICKUP_STATE *pickup, uint32 idx, uint32 flag, sint16 *variant_out, const char *label)
{
    if (flag)
        player->effect_flags |= flag;
    player->effects[idx].timer = (sint16)pickup->amount;
    if (variant_out)
        *variant_out = (sint16)pickup->variant;
    memcpy(player_hud(player->port)->effects[idx], label, 4);
}

static uint32 multiplayer_grant_effect(uint32 unused_target, const PICKUP_STATE *pickup, uint32 mode)
{
    PLAYER_STATE *player;
    uint32 owner, target_handle, targets_player1, duration, idx = 0, port, layout, inverted, raw_count, other, flags, timer;
    sint32 count;
    FUNCTION_MARKER(0x80081C10, "LEVEL2P.BIN");

    switch (mode)
    {
        case 7:
        case 10:
        case 11:
        case 12:
        case 13:
        case 14:
            target_handle = pickup->target_handle;
            targets_player1 = actors.players[0] == (actor_handle_expired(target_handle) ? 0 : resolve_actor_handle(target_handle));
            owner = targets_player1 ? actors.players[1] : actors.players[0];
            break;
        default:
            owner = resolve_actor_handle(pickup->target_handle);
            break;
    }
    player = &registered_actor_slot(owner)->player;
    count = player->effect_count;
    for (; (sint32)idx < count; ++idx)
    {
        if (player->effects[idx].kind == mode)
            break;
    }
    /* the cached signed16 count bounds the nonnegative search index */
    if (idx >= 4)
        return 0;
    player->effects[idx].kind = mode;
    switch (mode)
    {
        case 3:
            multiplayer_apply_timed_effect(player, pickup, idx, 8, &player->fire_shift, "FIR");
            break;
        case 4:
            multiplayer_apply_timed_effect(player, pickup, idx, 0x10, NULL, "ACH");
            break;
        case 5:
            multiplayer_apply_timed_effect(player, pickup, idx, 0x20, NULL, "RFL");
            break;
        case 6:
            multiplayer_apply_timed_effect(player, pickup, idx, 0x40, &player->damage_shift, "DMX");
            break;
        case 7:
            multiplayer_apply_timed_effect(player, pickup, idx, 0x80, &player->reduction_shift, "DMD");
            break;
        case 8:
            multiplayer_apply_timed_effect(player, pickup, idx, 0x100, &player->air_parameter, "AIR");
            break;
        case 10:
            multiplayer_apply_timed_effect(player, pickup, idx, 0x400, NULL, "FRZ");
            break;
        case 11:
            multiplayer_apply_timed_effect(player, pickup, idx, 0x800, &player->slow_shift, "SLW");
            break;
        case 12:
        case 13:
            port = player->port;
            layout = player->layout;
            inverted = player->inverted;
            multiplayer_modify_control_layout(port, layout, inverted, mode == 12 ? 1 : 2);
            multiplayer_apply_timed_effect(player, pickup, idx, 0, NULL, mode == 12 ? "REV" : "RND");
            break;
        case 14:
            duration = (uint16)pickup->amount;
            player->effects[idx].timer = (sint16)duration;
            player->effect_flags |= 0x4000;
            multiplayer_set_motion_impulse((random_next() & 3) + 2);
            memcpy(player_hud(player->port)->effects[idx], "FRC", 4);
            break;
        case 15:
            multiplayer_apply_timed_effect(player, pickup, idx, 0x8000, NULL, "BLK");
            break;
    }
    raw_count = (uint16)player->effect_count;
    if ((sint32)idx == player->effect_count)
        player->effect_count = (sint16)(raw_count + 1);
    other = actors.players[0];
    if (owner == other)
        other = actors.players[1];
    flags = registered_actor_slot(owner)->flags;
    if (flags & 0x20100000 || registered_actor_slot(other)->flags & 0x20100000)
    {
        timer = (uint16)player->effects[idx].timer;
        player->effects[idx].timer = (sint16)(0 - timer);
    }
    multiplayer_refresh_effect_labels(owner);
    return owner;
}

static void multiplayer_pickup_duration_type(PICKUP_STATE *pickup)
{
    uint32 idx = pickup->idx;
    if (idx >= 43)
        runtime_error("Invalid multiplayer pickup", idx);
    pickup->amount = 1200;
    pickup->variant = multiplayer_pickups[idx].variant;
}

void multiplayer_initialize_dropped_ammo_pickup(uint32 geometry, PICKUP_STATE *state)
{
    FUNCTION_MARKER(0x80081514, "LEVEL2P.BIN");
}

void multiplayer_initialize_fire_rate_pickup(uint32 geometry, PICKUP_STATE *pickup_state)
{
    FUNCTION_MARKER(0x8008151C, "LEVEL2P.BIN");

    multiplayer_pickup_duration_type(pickup_state);
}

void multiplayer_initialize_achilles_pickup(uint32 geometry, PICKUP_STATE *pickup_state)
{
    FUNCTION_MARKER(0x80081554, "LEVEL2P.BIN");

    pickup_state->amount = 1200;
}

void multiplayer_initialize_reflecting_shots_pickup(uint32 geometry, PICKUP_STATE *pickup_state)
{
    FUNCTION_MARKER(0x80081560, "LEVEL2P.BIN");

    pickup_state->amount = 1800;
}

void multiplayer_initialize_quad_damage_pickup(uint32 geometry, PICKUP_STATE *pickup_state)
{
    FUNCTION_MARKER(0x8008156C, "LEVEL2P.BIN");

    multiplayer_pickup_duration_type(pickup_state);
}

void multiplayer_initialize_half_damage_pickup(uint32 geometry, PICKUP_STATE *pickup_state)
{
    FUNCTION_MARKER(0x800815A4, "LEVEL2P.BIN");

    multiplayer_pickup_duration_type(pickup_state);
}

void multiplayer_initialize_air_walking_pickup(uint32 geometry, PICKUP_STATE *pickup_state)
{
    FUNCTION_MARKER(0x800815DC, "LEVEL2P.BIN");

    multiplayer_pickup_duration_type(pickup_state);
}

void multiplayer_initialize_swap_ammo_pickup(uint32 geometry, PICKUP_STATE *pickup_state)
{
    FUNCTION_MARKER(0x80081614, "LEVEL2P.BIN");
}

void multiplayer_initialize_frozen_pickup(uint32 geometry, PICKUP_STATE *pickup_state)
{
    FUNCTION_MARKER(0x8008161C, "LEVEL2P.BIN");

    pickup_state->amount = 600;
}

void multiplayer_initialize_slow_pickup(uint32 geometry, PICKUP_STATE *pickup_state)
{
    FUNCTION_MARKER(0x80081628, "LEVEL2P.BIN");

    multiplayer_pickup_duration_type(pickup_state);
}

void multiplayer_initialize_reverse_controls_pickup(uint32 geometry, PICKUP_STATE *pickup_state)
{
    FUNCTION_MARKER(0x80081660, "LEVEL2P.BIN");

    pickup_state->amount = 600;
}

void multiplayer_initialize_random_controls_pickup(uint32 geometry, PICKUP_STATE *pickup_state)
{
    FUNCTION_MARKER(0x8008166C, "LEVEL2P.BIN");

    pickup_state->amount = 600;
}

void multiplayer_initialize_force_pickup(uint32 geometry, PICKUP_STATE *pickup_state)
{
    FUNCTION_MARKER(0x80081678, "LEVEL2P.BIN");

    multiplayer_pickup_duration_type(pickup_state);
}

void multiplayer_initialize_blink_pickup(uint32 geometry, PICKUP_STATE *pickup_state)
{
    FUNCTION_MARKER(0x800816B0, "LEVEL2P.BIN");

    pickup_state->amount = 1800;
}

static void multiplayer_refresh_effect_labels(uint32 owner)
{
    PEER_EFFECT *effect;
    uint32 port, tag, idx = 0, count, timer, raw_timer, color, x = 80, y = 18, mask;
    FUNCTION_MARKER(0x80081A70, "LEVEL2P.BIN");
    port = registered_actor_slot(owner)->player.port;
    tag = port + 6 & 0xFF;
    multiplayer_remove_text_id(tag);
    count = registered_actor_slot(owner)->player.effect_count;
    while (((sint16)idx) < (sint32)count)
    {
        if (idx >= 4)
            runtime_error("Invalid effect slot", idx);
        effect = &registered_actor_slot(owner)->player.effects[idx];
        timer = effect->timer;
        raw_timer = (uint16)effect->timer;
        port = registered_actor_slot(owner)->player.port;
        /* Unsigned shift retains the original bit31 player mask */
        mask = 1u << (port & 31);
        if ((sint32)timer < 0 || (sint32)timer > 200)
        {
            color = (sint32)timer < 0 ? 32 : 200;
            multiplayer_add_text(player_hud(port)->effects[idx], x, y, color, color, color, 0, 0xFFFFFFFF, tag, mask, 0);
        }
        else
        {
            color = raw_timer & 0xFF;
            multiplayer_add_fading_text(player_hud(port)->effects[idx], x, y, color, color, color, 1, timer, tag, mask, 0, 0, 1, 1, 1, 0);
        }
        x += 10;
        idx += 1;
        count = registered_actor_slot(owner)->player.effect_count;
        y += 10;
    }
}

void multiplayer_resume_effects(uint32 owner)
{
    PEER_EFFECT *effect;
    uint32 idx = 0, count, raw_timer, changed = 0;
    FUNCTION_MARKER(0x80082300, "LEVEL2P.BIN");
    count = registered_actor_slot(owner)->player.effect_count;
    while (((sint16)idx) < (sint32)count)
    {
        effect = &registered_actor_slot(owner)->player.effects[idx];
        raw_timer = (uint16)effect->timer;
        if ((sint32)((uint32)(sint32)effect->timer) < 0)
        {
            effect->timer = (sint16)(0 - raw_timer);
            changed = 1;
        }
        idx += 1;
        count = registered_actor_slot(owner)->player.effect_count;
    }
    if (changed)
        multiplayer_refresh_effect_labels(owner);
}

void multiplayer_tick_effects(uint32 owner, uint32 force)
{
    PEER_EFFECT *effect;
    uint32 idx = 0, count, timer, raw_timer, changed = 0;
    PLAYER_HUD *hud;
    FUNCTION_MARKER(0x80082394, "LEVEL2P.BIN");
    count = registered_actor_slot(owner)->player.effect_count;
    while (((sint16)idx) < (sint32)count)
    {
        effect = &registered_actor_slot(owner)->player.effects[idx];
        timer = effect->timer;
        raw_timer = (uint16)effect->timer;
        if ((sint32)timer >= 0)
        {
            timer = raw_timer - 1;
            effect->timer = (sint16)timer;
            if (force || !(timer & 0xFFFF))
            {
                changed = 1;
                multiplayer_clear_effect(owner, effect->kind);
                count = (uint16)registered_actor_slot(owner)->player.effect_count - 1;
                if (idx >= 4 || count >= 4)
                    runtime_error("Invalid effect move", count);
                registered_actor_slot(owner)->player.effect_count = (sint16)count;
                *effect = registered_actor_slot(owner)->player.effects[count];
                hud = player_hud(registered_actor_slot(owner)->player.port);
                if (idx != count)
                    memcpy(hud->effects[idx], hud->effects[count], 4);
                idx -= 1;
            }
            else if ((sint16)timer == 200)
                multiplayer_refresh_effect_labels(owner);
        }
        idx += 1;
        count = registered_actor_slot(owner)->player.effect_count;
    }
    if (changed)
        multiplayer_refresh_effect_labels(owner);
}

static void multiplayer_clear_effect(uint32 owner, uint32 kind)
{
    uint32 mask, flags, player, layout, inverted, port;
    FUNCTION_MARKER(0x80082138, "LEVEL2P.BIN");
    switch (kind)
    {
        case 3:
            mask = 0xFFFFFFF7;
            break;
        case 4:
            mask = 0xFFFFFFEF;
            break;
        case 5:
            mask = 0xFFFFFFDF;
            break;
        case 6:
            mask = 0xFFFFFFBF;
            break;
        case 7:
            mask = 0xFFFFFF7F;
            break;
        case 8:
            mask = 0xFFFFFEFF;
            break;
        case 10:
            mask = 0xFFFFFBFF;
            break;
        case 11:
            mask = 0xFFFFF7FF;
            break;
        case 12:
        case 13:
            port = registered_actor_slot(owner)->player.port;
            layout = registered_actor_slot(owner)->player.layout;
            inverted = registered_actor_slot(owner)->player.inverted;
            multiplayer_modify_control_layout(port, layout, inverted, 0);
            return;
        case 14:
            flags = registered_actor_slot(owner)->player.effect_flags;
            player = actors.players[0];
            registered_actor_slot(owner)->player.effect_flags = flags & 0xFFFFBFFF;
            if (owner == player)
                player = actors.players[1];
            /* TODO: Original other-player pointer is unchecked */
            flags = registered_actor_slot(player)->player.effect_flags;
            if (!(flags & 0x4000))
                multiplayer_set_motion_impulse(0);
            return;
        case 15:
            mask = 0xFFFF7FFF;
            break;
        default:
            return;
    }
    flags = registered_actor_slot(owner)->player.effect_flags;
    registered_actor_slot(owner)->player.effect_flags = flags & mask;
}

void multiplayer_show_waiting_message(uint32 unused_owner, uint32 target)
{
    uint32 channel, mask;
    FUNCTION_MARKER(0x80080614, "LEVEL2P.BIN");

    multiplayer_remove_text_id(5);
    channel = registered_actor_slot(target)->player.port;
    mask = (uint32)1 << (channel & 31);
    multiplayer_add_fading_text("WAITING FOR OPPONENT", 140, 18, 127, 127, 255, 1, 30, 5, mask, 0, 0, 4, 4, 8, 0);
}

void multiplayer_announce_pickup(uint32 unused_owner, uint32 target, const PICKUP_STATE *pickup, uint32 offset_mode)
{
    uint32 label, channel, mask;
    static const char *const labels[43] = {"HEALTH", "HEALTH", "HEALTH", "PISTOL AMMO", "SMG AMMO", "BAZOOKA AMMO", "GRENADE AMMO", "SHOTGUN AMMO", "RIFLE AMMO", "THOMPSON AMMO", "SALUTE AMMO", "COLT45 AMMO", "SILENCER AMMO", "GERMAN GRENADE AMMO", "BAR AMMO", "GARAND AMMO", "PLAYER AMMO", "4X FIRE RATE", "ACHILLES MODE", "REFLECTING SHOTS", "4X DAMAGE", "HALF DAMAGE", "AIR WALKING", "SWAP AMMO", "FROZEN", "SLOW", "REVERSE CONTROLS", "RANDOM CONTROLS", "FORCE", "BLINK", "", "", "", "", "", "", "", "", "", "", "", "", ""};
    sint32 offset = 0;
    FUNCTION_MARKER(0x800806A8, "LEVEL2P.BIN");

    multiplayer_remove_text_id(5);
    if (offset_mode)
        offset = (registered_actor_slot(target)->player.effect_count - 1) * 10;
    channel = registered_actor_slot(target)->player.port;
    mask = (uint32)1 << (channel & 31);
    label = pickup->idx;
    if (label >= 43)
        runtime_error("Invalid pickup label", label);
    multiplayer_add_fading_text(labels[label], (uint32)(offset + 140), (uint32)(offset + 18), 127, 127, 255, 1, 150, 5, mask, 0, 0, 1, 1, 2, 0);
    if ((sint32)pickup->message >= 0)
    {
        multiplayer_play_voice(0, pickup->message, target, 0x20000, 0, (pickup->kind < 3 ? 0x10000 : 0x8000), 0x1999, 0, 0, 0, 0);
    }
}

uint32 multiplayer_can_collect_pickup(uint32 unused_pickup, uint32 target)
{
    FUNCTION_MARKER(0x80080830, "LEVEL2P.BIN");

    return (registered_actor_slot(target)->flags & 0x20180000) == 0;
}

static uint32 multiplayer_collect_health(uint32 pickup, uint32 target)
{
    PICKUP_STATE *pickup_state;
    uint32 health, baseline;
    FUNCTION_MARKER(0x80080844, "LEVEL2P.BIN");
    if (!multiplayer_can_collect_pickup(pickup, target))
        return 0;
    health = registered_actor_slot(target)->health;
    baseline = registered_actor_slot(target)->initial_health;
    if (health == baseline)
        return 0;
    pickup_state = &registered_actor_slot(pickup)->pickup;
    health += pickup_state->amount;
    if ((sint32)health > 0x200000)
        health = 0x200000;
    registered_actor_slot(target)->health = health;
    multiplayer_announce_pickup(pickup, target, pickup_state, 0);
    multiplayer_consume_pickup(pickup, pickup_state);
    return 1;
}

static uint32 multiplayer_collect_ammo(uint32 pickup, uint32 target)
{
    PICKUP_STATE *pickup_state;
    uint32 idx = 0, report = 1;
    sint32 count, wanted;
    FUNCTION_MARKER(0x800808E8, "LEVEL2P.BIN");
    if (!multiplayer_can_collect_pickup(pickup, target))
        return 0;
    count = level_loadout.count;
    pickup_state = &registered_actor_slot(pickup)->pickup;
    if (count > 0)
    {
        wanted = (sint8)pickup_state->variant;
        for (; (sint32)idx < count; ++idx)
        {
            if (level_loadout.kinds[idx] == wanted)
            {
                multiplayer_add_ammo(target, idx, ((uint16)pickup_state->amount));
                break;
            }
        }
        report = (sint32)idx >= ((sint32)level_loadout.count);
    }
    if (report)
        multiplayer_fatal_gradient(2, 8);
    multiplayer_announce_pickup(pickup, target, pickup_state, 0);
    multiplayer_consume_pickup(pickup, pickup_state);
    return 1;
}

static uint32 multiplayer_collect_dropped_ammo(uint32 pickup, uint32 target)
{
    PICKUP_STATE *pickup_state;
    uint32 cheats, recipient_flags, sel, idx;
    FUNCTION_MARKER(0x800809D8, "LEVEL2P.BIN");
    if (!multiplayer_can_collect_pickup(pickup, target))
        return 0;
    cheats = player_progress.active_cheats;
    pickup_state = &registered_actor_slot(pickup)->pickup;
    sel = target;
    if (cheats & 1)
    {
        sel = resolve_actor_handle(pickup_state->target_handle);
    }
    recipient_flags = registered_actor_slot(sel)->flags;
    if (recipient_flags & 0x20100000)
    {
        multiplayer_show_waiting_message(pickup, target);
        return 0;
    }
    for (idx = 0; idx < 4; ++idx)
    {
        multiplayer_add_ammo(target, pickup_state->slots[idx], pickup_state->rounds[idx]);
    }
    multiplayer_announce_pickup(pickup, sel, pickup_state, 0);
    multiplayer_consume_pickup(pickup, pickup_state);
    return 1;
}

static void multiplayer_update_pickup_respawn(uint32 owner)
{
    PICKUP_STATE *pickup_state;
    uint32 count;
    FUNCTION_MARKER(0x800805C4, "LEVEL2P.BIN");
    pickup_state = &registered_actor_slot(owner)->pickup;
    count = pickup_state->ticks - 1;
    pickup_state->ticks = count;
    if (count)
        return;
    registered_actor_slot(owner)->update = multiplayer_update_pickup;
    registered_actor_slot(owner)->draw = multiplayer_draw_model_actor;
    pickup_state->ticks = pickup_state->lifetime;
    registered_actor_slot(owner)->col_mask = 0x08000001;
}

static void multiplayer_initialize_health_pickup(uint32 geometry, PICKUP_STATE *pickup_state)
{
    uint32 idx;
    FUNCTION_MARKER(0x8008142C, "LEVEL2P.BIN");

    idx = pickup_state->idx;
    if (idx >= 43)
        runtime_error("Invalid multiplayer pickup", idx);
    pickup_state->lifetime = 0xFFFFFFFF;
    pickup_state->amount = 0x200000 >> (8 - (uint32)multiplayer_pickups[idx].variant & 31);
}

static void multiplayer_initialize_ammo_pickup(uint32 geometry, PICKUP_STATE *pickup_state)
{
    const MULTIPLAYER_PICKUP *pickup_desc;
    uint32 idx;
    sint32 weapon_kind;
    FUNCTION_MARKER(0x80081474, "LEVEL2P.BIN");

    idx = pickup_state->idx;
    if (idx >= 43)
        runtime_error("Invalid multiplayer pickup", idx);
    pickup_state->lifetime = 0xFFFFFFFF;
    pickup_desc = &multiplayer_pickups[idx];
    weapon_kind = (sint8)(uint8)pickup_desc->variant;
    if ((sint32)level_loadout.count > 0)
    {
        idx = 0;
        do
        {
            uint32 candidate = level_loadout.kinds[idx];
            ++idx;
            if ((sint32)candidate == weapon_kind)
            {
                pickup_state->variant = ((uint8)pickup_desc->variant);
                pickup_state->amount = pickup_desc->amount;
                return;
            }
        } while ((sint32)idx < (sint32)level_loadout.count);
    }
    pickup_state->lifetime = 0;
    pickup_state->respawn = 0xFFFFFFFF;
}

static void multiplayer_set_pickup_ammo(uint32 geometry, PICKUP_STATE *pickup_state)
{
    const MULTIPLAYER_PICKUP *pickup_desc;
    uint32 idx, candidate;
    sint32 count, weapon_kind;
    FUNCTION_MARKER(0x800816BC, "LEVEL2P.BIN");

    idx = pickup_state->idx;
    if (idx >= 43)
        runtime_error("Invalid multiplayer pickup", idx);
    pickup_state->lifetime = 0;
    pickup_state->respawn = 0xFFFFFFFF;
    pickup_desc = &multiplayer_pickups[idx];
    count = level_loadout.count;
    weapon_kind = (sint8)(uint8)pickup_desc->variant;
    if (count <= 0)
        return;
    idx = 0;
    do
    {
        candidate = level_loadout.kinds[idx];
        ++idx;
        if ((sint32)candidate == weapon_kind)
        {
            uint32 ammo = pickup_desc->amount;
            level_weapons[candidate].ammo = (uint16)ammo;
            return;
        }
    } while ((sint32)idx < count);
}

static void multiplayer_pickup_initialize(const MULTIPLAYER_PICKUP *pickup, PICKUP_STATE *pickup_state)
{
    pickup->initialize(0, pickup_state);
}

uint32 multiplayer_drop_ammo(uint32 owner)
{
    static const uint32 pickup_ids[32] = {0xE4F2812F, 0x0BD11E86, 0xD7D56DF3, 0x82292D75, 0x7995EE22, 0x30C394AB, 0x5EDAF160, 0xB669339C, 0x03929C69, 0x98CD33D8, 0x839771D3, 0x745C9F92, 0xC56C576D, 0x4EFA45A0, 0xE4F2812F, 0x0BD11E86, 0xD7D56DF3, 0x82292D75, 0x7995EE22, 0x30C394AB, 0x82292D75, 0xB669339C, 0x03929C69, 0x98CD33D8, 0x839771D3, 0x745C9F92, 0xC56C576D, 0xD7D56DF3, 0x30C394AB, 0x03929C69, 0xC56C576D, 0x839771D3};
    SCENE_PLACEMENT geometry = {0};
    PICKUP_STATE *created_state;
    uint16 pos_coord;
    uint32 pickup_id = 0x4EFA45A0, random, target, recipient, model_id, created, count, idx, reserve_bits, loaded_bits;
    sint32 reserve, loaded;
    FUNCTION_MARKER(0x8008175C, "LEVEL2P.BIN");
    if (player_progress.active_cheats & 1)
    {
        random = random_next();
        pickup_id = pickup_ids[random & 31];
    }
    pos_coord = (sint16)(registered_actor_slot(owner)->motion.pos.wrap.x >> 16);
    geometry.pos.x = (sint16)pos_coord;
    pos_coord = (sint16)(registered_actor_slot(owner)->motion.pos.wrap.y >> 16);
    geometry.pos.y = (sint16)pos_coord;
    pos_coord = (sint16)(registered_actor_slot(owner)->motion.pos.wrap.z >> 16);
    geometry.pos.z = (sint16)pos_coord;
    recipient = actors.players[0];
    if (actors.ammo_target ? actors.ammo_target == recipient : owner == recipient)
        recipient = actors.players[1];
    actors.ammo_target = recipient;
    model_id = 0xFFFFFFFF;
    if (player_progress.active_cheats & 1)
    {
        model_id = actors.ammo_target == actors.players[0] ? 0x7FC2236C : 0xE6CB72D6;
    }
    /* original A3 carries owner but the whole constructor never reads it */
    created = multiplayer_pickup_construct(&geometry, pickup_id, model_id);
    /* legacy repair: a failed constructor supplies no object to initialize */
    if (!created)
        return 0;
    multiplayer_insert_after_cameras(created);
    target = actors.ammo_target;
    created_state = &registered_actor_slot(created)->pickup;
    registered_actor_slot(created)->desc = 0;
    created_state->target_handle = actor_slot_handle(registered_actor_slot(target));
    if (pickup_id == 0x4EFA45A0)
    {
        count = (uint16)level_loadout.count;
        created_state = &registered_actor_slot(created)->pickup;
        idx = 0;
        /* legacy repair: health words must not overwrite the adjacent index bytes */
        if (count > 4)
            runtime_error("LEVEL2P pickup quantity/index overlap", count);
        if (count)
        {
            do
            {
                reserve = (sint16)registered_actor_slot(owner)->inventory.reserve[idx];
                loaded = (sint16)registered_actor_slot(owner)->inventory.loaded[idx];
                reserve_bits = registered_actor_slot(owner)->inventory.reserve[idx];
                loaded_bits = registered_actor_slot(owner)->inventory.loaded[idx];
                if (reserve + loaded > 0)
                {
                    created_state->rounds[idx] = (uint16)(reserve_bits + loaded_bits);
                    created_state->slots[idx] = (uint8)idx;
                }
                else
                {
                    created_state->rounds[idx] = (uint16)0;
                    created_state->slots[idx] = (uint8)0;
                }
                ++idx;
                count = (uint16)level_loadout.count;
                if (count > 4)
                    runtime_error("LEVEL2P pickup quantity/index overlap", count);
            } while (idx < count);
        }
        while (idx < 4)
        {
            created_state->rounds[idx] = (uint16)0;
            created_state->slots[idx] = (uint8)0;
            ++idx;
        }
    }
    return created;
}

uint32 multiplayer_create_weapon_set_pickup(SCENE_DESCRIPTOR *desc, uint32 pickup_id, uint32 model_id)
{
    uint32 weapon_set;
    FUNCTION_MARKER(0x800828C0, "LEVEL2P.BIN");
    weapon_set = multiplayer_weapon_set();
    if ((uint32)desc->placement.selector == 100 || weapon_set + 1 == (uint32)desc->placement.selector)
        return multiplayer_create_pickup(&desc->placement, pickup_id, model_id);
    return 0;
}

static void multiplayer_find_pickup(uint32 kind, uint32 *idx_out, uint32 *id_out)
{
    uint32 idx;
    FUNCTION_MARKER(0x800824D4, "LEVEL2P.BIN");
    for (idx = 0; idx < 43; idx++)
    {
        if (multiplayer_pickups[idx].identity == kind)
        {
            *idx_out = idx;
            *id_out = multiplayer_pickups[idx].model;
            return;
        }
    }
}

static uint32 multiplayer_pickup_identity(uint32 pickup_id, uint32 *idx, uint32 *model_id)
{
    uint32 candidate_idx;
    for (candidate_idx = 0; candidate_idx < 43; ++candidate_idx)
    {
        if (multiplayer_pickups[candidate_idx].identity == pickup_id)
        {
            *idx = candidate_idx;
            *model_id = multiplayer_pickups[candidate_idx].model;
            return 1;
        }
    }
    return 0;
}

static uint32 multiplayer_pickup_construct(SCENE_PLACEMENT *geometry, uint32 pickup_id, uint32 model_id)
{
    const MULTIPLAYER_PICKUP *pickup_desc;
    uint32 idx, default_model_id, owner, axis, pos_x, pos_y, pos_z, actor_flags, duration, kind, respawn_delay, lifetime, min_coord, half_extent;
    PICKUP_STATE *pickup_state;
    sint32 difference, dimensions[3], maximum, height;
    /* legacy repair: a missing identity cannot supply a valid table index */
    if (!multiplayer_pickup_identity(pickup_id, &idx, &default_model_id))
        runtime_error("LEVEL2P pickup identity absent from constructor table", pickup_id);
    if (model_id == 0xFFFFFFFF)
        model_id = default_model_id;
    pickup_desc = &multiplayer_pickups[idx];
    owner = multiplayer_allocate_actor(3, pickup_desc->state_bytes, model_id, 0x147, 0, 0, 0, 0);
    if (!owner)
        return 0;
    registered_actor_slot(owner)->kind = 0x65;
    registered_actor_slot(owner)->roles = 0x211;
    registered_actor_slot(owner)->update = multiplayer_update_pickup;
    registered_actor_slot(owner)->flags = 0x47020200;
    registered_actor_slot(owner)->motion.angular_vel.wrap.x = 0;
    registered_actor_slot(owner)->motion.angular_vel.wrap.y = 0;
    registered_actor_slot(owner)->motion.angular_vel.wrap.z = 0;
    registered_actor_slot(owner)->hit = NULL;
    registered_actor_slot(owner)->draw = multiplayer_draw_model_actor;
    registered_actor_slot(owner)->events = NULL;
    registered_actor_slot(owner)->destroy = multiplayer_release_model_actor;
    registered_actor_slot(owner)->col_mask = 0x8000001;
    registered_actor_slot(owner)->touch = pickup_desc->touch;
    pos_x = geometry->pos.x;
    registered_actor_slot(owner)->motion.pos.wrap.x = pos_x << 16;
    pos_y = geometry->pos.y;
    const SCENE_MATERIAL *material = registered_actor_slot(owner)->playback.material;
    if (!material)
        runtime_error("Missing pickup model", pickup_id);
    registered_actor_slot(owner)->motion.pos.wrap.y = (pos_y - 10) << 16;
    pos_z = geometry->pos.z;
    registered_actor_slot(owner)->col_radius = (uint16)0;
    registered_actor_slot(owner)->shape_count = 0;
    registered_actor_slot(owner)->motion.pos.wrap.z = pos_z << 16;

    for (axis = 0; axis < 3; ++axis)
    {
        difference = material->corners[7][axis];
        difference -= material->corners[0][axis];
        if (difference < 0)
            difference = -difference;
        dimensions[axis] = (sint16)difference;
    }
    maximum = dimensions[0] > dimensions[1] ? dimensions[0] : dimensions[1];
    if (dimensions[2] > maximum)
        maximum = dimensions[2];
    registered_actor_slot(owner)->bounds_radius = (uint16)((maximum + 30) >> 1);
    for (axis = 0; axis < 3; ++axis)
    {
        min_coord = (uint16)material->corners[0][axis];
        half_extent = dimensions[axis] >> 1;
        registered_actor_slot(owner)->centers.local.axis[axis] = (sint16)(min_coord + half_extent);
    }
    height = (sint16)multiplayer_actor_ground_height(owner, 0);
    if (height == -32767)
        registered_actor_slot(owner)->update = multiplayer_wait_for_pickup_floor;
    else
        registered_actor_slot(owner)->motion.pos.wrap.y = ((uint32)height - 6) << 16;
    if (geometry->visibility_flags & 1)
    {
        actor_flags = registered_actor_slot(owner)->flags;
        registered_actor_slot(owner)->flags = actor_flags | 0x8000;
        duration = geometry->duration;
        registered_actor_slot(owner)->visibility.duration = duration;
        registered_actor_slot(owner)->visibility.remaining = duration;
    }
    pickup_state = &registered_actor_slot(owner)->pickup;
    kind = pickup_desc->kind;
    pickup_state->idx = idx;
    pickup_state->resource = model_id;
    pickup_state->lifetime = 900;
    pickup_state->kind = kind;
    if (geometry->flags & 8)
    {
        respawn_delay = geometry->pickup_parameter;
    }
    else
        respawn_delay = 0xFFFFFFFF;
    pickup_state->respawn = respawn_delay;
    pickup_state->message = pickup_desc->message;
    multiplayer_pickup_initialize(pickup_desc, pickup_state);
    lifetime = pickup_state->lifetime;
    pickup_state->ticks = lifetime;
    if (lifetime)
    {
        multiplayer_build_actor_matrix(owner);
        multiplayer_refresh_col_bounds(owner);
        return owner;
    }
    multiplayer_remove_actor(owner);
    return 0;
}

static uint32 multiplayer_create_pickup(SCENE_PLACEMENT *geometry, uint32 pickup_id, uint32 model_id)
{
    FUNCTION_MARKER(0x80082518, "LEVEL2P.BIN");
    return multiplayer_pickup_construct(geometry, pickup_id, model_id);
}

void multiplayer_consume_pickup(uint32 owner, PICKUP_STATE *pickup_state)
{
    FUNCTION_MARKER(0x800807DC, "LEVEL2P.BIN");
    if (pickup_state->respawn == 0xFFFFFFFF)
        multiplayer_remove_actor(owner);
    else
    {
        registered_actor_slot(owner)->update = multiplayer_update_pickup_respawn;
        registered_actor_slot(owner)->draw = NULL;
        pickup_state->ticks = pickup_state->respawn;
        registered_actor_slot(owner)->col_mask = 0;
    }
}

static void multiplayer_update_pickup(uint32 owner)
{
    PICKUP_STATE *pickup_state;
    uint32 count;
    FUNCTION_MARKER(0x800804C8, "LEVEL2P.BIN");
    pickup_state = &registered_actor_slot(owner)->pickup;
    count = pickup_state->ticks;
    if (count != 0xFFFFFFFF)
    {
        count--;
        pickup_state->ticks = count;
        if (!count)
            multiplayer_consume_pickup(owner, pickup_state);
    }
}

static void multiplayer_wait_for_pickup_floor(uint32 owner)
{
    uint32 floor_y;
    FUNCTION_MARKER(0x80080508, "LEVEL2P.BIN");
    if (!(level_timing.ticks & 31))
    {
        floor_y = multiplayer_query_floor(registered_actor_slot(owner)->motion.pos.axis, 0, 1, 0, 0, 1);
        if ((sint16)floor_y == -32767)
            floor_y = multiplayer_actor_ground_height(owner, 0);
        if ((sint16)floor_y != -32767)
        {
            registered_actor_slot(owner)->motion.pos.wrap.y = (floor_y << 16) - 0x60000;
            registered_actor_slot(owner)->update = multiplayer_update_pickup;
            multiplayer_build_actor_matrix(owner);
            multiplayer_refresh_col_bounds(owner);
        }
    }
    multiplayer_update_pickup(owner);
}
