#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "batch.h"
#include "game_level2p_signatures.h"
#include "xport_trace.h"
#include "psx.h"

uint32 sub_8006547C(uint32 object, uint32 reference)
{
    uint32 state, handle, actor, limit, current, axis_x, axis_y, axis_z;
    sint32 first, second, dx, dy, dz, x, y, z, swap, distance;
    FUNCTION_MARKER(0x8006547C, "LEVEL2P.BIN");
    first = r_s16(object + 0x20E);
    second = r_s16(reference + 0x20E);
    state = r_u32(reference + 0x388);
    dx = (sint16)(first - second);
    first = r_s16(object + 0x212);
    second = r_s16(reference + 0x212);
    dy = (sint16)(first - second);
    first = r_s16(object + 0x216);
    second = r_s16(reference + 0x216);
    dz = (sint16)(first - second);
    x = dx < 0 ? -dx : dx;
    y = dy < 0 ? -dy : dy;
    z = dz < 0 ? -dz : dz;
    if (x < y) { swap = x; x = y; y = swap; }
    if (x < z) { swap = x; x = z; z = swap; }
    distance = x + ((y + z) >> 2);
    if (r_u32(object + 0x10) & 0x40000) {
        limit = r_u32(0x800942CC);
        current = r_u32(0x800942C8);
        if ((sint32)current >= (sint32)(limit - 1)) {
            if (r_u32(0x8009A078) && distance >= 0xDAD) {
                handle = r_u32(state + 0xC);
                actor = handle ? r_u32(0x80099460 + (handle & 0xFFFF) * 4) : 0;
                axis_x = r_u16(actor + 0x344);
                axis_y = r_u16(actor + 0x34A);
                axis_z = r_u16(actor + 0x350);
                xport_gte_write_control(0, ((uint32)(uint16)dy << 16) | (uint16)dx);
                /* approved legacy repair: unproduced R21 is zero; later GTE observers remain unverified */
                xport_gte_write_control(1, (uint16)dz);
                xport_gte_write_data(9, axis_x);
                xport_gte_write_data(10, axis_y);
                xport_gte_write_data(11, axis_z);
                xport_gte_execute(0x41E012);
                if ((sint32)xport_gte_read_data(25) < 0) {
                    w_u32(object + 0x298, 1);
                    w_u32(object + 0x290, 1);
                    return 0;
                }
            }
        }
    }
    return distance <= r_s32(state + 0xC4);
}

void level2p_sub_800685CC(uint32 owner)
{
    MATRIX matrix, *scene;
    VECTOR input, translated;
    uint32 ty, tz;
    FUNCTION_MARKER(0x800685CC, "LEVEL2P.BIN");
    memcpy(&matrix, psx_addr(owner + 0x74, sizeof(matrix)), sizeof(matrix));
    scene = (MATRIX *)psx_addr(0x80098B50, sizeof(MATRIX));
    input.vx = matrix.t[0];
    input.vy = matrix.t[1];
    input.vz = matrix.t[2];
    input.pad = 0;
    ApplyMatrixLV(scene, &input, &translated);
    MulMatrix2(scene, &matrix);
    matrix.t[0] = (sint32)((uint32)translated.vx + r_u32(0x80098B64));
    ty = r_u32(0x80098B68);
    tz = r_u32(0x80098B6C);
    matrix.t[1] = (sint32)((uint32)translated.vy + ty);
    matrix.t[2] = (sint32)((uint32)translated.vz + tz);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
}

static void peer_built_scene_matrix_apply(MATRIX *matrix)
{
    MATRIX *scene;
    VECTOR input, translated;
    uint32 ty, tz;

    scene = (MATRIX *)psx_addr(0x80098B50, sizeof(MATRIX));
    input.vx = matrix->t[0];
    input.vy = matrix->t[1];
    input.vz = matrix->t[2];
    input.pad = 0;
    ApplyMatrixLV(scene, &input, &translated);
    MulMatrix2(scene, matrix);
    matrix->t[0] = (sint32)((uint32)translated.vx + r_u32(0x80098B50 + 20));
    ty = r_u32(0x80098B50 + 24);
    tz = r_u32(0x80098B50 + 28);
    matrix->t[1] = (sint32)((uint32)translated.vy + ty);
    matrix->t[2] = (sint32)((uint32)translated.vz + tz);
    SetRotMatrix(matrix);
    SetTransMatrix(matrix);
}

void built_scene_matrix_native_vectors(uint32 position, const VECTOR *rotation, const VECTOR *scale)
{
    MATRIX matrix;

    memset(&matrix, 0, sizeof(matrix));
    level_matrix_vectors_native(position, rotation, scale, &matrix);
    peer_built_scene_matrix_apply(&matrix);
}

void level2p_sub_8008BC04(uint32 position, uint32 rotation, uint32 scale)
{
    MATRIX matrix;
    FUNCTION_MARKER(0x8008BC04, "LEVEL2P.BIN");
    memset(&matrix, 0, sizeof(matrix));
    level2p_matrix_native(xport_guest_ref(position), rotation, scale, xport_host_ref(&matrix));
    peer_built_scene_matrix_apply(&matrix);
}

void level2p_sub_80068694(uint32 owner, uint32 scene)
{
    uint32 flags, mode, first, second;
    FUNCTION_MARKER(0x80068694, "LEVEL2P.BIN");
    flags = r_u32(owner); if (!(flags & 1)) return;
    mode = r_u32(owner + 8);
    if (mode) level2p_sub_800685CC(owner); else level2p_sub_8008BC04(owner + 0x3C, owner + 0x60, owner + 0x24);
    first = r_u32(scene + 0x2218); second = r_u32(scene + 0x221C); sub_8007FB10(owner + 0x94, first, second, 0x80);
}

void level2p_sub_8007D528(void)
{
    FUNCTION_MARKER(0x8007D528, "LEVEL2P.BIN");
    level2p_sub_8004285C(0x19, 4, 5, 0, 0x10000, 0, 0x10000, 0, 0, 0, 0, 0);
    level2p_sub_8004285C(0, 0, 0x36, 0, 0x10000, 0, 0x10000, 0, 0, 0, 0, 0);
    level2p_sub_8004285C(0, 5, 5, 0, 0x10000, 0, 0x10000, 0, 0, 0, 0, 0);
}

void level2p_sub_8005F088(void)
{
    uint32 value, flags, mode;
    FUNCTION_MARKER(0x8005F088, "LEVEL2P.BIN");
    /* the original A0 value30 is not consumed by 89E84 */
    value = level2p_sub_80089E84();
    if (!value) { level2p_sub_80089E8C(); return; }
    flags = r_u32(0x80098B8C); if (flags & 0xF1) goto finish;
scene_check:
    flags = r_u32(0x80098B8C); if (flags & 0xF9) goto scene_finished;
    level2p_sub_8005D944(); level2p_sub_80066C08(); level2p_sub_8007D528();
    flags = r_u32(0x80098B8C); if (flags & 0xF5) goto scene_check;
life:
    flags = r_u32(0x80098B8C);
    if (flags & 2) level2p_sub_8005D9F4(); else level2p_sub_8005D490();
frame_check:
    flags = r_u32(0x80098B8C);
    if (!(flags & 0xF7)) {
        value = level2p_sub_8005DB48();
        if (value) level2p_sub_80041744();
        else {
            level2p_sub_8005CCF4(); flags = r_u32(0x80098B8C);
            if (flags & 0xF5) sub_800614FC();
        }
        goto frame_check;
    }
    flags = r_u32(0x80098B8C); if (!(flags & 0xF5)) goto life;
    goto scene_check;
scene_finished:
    flags = r_u32(0x80098B8C); mode = 0;
    if (flags & 8) mode = 1; else if (flags & 4) mode = 4;
    if (mode) { sub_8005D790(mode); flags = r_u32(0x80098B8C); w_u32(0x80098B8C, flags | 0x20); }
    flags = r_u32(0x80098B8C); if (!(flags & 0xF1)) goto scene_check;
finish:
    flags = r_u32(0x80098B8C);
    if (flags & 1) { level2p_sub_80089E74(); mode = 3; }
    else if (flags & 0x10) { level2p_sub_80089E7C(); mode = 4; }
    else if (flags & 0xC0) mode = 2;
    else return;
    sub_8005D790(mode); flags = r_u32(0x80098B8C); w_u32(0x80098B8C, flags | 0x60);
}

uint32 level2p_sub_8005F280(void)
{
    PSX_RECT rectangle;
    uint32 width, height, index;
    uint8 red, green, blue;
    FUNCTION_MARKER(0x8005F280, "LEVEL2P.BIN");
    if (r_u32(0x800386A4) & 8) w_u32(0x800A94A0, 1);
    draft_missing_call(0x80015B28, 0x8003C428, 20);
    draft_missing_call(0x8001D1D8);
    draft_missing_call(0x8001CA78);
    for (index = 0; index < 4; ++index)
        draft_missing_call(0x8001AB2C, 0xF2000000 | index);
    level2p_sub_8004B01C();
    level2p_sub_8005CBB8();
    level2p_sub_80049E24();
    red = r_u8(0x80039D27);
    green = r_u8(0x80039D28);
    blue = r_u8(0x80039D29);
    rectangle.x = 142;
    rectangle.y = 207;
    rectangle.w = 60;
    rectangle.h = 6;
    ClearImage(&rectangle, red, green, blue);
    /* sdk adapter TODO: register the guest callback */
    draft_missing_call(0x8001CB08, 0x8008D008);
    while (!(r_u32(0x80098B8C) & 32)) {
        width = r_u32(0x800968D0);
        height = r_u32(0x800968D4);
        sub_80051120(0x8009696C, width, height, 400);
        w_u32(0x80096968, (r_u32(0x800386A4) & 2) != 0);
        level2p_sub_8005F088();
    }
    draft_missing_call(0x8001CB08, 0);
    return 0;
}

uint32 sub_8004E368(uint32 input, uint32 mask, uint32 inverse)
{
    FUNCTION_MARKER(0x8004E368, "LEVEL2P.BIN");
    return inverse ? (input & mask) == 0 : (input & mask) == mask;
}

uint32 sub_8004E38C(uint32 count, uint32 port, uint32 mask, uint32 edge, uint32 inverse)
{
    uint32 index, record, input, value;
    FUNCTION_MARKER(0x8004E38C, "LEVEL2P.BIN");
    count &= 0xFFFF; record = 0x8008FEE4 + port * 40;
    for (index = 0; index < count; ++index, record += 4) {
        input = r_u32(record); value = sub_8004E368(input, mask, inverse);
        if (value) {
            if (!edge) return 1;
            input = r_u32(record + 4); value = sub_8004E368(input, mask, inverse); if (!value) return 1;
        }
    }
    return 0;
}

void level2p_sub_8005F418(void)
{
    uint32 index;
    FUNCTION_MARKER(0x8005F418, "LEVEL2P.BIN");
    for (index = 0; index < 12; ++index) w_u8(0x80098B94 + index * 88, 0);
}

static uint32 pause_input_native(uint32 mask)
{
    uint32 port, count;
    port = r_u32(0x800968F8); count = r_u16(0x800968DC);
    return sub_8004E38C((count + 1) & 0xFFFF, port, mask, 1, 0);
}

static uint32 pause_navigation_native(void)
{
    uint32 value, port;
    value = pause_input_native(0x8000); if (value) return 1;
    value = pause_input_native(0x2000); if (value) return 1;
    port = r_u32(0x800968F8); value = (uint32)(sint32)r_s8(0x8008FE58 + port);
    if (!value) return 0;
    value = sub_8005DA58(port); if (value) return 1;
    port = r_u32(0x800968F8); return sub_8005DAD0(port) != 0;
}

static void pause_capture_native(uint32 saved)
{
    uint32 channel, value;
    if (!saved) {
        /* volume getter SDK binding remains TODO */
        for (channel = 0; channel < 24; ++channel) {
            spu_get_voice_volume_guest(channel, 0x8009906C + channel * 4, 0x8009906E + channel * 4);
            sub_8001D120((sint32)channel, 0x800990CC + channel * 2);
            SpuSetVoiceVolume((sint32)channel, 0, 0);
            SpuSetVoicePitch((sint32)channel, 0);
        }
        w_u32(0x80099054, 1);
    }
    value = r_u32(0x80099058); if (!value) w_u32(0x80099058, 1);
}

static void pause_panels_native(void)
{
    uint32 panel;
    panel = sub_8004F500(0, 0, 0x200, 0x78, 1, 0x6D, 0x77, 0x52, 2, 0, 1); w_u32(0x80096884, panel);
    panel = sub_8004F500(0, 0, 0x200, 0x78, 1, 0x6D, 0x77, 0x52, 2, 0, 2); w_u32(0x80096888, panel);
}

static void pause_normal_native(uint32 saved)
{
    uint32 value, red, green;
    pause_capture_native(saved); pause_panels_native();
    sub_8005ABFC(0x8003C380, 0xDC, 0x1C, 0x80, 0x80, 0, 0, 0xFFFFFFFF, 1, 1, 0);
    sub_8005ABFC(0x8003C388, 0x30, 0x44, 0x5E, 0x5E, 0x5E, 0, 0xFFFFFFFF, 1, 2, 0);
    value = r_u32(0x80096910);
    if (value) { sub_8005ABFC(0x8003C3AC, 0x1C, 0x3A, 100, 100, 100, 0, 0xFFFFFFFF, 1, 1, 0); w_u32(0x80096914, 1); }
    value = r_u32(0x80096908);
    if (value) { sub_8005ABFC(0x8003C3D4, 0x1C, 0x26, 100, 100, 100, 0, 0xFFFFFFFF, 1, 2, 0); w_u32(0x8009690C, 1); }
    value = r_u32(0x800968FC);
    if (value) { sub_8005ABFC(0x8003C3FC, 100, 0x58, 0x80, 0x40, 0x40, 0, 0xFFFFFFFF, 1, 2, 0); red = 0x3F; green = 0x3F; }
    else { sub_8005ABFC(0x8003C3FC, 100, 0x58, 0x3F, 0x3F, 0x3F, 0, 0xFFFFFFFF, 1, 2, 0); red = 0x80; green = 0x40; }
    sub_8005ABFC(0x8003C408, 0x184, 0x58, red, green, green, 0, 0xFFFFFFFF, 1, 2, 0);
}

static void pause_confirmation_native(void)
{
    uint32 value, red, green;
    pause_panels_native();
    sub_8005ABFC(0x8003C408, 0xE8, 0x44, 0x80, 0x60, 0x14, 0, 0xFFFFFFFF, 1, 1, 0);
    sub_8005ABFC(0x8003C410, 0xB2, 0x66, 0x80, 0x60, 0x14, 0, 0xFFFFFFFF, 1, 1, 0);
    sub_8005ABFC(0x8003C388, 0x30, 0x44, 0x5E, 0x5E, 0x5E, 0, 0xFFFFFFFF, 1, 2, 0);
    value = r_u32(0x800968F4);
    if (value) { sub_8005ABFC(0x8003C420, 0x136, 0x10, 0x3F, 0x3F, 0x3F, 0, 0xFFFFFFFF, 1, 2, 0); red = 0x80; green = 0x40; }
    else { sub_8005ABFC(0x8003C420, 0x136, 0x10, 0x80, 0x40, 0x40, 0, 0xFFFFFFFF, 1, 2, 0); red = 0x3F; green = 0x3F; }
    sub_8005ABFC(0x8003C424, 0xB2, 0x10, red, green, green, 0, 0xFFFFFFFF, 1, 2, 0);
}

uint32 level2p_sub_8005DB48(void)
{
    uint32 value, count, disconnected = 0, pressed = 0, port, panel, choice, owner, first, second, channel;
    sint16 left, right;
    uint16 pitch;
    FUNCTION_MARKER(0x8005DB48, "LEVEL2P.BIN");
    /* original controller and panel indices are unchecked */
    value = sub_800504E0();
    if (!value) {
        value = r_u32(0x800968E8); if (value) goto paused;
        value = r_u32(0x80096908); if (value) { disconnected = 1; w_u32(0x800968F8, 1); }
        count = r_u16(0x800968DC); value = sub_8004E38C((count + 1) & 0xFFFF, 1, 0x800, 1, 0);
        if (value) { pressed = 1; w_u32(0x800968F8, 1); }
        value = r_u32(0x80096910); if (value) { disconnected = 1; w_u32(0x800968F8, 0); }
        count = r_u16(0x800968DC); value = sub_8004E38C((count + 1) & 0xFFFF, 0, 0x800, 1, 0);
        if (value) { pressed = 1; w_u32(0x800968F8, 0); }
        if (disconnected || pressed) {
            w_u32(0x80099064, pressed ? 0 : 1); w_u32(0x80099068, pressed ? 0 : 10);
            w_u32(0x800968E8, 1); w_u32(0x800968FC, 1); value = r_u32(0x80099054); w_u32(0x800968F4, 1);
            pause_normal_native(value);
        }
    }
    value = r_u32(0x800968E8); if (!value) return 0;
paused:
    value = r_u32(0x800968EC);
    if (value) {
        value = r_u32(0x80096900);
        if (!value) {
            panel = r_u32(0x80096888); w_u32(0x80096900, 1); sub_8004F900(panel);
            panel = r_u32(0x80096884); sub_8004F900(panel); sub_8005AF7C(1); pause_confirmation_native(); return 0;
        }
        value = pause_input_native(0x40);
        if (!value) value = r_u32(0x800968F0);
        if (value) {
            value = r_u32(0x80096904); w_u32(0x800968F0, 1);
            if (!value) { owner = r_u32(0x8009943C); level2p_sub_800420C4(0, 0x13, owner, 0x20000, 0, 0x8000, 0, 0, 0, 0, 0); w_u32(0x80096904, 1); }
            port = r_u32(0x800968F8); value = r_u32(0x8008FE5C + port * 4); if (value & 0x40) return 0;
            choice = r_u32(0x800968F4); w_u32(0x80096904, 0);
            if (!choice) {
                panel = r_u32(0x80096888); w_u32(0x80096900, 0); sub_8004F900(panel);
                panel = r_u32(0x80096884); sub_8004F900(panel); sub_8005AF7C(1); level2p_sub_8005F418();
                value = r_u32(0x80098B8C); w_u32(0x80098B8C, value | 0x60); return 1;
            }
            w_u32(0x800968F0, 0); goto resume;
        }
        value = pause_navigation_native();
        if (value) {
            owner = r_u32(0x8009943C); level2p_sub_800420C4(0, 0x21, owner, 0x10000, 0, 0x10000, 0, 0, 0, 0, 0);
            choice = r_u32(0x800968F4); panel = r_u32(0x80096884); w_u32(0x800968F4, choice ^ 1); sub_8004F900(panel);
            panel = r_u32(0x80096888); sub_8004F900(panel); sub_8005AF7C(1); pause_confirmation_native(); return 0;
        }
        value = r_u32(0x80099064);
        if (!value) { value = r_u32(0x80099068); w_u32(0x80099068, value + 1); if ((sint32)value >= 10) w_u32(0x80099064, 1); return 0; }
        value = pause_input_native(0x800); if (value) goto resume;
        return 0;
    }
    value = pause_navigation_native();
    if (value) {
        owner = r_u32(0x8009943C); level2p_sub_800420C4(0, 0x21, owner, 0x10000, 0, 0x10000, 0, 0, 0, 0, 0);
        choice = r_u32(0x800968FC); panel = r_u32(0x80096888); w_u32(0x800968FC, choice ^ 1); sub_8004F900(panel);
        panel = r_u32(0x80096884); sub_8004F900(panel); sub_8005AF7C(1); value = r_u32(0x80099054); pause_normal_native(value);
    } else {
        value = pause_input_native(0x40); if (!value) value = r_u32(0x800968F0);
        if (value) {
            value = r_u32(0x80096904); w_u32(0x800968F0, 1);
            if (!value) { owner = r_u32(0x8009943C); level2p_sub_800420C4(0, 0x13, owner, 0x20000, 0, 0x8000, 0, 0, 0, 0, 0); w_u32(0x80096904, 1); }
            port = r_u32(0x800968F8); value = r_u32(0x8008FE5C + port * 4);
            if (!(value & 0x40)) {
                choice = r_u32(0x800968FC); w_u32(0x80096904, 0); w_u32(0x800968F0, 0); if (choice) goto resume;
                w_u32(0x800968EC, 1); w_u32(0x80096920, 0); w_u32(0x80096924, 0);
            }
        } else {
            value = r_u32(0x80099064);
            if (!value) { value = r_u32(0x80099068); w_u32(0x80099068, value + 1); if ((sint32)value >= 10) w_u32(0x80099064, 1); }
            else { value = pause_input_native(0x800); if (value) goto resume; }
        }
    }
    first = r_u32(0x80096910); second = r_u32(0x80096914);
    if (first == second) { first = r_u32(0x80096908); second = r_u32(0x8009690C); }
    if (first != second) {
        panel = r_u32(0x80096888); sub_8004F900(panel); panel = r_u32(0x80096884); sub_8004F900(panel);
        sub_8005AF7C(1); value = r_u32(0x80099054); pause_normal_native(value);
    }
    value = r_u32(0x80096910); if (!value) w_u32(0x80096914, 0);
    value = r_u32(0x80096908); if (!value) w_u32(0x8009690C, 0);
    return 0;
resume:
    panel = r_u32(0x80096888); sub_8004F900(panel); panel = r_u32(0x80096884); w_u32(0x80096900, 0); sub_8004F900(panel);
    sub_8005AF7C(1); w_u32(0x800968EC, 0); w_u32(0x800968E8, 0); w_u32(0x800968F0, 0); w_u32(0x80096920, 0);
    value = r_u32(0x80099054); w_u32(0x80096924, 0);
    if (value) {
        for (channel = 0; channel < 24; ++channel) {
            left = r_s16(0x8009906C + channel * 4); right = r_s16(0x8009906E + channel * 4);
            SpuSetVoiceVolume((sint32)channel, left, right);
            pitch = r_u16(0x800990CC + channel * 2);
            SpuSetVoicePitch((sint32)channel, pitch);
        }
        w_u32(0x80099054, 0);
    }
    value = r_u32(0x80099058); if (value) w_u32(0x80099058, 0);
    return 0;
}

uint32 sub_8008175C(uint32 owner)
{
    static const uint32 models[32] = {
        0xE4F2812F, 0x0BD11E86, 0xD7D56DF3, 0x82292D75, 0x7995EE22, 0x30C394AB, 0x5EDAF160, 0xB669339C,
        0x03929C69, 0x98CD33D8, 0x839771D3, 0x745C9F92, 0xC56C576D, 0x4EFA45A0, 0xE4F2812F, 0x0BD11E86,
        0xD7D56DF3, 0x82292D75, 0x7995EE22, 0x30C394AB, 0x82292D75, 0xB669339C, 0x03929C69, 0x98CD33D8,
        0x839771D3, 0x745C9F92, 0xC56C576D, 0xD7D56DF3, 0x30C394AB, 0x03929C69, 0xC56C576D, 0x839771D3
    };
    /* legacy repair: define the complete private descriptor, including its model word */
    uint32 geometry[25] = {0};
    uint8 *bytes = (uint8 *)geometry;
    uint16 half;
    uint32 state, flags, model = 0x4EFA45A0, value, target, first_player, id, created, created_state, count, index, a, b;
    sint32 first, second;
    FUNCTION_MARKER(0x8008175C, "LEVEL2P.BIN");
    flags = r_u32(0x800386A4); state = r_u32(owner + 0x388);
    if (flags & 1) { value = sub_8001552C(); model = models[value & 31]; }
    geometry[0x60 / 4] = model;
    half = r_s16(owner + 0x20E); memcpy(bytes + 0x10, &half, sizeof(half));
    half = r_s16(owner + 0x212); memcpy(bytes + 0x12, &half, sizeof(half));
    half = r_s16(owner + 0x216); memcpy(bytes + 0x14, &half, sizeof(half));
    target = r_u32(0x80099444);
    first_player = r_u32(0x8009943C);
    if (target ? target == first_player : owner == first_player) first_player = r_u32(0x80099440);
    w_u32(0x80099444, first_player);
    flags = r_u32(0x800386A4); id = 0xFFFFFFFF;
    if (flags & 1) {
        target = r_u32(0x80099444); first_player = r_u32(0x8009943C);
        id = target == first_player ? 0x7FC2236C : 0xE6CB72D6;
    }
    /* original A3 carries owner but the whole constructor never reads it */
    created = level2p_pickup_construct_native(xport_host_ref(geometry), model, id);
    /* legacy repair: a failed constructor supplies no object to initialize */
    if (!created) return 0;
    level2p_sub_80066BA8(created);
    target = r_u32(0x80099444); created_state = r_u32(created + 0x388); w_u32(created + 0x1C, 0);
    level2p_sub_80068A04(created_state + 0x20, target);
    if (model == 0x4EFA45A0) {
        count = r_u16(0x8009A664); created_state = r_u32(created + 0x388); index = 0;
        /* legacy repair: health words must not overwrite the adjacent index bytes */
        if (count > 4) draft_fail_fast("LEVEL2P pickup quantity/index overlap", count);
        if (count) {
            do {
                first = r_s16(state + index * 2 + 0x56); second = r_s16(state + index * 2 + 0x66);
                a = r_u16(state + index * 2 + 0x56); b = r_u16(state + index * 2 + 0x66);
                if (first + second > 0) {
                    w_u16(created_state + index * 2 + 0x24, a + b);
                    w_u8(created_state + index + 0x2C, index);
                } else {
                    w_u16(created_state + index * 2 + 0x24, 0);
                    w_u8(created_state + index + 0x2C, 0);
                }
                ++index;
                count = r_u16(0x8009A664);
                if (count > 4) draft_fail_fast("LEVEL2P pickup quantity/index overlap", count);
            } while (index < count);
        }
        while (index < 4) {
            w_u16(created_state + index * 2 + 0x24, 0); w_u8(created_state + index + 0x2C, 0);
            ++index;
        }
    }
    return created;
}


void level2p_sub_800708A0(uint32 player, uint32 source)
{
    uint32 input, index, record, assigned, value, sensitivity;
    FUNCTION_MARKER(0x800708A0, "LEVEL2P.BIN");
    input = 0x800B5D08 + player * 32 + source * 8; record = 0x800B5D48 + player * 0xA0;
    for (index = 0; index < 4; ++index, record += 0x28) {
        assigned = r_u32(record);
        if (assigned == source) {
            value = r_u8(input); sensitivity = r_u32(record + 0x20); w_u8(record + 0xC, value);
            value = r_u8(input + 1); w_u8(record + 0xD, value); value = r_u8(input + 2); w_u8(record + 0xE, value);
            value = r_u8(input + 3); w_u8(record + 0xF, value); value = r_u8(input + 4); w_u8(record + 0x10, value);
            level2p_sub_8007045C(player, index, sensitivity, 1);
        }
    }
}

void level2p_sub_80070808(uint32 player, uint32 source)
{
    uint32 input;
    FUNCTION_MARKER(0x80070808, "LEVEL2P.BIN");
    input = 0x800B5D08 + player * 32 + source * 8;
    w_u8(input + 1, 0xFF); w_u8(input, 0); w_u8(input + 2, 0x5B); w_u8(input + 3, 0x5B); w_u8(input + 4, 0x5B);
    level2p_sub_800708A0(player, source);
}

void level2p_sub_80070858(uint32 player)
{
    uint32 source;
    FUNCTION_MARKER(0x80070858, "LEVEL2P.BIN");
    for (source = 0; source < 4; ++source) level2p_sub_80070808(player, source);
}

void level2p_sub_80074480(uint32 owner, uint32 port)
{
    uint32 state, flags, value, source, divisor, step;
    FUNCTION_MARKER(0x80074480, "LEVEL2P.BIN");
    state = r_u32(owner + 0x388); flags = r_u32(state); w_u32(state, (flags | 2) & 0xFFFFFFEF);
    value = sub_80068A64(owner + 0x2C);
    if (value) { w_u32(owner + 0x2D4, 0x960000); w_u16(owner + 0x2DA, 0); }
    if ((sint32)port < 0) return;
    level2p_sub_8007045C(port, 0, 2, 4); level2p_sub_8007045C(port, 1, 2, 4);
    level2p_sub_8006FFC0(port, 0, 2, 4); level2p_sub_8006FFC0(port, 1, 2, 4);
    source = r_u8(state + 0x726); value = level2p_sub_800700F8(source, 1); divisor = value + 1;
    if (!divisor) { draft_fail_fast("MIPS BREAK 0x1C00", 0x80074540); return; }
    step = 0x10000000 / (sint32)divisor; source = r_u8(state + 0x726);
    w_u32(state + 0x4B4, 0); w_u32(state + 0x4C0, 0); w_u32(state + 0x4B0, step); w_u32(state + 0x4BC, 0 - step);
    value = level2p_sub_800700F8(source, 0); divisor = value + 1;
    if (!divisor) { draft_fail_fast("MIPS BREAK 0x1C00", 0x80074590); return; }
    step = 0x10000000 / (sint32)divisor; source = r_u8(state + 0x726);
    w_u32(state + 0x4C8, 0); w_u32(state + 0x4D4, 0); w_u32(state + 0x4B8, step); w_u32(state + 0x4C4, 0 - step);
    value = level2p_sub_800700F8(source, 3); divisor = value + 1;
    if (!divisor) { draft_fail_fast("MIPS BREAK 0x1C00", 0x800745E0); return; }
    step = 0x10000000 / (sint32)divisor; flags = r_u32(state);
    w_u32(state + 0x4D0, 0); w_u32(state + 0x4DC, 0); w_u32(state + 0x4CC, step); w_u32(state + 0x4D8, 0 - step);
    w_u32(state + 0x3C, flags & 2 ? 0xFFFFFF6A : 0xFFFFFF10);
}

void level2p_sub_80076118(uint32 owner, uint32 state, uint32 port)
{
    uint32 input, target, value, layout, inverted, option, view, flags, mode, message;
    FUNCTION_MARKER(0x80076118, "LEVEL2P.BIN");
    /* original port and controller spans are unchecked */
    input = r_u32(0x8008FE5C + port * 4);
    if ((input & 0x101F) == 0x101F) {
        target = r_u32(0x8009943C); if (owner == target) target = r_u32(0x80099440);
        w_u32(0x80099444, target); level2p_sub_8008175C(owner);
    }
    value = r_u32(state + 0x708);
    if (value) {
        w_u32(owner + 0x218, 0); w_u32(owner + 0x21C, 0); w_u32(owner + 0x220, 0); w_u32(owner + 0x200, 0);
        value = r_u32(state + 0x708); w_u32(state + 0x708, value - 1); return;
    }
    value = r_u8(0x8008FE58 + port); w_u8(state + 0x727, value);
    if (port) {
        layout = r_u32(0x800386D8); inverted = r_u32(0x800386BC); option = r_u32(0x800386C8); view = r_u32(0x800386CC);
    } else {
        layout = r_u32(0x800386D4); inverted = r_u32(0x800386A8); option = r_u32(0x800386B4); view = r_u32(0x800386B8);
    }
    if (view) {
        w_u16(state + 0x688, 0xD0); w_u16(state + 0x68A, 0x2B); flags = r_u32(state); flags |= 0x400000;
    } else {
        w_u16(state + 0x688, 0x40); flags = r_u32(state); w_u16(state + 0x68A, 15); flags &= 0xFFBFFFFF;
    }
    w_u32(state, flags); flags = r_u32(state); w_u32(state, option ? flags & 0xFFF7FFFF : flags | 0x80000);
    if (layout != 1 && layout != 2 && layout != 3 && layout != 4) layout = 0;
    mode = r_s8(state + 0x727);
    if (!mode) {
        level2p_sub_80070980(port, 5, inverted); level2p_sub_80070858(port); w_u16(state + 0x76C, 5); message = 0x8003CF44;
    } else {
        level2p_sub_80070980(port, layout, inverted); level2p_sub_80070858(port); w_u16(state + 0x76C, layout); message = 0x8003CF60;
    }
    w_u16(state + 0x76E, inverted);
    printf_no_arguments_guest(message, message == 0x8003CF44 ? 27 : 26);
    w_u32(state + 0x708, 30);
    flags = r_u32(state); w_u32(state, flags & 0xFFFFFFEF); flags = r_u32(state);
    level2p_sub_800742C8(owner, port); if (flags & 2) level2p_sub_80074480(owner, port);
}

/* Preserve the two aligned reads of the original LWL/LWR pair */
uint32 resource_lwl_lwr(uint32 address)
{
    uint32 high, low, shift;
    high = r_u32((address + 3) & 0xFFFFFFFC); low = r_u32(address & 0xFFFFFFFC); shift = (address & 3) * 8;
    return shift ? (low >> shift) | (high << (32 - shift)) : low;
}

/* preserve both writes and partial-word merges of SWL/SWR */
void resource_swl_swr(uint32 address, uint32 value)
{
    uint32 aligned, index, mask, previous;
    aligned = (address + 3) & 0xFFFFFFFC; index = (address + 3) & 3;
    if (index == 3) w_u32(aligned, value);
    else {
        mask = (1 << ((index + 1) * 8)) - 1; previous = r_u32(aligned);
        w_u32(aligned, (previous & ~mask) | (value >> (24 - index * 8)));
    }
    aligned = address & 0xFFFFFFFC; index = address & 3;
    if (!index) w_u32(aligned, value);
    else {
        mask = 0xFFFFFFFF << (index * 8); previous = r_u32(aligned);
        w_u32(aligned, (previous & ~mask) | (value << (index * 8)));
    }
}

static void level_progress_native(sint16 width)
{
    PSX_RECT rectangle;
    uint8 red, green, blue;
    red = r_u8(0x80039D27); green = r_u8(0x80039D28); blue = r_u8(0x80039D29);
    rectangle.x = 142; rectangle.y = 207; rectangle.w = width; rectangle.h = 6;
    ClearImage(&rectangle, red, green, blue);
    DrawSync(0);
}

/* original sha256: b39c4424e1b8f4ee3fb68b56735f8937437593de9b20fd8429004daf3f03dd75 */
uint32 level2p_sub_8008695C(uint32 mission, uint32 level)
{
    static const char *const taf_formats[3] = {"%s%s_p1.TAF", "%s%s_p2.TAF", "%s%s.TAF"};
    static const uint32 banks[3] = {4, 5, 1};
    static const char *const bsd_formats[3] = {"%s%s_p1.BSD", "%s%s_p2.BSD", "%s%s.BSD"};
    static const uint32 inherited_words[12] = {8, 0x18, 0x20, 0x24, 0x28, 0x2C, 0x30, 0x34, 0x38, 0x84, 0x9C, 0xC4};
    char filename[128];
    const char *prefix;
    int length;
    sint32 mode, fog;
    uint32 selected;
    uint32 value, first, second, index, table, path, file, data, base, scene;
    uint32 record, end, count, additional, total, model, parent, parent_index, id, field, source, destination, inner;
    uint32 registered = 0, owner, state, red, green, blue, enabled;
    FUNCTION_MARKER(0x8008695C, "LEVEL2P.BIN");
    value = r_u32(0x80039C78); w_u32(0x800B60E8, value);
    value = r_u32(0x80039C7C); w_u32(0x800B60EC, value);
    value = r_u32(0x80039C70); w_u32(0x800B60F0, value); level2p_sub_80085F80(0);
    /* native transport: TODO bind actual string extents and path/count borrows */
    value = r_u8(0x8008FCC0);
    if (!value) {
        mode = r_s32(0x80096968);
        length = snprintf(filename, sizeof(filename), "data\\msn%ld\\lvl%ld\\%ld_%ld%d.taf",
            (long)(sint32)mission, (long)(sint32)level, (long)(sint32)mission, (long)(sint32)level, mode);
    } else {
        prefix = level_resource_prefix_native(1, 0x8008FCC0);
        length = snprintf(filename, sizeof(filename), "%s\\%ld_%ld.taf", prefix, (long)(sint32)mission, (long)(sint32)level);
    }
    if (length < 0 || length >= sizeof(filename)) abort();
    file = resource_load_path_native(1, filename, length + 1);
    if (file) { data = level2p_sub_80085E40(file); level2p_sub_80085EF4(data, 0); sub_80036E44(file); }
    level_progress_native(90);
    for (index = 0; index < 3; ++index) {
        value = r_u32(0x800B60E8 + index * 4); table = index == 2 ? 0x8009B77C : 0x8009B694;
        path = r_u32(table + value * 4);
        prefix = level_resource_prefix_native(1, path);
        length = snprintf(filename, sizeof(filename), taf_formats[index],
            index == 2 ? "DATA\\TwoPlayr\\Weapons\\" : "DATA\\TwoPlayr\\Players\\", prefix);
        if (length < 0 || length >= sizeof(filename)) abort();
        file = resource_load_path_native(1, filename, length + 1); data = level2p_sub_80085E40(file);
        level2p_sub_80085EF4(data, banks[index]); sub_80036E44(file);
    }
    value = r_u8(0x8008FCC0);
    if (!value) {
        length = snprintf(filename, sizeof(filename), "data\\msn%ld\\lvl%ld\\%ld_%ld.bsd",
            (long)(sint32)mission, (long)(sint32)level, (long)(sint32)mission, (long)(sint32)level);
    } else {
        prefix = level_resource_prefix_native(1, 0x8008FCC0);
        length = snprintf(filename, sizeof(filename), "%s\\%ld_%ld.bsd", prefix, (long)(sint32)mission, (long)(sint32)level);
    }
    if (length < 0 || length >= sizeof(filename)) abort();
    base = bsd_load_path_native(1, filename, length + 1, &selected);
    level_progress_native(120); w_u32(0x80098FB0, base); level2p_sub_800864D8();
    scene = r_u32(0x80098FB0); enabled = r_u32(scene + 0xA0);
    if (enabled) { w_u16(scene + 0xB0, 0); w_u16(scene + 0xB2, 0); w_u16(scene + 0xB4, 0); w_u16(scene + 0xB6, 0); }
    w_u32(0x8009B798, 0);
    value = r_u32(0x800B60E8); path = r_u32(0x8009B694 + value * 4); count = selected;
    w_u32(0x8009B790, count + 1);
    prefix = level_resource_prefix_native(1, path);
    length = snprintf(filename, sizeof(filename), bsd_formats[0], "DATA\\TwoPlayr\\Players\\", prefix);
    if (length < 0 || length >= sizeof(filename)) abort();
    bsd_append_path_native(1, filename, length + 1);
    for (index = 1; index < 3; ++index) {
        value = r_u32(0x800B60E8 + index * 4); table = index == 2 ? 0x8009B77C : 0x8009B694;
        path = r_u32(table + value * 4);
        prefix = level_resource_prefix_native(1, path);
        length = snprintf(filename, sizeof(filename), bsd_formats[index],
            index == 2 ? "DATA\\TwoPlayr\\Weapons\\" : "DATA\\TwoPlayr\\Players\\", prefix);
        if (length < 0 || length >= sizeof(filename)) abort();
        bsd_append_path_native(1, filename, length + 1);
    }
    scene = r_u32(0x80098FB0); w_u32(0x8009B794, base + 0x5A8); end = scene + 0x320; record = scene;
    do {
        value = r_u32(record + 0xDC);
        if (value) { value = r_u32(record + 0xE0); w_u32(record + 0xE0, base + value); }
        else w_u32(record + 0xE0, 0);
        w_u32(record + 0xEC, 0); record += 20;
    } while (record < end);
    scene = r_u32(0x80098FB0); record = scene;
    for (index = 0; index < 20; ++index, record += 16) { w_u16(record + 0x40A, 0); w_u16(record + 0x408, 0); }
    scene = r_u32(0x80098FB0);
    for (index = 0; index < 9; ++index) {
        field = 0x544 + index * 8; value = r_u32(scene + field); if (value) w_u32(scene + field, base + value);
        if (index < 8 && ((index & 1) || value)) scene = r_u32(0x80098FB0);
    }
    level_progress_native(0x96);
    scene = r_u32(0x80098FB0); level2p_sub_800860FC(scene);
    scene = r_u32(0x80098FB0); level2p_sub_80086178(scene);
    scene = r_u32(0x80098FB0); level2p_sub_800861EC(scene);
    scene = r_u32(0x80098FB0); level2p_sub_80086294(scene);
    scene = r_u32(0x80098FB0); level2p_sub_80086310(scene);
    scene = r_u32(0x80098FB0); level2p_sub_80086384(scene);
    count = r_u32(0x8009B790); index = 0;
    if (count) {
        do {
            model = level2p_sub_80065BB8(index); scene = r_u32(0x80098FB0); level2p_sub_800864E0(model, scene, base);
            count = r_u32(0x8009B790); index += 1;
        } while (index < count);
    }
    index = 0;
    for (;;) {
        count = r_u32(0x8009B790); additional = r_u32(0x8009B798); total = count + additional;
        if (index >= total) break;
        model = level2p_sub_80065BB8(index); value = r_u32(model + 0xE8);
        if (value != 0xFFFFFFFF) {
            parent = 0; parent_index = 0; count = r_u32(0x8009B790); additional = r_u32(0x8009B798); total = count + additional;
            if (total) {
                do {
                    parent = level2p_sub_80065BB8(parent_index); id = r_u32(parent); value = r_u32(model + 0xE8);
                    if (id == value) break;
                    count = r_u32(0x8009B790); additional = r_u32(0x8009B798); parent_index += 1; total = count + additional;
                } while (parent_index < total);
            }
            value = r_u32(model + 0xB0);
            if (!value) { value = r_u32(parent + 0xB0); w_u32(model + 0xB0, value); value = r_u32(parent + 0xB4); w_u32(model + 0xB4, value); }
            value = r_u32(model + 0xA0);
            if (!value) {
                value = r_u32(parent + 0xA0); w_u32(model + 0xA0, value);
                if (!value) { value = r_u32(parent + 0xA0); w_u32(model + 0xA0, value); }
            }
            value = r_u32(model + 0xA4);
            if (!value) {
                value = r_u32(model + 0xA8);
                if (!value) {
                    value = r_u32(model + 0xAC);
                    if (!value) {
                        value = r_u32(parent + 0xA4); w_u32(model + 0xA4, value);
                        value = r_u32(parent + 0xA8); w_u32(model + 0xA8, value); value = r_u32(parent + 0xAC); w_u32(model + 0xAC, value);
                    }
                }
            }
            value = r_u16(model + 0xC8); if (!value) { value = r_u16(parent + 0xC8); w_u16(model + 0xC8, value); }
            value = r_u32(model + 4);
            if (!value) {
                value = r_u32(parent + 4); w_u32(model + 4, value);
                first = resource_lwl_lwr(parent + 0x3C); second = resource_lwl_lwr(parent + 0x40);
                resource_swl_swr(model + 0x3C, first); resource_swl_swr(model + 0x40, second);
                source = parent; destination = model;
                for (inner = 0; inner < 8; ++inner, source += 8, destination += 8) {
                    value = r_u16(source + 0x44); w_u16(destination + 0x44, value);
                    value = r_u16(source + 0x46); w_u16(destination + 0x46, value); value = r_u16(source + 0x48); w_u16(destination + 0x48, value);
                }
                value = r_u32(parent + 0x88); w_u32(model + 0x88, value);
                value = r_u16(parent + 0x8C); w_u16(model + 0x8C, value); value = r_u16(parent + 0x8E); w_u16(model + 0x8E, value);
                value = r_u32(parent + 0x90); w_u32(model + 0x90, value); value = r_u16(parent + 0x96); w_u16(model + 0x96, value);
                value = r_u32(parent + 0x98); w_u32(model + 0x98, value);
                value = r_u16(parent + 0xCC); w_u16(model + 0xCC, value); value = r_u16(parent + 0xCE); w_u16(model + 0xCE, value);
                value = r_u16(parent + 0xD0); w_u16(model + 0xD0, value);
            }
            value = r_u32(model + 12);
            if (!value) { value = r_u32(parent + 12); w_u32(model + 12, value); value = r_u16(parent + 0x94); w_u16(model + 0x94, value); }
            if (r_s16(model + 0xD4) < 0) {
                value = r_u16(parent + 0xD4); w_u16(model + 0xD4, value);
                first = resource_lwl_lwr(parent + 0xD8); second = resource_lwl_lwr(parent + 0xDC);
                resource_swl_swr(model + 0xD8, first); resource_swl_swr(model + 0xDC, second);
                if (r_s16(model + 0xD4) < 0) {
                    value = r_u16(parent + 0xD6); w_u16(model + 0xD6, value);
                    first = resource_lwl_lwr(parent + 0xE0); second = resource_lwl_lwr(parent + 0xE4);
                    resource_swl_swr(model + 0xE0, first); resource_swl_swr(model + 0xE4, second);
                }
            }
            value = r_u32(model + 0xC0);
            if (!value) { value = r_u32(parent + 0xC0); w_u32(model + 0xC0, value); value = r_u16(parent + 0xBE); w_u16(model + 0xBE, value); }
            value = r_u32(model + 0xB8);
            if (!value) { value = r_u32(parent + 0xB8); w_u32(model + 0xB8, value); value = r_u16(parent + 0xBC); w_u16(model + 0xBC, value); }
            value = r_u32(model + 0x10);
            if (!value) { value = r_u32(parent + 0x10); w_u32(model + 0x10, value); value = r_u32(parent + 0x14); w_u32(model + 0x14, value); }
            for (inner = 0; inner < 12; ++inner) {
                field = inherited_words[inner]; value = r_u32(model + field);
                if (!value) { value = r_u32(parent + field); w_u32(model + field, value); }
            }
            value = r_u32(model + 0xFC); if (value == 0xFFFFFFFF) { value = r_u32(parent + 0xFC); w_u32(model + 0xFC, value); }
            for (inner = 0; inner < 4; ++inner) {
                value = r_u32(model + 0xEC + inner * 4);
                if (value == 0xFFFFFFFF) {
                    for (field = 0; field < 4; ++field) { value = r_u32(parent + 0xEC + field * 4); w_u32(model + 0xEC + field * 4, value); }
                    break;
                }
            }
        }
        value = r_u32(model + 0xFC);
        if (value == 1) {
            id = r_u32(model); record = 0x8008F920;
            for (inner = 0; inner < 13; ++inner, record += 0x44) {
                value = r_u32(record);
                if (value == id) { w_u8(0x8009AB8C + registered, inner); registered += 1; w_u32(record + 0x40, model); break; }
            }
        }
        index += 1;
    }
    level_progress_native(0xB4); w_u32(0x8009A664, registered); owner = sub_800538C0();
    scene = r_u32(0x80098FB0); state = r_u32(owner + 0x388); value = r_u32(scene + 0x59C); w_u32(0x80099430, owner);
    if (value) w_u32(scene + 0x59C, base + value);
    scene = r_u32(0x80098FB0); value = r_u32(scene + 0x53C);
    if (value) {
        owner = r_u32(0x80099430); value += base; w_u32(scene + 0x53C, value); w_u32(state, value); level2p_sub_8006F5D0(owner);
        scene = r_u32(0x80098FB0);
    }
    value = r_u32(scene + 0x598);
    if (value) { value += base; w_u32(scene + 0x598, value); level2p_sub_800863F8(value); }
    scene = r_u32(0x80098FB0); value = r_u32(scene + 0x540);
    if (value) {
        value += base; w_u32(scene + 0x540, value); w_u32(state + 4, value); w_u32(state + 8, value + 8);
        value = r_u32(value); w_u32(state + 12, value); scene = r_u32(0x80098FB0);
    }
    value = r_u32(scene + 0x5A0);
    if (value) { value += base; w_u32(scene + 0x5A0, value); level2p_sub_8006F740(value); }
    else { w_u32(0x8009A080, 0); w_u32(0x8009A07C, 0); }
    scene = r_u32(0x80098FB0); fog = r_s16(scene + 0xCC);
    if (fog) {
        red = r_u8(scene + 0xCE); green = r_u8(scene + 0xCF); blue = r_u8(scene + 0xD0);
        xport_gte_write_control(13, red << 4); xport_gte_write_control(14, green << 4); xport_gte_write_control(15, blue << 4);
        if (r_s16(scene + 0xD4)) { xport_gte_write_control(21, 0x800); xport_gte_write_control(22, 0x800); xport_gte_write_control(23, 0x800); }
        else {
            red = r_u8(scene + 0xCE); green = r_u8(scene + 0xCF); blue = r_u8(scene + 0xD0);
            xport_gte_write_control(21, red << 4); xport_gte_write_control(22, green << 4); xport_gte_write_control(23, blue << 4);
        }
        scene = r_u32(0x80098FB0); fog = r_s16(scene + 0xCC);
    } else {
        xport_gte_write_control(13, 0); xport_gte_write_control(14, 0); xport_gte_write_control(15, 0);
        red = r_u8(scene + 0xCE); green = r_u8(scene + 0xCF); blue = r_u8(scene + 0xD0);
        xport_gte_write_control(21, red << 4); xport_gte_write_control(22, green << 4); xport_gte_write_control(23, blue << 4);
    }
    SetFogNear(fog, 400); sub_80061250(); level2p_sub_800866F4();
    owner = r_u32(0x80099430); level2p_sub_80066BA8(owner); level2p_sub_8005C7F0();
    level_progress_native(0xD2); level2p_sub_800416A8(); w_u32(0x8009B690, 1);
    return 0;
}

uint32 level2p_sub_80085BF8(uint32 owner)
{
    uint32 data, value, first, second, index, source, destination, x, y, z, scale, product;
    uint32 count, table, entry, size, record, next, inner, offset, point;
    FUNCTION_MARKER(0x80085BF8, "LEVEL2P.BIN");
    data = r_u32(owner + 4); w_u32(owner + 0x98, 0);
    /* original guest indices and record spans remain unchecked */
    if (data) {
        value = r_u16(data); w_u16(owner + 0x96, value); value = r_u16(data + 4); w_u16(owner + 0x8C, value);
        first = resource_lwl_lwr(data + 8); second = resource_lwl_lwr(data + 12);
        resource_swl_swr(owner + 0x3C, first); resource_swl_swr(owner + 0x40, second);
        first = resource_lwl_lwr(data + 16); second = resource_lwl_lwr(data + 20);
        resource_swl_swr(owner + 0xCC, first); resource_swl_swr(owner + 0xD0, second);
        source = data; destination = owner;
        for (index = 0; index < 8; ++index, source += 8, destination += 8) {
            first = resource_lwl_lwr(source + 0x18); second = resource_lwl_lwr(source + 0x1C);
            resource_swl_swr(destination + 0x44, first); resource_swl_swr(destination + 0x48, second);
            x = r_s16(destination + 0x44); scale = r_u32(owner + 0xA4); product = x * scale;
            y = r_s16(destination + 0x46); w_u16(destination + 0x44, (sint32)product >> 16);
            scale = r_u32(owner + 0xA8); product = y * scale;
            z = r_s16(destination + 0x48); w_u16(destination + 0x46, (sint32)product >> 16);
            scale = r_u32(owner + 0xAC); product = z * scale; w_u16(destination + 0x48, (sint32)product >> 16);
        }
        count = r_u16(owner + 0x96);
        if (!count) { w_u32(owner + 0x98, 0); return 0; }
        table = sub_80036BF0(count << 4); w_u32(owner + 0x98, table);
        if (table) {
            record = data + 0x58; count = r_u16(owner + 0x96); index = 0;
            while (index < count) {
                table = r_u32(owner + 0x98); entry = table + (index << 4);
                w_u16(entry, 0xFFFF); w_u16(entry + 2, 0xFFFF);
                next = r_u32(record); size = r_u16(record + 4); w_u16(entry + 4, size); w_u32(entry + 8, record + 8);
                value = record + size * 24 + 8; size = r_u16(entry + 4); w_u32(entry + 12, value);
                inner = 0; offset = 0;
                while (inner < size) {
                    point = r_u32(entry + 8) + offset; value = r_u16(point + 2);
                    if (value != 0xFFFF) { first = r_u32(entry + 12); first = (first - record) >> 2; w_u16(point + 2, value - first); }
                    size = r_u16(entry + 4); inner += 1; offset += 24;
                }
                count = r_u16(owner + 0x96); index += 1; record += next;
            }
            return 0;
        }
    }
    value = r_u32(owner + 0x98); if (value) sub_80036E44(value);
    w_u32(owner + 0x98, 0); w_u32(owner, 0xFFFFFFFF);
    return 0xFFFFFFFF;
}

uint32 level2p_sub_80077FA4(uint32 owner, uint32 state)
{
    static const uint32 active[13] = {0, 1, 5, 6, 0, 2, 1, 6, 0, 0, 6, 1, 0};
    static const uint32 idle[13] = {7, 8, 9, 9, 7, 7, 8, 9, 7, 7, 9, 8, 7};
    uint32 flags, kind;
    FUNCTION_MARKER(0x80077FA4, "LEVEL2P.BIN");
    flags = r_u32(state); kind = r_u8(state + 0x55);
    if (kind >= 13) return 7;
    return flags & 0x20 ? active[kind] : idle[kind];
}

void level2p_sub_800786F4(uint32 owner)
{
    uint32 player, state, value, port, mode, angle, delta, previous, gain, result;
    FUNCTION_MARKER(0x800786F4, "LEVEL2P.BIN");
    player = r_u32(0x8009943C); state = r_u32(owner + 0x388); w_u8(state + 0x726, owner == player ? 0 : 1);
    w_u32(owner + 0xF0, 0x200000); w_u32(owner + 0xF4, 0x200000); w_u32(state + 0x6EC, 0xFFFFFFFF);
    level2p_sub_80078148(owner, 0);
    w_u32(state + 0x72C, 0); w_u32(owner + 0x2D4, 0xF00000); w_u32(state + 0x34, 0xF00000);
    value = r_u8(0x8008FCE0); port = r_u8(state + 0x726);
    w_u32(state, 0x400000); w_u16(state + 0x688, 0xD0); w_u8(state + 0x727, 0xFF); w_u16(state + 0x68A, 0x2B); w_u32(state + 8, value);
    level2p_sub_80076118(owner, state, port);
    w_u32(state + 0x6F0, 0); w_u32(state + 0x6F8, 0); w_u32(state + 0x700, 0);
    w_u32(state + 0x4C, 0); w_u32(state + 0x50, 0); w_u32(state + 0x6FC, 0); w_u32(state + 0x708, 0); w_u32(state + 0x70C, 0);
    sub_8005A1B8(owner, 14, 0); sub_8005A1B8(owner, 2, 0);
    w_u32(owner + 0x240, 0); w_u32(owner + 0x244, 0); w_u32(owner + 0x248, 0); w_u32(owner + 0x284, 1);
    w_u32(state + 0x1F0, 0); w_u32(state + 0x33C, 0xFFFFFFFF); w_u16(state + 0x4EC, 0xFFFF); w_u16(state + 0x714, 0); w_u32(state + 0x7D0, 0);
    level2p_sub_80046DD8(); level2p_sub_8006F890(owner);
    mode = r_u32(state + 0x844);
    if (mode < 2) {
        angle = r_u32(owner + 0x228); delta = r_u32(owner + 0x234); angle += delta;
        gain = r_u32(state + 0x7F8); previous = r_u32(state + 0x7F4); w_u32(state + 0x7FC, angle - (previous - (gain << 2)));
        angle = r_u32(owner + 0x22C); delta = r_u32(owner + 0x238); angle += delta;
        gain = r_u32(state + 0x804); previous = r_u32(state + 0x800); w_u32(state + 0x808, angle - (previous + (gain << 3)));
    } else {
        angle = r_u32(owner + 0x228); delta = r_u32(owner + 0x234); previous = r_u32(state + 0x7F4); w_u32(state + 0x7FC, angle + delta - previous);
        angle = r_u32(owner + 0x22C); delta = r_u32(owner + 0x238); previous = r_u32(state + 0x800); w_u32(state + 0x808, angle + delta - previous);
    }
    sub_8006591C(owner); level2p_sub_8004DFBC(owner); value = level2p_sub_80065BF8(0x3C8662);
    if ((sint32)value <= 0) w_u32(state + 0x704, 0);
    else { value = level2p_sub_80065BB8(value); w_u32(state + 0x704, value); }
    value = r_u32(owner + 0x370); w_u32(state + 0x678, 400); w_u32(state + 0x680, 1); w_u32(state + 0x684, value);
    result = level2p_sub_80077FA4(owner, state); w_u32(state + 0x844, result);
    if (result == 5) { w_u16(state + 0x80C, 0x10E); value = 0x37; }
    else { w_u16(state + 0x80C, 0x100); value = 0x47; }
    w_u16(state + 0x80E, value); w_u16(state + 0x810, 0); w_u16(state + 0x812, 0);
    w_u32(state + 0x848, result); w_u16(state + 0x84C, 0); w_u16(state + 0x84E, 0);
}

void level2p_sub_8006F454(uint32 data)
{
    uint32 offset, value;
    FUNCTION_MARKER(0x8006F454, "LEVEL2P.BIN");
    for (offset = 0x38; offset <= 0x50; offset += 4) {
        value = r_u32(data + offset); if (value) w_u32(data + offset, data + value);
    }
}

void level2p_sub_8006F4E8(uint32 data)
{
    uint32 value;
    FUNCTION_MARKER(0x8006F4E8, "LEVEL2P.BIN");
    value = r_u32(data + 0x60); if (value) w_u32(data + 0x60, data + value);
}

void level2p_sub_8006F504(uint32 data)
{
    uint32 value;
    FUNCTION_MARKER(0x8006F504, "LEVEL2P.BIN");
    value = r_u32(data + 0x60); if (value) w_u32(data + 0x60, data + value);
}

void level2p_sub_8006F520(uint32 data)
{
    uint32 value;
    FUNCTION_MARKER(0x8006F520, "LEVEL2P.BIN");
    value = r_u32(data + 0x74); if (value) w_u32(data + 0x74, data + value);
}

uint32 level2p_sub_8006F5D0(uint32 owner)
{
    uint32 state, data, count, base, table, record, value, kind, index = 0;
    FUNCTION_MARKER(0x8006F5D0, "LEVEL2P.BIN");
    state = r_u32(owner + 0x388); data = r_u32(state);
    if (!data) return 0xFFFFFFFF;
    count = r_u32(data); w_u32(state + 0x14, data + 16); w_u32(state + 0x10, count);
    base = data + count * 8 + 16; count = r_u32(state + 0x10); w_u32(0x80094C68, base);
    table = r_u32(state + 0x14); w_u32(state + 0x18, base); record = table + 4;
    while ((sint32)index < (sint32)count) {
        base = r_u32(0x80094C68); value = r_u32(record); data = base + value; w_u32(record, data); kind = r_u32(data + 12);
        switch (kind) {
        case 2:
            data = r_u32(record); index += 1; level2p_sub_8006F454(data);
            data = r_u32(record); level2p_sub_8006F4E8(data); break;
        case 3:
            data = r_u32(record); index += 1; level2p_sub_8006F454(data);
            data = r_u32(record); level2p_sub_8006F520(data); break;
        case 6:
            data = r_u32(record); index += 1; level2p_sub_8006F454(data);
            data = r_u32(record); level2p_sub_8006F504(data); break;
        case 1: case 4: case 5:
            data = r_u32(record); level2p_sub_8006F454(data); index += 1; break;
        default: index += 1; break;
        }
        count = r_u32(state + 0x10); record += 8;
    }
    return 0;
}

void level2p_sub_800864E0(uint32 owner, uint32 scene, uint32 base)
{
    static const uint32 fields[3] = {0x38, 0x84, 0x9C};
    static const uint32 bases[3] = {0x564, 0x574, 0x55C};
    static const uint32 before[4] = {0xB4, 0x88, 0x90, 0xC4};
    static const uint32 after[5] = {0x24, 0x2C, 0x30, 0x34, 0xC0};
    uint32 value, table, count, index, entry, relocated, offset, field;
    FUNCTION_MARKER(0x800864E0, "LEVEL2P.BIN");
    /* original model and variable relocation-table spans remain unchecked */
    value = r_u32(owner + 8);
    if (value == 0xFFFFFFFF) w_u32(owner + 8, 0);
    else {
        table = base + value; w_u32(owner + 8, table); count = r_u16(table);
        if (count) {
            index = 0;
            do {
                entry = table + 4 + index * 4; value = r_u32(entry);
                if (value == 0xFFFFFFFF) w_u32(entry, 0);
                else { relocated = r_u32(scene + 0x544); w_u32(entry, value + relocated); }
                index = (index + 1) & 0xFFFF; count = r_u16(table);
            } while (index < count);
        }
    }
    for (index = 0; index < 3; ++index) {
        field = owner + fields[index]; value = r_u32(field);
        if (value == 0xFFFFFFFF) w_u32(field, 0);
        else { relocated = r_u32(scene + bases[index]); w_u32(field, value + relocated); }
    }
    for (index = 0; index < 4; ++index) { field = owner + before[index]; value = r_u32(field); if (value) w_u32(field, base + value); }
    value = r_u32(owner + 4);
    if (value) { w_u32(owner + 4, base + value); level2p_sub_80085BF8(owner); }
    value = r_u32(owner + 12);
    if (value) { w_u32(owner + 12, base + value); level2p_sub_8003FA98(owner); }
    for (index = 0; index < 5; ++index) { offset = after[index]; value = r_u32(owner + offset); if (value) w_u32(owner + offset, base + value); }
}

void level2p_sub_800866F4(void)
{
    uint32 first, second, previous, descriptor, player, target;
    FUNCTION_MARKER(0x800866F4, "LEVEL2P.BIN");
    first = level2p_sub_80048038(); w_u32(0x80099418, first); second = level2p_sub_80048038();
    first = r_u32(0x80099418); previous = r_u32(0x80099434); w_u32(0x8009941C, second);
    w_u32(first + 4, second); w_u32(second + 4, previous); w_u32(0x80099434, first);
    descriptor = level2p_sub_8006F800(0); player = level2p_sub_8006EF50(1, descriptor);
    w_u32(0x8009943C, player); level2p_sub_800786F4(player);
    descriptor = level2p_sub_8006F800(1); player = level2p_sub_8006EF50(1, descriptor);
    w_u32(0x80099440, player); level2p_sub_800786F4(player);
    first = r_u32(0x80099418); target = r_u32(0x8009943C); level2p_sub_800497AC(first, target, 0);
    second = r_u32(0x8009941C); target = r_u32(0x80099440); level2p_sub_800497AC(second, target, 0);
}

static void level2p_append_bsd_file_native(uint32 file)
{
    uint32 base, value, count, records, index, record, previous;
    /* original file, table and model spans are unchecked */
    if (!file) draft_fail_fast("Additional BSD file load failed", 0x800867C0);
    base = file + 0x800; value = r_u32(base + 0x544); count = r_u32(file + 0xDA4); records = file + 0xDA8;
    if (value) w_u32(base + 0x544, base + value);
    for (index = 0x54C; index <= 0x584; index += 8) { value = r_u32(base + index); if (value) w_u32(base + index, base + value); }
    level2p_sub_800860FC(base); level2p_sub_80086178(base); level2p_sub_800861EC(base);
    level2p_sub_80086294(base); level2p_sub_80086310(base); level2p_sub_80086384(base);
    record = records;
    for (index = 0; index < count; ++index, record += 0x100) level2p_sub_800864E0(record, base, base);
    previous = r_u32(0x8009B798); memcpy_guest(0x8009B79C + (previous << 8), records, (sint32)(count << 8));
    previous = r_u32(0x8009B798); w_u32(0x8009B798, previous + count);
}

void level2p_sub_800867C0(uint32 filename)
{
    uint32 size, file;
    FUNCTION_MARKER(0x800867C0, "LEVEL2P.BIN");
    file = sub_800363FC(filename, &size, 0);
    level2p_append_bsd_file_native(file);
}

void bsd_append_path_native(uint32 image, const char *path, uint32 path_bytes)
{
    uint32 file;
    if (image != 1)
        draft_fail_fast("Unsupported additional BSD image", image);
    file = resource_load_path_native(image, path, path_bytes);
    level2p_append_bsd_file_native(file);
}

uint32 level2p_sub_80085E40(uint32 data)
{
    uint32 readable_bytes = tim_resource_extent_native(data);
    const uint8 *resource;
    uint32 cursor = data, available = readable_bytes;
    uint32 mode, block_bytes;
    GpuTimImage image;
    FUNCTION_MARKER(0x80085E40, "LEVEL2P.BIN");
    if ((data & 3) || readable_bytes < 4 || readable_bytes > 0xFFFFFFFF - data)
        abort();
    resource = psx_addr(data, readable_bytes);
    if (!resource)
        abort();
    for (;;)
    {
        if (!available)
            break;
        if ((cursor & 3) || available < 4)
            abort();
        if (r_u32(cursor) != 0x10)
            break;
        if (available < 8 || !gpu_read_tim_body(resource + (cursor - data) + 4, available - 4, &image))
            abort();
        tim_upload_payload_native(resource, readable_bytes, &image.pixels, image.pixel_data);
        cursor += 8;
        available -= 8;
        mode = image.mode;
        if (mode & 8)
        {
            tim_upload_payload_native(resource, readable_bytes, &image.clut, image.clut_data);
            block_bytes = r_u32(cursor);
            if (block_bytes > available)
                abort();
            cursor += block_bytes;
            available -= block_bytes;
        }
        if ((cursor & 3) || available < 4)
            abort();
        block_bytes = r_u32(cursor);
        if (block_bytes > available)
            abort();
        cursor += block_bytes;
        available -= block_bytes;
    }
    DrawSync(0);
    return cursor;
}

void level2p_sub_80085EF4(uint32 data, uint32 bank)
{
    uint32 count, index, record, offset, id;
    FUNCTION_MARKER(0x80085EF4, "LEVEL2P.BIN");
    count = r_u32(data); record = data;
    /* TODO: Original resource count, offset table and signed bank identifiers are unchecked */
    for (index = 0; index < count; ++index) {
        offset = r_u32(record + 4); record += 4; id = (uint32)(sint32)(sint16)(index + bank);
        level2p_sub_80041CC0(data + offset, id);
    }
}

uint32 level2p_sub_8006F740(uint32 data)
{
    uint32 count, record, index, size, value;
    FUNCTION_MARKER(0x8006F740, "LEVEL2P.BIN");
    count = (uint32)r_s8(data); w_u32(0x8009A07C, count);
    record = sub_80036BF0(count << 3); w_u32(0x8009A080, record);
    if (!record) { w_u32(0x8009A07C, 0); return 0xFFFFFFFF; }
    data += 2; count = r_u32(0x8009A07C);
    for (index = 0; (sint32)index < (sint32)count; ++index, record += 8) {
        size = (uint32)r_s8(data); data += 2;
        w_u32(record + 4, data); data += size * 20; w_u16(record + 2, size);
        value = r_u16(data); data += 4; w_u16(record, value);
    }
    return 0;
}

void level2p_sub_800860FC(uint32 scene)
{
    uint32 size, base, count, record, end, index, value;
    FUNCTION_MARKER(0x800860FC, "LEVEL2P.BIN");
    size = r_u32(scene + 0x550); base = r_u32(scene + 0x54C); count = r_u32(scene + 0x548);
    end = base + size * 20; record = r_u32(scene + 0x544);
    /* TODO: Original relocation source spans are unchecked */
    for (index = 0; index < count; ++index, record += 8) {
        value = r_u32(record + 4); w_u32(record + 4, value == 0xFFFFFFFF ? 0 : base + value);
        value = r_u32(record + 4);
        if (value >= end) xport_mips_break(0x3FF);
    }
}

void level2p_sub_80086178(uint32 scene)
{
    uint32 size, base, count, record, end, index, value;
    FUNCTION_MARKER(0x80086178, "LEVEL2P.BIN");
    size = r_u32(scene + 0x558); base = r_u32(scene + 0x554); count = r_u32(scene + 0x550);
    end = base + size * 8; record = r_u32(scene + 0x54C);
    /* TODO: Original relocation source spans are unchecked */
    for (index = 0; index < count; ++index, record += 20) {
        value = r_u32(record + 16); w_u32(record + 16, value == 0xFFFFFFFF ? 0 : base + value);
        value = r_u32(record + 16);
        if (value >= end) xport_mips_break(0x3FF);
    }
}

void level2p_sub_800861EC(uint32 scene)
{
    uint32 base, count, record, end, index, value;
    FUNCTION_MARKER(0x800861EC, "LEVEL2P.BIN");
    count = r_u32(scene + 0x560); base = r_u32(scene + 0x55C); end = base + count * 20; record = base;
    /* TODO: Original relocation source spans are unchecked */
    for (index = 0; index < count; ++index, record += 20) {
        value = r_u32(record + 12); w_u32(record + 12, value == 0xFFFFFFFF ? 0 : base + value);
        value = r_u32(record + 12);
        if (value >= end) xport_mips_break(0x3FF);
        value = r_u32(record + 16); w_u32(record + 16, value == 0xFFFFFFFF ? 0 : base + value);
        value = r_u32(record + 16);
        if (value >= end) xport_mips_break(0x3FF);
    }
}

void level2p_sub_80086294(uint32 scene)
{
    uint32 size, base, count, record, end, index, value;
    FUNCTION_MARKER(0x80086294, "LEVEL2P.BIN");
    size = r_u32(scene + 0x570); base = r_u32(scene + 0x56C); count = r_u32(scene + 0x568);
    end = base + size * 28; record = r_u32(scene + 0x564);
    /* TODO: Original relocation source spans are unchecked */
    for (index = 0; index < count; ++index, record += 8) {
        value = r_u32(record); w_u32(record, value == 0xFFFFFFFF ? 0 : base + value); value = r_u32(record);
        if (value >= end) xport_mips_break(0x3FF);
    }
}

void level2p_sub_80086310(uint32 scene)
{
    uint32 size, base, count, record, end, index, value;
    FUNCTION_MARKER(0x80086310, "LEVEL2P.BIN");
    size = r_u32(scene + 0x580); base = r_u32(scene + 0x57C); count = r_u32(scene + 0x578);
    end = base + size * 8; record = r_u32(scene + 0x574);
    /* TODO: Original relocation source spans are unchecked */
    for (index = 0; index < count; ++index, record += 8) {
        value = r_u32(record); w_u32(record, value == 0xFFFFFFFF ? 0 : base + value); value = r_u32(record);
        if (value >= end) xport_mips_break(0x3FF);
    }
}

void level2p_sub_80086384(uint32 scene)
{
    uint32 size, base, count, record, end, index, value;
    FUNCTION_MARKER(0x80086384, "LEVEL2P.BIN");
    size = r_u32(scene + 0x588); base = r_u32(scene + 0x584); count = r_u32(scene + 0x580);
    end = base + size * 8; record = r_u32(scene + 0x57C);
    /* TODO: Original relocation source spans are unchecked */
    for (index = 0; index < count; ++index, record += 8) {
        value = r_u32(record); w_u32(record, value == 0xFFFFFFFF ? 0 : base + value); value = r_u32(record);
        if (value >= end) xport_mips_break(0x3FF);
    }
}

void level2p_sub_800863F8(uint32 data)
{
    uint32 cursor = data + 4, next = data + 6, count, table, index, value;
    FUNCTION_MARKER(0x800863F8, "LEVEL2P.BIN");
    count = r_u32(data);
    if (count == 0xFFFFFFFF) { printf_no_arguments_guest(0x8003D610, 49); w_u32(0x8009DF9C, 0); return; }
    table = sub_80036BF0((count + 1) * 4); w_u32(0x8009DF9C, table);
    if (!table) {
        printf_no_arguments_guest(0x8003D644, 71); xport_mips_break(0);
    }
    count = r_u32(data) + 1;
    /* TODO: Original live count, byte encoding and output table spans are unchecked */
    if ((sint32)count <= 0) return;
    table = r_u32(0x8009DF9C); index = 0;
    do {
        w_u32(table, cursor); table += 4; value = r_u8(cursor); index += 1;
        cursor = next + (0xFF - value) * 2; count = r_u32(data) + 1; next = cursor + 2;
    } while ((sint32)index < (sint32)count);
}

void level2p_sub_8005D944(void)
{
    uint32 mission, level, flags;
    FUNCTION_MARKER(0x8005D944, "LEVEL2P.BIN");
    printf_no_arguments_guest(0x8003C370, 16);
    mission = r_u32(0x8008FCD4); level = r_u32(0x8008FCD8);
    w_u32(0x800968E0, 0); w_u32(0x800968E4, 0); level2p_sub_8008695C(mission, level);
    w_u8(0x80096994, 1); w_u8(0x80096A4C, 1); w_u8(0x80096992, 1); w_u8(0x80096A4A, 1);
    w_u8(0x800969F0, 1); w_u8(0x80096AA8, 1); w_u8(0x800969EE, 1); w_u8(0x80096AA6, 1);
    flags = r_u32(0x80098B8C); w_u32(0x80098B8C, flags & 0xFFFFFFFB); sub_8005D850();
    flags = r_u32(0x80098B8C); w_u32(0x80098B8C, flags & 0xFFFFFEFF); level2p_sub_80068974(0);
    level2p_sub_8005D904();
}

uint32 level2p_sub_8005D9F4(void)
{
    uint32 flags, player;
    FUNCTION_MARKER(0x8005D9F4, "LEVEL2P.BIN");
    flags = r_u32(0x80098B8C);
    if (flags & 0x200) { player = r_u32(0x8009943C); level2p_sub_8005D708(player); }
    flags = r_u32(0x80098B8C);
    if (flags & 0x400) { player = r_u32(0x80099440); level2p_sub_8005D708(player); }
    return 0;
}

uint32 sub_8005DA58(uint32 player)
{
    uint32 value, previous;
    FUNCTION_MARKER(0x8005DA58, "LEVEL2P.BIN");
    value = sub_800706F4(player, 1, 1);
    if ((sint32)value > 0) {
        previous = r_u32(0x80096920);
        if ((sint32)previous <= 0) { w_u32(0x80096920, value); return 1; }
    } else if ((sint32)value < 0) {
        previous = r_u32(0x80096920);
        if ((sint32)previous >= 0) { w_u32(0x80096920, value); return 1; }
    } else w_u32(0x80096920, 0);
    return 0;
}

uint32 sub_8005DAD0(uint32 player)
{
    uint32 value, previous;
    FUNCTION_MARKER(0x8005DAD0, "LEVEL2P.BIN");
    value = sub_800706F4(player, 3, 1);
    if ((sint32)value > 0) {
        previous = r_u32(0x80096924);
        if ((sint32)previous <= 0) { w_u32(0x80096924, value); return 1; }
    } else if ((sint32)value < 0) {
        previous = r_u32(0x80096924);
        if ((sint32)previous >= 0) { w_u32(0x80096924, value); return 1; }
    } else w_u32(0x80096924, 0);
    return 0;
}

uint32 sub_800705BC(uint32 player, uint32 record, uint32 source, uint32 gated)
{
    uint32 mask, mode, value, threshold, scale, product, curve, gain, result, inverted;
    FUNCTION_MARKER(0x800705BC, "LEVEL2P.BIN");
    /* original controller, curve and record indices are unchecked */
    if (gated) {
        mask = r_u32(record + 4);
        if (mask) {
            mode = r_u32(record + 8); value = sub_8004E288(player, mask, 0, mode == 0);
            if (!value) return 0;
        }
    }
    value = r_u8(0x8008FE50 + source + player * 4); threshold = r_u8(record + 0xE);
    if (value < threshold) {
        threshold = r_u8(record + 0xE); scale = r_u32(record + 0x14); product = (threshold - value) * scale;
        product = (uint32)((sint32)product >> 8); curve = r_u8(0x8009A19C + product);
        gain = r_u32(record + 0x20); gain = (uint32)((sint32)gain >> 8); result = (0 - curve) * gain;
    } else if (value < 0xA6) result = 0;
    else {
        threshold = r_u8(record + 0xE); scale = r_u32(record + 0x18); product = (value - threshold) * scale;
        product = (uint32)((sint32)product >> 8); gain = r_u32(record + 0x20); curve = r_u8(0x8009A19C + product);
        gain = (uint32)((sint32)gain >> 8); result = curve * gain;
    }
    inverted = r_u32(record + 0x24);
    return inverted ? 0 - result : result;
}

uint32 sub_800706F4(uint32 player, uint32 axis, uint32 gated)
{
    uint32 record, source;
    FUNCTION_MARKER(0x800706F4, "LEVEL2P.BIN");
    /* original player and axis indices are unchecked */
    record = 0x800B5D48 + player * 0xA0 + axis * 0x28; source = r_u32(record);
    return sub_800705BC(player, record, source, gated);
}

uint32 level2p_sub_80085AD0(uint32 data)
{
    uint32 readable_bytes = tim_resource_extent_native(data);
    const uint8 *resource;
    uint32 cursor = data, available = readable_bytes, count = 0;
    uint32 mode, block_bytes;
    GpuTimImage image;
    FUNCTION_MARKER(0x80085AD0, "LEVEL2P.BIN");
    if ((data & 3) || readable_bytes < 4 || readable_bytes > 0xFFFFFFFF - data)
        abort();
    resource = psx_addr(data, readable_bytes);
    if (!resource)
        abort();
    for (;;)
    {
        if (!available)
            break;
        if ((cursor & 3) || available < 4)
            abort();
        if (r_u32(cursor) != 0x10)
            break;
        if (available < 8 || !gpu_read_tim_body(resource + (cursor - data) + 4, available - 4, &image))
            abort();
        tim_upload_payload_native(resource, readable_bytes, &image.pixels, image.pixel_data);
        cursor += 8;
        available -= 8;
        mode = image.mode;
        ++count;
        if (mode & 8)
        {
            tim_upload_payload_native(resource, readable_bytes, &image.clut, image.clut_data);
            block_bytes = r_u32(cursor);
            if (block_bytes > available)
                abort();
            cursor += block_bytes;
            available -= block_bytes;
        }
        if ((cursor & 3) || available < 4)
            abort();
        block_bytes = r_u32(cursor);
        if (block_bytes > available)
            abort();
        cursor += block_bytes;
        available -= block_bytes;
    }
    return count;
}

uint32 level2p_sub_80085B88(uint32 filename)
{
    uint32 data, result;
    FUNCTION_MARKER(0x80085B88, "LEVEL2P.BIN");
    data = sub_800363FC(filename, NULL, 0);
    if (!data) {
        /* TODO: bind the permitted missing printf adapter */
        printf_no_arguments_guest(0x8003D560, 25);
        return 0xFFFFFFFF;
    }
    result = level2p_sub_80085AD0(data);
    DrawSync(0); sub_80036E44(data);
    return result;
}

void sub_8005F548(uint32 mode)
{
    PSX_RECT area, rectangle;
    uint32 first, second, result = 0, red, green, blue;
    FUNCTION_MARKER(0x8005F548, "LEVEL2P.BIN");
    first = r_u32(0x8003C458);
    second = r_u32(0x8003C45C);
    area.x = (sint16)first;
    area.y = (sint16)(first >> 16);
    area.w = (sint16)second;
    area.h = (sint16)(second >> 16);
    DrawSync(0);
    level2p_sub_80089E0C(512, 240, 5, 1, 0, 0);
    mode &= 0xFF;
    if (mode == 2) {
        result = level2p_sub_80085B88(0x8003C490);
        w_u8(0x80039D24, 0x4F);
        w_u8(0x80039D25, 0x4C);
        w_u8(0x80039D26, 0x5E);
    } else if (mode == 4) {
        if (!r_u32(0x80094904)) {
            result = level2p_sub_80085B88(0x8003C480);
            w_u8(0x80039D24, 0xA3);
            w_u8(0x80039D25, 0x3F);
            w_u8(0x80039D26, 0x30);
        } else if (r_u32(0x8008FCD4) == 9 && r_u32(0x8008FCD8) == 4) {
            result = level2p_sub_80085B88(0x8003C460);
            w_u8(0x80039D24, 0x9B);
            w_u8(0x80039D25, 0x60);
            w_u8(0x80039D26, 0x27);
        } else {
            result = level2p_sub_80085B88(0x8003C470);
            w_u8(0x80039D24, 0xC5);
            w_u8(0x80039D25, 0x58);
            w_u8(0x80039D26, 10);
        }
    }
    if ((sint32)result <= 0)
        return;
    red = r_u8(0x80039D24);
    green = r_u8(0x80039D25);
    blue = r_u8(0x80039D26);
    rectangle.x = 142;
    rectangle.y = 207;
    rectangle.w = 30;
    rectangle.h = 6;
    ClearImage(&rectangle, red, green, blue);
    MoveImage(&area, 0, 240);
    MoveImage(&area, 512, 0);
    DrawSync(0);
}

uint32 level2p_sub_80089E0C(uint32 width, uint32 height, uint32 fade_out, sint32 duration, sint32 input_delay, uint32 fade_target)
{
    FUNCTION_MARKER(0x80089E0C, "LEVEL2P.BIN");
    return level2p_sub_800896A8(0, 0, width, height, 0, fade_out & 0xFF,
                              duration, input_delay, 0x80, fade_target & 0xFF, 0x800);
}

static SCREEN_FADE_PACKETS screen_fade_packet_storage;
static uint32 screen_fade_packet_owner;

SCREEN_FADE_PACKETS *screen_fade_packets_acquire(uint32 original_address)
{
    if (original_address != 0x8008ABF8 && original_address != 0x800896A8)
        draft_fail_fast("Unknown native screen fade packet owner", original_address);
    if (screen_fade_packet_owner)
        draft_fail_fast("Native screen fade packet storage already in use", original_address);
    if (!gpu_register_packet_range(&screen_fade_packet_storage, sizeof(screen_fade_packet_storage)))
        draft_fail_fast("Cannot register native screen fade packets", original_address);
    screen_fade_packet_owner = original_address;
    return &screen_fade_packet_storage;
}

void screen_fade_packets_release(SCREEN_FADE_PACKETS *packets)
{
    if (packets != &screen_fade_packet_storage || !screen_fade_packet_owner)
        draft_fail_fast("Invalid native screen fade packet release", screen_fade_packet_owner);
    screen_fade_packet_owner = 0;
}

uint32 screen_fade_native(uint32 x, uint32 y, uint32 width, uint32 height, uint32 fade_in, uint32 fade_out, sint32 duration, sint32 input_delay, uint32 brightness, uint32 fade_target, uint32 input_mask, uint32 peer_overlay)
{
    DRAWENV draw[2];
    DISPENV display[2];
    SCREEN_FADE_PACKETS *packets;
    SPRT *sprite;
    DR_MODE *page;
    uint32 *ordering;
    uint32 buffer, columns, rows, initial_brightness, state = 0, ticks = 0, settled = 0, result = 0;
    uint32 index, row, column, value, input, candidate, current_x, ordering_base, original_address;
    original_address = peer_overlay ? 0x800896A8 : 0x8008ABF8;
    ordering_base = peer_overlay ? 0x80096B14 : 0x8009A7C8;
    buffer = r_u32(peer_overlay ? 0x80098B88 : 0x8009C83C);
    columns = (width >> 7) + 1; rows = (height >> 8) + 1;
    fade_in &= 0xFF; fade_out &= 0xFF; initial_brightness = brightness & 0xFF; fade_target &= 0xFF;
    DrawSync(0);
    /* legacy repair: reject private bank overflow and repeated packet identities */
    if (buffer > 1 || (rows - 1) * 10 + columns > 50 || (rows - 1) * 5 + columns > 25 || (rows > 1 && columns > 5))
        draft_fail_fast("screen fade packet grid or buffer index", original_address);
    /* legacy repair: define command tails that the SDK copies into its environment cache */
    memset(&draw[0].dr_env, 0, sizeof(draw[0].dr_env));
    memset(&draw[1].dr_env, 0, sizeof(draw[1].dr_env));
    SetDefDrawEnv(&draw[0], 0, 0, (sint32)width, (sint32)height);
    SetDefDrawEnv(&draw[1], 0, height == 240 ? 240 : 0, (sint32)width, (sint32)height);
    draw[0].dtd = 0; draw[1].dtd = 0;
    draw[0].dfe = 0; draw[1].dfe = 0;
    draw[0].isbg = 0; draw[1].isbg = 0;
    SetDefDispEnv(&display[0], 0, height == 240 ? 240 : 0, (sint32)width, (sint32)height);
    SetDefDispEnv(&display[1], 0, 0, (sint32)width, (sint32)height);
    display[0].isinter = height > 256; display[1].isinter = height > 256;
    PutDrawEnv(&draw[buffer]); PutDispEnv(&display[buffer]);
    packets = screen_fade_packets_acquire(original_address);
    if (!packets) draft_fail_fast("screen fade native packet lease", original_address);
    for (index = 0; index < 2; ++index) {
        for (row = 0; row < rows; ++row) {
            for (column = 0; column < columns; ++column) {
                sprite = &packets->sprites[index][row * 10 + column];
                /* define the tag before the SDK initializer preserves its link bits */
                sprite->tag = 0;
                SetSprt(sprite);
                sprite->p[0].xy.x = (sint16)(column << 7); sprite->p[0].xy.y = (sint16)(row << 8);
                sprite->p[0].uv.u = 0; sprite->p[0].uv.v = 0;
                sprite->w = (sint16)(column == columns - 1 ? width & 0x7F : 128);
                sprite->h = (sint16)(row == rows - 1 ? height & 0xFF : 256);
                sprite->p[0].attr = 0;
            }
        }
    }
    SetDispMask(1);
    if (!fade_in) state = 1;
    for (;;) {
        if (state == 3) {
            DrawSync(0); VSync(0);
            ClearOTagR((uint32 *)psx_addr(ordering_base + (buffer << 12), 512 * sizeof(uint32)), 512);
            ClearOTagR((uint32 *)psx_addr(ordering_base + ((1 - buffer) << 12), 512 * sizeof(uint32)), 512);
            screen_fade_packets_release(packets);
            return result;
        }
        if (peer_overlay) { sub_8004E66C(); input = r_u32(0x8008FE5C); }
        else { sub_8004D974(); input = r_u32(0x80093B7C); }
        if (state == 1) {
            if (!duration) state = 3;
            else if ((input_delay < (sint32)ticks && (input & input_mask)) || (duration < (sint32)ticks && duration > 0)) {
                state = 2; result = input & input_mask;
            }
        } else if (!state) {
            if (initial_brightness & 0x80) {
                candidate = (brightness & 0xFF) - fade_in;
                if ((sint32)candidate < 129) {
                    brightness = 128; ++settled;
                    if ((sint32)settled >= 3) state = 1;
                } else brightness -= fade_in;
            } else {
                candidate = (brightness & 0xFF) + fade_in;
                if (candidate < 128) brightness += fade_in;
                else {
                    brightness = 128; ++settled;
                    if ((sint32)settled >= 3) state = 1;
                }
            }
        } else if (state == 2) {
            if (fade_target & 0x80) {
                candidate = (brightness & 0xFF) + fade_out;
                if (candidate < fade_target) brightness += fade_out;
                else { brightness = fade_target; state = 3; }
            } else {
                candidate = (brightness & 0xFF) - fade_out;
                if ((sint32)fade_target < (sint32)candidate) brightness -= fade_out;
                else { brightness = fade_target; state = 3; }
            }
        }
        ordering = (uint32 *)psx_addr(ordering_base + (buffer << 12), 512 * sizeof(uint32));
        ClearOTagR(ordering, 512);
        if (state != 1) {
            for (row = 0; row < rows; ++row) {
                current_x = x;
                for (column = 0; column < columns; ++column) {
                    page = &packets->pages[buffer][row * 5 + column];
                    if (state - 2 < 2) value = GetTPage(2, 1, (sint32)(column << 7), (sint32)(row << 8));
                    else value = GetTPage(2, 1, (sint32)current_x, (sint32)(y + (row << 8)));
                    current_x += 128;
                    page->tag = 0;
                    SetDrawMode(page, 0, 1, value, NULL);
                    sprite = &packets->sprites[buffer][row * 10 + column];
                    sprite->rgbc.r = (uint8)brightness; sprite->rgbc.g = (uint8)brightness; sprite->rgbc.b = (uint8)brightness;
                    AddPrim(ordering, sprite);
                    AddPrim(ordering, page);
                }
            }
        }
        DrawSync(0); VSync(0);
        buffer = buffer == 0;
        PutDrawEnv(&draw[buffer]); PutDispEnv(&display[buffer]);
        DrawOTag((uint32 *)psx_addr(ordering_base + ((1 - buffer) << 12), 512 * sizeof(uint32)));
        ++ticks;
    }
}

uint32 sub_800896A8(uint32 x, uint32 y, uint32 width, uint32 height, uint32 fade_in, uint32 fade_out, sint32 duration, sint32 input_delay, uint32 brightness, uint32 fade_target, uint32 input_mask)
{
    FUNCTION_MARKER(0x800896A8, "LEVEL2P.BIN");
    return screen_fade_native(x, y, width, height, fade_in, fade_out, duration, input_delay, brightness, fade_target, input_mask, 1);
}

void level2p_sub_8005D708(uint32 owner)
{
    uint32 state, handle, target = 0, flags;
    FUNCTION_MARKER(0x8005D708, "LEVEL2P.BIN");
    level2p_sub_8005D3B8(owner, 1);
    state = r_u32(owner + 0x388); handle = r_u32(state + 0xA0);
    /* original handle index and target are unchecked */
    if (handle) target = r_u32(0x80099460 + (handle & 0xFFFF) * 4);
    level2p_sub_80047EC8(target);
    flags = r_u32(0x80098B8C); flags &= 0xFFFFFFFD; flags &= 0xFFFFF9FF; w_u32(0x80098B8C, flags);
}



void sub_8005D790(uint32 mode)
{
    FUNCTION_MARKER(0x8005D790, "LEVEL2P.BIN");
    w_u8(0x8008FCDC, mode); mode &= 0xFF;
    switch (mode) {
    case 1: w_u32(0x80039C58, 3); sub_8005D788(); break;
    case 2: w_u32(0x80039C58, 1); break;
    case 3: w_u32(0x80039C58, 2); break;
    case 4: w_u32(0x80039C58, 0); sub_8005D788(); break;
    }
    level2p_sub_800895F8(); level2p_sub_80085F80(mode); sub_8005CC20();
}

void sub_8005D850(void)
{
    static const uint32 destinations[4] = {0x80096995, 0x80096A4D, 0x800969F1, 0x80096AA9};
    uint32 scene, enabled, index, value;
    FUNCTION_MARKER(0x8005D850, "LEVEL2P.BIN");
    scene = r_u32(0x80098FB0); enabled = r_u32(scene + 0xA0);
    if (enabled) return;
    for (index = 0; index < 4; ++index) {
        value = r_u8(scene + 0xCE); w_u8(destinations[index], value);
        value = r_u8(scene + 0xCF); w_u8(destinations[index] + 1, value);
        value = r_u8(scene + 0xD0); w_u8(destinations[index] + 2, value);
    }
}

void level2p_sub_8005D904(void)
{
    uint32 index, value;
    FUNCTION_MARKER(0x8005D904, "LEVEL2P.BIN");
    /* original table index is unchecked */
    index = r_u32(0x80039C6C) * 4;
    value = r_u32(0x80096928 + index); w_u32(0x800968C8, value);
    value = r_u32(0x80096948 + index); w_u32(0x800968C4, value);
}

void level2p_sub_80085F80(uint32 mode)
{
    uint32 active, level, value, owner, next, callback, kind;
    FUNCTION_MARKER(0x80085F80, "LEVEL2P.BIN");
    active = r_u32(0x8009B690);
    if (!active) return;
    level = r_u32(0x8008FCD8);
    if ((sint32)level > 0) {
        value = r_u32(0x80039D88); printf_integer_guest(0x8003D57C, 22, (sint32)(value << 4));
        ResetGraph(1); level2p_sub_8005C830(); level2p_sub_80085F78();
        printf_no_arguments_guest(0x8003D594, 26); sub_8005ABD0();
        owner = r_u32(0x80099434);
        /* TODO: Original actor list assumes valid pointers and no cycles */
        while (owner) {
            callback = r_u32(owner + 0x384); next = r_u32(owner + 4);
            if (callback) {
                kind = r_u32(owner + 8); printf_integer_guest(0x8003D5B0, 26, (sint32)kind);
                callback = r_u32(owner + 0x384); level2p_object_destroy_native(callback, owner);
            }
            owner = next;
        }
        value = r_u32(0x80039D88); printf_integer_guest(0x8003D57C, 22, (sint32)(value << 4));
        sub_800613D4();
        w_u32(0x80099434, 0); w_u32(0x8009B790, 0); w_u32(0x8009B798, 0);
        printf_no_arguments_guest(0x8003D5CC, 25); level2p_sub_800890E4();
        printf_no_arguments_guest(0x8003D5E8, 13); sub_80036AF8();
        value = r_u32(0x80039D88); printf_integer_guest(0x8003D57C, 22, (sint32)(value << 4));
        sub_8005F548(mode & 0xFF);
        printf_no_arguments_guest(0x8003D5F8, 24); level2p_sub_80042BC4();
    }
    w_u32(0x8009B690, 0);
}

void level2p_sub_80087A50(void)
{
    uint32 z, record, index, x, y;
    sint32 step, offset;
    FUNCTION_MARKER(0x80087A50, "LEVEL2P.BIN");
    step = (r_s16(0x800B639C) * 32) / 200;
    record = 0x800B6348;
    for (index = 0; index < 2; ++index, record += 0x28) {
        w_u8(record + 3, 9); w_u8(record + 7, 0x2C); w_u16(record + 0x16, 15); w_u16(record + 0xE, 0x3FBF);
        w_u8(record + 0xC, 0xC0); w_u8(record + 0xD, 0x60); w_u8(record + 0x14, 0xDF); w_u8(record + 0x15, 0x60);
        w_u8(record + 0x1C, 0xC0); w_u8(record + 0x1D, 0x7F); w_u8(record + 0x24, 0xDF); w_u8(record + 0x25, 0x7F);
        w_u8(record + 4, 0x80); w_u8(record + 5, 0x80); w_u8(record + 6, 0x80);
    }
    offset = (step * 0xAAB) >> 12;
    x = r_u16(0x800B6398); w_u16(0x800B63A0, x + offset);
    y = r_u16(0x800B639A); z = r_u16(0x800B639C);
    w_u16(0x800B63A2, y); w_u16(0x800B63A4, z); w_u16(0x800B63A8, x);
    w_u16(0x800B63AA, y + step); w_u16(0x800B63AC, z);
}

void level2p_sub_80087B60(uint32 positions, uint32 count)
{
    uint32 random, color = 0x8009DFAC, output = 0x8009E7CC, step, index, bias, square, angle, root, product;
    sint32 y, cosine, sine;
    FUNCTION_MARKER(0x80087B60, "LEVEL2P.BIN");
    random = sub_8001552C();
    step = (random >> 12) & 7;
    count &= 0xFFFF;
    for (index = 0; index < count; ++index, output += 4, positions += 8) {
        color += step;
        w_u8(output, r_u8(color));
        w_u8(output + 1, r_u8(color + 1));
        step = (step + 1) & 7;
        w_u8(output + 2, r_u8(color + 2));
        random = sub_8001552C();
        bias = r_u8(r_u32(0x80098FB0) + 0x58F);
        y = (sint16)(0 - ((bias << 8) + ((random * 0x5FFF) >> 15)));
        square = (0x6FFF - y) * (y + 0x6FFF);
        w_u16(positions + 2, y);
        random = sub_8001552C();
        angle = (random >> 3) & 0xFFFF;
        root = SquareRoot0PSX(square, 0x8003440C);
        cosine = rcos(angle);
        sine = rsin(angle);
        product = root * (uint32)cosine;
        w_u16(positions, (sint32)product >> 12);
        product = root * (uint32)sine;
        w_u16(positions + 4, (sint32)product >> 12);
    }
}

void level2p_sub_80087CE0(void)
{
    uint32 scene, z;
    sint32 coordinate;
    FUNCTION_MARKER(0x80087CE0, "LEVEL2P.BIN");
    scene = r_u32(0x80098FB0);
    if (r_u32(scene + 0x594)) {
        coordinate = r_s16(scene + 0x594);
        printf_integer_hex_guest(0x8003D768, 38, coordinate, (uint32)coordinate);
        scene = r_u32(0x80098FB0);
        coordinate = r_s16(scene + 0x596);
        printf_integer_hex_guest(0x8003D790, 38, coordinate, (uint32)coordinate);
        scene = r_u32(0x80098FB0);
        w_u16(0x800B6398, 0);
        w_u16(0x800B6398 + 2, r_u16(scene + 0x594));
        z = r_u16(scene + 0x596);
        w_u32(0x8009DFA8, 1);
        w_u16(0x800B6398 + 4, z);
        level2p_sub_80087A50();
    } else {
        printf_no_arguments_guest(0x8003D7B8, 50);
    }
    level2p_sub_80087B60(0x8009DFD4, 255);
}

void level2p_sub_800894E8(uint32 channel)
{
    uint32 index, address, setting;
    sint16 volume;
    FUNCTION_MARKER(0x800894E8, "LEVEL2P.BIN");
    index = r_u8(0x8009F490);
    address = r_u32(0x8009F474 + index * 4);
    setting = r_u32(0x8003864C);
    SpuSetVoiceStartAddr((sint32)channel, address);
    switch (setting) {
    case 1: volume = 0x800; break;
    case 2: volume = 0x1000; break;
    case 3: volume = 0x2000; break;
    case 4: volume = 0x3000; break;
    case 5: volume = 0x3800; break;
    case 6: volume = 0x3FFF; break;
    default: volume = 0; break;
    }
    SpuSetVoiceVolume((sint32)channel, volume, volume);
    SpuSetVoicePitch((sint32)channel, 0x800);
    spu_voice_adsr_native((sint32)channel, 0, 0, 0, 3, 15, 1, 1, 3);
    SpuSetKey(1, 1u << (channel & 31));
}

uint32 level2p_music_start_refs_native(XportMemoryRef filename, uint32 filename_bytes)
{
    uint32 buffer, file, size, cursor;
    sub_8001DD80(0);
    SpuSetTransferMode(1);
    buffer = r_u32(0x8009F484);
    w_u8(0x8009F490, 0);
    if (!buffer) w_u32(0x8009F484, 0x8009F49C);
    for (;;) {
        buffer = r_u32(0x8009F484);
        if (file_stream_begin_refs_native(1, filename, filename_bytes, 1, 0xA000, buffer)) break;
        printf_no_arguments_guest(0x8003D870, 87);
        sub_8001D180();
        level2p_sub_80049DF8();
    }
    file = r_u32(0x8008FE14);
    buffer = r_u32(0x8009F484);
    size = r_u32(file + 4);
    w_u32(0x8009F488, buffer);
    w_u32(0x8009F48C, size);
    w_u32(0x8009F46C, size);
    level2p_sub_8004A484();
    spu_transfer_callback_image_guest(0, "LEVEL2P.BIN");
    SpuSetTransferStartAddr(r_u32(0x8009F474));
    sub_8001575C(r_u32(0x8009F488), 0x5000);
    cursor = r_u32(0x8009F488);
    size = r_u32(0x8009F46C);
    w_u32(0x8009F488, cursor + 0x5000);
    w_u32(0x8009F46C, size - 0x5000);
    SpuIsTransferCompleted(1);
    SpuSetTransferStartAddr(r_u32(0x8009F474 + 4));
    cursor = r_u32(0x8009F488);
    w_u8(cursor + 0x4FF1, 3);
    sub_8001575C(r_u32(0x8009F488), 0x5000);
    size = r_u32(0x8009F46C);
    buffer = r_u32(0x8009F484);
    w_u32(0x8009F488, buffer);
    w_u32(0x8009F46C, size - 0x5000);
    SpuIsTransferCompleted(1);
    level2p_sub_8004A23C(1, 0xA000);
    SpuSetTransferMode(0);
    spu_irq_callback_image_guest(0x80089268, "LEVEL2P.BIN");
    spu_transfer_callback_image_guest(0x80089188, "LEVEL2P.BIN");
    SpuSetVoiceLoopStartAddr(0, r_u32(0x8009F474));
    sub_8001DF70(r_u32(0x8009F474 + 4) + 32);
    sub_8001DD80(1);
    level2p_sub_800894E8(0);
    return 0;
}

uint32 level2p_sub_800892E8(uint32 filename)
{
    FUNCTION_MARKER(0x800892E8, "LEVEL2P.BIN");
    return level2p_music_start_refs_native(xport_guest_ref(filename), 0);
}

void level2p_sub_8006FD40(void)
{
    uint32 scene, state, count, record, index, flags;
    FUNCTION_MARKER(0x8006FD40, "LEVEL2P.BIN");
    scene = r_u32(0x80099430); state = r_u32(scene + 0x388); count = r_u32(state + 0x10); record = r_u32(state + 0x14);
    for (index = 0; (sint32)index < (sint32)count; ++index, record += 8) {
        flags = r_u32(record); w_u32(record, flags & 0xFFFFFFFC);
    }
}

void level2p_sub_8006F53C(void)
{
    uint32 scene, state, count, record, index = 0, data, kind;
    FUNCTION_MARKER(0x8006F53C, "LEVEL2P.BIN");
    scene = r_u32(0x80099430); state = r_u32(scene + 0x388); count = r_u32(state + 0x10); record = r_u32(state + 0x14);
    while ((sint32)index < (sint32)count) {
        data = r_u32(record + 4); kind = r_u32(data + 0xC);
        if ((sint32)kind > 0 && (sint32)kind < 7) sub_80061700(0, record);
        index += 1; count = r_u32(state + 0x10); record += 8;
    }
}

void level2p_sub_8006F1DC(void)
{
    uint32 index;
    FUNCTION_MARKER(0x8006F1DC, "LEVEL2P.BIN");
    w_u32(0x8009A070, 0); w_u32(0x8009A074, 0); w_u32(0x8009A078, 0);
    for (index = 0; index < 64; ++index) w_u32(0x8009A180 - index * 4, 0);
}

void level2p_sub_80087D9C(void)
{
    uint32 scene, first, second, third, buffer, index, record = 0x800B60F8, y, next_y;
    FUNCTION_MARKER(0x80087D9C, "LEVEL2P.BIN");
    scene = r_u32(0x80098FB0); first = r_u8(scene + 0x58C); w_u8(0x800B6338, first);
    second = r_u8(scene + 0x58E); w_u8(0x800B6339, second); third = r_u8(scene + 0x58D);
    w_u8(0x800B633B, first >> 1); w_u8(0x800B633C, second >> 1); w_u8(0x800B633A, third); w_u8(0x800B633D, third >> 1);
    for (buffer = 0; buffer < 2; ++buffer) {
        y = 210;
        for (index = 0; index < 8; ++index, record += 0x24) {
            next_y = y + 30;
            w_u16(record + 0xA, y); w_u16(record + 0x12, y); y -= 30;
            w_u8(record + 3, 8); w_u8(record + 7, 0x38); w_u16(record + 8, 0); w_u16(record + 0x10, 0x200);
            w_u16(record + 0x18, 0); w_u16(record + 0x1A, next_y); w_u16(record + 0x20, 0x200); w_u16(record + 0x22, next_y);
        }
    }
}

void level2p_sub_800890E4(void)
{
    uint32 count, index = 0, record = 0x8009EBCC, value;
    FUNCTION_MARKER(0x800890E4, "LEVEL2P.BIN");
    count = r_u32(0x8009EBC8);
    /* TODO: Original live signed count and buffer list span are unchecked */
    while ((sint32)index < (sint32)count) {
        value = r_u32(record); record += 8; sub_80036E44(value);
        count = r_u32(0x8009EBC8); index += 1;
    }
    w_u32(0x8009EBC8, 0);
}

void level2p_sub_800895F8(void)
{
    FUNCTION_MARKER(0x800895F8, "LEVEL2P.BIN");
    spu_transfer_callback_image_guest(0, "LEVEL2P.BIN");
    spu_irq_callback_image_guest(0, "LEVEL2P.BIN");
    ds_read_callback_image_guest(0, "LEVEL2P.BIN");
    w_u8(0x8008FE30, 0);
    w_u8(0x8008FE10, 0);
    sub_8001DD80(0);
    SpuSetKey(0, 1);
    level2p_sub_8004A484();
    sub_8001AD98();
    VSync(0);
    VSync(0);
    spu_transfer_callback_image_guest(r_u32(0x8009F494), "LEVEL2P.BIN");
    spu_irq_callback_image_guest(r_u32(0x8009F498), "LEVEL2P.BIN");
    w_u32(0x8009F468, 0);
    w_u32(0x800A94C8, 0xFFFFFFFF);
    w_u32(0x8009F484, 0);
}

void level2p_sub_8005D490(void)
{
    char filename[32];
    const char *format;
    uint32 channel, owner, next, kind, player, flags, active, index;
    sint32 first, second;
    int length;
    FUNCTION_MARKER(0x8005D490, "LEVEL2P.BIN");
    printf_no_arguments_guest(0x8003C2A0, 18);
    printf_no_arguments_guest(0x8003C2B4, 50);
    for (channel = 1; channel < 24; ++channel)
        level2p_sub_80042714(channel);
    w_u32(0x8008D2AC, 0);
    w_u32(0x800A94B0, 250);
    w_u32(0x80099058, 0);
    w_u32(0x80099054, 0);
    w_u32(0x8009905C, 0);
    w_u32(0x8009691C, 1);
    w_u32(0x80096918, 0);
    w_u32(0x80099060, 0);
    w_u32(0x80094900, 0);
    DrawSync(0);
    owner = r_u32(0x80099434);
    while (owner)
    {
        kind = r_u32(owner + 8);
        next = r_u32(owner + 4);
        if (!kind || (kind > 3 && kind != 8))
            level2p_sub_80066C64(owner);
        owner = next;
    }
    level2p_sub_800895F8();
    ds_read_callback_image_guest(0x80049D90, "LEVEL2P.BIN");
    sub_800613D4();
    level2p_sub_800890E4();
    sub_80061250();
    sub_80053FD8();
    level2p_sub_8006FD40();
    level2p_sub_8006F53C();
    player = r_u32(0x8009943C);
    level2p_sub_8005D3B8(player, 0);
    owner = r_u32(0x80099418);
    level2p_sub_80047EC8(owner);
    level2p_sub_8006F1DC();
    sub_80053B04();
    player = r_u32(0x80099440);
    level2p_sub_8005D3B8(player, 0);
    owner = r_u32(0x8009941C);
    level2p_sub_80047EC8(owner);
    player = r_u32(0x8009943C);
    sub_80061700(player, 0);
    player = r_u32(0x80099440);
    sub_80061700(player, 0);
    flags = r_u32(0x80098B8C);
    w_u32(0x80098B8C, flags & 0xFFFFFFFD);
    level2p_sub_8005C828();
    level2p_sub_80087CE0();
    level2p_sub_80087D9C();
    sub_8005D45C();
    sub_80053808();
    active = r_u32(0x80099060);
    w_u32(0x8009905C, 1);
    if (active)
    {
        printf_no_arguments_guest(0x8003C324, 73);
        return;
    }
    w_u32(0x80099060, 1);
    spu_irq_callback_image_guest(0x80089268, "LEVEL2P.BIN");
    index = (r_u32(0x8008FCD8) - 1) << 2;
    first = r_s32(0x8009688C + index);
    flags = r_u32(0x80038658);
    second = r_s32(0x800968A8 + index);
    format = flags ? "\\data\\msn%d\\lvl%d\\m%d_%da.vb" : "\\data\\msn%d\\lvl%d\\m%d_%d.vb";
    length = snprintf(filename, sizeof(filename), format, first, second, first, second);
    if (length < 0 || length >= sizeof(filename))
        abort();
    music_stream_start_path_native(1, filename, length + 1);
}

void sub_8005D45C(void)
{
    uint32 index;
    FUNCTION_MARKER(0x8005D45C, "LEVEL2P.BIN");
    w_u32(0x8008FF38, 0xFFFFFFFF);
    for (index = 0; index < 100; ++index) w_u32(0x800930BC - index * 0x80, 0);
}

void level2p_sub_8005D3B8(uint32 owner, uint32 mode)
{
    uint32 state, value;
    FUNCTION_MARKER(0x8005D3B8, "LEVEL2P.BIN");
    state = r_u32(owner + 0x388);
    /* the mode carrier is not consumed by 5D0DC */
    sub_8005D0DC(owner, state);
    value = r_u16(state + 0x714); w_u16(state + 0x714, value + 1);
    if (mode) level2p_sub_8006F9B8(owner);
    else { level2p_sub_8006F890(owner); sub_80061700(owner, 0); }
    value = r_u32(0x800993FC); w_u32(owner + 0x3BC, value - 1);
    sub_8006591C(owner); level2p_sub_80065A20(owner); level2p_sub_8004DFBC(owner);
}

uint32 level2p_sub_8006F800(uint32 player)
{
    uint32 scene, state, count, record, index, data, kind, id;
    FUNCTION_MARKER(0x8006F800, "LEVEL2P.BIN");
    scene = r_u32(0x80099430); state = r_u32(scene + 0x388); count = r_u32(state + 0x10); record = r_u32(state + 0x14);
    for (index = 0; (sint32)index < (sint32)count; ++index, record += 8) {
        data = r_u32(record + 4); kind = r_u32(data);
        if (kind == 0x8877B646) {
            id = (uint32)r_s16(data + 0x34);
            if (id == player) return record;
        }
    }
    level2p_sub_800885B8(4, 0x38);
    return 0;
}

uint32 level2p_sub_8006F890(uint32 owner)
{
    uint32 state, port, record, data, value, x, y, z, pitch, yaw, roll, delta, previous;
    FUNCTION_MARKER(0x8006F890, "LEVEL2P.BIN");
    state = r_u32(owner + 0x388); port = r_u8(state + 0x726); record = level2p_sub_8006F800(port);
    data = r_u32(record + 4); value = (uint32)r_s16(data + 0x10); w_u32(owner + 0x20C, value << 16);
    data = r_u32(record + 4); value = (uint32)r_s16(data + 0x12); w_u32(owner + 0x210, value << 16);
    data = r_u32(record + 4); value = (uint32)r_s16(data + 0x14); w_u32(owner + 0x214, value << 16);
    data = r_u32(record + 4); state = r_u32(owner + 0x388); value = (uint32)r_s16(data + 0x18);
    y = r_u32(owner + 0x210); w_u32(owner + 0x228, value << 16);
    data = r_u32(record + 4); z = r_u32(owner + 0x214); value = (uint32)r_s16(data + 0x1A);
    pitch = r_u32(owner + 0x228); w_u32(owner + 0x22C, value << 16);
    data = r_u32(record + 4); x = r_u32(owner + 0x20C); yaw = r_u32(owner + 0x22C);
    roll = (uint32)r_s16(data + 0x1C);
    w_u32(owner + 0x258, x); w_u32(owner + 0x25C, y); w_u32(owner + 0x260, z);
    w_u32(owner + 0x264, pitch); w_u32(owner + 0x268, yaw);
    roll <<= 16; w_u32(owner + 0x230, roll); w_u32(owner + 0x26C, roll); w_u32(state + 0x7F4, pitch);
    value = r_u32(owner + 0x22C); w_u32(state + 0x800, value);
    value = r_u32(owner + 0x228); delta = r_u32(owner + 0x234); previous = r_u32(state + 0x7F4);
    w_u32(state + 0x7FC, value + delta - previous);
    value = r_u32(owner + 0x22C); delta = r_u32(owner + 0x238); previous = r_u32(state + 0x800);
    w_u32(state + 0x808, value + delta - previous);
    return 1;
}

uint32 level2p_sub_8006F9B8(uint32 owner)
{
    uint32 point[3];
    uint32 scene, state, other, table, count, record, index, data, kind, flags, value;
    uint32 candidates = 0, safe = 0, selected, previous, height, delta;
    sint32 result;
    FUNCTION_MARKER(0x8006F9B8, "LEVEL2P.BIN");
    scene = r_u32(0x80099430); state = r_u32(scene + 0x388); other = r_u32(0x8009943C);
    table = r_u32(state + 0x14); count = r_u32(state + 0x10);
    if (owner == other) other = r_u32(0x80099440);
    /* original table and player pointers are unchecked */
    record = table;
    for (index = 0; (sint32)index < (sint32)count; ++index, record += 8) {
        flags = r_u32(record);
        if (flags & 3) continue;
        data = r_u32(record + 4); kind = r_u32(data);
        if (kind != 0xFD092133) continue;
        /* borrow the initialized point for each distance query */
        value = r_s16(data + 0x10); point[0] = value << 16;
        data = r_u32(record + 4); value = r_s16(data + 0x12); candidates += 1; point[1] = value << 16;
        data = r_u32(record + 4); value = r_s16(data + 0x14); point[2] = value << 16;
        result = distance_native_origin(point, owner + 0x20C);
        if (result > 0x7CFFFFF) {
            result = distance_native_origin(point, other + 0x20C);
            if (result > 0x7CFFFFF) safe += 1;
        }
    }
    if (!candidates) return level2p_sub_8006F890(owner);
    value = sub_8001552C(); value *= safe; selected = (sint32)value >> 15; record = table;
    for (index = 0; (sint32)index < (sint32)count; ++index, record += 8) {
        flags = r_u32(record);
        if (flags & 3) continue;
        data = r_u32(record + 4); kind = r_u32(data);
        if (kind != 0xFD092133) continue;
        value = r_s16(data + 0x10); point[0] = value << 16;
        data = r_u32(record + 4); value = r_s16(data + 0x12); point[1] = value << 16;
        data = r_u32(record + 4); value = r_s16(data + 0x14); point[2] = value << 16;
        result = distance_native_origin(point, owner + 0x20C);
        if (result <= 0x7CFFFFF && safe) continue;
        result = distance_native_origin(point, other + 0x20C);
        if (result <= 0x7CFFFFF && safe) continue;
        previous = selected; selected -= 1;
        if (previous) continue;
        data = r_u32(record + 4); value = r_s16(data + 0x10); w_u32(owner + 0x20C, value << 16);
        data = r_u32(record + 4); value = r_s16(data + 0x12); w_u32(owner + 0x210, value << 16);
        data = r_u32(record + 4); value = r_s16(data + 0x14); w_u32(owner + 0x214, value << 16);
        data = r_u32(record + 4); value = r_s16(data + 0x18); w_u32(owner + 0x228, value << 16);
        data = r_u32(record + 4); value = r_s16(data + 0x1A); w_u32(owner + 0x22C, value << 16);
        data = r_u32(record + 4); value = r_s16(data + 0x1C); w_u32(owner + 0x230, value << 16);
        height = level2p_sub_8003F140(owner + 0x20C, 0, 1, 0, 0, 1);
        value = (sint16)height;
        if ((sint32)value != -0x7FFF) { data = r_u32(record + 4); w_u16(data + 0x12, height); w_u32(owner + 0x210, value << 16); }
        state = r_u32(owner + 0x388); value = r_u32(owner + 0x228); w_u32(state + 0x7F4, value);
        value = r_u32(owner + 0x22C); w_u32(state + 0x800, value);
        value = r_u32(owner + 0x228); delta = r_u32(owner + 0x234); previous = r_u32(state + 0x7F4); w_u32(state + 0x7FC, value + delta - previous);
        value = r_u32(owner + 0x22C); delta = r_u32(owner + 0x238); previous = r_u32(state + 0x800); w_u32(state + 0x808, value + delta - previous);
        return 1;
    }
    return 0;
}

void level2p_sub_8006FD98(uint32 player, uint32 button, uint32 mask, uint32 mode)
{
    uint32 offset;
    FUNCTION_MARKER(0x8006FD98, "LEVEL2P.BIN");
    offset = (player * 9 + button) * 4;
    w_u32(0x800B6028 + offset, mask); w_u32(0x800B6078 + offset, mode);
}

void level2p_sub_800703AC(uint32 player, uint32 axis, uint32 source, uint32 parameter4, uint32 parameter5, uint32 sensitivity, uint32 inverted)
{
    uint32 record, input, value;
    FUNCTION_MARKER(0x800703AC, "LEVEL2P.BIN");
    record = 0x800B5D48 + player * 0xA0 + axis * 0x28;
    w_u32(record, source); w_u32(record + 4, parameter4); w_u32(record + 8, parameter5);
    input = 0x800B5D08 + player * 32 + source * 8;
    value = r_u8(input); w_u8(record + 0xC, value);
    value = r_u8(input + 1); w_u8(record + 0xD, value);
    value = r_u8(input + 2); w_u8(record + 0xE, value);
    value = r_u8(input + 3); w_u8(record + 0xF, value);
    value = r_u8(input + 4); w_u32(record + 0x24, inverted); w_u8(record + 0x10, value);
    level2p_sub_8007045C(player, axis, sensitivity, 0);
}

void level2p_sub_8006FF1C(uint32 player, uint32 axis, uint32 positive, uint32 negative, uint32 parameter5, uint32 parameter6, uint32 sensitivity, uint32 inverted, uint32 reset)
{
    uint32 record;
    FUNCTION_MARKER(0x8006FF1C, "LEVEL2P.BIN");
    record = 0x800B5E88 + player * 0xD0 + axis * 0x34;
    w_u32(record + 4, negative); w_u32(record, positive); w_u32(record + 8, parameter5);
    w_u32(record + 0xC, parameter6); w_u32(record + 0x20, inverted);
    level2p_sub_8006FFC0(player, axis, sensitivity, 0);
    if (reset) { w_u32(record + 0x28, 0x200000); w_u32(record + 0x2C, 0); w_u32(record + 0x30, 2); }
}

void level2p_sub_800700B0(uint32 player, uint32 axis, uint32 gain)
{
    uint32 record;
    FUNCTION_MARKER(0x800700B0, "LEVEL2P.BIN");
    record = 0x800B5E88 + player * 0xD0 + axis * 0x34;
    w_u32(record + 0x24, 0); w_u32(record + 0x28, gain); w_u32(record + 0x2C, 0);
}

void level2p_sub_800707D4(uint32 player, uint32 mode)
{
    FUNCTION_MARKER(0x800707D4, "LEVEL2P.BIN");
    w_u32(0x8009A190 + player * 4, mode);
}

uint32 level2p_sub_80070980(uint32 player, uint32 layout, uint32 inverted)
{
    static const uint32 buttons[6][9] = {
        {2, 4, 0x40, 1, 8, 8, 0x800, 0x400, 0x200},
        {0x40, 0x10, 0x20, 1, 0x80, 0x80, 0x800, 0x200, 2},
        {2, 4, 0x40, 0x400, 8, 8, 0x800, 0x80, 1},
        {2, 0x40, 0x20, 4, 8, 8, 0x800, 0x400, 1},
        {0x80, 0x20, 0x10, 1, 0x40, 0x40, 0x800, 0x400, 2},
        {0x40, 0x10, 0x20, 1, 0x80, 0x80, 0x800, 3, 2}
    };
    static const uint32 sources[6][4] = {
        {3, 2, 1, 0}, {3, 0, 1, 2}, {3, 0, 1, 2}, {3, 2, 1, 0}, {3, 2, 1, 0}, {3, 2, 1, 0}
    };
    static const uint32 button_axes[6][4][4] = {
        {{0x1000, 0x4000, 0x10, 0}, {0x8000, 0x2000, 0x10, 0}, {0x1000, 0x4000, 0x10, 1}, {0x8000, 0x2000, 0x10, 1}},
        {{0x1000, 0x4000, 0x10, 0}, {4, 8, 0, 0}, {0x1000, 0x4000, 0x10, 1}, {0x8000, 0x2000, 0, 0}},
        {{0x1000, 0x4000, 0x20, 0}, {0x8000, 0x2000, 0x20, 1}, {0x1000, 0x4000, 0x20, 1}, {0x8000, 0x2000, 0x20, 0}},
        {{0x1000, 0x4000, 0x10, 0}, {0x8000, 0x2000, 0x10, 0}, {0x1000, 0x4000, 0x10, 1}, {0x8000, 0x2000, 0x10, 1}},
        {{0x1000, 0x4000, 0x40, 0}, {0x8000, 0x2000, 0, 0}, {0x1000, 0x4000, 0x40, 1}, {4, 8, 0, 0}},
        {{0x1000, 0x4000, 2, 0}, {4, 8, 0, 1}, {0x1000, 0x4000, 2, 1}, {0x8000, 0x2000, 0, 1}}
    };
    uint32 index, sensitivity, source_sensitivity, button_sensitivity, axis_inverted;
    FUNCTION_MARKER(0x80070980, "LEVEL2P.BIN");
    if (layout == 0xFFFFFFFF) {
        layout = r_s8(0x8008FE58 + player) ? 3 : 2; inverted = 0;
    }
    if (layout > 5) return 0;
    for (index = 0; index < 9; ++index) level2p_sub_8006FD98(player, index, buttons[layout][index], layout == 5 && index == 3 ? 2 : 0);
    sensitivity = r_u32(0x8009A198);
    level2p_sub_800703AC(player, 0, sources[layout][0], 0, 0, sensitivity, 0);
    sensitivity = r_u32(0x8009A198);
    level2p_sub_800703AC(player, 1, sources[layout][1], 0, 0, sensitivity, 0);
    source_sensitivity = layout == 5 ? 0x680000 : 0x3C0000;
    level2p_sub_800703AC(player, 2, sources[layout][2], 0, 0, source_sensitivity, inverted);
    source_sensitivity = layout == 5 ? 0x280000 : 0x3C0000;
    level2p_sub_800703AC(player, 3, sources[layout][3], 0, 0, source_sensitivity, 0);
    for (index = 0; index < 4; ++index) {
        button_sensitivity = index < 2 ? r_u32(0x8009A198) : 0x3C0000;
        axis_inverted = index == 2 ? inverted : 0;
        level2p_sub_8006FF1C(player, index, button_axes[layout][index][0], button_axes[layout][index][1], button_axes[layout][index][2], button_axes[layout][index][3], button_sensitivity, axis_inverted, 1);
    }
    level2p_sub_800700B0(player, 0, 0x200000); level2p_sub_800700B0(player, 1, 0x200000);
    level2p_sub_800700B0(player, 2, 0x20000); level2p_sub_800700B0(player, 3, 0x20000);
    level2p_sub_800707D4(player, layout == 5 ? 2 : 1);
    w_u32(0x8009A188 + player * 4, layout != 0 && layout != 5);
    return 0;
}
