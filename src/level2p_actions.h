#ifndef MOH_LEVEL2P_ACTIONS_H
#define MOH_LEVEL2P_ACTIONS_H

#include "psx.h"
#include "models.h"
#include "scripts.h"

uint32 multiplayer_script_has_category(uint32 owner, SCENE_DESCRIPTOR *instance, uint32 category);
uint32 multiplayer_script_share_category(uint32 left_owner, SCENE_DESCRIPTOR *left_instance, uint32 right_owner, SCENE_DESCRIPTOR *right_instance, uint32 category);
void multiplayer_script_set_object_flags(uint32 flags, uint32 object);
void multiplayer_script_activate_instance(SCENE_DESCRIPTOR *instance);
void multiplayer_script_remove_actor(uint32 owner);
void multiplayer_apply_mission_command(uint32 command, uint32 operand);
void multiplayer_script_spawn_effect(uint32 owner, SCENE_DESCRIPTOR *instance, uint32 command);
uint32 multiplayer_script_play_voice(uint32 owner, SCENE_DESCRIPTOR *unused, uint32 command, uint32 bank, uint32 sample, uint32 pitch, uint32 pitch_random, uint32 volume, uint32 volume_random);
void multiplayer_script_stop_voice(uint32 channel);
void multiplayer_show_message(SCENE_DESCRIPTOR *unused_instance, uint32 unused_owner, uint32 text_id);
uint32 multiplayer_script_query_actor_flag(uint32 owner, uint32 instance, uint32 selector);
void multiplayer_set_objective(uint32 id, uint32 text_id);
void multiplayer_remove_objective(uint32 id);
void multiplayer_complete_objective(uint32 id);
void multiplayer_script_advance_face(uint32 id);
void multiplayer_script_set_face_frame(uint32 face_id, uint32 frame);
uint32 multiplayer_objective_complete(uint32 id);
uint32 multiplayer_script_test_actor_flag_zero(uint32 owner);
uint32 multiplayer_script_test_actor_flag_29(uint32 owner);
void multiplayer_command_register(const SCRIPT_MESSAGE *message, const SCRIPT_PROGRAM *handlers, uint32 handler_id);
void multiplayer_command_unregister(const SCRIPT_MESSAGE *message, const SCRIPT_PROGRAM *handlers);
void multiplayer_command_send(const SCRIPT_MESSAGE *message);
void multiplayer_command_send_to_receiver(const SCRIPT_MESSAGE *message);
void multiplayer_command_set_object_flags(const SCRIPT_MESSAGE *message);
void multiplayer_command_activate_instance(void);
void multiplayer_command_remove_actor(void);
void multiplayer_command_spawn_effect(const SCRIPT_MESSAGE *message);
void multiplayer_command_play_voice(const SCRIPT_MESSAGE *message);
void multiplayer_command_stop_voice(void);
void multiplayer_command_mission_command(void);
void multiplayer_command_query_actor_flag(void);
void multiplayer_command_set_objective(void);
void multiplayer_command_remove_objective(void);
void multiplayer_command_complete_objective(void);
void multiplayer_command_objective_complete(void);
void multiplayer_command_advance_face(void);
void multiplayer_command_set_face_frame(void);
void multiplayer_command_show_message(const SCRIPT_MESSAGE *message);
void multiplayer_command_has_category(void);
void multiplayer_command_share_category(void);
void multiplayer_notify_active_triggers(uint32 owner);
void multiplayer_check_actor_triggers(uint32 owner);

#endif
