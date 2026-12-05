#include <stdlib.h>
#include <string.h>
#include "game_draft_signatures.h"
#include "xport_trace.h"
#include "psx.h"
#include "batch.h"
#include "psx_gpu.h"
#include "psx_spu.h"

void sub_8001874C(void)
{
    FUNCTION_MARKER(0x8001874C, "SLUS_009.74");
}

uint32 sub_8002B068(uint32 pattern, uint32 record)
{
    const char *native_pattern;
    void *native_record, *result;
    FUNCTION_MARKER(0x8002B068, "SLUS_009.74");
    native_pattern = (const char *)draft_guest_pointer(pattern, 1);
    native_record = draft_guest_pointer(record, 1);
    result = firstfile(native_pattern, native_record);
    return result ? draft_local_address(result, 1) : 0;
}

void sub_8002B758(void)
{
    FUNCTION_MARKER(0x8002B758, "SLUS_009.74");
    spu_vm_state()->release_offset = 0;
}

void sub_80024880(uint32 state, uint32 command, uint32 buffer, uint32 count)
{
    FUNCTION_MARKER(0x80024880, "SLUS_009.74");
    w_u8(state + 55, (uint8)command);
    w_u32(state + 44, buffer);
    w_u8(state + 54, (uint8)count);
}

uint32 sub_80025150(uint32 state)
{
    FUNCTION_MARKER(0x80025150, "SLUS_009.74");
    w_u8(state + 55, 69);
    w_u32(state + 44, 0);
    w_u8(state + 54, 0);
    return 69;
}

uint32 sub_800251C4(uint32 state)
{
    FUNCTION_MARKER(0x800251C4, "SLUS_009.74");
    w_u8(state + 55, 75);
    w_u32(state + 44, 0);
    w_u8(state + 54, 0);
    return 75;
}

uint32 sub_80028B90(uint32 callback)
{
    uint32 previous;
    FUNCTION_MARKER(0x80028B90, "SLUS_009.74");
    previous = r_u32(0x80035048);
    w_u32(0x80035048, callback);
    return previous;
}

uint32 sub_80017F54(void)
{
    uint32 status;
    FUNCTION_MARKER(0x80017F54, "SLUS_009.74");
    if (!gpu_port_read(4, &status))
        draft_fail_fast("Unsupported GPU status binding", 0x80017F54);
    return status;
}

void sub_80019654(void)
{
    FUNCTION_MARKER(0x80019654, "SLUS_009.74");
    ds_read_break_native(0);
}

sint32 sub_80020CE8(uint32 text)
{
    FUNCTION_MARKER(0x80020CE8, "SLUS_009.74");
    return sdk_atoi_guest(text);
}

void sub_80022530(void)
{
    FUNCTION_MARKER(0x80022530, "SLUS_009.74");
    bios_exit_native(-1);
}

uint32 sub_80022B7C(uint32 destination, uint32 words)
{
    FUNCTION_MARKER(0x80022B7C, "SLUS_009.74");
    return CD_getsector(destination, words);
}

uint32 sub_80025164(uint32 state, uint32 value)
{
    FUNCTION_MARKER(0x80025164, "SLUS_009.74");
    w_u8(state + 55, 76);
    w_u32(state + 44, state + 36);
    w_u8(state + 36, (uint8)value);
    w_u8(state + 54, 1);
    return 1;
}

uint32 sub_80025184(uint32 state, uint32 value)
{
    FUNCTION_MARKER(0x80025184, "SLUS_009.74");
    w_u8(state + 55, 70);
    w_u32(state + 44, state + 36);
    w_u8(state + 36, (uint8)value);
    w_u8(state + 54, 1);
    return 1;
}

uint32 sub_800251A4(uint32 state, uint32 value)
{
    FUNCTION_MARKER(0x800251A4, "SLUS_009.74");
    w_u8(state + 55, 71);
    w_u32(state + 44, state + 36);
    w_u8(state + 36, (uint8)value);
    w_u8(state + 54, 1);
    return 1;
}

uint32 sub_8001880C(uint32 callback, uint32 data, uint32 argument)
{
    FUNCTION_MARKER(0x8001880C, "SLUS_009.74");
    return sub_80018830(callback, data, 0, argument);
}

uint32 sub_80028B60(uint32 callback)
{
    FUNCTION_MARKER(0x80028B60, "SLUS_009.74");
    return sub_8001CAD8(3, callback);
}

uint32 sub_800191D0(void)
{
    FUNCTION_MARKER(0x800191D0, "SLUS_009.74");
    return dma_callback_image_guest(2, 0x80018AE0, "SLUS_009.74");
}

uint32 sub_800218B0(void)
{
    uint32 pointer, result;
    FUNCTION_MARKER(0x800218B0, "SLUS_009.74");
    pointer = r_u32(0x800302D0);
    result = (r_u32(pointer) & 0xF0FFFFFF) | 0x22000000;
    w_u32(pointer, result);
    return result;
}

uint32 sub_80024858(void)
{
    uint32 port, ready;
    FUNCTION_MARKER(0x80024858, "SLUS_009.74");
    port = r_u32(0x800347AC);
    do {
        ready = r_u16(port + 4) & 2;
    } while (!ready);
    return ready;
}

uint32 sub_8002BA68(uint32 first, uint32 second)
{
    FUNCTION_MARKER(0x8002BA68, "SLUS_009.74");
    return _SsSeqPlay((sint16)first, (sint16)second);
}

uint32 sub_8001AB90(uint32 counter)
{
    FUNCTION_MARKER(0x8001AB90, "SLUS_009.74");
    if ((counter & 0xFFFF) >= 3)
        return 0;
    psx_root_counter_poll();
    return ResetRCnt(counter);
}

uint32 sub_80024B84(uint32 state)
{
    uint32 first_count, second_count, extra;
    FUNCTION_MARKER(0x80024B84, "SLUS_009.74");
    first_count = r_u8(state + 227);
    second_count = r_u8(state + 233);
    extra = r_u16(state + 236);
    return (((first_count + 1) >> 1) << 2) + ((second_count * 5 + 3) & 0xFFC) + 4 + extra;
}

uint32 sub_80018754(uint32 source, uint32 count)
{
    uint32 value;
    FUNCTION_MARKER(0x80018754, "SLUS_009.74");
    if (!gpu_port_write(4, 0x04000000))
        draft_fail_fast("Unsupported GPU stream mode", 0x80018754);
    while (count) {
        value = r_u32(source);
        source += 4;
        --count;
        if (!gpu_port_write(0, value))
            draft_fail_fast("Unsupported GPU stream word", value);
    }
    return 0;
}

uint32 sub_800201A4(void)
{
    uint32 callback;
    FUNCTION_MARKER(0x800201A4, "SLUS_009.74");
    if (!r_u32(0x8002FF70)) {
        w_u32(0x8002FF70, 1);
        return 1;
    }
    callback = r_u32(0x8002FF64);
    w_u32(0x8002FF70, 0);
    return draft_indirect_call(callback);
}

uint32 sub_80020158(void)
{
    uint32 callback;
    FUNCTION_MARKER(0x80020158, "SLUS_009.74");
    callback = r_u32(0x8002FF68);
    if (callback) draft_indirect_call(callback);
    callback = r_u32(0x8002FF64);
    return draft_indirect_call(callback);
}

uint32 sub_800135F8(uint32 bounds, uint32 scratch)
{
    sint32 minimum_x, minimum_y, minimum_z, node_maximum_x, node_maximum_y, node_maximum_z;
    sint32 maximum_x, maximum_y, maximum_z, node_minimum_x, node_minimum_y, node_minimum_z;
    FUNCTION_MARKER(0x800135F8, "SLUS_009.74");
    minimum_x = r_s16(scratch + 0x396);
    minimum_y = r_s16(scratch + 0x398);
    minimum_z = r_s16(scratch + 0x39A);
    node_maximum_x = r_s16(bounds + 6);
    node_maximum_y = r_s16(bounds + 8);
    node_maximum_z = r_s16(bounds + 10);
    if (minimum_x >= node_maximum_x) return 0;
    if (minimum_y >= node_maximum_y) return 0;
    maximum_x = r_s16(scratch + 0x39C);
    if (minimum_z >= node_maximum_z) return 0;
    maximum_y = r_s16(scratch + 0x39E);
    maximum_z = r_s16(scratch + 0x3A0);
    node_minimum_x = r_s16(bounds);
    node_minimum_y = r_s16(bounds + 2);
    node_minimum_z = r_s16(bounds + 4);
    if (node_minimum_x >= maximum_x) return 0;
    if (node_minimum_y >= maximum_y) return 0;
    return node_minimum_z < maximum_z;
}

uint32 sub_8001D054(void)
{
    uint32 status_port, saved_status, mask_port, saved_mask;
    FUNCTION_MARKER(0x8001D054, "SLUS_009.74");
    if (r_u16(0x8002E1D0)) return 0;
    /* TODO Native continuation bridge for the saved IRQ environment */
    draft_missing_call(0x800266F8, 0x8002E208);
    status_port = r_u32(0x8002F260);
    saved_status = r_u16(0x8002E202);
    w_u16(0x8002E1D0, 1);
    w_u16(status_port, (uint16)saved_status);
    mask_port = r_u32(0x8002F264);
    saved_mask = r_u32(0x8002E204);
    w_u32(mask_port, saved_mask);
    sub_8001AD38();
    return 0x8002E1D0;
}

uint32 sub_80024890(uint32 state)
{
    uint32 phase, value;
    FUNCTION_MARKER(0x80024890, "SLUS_009.74");
    phase = r_u8(state + 70);
    if (phase == 3) {
        value = r_u8(state + 228);
        return sub_80025164(state, value);
    }
    if (phase < 4) return phase == 2 ? sub_80025150(state) : 2;
    if (phase != 4) return 4;
    value = r_u8(state + 71);
    return sub_800251A4(state, value);
}

uint32 sub_8002334C(void)
{
    uint32 attempts, command, delay, parameters;
    FUNCTION_MARKER(0x8002334C, "SLUS_009.74");
    sub_80027A18();
    attempts = r_u32(0x8003461C);
    command = r_u8(0x800345D8);
    w_u32(0x8003461C, attempts + 1);
    delay = r_u32(0x80034628 + command * 4);
    w_u32(0x80034618, delay ? delay * 60 : 30);
    command = r_u8(0x800345D8);
    parameters = r_u32(0x800345E0);
    sub_80027584(command, parameters, 0, 1);
    return 0;
}

uint32 sub_8001AA90(uint32 counter, uint32 target, uint32 flags)
{
    FUNCTION_MARKER(0x8001AA90, "SLUS_009.74");
    if ((counter & 0xFFFFu) >= 3u) return 0u;
    return (uint32)SetRCnt(counter, (uint16)target, (sint32)(flags & 0x1011u));
}

uint32 sub_80024C90(uint32 state)
{
    uint32 phase, value;
    FUNCTION_MARKER(0x80024C90, "SLUS_009.74");
    phase = r_u8(state + 70);
    if (phase == 3) {
        value = r_u8(state + 71);
        return sub_80025184(state, value);
    }
    if (phase < 4) {
        if (phase != 2) return 2;
        value = r_u8(state + 71);
        return sub_80025164(state, value);
    }
    if (phase != 4) return 4;
    if (r_u8(state + 72)) return sub_800251C4(state);
    value = r_u8(state + 71);
    return sub_800251A4(state, value);
}

uint32 sub_80024BBC(uint32 state, uint32 bytes)
{
    uint32 callback, first_count, second_count, cursor;
    FUNCTION_MARKER(0x80024BBC, "SLUS_009.74");
    if (!bytes) return 0;
    if (r_u32(state + 4)) return 0;
    callback = r_u32(0x80034750);
    if (draft_indirect_call(callback, state, bytes)) return 0;
    cursor = (uint32)((sint32)(bytes + 3) >> 2) << 2;
    w_u8(state + 73, 4);
    w_u8(state + 70, 1);
    w_u32(state + 20, 0x80024C90);
    first_count = r_u8(state + 227);
    w_u32(state + 24, 0x80024D38);
    second_count = r_u8(state + 233);
    w_u32(state, cursor);
    w_u8(state + 71, 0);
    cursor += ((first_count + 1) >> 1) << 2;
    w_u32(state + 4, cursor);
    cursor += (second_count * 5 + 3) & 0xFFC;
    w_u32(state + 8, cursor);
    return 1;
}

uint32 sub_8002BFC8(uint32 sequence, uint32 track)
{
    FUNCTION_MARKER(0x8002BFC8, "SLUS_009.74");
    return spu_sequence_scheduler_stop(&spu_sequence_scheduler, (sint16)sequence,
        (sint16)track, sdk_sequence_key_off_protected_native);
}

uint32 sub_800145DC(uint32 ordering_tag, uint32 first, uint32 end)
{
    uint32 header, next, stop, result, old_tag, following, following_header;
    FUNCTION_MARKER(0x800145DC, "SLUS_009.74");
    header = r_u32(first);
    stop = end & 0xFFFFFF;
    for (;;) {
        next = header & 0xFFFFFF;
        result = header >> 24;
        if (result >= 2) break;
        first = next | 0x80000000;
        if (next == stop) return result;
        header = r_u32(first);
    }
    old_tag = r_u32(ordering_tag);
    w_u32(ordering_tag, first & 0xFFFFFF);
    while (next != stop) {
        following = next | 0x80000000;
        following_header = r_u32(following);
        next = following_header & 0xFFFFFF;
        result = following_header >> 24;
        if (result >= 2) {
            result = following & 0xFFFFFF;
            w_u32(first, (header & 0xFF000000) | result);
            header = following_header;
            first = following;
        }
    }
    w_u32(first, (header & 0xFF000000) | (old_tag & 0xFFFFFF));
    return result;
}

sint16 *sub_8001449C(uint32 quaternion, sint16 *matrix)
{
    uint32 a, b, x, y, z, w, doubled_x, doubled_y, doubled_w, first[3], second[3], value;
    FUNCTION_MARKER(0x8001449Cu, "SLUS_009.74");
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

uint32 sub_80023950(uint32 event, uint32 response)
{
    uint32 current, previous, callback, result;
    FUNCTION_MARKER(0x80023950, "SLUS_009.74");
    event &= 255;
    if (event == 2 && r_u8(0x800345D8) == 14) {
        previous = r_u8(0x80034601);
        current = r_u8(0x800345D9);
        if ((previous ^ current) & 0x80) {
            w_u32(0x800345F8, 15);
            w_u32(0x800345F4, 2);
            w_u32(0x80034614, 3);
        }
        w_u8(0x80034601, (uint8)current);
    }
    if (event != 5) return 5;
    if (!(r_u8(0x800345EC) & 0x10)) {
        w_u32(0x800345F4, 1);
        w_u32(0x800345F8, 11);
        return 11;
    }
    callback = r_u32(0x800D0A74);
    w_u32(0x800345F4, 2);
    w_u32(0x800345F8, 12);
    if (!callback) return 12;
    result = r_u32(0x800345D4);
    if (!result) return result;
    callback = r_u32(0x800D0A74);
    return draft_indirect_call(callback, 5, response);
}

uint32 sub_8001B2E0(uint32 port, uint32 property, uint32 index, uint32 entry_callback)
{
    uint32 object, count, table;
    FUNCTION_MARKER(0x8001B2E0, "SLUS_009.74");
    object = draft_indirect_call(entry_callback, port);
    switch (property) {
    case 1: return r_u8(object + 232);
    case 2: return r_u16(object + 230);
    case 3: return r_u8(object + 228);
    case 4:
        if ((sint32)index < 0) return r_u8(object + 227);
        count = r_u8(object + 227);
        if ((sint32)index >= (sint32)count) return 0;
        table = r_u32(object);
        return r_u16(table + index * 2);
    case 100: return r_u32(object + 76);
    default: return 0;
    }
}

uint32 sub_8001B5C0(uint32 port, uint32 buffer, uint32 entry_callback)
{
    uint32 object, callback;
    FUNCTION_MARKER(0x8001B5C0, "SLUS_009.74");
    object = draft_indirect_call(entry_callback, port);
    callback = r_u32(0x80034750);
    if (draft_indirect_call(callback, object)) return 0;
    w_u8(object + 70, 1);
    w_u32(object + 20, 0x8001B634);
    w_u32(object + 32, buffer);
    w_u32(object + 24, 0x8001B65C);
    return 1;
}

uint32 sub_8001B2D8(uint32 port, uint32 property, uint32 index)
{
    uint32 callback;
    FUNCTION_MARKER(0x8001B2D8, "SLUS_009.74");
    callback = r_u32(0x80034748);
    return sub_8001B2E0(port, property, index, callback);
}

uint32 sub_8001B3D8(uint32 port)
{
    uint32 callback;
    FUNCTION_MARKER(0x8001B3D8, "SLUS_009.74");
    callback = r_u32(0x80034748);
    return sub_8001B3E0(port, callback);
}

uint32 sub_8001B5B8(uint32 port, uint32 buffer)
{
    uint32 callback;
    FUNCTION_MARKER(0x8001B5B8, "SLUS_009.74");
    callback = r_u32(0x80034748);
    return sub_8001B5C0(port, buffer, callback);
}

uint32 sub_8001B728(uint32 port, uint32 value, uint32 mode)
{
    uint32 callback;
    FUNCTION_MARKER(0x8001B728, "SLUS_009.74");
    callback = r_u32(0x80034748);
    return sub_8001B730(port, value, mode, callback);
}

void sub_8001B888(uint32 port, uint32 buffer, uint32 length)
{
    uint32 span;
    FUNCTION_MARKER(0x8001B888, "SLUS_009.74");
    if (port != 0 && port != 0x10)
        xport_unimplemented_failfast();
    span = (uint8)length;
    if (span > 6)
        span = 6;
    if (buffer && span && !psx_addr(buffer, span))
        xport_unimplemented_failfast();
    PadSetActPSX(port, buffer, length);
}

uint32 sub_80017900(uint32 packet, uint32 environment)
{
    uint32 x, y, width, height, first, second, third, result, red, green, blue;
    sint32 limit;
    FUNCTION_MARKER(0x80017900, "SLUS_009.74");
    x = (uint32)(sint32)(sint16)r_u16(environment);
    y = (uint32)(sint32)(sint16)r_u16(environment + 2);
    result = sub_80017D88(x, y);
    w_u32(packet + 4, result);
    width = r_u16(environment + 4);
    x = r_u16(environment);
    y = r_u16(environment + 2);
    x = (uint32)(sint32)(sint16)(width + x - 1);
    height = r_u16(environment + 6);
    y = (uint32)(sint32)(sint16)(y + height - 1);
    result = sub_80017E20(x, y);
    w_u32(packet + 8, result);
    x = (uint32)(sint32)(sint16)r_u16(environment + 8);
    y = (uint32)(sint32)(sint16)r_u16(environment + 10);
    result = sub_80017EB8(x, y);
    w_u32(packet + 12, result);
    first = r_u8(environment + 23);
    second = r_u8(environment + 22);
    third = r_u16(environment + 20);
    result = sub_80017D68(first, second, third);
    w_u32(packet + 16, result);
    result = sub_80017ED4(environment + 12);
    w_u32(packet + 20, result);
    w_u32(packet + 24, 0xE6000000);
    if (!r_u8(environment + 24)) {
        w_u8(packet + 3, 6);
        return 6;
    }
    x = r_u16(environment);
    y = r_u16(environment + 2);
    width = r_u16(environment + 4);
    height = r_u16(environment + 6);
    if ((sint16)width < 0) width = 0;
    else {
        limit = (sint16)r_u16(0x8002DF1C) - 1;
        first = r_u16(0x8002DF1C) - 1;
        if (limit < (sint16)width) width = first;
    }
    if ((sint16)height < 0) height = 0;
    else {
        limit = (sint16)r_u16(0x8002DF1E) - 1;
        first = r_u16(0x8002DF1E) - 1;
        if (limit < (sint16)height) height = first;
    }
    x = (uint16)(x - r_u16(environment + 8));
    y = (uint16)(y - r_u16(environment + 10));
    blue = r_u8(environment + 27);
    green = r_u8(environment + 26);
    red = r_u8(environment + 25);
    w_u32(packet + 28, 0x60000000 | (blue << 16) | (green << 8) | red);
    w_u32(packet + 32, x | (y << 16));
    w_u32(packet + 36, (width & 0xFFFF) | ((height & 0xFFFF) << 16));
    w_u8(packet + 3, 9);
    return 9;
}

uint32 sub_800184B8(uint32 rectangle, uint32 destination)
{
    uint32 width, height, maximum, product, adjusted, blocks, remainder, port, value;
    sint32 dimension, limit, words;
    FUNCTION_MARKER(0x800184B8, "SLUS_009.74");
    sub_80018FB8();
    dimension = (sint16)r_u16(rectangle + 4);
    width = r_u16(rectangle + 4);
    if (dimension < 0) width = 0;
    else {
        limit = (sint16)r_u16(0x8002DF1C);
        maximum = r_u16(0x8002DF1C);
        if (limit < dimension) width = maximum;
    }
    dimension = (sint16)r_u16(rectangle + 6);
    height = r_u16(rectangle + 6);
    w_u16(rectangle + 4, (uint16)width);
    if (dimension < 0) height = 0;
    else {
        limit = (sint16)r_u16(0x8002DF1E);
        maximum = r_u16(0x8002DF1E);
        if (limit < dimension) height = maximum;
    }
    product = (uint32)((sint16)r_u16(rectangle + 4) * (sint32)(sint16)height);
    w_u16(rectangle + 6, (uint16)height);
    adjusted = product + 1;
    adjusted += adjusted >> 31;
    words = (sint32)adjusted >> 1;
    blocks = (uint32)((sint32)adjusted >> 5);
    if (words <= 0) return (uint32)-1;
    remainder = (uint32)words - (blocks << 4);
    port = r_u32(0x8002E020);
    while (!(r_u32(port) & 0x04000000)) {
        if (sub_80018FEC()) return (uint32)-1;
        port = r_u32(0x8002E020);
    }
    port = r_u32(0x8002E020);
    w_u32(port, 0x04000000);
    port = r_u32(0x8002E01C);
    w_u32(port, 0x01000000);
    port = r_u32(0x8002E01C);
    w_u32(port, 0xC0000000);
    port = r_u32(0x8002E01C);
    value = r_u32(rectangle);
    w_u32(port, value);
    port = r_u32(0x8002E01C);
    value = r_u32(rectangle + 4);
    w_u32(port, value);
    port = r_u32(0x8002E020);
    while (!(r_u32(port) & 0x08000000)) {
        if (sub_80018FEC()) return (uint32)-1;
        port = r_u32(0x8002E020);
    }
    while (remainder) {
        port = r_u32(0x8002E01C);
        value = r_u32(port);
        --remainder;
        w_u32(destination, value);
        destination += 4;
    }
    if (blocks) {
        port = r_u32(0x8002E020);
        w_u32(port, 0x04000003);
        port = r_u32(0x8002E024);
        w_u32(port, destination);
        port = r_u32(0x8002E028);
        w_u32(port, (blocks << 16) | 16);
        port = r_u32(0x8002E02C);
        w_u32(port, 0x01000200);
    }
    return 0;
}

uint32 sub_80024914(uint32 state)
{
    uint32 phase, response, comparison, value, pointer, other, size, limit, progress, callback;
    FUNCTION_MARKER(0x80024914, "SLUS_009.74");
    phase = r_u8(state + 70);
    if (phase == 2) {
        response = r_u32(state + 60);
        if (r_u8(response + 7)) return 0;
        comparison = 0xFFFF;
        value = r_u8(state + 227);
        other = r_u8(response + 3);
        if (value == other) {
            value = r_u8(state + 228);
            other = r_u8(response + 4);
            if (value == other) {
                value = r_u8(state + 233);
                other = r_u8(response + 5);
                if (value == other) {
                    value = r_u8(state + 234);
                    other = r_u8(response + 6);
                    if (value == other) comparison = 0;
                }
            }
        }
        w_u16(state + 238, (uint16)comparison);
        pointer = r_u32(state + 60);
        response = r_u32(state + 60);
        value = r_u8(pointer + 3);
        w_u8(state + 227, (uint8)value);
        value = r_u8(response + 4);
        response = r_u32(state + 60);
        w_u16(state + 230, 0);
        w_u8(state + 228, (uint8)value);
        value = r_u8(response + 5);
        response = r_u32(state + 60);
        w_u8(state + 233, (uint8)value);
        value = r_u8(response + 6);
        comparison = r_u16(state + 238);
        w_u16(state + 236, 0);
        w_u8(state + 234, (uint8)value);
        if (comparison) return 0;
        w_u8(state + 235, 0);
        return 1;
    }
    if (phase == 3) {
        response = r_u32(state + 60);
        if (r_u8(response + 2)) return 0;
        if (r_u8(response + 3)) return 0;
        value = r_u8(response + 4);
        other = r_u8(response + 5);
        value = other + (value << 8);
        comparison = r_u16(state + 238);
        w_u16(state + 230, (uint16)value);
        if (comparison != (value & 0xFFFF)) {
            w_u16(state + 238, (uint16)value);
            return 0;
        }
        w_u16(state + 238, 0xFFFF);
        w_u8(state + 235, 0);
        w_u8(state + 71, 0);
        return 1;
    }
    if (phase != 4) return 1;
    response = r_u32(state + 60);
    if (r_u8(response + 2)) return 0;
    if (r_u8(response + 3)) return 0;
    size = r_u16(state + 236);
    value = r_u8(response + 4);
    progress = r_u8(state + 71);
    size += 8 + ((value + 3) & 0x1FC);
    limit = r_u8(state + 234);
    ++progress;
    w_u8(state + 71, (uint8)progress);
    w_u16(state + 236, (uint16)size);
    if ((progress & 255) < limit) return 0;
    if ((sint32)sub_80024B84(state) >= 129) {
        callback = r_u32(0x80034738);
        draft_indirect_call(callback, state);
        w_u8(state + 70, 254);
        w_u8(state + 73, 2);
        return 0;
    }
    size = r_u16(state + 236);
    comparison = r_u16(state + 238);
    if (comparison != size) {
        w_u16(state + 238, (uint16)size);
        w_u8(state + 71, 0);
        w_u16(state + 236, 0);
        return 0;
    }
    w_u16(state + 238, 0);
    w_u8(state + 235, 0);
    w_u8(state + 70, 255);
    sub_80024BBC(state, state + 99);
    w_u8(state + 70, 2);
    return 0;
}

uint32 sub_80024D38(uint32 state)
{
    uint32 phase, response, index, table, record, value, other, comparison, limit, source, destination, remaining, bytes;
    static const uint32 offsets[5] = {4, 5, 6, 7, 5};
    FUNCTION_MARKER(0x80024D38, "SLUS_009.74");
    phase = r_u8(state + 70);
    if (phase == 2) {
        response = r_u32(state + 60);
        if (r_u8(response + 2)) return 0;
        if (r_u8(response + 3)) return 0;
        index = r_u8(state + 71);
        table = r_u32(state);
        record = table + index * 2;
        value = r_u8(response + 4);
        other = r_u8(response + 5);
        w_u16(record, (uint16)(other + (value << 8)));
        index = r_u8(state + 71);
        table = r_u32(state);
        value = r_u16(table + index * 2);
        comparison = r_u16(state + 238);
        if (comparison != value) {
            w_u16(state + 238, (uint16)value);
            return 0;
        }
        index = r_u8(state + 71);
        limit = r_u8(state + 227);
        w_u16(state + 238, 0);
        w_u8(state + 235, 0);
        ++index;
        w_u8(state + 71, (uint8)index);
        if ((index & 255) < limit) return 0;
        w_u8(state + 71, 0);
        return 1;
    }
    if (phase == 3) {
        response = r_u32(state + 60);
        if (r_u8(response + 2)) return 0;
        if (r_u8(response + 3)) return 0;
        index = r_u8(state + 71);
        table = r_u32(state + 4);
        record = table + index * 5;
        comparison = 0xFFFF;
        value = r_u8(record);
        other = r_u8(response + 4);
        if (value == other) {
            value = r_u8(response + 5) & 127;
            other = r_u8(record + 1);
            if (value == other) {
                value = r_u8(record + 2);
                other = r_u8(response + 6);
                if (value == other) {
                    value = r_u8(record + 3);
                    other = r_u8(response + 7);
                    if (value == other) {
                        value = r_u8(response + 5) >> 7;
                        other = r_u8(record + 4);
                        if (value == other) comparison = 0;
                    }
                }
            }
        }
        w_u16(state + 238, (uint16)comparison);
        for (index = 0; index < 5; ++index) {
            response = r_u32(state + 60);
            value = r_u8(response + offsets[index]);
            if (index == 1) value &= 127;
            else if (index == 4) value >>= 7;
            w_u8(record + index, (uint8)value);
        }
        if (r_u16(state + 238)) return 0;
        index = r_u8(state + 71);
        limit = r_u8(state + 233);
        w_u8(state + 235, 0);
        ++index;
        w_u8(state + 71, (uint8)index);
        if ((index & 255) < limit) return 0;
        w_u8(state + 71, 0);
        w_u8(state + 72, 0);
        return 1;
    }
    if (phase != 4) return 1;
    response = r_u32(state + 60);
    if (r_u8(response + 2)) {
        w_u8(state + 72, 0);
        return 0;
    }
    index = r_u8(state + 71);
    table = r_u32(state + 8);
    remaining = r_u8(state + 72);
    record = table + index * 8;
    if (!remaining) {
        value = r_u8(response + 4);
        w_u8(state + 72, (uint8)value);
        w_u8(record, (uint8)value);
        response = r_u32(state + 60);
        index = r_u8(state + 71);
        source = response + 5;
        if (!index) {
            value = r_u8(state + 234);
            table = r_u32(state + 8);
            value <<= 3;
        } else {
            value = r_u8(record - 8);
            table = r_u32(record - 4);
            value = (value + 3) & 0x1FC;
        }
        destination = table + value;
        w_u32(record + 4, destination);
        w_u32(0x800D0A8C, destination);
        bytes = 3;
    } else {
        source = response + 3;
        bytes = 5;
    }
    while (bytes) {
        if (!r_u8(state + 72)) break;
        destination = r_u32(0x800D0A8C);
        if (destination >= state + 227) {
            w_u8(state + 71, 0);
            w_u8(state + 72, 0);
            return 0;
        }
        value = r_u8(destination);
        other = r_u8(source);
        if (value != other) w_u16(state + 238, 0xFFFF);
        destination = r_u32(0x800D0A8C);
        value = r_u8(source);
        ++source;
        w_u8(destination, (uint8)value);
        w_u32(0x800D0A8C, destination + 1);
        remaining = r_u8(state + 72);
        --bytes;
        w_u8(state + 72, (uint8)(remaining - 1));
    }
    if (!bytes && r_u8(state + 72)) return 0;
    if (r_u16(state + 238)) {
        w_u16(state + 238, 0);
        w_u8(state + 72, 0);
        return 0;
    }
    index = r_u8(state + 71);
    limit = r_u8(state + 234);
    ++index;
    w_u8(state + 71, (uint8)index);
    if ((index & 255) < limit) w_u8(state + 72, 0);
    else {
        w_u8(state + 73, 6);
        w_u8(state + 70, 254);
    }
    w_u8(state + 235, 0);
    return 0;
}

/* original SLUS_009.74:8001F7AC sha256 1bbb74c2e652d4b233d98aeedde500997b570f64de30afb22aab5eb26f198cd9 */
uint32 sub_8001F7AC(uint32 selector_or_format, uint32 arguments, uint32 initial_length)
{
    const char *borrowed_format, *string, *font_selector;
    char *format, following, conversion;
    uint8 character;
    uint32 format_address, values, format_length, index, end, address;
    sint32 font_id, result;
    FUNCTION_MARKER(0x8001F7AC, "SLUS_009.74");
    /* native SDK format errors do not consume the old incidental length carrier */

    font_id = font_print_route_native(selector_or_format, arguments, &format_address, &values);
    if (font_id < 0)
        return -1;
    /* the public SDK encodes an active native font id in its first pointer argument */
    font_selector = (const char *)(uintptr)font_id;
    result = FntPrint(font_selector, "%s", "");
    if (result < 0)
        return result;
    /* native borrow: TODO bind actual readonly text allocation bounds and lifetime */
    borrowed_format = font_text_guest_native(format_address, &format_length);
    if (!borrowed_format)
        return -1;
    if (format_length == 0xFFFFFFFF)
        draft_fail_fast("Invalid font format span", format_address);
    format = malloc(format_length + 1);
    if (!format)
        draft_fail_fast("Font format allocation", format_address);
    memcpy(format, borrowed_format, format_length + 1);
    index = 0;
    while (index < format_length)
    {
        if (format[index] != '%')
        {
            character = format[index++];
            result = FntPrint(font_selector, "%c", character);
        }
        else if (index + 1 < format_length && format[index + 1] == '%')
        {
            result = FntPrint(font_selector, "%%");
            index += 2;
        }
        else
        {
            end = index + 1;
            while (end < format_length && format[end] >= '0' && format[end] <= '9')
                ++end;
            if (end == format_length)
            {
                result = FntPrint(font_selector, "%");
                break;
            }
            conversion = format[end];
            following = format[end + 1];
            format[end + 1] = 0;
            switch (conversion)
            {
            case 'd':
                result = FntPrint(font_selector, format + index, r_s32(values));
                values += 4;
                break;
            case 'x':
            case 'X':
                result = FntPrint(font_selector, format + index, r_u32(values));
                values += 4;
                break;
            case 'c':
                character = r_u8(values);
                result = FntPrint(font_selector, format + index, character);
                values += 4;
                break;
            case 's':
                address = r_u32(values);
                values += 4;
                string = font_text_guest_native(address, NULL);
                result = FntPrint(font_selector, format + index, string);
                break;
            default:
                result = FntPrint(font_selector, format + index);
                break;
            }
            format[end + 1] = following;
            index = end + 1;
        }
        if (result < 0)
            break;
    }
    free(format);
    return result;
}

uint32 sub_8001F79C(uint32 selector_or_format, uint32 arguments)
{
    FUNCTION_MARKER(0x8001F79C, "SLUS_009.74");
    return sub_8001F7AC(selector_or_format, arguments, 0);
}

void sub_80014128(uint32 node, const MATRIX *matrix, uint32 output, uint32 render)
{
    MATRIX local;
    sint16 rotation[9];
    uint32 id, limit, quaternions, axis, word, magnitude, high[3], low[3], product[3];
    uint32 input0, input1, input2, input3, input4, local0, local1, local2, local3, local4;
    uint32 translation[3], base_translation[3], second[3], table, vertices, count, destination;
    uint32 total, index, point, child, positions, x, y, z;
    FUNCTION_MARKER(0x80014128, "SLUS_009.74");
    id = r_u16(node);
    limit = r_u32(0x8009B4F4);
    quaternions = r_u32(render + 0x88);
    if (id > limit || !quaternions) return;
    sub_8001449C(quaternions + id * 8, rotation);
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
    limit = r_u32(0x8009B4F8);
    local.t[0] = translation[0];
    if (id > limit) return;
    local.t[1] = translation[1];
    local.t[2] = translation[2];
    vertices = r_u32(table + id * 8);
    count = r_u32(table + id * 8 + 4);
    total = r_u32(0x1F8003FC);
    destination = r_u32(0x8009B4FC);
    w_u32(0x1F8003FC, total + count);
    w_u32(output + id * 4, destination);
    w_u32(0x8009B4FC, destination + count * 8);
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
    if (child) sub_80014128(child, matrix, output, render);
    child = r_u32(node + 12);
    if (child) sub_80014128(child, &local, output, render);
    positions = r_u32(render + 0x94) + id * 8;
    w_u16(positions, (sint32)((translation[0] << 1) + 0x80000) >> 20);
    w_u16(positions + 2, (sint32)((translation[1] << 1) + 0x80000) >> 20);
    w_u16(positions + 4, (sint32)((translation[2] << 1) + 0x80000) >> 20);
}

uint32 sub_800125C4(uint32 triangle, uint32 packet, uint32 first_depth, uint32 second_depth, uint32 third_depth, uint32 scratch)
{
    uint32 high, low, average, screen[3], uv0, uv1, uv2, colors[3], index;
    uint32 ordering, count, tag, header;
    FUNCTION_MARKER(0x800125C4, "SLUS_009.74");
    high = first_depth > second_depth ? first_depth : second_depth;
    low = first_depth > second_depth ? second_depth : first_depth;
    if (third_depth > high) high = third_depth;
    if (third_depth < low) low = third_depth;
    average = (sint32)(high * 3 + low) >> 4;
    if ((sint32)average <= 0) return packet;
    screen[0] = r_u32(triangle + 24);
    screen[1] = r_u32(triangle + 28);
    screen[2] = r_u32(triangle + 32);
    uv0 = r_u32(triangle + 36);
    uv1 = r_u32(triangle + 40);
    uv2 = r_u16(triangle + 44);
    colors[0] = r_u32(triangle + 48);
    colors[1] = r_u32(triangle + 52);
    colors[2] = r_u32(triangle + 56);
    for (index = 0; index < 3; ++index)
        w_u32(packet + 8 + index * 12, screen[index]);
    w_u32(packet + 12, uv0);
    w_u32(packet + 24, uv1);
    w_u32(packet + 36, uv2);
    for (index = 0; index < 3; ++index)
        w_u32(packet + 4 + index * 12, colors[index]);
    ordering = r_u32(scratch + 4);
    count = r_u32(scratch + 12);
    average = (average >> 2) << 2;
    w_u32(scratch + 12, count + 1);
    tag = ordering + average;
    header = r_u32(tag);
    w_u32(packet, header | 0x09000000);
    w_u32(tag, packet & 0xFFFFFF);
    return packet + 40;
}

uint32 sub_80012D5C(uint32 next_triangle, uint32 vertices, uint32 scratch)
{
    uint32 packed, ids[3], points[3], depths[3], screens[3], vertex_xy, vertex_z[3], flags;
    uint32 minimum, maximum, near, average, split, width, height, index, clipping[3];
    sint32 area, x, y;
    FUNCTION_MARKER(0x80012D5C, "SLUS_009.74");
    packed = r_u32(next_triangle);
    ids[0] = packed & 0xFFFF;
    w_u16(scratch + 0x3C0, ids[0]);
    ids[1] = packed >> 16;
    points[0] = vertices + ids[0] * 8;
    w_u16(scratch + 0x3C2, ids[1]);
    ids[2] = r_u16(next_triangle + 4);
    points[1] = vertices + ids[1] * 8;
    flags = xport_gte_read_data(31);
    w_u16(scratch + 0x3C4, ids[2]);
    xport_gte_execute(0x1400006);
    points[2] = vertices + ids[2] * 8;
    vertex_z[0] = r_u32(points[0] + 4);
    vertex_xy = r_u32(points[0]);
    area = (sint32)xport_gte_read_data(24);
    xport_gte_write_data(0, vertex_xy);
    xport_gte_write_data(1, vertex_z[0]);
    vertex_z[1] = r_u32(points[1] + 4);
    depths[0] = xport_gte_read_data(17);
    screens[0] = xport_gte_read_data(12);
    w_u16(scratch + 0x1A, depths[0]);
    w_u32(scratch + 0x2C, screens[0]);
    vertex_xy = r_u32(points[1]);
    vertex_z[2] = r_u32(points[2] + 4);
    xport_gte_write_data(2, vertex_xy);
    xport_gte_write_data(3, vertex_z[1]);
    depths[1] = xport_gte_read_data(18);
    screens[1] = xport_gte_read_data(13);
    vertex_xy = r_u32(points[2]);
    w_u16(scratch + 0x22, depths[1]);
    w_u32(scratch + 0x30, screens[1]);
    xport_gte_write_data(4, vertex_xy);
    xport_gte_write_data(5, vertex_z[2]);
    if ((flags & 0x80000000) && (flags & 0x7FF98000)) return 0;
    depths[2] = xport_gte_read_data(19);
    if (area <= 0) return 0;
    screens[2] = xport_gte_read_data(14);
    minimum = depths[0] < depths[1] ? depths[0] : depths[1];
    maximum = depths[0] < depths[1] ? depths[1] : depths[0];
    if (minimum >= depths[2]) minimum = depths[2];
    near = r_u32(scratch + 0x3A4);
    if (maximum < depths[2]) maximum = depths[2];
    average = (maximum * 3 + minimum) >> 4;
    w_u16(scratch + 0x2A, depths[2]);
    w_u32(scratch + 0x34, screens[2]);
    w_u32(scratch + 0x3A8, average);
    split = 0;
    if (near) {
        w_u16(scratch + 0x42, average);
        near <<= 2;
        for (index = 0; index < 3; ++index) if (depths[index] < near) split |= 1 << index;
    }
    if (maximum < 10 && average < 16) return 0;
    width = r_u16(scratch + 0x3CC);
    if ((average >> 2) >= 512) return 0;
    height = r_u16(scratch + 0x3CE);
    for (index = 0; index < 3; ++index) {
        x = (sint16)screens[index];
        y = (sint16)(screens[index] >> 16);
        clipping[index] = (x < 0 ? 1 : (uint32)x >= width ? 2 : 0)
            | (y < 0 ? 4 : (uint32)y >= height ? 8 : 0);
    }
    if (clipping[0] & clipping[1] & clipping[2]) return 0;
    return split ? split << 1 : 1;
}

static uint32 project_subdivision_average(uint32 first, uint32 second, uint32 channels)
{
    uint32 index, result = 0;
    for (index = 0; index < channels; ++index)
        result |= ((((first >> (index * 8)) & 255) + ((second >> (index * 8)) & 255)) >> 1) << (index * 8);
    return result;
}

uint32 sub_80011B48(uint32 triangle, uint32 packet, uint32 mask, uint32 depth)
{
    sint32 vertices[3][4], ab[3], ac[3], bc[3];
    uint32 target, permutation, count, near, records, point, index, axis;
    uint32 ab_flags, ac_flags, bc_flags, ab_screen, ac_screen, bc_screen;
    uint32 ab_depth, ac_depth, bc_depth, uv[3], color[3], screen[3];
    uint32 clut, page, code, value, generated, child_mask, child, first, second, third;
    uint32 recurse, next_depth = depth - 1;
    FUNCTION_MARKER(0x80011B48, "SLUS_009.74");
    target = r_u32(0x80013670 + (mask & 7) * 4);
    near = r_u32(0x1F800010);
    records = r_u32(0x1F800000);
    near <<= 2;
    switch (target) {
    case 0x80011BA8: permutation = 0x24; count = 3; break;
    case 0x80011BB0: permutation = 0x09; count = 3; break;
    case 0x80011BB8: permutation = 0x12; count = 3; break;
    case 0x80012018: permutation = 0x12; count = 4; break;
    case 0x80012020: permutation = 0x09; count = 4; break;
    case 0x80012028: permutation = 0x24; count = 4; break;
    case 0x80012030: permutation = 0x64; count = 4; break;
    default:
        /* TODO missing adapter for a subdivision jump outside its recovered targets */
        draft_fail_fast("Unknown subdivision target", target);
        return packet;
    }
    for (index = 0; index < 3; ++index) {
        point = triangle + ((permutation >> (index * 2)) & 3) * 8;
        for (axis = 0; axis < 4; ++axis)
            vertices[index][axis] = r_s16(point + axis * 2);
    }
    w_u32(0x1F800000, records + count * 60);
    w_u16(records, vertices[0][0]);
    w_u16(records + 2, vertices[0][1]);
    w_u16(records + 4, vertices[0][2]);
    if (count == 3) {
        w_u16(records + 0x80, vertices[2][0]);
        w_u16(records + 0x82, vertices[2][1]);
        w_u16(records + 0x84, vertices[2][2]);
        for (axis = 0; axis < 3; ++axis) {
            ab[axis] = (vertices[0][axis] + vertices[1][axis]) >> 1;
            ac[axis] = (vertices[2][axis] + vertices[0][axis]) >> 1;
        }
        xport_gte_write_data(0, ((uint32)ab[1] << 16) | (ab[0] & 0xFFFF));
        xport_gte_write_data(1, ab[2]);
        w_u16(records + 8, ab[0]); w_u16(records + 0xA, ab[1]); w_u16(records + 0xC, ab[2]);
        xport_gte_execute(0x180001);
        w_u16(records + 0x3C, ab[0]); w_u16(records + 0x3E, ab[1]); w_u16(records + 0x40, ab[2]);
        w_u16(records + 0x44, vertices[1][0]); w_u16(records + 0x46, vertices[1][1]); w_u16(records + 0x48, vertices[1][2]);
        w_u16(records + 0x78, vertices[1][0]); w_u16(records + 0x7A, vertices[1][1]); w_u16(records + 0x7C, vertices[1][2]);
        w_u16(records + 0x10, ac[0]); w_u16(records + 0x12, ac[1]); w_u16(records + 0x14, ac[2]);
        w_u16(records + 0x4C, ac[0]); w_u16(records + 0x4E, ac[1]); w_u16(records + 0x50, ac[2]);
        ab_flags = xport_gte_read_control(31);
        ab_screen = xport_gte_read_data(14);
        ab_depth = xport_gte_read_data(19);
        xport_gte_write_data(0, ((uint32)ac[1] << 16) | (ac[0] & 0xFFFF));
        xport_gte_write_data(1, ac[2]);
        w_u16(records + 0x88, ac[0]); w_u16(records + 0x8A, ac[1]); w_u16(records + 0x8C, ac[2]);
        xport_gte_execute(0x180001);
        w_u16(records + 0xE, ab_depth); w_u16(records + 0x42, ab_depth);
        w_u32(records + 0x1C, ab_screen); w_u32(records + 0x54, ab_screen);
        point = triangle + (permutation & 3) * 4;
        uv[0] = r_u16(point + 0x24); screen[0] = r_u32(point + 0x18); color[0] = r_u32(point + 0x30);
        point = triangle + (permutation & 0xC);
        uv[1] = r_u16(point + 0x24); screen[1] = r_u32(point + 0x18); color[1] = r_u32(point + 0x30);
        point = triangle + ((permutation & 0x30) >> 2);
        uv[2] = r_u16(point + 0x24); color[2] = r_u32(point + 0x30); screen[2] = r_u32(point + 0x18);
        w_u32(records + 0x18, screen[0]); w_u32(records + 0x58, screen[1]);
        w_u32(records + 0x90, screen[1]); w_u32(records + 0x94, screen[2]);
        w_u16(records + 6, vertices[0][3]);
        ac_flags = xport_gte_read_control(31);
        ac_screen = xport_gte_read_data(14);
        ac_depth = xport_gte_read_data(19);
        w_u16(records + 0x4A, vertices[1][3]); w_u16(records + 0x7E, vertices[1][3]); w_u16(records + 0x86, vertices[2][3]);
        w_u16(records + 0x16, ac_depth); w_u16(records + 0x52, ac_depth); w_u16(records + 0x8E, ac_depth);
        w_u32(records + 0x20, ac_screen); w_u32(records + 0x5C, ac_screen); w_u32(records + 0x98, ac_screen);
        clut = r_u16(triangle + 0x26); page = r_u16(triangle + 0x2A);
        w_u16(records + 0x24, uv[0]); w_u16(records + 0x9C, uv[1]);
        w_u16(records + 0x26, clut); w_u16(records + 0x62, clut); w_u16(records + 0x9E, clut);
        w_u16(records + 0x64, uv[1]); w_u16(records + 0xA0, uv[2]);
        w_u16(records + 0x2A, page); w_u16(records + 0x66, page); w_u16(records + 0xA2, page);
        value = project_subdivision_average(uv[0], uv[1], 2);
        w_u16(records + 0x28, value); w_u16(records + 0x60, value);
        code = r_u8(triangle + 0x33);
        value = project_subdivision_average(uv[0], uv[2], 2);
        w_u16(records + 0x2C, value); w_u16(records + 0xA4, value); w_u16(records + 0x68, value);
        w_u32(records + 0x30, color[0]); w_u32(records + 0x70, color[1]); w_u32(records + 0xA8, color[1]);
        value = project_subdivision_average(color[0], color[1], 3);
        w_u32(records + 0x34, value); w_u32(records + 0x6C, value);
        w_u32(records + 0xAC, color[2]);
        value = project_subdivision_average(color[0], color[2], 3);
        w_u32(records + 0x38, value); w_u32(records + 0xB0, value); w_u32(records + 0x74, value);
        w_u8(records + 0x33, code); w_u8(records + 0xAB, code); w_u8(records + 0x6F, code);
        generated = ((sint32)ab_flags < 0 ? 16 : 0) | (ab_depth < near ? 2 : 0) |
            ((sint32)ac_flags < 0 ? 32 : 0) | (ac_depth < near ? 4 : 0);
        child_mask = generated | (mask & 9);
        if ((child_mask & 6) && depth)
            packet = sub_80011B48(records, packet, child_mask, next_depth);
        else {
            third = r_u16(records + 0x16);
            packet = sub_800125C4(records, packet, ab_depth, ac_depth, third, 0x1F800000);
        }
        child = records + 60;
        first = r_u16(child + 6); second = r_u16(child + 0xE);
        child_mask = ((generated & 0x12) >> 1) | (generated & 0x24);
        if ((child_mask & 5) && depth)
            packet = sub_80011B48(child, packet, child_mask, next_depth);
        else {
            third = r_u16(child + 0x16);
            packet = sub_800125C4(child, packet, first, second, third, 0x1F800000);
        }
        child += 60;
        first = r_u16(child + 6); second = r_u16(child + 0xE);
        child_mask = generated & 0x24;
        if ((child_mask & 4) && depth)
            packet = sub_80011B48(child, packet, child_mask, next_depth);
        else {
            third = r_u16(child + 0x16);
            packet = sub_800125C4(child, packet, first, second, third, 0x1F800000);
        }
    } else {
        for (axis = 0; axis < 3; ++axis) ac[axis] = (vertices[0][axis] + vertices[2][axis]) >> 1;
        w_u16(records + 0x88, vertices[2][0]); w_u16(records + 0x8A, vertices[2][1]); w_u16(records + 0x8C, vertices[2][2]);
        for (axis = 0; axis < 3; ++axis) bc[axis] = (vertices[1][axis] + vertices[2][axis]) >> 1;
        xport_gte_write_data(0, ((uint32)ac[1] << 16) | (ac[0] & 0xFFFF));
        xport_gte_write_data(1, ac[2]);
        w_u16(records + 0x78, ac[0]); w_u16(records + 0x7A, ac[1]); w_u16(records + 0x7C, ac[2]);
        xport_gte_execute(0x180001);
        w_u16(records + 0x10, ac[0]); w_u16(records + 0x12, ac[1]); w_u16(records + 0x14, ac[2]);
        w_u16(records + 0xB4, ac[0]); w_u16(records + 0xB6, ac[1]); w_u16(records + 0xB8, ac[2]);
        for (axis = 0; axis < 3; ++axis) ab[axis] = (vertices[0][axis] + vertices[1][axis]) >> 1;
        w_u16(records + 0x44, vertices[1][0]); w_u16(records + 0x46, vertices[1][1]); w_u16(records + 0x48, vertices[1][2]);
        ac_flags = xport_gte_read_control(31);
        ac_screen = xport_gte_read_data(14);
        ac_depth = xport_gte_read_data(19);
        w_u16(records + 0x4C, bc[0]); w_u16(records + 0x4E, bc[1]); w_u16(records + 0x50, bc[2]);
        xport_gte_write_data(0, ((uint32)bc[1] << 16) | (bc[0] & 0xFFFF));
        xport_gte_write_data(1, bc[2]);
        w_u16(records + 0x80, bc[0]); w_u16(records + 0x82, bc[1]); w_u16(records + 0x84, bc[2]);
        xport_gte_execute(0x180001);
        w_u16(records + 0x3C, ab[0]); w_u16(records + 0x3E, ab[1]); w_u16(records + 0x40, ab[2]);
        w_u16(records + 8, ab[0]); w_u16(records + 0xA, ab[1]); w_u16(records + 0xC, ab[2]);
        w_u16(records + 0xBC, ab[0]); w_u16(records + 0xBE, ab[1]); w_u16(records + 0xC0, ab[2]);
        w_u16(records + 0xC4, bc[0]); w_u16(records + 0xC6, bc[1]); w_u16(records + 0xC8, bc[2]);
        w_u16(records + 6, vertices[0][3]); w_u16(records + 0x4A, vertices[1][3]); w_u16(records + 0x8E, vertices[2][3]);
        bc_flags = xport_gte_read_control(31);
        bc_screen = xport_gte_read_data(14);
        bc_depth = xport_gte_read_data(19);
        xport_gte_write_data(0, ((uint32)ab[1] << 16) | (ab[0] & 0xFFFF));
        xport_gte_write_data(1, ab[2]);
        w_u16(records + 0x16, ac_depth); w_u16(records + 0x7E, ac_depth); w_u16(records + 0xBA, ac_depth);
        xport_gte_execute(0x180001);
        w_u32(records + 0x20, ac_screen); w_u32(records + 0x90, ac_screen); w_u32(records + 0xCC, ac_screen);
        point = triangle + (permutation & 3) * 4;
        uv[0] = r_u16(point + 0x24); color[0] = r_u32(point + 0x30); screen[0] = r_u32(point + 0x18);
        point = triangle + (permutation & 0xC);
        uv[1] = r_u16(point + 0x24); color[1] = r_u32(point + 0x30); screen[1] = r_u32(point + 0x18);
        point = triangle + ((permutation & 0x30) >> 2);
        uv[2] = r_u16(point + 0x24); color[2] = r_u32(point + 0x30); screen[2] = r_u32(point + 0x18);
        w_u32(records + 0x18, screen[0]); w_u32(records + 0x58, screen[1]); w_u32(records + 0x98, screen[2]);
        ab_flags = xport_gte_read_control(31);
        ab_screen = xport_gte_read_data(14);
        ab_depth = xport_gte_read_data(19);
        w_u16(records + 0x52, bc_depth); w_u16(records + 0x86, bc_depth); w_u16(records + 0xCA, bc_depth);
        w_u32(records + 0x5C, bc_screen); w_u32(records + 0x94, bc_screen); w_u32(records + 0xD4, bc_screen);
        w_u16(records + 0xE, ab_depth); w_u16(records + 0x42, ab_depth); w_u16(records + 0xC2, ab_depth);
        w_u32(records + 0x1C, ab_screen); w_u32(records + 0x54, ab_screen); w_u32(records + 0xD0, ab_screen);
        clut = r_u16(triangle + 0x26); page = r_u16(triangle + 0x2A);
        w_u16(records + 0x26, clut); w_u16(records + 0x62, clut); w_u16(records + 0x9E, clut); w_u16(records + 0xDA, clut);
        w_u16(records + 0x2A, page); w_u16(records + 0x66, page); w_u16(records + 0xA2, page); w_u16(records + 0xDE, page);
        w_u16(records + 0x24, uv[0]); w_u16(records + 0x64, uv[1]); w_u16(records + 0xA4, uv[2]);
        value = project_subdivision_average(uv[0], uv[2], 2);
        w_u16(records + 0x9C, value); w_u16(records + 0xD8, value); w_u16(records + 0x2C, value);
        value = project_subdivision_average(uv[1], uv[2], 2);
        w_u16(records + 0x68, value); w_u16(records + 0xA0, value); w_u16(records + 0xE0, value);
        code = r_u8(triangle + 0x33);
        value = project_subdivision_average(uv[0], uv[1], 2);
        w_u16(records + 0x28, value); w_u16(records + 0xDC, value); w_u16(records + 0x60, value);
        w_u32(records + 0x30, color[0]); w_u32(records + 0x70, color[1]); w_u32(records + 0xB0, color[2]);
        value = project_subdivision_average(color[0], color[2], 3);
        w_u32(records + 0x38, value); w_u32(records + 0xA8, value); w_u32(records + 0xE4, value);
        value = project_subdivision_average(color[1], color[2], 3);
        w_u32(records + 0x74, value); w_u32(records + 0xAC, value); w_u32(records + 0xEC, value);
        value = project_subdivision_average(color[0], color[1], 3);
        w_u32(records + 0x34, value); w_u32(records + 0xE8, value); w_u32(records + 0x6C, value);
        w_u8(records + 0x33, code); w_u8(records + 0x6F, code); w_u8(records + 0xAB, code); w_u8(records + 0xE7, code);
        generated = ((sint32)ab_flags < 0 ? 16 : 0) | (ab_depth < near ? 2 : 0) |
            ((sint32)ac_flags < 0 ? 8 : 0) | (ac_depth < near ? 1 : 0) |
            ((sint32)bc_flags < 0 ? 32 : 0) | (bc_depth < near ? 4 : 0);
        if ((generated & 7) && (sint32)next_depth >= 0)
            packet = sub_80011B48(records + 180, packet, generated, next_depth);
        else
            packet = sub_800125C4(records + 180, packet, ac_depth, bc_depth, ab_depth, 0x1F800000);
        child = records;
        first = r_u16(child + 6); second = r_u16(child + 0xE);
        child_mask = (generated & 0x12) | ((generated & 9) << 2);
        if ((child_mask & 6) && depth) {
            child_mask |= mask & (9 << (permutation & 3));
            packet = sub_80011B48(child, packet, child_mask, next_depth);
        } else {
            third = r_u16(child + 0x16);
            packet = sub_800125C4(child, packet, first, second, third, 0x1F800000);
        }
        child += 60;
        first = r_u16(child + 6); second = r_u16(child + 0xE);
        child_mask = ((generated & 0x12) >> 1) | (generated & 0x24) | (mask & (9 << ((permutation & 0xC) >> 2)));
        recurse = (child_mask & 5) && (sint32)next_depth >= 0;
        if (recurse) packet = sub_80011B48(child, packet, child_mask, next_depth);
        third = r_u16(child + 0x16);
        if (!recurse) packet = sub_800125C4(child, packet, first, second, third, 0x1F800000);
        child += 60;
        first = r_u16(child + 6); second = r_u16(child + 0xE);
        child_mask = (generated & 9) | ((generated & 0x24) >> 1) | (mask & (9 << ((permutation & 0x30) >> 4)));
        recurse = (child_mask & 3) && (sint32)next_depth >= 0;
        if (recurse) packet = sub_80011B48(child, packet, child_mask, next_depth);
        third = r_u16(child + 0x16);
        if (!recurse) packet = sub_800125C4(child, packet, first, second, third, 0x1F800000);
    }
    w_u32(0x1F800000, r_u32(0x1F800000) - count * 60);
    return packet;
}

static sint32 project_light_quotient(uint32 distance, uint32 divisor)
{
    sint32 numerator = (sint32)(distance << 8), denominator = (sint32)divisor;
    /* retain the defined MIPS quotient for zero and overflow */
    if (!denominator) return numerator < 0 ? 1 : -1;
    if (numerator == (sint32)0x80000000 && denominator == -1) return numerator;
    return numerator / denominator;
}

void sub_80012FF8(uint32 region, uint32 vertices, uint32 scratch, uint32 colors[3])
{
    uint32 first, second, third, xy0, xy1, xy2, distances[3], enabled;
    uint32 mac1, mac2, mac3, table, ids[3], radius, divisor, index, axis;
    uint32 color, channel, factor, output, addition;
    sint32 z0, z1, z2, center_x, center_y, center_z, scale, value;
    FUNCTION_MARKER(0x80012FF8, "SLUS_009.74");
    first = r_u16(scratch + 0x3C6);
    second = r_u16(scratch + 0x3C8);
    first = vertices + first * 8;
    xy0 = r_u32(first);
    second = vertices + second * 8;
    z0 = r_s16(first + 4);
    center_y = r_s16(scratch + 0x392);
    center_x = r_s16(scratch + 0x390);
    center_z = r_s16(scratch + 0x394);
    xport_gte_write_data(9, (sint16)xy0 - center_x);
    xport_gte_write_data(10, ((sint32)xy0 >> 16) - center_y);
    xport_gte_write_data(11, z0 - center_z);
    xy1 = r_u32(second);
    third = r_u16(scratch + 0x3CA);
    xport_gte_execute(0xA00428);
    third = vertices + third * 8;
    z1 = r_s16(second + 4);
    mac1 = xport_gte_read_data(25); mac2 = xport_gte_read_data(26); mac3 = xport_gte_read_data(27);
    xport_gte_write_data(9, (sint16)xy1 - center_x);
    xy2 = r_u32(third);
    xport_gte_write_data(10, ((sint32)xy1 >> 16) - center_y);
    xport_gte_write_data(11, z1 - center_z);
    distances[0] = mac1 + mac2 + mac3;
    z2 = r_s16(third + 4);
    xport_gte_execute(0xA00428);
    mac1 = xport_gte_read_data(25); mac2 = xport_gte_read_data(26); mac3 = xport_gte_read_data(27);
    xport_gte_write_data(9, (sint16)xy2 - center_x);
    xport_gte_write_data(10, ((sint32)xy2 >> 16) - center_y);
    xport_gte_write_data(11, z2 - center_z);
    distances[1] = mac1 + mac2 + mac3;
    xport_gte_execute(0xA00428);
    enabled = r_u32(0x800A94A8);
    mac1 = xport_gte_read_data(25); mac2 = xport_gte_read_data(26); mac3 = xport_gte_read_data(27);
    distances[2] = mac1 + mac2 + mac3;
    if (enabled) {
        table = r_u32(region + 8);
        ids[0] = r_u16(scratch + 0x3C6);
        ids[1] = r_u16(scratch + 0x3C8);
        ids[2] = r_u16(scratch + 0x3CA);
        table = r_u32(table + 0x18);
        radius = r_u32(0x800A94D4);
        for (index = 0; index < 3; ++index) if (distances[index] <= radius) {
            color = r_u32(table + ids[index] * 4);
            divisor = index == 0 ? (sint32)radius >> 8 : radius >> 8;
            scale = (sint32)(0x10000 - (uint32)project_light_quotient(distances[index], divisor)) >> 3;
            for (axis = 0; axis < 3; ++axis) {
                channel = (color >> (axis * 8)) & 255;
                value = channel - ((sint32)(channel * scale) >> 16);
                if (value < 1) value = 1;
                w_u8(table + ids[index] * 4 + axis, value);
            }
            distances[index] = (distances[index] << 8) >> 8;
        }
    }
    radius = r_u32(0x800A94D4);
    for (index = 0; index < 3; ++index) if (distances[index] <= radius) {
        factor = 0x10000 - (uint32)project_light_quotient(distances[index], radius >> 8);
        color = colors[index];
        output = 0;
        for (axis = 0; axis < 3; ++axis) {
            addition = r_u8(0x800A94CC + axis);
            channel = ((color >> (axis * 8)) & 255) + ((factor * addition) >> 16);
            if (channel >= 256) channel = 255;
            output |= channel << (axis * 8);
        }
        colors[index] = output;
    }
}

typedef struct VISIBILITY_CONTEXT {
    uint32 normal[6][3];
    uint32 width, height, depth, cursor, output_remaining;
} VISIBILITY_CONTEXT;

static uint32 visibility_signed_arithmetic(uint32 first, uint32 second, uint32 subtract)
{
    sint64 value = (sint64)(sint32)first;
    value += subtract ? -(sint64)(sint32)second : (sint64)(sint32)second;
    if (value < -2147483647 - 1 || value > 2147483647)
        draft_fail_fast("Unsupported original signed arithmetic overflow exception", 0x80013698);
    return (uint32)value;
}

static void visibility_vertex(const sint32 bounds[6], const uint32 normal[3])
{
    uint32 x, y, z, packed;
    z = (uint32)bounds[(sint32)normal[2] < 0 ? 2 : 5];
    y = (uint32)bounds[(sint32)normal[1] < 0 ? 1 : 4];
    x = (uint32)bounds[(sint32)normal[0] < 0 ? 0 : 3];
    xport_gte_write_data(1, z);
    packed = visibility_signed_arithmetic(y << 16, x, 0);
    xport_gte_write_data(0, packed);
}

static uint32 visibility_node_visible(uint32 node, const VISIBILITY_CONTEXT *context)
{
    sint32 bounds[6];
    uint32 axis, screen, flags, depth, delta;
    for (axis = 0; axis < 6; ++axis) bounds[axis] = r_s16(node + axis * 2);
    visibility_vertex(bounds, context->normal[0]);
    xport_gte_execute(0x180001);
    visibility_vertex(bounds, context->normal[1]);
    screen = xport_gte_read_data(14);
    xport_gte_execute(0x180001);
    if (((sint32)screen >> 16) < 0) return 0;
    visibility_vertex(bounds, context->normal[2]);
    screen = xport_gte_read_data(14);
    xport_gte_execute(0x180001);
    delta = visibility_signed_arithmetic((uint32)(sint32)(sint16)screen, context->width, 1);
    if ((sint32)delta > 0) return 0;
    visibility_vertex(bounds, context->normal[3]);
    screen = xport_gte_read_data(14);
    xport_gte_execute(0x180001);
    if ((sint16)screen < 0) return 0;
    visibility_vertex(bounds, context->normal[4]);
    flags = xport_gte_read_control(31);
    depth = xport_gte_read_data(27);
    xport_gte_execute(0x180001);
    if (flags & 0x400000) return 0;
    depth = (uint32)((sint32)(depth << 16) >> 2);
    delta = visibility_signed_arithmetic(depth, context->depth, 1);
    if ((sint32)delta > 0) return 0;
    visibility_vertex(bounds, context->normal[5]);
    screen = xport_gte_read_data(14);
    xport_gte_execute(0x180001);
    delta = visibility_signed_arithmetic((uint32)((sint32)screen >> 16), context->height, 1);
    if ((sint32)delta > 0) return 0;
    return !(xport_gte_read_control(31) & 0x40000);
}

static void visibility_walk(uint32 root, VISIBILITY_CONTEXT *context)
{
    uint32 pending[49];
    uint32 count = 1, node, child;
    /* resource admission keeps this bounded graph stable through the walk */
    pending[0] = root;
    while (count)
    {
        node = pending[--count];
        if (!visibility_node_visible(node, context))
            continue;
        if (r_s32(node + 12) > 0)
        {
            if (!context->output_remaining)
                xport_unimplemented_failfast();
            w_u32(context->cursor, node);
            context->cursor += 4;
            --context->output_remaining;
            continue;
        }
        child = r_u32(node + 24);
        if (child)
        {
            if (count == 49)
                xport_unimplemented_failfast();
            pending[count++] = child;
        }
        child = r_u32(node + 32);
        if (child)
        {
            if (count == 49)
                xport_unimplemented_failfast();
            pending[count++] = child;
        }
        child = r_u32(node + 28);
        if (child)
        {
            if (count == 49)
                xport_unimplemented_failfast();
            pending[count++] = child;
        }
    }
}

uint32 sub_80013698(uint32 root)
{
    static const uint32 offsets[6] = {164, 136, 108, 220, 192, 80};
    VISIBILITY_CONTEXT context;
    uint32 view, plane, axis, saved_h;
    FUNCTION_MARKER(0x80013698, "SLUS_009.74");
    context.output_remaining = bsp_require_native_resource(root, 49, 0x800A94E4);
    view = r_u32(0x80099428);
    view = r_u32(view + 0x388);
    view = r_u32(view + 0xC8);
    for (plane = 0; plane < 6; ++plane)
        for (axis = 0; axis < 3; ++axis) context.normal[plane][axis] = r_u32(view + offsets[plane] + axis * 4);
    context.depth = r_u32(view + 64);
    context.height = r_u32(0x80098B78);
    context.width = r_u32(0x80098B74);
    context.depth = (uint32)((sint32)context.depth >> 2);
    xport_gte_write_control(26, 400);
    context.cursor = 0x800A94E4;
    visibility_walk(root, &context);
    saved_h = r_u32(0x80096974);
    xport_gte_write_control(26, saved_h);
    w_u32(0x800A94E0, (context.cursor - 0x800A94E4) >> 2);
    w_u32(0x800AA484, 0);
    return 0x8009696C;
}
