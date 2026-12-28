#ifndef MOH_LEVEL2P_MATCH_H
#define MOH_LEVEL2P_MATCH_H

#include "psx.h"

typedef struct
{
    uint32 score_limit, time_limit;
} MATCH_LIMITS;

typedef struct
{
    MATCH_LIMITS limits;
    uint32 finished;
} MULTIPLAYER_MATCH;

extern MULTIPLAYER_MATCH multiplayer_match;

void multiplayer_finish_match(void);
void multiplayer_reset_statistics(void);
uint32 run_multiplayer(void);
uint32 multiplayer_respawn_flagged_players(void);
void multiplayer_set_match_limits(void);
void multiplayer_exit_mode_one_or_four(void);
uint32 multiplayer_weapon_set(void);
void multiplayer_request_exit(void);
void multiplayer_queue_directional_voices(uint32 owner);
void multiplayer_play_winner_sounds(void);
void multiplayer_queue_start_voices(void);
void multiplayer_process_voice_queue(void);
void multiplayer_update_scoreboard(uint32 owner);
void multiplayer_count_marked_hit(uint32 player);
void multiplayer_clear_scoreboard(uint32 player);
uint32 multiplayer_mark_attack(uint32 owner);

#endif
