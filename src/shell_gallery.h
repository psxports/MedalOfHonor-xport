#ifndef MOH_SHELL_GALLERY_H
#define MOH_SHELL_GALLERY_H

#include "psx.h"
#include "game_types.h"
#include "shell_screens.h"

typedef struct
{
    uint8 confirmed;
    uint32 character;
} UNIFORM_CHOICE;

typedef struct
{
    uint32 mission, page;
    uint32 bonus_mode, bonus_page;
} SLIDE_MENU;

extern UNIFORM_CHOICE uniform_choices[2];

void gallery_enter(SCREEN_STATE *scr);
void gallery_leave(SCREEN_STATE *scr);
void gallery_release(SCREEN_STATE *scr);
void gallery_event(SCREEN_STATE *scr, uint32 event);
void gallery_draw(SCREEN_STATE *scr);
uint32 gallery_input(SCREEN_STATE *scr);
sint32 gallery_create(void);
void slide_leave(SCREEN_STATE *scr);
void slide_release(SCREEN_STATE *scr);
void slide_event(SCREEN_STATE *scr, uint32 event);
void slide_draw(SCREEN_STATE *scr);
void shell_load_slide(SCREEN_STATE *scr, const char *prefix, sint32 chapter, sint32 page);
void slide_enter(SCREEN_STATE *scr);
uint32 slide_input(SCREEN_STATE *scr);
sint32 slide_create(void);
void uniform_enter(SCREEN_STATE *scr);
void uniform_leave(SCREEN_STATE *scr);
void uniform_release(SCREEN_STATE *scr);
void uniform_draw(SCREEN_STATE *scr);
void uniform_event(SCREEN_STATE *scr, uint32 event);
uint32 uniform_input(SCREEN_STATE *scr);
sint32 uniform_create(void);
void commendation_enter(SCREEN_STATE *scr);
void commendation_leave(SCREEN_STATE *scr);
void commendation_release(SCREEN_STATE *scr);
void commendation_event(SCREEN_STATE *scr, uint32 event);
void commendation_draw(SCREEN_STATE *scr);
uint32 commendation_input(SCREEN_STATE *scr);
sint32 commendation_create(void);
void medals_enter(SCREEN_STATE *scr);
void medals_leave(SCREEN_STATE *scr);
void medals_release(SCREEN_STATE *scr);
void medals_event(SCREEN_STATE *scr, uint32 event);
void medals_draw(SCREEN_STATE *scr);
uint32 medals_input(SCREEN_STATE *scr);
sint32 medals_create(void);

#endif
