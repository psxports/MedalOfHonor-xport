#include "game_shell_signatures.h"
#include "batch.h"
#include <string.h>
#include <stdlib.h>
#include "game_level2p_signatures.h"
#include "xport_trace.h"

const SHELL_DIRECTORY *shell_load_archive_file(const char *name, uint8 reuse_buffer)
{
    FUNCTION_MARKER(0x8003D078, "SHELL.BIN");
    return shell_read_archive_file(name, reuse_buffer ? &shell_resources.work : &shell_resources.shared);
}

const SHELL_DIRECTORY *shell_read_archive_file(const char *name, SHELL_DIRECTORY *directory)
{
    FUNCTION_MARKER(0x8003D0B4, "SHELL.BIN");
    const SHELL_DIRECTORY *result = native_load_shell_resource(name, directory);
    if (!result) shell_resources.allocation_error = -2;
    return result;
}

char *shell_format_disc_path(char *output, uint32 capacity, const char *name, uint32 device_prefix)
{
    uint32 prefix = device_prefix ? 6u : 0u;
    char *cursor = output;
    FUNCTION_MARKER(0x8003D2CC, "SHELL.BIN");
    if (*name != '\\') ++prefix;
    if (capacity < prefix + 3u || strlen(name) > capacity - prefix - 3u)
        abort();
    if (device_prefix)
    {
        memcpy(cursor, "cdrom:", 6);
        cursor += 6;
    }
    if (*name != '\\') *cursor++ = '\\';
    while (*name)
    {
        uint8 character = (uint8)*name++;
        *cursor++ = (char)(character >= 0x61 ? character - 0x20 : character);
    }
    memcpy(cursor, ";1", 3);
    return output;
}

void audio_menu_enter(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x8003DF34, "SHELL.BIN");
    shell_load_screen_resource(screen, "data\\scr2\\maudio.rsc", 0);
    screen->back_requested = 0;
}

void audio_menu_leave(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x8003DF68, "SHELL.BIN");
    shell_release_screen_resources(screen);
}

void audio_menu_release(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x8003DF8C, "SHELL.BIN");
    audio_menu_leave(screen);
}

void audio_menu_draw(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x8003E994, "SHELL.BIN");
    shell_draw_screen(screen, 0);
}

void calibration_leave(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x800400AC, "SHELL.BIN");
    shell_release_screen_resources(screen);
}

void calibration_release(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x800400D0, "SHELL.BIN");
    calibration_leave(screen);
}

void calibration_show_group_images(SCREEN_STATE *screen, uint32 enabled)
{
    SHELL_GROUP *element;
    SHELL_IMAGE *data;
    FUNCTION_MARKER(0x80040E64, "SHELL.BIN");
    element = screen->first_group;
    while (element)
    {
        data = element->single_image;
        if ((sint16)data->width == 0x309)
            data->hidden = (uint8)enabled == 0;
        element = element->next;
    }
}

void movie_screen_leave(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x80041DF0, "SHELL.BIN");
    shell_set_display_mode(2, 1, 0, 0, 0);
    SCREEN_STATE *phases = screen;
    phases->enter = 1;
    phases->leave = 0;
    shell_resources.allocation_error = -2;
}

void movie_screen_release(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x80041E44, "SHELL.BIN");
    (void)screen;
}

void layout_menu_enter(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x80042ED4, "SHELL.BIN");
    SCREEN_STATE *state = screen;
    state->selection = &game_settings.controls[game_settings.current_player != 0].layout;
    state->saved_layout = *state->selection;
    shell_load_screen_resource(screen, "data\\scr1\\mconfig.rsc", 0);
}

void layout_menu_leave(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x80042F40, "SHELL.BIN");
    shell_release_screen_resources(screen);
}

void layout_menu_release(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x80042F64, "SHELL.BIN");
    layout_menu_leave(screen);
}

void layout_menu_draw(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x80043138, "SHELL.BIN");
    shell_draw_screen(screen, 0);
}

void controls_menu_leave(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x80043850, "SHELL.BIN");
    shell_release_screen_resources(screen);
}

void controls_menu_release(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x80043874, "SHELL.BIN");
    controls_menu_leave(screen);
}

void controls_menu_draw(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x800448BC, "SHELL.BIN");
    shell_draw_screen(screen, 0);
}

void calibration_select_feedback(SCREEN_STATE *screen, sint32 selection)
{
    SHELL_GROUP *list;
    SHELL_IMAGE *element = 0;
    FUNCTION_MARKER(0x80040DB0, "SHELL.BIN");
    list = screen->layers[0];
    if (selection == 3)
    {
        for (element = list->first_image; element; element = element->next) {
            if ((sint16)element->width == 0x309) element->hidden = 1;
        }
        return;
    }
    if (list && selection >= 0 && selection <= (sint32)(list->image_count - 1u))
        for (element = list->first_image; element; element = element->next) {
            if ((sint32)element->index == selection) break;
        }
    element->hidden = 0;
}

uint32 movie_poll_skip(void)
{
    FUNCTION_MARKER(0x80042BAC, "SHELL.BIN");
    shell_poll_input();
    if ((uint8)shell_consume_button(12))
    {
        movie_route.skip_intro = 1;
        return 2;
    }
    if ((uint8)shell_consume_button(6) || (uint8)shell_consume_button(7) ||
        (uint8)shell_consume_button(8) || (uint8)shell_consume_button(9)) return 2;
    return 1;
}

void controls_menu_enter(SCREEN_STATE *screen)
{
    SHELL_GROUP *element = 0;
    FUNCTION_MARKER(0x800437A4, "SHELL.BIN");
    controls_bind_player(screen);
    shell_load_screen_resource(screen, "data\\scr1\\mctrl.rsc", 0);
    if (screen && (sint32)(screen->group_count - 1u) >= 0)
        for (element = screen->first_group; element && element->index;
            element = element->next) { }
    shell_calibration.player = element->image->index != 0;
}

void enigma_menu_draw(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x80048A10, "SHELL.BIN");
    shell_draw_screen(screen, 0);
}

uint32 shell_draw_foreground(SCREEN_STATE *screen)
{
    SHELL_GROUP *data;
    SHELL_IMAGE *element;
    FUNCTION_MARKER(0x8004BEEC, "SHELL.BIN");
    if (!screen) return (uint32)-2;
    data = screen->layers[1];
    if (!data) return 1;
    for (element = data->first_image; element; element = element->next) {
        shell_draw_image(element, 1);
    }
    for (SHELL_WIDGET *widget = data->first_widget; widget; widget = widget->next) {
        shell_draw_widget(widget);
    }
    return 0;
}

void level2p_sub_80049D88(void)
{
    FUNCTION_MARKER(0x80049D88, "LEVEL2P.BIN");
}

uint32 level2p_sub_80049E24(void)
{
    FUNCTION_MARKER(0x80049E24, "LEVEL2P.BIN");
    return 0;
}

uint32 sub_8005A974(uint32 index, uint32 owner)
{
    FUNCTION_MARKER(0x8005A974, "LEVEL2P.BIN");
    return owner + (index << 2) + 0x4C;
}

void level2p_sub_8005C828(void)
{
    FUNCTION_MARKER(0x8005C828, "LEVEL2P.BIN");
}

void level2p_sub_8005C830(void)
{
    FUNCTION_MARKER(0x8005C830, "LEVEL2P.BIN");
}

void level2p_sub_8005CBA8(void)
{
    FUNCTION_MARKER(0x8005CBA8, "LEVEL2P.BIN");
    w_u32(0x800968D4, 120);
}

void sub_8005D788(void)
{
    FUNCTION_MARKER(0x8005D788, "LEVEL2P.BIN");
}

static void level2p_property_result(uint32 object, uint32 property, uint32 extended)
{
    uint32 offset, width = 2, shift = 0, mask = ~0u, type = 10, result;
    if (!extended && property > 0x12) return;
    switch (property)
    {
    case 0: offset = 0x28; break;
    case 1: offset = 0x2A; break;
    case 2: offset = 0x2C; break;
    case 3: offset = 0x2E; break;
    case 4: offset = 0x32; break;
    case 5: offset = 0x34; break;
    case 0xD: offset = 0x54; width = 4; type = 11; break;
    case 0xE: offset = 0x30; width = 1; mask = 1; break;
    case 0xF: offset = 0x30; width = 4; shift = 1; mask = 1; break;
    case 0x10: offset = 0x30; width = 4; shift = 2; mask = 1; break;
    case 0x11: offset = 0x30; width = 4; shift = 3; mask = 1; break;
    case 0x12: offset = 0x36; break;
    case 0x13: offset = 0x58; width = 1; mask = 1; break;
    case 0x14: offset = 0x5E; break;
    case 0x15: offset = 0x59; width = 1; break;
    case 0x17: offset = 0x64; width = 4; type = 11; break;
    case 0x18: offset = 0x5A; width = 1; break;
    case 0x19: offset = 0x5B; width = 1; break;
    case 0x1A: offset = 0x5C; width = 1; break;
    case 0x1B: offset = 0x68; width = 4; type = 11; break;
    case 0x1C: offset = 0x5D; width = 1; break;
    default: return;
    }
    result = 0x800ABAF8 + (r_u32(0x80099388) << 3);
    w_u32(result, type);
    if (width == 1) w_u32(result + 4, (r_u8(object + offset) >> shift) & mask);
    else if (width == 2) w_u32(result + 4, (uint32)(sint32)r_s16(object + offset));
    else w_u32(result + 4, (r_u32(object + offset) >> shift) & mask);
}

void sub_8005F9D4(uint32 object, uint32 property)
{
    uint32 offset, slot, value;
    FUNCTION_MARKER(0x8005F9D4, "LEVEL2P.BIN");
    switch (property) {
    case 0: offset = 0x28; break;
    case 1: offset = 0x2A; break;
    case 2: offset = 0x2C; break;
    case 3: offset = 0x2E; break;
    case 4: offset = 0x32; break;
    case 5: offset = 0x34; break;
    case 13: case 14: case 15: case 16: case 17:
        offset = 0;
        break;
    case 18: offset = 0x36; break;
    default: return;
    }
    slot = 0x800ABAF8 + r_u32(0x80099388) * 8;
    w_u32(slot, property == 13 ? 11 : 10);
    if (property == 13)
        value = r_u32(object + 0x54);
    else if (property == 14)
        value = r_u8(object + 0x30) & 1;
    else if (property >= 15 && property <= 17)
        value = (r_u32(object + 0x30) >> (property - 14)) & 1;
    else
        value = (uint32)(sint32)r_s16(object + offset);
    w_u32(slot + 4, value);
}

void sub_8005FC2C(uint32 object, uint32 property)
{
    uint32 offset, width = 2, shift = 0, mask = 0xFFFFFFFF, type = 10;
    uint32 slot, value;
    FUNCTION_MARKER(0x8005FC2C, "LEVEL2P.BIN");
    switch (property) {
    case 0: offset = 0x28; break;
    case 1: offset = 0x2A; break;
    case 2: offset = 0x2C; break;
    case 3: offset = 0x2E; break;
    case 4: offset = 0x32; break;
    case 5: offset = 0x34; break;
    case 0xD: offset = 0x54; width = 4; type = 11; break;
    case 0xE: offset = 0x30; width = 1; mask = 1; break;
    case 0xF: offset = 0x30; width = 4; shift = 1; mask = 1; break;
    case 0x10: offset = 0x30; width = 4; shift = 2; mask = 1; break;
    case 0x11: offset = 0x30; width = 4; shift = 3; mask = 1; break;
    case 0x12: offset = 0x36; break;
    case 0x13: offset = 0x58; width = 1; mask = 1; break;
    case 0x14: offset = 0x5E; break;
    case 0x15: offset = 0x59; width = 1; break;
    case 0x17: offset = 0x64; width = 4; type = 11; break;
    case 0x18: offset = 0x5A; width = 1; break;
    case 0x19: offset = 0x5B; width = 1; break;
    case 0x1A: offset = 0x5C; width = 1; break;
    case 0x1B: offset = 0x68; width = 4; type = 11; break;
    case 0x1C: offset = 0x5D; width = 1; break;
    default: return;
    }
    slot = 0x800ABAF8 + r_u32(0x80099388) * 8;
    w_u32(slot, type);
    if (width == 1)
        value = (r_u8(object + offset) >> shift) & mask;
    else if (width == 2)
        value = (uint32)(sint32)r_s16(object + offset);
    else
        value = (r_u32(object + offset) >> shift) & mask;
    w_u32(slot + 4, value);
}

void level2p_sub_80066C08(void)
{
    FUNCTION_MARKER(0x80066C08, "LEVEL2P.BIN");
}

void level2p_sub_800684D4(uint32 object, uint32 first, uint32 second, uint32 third)
{
    FUNCTION_MARKER(0x800684D4, "LEVEL2P.BIN");
    w_u32(object + 0x20C, first);
    w_u32(object + 0x210, second);
    w_u32(object + 0x214, third);
}

uint32 level2p_sub_80068974(uint32 value)
{
    uint32 previous;
    FUNCTION_MARKER(0x80068974, "LEVEL2P.BIN");
    previous = r_u32(0x80099400);
    w_u32(0x80099400, value);
    return previous;
}

uint32 level2p_sub_80068A40(uint32 unused, uint32 low, uint32 high)
{
    FUNCTION_MARKER(0x80068A40, "LEVEL2P.BIN");

    return (high << 16) | (low & 0xFFFF);
}

uint32 sub_80068A50(uint32 object)
{
    FUNCTION_MARKER(0x80068A50, "LEVEL2P.BIN");
    return r_u16(object);
}

void level2p_sub_80068A5C(uint32 object)
{
    FUNCTION_MARKER(0x80068A5C, "LEVEL2P.BIN");
    w_u32(object, 0);
}

void level2p_sub_80068E58(uint32 object)
{
    FUNCTION_MARKER(0x80068E58, "LEVEL2P.BIN");
    w_u16(object + 2, 1);
}

void level2p_sub_8006A9C4(uint32 object, uint32 first, uint32 second, uint32 third)
{
    FUNCTION_MARKER(0x8006A9C4, "LEVEL2P.BIN");
    w_u32(object + 4, first);
    w_u32(object + 8, second);
    w_u32(object + 12, third);
}

void level2p_sub_8006F44C(uint32 object)
{
    FUNCTION_MARKER(0x8006F44C, "LEVEL2P.BIN");
    w_u32(object + 0x284, 0);
}

void level2p_sub_80085F78(void)
{
    FUNCTION_MARKER(0x80085F78, "LEVEL2P.BIN");
}

void level2p_sub_800864D8(void)
{
    FUNCTION_MARKER(0x800864D8, "LEVEL2P.BIN");
}

uint32 level2p_sub_80087870(void)
{
    FUNCTION_MARKER(0x80087870, "LEVEL2P.BIN");
    return r_u32(0x800B60F0);
}

void level2p_sub_80089E74(void)
{
    FUNCTION_MARKER(0x80089E74, "LEVEL2P.BIN");
}

void level2p_sub_80089E7C(void)
{
    FUNCTION_MARKER(0x80089E7C, "LEVEL2P.BIN");
}

uint32 level2p_sub_80089E84(void)
{
    FUNCTION_MARKER(0x80089E84, "LEVEL2P.BIN");
    return 1;
}

void level2p_sub_80089E8C(void)
{
    FUNCTION_MARKER(0x80089E8C, "LEVEL2P.BIN");
}

uint32 level2p_sub_8008AFF4(uint32 object)
{
    FUNCTION_MARKER(0x8008AFF4, "LEVEL2P.BIN");
    w_u32(object + 0x18, 0);
    return object;
}

void sub_8008BCC4(void)
{
    FUNCTION_MARKER(0x8008BCC4, "LEVEL2P.BIN");
}

void sub_8008BCCC(void)
{
    FUNCTION_MARKER(0x8008BCCC, "LEVEL2P.BIN");
}

void level2p_sub_8008BCD4(void)
{
    FUNCTION_MARKER(0x8008BCD4, "LEVEL2P.BIN");
}

static void level2p_property_variant(uint32 object, uint32 property, uint32 layout)
{
    uint32 offset, width = 1, type = 10, mask = ~0u, result;
    if (property <= 0x12 || (layout == 6 && property <= 0x1C))
    {
        level2p_property_result(object, property, layout == 6);
        return;
    }
    if (layout == 3)
    {
        switch (property)
        {
        case 0x13: offset = 0x58; mask = 1; break;
        case 0x14: offset = 0x68; width = 2; break;
        case 0x15: offset = 0x59; break;
        case 0x17: offset = 0x78; width = 4; type = 11; break;
        case 0x18: offset = 0x5F; break;
        case 0x19: offset = 0x60; break;
        case 0x1A: offset = 0x61; break;
        case 0x1B: offset = 0x7C; width = 4; type = 11; break;
        case 0x1C: offset = 0x62; break;
        case 0x1D: offset = 0x5A; break;
        case 0x1E: offset = 0x63; break;
        case 0x1F: offset = 0x5B; break;
        case 0x20: offset = 0x64; break;
        case 0x21: offset = 0x5C; break;
        case 0x22: offset = 0x6A; width = 2; break;
        case 0x23: offset = 0x65; break;
        case 0x24: offset = 0x66; break;
        case 0x25: offset = 0x5D; break;
        case 0x26: offset = 0x6C; width = 2; break;
        case 0x27: offset = 0x6E; width = 2; break;
        case 0x28: offset = 0x5E; break;
        case 0x29: offset = 0x70; width = 2; break;
        default: return;
        }
    }
    else if (layout == 4)
    {
        switch (property)
        {
        case 0x13: offset = 0x58; mask = 1; break;
        case 0x14: offset = 0x5E; width = 2; break;
        case 0x15: offset = 0x59; break;
        case 0x16: offset = 0x60; width = 4; type = 11; break;
        case 0x17: offset = 0x64; width = 4; type = 11; break;
        case 0x18: offset = 0x5A; break;
        case 0x19: offset = 0x5B; break;
        case 0x1A: offset = 0x5C; break;
        default: return;
        }
    }
    else if (layout == 5 && property == 0x13)
    {
        offset = 0x58; width = 4; type = 11;
    }
    else if (layout == 6 && property == 0x1D)
    {
        offset = 0x6C; width = 4; type = 11;
    }
    else return;
    result = 0x800ABAF8 + (r_u32(0x80099388) << 3);
    w_u32(result, type);
    if (width == 1) w_u32(result + 4, r_u8(object + offset) & mask);
    else if (width == 2) w_u32(result + 4, (uint32)(sint32)r_s16(object + offset));
    else w_u32(result + 4, r_u32(object + offset));
}

void sub_80060010(uint32 object, uint32 property)
{
    uint32 offset, width = 2, shift = 0, mask = 0xFFFFFFFF, type = 10;
    uint32 slot, value;
    FUNCTION_MARKER(0x80060010, "LEVEL2P.BIN");
    switch (property) {
    case 0: offset = 0x28; break;
    case 1: offset = 0x2A; break;
    case 2: offset = 0x2C; break;
    case 3: offset = 0x2E; break;
    case 4: offset = 0x32; break;
    case 5: offset = 0x34; break;
    case 0xD: offset = 0x54; width = 4; type = 11; break;
    case 0xE: offset = 0x30; width = 1; mask = 1; break;
    case 0xF: offset = 0x30; width = 4; shift = 1; mask = 1; break;
    case 0x10: offset = 0x30; width = 4; shift = 2; mask = 1; break;
    case 0x11: offset = 0x30; width = 4; shift = 3; mask = 1; break;
    case 0x12: offset = 0x36; break;
    case 0x13: offset = 0x58; width = 1; mask = 1; break;
    case 0x14: offset = 0x68; break;
    case 0x15: offset = 0x59; width = 1; break;
    case 0x17: offset = 0x78; width = 4; type = 11; break;
    case 0x18: offset = 0x5F; width = 1; break;
    case 0x19: offset = 0x60; width = 1; break;
    case 0x1A: offset = 0x61; width = 1; break;
    case 0x1B: offset = 0x7C; width = 4; type = 11; break;
    case 0x1C: offset = 0x62; width = 1; break;
    case 0x1D: offset = 0x5A; width = 1; break;
    case 0x1E: offset = 0x63; width = 1; break;
    case 0x1F: offset = 0x5B; width = 1; break;
    case 0x20: offset = 0x64; width = 1; break;
    case 0x21: offset = 0x5C; width = 1; break;
    case 0x22: offset = 0x6A; break;
    case 0x23: offset = 0x65; width = 1; break;
    case 0x24: offset = 0x66; width = 1; break;
    case 0x25: offset = 0x5D; width = 1; break;
    case 0x26: offset = 0x6C; break;
    case 0x27: offset = 0x6E; break;
    case 0x28: offset = 0x5E; width = 1; break;
    case 0x29: offset = 0x70; break;
    default: return;
    }
    slot = 0x800ABAF8 + r_u32(0x80099388) * 8;
    w_u32(slot, type);
    if (width == 1)
        value = (r_u8(object + offset) >> shift) & mask;
    else if (width == 2)
        value = (uint32)(sint32)r_s16(object + offset);
    else
        value = (r_u32(object + offset) >> shift) & mask;
    w_u32(slot + 4, value);
}

void sub_80060630(uint32 object, uint32 property)
{
    uint32 offset, width = 2, shift = 0, mask = 0xFFFFFFFF, type = 10;
    uint32 slot, value;
    FUNCTION_MARKER(0x80060630, "LEVEL2P.BIN");
    switch (property) {
    case 0: offset = 0x28; break;
    case 1: offset = 0x2A; break;
    case 2: offset = 0x2C; break;
    case 3: offset = 0x2E; break;
    case 4: offset = 0x32; break;
    case 5: offset = 0x34; break;
    case 0xD: offset = 0x54; width = 4; type = 11; break;
    case 0xE: offset = 0x30; width = 1; mask = 1; break;
    case 0xF: offset = 0x30; width = 4; shift = 1; mask = 1; break;
    case 0x10: offset = 0x30; width = 4; shift = 2; mask = 1; break;
    case 0x11: offset = 0x30; width = 4; shift = 3; mask = 1; break;
    case 0x12: offset = 0x36; break;
    case 0x13: offset = 0x58; width = 1; mask = 1; break;
    case 0x14: offset = 0x5E; break;
    case 0x15: offset = 0x59; width = 1; break;
    case 0x16: offset = 0x60; width = 4; type = 11; break;
    case 0x17: offset = 0x64; width = 4; type = 11; break;
    case 0x18: offset = 0x5A; width = 1; break;
    case 0x19: offset = 0x5B; width = 1; break;
    case 0x1A: offset = 0x5C; width = 1; break;
    default: return;
    }
    slot = 0x800ABAF8 + r_u32(0x80099388) * 8;
    w_u32(slot, type);
    if (width == 1)
        value = (r_u8(object + offset) >> shift) & mask;
    else if (width == 2)
        value = (uint32)(sint32)r_s16(object + offset);
    else
        value = (r_u32(object + offset) >> shift) & mask;
    w_u32(slot + 4, value);
}

void sub_800609E8(uint32 object, uint32 property)
{
    uint32 offset, width = 2, shift = 0, mask = 0xFFFFFFFF, type = 10;
    uint32 slot, value;
    FUNCTION_MARKER(0x800609E8, "LEVEL2P.BIN");
    switch (property) {
    case 0: offset = 0x28; break;
    case 1: offset = 0x2A; break;
    case 2: offset = 0x2C; break;
    case 3: offset = 0x2E; break;
    case 4: offset = 0x32; break;
    case 5: offset = 0x34; break;
    case 0xD: offset = 0x54; width = 4; type = 11; break;
    case 0xE: offset = 0x30; width = 1; mask = 1; break;
    case 0xF: offset = 0x30; width = 4; shift = 1; mask = 1; break;
    case 0x10: offset = 0x30; width = 4; shift = 2; mask = 1; break;
    case 0x11: offset = 0x30; width = 4; shift = 3; mask = 1; break;
    case 0x12: offset = 0x36; break;
    case 0x13: offset = 0x58; width = 4; type = 11; break;
    default: return;
    }
    slot = 0x800ABAF8 + r_u32(0x80099388) * 8;
    w_u32(slot, type);
    if (width == 1)
        value = (r_u8(object + offset) >> shift) & mask;
    else if (width == 2)
        value = (uint32)(sint32)r_s16(object + offset);
    else
        value = (r_u32(object + offset) >> shift) & mask;
    w_u32(slot + 4, value);
}

void sub_80060C6C(uint32 object, uint32 property)
{
    uint32 offset, width = 2, shift = 0, mask = 0xFFFFFFFF, type = 10;
    uint32 slot, value;
    FUNCTION_MARKER(0x80060C6C, "LEVEL2P.BIN");
    switch (property) {
    case 0: offset = 0x28; break;
    case 1: offset = 0x2A; break;
    case 2: offset = 0x2C; break;
    case 3: offset = 0x2E; break;
    case 4: offset = 0x32; break;
    case 5: offset = 0x34; break;
    case 0xD: offset = 0x54; width = 4; type = 11; break;
    case 0xE: offset = 0x30; width = 1; mask = 1; break;
    case 0xF: offset = 0x30; width = 4; shift = 1; mask = 1; break;
    case 0x10: offset = 0x30; width = 4; shift = 2; mask = 1; break;
    case 0x11: offset = 0x30; width = 4; shift = 3; mask = 1; break;
    case 0x12: offset = 0x36; break;
    case 0x13: offset = 0x58; width = 1; mask = 1; break;
    case 0x14: offset = 0x5E; break;
    case 0x15: offset = 0x59; width = 1; break;
    case 0x17: offset = 0x64; width = 4; type = 11; break;
    case 0x18: offset = 0x5A; width = 1; break;
    case 0x19: offset = 0x5B; width = 1; break;
    case 0x1A: offset = 0x5C; width = 1; break;
    case 0x1B: offset = 0x68; width = 4; type = 11; break;
    case 0x1C: offset = 0x5D; width = 1; break;
    case 0x1D: offset = 0x6C; width = 4; type = 11; break;
    default: return;
    }
    slot = 0x800ABAF8 + r_u32(0x80099388) * 8;
    w_u32(slot, type);
    if (width == 1)
        value = (r_u8(object + offset) >> shift) & mask;
    else if (width == 2)
        value = (uint32)(sint32)r_s16(object + offset);
    else
        value = (r_u32(object + offset) >> shift) & mask;
    w_u32(slot + 4, value);
}

void sub_8006107C(uint32 owner, uint32 instance, uint32 property)
{
    uint32 object;
    FUNCTION_MARKER(0x8006107C, "LEVEL2P.BIN");
    if (instance) object = r_u32(instance + 4);
    else
    {
        if (!owner) return;
        object = r_u32(r_u32(owner + 0x1C) + 4);
    }
    switch (r_u32(object + 0xC))
    {
    case 1: sub_8005F9D4(object, property); break;
    case 2: sub_8005FC2C(object, property); break;
    case 3: sub_80060010(object, property); break;
    case 4: sub_80060630(object, property); break;
    case 5: sub_800609E8(object, property); break;
    case 6: sub_80060C6C(object, property); break;
    }
}

uint32 sub_8005309C(uint32 owner, uint32 instance, uint32 category)
{
    uint32 list, end, value;
    FUNCTION_MARKER(0x8005309C, "LEVEL2P.BIN");
    if (owner) instance = r_u32(owner + 0x1C);
    if (!instance) return 0;
    list = r_u32(r_u32(instance + 4) + 0x48);
    if (!list) return 0;
    end = list + 4 + (r_u32(list) << 2);
    list += 4;
    while (list < end)
    {
        value = r_u8(list);
        list += 4;
        if (value == category) return 1;
    }
    return 0;
}

uint32 sub_8005311C(uint32 left_owner, uint32 left_instance, uint32 right_owner, uint32 right_instance, uint32 category)
{
    uint32 left_object = 0, right_object = 0, left, right, left_count, right_count;
    uint32 left_end, right_end, left_value, right_value;
    FUNCTION_MARKER(0x8005311C, "LEVEL2P.BIN");
    if (left_owner) left_instance = r_u32(left_owner + 0x1C);
    if (left_instance) left_object = r_u32(left_instance + 4);
    if (right_owner) right_instance = r_u32(right_owner + 0x1C);
    if (right_instance) right_object = r_u32(right_instance + 4);
    left = r_u32(left_object + 0x48);
    if (!left) return 0;
    right = r_u32(right_object + 0x48);
    if (!right) return 0;
    left_count = r_u32(left);
    right_count = r_u32(right);
    if (!left_count || !right_count) return 0;
    left += 4;
    right += 4;
    left_end = left + (left_count << 2);
    right_end = right + (right_count << 2);
    while (left < left_end && r_u16(left + 2) < category) left += 4;
    while (right < right_end && r_u16(right + 2) < category) right += 4;
    while (left < left_end && right < right_end)
    {
        left_value = r_u32(left);
        if ((left_value >> 16) != category) return 0;
        right_value = r_u32(right);
        if ((right_value >> 16) != category) return 0;
        if (left_value < right_value) left += 4;
        else
        {
            right += 4;
            if (left_value == right_value) return 1;
        }
    }
    return 0;
}

void level2p_sub_8005F984(void)
{
    FUNCTION_MARKER(0x8005F984, "LEVEL2P.BIN");
    w_u32(0x80098B8C, r_u32(0x80098B8C) | 0x40);
}

void sub_8005F9A0(uint32 format, ...)
{
    FUNCTION_MARKER(0x8005F9A0, "LEVEL2P.BIN");
    /* original only spills unused argument homes, omitted under native ABI */

}

uint32 sub_8005F9B8(uint32 object)
{
    FUNCTION_MARKER(0x8005F9B8, "LEVEL2P.BIN");
    return object ? r_u32(object + 0xC) & 0x80000u : 1u;
}

uint32 sub_80061148(uint32 owner, uint32 instance, uint32 offset)
{
    FUNCTION_MARKER(0x80061148, "LEVEL2P.BIN");
    if (instance) owner = r_u32(instance + 4);
    else if (!owner) return 0;
    return owner + 0x20 + offset;
}

uint32 sub_80061174(uint32 owner, uint32 instance)
{
    uint32 object, type;
    FUNCTION_MARKER(0x80061174, "LEVEL2P.BIN");
    if (instance) return r_u32(r_u32(instance + 4) + 0x54);
    if (!owner || sub_80068A64(owner)) return ~0u;
    object = r_u32(r_u32(owner + 0x1C) + 4);
    type = r_u32(object + 0xC);
    if (type == 3) return r_u32(object + 0x78);
    if (type == 2 || type == 4 || type == 6) return r_u32(object + 0x64);
    return ~0u;
}

void sub_8006123C(uint32 flags, uint32 object)
{
    FUNCTION_MARKER(0x8006123C, "LEVEL2P.BIN");
    w_u32(object + 0x40, r_u32(object + 0x40) | flags);
}

uint32 sub_80061250(void)
{
    FUNCTION_MARKER(0x80061250, "LEVEL2P.BIN");
    w_u32(0x8009938C, r_u32(r_u32(0x80098FB0) + 0x59C));
    if (!sub_800618D4()) return 0;
    w_u32(0x8009939C, 0);
    w_u32(0x80099398, 0);
    memset(psx_addr(0x800993A0u, 0x58u), 0, 0x58u);
    w_u32(0x800993A0, 0x80064658);
    w_u32(0x800993A4, 0x80064858);
    w_u32(0x800993A8, 0x80064A34);
    w_u32(0x800993AC, 0x80064B4C);
    w_u32(0x800993B0, 0x80064BB8);
    w_u32(0x800993B4, 0x80064C10);
    w_u32(0x800993B8, 0x80064C58);
    w_u32(0x800993D4, 0x80064E48);
    w_u32(0x800993D8, 0x80064F30);
    w_u32(0x800993DC, 0x80064F88);
    w_u32(0x800993E0, 0x80064FC8);
    w_u32(0x800993E4, 0x80065008);
    w_u32(0x800993BC, 0x80064EA0);
    w_u32(0x800993C0, 0x80065108);
    w_u32(0x800993C4, 0x8006517C);
    w_u32(0x800993C8, 0x8006520C);
    w_u32(0x800993CC, ~0u);
    w_u32(0x800993D0, 0x80064AAC);
    w_u32(0x800993E8, 0x80065070);
    w_u32(0x800993F4, 0x800650B0);
    w_u32(0x800993EC, 0x80064CCC);
    w_u32(0x800993F0, 0x80064E08);
    w_u32(0x80094908, 120);
    return 1;
}

void sub_800613D4(void)
{
    FUNCTION_MARKER(0x800613D4, "LEVEL2P.BIN");
    if (r_u32(0x8009938C)) w_u32(0x8009938C, 0);
    sub_800619A0();
    w_u32(0x8009939C, 0);
    w_u32(0x80099398, 0);
}

uint32 sub_80061410(uint32 event, uint32 owner, uint32 instance, uint32 payload)
{
    FUNCTION_MARKER(0x80061410, "LEVEL2P.BIN");
    return sub_80061FE4(event, owner, instance, payload, 0);
}

uint32 sub_80061430(void)
{
    uint32 tail, head, count;
    FUNCTION_MARKER(0x80061430, "LEVEL2P.BIN");
    tail = r_u32(0x8009939C);
    head = r_u32(0x80099398);
    count = tail - head;
    if ((sint32)count < 0) count += 128;
    return count;
}

uint32 sub_8006145C(void)
{
    uint32 head, tail, next;
    FUNCTION_MARKER(0x8006145C, "LEVEL2P.BIN");
    head = r_u32(0x80099398);
    tail = r_u32(0x8009939C);
    if (head != tail)
    {
        if (sub_800652C8(0x800B4CF8 + (head << 5)))
            level2p_sub_80062424(0x800B4CF8 + (r_u32(0x80099398) << 5));
        next = r_u32(0x80099398) + 1u;
        w_u32(0x80099398, (sint32)next < 128 ? next : 0);
    }
    head = r_u32(0x80099398);
    tail = r_u32(0x8009939C);
    return head == tail;
}

uint32 sub_800614FC(void)
{
    uint32 count, processed = 0, next, head, tail;
    FUNCTION_MARKER(0x800614FC, "LEVEL2P.BIN");
    count = sub_80061430();
    if ((sint32)count > 0)
    {
        do
        {
            ++processed;
            sub_8005F9A0(0x8003C780, processed, count);
            if (sub_800652C8(0x800B4CF8 + (r_u32(0x80099398) << 5)))
                level2p_sub_80062424(0x800B4CF8 + (r_u32(0x80099398) << 5));
            next = r_u32(0x80099398) + 1u;
            w_u32(0x80099398, (sint32)next < 128 ? next : 0);
        } while ((sint32)processed < (sint32)count);
    }
    head = r_u32(0x80099398);
    tail = r_u32(0x8009939C);
    return head == tail;
}

void sub_800615E4(uint32 owner, uint32 instance, uint32 event)
{
    FUNCTION_MARKER(0x800615E4u, "LEVEL2P.BIN");
    message_send_direct_native(owner, instance, event, 1);
}

void sub_80061700(uint32 owner, uint32 instance)
{
    FUNCTION_MARKER(0x80061700, "LEVEL2P.BIN");
    if (!owner && !instance) printf("Msg_Initialize: pObj and pTrig al NULL - Initialize failed!\n");
    else level2p_sub_800615E4(owner, instance, 0);
}

uint32 level2p_message_owner_matches(uint32 handle, uint32 owner)
{
    uint32 reference, object = 0;
    if (sub_80068A64(handle)) return owner == 0;
    reference = r_u32(handle);
    if (reference) object = r_u32(0x80099460 + (reference & 0xFFFF) * 4);
    return owner == object;
}

void sub_80061740(uint32 owner, uint32 instance)
{
    uint32 data, count = 0, index, offset = 0, node, previous, next, heads, matched;
    FUNCTION_MARKER(0x80061740, "LEVEL2P.BIN");
    data = r_u32(owner + 0x1C);
    if (data && r_u32(r_u32(data + 4) + 0xC)) level2p_sub_800615E4(owner, 0, 0x1A);
    data = r_u32(0x8009938C);
    if (data) count = r_u32(data);
    for (index = 0; index < count; ++index, offset += 4) {
        previous = 0;
        heads = r_u32(0x80099390);
        node = r_u32(heads + offset);
        while (node) {
            matched = 0;
            if (owner) {
                matched = level2p_message_owner_matches(node, owner);
                if (!matched) matched = level2p_message_owner_matches(node + 0xC, owner);
            }
            if (!matched && instance) {
                matched = instance == r_u32(node + 4);
                if (!matched) matched = instance == r_u32(node + 0x10);
            }
            if (matched) {
                if (!previous) {
                    heads = r_u32(0x80099390);
                    next = r_u32(node + 0x20);
                    w_u32(heads + offset, next);
                } else {
                    next = r_u32(node + 0x20);
                    w_u32(previous + 0x20, next);
                }
                next = r_u32(node + 0x20);
                sub_80061A5C(node);
                node = next;
            } else {
                previous = node;
                node = r_u32(node + 0x20);
            }
        }
    }
}

uint32 sub_800618D4(void)
{
    uint32 data, count = 0, table, index, entry;
    FUNCTION_MARKER(0x800618D4, "LEVEL2P.BIN");
    data = r_u32(0x8009938C);
    if (data) count = r_u32(data);
    sub_800619A0();
    table = sub_80036BF0(count << 2);
    w_u32(0x80099390, table);
    if (!table)
    {
        printf("CreateHandlerRegData: Can't malloc memory for g_pHandlerRegTable\n");
        return 0;
    }
    for (index = 0; index < count; ++index) w_u32(table + (index << 2), 0);
    w_u32(0x80099394, 0x800ABCF8);
    entry = 0x800ABCF8;
    for (index = 0; index < 1023; ++index)
    {
        w_u32(entry + 0x20, entry + 0x24);
        entry += 0x24;
    }
    w_u32(0x800B4CF4, 0);
    return 1;
}

void sub_800619A0(void)
{
    uint32 table;
    FUNCTION_MARKER(0x800619A0, "LEVEL2P.BIN");
    table = r_u32(0x80099390);
    if (table)
    {
        sub_80036E44(table);
        w_u32(0x80099390, 0);
    }
}

uint32 sub_800619D8(void)
{
    uint32 entry;
    FUNCTION_MARKER(0x800619D8, "LEVEL2P.BIN");
    entry = r_u32(0x80099394);
    if (!entry)
    {
        printf("AllocateHandlerRegistration: The g_pHandlerRegFreeList is empty\n");
        return 0;
    }
    w_u32(0x80099394, r_u32(entry + 0x20));
    level2p_sub_80068A04(entry, 0);
    w_u32(entry + 4, 0);
    w_u32(entry + 8, 0);
    level2p_sub_80068A04(entry + 0xC, 0);
    w_u32(entry + 0x10, 0);
    w_u32(entry + 0x14, ~0u);
    w_u32(entry + 0x18, 0);
    w_u32(entry + 0x1C, ~0u);
    w_u32(entry + 0x20, 0);
    return entry;
}

void sub_80061A5C(uint32 entry)
{
    uint32 previous;
    FUNCTION_MARKER(0x80061A5C, "LEVEL2P.BIN");
    previous = r_u32(0x80099394);
    w_u32(0x80099394, entry);
    w_u32(entry + 0x20, previous);
}

uint32 sub_80061FE4(uint32 event, uint32 owner, uint32 instance, uint32 payload, uint32 receiver)
{
    uint32 data, registration, filter, match, target, handle, other_owner, other_instance, category;
    sint32 target_category;
    FUNCTION_MARKER(0x80061FE4, "LEVEL2P.BIN");
    data = r_u32(0x8009938C);
    if (data ? (sint32)event >= r_s32(data) : (sint32)event >= 0) {
        printf("SendMesssage: Invalid messageID! (%d)\n", (sint32)event);
        return 0;
    }
    registration = r_u32(r_u32(0x80099390) + (event << 2));
    while (registration) {
        filter = r_u32(registration + 8);
        match = 0;
        switch (filter) {
        case 0: match = 1; break;
        case 1:
        case 4:
            target = instance ? instance : r_u32(owner + 0x1C);
            if (target) {
                target = r_u32(target + 4);
                target_category = r_s16(target + 0x34);
                category = r_u32(registration + 0x14);
                match = category == (uint32)target_category;
            }
            break;
        case 2:
            category = r_u32(registration + 0x14);
            match = sub_8005309C(owner, instance, category) != 0;
            break;
        case 3:
            if (owner) match = level2p_message_owner_matches(registration + 0xC, owner);
            if (!match && instance) match = instance == r_u32(registration + 0x10);
            break;
        case 5:
            handle = r_u32(registration + 0xC);
            other_owner = handle ? r_u32(0x80099460 + ((handle & 0xFFFF) << 2)) : 0;
            category = r_u32(registration + 0x14);
            other_instance = r_u32(registration + 0x10);
            match = sub_8005311C(owner, instance, other_owner, other_instance, category) != 0;
            break;
        default:
            printf("Fatal Error: Unhandled FilterType(%d) for SendMesssage.\n", (sint32)filter);
            return 0;
        }
        if (match && (!receiver || receiver == r_u32(registration + 4))) {
            sub_8005F9A0(0x8003CA54, 0);
            sub_8006222C(registration, owner, instance, payload, event);
        }
        registration = r_u32(registration + 0x20);
    }
    return 1;
}

uint32 sub_8006222C(uint32 registration, uint32 owner, uint32 instance, uint32 sender, uint32 event)
{
    uint32 next, consumer, handle, object = 0, index, message, value;
    FUNCTION_MARKER(0x8006222C, "LEVEL2P.BIN");
    next = r_u32(0x8009939C) + 1;
    consumer = r_u32(0x80099398);
    if (consumer == ((sint32)next < 128 ? next : 0)) {
        printf("QueueMessage: Event queue is full!\n");
        return 0;
    }
    handle = r_u32(registration);
    if (handle) object = r_u32(0x80099460 + ((handle & 0xFFFF) << 2));
    if (object) {
        handle = r_u32(registration);
        object = handle ? r_u32(0x80099460 + ((handle & 0xFFFF) << 2)) : 0;
        if (sub_8005F9B8(object)) return 1;
    }
    if (owner && sub_8005F9B8(owner)) owner = 0;
    if (sender && sub_8005F9B8(sender)) sender = 0;
    index = r_u32(0x8009939C);
    value = r_u32(registration + 0x18);
    message = 0x800B4CF8 + (index << 5);
    w_u32(message, value);
    value = r_u32(registration);
    w_u32(message + 4, value);
    value = r_u32(registration + 4);
    w_u32(message + 0x10, value);
    level2p_sub_80068A04(message + 8, owner);
    index = r_u32(0x8009939C);
    message = 0x800B4CF8 + (index << 5);
    w_u32(message + 0x14, instance);
    level2p_sub_80068A04(message + 0xC, sender);
    index = r_u32(0x8009939C);
    value = r_u32(registration + 0x1C);
    message = 0x800B4CF8 + (index << 5);
    w_u32(message + 0x1C, value);
    next = index + 1;
    w_u32(message + 0x18, event);
    w_u32(0x8009939C, (sint32)next < 128 ? next : 0);
    return 1;
}

uint32 sub_8006460C(uint32 index, uint32 handlers)
{
    FUNCTION_MARKER(0x8006460C, "LEVEL2P.BIN");
    if (index < r_u32(handlers)) return handlers + 4 + (index << 2);
    printf("GetHandlerRec: Can't find record for localMessageIndex! (%d)\n", (sint32)index);
    return 0;
}

uint32 sub_800652C8(uint32 message)
{
    uint32 object = 0, handle, instance = 0, event, heads, registration;
    FUNCTION_MARKER(0x800652C8, "LEVEL2P.BIN");
    if (!sub_80068A64(message + 4)) {
        handle = r_u32(message + 4);
        if (handle) object = r_u32(0x80099460 + ((handle & 0xFFFF) << 2));
    }
    if (!object) {
        instance = r_u32(message + 0x10);
        if (!instance) return 0;
    }
    event = r_u32(message + 0x18);
    heads = r_u32(0x80099390);
    registration = r_u32(heads + (event << 2));
    if (!event) return 1;
    if (object) {
        while (registration) {
            if (level2p_message_owner_matches(registration, object)) return 1;
            registration = r_u32(registration + 0x20);
        }
    } else {
        while (registration) {
            if (instance == r_u32(registration + 4)) return 1;
            registration = r_u32(registration + 0x20);
        }
    }
    return 0;
}

uint32 sub_80068988(uint32 handle, uint32 object_view)
{
    FUNCTION_MARKER(0x80068988, "LEVEL2P.BIN");
    return object_handle_equals_refs_native(handle, xport_guest_ref(object_view), 1);
}

uint32 level2p_sub_80068A04(uint32 destination, uint32 source)
{
    FUNCTION_MARKER(0x80068A04, "LEVEL2P.BIN");
    if (source) w_u32(destination, r_u32(source));
    else level2p_sub_80068A5C(destination);
    return source;
}

uint32 sub_80068A64(uint32 handle)
{
    FUNCTION_MARKER(0x80068A64, "LEVEL2P.BIN");
    return actor_handle_expired(r_u32(handle), 1);
}

uint32 sub_800645E0(uint32 offset, uint32 alignment)
{
    uint32 remainder;
    FUNCTION_MARKER(0x800645E0, "LEVEL2P.BIN");
    remainder = (sint32)alignment < 2 ? 0 : offset & (alignment - 1);
    return remainder ? offset + alignment - remainder : offset;
}

uint32 sub_8001D590(uint32 value)
{
    uint32 sign = 0, exponent = 0x9D;
    FUNCTION_MARKER(0x8001D590, "SLUS_009.74");
    if (!value) return 0;
    if (value == 0x80000000) return 0xCF000000;
    if ((sint32)value < 0)
    {
        sign = 0x80000000;
        value = 0 - value;
    }
    while ((sint32)value <= 0xFFFFFF)
    {
        value <<= 4;
        exponent -= 4;
    }
    while ((sint32)value <= 0x3FFFFFFF)
    {
        value <<= 1;
        --exponent;
    }
    value += 0x40;
    if ((sint32)value < 0)
    {
        ++exponent;
        value >>= 8;
    }
    else value >>= 7;
    return sign | (exponent << 23) | (value & 0xFF7FFFFF);
}

uint32 sub_8001D7B0(uint32 first, uint32 second)
{
    FUNCTION_MARKER(0x8001D7B0, "SLUS_009.74");
    if (first == second) return 0;
    return (first & 0x7FFFFFFF) != 0 || (second & 0x7FFFFFFF) != 0;
}

uint32 sub_8001D880(uint32 first, uint32 second)
{
    uint32 sign, first_exponent, second_exponent, first_fraction, second_fraction;
    FUNCTION_MARKER(0x8001D880, "SLUS_009.74");
    if (first == second || (!(first & 0x7FFFFFFF) && !(second & 0x7FFFFFFF))) return 0;
    sign = first & 0x80000000;
    if (sign != (second & 0x80000000)) return sign ? 0xFFFFFFFF : 0;
    first_exponent = (first >> 23) & 255;
    second_exponent = (second >> 23) & 255;
    if (first_exponent < second_exponent) return sign ? 0 : 0xFFFFFFFF;
    if (first_exponent == second_exponent)
    {
        first_fraction = (first & 0x7FFFFF) | 0x800000;
        second_fraction = (second & 0x7FFFFF) | 0x800000;
        if (first_fraction < second_fraction) return sign ? 0 : 0xFFFFFFFF;
    }
    return (sint32)first < 0 ? 0xFFFFFFFF : 0;
}

uint32 sub_8001D7E0(uint32 first, uint32 second)
{
    uint32 sign, first_exponent, second_exponent, first_fraction, second_fraction;
    FUNCTION_MARKER(0x8001D7E0, "SLUS_009.74");
    if (first == second || (!(first & 0x7FFFFFFF) && !(second & 0x7FFFFFFF))) return 0;
    sign = first & 0x80000000;
    if (sign != (second & 0x80000000)) return sign == 0;
    first_exponent = (first >> 23) & 255;
    second_exponent = (second >> 23) & 255;
    if (first_exponent > second_exponent) return sign == 0;
    if (first_exponent != second_exponent) return (sint32)first < 0;
    first_fraction = (first & 0x7FFFFF) | 0x800000;
    second_fraction = (second & 0x7FFFFF) | 0x800000;
    if (first_fraction > second_fraction) return sign == 0;
    return (sint32)first < 0;
}

uint32 sub_8001D700(uint32 first, uint32 second)
{
    uint32 sign, first_exponent, second_exponent, first_fraction, second_fraction;
    FUNCTION_MARKER(0x8001D700, "SLUS_009.74");
    if (first == second || (!(first & 0x7FFFFFFF) && !(second & 0x7FFFFFFF))) return 0;
    sign = first & 0x80000000;
    if (sign != (second & 0x80000000)) return sign == 0;
    first_exponent = (first >> 23) & 255;
    second_exponent = (second >> 23) & 255;
    if (first_exponent < second_exponent) return sign != 0;
    if (first_exponent != second_exponent) return sign == 0;
    first_fraction = (first & 0x7FFFFF) | 0x800000;
    second_fraction = (second & 0x7FFFFF) | 0x800000;
    if (first_fraction > second_fraction) return sign == 0;
    return sign != 0;
}

uint32 sub_8001D660(uint32 first, uint32 second)
{
    uint32 sign, first_exponent, second_exponent, first_fraction, second_fraction;
    FUNCTION_MARKER(0x8001D660, "SLUS_009.74");
    if (first == second || (!(first & 0x7FFFFFFF) && !(second & 0x7FFFFFFF))) return 0;
    sign = first & 0x80000000;
    if (sign == (second & 0x80000000))
    {
        first_exponent = (first >> 23) & 255;
        second_exponent = (second >> 23) & 255;
        if (first_exponent < second_exponent) return (sint32)first < 0 ? 0 : 0xFFFFFFFF;
        if (first_exponent == second_exponent)
        {
            first_fraction = (first & 0x7FFFFF) | 0x800000;
            second_fraction = (second & 0x7FFFFF) | 0x800000;
            if (first_fraction < second_fraction) return (sint32)first < 0 ? 0 : 0xFFFFFFFF;
        }
    }
    return sign ? 0xFFFFFFFF : 0;
}

void sub_80062424(uint32 message)
{
    FUNCTION_MARKER(0x80062424u, "LEVEL2P.BIN");
    message_interpret_refs_native(xport_guest_ref(message), 1);
}
