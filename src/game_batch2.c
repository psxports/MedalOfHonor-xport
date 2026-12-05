#include "game_shell_signatures.h"
#include "batch.h"
#include "xport_trace.h"
#include "psx.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

uint32 shell_sub_80053418(uint32 model);

/* inline COP2 uses the shared GTE register bank */
static void shell_renderer_load_vector(uint32 vertex, uint32 slot)
{
    xport_gte_write_data(slot * 2u, r_u32(vertex));
    xport_gte_write_data(slot * 2u + 1u, r_u32(vertex + 4u));
}

static uint32 shell_renderer_flag(void)
{
    return xport_gte_read_control(31u);
}

static uint32 shell_renderer_project(uint32 vertex, uint32 *xy, uint32 *projection, uint32 *flag)
{
    sint32 screen, depth_cue, status;
    sint32 depth = RotTransPers(draft_guest_pointer(vertex, 8u),
        &screen, &depth_cue, &status);
    *xy = screen;
    *projection = depth_cue;
    *flag = status;
    return depth;
}

static void shell_renderer_link(uint32 packet, uint32 ordering_entry)
{
    uint32 header = r_u32(packet);
    uint32 previous = r_u32(ordering_entry);
    w_u32(packet, (header & 0xFF000000u) | (previous & 0xFFFFFFu));
    previous = r_u32(ordering_entry);
    w_u32(ordering_entry, (previous & 0xFF000000u) | (packet & 0xFFFFFFu));
}

static uint32 shell_renderer_outside(uint32 packet, uint32 xy_stride)
{
    sint32 first = r_s16(packet + 10u);
    sint32 second = r_s16(packet + 10u + xy_stride);
    sint32 third = r_s16(packet + 10u + xy_stride * 2u);
    if (first < 0 && second < 0 && third < 0) return 1u;
    first = r_s16(packet + 10u);
    third = r_s16(packet + 10u + xy_stride * 2u);
    second = r_s16(packet + 10u + xy_stride);
    if (first > 239 && second > 239 && third > 239) return 1u;
    first = r_s16(packet + 8u);
    second = r_s16(packet + 8u + xy_stride);
    third = r_s16(packet + 8u + xy_stride * 2u);
    if (first < 0 && second < 0 && third < 0) return 1u;
    first = r_s16(packet + 8u);
    third = r_s16(packet + 8u + xy_stride * 2u);
    second = r_s16(packet + 8u + xy_stride);
    return first > 511 && second > 511 && third > 511;
}

static void shell_renderer_store_rgb(uint32 destination, uint32 color)
{
    w_u8(destination, color);
    w_u8(destination + 1u, color >> 8);
    w_u8(destination + 2u, color >> 16);
}

uint32 shell_sub_80053C8C(uint32 model, uint32 flags)
{
    static const uint32 fields[7] = {36u, 44u, 52u, 60u, 68u, 52u, 52u};
    static const uint32 strides[7] = {52u, 68u, 84u, 140u, 148u, 84u, 84u};
    static const uint32 indices[7] = {40u, 56u, 64u, 128u, 128u, 64u, 64u};
    static const uint32 sizes[7] = {20u, 28u, 32u, 40u, 40u, 32u, 32u};
    static const uint32 xy_strides[7] = {4u, 8u, 8u, 12u, 12u, 8u, 8u};
    uint32 alternate, buffer, ordering = 0u, field, type, depth_bias;
    uint32 block, vertices, normal_base = 0u, secondary = 0u;
    uint32 sequence, frame, face, vertex, plane, packet, flag, clip, depth;
    uint32 addresses[3], normals[3], uv[3], colors[3], entry, projection;
    uint32 u_offset = 0u, v_offset = 0u;
    sint16 vertex_index[3], normal_index[3];
    PSX_RECT disabled_window;
    FUNCTION_MARKER(0x80053C8Cu, "SHELL.BIN");
    alternate = r_u8(model + 0x4D8u);
    buffer = r_u8(0x8007BF90u);
    if (alternate != 0u)
        ordering = r_u32(r_u32(0x8007BF4Cu) + 0x70u);
    if (ordering == 0u)
        ordering = r_u32(r_u32(0x8007BF4Cu) + 0x74u);
    for (field = 0x24u; field <= 0x44u; field += 8u) {
        if (r_u32(model + field) != 0u) {
            uint32 total = r_u32(0x8007BB3Cu);
            uint32 count = r_u32(model + field + 4u);
            w_u32(0x8007BB3Cu, total + count);
        }
    }
    if (r_u8(model + 0x4ECu) == 0u) {
        for (plane = 0u; plane < 4u; ++plane) {
            uint32 visible = 0u;
            for (vertex = 0u; vertex < 8u; ++vertex) {
                uint32 xy;
                depth = shell_renderer_project(model + 0x88u + vertex * 8u,
                    &xy, &projection, &flag);
                if (depth < 1249u && (sint32)flag >= 0) {
                    sint32 coordinate;
                    if (plane == 0u) coordinate = (sint16)(xy >> 16);
                    else if (plane == 1u) coordinate = 511 - (sint16)xy;
                    else if (plane == 2u) coordinate = 239 - (sint16)(xy >> 16);
                    else coordinate = (sint16)xy;
                    if (coordinate >= 0) { visible = 1u; break; }
                }
            }
            if (visible == 0u) return 1u;
        }
    }
    depth_bias = r_u32(model + 0x4D4u);
    shell_sub_80053418(model);
    type = r_u32(model + 0x14u);
    if (type <= 6u) {
        field = fields[type];
        if (type == 4u) {
            uint32 accumulator, delta, mask;
            sint16 old_vertical;
            memset(&disabled_window, 0, sizeof(disabled_window));
            accumulator = r_u32(model + 0x4Cu);
            block = r_u32(model + 0x44u);
            mask = r_u8(model + 0x5Cu);
            delta = r_u32(model + 0x54u);
            u_offset = mask & (accumulator >> 16);
            old_vertical = r_s16(model + 0x52u);
            w_u32(model + 0x4Cu, accumulator + delta);
            accumulator = r_u32(model + 0x50u);
            delta = r_u32(model + 0x58u);
            sequence = r_u32(model + 8u);
            w_u32(model + 0x50u, accumulator + delta);
            frame = r_u32(sequence + 0x14u);
            mask = r_u8(model + 0x5Du);
            vertices = r_u32(frame + 0xCu);
            v_offset = mask & (uint32)old_vertical;
            normal_base = r_u32(model + 0x6Cu);
            w_u32(model + 0x4F4u, vertices);
            if (r_u8(model + 0x4F8u) != 0u)
                vertices = r_u32(model + 0x4FCu);
        } else {
            if (type == 6u) {
                block = r_u32(model + 0x34u);
                sequence = r_u32(model + 8u);
                secondary = r_u32(model + 0x84u);
                frame = r_u32(sequence + 0x14u);
                vertices = r_u32(frame + 0xCu);
            } else if (type == 2u || type == 5u) {
                sequence = r_u32(model + 8u);
                block = r_u32(model + 0x34u);
                frame = r_u32(sequence + 0x14u);
                vertices = r_u32(frame + 0xCu);
            } else {
                sequence = r_u32(model + 8u);
                frame = r_u32(sequence + 0x14u);
                block = r_u32(model + field);
                vertices = r_u32(frame + 0xCu);
                if (type == 1u || type == 3u)
                    normal_base = r_u32(model + 0x6Cu);
            }
            if (type == 3u) {
                uint32 override = r_u8(model + 0x4F8u);
                w_u32(model + 0x4F4u, vertices);
                if (override != 0u) vertices = r_u32(model + 0x4FCu);
            } else {
                w_u32(model + 0x4F4u, vertices);
            }
        }
        for (face = 0u; (sint32)face < r_s32(model + field + 4u); ++face) {
            for (vertex = 0u; vertex < 3u; ++vertex)
                vertex_index[vertex] = r_s16(block + indices[type] + vertex * 2u);
            if (type == 1u || type == 3u || type == 4u)
                for (vertex = 0u; vertex < 3u; ++vertex)
                    normal_index[vertex] = r_s16(block + indices[type] + 6u + vertex * 2u);
            for (vertex = 0u; vertex < 3u; ++vertex) {
                addresses[vertex] = vertices + (uint32)vertex_index[vertex] * 8u;
                if (type == 1u || type == 3u || type == 4u)
                    normals[vertex] = normal_base + (uint32)normal_index[vertex] * 8u;
            }
            packet = block + buffer * sizes[type];
            if (type == 3u || type == 4u) packet += 0x30u;
            if (type == 2u && (flags & 2u) != 0u)
                for (vertex = 0u; vertex < 3u; ++vertex)
                    w_u8(packet + 4u + vertex, r_u8(model + 0x18u + vertex));
            for (vertex = 0u; vertex < 3u; ++vertex)
                shell_renderer_load_vector(addresses[vertex], vertex);
            xport_gte_execute(0x280030u);
            flag = shell_renderer_flag();
            xport_gte_execute(0x1400006u);
            clip = xport_gte_read_data(24u);
            for (vertex = 0u; vertex < 3u; ++vertex)
                w_u32(packet + 8u + vertex * xy_strides[type], xport_gte_read_data(12u + vertex));
            projection = xport_gte_read_data(8u);
            xport_gte_execute(0x158002Du);
            depth = xport_gte_read_data(7u);
            if (depth >= 1249u || (sint32)flag < 0 || (sint32)clip <= 0) goto rejected;
            if (type == 1u || type == 3u || type == 4u) {
                for (vertex = 0u; vertex < 3u; ++vertex)
                    shell_renderer_load_vector(normals[vertex], vertex);
                xport_gte_write_data(6u, r_u32(model + 0x18u));
                xport_gte_execute(0x118043Fu);
            }
            if (shell_renderer_outside(packet, xy_strides[type]) != 0u) goto rejected;
            entry = ordering + depth * 4u - depth_bias * 4u + 0x400u;
            if (type == 5u || type == 6u) {
                for (vertex = 0u; vertex < 3u; ++vertex) {
                    sint16 index = r_s16(block + 0x4Cu + vertex * 2u);
                    uint32 base = r_u32(model + 0x74u);
                    uv[vertex] = base + (uint32)index * 4u;
                }
                if (type == 6u) {
                    uint32 scratch = secondary + buffer * 32u;
                    shell_renderer_link(packet, entry);
                    for (vertex = 0u; vertex < 3u; ++vertex) {
                        w_u16(scratch + 8u + vertex * 8u, r_u16(packet + 8u + vertex * 8u));
                        w_u16(scratch + 10u + vertex * 8u, r_u16(packet + 10u + vertex * 8u));
                    }
                    for (vertex = 0u; vertex < 3u; ++vertex) {
                        w_u8(scratch + 12u + vertex * 8u, r_u8(uv[vertex]));
                        w_u8(scratch + 13u + vertex * 8u, r_u8(uv[vertex] + 1u));
                    }
                    shell_renderer_link(scratch, entry - 4u);
                } else {
                    for (vertex = 0u; vertex < 3u; ++vertex) {
                        w_u8(packet + 12u + vertex * 8u, r_u8(uv[vertex]));
                        w_u8(packet + 13u + vertex * 8u, r_u8(uv[vertex] + 1u));
                    }
                    shell_renderer_link(packet, entry);
                }
            } else if (type == 4u) {
                uint32 window = block + buffer * 12u;
                SetTexWindow(draft_guest_pointer(window + 24u, 12u), &disabled_window);
                shell_renderer_link(window + 24u, entry);
                for (vertex = 0u; vertex < 3u; ++vertex) {
                    w_u8(packet + 12u + vertex * 12u, r_u8(block + 140u + vertex) + u_offset);
                    w_u8(packet + 13u + vertex * 12u, r_u8(block + 143u + vertex) + v_offset);
                }
                shell_renderer_link(packet, entry);
                SetTexWindow(draft_guest_pointer(window, 12u),
                    draft_guest_pointer(model + 0x5Eu, 8u));
                shell_renderer_link(window, entry);
                for (vertex = 0u; vertex < 3u; ++vertex)
                    colors[vertex] = xport_gte_read_data(20u + vertex);
                for (vertex = 0u; vertex < 3u; ++vertex)
                    shell_renderer_store_rgb(packet + 4u + vertex * 12u, colors[vertex]);
            } else {
                shell_renderer_link(packet, entry);
                if (type == 1u || type == 3u) {
                    for (vertex = 0u; vertex < 3u; ++vertex)
                        colors[vertex] = xport_gte_read_data(20u + vertex);
                    for (vertex = 0u; vertex < 3u; ++vertex)
                        shell_renderer_store_rgb(packet + 4u + vertex * xy_strides[type], colors[vertex]);
                }
            }
            block += strides[type];
            if (type == 6u) secondary += 84u;
            continue;
rejected:
            w_u32(0x8007BB38u, r_u32(0x8007BB38u) + 1u);
            block += strides[type];
            if (type == 6u) secondary += 84u;
        }
        if (r_u8(0x8007BB45u) != 0u)
            draft_missing_call(0x80055A08u, model, ordering);
        if (type == 1u || type == 3u || type == 4u)
            if (r_u8(0x8007BB44u) != 0u)
                draft_missing_call(0x80055A00u, model, ordering);
    }
    if (r_u8(model + 0x4F8u) == 0u) {
        uint32 accumulator = r_u32(model + 0x4E4u);
        uint32 step = r_u32(model + 0x4E8u);
        sint32 limit;
        accumulator += step;
        w_u32(model + 0x4E4u, accumulator);
        limit = r_s32(model + 0x4DCu);
        w_u8(model + 0x10u, 0u);
        if (limit < (sint32)accumulator) {
            uint32 reset = r_u32(model + 0x4E0u);
            sequence = r_u32(model + 8u);
            w_u32(model + 0x4E4u, reset);
            frame = r_u32(sequence + 0x14u);
            frame = r_u32(frame + 4u);
            w_u32(sequence + 0x14u, frame);
            sequence = r_u32(model + 8u);
            if (r_u32(sequence + 0x14u) != 0u) return 0u;
            frame = r_u32(sequence + 0xCu);
            w_u32(sequence + 0x14u, frame);
            w_u8(model + 0x10u, 1u);
        }
    }
    return 0u;
}

static uint32 shell_title_name_equal(uint32 left, uint32 right, const char *host_name)
{
    uint32 index = 0, equal = 1;
    uint8 left_byte, right_byte;
    if (left == 0 || (right == 0 && host_name == NULL)) return 0;
    while (r_u8(left + index) != 0) {
        left_byte = draft_missing_call(0x8001E2AC, (uint32)r_u8(left + index));
        right_byte = draft_missing_call(0x8001E2AC,
            host_name ? (uint32)(uint8)host_name[index] : (uint32)r_u8(right + index));
        if (left_byte != right_byte) {
            equal = 0;
            break;
        }
        ++index;
    }
    right_byte = host_name ? (uint8)host_name[index] : r_u8(right + index);
    return equal && right_byte == 0;
}

uint32 shell_title_find_screen(uint32 name, const char *host_name)
{
    uint32 screen = r_u32(0x8007BA6Cu);
    while (screen) {
        if (shell_title_name_equal(screen, name, host_name)) return screen;
        screen = r_u32(screen + 128u);
    }
    return 0u;
}

static void shell_title_play_sample(uint32 sound, uint32 sample)
{
    uint32 voice, table, bank, left, right, rate, variation;
    if (sound == 0) {
        w_u32(0x8007C218, 0xFFFFFFFE);
        return;
    }
    voice = shell_sub_8006349C();
    table = r_u32(sound + 0xC);
    w_u32(0x8007C374, voice);
    w_u32(table + sample * 4, voice);
    bank = (uint32)r_s16(sound);
    left = r_u8(sound + 0x10);
    right = r_u8(sound + 0x11);
    rate = r_u32(sound + 4);
    variation = r_u32(sound + 8);
    shell_sub_80063510(bank, (sint32)sample, voice, left, right, rate, variation);
}

void shell_sub_80059030(uint32 screen, uint32 result)
{
    uint32 data = r_u32(screen + 0x50), item, target, selected, mission;
    uint32 sample, saved_rate, index, pointer, count, delay_second, delay_third;
    sint32 random_value;
    char movie_name[64];
    FUNCTION_MARKER(0x80059030, "SHELL.BIN");
    if (r_u8(0x8007BBC4) != 0) {
        if (r_u8(0x8007C22C + r_u32(0x8007BBCC)) != 1 || r_s32(0x8007BBC8) >= 41) {
            w_u8(0x8007BBC4, 0);
            draft_missing_call(0x8004DE14);
        }
        w_u32(0x8007BBC8, r_u32(0x8007BBC8) + 1);
    }
    if (r_u8(0x8007BB10) == 0) return;
    if (r_u32(0x8007BB14) == 2) {
        uint32 voice = r_u32(0x8007BBC0);
        w_u8(0x8007C378 + voice, 1);
        draft_missing_call(0x8001E42C, (uint32)(sint32)(sint16)voice, (uint32)0, (uint32)0);
        w_u32(data + 0x14, r_u32(screen + 0x1C));
        item = r_u32(screen + 0x34);
        w_u8(screen + 0x75, 1);
        while (item != 0) {
            draft_missing_call(0x8003CA30, r_u32(item + 0x58));
            item = r_u32(item + 0x88);
        }
        if (r_u8(0x8007BBB1) != 0) {
            (void)r_u8(0x8007BBB0);
            target = shell_title_find_screen(0x8003A7B0, NULL);
            w_u32(0x8007BA68, target);
            w_u8(0x8007BBB0, r_u8(0x8007BBB0) == 0);
            return;
        }
        if (r_u8(0x8007BBB8) != 0) {
            w_u32(0x8007BA68, shell_title_find_screen(0x8003A7C0, NULL));
            return;
        }
        memset(movie_name, 0, sizeof(movie_name));
        selected = r_u32(screen + 0x1C);
        index = r_u32(selected + 0x38);
        if (index == 3) {
            mission = r_u32(0x80038674);
            if (mission == 6) w_u32(0x80038674, 7);
            mission = r_u32(0x80038674);
            snprintf(movie_name, sizeof(movie_name),
                (const char *)draft_guest_pointer(0x8003A7C8, 12), (sint32)(mission + 1));
            w_u32(0x8007BA68, shell_title_find_screen(0, movie_name));
            w_u8(0x8007BFD0, 1);
            return;
        }
        if (index >= 2) {
            w_u32(0x8007BA68, r_u32(selected + 0x3C));
            return;
        }
        mission = r_u32(0x80038674);
        if (r_u32(0x80038D94 + mission * 12) == 0) {
            if (mission == 6) w_u32(0x80038674, 7);
            mission = r_u32(0x80038674);
            snprintf(movie_name, sizeof(movie_name),
                (const char *)draft_guest_pointer(0x8003A7C8, 12), (sint32)(mission + 1));
            w_u32(0x8007BA68, shell_title_find_screen(0, movie_name));
            w_u8(0x8007BFD0, 0);
        } else {
            w_u32(0x8007BA68, shell_title_find_screen(0x8003A7D4, NULL));
        }
        draft_missing_call(0x80062108, (uint32)1);
        return;
    }
    if (r_s16(0x8007BBBA) < 1) {
        random_value = (sint32)draft_missing_call(0x8001552C);
        sample = random_value % 2 + 1;
        shell_title_play_sample(r_u32(data), sample);
        random_value = (sint32)draft_missing_call(0x8001552C);
        w_u16(0x8007BBBA, random_value % 300 + 150);
    } else if (r_s16(0x8007BBBE) < 1) {
        random_value = (sint32)draft_missing_call(0x8001552C);
        sample = random_value % 2 + 8;
        saved_rate = r_u32(r_u32(data) + 4);
        random_value = (sint32)draft_missing_call(0x8001552C);
        w_u32(r_u32(data) + 4, random_value % 49152 + 49152);
        shell_title_play_sample(r_u32(data), sample);
        random_value = (sint32)draft_missing_call(0x8001552C);
        w_u32(r_u32(data) + 4, saved_rate);
        w_u16(0x8007BBBE, random_value % 300 + 150);
    } else if (r_s16(0x8007BBBC) < 1) {
        shell_title_play_sample(r_u32(data), 0);
        random_value = (sint32)draft_missing_call(0x8001552C);
        w_u16(0x8007BBBC, random_value % 300 + 150);
    }
    w_u16(0x8007BBBA, r_u16(0x8007BBBA) - 1);
    delay_second = r_u16(0x8007BBBE);
    delay_third = r_u16(0x8007BBBC);
    w_u16(0x8007BBBE, delay_second - 1);
    w_u16(0x8007BBBC, delay_third - 1);
    if (result == 5) {
        w_u8(0x8007BBB8, 1);
        draft_missing_call(0x8004DE14);
    }
    if (result == 10) {
        draft_missing_call(0x8004DE14);
        return;
    }
    if (result == 2) {
        static const uint32 names[4] = {0x8003A7DC, 0x8003A7E8, 0x8003A7F4, 0x8003A7FC};
        static const uint32 samples[4] = {10, 25, 30, 40};
        for (index = 0; index < 4; ++index) {
            selected = r_u32(screen + 0x1C);
            target = r_u32(selected + 0x3C);
            if (shell_title_name_equal(target, names[index], NULL)) break;
        }
        if (index < 4) {
            draft_missing_call(0x8004DE14);
            shell_title_play_sample(r_u32(data), samples[index]);
        } else if (r_u32(r_u32(screen + 0x1C) + 0x38) == 3) {
            random_value = (sint32)draft_missing_call(0x8001552C);
            w_u8(0x8007BBC4, 1);
            w_u32(0x8007BBC8, 0);
            shell_title_play_sample(r_u32(data), random_value % 3 + 50);
            w_u32(0x8007BBCC, r_u32(0x8007C374));
        } else {
            draft_missing_call(0x8004DE14);
            shell_title_play_sample(r_u32(data), 6);
        }
    }
    if ((result == 3 || result == 4) && screen != 0) {
        uint32 head_offset = result == 3 ? 0x24 : 0x20;
        uint32 link_offset = result == 3 ? 0xB0 : 0xB4;
        if (r_u32(screen + head_offset) == 0) return;
        count = r_u32(screen + 0x28);
        selected = r_u32(screen + 0x1C);
        index = 0;
        if ((sint32)count <= 0) return;
        do {
            selected = r_u32(selected + link_offset);
            if (selected == 0) selected = r_u32(screen + head_offset);
            ++index;
            if (r_u8(selected + 0x51) == 0) {
                pointer = r_u32(screen + 0x2C);
                w_u32(screen + 0x1C, selected);
                if (pointer != 0) w_u32(pointer, r_u32(selected + 0x38));
                break;
            }
            count = r_u32(screen + 0x28);
        } while ((sint32)index < (sint32)count);
    }
}

void shell_sub_80062108(uint32 mode)
{
    uint32 mission, variant, group, index;
    FUNCTION_MARKER(0x80062108u, "SHELL.BIN");
    w_u32(0x80039D1Cu, mode);
    if (mode != 3u) {
        if (mode == 2u) {
            variant = r_u32(0x80039C74);
            w_u32(0x80038660u, 11u);
            w_u32(0x80038664u, variant);
            w_u32(0x80039D20u, r_u32(0x80039C58u));
        } else {
            mission = r_u32(0x80038674u);
            if (mission == 6u) w_u32(0x80038674u, 7u);
            mission = r_u32(0x80038674);
            w_u32(0x80039C88u, mission);
            variant = r_u32(0x80038D94u + mission * 12u);
            w_u32(0x80039C84u, variant);
            w_u32(0x80038664u, variant);
            if (mission == 7u && variant == 2u) {
                w_u32(0x80038664u, 3u);
                for (index = 0u; index < 32u; index += 16u) {
                    uint32 words[4], word;
                    for (word = 0u; word < 4u; ++word) words[word] = r_u32(0x80038C60u + index + word * 4u);
                    for (word = 0u; word < 4u; ++word) w_u32(0x80038C84u + index + word * 4u, words[word]);
                }
                w_u32(0x80038CA4u, r_u32(0x80038C80u));
            }
            mission = r_u32(0x80038674u);
            group = r_u32(0x80038D90u + mission * 12u);
            variant = r_u32(0x80038664u);
            w_u32(0x80038660u, group);
            if (r_s16(0x80038772u + group * 152u + variant * 36u) == -1)
                w_u32(0x800386A4u, r_u32(0x800386A4u) & 3u);
        }
    }
    for (index = 0u; index < 13u; ++index) {
        w_u16(0x80038D5Eu + index * 4u, 0u);
        w_u16(0x80038D5Cu + index * 4u, 0xFFFFu);
    }
    for (index = 0u; index < 6u; ++index) w_u8(0x80038D4Cu + index, 0u);
    w_u32(0x80038D58u, 0u);
    w_u32(0x80038D54u, 0u);
}

uint32 shell_sub_8004BAF0(uint32 screen)
{
    uint32 field, group, image, widget, texture, model;
    FUNCTION_MARKER(0x8004BAF0u, "SHELL.BIN");
    if (!screen) return (uint32)-2;
    for (field = 64u; field <= 68u; field += 4u) {
        group = r_u32(screen + field);
        image = group ? r_u32(group + 120u) : 0u;
        while (image) {
            texture = r_u32(image + 28u);
            if (texture) {
                if (shell_sub_8003D890(texture) < 0) return (uint32)-4;
                w_u32(image + 28u, 0u);
            }
            image = r_u32(image + 208u);
        }
    }
    for (field = 64u; field <= 68u; field += 4u) {
        group = r_u32(screen + field);
        widget = group ? r_u32(group + 144u) : 0u;
        while (widget) {
            model = r_u32(widget + 64u);
            if (model) {
                /* TODO Link the model destructor supplied by the cleanup cluster */
                draft_missing_call(0x80053358u, model);
                w_u32(widget + 64u, 0u);
            }
            texture = r_u32(widget + 56u);
            if (texture) { shell_sub_8003D890(texture); w_u32(widget + 56u, 0u); }
            texture = r_u32(widget + 60u);
            if (texture) { shell_sub_8003D890(texture); w_u32(widget + 60u, 0u); }
            widget = r_u32(widget + 312u);
        }
    }
    return 0u;
}

static uint32 shell_brief_group(uint32 screen, uint32 wanted)
{
    uint32 group;
    if (!screen || (sint32)(r_u32(screen + 40u) - 1u) < (sint32)wanted) return 0u;
    group = r_u32(screen + 32u);
    while (group && r_u32(group + 56u) != wanted) group = r_u32(group + 180u);
    return group;
}

static uint32 shell_brief_image(uint32 group, uint32 wanted)
{
    uint32 image;
    if (!group || (sint32)(r_u32(group + 128u) - 1u) < (sint32)wanted) return 0u;
    image = r_u32(group + 120u);
    while (image && r_u32(image + 216u) != wanted) image = r_u32(image + 208u);
    return image;
}

void shell_sub_8003F068(uint32 screen)
{
    static const uint32 image_indices[3] = {0u, 2u, 1u};
    uint32 panel, position, group, image, mission, level, format, length;
    char filename[64];
    FUNCTION_MARKER(0x8003F068u, "SHELL.BIN");
    for (panel = 0u; panel < 3u; ++panel) {
        group = shell_brief_group(screen, panel);
        for (position = 0u; position < 3u; ++position) {
            image = shell_brief_image(group, image_indices[position]);
            mission = r_u32(0x80038674u);
            format = 0x80039E98u + (panel * 3u + position) * 24u;
            level = r_u32(0x80038D94u + mission * 12u);
            snprintf(filename, sizeof(filename), (const char *)draft_guest_pointer(format, 24u),
                (sint32)(mission + 1u), (sint32)(level + 1u));
            length = (uint32)strlen(filename) + 1u;
            if (image) memcpy(draft_guest_pointer(image, length), filename, length);
        }
    }
}

void shell_sub_8003EF24(uint32 screen)
{
    uint32 data, mission, level, selected;
    char filename[64];
    FUNCTION_MARKER(0x8003EF24u, "SHELL.BIN");
    mission = r_u32(0x80038674u);
    data = r_u32(screen + 80u);
    if (mission == 6u) w_u32(0x80038674u, 7u);
    mission = r_u32(0x80038674u);
    level = r_u32(0x80038D94u + mission * 12u);
    snprintf(filename, sizeof(filename), (const char *)draft_guest_pointer(0x80039E7Cu, 28u),
        (sint32)(mission + 1u), (sint32)(level + 1u));
    shell_sub_8003F068(screen);
    shell_load_screen_resource_host(data, filename);
    w_u8(0x8007A250u, 0u);
    selected = shell_brief_group(screen, 0u);
    w_u32(screen + 28u, selected);
}

void shell_sub_80060D1C(void)
{
    static const struct { uint32 format, value, kind; } settings[] = {
        {0x8003AB4Cu, 0x800385DBu, 1u}, {0x8003AB64u, 0x800386DCu, 2u},
        {0x8003AB74u, 0x8003864Cu, 0u}, {0x8003AB88u, 0x80038650u, 0u},
        {0x8003ABA0u, 0x80038654u, 0u}, {0x8003ABB8u, 0x80038660u, 0u},
        {0x8003ABC8u, 0x80038664u, 0u}, {0x8003ABD4u, 0x80038668u, 0u},
        {0x8003ABE0u, 0x800386A8u, 0u}, {0x8003ABFCu, 0x800386ACu, 0u},
        {0x8003AC14u, 0x800386B0u, 0u}, {0x8003AC2Cu, 0x800386BCu, 0u},
        {0x8003AC48u, 0x800386C0u, 0u}, {0x8003AC60u, 0x800386C4u, 0u},
        {0x8003AC78u, 0x800386D0u, 0u}, {0x8003AC8Cu, 0x800386D4u, 0u},
        {0x8003ACACu, 0x800386D8u, 0u}, {0x8003ACCCu, 0x800386DFu, 1u},
        {0x8003ACE8u, 0x800386E0u, 1u}, {0x8003AD08u, 0x800386E1u, 1u},
        {0x8003AD28u, 0x800386E2u, 1u}, {0x8003AD4Cu, 0x800386E3u, 1u},
        {0x8003AD70u, 0x800386E6u, 1u}, {0x8003AD94u, 0x800386E7u, 1u},
        {0x8003ADB8u, 0x800386EAu, 1u}, {0x8003ADD8u, 0x800386EBu, 1u},
        {0x8003ADF8u, 0x800386ECu, 1u}, {0x8003AE1Cu, 0x800386EDu, 1u},
        {0x8003AE40u, 0x800386F0u, 1u}, {0x8003AE64u, 0x800386F1u, 1u},
        {0x8003AE88u, 0x800386F4u, 1u}, {0x8003AEA4u, 0x800386F5u, 1u},
        {0x8003AEC4u, 0x800386F6u, 1u}, {0x8003AEE4u, 0x800386F7u, 1u},
        {0x8003AF08u, 0x800386F8u, 1u}, {0x8003AF2Cu, 0x800386FBu, 1u},
        {0x8003AF50u, 0x800386FCu, 1u}, {0x8003AF74u, 0x800386FFu, 1u},
        {0x8003AF94u, 0x80038700u, 1u}, {0x8003AFB4u, 0x80038701u, 1u},
        {0x8003AFD8u, 0x80038702u, 1u}, {0x8003AFFCu, 0x80038705u, 1u},
        {0x8003B020u, 0x80038706u, 1u}
    };
    PSX_RECT rectangle = {0, 0, 1024, 512};
    uint32 index, resource;
    uint8 red, green, blue;
    FUNCTION_MARKER(0x80060D1Cu, "SHELL.BIN");
    if (!r_u32(0x80038664u) || r_u32(0x80039D1Cu) == 2u) {
        red = 152u; green = 80u; blue = 32u;
    } else {
        red = 229u; green = 138u; blue = 65u;
    }
    w_u8(0x8007BFD6u, red); w_u8(0x80039D27u, red);
    w_u8(0x8007BFD7u, green); w_u8(0x80039D28u, green);
    w_u8(0x8007BFD8u, blue); w_u8(0x80039D29u, blue);
    ClearImage(&rectangle, 0u, 0u, 0u);
    DrawSync(0);
    resource = r_u32(0x8007C018);
    w_u8(0x8007C010, 0);
    w_u32(0x8007C020, 24);
    shell_sub_8003D890(resource);
    shell_sub_8003D890(r_u32(0x8007C01Cu));
    w_u32(0x8007C01Cu, 0u); w_u32(0x8007C018u, 0u);
    shell_sub_8006118C(0u);
    shell_sub_80063070(r_u32(0x8007BFB4));
    draft_missing_call(0x800630CCu);
    draft_missing_call(0x8005F5E4u, r_u32(0x8007BFBCu));
    shell_sub_8006118C(3u);
    draft_missing_call(0x800492D0u);
    draft_missing_call(0x80063124u);
    draft_missing_call(0x8001B574u);
    /* retain the GPU wait from the omitted card teardown */
    DrawSync(0);
    draft_missing_call(0x8001D180u);
    shell_sub_8006118C(3u);
    shell_sub_8003D890(r_u32(0x8007C018));
    resource = r_u32(0x8007C01C);
    w_u32(0x8007C018, 0);
    shell_sub_8003D890(resource);
    w_u32(0x8007C01C, 0);
    draft_missing_call(0x8005FB50u, 0u);
    draft_missing_call(0x8003D03Cu);
    draft_missing_call(0x80045234u);
    draft_missing_call(0x80015B28, (uint32)0x8003AAF4);
    draft_missing_call(0x80015B28, (uint32)0x8003AB20);
    for (index = 0u; index < sizeof(settings) / sizeof(settings[0]); ++index) {
        sint32 value;
        if (settings[index].kind == 0) value = r_s32(settings[index].value);
        else if (settings[index].kind == 1) value = r_u8(settings[index].value);
        else value = r_s8(settings[index].value);
        draft_missing_call(0x80015B28, settings[index].format, value);
    }
}

uint32 shell_sub_800496A0(uint32 group)
{
    uint32 owner, callback, child, object, previous, next;
    FUNCTION_MARKER(0x800496A0u, "SHELL.BIN");
    if (!group) return (uint32)-2;
    callback = r_u32(group + 68u);
    owner = r_u32(group + 184u);
    if (callback) draft_indirect_call(callback, group);
    while (r_u32(group + 100u)) {
        child = r_u32(group + 100u);
        if ((sint32)draft_missing_call(0x80049A6Cu, child) < 0) return (uint32)-4;
    }
    while (r_u32(group + 120u)) {
        child = r_u32(group + 120u);
        if ((sint32)draft_missing_call(0x80049B54u, child) < 0) return (uint32)-4;
    }
    while (r_u32(group + 144u)) {
        child = r_u32(group + 144u);
        if ((sint32)draft_missing_call(0x80049C60u, child) < 0) return (uint32)-4;
    }
    object = r_u32(group + 112u);
    if (object) {
        child = r_u32(object + 28u);
        if (child) shell_sub_8003D890(child);
        shell_sub_80045328(r_u32(group + 112u));
        w_u32(group + 112u, 0u);
    }
    object = r_u32(group + 136u);
    if (object) {
        child = r_u32(object + 64u);
        if (child) shell_sub_80053358(child);
        object = r_u32(group + 136u);
        child = r_u32(object + 56u);
        if (child) { shell_sub_8003D890(child); object = r_u32(group + 136u); }
        child = r_u32(object + 60u);
        if (child) shell_sub_8003D890(child);
        shell_sub_80045328(r_u32(group + 136u));
        w_u32(group + 136u, 0u);
    }
    previous = r_u32(group + 180u);
    if (previous) {
        w_u32(previous + 176u, r_u32(group + 176u));
        next = r_u32(group + 176u);
        if (!next) goto update_owner;
        w_u32(next + 180u, r_u32(group + 180u));
    }
    next = r_u32(group + 176u);
    if (next) {
        w_u32(next + 180u, r_u32(group + 180u));
        previous = r_u32(group + 180u);
        if (previous) w_u32(previous + 176u, r_u32(group + 176u));
    }
update_owner:
    if (r_u32(owner + 32u) == group) w_u32(owner + 32u, r_u32(group + 180u));
    if (r_u32(owner + 36u) == group) w_u32(owner + 36u, r_u32(group + 176u));
    shell_sub_80045328(group);
    w_u32(owner + 40u, r_u32(owner + 40u) - 1u);
    return 0u;
}

uint32 shell_sub_800498E8(uint32 item)
{
    uint32 owner, object, previous, next;
    FUNCTION_MARKER(0x800498E8u, "SHELL.BIN");
    if (!item) return (uint32)-2;
    object = r_u32(item + 100u);
    owner = r_u32(item + 140u);
    if (object) {
        if (shell_sub_8003D890(object) < 0) return (uint32)-4;
        w_u32(item + 100u, 0u);
    }
    object = r_u32(item + 104u);
    if (object) {
        if (shell_sub_8003D890(object) < 0) return (uint32)-4;
        w_u32(item + 104u, 0u);
    }
    object = r_u32(item + 92u);
    if (object) {
        if ((sint32)shell_sub_80053358(object) < 0) return (uint32)-4;
        w_u32(item + 92u, 0u);
    }
    object = r_u32(item + 88u);
    if (object) {
        /* TODO Link the animation destructor through the native dispatcher */
        if ((sint32)draft_missing_call(0x8003BE8Cu, object) < 0) return (uint32)-4;
        w_u32(item + 88u, 0u);
    }
    previous = r_u32(item + 136u);
    if (previous) {
        w_u32(previous + 132u, r_u32(item + 132u));
        next = r_u32(item + 132u);
        if (!next) goto update_owner;
        w_u32(next + 136u, r_u32(item + 136u));
    }
    next = r_u32(item + 132u);
    if (next) {
        w_u32(next + 136u, r_u32(item + 136u));
        previous = r_u32(item + 136u);
        if (previous) w_u32(previous + 132u, r_u32(item + 132u));
    }
update_owner:
    if (r_u32(owner + 52u) == item) w_u32(owner + 52u, r_u32(item + 136u));
    if (r_u32(owner + 56u) == item) w_u32(owner + 56u, r_u32(item + 132u));
    shell_sub_80045328(item);
    w_u32(owner + 60u, r_u32(owner + 60u) - 1u);
    return 0u;
}

sint32 shell_sub_8003C028(uint32 frame)
{
    uint32 owner, next, previous;
    FUNCTION_MARKER(0x8003C028, "SHELL.BIN");
    if (!frame) return -2;
    next = r_u32(frame + 0x4);
    owner = r_u32(frame + 0xc);
    if (next) {
        w_u32(next + 0x8, r_u32(frame + 0x8));
        previous = r_u32(frame + 0x8);
        if (!previous) goto update_owner;
        w_u32(previous + 0x4, r_u32(frame + 0x4));
    }
    previous = r_u32(frame + 0x8);
    if (previous) {
        w_u32(previous + 0x4, r_u32(frame + 0x4));
        next = r_u32(frame + 0x4);
        if (next) w_u32(next + 0x8, r_u32(frame + 0x8));
    }
update_owner:
    if (r_u32(owner + 0x40) == frame)
        w_u32(owner + 0x40, r_u32(frame + 0x4));
    if (r_u32(owner + 0x44) == frame)
        w_u32(owner + 0x44, r_u32(frame + 0x8));
    shell_sub_80045328(frame);
    w_u32(owner + 0x4c, r_u32(owner + 0x4c) - 1);
    return 0;
}

sint32 shell_sub_8003BE8C(uint32 animation)
{
    uint32 node;
    FUNCTION_MARKER(0x8003BE8C, "SHELL.BIN");
    if (!animation) return -2;
    while ((node = r_u32(animation + 0x40)) != 0)
        if (shell_sub_8003C028(node) < 0) return -4;
    shell_sub_80045328(animation);
    return 0;
}
