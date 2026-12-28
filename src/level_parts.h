#ifndef MOH_LEVEL_PARTS_H
#define MOH_LEVEL_PARTS_H

#include "psx.h"
#include "actors.h"
#include "game_types.h"
#include "models.h"

void level_release_attached_models(uint32 owner);
uint32 level_step_detached_part(ACTOR_PART *flight, sint32 floor_limit);
void level_launch_detached_part(ACTOR_PART *flight, uint32 owner, sint32 speed, uint32 vertical_vel, uint32 lifetime, uint32 friction, uint32 unused, uint32 gravity, uint32 max_bounces, uint32 spin_range, uint32 flags);
void level_offset_tracer(uint32 owner, uint32 other);
void level_apply_impact_effect(uint32 owner, uint32 *effect_mode, uint32 bone);
void level_detach_actor_parts(uint32 owner, uint32 flags, uint32 bone);
void level_update_detached_parts(uint32 owner);
uint32 level_attach_models(uint32 object, const uint32 material_ids[4]);
void level_pose_actor_part(uint32 object, ACTOR_PART *part, uint32 bone);
void level_age_hidden_actor(uint32 object);
void level_draw_model_actor(uint32 object);
void level_draw_model_parts(uint32 owner);
void level_draw_actor_list(uint32 object);
uint32 level_create_rotating_actor(SCENE_DESCRIPTOR *trigger, SCENE_MATERIAL *material);
uint32 level_construct_model_actor(SCENE_DESCRIPTOR *trigger, SCENE_MATERIAL *material);

#endif
