#ifndef MOH_LEVEL_ACTORS_H
#define MOH_LEVEL_ACTORS_H

#include "psx.h"
#include "actors.h"
#include "game_types.h"
#include "models.h"

void level_remove_actor(uint32 object);
void level_update_actor_list(uint32 object);
void level_scene_tick_hook(void);
uint32 level_start_model_actor(SCENE_MATERIAL *material, SCENE_DESCRIPTOR *desc);
uint32 level_start_typed_actor(uint32 type, SCENE_DESCRIPTOR *desc);
void level_release_actor(uint32 object);
void level_release_model_actor(uint32 object);
void level_insert_after_cameras(uint32 scene);
void level_append_actor(uint32 object);
uint32 level_allocate_actor(uint32 flags, uint32 extra_bytes, uint32 material_id, uint32 model_flags, uint32 shape_count, uint32 condition_capacity, uint32 plane_count, SCENE_MATERIAL *material);
void level_xor_actor_property(uint32 owner, uint32 property_id, uint32 mask);
void level_and_actor_property(uint32 owner, uint32 property_id, uint32 mask);
void level_or_actor_property(uint32 owner, uint32 property_id, uint32 mask);
uint32 level_closest_player(uint32 owner);
uint32 level_aim_target(uint32 owner, uint32 target);
const uint32 *level_read_actor_attribute(uint32 owner, const uint32 *command, uint32 flags);
void level_clear_actor_properties(uint32 owner);
uint32 *level_actor_property_slot(uint32 property_idx, uint32 owner);
uint32 level_actor_property(uint32 property, uint32 object);
void level_set_actor_property(uint32 owner, uint32 property_id, uint32 new_property);
void level_release_model_storage(LEVEL_POOL_SLOT *allocation, uint32 deferred);
void level_release_actor_storage(LEVEL_POOL_SLOT *allocation, uint32 release_delay);
LEVEL_POOL_SLOT *level_acquire_model_storage(void);
LEVEL_POOL_SLOT *level_acquire_actor_storage(void);
void level_tick_actor_pools(void);
void level_reset_actor_pools(void);
uint32 level_register_actor(void);
void level_sweep_actor_slots(void);
uint32 level_actor_handle_expired(uint32 handle);
void level_defer_actor_removal(uint32 object);
void level_clear_actor_handle(uint32 *handle);
uint32 level_copy_actor_handle(uint32 *handle_out, uint32 object);
uint32 level_nearest_actor_of_kind(uint32 owner, uint32 kind);
uint32 level_nearest_actor_by_masks(uint32 owner, uint32 flag_mask, uint32 role_mask);
uint32 level_probe_actor_step(uint32 owner, uint32 flags, uint32 step);
uint32 level_find_actor_by_id(uint32 kind, uint32 id);
void level_queue_alert_checks(uint32 object);
void level_reset_actor_alerts(void);
void level_process_alert_check(void);

#endif
