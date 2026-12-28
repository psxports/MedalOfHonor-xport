#ifndef MOH_SCRIPTS_H
#define MOH_SCRIPTS_H

#include "psx.h"
#include "models.h"

typedef struct
{
    uint16 event, offset;
} SCRIPT_EVENT;

typedef struct
{
    uint32 file_offset, count, first_instruction, len;
    uint8 variables[4];
    uint8 instructions[1712];
    SCRIPT_EVENT events[27];
} SCRIPT_PROGRAM;

typedef struct SCRIPT_HANDLER
{
    uint32 owner, filter, other_owner;
    SCENE_DESCRIPTOR *instance, *other_instance;
    uint32 category, code, handler_id;
    struct SCRIPT_HANDLER *next;
} SCRIPT_HANDLER;

typedef struct
{
    uint32 heap_reservation;
    uint32 active, event_count, program_count;
    SCRIPT_PROGRAM programs[167];
    SCRIPT_HANDLER *events[158], *available;
    SCRIPT_HANDLER pool[1024];
} SCRIPT_HANDLERS;

typedef struct SCRIPT_MESSAGE
{
    uint32 code, handles[3], event, handler_id;
    SCENE_DESCRIPTOR *instances[2];
} SCRIPT_MESSAGE;

typedef struct
{
    uint32 head, tail;
    SCRIPT_MESSAGE messages[128];
} SCRIPT_QUEUE;

typedef struct
{
    uint32 kind, value;
    const char *literal;
} SCRIPT_OPERAND;

typedef struct
{
    uint32 top, commands_ready;
    SCRIPT_OPERAND operands[64];
} SCRIPT_STACK;

extern SCRIPT_HANDLERS script_handlers;
extern SCRIPT_QUEUE script_queue;
extern SCRIPT_STACK script_stack;

uint32 script_test_actor_flag(uint32 selector, uint32 owner, uint32 peer_overlay);
void script_execute_command(uint32 command, const SCRIPT_MESSAGE *packet, const SCRIPT_PROGRAM *handlers, uint32 handler_id, uint32 peer_overlay);
void message_send_direct(uint32 owner, SCENE_DESCRIPTOR *instance, uint32 event, uint32 peer_overlay);
SCRIPT_OPERAND *script_operand(uint32 idx);
void script_interpret_message(const SCRIPT_MESSAGE *packet, uint32 peer_overlay);
SCRIPT_PROGRAM *script_program(uint32 idx);

#endif
