#include "batch.h"

/* shell uniform selection callbacks, original mips and ghidra reviewed */
UNIFORM_CHOICE uniform_choices[2];

void uniform_menu_apply_unlocks(SHELL_GROUP *group)
{
    SHELL_IMAGE *item = group->first_image;
    uint32 index = 0, hidden;
    FUNCTION_MARKER(0x8005ACA4, "SHELL.BIN");
    while (item != 0) {
        hidden = (player_progress.characters & (1u << (index & 31))) == 0;
        item->disabled = hidden;
        item->hidden = hidden;
        item = item->next;
        ++index;
    }
    item = group->image;
    if (item->disabled == 1) {
        for (item = group->last_image; item != 0; item = item->previous) {
            if (item->disabled == 0) group->image = item;
        }
    }
}

void uniform_menu_enter(SCREEN_STATE *screen)
{
    SHELL_GROUP *group;
    SHELL_IMAGE *object, *image;
    uint32 player;
    sint32 choice;
    FUNCTION_MARKER(0x8005A99C, "SHELL.BIN");
    shell_load_screen_resource(screen, "data\\scr2\\munif.rsc", 0);
    for (player = 0; player < 2; ++player) {
        group = shell_find_group(screen, player == 0 ? "m_uniform_player1" : "m_uniform_player2");
        object = group->single_image;
        group->highlight = 1;
        object->color.duration = 10;
        choice = (sint32)shell_session.uniform[player != 0];
        image = shell_find_image(group, choice);
        group->image = image;
        uniform_menu_apply_unlocks(group);
    }
    uniform_choices[0] = (UNIFORM_CHOICE){0};
    uniform_choices[1] = (UNIFORM_CHOICE){0};
}

void uniform_menu_leave(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x8005AD4C, "SHELL.BIN");
    shell_release_screen_resources(screen);
}

void uniform_menu_release(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x8005AD70, "SHELL.BIN");
    uniform_menu_leave(screen);
}

void uniform_menu_draw(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x8005BE70, "SHELL.BIN");
    shell_draw_screen(screen, 0);
}
