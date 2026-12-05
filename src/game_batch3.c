#include "psx.h"
#include "batch.h"
#include "game_shell_signatures.h"
#include "xport_trace.h"
#include <stdlib.h>

void shell_sub_80053798(uint32 source, uint32 destination);
void shell_sub_800538C4(uint32 source, uint32 destination);

uint32 shell_sub_80053418(uint32 model)
{
    uint32 counter, first, second, index, axis, mode, duration, words[4];
    FUNCTION_MARKER(0x80053418u, "SHELL.BIN");
    if (!model) return (uint32)-2;
    if (r_s32(model + 0x380u) <= 0) return (uint32)-8;
    if (!r_u8(model + 0x2E8u)) return 2u;
    mode = r_u32(model + 0x2ECu);
    if (!mode) return 3u;
    counter = r_u32(model + 0x4CCu);
    if ((sint32)counter < 0) return (uint32)-8;
    if (!counter) {
        if (mode != 2u) return 0u;
        if (r_u8(model + 0x4D0u) == 0u) {
            first = model + 0x2F0u;
            second = model + 0x338u;
        } else {
            first = model + 0x338u;
            second = model + 0x2F0u;
        }
        shell_sub_800539F4(model + 0x2E8u, first, second);
        shell_sub_80053798(first, model + 0x3CCu);
        w_u8(model + 0x4D0u, r_u8(model + 0x4D0u) == 0u);
    }
    shell_sub_800538C4(model + 0x3CCu, model + 0x384u);
    for (index = 0u; index < 16u; index += 4u) {
        for (axis = 0u; axis < 4u; ++axis)
            words[axis] = r_u32(model + 0x384u + (index + axis) * 4u);
        for (axis = 0u; axis < 4u; ++axis)
            w_u32(model + 0x2A4u + (index + axis) * 4u, words[axis]);
    }
    w_u32(model + 0x2E4u, r_u32(model + 0x3C4u));
    w_u32(model + 0x18u, r_u32(model + 0x3C8u));
    counter = r_u32(model + 0x4CCu) + 1u;
    duration = r_u32(model + 0x380u);
    w_u32(model + 0x4CCu, counter);
    if (counter == duration) w_u32(model + 0x4CCu, 0u);
    for (index = 0u; index < 3u; ++index) {
        for (axis = 0u; axis < 3u; ++axis) {
            first = model + 0x3CCu + index * 16u + axis * 4u;
            second = model + 0x44Cu + index * 16u + axis * 4u;
            uint32 value = r_u32(first);
            uint32 delta = r_u32(second);
            w_u32(first, value + delta);
        }
        for (axis = 0u; axis < 3u; ++axis) {
            first = model + 0x3FCu + index * 16u + axis * 4u;
            second = model + 0x47Cu + index * 16u + axis * 4u;
            uint32 value = r_u32(first);
            uint32 delta = r_u32(second);
            w_u32(first, value + delta);
        }
    }
    for (index = 0u; index < 2u; ++index) {
        for (axis = 0u; axis < 3u; ++axis) {
            first = model + 0x42Cu + index * 16u + axis * 4u;
            second = model + 0x4ACu + index * 16u + axis * 4u;
            uint32 value = r_u32(first);
            uint32 delta = r_u32(second);
            w_u32(first, value + delta);
        }
    }
    return 0u;
}

void shell_sub_80053798(uint32 source, uint32 destination)
{
    uint32 row, axis;
    FUNCTION_MARKER(0x80053798u, "SHELL.BIN");
    for (row = 0u; row < 3u; ++row) {
        for (axis = 0u; axis < 3u; ++axis)
            w_u32(destination + row * 16u + axis * 4u,
                (uint32)r_s16(source + row * 6u + axis * 2u) << 4);
        for (axis = 0u; axis < 3u; ++axis)
            w_u32(destination + 0x30u + row * 16u + axis * 4u,
                (uint32)r_s16(source + 0x20u + row * 2u + axis * 6u) << 4);
    }
    for (row = 0u; row < 2u; ++row)
        for (axis = 0u; axis < 3u; ++axis)
            w_u32(destination + 0x60u + row * 16u + axis * 4u,
                (uint32)r_u8(source + 0x40u + axis) << 16);
}

void shell_sub_800538C4(uint32 source, uint32 destination)
{
    uint32 row, axis;
    FUNCTION_MARKER(0x800538C4u, "SHELL.BIN");
    for (row = 0u; row < 3u; ++row) {
        for (axis = 0u; axis < 3u; ++axis)
            w_u16(destination + row * 6u + axis * 2u,
                r_s32(source + row * 16u + axis * 4u) >> 4);
        for (axis = 0u; axis < 3u; ++axis)
            w_u16(destination + 0x20u + row * 2u + axis * 6u,
                r_s32(source + 0x30u + row * 16u + axis * 4u) >> 4);
    }
    for (row = 0u; row < 2u; ++row)
        for (axis = 0u; axis < 3u; ++axis)
            w_u8(destination + 0x40u + row * 4u + axis,
                r_s16(source + 0x62u + axis * 4u));
}

void shell_sub_80063CF4(XportMemoryRef first, XportMemoryRef second,
    sint32 duration, XportMemoryRef output)
{
    XportMemoryRef references[3] = {first, second, output};
    uint32 start[3], end[3], axis, divisor, delta, word;
    FUNCTION_MARKER(0x80063CF4u, "SHELL.BIN");
    for (axis = 0u; axis < 3u; ++axis) {
        if (references[axis].kind != XPORT_MEMORY_REF_HOST &&
            references[axis].kind != XPORT_MEMORY_REF_GUEST)
            abort();
        if (references[axis].kind == XPORT_MEMORY_REF_HOST &&
            !references[axis].host_pointer)
            abort();
    }
    for (axis = 0u; axis < 3u; ++axis) {
        word = first.kind == XPORT_MEMORY_REF_GUEST ?
            r_u32(first.guest_address + axis * 4u) :
            ((const uint32 *)first.host_pointer)[axis];
        start[axis] = draft_missing_call(0x8001D590u, word);
    }
    for (axis = 0u; axis < 3u; ++axis) {
        word = second.kind == XPORT_MEMORY_REF_GUEST ?
            r_u32(second.guest_address + axis * 4u) :
            ((const uint32 *)second.host_pointer)[axis];
        end[axis] = draft_missing_call(0x8001D590u, word);
    }
    if (duration < 1) {
        for (axis = 0u; axis < 3u; ++axis) {
            if (output.kind == XPORT_MEMORY_REF_GUEST)
                w_u32(output.guest_address + axis * 4u, 0u);
            else
                ((uint32 *)output.host_pointer)[axis] = 0u;
        }
        return;
    }
    delta = draft_missing_call(0x8001D3F0u, end[0], start[0]);
    divisor = draft_missing_call(0x8001D590u, (uint32)duration);
    for (axis = 0u; axis < 3u; ++axis) {
        if (axis != 0u)
            delta = draft_missing_call(0x8001D3F0u, end[axis], start[axis]);
        delta = draft_missing_call(0x8001D1F0u, delta, divisor);
        word = draft_missing_call(0x8001E11Cu, delta);
        if (output.kind == XPORT_MEMORY_REF_GUEST)
            w_u32(output.guest_address + axis * 4u, word);
        else
            ((uint32 *)output.host_pointer)[axis] = word;
    }
}

void sub_800539F4(uint32 parameters, uint32 first, uint32 second)
{
    uint32 row, axis, start[3], end[3], output[4], destination;
    sint32 duration;
    FUNCTION_MARKER(0x800539F4, "SHELL.BIN");
    duration = r_s32(parameters + 0x98);
    for (row = 0; row < 3; ++row) {
        for (axis = 0; axis < 3; ++axis)
            start[axis] = (uint32)r_s16(first + row * 6 + axis * 2) << 4;
        for (axis = 0; axis < 3; ++axis)
            end[axis] = (uint32)r_s16(second + row * 6 + axis * 2) << 4;
        destination = parameters + 0x164 + row * 16;
        /* legacy repair: the original fourth private output word has no producer */
        output[3] = 0;
        shell_sub_80063CF4(xport_host_ref(start), xport_host_ref(end),
            duration, xport_host_ref(output));
        for (axis = 0; axis < 4; ++axis) w_u32(destination + axis * 4, output[axis]);
        for (axis = 0; axis < 3; ++axis)
            start[axis] = (uint32)r_s16(first + 0x20 + row * 2 + axis * 6) << 4;
        for (axis = 0; axis < 3; ++axis)
            end[axis] = (uint32)r_s16(second + 0x20 + row * 2 + axis * 6) << 4;
        destination = parameters + 0x194 + row * 16;
        output[3] = 0;
        shell_sub_80063CF4(xport_host_ref(start), xport_host_ref(end),
            duration, xport_host_ref(output));
        for (axis = 0; axis < 4; ++axis) w_u32(destination + axis * 4, output[axis]);
    }
    for (row = 0; row < 2; ++row) {
        for (axis = 0; axis < 3; ++axis)
            start[axis] = r_u8(first + 0x40 + axis) << 16;
        for (axis = 0; axis < 3; ++axis)
            end[axis] = r_u8(second + 0x40 + axis) << 16;
        destination = parameters + 0x1C4 + row * 16;
        output[3] = 0;
        shell_sub_80063CF4(xport_host_ref(start), xport_host_ref(end),
            duration, xport_host_ref(output));
        for (axis = 0; axis < 4; ++axis) w_u32(destination + axis * 4, output[axis]);
    }
}

uint32 sub_8005A430(uint32 screen)
{
    uint32 enabled, data, count, first_button, second_button = 0, pressed, bank, selected;
    FUNCTION_MARKER(0x8005A430, "SHELL.BIN");
    enabled = r_u8(0x8007BA88);
    data = r_u32(screen + 0x50);
    if (!enabled) return 0;
    if (r_u8(0x8007BBC4)) return 0;
    count = r_u32(0x8007BBD0);
    if ((sint32)count <= 0) {
        w_u8(0x8007BBB1, 1);
        return 10;
    }
    w_u32(0x8007BBD0, count - 1);
    first_button = shell_sub_8005F258(22) & 255;
    pressed = first_button;
    if (!pressed) {
        second_button = shell_sub_8005F258(24) & 255;
        pressed = second_button;
    }
    if (!pressed) pressed = shell_sub_8005F258(30) & 255;
    if (!pressed) pressed = shell_sub_8005F258(32) & 255;
    if (pressed) {
        w_u32(0x8007BBD0, 960);
        if (first_button || second_button) return 2;
        selected = r_u32(screen + 0x1C);
        selected = r_u32(selected + 0x38);
        if (selected >= 2) return 2;
        shell_ui_sound_native(data, 23, 0x5C);
        return 0;
    }
    if ((shell_sub_8005F258(2) & 255) || (shell_sub_8005F258(14) & 255)) {
        bank = r_u32(data);
        w_u32(0x8007BBD0, 960);
        shell_ui_sound_bank_native(bank, 5, 0x14);
        return 3;
    }
    if ((shell_sub_8005F258(3) & 255) || (shell_sub_8005F258(15) & 255)) {
        bank = r_u32(data);
        w_u32(0x8007BBD0, 960);
        shell_ui_sound_bank_native(bank, 5, 0x14);
        return 4;
    }
    return 0;
}

uint32 shell_sub_8005F258(uint32 button)
{
    uint32 offset = button * 4, alias;
    FUNCTION_MARKER(0x8005F258, "SHELL.BIN");
    if (r_u8(0x8007BD66 + offset) != 0 && button - 18 >= 8 &&
        r_u8(0x8007BD67 + offset) == 0) {
        w_u8(0x8007BD67 + offset, 1);
        if ((sint32)button < 18) {
            w_u8(0x8007BCDF + offset, 1);
            return 1;
        }
        if ((sint32)button < 26) return 1;
        alias = r_u32(0x8007BCA8 + (button - 26) * 4);
        if (alias == 0xFFFFFFFF) return 1;
        w_u8(0x8007BCDF + alias * 4, 1);
        w_u8(0x8007BD67 + alias * 4, 1);
        return 1;
    }
    if (r_u8(0x8007BCDE + offset) == 0 || button - 26 < 8 ||
        r_u8(0x8007BCDF + offset) != 0) return 0;
    w_u8(0x8007BCDF + offset, 1);
    if ((sint32)button < 18) {
        w_u8(0x8007BD67 + offset, 1);
        return 1;
    }
    if ((sint32)button >= 26) return 1;
    alias = r_u32(0x8007BC88 + (button - 18) * 4);
    if (alias == 0xFFFFFFFF) return 1;
    w_u8(0x8007BCDF + alias * 4, 1);
    w_u8(0x8007BD67 + alias * 4, 1);
    return 1;
}



sint32 shell_sub_8003CA30(uint32 animation)
{
    uint32 model, frame, next, sequence, index, axis, words[4];
    uint32 source, target, accumulator, step, shift, values[3];
    uint32 previous, descriptor, source_vertices, selector, bytes, destination;
    sint32 selected, count, vertex, difference;
    FUNCTION_MARKER(0x8003CA30u, "SHELL.BIN");
    if (!animation) return -2;
    model = r_u32(animation + 84u);
    if (!model) return -5;
    if (!r_u8(animation + 88u)) return -7;
    frame = r_u32(animation + 72u);
    w_u32(frame + 836u, 0u);
    frame = r_u32(animation + 72u);
    for (index = 0u; index < 64u; index += 4u) {
        for (axis = 0u; axis < 4u; ++axis)
            words[axis] = r_u32(frame + 24u + (index + axis) * 4u);
        for (axis = 0u; axis < 4u; ++axis)
            w_u32(frame + 292u + (index + axis) * 4u, words[axis]);
    }
    for (axis = 0u; axis < 3u; ++axis) words[axis] = r_u32(frame + 280u + axis * 4u);
    for (axis = 0u; axis < 3u; ++axis) w_u32(frame + 548u + axis * 4u, words[axis]);
    next = r_u32(r_u32(animation + 72u) + 4u);
    w_u32(animation + 72u, next);
    if (!next) w_u32(animation + 72u, r_u32(animation + 64u));
    frame = r_u32(animation + 72u);
    selected = (sint32)r_u32(frame + 20u);
    if (selected <= (sint32)(r_u32(model + 12u) - 1u)) {
        sequence = r_u32(model);
        for (index = 0u; (sint32)index < selected; ++index)
            sequence = r_u32(sequence + 4u);
        previous = r_u32(model + 1248u);
        w_u32(model + 8u, sequence);
        w_u8(model + 16u, 0u);
        w_u32(model + 1252u, previous);
        w_u32(sequence + 20u, r_u32(sequence + 12u));
    }
    frame = r_u32(animation + 72u);
    if (r_u32(frame + 16u) != 1u) return 0;
    next = r_u32(frame + 4u);
    source_vertices = r_u32(model + 1268u);
    if (!next) next = r_u32(animation + 64u);
    sequence = r_u32(r_u32(animation + 84u));
    selector = r_u32(next + 20u);
    while (sequence && r_u32(sequence + 8u) != selector)
        sequence = r_u32(sequence + 4u);
    accumulator = r_u32(animation + 104u);
    descriptor = r_u32(sequence + 12u);
    step = r_u32(animation + 108u);
    target = r_u32(descriptor + 12u);
    frame = r_u32(animation + 72u);
    count = r_s32(model + 1264u);
    shift = r_u32(frame + 844u) & 31u;
    source = source_vertices;
    for (vertex = 0; vertex < count; ++vertex) {
        for (axis = 0u; axis < 3u; ++axis)
            w_u32(accumulator + axis * 4u,
                (uint32)r_s16(source + axis * 2u) << 16);
        for (axis = 0u; axis < 3u; ++axis)
            values[axis] = (uint32)r_s16(target + axis * 2u) << 16;
        for (axis = 0u; axis < 3u; ++axis) {
            difference = (sint32)(values[axis] - r_u32(accumulator + axis * 4u));
            w_u32(step + axis * 4u, difference >> shift);
        }
        source += 8u;
        target += 8u;
        accumulator += 16u;
        step += 16u;
    }
    bytes = r_u32(model + 1264u) << 3;
    destination = r_u32(animation + 100u);
    draft_missing_call(0x800154ECu, destination, source_vertices, bytes);
    return 0;
}

uint32 shell_sub_8004C328(uint32 screen)
{
    uint32 group, image, widget, texture, model;
    FUNCTION_MARKER(0x8004C328u, "SHELL.BIN");
    if (!screen) return (uint32)-2;
    for (group = r_u32(screen + 32u); group; group = r_u32(group + 180u)) {
        image = r_u32(group + 112u);
        if (image) {
            texture = r_u32(image + 28);
            if (texture) {
                if (shell_sub_8003D890(texture) < 0) return (uint32)-4;
                w_u32(image + 28, 0);
            }
        }
        widget = r_u32(group + 136u);
        if (widget) {
            model = r_u32(widget + 64u);
            if (model) {
                if ((sint32)draft_missing_call(0x80053358u, model) < 0) return (uint32)-4;
                w_u32(r_u32(group + 136u) + 64u, 0u);
            }
            widget = r_u32(group + 136u);
            texture = r_u32(widget + 56u);
            if (texture) {
                if (shell_sub_8003D890(texture) < 0) return (uint32)-4;
                w_u32(r_u32(group + 136u) + 56u, 0u);
            }
            widget = r_u32(group + 136);
            texture = r_u32(widget + 60u);
            if (texture) {
                if (shell_sub_8003D890(texture) < 0) return (uint32)-4;
                w_u32(r_u32(group + 136u) + 60u, 0u);
            }
        }
        for (image = r_u32(group + 120u); image; image = r_u32(image + 208u)) {
            texture = r_u32(image + 28u);
            if (texture) {
                if (shell_sub_8003D890(texture) < 0) return (uint32)-4;
                w_u32(image + 28u, 0u);
            }
        }
        for (widget = r_u32(group + 144u); widget; widget = r_u32(widget + 312u)) {
            model = r_u32(widget + 64u);
            if (model) {
                if ((sint32)draft_missing_call(0x80053358u, model) < 0) return (uint32)-4;
                w_u32(widget + 64u, 0u);
            }
            texture = r_u32(widget + 56u);
            if (texture) {
                if (shell_sub_8003D890(texture) < 0) return (uint32)-4;
                w_u32(widget + 56u, 0u);
            }
            texture = r_u32(widget + 60u);
            if (texture) {
                if (shell_sub_8003D890(texture) < 0) return (uint32)-4;
                w_u32(widget + 60u, 0u);
            }
        }
    }
    return 0u;
}

uint32 shell_sub_80053314(uint32 model);

uint32 shell_sub_80053358(uint32 model)
{
    static const uint32 fields[8] = {36u, 44u, 52u, 60u, 68u, 132u, 116u, 120u};
    uint32 index;
    FUNCTION_MARKER(0x80053358u, "SHELL.BIN");
    if ((sint32)shell_sub_80053314(model) < 0) return (uint32)-4;
    for (index = 0u; index < 8u; ++index)
        shell_sub_80045328(r_u32(model + fields[index]));
    if (!r_u8(model + 17u)) {
        shell_sub_80045328(r_u32(model + 104u));
        shell_sub_80045328(r_u32(model + 108u));
    }
    shell_sub_80045328(model);
    return 0u;
}

uint32 shell_sub_80053070(uint32 frame)
{
    uint32 sequence, next, previous;
    FUNCTION_MARKER(0x80053070u, "SHELL.BIN");
    next = r_u32(frame + 4u);
    sequence = r_u32(frame + 16u);
    if (next) {
        w_u32(next, r_u32(frame));
        previous = r_u32(frame);
        if (!previous) goto update_endpoints;
        w_u32(previous + 4u, r_u32(frame + 4u));
    }
    previous = r_u32(frame);
    if (previous) {
        w_u32(previous + 4u, r_u32(frame + 4u));
        next = r_u32(frame + 4u);
        if (next) w_u32(next, r_u32(frame));
    }
update_endpoints:
    if (r_u32(sequence + 12u) == frame) w_u32(sequence + 12u, r_u32(frame + 4u));
    if (r_u32(sequence + 16u) == frame) w_u32(sequence + 16u, r_u32(frame));
    shell_sub_80045328(frame);
    w_u32(sequence + 24u, r_u32(sequence + 24u) - 1u);
    return 0u;
}

uint32 shell_sub_800532D0(uint32 sequence)
{
    uint32 frame;
    FUNCTION_MARKER(0x800532D0u, "SHELL.BIN");
    while (r_u32(sequence + 12u) != 0u) {
        frame = r_u32(sequence + 12u);
        if ((sint32)shell_sub_80053070(frame) < 0) return (uint32)-4;
    }
    return 0u;
}

uint32 shell_sub_800531D8(uint32 sequence)
{
    uint32 model, next, previous;
    FUNCTION_MARKER(0x800531D8u, "SHELL.BIN");
    model = r_u32(sequence + 28u);
    shell_sub_800532D0(sequence);
    next = r_u32(sequence + 4u);
    if (next) {
        w_u32(next, r_u32(sequence));
        previous = r_u32(sequence);
        if (!previous) goto update_endpoints;
        w_u32(previous + 4u, r_u32(sequence + 4u));
    }
    previous = r_u32(sequence);
    if (previous) {
        w_u32(previous + 4u, r_u32(sequence + 4u));
        next = r_u32(sequence + 4u);
        if (next) w_u32(next, r_u32(sequence));
    }
update_endpoints:
    if (r_u32(model) == sequence) w_u32(model, r_u32(sequence + 4u));
    if (r_u32(model + 4u) == sequence) w_u32(model + 4u, r_u32(sequence));
    shell_sub_80045328(sequence);
    w_u32(model + 12u, r_u32(model + 12u) - 1u);
    return 0u;
}

uint32 shell_sub_80053314(uint32 model)
{
    uint32 sequence;
    FUNCTION_MARKER(0x80053314u, "SHELL.BIN");
    while (r_u32(model) != 0u) {
        sequence = r_u32(model);
        if ((sint32)shell_sub_800531D8(sequence) < 0) return (uint32)-4;
    }
    return 0u;
}

void shell_sub_8003F014(uint32 screen)
{
    FUNCTION_MARKER(0x8003F014u, "SHELL.BIN");
    shell_sub_8004E16C(r_u32(screen + 80u));
}

static void brief_advance_group(uint32 screen, uint32 link, uint32 endpoint, uint32 group, uint32 reload_current)
{
    uint32 index, selection, disabled;
    sint32 count;
    if (!screen || !r_u32(screen + endpoint)) return;
    count = r_s32(screen + 40u);
    if (reload_current) group = r_u32(screen + 28u);
    if (count <= 0) return;
    index = 0u;
    for (;;) {
        group = r_u32(group + link);
        if (!group) group = r_u32(screen + endpoint);
        disabled = r_u8(group + 81u);
        ++index;
        if (!disabled) {
            selection = r_u32(screen + 44u);
            w_u32(screen + 28u, group);
            if (selection) w_u32(selection, r_u32(group + 56u));
            return;
        }
        if ((sint32)index >= r_s32(screen + 40u)) return;
    }
}

static void brief_group_sound(uint32 data)
{
    uint32 bank = r_u32(data), voice, table, left, right, rate, variation;
    sint32 bank_id;
    if (!bank) { w_u32(0x8007C218u, (uint32)-2); return; }
    voice = shell_sub_8006349C();
    table = r_u32(bank + 12u);
    w_u32(0x8007C374u, voice);
    w_u32(table + 20u, voice);
    bank_id = r_s16(bank);
    left = r_u8(bank + 16u);
    right = r_u8(bank + 17u);
    rate = r_u32(bank + 4u);
    variation = r_u32(bank + 8u);
    shell_sub_80063510(bank_id, 5, voice, left, right, rate, variation);
}

void shell_sub_8003F6EC(uint32 screen, uint32 result)
{
    uint32 data, target, group, enabled;
    FUNCTION_MARKER(0x8003F6ECu, "SHELL.BIN");
    enabled = r_u8(0x8007BB10u);
    data = r_u32(screen + 80u);
    if (!enabled) return;
    if (r_u32(0x8007BB14u) == 2u) {
        w_u8(screen + 117u, 1u);
        if (!r_u8(0x8007A250u)) {
            target = r_u32(r_u32(screen + 28u) + 60u);
            if (target) { w_u32(0x8007BA68u, target); return; }
        }
        w_u8(0x8007BFFDu, 1u);
        return;
    }
    if (result == 6u) { shell_sub_8004DE14(); return; }
    if (result == 3u) {
        group = r_u32(screen + 28u);
        if (!r_u32(group + 180u)) {
            w_u8(0x8007A250u, 1u);
            shell_sub_8004DE14();
            return;
        }
        brief_advance_group(screen, 180u, 32u, group, 0u);
    }
    if (result == 2u) {
        w_u8(0x8007A250u, 1u);
        shell_sub_8004DE14();
        return;
    }
    if (result == 4u && r_u32(r_u32(screen + 28u) + 180u)) {
        brief_group_sound(data);
        brief_advance_group(screen, 180u, 32u, 0u, 1u);
    }
    if (result != 5u || !r_u32(r_u32(screen + 28u) + 176u)) return;
    brief_group_sound(data);
    brief_advance_group(screen, 176u, 36u, 0u, 1u);
}

uint32 shell_sub_8005F5E4(uint32 resource)
{
    FUNCTION_MARKER(0x8005F5E4u, "SHELL.BIN");
    if (!resource) return (uint32)-2;
    shell_sub_80045328(resource);
    return 0u;
}

uint32 shell_sub_80049324(uint32 screen)
{
    static const uint32 list_fields[4] = {100u, 120u, 164u, 144u};
    static const uint32 destructors[4] = {0x80049A6Cu, 0x80049B54u, 0x80049DA8u, 0x80049C60u};
    uint32 callback, node, group, field, index, next, previous;
    FUNCTION_MARKER(0x80049324u, "SHELL.BIN");
    if (!screen) return (uint32)-2;
    callback = r_u32(screen + 88u);
    if (callback) shell_screen_call_native(callback, screen);
    if ((sint32)shell_sub_8004C328(screen) < 0) return (uint32)-4;
    while (r_u32(screen + 32u)) {
        node = r_u32(screen + 32u);
        if ((sint32)draft_missing_call(0x800496A0u, node) < 0) return (uint32)-4;
    }
    while (r_u32(screen + 52u)) {
        node = r_u32(screen + 52u);
        if ((sint32)draft_missing_call(0x800498E8u, node) < 0) return (uint32)-4;
    }
    for (field = 64u; field <= 68u; field += 4u) {
        group = r_u32(screen + field);
        if (!group) continue;
        for (index = 0u; index < 4u; ++index) {
            while (r_u32(group + list_fields[index])) {
                node = r_u32(group + list_fields[index]);
                if ((sint32)draft_missing_call(destructors[index], node) < 0) return (uint32)-4;
                group = r_u32(screen + field);
            }
            if (index == 1u) group = r_u32(screen + field);
        }
        shell_sub_80045328(r_u32(screen + field));
    }
    node = r_u32(screen + 72u);
    if (node) shell_sub_80045328(node);
    next = r_u32(screen + 128u);
    if (next) {
        w_u32(next + 124u, r_u32(screen + 124u));
        previous = r_u32(screen + 124u);
        if (!previous) goto update_screen_endpoints;
        w_u32(previous + 128u, r_u32(screen + 128u));
    }
    previous = r_u32(screen + 124u);
    if (previous) {
        w_u32(previous + 128u, r_u32(screen + 128u));
        next = r_u32(screen + 128u);
        if (next) w_u32(next + 124u, r_u32(screen + 124u));
    }
update_screen_endpoints:
    native_forget_screen(screen);
    if (r_u32(0x8007BA6Cu) == screen) w_u32(0x8007BA6Cu, r_u32(screen + 128u));
    if (r_u32(0x8007BA70u) == screen) w_u32(0x8007BA70u, r_u32(screen + 124u));
    shell_sub_80045328(screen);
    w_u32(0x8007BA74u, r_u32(0x8007BA74u) - 1u);
    return 0u;
}

uint32 shell_sub_800492D0(void)
{
    uint32 screen;
    FUNCTION_MARKER(0x800492D0u, "SHELL.BIN");
    if (!r_u32(0x8007BA6C)) return 0;
    do {
        screen = r_u32(0x8007BA6C);
        if ((sint32)shell_sub_80049324(screen) < 0) return (uint32)-4;
    } while (r_u32(0x8007BA6C));
    return 0u;
}



sint32 shell_sub_80049A6C(uint32 node)
{
    uint32 owner, next, previous;
    FUNCTION_MARKER(0x80049A6C, "SHELL.BIN");
    if (!node) return -2;
    next = r_u32(node + 0x80);
    owner = r_u32(node + 0x84);
    if (next) {
        w_u32(next + 0x7c, r_u32(node + 0x7c));
        previous = r_u32(node + 0x7c);
        if (!previous) goto update_owner;
        w_u32(previous + 0x80, r_u32(node + 0x80));
    }
    previous = r_u32(node + 0x7c);
    if (previous) {
        w_u32(previous + 0x80, r_u32(node + 0x80));
        next = r_u32(node + 0x80);
        if (next) w_u32(next + 0x7c, r_u32(node + 0x7c));
    }
update_owner:
    if (r_u32(owner + 0x64) == node)
        w_u32(owner + 0x64, r_u32(node + 0x80));
    if (r_u32(owner + 0x68) == node)
        w_u32(owner + 0x68, r_u32(node + 0x7c));
    shell_sub_80045328(node);
    w_u32(owner + 0x6c, r_u32(owner + 0x6c) - 1);
    return 0;
}

uint32 shell_sub_80049B54(uint32 node)
{
    uint32 owner, next, previous, texture;
    FUNCTION_MARKER(0x80049B54u, "SHELL.BIN");
    if (!node) return (uint32)-2;
    texture = r_u32(node + 28u);
    owner = r_u32(node + 212u);
    if (texture) shell_sub_8003D890(texture);
    next = r_u32(node + 208u);
    if (next) {
        w_u32(next + 204u, r_u32(node + 204u));
        previous = r_u32(node + 204u);
        if (!previous) goto update_endpoints;
        w_u32(previous + 208u, r_u32(node + 208u));
    }
    previous = r_u32(node + 204u);
    if (previous) {
        w_u32(previous + 208u, r_u32(node + 208u));
        next = r_u32(node + 208u);
        if (next) w_u32(next + 204u, r_u32(node + 204u));
    }
update_endpoints:
    if (r_u32(owner + 120u) == node) w_u32(owner + 120u, r_u32(node + 208u));
    if (r_u32(owner + 124u) == node) w_u32(owner + 124u, r_u32(node + 204u));
    shell_sub_80045328(node);
    w_u32(owner + 128u, r_u32(owner + 128u) - 1u);
    return 0u;
}

sint32 shell_sub_80049DA8(uint32 node)
{
    uint32 owner, next, previous;
    FUNCTION_MARKER(0x80049DA8, "SHELL.BIN");
    if (!node) return -2;
    next = r_u32(node + 0x54);
    owner = r_u32(node + 0x58);
    if (next) {
        w_u32(next + 0x50, r_u32(node + 0x50));
        previous = r_u32(node + 0x50);
        if (!previous) goto update_owner;
        w_u32(previous + 0x54, r_u32(node + 0x54));
    }
    previous = r_u32(node + 0x50);
    if (previous) {
        w_u32(previous + 0x54, r_u32(node + 0x54));
        next = r_u32(node + 0x54);
        if (next) w_u32(next + 0x50, r_u32(node + 0x50));
    }
update_owner:
    if (r_u32(owner + 0xa4) == node)
        w_u32(owner + 0xa4, r_u32(node + 0x54));
    if (r_u32(owner + 0xa8) == node)
        w_u32(owner + 0xa8, r_u32(node + 0x50));
    shell_sub_80045328(node);
    w_u32(owner + 0xac, r_u32(owner + 0xac) - 1);
    return 0;
}

uint32 shell_sub_80049C60(uint32 node)
{
    uint32 owner, next, previous, allocation;
    FUNCTION_MARKER(0x80049C60u, "SHELL.BIN");
    if (!node) return (uint32)-2;
    allocation = r_u32(node + 64u);
    owner = r_u32(node + 316u);
    if (allocation) {
        shell_sub_80053358(allocation);
        w_u32(node + 64u, 0u);
    }
    allocation = r_u32(node + 56u);
    if (allocation) {
        shell_sub_8003D890(allocation);
        w_u32(node + 56u, 0u);
    }
    allocation = r_u32(node + 60u);
    if (allocation) {
        shell_sub_8003D890(allocation);
        w_u32(node + 60u, 0u);
    }
    next = r_u32(node + 312u);
    if (next) {
        w_u32(next + 308u, r_u32(node + 308u));
        previous = r_u32(node + 308u);
        if (!previous) goto update_endpoints;
        w_u32(previous + 312u, r_u32(node + 312u));
    }
    previous = r_u32(node + 308u);
    if (previous) {
        w_u32(previous + 312u, r_u32(node + 312u));
        next = r_u32(node + 312u);
        if (next) w_u32(next + 308u, r_u32(node + 308u));
    }
update_endpoints:
    if (r_u32(owner + 144u) == node) w_u32(owner + 144u, r_u32(node + 312u));
    if (r_u32(owner + 148u) == node) w_u32(owner + 148u, r_u32(node + 308u));
    shell_sub_80045328(node);
    w_u32(owner + 152u, r_u32(owner + 152u) - 1u);
    return 0u;
}
