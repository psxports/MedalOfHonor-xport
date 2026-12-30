#ifndef MOH_LEVEL2P_BODY_H
#define MOH_LEVEL2P_BODY_H

#include "psx.h"
#include "models.h"

typedef struct
{
    uint32 model, bone;
    sint16 offset[4];
} PLAYER_WEAPON_MOUNT;

extern const PLAYER_WEAPON_MOUNT player_weapon_mounts[13];

void multiplayer_select_hit_reaction(uint32 owner);
void multiplayer_update_body_reaction(uint32 owner);
void multiplayer_update_body_action(uint32 owner);
uint32 multiplayer_attach_weapon(uint32 owner, uint32 reset);
uint32 multiplayer_attach_player_model(uint32 owner);
void multiplayer_build_body_matrix(uint32 owner);
void multiplayer_missing_body_clips(void);
void multiplayer_update_body_pose(uint32 owner);
void multiplayer_pose_upper_body(uint32 owner);
void multiplayer_draw_player(uint32 owner);
void multiplayer_apply_damage(uint32 owner, uint32 damage, uint32 target);
void multiplayer_add_score(uint32 player, uint32 change);
void multiplayer_register_players_ammo(void);
uint32 multiplayer_create_player(void);
void multiplayer_setup_player(uint32 owner);
void multiplayer_respawn_player(uint32 owner);
void multiplayer_start_life(void);
SCENE_DESCRIPTOR *multiplayer_find_player_desc(uint32 player);
uint32 multiplayer_select_respawn_point(uint32 owner);
void multiplayer_after_graphics_reset(void);

#endif
