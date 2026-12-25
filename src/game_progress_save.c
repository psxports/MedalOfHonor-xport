#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "batch.h"

enum
{
    PROGRESS_SIZE = 0x780,
    CALIBRATION_OFFSET = 0x113,
    CALIBRATION_END = CALIBRATION_OFFSET + 2 * 21,
    RECORDS_OFFSET = 0x18C,
    RECORDS_END = RECORDS_OFFSET + 10 * 152
};

/* the supported Windows and Web targets store these fields little endian */
#if !defined(_WIN32) && !defined(__wasm__) && (!defined(__BYTE_ORDER__) || __BYTE_ORDER__ != __ORDER_LITTLE_ENDIAN__)
    #error "The progress file requires little-endian integer storage"
#endif

typedef struct
{
    uint16 ammo[13];
    sint16 score;
    uint32 health;
    uint32 available;
} SAVED_STAGE;

typedef struct
{
    SAVED_STAGE stages[4];
    uint32 gallery;
    uint32 complete;
} SAVED_MISSION;

typedef struct
{
    uint32 invert_y;
    uint32 auto_aim;
    uint32 vibration;
    uint32 auto_center;
    uint32 zoom;
} SAVED_CONTROLS;

typedef struct
{
    uint8 enabled;
    uint8 axes[2][5][2];
} SAVED_CALIBRATION;

typedef struct
{
    uint8 header[4];
    uint8 name[11];
    uint8 player_mode;
    uint32 shots;
    uint32 hits;
    uint32 evaluation_totals[10];
    uint32 weapon_totals[13];
    uint32 captain_dye;
    uint32 characters;
    uint32 maps;
    uint32 music_volume;
    uint32 sound_mode;
    uint32 effects_volume;
    uint32 dialogue;
    uint8 audio_reserved[4];
    uint32 mission;
    uint32 level;
    uint32 lives;
    uint32 refresh_evaluation;
    uint32 evaluation_image;
    uint32 campaign_mission;
    uint32 campaign_stage;
    uint32 camera;
    uint32 shake;
    uint32 flash;
    uint8 video_reserved[20];
    uint32 awards;
    uint32 unlocked_cheats;
    uint32 active_cheats;
    SAVED_CONTROLS controls[2];
    uint32 current_player;
    uint32 layout[2];
    uint8 difficulty;
    uint8 reserved;
    uint8 perfect;
    SAVED_CALIBRATION calibration[2];
    uint8 extension[RECORDS_OFFSET - CALIBRATION_END];
    SAVED_MISSION campaign[10];
    uint8 footer[4];
} PROGRESS_FILE;

_Static_assert(sizeof(SAVED_STAGE) == 36, "stage size");
_Static_assert(offsetof(SAVED_STAGE, score) == 26, "stage score");
_Static_assert(sizeof(SAVED_MISSION) == 152, "mission size");
_Static_assert(sizeof(SAVED_CONTROLS) == 20, "controls size");
_Static_assert(sizeof(SAVED_CALIBRATION) == 21, "calibration size");
_Static_assert(offsetof(PROGRESS_FILE, shots) == 0x10, "statistics offset");
_Static_assert(offsetof(PROGRESS_FILE, level) == 0x98, "level offset");
_Static_assert(offsetof(PROGRESS_FILE, campaign_mission) == 0xA8, "campaign selector");
_Static_assert(offsetof(PROGRESS_FILE, controls) == 0xDC, "controls offset");
_Static_assert(offsetof(PROGRESS_FILE, calibration) == CALIBRATION_OFFSET, "calibration offset");
_Static_assert(offsetof(PROGRESS_FILE, campaign) == RECORDS_OFFSET, "records offset");
_Static_assert(offsetof(PROGRESS_FILE, footer) == RECORDS_END, "footer offset");
_Static_assert(sizeof(PROGRESS_FILE) == PROGRESS_SIZE, "progress file size");

PAD_CALIBRATION pad_calibration[2];
MISSION missions[8];
MISSION_PROGRESS campaign[10];
PLAYER_PROGRESS player_progress;
LEVEL_SELECTION level_selection;
GAME_SETTINGS game_settings;

typedef struct
{
    uint8 header[4];
    uint8 footer[4];
    uint8 audio_reserved[4];
    uint8 video_reserved[20];
    uint8 reserved;
    uint8 extension[RECORDS_OFFSET - CALIBRATION_END];
} SAVE_METADATA;

static SAVE_METADATA save_metadata;

void progress_clear_metadata(void)
{
    save_metadata = (SAVE_METADATA){0};
}

void progress_default_name(void)
{
    memcpy(player_progress.name, "noname", 7);
    memcpy(save_metadata.header, "MOH", 4);
    memcpy(save_metadata.footer, "MOH", 4);
}

void progress_clear_records(void)
{
    for (uint32 i = 0; i < 10; ++i)
    {
        campaign[i] = (MISSION_PROGRESS){0};
    }
}

static void progress_encode_records(SAVED_MISSION *records)
{
    for (uint32 i = 0; i < 10; ++i)
    {
        const MISSION_PROGRESS *mission = &campaign[i];
        for (uint32 j = 0; j < 4; ++j)
        {
            const STAGE_PROGRESS *stage = &mission->stages[j];
            SAVED_STAGE *saved = &records[i].stages[j];
            memcpy(saved->ammo, stage->ammo, sizeof(saved->ammo));
            saved->score = stage->score;
            saved->health = stage->health;
            saved->available = stage->available;
        }
        records[i].gallery = mission->gallery;
        records[i].complete = mission->complete;
    }
}

static void progress_decode_records(const SAVED_MISSION *records)
{
    for (uint32 i = 0; i < 10; ++i)
    {
        MISSION_PROGRESS *mission = &campaign[i];
        for (uint32 j = 0; j < 4; ++j)
        {
            STAGE_PROGRESS *stage = &mission->stages[j];
            const SAVED_STAGE *saved = &records[i].stages[j];
            memcpy(stage->ammo, saved->ammo, sizeof(stage->ammo));
            stage->score = saved->score;
            stage->health = saved->health;
            stage->available = saved->available;
        }
        mission->gallery = records[i].gallery;
        mission->complete = records[i].complete;
    }
}

MISSION_RESULT mission_result;
MISSION_STATS mission_stats;

void missions_reset(void)
{
    static const MISSION initial[8] = {
        {0, 0, 3},
        {1, 0, 4},
        {2, 0, 4},
        {3, 0, 3},
        {4, 0, 4},
        {6, 0, 3},
        {7, 0, 3},
        {8, 0, 3},
    };
    FUNCTION_MARKER(0x80060C7C, "SHELL.BIN");
    player_progress.mission = 0;
    for (uint32 i = 0; i < 8; ++i)
    {
        missions[i] = initial[i];
    }
}

/* the original payload has two four-byte marker fields */
static sint32 progress_magic_valid(const uint8 *bytes)
{
    static const uint8 magic[4] = {'M', 'O', 'H', 0};
    uint32 index;
    for (index = 0; index < 4; ++index)
    {
        uint32 left;
        uint32 right;
        if (bytes[index] == 0)
            return magic[index] == 0;
        left = draft_missing_call(0x8001E2AC, (uint32)bytes[index]) & 255;
        right = draft_missing_call(0x8001E2AC, (uint32)magic[index]) & 255;
        if (left != right)
            return 0;
    }
    return 0;
}

static sint32 progress_payload_valid(const PROGRESS_FILE *file)
{
    if (!progress_magic_valid(file->header) || !progress_magic_valid(file->footer))
        return 0;
    if (file->level >= 8 || file->campaign_mission >= 8)
        return 0;
    return file->campaign_stage < missions[file->campaign_mission].stage_count;
}

/* called on the game thread after the owner's pre-save updates */
sint32 progress_save(void)
{
    PROGRESS_FILE file;
    memcpy(file.header, save_metadata.header, sizeof(save_metadata.header));
    memcpy(file.name, player_progress.name, sizeof(player_progress.name));
    file.player_mode = player_progress.player_mode;
    file.shots = player_progress.shots;
    file.hits = player_progress.hits;
    for (uint32 i = 0; i < 10; ++i)
    {
        file.evaluation_totals[i] = player_progress.evaluation_totals[i];
    }
    for (uint32 i = 0; i < 13; ++i)
    {
        file.weapon_totals[i] = player_progress.weapon_totals[i];
    }
    file.captain_dye = player_progress.captain_dye;
    file.characters = player_progress.characters;
    file.maps = player_progress.maps;
    file.music_volume = game_settings.music_volume;
    file.sound_mode = game_settings.sound_mode;
    file.effects_volume = game_settings.effects_volume;
    file.dialogue = game_settings.dialogue;
    memcpy(file.audio_reserved, save_metadata.audio_reserved, sizeof(save_metadata.audio_reserved));
    file.mission = level_selection.mission;
    file.level = level_selection.level;
    file.lives = level_selection.lives;
    file.refresh_evaluation = player_progress.refresh_evaluation;
    file.evaluation_image = player_progress.evaluation_image;
    file.campaign_mission = player_progress.mission;
    file.campaign_stage = player_progress.stage;
    file.camera = game_settings.camera;
    file.shake = game_settings.shake;
    file.flash = game_settings.flash;
    memcpy(file.video_reserved, save_metadata.video_reserved, sizeof(save_metadata.video_reserved));
    file.awards = player_progress.awards;
    file.unlocked_cheats = player_progress.unlocked_cheats;
    file.active_cheats = player_progress.active_cheats;
    for (uint32 i = 0; i < 2; ++i)
    {
        file.controls[i].invert_y = game_settings.controls[i].invert_y;
        file.controls[i].auto_aim = game_settings.controls[i].auto_aim;
        file.controls[i].vibration = game_settings.controls[i].vibration;
        file.controls[i].auto_center = game_settings.controls[i].auto_center;
        file.controls[i].zoom = game_settings.controls[i].zoom;
        file.layout[i] = game_settings.controls[i].layout;
    }
    file.current_player = game_settings.current_player;
    file.difficulty = level_selection.difficulty;
    file.reserved = save_metadata.reserved;
    file.perfect = level_selection.perfect;
    for (uint32 player = 0; player < 2; ++player)
    {
        const PAD_CALIBRATION *pad = &pad_calibration[player];
        file.calibration[player].enabled = pad->enabled;
        for (uint32 stick = 0; stick < 2; ++stick)
        {
            for (uint32 i = 0; i < 5; ++i)
            {
                const STICK_POINT *point = &pad->sticks[stick].points[i];
                file.calibration[player].axes[stick][i][0] = point->x;
                file.calibration[player].axes[stick][i][1] = point->y;
            }
        }
    }
    memcpy(file.extension, save_metadata.extension, sizeof(save_metadata.extension));
    progress_encode_records(file.campaign);
    memcpy(file.footer, save_metadata.footer, sizeof(save_metadata.footer));
    return xport_save(&file, PROGRESS_SIZE);
}

/* the caller applies settings and post-load game effects after success */
sint32 progress_load(void)
{
    PROGRESS_FILE file;
    sint32 size = xport_load(&file, PROGRESS_SIZE);
    if (size == 0)
        return 0;
    if (size != PROGRESS_SIZE)
        return -1;
    if (!progress_payload_valid(&file))
        return -1;
    memcpy(save_metadata.header, file.header, sizeof(save_metadata.header));
    memcpy(player_progress.name, file.name, sizeof(player_progress.name));
    player_progress.player_mode = file.player_mode;
    player_progress.shots = file.shots;
    player_progress.hits = file.hits;
    for (uint32 i = 0; i < 10; ++i)
    {
        player_progress.evaluation_totals[i] = file.evaluation_totals[i];
    }
    for (uint32 i = 0; i < 13; ++i)
    {
        player_progress.weapon_totals[i] = file.weapon_totals[i];
    }
    player_progress.captain_dye = file.captain_dye;
    player_progress.characters = file.characters;
    player_progress.maps = file.maps;
    game_settings.music_volume = file.music_volume;
    game_settings.sound_mode = file.sound_mode;
    game_settings.effects_volume = file.effects_volume;
    game_settings.dialogue = file.dialogue;
    memcpy(save_metadata.audio_reserved, file.audio_reserved, sizeof(save_metadata.audio_reserved));
    level_selection.mission = file.mission;
    level_selection.level = file.level;
    level_selection.lives = file.lives;
    player_progress.refresh_evaluation = file.refresh_evaluation;
    player_progress.evaluation_image = file.evaluation_image;
    player_progress.mission = file.campaign_mission;
    player_progress.stage = file.campaign_stage;
    game_settings.camera = file.camera;
    game_settings.shake = file.shake;
    game_settings.flash = file.flash;
    memcpy(save_metadata.video_reserved, file.video_reserved, sizeof(save_metadata.video_reserved));
    player_progress.awards = file.awards;
    player_progress.unlocked_cheats = file.unlocked_cheats;
    player_progress.active_cheats = file.active_cheats;
    for (uint32 i = 0; i < 2; ++i)
    {
        game_settings.controls[i].invert_y = file.controls[i].invert_y;
        game_settings.controls[i].auto_aim = file.controls[i].auto_aim;
        game_settings.controls[i].vibration = file.controls[i].vibration;
        game_settings.controls[i].auto_center = file.controls[i].auto_center;
        game_settings.controls[i].zoom = file.controls[i].zoom;
        game_settings.controls[i].layout = file.layout[i];
    }
    game_settings.current_player = file.current_player;
    level_selection.difficulty = file.difficulty;
    save_metadata.reserved = file.reserved;
    level_selection.perfect = file.perfect;
    for (uint32 player = 0; player < 2; ++player)
    {
        PAD_CALIBRATION *pad = &pad_calibration[player];
        pad->enabled = file.calibration[player].enabled;
        for (uint32 stick = 0; stick < 2; ++stick)
        {
            for (uint32 i = 0; i < 5; ++i)
            {
                STICK_POINT *point = &pad->sticks[stick].points[i];
                point->x = file.calibration[player].axes[stick][i][0];
                point->y = file.calibration[player].axes[stick][i][1];
            }
        }
    }
    memcpy(save_metadata.extension, file.extension, sizeof(save_metadata.extension));
    progress_decode_records(file.campaign);
    memcpy(save_metadata.footer, file.footer, sizeof(save_metadata.footer));
    return 1;
}

/* storage failure preserves the original unsaved-state flags */
sint32 progress_save_action(void)
{
    sint32 result;
    if (shell_screens.postmission.saving != 0)
        progress_apply_result(1);
    result = progress_save();
    if (result == 1)
    {
        shell_session.unsaved = 0;
        shell_screens.postmission.saved = 1;
    }
    return result;
}

/* apply game effects only after a validated payload was loaded */
sint32 progress_load_action(void)
{
    sint32 result = progress_load();
    if (result == 1)
    {
        shell_apply_audio();
        shell_screens.progress_loaded = 1;
        shell_restore_progress();
        shell_session.flow = 5;
    }
    return result;
}

/* retain named menu destinations without card screens or resources */
uint32 progress_register_screen(uint32 load)
{
    const char *name = load ? "m_load" : "m_save";
    SCREEN_STATE *screen = shell_create_screen(name);
    if (!screen)
        return (uint32)-1;
    shell_bind_screen(screen, NULL);
    shell_enable_screen(screen, 0);
    return 0;
}

/* the dispatcher captures this node for the rest of the current frame */
void progress_enter_screen(SCREEN_STATE *screen, uint32 load)
{
    const char *destination;
    SCREEN_STATE *target;
    sint32 result;
    SCREEN_STATE *phases = screen;
    phases->enter = 0;
    if (load)
    {
        shell_screens.progress_loaded = 0;
        result = progress_load_action();
        destination = result == 1 ? "m_title" : "m_war";
    }
    else
    {
        result = progress_save_action();
        if (shell_screens.postmission.saving)
        {
            shell_screens.postmission.saving = 0;
            destination = "m_postmis";
        }
        else
            destination = "m_war";
    }
    if (result < 0)
        fprintf(stderr, "MOH: progress %s failed\n", load ? "load" : "save");
    target = shell_find_screen(destination);
    if (!target)
        abort();
    shell_screens.active = target;
    /* allow another action when the menu selects this node again */
    phases->enter = 1;
}
