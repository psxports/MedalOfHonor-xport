#ifndef MOH_LEVEL_MESSAGES_H
#define MOH_LEVEL_MESSAGES_H

#include "psx.h"
#include "models.h"
#include "scripts.h"

uint32 level_create_handlers(void);
void level_release_handlers(void);
void level_initialize_desc_events(void);
uint32 level_process_messages(void);
uint32 level_process_message(void);
void level_send_initialize(uint32 object, SCENE_DESCRIPTOR *trigger);
uint32 level_unregister_message(uint32 event, uint32 owner, SCENE_DESCRIPTOR *instance, uint32 filter, uint32 other_owner, SCENE_DESCRIPTOR *other_instance, uint32 category);
void level_detach_handlers(uint32 owner, SCENE_DESCRIPTOR *instance);
uint32 level_send_message(uint32 event, uint32 owner, SCENE_DESCRIPTOR *instance, uint32 payload, SCENE_DESCRIPTOR *receiver);
uint32 level_send_without_receiver(uint32 message, uint32 actor, SCENE_DESCRIPTOR *trigger, uint32 sender);
uint32 level_script_handler_idx(uint32 object, SCENE_DESCRIPTOR *trigger);
uint32 level_register_message(uint32 event, uint32 owner, SCENE_DESCRIPTOR *instance, uint32 filter, uint32 other_owner, SCENE_DESCRIPTOR *other_instance, uint32 category, uint32 code, uint32 handler_id);
void level_send_direct_message(uint32 owner, SCENE_DESCRIPTOR *instance, uint32 event);
void level_read_desc_property(uint32 owner, SCENE_DESCRIPTOR *instance, uint32 property);
uint32 level_script_align_offset(uint32 offset, uint32 alignment);
uint32 level_initialize_scripts(void);
void level_release_scripts(void);
void level_script_trace_disabled(void);
uint32 level_actor_missing_or_removed(uint32 object);
uint8 *level_script_variable_address(uint32 object, SCENE_DESCRIPTOR *trigger, uint32 offset);
const SCRIPT_EVENT *level_script_handler_rec(uint32 idx, const SCRIPT_PROGRAM *program);
void level_interpret_message(const SCRIPT_MESSAGE *packet);

#endif
