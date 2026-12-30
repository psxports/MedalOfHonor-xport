#ifndef MOH_ACTORS_H
#define MOH_ACTORS_H

#include "psx.h"
#include "animation.h"
#include "audio.h"
#include "effects.h"
#include "game_types.h"
#include "geometry.h"
#include "models.h"
#include "regions.h"
#include "render.h"
#include "surfaces.h"

typedef struct
{
    uint32 current, mask, prev, prev_mask;
} ACTOR_TRIGGERS;

typedef void (*ACTOR_UPDATE)(uint32 owner);

typedef void (*ACTOR_DRAW)(uint32 owner);

typedef void (*ACTOR_DESTROY)(uint32 owner);

typedef uint32 (*ACTOR_HIT)(uint32 owner, uint32 shape, uint32 other, uint32 other_shape);

typedef uint32 (*ACTOR_EVENTS)(uint32 owner, uint32 events);

typedef uint32 (*ACTOR_TOUCH)(uint32 owner, uint32 other);

typedef struct
{
    uint32 idx, resource, lifetime, respawn, ticks;
    uint32 kind, message, amount, target_handle;
    uint16 variant, rounds[4];
    uint8 slots[4];
} PICKUP_STATE;

typedef struct
{
    uint32 remaining, duration, started, draw_result;
} ACTOR_VISIBILITY;

typedef struct
{
    SHORT_AXES4 local, world;
} ACTOR_CENTERS;

typedef struct
{
    SHORT_AXES lower, upper;
    uint32 hit_metric;
} ACTOR_SHAPE_BOUNDS;

typedef struct
{
    AXIS_VECTOR pos, prev_pos, delta, vel;
    uint32 acceleration, speed, speed_limit;
    AXIS_VECTOR decay;
    uint32 grounded, dir, prev_dir;
    AXIS_VECTOR rot, angular_vel, camera_rot;
    AXIS_VECTOR frame_pos, frame_rot;
    uint32 stride_scale, floor_y;
    uint16 contact_threshold;
    SHORT_AXES step;
} ACTOR_MOTION;

typedef struct
{
    SVECTOR pos;
    uint32 use_offset;
    sint16 offset_x, offset_z, idx;
} SCENE_BEARING;

typedef struct
{
    SVECTOR n;
    sint32 distance, cross_y;
} STEERING_CONTACT;

typedef struct
{
    SCENE_BEARING bearing;
    const sint16 *coord_target;
    uint32 modes, stride_ratio, default_ratio, reverse_facing;
    sint16 sight_bone, limit_idx, slow_distance;
    sint16 col_radius, bounds_radius, contact_threshold;
    sint16 limit[2], default_limit[2];
    AXIS_VECTOR saved_pos, update_pos;
    uint32 target_handle, point_idx, actor_property, point_property, coord_property;
    sint16 threshold, turn_step;
    SVECTOR facing;
    STEERING_CONTACT contacts[3];
    uint32 contact_flags;
    uint32 allocation;
    sint16 primary_range, range, view_angle;
    sint16 route, route_mode, route_point, route_step;
    uint16 spread;
} ACTOR_STEERING;

typedef struct
{
    uint32 point_idx, age, due, delay, delay_random;
    uint32 volume, volume_random, pitch, pitch_random;
    sint16 sample;
    sint8 channel, bank;
    uint8 flags;
} ACTOR_VOICE_EVENT;

typedef struct
{
    uint32 kind;
    sint16 timer;
} PEER_EFFECT;

typedef struct
{
    AXIS_VECTOR focus, eye;
    uint32 roll;
    MATRIX matrix;
} CAMERA_VIEW;

struct ACTOR_CAMERA
{
    CAMERA_VIEW view;
    uint32 eye_height, focus_height;
    AXIS_VECTOR eye_offset, eye_target, eye_default;
    AXIS_VECTOR focus_offset, focus_target, focus_default;
    AXIS_VECTOR ahead_offset, ahead_target;
    uint32 mode, blend_shift, yaw_shift, eye_yaw, focus_yaw, roll;
    AXIS_VECTOR focus, eye, ahead;
    uint32 target_handle;
    uint32 far_depth;
    uint16 shake, shake_ticks;
    SHORT_AXES offset;
    uint16 pos_shift, focus_shift, floor_y, prev_floor_y, height_shift;
};

typedef struct
{
    AXIS_VECTOR origin, target;
    uint32 mode, prev_mode;
    uint32 pitch, pitch_input, pitch_error;
    uint32 yaw, yaw_input, yaw_error;
    uint16 x, y, offset_x, offset_y, limit_x, limit_y;
} PLAYER_SIGHT;

typedef struct
{
    uint32 action, flags, frame, step;
    uint32 coefficients[12];
    AXIS_VECTOR pos, hit_src;
    uint32 damage;
    uint16 saved_frame, last_frame;
} PLAYER_BODY_ANIMATION;

typedef struct
{
    PLAYER_BODY_ANIMATION body;
    uint32 camera_bone;
    SVECTOR camera_offsets[2];
    PLAYER_SIGHT sight;
    uint32 flags, prev_flags;
    PEER_EFFECT effects[4];
    uint32 initial_lives;
    uint32 score_deadline, scoreboard_visible, switching_weapon;
    uint32 marked_hits, marked_attacks;
    uint32 hits_taken, hits_landed, scripted_actions, camera_deadline;
    sint16 score;
    uint16 spawn_count;
    uint32 effect_flags;
    const struct SCENE_MATERIAL *scope_material;
    uint32 standing_height, target_eye_height;
    uint32 shape_ticks, fire_interval, trigger_interval, fire_delay;
    uint32 kick, kick_step, charge_ticks, throw_delay, throw_ticks, trigger_held, control_delay;
    uint16 throw_frame, throw_end;
    uint32 height_limit, prev_limit, prev_grounded;
    AXIS_VECTOR hit_delta;
    uint32 recovery_handle;
    AXIS_VECTOR recovery_pos;
    uint32 damage_kind;
    uint32 proj, target_proj, proj_step;
    AXIS_VECTOR aim_origin;
    uint32 aim_vel;
    sint16 effect_count, fire_shift, damage_shift, reduction_shift, air_parameter, slow_shift;
    sint16 layout, inverted;
    uint8 port;
    sint8 analog_mode;
    uint16 hit_ticks, can_zoom;
} PLAYER_STATE;

typedef struct
{
    union
    {
        struct
        {
            uint8 slot, kind;
        } active;

        uint16 packed;
    } selection;

    uint16 reserve[4], ceiling[4], loaded[4];
} PLAYER_INVENTORY;

typedef struct
{
    uint8 prev_mode, mode, burst_delay, shots_left, shot_delay;
} ACTOR_FIRE;

struct ACTOR_PART
{
    MODEL_INSTANCE playback;
    uint32 flags, bone;
    AXIS_VECTOR scale, pos, rot;
    sint16 axis_bones[4];
    MATRIX matrix;
    AXIS_VECTOR prev_pos;
    SHORT_AXES4 offset;
    uint32 lifetime, max_bounces, bounce_count;
    uint32 friction, gravity;
    AXIS_VECTOR vel, spin;
};

typedef struct ACTOR_SLOT
{
    struct ACTOR_SLOT *next;
    DELAYED_SOUND delayed_sound;
    ACTOR_VOICE_EVENT voice_event;
    PARTICLE_BANK particle_bank;
    ACTOR_LIGHT light_effect;
    HIT_PARTICLES hit_particles;
    PARTICLE_BURST burst;
    uint32 view_handle;
    ACTOR_CAMERA camera;
    PLAYER_STATE player;
    PICKUP_STATE pickup;
    PLAYER_INVENTORY inventory;
    ACTOR_UPDATE update;
    uint32 update_stamp, recovery_stamp, bounds_stamp, pose_stamp;
    ACTOR_FIRE fire;
    ACTOR_PART parts[3], head_slot;
    uint32 part_count;
    MODEL_INSTANCE playback, body_playback;
    MODEL_ROTATION upper_body[MODEL_JOINT_LIMIT], *base_pose;
    ANIMATION_STREAM streams[2];
    uint32 condition_capacity;
    uint32 kind, flags, roles, col_mask, support_flags;

    struct
    {
        sint32 radius, height;
    } height_limit;

    SCENE_DESCRIPTOR *desc;
    uint8 script_variables[4];
    uint32 parent_handle, slot_handle;
    uint32 properties[40], property_bits;
    uint32 initial_health, health, contact_damage, voice_channel;
    uint32 frame_flags, action_flags, script_flags;
    uint32 anim_delay, damage_delay;
    sint8 slot_bone;
    ACTOR_SHAPE_BOUNDS shape_bounds;
    ACTOR_SHAPE shapes[ACTOR_SHAPE_LIMIT], *body_shapes;
    AXIS_VECTOR scale;
    sint16 score_weapon;
    SVECTOR contact_n;
    ACTOR_IMPACT impact;
    ACTOR_MOTION motion;
    ACTOR_STEERING steering;
    SHORT_AXES4 script_pos, script_rot;
    ACTOR_ANIMATION_VECTORS anim_vectors;
    MATRIX matrix, body_matrix;
    ACTOR_CENTERS centers;
    ACTOR_PLANE planes[6];
    sint16 box_corners[2][4];
    uint32 col_height;
    uint16 col_radius, plane_count;
    uint16 bounds_radius;
    sint16 bounds_bone;
    uint16 shape_count;
    uint8 identifier, aim_scale;
    ACTOR_VISIBILITY visibility;
    ACTOR_DRAW draw, saved_draw;
    ACTOR_DESTROY destroy;
    ACTOR_HIT hit;
    ACTOR_EVENTS events;
    ACTOR_TOUCH touch;
    ACTOR_TRIGGERS triggers;
    VIEW_FRUSTUM *frustum;
    uint32 generation, pending_removal;
    uint8 occupied;
    uint32 heap_reservation;
    struct LEVEL_POOL_SLOT *pool_slot;
} ACTOR_SLOT;

typedef struct
{
    uint32 base, range;
} FIRE_INTERVAL;

typedef struct
{
    uint32 model, projectile, yaw, pitch;
    FIRE_INTERVAL intervals[3];
    uint32 sample, bank;
} ACTOR_WEAPON;

typedef struct
{
    uint32 lifetime, bounces, friction, gravity;
    sint32 speed;
    uint32 vertical, unused, spin, replacement, sample, variation, bank;
    AXIS_VECTOR rot;
} DETACHED_PART_PROFILE;

typedef struct
{
    uint32 generation, count;
    ACTOR_SLOT *head;
    uint32 update_stamp, scene, light, last_special_actor;
    uint32 light_allocation;
    AXIS_VECTOR light_pos;
    uint8 detached_light;
    uint32 cameras[4], players[4], active_camera, active_player, ammo_target;
    DETACHED_PART_PROFILE part_profiles[3];
    uint32 delayed_sounds, motion_impulse, range_cached;
    sint16 first_range_third, probe_floor;
    uint32 voice_rec, voice_actor, particle_bursts, scaled_hit_count;

    struct
    {
        uint32 src_handle, handles[5];
        SHORT_AXES pos;
        uint8 count;
    } alerts;

    struct
    {
        uint8 light, static_model, aim, bounds, shape, visibility;
        uint8 scaled_hit, part_hit, rot, split_bounds;
    } serials;

    ACTOR_SLOT slots[256];
    VIEW_FRUSTUM frusta[4];
} ACTOR_REGISTRY;

struct LEVEL_POOL_SLOT
{
    uint32 release_delay, available;
};

typedef struct
{
    LEVEL_POOL_SLOT actors[5], models[5];
    uint32 occupancy, actor_count, model_count, live_count, limit;
    uint8 part_hit_active;
} LEVEL_ACTOR_POOLS;

typedef struct ACTOR_EFFECTS
{
    MUZZLE_FLASH muzzle;
    MODEL_ORDERING ordering;
    ACTOR_FADE fade;
    PROJECTILE_STATE projectile;
    BILLBOARD_BANK billboards;
    POLY_FT4 ammo_icons[2];
} ACTOR_EFFECTS;

extern ACTOR_EFFECTS actor_effects[256];
extern const ACTOR_WEAPON actor_weapons[5];
extern LEVEL_ACTOR_POOLS level_actor_pools;
extern ACTOR_REGISTRY actors;

void quad_axis(uint32 scalar, const sint16 axis[3], uint16 output[3]);
void quad_axis_sum(uint16 output[3], const uint16 delta[3]);
uint32 actor_faces_displacement(uint32 owner, const sint16 start_point[3], const sint16 end_point[3]);
uint32 actor_relative_bearing(uint32 owner, const SVECTOR *point, uint32 *angle_output);
uint32 calculate_scene_bearing(uint32 owner, SCENE_BEARING *state, uint32 idx);
void calculate_vector_angles(const sint16 *vector, uint32 *pitch_output, uint32 *heading_output);
sint32 approximate_distance(sint16 x, sint16 y, sint16 z);
uint32 physics_owner(uint32 object, uint32 peer_overlay);
void update_aim_scale(ACTOR_SLOT *actor);
uint32 *actor_property_word(ACTOR_SLOT *actor, uint32 property_idx);
uint32 actor_matches_reference(uint32 handle, uint32 object, uint32 peer_overlay);
ACTOR_SLOT *actor_slot(uint32 idx);
uint32 actor_slot_handle(const ACTOR_SLOT *slot);
uint32 actor_id(const ACTOR_SLOT *slot);
uint32 resolve_actor_handle(uint32 handle);
uint32 live_actor(uint32 object);
uint32 animation_actor(uint32 value);
uint32 animation_actor_handle(uint32 value);
uint32 actor_handle_expired(uint32 handle);
uint32 actor_handle_resolves_to(uint32 handle, uint32 owner);
void initialize_actor_slot(uint32 idx);
uint32 registered_actor_idx(uint32 object);
ACTOR_SLOT *registered_actor_slot(uint32 object);
ACTOR_TRIGGERS *actor_triggers(uint32 object);
PROJECTILE_STATE *actor_projectile(uint32 object);
uint32 projectile_shooter(const PROJECTILE_STATE *shot);
BILLBOARD_BANK *actor_billboards(uint32 object);
ACTOR_FADE *actor_fade(uint32 object);
POLY_FT4 *actor_ammo_icons(uint32 object);
MUZZLE_FLASH *actor_muzzle_flash(uint32 object);
void inverse_actor_vector(uint32 owner, const SVECTOR *input, SVECTOR *output);
void inverse_actor_points(uint32 owner, const SVECTOR *center, SVECTOR *local_center, const SVECTOR *top, SVECTOR *local_top, const SVECTOR *bottom, SVECTOR *local_bottom);
void inverse_actor_point_pair(uint32 owner, const SVECTOR *start, SVECTOR *local_start, const SVECTOR *end, SVECTOR *local_end);
void game_bind_normalization(void);
void build_actor_rot(uint32 object, MATRIX *matrix);
void build_scaled_transform(const uint32 pos[3], const uint32 rot[3], const uint32 scale[3], MATRIX *matrix);
void install_scene_matrix(MATRIX matrix);
void slot_scale(MATRIX *matrix, VECTOR *scale);
void slot_normalize(SVECTOR *vector);
uint32 player_camera(uint32 owner, uint32 multiplayer);
void transform_slot_point(uint32 owner, const MODEL_INSTANCE *playback, uint32 bone, SVECTOR *output, const SVECTOR *offset, MATRIX *matrix, uint32 multiplayer);
const sint16 *model_point(const SCENE_MATERIAL *material, uint32 idx);

#endif
