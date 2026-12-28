#ifndef MOH_LEVEL2P_MESSAGES_H
#define MOH_LEVEL2P_MESSAGES_H

#include "psx.h"
#include "models.h"
#include "scripts.h"

void multiplayer_initialize_desc_events(void);
uint32 multiplayer_script_handler_idx(uint32 owner, SCENE_DESCRIPTOR *instance);
uint32 multiplayer_send_without_receiver(uint32 event, uint32 owner, SCENE_DESCRIPTOR *instance, uint32 payload);
uint32 multiplayer_process_message(void);
uint32 multiplayer_process_messages(void);
void multiplayer_send_direct_message(uint32 owner, SCENE_DESCRIPTOR *instance, uint32 event);
void multiplayer_send_initialize(uint32 owner, SCENE_DESCRIPTOR *instance);
void multiplayer_detach_handlers(uint32 owner, SCENE_DESCRIPTOR *instance);
uint32 multiplayer_create_handlers(void);
void multiplayer_release_handlers(void);
uint32 multiplayer_send_message(uint32 event, uint32 owner, SCENE_DESCRIPTOR *instance, uint32 payload, SCENE_DESCRIPTOR *receiver);
uint32 multiplayer_register_message(uint32 event, uint32 owner, SCENE_DESCRIPTOR *instance, uint32 filter, uint32 other_owner, SCENE_DESCRIPTOR *other_instance, uint32 category, uint32 code, uint32 handler_id);
uint32 multiplayer_unregister_message(uint32 event, uint32 owner, SCENE_DESCRIPTOR *instance, uint32 filter, uint32 other_owner, SCENE_DESCRIPTOR *other_instance, uint32 category);
void multiplayer_read_desc_property(uint32 owner, SCENE_DESCRIPTOR *instance, uint32 property);
void multiplayer_script_trace_disabled(void);
uint32 multiplayer_actor_missing_or_removed(uint32 object);
uint8 *multiplayer_script_variable_address(uint32 owner, SCENE_DESCRIPTOR *instance, uint32 offset);
uint32 multiplayer_initialize_scripts(void);
void multiplayer_release_scripts(void);
const SCRIPT_EVENT *multiplayer_script_handler_rec(uint32 idx, const SCRIPT_PROGRAM *program);
uint32 multiplayer_script_align_offset(uint32 offset, uint32 alignment);
void multiplayer_interpret_message(const SCRIPT_MESSAGE *message);

#endif
