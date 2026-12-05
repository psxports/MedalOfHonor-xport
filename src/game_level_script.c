#include "psx.h"
#include "batch.h"
#include <string.h>
#include "game_draft_signatures.h"
#include "game_level_signatures.h"

uint32 sub_8005C210(uint32 owner, uint32 command, uint32 flags)
{
    uint32 operand, message;
    FUNCTION_MARKER(0x8005C210, "LEVEL.BIN");
    operand = r_u16(command);
    message = sub_8005D148(1, flags, operand, owner);
    sub_800662CC(message, owner, 0, 0);
    return command + 4;
}

typedef struct {
    uint32 data, index, values, objects, callbacks;
    uint32 trace_single, trace_conditional, error_type, error_opcode, entry, peer;
} SCRIPT_DOMAIN;

static const SCRIPT_DOMAIN script_domains[2] = {
    { 0x8009D5ACu, 0x8009D5A8u, 0x800AD260u, 0x8009D678u, 0x8009D5C0u,
      0x8003CC54u, 0x8003CCB0u, 0x8003CC58u, 0x8003CCC0u, 0x800672E0u, 0 },
    { 0x8009938Cu, 0x80099388u, 0x800ABAF8u, 0x80099460u, 0x800993A0u,
      0x8003CAB4u, 0x8003CB10u, 0x8003CAB8u, 0x8003CB20u, 0x80062424u, 1 }
};

static uint32 script_stack(const SCRIPT_DOMAIN *domain, uint32 index)
{
    return domain->values + index * 8u;
}

static uint32 script_packet_object(const SCRIPT_DOMAIN *domain, XportMemoryRef packet, uint32 index)
{
    uint32 handle;
    if (packet.kind == XPORT_MEMORY_REF_GUEST) handle = r_u32(packet.guest_address + 4u + index * 4u);
    else memcpy(&handle, (const uint8 *)packet.host_pointer + 4u + index * 4u, sizeof(handle));
    return handle ? r_u32(domain->objects + (handle & 0xFFFFu) * 4u) : 0u;
}

static uint32 script_packet_instance(XportMemoryRef packet, uint32 index)
{
    uint32 value;
    if (packet.kind == XPORT_MEMORY_REF_GUEST) return r_u32(packet.guest_address + 16u + index * 4u);
    memcpy(&value, (const uint8 *)packet.host_pointer + 16u + index * 4u, sizeof(value));
    return value;
}

static uint32 script_align(const SCRIPT_DOMAIN *domain, uint32 offset, uint32 alignment)
{
    return domain->peer ? sub_800645E0(offset, alignment) : sub_8006949C(offset, alignment);
}

static void script_trace_one(const SCRIPT_DOMAIN *domain, uint32 value)
{
    if (domain->peer) sub_8005F9A0(domain->trace_single, value);
    else sub_80064858(domain->trace_single, value);
}

static void script_trace_pair(const SCRIPT_DOMAIN *domain, uint32 first, uint32 second)
{
    if (domain->peer) sub_8005F9A0(domain->trace_conditional, first, second);
    else sub_80064858(domain->trace_conditional, first, second);
}

static uint32 script_unsigned_float(uint32 value)
{
    uint32 converted;
    if ((sint32)value >= 0) return sdk_floatsisf_bits((sint32)value);
    converted = sdk_floatsisf_bits((sint32)((value & 1u) | (value >> 1)));
    return psx_float_bits(psx_float_value(converted) + psx_float_value(converted));
}

static uint32 script_float_arithmetic(uint32 opcode, uint32 first, uint32 second)
{
    if (opcode == 12) return psx_float_bits(psx_float_value(first) + psx_float_value(second));
    if (opcode == 13) return psx_float_bits(psx_float_value(first) - psx_float_value(second));
    if (opcode == 14) return __mulsf3PSX(first, second);
    return sdk_divsf3_bits(first, second);
}

static sint32 script_float_compare(uint32 opcode, uint32 first, uint32 second)
{
    if (opcode == 4) return sub_8001D7B0(first, second);
    if (opcode == 8) return sdk_ltsf2_bits(first, second);
    if (opcode == 9) return sdk_gtsf2_bits(first, second);
    if (opcode == 10) return sdk_lesf2_bits(first, second);
    return sdk_gesf2_bits(first, second);
}

static void script_callback(const SCRIPT_DOMAIN *domain, uint32 callback, XportMemoryRef packet, uint32 handlers, uint32 handler_id)
{
    if (packet.kind == XPORT_MEMORY_REF_GUEST)
        draft_indirect_call(callback, packet.guest_address + 4u, handlers, handler_id);
    else {
        message_callback_native_view(callback, (uint8 *)packet.host_pointer + 4, handlers, handler_id, domain->peer);
    }
}

void message_interpret_refs_native(XportMemoryRef packet, uint32 peer_overlay)
{
    uint32 selected, base, offset, opcode, top, lower, pair, pair_bytes = 0u;
    uint32 pair_guest = 0u, pair_is_guest = 0u;
    uint32 result_type = 0u, result_value = 0u, result_defined = 0u;
    uint32 source, kind, operand, actor, trigger, address, entry, value;
    uint32 a, b, supported, callback;
    sint32 comparison;
    const SCRIPT_DOMAIN *domain = &script_domains[peer_overlay ? 1 : 0];

    actor = script_packet_object(domain, packet, 0);
    trigger = script_packet_instance(packet, 0);
    selected = peer_overlay ? sub_80061174(actor, trigger) : sub_8006602C(actor, trigger);
    if (selected == 0xFFFFFFFFu) return;
    base = r_u32(domain->data);
    w_u32(domain->index, 0xFFFFFFFFu);
    base += r_u32(base + selected * 4u + 8u);
    if (packet.kind == XPORT_MEMORY_REF_GUEST) value = r_u32(packet.guest_address);
    else memcpy(&value, packet.host_pointer, sizeof(value));
    offset = value - base;
    for (;;) {
        opcode = r_u8(base + offset++);
        switch (opcode) {
        case 0u:
            break;
        case 1u:
            top = r_u32(domain->index);
            if ((sint32)top >= 0) w_u32(domain->index, top - 1u);
            break;
        case 2u:
            top = r_u32(domain->index);
            w_u32(domain->index, top + 1u);
            source = r_u8(base + offset++);
            if (source - 0xF4u < 12u) {
                kind = r_u8(base + offset++);
                if (kind - 0xF7u < 3u || kind - 0xFDu < 3u) {
                    offset = script_align(domain, offset, 2u);
                    pair_guest = r_u8(base + offset);
                    pair_is_guest = 1u;
                    /* operand decoding: TODO explain the original byte-to-low-address indirection */
                    operand = r_u16(pair_guest);
                    offset += 2u;
                } else {
                    operand = r_u8(base + offset++);
                }
                actor = 0u;
                trigger = 0u;
                if (source >= 0xFAu) {
                    if (kind - 0xF7u < 3u || kind - 0xFDu < 3u) {
                        if (source >= 0xFDu)
                            actor = script_packet_object(domain, packet, source - 0xFDu);
                        if (source == 0xFDu) trigger = script_packet_instance(packet, 0);
                        if (source == 0xFEu) trigger = script_packet_instance(packet, 1);
                    } else {
                        if (source <= 0xFCu)
                            actor = script_packet_object(domain, packet, source - 0xFAu);
                        if (source == 0xFAu) trigger = script_packet_instance(packet, 0);
                        if (source == 0xFBu) trigger = script_packet_instance(packet, 1);
                    }
                } else {
                    if (kind - 0xF7u < 3u || kind - 0xFDu < 3u) {
                        if (source >= 0xF7u)
                            actor = script_packet_object(domain, packet, source - 0xF7u);
                        if (source == 0xF7u) trigger = script_packet_instance(packet, 0);
                        if (source == 0xF8u) trigger = script_packet_instance(packet, 1);
                    } else {
                        if (source <= 0xF6u)
                            actor = script_packet_object(domain, packet, source - 0xF4u);
                        if (source == 0xF4u) trigger = script_packet_instance(packet, 0);
                        if (source == 0xF5u) trigger = script_packet_instance(packet, 1);
                    }
                }
                if (kind == 16u) {
                    entry = script_stack(domain, r_u32(domain->index));
                    w_u32(entry, kind);
                    w_u32(entry + 4u, source - 0xFAu < 6u ? actor : trigger);
                } else {
                    if (peer_overlay) sub_8006107C(actor, trigger, operand);
                    else sub_80065F34(actor, trigger, operand);
                }
                break;
            }
            if (source - 0xF0u < 4u) {
                kind = r_u8(base + offset++);
                actor = script_packet_object(domain, packet, 0);
                trigger = script_packet_instance(packet, 0);
                if (source == 0xF1u || source == 0xF3u) {
                    offset = script_align(domain, offset, 2u);
                    pair_guest = r_u8(base + offset);
                    pair_is_guest = 1u;
                    /* operand decoding: TODO explain the original byte-to-low-address indirection */
                    operand = r_u16(pair_guest);
                    offset += 2u;
                } else {
                    operand = r_u8(base + offset++);
                }
                if (source < 0xF2u)
                    address = (peer_overlay ? sub_80061148(actor, trigger, operand) : sub_80066000(actor, trigger, operand));
                else
                    address = base + r_u32(base) * 4u + 4u + operand;
                if (kind && kind <= 9u) {
                    entry = script_stack(domain, r_u32(domain->index));
                    w_u32(entry, 11u);
                    value = r_u8(address);
                    if (kind < 9u) value = (value >> ((kind - 1u) & 31u)) & 1u;
                    w_u32(entry + 4u, value);
                }
                break;
            }
            if (source == 9u) {
                address = base + offset;
                script_trace_one(domain, r_u8(address));
                entry = script_stack(domain, r_u32(domain->index));
                w_u32(entry, 11u);
                w_u32(entry + 4u, r_u8(address));
                ++offset;
            } else if (source >= 10u && source <= 14u) {
                entry = script_stack(domain, r_u32(domain->index));
                w_u32(entry, source);
                offset = script_align(domain, offset, 4u);
                top = r_u32(domain->index);
                value = r_u32(base + offset);
                offset += 4u;
                entry = script_stack(domain, top);
                w_u32(entry + 4u, value);
            } else if (source == 15u) {
                address = base + offset++;
                entry = script_stack(domain, r_u32(domain->index));
                w_u32(entry, 15u);
                value = r_u8(address);
                w_u32(entry + 4u, base + offset);
                offset += value + 1u;
            } else if (source == 16u) {
                entry = script_stack(domain, r_u32(domain->index));
                w_u32(entry, 16u);
                offset = script_align(domain, offset, 4u);
                address = base + offset;
                offset += 4u;
                w_u32(script_stack(domain, r_u32(domain->index)) + 4u, address);
            } else {
                return;
            }
            break;
        case 3u:
            source = r_u8(base + offset++);
            if (source - 0xF0u < 4u) {
                kind = r_u8(base + offset++);
                actor = script_packet_object(domain, packet, 0);
                trigger = script_packet_instance(packet, 0);
                if (source == 0xF1u || source == 0xF3u) {
                    offset = script_align(domain, offset, 2u);
                    pair_guest = r_u8(base + offset);
                    pair_is_guest = 1u;
                    /* operand decoding: TODO explain the original byte-to-low-address indirection */
                    operand = r_u16(pair_guest);
                    offset += 2u;
                } else {
                    operand = r_u8(base + offset++);
                }
                if (source < 0xF2u)
                    address = (peer_overlay ? sub_80061148(actor, trigger, operand) : sub_80066000(actor, trigger, operand));
                else
                    address = base + r_u32(base) * 4u + 4u + operand;
                if (kind && kind < 9u) {
                    value = r_u32(script_stack(domain, r_u32(domain->index)) + 4u);
                    operand = 1u << ((kind - 1u) & 31u);
                    if (value) w_u8(address, r_u8(address) | operand);
                    else w_u8(address, r_u8(address) & ~operand);
                } else if (kind == 9u) {
                    entry = script_stack(domain, r_u32(domain->index));
                    value = r_u32(entry);
                    if (value == 10u || value == 11u)
                        w_u8(address, r_u8(entry + 4u));
                    else if (value == 14u) {
                        value = sdk_fixunssfsi_bits(r_u32(entry + 4u));
                        w_u8(address, value);
                    }
                }
            }
            w_u32(domain->index, r_u32(domain->index) - 1u);
            break;
        case 5u:
            top = r_u32(domain->index);
            lower = top - 1u;
            entry = script_stack(domain, lower);
            value = r_u32(entry + 4u);
            w_u32(domain->index, lower);
            w_u32(entry, 11u);
            if (value) value = r_u32(script_stack(domain, top) + 4u) != 0u;
            w_u32(entry + 4u, value);
            break;
        case 6u:
            top = r_u32(domain->index);
            lower = top - 1u;
            entry = script_stack(domain, lower);
            w_u32(entry, 11u);
            value = r_u32(entry + 4u);
            w_u32(domain->index, lower);
            if (!value) value = r_u32(script_stack(domain, top) + 4u);
            w_u32(entry + 4u, value != 0u);
            break;
        case 7u:
            top = r_u32(domain->index);
            entry = script_stack(domain, top);
            value = r_u32(entry + 4u);
            w_u32(entry, 11u);
            w_u32(entry + 4u, value == 0u);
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
            top = r_u32(domain->index);
            lower = top - 1u;
            address = script_stack(domain, top);
            entry = script_stack(domain, lower);
            a = r_u8(entry); b = r_u8(address);
            pair_bytes = a | (b << 8);
            pair = pair_is_guest ? r_u16(pair_guest) : pair_bytes;
            value = 0u;
            supported = 0u;
            if (pair == 0x0A0Au || pair == 0x0A0Bu || pair == 0x0B0Au || pair == 0x0B0Bu) {
                if (pair != 0x0B0Bu) {
                    top = r_u32(domain->index);
                    address = script_stack(domain, top);
                    entry = script_stack(domain, top - 1u);
                }
                a = r_u32(address + 4u);
                b = r_u32(entry + 4u);
                if (opcode >= 12u) {
                    result_type = pair == 0x0B0Bu ? 11u : 10u;
                    if (opcode == 12u) result_value = a + b;
                    else if (opcode == 13u) result_value = a - b;
                    else if (opcode == 14u) result_value = a * b;
                    else if (pair == 0x0B0Bu) {
                        if (!b) draft_fail_fast("Script unsigned division by zero", domain->entry);
                        result_value = a / b;
                    } else {
                        if (!b || (a == 0x80000000u && b == 0xFFFFFFFFu)) {
                            draft_fail_fast("Script signed division trap", domain->entry);
                        }
                        result_value = (sint32)a / (sint32)b;
                    }
                    result_defined = 1u;
                } else if (opcode == 4u) value = a == b;
                else if (pair == 0x0B0Bu) {
                    if (opcode == 8u) value = a < b;
                    if (opcode == 9u) value = a > b;
                    if (opcode == 10u) value = a <= b;
                    if (opcode == 11u) value = a >= b;
                } else {
                    if (opcode == 8u) value = (sint32)a < (sint32)b;
                    if (opcode == 9u) value = (sint32)a > (sint32)b;
                    if (opcode == 10u) value = (sint32)a <= (sint32)b;
                    if (opcode == 11u) value = (sint32)a >= (sint32)b;
                }
            } else {
                if (pair == 0x0A0Eu) {
                    a = r_u32(address + 4u);
                    a = sdk_floatsisf_bits((sint32)a);
                    b = r_u32(entry + 4u);
                    supported = 1u;
                } else if (pair == 0x0B0Eu) {
                    a = r_u32(address + 4u);
                    a = script_unsigned_float(a);
                    b = r_u32(script_stack(domain, r_u32(domain->index) - 1u) + 4u);
                    supported = 1u;
                } else if (pair == 0x0E0Au) {
                    b = r_u32(entry + 4u);
                    b = sdk_floatsisf_bits((sint32)b);
                    a = r_u32(address + 4u);
                    supported = 1u;
                } else if (pair == 0x0E0Bu) {
                    b = r_u32(entry + 4u);
                    b = script_unsigned_float(b);
                    a = r_u32(address + 4u);
                    supported = 1u;
                } else if (pair == 0x0E0Eu) {
                    a = r_u32(address + 4u);
                    b = r_u32(entry + 4u);
                    supported = 1u;
                }
                if (supported) {
                    if (opcode >= 12u) {
                        result_type = 14u;
                        result_value = script_float_arithmetic(opcode, a, b);
                        result_defined = 1u;
                    } else {
                        comparison = script_float_compare(opcode, a, b);
                        if (opcode == 4u) value = comparison == 0;
                        if (opcode == 8u) value = comparison < 0;
                        if (opcode == 9u) value = comparison > 0;
                        if (opcode == 10u) value = comparison <= 0;
                        if (opcode == 11u) value = comparison >= 0;
                    }
                } else if (opcode == 4u && pair == 0x0F0Fu) {
                    a = r_u32(address + 4u);
                    b = r_u32(entry + 4u);
                    value = strcmp_guest_pair_native(a, b) == 0;
                } else if (opcode == 4u && pair == 0x1010u) {
                    a = r_u32(address + 4u);
                    b = r_u32(entry + 4u);
                    value = a == b;
                }
            }
            top = r_u32(domain->index) - 1u;
            w_u32(domain->index, top);
            entry = script_stack(domain, top);
            if (opcode >= 12u) {
                if (!result_defined) draft_fail_fast("unproduced script arithmetic result", domain->entry);
                /* unsupported pairs retain the last produced semantic result */
                w_u32(entry, result_type);
                w_u32(entry + 4u, result_value);
            } else {
                w_u32(entry, 11u);
                w_u32(entry + 4u, value);
            }
            break;
        case 16u:
            offset = script_align(domain, offset, 2u);
            address = base + offset;
            top = r_u32(domain->index); a = r_u16(address);
            b = r_u32(script_stack(domain, top) + 4u);
            script_trace_pair(domain, a, b);
            top = r_u32(domain->index);
            value = r_u32(script_stack(domain, top) + 4u);
            w_u32(domain->index, top - 1u);
            if (!value) offset = r_u16(address);
            else offset += 2u;
            break;
        case 17u:
            offset = script_align(domain, offset, 2u);
            address = base + offset;
            script_trace_one(domain, r_u16(address));
            offset = r_u16(address);
            break;
        case 18u:
            value = r_u8(base + offset++);
            callback = r_u32(domain->callbacks + value * 4u);
            script_callback(domain, callback, packet, base, selected);
            break;
        case 19u:
            offset = script_align(domain, offset, 2u);
            value = r_u16(base + offset);
            offset += 2u;
            callback = r_u32(domain->callbacks + value * 4u);
            script_callback(domain, callback, packet, base, selected);
            break;
        case 20u:
            return;
        case 21u:
            top = r_u32(domain->index) + 1u;
            w_u32(domain->index, top);
            entry = script_stack(domain, top);
            w_u32(entry, 11u);
            value = r_u8(base + r_u32(base) * 4u + 4u);
            w_u32(entry + 4u, value == 0u);
            break;
        case 22u:
            w_u8(base + r_u32(base) * 4u + 4u, 1u);
            break;
        case 23u:
            kind = r_u8(base + offset++);
            if (kind == 9u) {
                value = r_u8(base + offset++);
            } else if (kind == 10u || kind == 11u) {
                offset = script_align(domain, offset, 4u);
                value = r_u8(base + offset);
                offset += 4u;
            } else {
                printf_integer_guest(domain->error_type, 86, kind);
                return;
            }
            script_trace_one(domain, value);
            break;
        default:
            printf_integer_guest(domain->error_opcode, 43, opcode);
            return;
        }
    }
}

void sub_800672E0(uint32 packet)
{
    FUNCTION_MARKER(0x800672E0u, "LEVEL.BIN");
    message_interpret_refs_native(xport_guest_ref(packet), 0);
}
