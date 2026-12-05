#include "psx.h"
#include "batch.h"
#include "game_shell_signatures.h"
#include "xport_trace.h"

void shell_sub_80058FB0(uint32 screen)
{
    FUNCTION_MARKER(0x80058FB0u, "SHELL.BIN");
    shell_sub_80058F8C(screen);
    shell_sub_80045328(r_u32(screen + 80u));
}

void shell_sub_8003F038(uint32 screen)
{
    FUNCTION_MARKER(0x8003F038u, "SHELL.BIN");
    shell_sub_8003F014(screen);
    shell_sub_80045328(r_u32(screen + 80u));
}
#include <stdlib.h>
#include <string.h>

uint32 shell_sub_80045234(void)
{
    uint32 pointer;
    FUNCTION_MARKER(0x80045234u, "SHELL.BIN");
    pointer = r_u32(0x8007A290);
    w_u32(0x8007A288u, 0u);
    shell_sub_80045328(pointer);
    return 0u;
}

void shell_sub_8005FB50(uint32 clear)
{
    uint32 pointer;
    PSX_RECT rectangle = {0, 0, 1024, 512};
    FUNCTION_MARKER(0x8005FB50, "SHELL.BIN");
    if ((uint8)clear != 0) {
        ClearImage(&rectangle, 0, 0, 0);
    } else {
        DrawSync(0);
        draft_missing_call(0x80015DB8, (uint32)2);
        PutDispEnv((DISPENV *)psx_addr(0x8007BF30, sizeof(DISPENV)));
    }
    pointer = r_u32(0x8007BF9C);
    if (pointer != 0) shell_sub_80045328(pointer);
    shell_sub_80045328(r_u32(0x8007BF44));
    shell_sub_80045328(r_u32(0x8007BECC));
    shell_sub_80045328(r_u32(0x8007BF48));
    shell_sub_80045328(r_u32(0x8007BED0));
    draft_missing_call(0x800158AC, (uint32)0x8007BE5C, (uint32)0, (uint32)0x14C);
}

void shell_sub_8004E16C(uint32 data)
{
    uint32 screen = r_u32(data + 8u);
    FUNCTION_MARKER(0x8004E16Cu, "SHELL.BIN");
    w_u8(0x8007BA88u, 0u);
    shell_sub_8004B894(screen); shell_sub_8004C328(screen); shell_sub_8004BAF0(screen);
    w_u8(screen + 116u, 1u); w_u8(screen + 117u, 0u);
}

void shell_sub_80058F8C(uint32 screen)
{
    FUNCTION_MARKER(0x80058F8Cu, "SHELL.BIN");
    shell_sub_8004E16C(r_u32(screen + 80u));
}

void shell_sub_8004DE14(void)
{
    FUNCTION_MARKER(0x8004DE14u, "SHELL.BIN");
    draft_missing_call(0x800158AC, (uint32)0x8007BA98, (uint32)0, (uint32)128);
    w_u8(0x8007BA98, 0);
    w_u8(0x8007BA9Cu, 255u); w_u8(0x8007BA9Du, 255u); w_u8(0x8007BA9Eu, 255u);
    w_u32(0x8007BB14u, 2u);
    w_u8(0x8007BA99, 0);
    w_u8(0x8007BA9A, 0);
    w_u32(0x8007BAC4u, r_u32(0x8007BA8Cu));
    w_u8(0x8007BA88u, 0u);
}

void sub_8004D794(uint32 color, uint32 first, uint32 second)
{
    uint32 start[3], end[3];
    sint32 duration;
    FUNCTION_MARKER(0x8004D794, "SHELL.BIN");
    start[0] = (uint32)r_u8(first) << 16;
    duration = r_s32(color + 0x2C);
    start[1] = (uint32)r_u8(first + 1) << 16;
    start[2] = (uint32)r_u8(first + 2) << 16;
    end[0] = (uint32)r_u8(second) << 16;
    end[1] = (uint32)r_u8(second + 1) << 16;
    end[2] = (uint32)r_u8(second + 2) << 16;
    shell_sub_80063CF4(xport_host_ref(start), xport_host_ref(end), duration, xport_guest_ref(color + 0x1C));
    w_u32(color + 0xC, start[0]);
    w_u32(color + 0x10, start[1]);
    w_u32(color + 0x14, start[2]);
    /* legacy repair: the original fourth private word has no producer */
    w_u32(color + 0x18, 0);
}

uint32 shell_sub_8004DE8C(uint32 color)
{
    uint32 buffer, page, draw, packet, order, command;
    uint32 saved, before, after, initially_idle, blue, packet_word, order_word;
    FUNCTION_MARKER(0x8004DE8C, "SHELL.BIN");
    buffer = r_u8(0x8007BF90);
    page = GetTPage(0, 2, 0, 0);
    initially_idle = !r_u32(color + 0x30) && !r_u8(color + 0x34);
    saved = r_u8(0x8007BA78);
    w_u8(0x8007BA78, 0);
    before = r_u8(color + 0x34);
    shell_sub_8004D694(color);
    after = r_u8(color + 0x34);
    w_u8(0x8007BA78, saved);
    packet = color + buffer * 8 + 0x38;
    w_u8(packet + 3, 1);
    draw = r_u32(0x8007BF4C);
    command = r_u8(draw + 0x16) ? 0xE1000200 : 0xE1000000;
    page &= 0x9FF;
    if (r_u8(draw + 0x17)) page |= 0x400;
    w_u32(packet + 4, command | page);
    draw = r_u32(0x8007BF4C);
    order = r_u32(draw + 0x74) + 4;
    packet_word = r_u32(packet);
    order_word = r_u32(order);
    w_u32(packet, (packet_word & 0xFF000000) | (order_word & 0x00FFFFFF));
    draw = r_u32(0x8007BF4C);
    order = r_u32(draw + 0x74) + 4;
    order_word = r_u32(order);
    w_u32(order, (order_word & 0xFF000000) | (packet & 0x00FFFFFF));
    packet = color + buffer * 24 + 0x48;
    w_u8(packet + 3, 5);
    w_u8(packet + 7, 0x2A);
    w_u8(packet + 4, r_u8(color + 8));
    w_u8(packet + 5, r_u8(color + 9));
    blue = r_u8(color + 10);
    w_u16(packet + 8, 0);
    w_u16(packet + 10, 0);
    w_u16(packet + 12, 512);
    w_u16(packet + 14, 0);
    w_u16(packet + 16, 0);
    w_u16(packet + 18, 240);
    w_u16(packet + 20, 512);
    w_u16(packet + 22, 240);
    w_u8(packet + 6, blue);
    draw = r_u32(0x8007BF4C);
    order = r_u32(draw + 0x74);
    packet_word = r_u32(packet);
    order_word = r_u32(order);
    w_u32(packet, (packet_word & 0xFF000000) | (order_word & 0x00FFFFFF));
    draw = r_u32(0x8007BF4C);
    order = r_u32(draw + 0x74);
    order_word = r_u32(order);
    w_u32(order, (order_word & 0xFF000000) | (packet & 0x00FFFFFF));
    return before == after ? 0 : initially_idle ^ 1;
}

uint32 shell_sub_80053150(uint32 model)
{
    uint32 sequence = shell_sub_80045260(32u), previous;
    FUNCTION_MARKER(0x80053150u, "SHELL.BIN");
    if (!sequence) { w_u32(0x8007BB4Cu, (uint32)-3); return 0u; }
    previous = r_u32(model + 4u);
    if (!previous) {
        w_u32(model + 8u, sequence); w_u32(model, sequence);
    } else {
        w_u32(previous + 4u, sequence);
        previous = r_u32(model + 4u);
        w_u32(sequence, previous);
    }
    w_u32(model + 4u, sequence);
    w_u32(model + 12u, r_u32(model + 12u) + 1u);
    w_u32(sequence + 28u, model);
    return sequence;
}

uint32 shell_sub_80052FE8(uint32 sequence)
{
    uint32 frame = shell_sub_80045260(20u), previous;
    FUNCTION_MARKER(0x80052FE8u, "SHELL.BIN");
    if (!frame) { w_u32(0x8007BB4Cu, (uint32)-3); return 0u; }
    previous = r_u32(sequence + 16u);
    if (!previous) {
        w_u32(sequence + 20u, frame); w_u32(sequence + 12u, frame);
    } else {
        w_u32(previous + 4u, frame);
        previous = r_u32(sequence + 16u);
        w_u32(frame, previous);
    }
    w_u32(sequence + 16u, frame);
    w_u32(sequence + 24u, r_u32(sequence + 24u) + 1u);
    w_u32(frame + 16u, sequence);
    return frame;
}

/* Build both buffered primitives from each original model face */
uint32 shell_model_build_packets(uint32 model, uint32 source, uint32 flags, XportMemoryRef color)
{
    static const uint32 strides[7] = {0x34, 0x44, 0x54, 0x8c, 0x94, 0x54, 0x54};
    static const uint32 fields[7] = {0x24, 0x2c, 0x34, 0x3c, 0x44, 0x34, 0x34};
    static const uint32 indices[7] = {0x28, 0x38, 0x40, 0x80, 0x80, 0x40, 0x40};
    static const uint32 lengths[7] = {4, 6, 7, 9, 9, 7, 7};
    static const uint32 codes[7] = {0x20, 0x30, 0x24, 0x34, 0x34, 0x24, 0x24};
    uint32 type = r_u32(model + 0x14);
    uint32 face = r_u32(source + 0x20);
    uint32 bytes, packets, triangle, semitrans;
    if (type != 0) {
        type = r_u32(model + 0x14);
        if (type != 1 && type != 2 && type != 5 && type != 6) {
            type = r_u32(model + 0x14);
            if (type != 3 && type != 4) return 0;
        }
    }
    bytes = r_u32(source + 8) * strides[type];
    packets = sub_80036BF0(bytes);
    if (!packets) goto allocation_failed;
    if ((type == 2 || type == 5 || type == 6) && r_u32(model + 0x14) == 6) {
        uint32 scratch = sub_80036BF0(bytes);
        w_u32(model + 0x84, scratch);
        if (!scratch) goto allocation_failed;
    }
    semitrans = flags & 0x40;
    w_u32(model + fields[type], packets);
    w_u32(model + fields[type] + 4, r_u32(source + 8));
    for (triangle = 0; (sint32)triangle < r_s32(source + 8); ++triangle) {
        uint32 buffer = 0, packet_base = packets;
        draft_missing_call(0x800154EC, packets + indices[type], face + 2, (uint32)12);
        for (;;) {
            uint32 packet = packet_base + ((type == 3 || type == 4) ? 0x30 : 0);
            uint32 vertex, channel, packet_stride;
            w_u8(packet + 3, lengths[type]);
            w_u8(packet + 7, codes[type]);
            if (semitrans) w_u8(packet + 7, codes[type] | 2);
            if (type == 2 || type == 5 || type == 6) {
                for (vertex = 0; vertex < 3; ++vertex) {
                    w_u8(packet + 0x0c + vertex * 8, r_u8(face + 0x0e + vertex * 2));
                    w_u8(packet + 0x0d + vertex * 8, r_u8(face + 0x0f + vertex * 2));
                }
                w_u16(packet + 0x16, r_u16(face + 0x20));
                w_u16(packet + 0x0e, r_u16(face + 0x22));
            } else if (type == 3) {
                for (vertex = 0; vertex < 3; ++vertex) {
                    w_u8(packet + 0x0c + vertex * 12, r_u8(face + 0x0e + vertex * 2));
                    w_u8(packet + 0x0d + vertex * 12, r_u8(face + 0x0f + vertex * 2));
                }
            } else if (type == 4) {
                for (vertex = 0; vertex < 3; ++vertex) {
                    w_u8(packets + 0x8c + vertex, r_u8(face + 0x0e + vertex * 2));
                    w_u8(packets + 0x8f + vertex, r_u8(face + 0x0f + vertex * 2));
                }
            }
            if (type == 3 || type == 4) {
                w_u16(packet + 0x1a, r_u16(face + 0x20));
                w_u16(packet + 0x0e, r_u16(face + 0x22));
            }
            for (vertex = 0; vertex < ((type == 1 || type == 3 || type == 4) ? 3u : 1u); ++vertex) {
                uint32 position = packet + 4 + vertex * (type == 1 ? 8 : 12);
                for (channel = 0; channel < 3; ++channel) {
                    uint8 component;
                    if (color.kind == XPORT_MEMORY_REF_HOST && color.host_pointer)
                        component = ((const uint8 *)color.host_pointer)[channel];
                    else if (color.kind == XPORT_MEMORY_REF_GUEST && color.guest_address)
                        component = r_u8(color.guest_address + channel);
                    else if (type == 2 || type == 5 || type == 6) component = 0x80;
                    else component = r_u8(face + 0x14 + vertex * 4 + channel);
                    w_u8(position + channel, component);
                }
            }
            packet_stride = type == 0 ? 0x14 : type == 1 ? 0x1c : (type == 3 || type == 4) ? 0x28 : 0x20;
            packet_base += packet_stride;
            if (type == 4) {
                if ((sint32)packet_base >= (sint32)(packets + 0x50)) break;
            } else if (++buffer == 2) break;
        }
        face += 0x24;
        packets += strides[type];
    }
    return 0;
allocation_failed:
    w_u32(0x8007BB4C, -3);
    return -3;
}

uint32 shell_model_create_refs_native(uint32 source, XportMemoryRef parameters, uint32 flags, XportMemoryRef color, uint32 depth_bias, uint32 enabled)
{
    uint32 model, vertices, normals, faces, sequences, pointer, index, sequence, frame, data, axis, corner, mode;
    sint16 minimum[3], maximum[3];
    uint32 has_color = color.kind == XPORT_MEMORY_REF_HOST ? color.host_pointer != NULL : color.guest_address != 0;
    uint32 has_parameters = parameters.kind == XPORT_MEMORY_REF_HOST ? parameters.host_pointer != NULL : parameters.guest_address != 0;
    if ((parameters.kind != XPORT_MEMORY_REF_HOST && parameters.kind != XPORT_MEMORY_REF_GUEST) ||
        (color.kind != XPORT_MEMORY_REF_HOST && color.kind != XPORT_MEMORY_REF_GUEST)) abort();
    if (parameters.kind == XPORT_MEMORY_REF_HOST && has_parameters && !xport_memory_readable(parameters.host_pointer, 160)) abort();
    if (color.kind == XPORT_MEMORY_REF_HOST && has_color && !xport_memory_readable(color.host_pointer, 4)) abort();
    model = shell_sub_80045260(0x500);
    if (!model) {
        w_u32(0x8007BB4C, -3);
        return 0;
    }
    w_u32(model + 0x14, flags & 0x3f);
    w_u32(model + 0x20, 5);
    w_u8(model + 0x11, enabled);
    vertices = r_u32(source);
    w_u32(model + 0x4d4, depth_bias);
    w_u32(model + 0x4f0, vertices);
    if (has_color) {
        uint32 value;
        if (color.kind == XPORT_MEMORY_REF_GUEST) {
            uint32 address = color.guest_address;
            uint32 upper = r_u32((address + 3) & 0xFFFFFFFC);
            uint32 lower = r_u32(address & 0xFFFFFFFC);
            uint32 color_shift = (address & 3) * 8;
            value = lower >> color_shift;
            if (color_shift) value |= upper << (32 - color_shift);
        } else {
            memcpy(&value, color.host_pointer, sizeof(value));
        }
        uint32 target = model + 0x18;
        uint32 shift = (3 - ((target + 3) & 3)) * 8;
        uint32 mask = 0xffffffff >> shift;
        uint32 previous = r_u32((target + 3) & ~3u);
        w_u32((target + 3) & ~3u, (previous & ~mask) | (value >> shift));
        shift = (target & 3) * 8;
        mask = 0xffffffff << shift;
        previous = r_u32(target & ~3u);
        w_u32(target & ~3u, (previous & ~mask) | (value << shift));
    } else {
        w_u8(model + 0x1a, 0x80);
        w_u8(model + 0x19, 0x80);
        w_u8(model + 0x18, 0x80);
    }
    mode = r_u32(model + 0x14);
    if (mode == 1 || mode == 3) w_u8(model + 0x1c, 1);
    sequences = r_u32(source + 0x10);
    pointer = source + 0x28;
    w_u32(source + 0x14, pointer);
    pointer += sequences << 2;
    w_u32(model + 0x4f4, pointer);
    vertices = r_u32(source);
    normals = r_u32(source + 4);
    faces = r_u32(source + 8);
    w_u32(source + 0x18, pointer);
    pointer += vertices << 3;
    w_u32(source + 0x1c, pointer);
    pointer += normals << 3;
    w_u32(source + 0x20, pointer);
    pointer += faces * 36;
    w_u32(source + 0x24, pointer);
    if (has_parameters) {
        uint32 offset = 0, destination = model + 0x248;
        do {
            uint32 first, second, third, fourth;
            if (parameters.kind == XPORT_MEMORY_REF_GUEST) {
                first = r_u32(parameters.guest_address + offset);
                second = r_u32(parameters.guest_address + offset + 4);
                third = r_u32(parameters.guest_address + offset + 8);
                fourth = r_u32(parameters.guest_address + offset + 12);
            } else {
                const uint8 *bytes = (const uint8 *)parameters.host_pointer + offset;
                memcpy(&first, bytes, sizeof(first));
                memcpy(&second, bytes + 4, sizeof(second));
                memcpy(&third, bytes + 8, sizeof(third));
                memcpy(&fourth, bytes + 12, sizeof(fourth));
            }
            w_u32(destination, first);
            w_u32(destination + 4, second);
            w_u32(destination + 8, third);
            w_u32(destination + 12, fourth);
            offset += 16;
            destination += 16;
        } while (offset != 160);
    } else {
        w_u16(model + 0x2a8, 0xf000);
        w_u16(model + 0x2c4, 0x1000);
        w_u16(model + 0x2ca, 0x1000);
        w_u16(model + 0x2d0, 0x1000);
        w_u16(model + 0x2a4, 0);
        w_u16(model + 0x2a6, 0);
        w_u8(model + 0x2e4, 0x80);
        w_u8(model + 0x2e5, 0x80);
        w_u8(model + 0x2e6, 0x80);
    }
    if ((sint32)shell_model_build_packets(model, source, flags, color) < 0) goto free_model;
    w_u32(model + 0x68, r_u32(source + 0x24));
    w_u32(model + 0x70, r_u32(source));
    w_u32(model + 0x6c, r_u32(source + 0x1c));
    sequences = r_u32(source + 0x10);
    data = r_u32(model + 0x68);
    index = 0;
    while ((sint32)index < (sint32)sequences) {
        uint32 frame_index = 0;
        sint32 frame_count;
        sequence = shell_sub_80053150(model);
        if (!sequence) {
            w_u32(0x8007BB4C, -7);
            goto release_sequences;
        }
        w_u32(sequence + 8, index);
        frame_count = r_s32(r_u32(source + 0x14) + index * 4);
        while ((sint32)frame_index < frame_count) {
            uint32 stride;
            frame = shell_sub_80052FE8(sequence);
            if (!frame) {
                w_u32(0x8007BB4C, -6);
                goto release_sequences;
            }
            w_u32(frame + 8, frame_index);
            ++frame_index;
            w_u32(frame + 0x0c, data);
            stride = r_u32(model + 0x70) << 3;
            frame_count = r_s32(r_u32(source + 0x14) + index * 4);
            data += stride;
        }
        sequences = r_u32(source + 0x10);
        ++index;
    }
    sequence = r_u32(model);
    w_u32(model + 8, sequence);
    frame = r_u32(sequence + 0x0c);
    data = r_u32(frame + 0x0c);
    {
        uint32 upper = r_u32((data + 3) & ~3u);
        uint32 lower = r_u32(data & ~3u);
        uint32 second_upper = r_u32((data + 7) & ~3u);
        uint32 second_lower = r_u32((data + 4) & ~3u);
        uint32 shift = (data & 3) * 8;
        uint32 first = lower >> shift;
        uint32 second = second_lower >> shift;
        if (shift) {
            first |= upper << (32 - shift);
            second |= second_upper << (32 - shift);
        }
        minimum[0] = maximum[0] = (sint16)first;
        minimum[1] = maximum[1] = (sint16)(first >> 16);
        minimum[2] = maximum[2] = (sint16)second;
    }
    sequence = r_u32(model);
    frame = r_u32(sequence + 0x0c);
    while (frame) {
        sint32 vertex_count = r_s32(model + 0x70);
        data = r_u32(frame + 0x0c);
        index = 0;
        while ((sint32)index < vertex_count) {
            for (axis = 0; axis < 3; ++axis) {
                sint32 value = r_s16(data + axis * 2);
                uint16 bits = r_u16(data + axis * 2);
                if (value < minimum[axis]) minimum[axis] = (sint16)bits;
            }
            for (axis = 0; axis < 3; ++axis) {
                sint32 value = r_s16(data + axis * 2);
                uint16 bits = r_u16(data + axis * 2);
                if (maximum[axis] < value) maximum[axis] = (sint16)bits;
            }
            ++index;
            vertex_count = r_s32(model + 0x70);
            data += 8;
        }
        frame = r_u32(frame + 4);
    }
    for (corner = 0; corner < 8; ++corner) {
        static const uint8 selections[8][3] = {{0,0,0},{1,0,0},{1,0,1},{0,0,1},{0,1,0},{1,1,0},{1,1,1},{0,1,1}};
        for (axis = 0; axis < 3; ++axis) {
            if (corner == 7 && axis == 2) break;
            w_u16(model + 0x88 + corner * 8 + axis * 2, selections[corner][axis] ? maximum[axis] : minimum[axis]);
        }
    }
    w_u32(model + 0x4dc, 1);
    mode = r_u32(model + 0x14);
    w_u32(model + 0x4e0, 0);
    w_u32(model + 0x4e4, 0);
    w_u32(model + 0x4e8, 2);
    w_u16(model + 0xc4, maximum[2]);
    if (mode - 5 < 2) {
        uint32 lookup = sub_80036BF0(r_u32(source) << 2);
        uint32 output, vertex = 0, normal = 0;
        sint32 vertex_count;
        if (!lookup) {
            w_u32(0x8007BB4C, -3);
            goto release_buffers;
        }
        output = sub_80036BF0(r_u32(source) << 3);
        if (!output) {
            w_u32(0x8007BB4C, -3);
            /* original lookup can leak here; TODO: separate repair */
            goto release_lookup;
        }
        w_u32(model + 0x78, output);
        vertices = r_u32(source);
        w_u32(model + 0x74, lookup);
        w_u32(model + 0x7c, vertices);
        vertex_count = r_s32(source);
        while ((sint32)vertex < vertex_count) {
            uint32 matches[64], slots[64], count = 0, face = 0, slot;
            sint16 normal_indices[64];
            sint32 face_count = r_s32(model + 0x38);
            VECTOR average = {0}, normalized = {0};
            pointer = r_u32(model + 0x34);
            while ((sint32)face < face_count) {
                for (slot = 0; slot < 3; ++slot) {
                    if (r_s16(pointer + 0x40 + slot * 2) == (sint32)vertex) {
                        if (count == 64) {
                            w_u32(0x8007BB4C, -10);
                            goto release_normals;
                        }
                        matches[count] = pointer;
                        normal_indices[count] = (sint16)r_u16(pointer + 0x46);
                        slots[count] = slot;
                        ++count;
                    }
                }
                ++face;
                face_count = r_s32(model + 0x38);
                pointer += 0x54;
            }
            for (index = 0; index < count; ++index) {
                uint32 normal_offset = (uint32)normal_indices[index] << 3;
                average.vx += r_s16(r_u32(model + 0x6c) + normal_offset);
                average.vy += r_s16(r_u32(model + 0x6c) + normal_offset + 2);
                average.vz += r_s16(r_u32(model + 0x6c) + normal_offset + 4);
            }
            if (!count) abort();
            average.vx /= (sint32)count;
            average.vy /= (sint32)count;
            average.vz /= (sint32)count;
            VectorNormal(&average, &normalized);
            w_u16(r_u32(model + 0x78) + normal * 8, normalized.vx);
            w_u16(r_u32(model + 0x78) + normal * 8 + 2, normalized.vy);
            w_u16(r_u32(model + 0x78) + normal * 8 + 4, normalized.vz);
            for (index = 0; index < count; ++index)
                w_u16(matches[index] + slots[index] * 2 + 0x4c, normal);
            ++vertex;
            vertex_count = r_s32(source);
            ++normal;
        }
    }
    return model;
release_normals:
    shell_sub_80045328(r_u32(model + 0x78));
release_lookup:
    shell_sub_80045328(r_u32(model + 0x74));
    goto release_buffers;
release_sequences:
    shell_sub_80053314(model);
release_buffers:
    shell_sub_80045328(r_u32(model + 0x84));
    shell_sub_80045328(r_u32(model + 0x24));
    shell_sub_80045328(r_u32(model + 0x2c));
    shell_sub_80045328(r_u32(model + 0x34));
    shell_sub_80045328(r_u32(model + 0x3c));
    /* original cleanup omits mode4 and some sequences; TODO: separate repair */
free_model:
    /* original packet failure frees only the root; TODO: separate repair */
    shell_sub_80045328(model);
    return 0;
}

uint32 sub_80051EF4(uint32 source, uint32 parameters, uint32 flags, uint32 color, uint32 depth_bias, uint32 enabled)
{
    FUNCTION_MARKER(0x80051EF4, "SHELL.BIN");
    return shell_model_create_refs_native(source, xport_guest_ref(parameters), flags, xport_guest_ref(color), depth_bias, enabled);
}

void shell_sub_8003C30C(uint32 first, uint32 second, sint32 duration, uint32 output)
{
    float start[3], end[3], divisor, delta;
    uint32 axis, bits;
    FUNCTION_MARKER(0x8003C30C, "SHELL.BIN");
    for (axis = 0; axis < 3; ++axis) start[axis] = __floatsisf(r_s32(first + axis * 4));
    for (axis = 0; axis < 3; ++axis) end[axis] = __floatsisf(r_s32(second + axis * 4));
    if (duration < 1) {
        for (axis = 0; axis < 3; ++axis) w_u32(output + axis * 4, 0);
        return;
    }
    /* sdk TODO: subtraction remains the permitted fail-fast boundary */
    bits = draft_missing_call(0x8001D3F0, psx_float_bits(end[0]), psx_float_bits(start[0]));
    delta = psx_float_value(bits);
    divisor = __floatsisf(duration);
    delta = __divsf3(delta, divisor);
    w_u32(output, __fixsfsi(delta));
    for (axis = 1; axis < 3; ++axis) {
        bits = draft_missing_call(0x8001D3F0, psx_float_bits(end[axis]), psx_float_bits(start[axis]));
        delta = __divsf3(psx_float_value(bits), divisor);
        w_u32(output + axis * 4, __fixsfsi(delta));
    }
}

void shell_sub_8003C448(uint32 first, uint32 second, sint32 duration, uint32 output)
{
    float delta, divisor;
    sint32 difference;
    FUNCTION_MARKER(0x8003C448, "SHELL.BIN");
    if (duration < 1) { w_u32(output, 0); return; }
    difference = second - first;
    delta = __floatsisf(difference);
    divisor = __floatsisf(duration);
    delta = __divsf3(delta, divisor);
    w_u32(output, __fixsfsi(delta));
}

sint32 shell_sub_8003C110(uint32 animation)
{
    uint32 model, next_model, count, storage, frame, next, tail, axis, sequence, value;
    uint32 first_value, second_value;
    sint32 index, selected, maximum, duration;
    FUNCTION_MARKER(0x8003C110, "SHELL.BIN");
    if (!animation) return -2;
    model = r_u32(animation + 0x54);
    if (!model) return -5;
    frame = r_u32(animation + 0x40);
    tail = r_u32(animation + 0x44);
    if (frame == tail) return -6;
    if (r_u8(animation + 0x60)) {
        count = r_u32(model + 0x4F0);
        storage = sub_80036BF0(count * 40);
        model = r_u32(animation + 0x54);
        w_u32(animation + 0x64, storage);
        count = r_u32(model + 0x4F0);
        next_model = r_u32(animation + 0x54);
        storage += count * 8;
        w_u32(animation + 0x68, storage);
        count = r_u32(next_model + 0x4F0);
        w_u8(animation + 0x60, 0);
        w_u32(animation + 0x6C, storage + count * 16);
    }
    for (frame = r_u32(animation + 0x40); frame; frame = r_u32(frame + 4)) {
        next = r_u32(frame + 4);
        if (!next) next = r_u32(animation + 0x40);
        for (axis = 0; axis < 16; ++axis)
            shell_sub_8003C30C(frame + 0x18 + axis * 16, next + 0x18 + axis * 16,
                r_s32(frame + 0x348), frame + 0x230 + axis * 16);
        for (axis = 0; axis < 3; ++axis) {
            first_value = r_u32(frame + 0x118 + axis * 4);
            second_value = r_u32(next + 0x118 + axis * 4);
            duration = r_s32(frame + 0x348);
            shell_sub_8003C448(first_value, second_value, duration, frame + 0x330 + axis * 4);
        }
    }
    w_u8(animation + 0x58, 1);
    frame = r_u32(animation + 0x48);
    model = r_u32(animation + 0x54);
    selected = r_s32(frame + 0x14);
    if (model) {
        value = r_u32(model + 0xC) - 1;
        maximum = value;
        if (selected <= maximum) {
            sequence = r_u32(model);
            for (index = 0; index < selected; ++index) sequence = r_u32(sequence + 4);
            value = r_u32(model + 0x4E0);
            w_u32(model + 8, sequence);
            w_u8(model + 0x10, 0);
            w_u32(model + 0x4E4, value);
            w_u32(sequence + 0x14, r_u32(sequence + 0xC));
        }
    }
    return 0;
}

void shell_sub_8004DD9C(void)
{
    FUNCTION_MARKER(0x8004DD9Cu, "SHELL.BIN");
    draft_missing_call(0x800158AC, (uint32)0x8007BA98, (uint32)0, (uint32)128);
    w_u8(0x8007BA98u, 255u); w_u8(0x8007BA99u, 255u); w_u8(0x8007BA9Au, 255u);
    w_u32(0x8007BB14u, 1u); w_u8(0x8007BA9Cu, 0u); w_u8(0x8007BA9Du, 0u); w_u8(0x8007BA9Eu, 0u);
    w_u32(0x8007BAC4u, r_u32(0x8007BA8Cu)); w_u8(0x8007BA88u, 0u);
}

static uint32 shell_title_image(uint32 group, uint32 index)
{
    uint32 image;
    if (!group || (sint32)(r_u32(group + 128u) - 1u) < (sint32)index) return 0u;
    for (image = r_u32(group + 120u); image; image = r_u32(image + 208u))
        if (r_u32(image + 216u) == index) return image;
    return 0u;
}

void shell_sub_8005A1EC(uint32 screen)
{
    uint32 group = r_u32(screen + 0x40), data = r_u32(screen + 0x50);
    uint32 image, selected, variant, item, next, enabled;
    FUNCTION_MARKER(0x8005A1EC, "SHELL.BIN");
    image = shell_title_image(group, 3);
    selected = r_u32(r_u32(screen + 0x1C) + 0x38);
    next = r_u32(image + 0xD0);
    w_u8(image + 0x39, selected == 6);
    w_u8(next + 0x39, selected != 6);
    variant = r_u32(0x8007BBA8);
    if (variant == 1) {
        image = shell_title_image(group, 6);
        selected = r_u32(r_u32(screen + 0x1C) + 0x38);
        w_u8(image + 0x39, selected != 2);
    } else if (variant == 2) {
        image = shell_title_image(group, 5);
        selected = r_u32(r_u32(screen + 0x1C) + 0x38);
        next = r_u32(image + 0xD0);
        w_u8(image + 0x39, selected == 5);
        w_u8(next + 0x39, selected != 5);
    } else {
        abort();
    }
    selected = r_u32(r_u32(screen + 0x1C) + 0x38);
    item = r_u32(screen + 0x34);
    enabled = selected < 2;
    for (; item != 0; item = r_u32(item + 0x88))
        w_u32(r_u32(item + 0x58) + 0x50, enabled);
    shell_sub_8004E1B8(data, 0);
}

void shell_sub_8004E1B8(uint32 data, uint32 mode)
{
    uint32 screen = r_u32(data + 8u), delay;
    FUNCTION_MARKER(0x8004E1B8u, "SHELL.BIN");
    draft_missing_call(0x8004BDB4u, screen);
    draft_missing_call(0x8004C51Cu, screen, mode);
    draft_missing_call(0x8004BF74u, screen);
    if (!r_u8(0x8007BB10u)) {
        w_u32(0x8007BA94u, 8u); w_u8(0x8007BA88u, 0u);
    } else {
        delay = r_u32(0x8007BA94u) - 1u; w_u32(0x8007BA94u, delay);
        if ((sint32)delay < 0) { w_u8(0x8007BA88u, 1u); w_u32(0x8007BA94u, (uint32)-1); }
    }
    if (r_s32(data + 16u) < 1 && !r_u8(0x8007BB10u))
        w_u8(0x8007BB10u, draft_missing_call(0x8004DE8Cu, 0x8007BA98u));
}

uint32 shell_sub_8004BDB4(uint32 screen)
{
    uint32 group = r_u32(screen + 64), item, media, result;
    FUNCTION_MARKER(0x8004BDB4u, "SHELL.BIN");
    if (!screen) return (uint32)-2;
    if (r_u32(screen + 68)) draft_missing_call(0x8004BEEC, screen);
    if (!group) return 1u;
    if (r_u32(group + 160)) {
        draft_missing_call(0x800158AC, (uint32)0x8007BB5C, (uint32)0, (uint32)40);
        media = r_u32(group + 160);
        draft_missing_call(0x800154EC, (uint32)0x8007BB5C, media + 36, (uint32)40);
        media = r_u32(group + 160);
        w_u32(0x8007BB6C, r_u32(media + 28));
        media = r_u32(group + 160);
        w_u8(0x8007BB59, r_u8(media + 32) != 0);
        media = r_u32(group + 160);
        result = native_play_movie_original(media);
        return (sint32)result < 0 ? (uint32)-9 : 0;
    }
    for (item = r_u32(group + 120u); item; item = r_u32(item + 208u))
        draft_missing_call(0x8004CFB4u, item, 1u);
    for (item = r_u32(group + 144u); item; item = r_u32(item + 312u))
        draft_missing_call(0x8004D508u, item);
    return 0u;
}

void shell_sub_8004D694(uint32 color)
{
    uint32 count, limit, reverse, value, red, green, blue;
    uint32 green_value, green_delta, blue_value, blue_delta;
    FUNCTION_MARKER(0x8004D694, "SHELL.BIN");
    if (r_u8(0x8007BA78) || r_s32(color + 0x2C) <= 0)
    {
        value = r_u32(color);
        w_u32(color + 8, value);
        return;
    }
    if (!r_u32(color + 0x30))
    {
        reverse = r_u8(color + 0x34);
        draft_missing_call(0x8004D794, color,
            reverse ? color + 4 : color, reverse ? color : color + 4);
        reverse = r_u8(color + 0x34);
        w_u8(color + 0x34, reverse == 0);
    }
    red = r_u16(color + 0x0E);
    green = r_u16(color + 0x12);
    value = r_u32(color + 0x0C);
    value += r_u32(color + 0x1C);
    blue = r_u16(color + 0x16);
    w_u32(color + 0x0C, value);
    green_value = r_u32(color + 0x10);
    w_u8(color + 8, red);
    green_delta = r_u32(color + 0x20);
    blue_value = r_u32(color + 0x14);
    w_u8(color + 9, green);
    blue_delta = r_u32(color + 0x24);
    w_u8(color + 10, blue);
    w_u32(color + 0x10, green_value + green_delta);
    count = r_u32(color + 0x30);
    w_u32(color + 0x14, blue_value + blue_delta);
    limit = r_u32(color + 0x2C);
    ++count;
    w_u32(color + 0x30, count);
    if (count == limit) w_u32(color + 0x30, 0);
}

void shell_sub_8004CFB4(uint32 image, uint32 mode)
{
    static const uint8 rotation[4] = {2, 0, 3, 1};
    uint32 buffer, resource, texture, rotated, packet, vertex, uv, channel;
    uint32 width_address, height_address, x, y, size, color, depth;
    uint32 context, order, packet_word, order_word;
    FUNCTION_MARKER(0x8004CFB4, "SHELL.BIN");
    buffer = r_u8(0x8007BF90);
    if (!image || r_u8(image + 0x39)) return;
    resource = r_u32(image + 0x1C);
    if (!resource) return;
    rotated = r_u8(image + 0x36);
    texture = r_u32(resource);
    packet = image + buffer * 40 + 0x3C;
    for (vertex = 0; vertex < 4; ++vertex)
    {
        uv = rotated ? rotation[vertex] : vertex;
        w_u8(packet + 12 + vertex * 8, r_u8(texture + 52 + uv * 2));
        w_u8(packet + 13 + vertex * 8, r_u8(texture + 53 + uv * 2));
    }
    if (r_u8(image + 0x37))
    {
        width_address = image + 0x32;
        height_address = image + 0x34;
    }
    else
    {
        width_address = texture + (rotated ? 0x24 : 0x20);
        height_address = texture + (rotated ? 0x20 : 0x24);
    }
    w_u16(packet + 8, r_u16(image + 0x2E));
    w_u16(packet + 10, r_u16(image + 0x30));
    x = r_u16(image + 0x2E);
    size = r_u16(width_address);
    w_u16(packet + 16, x + size - 1);
    w_u16(packet + 18, r_u16(image + 0x30));
    w_u16(packet + 24, r_u16(image + 0x2E));
    y = r_u16(image + 0x30);
    size = r_u16(height_address);
    w_u16(packet + 26, y + size - 1);
    x = r_u16(image + 0x2E);
    size = r_u16(width_address);
    w_u16(packet + 32, x + size - 1);
    y = r_u16(image + 0x30);
    size = r_u16(height_address);
    w_u16(packet + 34, y + size - 1);
    w_u8(packet + 3, 9);
    w_u8(packet + 7, 0x2C);
    w_u8(packet + 7, r_u8(image + 0x8C) ? 0x2E : 0x2C);
    if (mode == 1)
    {
        shell_sub_8004D694(image + 0x90);
        color = image + 0x98;
    }
    else color = image + (mode == 0 ? 0x90 : 0x94);
    for (channel = 0; channel < 3; ++channel)
        w_u8(packet + 4 + channel, r_u8(color + channel));
    w_u16(packet + 22, r_u16(texture + 0x32));
    w_u16(packet + 14, r_u16(texture + 0x30));
    depth = r_u32(image + 0xC8);
    if ((sint32)depth < 0)
    {
        w_u32(image + 0xC8, 0);
        depth = r_u32(image + 0xC8);
    }
    if ((sint32)depth >= 1536) w_u32(image + 0xC8, 1535);
    context = r_u32(0x8007BF4C);
    depth = r_u32(image + 0xC8);
    order = r_u32(context + 0x74) + depth * 4;
    packet_word = r_u32(packet);
    order_word = r_u32(order);
    w_u32(packet, (packet_word & 0xFF000000) | (order_word & 0x00FFFFFF));
    context = r_u32(0x8007BF4C);
    depth = r_u32(image + 0xC8);
    order = r_u32(context + 0x74) + depth * 4;
    order_word = r_u32(order);
    w_u32(order, (order_word & 0xFF000000) | (packet & 0x00FFFFFF));
}

void shell_sub_8004D508(uint32 widget)
{
    uint32 x, y, model, type, offset;
    uint32 transform[4];
    sint32 offset_x, offset_y;
    FUNCTION_MARKER(0x8004D508u, "SHELL.BIN");
    if (r_u8(widget + 300u)) return;
    x = r_u32(widget + 80u);
    if (x == 0x7FFFFFFFu) x = r_u32(0x8007BF70u);
    y = r_u32(widget + 84u);
    if (y == 0x7FFFFFFFu) y = r_u32(0x8007BF74u);
    SetGeomOffset((sint32)x, (sint32)y);
    model = r_u32(widget + 64u);
    if (model) {
        if (r_u32(model + 20u) == 2u) {
            w_u8(model + 24, r_u8(widget + 112));
            model = r_u32(widget + 64);
            w_u8(model + 25, r_u8(widget + 112));
            model = r_u32(widget + 64);
            w_u8(model + 26, r_u8(widget + 112));
        }
        if (r_u32(widget + 256u) != 4096u || r_u32(widget + 260u) != 4096u || r_u32(widget + 264u) != 4096u) {
            model = r_u32(widget + 64u); w_u8(model + 656u, 1u);
            for (offset = 0; offset < 4; ++offset) transform[offset] = r_u32(widget + 256 + offset * 4);
            for (offset = 0; offset < 4; ++offset) w_u32(model + 660 + offset * 4, transform[offset]);
        }
        model = r_u32(widget + 64u);
        if (r_u32(model + 20u) - 5u < 2u) draft_missing_call(0x80055CF8u, model);
        type = r_u32(model + 20u);
        if (type == 1u || type == 3u || type == 4u) draft_missing_call(0x80063A3Cu, model + 584u);
        draft_missing_call(0x80063AA8u, model + 584u);
        draft_missing_call(0x80053C8Cu, model, 2u);
    }
    offset_x = r_s32(0x8007BF70);
    offset_y = r_s32(0x8007BF74);
    SetGeomOffset(offset_x, offset_y);
}

void shell_sub_8004C710(uint32 group, uint32 mode)
{
    uint32 item;
    FUNCTION_MARKER(0x8004C710u, "SHELL.BIN");
    if (!group) return;
    item = r_u32(group + 112u); if (item) shell_sub_8004CFB4(item, mode);
    item = r_u32(group + 116u); if (item) shell_sub_8004CFB4(item, mode);
    item = r_u32(group + 136u); if (item) shell_sub_8004D508(item);
    item = r_u32(group + 140u); if (item) shell_sub_8004D508(item);
}

uint32 shell_sub_8004C51C(uint32 screen, uint32 override)
{
    static const uint32 handlers[15] = {
        0x8004C710u, 0x8004C7A0u, 0x8004C860u, 0x8004C710u, 0x8004C948u,
        0x8004CA40u, 0x8004C710u, 0x8004CAF4u, 0x8004CBC0u, 0x8004CCACu,
        0x8004CD58u, 0x8004CDECu, 0x8004CE68u, 0x8004CEC8u, 0x8004CF44u
    };
    uint32 group, mode, active;
    FUNCTION_MARKER(0x8004C51Cu, "SHELL.BIN");
    if (!screen || override >= 16u) return (uint32)-2;
    if (override == 4u) {
        group = r_u32(screen + 28u);
        if (!r_u8(group + 80u)) shell_sub_8004C710(group, 1u);
        return 0u;
    }
    for (group = r_u32(screen + 32u); group; group = r_u32(group + 180u)) {
        active = group == r_u32(screen + 28u) || r_u8(group + 88u);
        mode = override ? override : r_u32(group + 84u);
        if (r_u8(group + 80u)) continue;
        if (mode < 1u || mode > 15u) return (uint32)-10;
        if (mode == 7u) active = 1u;
        if (handlers[mode - 1u] == 0x8004C710u) shell_sub_8004C710(group, active);
        else draft_missing_call(handlers[mode - 1u], group, active);
    }
    return 0u;
}

void shell_sub_8004CAF4(uint32 group)
{
    uint32 item;
    FUNCTION_MARKER(0x8004CAF4u, "SHELL.BIN");
    if (!group || group != r_u32(r_u32(group + 184u) + 28u)) return;
    item = r_u32(group + 112u); if (item) shell_sub_8004CFB4(item, 1u);
    for (item = r_u32(group + 120u); item; item = r_u32(item + 208u))
        if (item == r_u32(group + 116u)) shell_sub_8004CFB4(item, 1u);
    for (item = r_u32(group + 144u); item; item = r_u32(item + 312u))
        if (item == r_u32(group + 140u)) shell_sub_8004D508(item);
}

uint32 shell_sub_8004BF74(uint32 screen)
{
    uint32 item, animation, source, model, frame, index, type, sequence, sequence_time;
    uint32 parameters[40], transform[4], value;
    sint32 selected, offset_x, offset_y;
    FUNCTION_MARKER(0x8004BF74u, "SHELL.BIN");
    if (!screen) return (uint32)-2;
    item = r_u32(screen + 52u); if (!item) return 2u;
    for (; item; item = r_u32(item + 136u)) {
        if (r_u8(item + 108)) continue;
        animation = r_u32(item + 88);
        if (!animation) continue;
        draft_missing_call(0x8003C4ACu, animation);
        model = r_u32(item + 96u);
        if (!model || !r_u8(item + 110u)) continue;
        source = r_u32(item + 92u);
        for (index = 0u; index < 40u; ++index) parameters[index] = r_u32(source + 584u + index * 4u);
        model = r_u32(item + 96);
        for (index = 0u; index < 40u; ++index) w_u32(model + 584u + index * 4u, parameters[index]);
        model = r_u32(item + 96);
        w_u8(model + 656u, 1u);
        model = r_u32(item + 96);
        for (index = 0; index < 4; ++index) transform[index] = r_u32(item + 112 + index * 4);
        for (index = 0; index < 4; ++index) w_u32(model + 660 + index * 4, transform[index]);
        source = r_u32(item + 92);
        model = r_u32(item + 96);
        value = r_u8(source + 1272);
        w_u8(model + 1272, value);
        source = r_u32(item + 92);
        model = r_u32(item + 96);
        value = r_u32(source + 1276);
        w_u32(model + 1276, value);
        frame = r_u32(r_u32(item + 88u) + 72u);
        if (!r_u32(frame + 836u)) {
            model = r_u32(item + 96u);
            selected = r_s32(frame + 20u);
            if (model && selected <= (sint32)(r_u32(model + 12u) - 1u)) {
                sequence = r_u32(model);
                for (index = 0u; (sint32)index < selected; ++index) sequence = r_u32(sequence + 4u);
                sequence_time = r_u32(model + 1248);
                w_u32(model + 8, sequence);
                w_u8(model + 16, 0);
                w_u32(model + 1252, sequence_time);
                w_u32(sequence + 20, r_u32(sequence + 12));
            }
        }
        frame = r_u32(r_u32(item + 88u) + 72u);
        offset_x = r_s16(frame + 550);
        offset_y = r_s16(frame + 554);
        SetGeomOffset(offset_x, offset_y);
        model = r_u32(item + 96u);
        if (r_u32(model + 20u) - 5u < 2u) draft_missing_call(0x80055CF8u, model);
        type = r_u32(model + 20u);
        if (type == 1u || type == 3u || type == 4u) draft_missing_call(0x80063A3Cu, model + 584u);
        draft_missing_call(0x80063AA8u, model + 584u); draft_missing_call(0x80053C8Cu, model, 1u);
        offset_x = r_s32(0x8007BF70);
        offset_y = r_s32(0x8007BF74);
        SetGeomOffset(offset_x, offset_y);
    }
    return 0u;
}

void shell_sub_80063A3C(uint32 parameters)
{
    MATRIX rotation = {0}, light = {0};
    uint8 red, green, blue;
    FUNCTION_MARKER(0x80063A3C, "SHELL.BIN");
    RotMatrix((SVECTOR *)psx_addr(parameters + 0x40, 8), &rotation);
    MulMatrix0((MATRIX *)psx_addr(parameters + 0x5C, 20), &rotation, &light);
    SetLightMatrix(&light);
    SetColorMatrix((MATRIX *)psx_addr(parameters + 0x7C, 20));
    red = r_u8(parameters + 0x9C);
    green = r_u8(parameters + 0x9D);
    blue = r_u8(parameters + 0x9E);
    SetBackColor(red, green, blue);
}

void shell_sub_80063AA8(uint32 parameters)
{
    MATRIX *model, *camera;
    VECTOR negative = {0}, translated = {0}, result = {0};
    uint16 m00, m01, m02, m10, m11, m12, m20, m21, m22;
    uint8 scaled, widescreen;
    uint32 multiplier;
    sint32 divisor, product, q0, q1, q2;
    FUNCTION_MARKER(0x80063AA8, "SHELL.BIN");
    scaled = r_u8(parameters + 0x48);
    model = (MATRIX *)psx_addr(parameters, 20);
    RotMatrix((SVECTOR *)psx_addr(parameters + 0x40, 8), model);
    if (scaled) ScaleMatrix(model, (VECTOR *)psx_addr(parameters + 0x4C, 12));
    camera = (MATRIX *)psx_addr(0x8007E6F0, sizeof(MATRIX));
    RotMatrix((SVECTOR *)psx_addr(0x8007E730, 8), camera);
    m00 = r_u16(0x8007E6F0);
    m01 = r_u16(0x8007E6F2);
    m10 = r_u16(0x8007E6F6);
    m11 = r_u16(0x8007E6F8);
    m12 = r_u16(0x8007E6FA);
    m02 = r_u16(0x8007E6F4);
    m21 = r_u16(0x8007E6FE);
    w_u16(0x8007E738, m02 + m00 + m01);
    w_u16(0x8007E73A, m12 + m10 + m11);
    m20 = r_u16(0x8007E6FC);
    m22 = r_u16(0x8007E700);
    widescreen = r_u8(0x8007BF7C);
    w_u16(0x8007E73C, m22 + m20 + m21);
    if (widescreen) {
        multiplier = r_u32(0x8007BF80);
        product = (sint32)((sint16)m10 * multiplier);
        divisor = r_s32(0x8007BF84);
        if (!divisor || (divisor == -1 && product == (-2147483647 - 1))) abort();
        q0 = product / divisor;
        product = (sint32)((sint16)m11 * multiplier);
        if (divisor == -1 && product == (-2147483647 - 1)) abort();
        q1 = product / divisor;
        product = (sint32)((sint16)m12 * multiplier);
        if (divisor == -1 && product == (-2147483647 - 1)) abort();
        q2 = product / divisor;
        w_u16(0x8007E6F6, q0);
        w_u16(0x8007E6F8, q1);
        w_u16(0x8007E6FA, q2);
    }
    negative.vx = (sint32)(0 - r_u32(0x8007E720));
    negative.vy = (sint32)(0 - r_u32(0x8007E724));
    negative.vz = (sint32)(0 - r_u32(0x8007E728));
    ApplyMatrixLV(camera, &negative, &translated);
    ApplyMatrixLV(camera, (VECTOR *)psx_addr(parameters + 0x30, 12), &result);
    w_u32(0x8007E710, (uint32)translated.vx + (uint32)result.vx);
    w_u32(0x8007E714, (uint32)translated.vy + (uint32)result.vy);
    w_u32(0x8007E718, (uint32)translated.vz + (uint32)result.vz);
    MulMatrix0(camera, model, camera);
    TransMatrix(camera, (VECTOR *)psx_addr(0x8007E710, 12));
    SetRotMatrix(camera);
    SetTransMatrix(camera);
}

void shell_sub_8003CCEC(uint32 model, uint32 frame_parameters, uint32 alternate)
{
    uint32 axis, row, column, bank = alternate ? 112u : 0u;
    sint32 offset_x, offset_y, shade;
    FUNCTION_MARKER(0x8003CCECu, "SHELL.BIN");
    for (axis = 0u; axis < 3u; ++axis)
        w_u32(model + 632u + axis * 4u, r_s16(frame_parameters + 226u + axis * 4u));
    for (axis = 0u; axis < 3u; ++axis)
        w_u16(model + 648u + axis * 2u, r_u16(frame_parameters + 242u + axis * 4u));
    offset_x = r_s16(frame_parameters + 258u);
    offset_y = r_s16(frame_parameters + 262u);
    SetGeomOffset(offset_x, offset_y);
    w_u8(model + 656u, 1u);
    shade = r_s16(frame_parameters + 266u);
    w_u32(model + 668u, shade);
    w_u32(model + 664u, shade);
    w_u32(model + 660u, shade);
    for (axis = 0u; axis < 3u; ++axis)
        w_u8(model + 740u + axis, (uint8)r_u16(frame_parameters + bank + 2u + axis * 4u));
    for (row = 0u; row < 3u; ++row)
        for (column = 0u; column < 3u; ++column)
            w_u16(model + 676u + row * 6u + column * 2u,
                0u - (uint32)r_s16(frame_parameters + bank + 18u + row * 16u + column * 4u));
    for (row = 0u; row < 3u; ++row)
        for (column = 0u; column < 3u; ++column)
            w_u16(model + 708u + column * 6u + row * 2u,
                r_u16(frame_parameters + bank + 66u + row * 16u + column * 4u));
}

sint32 shell_sub_8003C4AC(uint32 animation)
{
    uint32 model, frame, next, sequence, callback, root, descriptor;
    uint32 saved[4], row, axis, a, b, c, d, value, destination, source;
    uint32 start, source_vertices, target, accum, steps, output, byte_count, shift, publish = 0;
    uint32 target_x, target_y, target_z;
    sint32 elapsed, duration, selected, maximum, index, count, difference, event;
    sint32 geom_x, geom_y;
    uint8 scaled;
    FUNCTION_MARKER(0x8003C4AC, "SHELL.BIN");
    if (!animation) return -2;
    model = r_u32(animation + 0x54);
    if (!model) return -5;
    if (!r_u8(animation + 0x58)) return -7;
    scaled = r_u8(model + 0x290);
    for (row = 0; row < 4; ++row) saved[row] = r_u32(model + 0x294 + row * 4);
    frame = r_u32(animation + 0x48);
    value = r_u32(animation + 0x50);
    shell_sub_8003CCEC(model, frame + 0x124, value);
    frame = r_u32(animation + 0x48);
    value = r_u32(frame + 0x344);
    w_u32(frame + 0x344, value + 1);
    frame = r_u32(animation + 0x48);
    elapsed = r_s32(frame + 0x344);
    duration = r_s32(frame + 0x348);
    if (duration < elapsed) {
        w_u32(frame + 0x344, 0);
        frame = r_u32(animation + 0x48);
        for (row = 0; row < 16; ++row) {
            source = frame + 0x18 + row * 16;
            destination = frame + 0x124 + row * 16;
            a = r_u32(source);
            b = r_u32(source + 4);
            c = r_u32(source + 8);
            d = r_u32(source + 12);
            w_u32(destination, a);
            w_u32(destination + 4, b);
            w_u32(destination + 8, c);
            w_u32(destination + 12, d);
        }
        a = r_u32(frame + 0x118);
        b = r_u32(frame + 0x11C);
        c = r_u32(frame + 0x120);
        w_u32(frame + 0x224, a);
        w_u32(frame + 0x228, b);
        w_u32(frame + 0x22C, c);
        frame = r_u32(animation + 0x48);
        next = r_u32(frame + 4);
        w_u32(animation + 0x48, next);
        if (!next) w_u32(animation + 0x48, r_u32(animation + 0x40));
        frame = r_u32(animation + 0x48);
        selected = r_s32(frame + 0x14);
        if (model) {
            value = r_u32(model + 0xC) - 1;
            maximum = value;
            if (selected <= maximum) {
                sequence = r_u32(model);
                for (index = 0; index < selected; ++index) sequence = r_u32(sequence + 4);
                value = r_u32(model + 0x4E0);
                w_u32(model + 8, sequence);
                w_u8(model + 0x10, 0);
                w_u32(model + 0x4E4, value);
                w_u32(sequence + 0x14, r_u32(sequence + 0xC));
            }
        }
        callback = r_u32(animation + 0x5C);
        if (callback) {
            frame = r_u32(animation + 0x48);
            event = r_s32(frame + 0x33C);
            if (event > 0) {
                value = r_u32(frame + 0x340);
                if (callback == 0x8004E290u) sub_8004E290(event);
                else draft_indirect_call(callback, (uint32)event, value);
            }
        }
        frame = r_u32(animation + 0x48);
        if (r_u32(frame + 0x10) == 1) {
            next = r_u32(frame + 4);
            start = r_u32(model + 0x4F4);
            source_vertices = start;
            if (!next) next = r_u32(animation + 0x40);
            root = r_u32(animation + 0x54);
            sequence = r_u32(root);
            value = r_u32(next + 0x14);
            while (sequence) {
                if (r_u32(sequence + 8) == value) break;
                sequence = r_u32(sequence + 4);
            }
            accum = r_u32(animation + 0x68);
            descriptor = r_u32(sequence + 0xC);
            steps = r_u32(animation + 0x6C);
            target = r_u32(descriptor + 0xC);
            frame = r_u32(animation + 0x48);
            count = r_s32(model + 0x4F0);
            shift = r_u32(frame + 0x34C) & 31;
            for (index = 0; index < count; ++index) {
                value = r_s16(start);
                w_u32(accum, value << 16);
                value = r_s16(start + 2);
                w_u32(accum + 4, value << 16);
                value = r_s16(start + 4);
                w_u32(accum + 8, value << 16);
                target_x = r_s16(target);
                target_y = r_s16(target + 2);
                target_z = r_s16(target + 4);
                target_x <<= 16;
                target_y <<= 16;
                target_z <<= 16;
                difference = target_x - r_u32(accum);
                w_u32(steps, difference >> shift);
                difference = target_y - r_u32(accum + 4);
                w_u32(steps + 4, difference >> shift);
                difference = target_z - r_u32(accum + 8);
                w_u32(steps + 8, difference >> shift);
                start += 8;
                target += 8;
                accum += 16;
                steps += 16;
            }
            byte_count = r_u32(model + 0x4F0) << 3;
            output = r_u32(animation + 0x64);
            draft_missing_call(0x800154EC, output, source_vertices, byte_count);
            publish = 1;
        }
    } else {
        for (row = 0; row < 16; ++row) {
            destination = frame + 0x124 + row * 16;
            source = frame + 0x230 + row * 16;
            for (axis = 0; axis < 3; ++axis) {
                a = r_u32(destination + axis * 4);
                b = r_u32(source + axis * 4);
                w_u32(destination + axis * 4, a + b);
            }
        }
        frame = r_u32(animation + 0x48);
        for (axis = 0; axis < 3; ++axis) {
            a = r_u32(frame + 0x224 + axis * 4);
            b = r_u32(frame + 0x330 + axis * 4);
            w_u32(frame + 0x224 + axis * 4, a + b);
        }
        frame = r_u32(animation + 0x48);
        if (r_u32(frame + 0x10) == 1) {
            accum = r_u32(animation + 0x68);
            steps = r_u32(animation + 0x6C);
            count = r_s32(model + 0x4F0);
            output = r_u32(animation + 0x64);
            index = 0;
            if (count > 0) {
                do {
                    for (axis = 0; axis < 3; ++axis) {
                        a = r_u32(accum + axis * 4);
                        b = r_u32(steps + axis * 4);
                        w_u32(accum + axis * 4, a + b);
                    }
                    w_u16(output, r_s16(accum + 2));
                    w_u16(output + 2, r_s16(accum + 6));
                    w_u16(output + 4, r_s16(accum + 10));
                    accum += 16;
                    steps += 16;
                    output += 8;
                    ++index;
                    count = r_s32(model + 0x4F0);
                } while (index < count);
            }
            publish = 1;
        }
    }
    if (publish) {
        frame = r_u32(animation + 0x48);
        if (r_u32(frame + 0x10) == 1) {
            w_u8(model + 0x4F8, 1);
            w_u32(model + 0x4FC, r_u32(animation + 0x64));
        } else {
            w_u8(model + 0x4F8, 0);
        }
    } else {
        w_u8(model + 0x4F8, 0);
    }
    if (r_u32(model + 0x14) - 5 < 2) sub_80055CF8(model);
    value = r_u32(model + 0x14);
    if (value == 1 || value == 3 || value == 4) shell_sub_80063A3C(model + 0x248);
    shell_sub_80063AA8(model + 0x248);
    shell_sub_80053C8C(model, 1);
    geom_x = r_s32(0x8007BF70);
    geom_y = r_s32(0x8007BF74);
    SetGeomOffset(geom_x, geom_y);
    w_u8(model + 0x290, scaled);
    for (row = 0; row < 4; ++row) w_u32(model + 0x294 + row * 4, saved[row]);
    return 0;
}
