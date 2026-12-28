#ifndef MOH_LEVEL2P_PICKUPS_H
#define MOH_LEVEL2P_PICKUPS_H

#include "psx.h"
#include "actors.h"
#include "models.h"

typedef struct
{
    uint32 identity, model;
    uint16 state_bytes, kind, variant, amount;
    void (*initialize)(uint32 geometry, PICKUP_STATE *state);
    ACTOR_TOUCH touch;
    const char *label;
    uint32 message, color;
} MULTIPLAYER_PICKUP;

extern const MULTIPLAYER_PICKUP multiplayer_pickups[43];

void multiplayer_pause_effects(uint32 owner);
uint32 multiplayer_collect_fire_rate(uint32 pickup, uint32 target);
uint32 multiplayer_collect_achilles(uint32 pickup, uint32 target);
uint32 multiplayer_collect_reflecting_shots(uint32 pickup, uint32 target);
uint32 multiplayer_collect_quad_damage(uint32 pickup, uint32 target);
uint32 multiplayer_collect_half_damage(uint32 pickup, uint32 target);
uint32 multiplayer_collect_air_walking(uint32 pickup, uint32 target);
uint32 multiplayer_collect_swap_ammo(uint32 pickup, uint32 target);
uint32 multiplayer_collect_frozen(uint32 pickup, uint32 target);
uint32 multiplayer_collect_slow(uint32 pickup, uint32 target);
uint32 multiplayer_collect_reverse_controls(uint32 pickup, uint32 target);
uint32 multiplayer_collect_random_controls(uint32 pickup, uint32 target);
uint32 multiplayer_collect_force(uint32 pickup, uint32 target);
uint32 multiplayer_collect_blink(uint32 pickup, uint32 target);
void multiplayer_initialize_dropped_ammo_pickup(uint32 geometry, PICKUP_STATE *state);
void multiplayer_initialize_fire_rate_pickup(uint32 geometry, PICKUP_STATE *pickup_state);
void multiplayer_initialize_achilles_pickup(uint32 geometry, PICKUP_STATE *pickup_state);
void multiplayer_initialize_reflecting_shots_pickup(uint32 geometry, PICKUP_STATE *pickup_state);
void multiplayer_initialize_quad_damage_pickup(uint32 geometry, PICKUP_STATE *pickup_state);
void multiplayer_initialize_half_damage_pickup(uint32 geometry, PICKUP_STATE *pickup_state);
void multiplayer_initialize_air_walking_pickup(uint32 geometry, PICKUP_STATE *pickup_state);
void multiplayer_initialize_swap_ammo_pickup(uint32 geometry, PICKUP_STATE *pickup_state);
void multiplayer_initialize_frozen_pickup(uint32 geometry, PICKUP_STATE *pickup_state);
void multiplayer_initialize_slow_pickup(uint32 geometry, PICKUP_STATE *pickup_state);
void multiplayer_initialize_reverse_controls_pickup(uint32 geometry, PICKUP_STATE *pickup_state);
void multiplayer_initialize_random_controls_pickup(uint32 geometry, PICKUP_STATE *pickup_state);
void multiplayer_initialize_force_pickup(uint32 geometry, PICKUP_STATE *pickup_state);
void multiplayer_initialize_blink_pickup(uint32 geometry, PICKUP_STATE *pickup_state);
void multiplayer_resume_effects(uint32 owner);
void multiplayer_tick_effects(uint32 owner, uint32 force);
void multiplayer_show_waiting_message(uint32 unused_owner, uint32 target);
void multiplayer_announce_pickup(uint32 unused_owner, uint32 target, const PICKUP_STATE *pickup, uint32 offset_mode);
uint32 multiplayer_can_collect_pickup(uint32 unused_pickup, uint32 target);
uint32 multiplayer_drop_ammo(uint32 owner);
uint32 multiplayer_create_weapon_set_pickup(SCENE_DESCRIPTOR *desc, uint32 pickup_id, uint32 model_id);
void multiplayer_consume_pickup(uint32 owner, PICKUP_STATE *pickup_state);

#endif
