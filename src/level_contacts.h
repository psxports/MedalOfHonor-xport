#ifndef MOH_LEVEL_CONTACTS_H
#define MOH_LEVEL_CONTACTS_H

#include "psx.h"
#include "actors.h"
#include "game_types.h"
#include "models.h"
#include "surfaces.h"

uint32 level_object_touch(uint32 owner, uint32 other);
void level_process_actor_contacts(uint32 head);
uint32 level_player_hit(uint32 owner, uint32 damage, uint32 other, uint32 desc_idx);
uint32 level_player_touch(uint32 object, uint32 other);
uint32 level_approximate_distance_xz(uint32 owner, uint32 target);
uint32 level_relative_bearing(uint32 owner, const SVECTOR *point, uint32 *angle_output);
uint32 level_set_scene_bearing(uint32 owner, uint32 idx);
sint32 level_relative_heading(uint32 owner, uint32 target);
uint32 level_abs(uint32 value);
sint32 level_approximate_distance(sint16 x, sint16 y, sint16 z);
sint32 level_wrap_angle(uint32 angle);
sint32 level_horizontal_distance(const uint32 origin[3], const uint32 target[3]);
void level_snapshot_transform(uint32 object);
uint32 level_step_actor_physics(uint32 object);
void level_clear_grounded(uint32 object);
void level_actor_rot(uint32 object, MATRIX *matrix);
void level_build_scaled_matrix(const uint32 pos[3], const uint32 rot[3], const uint32 scale[3], MATRIX *matrix);
void level_install_scaled_camera(uint32 object);
void level_build_actor_matrix(uint32 object);
void level_install_free_part_transform(ACTOR_PART *part);
void level_install_actor_matrix(uint32 object);
SVECTOR *level_transform_model_point(struct ACTOR_PART *part, uint32 bone, SVECTOR *output);
SVECTOR *level_model_slot(uint32 owner, const MODEL_INSTANCE *playback, uint32 bone, SVECTOR *output, const SVECTOR *offset, MATRIX *matrix);
void level_set_model_blend(MODEL_INSTANCE *playback, uint32 blend);
COLLISION_GROUP *level_contact_grp_near(uint32 x, uint32 z, uint32 radius, uint32 idx);
void level_collect_contact_groups(void);
void level_resolve_contact(const SVECTOR *plane, uint32 pos[3], const uint32 prev[3], uint32 height, uint32 radius);
sint32 level_check_movement(uint32 object, const SVECTOR *movement, const uint32 prev[3], uint32 *mode_out);
uint32 level_contact_distance(const SVECTOR *plane, const uint32 pos[3], uint32 height, uint32 radius);

#endif
