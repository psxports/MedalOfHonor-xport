#include "batch.h"

static void peer_ramp_packet_colors(uint32 packet, uint32 red, uint32 green, uint32 blue, uint32 next_red, uint32 next_green, uint32 next_blue)
{
    w_u8(packet + 0x14, red);
    w_u8(packet + 0x1C, red);
    w_u8(packet + 0x15, green);
    w_u8(packet + 0x1D, green);
    w_u8(packet + 0x16, blue);
    w_u8(packet + 0x1E, blue);
    w_u8(packet + 4, next_red);
    w_u8(packet + 5, next_green);
    w_u8(packet + 6, next_blue);
    w_u8(packet + 0xC, next_red);
    w_u8(packet + 0xD, next_green);
    w_u8(packet + 0xE, next_blue);
}

void sub_80087E78(uint32 buffer_index)
{
    uint32 owner, state, packet, bands, index, bound, multiplier, shift;
    uint32 red, green, blue, next_red, next_green, next_blue;
    uint32 red_step = 0, green_step = 0, blue_step = 0;
    uint32 top_red, top_green, top_blue, bottom_red, bottom_green, bottom_blue;
    sint32 pitch, count;
    FUNCTION_MARKER(0x80087E78, "LEVEL2P.BIN");
    packet = 0x800B60F8 + buffer_index * 288;
    if (buffer_index == 1) owner = r_u32(0x80099440);
    else owner = r_u32(0x8009943C);
    state = r_u32(owner + 0x388);
    pitch = r_s16(state + 0x7F6) >> 2;
    if (pitch >= 128) pitch = 127;
    if (pitch < -127) pitch = -128;
    pitch = (pitch + 1) >> 5;
    bands = (pitch < 0 ? 3 : 4) - pitch;
    w_u8(0x8009DFD0, bands);

    if (bands) {
        switch (bands) {
        case 1:
        case 3:
        case 7:
            red = r_u8(0x800B633B);
            blue = r_u8(0x800B633D);
            green = r_u8(0x800B633C);
            shift = bands == 1 ? 1 : bands == 3 ? 2 : 3;
            red_step = red >> shift;
            green_step = green >> shift;
            blue_step = blue >> shift;
            break;
        case 2:
        case 4:
        case 5:
        case 6:
            red = r_u8(0x800B633B);
            green = r_u8(0x800B633C);
            blue = r_u8(0x800B633D);
            multiplier = bands == 2 ? 0x555 : bands == 4 ? 0x333 : bands == 5 ? 0x2AB : 0x249;
            red_step = (red * multiplier) >> 12;
            green_step = (green * multiplier) >> 12;
            blue_step = (blue * multiplier) >> 12;
            break;
        }
        red = 0;
        green = 0;
        blue = 0;
        index = 0;
        do {
            next_red = red + red_step;
            next_green = green + green_step;
            next_blue = blue + blue_step;
            peer_ramp_packet_colors(packet, red, green, blue, next_red, next_green, next_blue);
            red = next_red;
            green = next_green;
            blue = next_blue;
            bound = r_u8(0x8009DFD0);
            ++index;
            packet += 36;
        } while (index <= bound);
    }

    bands = r_u8(0x8009DFD0);
    if (bands < 7) {
        if (bands == 0 || bands == 4 || bands == 6) {
            top_red = r_u8(0x800B6338);
            bottom_red = r_u8(0x800B633B);
            top_green = r_u8(0x800B6339);
            bottom_green = r_u8(0x800B633C);
            bottom_blue = r_u8(0x800B633D);
            top_blue = r_u8(0x800B633A);
        } else if (bands == 2) {
            top_red = r_u8(0x800B6338);
            bottom_red = r_u8(0x800B633B);
            bottom_green = r_u8(0x800B633C);
            top_blue = r_u8(0x800B633A);
            top_green = r_u8(0x800B6339);
            bottom_blue = r_u8(0x800B633D);
        } else {
            top_red = r_u8(0x800B6338);
            bottom_red = r_u8(0x800B633B);
            bottom_green = r_u8(0x800B633C);
            top_green = r_u8(0x800B6339);
            top_blue = r_u8(0x800B633A);
            bottom_blue = r_u8(0x800B633D);
        }
        red = top_red - bottom_red;
        green = top_green - bottom_green;
        blue = top_blue - bottom_blue;
        if (bands == 0 || bands == 4 || bands == 6) {
            shift = bands == 0 ? 3 : bands == 4 ? 2 : 1;
            red_step = red >> shift;
            green_step = green >> shift;
            blue_step = blue >> shift;
        } else {
            multiplier = bands == 1 ? 0x249 : bands == 2 ? 0x2AB : bands == 3 ? 0x333 : 0x555;
            red_step = (red * multiplier) >> 12;
            green_step = (green * multiplier) >> 12;
            blue_step = (blue * multiplier) >> 12;
        }
    }
    red = r_u8(0x800B633B);
    green = r_u8(0x800B633C);
    blue = r_u8(0x800B633D);
    count = 7 - (sint32)r_u8(0x8009DFD0);
    for (index = 0; (sint32)index < count; ++index, packet += 36) {
        next_red = red + red_step;
        next_green = green + green_step;
        next_blue = blue + blue_step;
        peer_ramp_packet_colors(packet, red, green, blue, next_red, next_green, next_blue);
        red = next_red;
        green = next_green;
        blue = next_blue;
    }
}
