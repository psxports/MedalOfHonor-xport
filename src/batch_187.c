#include "batch.h"

uint32 mission_menu_input(SCREEN_STATE *screen)
{
    uint32 enabled, primary, alternate = 0, confirm;
    FUNCTION_MARKER(0x80051A74, "SHELL.BIN");
    enabled = screen_transition.input_enabled;
    if (!enabled) return 0;
    primary = shell_consume_button(0x16) & 255;
    if (primary)
        confirm = 1;
    else if (shell_consume_button(0x1E) & 255)
        confirm = 1;
    else
    {
        alternate = shell_consume_button(0x18) & 255;
        if (alternate)
            confirm = 1;
        else
            confirm = shell_consume_button(0x20) & 255;
    }
    if (confirm)
    {
        if (mission_menu.choosing_mission)
        {
            shell_play_sample(6);
            mission_menu.choosing_mission = 0;
            return 7;
        }
        if (primary || alternate)
        {
            shell_play_sample(6);
            return 5;
        }
        shell_play_sample(0x17);
        return 0;
    }
    if (shell_consume_button(6) & 255)
    {
        shell_play_sample(7);
        if (mission_menu.choosing_mission) return 2;
        mission_menu.choosing_mission = 1;
        return 6;
    }
    if ((shell_consume_button(0) & 255) ||
        (shell_consume_button(0x10) & 255) ||
        (shell_consume_button(2) & 255) ||
        (shell_consume_button(0x0E) & 255))
    {
        shell_play_sample(5);
        return 3;
    }
    if ((shell_consume_button(1) & 255) ||
        (shell_consume_button(0x11) & 255) ||
        (shell_consume_button(3) & 255) ||
        (shell_consume_button(0x0F) & 255))
    {
        shell_play_sample(5);
        return 4;
    }
    return 0;
}
