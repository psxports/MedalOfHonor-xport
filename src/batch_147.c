#include "batch.h"

/* shell multiplayer screen callbacks, original mips and ghidra reviewed */


void play_menu_enter(SCREEN_STATE *screen)
{
    PLAY_MENU *play = &screen->play;
    SHELL_IMAGE *item, *hidden_left, *hidden_right;
    uint32 index;
    FUNCTION_MARKER(0x80057DCC, "SHELL.BIN");
    shell_load_screen_resource(screen, "data\\scr1\\mplay.rsc", 0);
    item = shell_find_image(screen->layers[0], 3);
    play->frame = 0;
    play->ticks = 1;
    for (index = 0; index < 6; ++index) {
        play->images[index] = item;
        item = item->next;
    }
    hidden_left = shell_find_image(screen->layers[0], 10);
    hidden_right = shell_find_image(screen->layers[0], 9);
    hidden_left->hidden = 1;
    hidden_right->hidden = 1;
}

void play_menu_leave(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x80057F64, "SHELL.BIN");
    shell_release_screen_resources(screen);
}

void play_menu_release(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x80057F88, "SHELL.BIN");
    play_menu_leave(screen);
}

void play_menu_event(SCREEN_STATE *screen, uint32 event)
{
    SHELL_GROUP *group;
    FUNCTION_MARKER(0x80057FB8, "SHELL.BIN");
    if (screen_transition.complete == 0) return;
    if (screen_transition.direction == 2) {
        group = screen->selected;
        screen->leave = 1;
        if (group->index == 0) {
            shell_screens.exit_requested = 1;
            shell_prepare_level(2);
        } else {
            shell_screens.active = group->target;
        }
        return;
    }
    if (event == 2) {
        shell_fade_out();
        return;
    }
    if (event == 3 || event == 4) {
        shell_move_selection(screen, event != 3);
        return;
    }
    if (event != 5 && event != 6) return;
    group = screen->selected;
    shell_cycle_image(group, event == 5, NULL);
}

void play_menu_draw(SCREEN_STATE *screen)
{
    PLAY_MENU *play = &screen->play;
    SHELL_IMAGE *item;
    uint32 ticks, frame, index;
    FUNCTION_MARKER(0x800583A8, "SHELL.BIN");
    ticks = play->ticks - 1;
    play->ticks = ticks;
    if ((sint32)ticks < 0) {
        frame = play->frame;
        play->ticks = 1;
        ++frame;
        play->frame = frame;
        if ((sint32)frame >= 6) play->frame = 0;
    }
    for (index = 0; index < 6; ++index) {
        item = play->images[index];
        item->hidden = 1;
    }
    frame = play->frame;
    item = play->images[frame];
    item->hidden = 0;
    shell_draw_screen(screen, 0);
}
