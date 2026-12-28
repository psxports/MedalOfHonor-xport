#ifndef MOH_LEVEL2P_ANIMATION_H
#define MOH_LEVEL2P_ANIMATION_H

#include "psx.h"

const uint32 *multiplayer_anim_retain_cursor(const uint32 *command);
const uint32 *multiplayer_turn_actor_around(uint32 owner, const uint32 *command);
const uint32 *multiplayer_anim_retain_cursor_alternate(const uint32 *command);
const uint32 *multiplayer_anim_jump(const uint32 *command);
const uint32 *multiplayer_anim_skip_word(const uint32 *command);
const uint32 *multiplayer_anim_clear_button_history(const uint32 *command);
const uint32 *multiplayer_anim_jump_alternate(const uint32 *command);
const uint32 *multiplayer_anim_skip_three_words(const uint32 *command);
const uint32 *multiplayer_anim_return(const uint32 *command);
const uint32 *multiplayer_anim_stop_secondary(uint32 owner, const uint32 *command);
const uint32 *multiplayer_anim_retain_voice_cursor(const uint32 *command);
const uint32 *multiplayer_anim_null_cursor(void);
const uint32 *multiplayer_anim_play_clip(uint32 owner, const uint32 *command);
const uint32 *multiplayer_anim_select_mask(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_anim_play_sound(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_set_acceleration(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_set_vel(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_add_vel(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_anim_move_xy(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_anim_switch(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_anim_configure_shapes(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_anim_set_actor_bits(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_anim_clear_actor_bits(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_anim_clear_grounded(uint32 owner, const uint32 *command);
const uint32 *multiplayer_anim_assign_property(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_anim_set_choice_threshold(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_anim_spawn_actor(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_anim_wait(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_anim_remove_actor(uint32 owner, const uint32 *command);
const uint32 *multiplayer_set_anim_vector0(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_set_anim_vector1(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_set_anim_byte_vector(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_anim_invoke_empty_hook(uint32 owner, const uint32 *command);
const uint32 *multiplayer_anim_set_blend(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_anim_force_switch(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_anim_roll_property(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_anim_roll_timed_property(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_write_actor_attribute(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_set_angular_vel(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_add_angular_vel(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_set_rot(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_add_rot(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_anim_find_actor(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_anim_actor_bearing(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_anim_call(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_scene_point_bearing(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_anim_start_secondary(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_anim_store_secondary(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_anim_probe_step(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_anim_set_target_actions(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_anim_set_target_frame_flags(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_anim_set_tint(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_anim_send_message(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_restore_script_transform(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_anim_test_model_entry(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_anim_pos_relative_to_target(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_anim_send_target_event(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_anim_branch(uint32 owner, const uint32 *command, uint32 flags);
uint32 multiplayer_anim_operand(uint32 operand_idx, uint32 flags, uint32 operand, uint32 owner);
const uint32 *multiplayer_anim_xor_property(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_anim_or_property(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_anim_and_property(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_anim_add(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_anim_subtract(uint32 owner, const uint32 *command, uint32 flags);
const uint32 *multiplayer_anim_multiply(uint32 owner, const uint32 *command, uint32 flags);
uint32 multiplayer_step_anim_command(const uint32 **cursor, uint32 owner, uint32 mode, uint32 layer);

#endif
