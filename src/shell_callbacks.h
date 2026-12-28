#ifndef MOH_SHELL_CALLBACKS_H
#define MOH_SHELL_CALLBACKS_H

#include "psx.h"
#include "game_types.h"
#include "shell_gallery.h"
#include "shell_models.h"
#include "shell_options.h"
#include "shell_postmission.h"
#include "shell_screens.h"

typedef enum
{
    SCREEN_NORMAL,
    SCREEN_SAVE,
    SCREEN_LOAD
} SCREEN_PROGRESS;

struct SCREEN_CALLBACKS
{
    void (*release)(SCREEN_STATE *scr);
    void (*enter)(SCREEN_STATE *scr);
    void (*leave)(SCREEN_STATE *scr);
    void (*draw)(SCREEN_STATE *scr);
    uint32 (*input)(SCREEN_STATE *scr);
    void (*event)(SCREEN_STATE *scr, uint32 result);
    void (*movie_event)(SCREEN_STATE *scr);
    SCREEN_PROGRESS progress;
};

typedef struct
{
    SCREEN_STATE *active, *first, *last;
    VIDEO_PREVIEW preview;
    POSTMISSION_MENU postmission;
    SLIDE_MENU slides;
    uint32 count, frames;
    uint16 rating;
    uint8 exit_requested, progress_loaded, audio_menu_initialized;
} SCREEN_LIST;

extern SCREEN_LIST shell_scrs;

void shell_reset_screens(void);
SCREEN_STATE *shell_scr_slot(const char *name);
void shell_bind_scr(SCREEN_STATE *scr, SHELL_ANIMATION_EVENT on_event);
uint8 shell_enable_scr(SCREEN_STATE *scr, uint32 state_bytes);
uint32 shell_run_callbacks(SCREEN_STATE *scr);

#endif
