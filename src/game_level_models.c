#include <string.h>
#include <stdio.h>
#include "game_shell_signatures.h"
#include "batch.h"
#include "xport_trace.h"
#include "psx.h"
#include <stdlib.h>

void level_sub_80075034(void)
{
    FUNCTION_MARKER(0x80075034u, "LEVEL.BIN");
    while (level_sub_80074F9C()) {}
}

uint32 sub_800662EC(void)
{
    uint32 written, read, count;
    FUNCTION_MARKER(0x800662EC, "LEVEL.BIN");
    written = r_u32(0x8009D5BC);
    read = r_u32(0x8009D5B8);
    count = written - read;
    if ((sint32)count < 0)
        count += 128;
    return count;
}

uint32 sub_800663B8(void)
{
    uint32 count, processed = 0, read, written, next;
    FUNCTION_MARKER(0x800663B8, "LEVEL.BIN");
    count = sub_800662EC();
    if ((sint32)count > 0) {
        do {
            ++processed;
            sub_80064858(0x8003C920, processed, count);
            read = r_u32(0x8009D5B8);
            if (sub_8006A204(0x800B6460 + read * 32)) {
                read = r_u32(0x8009D5B8);
                level_sub_800672E0(0x800B6460 + read * 32);
            }
            next = r_u32(0x8009D5B8) + 1;
            w_u32(0x8009D5B8, (sint32)next < 128 ? next : 0);
        } while ((sint32)processed < (sint32)count);
    }
    read = r_u32(0x8009D5B8);
    written = r_u32(0x8009D5BC);
    return read == written;
}

void level_update_compartments(void)
{
    char *filename;
    uint32 index, resource, count, available, identifier;
    FUNCTION_MARKER(0x8005439C, "LEVEL.BIN");
    index = compartments.reading;
    if (index != 0xFFFFFFFF)
    {
        resource = compartments.loaded[index];
        if (!level_compartment_not_requested(resource)) return;
        printf("I am about to interrupt a compartment load \n");
    }
    resource = r_u32(0x80099070); w_u32(0x8009896C, resource);
    level_find_missing_compartments(); level_find_replaceable_compartments();
    count = compartments.missing_count;
    if (!count) return;
    available = compartments.replaceable_count;
    if (count != available) sub_80089B04(5, 0x20);
    index = compartments.replaceable[0]; sub_8008C8F4(index);
    resource = r_u32(0x8009CC64); identifier = compartments.missing[0];
    filename = tsp_filename_native(resource, (sint32)identifier);
    tsp_stream_load_refs_native(0, xport_host_ref(filename), (uint32)strlen(filename) + 1, index);
    free(filename);
    identifier = compartments.missing[0];
    compartments.loaded[index] = identifier;
}

void level_sub_8006DA88(void)
{
    uint32 count, index, object, address, first, last;
    FUNCTION_MARKER(0x8006DA88, "LEVEL.BIN");
    count = r_u32(0x8009D674);
    for (index = 0; index < count; ++index) {
        if (!r_u32(0x8009DE78 + index * 4)) continue;
        object = r_u32(0x8009D678 + index * 4); if (!object) continue;
        first = r_u32(0x8009D628);
        w_u32(0x8009D678 + index * 4, 0); w_u32(0x8009DA78 + index * 4, 0);
        w_u32(0x8009DE78 + index * 4, 0);
        if (object == first) w_u32(0x8009D628, 0);
        for (address = 0x8009D62C; address <= 0x8009D658; address += 4)
            if (r_u32(address) == object) w_u32(address, 0);
        for (address = 0x8009D660; address < 0x8009D670; address += 4)
            if (r_u32(address) == object) w_u32(address, 0);
    }
    if (!r_u32(0x8009D674)) return;
    do {
        last = r_u32(0x8009D674) - 1;
        if (r_u32(0x8009D678 + last * 4)) return;
        w_u32(0x8009D674, last);
    } while (last);
}

uint32 level_sub_80074F9C(void)
{
    uint32 count, index, request, next;
    FUNCTION_MARKER(0x80074F9Cu, "LEVEL.BIN");
    count = r_u32(0x8009E288u);
    if (!count) return 0u;
    index = r_u32(0x8009E280u); request = r_u32(0x8009E294u + index * 4u);
    next = index + 1u; w_u32(0x8009E280u, next); w_u32(0x8009E294u + index * 4u, 0u);
    if (next >= 64u) w_u32(0x8009E280u, index - 63u);
    w_u32(0x8009E288u, count - 1u);
    if (count == 1u) { w_u32(0x8009E280u, 0u); w_u32(0x8009E284u, 0u); }
    level_sub_8007505C(request);
    return r_u32(0x8009E288u) < count;
}

static void geometry_vertices(uint32 vertices, uint32 packed)
{
    uint32 first = vertices + (packed & 0x3FFu) * 8u;
    uint32 second = vertices + ((packed >> 7u) & 0x1FF8u);
    uint32 third = vertices + ((packed >> 17u) & 0x1FF8u);
    xport_gte_write_data(0u, r_u32(first)); xport_gte_write_data(1u, r_u32(first + 4u));
    xport_gte_write_data(2u, r_u32(second)); xport_gte_write_data(3u, r_u32(second + 4u));
    xport_gte_write_data(4u, r_u32(third)); xport_gte_write_data(5u, r_u32(third + 4u));
}

uint32 sub_8008080C(uint32 model, uint32 ordering, uint32 index, uint32 pass, sint32 *depth, uint32 temporary)
{
    uint32 vertices, colors, code, value, limit, packet, shift, scene, first_color;
    uint32 list, cursor, handle, related, count, packed, flags, linked, projected, bucket, slot, mask, color_index, iteration, tag;
    uint32 emitted = 0;
    sint32 fog, minimum;
    FUNCTION_MARKER(0x8008080C, "LEVEL.BIN");
    scene = r_u32(0x8009CC64);
    vertices = r_u32(model + 0x2C);
    fog = r_s16(scene + 0xCC);
    value = r_u32(model + 0x68);
    colors = r_u32(model + 0x48);
    code = value ? 0x36 : 0x34;
    xport_gte_write_data(6, code << 24);
    value = r_u32(0x8009CC64);
    flags = r_u32(value + 0xD8);
    w_u32(0x1F8001B0, value + 0xDC);
    w_u32(0x1F8001C0, 0);
    w_u32(0x1F8001C4, 0);
    w_u32(0x1F8001C8, 0xFFFFFF);
    w_u32(0x1F8001AC, flags != 0);
    packet = sub_80053BD4(index, &limit);
    limit -= 40;
    value = sub_80080480(model, &minimum, temporary);
    shift = temporary ? 4 : value + 1;
    w_u32(0x1F8001A8, 0xFFFF);
    w_u32(0x1F8001D0, ordering);
    list = r_u32(model + (pass ? 0x28 : 0x20));
    count = r_u32(list);
    cursor = list + 4;
    geometry_vertices(vertices, r_u32(cursor + 12));
    handle = r_u32(model + 0x54);
    related = handle ? r_u32(0x8009D678 + ((handle & 0xFFFF) << 2)) : 0;
    while ((sint32)count > 0 && packet < limit)
    {
        xport_gte_execute(0x280030);
        value = r_u32(cursor);
        packed = r_u32(cursor + 4);
        flags = r_u32(cursor + 8);
        w_u32(packet + 12, value);
        w_u32(packet + 24, packed);
        w_u32(packet + 36, flags);
        w_u32(0x1F800190, xport_gte_read_flag());
        xport_gte_execute(0x1400006);
        /* the final iteration also preloads the next triangle */
        geometry_vertices(vertices, r_u32(cursor + 28));
        if ((r_u32(0x1F800190) & 0x7FFD8000) || (sint32)xport_gte_read_data(24) <= 0) goto next_triangle;
        xport_gte_execute(0x158002D);
        projected = xport_gte_read_data(7) << 2;
        linked = 0;
        if (related)
        {
            linked = r_u32(model + 0x58);
            if (!linked)
            {
                handle = r_u32(model + 0x54);
                value = handle ? r_u32(0x8009D678 + ((handle & 0xFFFF) << 2)) : 0;
                linked = r_u32(value + 0x100);
            }
        }
        if (related && r_u32(linked + 0x74))
        {
            value = (uint32)(sint32)r_s16(linked + 0xA8);
            flags = r_u32(linked + 0xAC);
            bucket = projected - value;
            w_u32(0x1F800198, bucket);
            if ((sint32)bucket < 0) bucket = 0;
            else bucket = (uint32)((sint32)bucket >> (flags & 31));
        }
        else bucket = (projected - (uint32)minimum + r_u32(0x1F8001C4)) >> (shift & 31);
        w_u32(0x1F800198, bucket);
        bucket = r_u32(0x1F800198);
        if ((sint32)bucket < 0) goto next_triangle;
        if ((sint32)bucket >= 512) w_u32(0x1F800198, 509);
        w_u32(packet + 8, xport_gte_read_data(12));
        w_u32(packet + 20, xport_gte_read_data(13));
        w_u32(packet + 32, xport_gte_read_data(14));
        packed = r_u32(cursor + 12);
        first_color = r_u32(colors + ((packed & 0x3FF) << 2));
        flags = r_u32(colors + ((packed >> 8) & 0xFFC));
        bucket = r_u32(colors + ((packed >> 18) & 0xFFC));
        w_u32(0x1F8001B4, first_color);
        w_u32(0x1F8001B8, flags);
        w_u32(0x1F8001BC, bucket);
        if (!pass && r_u32(0x1F8001AC))
        {
            mask = r_u32(0x1F8001C8);
            for (iteration = 0; iteration < 3; iteration++)
            {
                slot = 0x1F8001B4 + iteration * 4;
                value = iteration ? r_u32(slot) : first_color;
                color_index = value & mask;
                if (color_index < 40)
                {
                    packed = r_u32(r_u32(0x1F8001B0) + color_index * 20 + 12);
                    w_u32(slot, (value & 0xFF000000) | (packed & mask));
                }
            }
        }
        if (related)
        {
            bucket = r_u32(0x1F800198) - 15;
            w_u32(0x1F800198, bucket);
            if ((sint32)bucket <= 0) w_u32(0x1F800198, 1);
        }
        if (fog)
        {
            xport_gte_write_data(20, r_u32(0x1F8001B4));
            xport_gte_write_data(21, r_u32(0x1F8001B8));
            value = r_u32(0x1F8001BC);
            xport_gte_write_data(22, value);
            xport_gte_write_data(6, r_u32(0x1F8001BC));
            xport_gte_execute(0xF8002A);
            emitted++;
            bucket = r_u32(0x1F800198);
            tag = r_u32(0x1F8001D0);
            tag += bucket * 4;
            w_u32(packet, r_u32(tag) | 0x9000000);
            w_u32(tag, packet & 0xFFFFFF);
            w_u32(packet + 4, xport_gte_read_data(20));
            w_u32(packet + 16, xport_gte_read_data(21));
            w_u32(packet + 28, xport_gte_read_data(22));
            w_u8(packet + 7, (uint8)code);
        }
        else
        {
            emitted++;
            value = r_u32(0x1F8001B4);
            flags = r_u32(0x1F8001B8);
            bucket = r_u32(0x1F8001BC);
            w_u32(packet + 4, value);
            w_u32(packet + 16, flags);
            w_u32(packet + 28, bucket);
            w_u8(packet + 7, (uint8)code);
            bucket = r_u32(0x1F800198);
            tag = r_u32(0x1F8001D0);
            tag += bucket * 4;
            w_u32(packet, r_u32(tag) | 0x9000000);
            w_u32(tag, packet & 0xFFFFFF);
        }
        packet += 40;
next_triangle:
        count--;
        cursor += 16;
    }
    if (depth) *depth = minimum;
    sub_80053BF4(packet);
    return (sint32)emitted > 0;
}

static void visibility_corner(uint32 camera, uint32 plane, uint32 minimum, uint32 maximum, uint32 point[2])
{
    uint32 signs[3], x, y, z;
    if (plane == 0x50u) {
        signs[1] = r_u32(camera + plane + 4u); signs[0] = r_u32(camera + plane);
    } else {
        signs[0] = r_u32(camera + plane); signs[1] = r_u32(camera + plane + 4u);
    }
    signs[2] = r_u32(camera + plane + 8u);
    x = r_u16((sint32)signs[0] < 0 ? minimum : maximum);
    y = r_u16(((sint32)signs[1] < 0 ? minimum : maximum) + 2u);
    z = r_u16(((sint32)signs[2] < 0 ? minimum : maximum) + 4u);
    point[0] = x | (y << 16u); point[1] = z;
}

static void visibility_project(const uint32 point[2])
{
    xport_gte_write_data(0u, point[0]); xport_gte_write_data(1u, point[1]);
    xport_gte_execute(0x180001u);
}

uint32 level_sub_8008E5B0(uint32 minimum, uint32 maximum)
{
    uint32 camera, state, point[2], words[3], screen, depth, far;
    sint32 coordinate, limit;
    FUNCTION_MARKER(0x8008E5B0, "LEVEL.BIN");
    camera = r_u32(0x8009D638);
    state = r_u32(camera + 0x388);
    camera = r_u32(state + 200);
    words[0] = r_u32(0x8009C804);
    words[1] = r_u32(0x8009C808);
    xport_gte_write_control(0, words[0]);
    xport_gte_write_control(1, words[1]);
    words[0] = r_u32(0x8009C80C);
    words[1] = r_u32(0x8009C810);
    words[2] = r_u32(0x8009C814);
    xport_gte_write_control(2, words[0]);
    xport_gte_write_control(3, words[1]);
    xport_gte_write_control(4, words[2]);
    words[0] = r_u32(0x8009C818);
    words[1] = r_u32(0x8009C81C);
    xport_gte_write_control(5, words[0]);
    words[2] = r_u32(0x8009C820);
    xport_gte_write_control(6, words[1]);
    xport_gte_write_control(7, words[2]);
    visibility_corner(camera, 0x50, minimum, maximum, point);
    visibility_project(point);
    visibility_corner(camera, 0x6C, minimum, maximum, point);
    if (xport_gte_read_control(31) & 0x40000) return 0;
    visibility_project(point);
    visibility_corner(camera, 0x88, minimum, maximum, point);
    screen = xport_gte_read_data(14);
    coordinate = (sint16)screen;
    if (coordinate < 0) return 0;
    visibility_project(point);
    visibility_corner(camera, 0xA4, minimum, maximum, point);
    screen = xport_gte_read_data(14);
    coordinate = (sint16)screen;
    limit = r_s32(0x8009C828);
    if (coordinate > limit) return 0;
    visibility_project(point);
    visibility_corner(camera, 0xC0, minimum, maximum, point);
    screen = xport_gte_read_data(14);
    coordinate = (sint16)(screen >> 16);
    if (coordinate < 0) return 0;
    visibility_project(point);
    visibility_corner(camera, 0xDC, minimum, maximum, point);
    screen = xport_gte_read_data(14);
    coordinate = (sint16)(screen >> 16);
    limit = r_s32(0x8009C82C);
    if (coordinate > limit) return 0;
    visibility_project(point);
    depth = xport_gte_read_data(19);
    far = r_u32(camera + 64);
    return (sint32)(depth << 16) <= (sint32)far;
}

static void visibility_corner_native(uint32 camera, uint32 plane, const uint16 *minimum, const uint16 *maximum, uint32 point[2])
{
    uint32 signs[3], x, y, z;
    if (plane == 0x50u) {
        signs[1] = r_u32(camera + plane + 4u); signs[0] = r_u32(camera + plane);
    } else {
        signs[0] = r_u32(camera + plane); signs[1] = r_u32(camera + plane + 4u);
    }
    signs[2] = r_u32(camera + plane + 8u);
    x = ((sint32)signs[0] < 0 ? minimum : maximum)[0];
    y = ((sint32)signs[1] < 0 ? minimum : maximum)[1];
    z = ((sint32)signs[2] < 0 ? minimum : maximum)[2];
    point[0] = x | (y << 16u); point[1] = z;
}

uint32 model_visibility_bounds_native(uint32 peer_overlay, const uint16 *minimum, const uint16 *maximum)
{
    uint32 camera, state, matrix, point[2], words[3], screen, depth, far;
    sint32 coordinate, limit;
    camera = r_u32(peer_overlay ? 0x80099428 : 0x8009D638);
    state = r_u32(camera + 0x388);
    camera = r_u32(state + 200);
    matrix = peer_overlay ? 0x80098B50 : 0x8009C804;
    words[0] = r_u32(matrix); words[1] = r_u32(matrix + 4);
    xport_gte_write_control(0, words[0]); xport_gte_write_control(1, words[1]);
    words[0] = r_u32(matrix + 8); words[1] = r_u32(matrix + 12); words[2] = r_u32(matrix + 16);
    xport_gte_write_control(2, words[0]); xport_gte_write_control(3, words[1]); xport_gte_write_control(4, words[2]);
    words[0] = r_u32(matrix + 20); words[1] = r_u32(matrix + 24);
    xport_gte_write_control(5, words[0]);
    words[2] = r_u32(matrix + 28);
    xport_gte_write_control(6, words[1]); xport_gte_write_control(7, words[2]);
    visibility_corner_native(camera, 0x50, minimum, maximum, point);
    visibility_project(point);
    visibility_corner_native(camera, 0x6C, minimum, maximum, point);
    if (xport_gte_read_control(31) & 0x40000) return 0;
    visibility_project(point);
    visibility_corner_native(camera, 0x88, minimum, maximum, point);
    screen = xport_gte_read_data(14); coordinate = (sint16)screen;
    if (coordinate < 0) return 0;
    visibility_project(point);
    visibility_corner_native(camera, 0xA4, minimum, maximum, point);
    screen = xport_gte_read_data(14); coordinate = (sint16)screen;
    limit = r_s32(matrix + 36);
    if (coordinate > limit) return 0;
    visibility_project(point);
    visibility_corner_native(camera, 0xC0, minimum, maximum, point);
    screen = xport_gte_read_data(14); coordinate = (sint16)(screen >> 16);
    if (coordinate < 0) return 0;
    visibility_project(point);
    visibility_corner_native(camera, 0xDC, minimum, maximum, point);
    screen = xport_gte_read_data(14); coordinate = (sint16)(screen >> 16);
    limit = r_s32(matrix + 40);
    if (coordinate > limit) return 0;
    visibility_project(point);
    depth = xport_gte_read_data(19); far = r_u32(camera + 64);
    return (sint32)(depth << 16) <= (sint32)far;
}

uint32 level_sub_8008E9DC(uint32 object)
{
    uint16 minimum[3], maximum[3];
    uint32 axis, coordinate, radius;
    FUNCTION_MARKER(0x8008E9DC, "LEVEL.BIN");
    for (axis = 0; axis < 3; ++axis) {
        coordinate = r_u16(object + 0x2E0 + axis * 2);
        radius = r_u16(object + 0x2E8);
        minimum[axis] = (uint16)(coordinate - radius);
    }
    for (axis = 0; axis < 3; ++axis) {
        coordinate = r_u16(object + 0x2E0 + axis * 2);
        radius = r_u16(object + 0x2E8);
        maximum[axis] = (uint16)(coordinate + radius);
    }
    return model_visibility_bounds_native(0, minimum, maximum) != 0;
}

uint32 level_sub_800460F4(uint32 object)
{
    uint32 data, cheat, kind, capacity, field, loaded, difference, reserve_word, record, sound_flags;
    sint32 slot, needed, reserve, sample, bank;
    FUNCTION_MARKER(0x800460F4u, "LEVEL.BIN");
    data = r_u32(object + 0x388u);
    cheat = player_progress.active_cheats & 0x40u;
    kind = r_u8(data + 0x55u);
    slot = r_s8(data + 0x54u);
    capacity = r_u16(0x80093640u + kind * 68u + 0xAu);
    field = data + slot * 2;
    loaded = r_u16(field + 0x66u);
    difference = capacity - loaded;
    needed = (sint16)difference;
    if (needed <= 0) return 1u;
    if (cheat) {
        w_u16(field + 0x66u, capacity);
    } else {
        reserve = r_s16(field + 0x56u);
        reserve_word = r_u16(field + 0x56u);
        if (needed < reserve) {
            w_u16(field + 0x66u, capacity);
            slot = r_s8(data + 0x54u);
            field = data + slot * 2;
            w_u16(field + 0x56u, r_u16(field + 0x56u) - difference);
        } else {
            if (reserve <= 0) return (sint16)loaded > 0;
            w_u16(field + 0x66u, loaded + reserve_word);
            slot = r_s8(data + 0x54u);
            w_u16(data + slot * 2 + 0x56u, 0u);
        }
    }
    mission_stats.reloads = mission_stats.reloads + 1u;
    kind = r_u8(data + 0x55u);
    if (kind == 3u || kind == 10u) {
        slot = r_s8(data + 0x54u);
        if (r_s16(data + slot * 2 + 0x66u)) sub_8005C97C(object, 0x10u, 0u);
    } else if (!r_u32(data + 0x13Cu)) {
        level_sub_8003F454(object, 9u, 1u, 0u);
        kind = r_u8(data + 0x55u);
        record = 0x80093640u + kind * 68u;
        sample = r_s16(record + 0x20u);
        if (sample >= 0) {
            sound_flags = (r_u16(record + 0x2Au) >> 3) & 2u;
            bank = r_s16(record + 0x22u);
            if (bank < 0)
                bank = (sint16)r_u16(r_u32(r_u32(object + 0x100u) + 8u) + 0xC8u);
            level_play_voice(bank, sample, object, 0x20000u, 0u, 0x7FFFu, 0u, 0u, 0u, 0u, sound_flags);
        }
    }
    sub_800467EC(object);
    return 1u;
}

void level_sub_80046A88(uint32 object)
{
    uint32 first, second, value;
    FUNCTION_MARKER(0x80046A88u, "LEVEL.BIN");
    first = level_sub_8005CBA8(2u, object);
    second = level_sub_8005CBA8(6u, object);
    if ((sint32)second < (sint32)first) level_sub_8006B8F0(object);
    else {
        level_sub_8003F8F0(object);
        value = level_sub_8005CBA8(3u, object); w_u32(object + 0x234u, value << 16u);
        value = level_sub_8005CBA8(4u, object); w_u32(object + 0x238u, value << 16u);
        value = level_sub_8005CBA8(5u, object); w_u32(object + 0x23Cu, value << 16u);
    }
}

uint32 resolve_actor_handle(uint32 handle, uint32 multiplayer)
{
    uint32 table = multiplayer ? 0x80099460u : 0x8009D678u;
    return handle ? r_u32(table + (handle & 0xFFFFu) * 4u) : 0u;
}

uint32 actor_handle_expired(uint32 handle, uint32 multiplayer)
{
    uint32 generations = multiplayer ? 0x80099860u : 0x8009DA78u;
    if (!handle) return 1;
    if (r_u32(generations + (handle & 0xFFFFu) * 4u) != (handle >> 16)) return 1;
    return r_u32(resolve_actor_handle(handle, multiplayer)) == 0xDEDEDEDEu;
}

void level_update_voices(void)
{
    LEVEL_VOICE *record;
    uint32 mask = 0u, index, bits, channel, owner;
    uint32 age, status, fade, value, high, shift, left_word, right_word;
    uint32 counter, limit, next, product, mode;
    uint32 bank, sample, volume, spread, pitch, variation, step;
    sint16 left = 0, right = 0, divisor;
    FUNCTION_MARKER(0x8004137Cu, "LEVEL.BIN");
    for (index = 0; index < 24; ++index) {
        level_audio.key_status[index] = (uint8)SpuGetKeyStatus(1u << index);
    }
    bits = level_audio.pending_keys;
    if (bits) {
        SpuSetKey(1, bits);
        index = 0u;
        if (level_audio.pending_keys) {
            do {
                bits = level_audio.pending_keys;
                if (bits & 1u) level_audio.key_status[index] = 1u;
                bits = level_audio.pending_keys;
                ++index;
                bits >>= 1;
                level_audio.pending_keys = bits;
            } while (bits);
        }
        level_audio.pending_keys = 0u;
    }
    for (channel = 1u; channel < 24u; ++channel) {
        record = &level_audio.voices[channel];
        status = level_audio.key_status[channel];
        if (!(status & 1u)) {
            if (record->repeat) {
                record->repeat = (uint8)0u;
                owner = resolve_actor_handle(record->owner, 0);
                spread = record->spread;
                bank = (uint32)(sint32)record->bank;
                pitch = record->pitch;
                variation = record->variation;
                sample = record->sample;
                volume = record->volume;
                level_restart_voice(bank, (sint32)sample, owner, volume, spread, pitch, variation, 0u, 1u, channel, 0u);
            } else {
                record->owner = 0;
                record->fade_remaining = (uint8)0u;
                record->age = (uint16)0u;
            }
            continue;
        }
        age = (record->age + 1u) & 0xFFFFu;
        record->age = (uint16)age;
        if (age >= 351u && !record->repeat) {
            level_stop_voice(channel);
            continue;
        }
        if (!actor_handle_expired(record->owner, 0)) {
            owner = resolve_actor_handle(record->owner, 0);
            if (r_u32(owner + 0xCu) & 0x80000u) {
                record->owner = 0;
            } else {
                owner = resolve_actor_handle(record->owner, 0);
                value = r_u16(owner + 0x20Eu);
                record->position[0] = (uint16)value;
                owner = resolve_actor_handle(record->owner, 0);
                value = r_u16(owner + 0x212u);
                record->position[1] = (uint16)value;
                owner = resolve_actor_handle(record->owner, 0);
                value = r_u16(owner + 0x216u);
                record->position[2] = (uint16)value;
            }
        }
        status = level_audio.key_status[channel];
        fade = record->fade_remaining;
        if (status == 3u && !fade) {
            mask |= 1u << (channel & 31u);
            continue;
        }
        if (fade) {
            sound_voice_volume_native(channel, &left, &right);
            fade = record->fade_remaining;
            high = (uint32)(((uint64)fade * 0x24924925u) >> 32);
            shift = (((high + ((fade - high) >> 1)) >> 2) & 0xFFu) + 3u;
            left_word = (uint16)left - (uint32)((sint32)left >> (shift & 31u));
            right_word = (uint16)right - (uint32)((sint32)right >> (shift & 31u));
            left = (sint16)left_word;
            right = (sint16)right_word;
            if (left < 0) left = 0;
            if (right < 0) right = 0;
            SpuSetVoiceVolume((sint32)channel, left, right);
            fade = (record->fade_remaining - 1u) & 0xFFu;
            record->fade_remaining = (uint8)fade;
            if (!fade) {
                level_queue_voice_stop(channel, &mask);
            }
        } else if (!(record->flags & 1u) && level_audio.pan_step == 3u) {
            mode = record->distance_mode;
            level_pan_voice(channel, &left, &right, mode);
            counter = record->ramp_counter;
            limit = record->ramp_limit;
            if (counter < limit) {
                next = counter + 1u;
                limit = record->ramp_limit;
                record->ramp_counter = (uint8)next;
                product = limit * (next & 0xFFu);
                if (!product) product = 1u;
                divisor = (sint16)product;
                if (!divisor)
                    draft_fail_fast("Original volume division BREAK 0x1C00", 0x8004172Cu);
                left = (sint16)((sint32)left / divisor);
                right = (sint16)((sint32)right / divisor);
            }
            SpuSetVoiceVolume((sint32)channel, (sint16)((uint16)left & 0x7FFFu), (sint16)((uint16)right & 0x7FFFu));
        }
    }
    step = level_audio.pan_step;
    level_audio.pan_step = step + 1u;
    if ((sint32)step >= 3) level_audio.pan_step = 0u;
    if (mask) SpuSetKey(0, mask);
}

uint32 sub_8005959C(uint32 owner, uint32 command, uint32 flags)
{
    uint32 random, operand, value, special = 0, field, low, high, width, selected;
    FUNCTION_MARKER(0x8005959C, "LEVEL.BIN");
    random = random_next();
    random = (uint32)((sint32)random % 100);
    operand = r_u8(command + 1);
    value = sub_8005D148(4, flags, operand, owner);
    if ((sint32)value < (sint32)random)
    {
        operand = r_u8(command + 1);
        special = sub_8005D148(4, flags, operand, owner) != 0;
    }
    if (special)
    {
        operand = r_u8(command);
        field = sub_8005D148(1, flags, operand, owner);
        selected = 0xFFFFFFFF;
    }
    else
    {
        operand = (uint32)(sint32)r_s16(command + 4);
        low = sub_8005D148(2, flags, operand, owner);
        operand = (uint32)(sint32)r_s16(command + 6);
        high = sub_8005D148(3, flags, operand, owner);
        operand = r_u8(command);
        field = sub_8005D148(1, flags, operand, owner);
        random = random_next();
        width = high - low + 1;
        if (!width || (width == 0xFFFFFFFF && random == 0x80000000))
            draft_fail_fast("Original random range division BREAK", 0x8005959C);
        selected = low + (uint32)((sint32)random % (sint32)width);
    }
    sub_8005C97C(owner, field, selected);
    return command + 8;
}

uint32 sub_80058734(uint32 owner, uint32 command, uint32 flags)
{
    uint32 value, mode;
    FUNCTION_MARKER(0x80058734, "LEVEL.BIN");
    if (!(r_u32(command) & 4)) {
        value = r_u32(command + 4); value = sub_8005D148(1, flags, value, owner);
        w_u32(owner + 0x200, value);
    }
    if (!(r_u32(command) & 8)) {
        value = r_u32(command + 8); value = sub_8005D148(2, flags, value, owner);
        w_u32(owner + 0x21C, value);
    }
    mode = r_u32(command);
    if (mode & 2) return command + 0xC;
    if (!(mode & 0x10)) {
        value = r_u32(command + 0xC); value = sub_8005D148(3, flags, value, owner);
        w_u32(owner + 0x218, value);
    }
    return command + 0x10;
}

uint32 level_sub_80046B2C(uint32 trigger, uint32 material)
{
    uint32 data, object, resource, kind, serial, speed;
    sint32 extent, value;
    FUNCTION_MARKER(0x80046B2Cu, "LEVEL.BIN");
    data = r_u32(trigger + 4u);
    resource = r_u32(material);
    object = level_sub_8006B5B8(3u, 0u, resource, 21u, 0u, 0u, 0u, material);
    if (!object) return 0u;
    kind = r_u32(material + 0xFCu);
    w_u32(object + 0xCu, 0x3008004u);
    w_u32(object + 0x14u, 0u);
    w_u32(object + 0x10u, 0x211u);
    w_u32(object + 8u, kind);
    extent = r_s16(data + 0x5Eu);
    serial = r_u8(0x800939D8u);
    w_u32(object + 0x294u, extent);
    w_u32(object + 0x290u, extent);
    speed = r_u8(data + 0x5Cu);
    w_u8(0x800939D8u, serial + 1u);
    w_u32(object + 0x36Cu, 0x80046A88u);
    w_u32(object + 0x370u, 0x8006A5B4u);
    w_u16(object + 0x2ECu, 0u);
    w_u16(object + 0x2E8u, 0u);
    w_u8(object + 0x35u, serial);
    w_u32(object + 0x374u, 0u);
    w_u32(object + 0x378u, 0u);
    w_u32(object + 0x384u, 0x8006A37Cu);
    speed <<= 16;
    w_u32(object + 0xF0u, speed);
    w_u32(object + 0xF4u, speed);
    data = r_u32(trigger + 4u);
    value = r_s16(data + 0x34u);
    sub_8005C97C(object, 1u, value);
    return object;
}

uint32 sub_80061350(uint32 trigger, uint32 material)
{
    uint32 type;
    FUNCTION_MARKER(0x80061350, "LEVEL.BIN");
    type = r_u32(material + 0xFC);
    switch (type)
    {
    case 0x1402: return sub_800563F0(trigger, material);
    case 0x1405: return sub_80054E4C(trigger, material);
    case 0x1770: case 0x1778: return sub_8005D678(trigger, material);
    case 0x1771: return level_sub_80046B2C(trigger, material);
    case 0x1772: return sub_8005E2AC(trigger, material);
    case 0x1774: return sub_800905C0(trigger, material);
    case 0x1775: return sub_8005E510(trigger, material);
    case 0x1776: return sub_8005E648(trigger, material);
    case 0x1777: case 0x1779: case 0x177A: return sub_8005E7B0(trigger, material);
    default: return 0;
    }
}

uint32 level_sub_8006D6F0(uint32 identity, uint32 resource)
{
    uint32 object, render, model;
    sint32 animation;
    FUNCTION_MARKER(0x8006D6F0, "LEVEL.BIN");
    object = sub_80061350(resource, identity);
    if (!object) return object;
    render = r_u32(object + 0x100);
    if (!render || !r_u32(render + 8)) return object;
    sub_8006A76C(object);
    render = r_u32(object + 0x100); model = r_u32(render + 8);
    animation = r_s16(model + 0x94);
    if (animation >= 0) {
        level_sub_8003F454(object, animation, 1, 0);
        level_sub_8003F8F0(object);
    }
    return object;
}

void message_callback_80069714_refs_native(XportMemoryRef packet_view, uint32 script)
{
    uint32 top, stack, filter, record_id, first = 0, second = 0;
    uint32 category = 0xFFFFFFFF, record, owner, handle, event, instance;
    top = r_u32(0x8009D5A8);
    stack = top - 2;
    w_u32(0x8009D5A8, top - 1);
    w_u32(0x8009D5A8, stack);
    filter = r_u32(0x800AD264 + ((top - 1) << 3));
    record_id = r_u32(0x800AD264 + (top << 3));
    switch (filter) {
    case 0: break;
    case 1:
    case 2:
        stack = r_u32(0x8009D5A8);
        category = r_u32(0x800AD264 + (stack << 3));
        w_u32(0x8009D5A8, stack - 1);
        break;
    case 3:
    case 4:
        stack = r_u32(0x8009D5A8);
        second = r_u32(0x800AD264 + (stack << 3));
        first = r_u32(0x800AD264 + ((stack - 1) << 3));
        w_u32(0x8009D5A8, stack - 1);
        w_u32(0x8009D5A8, stack - 2);
        break;
    case 5:
        stack = r_u32(0x8009D5A8);
        second = r_u32(0x800AD264 + (stack << 3));
        first = r_u32(0x800AD264 + ((stack - 1) << 3));
        category = r_u32(0x800AD264 + ((stack - 2) << 3));
        w_u32(0x8009D5A8, stack - 1);
        w_u32(0x8009D5A8, stack - 2);
        w_u32(0x8009D5A8, stack - 3);
        break;
    default:
        printf("Fatal Error: Unhandled FilterType(%d) for Func_UnregisterMsg.\n", (sint32)filter);
        return;
    }
    record = sub_800694C8(record_id, script);
    if (!record) return;
    if (packet_view.kind == XPORT_MEMORY_REF_GUEST) handle = r_u32(packet_view.guest_address);
    else memcpy(&handle, packet_view.host_pointer, sizeof(handle));
    owner = handle ? r_u32(0x8009D678 + ((handle & 0xFFFF) << 2)) : 0;
    event = r_u16(record);
    if (packet_view.kind == XPORT_MEMORY_REF_GUEST) instance = r_u32(packet_view.guest_address + 0xC);
    else memcpy(&instance, (const uint8 *)packet_view.host_pointer + 0xC, sizeof(instance));
    sub_80066C14(event, owner, instance, filter, first, second, category);
}

void sub_80069714(uint32 packet_view, uint32 script)
{
    FUNCTION_MARKER(0x80069714, "LEVEL.BIN");
    message_callback_80069714_refs_native(xport_guest_ref(packet_view), script);
}

uint32 sub_8006A204(uint32 message)
{
    uint32 object = 0, handle, instance = 0, event, heads, registration;
    FUNCTION_MARKER(0x8006A204, "LEVEL.BIN");
    if (!sub_8006D8AC(message + 4)) {
        handle = r_u32(message + 4);
        if (handle) object = r_u32(0x8009D678 + ((handle & 0xFFFF) << 2));
    }
    if (!object) {
        instance = r_u32(message + 0x10);
        if (!instance) return 0;
    }
    event = r_u32(message + 0x18);
    heads = r_u32(0x8009D5B0);
    registration = r_u32(heads + (event << 2));
    if (!event) return 1;
    if (object) {
        while (registration) {
            if (level_message_owner_matches(registration, object)) return 1;
            registration = r_u32(registration + 0x20);
        }
    } else {
        while (registration) {
            if (instance == r_u32(registration + 4)) return 1;
            registration = r_u32(registration + 0x20);
        }
    }
    return 0;
}

uint32 sub_80066318(void)
{
    uint32 read, written, next;
    FUNCTION_MARKER(0x80066318, "LEVEL.BIN");
    read = r_u32(0x8009D5B8);
    written = r_u32(0x8009D5BC);
    if (read != written) {
        if (sub_8006A204(0x800B6460 + read * 32)) {
            read = r_u32(0x8009D5B8);
            level_sub_800672E0(0x800B6460 + read * 32);
        }
        next = r_u32(0x8009D5B8) + 1;
        w_u32(0x8009D5B8, (sint32)next < 128 ? next : 0);
    }
    read = r_u32(0x8009D5B8);
    written = r_u32(0x8009D5BC);
    return read == written;
}

void level_sub_80090A30(void)
{
    uint32 state;
    FUNCTION_MARKER(0x80090A30, "LEVEL.BIN");
    state = r_u32(0x800AB8E8);
    switch (state) {
    case 0: sub_80066318(); break;
    case 1:
        sub_80066318(); level_sub_80074F9C(); break;
    case 2:
        sub_80066318(); level_sub_8006DA88();
        /* fall through to the second service stage */
    case 3:
        sub_80066318(); level_update_compartments();
        w_u32(0x800AB8E8, 0xFFFFFFFF); break;
    default: w_u32(0x800AB8E8, 0xFFFFFFFF); break;
    }
    state = r_u32(0x800AB8E8);
    w_u32(0x800AB8E8, state + 1);
}

void level_sub_80090AEC(void)
{
    uint32 state;
    FUNCTION_MARKER(0x80090AEC, "LEVEL.BIN");
    state = r_u32(0x800AB8EC);
    switch (state) {
    case 0: sub_800663B8(); break;
    case 1: level_sub_80075034(); break;
    case 2: level_sub_80090A30(); break;
    default: w_u32(0x800AB8EC, 0xFFFFFFFF); break;
    }
    state = r_u32(0x800AB8EC);
    w_u32(0x800AB8EC, state + 1);
}

void level_sub_80090B80(void)
{
    uint32 time, prior, toggle, buffer;
    sint32 skipped;
    FUNCTION_MARKER(0x80090B80, "LEVEL.BIN");
    w_u32(0x800AB8E4, 0);
    w_u32(0x800AB8E0, 1);
    level_sub_80090A30();
    time = VSync(-1);
    prior = r_u32(0x80097FCC);
    if (prior == time) {
        do {
            level_sub_80090AEC();
            time = VSync(-1);
        } while (r_u32(0x80097FCC) == time);
        prior = r_u32(0x80097FCC);
    }
    if (prior == time - 1) {
        do {
            level_sub_80090A30();
            time = VSync(-1);
        } while (r_u32(0x80097FCC) == time - 1);
    }
    toggle = 1 - r_u32(0x800AB8F0);
    prior = r_u32(0x80097FCC);
    skipped = (sint32)(time - prior + toggle) >> 1;
    w_u32(0x800AB8F0, toggle);
    w_u32(0x8009A5D0, skipped > 0 ? (uint32)skipped - 1 : 0);
    w_u32(0x800AB8E0, 0);
    if (!r_u32(0x800AB8E4)) {
        buffer = r_u32(0x8009C824);
        w_u32(0x800AB8E4, 1);
        buffer = buffer == 0;
        w_u32(0x8009C824, buffer);
        native_put_disp_env(0x8009A7A0 + buffer * 20);
    }
    buffer = r_u32(0x8009C824);
    native_put_draw_env(0x8009A630 + buffer * 184);
    w_u32(0x80097FCC, time);
}

void sub_800504A0(void)
{
    FUNCTION_MARKER(0x800504A0, "LEVEL.BIN");
    if (r_u32(0x80097FD0)) {
        while (DrawSync(1))
            w_u32(0x80097FDC, r_u32(0x80097FDC) + 1);
    }
    level_sub_80090B80();
}

void sub_800504F8(void)
{
    uint32 ordering;
    FUNCTION_MARKER(0x800504F8, "LEVEL.BIN");
    sub_800504A0();
    ordering = r_u32(0x8009C824) ? 0x8009AFC4 : 0x8009BFC4;
    DrawOTag(psx_addr(ordering, 4));
    w_u32(0x80097FB4, 0);
}

void sub_8004E8FC(uint32 owner, uint32 channel)
{
    uint32 limit, cursor, kind, buffer_offset, base, packet, index, multiplier, count;
    uint32 pointer, header, tag, old_cursor;
    uint16 page;
    DR_MODE *draw_mode;
    FUNCTION_MARKER(0x8004E8FC, "LEVEL.BIN");
    kind = r_u32(owner + 0x221C);
    cursor = sub_80053BD4(kind, &limit);
    buffer_offset = kind * 24;
    limit -= 12;
    for (base = 0x80096E60; base < 0x80096E60 + 0x114C; base += 0x1EC) {
        if (!r_u8(base + 0x1E3)) continue;
        if (!(r_u32(base + 0x1E8) & (1u << (channel & 31)))) continue;
        if (limit < cursor) { sub_80053BF4(limit); break; }
        multiplier = r_u8(base + 0x1E2) ? 5 : 1;
        count = r_u16(base + 0x1E0) * multiplier;
        for (index = 0; index < count; ++index) {
            packet = base + buffer_offset + index * 0x30;
            pointer = r_u32(owner + 0x2218);
            header = r_u32(packet);
            tag = r_u32(pointer);
            w_u32(packet, (header & 0xFF000000) | (tag & 0xFFFFFF));
            pointer = r_u32(owner + 0x2218);
            tag = r_u32(pointer);
            w_u32(pointer, (tag & 0xFF000000) | (packet & 0xFFFFFF));
            count = r_u16(base + 0x1E0) * multiplier;
        }
        page = GetTPage(0, r_u8(base + 0x1E4), 0, 0);
        draw_mode = (DR_MODE *)psx_addr(cursor, sizeof(*draw_mode));
        SetDrawMode(draw_mode, 1, 0, page, 0);
        pointer = r_u32(owner + 0x2218);
        header = r_u32(cursor);
        tag = r_u32(pointer);
        w_u32(cursor, (header & 0xFF000000) | (tag & 0xFFFFFF));
        pointer = r_u32(owner + 0x2218);
        tag = r_u32(pointer);
        old_cursor = cursor;
        cursor += 12;
        w_u32(pointer, (tag & 0xFF000000) | (old_cursor & 0xFFFFFF));
    }
    sub_80053BF4(cursor);
}

void level_sub_8008019C(uint32 object, uint32 render_context)
{
    uint32 state, node, ordering, header, tag;
    FUNCTION_MARKER(0x8008019Cu, "LEVEL.BIN");
    state = r_u32(object + 0x388u);
    sub_8004E8FC(render_context, (uint32)r_u8(state + 0x152u));
    node = state + r_u32(render_context + 0x221Cu) * 40u + 0xB8u;
    ordering = r_u32(render_context + 0x2218u); header = r_u32(node); tag = r_u32(ordering);
    w_u32(node, (header & 0xFF000000u) | (tag & 0xFFFFFFu));
    node = state + r_u32(render_context + 0x221Cu) * 40u + 0xB8u;
    ordering = r_u32(render_context + 0x2218u); tag = r_u32(ordering);
    w_u32(ordering, (tag & 0xFF000000u) | (node & 0xFFFFFFu));
}

void level_sub_8007CAF8(uint32 object, uint32 first, uint32 second)
{
    uint32 buffer, ordering, limit, packet, state, mode, flags, x, y, index, current, header, tag;
    uint32 x0[4], y0[4], x1[4], y1[4];
    FUNCTION_MARKER(0x8007CAF8u, "LEVEL.BIN");

    buffer = r_u32(0x8009C83Cu); ordering = r_u32(0x8009C838u);
    packet = sub_80053BD4(buffer, &limit);
    limit -= 16u;
    if (packet + 64u > limit) return;
    state = r_u32(object + 0x388u); mode = r_u32(state + 0x1C8u);
    if (mode == 6u) return;
    flags = r_u32(state);
    if (!(flags & 0x20u)) return;
    if (!mode && !(flags & 0x1800000u)) {
        level_sub_8007C71C(object);
        return;
    }
    x = r_u16(state + 0x190u);
    if (!mode) x += r_u16(state + 0x194u);
    y = r_u16(state + 0x192u);
    if (!mode) y += r_u16(state + 0x196u);
    mode = r_u32(state + 0x1C8u);
    x0[0] = x; x1[0] = x;
    if (mode == 5u) {
        y0[0] = y - 8u; y1[0] = y + 6u;
        x0[1] = x - 24u; y0[1] = y - 18u; x1[1] = x + 24u; y1[1] = y - 18u;
        x0[2] = x - 32u; y0[2] = y - 12u; x1[2] = x - 8u; y1[2] = y + 16u;
        x0[3] = x + 32u; y0[3] = y - 12u; x1[3] = x + 8u; y1[3] = y + 16u;
    } else {
        y0[0] = y - 12u; y1[0] = y - 5u;
        x0[1] = x; y0[1] = y + 12u; x1[1] = x; y1[1] = y + 5u;
        x0[2] = x - 18u; y0[2] = y; x1[2] = x - 8u; y1[2] = y;
        x0[3] = x + 18u; y0[3] = y; x1[3] = x + 8u; y1[3] = y;
    }
    for (index = 0u; index < 4u; ++index) {
        current = packet + index * 16u;
        setLineF2((LINE_F2 *)psx_addr(current, 16u));
        if (!index) w_u16(current + 10u, (uint16)y0[index]);
        header = 0u;
        if (!index || mode != 5u) header = r_u32(current);
        if (index) {
            if (index == 1u && mode != 5u) w_u16(current + 10u, (uint16)y0[index]);
            else w_u16(current + 8u, (uint16)x0[index]);
        }
        w_u8(current + 4u, 0x80u); w_u8(current + 5u, 0x20u); w_u8(current + 6u, 0x20u);
        if (!index || (index == 1u && mode != 5u)) w_u16(current + 8u, (uint16)x0[index]);
        else w_u16(current + 10u, (uint16)y0[index]);
        w_u16(current + 12u, (uint16)x1[index]); w_u16(current + 14u, (uint16)y1[index]);
        if (index && mode == 5u) header = r_u32(current);
        tag = r_u32(ordering + 4u);
        w_u32(current, (header & 0xFF000000u) | (tag & 0xFFFFFFu));
        tag = r_u32(ordering + 4u);
        w_u32(ordering + 4u, (tag & 0xFF000000u) | (current & 0xFFFFFFu));
    }
    sub_80053BF4(packet + 64u);
}

uint32 sub_80013F98(uint32 ordering_tag, uint32 last, uint32 end)
{
    uint32 header, next, tail, node, tag, result;
    FUNCTION_MARKER(0x80013F98u, "SLUS_009.74");
    header = r_u32(last); end &= 0xFFFFFFu;
    for (;;) {
        next = header & 0xFFFFFFu;
        result = header >> 24u;
        if ((header >> 24u) >= 2u) break;
        last = next | 0x80000000u;
        if (next == end) return result;
        header = r_u32(last);
    }
    tail = r_u32(ordering_tag); w_u32(ordering_tag, last & 0xFFFFFFu);
    while (next != end) {
        node = next | 0x80000000u; tag = r_u32(node); next = tag & 0xFFFFFFu;
        result = tag >> 24u;
        if ((tag >> 24u) >= 2u) {
            result = node & 0xFFFFFFu;
            w_u32(last, (header & 0xFF000000u) | (node & 0xFFFFFFu));
            header = tag; last = node;
        }
    }
    w_u32(last, (header & 0xFF000000u) | (tail & 0xFFFFFFu));
    return result;
}

sint16 *sub_80013E58(uint32 quaternion, sint16 *matrix)
{
    uint32 a, b, x, y, z, w, doubled_x, doubled_y, doubled_w, first[3], second[3], value;
    FUNCTION_MARKER(0x80013E58u, "SLUS_009.74");
    a = r_u32(quaternion); b = r_u32(quaternion + 4u);
    x = (uint32)(sint32)(sint16)a; y = (uint32)((sint32)a >> 16);
    z = (uint32)(sint32)(sint16)b; w = (uint32)((sint32)b >> 16);
    xport_gte_write_control(0u, (w << 16u) | (x & 0xFFFFu));
    value = (y << 16u) | (z & 0xFFFFu);
    xport_gte_write_control(1u, value); xport_gte_write_control(3u, value);
    xport_gte_write_control(2u, ((0u - z) & 0xFFFFu) | (w << 16u));
    xport_gte_write_control(4u, 0u - x);
    doubled_x = x + x; doubled_w = w + w; doubled_y = y + y;
    xport_gte_write_data(0u, (doubled_w << 16u) | (doubled_x & 0xFFFFu));
    xport_gte_write_data(1u, 0u); xport_gte_execute(0x486012u);
    first[0] = xport_gte_read_data(25u); first[1] = xport_gte_read_data(26u); first[2] = xport_gte_read_data(27u);
    xport_gte_write_data(0u, doubled_y & 0xFFFFu); xport_gte_write_data(1u, doubled_w);
    xport_gte_execute(0x486012u);
    matrix[0] = (sint16)(first[0] - 0x1000u); matrix[3] = (sint16)first[1];
    matrix[6] = (sint16)first[2];
    second[0] = xport_gte_read_data(25u); second[1] = xport_gte_read_data(26u); second[2] = xport_gte_read_data(27u);
    xport_gte_write_data(0u, (0u - doubled_y) << 16u); xport_gte_write_data(1u, doubled_x);
    xport_gte_execute(0x486012u);
    matrix[1] = (sint16)second[0]; matrix[4] = (sint16)(second[1] - 0x1000u);
    matrix[7] = (sint16)second[2];
    value = ((uint32)((sint32)(z * z) >> 12) << 1u) + ((uint32)((sint32)(w * w) >> 12) << 1u) - 0x1000u;
    a = xport_gte_read_data(25u); b = xport_gte_read_data(26u);
    matrix[2] = (sint16)a; matrix[5] = (sint16)b; matrix[8] = (sint16)value;
    return matrix;
}

void sub_80013AE4(uint32 node, const MATRIX *matrix, uint32 output, uint32 render)
{
    MATRIX local;
    sint16 rotation[9];
    uint32 id, limit, quaternions, axis, word, magnitude, high[3], low[3], product[3];
    uint32 input0, input1, input2, input3, input4, local0, local1, local2, local3, local4;
    uint32 translation[3], base_translation[3], second[3], table, vertices, count, destination;
    uint32 total, index, point, child, positions, x, y, z;
    FUNCTION_MARKER(0x80013AE4, "SLUS_009.74");
    id = r_u16(node);
    limit = r_u32(0x8009EAB4);
    quaternions = r_u32(render + 0x88);
    if (id > limit || !quaternions) return;
    sub_80013E58(quaternions + id * 8, rotation);
    memcpy(local.m, rotation, sizeof(rotation));
    for (axis = 0; axis < 3; ++axis) {
        word = (uint32)r_s16(node + 2 + axis * 2) << 19;
        if ((sint32)word < 0) {
            magnitude = 0 - word;
            high[axis] = 0 - (uint32)((sint32)magnitude >> 15);
            low[axis] = 0 - (magnitude & 0x7FFF);
        } else {
            high[axis] = (sint32)word >> 15;
            low[axis] = word & 0x7FFF;
        }
    }
    memcpy(&input0, (const uint8 *)matrix->m, sizeof(input0));
    memcpy(&input1, (const uint8 *)matrix->m + 4, sizeof(input1));
    xport_gte_write_data(9, high[0]);
    xport_gte_write_data(10, high[1]);
    xport_gte_write_data(11, high[2]);
    memcpy(&input2, (const uint8 *)matrix->m + 8, sizeof(input2));
    xport_gte_write_control(0, input0);
    xport_gte_write_control(1, input1);
    memcpy(&input3, (const uint8 *)matrix->m + 12, sizeof(input3));
    xport_gte_write_control(2, input2);
    input4 = (uint16)matrix->m[2][2];
    xport_gte_write_control(3, input3);
    xport_gte_write_control(4, input4);
    xport_gte_execute(0x41E012);
    product[0] = xport_gte_read_data(25);
    product[1] = xport_gte_read_data(26);
    product[2] = xport_gte_read_data(27);
    xport_gte_write_data(9, low[0]);
    xport_gte_write_data(10, low[1]);
    xport_gte_write_data(11, low[2]);
    xport_gte_execute(0x49E012);
    base_translation[0] = matrix->t[0];
    base_translation[1] = matrix->t[1];
    base_translation[2] = matrix->t[2];
    memcpy(&local0, (const uint8 *)local.m, sizeof(local0));
    second[0] = xport_gte_read_data(25);
    second[1] = xport_gte_read_data(26);
    second[2] = xport_gte_read_data(27);
    memcpy(&local1, (const uint8 *)local.m + 4, sizeof(local1));
    translation[0] = second[0] + (product[0] << 3) + base_translation[0];
    translation[1] = second[1] + (product[1] << 3) + base_translation[1];
    memcpy(&local2, (const uint8 *)local.m + 8, sizeof(local2));
    translation[2] = second[2] + (product[2] << 3) + base_translation[2];
    memcpy(&local3, (const uint8 *)local.m + 12, sizeof(local3));
    local4 = (uint16)local.m[2][2];
    xport_gte_write_control(5, (sint32)((translation[0] << 1) + 0x80000) >> 20);
    xport_gte_write_control(6, (sint32)((translation[1] << 1) + 0x80000) >> 20);
    xport_gte_write_control(7, (sint32)((translation[2] << 1) + 0x80000) >> 20);
    table = r_u32(render + 0x80);
    xport_gte_write_control(0, local0);
    xport_gte_write_control(1, local1);
    xport_gte_write_control(2, local2);
    xport_gte_write_control(3, local3);
    table = r_u32(table);
    xport_gte_write_control(4, local4);
    limit = r_u32(0x8009EAB8);
    local.t[0] = translation[0];
    if (id > limit) return;
    local.t[1] = translation[1];
    local.t[2] = translation[2];
    vertices = r_u32(table + id * 8);
    count = r_u32(table + id * 8 + 4);
    total = r_u32(0x1F8003FC);
    destination = r_u32(0x8009EABC);
    w_u32(0x1F8003FC, total + count);
    w_u32(output + id * 4, destination);
    w_u32(0x8009EABC, destination + count * 8);
    index = 0;
    while (index != count) {
        point = vertices + index * 8;
        xport_gte_write_data(0, r_u32(point));
        xport_gte_write_data(1, r_u32(point + 4));
        xport_gte_execute(0x480012);
        point = destination + index * 8;
        ++index;
        x = xport_gte_read_data(25);
        y = xport_gte_read_data(26);
        z = xport_gte_read_data(27);
        w_u16(point, x);
        w_u16(point + 2, y);
        w_u16(point + 4, z);
    }
    child = r_u32(node + 16);
    if (child) sub_80013AE4(child, matrix, output, render);
    child = r_u32(node + 12);
    if (child) sub_80013AE4(child, &local, output, render);
    positions = r_u32(render + 0x94) + id * 8;
    w_u16(positions, (sint32)((translation[0] << 1) + 0x80000) >> 20);
    w_u16(positions + 2, (sint32)((translation[1] << 1) + 0x80000) >> 20);
    w_u16(positions + 4, (sint32)((translation[2] << 1) + 0x80000) >> 20);
}



uint32 level_sub_8006A96C(uint32 instance, uint32 material, uint32 flags, uint32 object)
{
    static const uint8 fields[13][3] = {
        {4, 4, 4}, {8, 12, 4}, {12, 12, 4}, {28, 28, 2}, {30, 30, 2},
        {52, 52, 4}, {48, 48, 4}, {56, 56, 4}, {16, 16, 4}, {20, 20, 4},
        {64, 64, 2}, {66, 66, 2}, {68, 68, 2}
    };
    uint32 bytes = 0, cursor = 0, pointer, count, packed, index, offset, source, destination;
    uint32 first_count, copy_count, model, value, field, kind, first_word, second_word;
    FUNCTION_MARKER(0x8006A96C, "LEVEL.BIN");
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
    if ((sint32)level_sub_8006A910(0x42A7A5EF) >= 0)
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
            sub_8008ED30() : sub_80036BF0(bytes);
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
    level_sub_8006D84C(instance + 0x54, 0);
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
    }
    return 1;
}

uint32 level_sub_8003F454(uint32 object, sint32 animation, uint32 force, uint32 channel)
{
    uint32 instance, geometry, descriptor, state, mask, accepted = 0;
    uint32 source, destination, bytes, count, capacity, index, offset;
    uint32 words[2], word, address, shift, upper, lower;
    sint32 selected = (sint16)animation;
    FUNCTION_MARKER(0x8003F454, "LEVEL.BIN");
    instance = r_u32(object + 0x100);
    geometry = r_u32(instance + 8);
    descriptor = r_u32(geometry + 0xB8) + (uint32)selected * 16;
    if (selected < 0) return 0;
    state = object + channel * 116 + 0x104;
    if (!force) {
        mask = r_u32(descriptor);
        if (mask & r_u32(state + 4)) {
            w_u32(state + 16, descriptor);
            w_u16(state + 26, (uint16)animation);
            w_u32(state + 20, r_u32(descriptor + 12));
            instance = r_u32(object + 0x100);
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
                instance = r_u32(object + 0x100);
                source = r_u32(instance + 0x88);
                if (source) {
                    bytes = (uint32)r_u16(instance + 0x72) * 8;
                    destination = r_u32(instance + 0x8C);
                    draft_missing_call(0x800154EC, destination, source, bytes);
                }
            }
            w_u16(r_u32(object + 0x100) + 0x3E, 4);
            w_u16(r_u32(object + 0x100) + 0x40, 0xFFFF);
        } else if (!(mask & r_u32(state)) &&
            ((mask & r_u32(state + 8)) || (mask & r_u32(state + 12)) || r_u32(state + 16))) {
            return 0;
        }
    }
    if (!accepted) {
        w_u32(state + 16, descriptor);
        w_u16(state + 26, (uint16)animation);
        w_u32(state + 20, r_u32(descriptor + 12));
        w_u16(r_u32(object + 0x100) + 0x3E, 0);
    }
    w_u32(object + 0x1FC, 0);
    w_u32(state, 0); w_u32(state + 4, 0xFFFFFFFF);
    w_u32(state + 8, 0); w_u32(state + 12, 0);
    w_u32(object + 0x28C, r_u32(object + 0x288));
    index = 0; offset = 0;
    if (!channel) {
        sub_8004C64C(object, 0xFFFFFFFF, -1, -1, -1);
        instance = r_u32(object + 0x100);
        geometry = r_u32(instance + 8);
        count = r_u32(geometry + 0xB0);
        if (count) {
            capacity = r_u32(object + 0x1EC);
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
    while (index < r_u32(object + 0x1EC)) {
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

void sub_8004C64C(uint32 object, uint32 mask, sint32 value, sint32 radius, sint32 other)
{
    uint32 index = 0u, offset = 0u, record, squared;
    FUNCTION_MARKER(0x8004C64Cu, "LEVEL.BIN");
    if (!r_u16(object + 54u)) return;
    do {
        record = r_u32(object + 0x304u) + offset;
        if (r_u32(record + 4u) & mask) {
            if (value > 0) w_u32(record + 8u, (uint32)value);
            else if (value < 0) w_u32(record + 8u, r_u32(record + 12u));
            if (other > 0) w_u32(r_u32(object + 0x304u) + offset + 16u, (uint32)other);
            else if (other < 0) {
                record = r_u32(object + 0x304u) + offset;
                w_u32(record + 16u, r_u32(record + 20u));
            }
            if (radius > 0) {
                w_u32(r_u32(object + 0x304u) + offset + 52u, (uint32)radius);
                squared = (uint32)radius * (uint32)radius;
                w_u32(r_u32(object + 0x304u) + offset + 56u, squared);
            } else if (radius < 0) {
                record = r_u32(object + 0x304u) + offset;
                w_u32(record + 52u, r_u32(record + 48u));
                record = r_u32(object + 0x304u) + offset;
                squared = r_u32(record + 52u);
                w_u32(record + 56u, squared * squared);
            }
        }
        ++index; offset += 72u;
    } while (index < (uint32)r_u16(object + 54u));
}

uint32 sub_800590B4(uint32 owner, uint32 command, uint32 flags)
{
    uint32 field, value;
    FUNCTION_MARKER(0x800590B4, "LEVEL.BIN");
    value = r_u16(command);
    field = sub_8005D148(1, flags, value, owner);
    value = r_u32(command + 4);
    value = sub_8005D148(2, flags, value, owner);
    sub_8005C97C(owner, field, value);
    return command + 8;
}

uint32 sub_80059218(uint32 owner, uint32 command, uint32 flags)
{
    uint32 value, state;
    FUNCTION_MARKER(0x80059218, "LEVEL.BIN");
    value = r_u16(command);
    value = sub_8005D148(1, flags, value, owner);
    value -= 1;
    state = r_u32(0x80099EC4);
    w_u16(state + 0x1C, value);
    w_u32(0x80099EC0, 1);
    return command + 4;
}

void level_sub_80046C38(uint32 camera, uint32 x, uint32 y, uint32 z)
{
    uint32 data;
    FUNCTION_MARKER(0x80046C38u, "LEVEL.BIN");
    data = r_u32(camera + 0x388u);
    w_u16(data + 0xD0u, x);
    w_u16(data + 0xD2u, y);
    w_u16(data + 0xD4u, z);
}

void level_sub_8004760C(uint32 state)
{
    uint32 first, second;
    FUNCTION_MARKER(0x8004760Cu, "LEVEL.BIN");
    w_u32(state + 0x94u, 0xFFFFFF10u);
    w_u32(state + 0x98u, 0xFFFFFF12u);
    w_u32(state + 0x20u, 0x00C80000u);
    w_u32(state + 0x2Cu, 0x00C80000u);
    w_u32(state + 0x38u, 0x00C80000u);
    w_u32(state + 0x78u, 0x00C80000u);
    w_u32(state + 0x84u, 0x00C80000u);
    first = r_u32(state + 0x98u);
    w_u32(state + 0x18u, 0u); w_u32(state + 0x24u, 0u); w_u32(state + 0x30u, 0u);
    w_u32(state + 0x48u, 0u); w_u32(state + 0x50u, 0u); w_u32(state + 0x54u, 0u);
    w_u32(state + 0x5Cu, 0u); w_u32(state + 0x60u, 0u); w_u32(state + 0x68u, 0u);
    w_u32(state + 0x80u, 0u);
    second = first;
    w_u32(state + 0x1Cu, first << 16);
    first = r_u32(state + 0x98u);
    w_u32(state + 0x28u, second << 16);
    second = r_u32(state + 0x94u);
    w_u32(state + 0x34u, first << 16);
    first = r_u32(state + 0x94u);
    w_u32(state + 0x4Cu, second << 16);
    second = first;
    w_u32(state + 0x58u, first << 16);
    first = r_u32(state + 0x94u);
    w_u32(state + 0x64u, second << 16);
    w_u32(state + 0x7Cu, first << 16);
    w_u32(state + 0x88u, first << 16);
    w_u32(state + 0x8Cu, 0u);
}

uint32 level_sub_8006D574(uint32 type, uint32 resource)
{
    uint32 object, instance, geometry;
    sint32 animation;
    FUNCTION_MARKER(0x8006D574, "LEVEL.BIN");
    object = sub_80061168(type, resource);
    if (!object) return 0;
    instance = r_u32(object + 0x100);
    if (!instance || !r_u32(instance + 8)) return object;
    sub_8006A76C(object);
    geometry = r_u32(r_u32(object + 0x100) + 8);
    animation = r_s16(geometry + 0x94);
    if (animation >= 0) {
        level_sub_8003F454(object, animation, 1, 0);
        level_sub_8003F8F0(object);
    }
    return object;
}

void level_sub_8007BD1C(uint32 object)
{
    FUNCTION_MARKER(0x8007BD1Cu, "LEVEL.BIN");
    w_u32(object + 0x36Cu, 0x8007A6B0u);
    w_u32(object + 0x370u, 0x8007B8F4u);
    w_u32(object + 0x374u, 0x8007C1D0u);
    w_u32(object + 0x378u, 0x8007B4B8u);
    w_u32(object + 0x37Cu, 0x8007C030u);
    w_u32(object + 0x384u, 0x8007BA00u);
}

uint32 sub_80058C38(uint32 owner, uint32 command)
{
    FUNCTION_MARKER(0x80058C38, "LEVEL.BIN");
    return sub_80058C78(owner, command);
}

uint32 sub_80058C58(uint32 owner, uint32 command)
{
    FUNCTION_MARKER(0x80058C58, "LEVEL.BIN");
    return sub_80058C78(owner, command);
}

uint32 sub_80058F84(uint32 owner, uint32 command, uint32 flags)
{
    uint32 offset, value, current;
    FUNCTION_MARKER(0x80058F84, "LEVEL.BIN");
    offset = r_u8(command) ? 0x10 : 0xC;
    value = r_u32(command + 4);
    value = sub_8005D148(1, flags, value, owner);
    current = r_u32(owner + offset);
    w_u32(owner + offset, current | value);
    return command + 8;
}

uint32 sub_800594AC(uint32 owner, uint32 command, uint32 flags)
{
    uint32 value, model;
    FUNCTION_MARKER(0x800594AC, "LEVEL.BIN");
    if (owner)
    {
        value = r_u8(command);
        value = sub_8005D148(1, flags, value, owner);
        model = r_u32(owner + 0x100);
        sub_8008DAA8(model, value);
    }
    return command + 4;
}

uint32 sub_80057D9C(uint32 owner, uint32 command)
{
    uint32 packed, model, animation, pointer, header, state, value, end, count;
    uint32 source, destination, length, first, second, data, index, words[2];
    uint32 word, address, lane, left, right;
    sint32 mode, countdown;
    FUNCTION_MARKER(0x80057D9C, "LEVEL.BIN");
    packed = r_u16(command); model = r_u32(owner + 0x100);
    mode = (sint16)packed >> 12; animation = packed & 0xFFF;
    pointer = r_u32(model + 0x78); value = r_u32(pointer + animation * 4);
    if (!value) sub_80089B04(1, 0x100);
    header = r_u32(0x80099EB4); w_u16(header, animation);
    count = r_u16(command + 4); w_u16(header + 2, count);
    if ((sint16)count < 3) count = 3;
    state = r_u32(0x80099EC4); w_u16(header + 4, count);
    end = (uint32)(sint32)r_s16(command + 6); w_u16(state + 0x18, end);
    if (end == 0xFFFFFFFF) {
        if (r_u32(model + 0x74)) {
            pointer = r_u32(model + 0x78); pointer = r_u32(pointer + animation * 4);
            value = r_u8(pointer);
        } else {
            pointer = r_u32(model + 8); pointer = r_u32(pointer + 0x98);
            value = r_u16(pointer + animation * 0x10 + 4);
        }
        w_u16(state + 0x18, value - 1);
    } else if (end == (uint32)(sint32)r_s16(header + 2)) w_u16(state + 0x18, 0xFFFF);
    if (!r_u32(0x80099EB0)) {
        if (mode == 1) {
            if (r_u32(model + 0x74)) {
                pointer = r_u32(owner + 0x100);
                for (word = 0; word < 2; ++word) {
                    address = pointer + 0x98 + word * 4; lane = address & 3;
                    left = r_masked_u32((address + 3) & ~3U, (1U << (((address + 3) & 3) + 1)) - 1);
                    right = r_masked_u32(address & ~3U, (15U << lane) & 15);
                    words[word] = lane ? (right >> (lane * 8)) | (left << ((4 - lane) * 8)) : right;
                }
                for (word = 0; word < 2; ++word) {
                    address = pointer + 0xA0 + word * 4; lane = (address + 3) & 3;
                    w_masked_u32((address + 3) & ~3U, words[word] >> ((3 - lane) * 8), (1U << (lane + 1)) - 1);
                    lane = address & 3;
                    w_masked_u32(address & ~3U, words[word] << (lane * 8), (15U << lane) & 15);
                }
                pointer = r_u32(owner + 0x100); source = r_u32(pointer + 0x88);
                if (source) {
                    length = r_u16(pointer + 0x72); destination = r_u32(pointer + 0x8C);
                    /* sdk boundary retains the existing forward byte-copy adapter */
                    draft_missing_call(0x800154EC, destination, source, length << 3);
                }
            } else {
                destination = r_u32(model + 0x30); length = r_u16(model + 0x3C); source = r_u32(model + 0x2C);
                draft_missing_call(0x800154EC, destination, source, length << 3);
            }
            w_u16(model + 0x3E, 4); w_u16(model + 0x40, 0xFFFF);
        } else if (mode == 2) w_u16(model + 0x3E, 0);
        else {
            countdown = r_s16(model + 0x3E); value = r_u16(model + 0x3E);
            if (countdown > 0) w_u16(model + 0x3E, value - 1);
        }
    }
    if (r_u32(model + 0x74)) {
        pointer = r_u32(model + 0x78); pointer = r_u32(pointer + animation * 4); value = r_u8(pointer + 2);
        if (value) {
            data = r_u32(model + 8); value = r_u32(data + (value - 1) * 4 + 0xEC);
            index = level_sub_8006A910(value);
            if ((sint32)index < 0) sub_80089B04(2, 0x18);
            data = level_sub_8006A8FC(index);
            value = r_u32(data + 0x38); w_u32(model + 0x7C, value);
            value = r_u32(data + 0x84); w_u32(model + 0x80, value);
        } else {
            first = r_u32(model + 8); second = r_u32(model + 8);
            value = r_u32(first + 0x38); w_u32(model + 0x7C, value);
            value = r_u32(second + 0x84); w_u32(model + 0x80, value);
        }
    } else {
        pointer = r_u32(model + 8); pointer = r_u32(pointer + 0x98);
        value = r_u16(pointer + animation * 0x10 + 4);
        if (!value) sub_80089B04(1, 0x100);
    }
    level_sub_8003F1F8(owner);
    state = r_u32(0x80099EC4); w_u16(state + 0x1C, 0);
    w_u32(owner + 0x248, 0); w_u32(owner + 0x244, 0); w_u32(owner + 0x240, 0);
    w_u32(0x80099EC0, 1);
    return command + 8;
}

void sub_800665BC(uint32 object, uint32 trigger)
{
    FUNCTION_MARKER(0x800665BCu, "LEVEL.BIN");
    if (!object && !trigger) printf("Msg_Initialize: pObj and pTrig al NULL - Initialize failed!\n");
    else level_sub_800664A0(object, trigger, 0u);
}

uint32 sub_8006D8AC(uint32 handle_ptr)
{
    FUNCTION_MARKER(0x8006D8AC, "LEVEL.BIN");
    return actor_handle_expired(r_u32(handle_ptr), 0);
}

uint32 sub_8006D898(uint32 handle)
{
    FUNCTION_MARKER(0x8006D898u, "LEVEL.BIN");
    return r_u16(handle);
}

void sub_80064858(uint32 format, ...)
{
    FUNCTION_MARKER(0x80064858, "LEVEL.BIN");
    /* original only spills unused argument homes, omitted under native ABI */

}

uint32 sub_80066C14(uint32 event, uint32 owner, uint32 instance, uint32 filter, uint32 other_owner, uint32 other_instance, uint32 category)
{
    uint32 data, entry, next, previous = 0, removed = 0, matches, erase;
    FUNCTION_MARKER(0x80066C14, "LEVEL.BIN");
    data = r_u32(0x8009D5AC);
    if (data ? (sint32)event >= r_s32(data) : (sint32)event >= 0) {
        printf("UnregisterMessage: Invalid messageID! (%d)\n", (sint32)event);
        return 0;
    }
    entry = r_u32(r_u32(0x8009D5B0) + (event << 2));
    while (entry) {
        next = r_u32(entry + 0x20);
        matches = 0;
        if (owner) matches = level_message_owner_matches(entry, owner);
        if (!matches && instance) matches = instance == r_u32(entry + 4);
        erase = 0;
        if (matches) {
            if (!filter) erase = 1;
            else if (r_u32(entry + 8) == filter) {
                switch (filter) {
                case 0: break;
                case 1:
                case 2: erase = r_u32(entry + 0x14) == category; break;
                case 3:
                case 4:
                    if (other_owner) erase = level_message_owner_matches(entry + 0xC, other_owner);
                    if (!erase && other_instance) erase = other_instance == r_u32(entry + 0x10);
                    break;
                case 5:
                    if (r_u32(entry + 0x14) != category) break;
                    if (other_owner) erase = level_message_owner_matches(entry + 0xC, other_owner);
                    if (!erase && other_instance) erase = other_instance == r_u32(entry + 0x10);
                    break;
                default:
                    printf("Fatal Error: Unhandled FilterType(%d) for UnregisterMessage.\n", (sint32)filter);
                    return 0;
                }
            }
        }
        if (erase) {
            removed = 1;
            if (!previous) w_u32(r_u32(0x8009D5B0) + (event << 2), next);
            else w_u32(previous + 0x20, next);
            sub_80066918(entry);
            if (other_owner || other_instance) return 1;
        } else previous = entry;
        entry = next;
    }
    return removed;
}

void level_sub_80074AD8(uint32 object, uint32 resource)
{
    uint32 geometry, x, y, z;
    FUNCTION_MARKER(0x80074AD8u, "LEVEL.BIN");
    if (resource) {
        geometry = r_u32(resource + 4u);
        w_u32(object + 0x228u, (uint32)(sint16)r_u16(geometry + 24u) << 16);
        w_u32(object + 0x22Cu, (uint32)(sint16)r_u16(geometry + 26u) << 16);
        w_u32(object + 0x230u, (uint32)(sint16)r_u16(geometry + 28u) << 16);
        w_u32(object + 0x20Cu, (uint32)(sint16)r_u16(geometry + 16u) << 16);
        w_u32(object + 0x210u, (uint32)(sint16)r_u16(geometry + 18u) << 16);
        w_u32(object + 0x214u, (uint32)(sint16)r_u16(geometry + 20u) << 16);
        x = r_u32(object + 0x20Cu); y = r_u32(object + 0x210u); z = r_u32(object + 0x214u);
        w_u32(object + 0x258u, x); w_u32(object + 0x25Cu, y); w_u32(object + 0x260u, z);
    } else {
        w_u32(object + 0x214u, 0u); w_u32(object + 0x210u, 0u); w_u32(object + 0x20Cu, 0u);
        w_u32(object + 0x230u, 0u); w_u32(object + 0x22Cu, 0u); w_u32(object + 0x228u, 0u);
    }
    x = r_u32(object + 0x20Cu); y = r_u32(object + 0x210u); z = r_u32(object + 0x214u);
    w_u32(object + 0x3BCu, x); w_u32(object + 0x3C0u, y); w_u32(object + 0x3C4u, z);
}

void level_sub_8007BC0C(uint32 player, uint32 mode)
{
    uint32 data, value, camera, camera_data;
    FUNCTION_MARKER(0x8007BC0Cu, "LEVEL.BIN");
    data = r_u32(player + 0x388u);
    w_u32(player + 12u, 0x29u);
    w_u32(player + 16u, 0x20000u);
    value = r_u8(data + 0x152u) ? 0x22000u : 0x21000u;
    w_u32(player + 16u, value);
    w_u32(data + 0x8Cu, 1u);
    value = r_u32(data);
    w_u8(data + 0x54u, 0u);
    value &= 0x30480000u;
    w_u32(data, value); w_u32(data + 4u, value);
    w_u32(data + 0x40u, r_s16(0x80093644u));
    value = mode ? r_u8(data + 0x152u) : 0xFFFFFFFFu;
    level_sub_80079718(player, (sint32)value);
    w_u32(data + 0x1C0u, 0xFFFFFFFFu);
    w_u32(data + 0x13Cu, 0u); w_u32(data + 0x12Cu, 0u);
    w_u32(data + 0x50u, 0u); w_u32(data + 0x4Cu, 0u); w_u32(data + 0x1C4u, 0u);
    w_u16(player + 0x2DAu, 0xFF9Cu);
    w_u16(player + 0x2E8u, 200u); w_u16(player + 0x2ECu, 100u);
    camera = r_u32(0x8009D638u);
    w_u16(player + 0x3C8u, 128u);
    if (camera) {
        camera_data = r_u32(camera + 0x388u);
        w_u32(player + 0x228u, 0u);
        w_u32(data + 0x178u, 0u); w_u32(data + 0x17Cu, 0u); w_u32(data + 0x180u, 0u);
        level_sub_8007BADC(player, data, camera_data);
    }
}

void level_sub_8007BADC(uint32 player, uint32 state, uint32 camera_state)
{
    sint32 x, z, angle, minimum, sine, cosine, numerator, quotient;
    uint32 distance, camera_mode;
    FUNCTION_MARKER(0x8007BADCu, "LEVEL.BIN");
    x = r_s16(camera_state + 0x26u);
    z = r_s16(camera_state + 0x2Eu);
    angle = r_s16(state + 0x17Au);
    if (x < 0) x = -x;
    if (z < 0) z = -z;
    minimum = x < z ? x : z;
    distance = (uint32)(x + z - (minimum >> 1));
    sine = rsin(angle);
    cosine = rcos(angle);
    numerator = (sint32)(0u - distance * (uint32)sine);
    if (!cosine || (cosine == -1 && numerator == (sint32)0x80000000u)) {
        /* native failure retains the original division fault boundary */
        abort();
    }
    quotient = numerator / cosine;
    distance = (uint32)quotient + r_u32(camera_state + 0x98u);
    camera_mode = r_u32(0x8009E830u);
    w_u32(camera_state + 0x28u, distance << 16);
    if (!camera_mode) {
        if (r_s16(player + 0x22Au) < -300) {
            if ((sint32)r_u32(0x800AA164u) < 2) w_u32(0x800AA164u, 2u);
        } else if ((sint32)r_u32(0x800AA164u) > 1) w_u32(0x800AA164u, 1u);
    }
}

uint32 level_sub_80076240(uint32 controller, uint32 mapping, uint32 config)

{
  uint32 last_negative_button;
  uint32 last_positive_button;
  uint32 last_modifier;
  uint32 last_mode;
  
  FUNCTION_MARKER(0x80076240u, "LEVEL.BIN");
  do {
    if (mapping == 3) {
      level_sub_800756D8(controller,0,2,0);
      level_sub_800756D8(controller,1,0x40,0);
      level_sub_800756D8(controller,2,0x20,0);
      level_sub_800756D8(controller,3,4,0);
      level_sub_800756D8(controller,4,8,0);
      level_sub_800756D8(controller,5,8,0);
      level_sub_800756D8(controller,6,0x800,0);
      level_sub_800756D8(controller,7,0x400,0);
      level_sub_800756D8(controller,8,1,0);
      level_sub_80075C6C(controller,0,3,0,0,r_u32(0x8009E3A8u),0);
      level_sub_80075C6C(controller,1,2,0,0,r_u32(0x8009E3A8u),0);
      level_sub_80075C6C(controller,2,1,0,0,0x3c0000,config);
      level_sub_80075C6C(controller,3,0,0,0,0x3c0000,0);
      level_sub_80075810(controller,0,0x1000,0x4000,0x10,0,r_u32(0x8009E3A8u),0,1);
      level_sub_80075810(controller,1,0x8000,0x2000,0x10,0,r_u32(0x8009E3A8u),0,1);
      level_sub_80075810(controller,2,0x1000,0x4000,0x10,1,0x3c0000,config,1);
      last_negative_button = 0x8000;
      last_positive_button = 0x2000;
      last_modifier = 0x10;
      last_mode = 1;
LAB_80076fdc:
      level_sub_80075810(controller,3,last_negative_button,last_positive_button,last_modifier,last_mode,0x3c0000,0,1);
      level_sub_800759A4(controller,0,0x200000);
      level_sub_800759A4(controller,1,0x200000);
      level_sub_800759A4(controller,2,0x20000);
      level_sub_800759A4(controller,3,0x20000);
      level_sub_80076094(controller,1);
      w_u32(0x8009E398u + controller * 4u, 1u);
      return 0;
    }
    if (mapping < 4) {
      if (mapping == 1) {
        level_sub_800756D8(controller,0,0x40,0);
        level_sub_800756D8(controller,1,0x10,0);
        level_sub_800756D8(controller,2,0x20,0);
        level_sub_800756D8(controller,3,1,0);
        level_sub_800756D8(controller,4,0x80,0);
        level_sub_800756D8(controller,5,0x80,0);
        level_sub_800756D8(controller,6,0x800,0);
        level_sub_800756D8(controller,7,0x200,0);
        level_sub_800756D8(controller,8,2,0);
        level_sub_80075C6C(controller,0,3,0,0,r_u32(0x8009E3A8u),0);
        level_sub_80075C6C(controller,1,0,0,0,r_u32(0x8009E3A8u),0);
        level_sub_80075C6C(controller,2,1,0,0,0x3c0000,config);
        level_sub_80075C6C(controller,3,2,0,0,0x3c0000,0);
        level_sub_80075810(controller,0,0x1000,0x4000,0x10,0,r_u32(0x8009E3A8u),0,1);
        level_sub_80075810(controller,1,4,8,0,0,r_u32(0x8009E3A8u),0,1);
        level_sub_80075810(controller,2,0x1000,0x4000,0x10,1,0x3c0000,config,1);
        level_sub_80075810(controller,3,0x8000,0x2000,0,0,0x3c0000,0,1);
        level_sub_800759A4(controller,0,0x200000);
        level_sub_800759A4(controller,1,0x200000);
        level_sub_800759A4(controller,2,0x20000);
        level_sub_800759A4(controller,3,0x20000);
        level_sub_80076094(controller,1);
        w_u32(0x8009E398u + controller * 4u, 1u);
        return 0;
      }
      if (1 < mapping) {
        level_sub_800756D8(controller,0,2,0);
        level_sub_800756D8(controller,1,4,0);
        level_sub_800756D8(controller,2,0x40,0);
        level_sub_800756D8(controller,3,0x400,0);
        level_sub_800756D8(controller,4,8,0);
        level_sub_800756D8(controller,5,8,0);
        level_sub_800756D8(controller,6,0x800,0);
        level_sub_800756D8(controller,7,0x80,0);
        level_sub_800756D8(controller,8,1,0);
        level_sub_80075C6C(controller,0,3,0,0,r_u32(0x8009E3A8u),0);
        level_sub_80075C6C(controller,1,0,0,0,r_u32(0x8009E3A8u),0);
        level_sub_80075C6C(controller,2,1,0,0,0x3c0000,config);
        level_sub_80075C6C(controller,3,2,0,0,0x3c0000,0);
        level_sub_80075810(controller,0,0x1000,0x4000,0x20,0,r_u32(0x8009E3A8u),0,1);
        level_sub_80075810(controller,1,0x8000,0x2000,0x20,1,r_u32(0x8009E3A8u),0,1);
        level_sub_80075810(controller,2,0x1000,0x4000,0x20,1,0x3c0000,config,1);
        level_sub_80075810(controller,3,0x8000,0x2000,0x20,0,0x3c0000,0,1);
        level_sub_800759A4(controller,0,0x200000);
        level_sub_800759A4(controller,1,0x200000);
        level_sub_800759A4(controller,2,0x20000);
        level_sub_800759A4(controller,3,0x20000);
        level_sub_80076094(controller,1);
        w_u32(0x8009E398u + controller * 4u, 1u);
        return 0;
      }
      level_sub_800756D8(controller,0,2,0);
      level_sub_800756D8(controller,1,4,0);
      level_sub_800756D8(controller,2,0x40,0);
      level_sub_800756D8(controller,3,1,0);
      level_sub_800756D8(controller,4,8,0);
      level_sub_800756D8(controller,5,8,0);
      level_sub_800756D8(controller,6,0x800,0);
      level_sub_800756D8(controller,7,0x400,0);
      level_sub_800756D8(controller,8,0x200,0);
      level_sub_80075C6C(controller,0,3,0,0,r_u32(0x8009E3A8u),0);
      level_sub_80075C6C(controller,1,2,0,0,r_u32(0x8009E3A8u),0);
      level_sub_80075C6C(controller,2,1,0,0,0x3c0000,config);
      level_sub_80075C6C(controller,3,0,0,0,0x3c0000,0);
      level_sub_80075810(controller,0,0x1000,0x4000,0x10,0,r_u32(0x8009E3A8u),0,1);
      level_sub_80075810(controller,1,0x8000,0x2000,0x10,0,r_u32(0x8009E3A8u),0,1);
      level_sub_80075810(controller,2,0x1000,0x4000,0x10,1,0x3c0000,config,1);
      level_sub_80075810(controller,3,0x8000,0x2000,0x10,1,0x3c0000,0,1);
      level_sub_800759A4(controller,0,0x200000);
      level_sub_800759A4(controller,1,0x200000);
      level_sub_800759A4(controller,2,0x20000);
      level_sub_800759A4(controller,3,0x20000);
      level_sub_80076094(controller,1);
LAB_80076760:
      w_u32(0x8009E398u + controller * 4u, 0u);
      return 0;
    }
    if (mapping == 5) {
      level_sub_800756D8(controller,0,0x40,0);
      level_sub_800756D8(controller,1,0x10,0);
      level_sub_800756D8(controller,2,0x20,0);
      level_sub_800756D8(controller,3,1,2);
      level_sub_800756D8(controller,4,0x80,0);
      level_sub_800756D8(controller,5,0x80,0);
      level_sub_800756D8(controller,6,0x800,0);
      level_sub_800756D8(controller,7,3,0);
      level_sub_800756D8(controller,8,2,0);
      level_sub_80075C6C(controller,0,3,0,0,r_u32(0x8009E3A8u),0);
      level_sub_80075C6C(controller,1,2,0,0,r_u32(0x8009E3A8u),0);
      level_sub_80075C6C(controller,2,1,0,0,0x680000,config);
      level_sub_80075C6C(controller,3,0,0,0,0x280000,0);
      level_sub_80075810(controller,0,0x1000,0x4000,2,0,r_u32(0x8009E3A8u),0,1);
      level_sub_80075810(controller,1,4,8,0,1,r_u32(0x8009E3A8u),0,1);
      level_sub_80075810(controller,2,0x1000,0x4000,2,1,0x3c0000,config,1);
      level_sub_80075810(controller,3,0x8000,0x2000,0,1,0x3c0000,0,1);
      level_sub_800759A4(controller,0,0x200000);
      level_sub_800759A4(controller,1,0x200000);
      level_sub_800759A4(controller,2,0x20000);
      level_sub_800759A4(controller,3,0x20000);
      level_sub_80076094(controller,2);
      goto LAB_80076760;
    }
    if (mapping < 5) {
      level_sub_800756D8(controller,0,0x80,0);
      level_sub_800756D8(controller,1,0x20,0);
      level_sub_800756D8(controller,2,0x10,0);
      level_sub_800756D8(controller,3,1,0);
      level_sub_800756D8(controller,4,0x40,0);
      level_sub_800756D8(controller,5,0x40,0);
      level_sub_800756D8(controller,6,0x800,0);
      level_sub_800756D8(controller,7,0x400,0);
      level_sub_800756D8(controller,8,2,0);
      level_sub_80075C6C(controller,0,3,0,0,r_u32(0x8009E3A8u),0);
      level_sub_80075C6C(controller,1,2,0,0,r_u32(0x8009E3A8u),0);
      level_sub_80075C6C(controller,2,1,0,0,0x3c0000,config);
      level_sub_80075C6C(controller,3,0,0,0,0x3c0000,0);
      level_sub_80075810(controller,0,0x1000,0x4000,0x40,0,r_u32(0x8009E3A8u),0,1);
      level_sub_80075810(controller,1,0x8000,0x2000,0,0,r_u32(0x8009E3A8u),0,1);
      level_sub_80075810(controller,2,0x1000,0x4000,0x40,1,0x3c0000,config,1);
      last_negative_button = 4;
      last_positive_button = 8;
      last_modifier = 0;
      last_mode = 0;
      goto LAB_80076fdc;
    }
    if (mapping != 0xffffffff) {
      return 0;
    }
    mapping = 3;
    if (r_u8(0x80093B78u + controller) == 0u) {
      mapping = 2;
      config = 0;
    }
    else {
      config = 0;
    }
  } while (1);
}



void level_sub_800756D8(uint32 controller, uint32 slot, uint32 buttons, uint32 mode)
{
    uint32 offset = (controller * 9u + slot) * 4u;
    FUNCTION_MARKER(0x800756D8u, "LEVEL.BIN");
    w_u32(0x800B7790u + offset, buttons);
    w_u32(0x800B77E0u + offset, mode);
}

void level_sub_800759A4(uint32 controller, uint32 slot, uint32 scale)
{
    uint32 axis = 0x800B75F0u + controller * 0xD0u + slot * 0x34u;
    FUNCTION_MARKER(0x800759A4u, "LEVEL.BIN");
    w_u32(axis + 0x24u, 0u);
    w_u32(axis + 0x28u, scale);
    w_u32(axis + 0x2Cu, 0u);
}

void level_sub_80076094(uint32 controller, uint32 mode)
{
    FUNCTION_MARKER(0x80076094u, "LEVEL.BIN");
    w_u32(0x8009E3A0u + controller * 4u, mode);
}

void level_sub_80076118(uint32 controller)
{
    uint32 slot = 0u;
    FUNCTION_MARKER(0x80076118u, "LEVEL.BIN");
    do {
        level_sub_800760C8(controller, slot);
        slot += 1u;
    } while (slot < 4u);
}

void level_sub_800760C8(uint32 controller, uint32 slot)
{
    uint32 axis = 0x800B7470u + controller * 32u + slot * 8u;
    FUNCTION_MARKER(0x800760C8u, "LEVEL.BIN");
    w_u8(axis + 1u, 0xFFu);
    w_u8(axis, 0u);
    w_u8(axis + 2u, 0x5Bu);
    w_u8(axis + 3u, 0x5Bu);
    w_u8(axis + 4u, 0x5Bu);
    level_sub_80076160(controller, slot);
}

void level_sub_80076160(uint32 controller, uint32 slot)
{
    uint32 index = 0u;
    uint32 axis = 0x800B7470u + controller * 32u + slot * 8u;
    uint32 record = 0x800B74B0u + controller * 0xA0u;
    FUNCTION_MARKER(0x80076160u, "LEVEL.BIN");
    do {
        if (r_u32(record) == slot) {
            uint32 value = r_u8(axis);
            uint32 scale = r_u32(record + 0x20u);
            w_u8(record + 0xCu, value);
            w_u8(record + 0xDu, r_u8(axis + 1u));
            w_u8(record + 0xEu, r_u8(axis + 2u));
            w_u8(record + 0xFu, r_u8(axis + 3u));
            w_u8(record + 0x10u, r_u8(axis + 4u));
            level_sub_80075D1C(controller, index, scale, 1u);
        }
        index += 1u;
        record += 0x28u;
    } while (index < 4u);
}

uint32 level_sub_8007BA20(uint32 player, uint32 state)
{
    FUNCTION_MARKER(0x8007BA20u, "LEVEL.BIN");
    if (!(r_u32(state) & 0x20u)) {
        switch (r_u8(state + 0x55u)) {
        case 0: case 4: case 5: case 8: case 9: case 12: return 7u;
        case 1: case 6: case 11: return 8u;
        case 2: case 3: case 7: case 10: return 9u;
        }
    } else {
        switch (r_u8(state + 0x55u)) {
        case 0: case 4: case 8: case 9: case 12: return 0u;
        case 1: case 6: case 11: return 1u;
        case 2: return 5u;
        case 3: case 7: case 10: return 6u;
        case 5: return 2u;
        }
    }
    return 7u;
}

void level_sub_80046874(uint32 player)
{
    uint32 data, mask;
    FUNCTION_MARKER(0x80046874, "LEVEL.BIN");
    data = r_u32(player + 0x388);
    w_u8(data + 0xBF, 0x2C); w_u8(data + 0xE7, 0x2C);
    w_u8(data + 0xBB, 9); w_u8(data + 0xE3, 9);
    w_u8(data + 0xBC, 0x80); w_u8(data + 0xBD, 0x80);
    w_u8(data + 0xBE, 0x80); w_u8(data + 0xE4, 0x80);
    w_u8(data + 0xE5, 0x80); w_u8(data + 0xE6, 0x80);
    w_u16(data + 0xC0, 0x19F); w_u16(data + 0xC2, 0xF);
    w_u16(data + 0xC8, 0x1BF); w_u16(data + 0xCA, 0xF);
    w_u16(data + 0xD0, 0x19F); w_u16(data + 0xD2, 0x23);
    w_u16(data + 0xD8, 0x1BF); w_u16(data + 0xDA, 0x23);
    w_u16(data + 0xE8, 0x19F); w_u16(data + 0xEA, 0xF);
    w_u16(data + 0xF0, 0x1BF); w_u16(data + 0xF2, 0xF);
    w_u16(data + 0xF8, 0x19F); w_u16(data + 0xFA, 0x23);
    w_u16(data + 0x100, 0x1BF); w_u16(data + 0x102, 0x23);
    w_u16(data + 0xF6, 0xF); w_u16(data + 0xCE, 0xF);
    w_u8(data + 0x10A, 0); w_u8(data + 0x10F, 0);
    sub_800467EC(player);
    mask = 1u << (r_u8(data + 0x152) & 31);
    sub_8005F28C(data + 0x10C, 0x1C5, 0x12, 100, 100, 100, 0, 0xFFFFFFFF, 0xFF, mask, 0);
    mask = 1u << (r_u8(data + 0x152) & 31);
    sub_8005F28C(data + 0x108, 0x17C, 0x12, 100, 100, 100, 0, 0xFFFFFFFF, 0xFF, mask, 0);
    level_sub_80046574(player);
}



void level_sub_80046700(uint32 destination, sint32 value, uint32 offset, uint32 kind)
{
    FUNCTION_MARKER(0x80046700u, "LEVEL.BIN");
    if (kind == 3u) {
        if (value < 100) {
            w_u8(destination + offset, 0x20u);
        } else {
            w_u8(destination + offset, (uint32)(value / 100) + 0x30u);
            value %= 100;
        }
        offset += 1u;
    }
    if (value < 10) {
        uint32 previous = r_u8(destination + offset - 1u);
        if (previous == 0x20u || kind == 2u)
            w_u8(destination + offset, 0x20u);
        else
            w_u8(destination + offset, 0x30u);
    } else {
        w_u8(destination + offset, (uint32)(value / 10) + 0x30u);
        value %= 10;
    }
    w_u8(destination + offset + 1u, (uint32)value + 0x30u);
}

void level_stop_music(void)
{
    FUNCTION_MARKER(0x8008AB48, "LEVEL.BIN");
    require_active_level(1);
    sound_set_transfer_callback(NULL);
    sound_set_irq_callback(NULL);
    file_set_read_callback(FILE_MODULE_LEVEL, NULL);
    level_files.streams[1].active = 0;
    level_files.streams[0].active = 0;
    sub_8001DD80(0);
    SpuSetKey(0, 1);
    level_wait_for_read();
    sub_8001AD98();
    VSync(0);
    VSync(0);
    require_active_level(1);
    sound_set_transfer_callback(NULL);
    sound_set_irq_callback(NULL);
    level_audio.transfer_pending = 0;
    compartments.reading = 0xFFFFFFFF;
    level_audio.cursor = 0;
}

void level_wait_for_read(void)
{
    sint32 status;
    FUNCTION_MARKER(0x80049A9Cu, "LEVEL.BIN");
    do {
        status = file_poll_read();
    } while (status > 0);
}
