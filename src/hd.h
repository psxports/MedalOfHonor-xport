#ifndef MOH_HD_H
#define MOH_HD_H

#include "psx.h"
#include "terrain.h"
#include "effects.h"

enum
{
    HD_CENTER,
    HD_LEFT,
    HD_RIGHT,
    HD_FILL,
    HD_SKY,
    HD_FILTER,
    HD_COMPASS,
    HD_NAME
};

void hd_names(uint32 channel);
void hd_partner_assets(uint32 slot, const SCENE_MATERIAL *body, const uint8 *taf, uint32 size, const uint8 *textures, uint32 bytes);
void hd_partner(uint32 object);
void hd_tracer(const void *packet, uint32 object, const uint32 *head, const uint32 *tail);
void hd_quad(const void *packet, const void *owner, const uint32 *pos, uint32 angle, uint32 scale, uint32 width, uint32 height, const EFFECT_TEXTURE *tex);
void hd_smoke(const void *packet, const uint32 *pos, uint32 angle, uint32 scale, uint32 width, uint32 height, const EFFECT_TEXTURE *tex);
void hd_explosion_fire(const void *packet);
void hd_sprite(const void *packet, uint32 object, const BILLBOARD_BANK *bank, const EFFECT_PARTICLE *particle, uint32 trail);
void hd_streak(const void *packet, uint32 object, const PARTICLE_STREAK *streak, uint32 shift, uint32 vertices);
void hd_debris(const void *packet, uint32 object, const BURST_PARTICLE *particle, sint32 scale);
void hd_motion(const void *packet, const void *owner, const void *scene);
void hd_impact_trail(const void *packet, const IMPACT_TRAIL *trail);
void hd_mark(const void *packet, const SVECTOR *points);
void hd_style(const void *packet, uint32 style);
void hd_replay_pause(void);
void hd_leave_scene(void);
void hd_face_changed(uint32 slot, uint32 index, uint32 changed_flags);
void hd_forget_region(uint32 slot);
void hd_part(uint32 owner, uint32 index, uint32 start);
void hd_weapon_matrix(uint32 object, const uint32 *words);
uint32 hd_keep_helmet(uint32 object);
void hd_keep_body(uint32 object);
void hd_actor(uint32 object, const MODEL_INSTANCE *playback, uint32 start);
void hd_start_view(uint32 index);
void hd_select(void);
uint32 hd_fade_scene(uint32 brightness);
uint32 hd_present(void);
uint32 hd_scorch(void);
uint32 hd_terrain(TSP_REGION *region, uint32 slot);
void hd_ordering_table(uint32 *table, const DRAWENV *draw, uint32 index);

typedef struct
{
    MATRIXF view;
    VECTORF eye;
    float projection, far_depth;
} HD_CAMERA;

void hd_reset_views(void);
void hd_freeze_views(void);
void hd_capture_camera(uint32 index, uint32 object, uint32 projection);
void hd_interpolate_views(float phase);
const HD_CAMERA *hd_camera(uint32 index);

#endif
