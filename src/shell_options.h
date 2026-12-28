#ifndef MOH_SHELL_OPTIONS_H
#define MOH_SHELL_OPTIONS_H

#include "psx.h"
#include "game_types.h"
#include "shell_screens.h"

typedef struct
{
    const uint8 *sequence;
    uint32 frame, timer;
} VIDEO_PREVIEW;

void options_enter(SCREEN_STATE *scr);
void options_leave(SCREEN_STATE *scr);
void options_release(SCREEN_STATE *scr);
void options_event(SCREEN_STATE *scr, uint32 event);
void options_draw(SCREEN_STATE *scr);
uint32 options_input(SCREEN_STATE *scr);
sint32 options_create(void);
void video_enter(SCREEN_STATE *scr);
void video_leave(SCREEN_STATE *scr);
void video_release(SCREEN_STATE *scr);
void video_event(SCREEN_STATE *scr, uint32 event);
void video_draw(SCREEN_STATE *scr);
uint32 video_input(SCREEN_STATE *scr);
sint32 video_create(void);
void audio_event(SCREEN_STATE *scr, uint32 event);
uint32 audio_input(SCREEN_STATE *scr);
void audio_enter(SCREEN_STATE *scr);
void audio_leave(SCREEN_STATE *scr);
void audio_release(SCREEN_STATE *scr);
void audio_draw(SCREEN_STATE *scr);
sint32 audio_create(void);
uint32 controls_input(SCREEN_STATE *scr);
void controls_event(SCREEN_STATE *scr, uint32 event);
void controls_leave(SCREEN_STATE *scr);
void controls_release(SCREEN_STATE *scr);
void controls_draw(SCREEN_STATE *scr);
void controls_enter(SCREEN_STATE *scr);
sint32 controls_create(void);
void layout_event(SCREEN_STATE *scr, uint32 event);
uint32 layout_input(SCREEN_STATE *scr);
void layout_enter(SCREEN_STATE *scr);
void layout_leave(SCREEN_STATE *scr);
void layout_release(SCREEN_STATE *scr);
void layout_draw(SCREEN_STATE *scr);
sint32 layout_create(void);

#endif
