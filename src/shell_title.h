#ifndef MOH_SHELL_TITLE_H
#define MOH_SHELL_TITLE_H

#include "psx.h"
#include "game_types.h"
#include "shell_screens.h"

typedef struct
{
    uint32 variant, initial_selection;
    uint8 demo_toggle, demo_requested, developer_requested;
    uint16 sample_pair_delay, sample_zero_delay, pitch_sample_delay;
    uint32 loop_voice, selection_voice, voice_frames, idle_frames;
    uint8 waiting_for_voice;
} TITLE_MENU;

typedef struct
{
    uint8 confirming;
    uint32 choice;
} WAR_MENU;

typedef struct
{
    uint32 cursor;
    uint8 text[11];
    uint8 cancelled;
} NAME_ENTRY;

extern TITLE_MENU title_menu;
extern WAR_MENU war_menu;
extern NAME_ENTRY name_entry;

void title_release(SCREEN_STATE *scr);
void title_leave(SCREEN_STATE *scr);
void title_draw(SCREEN_STATE *scr);
void title_event(SCREEN_STATE *scr, uint32 event);
uint32 title_input(SCREEN_STATE *scr);
sint32 title_create(void);
void title_enter(SCREEN_STATE *scr);
void war_enter(SCREEN_STATE *scr);
void war_leave(SCREEN_STATE *scr);
void war_release(SCREEN_STATE *scr);
void war_draw(SCREEN_STATE *scr);
void war_event(SCREEN_STATE *scr, uint32 event);
uint32 war_input(SCREEN_STATE *scr);
sint32 war_create(void);
void name_entry_draw(SCREEN_STATE *scr);
uint32 name_entry_input(SCREEN_STATE *scr);
void name_entry_event(SCREEN_STATE *scr, uint32 event);
sint32 name_entry_create(void);
void name_entry_begin(SCREEN_STATE *scr);
void name_entry_clear_images(SCREEN_STATE *scr);
void name_entry_release(SCREEN_STATE *scr);

#endif
