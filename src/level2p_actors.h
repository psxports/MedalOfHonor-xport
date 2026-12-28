#ifndef MOH_LEVEL2P_ACTORS_H
#define MOH_LEVEL2P_ACTORS_H

#include "psx.h"
#include "game_types.h"
#include "models.h"

void multiplayer_append_actor(uint32 owner);
uint32 multiplayer_start_typed_actor(uint32 kind, SCENE_DESCRIPTOR *desc);
void multiplayer_update_actor_list(uint32 head);
void multiplayer_scene_tick_hook(void);
void multiplayer_remove_actor(uint32 owner);
void multiplayer_insert_after_cameras(uint32 owner);
uint32 multiplayer_allocate_actor(uint32 flags, uint32 extra_bytes, uint32 material_id, uint32 model_flags, uint32 shape_count, uint32 condition_capacity, uint32 plane_count, SCENE_MATERIAL *material);
uint32 multiplayer_start_model_actor(SCENE_MATERIAL *material, SCENE_DESCRIPTOR *desc);
void multiplayer_release_model_actor(uint32 owner);
void multiplayer_release_actor(uint32 owner);
const uint32 *multiplayer_read_actor_attribute(uint32 owner, const uint32 *command, uint32 flags);
uint32 multiplayer_actor_property(uint32 property, uint32 object);
void multiplayer_xor_actor_property(uint32 owner, uint32 property_id, uint32 mask);
void multiplayer_or_actor_property(uint32 owner, uint32 property_id, uint32 mask);
void multiplayer_and_actor_property(uint32 owner, uint32 property_id, uint32 mask);
uint32 *multiplayer_actor_property_slot(uint32 property_idx, uint32 owner);
void multiplayer_set_actor_property(uint32 owner, uint32 property_id, uint32 new_property);
void multiplayer_clear_actor_properties(uint32 owner);
void multiplayer_sweep_actor_slots(void);
void multiplayer_clear_actor_handle(uint32 *handle);
uint32 multiplayer_copy_actor_handle(uint32 *dst, uint32 src);
uint32 multiplayer_actor_handle_expired(uint32 handle);
void multiplayer_defer_actor_removal(uint32 owner);
uint32 multiplayer_register_actor(void);
uint32 multiplayer_nearest_actor_by_masks(uint32 owner, uint32 flag_mask, uint32 role_mask);
uint32 multiplayer_nearest_player(uint32 owner);
uint32 multiplayer_nearest_actor_of_kind(uint32 owner, uint32 kind);
uint32 multiplayer_probe_actor_step(uint32 owner, uint32 flags, uint32 step);
uint32 multiplayer_find_actor_by_id(uint32 kind, uint32 identifier);

#endif
