#include "level2p_controls.h"
#include "lan.h"

#include <stdio.h>

#include "actors.h"
#include "audio.h"
#include "callbacks.h"
#include "controls.h"
#include "diagnostics.h"
#include "game_main.h"
#include "hud.h"
#include "level2p_hud.h"
#include "level2p_movement.h"
#include "level2p_music.h"
#include "level2p_pickups.h"
#include "render.h"
#include "shell_progress.h"

static uint32 multiplayer_pause_axis1_changed(uint32 player);
static uint32 multiplayer_pause_axis3_changed(uint32 player);
static uint32 multiplayer_evaluate_axis(uint32 player, const struct LEVEL_ANALOG_AXIS *binding, uint32 src, uint32 gated);
static uint32 multiplayer_apply_control_layout(uint32 player, uint32 layout, uint32 inverted);

static const char pause_insert_second[] = "INSERT CONTROLLER 2 AND PRESS ,START,";

void multiplayer_stop_controllers(void)
{
    FUNCTION_MARKER(0x8004EB7C, "LEVEL2P.BIN");
    log_message("Stopping pad handling...\n");
    PadStopCom();
}

void multiplayer_init_controllers(void)
{
    uint32 idx;
    FUNCTION_MARKER(0x8004EB18, "LEVEL2P.BIN");
    PadInitDirect(level_input.ports[0].packet, level_input.ports[1].packet);
    PadStartCom();
    level_input.ports[0].prev_buttons = 0;
    level_input.ports[1].prev_buttons = 0;
    for (idx = 0; idx < 10; ++idx)
    {
        level_input.ports[0].history[idx] = 0;
        level_input.ports[1].history[idx] = 0;
    }
}

void multiplayer_poll_controllers(void)
{
    uint32 idx, kind, vibration_mode, pad_state;
    uint32 timer;
    sint32 port;
    FUNCTION_MARKER(0x8004E66C, "LEVEL2P.BIN");
    for (idx = 0; idx < online_capacity(); ++idx)
    {
        LEVEL_PAD *pad = &level_input.ports[idx];
        uint8 *packet = pad->packet;
        uint8 alignment[6] = {0, 1, 255, 255, 255, 255};
        port = idx * 16;
        kind = (uint32)packet[0] ? 0 : packet[1] >> 4;
        pad->prev_buttons = pad->buttons;
        for (uint32 axis = 0; axis < 4; ++axis)
        {
            pad->prev_axes[axis] = pad->axes[axis];
        }
#if USE_NET
        if (lan_active())
        {
            const XportDesktopInput *input = lan_input(idx);
            pad->kind = 7;
            pad->analog = 1;
            pad->buttons = pad->sampled_buttons = input->buttons[1] | 0xFFFF0000u;
            for (uint32 axis = 0; axis < 4; ++axis)
            {
                pad->axes[axis] = input->axes[0][axis];
            }
            continue;
        }
#endif
        pad->kind = (uint8)kind;
        pad->analog = (uint8)0;
        if (!pad->mode_requested)
        {
            pad->mode_requested = 1;
            log_pad_mode(PadSetMainMode(port, 1, 0), idx + 1);
        }
        if (kind == 2 || kind == 7)
        {
            for (uint32 axis = 0; axis < 4; ++axis)
            {
                pad->axes[axis] = packet[4 + axis];
            }
            pad->analog = (uint8)1;
            vibration_mode = PadInfoMode(port, 2, 0);
            pad->vibration_enabled = vibration_mode;
            vibration_mode = game_settings.controls[idx && vibration_mode].vibration;
            pad->vibration_enabled = vibration_mode;
            pad_state = PadGetState(port);
            if (pad_state == 1)
            {
                for (uint32 axis = 0; axis < 4; ++axis)
                {
                    pad->axes[axis] = 0x80;
                }
                pad->align_pending = 1;
            }
            if (pad->align_pending)
            {
                PadSetAct(port, pad->motors, 2);
                if (pad_state == 2)
                {
                    pad->align_pending = 0;
                    pad->vibration_enabled = 0;
                }
                else if (pad_state == 6 && game_settings.controls[idx != 0].vibration)
                {
                    if (PadSetActAlign(port, alignment))
                    {
                        pad->align_pending = 0;
                        pad->vibration_enabled = 1;
                    }
                }
            }
        }
        if (kind == 2 || kind == 4 || kind == 7)
        {
            if (level_pause.disconnected[idx])
            {
                level_pause.disconnected[idx] = 0;
                log_pad_mode(PadSetMainMode(port, 1, 0), idx + 1);
            }
            pad->sampled_buttons = ~((uint32)packet[2] << 8 | packet[3]);
            pad->buttons = pad->sampled_buttons;
        }
        else if (!kind)
        {
            level_pause.disconnected[idx] = 1;
            pad->sampled_buttons = 0;
            pad->buttons = 0;
        }
        timer = pad->remaining_ticks;
        if (!timer)
        {
            pad->motors[0] = 0;
            pad->motors[1] = 0;
        }
        else
        {
            --timer;
            pad->remaining_ticks = timer;
            if (timer & pad->decay_mask)
            {
                pad->motors[1] = (uint8)((uint32)pad->motors[1] >> 1);
            }
        }
    }
}

static void multiplayer_record_buttons(uint32 player, uint32 buttons)
{
    FUNCTION_MARKER(0x8004E4D4, "LEVEL2P.BIN");
    uint32 *history = level_input.ports[player].history;
    for (uint32 cursor = 9; cursor > 0; --cursor)
    {
        history[cursor] = history[cursor - 1];
    }
    history[0] = buttons;
}

void multiplayer_sample_controllers(void)
{
    FUNCTION_MARKER(0x8004EBA8, "LEVEL2P.BIN");
    multiplayer_poll_controllers();
    multiplayer_record_buttons(0, level_input.ports[0].buttons);
    multiplayer_record_buttons(1, level_input.ports[1].buttons);
}

void multiplayer_set_vibration(uint32 player, uint32 small_motor, uint32 strength, uint32 ticks, uint32 shift)
{
    FUNCTION_MARKER(0x8004E5D4, "LEVEL2P.BIN");
    switch ((uint32)level_input.vibration_strength)
    {
        case 1:
            strength = (sint32)strength >> 1;
            break;
        case 2:
            strength -= (uint32)((sint32)strength >> 2);
            break;
        case 3:
            break;
        default:
            return;
    }
    level_input.ports[player].motors[0] = (uint8)small_motor;
    level_input.ports[player].motors[1] = (uint8)strength;
    level_input.ports[player].remaining_ticks = ticks;
    /* unsigned shift retains the original bit31 result */
    level_input.ports[player].decay_mask = (1u << (shift & 31)) - 1;
}

static uint32 multiplayer_match_buttons(uint32 input, uint32 mask, uint32 inverse)
{
    FUNCTION_MARKER(0x8004E368, "LEVEL2P.BIN");
    return inverse ? (input & mask) == 0 : (input & mask) == mask;
}

uint32 multiplayer_check_button_history(uint32 count, uint32 port, uint32 mask, uint32 edge, uint32 inverse)
{
    uint32 idx;
    FUNCTION_MARKER(0x8004E38C, "LEVEL2P.BIN");
    count &= 0xFFFF;
    for (idx = 0; idx < count; ++idx)
    {
        if (multiplayer_match_buttons(level_input.ports[port].history[idx], mask, inverse))
        {
            if (!edge || !multiplayer_match_buttons(level_input.ports[port].history[idx + 1], mask, inverse))
                return 1;
        }
    }
    return 0;
}

uint32 multiplayer_check_buttons(uint32 player, uint32 mask, uint32 edge, uint32 inverted)
{
    uint32 held;
    FUNCTION_MARKER(0x8004E288, "LEVEL2P.BIN");
    held = level_input.ports[player].buttons & mask;
    if (inverted)
    {
        if (!edge)
            return held == 0;
        if (held)
            return 0;
        return (level_input.ports[player].prev_buttons & mask) != 0;
    }
    if (!edge)
        return held == mask;
    if (held != mask)
        return 0;
    return (level_input.ports[player].prev_buttons & mask ^ mask) != 0;
}

static uint32 pause_input(uint32 mask)
{
    return multiplayer_check_button_history(1, level_pause.port, mask, 1, 0);
}

static uint32 pause_navigation(void)
{
    uint32 port;
    if (pause_input(0x8000) || pause_input(0x2000))
        return 1;
    port = level_pause.port;
    if (!level_input.ports[port].analog)
        return 0;
    if (multiplayer_pause_axis1_changed(port))
        return 1;
    return multiplayer_pause_axis3_changed(level_pause.port) != 0;
}

static void pause_capture(uint32 saved)
{
    uint32 channel;
    if (!saved)
    {
        for (channel = 0; channel < 24; ++channel)
        {
            sound_capture_paused_voice(channel);
        }
        level_audio.voices_saved = 1;
    }
    if (!level_audio.paused_clock)
        level_audio.paused_clock = 1;
}

static void pause_panels(void)
{
    uint32 panel;
    panel = multiplayer_create_panel(0, 0, 0x200, 0x78, 1, 0x6D, 0x77, 0x52, 2, 0, 1);
    level_panels.pause_panel[0] = panel;
    panel = multiplayer_create_panel(0, 0, 0x200, 0x78, 1, 0x6D, 0x77, 0x52, 2, 0, 2);
    level_panels.pause_panel[1] = panel;
}

static void pause_draw_menu(uint32 saved)
{
    uint32 r, g;
    pause_capture(saved);
    pause_panels();
    multiplayer_add_text("PAUSED", 0xDC, 0x1C, 0x80, 0x80, 0, 0, 0xFFFFFFFF, 1, 1, 0);
    multiplayer_add_text(pause_controls, 0x30, 0x44, 0x5E, 0x5E, 0x5E, 0, 0xFFFFFFFF, 1, 2, 0);
    if (level_pause.disconnected[0])
    {
        multiplayer_add_text(pause_insert_first, 0x1C, 0x3A, 100, 100, 100, 0, 0xFFFFFFFF, 1, 1, 0);
        level_pause.prompt_shown[0] = 1;
    }
    if (level_pause.disconnected[1])
    {
        multiplayer_add_text(pause_insert_second, 0x1C, 0x26, 100, 100, 100, 0, 0xFFFFFFFF, 1, 2, 0);
        level_pause.prompt_shown[1] = 1;
    }
    if (level_pause.resume_sel)
    {
        multiplayer_add_text("CONTINUE", 100, 0x58, 0x80, 0x40, 0x40, 0, 0xFFFFFFFF, 1, 2, 0);
        r = 0x3F;
        g = 0x3F;
    }
    else
    {
        multiplayer_add_text("CONTINUE", 100, 0x58, 0x3F, 0x3F, 0x3F, 0, 0xFFFFFFFF, 1, 2, 0);
        r = 0x80;
        g = 0x40;
    }
    multiplayer_add_text("QUIT", 0x184, 0x58, r, g, g, 0, 0xFFFFFFFF, 1, 2, 0);
}

static void pause_confirmation(void)
{
    uint32 r, g;
    pause_panels();
    multiplayer_add_text("QUIT", 0xE8, 0x44, 0x80, 0x60, 0x14, 0, 0xFFFFFFFF, 1, 1, 0);
    multiplayer_add_text("ARE YOU SURE?", 0xB2, 0x66, 0x80, 0x60, 0x14, 0, 0xFFFFFFFF, 1, 1, 0);
    multiplayer_add_text(pause_controls, 0x30, 0x44, 0x5E, 0x5E, 0x5E, 0, 0xFFFFFFFF, 1, 2, 0);
    if (level_pause.cancel_sel)
    {
        multiplayer_add_text("YES", 0x136, 0x10, 0x3F, 0x3F, 0x3F, 0, 0xFFFFFFFF, 1, 2, 0);
        r = 0x80;
        g = 0x40;
    }
    else
    {
        multiplayer_add_text("YES", 0x136, 0x10, 0x80, 0x40, 0x40, 0, 0xFFFFFFFF, 1, 2, 0);
        r = 0x3F;
        g = 0x3F;
    }
    multiplayer_add_text("NO", 0xB2, 0x10, r, g, g, 0, 0xFFFFFFFF, 1, 2, 0);
}

uint32 multiplayer_update_pause(void)
{
    uint32 voices_saved, accept, accept_sound_played, delay, disconnected = 0, pressed = 0, panel, choice, pad_disconnected, prompt_shown, channel;
    FUNCTION_MARKER(0x8005DB48, "LEVEL2P.BIN");
    /* original controller and panel indices are unchecked */
    if (!multiplayer_find_fade())
    {
        if (level_pause.active)
            goto paused;
        if (level_pause.disconnected[1])
        {
            disconnected = 1;
            level_pause.port = 1;
        }
        if (multiplayer_check_button_history(1, 1, 0x800, 1, 0))
        {
            pressed = 1;
            level_pause.port = 1;
        }
        if (level_pause.disconnected[0])
        {
            disconnected = 1;
            level_pause.port = 0;
        }
        if (multiplayer_check_button_history(1, 0, 0x800, 1, 0))
        {
            pressed = 1;
            level_pause.port = 0;
        }
        if (disconnected || pressed)
        {
            level_pause.input_ready = pressed ? 0 : 1;
            level_pause.delay = pressed ? 0 : 10;
            level_pause.active = 1;
            level_pause.resume_sel = 1;
            voices_saved = level_audio.voices_saved;
            level_pause.cancel_sel = 1;
            pause_draw_menu(voices_saved);
        }
    }
    if (!level_pause.active)
        return 0;
paused:;
    if (level_pause.confirming)
    {
        if (!level_pause.confirmation_drawn)
        {
            panel = level_panels.pause_panel[1];
            level_pause.confirmation_drawn = 1;
            multiplayer_remove_panel(panel);
            multiplayer_remove_panel(level_panels.pause_panel[0]);
            multiplayer_remove_text_id(1);
            pause_confirmation();
            return 0;
        }
        accept = pause_input(0x40);
        if (!accept)
            accept = level_pause.accept_pending;
        if (accept)
        {
            accept_sound_played = level_pause.accept_sound_played;
            level_pause.accept_pending = 1;
            if (!accept_sound_played)
            {
                multiplayer_play_voice(0, 0x13, actors.players[0], 0x20000, 0, 0x8000, 0, 0, 0, 0, 0);
                level_pause.accept_sound_played = 1;
            }
            if (level_input.ports[level_pause.port].buttons & 0x40)
                return 0;
            choice = level_pause.cancel_sel;
            level_pause.accept_sound_played = 0;
            if (!choice)
            {
                panel = level_panels.pause_panel[1];
                level_pause.confirmation_drawn = 0;
                multiplayer_remove_panel(panel);
                multiplayer_remove_panel(level_panels.pause_panel[0]);
                multiplayer_remove_text_id(1);
                multiplayer_clear_hud_packets();
                level_disp.scene_flags |= 0x60;
                return 1;
            }
            level_pause.accept_pending = 0;
            goto resume;
        }
        if (modern_pause_move || pause_navigation())
        {
            multiplayer_play_voice(0, 0x21, actors.players[0], 0x10000, 0, 0x10000, 0, 0, 0, 0, 0);
            panel = level_panels.pause_panel[0];
            level_pause.cancel_sel ^= 1;
            multiplayer_remove_panel(panel);
            multiplayer_remove_panel(level_panels.pause_panel[1]);
            multiplayer_remove_text_id(1);
            pause_confirmation();
            return 0;
        }
        if (!level_pause.input_ready)
        {
            delay = level_pause.delay;
            level_pause.delay = delay + 1;
            if ((sint32)delay >= 10)
                level_pause.input_ready = 1;
            return 0;
        }
        if (pause_input(0x800))
            goto resume;
        return 0;
    }
    if (modern_pause_move || pause_navigation())
    {
        multiplayer_play_voice(0, 0x21, actors.players[0], 0x10000, 0, 0x10000, 0, 0, 0, 0, 0);
        panel = level_panels.pause_panel[1];
        level_pause.resume_sel ^= 1;
        multiplayer_remove_panel(panel);
        multiplayer_remove_panel(level_panels.pause_panel[0]);
        multiplayer_remove_text_id(1);
        pause_draw_menu(level_audio.voices_saved);
    }
    else
    {
        accept = pause_input(0x40);
        if (!accept)
            accept = level_pause.accept_pending;
        if (accept)
        {
            accept_sound_played = level_pause.accept_sound_played;
            level_pause.accept_pending = 1;
            if (!accept_sound_played)
            {
                multiplayer_play_voice(0, 0x13, actors.players[0], 0x20000, 0, 0x8000, 0, 0, 0, 0, 0);
                level_pause.accept_sound_played = 1;
            }
            if (!(level_input.ports[level_pause.port].buttons & 0x40))
            {
                choice = level_pause.resume_sel;
                level_pause.accept_sound_played = 0;
                level_pause.accept_pending = 0;
                if (choice)
                    goto resume;
                level_pause.confirming = 1;
                level_pause.axis1 = 0;
                level_pause.axis3 = 0;
            }
        }
        else
        {
            if (!level_pause.input_ready)
            {
                delay = level_pause.delay;
                level_pause.delay = delay + 1;
                if ((sint32)delay >= 10)
                    level_pause.input_ready = 1;
            }
            else
            {
                if (pause_input(0x800))
                    goto resume;
            }
        }
    }
    pad_disconnected = level_pause.disconnected[0];
    prompt_shown = level_pause.prompt_shown[0];
    if (pad_disconnected == prompt_shown)
    {
        pad_disconnected = level_pause.disconnected[1];
        prompt_shown = level_pause.prompt_shown[1];
    }
    if (pad_disconnected != prompt_shown)
    {
        multiplayer_remove_panel(level_panels.pause_panel[1]);
        multiplayer_remove_panel(level_panels.pause_panel[0]);
        multiplayer_remove_text_id(1);
        pause_draw_menu(level_audio.voices_saved);
    }
    if (!level_pause.disconnected[0])
        level_pause.prompt_shown[0] = 0;
    if (!level_pause.disconnected[1])
        level_pause.prompt_shown[1] = 0;
    return 0;
resume:;
    multiplayer_remove_panel(level_panels.pause_panel[1]);
    panel = level_panels.pause_panel[0];
    level_pause.confirmation_drawn = 0;
    multiplayer_remove_panel(panel);
    multiplayer_remove_text_id(1);
    level_pause.confirming = 0;
    level_pause.active = 0;
    /* resume gameplay with a fresh sample instead of one classic recenter step */
    modern_capture(1);
    modern_sample(0);
    level_pause.accept_pending = 0;
    level_pause.axis1 = 0;
    voices_saved = level_audio.voices_saved;
    level_pause.axis3 = 0;
    if (voices_saved)
    {
        for (channel = 0; channel < 24; ++channel)
        {
            SpuSetVoiceVolume((sint32)channel, level_audio.paused[channel].left, level_audio.paused[channel].right);
            SpuSetVoicePitch((sint32)channel, level_audio.paused[channel].pitch);
        }
        level_audio.voices_saved = 0;
    }
    if (level_audio.paused_clock)
        level_audio.paused_clock = 0;
    return 0;
}

static uint32 multiplayer_pause_axis1_changed(uint32 player)
{
    uint32 strafe_input;
    FUNCTION_MARKER(0x8005DA58, "LEVEL2P.BIN");
    strafe_input = multiplayer_read_axis(player, 1, 1);
    if ((sint32)strafe_input > 0)
    {
        if ((sint32)level_pause.axis1 <= 0)
        {
            level_pause.axis1 = strafe_input;
            return 1;
        }
    }
    else if ((sint32)strafe_input < 0)
    {
        if ((sint32)level_pause.axis1 >= 0)
        {
            level_pause.axis1 = strafe_input;
            return 1;
        }
    }
    else
        level_pause.axis1 = 0;
    return 0;
}

static uint32 multiplayer_pause_axis3_changed(uint32 player)
{
    uint32 yaw_input;
    FUNCTION_MARKER(0x8005DAD0, "LEVEL2P.BIN");
    yaw_input = multiplayer_read_axis(player, 3, 1);
    if ((sint32)yaw_input > 0)
    {
        if ((sint32)level_pause.axis3 <= 0)
        {
            level_pause.axis3 = yaw_input;
            return 1;
        }
    }
    else if ((sint32)yaw_input < 0)
    {
        if ((sint32)level_pause.axis3 >= 0)
        {
            level_pause.axis3 = yaw_input;
            return 1;
        }
    }
    else
        level_pause.axis3 = 0;
    return 0;
}

uint32 multiplayer_action_pressed(uint32 pad_idx, uint32 action)
{
    if (modern_active)
        return modern_action(pad_idx, action, 1);
    FUNCTION_MARKER(0x8006FE38, "LEVEL2P.BIN");
    const LEVEL_PAD *pad = &level_input.ports[pad_idx];
    const LEVEL_ACTION *binding = &pad->actions[action];
    uint32 buttons = pad->buttons;
    if ((buttons & binding->required) != binding->required || (pad->prev_buttons & binding->required) == binding->required)
        return 0;
    return !binding->excluded || (buttons & binding->excluded) != binding->excluded;
}

uint32 multiplayer_read_digital_axis(uint32 player, uint32 axis, uint32 gated)
{
    if (modern_active)
        return modern_axis(player, axis);
    uint32 modifier, buttons, flags, speed, limit, axis_value;
    sint32 dir = 0;
    FUNCTION_MARKER(0x8007013C, "LEVEL2P.BIN");
    LEVEL_DIGITAL_AXIS *binding = &level_input.ports[player].digital[axis];
    modifier = gated ? binding->modifier : 0;
    if (!modifier || multiplayer_check_buttons(player, modifier, 0, binding->modifier_mode == 0))
    {
        buttons = level_input.ports[player].buttons;
        if ((buttons & binding->negative_button) == binding->negative_button)
            dir = binding->inverted ? 1 : -1;
        else
        {
            if ((buttons & binding->positive_button) == binding->positive_button)
                dir = binding->inverted ? -1 : 1;
        }
    }
    if (!dir)
    {
        if ((binding->flags & 6) == 2)
            binding->value = 0;
        flags = binding->flags & 0x18;
        if (!flags)
            binding->speed = 0;
        else if (flags == 8)
        {
            speed = binding->speed - binding->acceleration * 4;
            binding->speed = (sint32)speed > 0 ? speed : 0;
        }
    }
    else
    {
        speed = binding->speed;
        limit = binding->gain;
        speed += binding->acceleration;
        if ((sint32)speed > (sint32)limit)
            speed = limit;
        axis_value = binding->value;
        if (dir < 0)
        {
            binding->speed = speed;
            axis_value -= speed;
            limit = 0 - binding->gain;
            if ((sint32)axis_value <= (sint32)limit)
                axis_value = limit;
        }
        else
        {
            limit = binding->gain;
            binding->speed = speed;
            axis_value += speed;
            if ((sint32)axis_value > (sint32)limit)
                axis_value = limit;
        }
        binding->value = axis_value;
    }
    return binding->value;
}

uint32 multiplayer_read_modified_axis(uint32 player, uint32 axis, uint32 modifier, uint32 gated)
{
    if (modern_active)
        return 0;
    FUNCTION_MARKER(0x80070748, "LEVEL2P.BIN");
    const LEVEL_PAD *pad = &level_input.ports[player];
    if (!pad->modified_axes)
        return 0;
    return multiplayer_evaluate_axis(player, &pad->bindings[modifier], pad->bindings[axis].src, gated);
}

uint32 multiplayer_get_control_mode(uint32 player)
{
    if (modern_active)
        return 1;
    FUNCTION_MARKER(0x800707EC, "LEVEL2P.BIN");
    return level_input.ports[player].control_mode;
}

void multiplayer_log_control_layouts(void)
{
    uint32 player2_layout, inverted;
    const char *text;
    FUNCTION_MARKER(0x80077BFC, "LEVEL2P.BIN");
    player2_layout = game_settings.controls[1].layout;
    switch ((game_settings.controls[0].layout))
    {
        case 1:
            text = "Using ANALOG2 for Player 1";
            break;
        case 2:
            text = "Using ANALOG3 for Player 1";
            break;
        case 3:
            text = "Using ANALOG4 for Player 1";
            break;
        case 4:
            text = "Using ANALOG5 for Player 1";
            break;
        default:
            text = "Using ANALOG1 for Player 1";
            break;
    }
    log_message(text);
    inverted = game_settings.controls[0].invert_y;
    log_message(inverted ? " Y Axis inverted\n" : " Y Axis normal\n");
    switch (player2_layout)
    {
        case 1:
            text = "Using ANALOG2 for Player 2";
            break;
        case 2:
            text = "Using ANALOG3 for Player 2";
            break;
        case 3:
            text = "Using ANALOG4 for Player 2";
            break;
        case 4:
            text = "Using ANALOG5 for Player 2";
            break;
        default:
            text = "Using ANALOG1 for Player 2";
            break;
    }
    log_message(text);
    inverted = game_settings.controls[1].invert_y;
    log_message(inverted ? " Y Axis inverted\n" : " Y Axis normal\n");
}

uint32 multiplayer_action_held(uint32 pad_idx, uint32 action)
{
    if (modern_active)
        return modern_action(pad_idx, action, 0);
    FUNCTION_MARKER(0x8006FDCC, "LEVEL2P.BIN");
    const LEVEL_PAD *pad = &level_input.ports[pad_idx];
    const LEVEL_ACTION *binding = &pad->actions[action];
    uint32 buttons = pad->buttons;
    if ((buttons & binding->required) != binding->required)
        return 0;
    return !binding->excluded || (buttons & binding->excluded) != binding->excluded;
}

static void multiplayer_remap_axis(uint32 player, uint32 axis, uint32 src, uint32 inverted)
{
    FUNCTION_MARKER(0x80070378, "LEVEL2P.BIN");
    LEVEL_ANALOG_AXIS *binding = &level_input.ports[player].bindings[axis];
    binding->src = src;
    binding->inverted = inverted;
}

static void multiplayer_remap_digital_axis(uint32 player, uint32 axis, uint32 negative_button, uint32 positive_button, uint32 inverted)
{
    FUNCTION_MARKER(0x8006FED0, "LEVEL2P.BIN");
    LEVEL_DIGITAL_AXIS *binding = &level_input.ports[player].digital[axis];
    binding->negative_button = negative_button;
    binding->positive_button = positive_button;
    binding->inverted = inverted;
}

uint32 multiplayer_modify_control_layout(uint32 player, uint32 layout, uint32 inverted, uint32 mode)
{
    uint32 move_src = 0xFFFFFFFF, strafe_src = 0xFFFFFFFF, pitch_src = 0xFFFFFFFF, yaw_src = 0xFFFFFFFF;
    uint32 move_negative_button = 0xFFFFFFFF, move_positive_button = 0xFFFFFFFF, strafe_negative_button = 0xFFFFFFFF, strafe_positive_button = 0xFFFFFFFF;
    uint32 pitch_negative_button = 0xFFFFFFFF, pitch_positive_button = 0xFFFFFFFF, yaw_negative_button = 0xFFFFFFFF, yaw_positive_button = 0xFFFFFFFF;
    uint32 common_inverted = 0, pitch_inverted = inverted;
    FUNCTION_MARKER(0x800717E4, "LEVEL2P.BIN");
    if (mode == 2)
    {
        pitch_inverted = random_next() & 1;
        common_inverted = random_next() & 1;
        move_src = random_next() & 3;
        do
        {
            strafe_src = random_next() & 3;
        } while (strafe_src == move_src);
        do
        {
            pitch_src = random_next() & 3;
        } while (pitch_src == move_src || pitch_src == strafe_src);
        do
        {
            yaw_src = random_next() & 3;
        } while (yaw_src == move_src || yaw_src == strafe_src || yaw_src == pitch_src);
        if (move_src == 1 || move_src == 3)
        {
            move_negative_button = 0x1000;
            move_positive_button = 0x4000;
        }
        else
        {
            move_negative_button = 0x8000;
            move_positive_button = 0x2000;
        }
        pitch_negative_button = move_negative_button;
        pitch_positive_button = move_positive_button;
        if (strafe_src < 2)
        {
            strafe_negative_button = 4;
            strafe_positive_button = 8;
        }
        else if (strafe_src == 2)
        {
            strafe_negative_button = 0x8000;
            strafe_positive_button = 0x2000;
        }
        else
        {
            strafe_negative_button = 0x1000;
            strafe_positive_button = 0x4000;
        }
        if (yaw_src == 1 || yaw_src == 3)
        {
            yaw_negative_button = 0x1000;
            yaw_positive_button = 0x4000;
        }
        else
        {
            yaw_negative_button = 0x8000;
            yaw_positive_button = 0x2000;
        }
    }
    else
    {
        if (mode == 1)
        {
            pitch_inverted = !inverted;
            common_inverted = 1;
        }
        if (layout == 0xFFFFFFFF)
        {
            return multiplayer_apply_control_layout(player, level_input.ports[player].analog ? 3 : 2, 0);
        }
        if (layout < 6)
        {
            move_src = 3;
            pitch_src = 1;
            strafe_src = layout == 1 || layout == 2 ? 0 : 2;
            yaw_src = layout == 1 || layout == 2 ? 2 : 0;
            move_negative_button = 0x1000;
            move_positive_button = 0x4000;
            pitch_negative_button = 0x1000;
            pitch_positive_button = 0x4000;
            if (layout == 1 || layout == 5)
            {
                strafe_negative_button = 4;
                strafe_positive_button = 8;
            }
            else
            {
                strafe_negative_button = 0x8000;
                strafe_positive_button = 0x2000;
            }
            if (layout == 4)
            {
                yaw_negative_button = 4;
                yaw_positive_button = 8;
            }
            else
            {
                yaw_negative_button = 0x8000;
                yaw_positive_button = 0x2000;
            }
        }
    }
    multiplayer_remap_axis(player, 0, move_src, common_inverted);
    multiplayer_remap_axis(player, 1, strafe_src, common_inverted);
    multiplayer_remap_axis(player, 2, pitch_src, pitch_inverted);
    multiplayer_remap_axis(player, 3, yaw_src, common_inverted);
    multiplayer_remap_digital_axis(player, 0, move_negative_button, move_positive_button, common_inverted);
    multiplayer_remap_digital_axis(player, 1, strafe_negative_button, strafe_positive_button, common_inverted);
    multiplayer_remap_digital_axis(player, 2, pitch_negative_button, pitch_positive_button, pitch_inverted);
    multiplayer_remap_digital_axis(player, 3, yaw_negative_button, yaw_positive_button, common_inverted);
    return 0;
}

void multiplayer_set_axis_gain(uint32 player, uint32 axis, uint32 gain, uint32 mode)
{
    FUNCTION_MARKER(0x8007045C, "LEVEL2P.BIN");
    LEVEL_ANALOG_AXIS *binding = &level_input.ports[player].bindings[axis];
    const AXIS_CALIBRATION *range = &binding->calibration;
    uint32 below = range->threshold - range->minimum & 255;
    uint32 above = range->maximum - range->threshold & 255;
    switch (mode)
    {
        case 2:
            gain = binding->base_gain;
            break;
        case 3:
            gain *= binding->base_gain;
            break;
        case 4:
            gain = (sint32)binding->base_gain >> (gain & 31);
            break;
        case 5:
            gain = binding->base_gain << (gain & 31);
            break;
        default:
            break;
    }
    binding->negative_scale = 32767 / (below ? below : 1);
    binding->positive_scale = 32767 / (above ? above : 1);
    if (!mode)
        binding->base_gain = gain;
    binding->gain = gain;
}

void multiplayer_set_digital_gain(uint32 player, uint32 axis, uint32 gain, uint32 mode)
{
    uint32 negative;
    FUNCTION_MARKER(0x8006FFC0, "LEVEL2P.BIN");
    LEVEL_DIGITAL_AXIS *binding = &level_input.ports[player].digital[axis];
    switch (mode)
    {
        case 2:
            gain = binding->base_gain;
            break;
        case 3:
            gain *= binding->base_gain;
            break;
        case 4:
            gain = (sint32)binding->base_gain >> (gain & 31);
            break;
        case 5:
            gain = binding->base_gain << (gain & 31);
            break;
        default:
            break;
    }
    negative = 0 - gain;
    if (binding->inverted)
    {
        binding->negative_value = gain;
        binding->positive_value = negative;
    }
    else
    {
        binding->negative_value = negative;
        binding->positive_value = gain;
    }
    if (!mode)
        binding->base_gain = gain;
    binding->gain = gain;
}

uint32 multiplayer_digital_gain(uint32 player, uint32 axis)
{
    FUNCTION_MARKER(0x800700F8, "LEVEL2P.BIN");
    return level_input.ports[player].digital[axis].gain;
}

static void multiplayer_refresh_axis_calibration(uint32 player, uint32 src)
{
    FUNCTION_MARKER(0x800708A0, "LEVEL2P.BIN");
    LEVEL_PAD *pad = &level_input.ports[player];
    for (uint32 idx = 0; idx < 4; ++idx)
    {
        LEVEL_ANALOG_AXIS *axis = &pad->bindings[idx];
        if (axis->src == src)
        {
            axis->calibration = pad->calibration[src];
            multiplayer_set_axis_gain(player, idx, axis->gain, 1);
        }
    }
}

static void multiplayer_reset_axis(uint32 player, uint32 src)
{
    FUNCTION_MARKER(0x80070808, "LEVEL2P.BIN");
    level_input.ports[player].calibration[src] = (AXIS_CALIBRATION){
        0, 0xFF, 0x5B, {0x5B, 0x5B}
    };
    multiplayer_refresh_axis_calibration(player, src);
}

static void multiplayer_reset_axes(uint32 player)
{
    FUNCTION_MARKER(0x80070858, "LEVEL2P.BIN");
    for (uint32 src = 0; src < 4; ++src)
    {
        multiplayer_reset_axis(player, src);
    }
}

void multiplayer_configure_pad(uint32 owner, uint32 port)
{
    uint32 target, control_delay, analog, layout, inverted, option, view, flags, mode;
    const char *message;
    FUNCTION_MARKER(0x80076118, "LEVEL2P.BIN");
    /* original port and controller spans are unchecked */
    if ((level_input.ports[port].buttons & 0x101F) == 0x101F)
    {
        target = actors.players[0];
        if (owner == target)
            target = actors.players[1];
        actors.ammo_target = target;
        multiplayer_drop_ammo(owner);
    }
    control_delay = registered_actor_slot(owner)->player.control_delay;
    if (control_delay)
    {
        registered_actor_slot(owner)->motion.vel.wrap.x = 0;
        registered_actor_slot(owner)->motion.vel.wrap.y = 0;
        registered_actor_slot(owner)->motion.vel.wrap.z = 0;
        registered_actor_slot(owner)->motion.speed = 0;
        control_delay = registered_actor_slot(owner)->player.control_delay;
        registered_actor_slot(owner)->player.control_delay = control_delay - 1;
        return;
    }
    analog = level_input.ports[port].analog;
    registered_actor_slot(owner)->player.analog_mode = (sint8)analog;
    if (port)
    {
        layout = game_settings.controls[1].layout;
        inverted = game_settings.controls[1].invert_y;
        option = game_settings.controls[1].auto_center;
        view = game_settings.controls[1].zoom;
    }
    else
    {
        layout = game_settings.controls[0].layout;
        inverted = game_settings.controls[0].invert_y;
        option = game_settings.controls[0].auto_center;
        view = game_settings.controls[0].zoom;
    }
    if (view)
    {
        registered_actor_slot(owner)->player.sight.limit_x = (uint16)0xD0;
        registered_actor_slot(owner)->player.sight.limit_y = (uint16)0x2B;
        flags = registered_actor_slot(owner)->player.flags;
        flags |= 0x400000;
    }
    else
    {
        registered_actor_slot(owner)->player.sight.limit_x = (uint16)0x40;
        flags = registered_actor_slot(owner)->player.flags;
        registered_actor_slot(owner)->player.sight.limit_y = (uint16)15;
        flags &= 0xFFBFFFFF;
    }
    registered_actor_slot(owner)->player.flags = flags;
    flags = registered_actor_slot(owner)->player.flags;
    registered_actor_slot(owner)->player.flags = option ? flags & 0xFFF7FFFF : flags | 0x80000;
    if (layout != 1 && layout != 2 && layout != 3 && layout != 4)
        layout = 0;
    mode = registered_actor_slot(owner)->player.analog_mode;
    if (!mode)
    {
        multiplayer_apply_control_layout(port, 5, inverted);
        multiplayer_reset_axes(port);
        registered_actor_slot(owner)->player.layout = (sint16)5;
        message = "Switched to DIGITAL mode!\n";
    }
    else
    {
        multiplayer_apply_control_layout(port, layout, inverted);
        multiplayer_reset_axes(port);
        registered_actor_slot(owner)->player.layout = (sint16)layout;
        message = "Switched to ANALOG mode!\n";
    }
    registered_actor_slot(owner)->player.inverted = (sint16)inverted;
    fputs(message, stdout);
    registered_actor_slot(owner)->player.control_delay = 30;
    flags = registered_actor_slot(owner)->player.flags;
    registered_actor_slot(owner)->player.flags = flags & 0xFFFFFFEF;
    flags = registered_actor_slot(owner)->player.flags;
    multiplayer_stand_player(owner, port);
    if (flags & 2)
        multiplayer_crouch_player(owner, port);
}

static uint32 multiplayer_evaluate_axis(uint32 player, const struct LEVEL_ANALOG_AXIS *binding, uint32 src, uint32 gated)
{
    uint32 mask, axis_sample, product, gain, response;
    FUNCTION_MARKER(0x800705BC, "LEVEL2P.BIN");
    /* original controller, curve and record indices are unchecked */
    if (gated)
    {
        mask = binding->button_mask;
        if (mask)
        {
            if (!multiplayer_check_buttons(player, mask, 0, binding->button_mode == 0))
                return 0;
        }
    }
    axis_sample = level_input.ports[player].axes[src];
    if (axis_sample < (uint32)binding->calibration.threshold)
    {
        product = (binding->calibration.threshold - axis_sample) * binding->negative_scale;
        product = (sint32)product >> 8;
        gain = binding->gain;
        gain = (sint32)gain >> 8;
        response = -level_axis_response[product] * gain;
    }
    else if (axis_sample < 0xA6)
        response = 0;
    else
    {
        product = (axis_sample - binding->calibration.threshold) * binding->positive_scale;
        product = (sint32)product >> 8;
        gain = binding->gain;
        gain = (sint32)gain >> 8;
        response = level_axis_response[product] * gain;
    }
    return binding->inverted ? 0 - response : response;
}

uint32 multiplayer_read_axis(uint32 player, uint32 axis, uint32 gated)
{
    if (modern_active)
        return 0;
    FUNCTION_MARKER(0x800706F4, "LEVEL2P.BIN");
    const LEVEL_ANALOG_AXIS *binding = &level_input.ports[player].bindings[axis];
    return multiplayer_evaluate_axis(player, binding, binding->src, gated);
}

static void multiplayer_bind_action(uint32 player, uint32 button, uint32 mask, uint32 mode)
{
    FUNCTION_MARKER(0x8006FD98, "LEVEL2P.BIN");
    LEVEL_ACTION *binding = &level_input.ports[player].actions[button];
    binding->required = mask;
    binding->excluded = mode;
}

static void multiplayer_bind_axis(uint32 player, uint32 axis, uint32 src, uint32 mask, uint32 mode, uint32 gain, uint32 inverted)
{
    FUNCTION_MARKER(0x800703AC, "LEVEL2P.BIN");
    LEVEL_ANALOG_AXIS *binding = &level_input.ports[player].bindings[axis];
    binding->src = src;
    binding->button_mask = mask;
    binding->button_mode = mode;
    binding->calibration = level_input.ports[player].calibration[src];
    binding->inverted = inverted;
    multiplayer_set_axis_gain(player, axis, gain, 0);
}

static void multiplayer_bind_digital_axis(uint32 player, uint32 axis, uint32 negative_button, uint32 positive_button, uint32 modifier, uint32 mode, uint32 sensitivity, uint32 inverted, uint32 reset)
{
    FUNCTION_MARKER(0x8006FF1C, "LEVEL2P.BIN");
    LEVEL_DIGITAL_AXIS *binding = &level_input.ports[player].digital[axis];
    binding->positive_button = positive_button;
    binding->negative_button = negative_button;
    binding->modifier = modifier;
    binding->modifier_mode = mode;
    binding->inverted = inverted;
    multiplayer_set_digital_gain(player, axis, sensitivity, 0);
    if (reset)
    {
        binding->acceleration = 0x200000;
        binding->speed = 0;
        binding->flags = 2;
    }
}

static void multiplayer_reset_digital_axis(uint32 player, uint32 axis, uint32 gain)
{
    FUNCTION_MARKER(0x800700B0, "LEVEL2P.BIN");
    LEVEL_DIGITAL_AXIS *binding = &level_input.ports[player].digital[axis];
    binding->value = 0;
    binding->acceleration = gain;
    binding->speed = 0;
}

static void multiplayer_set_control_mode(uint32 player, uint32 mode)
{
    FUNCTION_MARKER(0x800707D4, "LEVEL2P.BIN");
    level_input.ports[player].control_mode = mode;
}

static uint32 multiplayer_apply_control_layout(uint32 player, uint32 layout, uint32 inverted)
{
    static const uint32 buttons[6][9] = {
        {2,    4,    0x40, 1,     8,    8,    0x800, 0x400, 0x200},
        {0x40, 0x10, 0x20, 1,     0x80, 0x80, 0x800, 0x200, 2    },
        {2,    4,    0x40, 0x400, 8,    8,    0x800, 0x80,  1    },
        {2,    0x40, 0x20, 4,     8,    8,    0x800, 0x400, 1    },
        {0x80, 0x20, 0x10, 1,     0x40, 0x40, 0x800, 0x400, 2    },
        {0x40, 0x10, 0x20, 1,     0x80, 0x80, 0x800, 3,     2    },
    };
    static const uint32 srcs[6][4] = {
        {3, 2, 1, 0},
        {3, 0, 1, 2},
        {3, 0, 1, 2},
        {3, 2, 1, 0},
        {3, 2, 1, 0},
        {3, 2, 1, 0},
    };
    static const uint32 button_axes[6][4][4] = {
        {{0x1000, 0x4000, 0x10, 0}, {0x8000, 0x2000, 0x10, 0}, {0x1000, 0x4000, 0x10, 1}, {0x8000, 0x2000, 0x10, 1}},
        {{0x1000, 0x4000, 0x10, 0}, {4, 8, 0, 0},              {0x1000, 0x4000, 0x10, 1}, {0x8000, 0x2000, 0, 0}   },
        {{0x1000, 0x4000, 0x20, 0}, {0x8000, 0x2000, 0x20, 1}, {0x1000, 0x4000, 0x20, 1}, {0x8000, 0x2000, 0x20, 0}},
        {{0x1000, 0x4000, 0x10, 0}, {0x8000, 0x2000, 0x10, 0}, {0x1000, 0x4000, 0x10, 1}, {0x8000, 0x2000, 0x10, 1}},
        {{0x1000, 0x4000, 0x40, 0}, {0x8000, 0x2000, 0, 0},    {0x1000, 0x4000, 0x40, 1}, {4, 8, 0, 0}             },
        {{0x1000, 0x4000, 2, 0},    {4, 8, 0, 1},              {0x1000, 0x4000, 2, 1},    {0x8000, 0x2000, 0, 1}   },
    };
    uint32 idx;
    FUNCTION_MARKER(0x80070980, "LEVEL2P.BIN");
    if (layout == 0xFFFFFFFF)
    {
        layout = level_input.ports[player].analog ? 3 : 2;
        inverted = 0;
    }
    if (layout > 5)
        return 0;
    for (idx = 0; idx < 9; ++idx)
    {
        multiplayer_bind_action(player, idx, buttons[layout][idx], layout == 5 && idx == 3 ? 2 : 0);
    }
    multiplayer_bind_axis(player, 0, srcs[layout][0], 0, 0, LEVEL_MOVEMENT_GAIN, 0);
    multiplayer_bind_axis(player, 1, srcs[layout][1], 0, 0, LEVEL_MOVEMENT_GAIN, 0);
    multiplayer_bind_axis(player, 2, srcs[layout][2], 0, 0, (layout == 5 ? 0x680000 : 0x3C0000), inverted);
    multiplayer_bind_axis(player, 3, srcs[layout][3], 0, 0, (layout == 5 ? 0x280000 : 0x3C0000), 0);
    for (idx = 0; idx < 4; ++idx)
    {
        multiplayer_bind_digital_axis(player, idx, button_axes[layout][idx][0], button_axes[layout][idx][1], button_axes[layout][idx][2], button_axes[layout][idx][3], (idx < 2 ? LEVEL_MOVEMENT_GAIN : 0x3C0000), (idx == 2 ? inverted : 0), 1);
    }
    multiplayer_reset_digital_axis(player, 0, 0x200000);
    multiplayer_reset_digital_axis(player, 1, 0x200000);
    multiplayer_reset_digital_axis(player, 2, 0x20000);
    multiplayer_reset_digital_axis(player, 3, 0x20000);
    multiplayer_set_control_mode(player, layout == 5 ? 2 : 1);
    level_input.ports[player].modified_axes = layout != 0 && layout != 5;
    return 0;
}
