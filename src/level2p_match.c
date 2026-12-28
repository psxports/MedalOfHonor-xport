#include "level2p_match.h"

#include <stdio.h>

#include "actors.h"
#include "audio.h"
#include "callbacks.h"
#include "controls.h"
#include "game_main.h"
#include "hud.h"
#include "level2p_body.h"
#include "level2p_display.h"
#include "level2p_hud.h"
#include "level2p_music.h"
#include "level2p_scene.h"
#include "level2p_world.h"
#include "render.h"
#include "shell_progress.h"
#include "shell_session.h"
#include "triangles.h"

MULTIPLAYER_MATCH multiplayer_match;

void multiplayer_finish_match(void)
{
    const PLAYER_STATE *first, *second;
    uint32 mask;
    const char *name;
    sint32 score;
    FUNCTION_MARKER(0x8005F760, "LEVEL2P.BIN");
    if (multiplayer_match.finished)
        return;
    first = &registered_actor_slot(actors.players[0])->player;
    second = &registered_actor_slot(actors.players[1])->player;
    multiplayer_clear_scoreboard(actors.players[0]);
    multiplayer_clear_scoreboard(actors.players[1]);
    name = multiplayer_player_name(first->port);
    score = first->score;
    snprintf(level_text.results[0], sizeof(level_text.results[0]), "%-10s %3ld", name, (long)score);
    multiplayer_add_text(level_text.results[0], 0xAD, 0x28, 0x80, 0x80, 0x20, 0, 0xFFFFFFFF, 0xFF, (uint32)1 << (first->port & 31), 0);
    mask = (uint32)1 << (first->port & 31);
    multiplayer_add_text("PRESS SELECT TO EXIT", 0x87, 0x50, 0x80, 0x80, 0x20, 0, 0xFFFFFFFF, 0xFF, mask, 0);
    name = multiplayer_player_name(second->port);
    score = second->score;
    snprintf(level_text.results[1], sizeof(level_text.results[1]), "%-10s %3ld", name, (long)score);
    multiplayer_add_text(level_text.results[1], 0xAD, 0x28, 0x80, 0x80, 0x20, 0, 0xFFFFFFFF, 0xFF, (uint32)1 << (second->port & 31), 0);
    mask = (uint32)1 << (second->port & 31);
    multiplayer_add_text("PRESS SELECT TO EXIT", 0x87, 0x50, 0x80, 0x80, 0x20, 0, 0xFFFFFFFF, 0xFF, mask, 0);
    multiplayer_play_winner_sounds();
    multiplayer_match.finished = 1;
}

void multiplayer_reset_statistics(void)
{
    uint32 idx;
    FUNCTION_MARKER(0x8005CFDC, "LEVEL2P.BIN");
    mission_stats = (MISSION_STATS){0};
    for (idx = 0; idx < 13; ++idx)
    {
        level_weapons[12 - idx].score_count = 0;
    }
}

uint32 run_multiplayer(void)
{
    PSX_RECT rect;
    uint32 idx;
    uint8 r, g, b;
    FUNCTION_MARKER(0x8005F280, "LEVEL2P.BIN");
    if (player_progress.active_cheats & 8)
        terrain.debug_mode = 1;
#ifdef _DEBUG
    printf("Entering main()...%d\n", 20);
    fflush(stdout);
#endif
    reset_game_callbacks();
    for (idx = 0; idx < 4; ++idx)
    {
        start_root_counter(0xF2000000 | idx);
    }
    multiplayer_read_parameters();
    multiplayer_initialize_services();
    multiplayer_after_services();
    r = loading_colors.to_level[0];
    g = loading_colors.to_level[1];
    b = loading_colors.to_level[2];
    rect.x = 142;
    rect.y = 207;
    rect.w = 60;
    rect.h = 6;
    ClearImage(&rect, r, g, b);
    set_game_vblank(multiplayer_vsync_callback);
    while (!(level_disp.scene_flags & 32))
    {
        multiplayer_initialize_disp(level_disp.width, level_disp.height, 400);
        level_assets.tex_variant = (player_progress.active_cheats & 2) != 0;
        multiplayer_run_scene_loop();
    }
    set_game_vblank(NULL);
    return 0;
}

uint32 multiplayer_respawn_flagged_players(void)
{
    FUNCTION_MARKER(0x8005D9F4, "LEVEL2P.BIN");
    if (level_disp.scene_flags & 0x200)
    {
        multiplayer_respawn_player(actors.players[0]);
    }
    if (level_disp.scene_flags & 0x400)
    {
        multiplayer_respawn_player(actors.players[1]);
    }
    return 0;
}

void multiplayer_set_match_limits(void)
{
    static const MATCH_LIMITS limits[8] = {
        {0xFFFFFFFF, 3600      },
        {0xFFFFFFFF, 9000      },
        {0xFFFFFFFF, 18000     },
        {0xFFFFFFFF, 37800     },
        {0xFFFFFFFF, 0xFFFFFFFF},
        {3,          0xFFFFFFFF},
        {10,         0xFFFFFFFF},
        {21,         0xFFFFFFFF},
    };
    FUNCTION_MARKER(0x8005D904, "LEVEL2P.BIN");
    multiplayer_match.limits = limits[multiplayer_settings.game_type];
}

void multiplayer_exit_mode_one_or_four(void)
{
    FUNCTION_MARKER(0x8005D788, "LEVEL2P.BIN");
}

uint32 multiplayer_weapon_set(void)
{
    FUNCTION_MARKER(0x80087870, "LEVEL2P.BIN");
    return level_assets.weapon_set;
}

void multiplayer_request_exit(void)
{
    FUNCTION_MARKER(0x8005F984, "LEVEL2P.BIN");
    level_disp.scene_flags |= 0x40;
}

static void multiplayer_queue_voice(uint32 delay, uint32 bank, uint32 sample, uint32 owner, uint32 volume, uint32 spread, uint32 pitch, uint32 variation, uint32 ramp_limit, uint32 repeat, uint32 distance_mode, uint32 flags);

void multiplayer_queue_directional_voices(uint32 owner)
{
    uint32 port, input, choice, flags, other;
    FUNCTION_MARKER(0x8007D74C, "LEVEL2P.BIN");

    port = registered_actor_slot(owner)->player.port;
    input = level_input.ports[port].buttons;
    if (input & 0x8000)
        choice = 4;
    else if (input & 0x2000)
        choice = 3;
    else if (input & 0x1000)
        choice = 1;
    else if (input & 0x4000)
        choice = 5;
    else
        choice = 2;
    switch (choice)
    {
        case 1:
            port = registered_actor_slot(owner)->player.port;
            flags = registered_actor_slot(owner)->player.flags;
            other = (port ^ 1) + 4;
            registered_actor_slot(owner)->player.flags = flags + 0x02000000;
            multiplayer_queue_voice(0, other, 5, 0, 0x20000, 0, 0x16666, 0, 0, 0, 0, 0);
            break;
        case 2:
            flags = registered_actor_slot(owner)->player.flags;
            registered_actor_slot(owner)->player.flags = flags + 0x04000000;
            multiplayer_queue_voice(0, 0, 0x35, 0, 0x20000, 0, 0x7333, 0, 0, 0, 0, 0);
            multiplayer_queue_voice(0xFFFFFFE3, 0, 0x35, 0, 0x20000, 0, 0x8CCC, 0x666, 0, 0, 0, 0);
            break;
        case 3:
            port = registered_actor_slot(owner)->player.port;
            flags = registered_actor_slot(owner)->player.flags;
            other = (port ^ 1) + 4;
            registered_actor_slot(owner)->player.flags = flags + 0x06000000;
            multiplayer_queue_voice(0, other, 5, 0, 0x20000, 0, 0x11999, 0, 0, 0, 0, 0);
            multiplayer_queue_voice(3, 0, 12, 0, 0x20000, 0, 0x14CCC, 0, 0, 0, 0, 0);
            multiplayer_queue_voice(0xFFFFFFFC, 0, 13, 0, 0x20000, 0, 0x14CCC, 0, 0, 0, 0, 0);
            multiplayer_queue_voice(2, 0, 13, 0, 0x20000, 0, 0x18000, 0, 0, 0, 0, 0);
            break;
        case 4:
            port = registered_actor_slot(owner)->player.port;
            flags = registered_actor_slot(owner)->player.flags;
            other = (port ^ 1) + 4;
            registered_actor_slot(owner)->player.flags = flags + 0x04000000;
            multiplayer_queue_voice(0, other, 5, 0, 0x20000, 0, 0x11999, 0, 0, 0, 0, 0);
            multiplayer_queue_voice(6, 0, 0x35, 0, 0x20000, 0, 0x7333, 0, 0, 0, 0, 0);
            multiplayer_queue_voice(0xFFFFFFE2, 0, 0x35, 0, 0x20000, 0, 0x8CCC, 0x666, 0, 0, 0, 0);
            break;
        case 5:
            port = registered_actor_slot(owner)->player.port;
            flags = registered_actor_slot(owner)->player.flags;
            other = (port ^ 1) + 4;
            registered_actor_slot(owner)->player.flags = flags + 0x02000000;
            multiplayer_queue_voice(0, other, 5, 0, 0x20000, 0, 0xB333, 0, 0, 0, 0, 0);
            break;
    }
    flags = registered_actor_slot(owner)->player.flags;
    registered_actor_slot(owner)->player.flags = flags & 0xF7FFFFFF;
}

void multiplayer_play_winner_sounds(void)
{
    const PLAYER_STATE *first, *second;
    uint32 winner, other;
    FUNCTION_MARKER(0x8007D5E4, "LEVEL2P.BIN");
    first = &registered_actor_slot(actors.players[0])->player;
    second = &registered_actor_slot(actors.players[1])->player;
    if (second->score < first->score)
    {
        winner = 4;
        other = 5;
    }
    else if (first->score < second->score)
    {
        winner = 5;
        other = 4;
    }
    else
        return;
    multiplayer_queue_voice(0x19, winner, 5, 0, 0x10000, 0, 0x10000, 0, 0, 0, 0, 0);
    multiplayer_queue_voice(0, 0, 0x37, 0, 0x10000, 0, 0x10000, 0, 0, 0, 0, 0);
    multiplayer_queue_voice(0, other, 5, 0, 0x10000, 0, 0x10000, 0, 0, 0, 0, 0);
}

void multiplayer_queue_start_voices(void)
{
    FUNCTION_MARKER(0x8007D528, "LEVEL2P.BIN");
    multiplayer_queue_voice(0x19, 4, 5, 0, 0x10000, 0, 0x10000, 0, 0, 0, 0, 0);
    multiplayer_queue_voice(0, 0, 0x36, 0, 0x10000, 0, 0x10000, 0, 0, 0, 0, 0);
    multiplayer_queue_voice(0, 5, 5, 0, 0x10000, 0, 0x10000, 0, 0, 0, 0, 0);
}

static void multiplayer_queue_voice(uint32 delay, uint32 bank, uint32 sample, uint32 owner, uint32 volume, uint32 spread, uint32 pitch, uint32 variation, uint32 ramp_limit, uint32 repeat, uint32 distance_mode, uint32 flags)
{
    VOICE_QUEUE *queue = &level_audio.queue;
    QUEUED_VOICE *record;
    FUNCTION_MARKER(0x8004285C, "LEVEL2P.BIN");
    record = &queue->recs[queue->write_idx];
    record->repeat = (uint8)repeat;
    record->bank = (sint8)bank;
    record->sample = (sint8)sample;
    record->ramp_limit = (uint8)ramp_limit;
    record->owner_handle = owner ? actor_slot_handle(registered_actor_slot(owner)) : 0;
    record->volume = volume;
    record->spread = spread;
    record->pitch = pitch;
    record->variation = variation;
    record->distance_mode = distance_mode;
    record->flags = flags;
    record->active = 1;
    record->delay = (sint16)delay;
    queue->write_idx = queue->write_idx + 1 & 7;
}

void multiplayer_process_voice_queue(void)
{
    VOICE_QUEUE *queue = &level_audio.queue;
    QUEUED_VOICE *record;
    uint32 owner;
    FUNCTION_MARKER(0x8004294C, "LEVEL2P.BIN");
    if (queue->read_idx == queue->write_idx)
        return;
    if (queue->channel >= 0)
        return;
    record = &queue->recs[queue->read_idx];
    if (!queue->waiting)
    {
        queue->waiting = 1;
        queue->due = level_timing.ticks + record->delay;
        return;
    }
    if (level_timing.ticks < queue->due)
        return;
    owner = resolve_actor_handle(record->owner_handle);
    queue->channel = multiplayer_play_voice(record->bank, record->sample, owner, record->volume, record->spread, record->pitch, record->variation, record->ramp_limit, record->repeat, record->distance_mode, record->flags);
    record->active = 0;
    queue->read_idx = queue->read_idx + 1 & 7;
    record = &queue->recs[queue->read_idx];
    queue->waiting = 0;
    if (record->active && record->delay < 0)
    {
        queue->channel = -1;
        record->delay = (sint16)(0u - (uint16)record->delay);
    }
}

static void multiplayer_score_line(uint32 owner, const char *text, uint32 y)
{
    uint32 identifier, channel;
    identifier = registered_actor_slot(owner)->player.port + 3 & 0xFF;
    channel = registered_actor_slot(owner)->player.port;
    multiplayer_add_text(text, 170, y, 128, 128, 128, 0, 0xFFFFFFFF, identifier, (uint32)1 << (channel & 31), 0);
}

void multiplayer_update_scoreboard(uint32 owner)
{
    const PLAYER_STATE *player;
    uint32 remaining, minutes, seconds;
    PLAYER_HUD *hud;
    const char *name;
    sint32 score;
    FUNCTION_MARKER(0x8007D0DC, "LEVEL2P.BIN");
    if (multiplayer_match.finished)
        return;
    multiplayer_clear_scoreboard(owner);
    hud = player_hud(registered_actor_slot(owner)->player.port);
    player = &registered_actor_slot(actors.players[0])->player;
    name = multiplayer_player_name(player->port);
    score = player->score;
    snprintf(hud->scores[0], sizeof(hud->scores[0]), "%-10s %3ld", name, (long)score);
    player = &registered_actor_slot(actors.players[1])->player;
    name = multiplayer_player_name(player->port);
    score = player->score;
    snprintf(hud->scores[1], sizeof(hud->scores[1]), "%-10s %3ld", name, (long)score);
    multiplayer_score_line(owner, hud->scores[0], 48);
    multiplayer_score_line(owner, hud->scores[1], 60);
    if (multiplayer_match.limits.time_limit != 0xFFFFFFFF)
    {
        minutes = 0;
        seconds = 0;
        if (level_timing.ticks < multiplayer_match.limits.time_limit)
        {
            remaining = multiplayer_match.limits.time_limit - level_timing.ticks;
            minutes = remaining / 1800;
            seconds = remaining % 1800 / 30;
        }
        snprintf(hud->clock, sizeof(hud->clock), "TIME     %2lu %02lu", (unsigned long)minutes, (unsigned long)seconds);
        multiplayer_score_line(owner, hud->clock, 72);
    }
    registered_actor_slot(owner)->player.scoreboard_visible = 1;
}

void multiplayer_count_marked_hit(uint32 player)
{
    FUNCTION_MARKER(0x8007D3EC, "LEVEL2P.BIN");
    ++registered_actor_slot(player)->player.marked_hits;
}

void multiplayer_clear_scoreboard(uint32 player)
{
    FUNCTION_MARKER(0x8007D0A4, "LEVEL2P.BIN");
    multiplayer_remove_text_id(registered_actor_slot(player)->player.port + 3 & 0xFF);
    registered_actor_slot(player)->player.scoreboard_visible = 0;
}

uint32 multiplayer_mark_attack(uint32 owner)
{
    uint32 flags;
    FUNCTION_MARKER(0x8007D408, "LEVEL2P.BIN");
    flags = registered_actor_slot(owner)->flags;
    registered_actor_slot(owner)->flags = flags | 0x10000000;
    return ++registered_actor_slot(owner)->player.marked_attacks;
}
