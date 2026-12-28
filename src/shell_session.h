#ifndef MOH_SHELL_SESSION_H
#define MOH_SHELL_SESSION_H

#include "psx.h"
#include "game_types.h"
#include "shell_postmission.h"
#include "shell_screens.h"

typedef struct
{
    uint8 to_shell[3], to_level[3];
} LOADING_COLORS;

typedef struct
{
    uint32 flow;
    uint32 first_entry;
    uint32 uniform[2];
    uint32 stage;
    uint32 mission;
    uint32 unsaved;
    uint32 has_profile;
    uint32 mode;
    uint32 prev_flow;
} SHELL_SESSION;

typedef struct
{
    uint8 input_enabled;
    uint8 complete;
    uint32 dir;
    uint32 duration;
    uint32 input_delay;
    SHELL_COLOR fade;
} SCREEN_TRANSITION;

typedef struct
{
    uint32 game_type;
    uint32 weapons;
    uint32 map;
} MULTIPLAYER_SETTINGS;

struct MENU_SETTINGS
{
    uint32 *items[8];
};

typedef struct
{
    uint32 category, stage, choosing_stage, saved_category;
    uint8 return_to_title;
} DEVELOPER_MENU;

extern LOADING_COLORS loading_colors;
extern SHELL_SESSION shell_session;
extern SCREEN_TRANSITION scr_transition;
extern MULTIPLAYER_SETTINGS multiplayer_settings;
extern const MENU_SETTINGS audio_options;
extern const MENU_SETTINGS video_options;
extern const MENU_SETTINGS multiplayer_options;
extern DEVELOPER_MENU developer_menu;

SHELL_STATISTICS *shell_allocate_statistics(uint32 rows);
void shell_release_statistics(SHELL_STATISTICS *stats);
sint32 shell_select_settings(SCREEN_STATE *scr);
uint32 shell_run(void);
uint32 *menu_setting(const MENU_SETTINGS *options, uint32 item_id);
void shell_restore_progress(void);
sint32 shell_parse_script(const char *name);
void shell_link_screens(void);

#endif
