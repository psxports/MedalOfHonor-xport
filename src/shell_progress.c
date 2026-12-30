#include "shell_progress.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "diagnostics.h"
#include "maps.h"
#include "shell_audio.h"
#include "shell_callbacks.h"
#include "shell_input.h"
#include "shell_screens.h"
#include "shell_session.h"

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
    uint32 cur_player;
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

MISSION missions[8];
MISSION_PROGRESS campaign[10];
PLAYER_PROGRESS player_progress;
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

static void progress_encode_records(SAVED_MISSION *recs)
{
    for (uint32 i = 0; i < 10; ++i)
    {
        const MISSION_PROGRESS *mission = &campaign[i];
        for (uint32 j = 0; j < 4; ++j)
        {
            const STAGE_PROGRESS *stage = &mission->stages[j];
            SAVED_STAGE *saved = &recs[i].stages[j];
            memcpy(saved->ammo, stage->ammo, sizeof(saved->ammo));
            saved->score = stage->score;
            saved->health = stage->health;
            saved->available = stage->available;
        }
        recs[i].gallery = mission->gallery;
        recs[i].complete = mission->complete;
    }
}

static void progress_decode_records(const SAVED_MISSION *recs)
{
    for (uint32 i = 0; i < 10; ++i)
    {
        MISSION_PROGRESS *mission = &campaign[i];
        for (uint32 j = 0; j < 4; ++j)
        {
            STAGE_PROGRESS *stage = &mission->stages[j];
            const SAVED_STAGE *saved = &recs[i].stages[j];
            memcpy(stage->ammo, saved->ammo, sizeof(stage->ammo));
            stage->score = saved->score;
            stage->health = saved->health;
            stage->available = saved->available;
        }
        mission->gallery = recs[i].gallery;
        mission->complete = recs[i].complete;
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
    uint32 idx;
    for (idx = 0; idx < 4; ++idx)
    {
        uint32 left;
        if (bytes[idx] == 0)
            return magic[idx] == 0;
        left = (uint8)game_lowercase(bytes[idx]);
        if (left != (uint32)((uint8)game_lowercase(magic[idx])))
            return 0;
    }
    return 0;
}

static sint32 progress_payload_valid(const PROGRESS_FILE *file)
{
    if (!progress_magic_valid(file->header) || !progress_magic_valid(file->footer) || file->level >= 8 || file->campaign_mission >= 8)
        return 0;
    return file->campaign_stage < missions[file->campaign_mission].stage_count;
}

/* called on the game thread after the owner's pre-save updates */
static sint32 progress_save(void)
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
    file.cur_player = game_settings.cur_player;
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
static sint32 progress_load(void)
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
    game_settings.cur_player = file.cur_player;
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
static sint32 progress_save_action(void)
{
    sint32 save_status;
    if (shell_scrs.postmission.saving != 0)
        progress_apply_result(1);
    save_status = progress_save();
    if (save_status == 1)
    {
        shell_session.unsaved = 0;
        shell_scrs.postmission.saved = 1;
    }
    return save_status;
}

void progress_autosave(void)
{
    if (!mission_result.success || shell_session.mode != 1 || (shell_session.flow != 0 && shell_session.flow != 3))
        return;
    progress_apply_result(1);
    if (progress_save_action() != 1)
        fprintf(stderr, "MOH: autosave failed\n");
}

/* apply game effects only after a validated payload was loaded */
static sint32 progress_load_action(void)
{
    sint32 load_status = progress_load();
    if (load_status == 1)
    {
        shell_apply_audio();
        shell_scrs.progress_loaded = 1;
        shell_restore_progress();
        shell_session.flow = 5;
    }
    return load_status;
}

/* retain named menu destinations without card screens or resources */
sint32 progress_register_scr(uint32 load)
{
    const char *name = load ? "m_load" : "m_save";
    SCREEN_STATE *scr = shell_create_scr(name);
    if (!scr)
        return -1;
    shell_bind_scr(scr, NULL);
    shell_enable_scr(scr, 0);
    return 0;
}

/* the dispatcher captures this node for the rest of the current frame */
void progress_enter_scr(SCREEN_STATE *scr, uint32 load)
{
    const char *dst;
    SCREEN_STATE *target;
    sint32 action_status;
    SCREEN_STATE *phases = scr;
    phases->enter = 0;
    if (load)
    {
        shell_scrs.progress_loaded = 0;
        action_status = progress_load_action();
        dst = action_status == 1 ? "m_title" : "m_war";
    }
    else
    {
        action_status = progress_save_action();
        if (shell_scrs.postmission.saving)
        {
            shell_scrs.postmission.saving = 0;
            dst = "m_postmis";
        }
        else
            dst = "m_war";
    }
    if (action_status < 0)
        fprintf(stderr, "MOH: progress %s failed\n", load ? "load" : "save");
    target = shell_find_scr(dst);
    if (!target)
        abort();
    shell_scrs.active = target;
    /* allow another action when the menu selects this node again */
    phases->enter = 1;
}

sint32 load_scr_create(void)
{
    FUNCTION_MARKER(0x8006D760, "SHELL.BIN");
    return progress_register_scr(1);
}

sint32 save_scr_create(void)
{
    FUNCTION_MARKER(0x80063E30, "SHELL.BIN");
    return progress_register_scr(0);
}

static void progress_advance(void);
static void progress_carry_supplies(void);
static void progress_update_stats(void);
static void progress_grant_awards(void);
static void progress_unlock_rewards(void);

void progress_apply_result(uint8 advance)
{
    uint32 grp, stage, count, campaign_idx;
    FUNCTION_MARKER(0x800622D8, "SHELL.BIN");
    if (shell_session.flow == 4)
        return;
    if (shell_session.mode == 3)
        return;
    if (shell_session.flow == 5 || shell_session.flow != 3 && shell_session.flow != 0)
        return;
    grp = shell_session.mission;
    if ((sint32)(shell_session.stage + 1) >= (sint32)missions[grp].stage_count)
    {
        campaign_idx = missions[grp].record;
        campaign[campaign_idx].complete = 1;
    }
    progress_carry_supplies();
    progress_update_stats();
    progress_grant_awards();
    progress_unlock_rewards();
    if (advance)
        progress_advance();
    else
    {
        grp = shell_session.mission;
        stage = shell_session.stage;
        count = missions[grp].stage_count;
        ++stage;
        if ((sint32)stage >= (sint32)count)
        {
            stage = 0;
            grp = grp == 5 ? 7 : grp + 1;
        }
        if ((sint32)grp < 8)
        {
            campaign_idx = missions[grp].record;
            campaign[campaign_idx].stages[stage].available = 1;
        }
    }
    shell_session.flow = 5;
}

static void progress_advance(void)
{
    uint32 grp, stage, count, campaign_idx;
    FUNCTION_MARKER(0x80062498, "SHELL.BIN");
    grp = player_progress.mission;
    stage = missions[grp].stage;
    missions[grp].stage = stage + 1;
    grp = player_progress.mission;
    stage = missions[grp].stage;
    count = missions[grp].stage_count;
    if ((sint32)stage >= (sint32)count)
    {
        uint32 next_grp = grp + 1;
        player_progress.mission = next_grp;
        if (next_grp == 6)
            player_progress.mission = grp + 2;
        grp = player_progress.mission;
        if ((sint32)grp >= 8)
        {
            count = missions[7].stage_count;
            player_progress.mission = 7;
            missions[7].stage = count - 1;
        }
        else
        {
            missions[grp].stage = 0;
            stage = 0;
        }
    }
    grp = player_progress.mission;
    player_progress.stage = missions[grp].stage;
    campaign_idx = missions[grp].record;
    campaign[campaign_idx].stages[stage].available = 1;
}

static void progress_carry_supplies(void)
{
    uint32 stage, count, campaign_idx, idx;
    FUNCTION_MARKER(0x800625BC, "SHELL.BIN");
    stage = shell_session.stage;
    count = missions[shell_session.mission].stage_count;
    campaign_idx = missions[shell_session.mission].record;
    ++stage;
    if ((sint32)stage >= (sint32)count)
        return;
    for (idx = 0; idx < 13; ++idx)
    {
        campaign[campaign_idx].stages[stage].ammo[idx] = mission_result.weapons[idx].ammo;
    }
    campaign[campaign_idx].stages[stage].health = mission_result.health;
}

static void progress_update_stats(void)
{
    uint32 stage, campaign_idx, idx;
    uint32 hits_taken, prev_hits, mission_hits;
    uint32 objects_destroyed;
    uint32 group_hits, special_part_hits;
    uint32 part_hits, weapon_total;
    uint16 score_bits;
    FUNCTION_MARKER(0x80062694, "SHELL.BIN");
    hits_taken = mission_stats.hits_taken;
    stage = missions[shell_session.mission].stage;
    campaign_idx = missions[shell_session.mission].record;
    prev_hits = player_progress.hits;
    player_progress.shots += mission_stats.shots;
    mission_hits = mission_stats.hits;
    player_progress.evaluation_totals[0] += hits_taken;
    player_progress.hits = prev_hits + mission_hits;
    objects_destroyed = mission_stats.objects_destroyed;
    player_progress.evaluation_totals[2] += mission_stats.score;
    player_progress.evaluation_totals[1] += objects_destroyed;
    group_hits = mission_stats.hit_grps[1];
    special_part_hits = mission_stats.part_hits[7];
    player_progress.evaluation_totals[3] += mission_stats.hit_grps[0];
    player_progress.evaluation_totals[4] = player_progress.evaluation_totals[4] + group_hits - special_part_hits;
    player_progress.evaluation_totals[5] += special_part_hits;
    part_hits = mission_stats.part_hits[9];
    part_hits += mission_stats.part_hits[11];
    part_hits += mission_stats.part_hits[13];
    part_hits += mission_stats.part_hits[15];
    player_progress.evaluation_totals[6] += part_hits;
    part_hits = mission_stats.part_hits[5];
    part_hits += mission_stats.part_hits[1];
    player_progress.evaluation_totals[7] += part_hits;
    part_hits = mission_stats.part_hits[8];
    part_hits += mission_stats.part_hits[10];
    part_hits += mission_stats.part_hits[12];
    part_hits += mission_stats.part_hits[14];
    player_progress.evaluation_totals[8] += part_hits;
    part_hits = mission_stats.part_hits[4];
    part_hits += mission_stats.part_hits[0];
    player_progress.evaluation_totals[9] += part_hits;
    score_bits = shell_scrs.rating;
    if (campaign[campaign_idx].stages[stage].score < ((sint16)shell_scrs.rating))
        campaign[campaign_idx].stages[stage].score = (sint16)score_bits;
    for (idx = 0; idx < 13; ++idx)
    {
        sint16 weapon_count = (sint16)mission_result.weapons[idx].count;
        weapon_total = player_progress.weapon_totals[idx];
        player_progress.weapon_totals[idx] = weapon_total + weapon_count;
    }
    player_progress.refresh_evaluation = 1;
}

static void progress_grant_awards(void)
{
    uint32 awards;
    FUNCTION_MARKER(0x800628A4, "SHELL.BIN");
    awards = progress_new_awards(1);
    if (!awards)
        return;
    player_progress.awards |= awards;
    if (awards & 0x800)
    {
        player_progress.unlocked_cheats |= 0x80;
    }
    if (awards & 0x100)
    {
        player_progress.characters |= 0xFE00000;
    }
}

static void progress_unlock_rewards(void)
{
    uint32 next_stage, grp, campaign_idx, extra_flags;
    FUNCTION_MARKER(0x8006294C, "SHELL.BIN");
    next_stage = shell_session.stage + 1;
    grp = shell_session.mission;
    campaign_idx = missions[grp].record;
    if (progress_earned_cheat(1))
    {
        player_progress.unlocked_cheats = player_progress.unlocked_cheats | 1u << (((sint32)grp < 7 ? grp : grp - 1) & 31);
    }
    if ((sint32)next_stage < (sint32)missions[grp].stage_count)
        return;
    campaign[campaign_idx].gallery = 1;
    switch (grp)
    {
        case 1:
            player_progress.characters |= 0x180;
            break;
        case 2:
            player_progress.characters |= 0x1E00;
            break;
        case 3:
            extra_flags = player_progress.maps;
            player_progress.characters |= 0x2000;
            player_progress.maps = extra_flags | 0x20;
            break;
        case 4:
            player_progress.characters |= 0xC000;
            break;
        case 5:
            player_progress.characters |= 0xF0000;
            break;
        case 7:
            extra_flags = player_progress.maps;
            player_progress.characters |= 0x100000;
            player_progress.maps = extra_flags | 0x40;
            break;
    }
}

uint32 progress_earned_cheat(uint8 stored_scores)
{
    uint32 grp, campaign_idx, count, idx, cur_stage, shift;
    uint8 all_perfect = 1;
    sint16 cur_score;
    FUNCTION_MARKER(0x80062B48, "SHELL.BIN");
    grp = shell_session.mission;
    count = missions[grp].stage_count;
    campaign_idx = missions[grp].record;
    if ((sint32)count > 0)
    {
        cur_stage = shell_session.stage;
        cur_score = (sint16)shell_scrs.rating;
        idx = 0;
        do
        {
            sint16 score;
            if (idx == cur_stage && !stored_scores)
                score = cur_score;
            else
                score = campaign[campaign_idx].stages[idx].score;
            if (score != 2)
                all_perfect = 0;
            count = missions[grp].stage_count;
            ++idx;
        } while ((sint32)idx < (sint32)count);
    }
    shift = (sint32)shell_session.mission < 7 ? shell_session.mission : shell_session.mission - 1;
    if (!all_perfect)
        return 0;
    return (player_progress.unlocked_cheats & 1u << (shift & 31)) == 0;
}

uint32 progress_new_awards(uint8 stored_scores)
{
    uint32 new_awards = 0, near_perfect_grps = 0, complete_grps = 0, perfect_grps = 0;
    uint32 cur_stage, cur_grp, next_stage, grp;
    FUNCTION_MARKER(0x80062C6C, "SHELL.BIN");
    cur_stage = shell_session.stage;
    cur_grp = shell_session.mission;
    next_stage = cur_stage + 1;
    for (grp = 0; grp < 8; ++grp)
    {
        uint32 count, campaign_idx, perfect = 0, idx = 0;
        uint8 complete = 0;
        if (grp == 6)
            continue;
        count = missions[grp].stage_count;
        campaign_idx = missions[grp].record;
        if ((sint32)count > 0)
        {
            sint16 cur_score = (sint16)shell_scrs.rating;
            do
            {
                sint16 score;
                if (grp == cur_grp && idx == cur_stage && !stored_scores)
                    score = cur_score;
                else
                    score = campaign[campaign_idx].stages[idx].score;
                if (score == 2)
                    ++perfect;
                count = missions[grp].stage_count;
                ++idx;
            } while ((sint32)idx < (sint32)count);
        }
        if (grp == cur_grp)
        {
            if ((sint32)next_stage >= (sint32)missions[grp].stage_count)
                complete = 1;
        }
        if (!complete)
        {
            complete = campaign[missions[grp].record].complete != 0;
        }
        if (complete)
            ++complete_grps;
        count = missions[grp].stage_count;
        if ((sint32)(perfect + 1) < (sint32)count)
            continue;
        if (grp != cur_grp || (sint32)next_stage < (sint32)count)
        {
            if (!campaign[missions[grp].record].complete)
                continue;
        }
        {
            uint32 achieved = player_progress.awards;
            uint32 bit = 1 << grp;
            ++near_perfect_grps;
            if (!(achieved & bit))
                new_awards |= bit;
        }
        if ((sint32)perfect >= (sint32)missions[grp].stage_count)
            ++perfect_grps;
    }
    if (complete_grps >= 7)
    {
        uint8 final_complete = 0;
        uint32 achieved;
        if (shell_session.stage == 2 && shell_session.mission == 7)
            final_complete = 1;
        if (!final_complete)
        {
            final_complete = campaign[missions[7].record].complete != 0;
        }
        if (!final_complete)
            return new_awards;
        achieved = player_progress.awards;
        if (!(achieved & 0x200))
            new_awards |= 0x200;
        if (near_perfect_grps >= 4 && !(achieved & 0x400))
            new_awards |= 0x400;
        if (near_perfect_grps >= 7 && !(player_progress.awards & 0x800))
            new_awards |= 0x800;
        if (perfect_grps >= 7 || player_progress.captain_dye)
        {
            if (!(player_progress.awards & 0x100))
                new_awards |= 0x100;
        }
    }
    return new_awards;
}

void shell_prepare_level(uint32 mode)
{
    uint32 mission, variant, grp, idx;
    FUNCTION_MARKER(0x80062108, "SHELL.BIN");
    shell_session.mode = mode;
    if (mode != 3)
    {
        if (mode == 2)
        {
            variant = multiplayer_settings.map;
            level_selection.mission = 11;
            level_selection.level = variant;
            shell_session.prev_flow = shell_session.flow;
        }
        else
        {
            if (player_progress.mission == 6)
                player_progress.mission = 7;
            mission = player_progress.mission;
            shell_session.mission = mission;
            variant = missions[mission].stage;
            shell_session.stage = variant;
            level_selection.level = variant;
            if (mission == 7 && variant == 2)
            {
                level_selection.level = 3;
                campaign[8].stages[3] = campaign[8].stages[2];
            }
            grp = missions[player_progress.mission].record;
            variant = level_selection.level;
            level_selection.mission = grp;
            if (campaign[grp].stages[variant].score == -1)
                player_progress.active_cheats &= 3;
        }
    }
    for (idx = 0; idx < 13; ++idx)
    {
        mission_result.weapons[idx].count = 0;
        mission_result.weapons[idx].ammo = 0xFFFF;
    }
    mission_result.objectives = 0;
    mission_result.completed = 0;
    mission_result.success = 0;
    mission_result.health = 0;
}

void progress_new_campaign(void)
{
    FUNCTION_MARKER(0x80061F00, "SHELL.BIN");
    missions_reset();
    progress_default_name();
    level_selection.lives = 5;
    shell_session.flow = 4;
    player_progress.characters = 0x7F;
    level_selection.mission = 0;
    level_selection.level = 0;
    player_progress.shots = 0;
    player_progress.hits = 0;
    for (uint32 i = 0; i < 10; ++i)
    {
        player_progress.evaluation_totals[i] = 0;
    }
    player_progress.maps = 0x1F;
    player_progress.awards = 0;
    player_progress.unlocked_cheats = 0;
    player_progress.active_cheats = 0;
    progress_clear_records();
    for (uint32 i = 0; i < 10; ++i)
    {
        for (uint32 j = 0; j < 4; ++j)
        {
            STAGE_PROGRESS *stage = &campaign[i].stages[j];
            stage->score = -1;
            for (uint32 k = 0; k < 13; ++k)
            {
                stage->ammo[k] = 0xFFFF;
            }
            stage->health = j == 0 ? 0x800000 : 0;
        }
    }
    campaign[0].stages[0].available = 1;
    for (uint32 i = 0; i < 13; ++i)
    {
        player_progress.weapon_totals[12 - i] = 0;
    }
    player_progress.refresh_evaluation = 0;
    player_progress.evaluation_image = 0;
    player_progress.stage = 0;
    player_progress.captain_dye = 0;
    shell_session.unsaved = 0;
    shell_session.uniform[0] = 1;
    shell_session.uniform[1] = 0;
    multiplayer_settings.map = 0;
    shell_session.has_profile = 0;
    shell_session.mission = 0;
    shell_session.stage = 0;
}
