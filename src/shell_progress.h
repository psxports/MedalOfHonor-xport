#ifndef MOH_SHELL_PROGRESS_H
#define MOH_SHELL_PROGRESS_H

#include "psx.h"
#include "game_types.h"
#include "shell_screens.h"

typedef struct
{
    uint32 record;
    uint32 stage;
    uint32 stage_count;
} MISSION;

typedef struct
{
    uint16 ammo;
    uint16 count;
} WEAPON_RESULT;

typedef struct
{
    uint8 objectives;
    uint8 completed;
    uint32 health;
    uint32 success;
    WEAPON_RESULT weapons[13];
} MISSION_RESULT;

typedef struct
{
    uint16 ammo[13];
    sint16 score;
    uint32 health;
    uint32 available;
} STAGE_PROGRESS;

typedef struct
{
    STAGE_PROGRESS stages[4];
    uint32 gallery;
    uint32 complete;
} MISSION_PROGRESS;

typedef struct
{
    uint8 name[11];
    uint8 player_mode;
    uint32 shots;
    uint32 hits;
    uint32 evaluation_totals[10];
    uint32 weapon_totals[13];
    uint32 captain_dye;
    uint32 characters;
    uint32 maps;
    uint32 refresh_evaluation;
    uint32 evaluation_image;
    uint32 mission;
    uint32 stage;
    uint32 awards;
    uint32 unlocked_cheats;
    uint32 active_cheats;
} PLAYER_PROGRESS;

typedef struct
{
    uint32 shots;
    uint32 hits;
    uint32 hits_taken;
    uint32 scripted_actions;
    uint32 score;
    uint32 reloads;
    uint32 hit_grps[4];
    uint32 part_hits[16];
    uint32 objects_destroyed;
} MISSION_STATS;

typedef struct
{
    uint32 invert_y;
    uint32 auto_aim;
    uint32 vibration;
    uint32 auto_center;
    uint32 zoom;
    uint32 layout;
} CONTROL_SETTINGS;

typedef struct
{
    uint32 music_volume;
    uint32 sound_mode;
    uint32 effects_volume;
    uint32 dialogue;
    uint32 camera;
    uint32 shake;
    uint32 flash;
    uint32 cur_player;
    CONTROL_SETTINGS controls[2];
} GAME_SETTINGS;

extern MISSION_RESULT mission_result;
extern MISSION missions[8];
extern MISSION_PROGRESS campaign[10];
extern PLAYER_PROGRESS player_progress;
extern MISSION_STATS mission_stats;
extern GAME_SETTINGS game_settings;

void progress_clear_metadata(void);
void progress_default_name(void);
void progress_clear_records(void);
void missions_reset(void);
sint32 progress_register_scr(uint32 load);
void progress_enter_scr(SCREEN_STATE *scr, uint32 load);
sint32 load_scr_create(void);
sint32 save_scr_create(void);
void progress_autosave(void);
void progress_apply_result(uint8 advance);
uint32 progress_earned_cheat(uint8 stored_scores);
uint32 progress_new_awards(uint8 stored_scores);
void shell_prepare_level(uint32 mode);
void progress_new_campaign(void);

#endif
