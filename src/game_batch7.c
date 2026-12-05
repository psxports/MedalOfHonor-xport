#include <string.h>
#include "batch.h"
#include "game_level2p_signatures.h"
#include "xport_trace.h"
#include "psx.h"

static uint32 level2p_rotation_word(const PsxGteSnapshot *snapshot, uint32 index)
{
    uint32 element = index * 2;
    if (index < 4) return (uint32)(uint16)snapshot->rotation.m[element / 3][element % 3]
        | ((uint32)(uint16)snapshot->rotation.m[(element + 1) / 3][(element + 1) % 3] << 16);
    if (index == 4) return (uint32)(sint32)snapshot->rotation.m[2][2];
    return (uint32)snapshot->translation[index - 5];
}

void level2p_sub_80041EE0(uint32 bank, uint32 choice, uint32 channel, uint32 left, uint32 right, uint32 parameter6, uint32 parameter7)
{
    uint32 bank_index, sample_index, table, value, product, base_pitch, random;
    uint32 cursor, index, offset = 0u, address, flags;
    sint32 sample_number, variation;
    FUNCTION_MARKER(0x80041EE0u, "LEVEL2P.BIN");
    bank_index = bank;
    sample_index = choice;
    sample_number = (sint32)choice;
    table = r_u32(0x8008D3CCu + (bank_index << 2) + 0x20u);
    value = r_u16(table + (sample_index << 1) + 2u);
    if (value < 13u) return;
    SpuSetVoiceVolume((sint32)channel, (sint16)(left & 0x7FFFu), (sint16)(right & 0x7FFFu));
    value = (uint32)(sint32)r_s16(0x8008D920u + (bank_index << 1) + (sample_index << 4));
    product = value * parameter6;
    base_pitch = (uint32)((sint32)product >> 16);
    product = base_pitch * parameter7;
    variation = (sint32)product >> 15;
    if (variation) {
        random = sub_8001552C();
        if (variation == -1 && random == 0x80000000u)
            draft_fail_fast("Original voice pitch division BREAK 0x1800", 0x80041FD4u);
        base_pitch += (uint32)((sint32)product >> 16) - (uint32)((sint32)random % variation);
    }
    SpuSetVoicePitch((sint32)channel, (uint16)base_pitch);
    if (sample_number >= 0) {
        cursor = r_u32(0x8008D3CCu + (bank_index << 2) + 0x20u);
        index = 0u;
        do {
            value = r_u16(cursor);
            ++index;
            offset += value << 3;
            cursor += 2u;
        } while ((sint32)index <= sample_number);
    }
    address = r_u32(0x8008D3CCu + (bank_index << 2));
    draft_missing_call(0x80015D38u, channel, address + offset);
    draft_missing_call(0x8001559Cu, channel, 0u, 0u, 0u, 3u, 15u, 1u, 1u, 3u);
    flags = r_u32(0x8008D2ACu);
    w_u32(0x8008D2ACu, flags | (1u << (channel & 31u)));
    w_u8(0x8008D3B4u + channel, 1u);
}

void sound_relative_position_peer_native(uint32 owner, uint32 position, XportMemoryRef output)
{
    uint32 state, handle, origin, first, second, third, x, y, z;
    uint16 input, dx, dy, dz;
    sint32 coordinate;
    state = r_u32(owner + 0x388);
    handle = r_u32(state + 12);
    origin = handle ? r_u32(0x80099460 + (handle & 0xFFFF) * 4) : 0;
    if (origin) {
        handle = r_u32(state + 12);
        origin = handle ? r_u32(0x80099460 + (handle & 0xFFFF) * 4) : 0;
    } else origin = owner;
    coordinate = r_s16(origin + 0x20E); input = r_u16(position); dx = (uint16)(input - coordinate);
    coordinate = r_s16(origin + 0x212); input = r_u16(position + 2); dy = (uint16)(input - coordinate);
    coordinate = r_s16(origin + 0x216); input = r_u16(position + 4); dz = (uint16)(input - coordinate);
    first = r_u32(state + 0x100); second = r_u32(state + 0x104);
    xport_gte_write_control(0, first); xport_gte_write_control(1, second);
    first = r_u32(state + 0x108); second = r_u32(state + 0x10C); third = r_u32(state + 0x110);
    xport_gte_write_control(2, first); xport_gte_write_control(3, second); xport_gte_write_control(4, third);
    xport_gte_write_control(5, 0); xport_gte_write_control(6, 0); xport_gte_write_control(7, 0);
    xport_gte_write_data(0, dx | ((uint32)dy << 16));
    /* vz0 discards the original word's unused upper half */
    xport_gte_write_data(1, dz);
    xport_gte_execute(0x486012);
    x = xport_gte_read_data(9); y = xport_gte_read_data(10); z = xport_gte_read_data(11);
    if (output.kind == XPORT_MEMORY_REF_GUEST) {
        w_u16(output.guest_address, x); w_u16(output.guest_address + 2, y); w_u16(output.guest_address + 4, z);
    } else {
        uint16 values[3] = { (uint16)x, (uint16)y, (uint16)z };
        memcpy(output.host_pointer, values, sizeof(values));
    }
}

void level2p_sub_80042BEC(uint32 owner, uint32 position, uint32 output)
{
    FUNCTION_MARKER(0x80042BEC, "LEVEL2P.BIN");
    sound_relative_position_peer_native(owner, position, xport_guest_ref(output));
}

sint32 level2p_sub_80042D90(sint32 distance, sint32 mode)
{
    uint32 multiplier, shift, correction, master;
    sint32 numerator, high, quotient, amount;
    sint64 product;
    FUNCTION_MARKER(0x80042D90, "LEVEL2P.BIN");
    if (distance < 256) distance = 256;
    numerator = (sint32)(((uint32)distance - 256) << 12);
    if (mode == 1) { multiplier = 0x84210843; shift = 12; }
    else if (mode == 2) { multiplier = 0xEA0EA0EB; shift = 13; }
    else if (mode == 3) { multiplier = 0xD20D20D3; shift = 13; }
    else { multiplier = 0x4BDA12F7; shift = 11; }
    product = (sint64)numerator * (sint32)multiplier;
    high = (sint32)(product >> 32);
    correction = (uint32)high;
    if (mode == 1 || mode == 2 || mode == 3) correction += (uint32)numerator;
    quotient = ((sint32)correction >> shift) - (numerator >> 31);
    amount = 4096 - quotient;
    if (amount <= 0) amount = 0;
    master = r_u8(0x8008FCDE);
    return (sint32)((uint32)amount * master) >> 7;
}

void sound_pan_peer_refs_native(uint32 channel, XportMemoryRef left_out, XportMemoryRef right_out, sint32 mode)
{
    sint16 first[3], second[3];
    uint32 depth, base, camera, record, first_word, second_word, stream;
    uint16 output;
    sint32 x, y, z, temporary, distance[2], first_volume, second_volume, scale;
    depth = r_u32(0x80099100); base = 0x80099104 + depth;
    first_word = xport_gte_read_control(0); second_word = xport_gte_read_control(1);
    w_u32(base, first_word); w_u32(base + 4, second_word);
    first_word = xport_gte_read_control(2); second_word = xport_gte_read_control(3);
    w_u32(base + 8, first_word); w_u32(base + 12, second_word);
    first_word = xport_gte_read_control(4); second_word = xport_gte_read_control(5);
    w_u32(base + 16, first_word); w_u32(base + 20, second_word);
    first_word = xport_gte_read_control(6); second_word = xport_gte_read_control(7);
    camera = r_u32(0x80099418);
    w_u32(base + 24, first_word); w_u32(base + 28, second_word);
    w_u32(0x80099100, depth + 32);
    record = 0x8008D46C + channel * 52;
    sound_relative_position_peer_native(camera, record, xport_host_ref(first));
    camera = r_u32(0x8009941C);
    sound_relative_position_peer_native(camera, record, xport_host_ref(second));
    depth = r_u32(0x80099100) - 32; base = 0x80099104 + depth;
    second_word = r_u32(base + 4); w_u32(0x80099100, depth);
    first_word = r_u32(base);
    xport_gte_write_control(0, first_word); xport_gte_write_control(1, second_word);
    second_word = r_u32(base + 12); first_word = r_u32(base + 8);
    xport_gte_write_control(2, first_word); xport_gte_write_control(3, second_word);
    second_word = r_u32(base + 20); first_word = r_u32(base + 16);
    xport_gte_write_control(4, first_word); xport_gte_write_control(5, second_word);
    second_word = r_u32(base + 28); first_word = r_u32(base + 24);
    xport_gte_write_control(6, first_word); xport_gte_write_control(7, second_word);
    for (stream = 0; stream < 2; ++stream) {
        x = stream ? second[0] : first[0]; y = stream ? second[1] : first[1]; z = stream ? second[2] : first[2];
        if (x < 0) x = -x;
        if (y < 0) y = -y;
        if (z < 0) z = -z;
        if (x < y) { temporary = x; x = y; y = temporary; }
        if (x < z) { temporary = x; x = z; z = temporary; }
        distance[stream] = x + ((y + z) >> 2);
    }
    first_volume = level2p_sub_80042D90(distance[0], mode) >> 1;
    second_volume = level2p_sub_80042D90(distance[1], mode) >> 1;
    if (!r_u8(0x8008FCE3)) {
        if (second_volume < first_volume) second_volume = first_volume;
        else first_volume = second_volume;
    }
    scale = r_s16(0x8008D456 + channel * 52);
    second_volume = second_volume * scale / 4096;
    first_volume = first_volume * scale / 4096;
    output = (uint16)((uint32)first_volume << 6);
    if (left_out.kind == XPORT_MEMORY_REF_GUEST) w_u16(left_out.guest_address, output);
    else memcpy(left_out.host_pointer, &output, sizeof(output));
    output = (uint16)((uint32)second_volume << 6);
    if (right_out.kind == XPORT_MEMORY_REF_GUEST) w_u16(right_out.guest_address, output);
    else memcpy(right_out.host_pointer, &output, sizeof(output));
}

void level2p_sub_80042E9C(uint32 channel, uint32 left, uint32 right, sint32 mode)
{
    FUNCTION_MARKER(0x80042E9C, "LEVEL2P.BIN");
    sound_pan_peer_refs_native(channel, xport_guest_ref(left), xport_guest_ref(right), mode);
}

void sub_80053EF0(uint32 entry, uint32 group)
{
    uint32 descriptor, frame, offset, index = 0, source, indices, bank, destination, value;
    FUNCTION_MARKER(0x80053EF0, "LEVEL2P.BIN");
    descriptor = r_u32(entry); frame = r_u32(entry + 0xC);
    offset = frame * r_u16(descriptor + 0x12) * 10;
    while (index < r_u16(descriptor + 0x12))
    {
        indices = r_u32(entry + 4); source = r_u32(entry + 8) + offset;
        bank = r_u32(0x80094C7C + (group << 8));
        value = r_u16(indices + (index << 1));
        destination = bank + r_u32(bank + 0x10) + (value << 4);
        w_u16(destination + 6, r_u16(source));
        w_u16(destination + 0xA, r_u16(source + 4));
        w_u16(destination + 0xE, r_u16(source + 8));
        w_u16(destination + 0xC, r_u16(source + 6));
        ++index; value = r_u16(source + 2); offset += 10;
        w_u16(destination + 8, value);
    }
}

void level2p_sub_80069AF0(uint32 data, uint32 parameter2, uint32 parameter3, uint32 parameter4, uint32 parameter5, uint32 parameter6, uint32 parameter7, uint32 parameter8, uint32 parameter9, uint32 parameter10, uint32 parameter11, uint32 parameter12, uint32 parameter13, uint32 parameter14, uint32 parameter15, uint32 parameter16, uint32 parameter17, uint32 parameter18, uint32 parameter19, uint32 parameter20, uint32 parameter21, uint32 parameter22, uint32 parameter23, uint32 parameter24, uint32 parameter25, uint32 parameter26, uint32 parameter27, uint32 parameter28, uint32 parameter29, uint32 parameter30)
{
    uint32 index, cursor, high;
    FUNCTION_MARKER(0x80069AF0, "LEVEL2P.BIN");
    if (!(parameter2 & 7)) parameter2 = 2;
    w_u32(data, parameter2);
    w_u16(data + 0x49C, parameter4);
    w_u16(data + 0x49E, parameter5);
    w_u16(data + 0x4A0, parameter6);
    w_u16(data + 0x4A4, parameter8);
    w_u16(data + 0x4A6, parameter9);
    w_u16(data + 0x4A8, parameter10);
    w_u16(data + 0x4AA, parameter8);
    w_u16(data + 0x4AC, parameter9);
    w_u16(data + 0x4AE, parameter10);
    w_u16(data + 0x4B0, parameter11);
    w_u16(data + 0x4B2, parameter12);
    w_u16(data + 0x4B4, parameter13);
    w_u16(data + 0x4B6, parameter11);
    w_u16(data + 0x4B8, parameter12);
    w_u16(data + 0x4BA, parameter13);
    w_u16(data + 0x4BC, parameter14);
    w_u16(data + 0x4BE, parameter15);
    w_u16(data + 0x4C0, parameter16);
    w_u16(data + 0x4C2, parameter14);
    w_u16(data + 0x4C4, parameter15);
    w_u16(data + 0x4C6, parameter16);
    w_u16(data + 0x4A2, parameter7);
    w_u32(data + 0x4C8, parameter17);
    w_u16(data + 0x4D0, parameter19);
    w_u16(data + 0x4D2, parameter20);
    w_u32(data + 0x4E0, parameter21);
    w_u32(data + 0x4CC, parameter18);
    w_u32(data + 0x4E4, parameter22);
    w_u32(data + 0x4E8, parameter23);
    w_u32(data + 0x4EC, parameter21);
    w_u32(data + 0x4F0, parameter22);
    w_u32(data + 0x4F4, parameter23);
    if (parameter21 || parameter23) w_u32(data, r_u32(data) | 0x10);
    high = (uint32)((sint32)parameter25 >> 16);
    w_u32(data + 0x4FC, parameter25);
    w_u32(data + 0x4F8, parameter24);
    w_u32(data + 0x4D4, parameter26);
    w_u16(data + 0x4DC, parameter28);
    w_u16(data + 0x4DE, parameter29);
    w_u32(data + 0x4D8, parameter27);
    w_u16(data + 0x500, high * high);
    cursor = data + 0x464;
    for (index = 0; index < 20; index++, cursor -= 0x38) w_u32(cursor, 0);
    w_u16(data + 0x504, parameter3);
    w_u16(data + 0x502, 0);
    w_u32(data + 4, 0);
    w_u32(data + 8, 0);
    w_u32(data + 0xC, 0);
    w_u32(data + 0x10, 0);
    w_u32(data + 0x14, 0);
    w_u32(data + 0x18, 0);
    w_u8(data + 0x506, parameter30);
}


uint32 level2p_sub_80066934(uint32 flags, uint32 extra_bytes, uint32 resource_id,
    uint32 resource_arg, uint32 count72, uint32 count120, uint32 count28, uint32 material)
{
    uint32 size, object, cursor, kind, index;
    uint32 found;
    FUNCTION_MARKER(0x80066934, "LEVEL2P.BIN");
    if (resource_id != 0xFFFFFFFF && material == 0) {
        found = level2p_sub_80065BF8(resource_id);
        if ((sint32)found < 1) return 0;
        material = level2p_sub_80065BB8(found);
    }
    size = extra_bytes + ((flags & 5) ? 0x480 : 0x3D0);
    if ((flags & 2) && resource_id != 0xFFFFFFFF) count72 = r_u16(material + 0xBE);
    size += count72 * 72 + count28 * 28 + count120 * 120;
    kind = r_u32(material + 0xFC);
    if (kind == 0x1402 || kind == 0x1405) object = 0;
    else object = sub_80036DA0(size, 1);
    if (!object) return 0;
    level2p_sub_80068AE8(object, object);
    cursor = object + 0x3D0;
    w_u32(object + 0x390, 0xFFFF); w_u32(object + 0x394, 0);
    w_u32(object + 0x398, 0xFFFF); w_u32(object + 0x39C, 0);
    if (extra_bytes) {
        w_u32(object + 0x388, cursor);
        cursor += extra_bytes;
    } else w_u32(object + 0x388, 0);
    if (flags & 5) {
        w_u32(object + 0x100, cursor);
        cursor += 0xB0;
    } else w_u32(object + 0x100, 0);
    if (count72) {
        w_u32(object + 0x304, cursor);
        cursor += count72 * 72;
    } else w_u32(object + 0x304, 0);
    if (count28) {
        w_u32(object + 0x300, cursor);
        cursor += count28 * 28;
        w_u16(object + 0x2EE, count28);
    } else {
        w_u32(object + 0x300, 0); w_u16(object + 0x2EE, 0);
    }
    for (index = 0; index < 2; ++index) {
        if (count120) {
            w_u32(object + 0x124 + index * 0x74, cursor);
            cursor += count120 * 60;
            w_u32(object + 0x1EC, count120);
        } else {
            w_u32(object + 0x124 + index * 0x74, 0);
            w_u32(object + 0x1EC, 0);
        }
    }
    level2p_sub_800666C4(object);
    if (resource_id == 0xFFFFFFFF || ((flags & 5) &&
        level2p_sub_80065C9C(r_u32(object + 0x100), material, resource_arg, object))) {
        w_u32(object + 0x38C, 0);
        return object;
    }
    sub_80036E44(object);
    return 0;
}

uint32 level2p_sub_800688DC(uint32 data, uint32 instance)
{
    uint32 owner, model;
    sint32 animation;
    FUNCTION_MARKER(0x800688DC, "LEVEL2P.BIN");
    owner = level2p_sub_8005CA84(instance, data);
    if (!owner) return 0;
    model = r_u32(owner + 0x100);
    if (model && r_u32(model + 8))
    {
        sub_8006591C(owner);
        model = r_u32(r_u32(owner + 0x100) + 8);
        animation = r_s16(model + 0x94);
        if (animation >= 0)
        {
            level2p_sub_8003F764(owner, animation, 1, 0);
            level2p_sub_8003FC00(owner);
        }
    }
    return owner;
}

uint32 level2p_sub_800828C0(uint32 instance, uint32 data, uint32 id)
{
    uint32 current, object, selector;
    FUNCTION_MARKER(0x800828C0, "LEVEL2P.BIN");
    current = level2p_sub_80087870();
    object = r_u32(instance + 4);
    selector = (uint32)(sint32)r_s16(object + 0x34);
    if (selector == 100 || current + 1 == selector) return level2p_sub_80082518(object, data, id);
    return 0;
}




void level2p_sub_80068AE8(uint32 owner, uint32 value)
{
    uint32 index, generation, handle, current;
    FUNCTION_MARKER(0x80068AE8, "LEVEL2P.BIN");
    index = r_u32(0x8009945C);
    if (index < 256)
    {
        w_u32(0x80099460 + (index << 2), value);
        generation = r_u32(0x80099458) + 1;
        w_u32(0x80099458, generation);
        w_u32(0x80099860 + (index << 2), generation);
        handle = level2p_sub_80068A40(owner, index, generation);
        current = r_u32(0x8009945C);
        w_u32(value, handle);
        w_u32(0x80099C60 + (current << 2), 0);
        w_u32(0x8009945C, current + 1);
    }
    else
    {
        for (index = 0; index < 256; index++)
        {
            if (!r_u32(0x80099460 + (index << 2)))
            {
                generation = r_u32(0x80099458) + 1;
                w_u32(0x80099460 + (index << 2), value);
                w_u32(0x80099458, generation);
                w_u32(0x80099860 + (index << 2), generation);
                handle = level2p_sub_80068A40(owner, index, generation);
                w_u32(value, handle);
                w_u32(0x80099C60 + (index << 2), 0);
                break;
            }
        }
    }
    /* original copies the value even when all slots are occupied */
    w_u32(owner, r_u32(value));
}

void sub_8005A940(uint32 owner)
{
    uint32 remaining, cursor;
    FUNCTION_MARKER(0x8005A940, "LEVEL2P.BIN");
    cursor = owner + 0xE8;
    for (remaining = 40; remaining; --remaining) {
        w_u32(cursor, 0);
        cursor -= 4;
    }
    w_u32(owner + 0xEC, 0);
}

void level2p_sub_800666C4(uint32 owner)
{
    uint32 model, index, field;
    FUNCTION_MARKER(0x800666C4, "LEVEL2P.BIN");
    w_u32(owner + 8, 0);
    w_u32(owner + 0xC, 0);
    w_u32(owner + 0x10, 0);
    w_u32(owner + 0x18, 0);
    w_u32(owner + 0x28, 0);
    w_u32(owner + 0x3BC, 0xFFFFFFFF);
    level2p_sub_80068A04(owner + 0x2C, 0);
    level2p_sub_80068A04(owner + 0x30, 0);
    model = r_u32(owner + 0x100);
    w_u32(owner + 0xF4, 0x640000);
    w_u32(owner + 0x294, 1);
    w_u32(owner + 0x290, 1);
    w_u32(owner + 0xF8, 0);
    w_u32(owner + 0x298, 0);
    w_u32(owner + 0x36C, 0);
    w_u32(owner + 0x370, 0);
    w_u32(owner + 0x374, 0);
    w_u32(owner + 0x378, 0);
    w_u32(owner + 0x37C, 0);
    w_u32(owner + 0x380, 0);
    w_u32(owner + 0x384, 0);
    w_u32(owner + 0x20C, 0);
    w_u32(owner + 0x210, 0);
    w_u32(owner + 0x214, 0);
    w_u32(owner + 0x228, 0);
    w_u32(owner + 0x22C, 0);
    w_u32(owner + 0x230, 0);
    w_u32(owner + 0x270, 0x10000);
    w_u32(owner + 0x274, 0x10000);
    w_u32(owner + 0x278, 0x10000);
    w_u32(owner + 0x218, 0);
    w_u32(owner + 0x21C, 0);
    w_u32(owner + 0x220, 0);
    w_u32(owner + 0x200, 0);
    w_u32(owner + 0x204, 0);
    w_u32(owner + 0x1FC, 0);
    if (model)
    {
        w_u16(r_u32(owner + 0x100) + 0x5C, 0xFFFF);
        w_u16(r_u32(owner + 0x100) + 0x5E, 0);
        w_u16(r_u32(owner + 0x100) + 0x62, 0xFFFF);
        w_u16(r_u32(owner + 0x100) + 0x64, 0);
        w_u16(r_u32(owner + 0x100) + 0x3E, 0);
        w_u32(r_u32(owner + 0x100) + 8, 0);
    }
    field = owner;
    for (index = 0; index < 2; index++, field += 0x74)
    {
        w_u32(field + 0x114, 0);
        w_u16(field + 0x11E, 0xFFFF);
        w_u32(field + 0x104, 0);
        w_u32(field + 0x108, 0);
        w_u32(field + 0x10C, 0);
        w_u32(field + 0x110, 0);
        w_u16(field + 0x122, 0);
        w_u32(field + 0x114, 0);
        w_u16(field + 0x120, 0);
        w_u16(field + 0x11C, 0xFFFF);
    }
    w_u32(owner + 0x288, 1);
    w_u32(owner + 0x28C, 1);
    w_u32(owner + 0x284, 1);
    w_u32(owner + 0x24C, 0);
    w_u32(owner + 0x250, 0);
    w_u32(owner + 0x254, 0);
    w_u32(owner + 0x1F4, 0);
    w_u16(owner + 0x36, 0);
    w_u16(owner + 0x2DC, 0);
    w_u16(owner + 0x2DA, 0);
    w_u16(owner + 0x2D8, 0);
    w_u16(owner + 0x2E4, 0);
    w_u16(owner + 0x2E2, 0);
    w_u16(owner + 0x2E0, 0);
    w_u16(owner + 0x2E8, 100);
    w_u16(owner + 0x2EC, 0);
    w_u32(owner + 0x2D4, 0);
    sub_8005A940(owner);
    w_u8(owner + 0x2A0, 64);
    w_u8(owner + 0x2A1, 64);
    w_u8(owner + 0x2A2, 64);
    w_u16(owner + 0x2A4, 128);
    w_u16(owner + 0x2A6, 128);
    w_u16(owner + 0x2A8, 128);
    w_u16(owner + 0x2AC, 4096);
    w_u16(owner + 0x2AE, 4096);
    w_u16(owner + 0x2B0, 4096);
    w_u32(owner + 0x224, 0x10000);
    w_u16(owner + 0x2B4, 0);
    w_u16(owner + 0x2B6, 0);
    w_u16(owner + 0x2B8, 0);
    w_u16(owner + 0x2BC, 0);
    w_u16(owner + 0x2BE, 0);
    w_u16(owner + 0x2C0, 0);
    w_u16(owner + 0x2C4, 0);
    w_u16(owner + 0x2C6, 0);
    w_u16(owner + 0x2C8, 0);
    w_u16(owner + 0x2CC, 0);
    w_u16(owner + 0x2CE, 0);
    w_u16(owner + 0x2D0, 0);
    w_u32(owner + 0x44, 0);
    w_u32(owner + 0x48, 0);
    w_u32(owner + 0x3C, 0);
    w_u32(owner + 0x40, 0);
    w_u32(owner + 0x38, 0);
    w_u32(owner + 0x3A0, 0);
    w_u16(owner + 0x2EA, 0xFFFF);
    w_u16(owner + 0x3CC, 100);
    w_u16(owner + 0x3CE, 0xFFFF);
}

uint32 level2p_sub_8005CA84(uint32 instance, uint32 data)
{
    FUNCTION_MARKER(0x8005CA84, "LEVEL2P.BIN");
    if (r_u32(data + 0xFC) == 0x1776) return sub_8005AAA4(instance, data);
    return 0;
}

uint32 sub_8005AAA4(uint32 instance, uint32 data)
{
    uint32 resource, owner, identifier, value, counter, intensity, model;
    FUNCTION_MARKER(0x8005AAA4, "LEVEL2P.BIN");
    resource = r_u32(instance + 4);
    identifier = r_u32(data);
    owner = level2p_sub_80066934(3, 0, identifier, 0x157, 0, 10, 6, data);
    if (!owner) return 0;
    value = r_u32(data + 0xFC);
    w_u32(owner + 0x14, 0x88214051);
    w_u32(owner + 12, 0x03008400);
    w_u32(owner + 16, 0x00044030);
    w_u32(owner + 8, value);
    value = r_s16(resource + 0x5E);
    counter = r_u8(0x80096191);
    w_u32(owner + 0x294, value);
    w_u32(owner + 0x290, value);
    intensity = r_u8(resource + 0x5C);
    w_u8(0x80096191, counter + 1);
    w_u32(owner + 0x36C, 0x8005AA78);
    w_u32(owner + 0x370, 0x80065698);
    w_u32(owner + 0x384, 0x8006543C);
    model = r_u32(owner + 0x100);
    w_u16(owner + 0x2EC, 0);
    w_u8(owner + 0x35, counter);
    w_u32(owner + 0x374, 0);
    w_u32(owner + 0x378, 0);
    w_u32(owner + 0xF0, intensity << 16);
    w_u32(owner + 0xF4, intensity << 16);
    model = r_u32(model + 8);
    level2p_sub_8004B2AC(owner, model + 0x44, model + 0x7C, 0xFFFFFFFF);
    w_u16(owner + 0x36, 0);
    sub_8006591C(owner);
    level2p_sub_8004DFBC(owner);
    return owner;
}

void sub_8005AA78(uint32 owner)
{
    FUNCTION_MARKER(0x8005AA78, "LEVEL2P.BIN");
    level2p_sub_8003FF0C(owner);
    level2p_sub_8003FC00(owner);
}

void sub_8006543C(uint32 owner)
{
    uint32 model;
    FUNCTION_MARKER(0x8006543C, "LEVEL2P.BIN");
    model = r_u32(owner + 0x100);
    if (model) level2p_sub_800665BC(model, owner, 2);
    sub_800653D8(owner);
}

void sub_800653D8(uint32 owner)
{
    uint32 data;
    FUNCTION_MARKER(0x800653D8, "LEVEL2P.BIN");
    sub_80061740(owner, 0);
    data = r_u32(owner + 0x38C);
    if (data) sub_80036E44(data);
    sub_80088FA8(owner, 2);
}



void level2p_sub_8004B2AC(uint32 owner, uint32 lower, uint32 upper, uint32 padding)
{
    uint32 template[42], low[2], high[2], values[2];
    uint32 copied, index, face, destination, axis, side, value;
    uint32 address, alignment, left, right, word, shift;
    sint16 width[3];
    sint32 difference, component, maximum, half;
    FUNCTION_MARKER(0x8004B2AC, "LEVEL2P.BIN");
    copied = padding != 0xFFFFFFFFu;
    for (index = 0; index < 42; ++index) template[index] = r_u32(0x8003A238u + index * 4);
    w_u16(owner + 0x2EE, 6);
    for (axis = 0; axis < 3; ++axis)
    {
        difference = r_s16(upper + axis * 2);
        component = r_s16(lower + axis * 2);
        difference -= component;
        if (difference < 0) difference = -difference;
        width[axis] = (sint16)difference;
    }
    if (copied)
    {
        for (side = 0; side < 2; ++side)
        {
            for (word = 0; word < 2; ++word)
            {
                address = (side ? upper : lower) + word * 4;
                alignment = address & 3;
                left = r_masked_u32((address + 3) & ~3u, (1u << (((address + 3) & 3) + 1)) - 1);
                right = r_masked_u32(address & ~3u, (15u << alignment) & 15);
                value = alignment ? (right >> (alignment * 8)) | (left << ((4 - alignment) * 8)) : right;
                if (side) high[word] = value;
                else low[word] = value;
            }
        }
        half = (sint32)padding >> 1;
        if (width[0] < width[2])
        {
            width[0] = (sint16)((uint32)(sint32)width[0] + padding);
            low[0] = (low[0] & 0xFFFF0000u) | ((low[0] - (uint32)half) & 0xFFFF);
            high[0] = (high[0] & 0xFFFF0000u) | ((high[0] + (uint32)half) & 0xFFFF);
        }
        else if (width[0] != width[2])
        {
            width[2] = (sint16)((uint32)(sint32)width[2] + padding);
            low[1] = (low[1] & 0xFFFF0000u) | ((low[1] - (uint32)half) & 0xFFFF);
            high[1] = (high[1] & 0xFFFF0000u) | ((high[1] + (uint32)half) & 0xFFFF);
        }
    }
    maximum = width[1];
    if (maximum <= width[0]) maximum = width[0];
    if (maximum <= width[2]) maximum = width[2];
    w_u16(owner + 0x2E8, (uint32)((maximum + 30) >> 1));
    for (axis = 0; axis < 3; ++axis)
    {
        value = copied ? (uint16)(low[axis >> 1] >> ((axis & 1) * 16)) : r_u16(lower + axis * 2);
        w_u16(owner + 0x2D8 + axis * 2, value + (uint32)(width[axis] >> 1));
    }
    for (face = 0; face < 6; ++face)
    {
        destination = r_u32(owner + 0x300) + face * 28;
        for (index = 0; index < 7; ++index) w_u32(destination + index * 4, template[face * 7 + index]);
    }
    for (face = 0; face < 6; ++face)
    {
        axis = face < 2 ? 1 : (face < 4 ? 0 : 2);
        side = face & 1;
        if (copied) difference = (sint16)((side ? high[axis >> 1] : low[axis >> 1]) >> ((axis & 1) * 16));
        else difference = r_s16((side ? upper : lower) + axis * 2);
        destination = r_u32(owner + 0x300);
        if (difference < 0) difference = -difference;
        w_u16(destination + face * 28 + 10, (uint32)difference - 1);
    }
    for (side = 0; side < 2; ++side)
    {
        if (copied)
        {
            values[0] = side ? high[0] : low[0];
            values[1] = side ? high[1] : low[1];
        }
        else
        {
            for (word = 0; word < 2; ++word)
            {
                address = (side ? upper : lower) + word * 4;
                alignment = address & 3;
                left = r_masked_u32((address + 3) & ~3u, (1u << (((address + 3) & 3) + 1)) - 1);
                right = r_masked_u32(address & ~3u, (15u << alignment) & 15);
                values[word] = alignment ? (right >> (alignment * 8)) | (left << ((4 - alignment) * 8)) : right;
            }
        }
        for (word = 0; word < 2; ++word)
        {
            destination = owner + 0x2F0 + side * 8 + word * 4;
            address = destination + 3;
            shift = (3 - (address & 3)) * 8;
            w_masked_u32(address & ~3u, values[word] >> shift, (1u << ((address & 3) + 1)) - 1);
            alignment = destination & 3;
            w_masked_u32(destination & ~3u, values[word] << (alignment * 8), (15u << alignment) & 15);
        }
    }
}


void level2p_sub_800665BC(uint32 model, uint32 owner, uint32 mode)
{
    uint32 index, offset, flags, data, kind, allocation;
    FUNCTION_MARKER(0x800665BC, "LEVEL2P.BIN");
    if (!model) return;
    if (owner && r_u16(owner + 0x36))
    {
        index = 0;
        offset = 0;
        do
        {
            data = r_u32(owner + 0x304);
            allocation = r_u32(data + offset + 0x3C);
            index++;
            level2p_sub_800665BC(allocation, 0, 2);
            offset += 72;
        } while ((sint32)index < (sint32)r_u16(owner + 0x36));
    }
    flags = r_u32(model + 4);
    if (flags & 8)
    {
        data = r_u32(model + 8);
        w_u32(model + 4, flags & 0xFFFFFFF7);
        w_u32(data + 0x1C, 0);
    }
    /* recursive zero-owner calls retain the original read at guest address 8 */
    kind = r_u32(owner + 8);
    if (kind == 0x1402 || kind == 0x1405) return;
    allocation = r_u32(model);
    if (allocation) sub_80088FA8(r_u32(model), mode);
    w_u32(model, 0);
}

void sub_80088FA8(uint32 allocation, uint32 kind)
{
    uint32 count, entry;
    FUNCTION_MARKER(0x80088FA8, "LEVEL2P.BIN");
    if (!kind)
    {
        sub_80036E44(allocation);
        return;
    }
    count = r_u32(0x8009EBC8);
    entry = 0x8009EBCC + (count << 3);
    w_u32(entry, allocation);
    w_u32(entry + 4, kind);
    w_u32(0x8009EBC8, count + 1);
}

uint32 sub_8004E288(uint32 player, uint32 mask, uint32 edge, uint32 inverted)
{
    uint32 held, previous;
    FUNCTION_MARKER(0x8004E288, "LEVEL2P.BIN");
    held = r_u32(0x8008FE5C + (player << 2)) & mask;
    if (inverted)
    {
        if (!edge) return held == 0;
        if (held) return 0;
        previous = r_u32(0x8008FE64 + (player << 2)) & mask;
        return previous != 0;
    }
    if (!edge) return held == mask;
    if (held != mask) return 0;
    previous = r_u32(0x8008FE64 + (player << 2)) & mask;
    return (previous ^ mask) != 0;
}

uint32 level2p_script_step_native(XportMemoryRef cursor, uint32 owner, uint32 state, uint32 frame, uint32 mode, uint32 layer)
{
    uint32 descriptor, instruction, word, handler, next;
    w_u32(0x8009617C, frame);
    w_u32(0x8009618C, state);
    w_u32(0x80096188, 0);
    w_u32(0x80096178, mode);
    descriptor = r_u32(state + 0x10);
    w_u32(0x80096180, layer);
    w_u32(0x80096184, descriptor);
    if (cursor.kind == XPORT_MEMORY_REF_GUEST) instruction = r_u32(cursor.guest_address);
    else memcpy(&instruction, cursor.host_pointer, sizeof(instruction));
    word = r_u32(instruction);
    handler = r_u32(0x80095E00 + (word >> 24) * 12);
    next = script_command_dispatch_native(handler, owner, instruction, (word >> 16) & 0xFF, 1);
    if (cursor.kind == XPORT_MEMORY_REF_GUEST) w_u32(cursor.guest_address, next);
    else memcpy(cursor.host_pointer, &next, sizeof(next));
    return r_u32(0x80096188);
}

uint32 sub_8005A9C8(uint32 cursor, uint32 owner, uint32 state, uint32 frame, uint32 mode, uint32 layer)
{
    FUNCTION_MARKER(0x8005A9C8, "LEVEL2P.BIN");
    return level2p_script_step_native(xport_guest_ref(cursor), owner, state, frame, mode, layer);
}

uint32 level2p_sub_8003FF0C(uint32 owner)
{
    uint32 matched = 0, controller = 0, value, flags, stream, state, model_state, index, offset;
    uint32 entry, conditions, edge, mask, held, cursor, opcode, target;
    FUNCTION_MARKER(0x8003FF0C, "LEVEL2P.BIN");
    if (r_u32(owner + 0xC) & 1) controller = r_u8(r_u32(owner + 0x388) + 0x726);
    if (r_s32(owner + 0x44) > 0) {
        flags = r_u32(owner + 0x38); value = r_u32(owner + 0x44);
        w_u32(owner + 0x38, flags & 0xFFFFF9FF); w_u32(owner + 0x44, value - 1);
    }
    if (r_s32(owner + 0x48) > 0) {
        flags = r_u32(owner + 0x38); value = r_u32(owner + 0x48);
        w_u32(owner + 0x38, flags & 0xFFE7FE1F); w_u32(owner + 0x48, value - 1);
    }
    for (stream = 0; stream < 2; ++stream) {
        state = owner + 0x104 + stream * 116;
        if (!r_u32(state + 16)) continue;
        model_state = r_u32(owner + 0x100) + 0x5C;
        offset = 0;
        for (index = 0; index < r_u32(owner + 0x1EC); ++index, offset += 60) {
            entry = r_u32(state + 32) + offset;
            conditions = r_u32(entry);
            if (!conditions) {
                if (matched) break;
                continue;
            }
            edge = (r_u32(entry + 4) & 0xC0) != 0;
            if ((conditions & 1) && !sub_8004E288(controller, r_u32(entry + 8), edge, 0)) continue;
            if ((conditions & 2) && edge) {
                entry = r_u32(state + 32) + offset;
                mask = r_u32(entry + 12);
                held = r_u32(0x8008FE5C + controller * 4) & mask;
                if (held) continue;
                if (!(r_u32(0x8008FE64 + controller * 4) & mask)) continue;
            }
            if (conditions & 4) {
                entry = r_u32(state + 32) + offset;
                mask = r_u32(entry + 16); value = r_u32(owner + 0x38);
                if ((mask & value) != mask) continue;
            }
            if (conditions & 8) {
                entry = r_u32(state + 32) + offset;
                value = r_u32(owner + 0x38); mask = r_u32(entry + 20);
                if (mask & value) continue;
            }
            if (conditions & 0x10) {
                entry = r_u32(state + 32) + offset;
                mask = r_u32(entry + 24); value = r_u32(owner + 0x3C);
                if ((mask & value) != mask) continue;
            }
            if (conditions & 0x20) {
                entry = r_u32(state + 32) + offset;
                value = r_u32(owner + 0x3C); mask = r_u32(entry + 28);
                if (mask & value) continue;
            }
            if (conditions & 0x40) {
                entry = r_u32(state + 32) + offset;
                mask = r_u32(entry + 32); value = r_u32(owner + 0x40);
                if ((mask & value) != mask) continue;
            }
            if (conditions & 0x80) {
                entry = r_u32(state + 32) + offset;
                value = r_u32(owner + 0x40); mask = r_u32(entry + 36);
                if (mask & value) continue;
            }
            entry = r_u32(state + 32) + offset;
            cursor = entry + 40;
            opcode = r_u8(entry + 43);
            if (opcode == 0x26) {
                target = r_u32(state + 16);
                value = r_u16(entry + 40);
                target = r_u32(target + 12);
                w_u16(state + 24, 0xFFFF); w_u16(state + 28, 0); w_u16(state + 30, 0);
                w_u32(state + 20, target + (value << 2));
            } else if (opcode != 0x38) {
                level2p_script_step_native(xport_host_ref(&cursor), owner, state, model_state, 0, stream);
            }
            matched = 1;
            break;
        }
    }
    return matched;
}


uint32 level2p_sub_8003F764(uint32 owner, uint32 animation, uint32 enabled, uint32 mode)
{
    uint32 instance, geometry, descriptor, state, mask, accepted = 0;
    uint32 source, destination, bytes, count, capacity, index, offset;
    uint32 words[2], word, address, shift, upper, lower;
    sint32 selected = (sint16)animation;
    FUNCTION_MARKER(0x8003F764, "LEVEL2P.BIN");
    instance = r_u32(owner + 0x100);
    geometry = r_u32(instance + 8);
    descriptor = r_u32(geometry + 0xB8) + (uint32)selected * 16;
    if (selected < 0) return 0;
    state = owner + mode * 116 + 0x104;
    if (!enabled) {
        mask = r_u32(descriptor);
        if (mask & r_u32(state + 4)) {
            w_u32(state + 16, descriptor);
            w_u16(state + 26, (uint16)animation);
            w_u32(state + 20, r_u32(descriptor + 12));
            instance = r_u32(owner + 0x100);
            accepted = 1;
            if (!r_u32(instance + 0x74)) {
                destination = r_u32(instance + 0x30);
                bytes = (uint32)r_u16(instance + 0x3C) * 8;
                source = r_u32(instance + 0x2C);
                draft_missing_call(0x800154EC, destination, source, bytes);
            } else {
                for (word = 0; word < 2; ++word) {
                    address = instance + 0x98 + word * 4;
                    upper = r_u32((address + 3) & 0xFFFFFFFC);
                    lower = r_u32(address & 0xFFFFFFFC);
                    shift = (address & 3) * 8;
                    words[word] = shift ? (upper << (32 - shift)) | (lower >> shift) : lower;
                }
                for (word = 0; word < 2; ++word) {
                    address = instance + 0xA0 + word * 4 + 3;
                    shift = (3 - (address & 3)) * 8;
                    address &= 0xFFFFFFFC;
                    if (shift) w_u32(address, (r_u32(address) & (0xFFFFFFFF << (32 - shift))) | (words[word] >> shift));
                    else w_u32(address, words[word]);
                    address = instance + 0xA0 + word * 4;
                    shift = (address & 3) * 8;
                    address &= 0xFFFFFFFC;
                    if (shift) w_u32(address, (r_u32(address) & (0xFFFFFFFF >> (32 - shift))) | (words[word] << shift));
                    else w_u32(address, words[word]);
                }
                instance = r_u32(owner + 0x100);
                source = r_u32(instance + 0x88);
                if (source) {
                    bytes = (uint32)r_u16(instance + 0x72) * 8;
                    destination = r_u32(instance + 0x8C);
                    draft_missing_call(0x800154EC, destination, source, bytes);
                }
            }
            w_u16(r_u32(owner + 0x100) + 0x3E, 4);
            w_u16(r_u32(owner + 0x100) + 0x40, 0xFFFF);
        } else if (!(mask & r_u32(state)) &&
            ((mask & r_u32(state + 8)) || (mask & r_u32(state + 12)) || r_u32(state + 16))) {
            return 0;
        }
    }
    if (!accepted) {
        w_u32(state + 16, descriptor);
        w_u16(state + 26, (uint16)animation);
        w_u32(state + 20, r_u32(descriptor + 12));
        w_u16(r_u32(owner + 0x100) + 0x3E, 0);
    }
    w_u32(owner + 0x1FC, 0);
    w_u32(state, 0); w_u32(state + 4, 0xFFFFFFFF);
    w_u32(state + 8, 0); w_u32(state + 12, 0);
    w_u32(owner + 0x28C, r_u32(owner + 0x288));
    index = 0; offset = 0;
    if (!mode) {
        sub_8004D148(owner, 0xFFFFFFFF, -1, -1, -1);
        instance = r_u32(owner + 0x100);
        geometry = r_u32(instance + 8);
        count = r_u32(geometry + 0xB0);
        if (count) {
            capacity = r_u32(owner + 0x1EC);
            if (capacity < count) {
                bytes = capacity * 60;
                destination = r_u32(state + 32);
                source = r_u32(geometry + 0xB4);
                draft_missing_call(0x800154EC, destination, source, bytes);
                goto animation_reset_counters;
            }
            bytes = count * 60;
            destination = r_u32(state + 32);
            source = r_u32(geometry + 0xB4);
            draft_missing_call(0x800154EC, destination, source, bytes);
            index = count; offset = bytes;
        }
    }
    while (index < r_u32(owner + 0x1EC)) {
        destination = r_u32(state + 32);
        ++index;
        w_u32(destination + offset, 0);
        offset += 60;
    }
animation_reset_counters:
    w_u16(state + 24, 0xFFFF);
    w_u16(state + 28, 0); w_u16(state + 30, 0);
    return 1;
}

void level2p_sub_8003FC00(uint32 owner)
{
    uint32 model, stream, state, cursor, frame, value, current_model, done, depth, base, length;
    uint32 random, product, high, asset, choices, entry, index, selected;
    sint32 countdown, threshold, current_frame, hold, percentage;
    sint64 wide;
    sint16 identity;
    FUNCTION_MARKER(0x8003FC00, "LEVEL2P.BIN");
    model = r_u32(owner + 0x100);
    for (stream = 0; stream < 2; ++stream)
    {
        state = owner + 0x104 + stream * 0x74;
        if (!r_u32(state + 0x10))
        {
            if (!stream) level2p_sub_8003F764(owner, 0, 0, 0);
            continue;
        }
        cursor = r_u32(state + 0x14);
        countdown = r_s16(state + 0x1C);
        value = r_u16(state + 0x1C);
        frame = model + 0x5C;
        if (countdown > 0)
        {
            w_u16(state + 0x1C, value - 1);
            continue;
        }
        threshold = r_s16(state + 0x18);
        current_frame = r_s16(frame + 2);
        value = r_u16(frame + 2);
        if (current_frame < threshold)
        {
            w_u16(frame + 2, value + 1);
            current_model = r_u32(owner + 0x100);
            hold = r_s16(current_model + 0x3E);
            value = r_u16(current_model + 0x3E);
            if (hold > 0) w_u16(current_model + 0x3E, value - 1);
            w_u16(state + 0x1C, 0);
            level2p_sub_8003F508(owner);
            continue;
        }
        w_u16(state + 0x18, 0xFFFF);
        done = 0;
        while (!done)
        {
            depth = r_s16(state + 0x1E);
            if (!depth) base = r_u32(r_u32(state + 0x10) + 0xC);
            else base = r_u32(state + ((depth - 1) << 4) + 0x2C);
            depth = r_s16(state + 0x1E);
            if (!depth) length = r_u16(r_u32(state + 0x10) + 0xA);
            else length = r_u16(state + ((depth - 1) << 4) + 0x30);
            if (((sint32)(cursor - base) >> 2) >= (sint32)length)
            {
                w_u32(owner + 0x114 + stream * 0x74, 0);
                w_u16(owner + 0x11E + stream * 0x74, 0xFFFF);
                current_model = r_u32(owner + 0x100);
                w_u16(current_model + 0x5C, 0xFFFF);
                current_model = r_u32(owner + 0x100);
                w_u16(current_model + 0x5E, 0);
                if (stream) break;
                selected = 0;
                random = sub_8001552C();
                product = random * 100;
                wide = (sint64)(sint32)product * -2147418109;
                asset = r_u32(model + 8);
                choices = r_u16(asset + 0xBC);
                high = (uint64)wide >> 32;
                percentage = ((sint32)(high + product) >> 14) - ((sint32)product >> 31);
                if (choices)
                {
                    entry = r_u32(asset + 0xB8);
                    for (index = 0; index < choices; ++index, entry += 16)
                    {
                        if (percentage < r_u16(entry + 4))
                        {
                            level2p_sub_8003F764(owner, (sint16)index, 0, 0);
                            selected = 1;
                            break;
                        }
                    }
                }
                state = owner + 0x104 + stream * 0x74;
                if (!selected)
                {
                    level2p_sub_8003F764(owner, 0, 0, 0);
                    state = owner + 0x104 + stream * 0x74;
                }
                cursor = r_u32(state + 0x14);
                frame = model + 0x5C;
            }
            identity = r_u16(owner + 0x11E + stream * 0x74);
            done = level2p_script_step_native(xport_host_ref(&cursor), owner, state, frame, 0, stream);
            if (r_s16(owner + 0x11E + stream * 0x74) != identity)
            {
                state = owner + 0x104 + stream * 0x74;
                frame = model + 0x5C;
            }
            w_u32(state + 0x14, cursor);
        }
    }
}

void level2p_sub_8003F508(uint32 owner)
{
    uint32 model, current, frame, animation, table, row, packed, value, scale;
    uint32 matrix_a, matrix_b, matrix_c, position;
    sint16 x, y, z;
    SVECTOR input;
    VECTOR output;
    FUNCTION_MARKER(0x8003F508, "LEVEL2P.BIN");
    model = r_u32(owner + 0x100);
    if (!(r_u32(owner + 0xC) & 0x1000)) return;
    frame = (uint32)r_s16(model + 0x5E);
    if ((sint32)frame < 0) return;
    if (!r_u32(model + 0x74)) {
        table = r_u32(model + 8);
        animation = (uint32)r_s16(model + 0x5C);
        table = r_u32(table + 0x98);
        row = r_u32(table + (animation << 4) + 8);
        packed = r_u32(row + frame * 24 + 4);
    } else {
        animation = (uint32)r_s16(model + 0x5C);
        table = r_u32(model + 0x78);
        table = r_u32(table + (animation << 2));
        table = r_u32(table + 4);
        row = table + frame * 20;
        value = r_u32(row + 4);
        animation = (uint32)r_s16(model + 0x5C);
        w_u16(model + 0x98, (uint16)((sint32)(value << 22) >> 22));
        current = r_u32(owner + 0x100);
        table = r_u32(current + 0x78);
        frame = (uint32)r_s16(model + 0x5E);
        table = r_u32(table + (animation << 2));
        table = r_u32(table + 4);
        value = r_u32(table + frame * 20 + 4);
        w_u16(current + 0x9A, (uint16)((sint32)(value << 11) >> 21));
        animation = (uint32)r_s16(model + 0x5C);
        current = r_u32(owner + 0x100);
        frame = (uint32)r_s16(model + 0x5E);
        table = r_u32(current + 0x78);
        table = r_u32(table + (animation << 2));
        table = r_u32(table + 4);
        value = r_u32(table + frame * 20 + 4);
        w_u16(current + 0x9C, (uint16)((sint32)(value << 1) >> 22));
        packed = r_u32(row);
    }
    x = (sint32)(packed << 22) >> 22;
    y = (sint32)(packed << 11) >> 21;
    z = (sint32)(packed << 1) >> 22;
    if (y < 0) level2p_sub_8006F44C(owner);
    matrix_a = r_u32(owner + 0x340); matrix_b = r_u32(owner + 0x344);
    xport_gte_write_control(0, matrix_a); xport_gte_write_control(1, matrix_b);
    matrix_a = r_u32(owner + 0x348); matrix_b = r_u32(owner + 0x34C); matrix_c = r_u32(owner + 0x350);
    xport_gte_write_control(2, matrix_a); xport_gte_write_control(3, matrix_b); xport_gte_write_control(4, matrix_c);
    scale = r_u32(owner + 0x224);
    if (scale != 0x10000) {
        x = (sint32)((uint32)x * scale) >> 16;
        y = (sint32)((uint32)y * scale) >> 16;
        z = (sint32)((uint32)z * scale) >> 16;
    }
    input.vx = x; w_u16(owner + 0x27C, (uint16)x);
    input.vy = y; w_u16(owner + 0x27E, (uint16)y);
    input.vz = z; w_u16(owner + 0x280, (uint16)z);
    /* padding is ignored by VZ0 and the native rotation API */
    input.pad = 0;
    ApplyRotMatrix(&input, &output);
    value = (uint32)output.vx; position = r_u32(owner + 0x1F0);
    w_u32(owner + 0x1F0, position + (value << 16));
    value = (uint32)output.vy; position = r_u32(owner + 0x1F4);
    w_u32(owner + 0x1F4, position + (value << 16));
    value = (uint32)output.vz; position = r_u32(owner + 0x1F8);
    w_u32(owner + 0x1F8, position + (value << 16));
}

void sub_8004D148(uint32 owner, uint32 mask, sint32 kind, sint32 radius, sint32 power)
{
    uint32 index = 0, offset = 0, entry, value;
    FUNCTION_MARKER(0x8004D148, "LEVEL2P.BIN");
    if (!r_u16(owner + 0x36)) return;
    do {
        entry = r_u32(owner + 0x304) + offset;
        if (r_u32(entry + 4) & mask) {
            if (kind > 0) w_u32(entry + 8, (uint32)kind);
            else if (kind < 0) w_u32(entry + 8, r_u32(entry + 0xC));
            if (power > 0) w_u32(r_u32(owner + 0x304) + offset + 0x10, (uint32)power);
            else if (power < 0) {
                entry = r_u32(owner + 0x304) + offset;
                w_u32(entry + 0x10, r_u32(entry + 0x14));
            }
            if (radius > 0) {
                w_u32(r_u32(owner + 0x304) + offset + 0x34, (uint32)radius);
                w_u32(r_u32(owner + 0x304) + offset + 0x38, (uint32)radius * (uint32)radius);
            } else if (radius < 0) {
                entry = r_u32(owner + 0x304) + offset;
                w_u32(entry + 0x34, r_u32(entry + 0x30));
                entry = r_u32(owner + 0x304) + offset;
                value = r_u32(entry + 0x34);
                w_u32(entry + 0x38, value * value);
            }
        }
        ++index;
        offset += 72;
    } while ((sint32)index < (sint32)r_u16(owner + 0x36));
}


uint32 level2p_sub_80065C9C(uint32 instance, uint32 material, uint32 flags, uint32 object)
{
    static const uint8 fields[13][3] = {
        {4, 4, 4}, {8, 12, 4}, {12, 12, 4}, {28, 28, 2}, {30, 30, 2},
        {52, 52, 4}, {48, 48, 4}, {56, 56, 4}, {16, 16, 4}, {20, 20, 4},
        {64, 64, 2}, {66, 66, 2}, {68, 68, 2}
    };
    uint32 bytes = 0, cursor = 0, pointer, count, packed, index, offset, source, destination;
    uint32 first_count, copy_count, model, value, field, kind, identity, first_word, second_word;
    FUNCTION_MARKER(0x80065C9C, "LEVEL2P.BIN");
    w_u32(instance + 0x6C, 128);
    w_u32(instance, 0); w_u32(instance + 0x68, 0);
    w_u32(instance + 4, flags); w_u32(instance + 8, material);
    if (!(flags & 1) && r_u32(material + 0x1C)) {
        pointer = r_u32(material + 0x2C);
        if (pointer) bytes = r_u32(pointer) * 16 + 20;
        pointer = r_u32(material + 0x30);
        if (pointer) bytes += 8 + r_u32(pointer) * 4;
        pointer = r_u32(material + 0x34);
        if (pointer) bytes += 20 + r_u32(pointer) * 16;
    }
    if (!(flags & 2)) bytes += r_u16(material + 0x8C) * 8;
    if (!r_u32(material + 0x14)) {
        if (!(flags & 0x40)) bytes += r_u16(material + 0x8C) * 8;
        if (!(flags & 0x100)) bytes += r_u16(material + 0x8C) * 4;
    }
    if (!(flags & 4)) bytes += r_u16(material + 0x8E) * 8;
    if (!(flags & 16)) bytes += 4096;
    if ((sint32)level2p_sub_80065BF8(0x42A7A5EF) >= 0)
        bytes += r_u16(material + 0xBE) * 176;
    pointer = r_u32(material + 8);
    if (pointer) bytes += r_u8(r_u32(pointer + 4) + 1) * 24;
    else {
        w_u32(instance + 0x74, 0); w_u16(instance + 0x70, 0); w_u16(instance + 0x72, 0);
        w_u32(instance + 0x7C, 0); w_u32(instance + 0x84, 0); w_u32(instance + 0x88, 0);
        w_u32(instance + 0x90, 0); w_u32(instance + 0x78, 0); w_u32(instance + 0x80, 0);
        w_u32(instance + 0x8C, 0); w_u32(instance + 0x94, 0);
    }
    if ((sint32)bytes > 0) {
        kind = r_u32(material + 0xFC);
        cursor = kind == 0x1402 || kind == 0x1405 ?
            0 : sub_80036BF0(bytes);
        if (!cursor) return 0;
        w_u32(instance, cursor);
    }
    pointer = r_u32(material + 8);
    if (pointer) {
        w_u16(instance + 0x70, r_u16(pointer));
        pointer = r_u32(material + 8);
        w_u32(instance + 0x78, pointer + 4);
        w_u16(instance + 0x72, r_u8(r_u32(pointer + 4) + 1));
        value = r_u32(material + 8);
        first_count = r_u16(instance + 0x72);
        copy_count = r_u16(instance + 0x72);
        w_u32(instance + 0x74, value);
        w_u32(instance + 0x7C, r_u32(material + 0x38));
        w_u32(instance + 0x80, r_u32(material + 0x84));
        source = r_u32(material + 0x9C);
        count = r_u16(instance + 0x72);
        w_u32(instance + 0x90, cursor);
        cursor += count * 8;
        model = r_u32(instance + 0x78);
        w_u32(instance + 0x8C, cursor);
        cursor += first_count * 8;
        w_u32(instance + 0x94, cursor);
        w_u32(instance + 0x84, source);
        source = r_u32(model);
        source = r_u32(source + 4);
        destination = r_u32(instance + 0x8C);
        source = r_u32(source + 16);
        cursor += copy_count * 8;
        draft_missing_call(0x800154EC, destination, source, copy_count * 8);
        source = r_u32(instance + 0x78);
        source = r_u32(source);
        destination = r_u32(instance + 0x90);
        source = r_u32(source + 4);
        count = r_u16(instance + 0x72);
        source = r_u32(source + 16);
        draft_missing_call(0x800154EC, destination, source, count * 8);
        source = r_u32(instance + 0x78);
        w_u32(instance + 0x88, 0);
        packed = r_u32(r_u32(r_u32(source) + 4) + 4);
        model = r_u32(instance + 0x78);
        w_u16(instance + 0x98, (sint32)(packed << 22) >> 22);
        packed = r_u32(r_u32(r_u32(model) + 4) + 4);
        w_u16(instance + 0x9A, (sint32)(packed << 11) >> 21);
        packed = r_u32(r_u32(r_u32(model) + 4) + 4);
        w_u16(instance + 0x9C, (sint32)(packed << 1) >> 22);
        first_word = r_u32(instance + 0x98);
        second_word = r_u32(instance + 0x9C);
        w_u32(instance + 0xA0, first_word);
        w_u32(instance + 0xA4, second_word);
    }
    if (!(flags & 1) && r_u32(material + 0x1C)) {
        for (offset = 0x14; offset <= 0x28; offset += 4) w_u32(instance + offset, 0);
        pointer = r_u32(material + 0x2C);
        if (pointer) w_u32(instance + 0x20, pointer);
        pointer = r_u32(material + 0x30);
        if (pointer) {
            w_u32(instance + 0x24, cursor);
            source = r_u32(material + 0x30); count = r_u32(source) * 4 + 8;
            destination = cursor; cursor += count;
            draft_missing_call(0x800154EC, destination, source, count);
        }
        pointer = r_u32(material + 0x34);
        if (pointer) w_u32(instance + 0x28, pointer);
    } else {
        w_u32(instance + 0x14, r_u32(material + 0x20));
        w_u32(instance + 0x1C, r_u32(material + 0x28));
        w_u32(instance + 0x18, r_u32(material + 0x24));
        w_u32(instance + 0x20, r_u32(material + 0x2C));
        w_u32(instance + 0x24, r_u32(material + 0x30));
        w_u32(instance + 0x28, r_u32(material + 0x34));
        if (!r_u32(material + 0x1C)) {
            w_u32(material + 0x1C, 1);
            w_u32(instance + 4, r_u32(instance + 4) | 8);
        }
    }
    w_u16(instance + 0x3C, r_u16(material + 0x8C));
    if (!(flags & 2)) {
        w_u32(instance + 0x2C, cursor);
        count = r_u16(material + 0x8C) * 8; source = r_u32(material + 0x88);
        destination = cursor; cursor += count;
        draft_missing_call(0x800154EC, destination, source, count);
    } else w_u32(instance + 0x2C, r_u32(material + 0x88));
    if (!r_u32(material + 0x14)) {
        if (!(flags & 0x40)) { w_u32(instance + 0x30, cursor); cursor += r_u16(material + 0x8C) * 8; }
        w_u32(instance + 0x34, 0xFFFFFFFF); w_u32(instance + 0x38, 0xFFFFFFFF);
        if (!(flags & 0x100)) {
            w_u32(instance + 0x48, cursor);
            count = r_u16(material + 0x8C);
            source = r_u32(material + 0xC4);
            draft_missing_call(0x800154EC, cursor, source, count * 4);
            cursor += r_u16(material + 0x8C) * 4;
        } else w_u32(instance + 0x48, r_u32(material + 0xC4));
    }
    w_u16(instance + 0x42, r_u16(material + 0x8E));
    if (!(flags & 4)) {
        if (!r_u32(instance + 0x44)) w_u32(instance + 0x44, 0);
        else {
            w_u32(instance + 0x44, cursor);
            count = r_u16(material + 0x8E) * 8; source = r_u32(material + 0x90);
            destination = cursor; cursor += count;
            draft_missing_call(0x800154EC, destination, source, count);
        }
    } else w_u32(instance + 0x44, r_u32(material + 0x90));
    if (!(flags & 16)) { w_u32(instance + 0x4C, cursor); cursor += 2048; w_u32(instance + 0x50, cursor); }
    else { w_u32(instance + 0x4C, 0); w_u32(instance + 0x50, 0); }
    w_u16(instance + 0x5C, 0xFFFF); w_u16(instance + 0x5E, 0);
    level2p_sub_80068A04(instance + 0x54, 0);
    w_u32(instance + 0x58, 0);
    if (object) {
        w_u32(object + 0x2D4, r_u32(material + 0xA0));
        w_u32(object + 0x270, r_u32(material + 0xA4));
        w_u32(object + 0x274, r_u32(material + 0xA8));
        w_u32(object + 0x278, r_u32(material + 0xAC));
        w_u16(object + 0x36, r_u16(material + 0xBE));
        index = 0;
        offset = 0;
        count = r_u16(material + 0xBE);
        if (count) do {
            for (field = 0; field < 13; ++field) {
                source = r_u32(material + 0xC0);
                destination = r_u32(object + 0x304);
                if (fields[field][2] == 2) {
                    value = r_u16(source + offset + fields[field][1]);
                    w_u16(destination + offset + fields[field][0], value);
                } else {
                    value = r_u32(source + offset + fields[field][1]);
                    w_u32(destination + offset + fields[field][0], value);
                }
            }
            w_u32(r_u32(object + 0x304) + offset + 24, instance);
            if (flags & 0x200) {
                destination = r_u32(object + 0x304) + offset;
                w_u32(destination + 52, r_u32(destination + 52) << 1);
                destination = r_u32(object + 0x304) + offset;
                w_u32(destination + 48, r_u32(destination + 48) << 1);
                destination = r_u32(object + 0x304) + offset;
                w_u32(destination + 56, r_u32(destination + 56) << 1);
            }
            w_u32(r_u32(object + 0x304) + offset + 60, 0);
            ++index;
            count = r_u16(material + 0xBE);
            offset += 72;
        } while (index < count);
    } else {
        identity = r_u32(material);
        if (identity == 0xB94537A4 || identity == 0x96FE167F) {
            index = 0;
            offset = 0;
            count = r_u16(material + 0xBE);
            if (count) do {
                destination = r_u32(material + 0xC0);
                ++index;
                w_u32(destination + offset + 0x18, instance);
                count = r_u16(material + 0xBE);
                offset += 72;
            } while (index < count);
        }
    }
    return 1;
}




void sub_8004D8D4(uint32 owner)
{
    uint32 index = 0, offset = 0, entry, axis, radius, position, value;
    sint32 limit;
    FUNCTION_MARKER(0x8004D8D4, "LEVEL2P.BIN");
    w_u16(owner + 0x308, 0x7FFF);
    w_u16(owner + 0x30A, 0x7FFF);
    w_u16(owner + 0x30C, 0x7FFF);
    w_u16(owner + 0x30E, 0x8001);
    w_u16(owner + 0x310, 0x8001);
    w_u16(owner + 0x312, 0x8001);
    while ((sint32)index < (sint32)r_u16(owner + 0x36))
    {
        entry = r_u32(owner + 0x304) + offset;
        for (axis = 0; axis < 3; axis++)
        {
            radius = (uint32)(sint32)r_s16(entry + 0x34);
            position = r_u32(entry + 0x20 + axis * 4);
            limit = r_s16(owner + 0x308 + axis * 2);
            value = position - radius;
            if (limit < (sint32)value) value = (uint32)limit;
            w_u16(owner + 0x308 + axis * 2, value);
        }
        for (axis = 0; axis < 3; axis++)
        {
            radius = (uint32)(sint32)r_s16(entry + 0x34);
            position = r_u32(entry + 0x20 + axis * 4);
            limit = r_s16(owner + 0x30E + axis * 2);
            value = position + radius;
            if ((sint32)value <= limit) value = (uint32)limit;
            w_u16(owner + 0x30E + axis * 2, value);
        }
        offset += 72;
        index++;
    }
}

void sub_8006591C(uint32 owner)
{
    SVECTOR rotation = {0};
    VECTOR translation = {0}, scale;
    MATRIX *matrix;
    PsxGteContext context;
    FUNCTION_MARKER(0x8006591C, "LEVEL2P.BIN");
    scale.vx = r_s32(0x8003CD48);
    scale.vy = r_s32(0x8003CD48 + 4);
    scale.vz = r_s32(0x8003CD48 + 8);
    scale.pad = r_s32(0x8003CD48 + 12);
    rotation.vx = r_s16(owner + 0x22A);
    rotation.vy = r_s16(owner + 0x22E);
    rotation.vz = r_s16(owner + 0x232);
    matrix = (MATRIX *)psx_addr(owner + 0x340, sizeof(MATRIX));
    /* original scalar SDK leaves GTE untouched */
    psx_gte_save_context(&context);
    RotMatrixYXZ(&rotation, matrix);
    psx_gte_restore_context(&context);
    translation.vx = r_s16(owner + 0x20E);
    translation.vy = r_s16(owner + 0x212);
    translation.vz = r_s16(owner + 0x216);
    TransMatrix(matrix, &translation);
    scale.vx = r_s32(owner + 0x270) >> 4;
    scale.vy = r_s32(owner + 0x274) >> 4;
    scale.vz = r_s32(owner + 0x278) >> 4;
    /* TODO: bind packed column scaling through the existing SDK */
    attachment_scale_native(matrix, &scale);
}

void level2p_sub_8004DFBC(uint32 owner)
{
    MATRIX matrix;
    uint32 matrix_words[8], rotation[3], transform, local_matrix, first, second, third;
    uint32 stamp, tick;
    uint32 count, flags, model, records, data, resource;
    sint32 bone;
    FUNCTION_MARKER(0x8004DFBC, "LEVEL2P.BIN");
    stamp = r_u32(owner + 0x3BC);
    tick = r_u32(0x800993FC);
    if (stamp == tick) return;
    bone = r_s16(owner + 0x2EA);
    if (bone == -1)
    {
        local_matrix = r_u32(owner + 0xC) & 1;
        if (local_matrix)
        {
            rotation[0] = 0;
            rotation[1] = r_u32(owner + 0x22C);
            rotation[2] = r_u32(owner + 0x230);
            level_scaled_matrix_inputs_native(owner + 0x20C, rotation, owner + 0x270, &matrix);
            memcpy(matrix_words, &matrix, sizeof(matrix_words));
        }
        transform = owner + 0x340;
        if (local_matrix) { first = matrix_words[0]; second = matrix_words[1]; }
        else { first = r_u32(transform); second = r_u32(transform + 4); }
        xport_gte_write_control(0, first);
        xport_gte_write_control(1, second);
        if (local_matrix) { first = matrix_words[2]; second = matrix_words[3]; third = matrix_words[4]; }
        else { first = r_u32(transform + 8); second = r_u32(transform + 12); third = r_u32(transform + 16); }
        xport_gte_write_control(2, first);
        xport_gte_write_control(3, second);
        xport_gte_write_control(4, third);
        if (local_matrix) { first = matrix_words[5]; second = matrix_words[6]; }
        else { first = r_u32(transform + 20); second = r_u32(transform + 24); }
        xport_gte_write_control(5, first);
        if (local_matrix) third = matrix_words[7];
        else third = r_u32(transform + 28);
        xport_gte_write_control(6, second);
        xport_gte_write_control(7, third);
        xport_gte_write_data(0, r_u32(owner + 0x2D8));
        xport_gte_write_data(1, r_u32(owner + 0x2DC));
        xport_gte_execute(0x480012);
        first = xport_gte_read_data(25);
        second = xport_gte_read_data(26);
        third = xport_gte_read_data(27);
        w_u16(owner + 0x2E0, first);
        w_u16(owner + 0x2E2, second);
        w_u16(owner + 0x2E4, third);
    }
    else level2p_sub_8008C5E4(owner, (uint32)bone, owner + 0x2E0, 0, 0);
    if (!r_u16(owner + 0x36)) return;
    count = r_u16(owner + 0x36);
    w_u16(owner + 0x308, 0x8001);
    w_u16(owner + 0x30A, 0x8001);
    w_u16(owner + 0x30C, 0x8001);
    w_u16(owner + 0x30E, 0x7FFF);
    w_u16(owner + 0x310, 0x7FFF);
    w_u16(owner + 0x312, 0x7FFF);
    flags = r_u32(owner + 0xC) & 1;
    model = r_u32(owner + 0x100);
    records = r_u32(owner + 0x304);
    level2p_sub_8004DA08(owner, model, owner + 0x340, records, count, flags);
    if (r_u32(owner + 0xC) & 1)
    {
        data = r_u32(owner + 0x388);
        resource = r_u32(data + 0xAC);
        count = r_u16(resource + 0xBE);
        records = r_u32(resource + 0xC0);
        level2p_sub_8004DA08(owner, data + 0xA4, data + 0x154, records, count, 0);
    }
    w_u32(owner + 0x3BC, r_u32(0x800993FC));
}

void level2p_sub_800824D4(uint32 kind, uint32 index_out, uint32 id_out)
{
    uint32 index, entry = 0x8009ABF8;
    FUNCTION_MARKER(0x800824D4, "LEVEL2P.BIN");
    for (index = 0; index < 43; index++, entry += 52)
    {
        if (r_u32(entry) == kind)
        {
            w_u32(index_out, index);
            w_u32(id_out, r_u32(entry + 4));
            return;
        }
    }
}

uint32 level2p_pickup_identity_native(uint32 identity, uint32 *index, uint32 *resource)
{
    uint32 current, row = 0x8009ABF8;
    for (current = 0; current < 43; ++current, row += 52) {
        if (r_u32(row) == identity) {
            *index = current;
            *resource = r_u32(row + 4);
            return 1;
        }
    }
    return 0;
}

uint32 level2p_pickup_construct_native(XportMemoryRef geometry, uint32 identity, uint32 resource)
{
    uint32 index, lookup_resource, entry, owner, model, axis, value, first, second, storage, target;
    sint32 difference, other, dimensions[3], maximum, height;
    sint16 half;
    /* legacy repair: a missing identity cannot supply a valid table index */
    if (!level2p_pickup_identity_native(identity, &index, &lookup_resource))
        draft_fail_fast("LEVEL2P pickup identity absent from constructor table", identity);
    if (resource == 0xFFFFFFFF) resource = lookup_resource;
    entry = 0x8009ABF8 + index * 52;
    value = r_u16(entry + 8);
    owner = level2p_sub_80066934(3, value, resource, 0x147, 0, 0, 0, 0);
    if (!owner) return 0;
    w_u32(owner + 8, 0x65); w_u32(owner + 0x10, 0x211); w_u32(owner + 0x36C, 0x800804C8);
    w_u32(owner + 0xC, 0x47020200); w_u32(owner + 0x234, 0); w_u32(owner + 0x238, 0); w_u32(owner + 0x23C, 0);
    w_u32(owner + 0x374, 0); w_u32(owner + 0x370, 0x80065698); w_u32(owner + 0x378, 0);
    target = r_u32(entry + 0x14);
    w_u32(owner + 0x384, 0x8006543C); w_u32(owner + 0x14, 0x8000001); w_u32(owner + 0x37C, target);
    if (geometry.kind == XPORT_MEMORY_REF_GUEST) value = r_s16(geometry.guest_address + 0x10);
    else { memcpy(&half, (uint8 *)geometry.host_pointer + 0x10, sizeof(half)); value = half; }
    w_u32(owner + 0x20C, value << 16);
    if (geometry.kind == XPORT_MEMORY_REF_GUEST) value = r_s16(geometry.guest_address + 0x12);
    else { memcpy(&half, (uint8 *)geometry.host_pointer + 0x12, sizeof(half)); value = half; }
    model = r_u32(owner + 0x100);
    w_u32(owner + 0x210, (value - 10) << 16);
    if (geometry.kind == XPORT_MEMORY_REF_GUEST) value = r_s16(geometry.guest_address + 0x14);
    else { memcpy(&half, (uint8 *)geometry.host_pointer + 0x14, sizeof(half)); value = half; }
    w_u16(owner + 0x2EC, 0); w_u16(owner + 0x36, 0); w_u32(owner + 0x214, value << 16);
    model = r_u32(model + 8);
    for (axis = 0; axis < 3; ++axis) {
        difference = r_s16(model + 0x7C + axis * 2); other = r_s16(model + 0x44 + axis * 2);
        difference -= other;
        if (difference < 0) difference = -difference;
        dimensions[axis] = (sint16)difference;
    }
    maximum = dimensions[0] > dimensions[1] ? dimensions[0] : dimensions[1];
    if (dimensions[2] > maximum) maximum = dimensions[2];
    w_u16(owner + 0x2E8, (maximum + 30) >> 1);
    for (axis = 0; axis < 3; ++axis) {
        first = r_u16(model + 0x44 + axis * 2); second = (uint32)(dimensions[axis] >> 1);
        w_u16(owner + 0x2D8 + axis * 2, first + second);
    }
    height = (sint16)level2p_sub_8005BDE4(owner, 0);
    if (height == -32767) w_u32(owner + 0x36C, 0x80080508);
    else w_u32(owner + 0x210, ((uint32)height - 6) << 16);
    if (geometry.kind == XPORT_MEMORY_REF_GUEST) value = r_u32(geometry.guest_address + 0x58);
    else memcpy(&value, (uint8 *)geometry.host_pointer + 0x58, sizeof(value));
    if (value & 1) {
        value = r_u32(owner + 0xC); w_u32(owner + 0xC, value | 0x8000);
        if (geometry.kind == XPORT_MEMORY_REF_GUEST) value = r_s16(geometry.guest_address + 0x5E);
        else { memcpy(&half, (uint8 *)geometry.host_pointer + 0x5E, sizeof(half)); value = half; }
        w_u32(owner + 0x294, value); w_u32(owner + 0x290, value);
    }
    storage = r_u32(owner + 0x388);
    value = r_u16(entry + 0xA);
    w_u32(storage + 4, index); w_u32(storage + 8, resource); w_u32(storage + 0x10, 900); w_u32(storage, value);
    if (geometry.kind == XPORT_MEMORY_REF_GUEST) value = r_u32(geometry.guest_address + 0x30);
    else memcpy(&value, (uint8 *)geometry.host_pointer + 0x30, sizeof(value));
    if (value & 8) {
        if (geometry.kind == XPORT_MEMORY_REF_GUEST) value = r_s16(geometry.guest_address + 0x36);
        else { memcpy(&half, (uint8 *)geometry.host_pointer + 0x36, sizeof(half)); value = half; }
    } else value = 0xFFFFFFFF;
    w_u32(storage + 0x14, value);
    w_u32(storage + 0x18, 0x8009AC10 + index * 52);
    value = r_u32(entry + 0x2C); w_u32(storage + 0x1C, value);
    target = r_u32(entry + 0x10);
    level2p_pickup_initialize_native(target, NULL, storage);
    value = r_u32(storage + 0x10);
    w_u32(storage + 0xC, value);
    if (value) {
        sub_8006591C(owner);
        level2p_sub_8004DFBC(owner);
        return owner;
    }
    level2p_sub_80066C64(owner);
    return 0;
}

uint32 sub_80082518(uint32 geometry, uint32 identity, uint32 resource)
{
    FUNCTION_MARKER(0x80082518, "LEVEL2P.BIN");
    return level2p_pickup_construct_native(xport_guest_ref(geometry), identity, resource);
}


void level2p_matrix_native(XportMemoryRef position, uint32 rotation, uint32 scale, XportMemoryRef output)
{
    level_matrix_native(position, rotation, scale, output);
}

void sub_8008BB44(uint32 position, uint32 rotation, uint32 scale, uint32 output)
{
    FUNCTION_MARKER(0x8008BB44, "LEVEL2P.BIN");
    level2p_matrix_native(xport_guest_ref(position), rotation, scale, xport_guest_ref(output));
}

uint32 level2p_sub_8008C5E4(uint32 owner, uint32 bone, uint32 output, uint32 offset, uint32 matrix)
{
    uint32 model;
    FUNCTION_MARKER(0x8008C5E4, "LEVEL2P.BIN");
    model = r_u32(owner + 0x100);
    return level2p_sub_8008BCF0(owner, model, bone, output, offset, matrix);
}

uint32 level2p_sub_8005BDE4(uint32 owner, uint32 output)
{
    FUNCTION_MARKER(0x8005BDE4u, "LEVEL2P.BIN");
    /* native calls omit the original CPU scratchpad stack switch */
    return (sint16)level2p_sub_8005BD4C(owner, output);
}

sint32 level2p_sub_8005BD4C(uint32 owner, uint32 output)
{
    FUNCTION_MARKER(0x8005BD4C, "LEVEL2P.BIN");
    return ground_owner_refs_native(1, owner, xport_guest_ref(output));
}

static void level2p_collision_offset(uint32 first, uint32 second, uint32 offset, sint16 output[3])
{
    uint32 a = (uint32)(sint32)(sint16)first, b = (uint32)((sint32)first >> 16);
    uint32 c = (uint32)(sint32)(sint16)second, d = (uint32)((sint32)second >> 16);
    uint32 doubled_a, doubled_b, doubled_d, packed, axis, pass1[3], pass2[3], pass3[2], matrix[5], diagonal;
    xport_gte_write_control(0, (d << 16) | (a & 0xFFFF));
    packed = (b << 16) | (c & 0xFFFF);
    xport_gte_write_control(1, packed);
    xport_gte_write_control(3, packed);
    xport_gte_write_control(2, ((0 - c) & 0xFFFF) | (d << 16));
    xport_gte_write_control(4, 0 - a);
    doubled_a = a << 1;
    doubled_d = d << 1;
    doubled_b = b << 1;
    xport_gte_write_data(0, (d << 17) | (doubled_a & 0xFFFF));
    xport_gte_write_data(1, 0);
    xport_gte_execute(0x486012);
    for (axis = 0; axis < 3; axis++) pass1[axis] = xport_gte_read_data(25 + axis);
    xport_gte_write_data(0, doubled_b & 0xFFFF);
    xport_gte_write_data(1, doubled_d);
    xport_gte_execute(0x486012);
    for (axis = 0; axis < 3; axis++) pass2[axis] = xport_gte_read_data(25 + axis);
    xport_gte_write_data(0, (0 - doubled_b) << 16);
    xport_gte_write_data(1, doubled_a);
    xport_gte_execute(0x486012);
    pass3[0] = xport_gte_read_data(25);
    pass3[1] = xport_gte_read_data(26);
    diagonal = ((uint32)((sint32)(c * c) >> 12) + (uint32)((sint32)(d * d) >> 12)) * 2 - 4096;
    matrix[0] = ((pass2[0] & 0xFFFF) << 16) | ((pass1[0] - 4096) & 0xFFFF);
    matrix[1] = ((pass1[1] & 0xFFFF) << 16) | (pass3[0] & 0xFFFF);
    matrix[2] = ((pass3[1] & 0xFFFF) << 16) | ((pass2[1] - 4096) & 0xFFFF);
    matrix[3] = ((pass2[2] & 0xFFFF) << 16) | (pass1[2] & 0xFFFF);
    matrix[4] = (uint32)(sint32)(sint16)diagonal;
    for (axis = 0; axis < 5; axis++) xport_gte_write_control(axis, matrix[axis]);
    for (axis = 5; axis < 8; axis++) xport_gte_write_control(axis, 0);
    xport_gte_write_data(0, r_u32(offset));
    xport_gte_write_data(1, r_u32(offset + 4));
    xport_gte_execute(0x480012);
    for (axis = 0; axis < 3; axis++) output[axis] = (sint16)xport_gte_read_data(25 + axis);
}

void level2p_sub_8004DA08(uint32 owner, uint32 model, uint32 matrix, uint32 records, uint32 count, uint32 attached)
{
    uint32 index, axis, first_index, second_index, base, first_point, second_point, handle, related;
    uint32 point[3], data, quaternion, first, second, third, radius, position, value;
    uint32 offset_word, quaternion_base, height;
    sint32 first_coordinate, second_coordinate;
    sint16 offset[3];
    sint32 average, limit;
    FUNCTION_MARKER(0x8004DA08, "LEVEL2P.BIN");
    count &= 0xFFFF;
    for (index = 0; index < count; index++, records += 72)
    {
        if (!r_u32(records + 0x18)) continue;
        first_index = r_u16(records + 0x1C);
        second_index = r_u16(records + 0x1E);
        if (first_index == 0xFFFE)
        {
            handle = r_u32(r_u32(owner + 0x388) + 0xA0);
            related = handle ? r_u32(0x80099460 + ((handle & 0xFFFF) << 2)) : 0;
            point[0] = r_u16(records + 0x40);
            data = r_u32(related + 0x388);
            first = r_u16(records + 0x42);
            height = r_u16(data + 0x94);
            point[1] = (first + height) & 0xFFFF;
            point[2] = r_u16(records + 0x44);
        }
        else if (first_index == 0xFFFF)
        {
            point[0] = r_u16(records + 0x40);
            point[1] = r_u16(records + 0x42);
            point[2] = r_u16(records + 0x44);
        }
        else
        {
            if (r_u32(model + 0x84))
            {
                offset[0] = 0;
                offset[1] = 0;
                offset[2] = 0;
                base = r_u32(model + 0x94);
                first_point = base + first_index * 8;
                second_point = base + second_index * 8;
                offset_word = r_u32(records + 0x40);
                if (offset_word || r_s16(records + 0x44))
                {
                    quaternion_base = r_u32(model + 0x88);
                    if (quaternion_base)
                    {
                        quaternion = quaternion_base + first_index * 8;
                        first = r_u32(quaternion);
                        second = r_u32(quaternion + 4);
                        level2p_collision_offset(first, second, records + 0x40, offset);
                    }
                }
                for (axis = 0; axis < 3; axis++)
                {
                    first_coordinate = r_s16(first_point + axis * 2);
                    second_coordinate = r_s16(second_point + axis * 2);
                    average = (first_coordinate + second_coordinate) >> 1;
                    point[axis] = ((uint32)(sint32)offset[axis] + (uint32)average) & 0xFFFF;
                }
            }
            else
            {
                base = r_u32(r_u32(records + 0x18) + 0x2C);
                first_point = base + first_index * 8;
                second_point = base + second_index * 8;
                for (axis = 0; axis < 3; axis++)
                {
                    first_coordinate = r_s16(first_point + axis * 2);
                    second_coordinate = r_s16(second_point + axis * 2);
                    average = (first_coordinate + second_coordinate) >> 1;
                    point[axis] = (uint32)average & 0xFFFF;
                }
            }
            if (attached)
            {
                handle = r_u32(r_u32(owner + 0x388) + 0xA0);
                related = handle ? r_u32(0x80099460 + ((handle & 0xFFFF) << 2)) : 0;
                data = r_u32(related + 0x388);
                point[1] = (point[1] + r_u16(data + 0x94)) & 0xFFFF;
            }
        }
        first = r_u32(matrix);
        second = r_u32(matrix + 4);
        xport_gte_write_control(0, first);
        xport_gte_write_control(1, second);
        first = r_u32(matrix + 8);
        second = r_u32(matrix + 12);
        third = r_u32(matrix + 16);
        xport_gte_write_control(2, first);
        xport_gte_write_control(3, second);
        xport_gte_write_control(4, third);
        first = r_u32(matrix + 20);
        second = r_u32(matrix + 24);
        xport_gte_write_control(5, first);
        third = r_u32(matrix + 28);
        xport_gte_write_control(6, second);
        xport_gte_write_control(7, third);
        xport_gte_write_data(0, point[0] | (point[1] << 16));
        /* vz0 discards the unspecified upper half of the local word */
        xport_gte_write_data(1, (uint32)(sint32)(sint16)point[2]);
        xport_gte_execute(0x480012);
        for (axis = 0; axis < 3; axis++) w_u32(records + 0x20 + axis * 4, xport_gte_read_data(25 + axis));
        for (axis = 0; axis < 3; axis++)
        {
            radius = (uint32)(sint32)r_s16(records + 0x34);
            position = r_u32(records + 0x20 + axis * 4);
            limit = r_s16(owner + 0x308 + axis * 2);
            value = position - radius;
            if (limit < (sint32)value) value = (uint32)limit;
            w_u16(owner + 0x308 + axis * 2, value);
        }
        for (axis = 0; axis < 3; axis++)
        {
            radius = (uint32)(sint32)r_s16(records + 0x34);
            position = r_u32(records + 0x20 + axis * 4);
            limit = r_s16(owner + 0x30E + axis * 2);
            value = position + radius;
            if ((sint32)value <= limit) value = (uint32)limit;
            w_u16(owner + 0x30E + axis * 2, value);
        }
    }
}
