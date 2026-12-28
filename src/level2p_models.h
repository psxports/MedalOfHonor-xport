#ifndef MOH_LEVEL2P_MODELS_H
#define MOH_LEVEL2P_MODELS_H

#include "psx.h"
#include "game_types.h"
#include "models.h"
#include "render.h"

const uint32 *multiplayer_clear_anim_conditions(uint32 owner, const uint32 *command);
const uint32 *multiplayer_set_stream_condition(uint32 owner, const uint32 *command);
const uint32 *multiplayer_anim_register_condition_alias(uint32 owner, const uint32 *command);
const uint32 *multiplayer_register_anim_condition(uint32 owner, const uint32 *command);
uint32 multiplayer_check_anim_conditions(uint32 owner);
uint32 multiplayer_start_anim_stream(uint32 owner, uint32 anim, uint32 enabled, uint32 mode);
void multiplayer_update_anim_streams(uint32 owner);
void multiplayer_apply_root_motion(uint32 owner);
sint32 multiplayer_prepare_anim_table(SCENE_MATERIAL *material);
void multiplayer_reset_face_animations(void);
void multiplayer_load_face_animations(uint32 offset, uint32 count, uint32 idx);
void multiplayer_advance_face_anim(uint32 anim_id);
void multiplayer_set_face_frame(uint32 anim_id, uint32 frame);
sint32 multiplayer_prepare_vertex_anim(SCENE_MATERIAL *resource);
uint32 multiplayer_draw_model(MODEL_INSTANCE *playback, uint32 *ordering_table, uint32 buffer_idx, uint32 depth_bias, struct MODEL_ORDERING *local);
uint32 multiplayer_draw_cached_model(MODEL_INSTANCE *playback, uint32 *ordering_table, uint32 packet_idx, struct MODEL_ORDERING *local);
uint32 multiplayer_model_depth_range(const MODEL_INSTANCE *playback, sint32 *minimum_output, uint32 direct);
void multiplayer_relocate_material(SCENE_MATERIAL *material);
void multiplayer_decode_model_clips(SCENE_POSES *poses, const uint8 *model_data, uint32 bytes);
void multiplayer_decode_model_frames(SCENE_POSES *poses, const uint8 *model_data, uint32 bytes);
void multiplayer_decode_skeleton(SCENE_POSES *poses, const uint8 *model_data, uint32 bytes);
void multiplayer_decode_mesh_polygons(SCENE_POSES *poses, const uint8 *model_data, uint32 bytes);
void multiplayer_decode_mesh_vertices(SCENE_POSES *poses, const uint8 *model_data, uint32 bytes);
void multiplayer_decode_mesh_groups(SCENE_POSES *poses, const uint8 *model_data, uint32 bytes);
void multiplayer_missing_clips(void);
SCENE_MATERIAL *multiplayer_material_at(uint32 idx);
sint32 multiplayer_find_material(uint32 material_id);
void multiplayer_release_model(MODEL_INSTANCE *playback, uint32 owner, uint32 mode);
uint32 multiplayer_initialize_model(MODEL_INSTANCE *playback, SCENE_MATERIAL *material, uint32 flags, uint32 object);
uint32 multiplayer_bind_model(MODEL_INSTANCE *playback, uint32 material_id, uint32 flags, uint32 object);
void multiplayer_decode_spawn_lists(SCENE_DESCRIPTOR *desc, const uint8 *bsd, uint32 bytes);
sint32 multiplayer_reserve_routes(void);
void multiplayer_reserve_trigger_lists(void);
void multiplayer_reset_desc_flags(void);
void multiplayer_refresh_pose_once(uint32 owner);
MODEL_ROTATION *multiplayer_decode_pose(const MODEL_INSTANCE *playback, uint32 anim, uint32 frame, MODEL_ROTATION *output);
void multiplayer_update_model_pose(MODEL_INSTANCE *playback);
void multiplayer_transform_skeleton(MODEL_INSTANCE *playback, MODEL_WORK *work);

#endif
