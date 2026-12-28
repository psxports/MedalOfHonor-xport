#include "scripts.h"

#include <stdio.h>
#include <string.h>

#include "actors.h"
#include "arithmetic.h"
#include "diagnostics.h"
#include "game_main.h"
#include "level2p_actions.h"
#include "level2p_messages.h"
#include "level_actions.h"
#include "level_messages.h"
#include "models.h"

typedef struct
{
    uint32 entry, peer;
} SCRIPT_DOMAIN;

SCRIPT_STACK script_stack;
SCRIPT_QUEUE script_queue;
SCRIPT_HANDLERS script_handlers;
static const SCRIPT_DOMAIN script_domains[2] = {
    {0x800672E0, 0},
    {0x80062424, 1},
};

uint32 script_test_actor_flag(uint32 selector, uint32 owner, uint32 peer_overlay)
{
    if (active_module != peer_overlay + 1)
        runtime_error("Inactive script selector", selector);
    if (!peer_overlay)
    {
        if (selector == 0)
            return level_script_test_actor_flag_zero(owner);
        if (selector == 1)
            return level_script_test_actor_flag_29(owner);
    }
    else
    {
        if (selector == 0)
            return multiplayer_script_test_actor_flag_zero(owner);
        if (selector == 1)
            return multiplayer_script_test_actor_flag_29(owner);
    }
    runtime_error("Unknown script selector", selector);
}

void script_execute_command(uint32 command, const SCRIPT_MESSAGE *packet, const SCRIPT_PROGRAM *handlers, uint32 handler_id, uint32 peer_overlay)
{
    if (peer_overlay > 1 || active_module != peer_overlay + 1)
        runtime_error("Native message callback belongs to an inactive overlay", command);
    if (!peer_overlay)
    {
        switch (command)
        {
            case 4u:
                level_command_activate_instance();
                return;
            case 5u:
                level_command_remove_actor();
                return;
            case 20u:
                level_command_stop_voice();
                return;
            case 13u:
                level_command_mission_command();
                return;
            case 7u:
                level_command_query_actor_flag();
                return;
            case 14u:
                level_command_set_objective();
                return;
            case 15u:
                level_command_remove_objective();
                return;
            case 16u:
                level_command_complete_objective();
                return;
            case 17u:
                level_command_objective_complete();
                return;
            case 18u:
                level_command_advance_face();
                return;
            case 21u:
                level_command_set_face_frame();
                return;
            case 9u:
                level_command_has_category();
                return;
            case 10u:
                level_command_share_category();
                return;
        }
    }
    else
    {
        /* these callbacks never read, forward or retain their first argument */
        switch (command)
        {
            case 4u:
                multiplayer_command_activate_instance();
                return;
            case 5u:
                multiplayer_command_remove_actor();
                return;
            case 20u:
                multiplayer_command_stop_voice();
                return;
            case 13u:
                multiplayer_command_mission_command();
                return;
            case 7u:
                multiplayer_command_query_actor_flag();
                return;
            case 14u:
                multiplayer_command_set_objective();
                return;
            case 15u:
                multiplayer_command_remove_objective();
                return;
            case 16u:
                multiplayer_command_complete_objective();
                return;
            case 17u:
                multiplayer_command_objective_complete();
                return;
            case 18u:
                multiplayer_command_advance_face();
                return;
            case 21u:
                multiplayer_command_set_face_frame();
                return;
            case 9u:
                multiplayer_command_has_category();
                return;
            case 10u:
                multiplayer_command_share_category();
                return;
        }
    }
    if (!peer_overlay)
    {
        switch (command)
        {
            case 0u:
                level_command_register(packet, handlers, handler_id);
                return;
            case 1u:
                level_command_unregister(packet, handlers);
                return;
            case 2u:
                level_command_send(packet);
                return;
            case 12u:
                level_command_send_to_receiver(packet);
                return;
            case 3u:
                level_command_set_object_flags(packet);
                return;
            case 6u:
                level_command_spawn_effect(packet);
                return;
            case 19u:
                level_command_play_voice(packet);
                return;
            case 8u:
                level_command_show_message(packet);
                return;
            case 11u:
                level_command_copy_transform(packet);
                return;
        }
    }
    else
    {
        switch (command)
        {
            case 0u:
                multiplayer_command_register(packet, handlers, handler_id);
                return;
            case 1u:
                multiplayer_command_unregister(packet, handlers);
                return;
            case 2u:
                multiplayer_command_send(packet);
                return;
            case 12u:
                multiplayer_command_send_to_receiver(packet);
                return;
            case 3u:
                multiplayer_command_set_object_flags(packet);
                return;
            case 6u:
                multiplayer_command_spawn_effect(packet);
                return;
            case 19u:
                multiplayer_command_play_voice(packet);
                return;
            case 8u:
                multiplayer_command_show_message(packet);
                return;
        }
    }
    runtime_error("Unsupported native message callback target", command);
}

void message_send_direct(uint32 owner, SCENE_DESCRIPTOR *instance, uint32 event, uint32 peer_overlay)
{
    const SCRIPT_PROGRAM *program;
    const SCRIPT_EVENT *handler;
    uint32 sel, idx = 0, rec_event;
    SCRIPT_MESSAGE message = {0};
    if (!owner && !instance)
    {
        fputs("Msg_SendMessageDirectly: pObj and pTrig are NULL - failed!\n", stdout);
        return;
    }
    if (peer_overlay)
        sel = multiplayer_script_handler_idx(owner, instance);
    else
        sel = level_script_handler_idx(owner, instance);
    if (sel == 0xFFFFFFFF)
        return;
    program = script_program(sel);
    for (;;)
    {
        if (idx >= program->count)
            return;
        if (peer_overlay)
            handler = multiplayer_script_handler_rec(idx, program);
        else
            handler = level_script_handler_rec(idx, program);
        rec_event = handler->event;
        ++idx;
        if (rec_event == event)
            break;
    }
    message.code = program->file_offset + handler->offset;
    message.handles[0] = owner ? actor_slot_handle(registered_actor_slot(owner)) : 0;
    message.instances[0] = instance;
    script_interpret_message(&message, peer_overlay);
}

SCRIPT_OPERAND *script_operand(uint32 idx)
{
    if (idx >= 64)
        runtime_error("Invalid script operand index", idx);
    return &script_stack.operands[idx];
}

static uint32 script_packet_object(const SCRIPT_MESSAGE *packet, uint32 idx)
{
    return resolve_actor_handle(packet->handles[idx]);
}

static SCENE_DESCRIPTOR *script_packet_instance(const SCRIPT_MESSAGE *packet, uint32 idx)
{
    return packet->instances[idx];
}

static uint32 script_align(const SCRIPT_DOMAIN *domain, uint32 offset, uint32 alignment)
{
    return domain->peer ? multiplayer_script_align_offset(offset, alignment) : level_script_align_offset(offset, alignment);
}

static void script_trace_one(const SCRIPT_DOMAIN *domain, uint32 operand)
{
    if (domain->peer)
        multiplayer_script_trace_disabled();
    else
        level_script_trace_disabled();
}

static void script_trace_pair(const SCRIPT_DOMAIN *domain, uint32 branch_target, uint32 condition)
{
    if (domain->peer)
        multiplayer_script_trace_disabled();
    else
        level_script_trace_disabled();
}

static uint32 script_unsigned_float(uint32 integer)
{
    uint32 converted;
    if ((sint32)integer >= 0)
        return sdk_floatsisf_bits((sint32)integer);
    converted = sdk_floatsisf_bits((sint32)(integer & 1 | integer >> 1));
    return psx_float_bits(psx_float_value(converted) + psx_float_value(converted));
}

static uint32 script_float_arithmetic(uint32 opcode, uint32 left, uint32 right)
{
    if (opcode == 12)
        return psx_float_bits(psx_float_value(left) + psx_float_value(right));
    if (opcode == 13)
        return psx_float_bits(psx_float_value(left) - psx_float_value(right));
    if (opcode == 14)
        return __mulsf3PSX(left, right);
    return sdk_divsf3_bits(left, right);
}

static sint32 script_float_compare(uint32 opcode, uint32 left, uint32 right)
{
    if (opcode == 4)
        return script_float_not_equal(left, right);
    if (opcode == 8)
        return sdk_ltsf2_bits(left, right);
    if (opcode == 9)
        return sdk_gtsf2_bits(left, right);
    if (opcode == 10)
        return sdk_lesf2_bits(left, right);
    return sdk_gesf2_bits(left, right);
}

static void script_callback(const SCRIPT_DOMAIN *domain, uint32 command, const SCRIPT_MESSAGE *packet, const SCRIPT_PROGRAM *handlers, uint32 handler_id)
{
    if (!script_stack.commands_ready)
        runtime_error("Script commands not initialized", command);
    script_execute_command(command, packet, handlers, handler_id, domain->peer);
}

static const uint8 *script_instruction(const SCRIPT_PROGRAM *program, uint32 offset, uint32 size)
{
    uint32 idx = offset - program->first_instruction;
    if (idx >= program->len || size > program->len - idx)
        runtime_error("Invalid script instruction span", offset);
    return program->instructions + idx;
}

static uint16 script_branch_operand(const SCRIPT_PROGRAM *program, uint32 offset)
{
    uint16 target;
    memcpy(&target, script_instruction(program, offset, 2), 2);
    return target;
}

void script_interpret_message(const SCRIPT_MESSAGE *packet, uint32 peer_overlay)
{
    SCRIPT_PROGRAM *program;
    uint8 *variable = NULL;
    uint32 sel, base, offset, opcode, top, lower, pair, pair_bytes = 0;
    uint32 result_type = 0, result_value = 0, result_defined = 0;
    SCENE_DESCRIPTOR *trigger;
    uint32 src, kind, operand, actor, address, variable_bits, byte_literal, word_literal, literal_len, bit_enabled, stored_byte, truth, matched, condition, command, trace_operand;
    SCRIPT_OPERAND *entry, *upper;
    uint32 variable_bits_out, left, branch_target, right, trace_condition, supported;
    sint32 comparison;
    const SCRIPT_DOMAIN *domain = &script_domains[peer_overlay ? 1 : 0];

    actor = script_packet_object(packet, 0);
    trigger = script_packet_instance(packet, 0);
    sel = peer_overlay ? multiplayer_script_handler_idx(actor, trigger) : level_script_handler_idx(actor, trigger);
    if (sel == 0xFFFFFFFF)
        return;
    program = script_program(sel);
    script_stack.top = 0xFFFFFFFF;
    base = program->file_offset;
    offset = packet->code - base;
    for (;;)
    {
        opcode = *script_instruction(program, offset++, 1);
        switch (opcode)
        {
            case 0u:
                break;
            case 1u:
                top = script_stack.top;
                if ((sint32)top >= 0)
                    script_stack.top = top - 1;
                break;
            case 2u:
                script_stack.top += 1;
                src = *script_instruction(program, offset++, 1);
                if (src - 0xF4 < 12)
                {
                    kind = *script_instruction(program, offset++, 1);
                    if (src - 0xF7 < 3 || src >= 0xFD || kind - 0xF7 < 3 || kind >= 0xFD)
                        runtime_error("Unsupported extended script reference", src);
                    operand = *script_instruction(program, offset++, 1);
                    uint32 participant = src >= 0xFA ? src - 0xFA : src - 0xF4;
                    actor = script_packet_object(packet, participant);
                    trigger = participant < 2 ? script_packet_instance(packet, participant) : NULL;
                    if (kind == 16)
                    {
                        entry = script_operand(script_stack.top);
                        entry->kind = kind;
                        entry->value = src - 0xFA < 6 ? actor : script_desc_id(trigger);
                    }
                    else
                    {
                        if (peer_overlay)
                            multiplayer_read_desc_property(actor, trigger, operand);
                        else
                            level_read_desc_property(actor, trigger, operand);
                    }
                    break;
                }
                if (src - 0xF0 < 4)
                {
                    kind = *script_instruction(program, offset++, 1);
                    actor = script_packet_object(packet, 0);
                    trigger = script_packet_instance(packet, 0);
                    if (src == 0xF1 || src == 0xF3)
                        runtime_error("Unsupported extended script variable", src);
                    operand = *script_instruction(program, offset++, 1);
                    if (src < 0xF2)
                    {
                        variable = peer_overlay ? multiplayer_script_variable_address(actor, trigger, operand) : level_script_variable_address(actor, trigger, operand);
                    }
                    else
                    {
                        if (operand >= sizeof(program->variables))
                            runtime_error("Invalid program variable", operand);
                        variable = &program->variables[operand];
                    }
                    if (!variable)
                        runtime_error("Script variable without owner", operand);
                    if (kind && kind <= 9)
                    {
                        entry = script_operand(script_stack.top);
                        entry->kind = 11;
                        variable_bits = *variable;
                        if (kind < 9)
                            variable_bits = variable_bits >> (kind - 1 & 31) & 1u;
                        entry->value = variable_bits;
                    }
                    break;
                }
                if (src == 9)
                {
                    byte_literal = *script_instruction(program, offset++, 1);
                    script_trace_one(domain, byte_literal);
                    entry = script_operand(script_stack.top);
                    entry->kind = 11;
                    entry->value = byte_literal;
                }
                else if (src >= 10 && src <= 14)
                {
                    entry = script_operand(script_stack.top);
                    entry->kind = src;
                    offset = script_align(domain, offset, 4);
                    top = script_stack.top;
                    memcpy(&word_literal, script_instruction(program, offset, 4), 4);
                    offset += 4;
                    entry = script_operand(top);
                    entry->value = word_literal;
                }
                else if (src == 15)
                {
                    literal_len = *script_instruction(program, offset++, 1);
                    entry = script_operand(script_stack.top);
                    entry->kind = 15;
                    entry->literal = (const char *)script_instruction(program, offset, literal_len + 1);
                    if (entry->literal[literal_len])
                        runtime_error("Unterminated script literal", offset);
                    entry->value = base + offset;
                    offset += literal_len + 1;
                }
                else if (src == 16)
                {
                    entry = script_operand(script_stack.top);
                    entry->kind = 16;
                    offset = script_align(domain, offset, 4);
                    script_instruction(program, offset, 4);
                    address = base + offset;
                    offset += 4;
                    script_operand(script_stack.top)->value = address;
                }
                else
                {
                    return;
                }
                break;
            case 3u:
                src = *script_instruction(program, offset++, 1);
                if (src - 0xF0 < 4)
                {
                    kind = *script_instruction(program, offset++, 1);
                    actor = script_packet_object(packet, 0);
                    trigger = script_packet_instance(packet, 0);
                    if (src == 0xF1 || src == 0xF3)
                        runtime_error("Unsupported extended script variable", src);
                    operand = *script_instruction(program, offset++, 1);
                    if (src < 0xF2)
                    {
                        variable = peer_overlay ? multiplayer_script_variable_address(actor, trigger, operand) : level_script_variable_address(actor, trigger, operand);
                    }
                    else
                    {
                        if (operand >= sizeof(program->variables))
                            runtime_error("Invalid program variable", operand);
                        variable = &program->variables[operand];
                    }
                    if (!variable)
                        runtime_error("Script variable without owner", operand);
                    if (kind && kind < 9)
                    {
                        bit_enabled = script_operand(script_stack.top)->value;
                        operand = 1u << (kind - 1 & 31);
                        variable_bits_out = *variable;
                        variable_bits_out = bit_enabled ? variable_bits_out | operand : variable_bits_out & ~operand;
                        *variable = (uint8)variable_bits_out;
                    }
                    else if (kind == 9)
                    {
                        entry = script_operand(script_stack.top);
                        if (entry->kind == 10 || entry->kind == 11 || entry->kind == 14)
                        {
                            stored_byte = entry->kind == 14 ? sdk_fixunssfsi_bits(entry->value) : entry->value;
                            *variable = (uint8)stored_byte;
                        }
                    }
                }
                script_stack.top -= 1;
                break;
            case 5u:
                top = script_stack.top;
                lower = top - 1;
                entry = script_operand(lower);
                truth = entry->value;
                script_stack.top = lower;
                entry->kind = 11;
                if (truth)
                    truth = script_operand(top)->value != 0;
                entry->value = truth;
                break;
            case 6u:
                top = script_stack.top;
                lower = top - 1;
                entry = script_operand(lower);
                entry->kind = 11;
                truth = entry->value;
                script_stack.top = lower;
                if (!truth)
                    truth = script_operand(top)->value;
                entry->value = truth != 0;
                break;
            case 7u:
                entry = script_operand(script_stack.top);
                truth = entry->value;
                entry->kind = 11;
                entry->value = truth == 0;
                break;
            case 4u:
            case 8u:
            case 9u:
            case 10u:
            case 11u:
            case 12u:
            case 13u:
            case 14u:
            case 15u:
                top = script_stack.top;
                lower = top - 1;
                upper = script_operand(top);
                entry = script_operand(lower);

                pair_bytes = ((uint8)entry->kind) | (uint32)((uint8)upper->kind) << 8;
                pair = pair_bytes;
                matched = 0;
                supported = 0;
                if (pair == 0x0A0A || pair == 0x0A0B || pair == 0x0B0A || pair == 0x0B0B)
                {
                    if (pair != 0x0B0B)
                    {
                        top = script_stack.top;
                        upper = script_operand(top);
                        entry = script_operand(top - 1);
                    }
                    left = upper->value;
                    right = entry->value;
                    if (opcode >= 12)
                    {
                        result_type = pair == 0x0B0B ? 11 : 10;
                        if (opcode == 12)
                            result_value = left + right;
                        else if (opcode == 13)
                            result_value = left - right;
                        else if (opcode == 14)
                            result_value = left * right;
                        else if (pair == 0x0B0B)
                        {
                            if (!right)
                                runtime_error("Script unsigned division by zero", domain->entry);
                            result_value = left / right;
                        }
                        else
                        {
                            if (!right || left == 0x80000000 && right == 0xFFFFFFFF)
                            {
                                runtime_error("Script signed division trap", domain->entry);
                            }
                            result_value = (sint32)left / (sint32)right;
                        }
                        result_defined = 1;
                    }
                    else if (opcode == 4)
                        matched = left == right;
                    else if (pair == 0x0B0B)
                    {
                        if (opcode == 8)
                            matched = left < right;
                        if (opcode == 9)
                            matched = left > right;
                        if (opcode == 10)
                            matched = left <= right;
                        if (opcode == 11)
                            matched = left >= right;
                    }
                    else
                    {
                        if (opcode == 8)
                            matched = (sint32)left < (sint32)right;
                        if (opcode == 9)
                            matched = (sint32)left > (sint32)right;
                        if (opcode == 10)
                            matched = (sint32)left <= (sint32)right;
                        if (opcode == 11)
                            matched = (sint32)left >= (sint32)right;
                    }
                }
                else
                {
                    if (pair == 0x0A0E)
                    {
                        left = upper->value;
                        left = sdk_floatsisf_bits((sint32)left);
                        right = entry->value;
                        supported = 1;
                    }
                    else if (pair == 0x0B0E)
                    {
                        left = upper->value;
                        left = script_unsigned_float(left);
                        right = script_operand(script_stack.top - 1)->value;
                        supported = 1;
                    }
                    else if (pair == 0x0E0A)
                    {
                        right = entry->value;
                        right = sdk_floatsisf_bits((sint32)right);
                        left = upper->value;
                        supported = 1;
                    }
                    else if (pair == 0x0E0B)
                    {
                        right = entry->value;
                        right = script_unsigned_float(right);
                        left = upper->value;
                        supported = 1;
                    }
                    else if (pair == 0x0E0E)
                    {
                        left = upper->value;
                        right = entry->value;
                        supported = 1;
                    }
                    if (supported)
                    {
                        if (opcode >= 12)
                        {
                            result_type = 14;
                            result_value = script_float_arithmetic(opcode, left, right);
                            result_defined = 1;
                        }
                        else
                        {
                            comparison = script_float_compare(opcode, left, right);
                            if (opcode == 4)
                                matched = comparison == 0;
                            if (opcode == 8)
                                matched = comparison < 0;
                            if (opcode == 9)
                                matched = comparison > 0;
                            if (opcode == 10)
                                matched = comparison <= 0;
                            if (opcode == 11)
                                matched = comparison >= 0;
                        }
                    }
                    else if (opcode == 4 && pair == 0x0F0F)
                    {
                        matched = strcmp(upper->literal, entry->literal) == 0;
                    }
                    else if (opcode == 4 && pair == 0x1010)
                    {
                        matched = upper->value == entry->value;
                    }
                }
                script_stack.top -= 1;
                entry = script_operand(script_stack.top);
                if (opcode >= 12)
                {
                    if (!result_defined)
                        runtime_error("unproduced script arithmetic result", domain->entry);
                    /* unsupported pairs retain the last produced semantic result */
                    entry->kind = result_type;
                    entry->value = result_value;
                }
                else
                {
                    entry->kind = 11;
                    entry->value = matched;
                }
                break;
            case 16u:
                offset = script_align(domain, offset, 2);
                top = script_stack.top;
                branch_target = script_branch_operand(program, offset);
                trace_condition = script_operand(top)->value;
                script_trace_pair(domain, branch_target, trace_condition);
                top = script_stack.top;
                condition = script_operand(top)->value;
                script_stack.top = top - 1;
                if (!condition)
                    offset = branch_target;
                else
                    offset += 2;
                break;
            case 17u:
                offset = script_align(domain, offset, 2);
                offset = script_branch_operand(program, offset);
                script_trace_one(domain, offset);
                break;
            case 18u:
                command = *script_instruction(program, offset++, 1);
                script_callback(domain, command, packet, program, sel);
                break;
            case 19u:
                offset = script_align(domain, offset, 2);
                command = script_branch_operand(program, offset);
                offset += 2;
                script_callback(domain, command, packet, program, sel);
                break;
            case 20u:
                return;
            case 21u:
                script_stack.top += 1;
                entry = script_operand(script_stack.top);
                entry->kind = 11;
                entry->value = (uint32)program->variables[0] == 0;
                break;
            case 22u:
                program->variables[0] = 1;
                break;
            case 23u:
                kind = *script_instruction(program, offset++, 1);
                if (kind == 9)
                {
                    trace_operand = *script_instruction(program, offset++, 1);
                }
                else if (kind == 10 || kind == 11)
                {
                    offset = script_align(domain, offset, 4);
                    trace_operand = *script_instruction(program, offset, 1);
                    offset += 4;
                }
                else
                {
                    printf("Fatal Error: Invalid DataType(%d) for OP_DBG_LINENUM detected.\nDisassambly failed...\n", (int)kind);
                    return;
                }
                script_trace_one(domain, trace_operand);
                break;
            default:
                printf("Fatal Error: Invalid Opcode(%d) detected.\n", (int)opcode);
                return;
        }
    }
}

SCRIPT_PROGRAM *script_program(uint32 idx)
{
    if (!script_handlers.active || idx >= script_handlers.program_count || !script_handlers.programs[idx].file_offset)
        runtime_error("Invalid script program", idx);
    return &script_handlers.programs[idx];
}
