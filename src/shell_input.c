#include <string.h>

#include "shell_input.h"
#include "batch.h"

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
    sub_80025A6C();
    PadInitDirect(pads[0].packet, pads[1].packet);
    if (!xport_input_init())
        draft_fail_fast("Native PAD initialization failed", 0x8007BDF8u);
    if (!PadStartComPSX())
        draft_fail_fast("Native PAD start failed", 0x8001B4A8u);
}

uint32 shell_pad_connected(uint32 player)
{
    return pads[player].packet[0] == 0u;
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
    return &pads[player].axes[stick * 2u];
}

void shell_update_pad_mode(uint32 player)
{
    SHELL_PAD *pad = &pads[player];
    sint32 port = (sint32)(player << 4u);
    uint32 type, state;
    FUNCTION_MARKER(0x8005F3A4u, "SHELL.BIN");
    uint32 reconnect = (pad->disconnected && pad->mode != 3u) || pad->init;
    pad->init = 0;
    pad->disconnected = pad->mode == 3u;
    pad->mode = 0;
    type = pad->packet[1] >> 4u;
    if (reconnect || pad->retry)
    {
        state = (uint32)PadGetState(port);
        if (state == 2u || state == 6u)
        {
            pad->retry = 0;
            PadSetMainMode(port, 1, 0);
        }
        else
            pad->retry = 1;
    }
    if (type == 7u)
    {
        state = (uint32)PadInfoMode(port, 2, 0);
        pad->mode = state ? 2u : 1u;
    }
}

uint32 shell_consume_button(uint32 button)
{
    static const uint8 aliases[8] = {2, 3, 14, 15, 7, 6, 12, 13};
    uint32 alias;
    FUNCTION_MARKER(0x8005F258, "SHELL.BIN");
    BUTTON_EVENT *first = &pads[0].events[button];
    BUTTON_EVENT *second = &pads[1].events[button];
    if (second->latched && button - 18u >= 8u && !second->consumed)
    {
        second->consumed = 1;
        if (button < 18u)
        {
            first->consumed = 1;
            return 1;
        }
        alias = aliases[button - 26u];
    }
    else
    {
        if (!first->latched || button - 26u < 8u || first->consumed)
            return 0;
        first->consumed = 1;
        if (button < 18u)
        {
            second->consumed = 1;
            return 1;
        }
        alias = aliases[button - 18u];
    }
    pads[0].events[alias].consumed = 1;
    pads[1].events[alias].consumed = 1;
    return 1;
}

void shell_input_reset(void)
{
    sequence = 1u;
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

static void input_changed(BUTTON_EVENT *event, uint32 old_value, uint32 value)
{
    uint32 counter, latch;
    if (old_value == value)
        return;
    counter = sequence;
    latch = event->latched;
    latch = latch == 0;
    sequence = counter + 1u;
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
        pads[player].buttons = ~((upper << 8) | lower);
        shell_update_pad_mode(player);
        pads[player].axes[0] = packet[6];
        pads[player].axes[1] = packet[7];
        pads[player].axes[2] = packet[4];
        pads[player].axes[3] = packet[5];
    }
    else
    {
        pads[player].buttons = 0u;
        pads[player].mode = 3;
    }
}

static void input_bit(BUTTON_EVENT *event, uint32 player, uint32 shift)
{
    uint32 raw = pads[player].buttons;
    uint32 old_value = event->cur;
    uint32 value = (raw >> shift) & 1;
    event->prev = (uint8)old_value;
    event->cur = (uint8)value;
    input_changed(event, old_value, value);
}

static uint32 input_axis_value(uint32 raw, uint32 player, uint32 axis, uint32 high)
{
    if (raw == 0 || pads[player].mode - 1 >= 2)
        return 0;
    if (high != 0)
        return pads[player].axes[axis] >= 247;
    return pads[player].axes[axis] < 9;
}

static void input_axis_event(BUTTON_EVENT *event, uint32 player, uint32 axis, uint32 high, uint32 shared)
{
    uint32 old_value = event->cur;
    uint32 raw = pads[player].buttons;
    uint32 value, previous;
    event->prev = (uint8)old_value;
    value = input_axis_value(raw, player, axis, high);
    if (shared != 0 && value == 0)
    {
        raw = pads[player + 1].buttons;
        value = input_axis_value(raw, player + 1, axis, high);
    }
    previous = event->prev;
    event->cur = (uint8)value;
    input_changed(event, previous, value);
}

static void input_shared_bit(BUTTON_EVENT *event, uint32 mask)
{
    uint32 old_value = event->cur;
    uint32 raw, value, current, previous;
    event->prev = (uint8)old_value;
    if (mask == 1)
        raw = (uint8)pads[0].buttons;
    else
        raw = pads[0].buttons;
    value = (raw & mask) != 0;
    if (value == 0)
    {
        if (mask == 1)
            raw = (uint8)pads[1].buttons;
        else
            raw = pads[1].buttons;
        value = (raw & mask) != 0;
    }
    event->cur = (uint8)value;
    current = event->cur;
    previous = event->prev;
    input_changed(event, previous, current);
}

void shell_poll_input(void)
{
    static const uint32 masks[14] = {0x1000, 0x4000, 0x8000, 0x2000, 4, 1, 0x10, 0x40, 0x80, 0x20, 8, 2, 0x800, 0x100};
    uint32 player, index;
    FUNCTION_MARKER(0x8005D590, "SHELL.BIN");
    input_packet(0);
    input_packet(1);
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
    for (index = 0; index < 14; ++index)
    {
        input_shared_bit(&pads[0].events[index], masks[index]);
        input_shared_bit(&pads[1].events[index], masks[index]);
    }
    for (index = 0; index < 4; ++index)
    {
        input_axis_event(&pads[0].events[14 + index], 0, index >> 1, index & 1, 1);
        input_axis_event(&pads[1].events[14 + index], 0, index >> 1, index & 1, 1);
    }
}
