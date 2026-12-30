#include "level_controls.h"
#include "lan.h"

#include <stdio.h>

#include "actors.h"
#include "audio.h"
#include "callbacks.h"
#include "controls.h"
#include "diagnostics.h"
#include "hud.h"
#include "level_hud.h"
#include "level_movement.h"
#include "level_music.h"
#include "render.h"
#include "shell_progress.h"

static void level_bind_action(uint32 pad_idx, uint32 slot, uint32 buttons, uint32 mode);
static void level_reset_digital_axis(uint32 pad_idx, uint32 slot, uint32 scale);
static void level_set_control_mode(uint32 pad_idx, uint32 mode);
static void level_reset_axis(uint32 pad_idx, uint32 slot);
static void level_refresh_axis_calibration(uint32 pad_idx, uint32 slot);
static void level_bind_digital_axis(uint32 pad_idx, uint32 slot, uint32 negative_button, uint32 positive_button, uint32 modifier, uint32 mode, uint32 scale, uint32 invert, uint32 enabled);
static void level_bind_axis(uint32 pad_idx, uint32 slot, uint32 src, uint32 mask, uint32 mode, uint32 gain, uint32 inverted);

void level_stop_controllers(void)
{
    FUNCTION_MARKER(0x8004DE10, "LEVEL.BIN");
    log_message("Stopping pad handling...\n");
    PadStopCom();
}

void level_init_controllers(void)
{
    uint32 idx;
    FUNCTION_MARKER(0x8004DDAC, "LEVEL.BIN");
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

void level_poll_controllers(void)
{
    uint32 idx, kind, vibration_mode, pad_state;
    uint32 timer;
    sint32 port;
    FUNCTION_MARKER(0x8004D974, "LEVEL.BIN");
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
            if (!idx && level_pause.disconnected[0])
            {
                level_pause.disconnected[0] = 0;
                log_pad_mode(PadSetMainMode(0, 1, 0), 1);
            }
            pad->sampled_buttons = ~((uint32)packet[2] << 8 | packet[3]);
            pad->buttons = pad->sampled_buttons;
        }
        else if (!kind)
        {
            if (!idx)
                level_pause.disconnected[0] = 1;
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

static void level_record_buttons(uint32 idx, uint32 buttons)
{
    FUNCTION_MARKER(0x8004D7DC, "LEVEL.BIN");
    uint32 *history = level_input.ports[idx].history;
    for (uint32 cursor = 9; cursor > 0; --cursor)
    {
        history[cursor] = history[cursor - 1];
    }
    history[0] = buttons;
}

void level_sample_controllers(void)
{
    FUNCTION_MARKER(0x8004DE3C, "LEVEL.BIN");
    level_poll_controllers();
    level_record_buttons(0, level_input.ports[0].buttons);
    level_record_buttons(1, level_input.ports[1].buttons);
}

void level_set_vibration(uint32 pad_idx, uint32 small_motor, uint32 strength, uint32 duration, uint32 shift)
{
    FUNCTION_MARKER(0x8004D8DC, "LEVEL.BIN");
    if ((uint32)level_input.vibration_strength == 1)
        strength = (sint32)strength >> 1;
    else if ((uint32)level_input.vibration_strength == 2)
        strength -= (uint32)((sint32)strength >> 2);
    else if ((uint32)level_input.vibration_strength != 3)
        return;
    level_input.ports[pad_idx].motors[0] = (uint8)small_motor;
    level_input.ports[pad_idx].motors[1] = (uint8)strength;
    level_input.ports[pad_idx].remaining_ticks = duration;
    level_input.ports[pad_idx].decay_mask = (1u << (shift & 31)) - 1u;
}

static uint32 level_match_buttons(uint32 buttons, uint32 mask, uint32 inverted)
{
    FUNCTION_MARKER(0x8004D670, "LEVEL.BIN");
    return inverted ? (buttons & mask) == 0 : (buttons & mask) == mask;
}

uint32 level_check_button_history(uint32 count, uint32 pad_idx, uint32 mask, uint32 edge, uint32 inverted)
{
    uint32 idx;
    FUNCTION_MARKER(0x8004D694, "LEVEL.BIN");
    count &= 0xFFFF;
    for (idx = 0; idx < count; ++idx)
    {
        if (level_match_buttons(level_input.ports[pad_idx].history[idx], mask, inverted))
        {
            if (!edge || !level_match_buttons(level_input.ports[pad_idx].history[idx + 1], mask, inverted))
                return 1;
        }
    }
    return 0;
}

uint32 level_check_buttons(uint32 pad_idx, uint32 mask, uint32 edge, uint32 released)
{
    uint32 current;
    FUNCTION_MARKER(0x8004D590, "LEVEL.BIN");
    current = level_input.ports[pad_idx].buttons & mask;
    if (released)
    {
        if (!edge)
            return current == 0;
        if (current)
            return 0;
        return (level_input.ports[pad_idx].prev_buttons & mask) != 0;
    }
    if (!edge)
        return current == mask;
    if (current != mask)
        return 0;
    return (level_input.ports[pad_idx].prev_buttons & mask ^ mask) != 0;
}

static uint32 level_pause_axis1_changed(uint32 pad_idx)
{
    uint32 strafe_input;
    FUNCTION_MARKER(0x800624CC, "LEVEL.BIN");
    strafe_input = level_read_axis(pad_idx, 1, 1);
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
    {
        level_pause.axis1 = 0;
    }
    return 0;
}

static uint32 level_pause_axis3_changed(uint32 pad_idx)
{
    uint32 yaw_input;
    FUNCTION_MARKER(0x80062544, "LEVEL.BIN");
    yaw_input = level_read_axis(pad_idx, 3, 1);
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
    {
        level_pause.axis3 = 0;
    }
    return 0;
}

static uint32 level_pause_button(uint32 mask)
{
    return level_check_button_history(1, level_pause.port, mask, 1, 0);
}

static uint32 level_pause_dir(void)
{
    uint32 pad_idx;
    if (level_pause_button(0x8000) || level_pause_button(0x2000))
        return 1;
    pad_idx = level_pause.port;
    if (level_input.ports[pad_idx].analog)
    {
        if (level_pause_axis1_changed(pad_idx) || level_pause_axis3_changed(level_pause.port))
            return 1;
    }
    return 0;
}

static void level_pause_sound(sint32 sound, uint32 volume, uint32 pitch)
{
    level_play_voice(0, sound, actors.players[0], volume, 0, pitch, 0, 0, 0, 0, 0);
}

static void level_pause_text(const char *text, uint32 x, uint32 y, uint32 r, uint32 g, uint32 b)
{
    level_add_text(text, x, y, r, g, b, 0, 0xFFFFFFFF, 1, 1, 0);
}

static void level_pause_clear(void)
{
    level_remove_panel(level_panels.pause_panel[0]);
    level_remove_text_id(1);
}

static void level_pause_background(void)
{
    uint32 handle = level_create_panel(0, 0, 512, 240, 1, 109, 119, 82, 2, 0, 1);
    level_panels.pause_panel[0] = handle;
}

static void level_pause_capture(void)
{
    uint32 slot, dst;
    if (!level_text.captured)
    {
        dst = 0;
        level_text.saved_count = level_text.count;
        for (;;)
        {
            if ((sint32)level_text.count < 3)
                break;
            slot = level_text.count - 1;
            level_text.count = slot;
            level_text.saved[dst++] = level_text.rows[slot];
        }
        level_text.captured = 1;
    }
    if (!level_audio.voices_saved)
    {
        for (slot = 0; slot < 24; ++slot)
        {
            sound_capture_paused_voice(slot);
        }
        level_audio.voices_saved = 1;
    }
    if (!level_audio.paused_clock)
        level_audio.paused_clock = 1;
}

static void level_pause_draw_menu(void)
{
    uint32 slot = 0, y = 88;
    level_pause_capture();
    level_pause_background();
    level_pause_text("PAUSED", 220, 28, 128, 128, 0);
    level_pause_text("MISSION OBJECTIVES", 148, 48, 128, 128, 128);
    level_pause_text("TOTAL ENEMIES NEUTRALIZED", 100, 68, 100, 100, 100);
    /* unsigned 32-bit decimal needs at most ten digits and a terminator */
    snprintf(level_text.score, sizeof(level_text.score), "%lu", (unsigned long)mission_stats.score);
    level_pause_text(level_text.score, 416, 68, 128, 96, 20);
    level_pause_text(pause_controls, 48, 188, 94, 94, 94);
    if (level_pause.disconnected[0] != 0)
    {
        level_pause_text(pause_insert_first, 28, 58, 100, 100, 100);
        level_pause.prompt_shown[0] = 1;
    }
    while ((sint32)slot < (sint32)level_text.objective_count)
    {
        if (level_text.objectives[slot].complete != 0)
        {
            level_pause_text("$", 48, y, 128, 96, 20);
            level_pause_text("#", 48, y, 128, 0, 0);
        }
        else
            level_pause_text("$", 48, y, 128, 96, 20);
        level_pause_text(level_text.objectives[slot].text, 72, y, 128, 96, 20);
        ++slot;
        y += 16;
    }
    if (level_pause.resume_sel == 0)
    {
        level_pause_text("CONTINUE", 100, 208, 63, 63, 63);
        level_pause_text("QUIT", 388, 208, 128, 64, 64);
    }
    else
    {
        level_pause_text("CONTINUE", 100, 208, 128, 64, 64);
        level_pause_text("QUIT", 388, 208, 63, 63, 63);
    }
}

static void level_pause_draw_confirmation(void)
{
    level_pause_background();
    level_pause_text("QUIT", 232, 68, 128, 96, 20);
    level_pause_text("ARE YOU SURE?", 178, 102, 128, 96, 20);
    level_pause_text(pause_controls, 48, 188, 94, 94, 94);
    if (level_pause.cancel_sel == 0)
    {
        level_pause_text("YES", 310, 136, 128, 64, 64);
        level_pause_text("NO", 178, 136, 63, 63, 63);
    }
    else
    {
        level_pause_text("YES", 310, 136, 63, 63, 63);
        level_pause_text("NO", 178, 136, 128, 64, 64);
    }
}

uint32 level_update_pause(void)
{
    uint32 disconnected, pressed, accept_sound_played, panel_idx, selection;
    uint32 count, saved_count, voice_idx, voices;
    FUNCTION_MARKER(0x800625BC, "LEVEL.BIN");
    if (!level_find_fade())
    {
        if (level_pause.active)
            goto paused;
        disconnected = level_pause.disconnected[0] != 0;
        if (disconnected)
            level_pause.port = 0;
        pressed = level_check_button_history(1, 0, 0x800, 1, 0) != 0;
        if (pressed)
            level_pause.port = 0;
        if (disconnected || pressed)
        {
            level_pause.input_ready = !pressed;
            level_pause.delay = pressed ? 0 : 10;
            level_pause.active = 1;
            level_pause.resume_sel = 1;
            level_pause.cancel_sel = 1;
            level_pause_draw_menu();
        }
    }
    if (!level_pause.active)
        return 0;
paused:
    if (!level_pause.confirming)
    {
        if (modern_pause_move || level_pause_dir())
        {
            level_pause_sound(0x21, 0x10000, 0x10000);
            panel_idx = level_panels.pause_panel[0];
            level_pause.resume_sel ^= 1;
            level_remove_panel(panel_idx);
            level_remove_text_id(1);
            level_pause_draw_menu();
        }
        else if (level_pause_button(0x40) || level_pause.accept_pending)
        {
            accept_sound_played = level_pause.accept_sound_played;
            level_pause.accept_pending = 1;
            if (!accept_sound_played)
            {
                level_pause_sound(0x13, 0x20000, 0x8000);
                level_pause.accept_sound_played = 1;
            }
            if (!(level_input.ports[level_pause.port].buttons & 0x40))
            {
                selection = level_pause.resume_sel;
                level_pause.accept_sound_played = 0;
                level_pause.accept_pending = 0;
                if (selection)
                    goto resume;
                level_pause.confirming = 1;
                level_pause.axis1 = 0;
                level_pause.axis3 = 0;
            }
        }
        else if (!level_pause.input_ready)
        {
            count = level_pause.delay;
            level_pause.delay = count + 1;
            if ((sint32)count >= 10)
                level_pause.input_ready = 1;
        }
        else if (level_pause_button(0x800))
        {
            goto resume;
        }
        if (level_pause.disconnected[0] != level_pause.prompt_shown[0])
        {
            level_pause_clear();
            level_pause_draw_menu();
        }
        if (level_pause.disconnected[0])
            return 0;
        level_pause.prompt_shown[0] = 0;
        return 0;
    }
    if (!level_pause.confirmation_drawn)
    {
        panel_idx = level_panels.pause_panel[0];
        level_pause.confirmation_drawn = 1;
        level_remove_panel(panel_idx);
        level_remove_text_id(1);
        level_pause_draw_confirmation();
        return 0;
    }
    if (level_pause_button(0x40) || level_pause.accept_pending)
    {
        accept_sound_played = level_pause.accept_sound_played;
        level_pause.accept_pending = 1;
        if (!accept_sound_played)
        {
            level_pause_sound(0x13, 0x20000, 0x8000);
            level_pause.accept_sound_played = 1;
        }
        if (level_input.ports[level_pause.port].buttons & 0x40)
            return 0;
        selection = level_pause.cancel_sel;
        level_pause.accept_sound_played = 0;
        if (!selection)
        {
            panel_idx = level_panels.pause_panel[0];
            level_pause.confirmation_drawn = 0;
            level_remove_panel(panel_idx);
            level_remove_text_id(1);
            level_clear_hud_packets();
            level_disp.scene_flags |= 0x60;
            return 1;
        }
        level_pause.accept_pending = 0;
        goto resume;
    }
    if (modern_pause_move || level_pause_dir())
    {
        level_pause_sound(0x21, 0x10000, 0x10000);
        panel_idx = level_panels.pause_panel[0];
        level_pause.cancel_sel ^= 1;
        level_remove_panel(panel_idx);
        level_remove_text_id(1);
        level_pause_draw_confirmation();
        return 0;
    }
    if (!level_pause.input_ready)
    {
        count = level_pause.delay;
        level_pause.delay = count + 1;
        if ((sint32)count >= 10)
            level_pause.input_ready = 1;
        return 0;
    }
    if (!level_pause_button(0x800))
        return 0;
    goto resume;
resume:
    panel_idx = level_panels.pause_panel[0];
    saved_count = level_text.saved_count;
    level_pause.confirmation_drawn = 0;
    level_remove_panel(panel_idx);
    level_remove_text_id(1);
    level_pause.confirming = 0;
    level_pause.active = 0;
    /* resume gameplay with a fresh sample instead of one classic recenter step */
    modern_capture(1);
    modern_sample(0);
    level_pause.accept_pending = 0;
    level_pause.axis1 = 0;
    voices = level_audio.voices_saved;
    level_pause.axis3 = 0;
    if (voices)
    {
        for (voice_idx = 0; voice_idx < 24; ++voice_idx)
        {
            SpuSetVoiceVolume((sint32)voice_idx, (sint16)(level_audio.paused[voice_idx].left & 0x7FFF), (sint16)(level_audio.paused[voice_idx].right & 0x7FFF));
            SpuSetVoicePitch((sint32)voice_idx, level_audio.paused[voice_idx].pitch);
        }
        level_audio.voices_saved = 0;
    }
    if (level_audio.paused_clock)
        level_audio.paused_clock = 0;
    level_text.count = 2;
    while (level_text.count < saved_count)
    {
        count = level_text.count;
        level_text.rows[count] = level_text.saved[saved_count - count - 1];
        ++level_text.count;
    }
    level_text.captured = 0;
    return 0;
}

static uint32 level_evaluate_axis(uint32 pad_idx, const struct LEVEL_ANALOG_AXIS *binding, uint32 src, uint32 gated)
{
    uint32 mask, axis_sample, product, gain, response;
    FUNCTION_MARKER(0x80075E7C, "LEVEL.BIN");
    if (gated)
    {
        mask = binding->button_mask;
        if (mask)
        {
            if (!level_check_buttons(pad_idx, mask, 0, binding->button_mode == 0))
                return 0;
        }
    }
    axis_sample = level_input.ports[pad_idx].axes[src];
    if (axis_sample < (uint32)binding->calibration.threshold)
    {
        product = (binding->calibration.threshold - axis_sample) * binding->negative_scale;
        product = (sint32)product >> 8;
        gain = binding->gain;
        gain = (sint32)gain >> 8;
        response = -level_axis_response[product] * gain;
    }
    else if (axis_sample < 0xA6)
    {
        response = 0;
    }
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

static uint32 level_apply_control_layout(uint32 pad_idx, uint32 mapping, uint32 config)

{
    uint32 last_negative_button;
    uint32 last_positive_button;
    uint32 last_modifier;
    uint32 last_mode;

    FUNCTION_MARKER(0x80076240, "LEVEL.BIN");
    do
    {
        if (mapping == 3)
        {
            level_bind_action(pad_idx, 0, 2, 0);
            level_bind_action(pad_idx, 1, 0x40, 0);
            level_bind_action(pad_idx, 2, 0x20, 0);
            level_bind_action(pad_idx, 3, 4, 0);
            level_bind_action(pad_idx, 4, 8, 0);
            level_bind_action(pad_idx, 5, 8, 0);
            level_bind_action(pad_idx, 6, 0x800, 0);
            level_bind_action(pad_idx, 7, 0x400, 0);
            level_bind_action(pad_idx, 8, 1, 0);
            level_bind_axis(pad_idx, 0, 3, 0, 0, LEVEL_MOVEMENT_GAIN, 0);
            level_bind_axis(pad_idx, 1, 2, 0, 0, LEVEL_MOVEMENT_GAIN, 0);
            level_bind_axis(pad_idx, 2, 1, 0, 0, 0x3c0000, config);
            level_bind_axis(pad_idx, 3, 0, 0, 0, 0x3c0000, 0);
            level_bind_digital_axis(pad_idx, 0, 0x1000, 0x4000, 0x10, 0, LEVEL_MOVEMENT_GAIN, 0, 1);
            level_bind_digital_axis(pad_idx, 1, 0x8000, 0x2000, 0x10, 0, LEVEL_MOVEMENT_GAIN, 0, 1);
            level_bind_digital_axis(pad_idx, 2, 0x1000, 0x4000, 0x10, 1, 0x3c0000, config, 1);
            last_negative_button = 0x8000;
            last_positive_button = 0x2000;
            last_modifier = 0x10;
            last_mode = 1;
        LAB_80076fdc:
            level_bind_digital_axis(pad_idx, 3, last_negative_button, last_positive_button, last_modifier, last_mode, 0x3c0000, 0, 1);
            level_reset_digital_axis(pad_idx, 0, 0x200000);
            level_reset_digital_axis(pad_idx, 1, 0x200000);
            level_reset_digital_axis(pad_idx, 2, 0x20000);
            level_reset_digital_axis(pad_idx, 3, 0x20000);
            level_set_control_mode(pad_idx, 1);
            level_input.ports[pad_idx].modified_axes = 1;
            return 0;
        }
        if (mapping < 4)
        {
            if (mapping == 1)
            {
                level_bind_action(pad_idx, 0, 0x40, 0);
                level_bind_action(pad_idx, 1, 0x10, 0);
                level_bind_action(pad_idx, 2, 0x20, 0);
                level_bind_action(pad_idx, 3, 1, 0);
                level_bind_action(pad_idx, 4, 0x80, 0);
                level_bind_action(pad_idx, 5, 0x80, 0);
                level_bind_action(pad_idx, 6, 0x800, 0);
                level_bind_action(pad_idx, 7, 0x200, 0);
                level_bind_action(pad_idx, 8, 2, 0);
                level_bind_axis(pad_idx, 0, 3, 0, 0, LEVEL_MOVEMENT_GAIN, 0);
                level_bind_axis(pad_idx, 1, 0, 0, 0, LEVEL_MOVEMENT_GAIN, 0);
                level_bind_axis(pad_idx, 2, 1, 0, 0, 0x3c0000, config);
                level_bind_axis(pad_idx, 3, 2, 0, 0, 0x3c0000, 0);
                level_bind_digital_axis(pad_idx, 0, 0x1000, 0x4000, 0x10, 0, LEVEL_MOVEMENT_GAIN, 0, 1);
                level_bind_digital_axis(pad_idx, 1, 4, 8, 0, 0, LEVEL_MOVEMENT_GAIN, 0, 1);
                level_bind_digital_axis(pad_idx, 2, 0x1000, 0x4000, 0x10, 1, 0x3c0000, config, 1);
                level_bind_digital_axis(pad_idx, 3, 0x8000, 0x2000, 0, 0, 0x3c0000, 0, 1);
                level_reset_digital_axis(pad_idx, 0, 0x200000);
                level_reset_digital_axis(pad_idx, 1, 0x200000);
                level_reset_digital_axis(pad_idx, 2, 0x20000);
                level_reset_digital_axis(pad_idx, 3, 0x20000);
                level_set_control_mode(pad_idx, 1);
                level_input.ports[pad_idx].modified_axes = 1;
                return 0;
            }
            if (1 < mapping)
            {
                level_bind_action(pad_idx, 0, 2, 0);
                level_bind_action(pad_idx, 1, 4, 0);
                level_bind_action(pad_idx, 2, 0x40, 0);
                level_bind_action(pad_idx, 3, 0x400, 0);
                level_bind_action(pad_idx, 4, 8, 0);
                level_bind_action(pad_idx, 5, 8, 0);
                level_bind_action(pad_idx, 6, 0x800, 0);
                level_bind_action(pad_idx, 7, 0x80, 0);
                level_bind_action(pad_idx, 8, 1, 0);
                level_bind_axis(pad_idx, 0, 3, 0, 0, LEVEL_MOVEMENT_GAIN, 0);
                level_bind_axis(pad_idx, 1, 0, 0, 0, LEVEL_MOVEMENT_GAIN, 0);
                level_bind_axis(pad_idx, 2, 1, 0, 0, 0x3c0000, config);
                level_bind_axis(pad_idx, 3, 2, 0, 0, 0x3c0000, 0);
                level_bind_digital_axis(pad_idx, 0, 0x1000, 0x4000, 0x20, 0, LEVEL_MOVEMENT_GAIN, 0, 1);
                level_bind_digital_axis(pad_idx, 1, 0x8000, 0x2000, 0x20, 1, LEVEL_MOVEMENT_GAIN, 0, 1);
                level_bind_digital_axis(pad_idx, 2, 0x1000, 0x4000, 0x20, 1, 0x3c0000, config, 1);
                level_bind_digital_axis(pad_idx, 3, 0x8000, 0x2000, 0x20, 0, 0x3c0000, 0, 1);
                level_reset_digital_axis(pad_idx, 0, 0x200000);
                level_reset_digital_axis(pad_idx, 1, 0x200000);
                level_reset_digital_axis(pad_idx, 2, 0x20000);
                level_reset_digital_axis(pad_idx, 3, 0x20000);
                level_set_control_mode(pad_idx, 1);
                level_input.ports[pad_idx].modified_axes = 1;
                return 0;
            }
            level_bind_action(pad_idx, 0, 2, 0);
            level_bind_action(pad_idx, 1, 4, 0);
            level_bind_action(pad_idx, 2, 0x40, 0);
            level_bind_action(pad_idx, 3, 1, 0);
            level_bind_action(pad_idx, 4, 8, 0);
            level_bind_action(pad_idx, 5, 8, 0);
            level_bind_action(pad_idx, 6, 0x800, 0);
            level_bind_action(pad_idx, 7, 0x400, 0);
            level_bind_action(pad_idx, 8, 0x200, 0);
            level_bind_axis(pad_idx, 0, 3, 0, 0, LEVEL_MOVEMENT_GAIN, 0);
            level_bind_axis(pad_idx, 1, 2, 0, 0, LEVEL_MOVEMENT_GAIN, 0);
            level_bind_axis(pad_idx, 2, 1, 0, 0, 0x3c0000, config);
            level_bind_axis(pad_idx, 3, 0, 0, 0, 0x3c0000, 0);
            level_bind_digital_axis(pad_idx, 0, 0x1000, 0x4000, 0x10, 0, LEVEL_MOVEMENT_GAIN, 0, 1);
            level_bind_digital_axis(pad_idx, 1, 0x8000, 0x2000, 0x10, 0, LEVEL_MOVEMENT_GAIN, 0, 1);
            level_bind_digital_axis(pad_idx, 2, 0x1000, 0x4000, 0x10, 1, 0x3c0000, config, 1);
            level_bind_digital_axis(pad_idx, 3, 0x8000, 0x2000, 0x10, 1, 0x3c0000, 0, 1);
            level_reset_digital_axis(pad_idx, 0, 0x200000);
            level_reset_digital_axis(pad_idx, 1, 0x200000);
            level_reset_digital_axis(pad_idx, 2, 0x20000);
            level_reset_digital_axis(pad_idx, 3, 0x20000);
            level_set_control_mode(pad_idx, 1);
        LAB_80076760:
            level_input.ports[pad_idx].modified_axes = 0;
            return 0;
        }
        if (mapping == 5)
        {
            level_bind_action(pad_idx, 0, 0x40, 0);
            level_bind_action(pad_idx, 1, 0x10, 0);
            level_bind_action(pad_idx, 2, 0x20, 0);
            level_bind_action(pad_idx, 3, 1, 2);
            level_bind_action(pad_idx, 4, 0x80, 0);
            level_bind_action(pad_idx, 5, 0x80, 0);
            level_bind_action(pad_idx, 6, 0x800, 0);
            level_bind_action(pad_idx, 7, 3, 0);
            level_bind_action(pad_idx, 8, 2, 0);
            level_bind_axis(pad_idx, 0, 3, 0, 0, LEVEL_MOVEMENT_GAIN, 0);
            level_bind_axis(pad_idx, 1, 2, 0, 0, LEVEL_MOVEMENT_GAIN, 0);
            level_bind_axis(pad_idx, 2, 1, 0, 0, 0x680000, config);
            level_bind_axis(pad_idx, 3, 0, 0, 0, 0x280000, 0);
            level_bind_digital_axis(pad_idx, 0, 0x1000, 0x4000, 2, 0, LEVEL_MOVEMENT_GAIN, 0, 1);
            level_bind_digital_axis(pad_idx, 1, 4, 8, 0, 1, LEVEL_MOVEMENT_GAIN, 0, 1);
            level_bind_digital_axis(pad_idx, 2, 0x1000, 0x4000, 2, 1, 0x3c0000, config, 1);
            level_bind_digital_axis(pad_idx, 3, 0x8000, 0x2000, 0, 1, 0x3c0000, 0, 1);
            level_reset_digital_axis(pad_idx, 0, 0x200000);
            level_reset_digital_axis(pad_idx, 1, 0x200000);
            level_reset_digital_axis(pad_idx, 2, 0x20000);
            level_reset_digital_axis(pad_idx, 3, 0x20000);
            level_set_control_mode(pad_idx, 2);
            goto LAB_80076760;
        }
        if (mapping < 5)
        {
            level_bind_action(pad_idx, 0, 0x80, 0);
            level_bind_action(pad_idx, 1, 0x20, 0);
            level_bind_action(pad_idx, 2, 0x10, 0);
            level_bind_action(pad_idx, 3, 1, 0);
            level_bind_action(pad_idx, 4, 0x40, 0);
            level_bind_action(pad_idx, 5, 0x40, 0);
            level_bind_action(pad_idx, 6, 0x800, 0);
            level_bind_action(pad_idx, 7, 0x400, 0);
            level_bind_action(pad_idx, 8, 2, 0);
            level_bind_axis(pad_idx, 0, 3, 0, 0, LEVEL_MOVEMENT_GAIN, 0);
            level_bind_axis(pad_idx, 1, 2, 0, 0, LEVEL_MOVEMENT_GAIN, 0);
            level_bind_axis(pad_idx, 2, 1, 0, 0, 0x3c0000, config);
            level_bind_axis(pad_idx, 3, 0, 0, 0, 0x3c0000, 0);
            level_bind_digital_axis(pad_idx, 0, 0x1000, 0x4000, 0x40, 0, LEVEL_MOVEMENT_GAIN, 0, 1);
            level_bind_digital_axis(pad_idx, 1, 0x8000, 0x2000, 0, 0, LEVEL_MOVEMENT_GAIN, 0, 1);
            level_bind_digital_axis(pad_idx, 2, 0x1000, 0x4000, 0x40, 1, 0x3c0000, config, 1);
            last_negative_button = 4;
            last_positive_button = 8;
            last_modifier = 0;
            last_mode = 0;
            goto LAB_80076fdc;
        }
        if (mapping != 0xffffffff)
        {
            return 0;
        }
        mapping = 3;
        if (level_input.ports[pad_idx].analog == 0)
        {
            mapping = 2;
            config = 0;
        }
        else
        {
            config = 0;
        }
    } while (1);
}

static void level_bind_action(uint32 pad_idx, uint32 slot, uint32 buttons, uint32 mode)
{
    FUNCTION_MARKER(0x800756D8, "LEVEL.BIN");
    LEVEL_ACTION *binding = &level_input.ports[pad_idx].actions[slot];
    binding->required = buttons;
    binding->excluded = mode;
}

static void level_reset_digital_axis(uint32 pad_idx, uint32 slot, uint32 scale)
{
    FUNCTION_MARKER(0x800759A4, "LEVEL.BIN");
    LEVEL_DIGITAL_AXIS *binding = &level_input.ports[pad_idx].digital[slot];
    binding->value = 0;
    binding->acceleration = scale;
    binding->speed = 0;
}

static void level_set_control_mode(uint32 pad_idx, uint32 mode)
{
    FUNCTION_MARKER(0x80076094, "LEVEL.BIN");
    level_input.ports[pad_idx].control_mode = mode;
}

static void level_reset_axes(uint32 pad_idx)
{
    FUNCTION_MARKER(0x80076118, "LEVEL.BIN");
    for (uint32 src = 0; src < 4; ++src)
    {
        level_reset_axis(pad_idx, src);
    }
}

static void level_reset_axis(uint32 pad_idx, uint32 slot)
{
    FUNCTION_MARKER(0x800760C8, "LEVEL.BIN");
    level_input.ports[pad_idx].calibration[slot] = (AXIS_CALIBRATION){
        0, 0xFF, 0x5B, {0x5B, 0x5B}
    };
    level_refresh_axis_calibration(pad_idx, slot);
}

static void level_refresh_axis_calibration(uint32 pad_idx, uint32 slot)
{
    FUNCTION_MARKER(0x80076160, "LEVEL.BIN");
    LEVEL_PAD *pad = &level_input.ports[pad_idx];
    for (uint32 idx = 0; idx < 4; ++idx)
    {
        LEVEL_ANALOG_AXIS *axis = &pad->bindings[idx];
        if (axis->src == slot)
        {
            axis->calibration = pad->calibration[slot];
            level_set_axis_gain(pad_idx, idx, axis->gain, 1);
        }
    }
}

void level_set_digital_gain(uint32 pad_idx, uint32 slot, uint32 scale, uint32 mode)
{
    FUNCTION_MARKER(0x800758B4, "LEVEL.BIN");
    LEVEL_DIGITAL_AXIS *binding = &level_input.ports[pad_idx].digital[slot];
    if (mode == 2)
        scale = binding->base_gain;
    else if (mode == 3)
        scale *= binding->base_gain;
    else if (mode == 4)
        scale = (sint32)binding->base_gain >> (scale & 31);
    else if (mode == 5)
        scale = binding->base_gain << (scale & 31);
    if (binding->inverted)
    {
        binding->negative_value = scale;
        binding->positive_value = 0 - scale;
    }
    else
    {
        binding->negative_value = 0 - scale;
        binding->positive_value = scale;
    }
    if (!mode)
        binding->base_gain = scale;
    binding->gain = scale;
}

static void level_bind_digital_axis(uint32 pad_idx, uint32 slot, uint32 negative_button, uint32 positive_button, uint32 modifier, uint32 mode, uint32 scale, uint32 invert, uint32 enabled)
{
    FUNCTION_MARKER(0x80075810, "LEVEL.BIN");
    LEVEL_DIGITAL_AXIS *binding = &level_input.ports[pad_idx].digital[slot];
    binding->positive_button = positive_button;
    binding->negative_button = negative_button;
    binding->modifier = modifier;
    binding->modifier_mode = mode;
    binding->inverted = invert;
    level_set_digital_gain(pad_idx, slot, scale, 0);
    if (enabled)
    {
        binding->acceleration = 0x200000;
        binding->speed = 0;
        binding->flags = 2;
    }
}

uint32 level_get_control_mode(uint32 pad_idx)
{
    if (modern_active)
        return 1;
    FUNCTION_MARKER(0x800760AC, "LEVEL.BIN");
    return level_input.ports[pad_idx].control_mode;
}

uint32 level_digital_gain(uint32 pad_idx, uint32 axis)
{
    FUNCTION_MARKER(0x800759EC, "LEVEL.BIN");
    return level_input.ports[pad_idx].digital[axis].gain;
}

uint32 level_read_axis(uint32 pad_idx, uint32 axis, uint32 gated)
{
    if (modern_active)
        return 0;
    FUNCTION_MARKER(0x80075FB4, "LEVEL.BIN");
    const LEVEL_ANALOG_AXIS *binding = &level_input.ports[pad_idx].bindings[axis];
    return level_evaluate_axis(pad_idx, binding, binding->src, gated);
}

uint32 level_read_modified_axis(uint32 pad_idx, uint32 axis, uint32 modifier, uint32 enabled)
{
    if (modern_active)
        return 0;
    FUNCTION_MARKER(0x80076008, "LEVEL.BIN");
    const LEVEL_PAD *pad = &level_input.ports[pad_idx];
    if (!pad->modified_axes)
        return 0;
    return level_evaluate_axis(pad_idx, &pad->bindings[modifier], pad->bindings[axis].src, enabled);
}

uint32 level_read_digital_axis(uint32 pad_idx, uint32 axis, uint32 gated)
{
    if (modern_active)
        return modern_axis(pad_idx, axis);
    uint32 modifier, buttons, flags, speed, limit, axis_value;
    sint32 dir = 0;
    FUNCTION_MARKER(0x80075A30, "LEVEL.BIN");
    LEVEL_DIGITAL_AXIS *binding = &level_input.ports[pad_idx].digital[axis];
    modifier = gated ? binding->modifier : 0;
    if (!modifier || level_check_buttons(pad_idx, modifier, 0, binding->modifier_mode == 0))
    {
        buttons = level_input.ports[pad_idx].buttons;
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

uint32 level_action_held(uint32 pad_idx, uint32 action)
{
    if (modern_active)
        return modern_action(pad_idx, action, 0);
    FUNCTION_MARKER(0x8007570C, "LEVEL.BIN");
    const LEVEL_PAD *pad = &level_input.ports[pad_idx];
    const LEVEL_ACTION *binding = &pad->actions[action];
    uint32 buttons = pad->buttons;
    if ((buttons & binding->required) != binding->required)
        return 0;
    return !binding->excluded || (buttons & binding->excluded) != binding->excluded;
}

uint32 level_action_pressed(uint32 pad_idx, uint32 action)
{
    if (modern_active)
        return modern_action(pad_idx, action, 1);
    FUNCTION_MARKER(0x80075778, "LEVEL.BIN");
    const LEVEL_PAD *pad = &level_input.ports[pad_idx];
    const LEVEL_ACTION *binding = &pad->actions[action];
    uint32 buttons = pad->buttons;
    if ((buttons & binding->required) != binding->required || (pad->prev_buttons & binding->required) == binding->required)
        return 0;
    return !binding->excluded || (buttons & binding->excluded) != binding->excluded;
}

void level_set_axis_gain(uint32 pad_idx, uint32 slot, uint32 scale, uint32 mode)
{
    FUNCTION_MARKER(0x80075D1C, "LEVEL.BIN");
    LEVEL_ANALOG_AXIS *binding = &level_input.ports[pad_idx].bindings[slot];
    const AXIS_CALIBRATION *range = &binding->calibration;
    uint32 below = range->threshold - range->minimum & 255;
    uint32 above = range->maximum - range->threshold & 255;
    switch (mode)
    {
        case 2:
            scale = binding->base_gain;
            break;
        case 3:
            scale *= binding->base_gain;
            break;
        case 4:
            scale = (sint32)binding->base_gain >> (scale & 31);
            break;
        case 5:
            scale = binding->base_gain << (scale & 31);
            break;
        default:
            break;
    }
    binding->negative_scale = 32767 / (below ? below : 1);
    binding->positive_scale = 32767 / (above ? above : 1);
    if (!mode)
        binding->base_gain = scale;
    binding->gain = scale;
}

static void level_bind_axis(uint32 pad_idx, uint32 slot, uint32 src, uint32 mask, uint32 mode, uint32 gain, uint32 inverted)
{
    FUNCTION_MARKER(0x80075C6C, "LEVEL.BIN");
    LEVEL_ANALOG_AXIS *binding = &level_input.ports[pad_idx].bindings[slot];
    binding->src = src;
    binding->button_mask = mask;
    binding->button_mode = mode;
    binding->calibration = level_input.ports[pad_idx].calibration[src];
    binding->inverted = inverted;
    level_set_axis_gain(pad_idx, slot, gain, 0);
}

void level_configure_pad(uint32 player, uint32 pad_idx)
{
    uint32 mode, cfg, invert, sensitivity, flags;
    const char *diagnostic;
    FUNCTION_MARKER(0x8007A050, "LEVEL.BIN");
    if ((level_input.ports[pad_idx].buttons & 0x101F) == 0x101F)
        registered_actor_slot(player)->player.flags = registered_actor_slot(player)->player.flags | 0x10000000;
    if ((level_input.ports[pad_idx].buttons & 0x404F) == 0x404F)
        registered_actor_slot(player)->player.flags = registered_actor_slot(player)->player.flags | 0x20000000;
    if (registered_actor_slot(player)->player.control_delay)
    {
        registered_actor_slot(player)->motion.vel.wrap.x = 0;
        registered_actor_slot(player)->motion.vel.wrap.y = 0;
        registered_actor_slot(player)->motion.vel.wrap.z = 0;
        registered_actor_slot(player)->motion.speed = 0;
        registered_actor_slot(player)->player.control_delay = registered_actor_slot(player)->player.control_delay - 1;
        return;
    }
    registered_actor_slot(player)->player.analog_mode = (sint8)level_input.ports[pad_idx].analog;
    if (pad_idx)
    {
        mode = game_settings.controls[1].layout;
        cfg = game_settings.controls[1].invert_y;
        invert = game_settings.controls[1].auto_center;
        sensitivity = game_settings.controls[1].zoom;
    }
    else
    {
        mode = game_settings.controls[0].layout;
        cfg = game_settings.controls[0].invert_y;
        invert = game_settings.controls[0].auto_center;
        sensitivity = game_settings.controls[0].zoom;
    }
    if (sensitivity)
    {
        registered_actor_slot(player)->player.sight.limit_x = (uint16)0xD0;
        registered_actor_slot(player)->player.sight.limit_y = (uint16)0x56;
        flags = registered_actor_slot(player)->player.flags | 0x400000;
    }
    else
    {
        registered_actor_slot(player)->player.sight.limit_x = (uint16)0x40;
        flags = registered_actor_slot(player)->player.flags;
        registered_actor_slot(player)->player.sight.limit_y = (uint16)0x1E;
        flags &= 0xFFBFFFFF;
    }
    registered_actor_slot(player)->player.flags = flags;
    flags = registered_actor_slot(player)->player.flags;
    registered_actor_slot(player)->player.flags = invert ? flags & 0xFFF7FFFF : flags | 0x80000;
    if (mode != 1 && mode != 2 && mode != 3 && mode != 4)
        mode = 0;
    if (!registered_actor_slot(player)->player.analog_mode)
    {
        level_apply_control_layout(pad_idx, 5, cfg);
        level_reset_axes(pad_idx);
        diagnostic = "Switched to DIGITAL mode!\n";
    }
    else
    {
        level_apply_control_layout(pad_idx, mode, cfg);
        level_reset_axes(pad_idx);
        diagnostic = "Switched to ANALOG mode!\n";
    }
    log_message(diagnostic);
    registered_actor_slot(player)->player.control_delay = 30;
    registered_actor_slot(player)->player.flags = registered_actor_slot(player)->player.flags & 0xFFFFFFEF;
    flags = registered_actor_slot(player)->player.flags;
    level_stand_player(player, (sint32)pad_idx);
    if (flags & 2)
        level_crouch_player(player, pad_idx);
}

void level_print_control_layouts(void)
{
    static const char *const layouts[2][5] = {
        {"Using ANALOG1 for Player 1", "Using ANALOG2 for Player 1", "Using ANALOG3 for Player 1", "Using ANALOG4 for Player 1", "Using ANALOG5 for Player 1"},
        {"Using ANALOG1 for Player 2", "Using ANALOG2 for Player 2", "Using ANALOG3 for Player 2", "Using ANALOG4 for Player 2", "Using ANALOG5 for Player 2"},
    };
    uint32 port;
    FUNCTION_MARKER(0x8007B780, "LEVEL.BIN");
    for (port = 0; port < 2; ++port)
    {
        uint32 layout = game_settings.controls[port].layout;
        printf("%s", layouts[port][layout >= 1 && layout <= 4 ? layout : 0]);
        printf("%s", game_settings.controls[port].invert_y ? " Y Axis inverted\n" : " Y Axis normal\n");
    }
}
