#ifndef MOH_HUD_H
#define MOH_HUD_H

#include "psx.h"
#include "actors.h"
#include "effects.h"

typedef struct
{
    const char *text;
    uint16 x, y;
    uint8 r, g, b, kind;
    uint32 lifetime, fade_timer, hold, mask;
    uint8 r_step, g_step, b_step, id;
} LEVEL_TEXT_ROW;

typedef struct
{
    char loaded[4], reserve[4], effects[4][4];
    char scores[4][32], clock[32];
} PLAYER_HUD;

typedef struct
{
    const char *text;
    uint32 id, complete, text_id;
} LEVEL_OBJECTIVE;

typedef struct
{
    PLAYER_HUD players[4];
    LEVEL_OBJECTIVE objectives[10];
    uint32 objective_count, primary_complete, message_y, last_message;
    char score[11], results[2][40];
    const char *ammo_labels[13];
    LEVEL_TEXT_ROW rows[50], saved[48];
    uint32 count, saved_count, captured;
} LEVEL_TEXT;

typedef struct
{
    POLY_F4 quads[10][2];
    uint16 layers;
    uint8 border, active, blend, r, g, b;
    uint32 mask;
} HUD_PANEL;

typedef struct
{
    uint32 tag, commands[9];
} HUD_PACKET;

typedef struct
{
    uint32 flags;
    uint8 active;
    sint8 depth;
    HUD_PACKET packet[2];
} HUD_PACKET_SLOT;

enum
{
    SCOPE_TRIANGLES = 30
};

typedef struct
{
    HUD_PANEL panels[9];
    POLY_F4 ring[2][2][32];
    LINE_F2 radar[2][2][8];
    POLY_F3 damage_arcs[2][4];
    POLY_FT4 compass[2];
    POLY_G3 scope[2][SCOPE_TRIANGLES];
    uint32 damage_ticks[4];
    POLY_F4 divider[2];
    HUD_PACKET_SLOT slots[12];
    uint32 pause_panel[2];
} LEVEL_PANELS;

typedef struct
{
    uint32 active, confirming, accept_pending, cancel_sel;
    uint32 port, resume_sel, confirmation_drawn, accept_sound_played;
    uint32 disconnected[2], prompt_shown[2];
    uint32 input_ready, delay, axis1, axis3;
} LEVEL_PAUSE;

typedef struct
{
    sint16 sample, bank;
} WEAPON_SOUND;

typedef struct
{
    uint32 model_id;
    sint16 recoil;
    uint16 ammo, reserve_limit, capacity;
    sint16 first_bone, second_bone;
    WEAPON_SOUND fire, equip, holster, reload;
    uint16 can_zoom, flags;
    uint32 damage;
    uint16 score_count, muzzle_bone;
    MUZZLE_OFFSET muzzle_offset;
    uint32 material_number;
} LEVEL_WEAPON;

typedef struct
{
    uint32 count, player_models;
    uint8 kinds[4];
} LEVEL_LOADOUT;

typedef struct
{
    uint8 u, v;
} LEVEL_GLYPH;

extern const char pause_controls[];
extern const char pause_insert_first[];
extern const LEVEL_GLYPH level_glyphs[60];
extern LEVEL_TEXT level_text;
extern LEVEL_PANELS level_panels;
extern LEVEL_PAUSE level_pause;
extern LEVEL_WEAPON level_weapons[13];
extern LEVEL_LOADOUT level_loadout;

uint32 hud_allocate_panel(uint32 count, uint32 border);
void hud_move_panel(HUD_PANEL *panel, uint32 x, uint32 y);
void hud_resize_panel(HUD_PANEL *panel, uint32 width, uint32 height);
void hud_tint_panel(HUD_PANEL *panel, uint32 r, uint32 g, uint32 b);
void set_ammo_labels(const uint16 *label_bits);
uint16 *weapon_magazine(PLAYER_INVENTORY *inventory, sint32 slot);
uint16 *weapon_reserve(PLAYER_INVENTORY *inventory, sint32 slot);
uint8 equipped_weapon_kind(sint32 slot);
uint32 text_buffer_begin(uint32 image, uint32 packet_idx, uint32 *limit);
const char *hud_message(uint32 id);
const char *hud_try_message(uint32 id);

#endif
