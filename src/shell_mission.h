#ifndef MOH_SHELL_MISSION_H
#define MOH_SHELL_MISSION_H

#include "psx.h"
#include "game_types.h"
#include "shell_screens.h"

typedef struct
{
    uint8 launch, choosing_mission;
    uint32 mission, stage;
} MISSION_MENU;

extern MISSION_MENU mission_menu;

void mission_enter(SCREEN_STATE *scr);
void mission_leave(SCREEN_STATE *scr);
void mission_release(SCREEN_STATE *scr);
void mission_event(SCREEN_STATE *scr, uint32 event);
void mission_draw(SCREEN_STATE *scr);
uint32 mission_input(SCREEN_STATE *scr);
sint32 mission_create(void);
void briefing_release(SCREEN_STATE *scr);
void briefing_enter(SCREEN_STATE *scr);
void briefing_leave(SCREEN_STATE *scr);
void briefing_event(SCREEN_STATE *scr, uint32 event);
void briefing_draw(SCREEN_STATE *scr);
uint32 briefing_input(SCREEN_STATE *scr);
sint32 briefing_create(void);

#endif
