#include "callbacks.h"
#include "lan.h"
#include "online.h"
#include "controls.h"

#include "diagnostics.h"
#include "hd.h"
#include "hud.h"
#include "psx_gpu.h"
#include "render.h"
#include "sound.h"

LEVEL_TIMING level_timing;

void clear_interrupt_callback(uint32 idx)
{
    PsxInterruptCallback prev;
    FUNCTION_MARKER(0x8001CAA8, "SLUS_009.74");
#if !defined(XPORT_NATIVE_CALLBACK_BOOTSTRAP) || !XPORT_NATIVE_CALLBACK_BOOTSTRAP
    runtime_error("IRQ callback requires native bootstrap profile", idx);
#endif
    if (!psx_callback_driver.initialized || idx >= 11)
        runtime_error("Invalid IRQ callback registration", idx);
    if (idx == 9)
    {
        sound_set_irq_callback(NULL);
        return;
    }
    prev = InterruptCallback((sint32)idx, NULL);
    if (prev && prev != trapIntrVSync)
    {
        InterruptCallback((sint32)idx, prev);
        runtime_error("Unknown previous interrupt callback", idx);
    }
}

void reset_game_callbacks(void)
{
    FUNCTION_MARKER(0x8001CA78, "SLUS_009.74");
    ResetCallback();
}

void stop_game_callbacks(void)
{
    FUNCTION_MARKER(0x8001CB6C, "SLUS_009.74");
    stopIntr();
}

enum
{
    STEP_BUDGET = 4,
    STALL_STEPS = 8
};

void present_game_frame(void)
{
    gpu_frame_end();
    if (hd_present())
        return;
    if (!gpu_present())
        runtime_error("Frame presentation failed", 0);
    xport_present_complete();
}

uint32 begin_game_frame(uint64 *cursor)
{
    gpu_frame_begin();
    psx_native_poll_events();
    uint64 now = xport_frame();
    /* discard suspension debt and keep ordinary fractional steps */
    if (now < *cursor || now - *cursor > STALL_STEPS * FIELDS_PER_STEP)
        *cursor = now;
    uint64 due = (now - *cursor) / FIELDS_PER_STEP;
    if (due)
        hd_select();
    return due > STEP_BUDGET ? STEP_BUDGET : (uint32)due;
}

void run_level_frames(void (*step)(void))
{
    uint64 cursor = xport_frame();
    hd_reset_views();
    while (!(level_disp.scene_flags & 0xF7))
    {
        online_poll();
        modern_capture(!level_pause.active && !online_paused());
        uint64 before = cursor;
        uint32 due = begin_game_frame(&cursor);
        if (!due && level_pause.active)
            hd_replay_pause();
        if (before != cursor)
            hd_freeze_views();
        for (uint32 i = 0; i < due; ++i)
        {
            uint32 paused = level_pause.active;
            if (lan_active() && !lan_step())
            {
                level_disp.scene_flags |= 0x40;
                break;
            }
            modern_sample(paused);
            step();
            cursor += FIELDS_PER_STEP;
            if (level_disp.scene_flags & 0xF7)
                break;
            if (paused != level_pause.active)
            {
                modern_capture(!level_pause.active);
                cursor = xport_frame();
                hd_freeze_views();
                break;
            }
        }
        uint64 now;
        float fraction = xport_frame_fract(&now);
        float phase = now < cursor ? 0.0f : now - cursor >= FIELDS_PER_STEP ? 1.0f : ((float)(now - cursor) + fraction) / FIELDS_PER_STEP;
        hd_interpolate_views(level_pause.active ? 1.0f : phase);
        if (online_paused())
        {
            gpu_frame_end();
            online_pause_draw();
        }
        else
            present_game_frame();
    }
    modern_reset();
    if (!(level_disp.scene_flags & 0xF5))
        hd_leave_scene();
}
