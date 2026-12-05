#include "batch.h"

typedef struct EVAL_FORMAT_ARGUMENT
{
    sint32 value;
    uint32 consumed;
} EVAL_FORMAT_ARGUMENT;

static sint32 eval_stats_read_number(void *context, PsxFormatArgumentKind kind, PsxFormatArgument *argument)
{
    EVAL_FORMAT_ARGUMENT *number = context;
    if (kind != PSX_FORMAT_SIGNED_WORD || number->consumed) return 0;
    argument->value = number->value;
    number->consumed = 1;
    return 1;
}

static uint32 eval_stats_unsigned_float(uint32 value)
{
    uint32 bits;
    if ((sint32)value >= 0) return psx_float_bits(__floatsisf(value));
    value = (value >> 1) | (value & 1);
    bits = psx_float_bits(__floatsisf(value));
    /* TODO: bind the missing single-precision addition SDK entry */
    return draft_missing_call(0x8001D930, bits, bits);
}

static uint32 eval_stats_find_item(uint32 screen, uint32 name)
{
    uint32 item, offset, equal;
    uint8 left, right;
    item = r_u32(screen + 0x20);
    while (item) {
        offset = 0;
        equal = 1;
        while (r_u8(item + offset)) {
            left = draft_missing_call(0x8001E2AC, (uint32)r_u8(item + offset));
            right = draft_missing_call(0x8001E2AC, (uint32)r_u8(name + offset));
            if (left != right) {
                equal = 0;
                break;
            }
            ++offset;
        }
        right = r_u8(name + offset);
        if (equal && !right) return item;
        item = r_u32(item + 0xB4);
    }
    return 0;
}

static uint32 eval_stats_find_image(uint32 group, sint32 id)
{
    uint32 last, image;
    if (!group || id < 0) return 0;
    last = r_u32(group + 0x80) - 1;
    if ((sint32)last < id) return 0;
    image = r_u32(group + 0x78);
    while (image) {
        if (r_u32(image + 0xD8) == id) return image;
        image = r_u32(image + 0xD0);
    }
    return 0;
}

static void eval_stats_play_sample(uint32 slot, uint32 sample)
{
    uint32 bank, voice, table, left, right, rate, variation;
    sint32 bank_id;
    bank = r_u32(slot);
    if (!bank) {
        w_u32(0x8007C218, -2);
        return;
    }
    voice = shell_sub_8006349C();
    table = r_u32(bank + 0x0C);
    w_u32(0x8007C374, voice);
    w_u32(table + sample * 4, voice);
    bank_id = r_s16(bank);
    left = r_u8(bank + 0x10);
    right = r_u8(bank + 0x11);
    rate = r_u32(bank + 4);
    variation = r_u32(bank + 8);
    shell_sub_80063510(bank_id, sample, voice, left, right, rate, variation);
}

void sub_800711B0(uint32 screen)
{
    uint32 maximum = 0, best = 0, index, value, item, image;
    FUNCTION_MARKER(0x800711B0, "SHELL.BIN");
    for (index = 0; index < 13; ++index) {
        value = r_u32(0x8003860C + index * 4);
        if (value >= maximum) {
            maximum = value;
            best = index;
        }
    }
    item = eval_stats_find_item(screen, 0x8003B94C);
    if (!maximum) {
        w_u8(item + 0x50, 1);
    } else {
        w_u8(item + 0x50, 0);
        image = eval_stats_find_image(item, best);
        w_u32(item + 0x74, image);
    }
}

void sub_80071374(uint32 screen, sint32 value, uint32 destination)
{
    EVAL_FORMAT_ARGUMENT number;
    FUNCTION_MARKER(0x80071374, "SHELL.BIN");

    if (value > 999999) {
        draft_missing_call(0x8001AD48, destination, (uint32)0x8003B960);
        return;
    }
    number.value = value;
    number.consumed = 0;
    psx_format_arguments(xport_guest_ref(destination), xport_guest_ref(0x8003B968),
        xport_guest_ref(0x8002E168), eval_stats_read_number, &number);
}

void sub_800713C8(uint32 screen)
{
    static const uint32 remaining_stats[10] = {
        0x800385E4, 0x800385E8, 0x800385EC, 0x800385F0, 0x800385F4,
        0x800385F8, 0x800385FC, 0x80038604, 0x80038600, 0x80038608
    };
    uint32 data, work, shots, hits, numerator, denominator, quotient, product, index;
    sint32 value, percent;
    FUNCTION_MARKER(0x800713C8, "SHELL.BIN");
    data = r_u32(screen + 0x50);
    work = r_u32(data);
    value = r_s32(0x800385DC);
    sub_80071374(screen, value, work + 0x1860);
    work = r_u32(data);
    value = r_s32(0x800385E0);
    sub_80071374(screen, value, work + 0x1867);
    shots = r_u32(0x800385DC);
    if (!shots) {
        percent = 0;
    } else {
        hits = r_u32(0x800385E0);
        numerator = eval_stats_unsigned_float(hits);
        shots = r_u32(0x800385DC);
        denominator = eval_stats_unsigned_float(shots);
        quotient = psx_float_bits(__divsf3(psx_float_value(numerator), psx_float_value(denominator)));
        product = __mulsf3PSX(quotient, 0x42C80000);
        percent = __fixsfsi(psx_float_value(product));
    }
    if (percent > 100) percent = 100;
    if (percent < 0) percent = 0;
    work = r_u32(data);
    sub_80071374(screen, percent, work + 0x186E);
    for (index = 0; index < 10; ++index) {
        work = r_u32(data);
        value = r_s32(remaining_stats[index]);
        sub_80071374(screen, value, work + 0x1875 + index * 7);
    }
}

void sub_80071694(uint32 screen)
{
    uint32 data, frame, row, column, offset, work, packet;
    uint8 command;
    FUNCTION_MARKER(0x80071694, "SHELL.BIN");
    data = r_u32(screen + 0x50);
    for (frame = 0; frame < 2; ++frame) {
        for (row = 0; row < 13; ++row) {
            for (column = 0; column < 6; ++column) {
                offset = frame * 0xC30 + row * 0xF0 + column * 0x28;
                work = r_u32(data);
                w_u8(work + offset + 3, 9);
                work = r_u32(data);
                w_u8(work + offset + 7, 0x2C);
                work = r_u32(data);
                packet = work + offset;
                command = r_u8(packet + 7);
                w_u8(packet + 7, command & 0xFD);
            }
        }
    }
    sub_80071778(screen, 0);
    sub_80071778(screen, 1);
}

void sub_80071778(uint32 screen, uint32 frame)
{
    uint32 data, index, frame_offset, work, x, y, packets, text;
    FUNCTION_MARKER(0x80071778, "SHELL.BIN");
    frame_offset = frame * 0xC30;
    data = r_u32(screen + 0x50);
    for (index = 0; index < 13; ++index) {
        work = r_u32(data);
        y = r_u32(0x8007E8B4 + index * 8);
        x = r_u32(0x8007E8B0 + index * 8);
        packets = work + frame_offset + index * 0xF0;
        text = work + 0x1860 + index * 7;
        sub_80071834(screen, text, packets, x, y);
    }
}

void sub_80071834(uint32 screen, uint32 text, uint32 packets, uint32 x, uint32 y)
{
    uint32 item, index = 0, character, image, texture_table, texture, step;
    sint32 glyph;
    uint8 byte;
    uint16 half;
    FUNCTION_MARKER(0x80071834, "SHELL.BIN");
    item = eval_stats_find_item(screen, 0x8003B96C);
    while ((character = r_u8(text + index)) != 0) {
        glyph = (sint32)character - 0x30;
        image = eval_stats_find_image(item, glyph);
        texture_table = r_u32(image + 0x1C);
        texture = r_u32(texture_table);
        byte = r_u8(texture + 0x34);
        w_u8(packets + 0x0C, byte);
        byte = r_u8(texture + 0x35);
        w_u8(packets + 0x0D, byte);
        byte = r_u8(texture + 0x36);
        w_u8(packets + 0x14, byte);
        byte = r_u8(texture + 0x37);
        w_u8(packets + 0x15, byte);
        byte = r_u8(texture + 0x38);
        w_u8(packets + 0x1C, byte);
        byte = r_u8(texture + 0x39);
        w_u8(packets + 0x1D, byte);
        byte = r_u8(texture + 0x3A);
        w_u8(packets + 0x24, byte);
        byte = r_u8(texture + 0x3B);
        w_u8(packets + 0x25, byte);
        half = r_u16(texture + 0x32);
        w_u16(packets + 0x16, half);
        half = r_u16(texture + 0x30);
        w_u16(packets + 8, x);
        w_u16(packets + 0x0A, y);
        w_u16(packets + 0x0E, half);
        half = r_u16(texture + 0x20);
        w_u16(packets + 0x12, y);
        w_u16(packets + 0x18, x);
        w_u16(packets + 0x10, half + x - 1);
        half = r_u16(texture + 0x24);
        w_u16(packets + 0x1A, half + y - 1);
        half = r_u16(texture + 0x20);
        w_u16(packets + 0x20, half + x - 1);
        half = r_u16(texture + 0x24);
        w_u16(packets + 0x22, half + y - 1);
        byte = r_u8(image + 0x90);
        w_u8(packets + 4, byte);
        byte = r_u8(image + 0x91);
        w_u8(packets + 5, byte);
        byte = r_u8(image + 0x92);
        ++index;
        w_u8(packets + 6, byte);
        step = r_u32(texture + 0x20);
        packets += 0x28;
        x += step;
    }
}

uint32 sub_80071EE8(uint32 screen)
{
    uint32 data, slot;
    uint8 active;
    FUNCTION_MARKER(0x80071EE8, "SHELL.BIN");
    data = r_u32(screen + 0x50);
    active = r_u8(0x8007BA88);
    slot = data + 4;
    if (!active) return 0;
    if ((uint8)shell_sub_8005F258(12) || (uint8)shell_sub_8005F258(7)) {
        eval_stats_play_sample(slot, 6);
        return 2;
    }
    if ((uint8)shell_sub_8005F258(6)) {
        eval_stats_play_sample(slot, 7);
        return 2;
    }
    return 0;
}
