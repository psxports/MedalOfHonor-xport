#ifndef MOH_LEVEL2P_CONTACTS_H
#define MOH_LEVEL2P_CONTACTS_H

#include "psx.h"
#include "actors.h"
#include "game_types.h"
#include "models.h"
#include "surfaces.h"

void multiplayer_process_actor_contacts(uint32 head);
void multiplayer_object_touch(uint32 owner, uint32 other);
uint32 multiplayer_player_hit(uint32 owner, uint32 damage, uint32 other, uint32 desc_idx);
uint32 multiplayer_player_touch(uint32 owner, uint32 other);
uint32 multiplayer_approximate_distance_xz(uint32 owner, uint32 target);
uint32 multiplayer_approximate_distance(sint16 x, sint16 y, sint16 z);
sint32 multiplayer_horizontal_distance(const uint32 origin[3], const uint32 target[3]);
sint32 distance_xz_from_origin(const uint32 *origin, uint32 target[3]);
uint32 multiplayer_relative_bearing(uint32 owner, const SVECTOR *point, uint32 *angle_output);
uint32 multiplayer_wrap_angle(uint32 angle);
uint32 multiplayer_set_scene_bearing(uint32 owner, uint32 idx);
sint32 multiplayer_relative_heading(uint32 owner, uint32 target);
void multiplayer_snapshot_transform(uint32 owner);
uint32 multiplayer_step_actor_physics(uint32 object);
uint32 multiplayer_set_motion_impulse(uint32 value);
void multiplayer_clear_grounded(uint32 object);
void multiplayer_install_scaled_camera(uint32 object);
void multiplayer_actor_rot(uint32 owner, MATRIX *output);
void multiplayer_install_scaled_transform(const uint32 pos[3], const uint32 rot[3], const uint32 scale[3]);
void multiplayer_install_free_part_transform(ACTOR_PART *part);
void multiplayer_build_actor_matrix(uint32 owner);
void multiplayer_build_scaled_matrix(const uint32 pos[3], const uint32 rot[3], const uint32 scale[3], MATRIX *matrix);
void multiplayer_install_actor_matrix(uint32 owner);
SVECTOR *multiplayer_transform_model_point(struct ACTOR_PART *part, uint32 bone, SVECTOR *output);
void multiplayer_set_model_blend(MODEL_INSTANCE *playback, uint32 blend);
SVECTOR *multiplayer_model_slot(uint32 owner, const MODEL_INSTANCE *playback, uint32 bone, SVECTOR *output, const SVECTOR *offset, MATRIX *matrix);
void multiplayer_collect_contact_groups(void);
uint32 multiplayer_contact_distance(const SVECTOR *plane, const uint32 pos[3], uint32 height, uint32 radius);
void multiplayer_resolve_contact(const SVECTOR *plane, uint32 pos[3], const uint32 prev_pos[3], uint32 height, uint32 radius);
COLLISION_GROUP *multiplayer_contact_grp_near(uint32 x, uint32 z, uint32 radius, uint32 idx);
uint32 multiplayer_check_movement(uint32 owner, const SVECTOR *n, const uint32 prev_pos[3], uint32 *contact_output);

#endif
