#ifndef MOH_RENDER_H
#define MOH_RENDER_H

#include "psx.h"
#include "game_types.h"
#include "models.h"

typedef struct
{
    uint32 service_phase;
    uint32 front_idx, packet_idx, clip_width, clip_height;
    uint32 second_view_pending, second_view_sent;
    uint32 width, height, proj;
    MATRIX camera;
    uint32 scene_submitted;
    uint32 scene_flags;
    DRAWENV draw[4];
    DISPENV disp[2];
    uint32 tables[2][2][512];
    uint32 *ordering;
} LEVEL_DISPLAY;

typedef struct MODEL_ORDERING
{
    uint32 pages[2][512];
} MODEL_ORDERING;

typedef struct
{
    uint8 *data;
    uint32 size, cursor, limit, prev, maximum;
} LEVEL_PACKETS;

typedef struct
{
    uint32 xy;
    uint16 z;
} MODEL_VERTEX;

typedef struct
{
    POLY_G4 bands[2][8];
    POLY_FT4 moon[2];
    SVECTOR corners[3], stars[255];
    uint8 colors[255][3];
    uint32 moon_enabled, gradient_buffer, star_buffer;
    uint16 timer;
    uint8 phase, horizon, brightness;
    uint8 r, g, b, half_r, half_g, half_b;
} LEVEL_SKY;

typedef struct MODEL_WORK
{
    MODEL_INSTANCE *playback;
    MODEL_VERTEX vertices[231];
    MODEL_VERTEX *grps[32];
    uint32 sizes[32];
    uint32 joint_limit, grp_limit, count;
} MODEL_WORK;

extern LEVEL_DISPLAY level_disp;
extern MODEL_ORDERING player_ordering[4];
extern LEVEL_PACKETS level_packets;
extern LEVEL_SKY level_sky;
extern uint32 model_sort_word;
extern uint32 cached_model_depths;

sint32 model_depth_scale(const SCENE_MATERIAL *material);
uint32 model_depth_range(const MODEL_INSTANCE *playback, sint32 *depth_out, uint32 direct, uint32 multiplayer);
uint32 emit_skeletal_mesh(MODEL_INSTANCE *playback, uint32 *ordering, uint32 direct, uint32 multiplayer, uint32 tinted);
uint32 emit_attached_triangles(const MODEL_INSTANCE *playback, uint32 *ordering, uint32 packet_idx, uint32 pass, sint32 *depth, uint32 multiplayer);
uint32 emit_model_triangles(const MODEL_INSTANCE *playback, uint32 *ordering, uint32 packet_idx, uint32 pass, sint32 *depth, uint32 direct, uint32 multiplayer);
void advance_scene_colors(void);
void prepare_sky_bands(void);
void generate_sky_stars(uint32 split);
void prepare_moon_packets(void);
uint32 sky_step(uint32 color, uint32 divisor);
void sky_band(POLY_G4 *poly, uint32 r, uint32 g, uint32 b, uint32 dr, uint32 dg, uint32 db);
void shade_sky_bands(uint32 buffer_idx, sint32 angle);
uint32 upload_tim_sequence(const uint8 *tim_stream, uint32 readable_bytes, uint32 *end);
uint32 decode_tim_sequence(const uint8 *tim_stream, uint32 readable_bytes, uint32 *end, uint16 *atlas);
void game_clear_ordering_table(uint32 *ordering_table, sint32 count);
void present_frame(DISPENV *environment);
MODEL_ORDERING *actor_model_ordering(uint32 object);
uint32 *model_ordering_page(MODEL_ORDERING *ordering, uint32 page);
uint32 *model_grp_last(uint32 *slots, uint32 count);
void allocate_level_packets(uint32 size);
void *packet_span(uint32 offset, uint32 bytes);
void loading_bar(uint32 width);

#endif
