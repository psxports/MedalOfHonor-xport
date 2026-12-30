#include "level_pickups.h"
#include "lan.h"

#include "actors.h"
#include "diagnostics.h"
#include "hud.h"
#include "level_actors.h"
#include "level_hud.h"
#include "level_messages.h"
#include "level_music.h"
#include "level_parts.h"
#include "level_scene.h"
#include "level_terrain.h"
#include "models.h"

static uint32 level_collect_health(uint32 object, uint32 other);
static uint32 level_collect_event_item(uint32 object, uint32 other);
static void level_initialize_health_pickup(uint32 object, uint32 mode, SCENE_PLACEMENT *geometry, PICKUP_STATE *pickup_state);
static void level_initialize_event_pickup(uint32 object, uint32 mode, SCENE_PLACEMENT *geometry, PICKUP_STATE *pickup_state);
static void level_initialize_ammo_pickup(uint32 object, uint32 mode, SCENE_PLACEMENT *geometry, PICKUP_STATE *pickup_state);
static uint32 level_pickup_construct(SCENE_PLACEMENT *geometry, uint32 pickup_id, uint32 model_id, uint32 mode);
static uint32 level_collect_ammo(uint32 object, uint32 other);

typedef struct
{
    uint32 identity, model;
    uint16 state_bytes, weapon;
    void (*initialize)(uint32 object, uint32 mode, SCENE_PLACEMENT *geometry, PICKUP_STATE *state);
    ACTOR_TOUCH touch;
} LEVEL_PICKUP;

static const LEVEL_PICKUP level_pickups[20] = {
    {0x6C8F8AA8, 0x1EF3852E, 24, 65535, level_initialize_health_pickup, level_collect_health    },
    {0x37C82DE4, 0x87D4FC7F, 24, 65535, level_initialize_health_pickup, level_collect_health    },
    {0x08E34FAC, 0x647E729C, 24, 65535, level_initialize_health_pickup, level_collect_health    },
    {0xFE131C02, 0x69960D1C, 24, 0,     level_initialize_ammo_pickup,   level_collect_ammo      },
    {0x9C57B5EF, 0x69960D1C, 24, 1,     level_initialize_ammo_pickup,   level_collect_ammo      },
    {0xE472C719, 0x4F9B91DF, 24, 2,     level_initialize_ammo_pickup,   level_collect_ammo      },
    {0xE36F0A61, 0x082B6DEA, 24, 3,     level_initialize_ammo_pickup,   level_collect_ammo      },
    {0x6721BA31, 0x69960D1C, 24, 4,     level_initialize_ammo_pickup,   level_collect_ammo      },
    {0xC874D4F0, 0x69960D1C, 24, 5,     level_initialize_ammo_pickup,   level_collect_ammo      },
    {0x26AE5624, 0x69960D1C, 24, 6,     level_initialize_ammo_pickup,   level_collect_ammo      },
    {0x1979B7FB, 0x69960D1C, 24, 8,     level_initialize_ammo_pickup,   level_collect_ammo      },
    {0xB0D383A1, 0x69960D1C, 24, 9,     level_initialize_ammo_pickup,   level_collect_ammo      },
    {0x5614125B, 0x082B6DEA, 24, 10,    level_initialize_ammo_pickup,   level_collect_ammo      },
    {0x40DBD74F, 0x69960D1C, 24, 11,    level_initialize_ammo_pickup,   level_collect_ammo      },
    {0x6521DA6D, 0x69960D1C, 24, 12,    level_initialize_ammo_pickup,   level_collect_ammo      },
    {0x25C50BD4, 0xCFDBB3C6, 20, 65535, level_initialize_event_pickup,  level_collect_event_item},
    {0x933987E0, 0x71CA424E, 20, 65535, level_initialize_event_pickup,  level_collect_event_item},
    {0x96593A51, 0x7853E808, 20, 65535, level_initialize_event_pickup,  level_collect_event_item},
    {0x4A5B62D4, 0xFFFFFFFF, 20, 65535, level_initialize_event_pickup,  level_collect_event_item},
    {0xD352336E, 0xFFFFFFFF, 20, 65535, level_initialize_event_pickup,  level_collect_event_item},
};

static uint32 level_collect_health(uint32 object, uint32 other)
{
    PICKUP_STATE *pickup_state;
    uint32 health, mask;
    const char *text = NULL;
    sint32 sample = -1;
    FUNCTION_MARKER(0x80082E90, "LEVEL.BIN");
    if (registered_actor_slot(other)->flags & 0x20180000 || registered_actor_slot(other)->health == 0x800000)
        return 0;
    pickup_state = &registered_actor_slot(object)->pickup;
    level_remove_text_id(2);
    health = registered_actor_slot(other)->health;
    health += pickup_state->amount;
    if ((sint32)health > 0x800000)
        health = 0x800000;
    registered_actor_slot(other)->health = health;
    if (pickup_state->idx == 0)
    {
        text = "MEDICINAL CANTEEN";
        sample = 31;
    }
    else if (pickup_state->idx == 1)
    {
        text = "FIRST AID KIT";
        sample = 30;
    }
    else if (pickup_state->idx == 2)
    {
        text = "FIELD SURGEON PACK";
        sample = 30;
    }
    if (text)
    {
        mask = 1u << (registered_actor_slot(other)->player.port & 31u);
        level_add_fading_text(text, 10, 0x46, 0, 0, 0, 1, 0x28, 2, mask, 0x28, 11, 10, 8, 4, 0);
    }
    if (sample != -1)
        level_play_voice(0, sample, other, 0x20000, 0, 0x10000, 0x3333, 0, 0, 0, 0);
    level_remove_actor(object);
    return 1;
}

static uint32 level_collect_event_item(uint32 object, uint32 other)
{
    PICKUP_STATE *pickup_state;
    uint32 message;
    FUNCTION_MARKER(0x800832C0, "LEVEL.BIN");
    pickup_state = &registered_actor_slot(object)->pickup;
    switch ((pickup_state->idx))
    {
        case 15u:
            message = 47;
            break;
        case 16u:
            message = 48;
            break;
        case 17u:
            message = 49;
            break;
        case 18u:
            message = 105;
            break;
        case 19u:
            message = 106;
            break;
        default:
            goto consume;
    }
    level_send_without_receiver(message, object, 0, 0);
consume:
    level_remove_actor(object);
    return 1;
}

uint32 level_drop_actor_pickup(uint32 object, const uint32 *pos, const uint32 *rot, uint32 model_id, uint32 kind)
{
    SCENE_PLACEMENT geometry = {0};
    const SCENE_PLACEMENT *placement;
    uint32 pickup_id, created;
    uint16 half;
    FUNCTION_MARKER(0x80083728, "LEVEL.BIN");
    placement = &registered_actor_slot(object)->desc->placement;
    pickup_id = placement->drop_identity;
    geometry.selector = (sint16)((uint16)kind);
    geometry.visibility_flags = 1;
    geometry.duration = ((uint16)150);
    geometry.amount = placement->drop_amount;
    if (pickup_id == 0x08E34FAC || pickup_id == 0x25C50BD4 || pickup_id == 0x37C82DE4 || pickup_id == 0x6C8F8AA8 || pickup_id == 0x933987E0 || pickup_id == 0x96593A51)
    {
        half = (sint16)(registered_actor_slot(object)->motion.pos.wrap.x >> 16);
        geometry.pos.x = (sint16)half;
        half = (sint16)(registered_actor_slot(object)->motion.pos.wrap.y >> 16);
        geometry.pos.y = (sint16)half;
        half = (sint16)(registered_actor_slot(object)->motion.pos.wrap.z >> 16);
        model_id = 0xFFFFFFFF;
        geometry.pos.z = (sint16)half;
    }
    else
    {
        geometry.pos.x = (sint16)(uint16)((sint16)(pos[0] >> 16));
        geometry.pos.y = (sint16)(uint16)((sint16)(pos[1] >> 16));
        geometry.pos.z = (sint16)(uint16)((sint16)(pos[2] >> 16));
        geometry.rot.x = (sint16)(uint16)((sint16)(rot[0] >> 16));
        geometry.rot.y = (sint16)(uint16)((sint16)(rot[1] >> 16));
        geometry.rot.z = (sint16)(uint16)((sint16)(rot[2] >> 16));
    }
    created = level_pickup_construct(&geometry, pickup_id, model_id, object);
    if (created)
    {
        level_insert_after_cameras(created);
        registered_actor_slot(created)->desc = 0;
    }
    return created;
}

uint32 level_drop_destroyed_object_pickup(uint32 object, uint32 argument)
{
    SCENE_PLACEMENT geometry = {0};
    const SCENE_PLACEMENT *placement;
    uint32 pickup_id, created;
    uint16 half;
    FUNCTION_MARKER(0x800838AC, "LEVEL.BIN");
    placement = &registered_actor_slot(object)->desc->placement;
    pickup_id = placement->drop_identity;
    geometry.visibility_flags = 1;
    geometry.duration = ((uint16)150);
    geometry.amount = placement->drop_amount;
    half = (sint16)(registered_actor_slot(object)->motion.pos.wrap.x >> 16);
    geometry.pos.x = (sint16)half;
    half = (sint16)(registered_actor_slot(object)->motion.pos.wrap.y >> 16);
    geometry.pos.y = (sint16)half;
    half = (sint16)(registered_actor_slot(object)->motion.pos.wrap.z >> 16);
    geometry.pos.z = (sint16)half;
    created = level_pickup_construct(&geometry, pickup_id, argument, object);
    if (created)
    {
        level_insert_after_cameras(created);
        registered_actor_slot(created)->desc = 0;
    }
    return created;
}

static void level_initialize_health_pickup(uint32 object, uint32 mode, SCENE_PLACEMENT *geometry, PICKUP_STATE *pickup_state)
{
    FUNCTION_MARKER(0x80083058, "LEVEL.BIN");

    if ((sint32)pickup_state->idx == 1)
        pickup_state->amount = 0x200000;
    else if ((sint32)pickup_state->idx < 2)
    {
        if ((sint32)pickup_state->idx == 0)
            pickup_state->amount = 0xD0000;
    }
    else if ((sint32)pickup_state->idx == 2)
        pickup_state->amount = 0x400000;
}

static void level_initialize_event_pickup(uint32 object, uint32 mode, SCENE_PLACEMENT *geometry, PICKUP_STATE *pickup_state)
{
    FUNCTION_MARKER(0x800832B8, "LEVEL.BIN");
}

static void level_update_pickup(uint32 object)
{
    FUNCTION_MARKER(0x80082E88, "LEVEL.BIN");

    /* original callback is empty */
}

static void level_find_pickup(uint32 pickup_id, uint32 *idx_out, uint32 *model_id_out)
{
    uint32 idx;
    FUNCTION_MARKER(0x8008335C, "LEVEL.BIN");
    for (idx = 0; idx < 20; ++idx)
    {
        if (level_pickups[idx].identity == pickup_id)
        {
            *idx_out = idx;
            *model_id_out = level_pickups[idx].model;
            return;
        }
    }
}

static void level_set_pickup_amount(SCENE_PLACEMENT *geometry, PICKUP_STATE *pickup_state)
{
    pickup_state->amount = geometry->amount;
}

static void level_initialize_ammo_pickup(uint32 object, uint32 mode, SCENE_PLACEMENT *geometry, PICKUP_STATE *pickup_state)
{
    FUNCTION_MARKER(0x800830B0, "LEVEL.BIN");

    level_set_pickup_amount(geometry, pickup_state);
}

static uint32 level_pickup_identity(uint32 pickup_id, uint32 *idx, uint32 *model_id)
{
    uint32 candidate_idx;
    for (candidate_idx = 0; candidate_idx < 20; ++candidate_idx)
    {
        if (level_pickups[candidate_idx].identity == pickup_id)
        {
            *idx = candidate_idx;
            *model_id = level_pickups[candidate_idx].model;
            return 1;
        }
    }
    return 0;
}

static uint32 level_pickup_construct(SCENE_PLACEMENT *geometry, uint32 pickup_id, uint32 model_id, uint32 mode)
{
    const LEVEL_PICKUP *pickup_desc;
    PICKUP_STATE *pickup_state;
    uint32 idx, default_model_id, object, pos_coord, angle, actor_flags, placement_flags, pickup_parameter, min_coord, half_extent, axis;
    uint32 ignored_n[2];
    sint32 height, delta, dimensions[3], maximum;
    /* legacy repair: a missing identity cannot supply a valid table index */
    if (!level_pickup_identity(pickup_id, &idx, &default_model_id))
        runtime_error("LEVEL pickup identity absent from constructor table", pickup_id);
    if (model_id == 0xFFFFFFFF)
        model_id = default_model_id;
    pickup_desc = &level_pickups[idx];
    object = level_allocate_actor(3, pickup_desc->state_bytes, model_id, 0x157, 0, 0, 0, 0);
    if (!object)
    {
        level_fatal_gradient(2, 8);
        return 0;
    }
    registered_actor_slot(object)->kind = 0x65;
    registered_actor_slot(object)->update = level_update_pickup;
    registered_actor_slot(object)->flags = 0x47028200;
    registered_actor_slot(object)->roles = 0x40211;
    registered_actor_slot(object)->hit = NULL;
    registered_actor_slot(object)->draw = level_draw_model_actor;
    registered_actor_slot(object)->events = NULL;
    registered_actor_slot(object)->destroy = level_release_model_actor;
    registered_actor_slot(object)->col_mask = 1;
    registered_actor_slot(object)->touch = pickup_desc->touch;
    for (axis = 0; axis < 3; ++axis)
    {
        pos_coord = geometry->pos.axis[axis];
        registered_actor_slot(object)->motion.pos.axis[axis] = pos_coord << 16;
    }
    for (axis = 0; axis < 3; ++axis)
    {
        angle = geometry->rot.axis[axis];
        registered_actor_slot(object)->motion.rot.axis[axis] = angle << 16;
    }
    height = (sint16)level_actor_ground_height(object, ignored_n);
    delta = geometry->pos.y;
    delta -= height;
    if (delta < 0)
        delta = -delta;
    if (delta < 55)
    {
        geometry->pos.y = (sint16)height;
        registered_actor_slot(object)->motion.pos.wrap.y = (uint32)height << 16;
    }
    const SCENE_MATERIAL *material = registered_actor_slot(object)->playback.material;
    if (!material)
        runtime_error("Missing pickup model", pickup_id);
    registered_actor_slot(object)->col_radius = (uint16)0;
    registered_actor_slot(object)->shape_count = 0;
    for (axis = 0; axis < 3; ++axis)
    {
        delta = material->corners[7][axis];
        delta -= material->corners[0][axis];
        if (delta < 0)
            delta = -delta;
        dimensions[axis] = (sint16)delta;
    }
    maximum = dimensions[0] > dimensions[1] ? dimensions[0] : dimensions[1];
    if (dimensions[2] > maximum)
        maximum = dimensions[2];
    registered_actor_slot(object)->bounds_radius = (uint16)((maximum + 30) >> 1);
    for (axis = 0; axis < 3; ++axis)
    {
        min_coord = (uint16)material->corners[0][axis];
        half_extent = dimensions[axis] >> 1;
        registered_actor_slot(object)->centers.local.axis[axis] = (sint16)(min_coord + half_extent);
    }
    if (geometry->visibility_flags & 1)
    {
        actor_flags = registered_actor_slot(object)->flags;
        registered_actor_slot(object)->flags = actor_flags | 0x8000;
        delta = geometry->duration;
        registered_actor_slot(object)->visibility.duration = delta;
        registered_actor_slot(object)->visibility.remaining = delta;
    }
    pickup_state = &registered_actor_slot(object)->pickup;
    pickup_state->idx = idx;
    pickup_state->resource = model_id;
    pickup_state->lifetime = 900;
    placement_flags = geometry->flags;
    placement_flags &= 8;
    if (placement_flags)
    {
        pickup_parameter = geometry->pickup_parameter;
    }
    else
        pickup_parameter = 0xFFFFFFFF;
    pickup_state->respawn = pickup_parameter;
    pickup_desc->initialize(object, mode, geometry, pickup_state);
    return object;
}

static uint32 level_create_pickup(SCENE_PLACEMENT *geometry, uint32 pickup_id, uint32 model_id, uint32 mode)
{
    FUNCTION_MARKER(0x800833A0, "LEVEL.BIN");
    return level_pickup_construct(geometry, pickup_id, model_id, mode);
}

uint32 level_create_desc_pickup(SCENE_DESCRIPTOR *trigger, uint32 pickup_id, uint32 model_id)
{
    FUNCTION_MARKER(0x80083960, "LEVEL.BIN");
    return level_create_pickup(&trigger->placement, pickup_id, model_id, 0);
}

static uint32 level_collect_ammo(uint32 object, uint32 other)
{
    PICKUP_STATE *pickup_state;
    uint32 pickup_idx, idx = 0, count, mask;
    const char *text;
    sint32 amount, capacity;
    FUNCTION_MARKER(0x800830BC, "LEVEL.BIN");
    if (registered_actor_slot(other)->flags & 0x20180000)
        return 0;
    pickup_state = &registered_actor_slot(object)->pickup;
    pickup_idx = pickup_state->idx;
    count = level_loadout.count;
    if (pickup_idx >= 20)
        runtime_error("Invalid ammo pickup", pickup_idx);
    pickup_idx = level_pickups[pickup_idx].weapon;
    if ((sint32)count > 0)
    {
        do
        {
            if (level_loadout.kinds[idx] == pickup_idx)
            {
                amount = (sint16)registered_actor_slot(other)->inventory.reserve[idx];
                capacity = (sint16)registered_actor_slot(other)->inventory.ceiling[idx];
                if (amount < capacity)
                {
                    level_remove_text_id(2);
                    mask = 1u << (registered_actor_slot(other)->player.port & 31u);
                    if (pickup_idx >= 13)
                        runtime_error("Invalid ammo label", pickup_idx);
                    text = level_text.ammo_labels[pickup_idx];
                    level_add_fading_text(text, 10, 0x46, 0, 0, 0, 1, 0x28, 2, mask, 0x28, 11, 10, 8, 4, 0);
                    level_play_voice(0, 0x20, other, 0x10000, 0, 0x10000, 0x3333, 0, 0, 0, 0);
                    // campaign missions can supply the starting weapon through a single pickup
                    if (lan_coop() && !amount && !registered_actor_slot(other)->inventory.loaded[idx])
                    {
                        for (uint32 i = 0; i < online_capacity(); ++i)
                        {
                            PLAYER_INVENTORY *inv = &registered_actor_slot(actors.players[i])->inventory;
                            if (actors.players[i] != other && !inv->reserve[idx] && !inv->loaded[idx] && inv->selection.active.slot == idx)
                                inv->reserve[idx] = (uint16)(pickup_state->amount < inv->ceiling[idx] ? pickup_state->amount : inv->ceiling[idx]);
                        }
                    }
                    level_add_ammo(other, idx, pickup_state->amount);
                    level_remove_actor(object);
                }
                return 1;
            }
            ++idx;
        } while ((sint32)idx < (sint32)level_loadout.count);
    }
    if ((sint32)idx >= 4)
        level_fatal_gradient(2, 8);
    return 0;
}
