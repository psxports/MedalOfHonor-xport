#include "batch.h"
#include "xport_trace.h"

typedef struct
{
    uint32 value;
    sint32 consumed;
} PMEVAL_FORMAT_ARGUMENT;

static sint32 pmeval_read_unsigned_argument(void *context, PsxFormatArgumentKind kind, PsxFormatArgument *argument)
{
    PMEVAL_FORMAT_ARGUMENT *input = context;
    if (input->consumed || kind != PSX_FORMAT_UNSIGNED_WORD)
        return 0;
    argument->value = input->value;
    input->consumed = 1;
    return 1;
}

static uint32 pmeval_unsigned_float_bits(uint32 value)
{
    uint32 bits;
    if ((sint32)value >= 0)
        return psx_float_bits(__floatsisf(value));
    value = (value >> 1) | (value & 1);
    bits = psx_float_bits(__floatsisf(value));
    /* TODO: bind the missing single-precision addition SDK entry */
    return draft_missing_call(0x8001D930, bits, bits);
}

static uint32 pmeval_text_find_item(uint32 head, uint32 name)
{
    while (head != 0)
    {
        uint32 offset = 0;
        sint32 comparison = 0;
        if (r_u8(head) != 0)
        {
            for (;;)
            {
                uint32 left = draft_missing_call(0x8001E2AC,
                    (uint32)r_u8(head + offset)) & 255;
                uint32 right = draft_missing_call(0x8001E2AC,
                    (uint32)r_u8(name + offset)) & 255;
                if (right < left)
                {
                    comparison = 1;
                    break;
                }
                if (left < right)
                {
                    comparison = -1;
                    break;
                }
                ++offset;
                if (r_u8(head + offset) == 0)
                    break;
            }
        }
        if (r_u8(name + offset) != 0)
            comparison = -1;
        if (comparison == 0)
            return head;
        head = r_u32(head + 0xB4);
    }
    return 0;
}

/* full shell MIPS and Ghidra baseline: 21 words */
void sub_80073CEC(uint32 screen, uint32 value, uint32 destination)
{
    PMEVAL_FORMAT_ARGUMENT input;
    FUNCTION_MARKER(0x80073CEC, "SHELL.BIN");

    if ((sint32)value > 999999)
    {
        draft_missing_call(0x8001AD48, destination, (uint32)0x8003BB24);
        return;
    }
    input.value = value;
    input.consumed = 0;
    psx_format_arguments(xport_guest_ref(destination), xport_guest_ref(0x8003BB2C),
        xport_guest_ref(0x8002E168), pmeval_read_unsigned_argument, &input);
}

/* full shell MIPS and Ghidra baseline: 224 words */
void sub_80073D40(uint32 screen)
{
    uint32 data;
    uint32 work;
    uint32 value;
    uint32 left;
    uint32 right;
    uint32 last;
    uint32 numerator;
    uint32 denominator;
    uint32 quotient;
    sint32 percentage = 0;
    FUNCTION_MARKER(0x80073D40, "SHELL.BIN");
    data = r_u32(screen + 0x50);
    work = r_u32(data);
    value = r_u8(0x80038D4D);
    sub_80073CEC(screen, value, work + 0x1C20);
    work = r_u32(data);
    value = r_u8(0x80038D4C);
    sub_80073CEC(screen, value, work + 0x1C27);
    work = r_u32(data);
    value = r_u32(0x80039CA8);
    sub_80073CEC(screen, value, work + 0x1C2E);
    work = r_u32(data);
    value = r_u32(0x80039CAC);
    sub_80073CEC(screen, value, work + 0x1C35);
    if (r_u32(0x80039CA8) != 0)
    {
        numerator = pmeval_unsigned_float_bits(r_u32(0x80039CAC));
        denominator = pmeval_unsigned_float_bits(r_u32(0x80039CA8));
        quotient = psx_float_bits(__divsf3(psx_float_value(numerator), psx_float_value(denominator)));
        percentage = __fixsfsi(psx_float_value(__mulsf3PSX(quotient, 0x42C80000)));
    }
    if (percentage > 100)
        percentage = 100;
    work = r_u32(data);
    sub_80073CEC(screen, percentage, work + 0x1C3C);
    value = r_u32(0x80039CB0);
    work = r_u32(data);
    sub_80073CEC(screen, value, work + 0x1C43);
    value = r_u32(0x80039D10);
    work = r_u32(data);
    sub_80073CEC(screen, value, work + 0x1C4A);
    value = r_u32(0x80039CB8);
    work = r_u32(data);
    sub_80073CEC(screen, value, work + 0x1C51);
    value = r_u32(0x80039CC0);
    work = r_u32(data);
    sub_80073CEC(screen, value, work + 0x1C58);
    left = r_u32(0x80039CC4);
    right = r_u32(0x80039CEC);
    value = left - right;
    work = r_u32(data);
    sub_80073CEC(screen, value, work + 0x1C5F);
    work = r_u32(data);
    value = r_u32(0x80039CEC);
    sub_80073CEC(screen, value, work + 0x1C66);
    left = r_u32(0x80039CF4);
    right = r_u32(0x80039CFC);
    last = r_u32(0x80039D0C);
    work = r_u32(data);
    value = r_u32(0x80039D04);
    sub_80073CEC(screen, left + right + value + last, work + 0x1C6D);
    left = r_u32(0x80039CF0);
    right = r_u32(0x80039CF8);
    last = r_u32(0x80039D08);
    work = r_u32(data);
    value = r_u32(0x80039D00);
    sub_80073CEC(screen, left + right + value + last, work + 0x1C74);
    left = r_u32(0x80039CDC);
    right = r_u32(0x80039CE4);
    value = left + right;
    work = r_u32(data);
    sub_80073CEC(screen, value, work + 0x1C7B);
    left = r_u32(0x80039CD8);
    right = r_u32(0x80039CE0);
    value = left + right;
    work = r_u32(data);
    sub_80073CEC(screen, value, work + 0x1C82);
}

/* full shell MIPS and Ghidra baseline: 57 words */
void sub_800740C0(uint32 screen)
{
    uint32 data;
    uint32 frame;
    uint32 row;
    uint32 column;
    FUNCTION_MARKER(0x800740C0, "SHELL.BIN");
    data = r_u32(screen + 0x50);
    for (frame = 0; frame < 2; ++frame)
    {
        for (row = 0; row < 15; ++row)
        {
            for (column = 0; column < 6; ++column)
            {
                uint32 offset = frame * 0xE10 + row * 0xF0 + column * 0x28;
                uint32 packet = r_u32(data) + offset;
                uint8 command;
                w_u8(packet + 3, 9);
                packet = r_u32(data) + offset;
                w_u8(packet + 7, 0x2C);
                packet = r_u32(data) + offset;
                command = r_u8(packet + 7);
                w_u8(packet + 7, command & 0xFD);
            }
        }
    }
    sub_800741A4(screen, 0);
    sub_800741A4(screen, 1);
}

/* full shell MIPS and Ghidra baseline: 47 words */
void sub_800741A4(uint32 screen, uint32 frame)
{
    uint32 data;
    uint32 row;
    uint32 frame_offset = frame * 0xE10;
    FUNCTION_MARKER(0x800741A4, "SHELL.BIN");
    data = r_u32(screen + 0x50);
    for (row = 0; row < 15; ++row)
    {
        uint32 work = r_u32(data);
        uint32 y = r_u32(0x8007E92C + row * 8);
        uint32 x = r_u32(0x8007E928 + row * 8);
        sub_80074260(screen, work + 0x1C20 + row * 7,
            work + frame_offset + row * 0xF0, x, y);
    }
}

/* full shell MIPS and Ghidra baseline: 179 words */
void sub_80074260(uint32 screen, uint32 text, uint32 packets, uint32 x, uint32 y)
{
    uint32 item;
    uint32 offset = 0;
    FUNCTION_MARKER(0x80074260, "SHELL.BIN");
    item = pmeval_text_find_item(r_u32(screen + 0x20), 0x8003BB30);
    for (;;)
    {
        uint8 character = r_u8(text + offset);
        sint32 glyph;
        uint32 image = 0;
        uint32 binding;
        uint32 texture;
        uint16 page;
        uint32 extent;
        uint8 blue;
        uint32 step;
        if (character == 0)
            return;
        glyph = (sint32)character - 0x30;
        if (item != 0 && glyph >= 0)
        {
            sint32 last_id = (sint32)(r_u32(item + 0x80) - 1);
            if (glyph <= last_id)
            {
                image = r_u32(item + 0x78);
                while (image != 0)
                {
                    if (r_u32(image + 0xD8) == (uint32)glyph)
                        break;
                    image = r_u32(image + 0xD0);
                }
            }
        }
        binding = r_u32(image + 0x1C);
        texture = r_u32(binding);
        w_u8(packets + 0x0C, r_u8(texture + 0x34));
        w_u8(packets + 0x0D, r_u8(texture + 0x35));
        w_u8(packets + 0x14, r_u8(texture + 0x36));
        w_u8(packets + 0x15, r_u8(texture + 0x37));
        w_u8(packets + 0x1C, r_u8(texture + 0x38));
        w_u8(packets + 0x1D, r_u8(texture + 0x39));
        w_u8(packets + 0x24, r_u8(texture + 0x3A));
        w_u8(packets + 0x25, r_u8(texture + 0x3B));
        w_u16(packets + 0x16, r_u16(texture + 0x32));
        page = r_u16(texture + 0x30);
        w_u16(packets + 8, x);
        w_u16(packets + 0x0A, y);
        w_u16(packets + 0x0E, page);
        extent = r_u16(texture + 0x20);
        w_u16(packets + 0x12, y);
        w_u16(packets + 0x18, x);
        w_u16(packets + 0x10, extent + x - 1);
        extent = r_u16(texture + 0x24);
        w_u16(packets + 0x1A, extent + y - 1);
        extent = r_u16(texture + 0x20);
        w_u16(packets + 0x20, extent + x - 1);
        extent = r_u16(texture + 0x24);
        w_u16(packets + 0x22, extent + y - 1);
        w_u8(packets + 4, r_u8(image + 0x90));
        w_u8(packets + 5, r_u8(image + 0x91));
        blue = r_u8(image + 0x92);
        ++offset;
        w_u8(packets + 6, blue);
        step = r_u32(texture + 0x20);
        packets += 0x28;
        x += step;
    }
}
