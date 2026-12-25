#include "batch.h"
#include "game_draft_signatures.h"
#include "game_shell_signatures.h"
#include "xport_trace.h"
#include "psx.h"
#include "psx_gpu.h"
#include <stdlib.h>

/* Native PsyQ adapters for the shell frame submission */
uint32 native_draw_sync(uint32 mode)
{
    return (uint32)DrawSync((sint32)mode);
}

uint32 native_put_draw_env(uint32 guest_environment)
{
    return sub_80017348(guest_environment);
}

uint32 native_put_disp_env(uint32 guest_environment)
{
#if defined(AP_WEB)
    native_music_frame();
#endif
    return sub_80017408(guest_environment);
}

uint32 native_put_scanout_disp_env(uint32 guest_environment)
{
    GpuDisplayTiming timing;
    PSX_RECT visible;
    uint32 result = native_put_disp_env(guest_environment);
    /* both viewports share the accepted full display range */
    if (gpu_get_display_timing(&timing) && gpu_get_scanout_rect(&visible)) {
        sint32 rows = timing.vertical_end - timing.vertical_start;
        if (timing.mode & 4) rows *= 2;
        gpu_set_display(r_s16(guest_environment), r_s16(guest_environment + 2), visible.w, rows);
    }
    return result;
}

uint32 native_draw_otag(uint32 guest_ordering_table)
{
    /* RAM pointers retain guest addresses in the linked packet tags */
    DrawOTag((uint32 *)draft_guest_pointer(guest_ordering_table, sizeof(uint32)));
    /* TODO Original queue result is unspecified to the shell caller */
    return 0u;
}

void briefing_draw(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x8003FA7Cu, "SHELL.BIN");
    shell_draw_screen(screen, 0u);
}

uint32 briefing_input(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x8003FAA0u, "SHELL.BIN");
    if (!screen_transition.input_enabled) return 0u;
    if (shell_consume_button(6u) & 255u)
    {
        if (screen->selected->previous)
        {
            shell_play_sample(5u);
            return 5u;
        }
        shell_play_sample(7u);
        return 6u;
    }
    if (shell_consume_button(12u) & 255u)
    {
        shell_play_sample(6u);
        return 2u;
    }
    if (shell_consume_button(7u) & 255u)
    {
        shell_play_sample(5u);
        return 3u;
    }
    if ((shell_consume_button(2u) & 255u) || (shell_consume_button(14u) & 255u)) return 5u;
    if ((shell_consume_button(3u) & 255u) || (shell_consume_button(15u) & 255u)) return 4u;
    return 0u;
}


uint32 native_draw_sync_callback(uint32 callback)
{
    return sub_80016D40(callback);
}
