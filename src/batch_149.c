#include "batch.h"

/* shell uniform events, original mips and ghidra reviewed */

void uniform_menu_event(SCREEN_STATE *screen, uint32 event)
{
    uint32 active = screen_transition.complete;
    SHELL_GROUP *group;
    SHELL_IMAGE *current, *object;
    uint32 player, current_id, other_id;
    const char *name;
    FUNCTION_MARKER(0x8005ADA0, "SHELL.BIN");
    if (active == 0) return;
    if (screen_transition.direction == 2) {
        group = screen->selected;
        screen->leave = 1;
        shell_screens.active = group->target;
        return;
    }
    if (event == 2) {
        shell_fade_out();
        return;
    }
    if (event >= 5 && event <= 8) {
        player = event < 7 ? 0 : 1;
        if (uniform_choices[player].confirmed == 0) {
            name = player == 0 ? "m_uniform_player1" : "m_uniform_player2";
            group = shell_find_group(screen, name);
            shell_cycle_image(group, event & 1, NULL);
            shell_play_sample(41);
        }
    }
    if (event == 9 || event == 10) {
        player = event == 9 ? 0 : 1;
        if (uniform_choices[player].confirmed == 0) {
            name = player == 0 ? "m_uniform_player1" : "m_uniform_player2";
            group = shell_find_group(screen, name);
            if (uniform_choices[1 - player].confirmed != 0) {
                current = group->image;
                current_id = current->index;
                other_id = uniform_choices[1 - player].character;
                if (current_id == other_id) {
                    shell_play_sample(23);
                    return;
                }
            }
            shell_play_sample(42);
            group->highlight = 0;
            uniform_choices[player].confirmed = 1;
            object = group->single_image;
            object->color.duration = 0xFFFFFFFF;
            current = group->image;
            uniform_choices[player].character = current->index;
        }
    }
    if (event == 11 || event == 12) {
        player = event == 11 ? 0 : 1;
        name = player == 0 ? "m_uniform_player1" : "m_uniform_player2";
        group = shell_find_group(screen, name);
        object = group->single_image;
        group->highlight = 1;
        uniform_choices[player].confirmed = 0;
        object->color.duration = 10;
        uniform_choices[player].character = 0;
        shell_play_sample(7);
    }
    if (uniform_choices[0].confirmed == 0) return;
    if (uniform_choices[1].confirmed == 0) return;
    shell_session.uniform[0] = uniform_choices[0].character;
    shell_session.uniform[1] = uniform_choices[1].character;
    shell_fade_out();
}
