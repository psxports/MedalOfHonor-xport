#ifndef MOH_SHELL_PLAY_H
#define MOH_SHELL_PLAY_H

#include "psx.h"
#include "game_types.h"

typedef struct
{
    SHELL_IMAGE *images[6];
    uint32 frame, ticks;
} PLAY_MENU;

void multiplayer_options_enter(SCREEN_STATE *scr);
void multiplayer_options_leave(SCREEN_STATE *scr);
void multiplayer_options_release(SCREEN_STATE *scr);
void multiplayer_options_draw(SCREEN_STATE *scr);
sint32 multiplayer_options_create(void);
void multiplayer_options_event(SCREEN_STATE *scr, uint32 event);
uint32 multiplayer_options_input(SCREEN_STATE *scr);
void play_enter(SCREEN_STATE *scr);
void play_leave(SCREEN_STATE *scr);
void play_release(SCREEN_STATE *scr);
void play_event(SCREEN_STATE *scr, uint32 event);
void play_draw(SCREEN_STATE *scr);
uint32 play_input(SCREEN_STATE *scr);
sint32 play_create(void);

#endif
