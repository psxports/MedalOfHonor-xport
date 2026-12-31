#ifndef MOH_EFFECTS_H
#define MOH_EFFECTS_H

#include "psx.h"
#include "game_types.h"
#include "models.h"

typedef struct
{
    uint8 phase, duration, ticks, repeats;
    uint16 flags, delay, spin, angle, width, height;
    uint32 rise;

    union
    {
        uint32 initial;
        uint16 countdown;
    } fade;

    uint32 peak, decay, brightness;
    AXIS_VECTOR pos, vel;
} EXPLOSION_PARTICLE;

typedef struct
{
    uint8 flags, delay, ticks, triangle;
    AXIS_VECTOR pos, vel;
    SHORT_AXES rot, spin;
    uint8 rgb[3];
    uint16 width, height;
} BURST_PARTICLE;

typedef struct
{
    uint32 kind;
    AXIS_VECTOR start, end;
    uint8 start_rgb[3], end_rgb[3];
} PARTICLE_STREAK;

typedef struct
{
    uint32 count, lifetime, shift;

    struct
    {
        uint16 width, height, tex_x, tex_y, clut_x, clut_y, mode, reserved;
    } texs[2];

    PARTICLE_STREAK streaks[10];
} PARTICLE_BANK;

typedef struct
{
    uint8 phase, count;
    uint32 scale, damping, acceleration;
    uint16 tex_x, tex_y, clut_x, clut_y, width, height, stride, blend;
    EXPLOSION_PARTICLE particles[40];
} LIGHT_PARTICLES;

typedef struct
{
    uint16 fire_finished, smoke_finished;
    SHORT_AXES smoke_spread;
    uint16 smoke_radius, smoke_height;
    SHORT_AXES fire_spread;
    uint16 fire_radius, fire_height, repeats, fire_count;
    uint16 quad_enabled, height_variation, base_height, radius, height;
    SHORT_AXES4 center, world, fire_origin;
    LIGHT_PARTICLES fire, smoke;
} ACTOR_LIGHT;

typedef struct ROTATING_QUAD
{
    uint32 flags, lifetime, angle, spin;
    AXIS_VECTOR pos;
    uint32 scale;
    uint8 rgb[3];
} ROTATING_QUAD;

typedef struct IMPACT_TRAIL
{
    uint32 flags, lifetime, angle, spin, scale, friction, acceleration;
    AXIS_VECTOR vel, origin, pos, prev_pos;
    uint8 rgb[3], width, height;
    uint16 corners[4][4];
} IMPACT_TRAIL;

typedef struct
{
    uint32 quads_active, trails_active;
    ROTATING_QUAD quads[5];
    IMPACT_TRAIL trails[15];
} HIT_PARTICLES;

typedef struct PARTICLE_GROUP
{
    uint32 phase;

    union
    {
        uint32 particles;

        struct
        {
            uint16 total, remaining;
        } explosion;
    } count;

    union
    {
        struct
        {
            uint32 timer, scale, damping, acceleration;
        } explosion;

        struct
        {
            uint32 scale, damping, acceleration, speed_limit;
        } burst;
    } motion;

    uint16 tex_x, tex_y, clut_x, clut_y, width, height, stride, blend;

    union
    {
        EXPLOSION_PARTICLE *explosion;
        BURST_PARTICLE *particles;
    } recs;
} PARTICLE_GROUP;

typedef struct
{
    uint32 finished[2];
    PARTICLE_GROUP grps[2];

    union
    {
        EXPLOSION_PARTICLE explosion[48];
        BURST_PARTICLE particles[19];
    };
} PARTICLE_BURST;

typedef struct MUZZLE_OFFSET
{
    sint16 x, y, z;
    uint16 label_bits;
} MUZZLE_OFFSET;

typedef struct EFFECT_PARTICLE
{
    uint32 flags;
    AXIS_VECTOR vel, pos, prev_pos;
    uint32 life, variation;
    uint16 frame, ticks;
} EFFECT_PARTICLE;

typedef struct PARTICLE_EMITTER
{
    EFFECT_PARTICLE particles[20];
    uint32 flags;
    AXIS_VECTOR origin, prev_origin;
    MATRIX matrix;
    uint16 interval, interval_range, count, count_range;
    SHORT_AXES dir, dir_range, extent;
    SHORT_AXES initial_dir, initial_dir_range, initial_extent;
    uint32 speed, speed_range;
    uint16 life, life_range;
    uint32 variation, variation_range;
    uint16 frames, frame_ticks;
    AXIS_VECTOR acceleration, initial_acceleration;
    uint32 damping, limit;
    uint16 limit_sq, cooldown, budget;
    uint8 intensity;
} PARTICLE_EMITTER;

typedef struct BILLBOARD_BANK
{
    PARTICLE_EMITTER emitter;
    uint16 tex_x, tex_y, width, height, orientation;
    POLY_FT4 packets[20][2];
    uint32 animation_frame;
} BILLBOARD_BANK;

typedef struct ACTOR_FADE
{
    uint32 flags, delay, duration, hold, scale, scale_step;
    sint16 r_step, g_step, b_step;
    uint8 r, g, b;

    union
    {
        POLY_FT4 textured[2];

        struct
        {
            DR_TPAGE mode[2];
            POLY_F4 fill[2];
        } solid;
    } packets;
} ACTOR_FADE;

typedef struct PROJECTILE_STATE
{
    LINE_G2 tracers[2];
    void (*on_fuse)(uint32 object);
    uint32 shooter, secondary_handle;
    AXIS_VECTOR rot;
    uint32 released, voice, acceleration_y, restored_flags;
    uint32 events;
    AXIS_VECTOR angular_vel;
    uint32 prev_speed;
    AXIS_VECTOR launch_pos;
    AXIS_VECTOR tracer_offset;
    uint16 flags, lifetime;
    uint8 restore_delay, fuse, grenade_preset;
} PROJECTILE_STATE;

typedef struct EFFECT_TEXTURE
{
    uint16 flags, width, height, x, y, stride, clut_x, clut_y, u_span, v_span;
    uint8 blend, frames, frame, ticks;
} EFFECT_TEXTURE;

typedef struct MUZZLE_FLASH
{
    uint16 bone, life;
    MUZZLE_OFFSET offset;
    uint32 owner;
    struct ACTOR_PART *slot;
    EFFECT_TEXTURE tex;
    POLY_FT4 packets[2];
} MUZZLE_FLASH;

typedef struct
{
    SVECTOR vertices[4];
    uint32 flags;
    uint16 u, v, width, height, clut_x, clut_y;
} IMPACT_MARK;

typedef struct
{
    uint32 cursor;
    SVECTOR last;
    IMPACT_MARK recs[100];
    POLY_FT4 packets[100][2];
} IMPACT_MARKS;

extern IMPACT_MARKS impact_marks;

void aim_from_points(uint32 origin[3], uint32 angles[3], const SVECTOR *target, const SVECTOR *start_point, const SVECTOR *end_point);
uint32 aimed_muzzle(uint32 owner, uint32 multiplayer, SVECTOR *point);
uint32 aimed_projectile(uint32 owner, uint32 projectile, uint32 multiplayer);
void calculate_aim_angles(const uint32 origin[3], const uint32 target[3], uint32 angles[3], sint32 height);
uint32 scr_fade(uint32 x, uint32 y, uint32 width, uint32 height, uint32 fade_in, uint32 fade_out, sint32 duration, sint32 input_delay, uint32 brightness, uint32 fade_target, uint32 input_mask, uint32 peer_overlay);
void advance_fade_color(ACTOR_FADE *fade);
void initialize_fade_packets(ACTOR_FADE *fade, const PSX_RECT *rect);
void initialize_flash_packets(ACTOR_FADE *fade);
uint32 create_particle_streaks(uint32 peer_overlay, uint32 x, uint32 y, uint32 z, const SVECTOR *dir, uint32 r, uint32 g, uint32 b, uint32 end_r, uint32 end_g, uint32 end_b, sint32 count, uint32 lifetime, uint32 width_shift);
uint32 emit_particle_streaks(uint32 peer_overlay, uint32 pos[3], const SVECTOR *dir, uint32 scale, sint32 count, uint32 lifetime, uint32 width_shift, const uint8 *start_color, const uint8 *end_color);
uint32 draw_billboard_quad(uint32 image, const uint32 *pos, uint32 scale, uint32 angle, const uint8 *color, struct EFFECT_TEXTURE *tex, POLY_FT4 *poly, uint32 period, uint32 depth_bias, uint32 vertical_scale, uint32 centered);
uint32 create_impact_sparks(uint32 peer_overlay, uint32 x, uint32 y, uint32 z, const SVECTOR *dir, uint32 r, uint32 g, uint32 b, uint32 unused_r, uint32 unused_g, uint32 unused_b, sint32 count, uint32 lifetime);
uint32 emit_impact_sparks(uint32 peer_overlay, uint32 pos[3], const SVECTOR *n, uint32 strength, const uint8 *start_color, const uint8 *end_color);
uint32 actor_reaction(uint32 owner, uint32 events, uint32 peer_overlay);
uint32 test_actor_visibility(uint32 owner, uint32 target, uint32 property, uint32 range, uint32 check_actors, uint32 store_result, uint32 multiplayer);
sint32 route_planar_distance(uint32 x, uint32 z);
void steer_actor_heading(uint32 object, const uint16 forward[3], const uint16 dir[4], uint32 turn, uint32 distance, uint32 (*update)(uint32));
uint32 trigger_box_contains(const sint16 *point, SCENE_DESCRIPTOR *desc);
uint32 trigger_sphere_contains(const sint16 *point, uint32 extra, const sint16 *center, uint32 radius);
uint32 trigger_cylinder_contains(const sint16 *point, const sint16 *center, uint32 radius, uint32 lower, uint32 upper);
uint32 trigger_contains_point(const sint16 *point, uint32 extra, SCENE_DESCRIPTOR *desc);
const TRIGGER_LIST *scene_trigger_list(uint32 idx);

#endif
