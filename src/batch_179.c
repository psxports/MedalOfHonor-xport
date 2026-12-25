#include "batch.h"

/* full shell MIPS and Ghidra baseline: 347 words */
void postmission_evaluation_event(SCREEN_STATE *screen, uint32 event)
{
    uint8 active;
    FUNCTION_MARKER(0x8007452C, "SHELL.BIN");
    active = screen_transition.complete;
    if (active == 0)
        return;
    if (screen_transition.direction == 2)
    {
        SCREEN_STATE *next;
        uint8 classification;
        screen->leave = 1;
        if (screen->back_requested != 0 || shell_session.mode == 3)
        {
            next = shell_find_screen("m_title");
            shell_screens.active = next;
            return;
        }
        classification = movie_route.medals;
        if (classification == 0)
        {
            SHELL_GROUP *selected = screen->selected;
            next = selected->target;
            shell_screens.active = next;
            return;
        }
        if (classification == 2)
            next = shell_find_screen("m_movie_mov_medal");
        else
            next = shell_find_screen("m_movie_moh_medal");
        shell_screens.active = next;
        movie_route.from_gallery = 0;
        return;
    }
    if (event == 2)
    {
        shell_fade_out();
        return;
    }
    if (event == 7)
    {
        screen->back_requested = 1;
        shell_fade_out();
        return;
    }
    if (event == 3)
        shell_move_selection(screen, 0);
    else if (event == 4)
        shell_move_selection(screen, 1);
}

/* full shell MIPS and Ghidra baseline: 13 words */
void postmission_evaluation_draw(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x80074A98, "SHELL.BIN");
    postmission_submit_stat_packets(screen);
    shell_draw_screen(screen, 0);
}

/* full shell MIPS and Ghidra baseline: 65 words */
void postmission_submit_stat_packets(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x80074ACC, "SHELL.BIN");
    shell_submit_stat_grid(screen->statistics);
}

/* full shell MIPS and Ghidra baseline: 83 words */
uint32 postmission_evaluation_input(SCREEN_STATE *screen)
{
    sint32 sample = 6;
    FUNCTION_MARKER(0x80074BD0, "SHELL.BIN");
    if (screen_transition.input_enabled == 0)
        return 0;
    if ((shell_consume_button(12) & 255) == 0)
    {
        if ((shell_consume_button(7) & 255) == 0)
        {
            if ((shell_consume_button(6) & 255) == 0)
                return 0;
            sample = 7;
        }
    }
    shell_play_sample(sample);
    return 2;
}
