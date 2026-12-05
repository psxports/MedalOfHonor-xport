#include "batch.h"

void level_sub_80089174(uint32 buffer_index)
{
    uint32 packet, player, timer, next_timer, pitch, brightness, horizon;
    uint32 red, green, blue, dr = 0, dg = 0, db = 0;
    uint32 full_red, full_green, full_blue, half_red, half_green, half_blue;
    sint32 angle, band, index, count;
    FUNCTION_MARKER(0x80089174, "LEVEL.BIN");
    packet = 0x800B7850 + buffer_index * 0x120;
    player = r_u32(0x8009D654);
    timer = r_u16(0x8009EC90);
    pitch = r_u16(r_u32(player + 0x388) + 0x17A);
    if (timer) {
        next_timer = timer - 1;
        w_u16(0x8009EC90, next_timer);
        if (timer < 15) {
            if (next_timer == 1)
                level_sub_80041CE8(0, 11, player, 0x8000, 0, 0x8000, 0x199A, 0, 0, 0, 0);
            brightness = r_u8(0x800B7A90);
            w_u8(0x800B7A90, brightness > 16 ? brightness - 16 : 0);
        }
        brightness = r_u8(0x800B7A90);
    } else if ((sub_8001552C() & 0xFF) < 2) {
        brightness = 255;
        w_u16(0x8009EC90, 20);
        w_u8(0x800B7A90, 255);
    } else {
        brightness = 0;
    }
    angle = (sint16)pitch >> 2;
    if (angle > 0x7F) angle = 0x7F;
    if (angle < -0x7F) angle = -0x80;
    band = (angle + 1) >> 5;
    horizon = (band >= 0 ? 4 : 3) - band;
    w_u8(0x8009EC92, horizon);
    red = brightness; green = brightness; blue = brightness;
    if (horizon) {
        if (horizon == 1 || horizon == 3 || horizon == 7) {
            half_red = r_u8(0x800B7A94);
            half_green = r_u8(0x800B7A95);
            half_blue = r_u8(0x800B7A96);
        } else {
            half_red = r_u8(0x800B7A94);
            half_blue = r_u8(0x800B7A96);
            half_green = r_u8(0x800B7A95);
        }
        dr = sky_step(half_red - brightness, horizon + 1);
        dg = sky_step(half_green - brightness, horizon + 1);
        db = sky_step(half_blue - brightness, horizon + 1);
        index = 0;
        do {
            sky_band(packet, red, green, blue, dr, dg, db);
            red += dr; green += dg; blue += db;
            ++index;
            packet += 36;
        } while (index <= r_u8(0x8009EC92));
    }
    horizon = r_u8(0x8009EC92);
    if (horizon < 7) {
        if (horizon == 0 || horizon == 4 || horizon == 6) {
            full_red = r_u8(0x800B7A91);
            half_red = r_u8(0x800B7A94);
            full_green = r_u8(0x800B7A92);
            half_green = r_u8(0x800B7A95);
            half_blue = r_u8(0x800B7A96);
            full_blue = r_u8(0x800B7A93);
        } else if (horizon == 2) {
            full_red = r_u8(0x800B7A91);
            half_red = r_u8(0x800B7A94);
            half_green = r_u8(0x800B7A95);
            full_blue = r_u8(0x800B7A93);
            full_green = r_u8(0x800B7A92);
            half_blue = r_u8(0x800B7A96);
        } else {
            full_red = r_u8(0x800B7A91);
            half_red = r_u8(0x800B7A94);
            half_green = r_u8(0x800B7A95);
            full_green = r_u8(0x800B7A92);
            full_blue = r_u8(0x800B7A93);
            half_blue = r_u8(0x800B7A96);
        }
        dr = sky_step(full_red - half_red, 8 - horizon);
        dg = sky_step(full_green - half_green, 8 - horizon);
        db = sky_step(full_blue - half_blue, 8 - horizon);
    }
    red = r_u8(0x800B7A94);
    green = r_u8(0x800B7A95);
    blue = r_u8(0x800B7A96);
    count = r_u8(0x8009EC92);
    count = 7 - count;
    for (index = 0; index < count; ++index) {
        sky_band(packet, red, green, blue, dr, dg, db);
        red += dr; green += dg; blue += db;
        packet += 36;
    }
}
