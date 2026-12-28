#ifndef MOH_LEVEL_MODELS_H
#define MOH_LEVEL_MODELS_H

#include "psx.h"
#include "game_types.h"
#include "models.h"
#include "render.h"

const uint32 *level_clear_anim_conditions(uint32 owner, const uint32 *command);
const uint32 *level_set_stream_condition(uint32 owner, const uint32 *command);
const uint32 *level_anim_register_condition_alias(uint32 owner, const uint32 *command);
const uint32 *level_register_anim_condition(uint32 owner, const uint32 *command);
sint32 level_prepare_anim_table(SCENE_MATERIAL *material);
uint32 level_check_anim_conditions(uint32 player);
uint32 level_start_anim_stream(uint32 object, sint32 anim, uint32 force, uint32 channel);
void level_apply_root_motion(uint32 object);
void level_update_anim_streams(uint32 owner);
void level_advance_face_anim(uint32 anim_id);
void level_set_face_frame(uint32 anim_id, uint32 frame);
void level_reset_face_animations(void);
void level_load_face_animations(uint32 offset, uint32 count, uint32 idx);
sint32 level_prepare_vertex_anim(SCENE_MATERIAL *material);
uint32 level_model_depth_range(const MODEL_INSTANCE *playback, sint32 *depth_out, uint32 direct);
uint32 level_draw_model(MODEL_INSTANCE *playback, uint32 *ordering_table, uint32 buffer_idx, uint32 depth_bias, struct MODEL_ORDERING *local);
uint32 level_draw_cached_model(MODEL_INSTANCE *playback, uint32 *ordering_table, uint32 packet_idx, struct MODEL_ORDERING *local);
void level_decode_model_clips(SCENE_POSES *poses, const uint8 *model_data, uint32 bytes);
void level_decode_model_frames(SCENE_POSES *poses, const uint8 *model_data, uint32 bytes);
void level_decode_skeleton(SCENE_POSES *poses, const uint8 *model_data, uint32 bytes);
void level_decode_mesh_polygons(SCENE_POSES *poses, const uint8 *model_data, uint32 bytes);
void level_decode_mesh_vertices(SCENE_POSES *poses, const uint8 *model_data, uint32 bytes);
void level_decode_mesh_groups(SCENE_POSES *poses, const uint8 *model_data, uint32 bytes);
void level_relocate_material(SCENE_MATERIAL *material);
void level_release_model(MODEL_INSTANCE *playback, uint32 object, uint32 deferred);
uint32 level_bind_model(MODEL_INSTANCE *playback, uint32 material_id, uint32 flags, uint32 object);
uint32 level_initialize_model(MODEL_INSTANCE *playback, SCENE_MATERIAL *material, uint32 flags, uint32 object);
SCENE_MATERIAL *level_material_at(uint32 idx);
sint32 level_find_material(uint32 material_id);
void level_missing_clips(void);
void level_reset_desc_flags(void);
void level_reserve_trigger_lists(void);
sint32 level_reserve_routes(void);
void level_decode_spawn_lists(SCENE_DESCRIPTOR *desc, const uint8 *bsd, uint32 bytes);
void level_refresh_pose_once(uint32 object);
void level_transform_skeleton(MODEL_INSTANCE *playback, MODEL_WORK *work);

#endif
