#include "shell_input.h"

#include <string.h>

#include "controls.h"
#include "psx_gpu.h"
#include "shell_session.h"
#include "shell_callbacks.h"
#include "shell_title.h"
#include "diagnostics.h"

PAD_CALIBRATION pad_calibration[2];

SHELL_CALIBRATION shell_calibration;

static uint32 sequence;

typedef struct
{
    uint8 cur, prev, latched, consumed;
} BUTTON_EVENT;

typedef struct
{
    uint8 packet[0x22];
    uint32 buttons, mode;
    uint8 axes[4];
    uint8 init, disconnected, retry;
    BUTTON_EVENT events[34];
} SHELL_PAD;

static SHELL_PAD pads[2];

void shell_clear_events(void)
{
    for (uint32 i = 0; i < 2; ++i)
    {
        memset(pads[i].events, 0, sizeof(pads[i].events));
    }
}

void shell_start_pads(void)
{
    reset_pad_bindings();
    PadInitDirect(pads[0].packet, pads[1].packet);
    if (!xport_input_init())
        runtime_error("Native PAD initialization failed", 0x8007BDF8);
    if (!PadStartComPSX())
        runtime_error("Native PAD start failed", 0x8001B4A8);
}

uint32 shell_pad_connected(uint32 player)
{
    return pads[player].packet[0] == 0;
}

void shell_init_pads(void)
{
    shell_calibration = (SHELL_CALIBRATION){0};
    for (uint32 i = 0; i < 2; ++i)
    {
        pads[i] = (SHELL_PAD){0};
        pads[i].init = 1;
        memset(pads[i].axes, 128, sizeof(pads[i].axes));
    }
}

uint32 shell_pad_mode(uint32 player)
{
    return pads[player].mode;
}

const uint8 *shell_stick_axes(uint32 player, uint32 stick)
{
    return &pads[player].axes[stick * 2];
}

void shell_update_pad_mode(uint32 player)
{
    SHELL_PAD *pad = &pads[player];
    sint32 port = player << 4;
    uint32 type, pad_status;
    FUNCTION_MARKER(0x8005F3A4, "SHELL.BIN");
    uint32 reconnect = pad->disconnected && pad->mode != 3 || pad->init;
    pad->init = 0;
    pad->disconnected = pad->mode == 3;
    pad->mode = 0;
    type = pad->packet[1] >> 4;
    if (reconnect || pad->retry)
    {
        pad_status = PadGetState(port);
        if (pad_status == 2 || pad_status == 6)
        {
            pad->retry = 0;
            PadSetMainMode(port, 1, 0);
        }
        else
            pad->retry = 1;
    }
    if (type == 7)
    {
        uint32 analog_mode = PadInfoMode(port, 2, 0);
        pad->mode = analog_mode ? 2 : 1;
    }
}

uint32 shell_consume_button(uint32 button)
{
    static const uint8 aliases[8] = {2, 3, 14, 15, 7, 6, 12, 13};
    uint32 alias;
    FUNCTION_MARKER(0x8005F258, "SHELL.BIN");
    BUTTON_EVENT *primary_event = &pads[0].events[button];
    BUTTON_EVENT *secondary_event = &pads[1].events[button];
    if (secondary_event->latched && button - 18 >= 8 && !secondary_event->consumed)
    {
        secondary_event->consumed = 1;
        if (button < 18)
        {
            primary_event->consumed = 1;
            return 1;
        }
        alias = aliases[button - 26];
    }
    else
    {
        if (!primary_event->latched || button - 26 < 8 || primary_event->consumed)
            return 0;
        primary_event->consumed = 1;
        if (button < 18)
        {
            secondary_event->consumed = 1;
            return 1;
        }
        alias = aliases[button - 18];
    }
    pads[0].events[alias].consumed = 1;
    pads[1].events[alias].consumed = 1;
    return 1;
}

void shell_input_reset(void)
{
    sequence = 1;
    memset(pad_calibration, 0, sizeof(pad_calibration));
}

uint32 shell_input_sequence(void)
{
    return sequence;
}

uint32 shell_advance_sequence(void)
{
    return ++sequence;
}

static void input_changed(BUTTON_EVENT *event, uint32 was_pressed, uint32 pressed)
{
    uint32 latch;
    if (was_pressed == pressed)
        return;
    latch = event->latched;
    latch = latch == 0;
    sequence += 1;
    event->latched = (uint8)latch;
    if (latch == 0)
        event->consumed = 0;
}

static void input_packet(uint32 player)
{
    const uint8 *packet = pads[player].packet;
    uint32 upper, lower;
    if (packet[0] == 0)
    {
        upper = packet[2];
        lower = packet[3];
        pads[player].buttons = ~(upper << 8 | lower);
        shell_update_pad_mode(player);
        pads[player].axes[0] = packet[6];
        pads[player].axes[1] = packet[7];
        pads[player].axes[2] = packet[4];
        pads[player].axes[3] = packet[5];
    }
    else
    {
        pads[player].buttons = 0;
        pads[player].mode = 3;
    }
}

static void input_bit(BUTTON_EVENT *event, uint32 player, uint32 shift)
{
    uint32 was_pressed = event->cur;
    uint32 pressed = pads[player].buttons >> shift & 1;
    event->prev = (uint8)was_pressed;
    event->cur = (uint8)pressed;
    input_changed(event, was_pressed, pressed);
}

static uint32 input_axis_pressed(uint32 raw, uint32 player, uint32 axis, uint32 high)
{
    if (raw == 0 || pads[player].mode - 1 >= 2)
        return 0;
    if (high != 0)
        return pads[player].axes[axis] >= 247;
    return pads[player].axes[axis] < 9;
}

static void input_axis_event(BUTTON_EVENT *event, uint32 player, uint32 axis, uint32 high, uint32 shared)
{
    uint32 raw = pads[player].buttons;
    uint32 pressed, prev;
    event->prev = event->cur;
    pressed = input_axis_pressed(raw, player, axis, high);
    if (shared != 0 && pressed == 0)
    {
        pressed = input_axis_pressed(pads[player + 1].buttons, player + 1, axis, high);
    }
    prev = event->prev;
    event->cur = (uint8)pressed;
    input_changed(event, prev, pressed);
}

static void input_shared_bit(BUTTON_EVENT *event, uint32 mask)
{
    uint32 raw, pressed;
    event->prev = event->cur;
    if (mask == 1)
        raw = (uint8)pads[0].buttons;
    else
        raw = pads[0].buttons;
    pressed = (raw & mask) != 0;
    if (pressed == 0)
    {
        if (mask == 1)
            raw = (uint8)pads[1].buttons;
        else
            raw = pads[1].buttons;
        pressed = (raw & mask) != 0;
    }
    event->cur = (uint8)pressed;
    input_changed(event, event->prev, event->cur);
}

#if defined(AP_WIN) || defined(AP_WEB)
static uint32 pointer_region(const SHELL_IMAGE *image, sint32 x, sint32 y, uint32 *u, uint32 *v)
{
    if (!image || image->disabled || !image->tex || !image->tex->first)
        return 0;
    const SHELL_TEXTURE *tex = image->tex->first;
    uint32 w = image->use_size ? image->width : image->rotated ? tex->height : tex->width;
    uint32 h = image->use_size ? image->height : image->rotated ? tex->width : tex->height;
    uint32 dx = x - (sint16)image->x, dy = y - (sint16)image->y;
    if (dx >= w || dy >= h || tex->depth > 2)
        return 0;
    *u = image->rotated ? dy * tex->width / h : dx * tex->width / w;
    *v = image->rotated ? tex->height - 1 - dx * tex->height / w : dy * tex->height / h;
    return 1;
}

static uint32 pointer_hit(const SHELL_IMAGE *image, sint32 x, sint32 y)
{
    uint32 u, v;
    if (!pointer_region(image, x, y, &u, &v) || image->hidden)
        return 0;
    const SHELL_TEXTURE *tex = image->tex->first;
    uint32 bits = 4u << tex->depth;
    uint32 word = VRAM[((tex->y + v) & 511) * 1024 + ((tex->x + u * bits / 16) & 1023)];
    if (bits < 16)
    {
        uint32 index = (word >> (u * bits % 16)) & ((1u << bits) - 1);
        word = VRAM[((tex->clut << 4) + index) & (1024 * 512 - 1)];
    }
    return word != 0;
}

static void shell_pointer(void)
{
    static sint32 last_x = -1, last_y = -1;
    static uint32 down;
    SCREEN_STATE *scr = shell_scrs.active;
    XportDesktopInput input;
    xport_pointer_mode(0);
    if (!xport_desktop_input(&input))
    {
        down = 0;
        return;
    }
    uint32 buttons = (input.keys[1] ? 0x40u : 0) | (input.keys[2] ? 0x10u : 0);
    uint32 click = buttons & ~down;
    down = buttons;
    if (scr && scr->movie.present)
    {
        pads[0].buttons |= click & 0x40;
        return;
    }
    if (!scr || scr->enter || !scr_transition.input_enabled || !input.width || !input.height)
        return;
    uint32 title = shell_name_equal(scr->name, "m_title");
    if (title && title_menu.waiting_for_voice)
        return;
    /* let the normal pad decoder publish both shared and player one events */
    pads[0].buttons |= click;
    sint32 x, y;
    if (!scr->sel || !modern_pointer(&input, &x, &y) || (x == last_x && y == last_y && !(click & 0x40)))
        return;
    last_x = x;
    last_y = y;
    uint32 war = shell_name_equal(scr->name, "m_war");
    if (war && war_menu.confirming)
    {
        /* both red frames define hit areas even when only one is drawn */
        for (uint32 choice = 4; choice <= 5; ++choice)
        {
            uint32 u, v;
            if (!pointer_region(shell_find_image(scr->layers[0], choice), x, y, &u, &v))
                continue;
            if (war_menu.choice != choice)
                war_event(scr, 12);
            break;
        }
        return;
    }
    /* prefer the smaller hotspot where the desk overlaps the map */
    SHELL_GROUP *hit = NULL;
    uint32 area = 0;
    for (SHELL_GROUP *grp = scr->first_grp; grp; grp = grp->next)
    {
        if (grp->hidden || grp->disabled || grp->draw_mode != 8 || !pointer_hit(grp->image, x, y))
            continue;
        const SHELL_IMAGE *image = grp->image;
        uint32 size = image->use_size ? (uint32)image->width * image->height : image->tex->first->width * image->tex->first->height;
        if (!hit || size < area)
        {
            hit = grp;
            area = size;
        }
    }
    if (!hit)
        return;
    scr->sel = hit;
    if (scr->selection)
        *scr->selection = hit->idx;
}
#endif

void shell_poll_input(void)
{
    static const uint32 masks[14] = {0x1000, 0x4000, 0x8000, 0x2000, 4, 1, 0x10, 0x40, 0x80, 0x20, 8, 2, 0x800, 0x100};
    uint32 player, idx;
    FUNCTION_MARKER(0x8005D590, "SHELL.BIN");
    input_packet(0);
    input_packet(1);
#if defined(AP_WIN) || defined(AP_WEB)
    shell_pointer();
#endif
    for (player = 0; player < 2; ++player)
    {
        BUTTON_EVENT *event = &pads[player].events[18 + player * 8];
        input_bit(event, player, 15);
        input_bit(event + 1, player, 13);
        input_axis_event(event + 2, player, 0, 0, 0);
        input_axis_event(event + 3, player, 0, 1, 0);
        input_bit(event + 4, player, 6);
        input_bit(event + 5, player, 4);
        input_bit(event + 6, player, 11);
        input_bit(event + 7, player, 8);
    }
    for (idx = 0; idx < 14; ++idx)
    {
        input_shared_bit(&pads[0].events[idx], masks[idx]);
        input_shared_bit(&pads[1].events[idx], masks[idx]);
    }
    for (idx = 0; idx < 4; ++idx)
    {
        input_axis_event(&pads[0].events[14 + idx], 0, idx >> 1, idx & 1, 1);
        input_axis_event(&pads[1].events[14 + idx], 0, idx >> 1, idx & 1, 1);
    }
}

void start_module_pads(void)
{
    static uint8 packets[2][36];
    PadInitDirect(packets[0], packets[1]);
    if (!xport_input_init())
        runtime_error("Main PAD initialization failed", 0x80037060);
    PadStartCom();
}
