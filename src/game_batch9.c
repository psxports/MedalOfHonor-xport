#include <string.h>
#include "batch.h"
#include "game_draft_signatures.h"
#include "game_level2p_signatures.h"
#include "xport_trace.h"
#include "psx.h"

static void rtpt_vertices(uint32 vertices, uint32 packed)
{
    uint32 first = vertices + ((packed & 0x3FF) << 3);
    uint32 second = vertices + ((packed >> 7) & 0x1FF8);
    uint32 third = vertices + ((packed >> 17) & 0x1FF8);
    xport_gte_write_data(0, r_u32(first));
    xport_gte_write_data(1, r_u32(first + 4));
    xport_gte_write_data(2, r_u32(second));
    xport_gte_write_data(3, r_u32(second + 4));
    xport_gte_write_data(4, r_u32(third));
    xport_gte_write_data(5, r_u32(third + 4));
}

static void rtpt_scale_colors(uint32 packet, uint32 factor, uint32 model)
{
    uint32 products[9], blend;
    products[0] = (uint32)r_u8(packet + 4) * factor;
    products[1] = (uint32)r_u8(packet + 5) * factor;
    products[2] = (uint32)r_u8(packet + 6) * factor;
    products[3] = (uint32)r_u8(packet + 16) * factor;
    products[4] = (uint32)r_u8(packet + 17) * factor;
    products[5] = (uint32)r_u8(packet + 18) * factor;
    products[6] = (uint32)r_u8(packet + 28) * factor;
    products[7] = (uint32)r_u8(packet + 29) * factor;
    w_u8(packet + 4, (uint8)(products[0] >> 7));
    w_u8(packet + 5, (uint8)(products[1] >> 7));
    products[8] = (uint32)r_u8(packet + 30) * factor;
    w_u8(packet + 16, (uint8)(products[3] >> 7));
    w_u8(packet + 17, (uint8)(products[4] >> 7));
    w_u8(packet + 18, (uint8)(products[5] >> 7));
    w_u8(packet + 28, (uint8)(products[6] >> 7));
    w_u8(packet + 6, (uint8)(products[2] >> 7));
    w_u8(packet + 29, (uint8)(products[7] >> 7));
    blend = r_u16(packet + 26);
    w_u8(packet + 30, (uint8)(products[8] >> 7));
    w_u16(packet + 26, (uint16)((blend & 0xFF9F) | ((r_u16(model + 0x68) & 3) << 5)));
}

static void rtpt_link(uint32 packet)
{
    uint32 bucket, ordering, packet_word, table_word;
    bucket = r_u32(0x1F800198);
    ordering = r_u32(0x1F8001D0);
    ordering += bucket * 4;
    packet_word = r_u32(packet);
    table_word = r_u32(ordering);
    w_u32(packet, (packet_word & 0xFF000000) | (table_word & 0xFFFFFF));
    bucket = r_u32(0x1F800198);
    ordering = r_u32(0x1F8001D0);
    ordering += bucket * 4;
    table_word = r_u32(ordering);
    w_u32(ordering, (table_word & 0xFF000000) | (packet & 0xFFFFFF));
}

uint32 sub_8007F31C(uint32 model, uint32 ordering, uint32 index, uint32 pass, sint32 *depth)
{
    uint32 vertices, colors, linked, handle, factor, code, packet, limit, scene, list, cursor, current;
    uint32 flags, xy1, xy2, xy3, packed, color1, color2, color3, slot, value, mask, color_index, iteration;
    uint32 count, emitted = 0;
    sint32 fog, minimum, projected, shift, bucket;
    FUNCTION_MARKER(0x8007F31C, "LEVEL2P.BIN");
    scene = r_u32(0x80098FB0);
    vertices = r_u32(model + 0x2C);
    fog = r_s16(scene + 0xCC);
    linked = r_u32(model + 0x58);
    colors = r_u32(model + 0x48);
    if (!linked)
    {
        handle = r_u32(model + 0x54);
        linked = handle ? r_u32(0x80099460 + ((handle & 0xFFFF) << 2)) : 0;
        linked = r_u32(linked + 0x100);
    }
    minimum = (sint16)r_u16(linked + 0xA8);
    code = r_u32(model + 0x68) ? 0x36 : 0x34;
    factor = r_u32(model + 0x6C);
    packet = sub_8005365C(index, &limit);
    limit -= 40;
    value = r_u32(0x80098FB0);
    flags = r_u32(value + 0xD8);
    w_u32(0x1F8001B0, value + 0xDC);
    w_u32(0x1F8001C0, 0);
    w_u32(0x1F8001C8, 0xFFFFFF);
    w_u32(0x1F8001D0, ordering);
    w_u32(0x1F8001AC, flags != 0);
    list = r_u32(model + (pass ? 0x28 : 0x20));
    count = r_u32(list);
    cursor = list + 4;
    rtpt_vertices(vertices, r_u32(cursor + 12));
    for (;;)
    {
        if ((sint32)count < 1 || packet >= limit) break;
        xport_gte_execute(0x280030);
        w_u8(packet + 3, 9);
        current = cursor;
        value = r_u32(current);
        packed = r_u32(current + 4);
        flags = r_u32(current + 8);
        cursor += 16;
        count--;
        w_u32(packet + 12, value);
        w_u32(packet + 24, packed);
        w_u32(packet + 36, flags);
        w_u32(0x1F800190, xport_gte_read_flag());
        xport_gte_execute(0x1400006);
        if ((sint32)count > 0) rtpt_vertices(vertices, r_u32(cursor + 12));
        if ((r_u32(0x1F800190) & 0x80020000) == 0x80000000) continue;
        if ((sint32)xport_gte_read_data(24) <= 0) continue;
        value = r_u16(linked + 0xAA) & 0x7FFF;
        xy1 = xport_gte_read_data(12);
        xy2 = xport_gte_read_data(13);
        xy3 = xport_gte_read_data(14);
        xport_gte_execute(0x158002D);
        projected = (sint32)(xport_gte_read_data(7) << 2);
        if (projected < minimum) projected = minimum;
        shift = (sint32)(value - (uint32)minimum) >> 9;
        bucket = (sint32)((uint32)projected - (uint32)minimum) >> ((uint32)shift & 31);
        flags = r_u32(0x1F8001C0);
        w_u32(0x1F800198, (uint32)bucket);
        if (!flags)
        {
            packed = r_u32(current + 12);
            color1 = r_u32(colors + ((packed & 0x3FF) << 2));
            color2 = r_u32(colors + ((packed >> 8) & 0xFFC));
            color3 = r_u32(colors + ((packed >> 18) & 0xFFC));
            w_u32(0x1F8001B4, color1);
            w_u32(0x1F8001B8, color2);
            w_u32(0x1F8001BC, color3);
        }
        else
        {
            value = r_u32(0x1F8001C8);
            w_u32(0x1F8001B4, value);
            w_u32(0x1F8001B8, value);
            w_u32(0x1F8001BC, value);
        }
        bucket = (sint32)(r_u32(0x1F800198) - 15);
        w_u32(0x1F800198, (uint32)bucket);
        if (bucket <= 0) w_u32(0x1F800198, 1);
        if (r_s32(0x1F800198) >= 512) w_u32(0x1F800198, 511);
        if (!pass && r_u32(0x1F8001AC))
        {
            mask = r_u32(0x1F8001C8);
            for (iteration = 0; iteration < 3; iteration++)
            {
                slot = 0x1F8001B4 + iteration * 4;
                value = r_u32(slot);
                color_index = value & mask;
                if (color_index < 40)
                {
                    packed = r_u32(r_u32(0x1F8001B0) + color_index * 20 + 12);
                    w_u32(slot, (value & 0xFF000000) | (packed & mask));
                }
            }
            if (!fog)
            {
                w_u32(packet + 4, r_u32(0x1F8001B4));
                w_u32(packet + 16, r_u32(0x1F8001B8));
                value = r_u32(0x1F8001BC);
                w_u8(packet + 7, (uint8)code);
                w_u32(packet + 28, value);
            }
        }
        /* without fog or remapping the packet retains its previous colors and code */
        if (fog)
        {
            xport_gte_write_data(20, r_u32(0x1F8001B4));
            xport_gte_write_data(21, r_u32(0x1F8001B8));
            value = r_u32(0x1F8001BC);
            xport_gte_write_data(22, value);
            xport_gte_write_data(6, r_u32(0x1F8001BC));
            xport_gte_execute(0xF8002A);
            w_u32(packet + 4, xport_gte_read_data(20));
            w_u32(packet + 16, xport_gte_read_data(21));
            w_u32(packet + 28, xport_gte_read_data(22));
            w_u8(packet + 7, (uint8)code);
            if (factor != 128) rtpt_scale_colors(packet, factor, model);
            emitted++;
            rtpt_link(packet);
        }
        else
        {
            rtpt_link(packet);
            if (factor != 128) rtpt_scale_colors(packet, factor, model);
            emitted++;
        }
        packet += 40;
        w_u32(packet - 32, xy1);
        w_u32(packet - 20, xy2);
        w_u32(packet - 8, xy3);
    }
    if (depth) *depth = minimum;
    sub_8005367C(packet);
    return (sint32)emitted > 0;
}

static void render_save_controls(void)
{
    PsxGteSnapshot snapshot;
    uint32 stack = r_u32(0x80099100), index, element, value;
    psx_gte_snapshot(&snapshot);
    for (index = 0; index < 8; index++)
    {
        element = index * 2;
        if (index < 4) value = (uint32)(uint16)snapshot.rotation.m[element / 3][element % 3]
            | ((uint32)(uint16)snapshot.rotation.m[(element + 1) / 3][(element + 1) % 3] << 16);
        else if (index == 4) value = (uint32)(sint32)snapshot.rotation.m[2][2];
        else value = (uint32)snapshot.translation[index - 5];
        w_u32(0x80099104 + stack + index * 4, value);
    }
    w_u32(0x80099100, stack + 32);
}

static void render_restore_controls(void)
{
    uint32 stack = r_u32(0x80099100) - 32, index, first, second;
    second = r_u32(0x80099108 + stack);
    w_u32(0x80099100, stack);
    first = r_u32(0x80099104 + stack);
    xport_gte_write_control(0, first);
    xport_gte_write_control(1, second);
    for (index = 2; index < 8; index += 2)
    {
        second = r_u32(0x80099104 + stack + (index + 1) * 4);
        first = r_u32(0x80099104 + stack + index * 4);
        xport_gte_write_control(index, first);
        xport_gte_write_control(index + 1, second);
    }
}



static uint32 render_depth_level(uint32 data)
{
    sint32 maximum = r_s16(data + 0x3E), value = r_s16(data + 0x40);
    if (maximum < value) maximum = value;
    value = r_s16(data + 0x3C);
    if (maximum <= value) maximum = value;
    maximum -= 2;
    return maximum < 0 ? 0 : (uint32)maximum;
}

uint32 sub_8007DAC0(uint32 model, sint32 *minimum_output, uint32 temporary)
{
    uint32 handle, owner, parent, data, rotated = 0, stack, address, index;
    uint32 first, second, depth;
    uint16 size_x, size_y, size_z, selected;
    sint32 bound_y, bound_z, level;
    FUNCTION_MARKER(0x8007DAC0, "LEVEL2P.BIN");
    if (temporary) {
        *minimum_output = 0;
        return 0;
    }
    handle = r_u32(model + 0x54);
    owner = handle ? r_u32(0x80099460 + ((handle & 0xFFFF) << 2)) : 0;
    if (owner) {
        parent = r_u32(model + 0x58);
        if (!parent) {
            handle = r_u32(model + 0x54);
            owner = handle ? r_u32(0x80099460 + ((handle & 0xFFFF) << 2)) : 0;
            parent = r_u32(owner + 0x100);
        }
        if (r_u32(parent + 0x74)) {
            data = r_u32(model + 8);
            w_u32(0x8009ABF0, parent);
        } else {
            data = r_u32(parent + 8);
            rotated = 1;
        }
    } else data = r_u32(model + 8);
    bound_y = r_s16(data + 0x3E);
    bound_z = r_s16(data + 0x40);
    size_z = r_u16(data + 0x40);
    size_x = r_u16(data + 0x3C);
    size_y = r_u16(data + 0x3E);
    selected = bound_y < bound_z ? size_z : size_y;
    if ((sint16)size_x >= (sint16)selected) selected = size_x;
    level = (sint16)selected - 2;
    if (level < 0) level = 0;
    if (rotated) {
        stack = r_u32(0x80099100);
        address = 0x80099104 + stack;
        for (index = 0; index < 8; index += 2) {
            first = xport_gte_read_control(index);
            second = xport_gte_read_control(index + 1);
            w_u32(address + index * 4, first);
            w_u32(address + (index + 1) * 4, second);
        }
        handle = r_u32(model + 0x54);
        w_u32(0x80099100, stack + 32);
        owner = handle ? r_u32(0x80099460 + ((handle & 0xFFFF) << 2)) : 0;
        sub_8008BA7C(owner);
    }
    xport_gte_write_data(0, 0);
    xport_gte_write_data(1, 0);
    xport_gte_execute(0x180001);
    depth = xport_gte_read_data(19);
    if (rotated) {
        stack = r_u32(0x80099100) - 32;
        address = 0x80099104 + stack;
        second = r_u32(address + 4);
        w_u32(0x80099100, stack);
        first = r_u32(address);
        xport_gte_write_control(0, first);
        xport_gte_write_control(1, second);
        for (index = 2; index < 8; index += 2) {
            second = r_u32(address + (index + 1) * 4);
            first = r_u32(address + index * 4);
            xport_gte_write_control(index, first);
            xport_gte_write_control(index + 1, second);
        }
    }
    depth -= 1u << (((uint32)level + 9) & 31);
    *minimum_output = (sint32)depth;
    if ((sint32)depth < 0) *minimum_output = 0;
    return (uint32)level;
}

uint32 sub_8007DE4C(uint32 model, uint32 ordering, uint32 index, uint32 pass, sint32 *depth, uint32 temporary)
{
    uint32 vertices, colors, code, value, limit, packet, shift, scene, first_color;
    uint32 list, cursor, handle, related, count, packed, flags, linked, projected, bucket, slot, mask, color_index, iteration, tag;
    uint32 emitted = 0;
    sint32 fog, minimum;
    FUNCTION_MARKER(0x8007DE4C, "LEVEL2P.BIN");
    scene = r_u32(0x80098FB0);
    vertices = r_u32(model + 0x2C);
    fog = r_s16(scene + 0xCC);
    value = r_u32(model + 0x68);
    colors = r_u32(model + 0x48);
    code = value ? 0x36 : 0x34;
    xport_gte_write_data(6, code << 24);
    value = r_u32(0x80098FB0);
    flags = r_u32(value + 0xD8);
    w_u32(0x1F8001B0, value + 0xDC);
    w_u32(0x1F8001C0, 0);
    w_u32(0x1F8001C4, 0);
    w_u32(0x1F8001C8, 0xFFFFFF);
    w_u32(0x1F8001AC, flags != 0);
    packet = sub_8005365C(index, &limit);
    limit -= 40;
    value = sub_8007DAC0(model, &minimum, temporary);
    shift = temporary ? 4 : value + 1;
    w_u32(0x1F8001A8, 0xFFFF);
    w_u32(0x1F8001D0, ordering);
    list = r_u32(model + (pass ? 0x28 : 0x20));
    count = r_u32(list);
    cursor = list + 4;
    rtpt_vertices(vertices, r_u32(cursor + 12));
    handle = r_u32(model + 0x54);
    related = handle ? r_u32(0x80099460 + ((handle & 0xFFFF) << 2)) : 0;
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
        rtpt_vertices(vertices, r_u32(cursor + 28));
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
                value = handle ? r_u32(0x80099460 + ((handle & 0xFFFF) << 2)) : 0;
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
    sub_8005367C(packet);
    return (sint32)emitted > 0;
}


static void segment_copy8(uint32 destination, uint32 source)
{
    uint32 words[2], word, address, shift, upper, lower;
    for (word = 0; word < 2; ++word) {
        address = source + word * 4;
        upper = r_u32((address + 3) & 0xFFFFFFFC);
        lower = r_u32(address & 0xFFFFFFFC);
        shift = (address & 3) * 8;
        words[word] = shift ? (upper << (32 - shift)) | (lower >> shift) : lower;
    }
    for (word = 0; word < 2; ++word) {
        address = destination + word * 4 + 3;
        shift = (3 - (address & 3)) * 8;
        address &= 0xFFFFFFFC;
        if (shift) w_u32(address, (r_u32(address) & (0xFFFFFFFF << (32 - shift))) | (words[word] >> shift));
        else w_u32(address, words[word]);
        address = destination + word * 4;
        shift = (address & 3) * 8;
        address &= 0xFFFFFFFC;
        if (shift) w_u32(address, (r_u32(address) & (0xFFFFFFFF >> (32 - shift))) | (words[word] << shift));
        else w_u32(address, words[word]);
    }
}

static sint32 segment_edge(uint32 context, uint32 vertex_offset, uint32 next_offset)
{
    uint32 vertex, next, point[3], origin[3], endpoint[3], cross[3], axis, normal;
    uint32 first, second;
    vertex = r_u32(context + vertex_offset);
    if (vertex_offset == 100) {
        origin[0] = r_u16(vertex);
        point[0] = r_u16(context + 16);
        point[1] = r_u16(context + 18);
    } else {
        point[0] = r_u16(context + 16);
        point[1] = r_u16(context + 18);
        origin[0] = r_u16(vertex);
    }
    point[2] = r_u16(context + 20);
    origin[1] = r_u16(vertex + 2);
    origin[2] = r_u16(vertex + 4);
    w_u16(context + 32, (uint16)(point[0] - origin[0]));
    w_u16(context + 36, (uint16)(point[2] - origin[2]));
    w_u16(context + 34, (uint16)(point[1] - origin[1]));
    vertex = r_u32(context + vertex_offset);
    next = r_u32(context + next_offset);
    origin[0] = r_u16(vertex);
    endpoint[0] = r_u16(next);
    endpoint[1] = r_u16(next + 2);
    endpoint[2] = r_u16(next + 4);
    origin[1] = r_u16(vertex + 2);
    origin[2] = r_u16(vertex + 4);
    w_u16(context + 40, (uint16)(endpoint[0] - origin[0]));
    w_u16(context + 44, (uint16)(endpoint[2] - origin[2]));
    w_u16(context + 42, (uint16)(endpoint[1] - origin[1]));
    first = (uint32)r_s16(context + 32);
    second = (uint32)r_s16(context + 34);
    xport_gte_write_control(0, first);
    first = (uint32)r_s16(context + 36);
    xport_gte_write_control(2, second);
    xport_gte_write_control(4, first);
    for (axis = 0; axis < 3; ++axis) endpoint[axis] = (uint32)r_s16(context + 40 + axis * 2);
    for (axis = 0; axis < 3; ++axis) xport_gte_write_data(9 + axis, endpoint[axis]);
    xport_gte_execute(0x178000C);
    for (axis = 0; axis < 3; ++axis) cross[axis] = xport_gte_read_data(9 + axis);
    for (axis = 0; axis < 3; ++axis) w_u16(context + 48 + axis * 2, (uint16)cross[axis]);
    normal = r_u32(context + 96);
    first = r_u32(normal); second = r_u32(normal + 4);
    xport_gte_write_control(0, first); xport_gte_write_control(1, second);
    for (axis = 0; axis < 3; ++axis) cross[axis] = r_u16(context + 48 + axis * 2);
    for (axis = 0; axis < 3; ++axis) xport_gte_write_data(9 + axis, cross[axis]);
    xport_gte_execute(0x41E012);
    return (sint32)xport_gte_read_data(25);
}

typedef struct RAY_RESULT
{
    uint32 normal[2], point[2], material[10], fraction;
} RAY_RESULT;

static void level2p_ray_capture_pair(uint32 words[2], uint32 source)
{
    uint32 word, address, shift, upper, lower;
    for (word = 0; word < 2; ++word) {
        address = source + word * 4;
        upper = r_u32((address + 3) & 0xFFFFFFFC);
        lower = r_u32(address & 0xFFFFFFFC);
        shift = (address & 3) * 8;
        words[word] = shift ? (upper << (32 - shift)) | (lower >> shift) : lower;
    }
}

static uint32 level2p_ray_leaf_native(uint32 context, RAY_RESULT *private_result)
{
    uint32 index = 0u, triangle, bounds, vertex, normal, axis, first, second, fraction, denominator, numerator;
    uint32 hit, material, list, output, values[3], vertex_index;
    sint32 start_y, end_y, minimum, maximum, value, plane_start, plane_end;
    start_y = (sint16)r_u16(context + 2u); end_y = (sint16)r_u16(context + 10u);
    if (start_y < end_y) { w_u32(context + 88u, (uint32)start_y); maximum = end_y; }
    else { maximum = (sint16)r_u16(context + 2u); w_u32(context + 88u, (uint32)end_y); }
    w_u32(context + 92u, (uint32)maximum);
    first = r_u16(context); second = r_u16(context + 8u);
    values[1] = r_u16(context + 10u); values[2] = r_u16(context + 12u);
    w_u16(context + 24u, (uint16)(second - first));
    first = r_u16(context + 4u); second = r_u16(context + 2u);
    w_u16(context + 28u, (uint16)(values[2] - first)); w_u16(context + 26u, (uint16)(values[1] - second));
    first = r_u32(context + 76u); w_u32(context + 84u, 0xFFFFFFFFu); w_u32(context + 80u, first);
    while ((sint32)index < (sint32)r_u32(context + 64u)) {
        list = r_u32(context + 60u);
        first = (uint32)r_s16(list + index * 2u);
        triangle = r_u32(context + 56u) + first * 10u;
        bounds = r_u32(0x800AAC38u);
        first = (uint32)r_s16(triangle + 6u);
        normal = r_u32(bounds + 32u) + first * 8u;
        w_u32(context + 96u, normal);
        vertex_index = (uint32)r_s16(triangle);
        vertex = r_u32(bounds + 28u) + vertex_index * 8u;
        w_u32(context + 100u, vertex);
        vertex_index = (uint32)r_s16(triangle + 2u);
        vertex = r_u32(bounds + 28u) + vertex_index * 8u;
        w_u32(context + 104u, vertex);
        vertex_index = (uint32)r_s16(triangle + 4u);
        vertex = r_u32(bounds + 28u) + vertex_index * 8u;
        first = r_u32(context + 100u);
        w_u32(context + 108u, vertex);
        second = r_u32(context + 104u);
        minimum = r_s16(first + 2u); maximum = r_s16(second + 2u);
        if (minimum > maximum) { value = minimum; minimum = maximum; maximum = value; }
        value = r_s16(vertex + 2u);
        if (value < minimum) minimum = value; else if (maximum < value) maximum = value;
        if (maximum < (sint32)r_u32(context + 88u) || (sint32)r_u32(context + 92u) < minimum) { ++index; continue; }
        normal = r_u32(context + 96u);
        first = r_u32(context); second = r_u32(context + 4u);
        xport_gte_write_control(0u, first); xport_gte_write_control(1u, second);
        first = r_u32(context + 8u); second = r_u32(context + 12u);
        xport_gte_write_control(3u, first); xport_gte_write_control(4u, second);
        for (axis = 0u; axis < 3u; ++axis) values[axis] = r_u16(normal + axis * 2u);
        for (axis = 0u; axis < 3u; ++axis) xport_gte_write_data(9u + axis, values[axis]);
        xport_gte_execute(0x41E012u);
        first = xport_gte_read_data(25u); second = xport_gte_read_data(27u);
        value = r_s16(triangle + 8u);
        plane_start = (sint32)((uint32)((sint32)first >> 15) + (uint32)value);
        value = r_s16(triangle + 8u);
        plane_end = (sint32)((uint32)((sint32)second >> 15) + (uint32)value);
        if (plane_start < 0 || (sint32)((uint32)plane_start ^ (uint32)plane_end) >= 0) { ++index; continue; }
        first = (uint32)plane_start; second = plane_end < 0 ? 0u - (uint32)plane_end : (uint32)plane_end;
        denominator = first + second; numerator = first << 12u;
        if (!denominator || (denominator == 0xFFFFFFFFu && numerator == 0x80000000u))
            draft_fail_fast("Ray triangle division trap", 0x8003DF20u);
        fraction = (uint32)((sint32)numerator / (sint32)denominator);
        if ((sint32)fraction >= (sint32)r_u32(context + 80u)) { ++index; continue; }
        xport_gte_write_data(8u, fraction);
        for (axis = 0u; axis < 3u; ++axis) values[axis] = r_u16(context + 24u + axis * 2u);
        for (axis = 0u; axis < 3u; ++axis) xport_gte_write_data(9u + axis, values[axis]);
        xport_gte_execute(0x198003D);
        for (axis = 0u; axis < 3u; ++axis) values[axis] = xport_gte_read_data(9u + axis);
        for (axis = 0u; axis < 3u; ++axis) w_u16(context + 16u + axis * 2u, (uint16)values[axis]);
        first = r_u16(context + 16u); second = r_u16(context);
        values[1] = r_u16(context + 18u); values[2] = r_u16(context + 2u);
        w_u16(context + 16u, (uint16)(first + second));
        first = r_u16(context + 20u);
        w_u16(context + 18u, (uint16)(values[1] + values[2]));
        second = r_u16(context + 4u);
        w_u16(context + 20u, (uint16)(first + second));
        if (segment_edge(context, 100u, 104u) < 0 || segment_edge(context, 104u, 108u) < 0 ||
            segment_edge(context, 108u, 100u) < 0) { ++index; continue; }
        if (private_result) {
            list = r_u32(context + 60);
            w_u32(context + 80, fraction);
            w_u32(context + 76, fraction);
            first = (uint32)r_s16(list + index * 2);
            w_u32(context + 84, first);
            level2p_ray_capture_pair(private_result->point, context + 16);
            private_result->material[0] = private_result->point[0];
            private_result->material[1] = private_result->point[1];
            normal = r_u32(context + 96);
            level2p_ray_capture_pair(private_result->normal, normal);
            private_result->material[2] = private_result->normal[0];
            private_result->material[3] = private_result->normal[1];
            first = r_u16(triangle + 8);
            private_result->normal[1] = (private_result->normal[1] & 0xFFFF) | (first << 16);
            for (axis = 0; axis < 3; ++axis) {
                vertex = r_u32(context + 100 + axis * 4);
                level2p_ray_capture_pair(private_result->material + 4 + axis * 2, vertex);
            }
        } else {
            list = r_u32(context + 60u); material = r_u32(context + 112u);
            w_u32(context + 80u, fraction); w_u32(context + 76u, fraction);
            first = (uint32)r_s16(list + index * 2u); hit = r_u32(context + 72u); w_u32(context + 84u, first);
            segment_copy8(hit, context + 16u); segment_copy8(material, hit);
            output = r_u32(context + 68u); normal = r_u32(context + 96u); material = r_u32(context + 112u);
            segment_copy8(output, normal); segment_copy8(material + 8u, output);
            output = r_u32(context + 68u); w_u16(output + 6u, r_u16(triangle + 8u));
            for (axis = 0u; axis < 3u; ++axis) {
                material = r_u32(context + 112u); vertex = r_u32(context + 100u + axis * 4u);
                segment_copy8(material + 16u + axis * 8u, vertex);
            }
        }
        ++index;
    }
    return r_u32(context + 84u);
}

uint32 level2p_sub_8003DF20(uint32 context)
{
    FUNCTION_MARKER(0x8003DF20, "LEVEL2P.BIN");
    return level2p_ray_leaf_native(context, NULL);
}


typedef struct SEGMENT_BRANCH
{
    sint16 child, minimum_x, maximum_x, minimum_z, maximum_z;
    uint32 start_x, end_x, start_z, end_z;
} SEGMENT_BRANCH;

static uint32 segment_split_fraction(uint32 split, uint32 start, uint32 end)
{
    uint32 denominator = end - start, numerator = (split - start) << 16u;
    if (!denominator) return 0u;
    if (denominator == 0xFFFFFFFFu && numerator == 0x80000000u)
        draft_fail_fast("Ray split division overflow", 0x8003E700u);
    return (uint32)((sint32)numerator / (sint32)denominator);
}

static uint32 level2p_ray_segment_core(XportMemoryRef start, XportMemoryRef end, uint32 normal, uint32 point,
    uint32 fraction_output, uint32 hit, uint32 flags, RAY_RESULT *private_result)
{
    SEGMENT_BRANCH branches[8], *branch;
    uint32 depth = 0u, bounds, root, node, first, second, sx, ex, sz, ez, split, fraction, interpolated;
    uint32 minimum_x, maximum_x, minimum_z, maximum_z, result, counter, child;
    uint32 vector, word, address, shift, upper, lower, vector_words[2];
    sint32 leaf;
    XportMemoryRef endpoint;
    for (vector = 0; vector < 2; ++vector) {
        endpoint = vector ? end : start;
        for (word = 0; word < 2; ++word) {
            if (endpoint.kind == XPORT_MEMORY_REF_GUEST) {
                address = endpoint.guest_address + word * 4;
                upper = r_u32((address + 3) & 0xFFFFFFFC);
                lower = r_u32(address & 0xFFFFFFFC);
                shift = (address & 3) * 8;
                vector_words[word] = shift ? (upper << (32 - shift)) | (lower >> shift) : lower;
            } else {
                memcpy(&vector_words[word], (uint8 *)endpoint.host_pointer + word * 4, sizeof(vector_words[word]));
            }
        }
        /* aligned SWL/SWR pairs each write the same word twice */
        address = 0x1F800000 + vector * 8;
        w_u32(address, vector_words[0]);
        w_u32(address, vector_words[0]);
        w_u32(address + 4, vector_words[1]);
        w_u32(address + 4, vector_words[1]);
    }
    ex = (uint32)r_s16(0x1F800008u);
    sx = (uint32)r_s16(0x1F800000u);
    sz = (uint32)r_s16(0x1F800004u);
    ez = (uint32)r_s16(0x1F80000Cu);
    bounds = r_u32(0x800AAC38u); first = r_u32(bounds + 0x24u);
    /* private native result addresses stay in the C ABI, never in guest scratchpad */
    if (!private_result) {
        w_u32(0x1F800044, normal); w_u32(0x1F800048, point);
        w_u32(0x1F800070, hit);
    }
    w_u32(0x1F800074, flags); w_u32(0x1F800038, first);
    minimum_x = (uint32)r_s16(bounds);
    maximum_x = (uint32)r_s16(bounds + 4u);
    minimum_z = (uint32)r_s16(bounds + 2u);
    maximum_z = (uint32)r_s16(bounds + 6u);
    root = r_u32(bounds + 0x14u); node = root; w_u32(0x1F80004Cu, 0x7FFFu);
    for (;;) {
        leaf = r_s16(node);
        if (leaf < 0) {
            child = (uint32)r_s16(node + 2u);
            bounds = r_u32(0x800AAC38u); counter = r_u32(0x8008D158u);
            first = r_u32(bounds + 0x18u) + child * 2u;
            w_u32(0x1F80003Cu, first);
            second = (uint32)r_s16(node);
            w_u32(0x8008D158u, counter - 1u - (uint32)leaf); w_u32(0x1F800040u, ~second);
            /* native C ABI omits the original temporary CPU stack switch */
            result = level2p_ray_leaf_native(0x1F800000u, private_result);
            if ((sint32)result >= 0 || !depth) {
                first = r_u32(0x1F80004C);
                if (private_result) private_result->fraction = first;
                else w_u32(fraction_output, first);
                return (sint32)result >= 0 ? result : 0xFFFFFFFFu;
            }
            branch = &branches[--depth]; minimum_x = (uint32)branch->minimum_x;
            maximum_x = (uint32)branch->maximum_x; minimum_z = (uint32)branch->minimum_z;
            maximum_z = (uint32)branch->maximum_z;
            sx = branch->start_x; ex = branch->end_x; sz = branch->start_z; ez = branch->end_z;
            node = root + (uint32)branch->child * 8u; continue;
        }
        if ((sint16)r_u16(node + 2u) >= 0) {
            split = minimum_x + r_u16(node + 4u);
            if ((sint32)sx < (sint32)split) {
                if ((sint32)split < (sint32)ex && depth < 8u) {
                    fraction = segment_split_fraction(split, sx, ex);
                    interpolated = sz + (uint32)((sint32)((ez - sz) * fraction) >> 16);
                    branch = &branches[depth++]; branch->minimum_x = (sint16)split;
                    branch->maximum_x = (sint16)maximum_x; branch->minimum_z = (sint16)minimum_z;
                    branch->maximum_z = (sint16)maximum_z; branch->child = (sint16)r_u16(node + 2u);
                    branch->start_x = split; branch->end_x = ex; branch->start_z = interpolated; branch->end_z = ez;
                    ex = split; ez = interpolated;
                }
                maximum_x = split - 1u; child = (uint32)r_s16(node);
            } else {
                if ((sint32)ex < (sint32)split && depth < 8u) {
                    fraction = segment_split_fraction(split, sx, ex);
                    interpolated = sz + (uint32)((sint32)((ez - sz) * fraction) >> 16);
                    branch = &branches[depth++]; branch->minimum_x = (sint16)minimum_x;
                    branch->maximum_x = (sint16)(split - 1u); branch->minimum_z = (sint16)minimum_z;
                    branch->maximum_z = (sint16)maximum_z; branch->child = (sint16)r_u16(node);
                    branch->start_x = split; branch->end_x = ex; branch->start_z = interpolated; branch->end_z = ez;
                    ex = split; ez = interpolated;
                }
                minimum_x = split; child = (uint32)r_s16(node + 2u);
            }
        } else {
            split = minimum_z + r_u16(node + 4u);
            if ((sint32)sz < (sint32)split) {
                if ((sint32)split < (sint32)ez && depth < 8u) {
                    fraction = segment_split_fraction(split, sz, ez);
                    interpolated = sx + (uint32)((sint32)((ex - sx) * fraction) >> 16);
                    branch = &branches[depth++]; branch->minimum_x = (sint16)minimum_x;
                    branch->maximum_x = (sint16)maximum_x; branch->minimum_z = (sint16)split;
                    branch->maximum_z = (sint16)maximum_z; branch->child = (sint16)~r_u16(node + 2u);
                    branch->start_x = interpolated; branch->end_x = ex; branch->start_z = split; branch->end_z = ez;
                    ex = interpolated; ez = split;
                }
                maximum_z = split - 1u; child = (uint32)r_s16(node);
            } else {
                if ((sint32)ez < (sint32)split && depth < 8u) {
                    fraction = segment_split_fraction(split, sz, ez);
                    interpolated = sx + (uint32)((sint32)((ex - sx) * fraction) >> 16);
                    branch = &branches[depth++]; branch->minimum_x = (sint16)minimum_x;
                    branch->maximum_x = (sint16)maximum_x; branch->minimum_z = (sint16)minimum_z;
                    branch->maximum_z = (sint16)(split - 1u); branch->child = (sint16)r_u16(node);
                    branch->start_x = interpolated; branch->end_x = ex; branch->start_z = split; branch->end_z = ez;
                    ex = interpolated; ez = split;
                }
                minimum_z = split; child = ~(uint32)r_s16(node + 2u);
            }
        }
        node = root + child * 8u;
    }
}

uint32 level2p_segment_native(XportMemoryRef start, XportMemoryRef end, uint32 normal, uint32 point,
    uint32 fraction_output, uint32 hit, uint32 flags)
{
    return level2p_ray_segment_core(start, end, normal, point, fraction_output, hit, flags, NULL);
}

uint32 level2p_sub_8003E700(uint32 start, uint32 end, uint32 normal, uint32 point,
    uint32 fraction_output, uint32 hit, uint32 flags)
{
    FUNCTION_MARKER(0x8003E700, "LEVEL2P.BIN");
    return level2p_segment_native(xport_guest_ref(start), xport_guest_ref(end), normal, point, fraction_output, hit, flags);
}


uint32 sub_8003EDDC(uint32 end, uint32 start, uint32 normal_out, uint32 point_out,
    uint32 distance_out, uint32 material_out, uint32 flags)
{
    sint16 packed_start[4], packed_end[4];
    FUNCTION_MARKER(0x8003EDDC, "LEVEL2P.BIN");
    packed_start[0] = r_s16(start + 2);
    packed_start[1] = r_s16(start + 6);
    packed_start[2] = r_s16(start + 10);
    packed_end[0] = r_s16(end + 2);
    packed_end[1] = r_s16(end + 6);
    packed_end[2] = r_s16(end + 10);
    /* legacy repair: zero only the unproduced private endpoint halves, not shared hit padding */
    packed_start[3] = 0;
    packed_end[3] = 0;
    return level2p_segment_native(xport_host_ref(packed_start), xport_host_ref(packed_end), normal_out, point_out,
        distance_out, material_out, flags);
}

uint32 level2p_sub_8003EE54(uint32 source)
{
    uint32 output, offset, nodes, indices, vertices, normals;
    uint16 value;
    sint32 node_count, index_count, vertex_count, normal_count;
    FUNCTION_MARKER(0x8003EE54, "LEVEL2P.BIN");
    output = r_u32(0x800AAC38);
    for (offset = 0; offset < 10; offset += 2) w_u16(output + offset, r_u16(source + offset));
    value = r_u16(source + 10); node_count = r_s16(output + 8);
    w_u16(output + 10, value);
    value = r_u16(source + 12); nodes = source + 18; w_u16(output + 14, value);
    value = r_u16(source + 14); w_u16(output + 16, value);
    indices = nodes + (uint32)node_count * 8;
    index_count = r_s16(output + 10); value = r_u16(source + 16);
    w_u32(output + 0x14, nodes); w_u32(output + 0x18, indices);
    vertices = indices + (uint32)index_count * 2;
    w_u16(output + 12, value);
    if (vertices & 3) vertices += 2;
    vertex_count = r_s16(output + 14); normal_count = r_s16(output + 16);
    w_u32(output + 0x1C, vertices);
    normals = vertices + (uint32)vertex_count * 8; w_u32(output + 0x20, normals);
    w_u32(output + 0x24, normals + (uint32)normal_count * 8);
    return 1;
}

static uint32 level2p_ray_bounds_native(XportMemoryRef first_point, XportMemoryRef second_point, uint32 index)
{
    uint32 bounds, dx, dz, right_product, top_right, bottom_right, top_left, bottom_left;
    sint32 x1, x2, z1, z2, right, left, top, bottom;
    sint16 component;
    bounds = r_u32(0x800AAC48 + index * 4);
    if (first_point.kind == XPORT_MEMORY_REF_GUEST) x1 = r_s16(first_point.guest_address + 2);
    else { memcpy(&component, (const uint8 *)first_point.host_pointer + 2, sizeof(component)); x1 = component; }
    if (second_point.kind == XPORT_MEMORY_REF_GUEST) x2 = r_s16(second_point.guest_address + 2);
    else { memcpy(&component, (const uint8 *)second_point.host_pointer + 2, sizeof(component)); x2 = component; }
    if (first_point.kind == XPORT_MEMORY_REF_GUEST) z1 = r_s16(first_point.guest_address + 10);
    else { memcpy(&component, (const uint8 *)first_point.host_pointer + 10, sizeof(component)); z1 = component; }
    top = r_s16(bounds + 6);
    dx = (uint32)(x2 - x1);
    top_right = (uint32)(top - z1) * dx;
    if (second_point.kind == XPORT_MEMORY_REF_GUEST) z2 = r_s16(second_point.guest_address + 10);
    else { memcpy(&component, (const uint8 *)second_point.host_pointer + 10, sizeof(component)); z2 = component; }
    right = r_s16(bounds + 4);
    dz = (uint32)(z2 - z1); right_product = (uint32)(right - x1) * dz;
    bottom = r_s16(bounds + 2);
    top_right -= right_product; bottom_right = (uint32)(bottom - z1) * dx - right_product;
    if ((sint32)(top_right ^ bottom_right) <= 0 && right < x1 && x2 < right) return bounds;
    top = r_s16(bounds + 6); left = r_s16(bounds);
    top_left = (uint32)(top - z1) * dx - (uint32)(left - x1) * dz;
    if ((sint32)(top_right ^ top_left) <= 0 && top < z1 && z2 < top) return bounds;
    bottom = r_s16(bounds + 2); left = r_s16(bounds);
    bottom_left = (uint32)(bottom - z1) * dx - (uint32)(left - x1) * dz;
    if ((sint32)(bottom_left ^ top_left) <= 0 && left < x1 && x2 < left) return bounds;
    if ((sint32)(bottom_left ^ bottom_right) <= 0 && bottom < z1 && z2 < bottom) return bounds;
    return 0;
}

uint32 level2p_sub_8003EFF4(uint32 start, uint32 end, uint32 index)
{
    FUNCTION_MARKER(0x8003EFF4, "LEVEL2P.BIN");
    return level2p_ray_bounds_native(xport_guest_ref(start), xport_guest_ref(end), index);
}

uint32 level2p_ray_query_native(XportMemoryRef end, XportMemoryRef start,
    XportMemoryRef normal_out, XportMemoryRef point_out, XportMemoryRef distance_out,
    XportMemoryRef material_out, uint32 flags)
{
    RAY_RESULT hit;
    uint32 end_words[3], index = 0, selected = 0xFFFFFFFF, count, bounds, candidate, axis;
    uint32 field, length, offset, group, word, words[4], address, shift, value;
    const uint32 *source;
    XportMemoryRef output;
    sint16 packed_start[4], packed_end[4], component;
    sint32 nearest = 32767, x, z;
    level2p_sub_8003EF14();
    count = r_u32(0x800AAC3C);
    for (word = 0; word < 3; ++word) {
        if (end.kind == XPORT_MEMORY_REF_GUEST) end_words[word] = r_u32(end.guest_address + word * 4);
        else memcpy(&end_words[word], (const uint8 *)end.host_pointer + word * 4, sizeof(end_words[word]));
    }
    while ((sint32)index < (sint32)count) {
        bounds = level2p_sub_8003EF88((sint32)end_words[0] >> 16, (sint32)end_words[2] >> 16, index);
        w_u32(0x800AAC38, bounds);
        if (!bounds) {
            if (start.kind == XPORT_MEMORY_REF_GUEST) x = r_s16(start.guest_address + 2);
            else { memcpy(&component, (const uint8 *)start.host_pointer + 2, sizeof(component)); x = component; }
            if (start.kind == XPORT_MEMORY_REF_GUEST) z = r_s16(start.guest_address + 10);
            else { memcpy(&component, (const uint8 *)start.host_pointer + 10, sizeof(component)); z = component; }
            bounds = level2p_sub_8003EF88(x, z, index);
            w_u32(0x800AAC38, bounds);
        }
        if (!bounds) {
            bounds = level2p_ray_bounds_native(xport_host_ref(end_words), start, index);
            w_u32(0x800AAC38, bounds);
        }
        if (bounds) {
            for (axis = 0; axis < 3; ++axis) {
                if (start.kind == XPORT_MEMORY_REF_GUEST) packed_start[axis] = r_s16(start.guest_address + 2 + axis * 4);
                else memcpy(&packed_start[axis], (const uint8 *)start.host_pointer + 2 + axis * 4, sizeof(packed_start[axis]));
            }
            for (axis = 0; axis < 3; ++axis) packed_end[axis] = (sint16)(end_words[axis] >> 16);
            /* approved private endpoint padding repair; shared point padding remains RAM */
            packed_start[3] = 0; packed_end[3] = 0;
            candidate = level2p_ray_segment_core(xport_host_ref(packed_start), xport_host_ref(packed_end),
                0, 0, 0, 0, flags, &hit);
            if ((sint32)hit.fraction < nearest) {
                nearest = (sint32)hit.fraction;
                /* publish normal, point, fraction, then two four-word and one two-word material groups */
                for (field = 0; field < 4; ++field) {
                    if (field == 0) { source = hit.normal; output = normal_out; length = 2; }
                    else if (field == 1) { source = hit.point; output = point_out; length = 2; }
                    else if (field == 2) {
                        if (distance_out.kind == XPORT_MEMORY_REF_GUEST) w_u32(distance_out.guest_address, hit.fraction);
                        else memcpy(distance_out.host_pointer, &hit.fraction, sizeof(hit.fraction));
                        continue;
                    } else { source = hit.material; output = material_out; length = 10; }
                    for (offset = 0; offset < length; offset += group) {
                        group = field == 3 && offset < 8 ? 4 : 2;
                        for (word = 0; word < group; ++word) words[word] = source[offset + word];
                        for (word = 0; word < group; ++word) {
                            value = words[word];
                            if (output.kind == XPORT_MEMORY_REF_HOST) {
                                memcpy((uint8 *)output.host_pointer + (offset + word) * 4, &value, sizeof(value));
                            } else if (field == 3 && offset < 8 && !(output.guest_address & 3)) {
                                w_u32(output.guest_address + (offset + word) * 4, value);
                            } else {
                                address = output.guest_address + (offset + word) * 4 + 3;
                                shift = (3 - (address & 3)) * 8;
                                address &= 0xFFFFFFFC;
                                if (shift) w_u32(address, (r_u32(address) & (0xFFFFFFFF << (32 - shift))) | (value >> shift));
                                else w_u32(address, value);
                                address = output.guest_address + (offset + word) * 4;
                                shift = (address & 3) * 8;
                                address &= 0xFFFFFFFC;
                                if (shift) w_u32(address, (r_u32(address) & (0xFFFFFFFF >> (32 - shift))) | (value << shift));
                                else w_u32(address, value);
                            }
                        }
                    }
                }
                selected = candidate;
            }
        }
        ++index;
        count = r_u32(0x800AAC3C);
    }
    return selected;
}

uint32 sub_8003F26C(uint32 end, uint32 start, uint32 normal_out, uint32 point_out,
    uint32 distance_out, uint32 material_out, uint32 flags)
{
    FUNCTION_MARKER(0x8003F26C, "LEVEL2P.BIN");
    return level2p_ray_query_native(xport_guest_ref(end), xport_guest_ref(start), xport_guest_ref(normal_out),
        xport_guest_ref(point_out), xport_guest_ref(distance_out), xport_guest_ref(material_out), flags);
}

uint32 level2p_ray_native_outputs(uint32 start, const uint32 *end, uint8 *normal_output, SVECTOR *point_output, uint32 *fraction_output, uint8 *hit_output, uint32 flags)
{
    return level2p_ray_query_native(xport_guest_ref(start), xport_host_ref((void *)end), xport_host_ref(normal_output),
        xport_host_ref(point_output), xport_host_ref(fraction_output), xport_host_ref(hit_output), flags);
}

uint32 level2p_ray_native_points(const uint32 *start, const uint32 *end, uint8 *normal_output, SVECTOR *point_output, uint32 *fraction_output, uint8 *hit_output, uint32 flags)
{
    return level2p_ray_query_native(xport_host_ref((void *)start), xport_host_ref((void *)end), xport_host_ref(normal_output),
        xport_host_ref(point_output), xport_host_ref(fraction_output), xport_host_ref(hit_output), flags);
}

uint32 level2p_sub_8003F4C8(uint32 source, uint32 index)
{
    FUNCTION_MARKER(0x8003F4C8, "LEVEL2P.BIN");
    w_u32(0x800AAC38, 0x8008D0B8 + index * 40);
    return level2p_sub_8003EE54(source);
}

sint32 level2p_sub_8003FA98(uint32 owner)
{
    uint32 source, index, offset, base, entry, value;
    uint16 count, header_value;
    sint32 clear_count;
    FUNCTION_MARKER(0x8003FA98, "LEVEL2P.BIN");
    source = r_u32(owner + 12);
    if (!source) { w_u32(owner + 12, 0); return -1; }
    clear_count = r_s32(owner + 0xB0);
    if (clear_count > 0) {
        index = 0; offset = 0;
        do {
            base = r_u32(owner + 0xB4); ++index;
            w_u32(base + offset, 0);
            clear_count = r_s32(owner + 0xB0); offset += 60;
        } while ((sint32)index < clear_count);
    }
    count = r_u16(source); w_u16(owner + 0xBC, count);
    header_value = r_u16(source + 4);
    w_u32(owner + 0xB8, source + 8); w_u16(owner + 0x94, header_value);
    if (count) {
        index = 0;
        do {
            base = r_u32(owner + 0xB8); entry = base + index * 16;
            value = r_u32(entry + 12); w_u32(entry + 12, source + value);
            count = r_u16(owner + 0xBC); ++index;
        } while (index < count);
    }
    return 0;
}

sint32 level2p_sub_8003FB68(uint32 owner, uint32 target)
{
    uint32 target_x, owner_x, target_z, owner_z, angle;
    sint32 heading, x, z;
    FUNCTION_MARKER(0x8003FB68, "LEVEL2P.BIN");
    target_x = r_u32(target + 0x20C); owner_x = r_u32(owner + 0x20C);
    heading = r_s16(owner + 0x22E); x = (sint32)(target_x - owner_x) >> 16;
    target_z = r_u32(target + 0x214); owner_z = r_u32(owner + 0x214);
    z = (sint32)(target_z - owner_z) >> 16;
    angle = (uint32)ratan2(x, z) - (uint32)heading;
    while ((sint16)angle < -2048) angle += 4096;
    while ((sint16)angle > 2048) angle -= 4096;
    return (sint16)angle;
}


uint32 level2p_sub_800402B4(uint32 owner)
{
    uint32 data, flags, mask, angle;
    sint32 first, second, y, x;
    FUNCTION_MARKER(0x800402B4u, "LEVEL2P.BIN");
    data = r_u32(owner + 0x38Cu);
    flags = r_u32(data + 8u);
    if ((flags & 0x18u) == 0x18u) {
        first = r_s32(data + 0x10Cu);
        second = r_s32(data + 0x11Cu);
        flags &= second < first ? 0xFFFFFFF7u : 0xFFFFFFEFu;
    }
    if (flags & 4u) {
        w_u32(owner + 0x238u, 0u);
        if (flags & 0x10u) {
            if (!(flags & 2u)) {
                y = r_s16(data + 0xF4u);
                x = r_s16(data + 0xF8u);
                angle = (uint32)ratan2(y, x);
                w_u32(owner + 0x22Cu, (angle + 0x400u) << 16);
            }
            flags = r_u32(data + 8u);
            mask = 0xFFFFFFFEu;
        } else if (flags & 8u) {
            if (!(flags & 1u)) {
                y = r_s16(data + 0xF4u);
                x = r_s16(data + 0xF8u);
                angle = (uint32)ratan2(y, x);
                w_u32(owner + 0x22Cu, (angle - 0x400u) << 16);
            }
            flags = r_u32(data + 8u);
            mask = 0xFFFFFFFDu;
        } else {
            y = r_s16(data + 0xF4u);
            x = r_s16(data + 0xF8u);
            angle = (uint32)ratan2(y, x);
            first = r_s32(data + 0x100u);
            if (first > 0) {
                angle -= 0x400u;
                mask = 0xFFFFFFFDu;
            } else {
                angle += 0x400u;
                mask = 0xFFFFFFFEu;
            }
            flags = r_u32(data + 8u);
            w_u32(data + 8u, flags & mask);
            w_u32(owner + 0x22Cu, angle << 16);
            return 0u;
        }
    } else if (flags & 8u) {
        if (!(flags & 1u)) {
            y = r_s16(data + 0x104u);
            x = r_s16(data + 0x108u);
            angle = (uint32)ratan2(y, x);
            w_u32(owner + 0x22Cu, (angle - 0x400u) << 16);
        }
        flags = r_u32(data + 8u);
        mask = 0xFFFFFFFDu;
    } else if (flags & 0x10u) {
        if (!(flags & 2u)) {
            y = r_s16(data + 0x114u);
            x = r_s16(data + 0x118u);
            angle = (uint32)ratan2(y, x);
            w_u32(owner + 0x22Cu, (angle + 0x400u) << 16);
        }
        flags = r_u32(data + 8u);
        mask = 0xFFFFFFFEu;
    } else {
        return 1u;
    }
    w_u32(data + 8u, flags & mask);
    return 0u;
}

void sub_80040490(uint32 owner, uint32 forward, uint32 direction, uint32 step, uint32 distance)
{
    FUNCTION_MARKER(0x80040490, "LEVEL2P.BIN");
    steer_vectors_native(owner, xport_guest_ref(forward), xport_guest_ref(direction), step, distance, 0x3CC, level2p_sub_800402B4);
}

void sub_800407F8(uint32 owner, uint32 target, uint32 property, uint32 reverse)
{
    uint16 forward[3], direction[4];
    uint32 state, step, flags;
    sint32 first, second, x, z, distance;
    FUNCTION_MARKER(0x800407F8, "LEVEL2P.BIN");

    state = r_u32(owner + 0x38C);
    step = r_u16(state + 0xD4);
    if (!target || (r_u32(target + 0xC) & 0x180000)) {
        flags = r_u32(owner + 0x38);
        w_u32(owner + 0x38, flags | 0x10);
        return;
    }
    forward[0] = r_u16(owner + 0x344);
    forward[1] = 0;
    forward[2] = r_u16(owner + 0x350);
    if (reverse) {
        forward[0] = (uint16)(0 - forward[0]);
        forward[2] = (uint16)(0 - forward[2]);
    }
    first = r_s16(target + 0x20E);
    second = r_s16(owner + 0x20E);
    direction[0] = (uint16)(first - second);
    direction[1] = 0;
    first = r_s16(target + 0x216);
    second = r_s16(owner + 0x216);
    direction[2] = (uint16)(first - second);
    /* approved legacy repair: private direction R21 is zero; later GTE observers remain unverified */
    direction[3] = 0;
    x = (sint16)direction[0];
    z = (sint16)direction[2];
    if (x < 0) x = -x;
    if (z < 0) z = -z;
    distance = x < z ? z + (x >> 2) : x + (z >> 2);
    steer_vectors_native(owner, xport_host_ref(forward), xport_host_ref(direction),
        (uint32)(sint32)(sint16)step, (uint32)distance, 0x3CC, level2p_sub_800402B4);
}

void sub_80040928(uint32 owner, uint32 index, uint32 property, uint32 threshold)
{
    uint16 target[3], direction[4], forward[3];
    uint32 active, data, state, mode, table, record, address, high, low, shift, row0, row1, flags;
    sint32 origin, x, z, distance;
    FUNCTION_MARKER(0x80040928, "LEVEL2P.BIN");
    active = r_u32(0x80099430);
    data = r_u32(owner + 0x38C);
    state = r_u32(active + 0x388);
    mode = r_u32(data + 0x8C);
    table = r_u32(state + 8);
    if (mode) {
        target[0] = r_u16(data + 0xAC);
        target[1] = r_u16(table + index * 0x34 + 0x16);
        target[2] = r_u16(data + 0xAE);
    } else {
        target[0] = r_u16(data + 0xA0);
        target[1] = r_u16(data + 0xA2);
        target[2] = r_u16(data + 0xA4);
    }
    origin = r_s16(owner + 0x20E);
    direction[0] = (uint16)((sint32)target[0] - origin);
    direction[1] = 0;
    origin = r_s16(owner + 0x216);
    direction[2] = (uint16)((sint32)target[2] - origin);
    forward[0] = r_u16(owner + 0x344);
    forward[1] = 0;
    forward[2] = r_u16(owner + 0x350);
    /* approved legacy repair: private steering direction R21 is zero; copied record R21 remains intact */
    direction[3] = 0;
    x = (sint16)direction[0];
    z = (sint16)direction[2];
    if (x < 0) x = -x;
    if (z < 0) z = -z;
    distance = x < z ? z + (x >> 2) : x + (z >> 2);
    sub_8005A1B8(owner, property, (uint32)distance);
    record = table + index * 0x34;
    address = record + 0x24;
    high = r_u32((address + 3) & 0xFFFFFFFC);
    low = r_u32(address & 0xFFFFFFFC);
    shift = (address & 3) * 8;
    row0 = shift ? (low >> shift) | (high << (32 - shift)) : low;
    address = record + 0x28;
    high = r_u32((address + 3) & 0xFFFFFFFC);
    low = r_u32(address & 0xFFFFFFFC);
    shift = (address & 3) * 8;
    row1 = shift ? (low >> shift) | (high << (32 - shift)) : low;
    row0 &= 0xFFFF;
    if (r_u32(data + 0x8C)) {
        if (distance < (sint16)threshold) {
            w_u32(data + 0x8C, 0);
        } else {
            xport_gte_write_control(0, row0);
            xport_gte_write_control(1, row1);
            xport_gte_write_data(9, (uint16)(0 - direction[0]));
            xport_gte_write_data(10, 0);
            xport_gte_write_data(11, (uint16)(0 - direction[2]));
            xport_gte_execute(0x41E012);
            if ((sint32)xport_gte_read_data(25) < 0)
                w_u32(data + 0x8C, 0);
        }
    } else if (distance < (sint16)threshold) {
        sub_8005A1B8(owner, property, 0);
        flags = r_u32(owner + 0x38);
        w_u32(owner + 0x38, flags | 0x400000);
    }
    steer_vectors_native(owner, xport_host_ref(forward), xport_host_ref(direction),
        0x100, (uint32)distance, 0x3CC, level2p_sub_800402B4);
}




void sub_80040BC4(uint32 owner, uint32 target, uint32 property, uint32 threshold)
{
    uint16 forward[3], direction[4];
    uint32 coordinate, flags;
    sint32 origin, x, z, distance;
    FUNCTION_MARKER(0x80040BC4, "LEVEL2P.BIN");
    origin = r_s16(owner + 0x20E);
    coordinate = r_u16(target);
    direction[0] = (uint16)(coordinate - (uint32)origin);
    direction[1] = 0;
    origin = r_s16(owner + 0x216);
    coordinate = r_u16(target + 4);
    direction[2] = (uint16)(coordinate - (uint32)origin);
    forward[0] = r_u16(owner + 0x344);
    forward[1] = 0;
    forward[2] = r_u16(owner + 0x350);
    /* approved legacy repair: private direction R21 is zero; later GTE observers remain unverified */
    direction[3] = 0;
    x = (sint16)direction[0];
    z = (sint16)direction[2];
    if (x < 0) x = -x;
    if (z < 0) z = -z;
    distance = x < z ? z + (x >> 2) : x + (z >> 2);
    sub_8005A1B8(owner, property, (uint32)distance);
    if (distance < (sint16)threshold) {
        sub_8005A1B8(owner, property, 0);
        flags = r_u32(owner + 0x38);
        w_u32(owner + 0x38, flags | 0x400000);
    }
    steer_vectors_native(owner, xport_host_ref(forward), xport_host_ref(direction),
        0x100, (uint32)distance, 0x3CC, level2p_sub_800402B4);
}

void level2p_sub_80041104(uint32 owner)
{
    uint32 data, flags, old_flags, value, movement, current, target, property, threshold;
    FUNCTION_MARKER(0x80041104u, "LEVEL2P.BIN");
    data = r_u32(owner + 0x38Cu);
    value = r_u32(owner + 0x20Cu);
    w_u32(data + 0x94u, value);
    value = r_u32(owner + 0x210u);
    flags = r_u32(data + 4u);
    w_u32(data + 0x98u, value);
    old_flags = r_u32(data + 8u);
    value = r_u32(owner + 0x214u);
    movement = r_u32(data + 4u);
    w_u32(data + 8u, old_flags & 0xFFFFFFFCu);
    w_u32(data + 0x9Cu, value);
    if (!(movement & 4u)) w_u32(data + 8u, old_flags & 0xFFFFFFE0u);
    if (flags & 1u) {
        target = r_u32(data + 0x10u);
        property = r_u32(data + 0x50u);
        level2p_sub_800407F8(owner, target, property, 0u);
    }
    if (flags & 0x4000u) {
        target = r_u32(data + 0x10u);
        property = r_u32(data + 0x50u);
        level2p_sub_800407F8(owner, target, property, 1u);
    }
    if (flags & 0x1000u) {
        current = r_u32(owner + 0x38Cu);
        property = r_u32(data + 0x80u);
        target = r_u32(current + 0x40u);
        threshold = (uint32)(sint32)r_s16(current + 0xA8u);
        level2p_sub_80040BC4(owner, target, property, threshold);
    }
    if (flags & 0x800u) {
        target = r_u32(data + 0x3Cu);
        property = r_u32(data + 0x7Cu);
        threshold = (uint32)(sint32)r_s16(data + 0xA8u);
        level2p_sub_80040928(owner, target, property, threshold);
    }
    if ((flags & 4u) && !(flags & 0x5C03u)) {
        (void)r_u32(data + 0x18u);
        (void)r_s16(data + 0xC0u);
        level2p_sub_800402B4(owner);
    }
    if (flags & 2u) level2p_sub_80040D1C(owner);
    current = r_u32(owner + 0x38Cu);
    value = r_u32(current + 8u);
    w_u32(current + 8u, value & 0xFFFFFFDFu);
}


void level2p_sub_80041628(void)
{
    uint32 index;
    FUNCTION_MARKER(0x80041628u, "LEVEL2P.BIN");
    native_sound_init();
    sub_80015B68(0x3FFFu, 0x3FFFu);
    sub_8001586C(1u);
    sub_80015BE8(0x7FFFu, 0x7FFFu);
    level2p_sub_80042B88();
    for (index = 0u; index < 8u; ++index)
        w_u32(0x8008D428u - index * 4u, 0u);
    w_u32(0x8009F470u, 0x1010u);
    w_u32(0x8008D2ACu, 0u);
    level2p_sub_80089158();
}

void level2p_sub_800416A8(void)
{
    uint32 channel;
    FUNCTION_MARKER(0x800416A8u, "LEVEL2P.BIN");
    for (channel = 1u; channel < 24u; ++channel)
        level2p_sub_80042714(channel);
    w_u32(0x8008D2ACu, 0u);
}

void level2p_sub_800416E4(void)
{
    uint32 index;
    FUNCTION_MARKER(0x800416E4, "LEVEL2P.BIN");
    for (index = 1; index < 24; ++index) level2p_sub_80042714(index);
    w_u32(0x8008D2AC, 0);
    for (index = 0; index < 8; ++index) level2p_sub_80041C94(index);
    w_u32(0x8009F470, 0xB010);
}

void level2p_sub_80041C94(uint32 index)
{
    uint32 field;
    FUNCTION_MARKER(0x80041C94, "LEVEL2P.BIN");
    field = 0x8008D40C + index * 4;
    if (r_u32(field)) w_u32(field, 0);
}

void level2p_sub_80042B88(void)
{
    uint32 index;
    FUNCTION_MARKER(0x80042B88, "LEVEL2P.BIN");
    for (index = 1; index < 8; ++index)
    {
        w_u32(0x8008D40C + index * 4, 0);
        w_u16(0x8008D42C + index * 2, 0xFFFF);
    }
}

void level2p_sub_80089158(void)
{
    uint32 initial;
    FUNCTION_MARKER(0x80089158, "LEVEL2P.BIN");
    initial = r_u32(0x8009F470);
    w_u32(0x8009F484, 0);
    w_u32(0x8009F474, initial);
    w_u32(0x8009F478, initial + 0x5000);
    w_u32(0x8009F470, initial + 0xA000);
}


uint32 level2p_sub_80041CC0(uint32 bank, uint32 slot)
{
    uint32 slot_index, field, header_bytes, total_bytes, sample_bytes, loaded;
    uint32 transfer_address, sample_data, destination, index, output, count, result, allocation;
    FUNCTION_MARKER(0x80041CC0u, "LEVEL2P.BIN");
    slot_index = (uint32)(sint32)(sint16)slot;
    header_bytes = (uint32)r_u16(bank + 0x12u) * 0x200u + 0xA20u;
    field = 0x8008D3CCu + (slot_index << 2);
    total_bytes = r_u32(bank + 12u);
    loaded = r_u32(field + 0x40u);
    sample_bytes = total_bytes - header_bytes;
    if (!loaded) {
        if ((slot & 0xFFFFu) >= 8u) return 0xFFFFFFFFu;
        if (r_u32(bank) != 0x56414270u) return 0xFFFFFFFFu;
        transfer_address = r_u32(0x8009F470u);
        if ((sint32)(transfer_address + sample_bytes) > 0x7FFFF) {
            level2p_sub_800885B8(5u, 0x10u);
            return 0xFFFFFFFFu;
        }
        sample_data = bank + header_bytes;
        SpuSetTransferStartAddr(transfer_address);
        draft_missing_call(0x8001575Cu, sample_data, sample_bytes);
        SpuIsTransferCompleted(1);
        destination = 0x8008E920u + (slot_index << 9);
        w_u32(field + 0x20u, destination);
        draft_missing_call(0x800154ECu, destination, sample_data - 0x200u, 0x200u);
        allocation = r_u32(0x8009F470u);
        w_u32(field, allocation);
        output = 0x8008D920u + (slot_index << 1);
        for (index = 0u; index < 256u; ++index) {
            count = r_u16(bank + 0x12u);
            result = level2p_sub_80042B04(index, count, bank);
            w_u16(output, result);
            output += 0x10u;
        }
        allocation = r_u32(0x8009F470u);
        w_u32(0x8008D3CCu + (slot_index << 2) + 0x40u, 1u);
        w_u32(0x8009F470u, allocation + sample_bytes);
    }
    return (uint32)(sint32)r_s16(0x8008D3CCu + (slot_index << 1) + 0x60u);
}

uint32 level2p_sub_80042B04(uint32 sample, uint32 count, uint32 bank)
{
    uint32 index = 0, record = bank + 0x824, high, number, volume;
    FUNCTION_MARKER(0x80042B04, "LEVEL2P.BIN");
    count <<= 4;
    while ((sint32)index < (sint32)count)
    {
        high = r_u8(record + 0x13);
        number = (high << 8) | r_u8(record + 0x12);
        if (sample == number - 1)
        {
            volume = r_u16(0x8008D2B4 + ((uint32)r_u8(record) + 4) * 2);
            return volume < 0x1000 ? volume : 0x1000;
        }
        record += 0x20;
        ++index;
    }
    return 0x800;
}


void level2p_sub_80041744(void)
{
    uint32 mask = 0u, index, bits, channel, record, handle, owner, reference;
    uint32 age, status, fade, value, high, shift, left_word, right_word;
    uint32 counter, limit, next, product, mode;
    uint32 bank, sample, volume, spread, pitch, variation, step;
    sint16 left = 0, right = 0, divisor;
    FUNCTION_MARKER(0x80041744u, "LEVEL2P.BIN");
    draft_missing_call(0x80015A9Cu, 0x8008D3B4u);
    bits = r_u32(0x8008D2ACu);
    if (bits) {
        draft_missing_call(0x800158DCu, 1u, bits);
        index = 0u;
        if (r_u32(0x8008D2ACu)) {
            do {
                bits = r_u32(0x8008D2ACu);
                if (bits & 1u) w_u8(0x8008D3B4u + index, 1u);
                bits = r_u32(0x8008D2ACu);
                ++index;
                bits >>= 1;
                w_u32(0x8008D2ACu, bits);
            } while (bits);
        }
        w_u32(0x8008D2ACu, 0u);
    }
    for (channel = 1u; channel < 24u; ++channel) {
        record = 0x8008D440u + channel * 52u;
        handle = record + 4u;
        status = r_u8(0x8008D3B4u + channel);
        if (!(status & 1u)) {
            if (channel == r_u32(0x8008D2A0u)) w_u32(0x8008D2A0u, 0xFFFFFFFFu);
            if (r_u8(record + 0xEu)) {
                w_u8(record + 0xEu, 0u);
                reference = r_u32(handle);
                owner = reference ? r_u32(0x80099460u + (reference & 0xFFFFu) * 4u) : 0u;
                spread = r_u32(record + 0x1Cu);
                bank = (uint32)(sint32)r_s16(record + 0xCu);
                pitch = r_u32(record + 0x20u);
                variation = r_u32(record + 0x24u);
                sample = r_u32(record + 8u);
                volume = r_u32(record + 0x18u);
                level2p_sub_800423A0(bank, sample, owner, volume, spread, pitch, variation, 0u, 1u, channel, 0u);
            } else {
                level2p_sub_80068A04(handle, 0u);
                w_u8(record + 0x12u, 0u);
                w_u16(record + 0x28u, 0u);
            }
            continue;
        }
        age = (r_u16(record + 0x28u) + 1u) & 0xFFFFu;
        w_u16(record + 0x28u, age);
        if (age >= 351u && !r_u8(record + 0xEu)) {
            level2p_sub_80042714(channel);
            continue;
        }
        if (!sub_80068A64(handle)) {
            reference = r_u32(handle);
            owner = reference ? r_u32(0x80099460u + (reference & 0xFFFFu) * 4u) : 0u;
            if (r_u32(owner + 0xCu) & 0x80000u) {
                level2p_sub_80068A04(handle, 0u);
            } else {
                reference = r_u32(handle);
                owner = reference ? r_u32(0x80099460u + (reference & 0xFFFFu) * 4u) : 0u;
                value = r_u16(owner + 0x20Eu);
                w_u16(record + 0x2Cu, value);
                reference = r_u32(handle);
                owner = reference ? r_u32(0x80099460u + (reference & 0xFFFFu) * 4u) : 0u;
                value = r_u16(owner + 0x212u);
                w_u16(record + 0x2Eu, value);
                reference = r_u32(handle);
                owner = reference ? r_u32(0x80099460u + (reference & 0xFFFFu) * 4u) : 0u;
                value = r_u16(owner + 0x216u);
                w_u16(record + 0x30u, value);
            }
        }
        status = r_u8(0x8008D3B4u + channel);
        fade = r_u8(record + 0x12u);
        if (status == 3u && !fade) {
            mask |= 1u << (channel & 31u);
            continue;
        }
        if (fade) {
            sound_voice_volume_native(channel, &left, &right);
            fade = r_u8(record + 0x12u);
            high = (uint32)(((uint64)fade * 0x24924925u) >> 32);
            shift = (((high + ((fade - high) >> 1)) >> 2) & 0xFFu) + 3u;
            left_word = (uint16)left - (uint32)((sint32)left >> (shift & 31u));
            right_word = (uint16)right - (uint32)((sint32)right >> (shift & 31u));
            left = (sint16)left_word;
            right = (sint16)right_word;
            if (left < 0) left = 0;
            if (right < 0) right = 0;
            SpuSetVoiceVolume((sint32)channel, left, right);
            fade = (r_u8(record + 0x12u) - 1u) & 0xFFu;
            w_u8(record + 0x12u, fade);
            if (!fade) {
                sound_stop_mask_peer_refs_native(channel, xport_host_ref(&mask));
            }
        } else if (!(r_u32(record) & 1u) && r_u32(0x8008D2B0u) == 3u) {
            mode = r_u8(record + 0x13u);
            sound_pan_peer_refs_native(channel, xport_host_ref(&left), xport_host_ref(&right), mode);
            counter = r_u8(record + 0x10u);
            limit = r_u8(record + 0xFu);
            if (counter < limit) {
                next = counter + 1u;
                limit = r_u8(record + 0xFu);
                w_u8(record + 0x10u, next);
                product = limit * (next & 0xFFu);
                if (!product) product = 1u;
                divisor = (sint16)product;
                if (!divisor)
                    draft_fail_fast("Original volume division BREAK 0x1C00", 0x80041AF4u);
                left = (sint16)((sint32)left / divisor);
                right = (sint16)((sint32)right / divisor);
            }
            SpuSetVoiceVolume((sint32)channel, (sint16)((uint16)left & 0x7FFFu), (sint16)((uint16)right & 0x7FFFu));
        }
    }
    step = r_u32(0x8008D2B0u);
    w_u32(0x8008D2B0u, step + 1u);
    if ((sint32)step >= 3) w_u32(0x8008D2B0u, 0u);
    if (mask) draft_missing_call(0x800158DCu, 0u, mask);
}

uint32 level2p_sub_800423A0(uint32 bank, uint32 choice, uint32 owner, uint32 volume, uint32 spread, uint32 pitch, uint32 variation, uint32 parameter8, uint32 repeat, uint32 channel, uint32 mode)
{
    uint32 record, scaled, random, product, divisor, value;
    sint16 left = 0, right = 0;
    FUNCTION_MARKER(0x800423A0u, "LEVEL2P.BIN");

    bank &= 0xFFFFu;
    if (bank >= 8u || (sint32)choice < 0) return 0xFFFFFFFFu;
    if (!r_u32(0x8008D40Cu + (bank << 2))) return 0xFFFFFFFFu;
    record = 0x8008D440u + channel * 52u;
    scaled = volume << 7;
    w_u32(record + 0x14u, scaled);
    if ((sint32)scaled > 0xFF0000) w_u32(record + 0x14u, 0xFF0000u);
    w_u8(record + 0xEu, repeat);
    w_u16(record + 0x28u, 0u);
    w_u8(record + 0x13u, mode);
    if (spread) {
        random = sub_8001552C();
        scaled = r_u32(record + 0x14u);
        product = scaled * spread;
        divisor = product << 1;
        if (!divisor)
            draft_fail_fast("Original sound division BREAK 0x1C00", 0x8004248Cu);
        if (divisor == 0xFFFFFFFFu && random == 0x80000000u)
            draft_fail_fast("Original sound division BREAK 0x1800", 0x800424A4u);
        value = product - (uint32)((sint32)random % (sint32)divisor);
        w_u32(record + 0x14u, scaled + value);
    }
    w_u8(record + 0x12u, 0u);
    w_u8(record + 0x10u, 0u);
    if (!owner || (r_u32(owner + 0xCu) & 0x40000000u)) {
        scaled = r_u32(record + 0x14u);
        w_u16(record + 0x2Cu, 0u);
        w_u16(record + 0x2Eu, 0u);
        w_u16(record + 0x30u, 0u);
        value = r_u8(0x8008FCDEu);
        product = (uint32)((sint32)scaled >> 10) * value;
        value = r_u32(record);
        w_u32(record, value | 1u);
        left = (sint16)((sint32)product >> 8);
        right = left;
    } else {
        value = r_u16(owner + 0x20Eu);
        w_u16(record + 0x2Cu, value);
        value = r_u16(owner + 0x212u);
        w_u16(record + 0x2Eu, value);
        value = r_u16(owner + 0x216u);
        w_u16(record + 0x30u, value);
        sound_pan_peer_refs_native(channel, xport_host_ref(&left), xport_host_ref(&right), (sint32)mode);
        if (!left && !right) {
            right = 1;
            left = 1;
        }
    }
    level2p_sub_80041EE0(bank, choice, channel, (uint32)(sint32)left, (uint32)(sint32)right, pitch, variation);
    return channel;
}

void sound_stop_mask_peer_refs_native(uint32 channel, XportMemoryRef mask)
{
    uint32 record, value;
    if (!channel) return;
    SpuSetVoiceVolume((sint32)channel, 0, 0);
    record = 0x8008D440 + channel * 52;
    if (mask.kind == XPORT_MEMORY_REF_GUEST) value = r_u32(mask.guest_address);
    else memcpy(&value, mask.host_pointer, sizeof(value));
    value |= 1u << (channel & 31);
    if (mask.kind == XPORT_MEMORY_REF_GUEST) w_u32(mask.guest_address, value);
    else memcpy(mask.host_pointer, &value, sizeof(value));
    w_u8(0x8008D3B4 + channel, 0);
    w_u8(record + 0x12, 0);
    w_u8(record + 0xE, 0);
    level2p_sub_80068A04(record + 4, 0);
    w_u8(record + 0x11, 0xFF);
}

void level2p_sub_800427B4(uint32 channel, uint32 mask)
{
    FUNCTION_MARKER(0x800427B4, "LEVEL2P.BIN");
    sound_stop_mask_peer_refs_native(channel, xport_guest_ref(mask));
}


void level2p_sub_800425EC(uint32 owner, uint32 fade)
{
    uint32 channel, record;
    FUNCTION_MARKER(0x800425ECu, "LEVEL2P.BIN");
    /* input adapter TODO: retain this initialized four-byte word through the loop */
    
    for (channel = 1u; channel < 24u; ++channel) {
        record = 0x8008D440u + channel * 52u;
        if (object_handle_equals_refs_native(record + 4u, xport_host_ref(&owner), 1)) {
            w_u8(record + 0xFu, 0u);
            w_u8(record + 0x11u, fade);
            w_u8(record + 0x12u, fade);
        }
    }
}



void level2p_sub_8004285C(uint32 delay, uint32 choice, uint32 kind, uint32 owner, uint32 volume, uint32 spread, uint32 pitch, uint32 variation, uint32 repeat, uint32 mode, uint32 parameter11, uint32 parameter12)
{
    uint32 record, next;
    FUNCTION_MARKER(0x8004285C, "LEVEL2P.BIN");
    record = 0x800AAC58 + r_u32(0x8008D29C) * 36;
    w_u8(record + 3, mode);
    w_u8(record, choice);
    w_u8(record + 1, kind);
    w_u8(record + 2, repeat);
    level2p_sub_80068A04(record + 4, owner);
    next = r_u32(0x8008D29C);
    w_u32(record + 8, volume);
    w_u32(record + 0xC, spread);
    w_u32(record + 0x10, pitch);
    w_u32(record + 0x14, variation);
    w_u32(record + 0x18, parameter11);
    w_u32(record + 0x1C, parameter12);
    w_u16(record + 0x20, 1);
    w_u16(record + 0x22, delay);
    w_u32(0x8008D29C, (next + 1) & 7);
}


void level2p_sub_8004294C(void)
{
    uint32 index, record, handle, owner, bank, choice, volume, spread, pitch, variation;
    uint32 repeat, mode, parameter10, parameter11, result, next, active, delay, clock, due;
    FUNCTION_MARKER(0x8004294C, "LEVEL2P.BIN");
    index = r_u32(0x8008D298);
    if (index == r_u32(0x8008D29C)) return;
    if (r_s32(0x8008D2A0) >= 0) return;
    if (!r_u32(0x8008D2A4))
    {
        record = 0x800AAC58 + index * 36;
        w_u32(0x8008D2A4, 1);
        delay = (uint32)(sint32)r_s16(record + 0x22);
        clock = r_u32(0x800968E4);
        w_u32(0x8008D2A8, clock + delay);
        return;
    }
    clock = r_u32(0x800968E4);
    due = r_u32(0x8008D2A8);
    if (clock < due) return;
    record = 0x800AAC58 + index * 36;
    handle = r_u32(record + 4);
    owner = handle ? r_u32(0x80099460 + (handle & 0xFFFF) * 4) : 0;
    spread = r_u32(record + 0xC);
    bank = (uint32)(sint32)(sint8)r_u8(record);
    choice = (uint32)(sint32)(sint8)r_u8(record + 1);
    pitch = r_u32(record + 0x10);
    variation = r_u32(record + 0x14);
    repeat = r_u8(record + 2);
    mode = r_u8(record + 3);
    parameter10 = r_u32(record + 0x18);
    parameter11 = r_u32(record + 0x1C);
    volume = r_u32(record + 8);
    result = level2p_sub_800420C4(bank, choice, owner, volume, spread, pitch,
        variation, repeat, mode, parameter10, parameter11);
    w_u32(0x8008D2A0, result);
    next = r_u32(0x8008D298);
    w_u16(record + 0x20, 0);
    next = (next + 1) & 7;
    record = 0x800AAC58 + next * 36;
    active = (uint32)(sint32)r_s16(record + 0x20);
    w_u32(0x8008D2A4, 0);
    w_u32(0x8008D298, next);
    if (active && r_s16(record + 0x22) < 0)
    {
        delay = r_u16(record + 0x22);
        w_u32(0x8008D2A0, 0xFFFFFFFF);
        w_u16(record + 0x22, 0 - delay);
    }
}


void level2p_sub_80042BC4(void)
{
    FUNCTION_MARKER(0x80042BC4, "LEVEL2P.BIN");
    level2p_sub_800416E4();
    level2p_sub_80042B88();
}

void level2p_sub_800433C4(uint32 owner, uint32 index, uint32 amount)
{
    uint32 state, field, entry, active, flags, resource;
    sint32 current, maximum, sum, kind_index, sample, bank;
    FUNCTION_MARKER(0x800433C4, "LEVEL2P.BIN");
    state = r_u32(owner + 0x388); field = state + index * 2;
    current = r_s16(field + 0x56);
    if (current < 0) w_u16(field + 0x56, amount);
    else {
        maximum = r_s16(field + 0x5E); sum = (sint32)((uint32)current + amount);
        w_u16(field + 0x56, sum < maximum ? sum : maximum);
    }
    level2p_sub_80046BE4(owner);
    kind_index = r_s8(0x8009AB8C + index); entry = 0x8008F920 + (uint32)kind_index * 68;
    sample = r_s16(entry + 0x20);
    if (sample < 0) return;
    active = r_u8(state + 0x55); flags = r_u16(0x8008F920 + active * 68 + 0x2A);
    bank = r_s16(entry + 0x22); flags = (flags >> 3) & 2;
    if (bank < 0) { resource = r_u32(entry + 0x40); bank = (sint16)r_u16(resource + 0xC8); }
    level2p_sub_800420C4(bank, sample, owner, 0x10000, 0, 0x7FFF, 0, 0, 0, 0, flags);
}

void level2p_sub_800434E8(uint32 owner)
{
    uint8 first[3] = { 0xF0, 0x48, 0 }, second[3] = { 0x40, 0x10, 0 };
    uint32 random;
    sint32 sample;
    FUNCTION_MARKER(0x800434E8, "LEVEL2P.BIN");
    random = sub_8001552C(); sample = (sint32)(random * 7) >> 15;
    level2p_sub_800420C4(0, sample, owner, 0x30000, 0, 0x10000, 0x7FFF, 0, 0, 3, 0);
    fixed_particle_burst_refs_native(1, owner + 0x20C, owner + 0x364, 0xC00,
        xport_host_ref(first), xport_host_ref(second));
}

void vector_angles_refs_native(XportMemoryRef vector, uint32 pitch_output, uint32 heading_output)
{
    sint32 x, z, y, angle, length;
    sint16 component;
    uint16 x_word, z_word;
    uint32 first, third, sum;
    if (vector.kind == XPORT_MEMORY_REF_GUEST) {
        x = r_s16(vector.guest_address); z = r_s16(vector.guest_address + 4);
    } else {
        memcpy(&component, vector.host_pointer, sizeof(component)); x = component;
        memcpy(&component, (const uint8 *)vector.host_pointer + 4, sizeof(component)); z = component;
    }
    angle = ratan2(x, z);
    w_u32(heading_output, (uint32)angle << 16);
    if (vector.kind == XPORT_MEMORY_REF_GUEST) {
        x_word = r_u16(vector.guest_address); z_word = r_u16(vector.guest_address + 4);
    } else {
        memcpy(&x_word, vector.host_pointer, sizeof(x_word));
        memcpy(&z_word, (const uint8 *)vector.host_pointer + 4, sizeof(z_word));
    }
    xport_gte_write_data(9, x_word); xport_gte_write_data(10, angle); xport_gte_write_data(11, z_word);
    xport_gte_execute(0xA00428);
    first = xport_gte_read_data(25); (void)xport_gte_read_data(26); third = xport_gte_read_data(27);
    sum = first + third;
    /* retain the original sqrt call's lzcs side effect */
    xport_gte_write_data(30, sum);
    length = SquareRoot0((sint32)sum);
    if (vector.kind == XPORT_MEMORY_REF_GUEST) y = r_s16(vector.guest_address + 2);
    else { memcpy(&component, (const uint8 *)vector.host_pointer + 2, sizeof(component)); y = component; }
    angle = ratan2(y, length);
    w_u32(pitch_output, 0 - ((uint32)angle << 16));
}

void sub_80043594(uint32 vector, uint32 pitch_output, uint32 heading_output)
{
    FUNCTION_MARKER(0x80043594, "LEVEL2P.BIN");
    vector_angles_refs_native(xport_guest_ref(vector), pitch_output, heading_output);
}

void level2p_sub_80046AF8(uint32 output, sint32 number, uint32 offset, uint32 width)
{
    uint32 previous;
    FUNCTION_MARKER(0x80046AF8, "LEVEL2P.BIN");
    if (width == 3)
    {
        if (number < 100) w_u8(output + offset, 0x20);
        else
        {
            w_u8(output + offset, number / 100 + 0x30);
            number %= 100;
        }
        ++offset;
    }
    if (number >= 10)
    {
        w_u8(output + offset, number / 10 + 0x30);
        number %= 10;
    }
    else
    {
        previous = r_u8(output + offset - 1);
        w_u8(output + offset, previous == 0x20 || width == 2 ? 0x20 : 0x30);
    }
    w_u8(output + offset + 1, number + 0x30);
}

void level2p_sub_80046BE4(uint32 owner)
{
    uint32 data, field;
    sint32 index, total, kind, current;
    FUNCTION_MARKER(0x80046BE4, "LEVEL2P.BIN");
    data = r_u32(owner + 0x388);
    index = r_s8(data + 0x54);
    field = data + ((uint32)index << 1);
    total = r_s16(field + 0x66);
    kind = r_s8(0x8009AB8C + (uint32)index);
    current = r_s16(field + 0x56);
    if (kind == 7)
    {
        w_u32(data + 0x6DC, 0);
        w_u32(data + 0x6E0, 0);
    }
    else
    {
        level2p_sub_80046AF8(data + 0x6DC, total, 0, 2);
        level2p_sub_80046AF8(data + 0x6E0, current, 0, 3);
    }
}
