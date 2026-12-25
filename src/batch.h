#ifndef BATCH_H
#define BATCH_H

#include <stdarg.h>
#include "xport.h"

typedef struct
{
    uint32 spu_address, loaded;
    sint16 result;
    uint16 sample_units[256];
    sint16 pitch[256];
} LEVEL_SAMPLE_BANK;

uint16 vab_sample_pitch(uint32 sample, uint32 programs, const uint8 *header, const uint8 *keys);
uint32 upload_tim_sequence(const uint8 *resource, uint32 readable_bytes, uint32 *end);

typedef struct
{
    uint32 flags, owner, sample;
    sint16 bank;
    uint8 repeat, ramp_limit, ramp_counter, fade_length, fade_remaining, distance_mode;
    uint32 scaled_volume, volume, spread, pitch, variation;
    uint16 age, position[3];
} LEVEL_VOICE;

uint32 resolve_actor_handle(uint32 handle, uint32 multiplayer);
uint32 actor_handle_expired(uint32 handle, uint32 multiplayer);

typedef struct
{
    LEVEL_VOICE voices[24];
    LEVEL_SAMPLE_BANK banks[8];
    uint32 next_spu_address;
    uint32 blocks[2];
    uint32 transfer_pending, remaining, track_bytes, cursor;
    uint8 samples[0xA000];
    uint32 pending_keys, pan_step;
    uint8 block, key_status[24];
} LEVEL_AUDIO;

extern LEVEL_AUDIO level_audio;
uint32 sound_upload_samples(const void *samples, uint32 bytes);
void music_upload_pending(void);

typedef struct FILE_ENTRY
{
    struct FILE_ENTRY *next;
    uint32 id, size;
    char name[16];
} FILE_ENTRY;

typedef struct
{
    uint32 file_id, size, offset, consumed, remaining;
    uint8 *buffer;
    uint32 capacity, written;
    uint8 active, failed;
} LEVEL_STREAM;

typedef struct
{
    FILE_ENTRY *first;
    LEVEL_STREAM streams[2];
    uint32 resume_level;
} LEVEL_FILES;

extern LEVEL_FILES level_files;

typedef struct TSP_ANIMATION
{
    uint32 indices_offset, frames_offset;
    uint32 mode, id, frame, step;
    uint16 frame_count, face_count;
} TSP_ANIMATION;

typedef struct
{
    TSP_ANIMATION entries[32];
    uint32 count;
} TSP_ANIMATIONS;

typedef struct
{
    TSP_ANIMATIONS animations[4];
    uint8 frames[99];
    uint32 file_count, slot_count, largest_file, reading;
    uint32 initial[4], loaded[4];
    uint32 missing_count, missing[4];
    uint32 replaceable_count, replaceable[4];
} LEVEL_COMPARTMENTS;

extern LEVEL_COMPARTMENTS compartments;
void clear_file_cache(void);
#include "random.h"
#include "shell_input.h"
#include "shell_group.h"
#include "pad_serial.h"
#if defined(AP_WEB)
#include <emscripten/emscripten.h>
void native_music_frame(void);
void web_music_update(const char *path, uint32 setting, sint32 paused);
void web_music_stop(void);
void web_music_suspend(sint32 suspended);
EMSCRIPTEN_KEEPALIVE uint32 web_music_frames(void);
EMSCRIPTEN_KEEPALIVE uint32 web_music_nonzero_frames(void);
EMSCRIPTEN_KEEPALIVE uint32 web_music_error(void);
#endif
#include "psx.h"

typedef struct
{
    DRAWENV draw;
    DISPENV display;
    uint32 *secondary_ot, *primary_ot;
} SHELL_FRAME;

typedef struct
{
    DR_MODE mode;
    POLY_F4 shade;
} SHELL_FADE_PACKETS;

typedef struct
{
    SHELL_FADE_PACKETS fade[2], loading[2];
    POLY_FT4 images[2][2];
    uint32 copy[5];
} SHELL_SCREEN_PACKETS;

typedef struct
{
    PSX_RECT area;
    const uint8 *pixels;
    uint32 bytes;
} SHELL_UPLOAD;

typedef struct
{
    SHELL_FRAME frames[2], *current;
    SHELL_SCREEN_PACKETS packets;
    SHELL_MODEL *retired_models;
    SHELL_STATISTICS *retired_stats;
    uint32 mode;
    uint8 background, color[3];
    uint32 width, height, left, top, right, bottom;
    uint32 center_x, center_y, projection;
    uint8 widescreen;
    uint32 multiplier, divisor, draw_sync, vertical_sync;
    uint8 page, secondary_enabled, queue_enabled;
    SHELL_UPLOAD *queue;
    uint32 capacity, queued;
} SHELL_DISPLAY;

extern SHELL_DISPLAY shell_display;

struct SHELL_STATISTICS
{
    SHELL_STATISTICS *next_release;
    uint32 rows;
    char text[15][7];
    POLY_FT4 (*digits)[2][6];
};

void shell_write_stat(SHELL_STATISTICS *stats, uint32 row, uint32 value);
void shell_init_stat_grid(SHELL_STATISTICS *stats);
void shell_layout_stat_row(SCREEN_STATE *screen, const char *group, uint32 row, uint32 frame, uint32 x, uint32 y);
void shell_submit_stat_grid(SHELL_STATISTICS *stats);
uint32 shell_stat_float_bits(uint32 value);

typedef struct
{
    MATRIX view;
    VECTOR position, translation;
    SVECTOR rotation;
    uint16 row_sum[3];
} SHELL_CAMERA;

typedef struct
{
    SHELL_CAMERA camera;
    uint32 rejected_faces, submitted_faces;
    sint32 error;
    uint8 draw_normals, draw_bounds, bounds_color[3];
} SHELL_RENDERER;

extern SHELL_RENDERER shell_renderer;

#include "psx_gpu.h"
#include "xport_trace.h"

/* legacy draft spelling uses the supported unconditional failure boundary */
#define xport_unimplemented_failfast() XPORT_TODO

void message_callback_80069514_refs_native(XportMemoryRef packet_view, uint32 script, uint32 selected);
void message_callback_80069714_refs_native(XportMemoryRef packet_view, uint32 script);
void message_callback_800698F0_refs_native(XportMemoryRef packet_view);
void message_callback_80069968_refs_native(XportMemoryRef packet_view);
void message_callback_80069A08_refs_native(XportMemoryRef packet_view);
void message_callback_80064A34_refs_native(XportMemoryRef packet_view, uint32 handlers, uint32 handler_id);
void message_callback_80064AAC_refs_native(XportMemoryRef packet_view, uint32 handlers, uint32 handler_id);
void message_callback_80064B4C_refs_native(XportMemoryRef packet_view, uint32 handlers, uint32 handler_id);
void message_callback_80069B14_refs_native(XportMemoryRef packet_view);
void message_callback_80069B88_refs_native(XportMemoryRef packet_view);
void message_callback_80069FC4_refs_native(XportMemoryRef packet_view);
void message_callback_80064C58_refs_native(XportMemoryRef context, uint32 handlers, uint32 handler_id);
void message_callback_80064CCC_refs_native(XportMemoryRef context, uint32 handlers, uint32 handler_id);
void message_callback_80065108_refs_native(XportMemoryRef context, uint32 handlers, uint32 handler_id);
void message_callback_8006A184_refs_native(XportMemoryRef packet_view);
void message_callback_80064658_refs_native(XportMemoryRef context, uint32 handlers, uint32 handler_id);
void message_callback_80064858_refs_native(XportMemoryRef context, uint32 handlers, uint32 handler_id);

void sub_8006450C(void);
void sound_voice_volume_native(uint32 voice, sint16 *left, sint16 *right);
void level2p_sub_80064858(uint32 context, uint32 handlers, uint32 handler_id);
void level2p_sub_800684E4(uint32 owner, uint32 draw, uint32 mode);
uint32 sub_80020268(uint32 bytes);
uint32 sdk_floatsisf_bits(sint32 value);
uint32 sdk_fixunssfsi_bits(uint32 value);
uint32 sdk_divsf3_bits(uint32 left, uint32 right);
sint32 sdk_ltsf2_bits(uint32 left, uint32 right);
sint32 sdk_gtsf2_bits(uint32 left, uint32 right);
sint32 sdk_lesf2_bits(uint32 left, uint32 right);
sint32 sdk_gesf2_bits(uint32 left, uint32 right);
sint32 strcmp_guest_pair_native(uint32 left, uint32 right);
void message_callback_native_view(uint32 callback, void *view, uint32 handlers, uint32 handler_id, uint32 peer_overlay);
uint32 movement_contact_refs_native(uint32 peer_overlay, uint32 owner, XportMemoryRef normal, uint32 previous_position, XportMemoryRef contact_output);
uint32 collision_candidates_buffers_native(uint32 peer_overlay, XportMemoryRef point, uint32 radius, uint32 height, XportMemoryRef normal, uint16 auxiliary[32], uint32 planes[32], uint16 distances[32], uint32 capacity, uint32 parameter9, uint32 parameter10);
sint32 collision_select_buffers_native(uint32 peer_overlay, uint32 first, uint32 count, uint32 previous, uint32 position, uint32 radius, uint32 lower_height, const uint32 planes[32], const uint16 distances[32]);
uint32 collision_plane_query_refs_native(uint32 peer_overlay, XportMemoryRef point, uint32 radius, uint32 height, uint32 plane);
uint32 vertical_contact_refs_native(XportMemoryRef point, uint32 radius, uint32 height, uint32 first_vertex, uint32 second_vertex, uint32 third_vertex, uint32 plane);
uint32 cylinder_triangle_refs_native(XportMemoryRef point, uint32 radius, uint32 height, uint32 mode, uint32 first_vertex, uint32 second_vertex, uint32 third_vertex, uint32 plane);
void message_send_direct_native(uint32 owner, uint32 instance, uint32 event, uint32 peer_overlay);
/* TODO implement the actual game interpreter with explicit guest or host packet views */
void message_interpret_refs_native(XportMemoryRef message, uint32 peer_overlay);
uint32 sub_80067924(uint32 object);
#define level2p_sub_80067924 sub_80067924
uint32 physics_owner_native(uint32 object, uint32 peer_overlay);
/* native transports: TODO bind actual peer game callees and bounded synchronous borrows */
void level2p_angle_matrix_output_native(uint32 object, MATRIX *output);
uint32 level2p_movement_buffers_native(uint32 object, uint32 movement[2], uint32 previous, uint32 *mode_output);
sint32 level2p_ground_owner_native(uint32 object, uint32 *normal_output);
uint32 sub_8006C83C(uint32 object);
#define level_sub_8006C83C sub_8006C83C
void level_angle_matrix_output_native(uint32 object, MATRIX *output);
/* native movement transport: TODO bind the actual game callee and its borrowed buffers */
uint32 level_movement_buffers_native(uint32 object, uint32 movement[2], uint32 previous, uint32 *mode_output);
uint32 sub_8008175C(uint32 owner);
#define level2p_sub_8008175C sub_8008175C
uint32 level2p_pickup_identity_native(uint32 identity, uint32 *index, uint32 *resource);
uint32 level2p_pickup_construct_native(XportMemoryRef geometry, uint32 identity, uint32 resource);
/* peer initializers ignore geometry and operate synchronously on state */
void level2p_pickup_initialize_native(uint32 callback, uint8 geometry[100], uint32 state);
uint32 sub_800833A0(uint32 geometry, uint32 identity, uint32 resource, uint32 mode);
#define level_sub_800833A0 sub_800833A0
uint32 level_pickup_identity_native(uint32 identity, uint32 *index, uint32 *resource);
uint32 level_pickup_construct_native(XportMemoryRef geometry, uint32 identity, uint32 resource, uint32 mode);
/* main initializers read at most byte 0x5c of the synchronous descriptor */
void level_pickup_initialize_native(uint32 callback, uint32 object, uint32 mode, uint8 geometry[100], uint32 state);
sint32 level_ground_owner_native(uint32 object, uint32 *normal_output);
typedef struct {
    SPRT sprites[2][50];
    DR_MODE pages[2][25];
} SCREEN_FADE_PACKETS;
SCREEN_FADE_PACKETS *screen_fade_packets_acquire(uint32 original_address);
void screen_fade_packets_release(SCREEN_FADE_PACKETS *packets);
uint32 sub_800896A8(uint32 x, uint32 y, uint32 width, uint32 height, uint32 fade_in, uint32 fade_out, sint32 duration, sint32 input_delay, uint32 brightness, uint32 fade_target, uint32 input_mask);
#define level2p_sub_800896A8 sub_800896A8
uint32 screen_fade_native(uint32 x, uint32 y, uint32 width, uint32 height, uint32 fade_in, uint32 fade_out, sint32 duration, sint32 input_delay, uint32 brightness, uint32 fade_target, uint32 input_mask, uint32 peer_overlay);
void sub_800885B8(uint32 category, uint32 code);
#define level2p_sub_800885B8 sub_800885B8
void fatal_gradient_screen_native(uint32 category, uint32 code);
uint32 sub_80058D68(uint32 owner, uint32 command, uint32 flags);
#define level2p_sub_80058D68 sub_80058D68
uint32 level_sub_8006B5B8(uint32 flags, uint32 extra_bytes, uint32 resource_id, uint32 resource_arg,
    uint32 count72, uint32 count120, uint32 count28, uint32 material);
/* native bounds transport: TODO connect the existing game callees */
void level_instance_sphere_bounds_native(uint32 owner, const sint16 lower[4], const sint16 upper[4]);
void level_instance_box_bounds_native(uint32 owner, const sint16 lower[4], const sint16 upper[4], uint32 padding);
uint32 sub_8003EACC(uint32 end, uint32 start, uint32 normal_out, uint32 point_out, uint32 distance_out, uint32 material_out, uint32 flags);
#define level_sub_8003EACC sub_8003EACC
uint32 sub_8003EDDC(uint32 end, uint32 start, uint32 normal_out, uint32 point_out, uint32 distance_out, uint32 material_out, uint32 flags);
#define level2p_sub_8003EDDC sub_8003EDDC
uint32 shell_load_widget(SHELL_WIDGET *widget, const SHELL_DIRECTORY *primary, const SHELL_DIRECTORY *secondary, uint8 fallback);
void shell_widget_parameters(const SHELL_WIDGET *widget, SHELL_TRANSFORM *parameters, uint8 color[4]);
SHELL_MODEL *shell_create_model(const uint8 *data, uint32 bytes, const SHELL_TRANSFORM *parameters, uint32 flags, const uint8 *color, uint32 depth_bias);
void shell_lighting_delta(SHELL_LIGHT_ANIMATION *parameters, const SHELL_LIGHTING *first, const SHELL_LIGHTING *second);
void shell_begin_color(SHELL_COLOR *color, uint32 first, uint32 second);
void sub_8008D660(uint32 object);
void sub_8008B860(uint32 object);
#define level_sub_8008D660 sub_8008D660
#define level2p_sub_8008B860 sub_8008B860
void level_scaled_matrix_inputs_native(uint32 position, const uint32 *rotation, uint32 scale, MATRIX *output);
void sub_80040928(uint32 owner, uint32 index, uint32 property, uint32 threshold);
#define level2p_sub_80040928 sub_80040928
void sub_80040BC4(uint32 owner, uint32 target, uint32 property, uint32 threshold);
#define level2p_sub_80040BC4 sub_80040BC4
void sub_800407F8(uint32 owner, uint32 target, uint32 property, uint32 reverse);
#define level2p_sub_800407F8 sub_800407F8
void sub_80040180(uint32 object, uint32 velocity, uint32 direction, uint32 turn, uint32 distance);
void sub_80040490(uint32 owner, uint32 forward, uint32 direction, uint32 step, uint32 distance);
#define level_sub_80040180 sub_80040180
#define level2p_sub_80040490 sub_80040490
uint32 sub_80078350(uint32 point, uint32 radius, uint32 height, uint32 plane);
#define level_sub_80078350 sub_80078350
uint32 sub_80072F00(uint32 point, uint32 radius, uint32 height, uint32 plane);
#define level2p_sub_80072F00 sub_80072F00
sint32 vector_magnitude_native(XportMemoryRef vector);
uint32 sub_8005B32C(uint32 object, uint32 instruction, uint32 flags);
void sub_800664A0(uint32 owner, uint32 instance, uint32 event);
#define level_sub_800664A0 sub_800664A0
sint32 level_play_voice(uint32 bank, sint32 sample, uint32 object, uint32 volume, uint32 volume_random, uint32 pitch, uint32 pitch_random, uint32 state, uint32 priority, uint32 distance, uint32 flags);
uint32 sub_8005D32C(uint32 object, uint32 contact);
uint32 sub_800838AC(uint32 object, uint32 argument);
uint32 sub_8006A3BC(uint32 object, uint32 reference);
#define level_sub_8006A3BC sub_8006A3BC
uint32 sub_8006547C(uint32 object, uint32 reference);
#define level2p_sub_8006547C sub_8006547C
uint32 sub_80013698(uint32 root);
void sub_8008B3E8(uint32 root);
#define level_sub_8008B3E8 sub_8008B3E8
void sub_80089E98(uint32 root);
#define level2p_sub_80089E98 sub_80089E98
/* todo: bind the current graph, output span, capacity and stable resource lifetime */
uint32 bsp_require_native_resource(uint32 root, uint32 pending_capacity, uint32 output);
uint32 sub_8001BE24(uint32 output, uint32 format, uint32 arguments);
/* todo: bind real argument slots and typed guest references */
sint32 sprintf_guest_argument_native(void *context, PsxFormatArgumentKind kind, PsxFormatArgument *argument);
/* todo: validate the caller resource, argument and live-default profile */
void sprintf_require_native_guest_profile(uint32 output, uint32 format, uint32 arguments);
/* todo: bind correctly promoted native varargs and guest reference tokens */
sint32 sprintf_variadic_argument_native(void *context, PsxFormatArgumentKind kind, PsxFormatArgument *argument);
/* todo: validate the native variadic caller and resource lifetimes */
void sprintf_require_native_variadic_profile(uint32 output, uint32 format);
sint32 font_print_route_native(uint32 selector_or_format, uint32 arguments, uint32 *format, uint32 *values);
const char *font_text_guest_native(uint32 address, uint32 *length);
typedef void (*STREAM_CALLBACK)(void);
typedef PsxInterruptCallback (*NATIVE_CALLBACK_INSTALLER)(uint32 slot, PsxInterruptCallback callback);
/* todo: validate the native DMA callback owner, channel profile and quiescence */
void dma_require_native_callback_profile(void);
void dma_require_native_irq_profile(void);
void sub_80026754(void);
/* todo: validate the default native clock, callback owner and quiescence */
void vsync_require_native_clock_profile(void);
/* TODO bind guest callback identities and retain registration residency */
STREAM_CALLBACK stream_callback_guest_native(uint32 callback);
void sub_8001F17C(void);
PsxCallbackDriver *sub_8001CBC4(void);
/* TODO bind numeric callback-driver handles without a guest context replica */
uint32 callback_driver_guest_handle_native(PsxCallbackDriver *driver);
uint32 sub_8001E68C(void);
uint32 sub_8001AD98(void);
typedef struct
{
    uint32 mission;
    uint32 level;
    uint32 lives;
    uint8 difficulty;
    uint8 perfect;
} LEVEL_SELECTION;

extern LEVEL_SELECTION level_selection;

typedef struct
{
    uint8 to_shell[3], to_level[3];
} LOADING_COLORS;

extern LOADING_COLORS loading_colors;
void level_loading_bar(uint32 width);
uint8 *read_asset_bytes(const char *filename, uint32 *size);

void game_start_modules(void);
void main_loop_native(uint32 module, LEVEL_SELECTION *selection, uint32 pad_buffers, uint32 module_records, uint32 diagnostic_format);
void sub_8001DFD4(void);
sint32 sub_80027BDC(void);
uint32 sub_80022BBC(void);
uint32 sub_80022C54(void);
void sub_80019710(uint32 mode);
/* todo: bind the missing CD_initvol SDK operation */
void sdk_cd_initialize_volume_native(void);
/* todo: bind the callback image and actual borrowed SDK response span */
CdlCB cd_callback_image_native(uint32 callback, const char *image);
/* todo: validate the native DATA source, CD callback owner and quiescence */
void ds_require_native_callback_profile(void);
uint32 sub_80018D40(uint32 mode);
/* todo: validate the actual atomic native GPU owner and reset bindings */
void gpu_require_native_reset_profile(void);
/* todo: bind registered overlay entries with their loaded image lifetime */
void main_overlay_entry_native(uint32 module, uint32 entry);
uint32 level2p_sub_8005F280(void);
void sub_80022600(void);
/* todo: bind the registered DslRCB identity and borrowed guest buffers */
void ds_ready_callback_guest_native(uint32 callback, uint8 status, uint32 result, uint32 sector_words);
void sdk_ds_stop_native(void);
void sdk_ds_command_queue_flush_native(void);
uint32 libds_initialize_native(void);
uint32 libds_reset_native(void);
sint32 libds_read_request_native(uint8 mode, uint32 position, uint8 command, uint32 callback, sint32 count, uint32 add_prefix);
uint32 sdk_ds_command_write_native(uint8 command, uint32 parameters);
uint32 sub_80022D74(uint32 command, uint32 parameters);
uint32 sub_80022E64(uint32 command, uint32 parameters);
void sub_80023C60(uint32 destination, uint32 source);
uint32 sub_80021888(void);
uint32 sub_800218B0(void);
uint32 sub_80021748(uint32 a1, uint32 a2, uint32 a3);
uint32 sub_800216C4(uint32 a1, uint32 a2);
uint32 sub_80021444(uint32 mode, uint32 address, uint32 size);
void sub_80021388(void);
uint32 sub_800211C8(uint32 a1, uint32 a2);
uint32 sdk_spu_write_by_io_guest_native(uint32 source, uint32 bytes);
uint32 sub_80023C08(void);
uint32 sub_80029420(uint32 a1);
uint32 sub_80029448(void);
/* todo: validate the native VAB owner, allocation profile and quiescence */
void vab_require_native_close_profile(sint16 bank);
void sub_80022DF0(uint32 a1);
void sub_80022DFC(uint32 a1);
void sub_80022E08(uint32 a0);
void sub_80022E14(uint32 a1);
uint32 sub_80022E20(uint32 a0);
uint32 sub_80022E38(void);
uint32 sub_80022E48(void);
uint32 sub_80022E54(void);
uint32 sub_8001D140(uint32 callback);
uint32 sub_8001D1B0(uint32 a1);
uint32 sub_800201A4(void);
uint32 sub_8001E0EC(uint32 a0);
void require_active_level(uint32 module);
void spu_level_irq_callback_native(void);
void spu_level2p_irq_callback_native(void);
void spu_level_transfer_callback_native(void);
void spu_level2p_transfer_callback_native(void);
uint32 level_effect_quad_native_texture(uint32 position, uint32 scale, sint32 angle, const uint8 *color, const uint8 *texture, uint32 render, uint32 packet, uint32 period, uint32 depth_bias, uint32 vertical_scale, uint32 centered);
void sub_8006B234(uint32 instance, uint32 object, uint32 deferred);
void sub_8006A318(uint32 object);
void sub_80036E44(uint32 allocation);
void level_sub_8006B8F0(uint32 object);
void level_sub_8007505C(uint32 trigger);
uint32 sub_8001AB5C(uint32 counter);
uint32 sub_8001AB90(uint32 counter);
PsxInterruptCallback set_interrupt_callback(uint32 index, PsxInterruptCallback callback);
uint32 sub_8001CAD8(uint32 argument0, uint32 argument1);
uint32 sub_8001D0F0(uint32 callback);
PsxInterruptCallback set_spu_interrupt_callback(PsxInterruptCallback callback);
uint32 sub_8002ACD0(uint32 callback);
uint32 sub_80028B60(uint32 callback);
void sub_80037C70(uint32 name, uint32 source_pair, uint32 value);
uint32 sub_8001AC88(uint32 string);
typedef enum
{
    FILE_MODULE_ANY,
    FILE_MODULE_LEVEL,
    FILE_MODULE_MULTIPLAYER
} FILE_MODULE;

typedef void (*FILE_READ_CALLBACK)(void);

typedef struct
{
    FILE_READ_CALLBACK callback;
    FILE_MODULE owner;
    uint32 ready, pending;
    sint32 status;
} ASSET_READER;

extern ASSET_READER asset_reader;
void file_require_module(FILE_MODULE owner);
FILE_READ_CALLBACK file_set_read_callback(FILE_MODULE owner, FILE_READ_CALLBACK callback);
uint32 sub_8002C598(uint32 low_register, uint32 high_register);
uint32 sub_80028A74(uint32 mode, uint32 result);
void sub_8002669C(uint32 value);
void sub_800266AC(uint32 value);
void sub_80024880(uint32 state, uint32 command, uint32 buffer, uint32 count);
uint32 sub_80024B84(uint32 state);
uint32 sub_80023CAC(uint32 result);
uint32 sub_80023CDC(uint32 result);
uint32 sub_8002703C(uint32 mode, uint32 result);
uint32 sub_800272BC(uint32 mode, uint32 result);
void bios_exit_native(sint32 status);
uint32 sub_8002AD00(uint32 character);
void sub_8002ADFC(void);
sint32 sdk_atoi_guest(uint32 text);
void sub_80021B80(sint32 mode);
uint32 sub_80026AB8(uint32 value);
uint32 dma_callback_image_guest(uint32 channel, uint32 callback, const char *image);
void sdk_8002257C_ready_image_guest(uint32 callback, sint32 count, const char *image);
void ds_read_break_native(uint32 mode);
void ds_read_recovery_mode_native(uint32 enabled);
const GpuPsyqSubmit *gpu_queue_profile_native(void);
const GpuPsyqTimeout *gpu_timeout_profile_native(void);
void gpu_timeout_recover_native(void);
void gpu_submit_linked_guest_native(uint32 source);
sint32 sdk_prnt_guest_native(sint32 descriptor, uint32 format, va_list arguments);
void level_matrix_native(XportMemoryRef position, uint32 rotation, uint32 scale, XportMemoryRef output);
void level2p_matrix_native(XportMemoryRef position, uint32 rotation, uint32 scale, XportMemoryRef output);
void level_model_point_native(uint32 model, uint32 bone, XportMemoryRef output);
void level2p_model_point_native(uint32 model, uint32 bone, XportMemoryRef output);
void bone_install_controls(uint32 matrix);
void quad_matrix_native(uint32 matrix);
void quad_axis_native(uint32 scalar, uint32 axis, uint32 output);
void quad_axis_sum_native(uint32 output);
void sub_8008DAA0(void);
void sub_80090938(uint32 owner);
uint32 sub_80036DA0(uint32 size, uint32 count);
void shell_vector_delta(const uint32 first[3], const uint32 second[3], sint32 duration, uint32 output[3]);
#include "game_level_signatures.h"
#include "game_level2p_signatures.h"
void progress_new_campaign(void);
SCREEN_STATE *shell_find_screen(const char *name);
void format_guest_string_native(char *destination, uint32 capacity, uint32 format, uint32 defaults, uint32 guest_string);
typedef struct
{
    char name[64];
    uint32 size;
    uint8 *data;
} SHELL_ARCHIVE_ENTRY;

struct SHELL_DIRECTORY
{
    uint32 count, size, capacity;
    uint8 *file;
    SHELL_ARCHIVE_ENTRY entries[81];
};

typedef struct
{
    SHELL_TEXTURE_LIST *images[2];
    uint32 mode, progress, page, use_mgs;
    uint8 initialized, initial, brightness;
    uint8 entry_color[3], exit_color[3];
} SHELL_LOADING;

typedef struct
{
    SHELL_DIRECTORY work, shared;
    SHELL_LOADING loading;
    sint32 texture_error;
    uint32 arena_used, arena_capacity, image_count;
    POLY_FT4 (*image_packets)[2];
    uint8 *movie_buffers[2];
    uint8 building_screens;
    sint32 allocation_error, archive_error, element_error, frame_error;
} SHELL_RESOURCES;

typedef struct
{
    uint8 *header;
    uint32 spu_addr;
    uint16 sample_units[256];
    uint16 pitch[256];
    sint16 bank;
    uint8 loaded;
} SHELL_VAB;

typedef struct
{
    uint32 voices[53];
    uint32 rate, variation;
    sint16 slot;
    uint16 count;
    uint8 left, right;
} SHELL_SOUND_BANK;

typedef struct
{
    SHELL_SOUND_BANK *bank;
    SHELL_VAB slots[16];
    uint8 available[16];
    uint8 key_status[24], muted[24];
    uint8 cd_gain, effect_gain, init_stereo, stereo, mute, serial_volume;
    uint16 initial_volume, effect_volume;
    uint32 last_voice;
    sint32 error;
} SHELL_AUDIO;

extern SHELL_AUDIO shell_audio;
void shell_apply_audio(void);
uint32 shell_close_sound_bank(void);
SHELL_SOUND_BANK *shell_create_sound_bank(const SHELL_ARCHIVE_ENTRY *entry);
void shell_free_vab_headers(void);
void shell_init_audio(void);
SHELL_SOUND_BANK *shell_load_sound_bank(const SHELL_ARCHIVE_ENTRY *entry);
void shell_mix_cd(uint8 volume);
void shell_mute_voice(uint32 voice);
sint32 shell_open_vab(uint32 slot, const SHELL_ARCHIVE_ENTRY *entry);
uint32 shell_pick_voice(void);
void shell_play_anim_sound(sint32 sample);
void shell_play_sample(sint32 sample);
void shell_reset_vab_slots(void);
uint16 shell_sample_pitch(uint32 sample, uint32 programs, const uint8 *header);
void shell_shutdown_audio(void);
void shell_start_sample(uint32 bank, sint32 sample, uint32 voice, uint32 left, uint32 right, uint32 rate, uint32 variation);
sint32 shell_transfer_vab(uint32 slot, const SHELL_ARCHIVE_ENTRY *entry);
extern SHELL_RESOURCES shell_resources;
const SHELL_DIRECTORY *native_load_shell_resource(const char *filename, SHELL_DIRECTORY *directory);
void format_integer_native(char *destination, uint32 capacity, uint32 format, uint32 defaults, sint32 value);
SCREEN_STATE *shell_create_screen(const char *name);
void developer_set_page(SCREEN_STATE *screen, uint32 mode, uint32 category);
void evaluation_format_stats(SCREEN_STATE *screen);
void evaluation_init_stat_packets(SCREEN_STATE *screen);
void evaluation_show_weapon(SCREEN_STATE *screen);
void evaluation_submit_stat_packets(SCREEN_STATE *screen);
void postmission_format_stats(SCREEN_STATE *screen);
void postmission_init_stat_packets(SCREEN_STATE *screen);
void postmission_show_favorite_weapon(SCREEN_STATE *screen);
void postmission_show_stage(SCREEN_STATE *screen);
void postmission_show_hit_group(SCREEN_STATE *screen);
void postmission_show_rating(SCREEN_STATE *screen);
void shell_draw_screen(SCREEN_STATE *screen, uint32 mode);

void shell_release_screen_resources(SCREEN_STATE *screen);
void shell_release_statistics(SHELL_STATISTICS *stats);
void shell_prepare_level(uint32 mode);
uint32 draft_local_address(const void *buffer, uint32 bytes);

void sub_8008EFA0(uint32 owner, uint32 render_context);

uint32 sub_8006EAC0(uint32 effect);

void sub_80070704(uint32 data, uint32 parameter2, uint32 parameter3, uint32 parameter4, uint32 parameter5, uint32 parameter6, uint32 parameter7, uint32 parameter8);

void sub_8006E8D8(uint32 data, uint32 parameter2, uint32 parameter3, uint32 parameter4, uint32 parameter5, uint32 parameter6, uint32 parameter7, uint32 parameter8, uint32 parameter9, uint32 parameter10, uint32 parameter11, uint32 parameter12, uint32 parameter13, uint32 parameter14, uint32 parameter15, uint32 parameter16, uint32 parameter17, uint32 parameter18, uint32 parameter19, uint32 parameter20, uint32 parameter21, uint32 parameter22, uint32 parameter23, uint32 parameter24, uint32 parameter25, uint32 parameter26, uint32 parameter27, uint32 parameter28, uint32 parameter29, uint32 parameter30);


void sub_80046304(uint32 owner, uint32 context);

/* src/batch_1.c */
void sub_800467EC(uint32 owner);

/* src/batch_2.c */
uint32 sub_80083AB8(uint32 point, uint32 descriptor);

/* src/batch_3.c */
void sub_80083E6C(uint32 owner, uint32 descriptor);

/* src/batch_4.c */
void sub_80054378(uint32 value);
void sub_8006149C(void);
void sub_80061518(uint32 instance);

/* src/batch_5.c */
sint32 sub_8003D864(uint32 face, uint32 position);

/* src/batch_6.c */
uint32 sub_8003D698(uint32 position, uint32 face);
sint32 sub_8003D938(uint32 position, uint32 faces, uint32 indices, sint16 count, uint32 index_output, uint32 flag1, uint32 flag2);

/* src/batch_7.c */
sint32 sub_8003DABC(uint32 position, uint32 surface, uint32 index_output, uint32 flags);
uint32 surface_face_contains_native(XportMemoryRef position, uint32 face);
sint32 surface_face_height_native(uint32 face, XportMemoryRef position);
sint32 surface_faces_height_native(XportMemoryRef position, uint32 faces, uint32 indices, sint16 count, uint32 index_output, uint32 flag1, uint32 flag2);
sint32 surface_tree_height_native(XportMemoryRef position, XportMemoryRef surface, uint32 index_output, uint32 flags);
sint32 surface_floor_native(uint32 position, XportMemoryRef surface_output, uint32 mode, XportMemoryRef normal_output, uint32 flag1, uint32 flag2);

/* src/batch_8.c */
sint32 sub_8003DBD0(uint32 position, uint32 surface, uint32 index_output, uint32 flags);
sint32 sub_8003E908(uint32 position, uint32 surface, uint32 mode, uint32 info, uint32 flag1, uint32 flag2);
sint32 sub_8003EE30(uint32 position, uint32 surface_output, uint32 mode, uint32 normal_output, uint32 flag1, uint32 flag2);

/* src/batch_9.c */
sint32 sub_8003F858(uint32 owner, uint32 target);

/* src/batch_10.c */
void level_queue_voice_stop(uint32 voice, uint32 *mask);

/* src/batch_11.c */
void sub_800431EC(uint32 vector, uint32 pitch_output, uint32 heading_output);

/* pending mapped game callees */
uint32 sub_8004C1B4(uint32 owner, sint32 index, uint32 target, sint32 target_index);
uint32 sub_800719C0(uint32 parent, sint32 fire_count, sint32 smoke_count, uint32 radius, uint32 scale, uint32 property, uint32 intensity, uint32 collision_scale, uint32 geometry);
void sub_80042DF8(uint32 owner);

/* src/batch_12.c */
uint32 sub_80043E38(uint32 owner, uint32 parameter2, uint32 target, uint32 index);
uint32 sub_80044014(uint32 owner, uint32 parameter2, uint32 target, uint32 parameter4);

uint32 sub_8008E38C(uint32 model, uint32 bone, uint32 output);

/* src/batch_13.c */
void sub_80044F10(uint32 owner, uint32 origin, uint32 output, uint32 explicit_point, uint32 model, uint32 first_point, uint32 second_point);

/* src/batch_14.c */
void sub_80044EF0(uint32 owner, uint32 output);

/* src/batch_15.c */
void sub_80045160(uint32 owner, uint32 output);
void sub_80045184(uint32 owner, uint32 origin, uint32 output);

/* src/batch_16.c */
void sub_80046C50(uint32 camera, uint32 first, uint32 second);

/* src/batch_17.c */
void sub_8004701C(uint32 owner);
void sub_80046EB4(uint32 owner);

void sub_8008D050(uint32 allocation, uint32 mode);

/* src/batch_18.c */
void sub_800475C4(uint32 owner);

/* src/batch_19.c */
uint32 sub_800476C4(uint32 object, uint32 other);

/* src/batch_20.c */
void sub_8006D2D4(uint32 object, uint32 x, uint32 y, uint32 z);

/* src/batch_21.c */
void sub_8006F7AC(uint32 object, uint32 first, uint32 second, uint32 third);

/* src/batch_22.c */
void sub_800493A0(void);

/* src/batch_23.c */
void level_clear_file_cache(void);

/* src/batch_24.c */
FILE_ENTRY *level_find_cached_file(const char *filename, uint32 bytes);

/* src/batch_25.c */
void sub_8004A868(uint32 target);

/* src/batch_26.c */
void sub_8004A8F8(uint32 owner, uint32 lower, uint32 upper, uint32 padding);

void sub_80060FC4(uint32 victim, uint32 attacker);

/* src/level_damage.c */
void level_apply_damage(uint32 victim, uint32 damage, uint32 attacker);
void level_count_hit_taken(uint32 object);
void level_count_hit_landed(uint32 object);

/* src/batch_28.c */
void sub_8004ADC8(uint32 owner, uint32 input, uint32 output);
void sub_8004AEA0(uint32 owner, uint32 first, uint32 first_output, uint32 second, uint32 second_output, uint32 third, uint32 third_output);

uint32 sub_8004B0F0(uint32 start, uint32 end, uint32 owner, uint32 best, uint32 point, uint32 normal, uint32 flags);

/* src/batch_29.c */
uint32 sub_8004B624(uint32 moving, uint32 owner, uint32 best, uint32 point, uint32 normal, uint32 flags);

uint32 sub_8004C990(uint32 object, uint32 first_out, uint32 other, uint32 second_out);
uint32 sub_8004D4B4(uint32 owner, uint32 owner_shape_output, uint32 target, uint32 target_shape_output);

uint32 sub_8004C108(uint32 owner, uint32 first, uint32 second);
uint32 direction_predicate_native(uint32 owner, XportMemoryRef first, XportMemoryRef second);
#define sub_8004CB60 sub_8004C108
#define level2p_sub_8004CB60 sub_8004C108
uint32 sub_8004C968(uint32 owner, uint32 direction, uint32 squared_length, uint32 target, uint32 shape_output);
uint32 sub_8004C76C(uint32 point, uint32 direction, uint32 squared_length, uint32 target, uint32 shape_output);
uint32 sub_8004D48C(uint32 owner, uint32 direction, uint32 squared_length, uint32 target, uint32 shape_output);
void sub_8004C64C(uint32 object, uint32 mask, sint32 value, sint32 radius, sint32 other);
void sub_8004D148(uint32 owner, uint32 mask, sint32 kind, sint32 radius, sint32 power);

uint32 sub_8004CB18(uint32 object, uint32 other);
uint32 sub_8004D63C(uint32 owner, uint32 target);
uint32 sub_8004CBC8(uint32 origin, uint32 object, uint32 direction, uint32 distance_out);
uint32 sub_8004D6EC(uint32 point, uint32 target, uint32 direction, uint32 distance_output);
uint32 sub_8004CD90(uint32 object, uint32 other, uint32 direction, uint32 distance_out);
uint32 sub_8004D8B4(uint32 owner, uint32 target, uint32 direction, uint32 distance_output);
void sub_8004CDB0(uint32 object);
void sub_8004D8D4(uint32 owner);

void sub_8004CEE4(uint32 object, uint32 material, uint32 matrix, uint32 records, uint32 count, uint32 camera_mode);
void sub_8004D43C(uint32 object);

uint32 sub_8004D590(uint32 controller, uint32 mask, uint32 edge, uint32 released);
uint32 sub_8004E288(uint32 player, uint32 mask, uint32 edge, uint32 inverted);
uint32 sub_8004D670(uint32 buttons, uint32 mask, uint32 inverted);
uint32 sub_8004E368(uint32 input, uint32 mask, uint32 inverse);
uint32 sub_8004D694(uint32 count, uint32 controller, uint32 mask, uint32 edge, uint32 inverted);
uint32 sub_8004E38C(uint32 count, uint32 port, uint32 mask, uint32 edge, uint32 inverse);
void sub_8004D7DC(uint32 index, uint32 buttons);
void sub_8004E4D4(uint32 player, uint32 buttons);
void sub_8004D8DC(uint32 controller, uint32 small_motor, uint32 strength, uint32 duration, uint32 shift);
void sub_8004E5D4(uint32 player, uint32 small_motor, uint32 strength, uint32 ticks, uint32 shift);

void sub_8004D974(void);
void sub_8004E66C(void);
void sub_8004DDAC(void);
void sub_8004EB18(void);
void sub_8004DE10(void);
void sub_8004EB7C(void);

void sub_8004DE80(uint32 first_radius, uint32 second_radius, uint32 vector);
void sub_8004E01C(uint32 first_radius, uint32 second_radius, uint32 vector);
void sub_8004E1B8(uint32 first_radius, uint32 second_radius, uint32 vector);
void sub_8004EBE8(uint32 first_radius, uint32 second_radius, uint32 vector);
void sub_8004ED84(uint32 first_radius, uint32 second_radius, uint32 vector);
void sub_8004EF20(uint32 first_radius, uint32 second_radius, uint32 vector);

uint32 sub_8004E354(uint32 vector, uint32 output);
uint32 sub_8004F0BC(uint32 vector, uint32 output);

uint32 sub_8004E614(uint32 vector);
uint32 sub_8004F37C(uint32 vector);
uint32 sub_8004E798(uint32 x, uint32 y, uint32 width, uint32 height, uint32 border, uint32 red, uint32 green, uint32 blue, uint32 count, uint32 blend, uint32 mask);
uint32 sub_8004F500(uint32 x, uint32 y, uint32 width, uint32 height, uint32 border, uint32 red, uint32 green, uint32 blue, uint32 count, uint32 blend, uint32 mask);
void sub_8004E8FC(uint32 owner, uint32 channel);
void sub_8004F664(uint32 owner, uint32 channel);
void sub_8004EB98(uint32 index);
void sub_8004F900(uint32 index);
void sub_8004EBC0(uint32 index, uint32 x, uint32 y);
void sub_8004EE0C(uint32 index, uint32 width, uint32 height);
void sub_8004F21C(uint32 index, uint32 red, uint32 green, uint32 blue);


void sub_8004F928(uint32 index, uint32 x, uint32 y);
void sub_8004FB74(uint32 index, uint32 width, uint32 height);
void sub_8004FF84(uint32 index, uint32 red, uint32 green, uint32 blue);


void sub_8004F488(uint32 object);
void sub_8004F670(uint32 object, uint32 render_context);
uint32 sub_8004F700(void);
void sub_800501F0(uint32 owner);
void sub_800503D8(uint32 owner, uint32 view);
uint32 sub_800504E0(void);


uint32 sub_8004F748(uint32 flags, uint32 mode, uint32 duration, uint32 delay, uint32 red, uint32 green, uint32 blue, uint32 end_red, uint32 end_green, uint32 end_blue, uint32 rectangle);
uint32 sub_80050528(uint32 flags, uint32 delay, uint32 duration, uint32 hold, uint32 red, uint32 green, uint32 blue, uint32 target_red, uint32 target_green, uint32 target_blue, uint32 rectangle);


void sub_8004FC14(uint32 owner);
void sub_80050A08(uint32 owner);
void sub_80050B9C(uint32 owner, uint32 view);
uint32 sub_8004FE84(uint32 flags, uint32 delay, uint32 duration, uint32 hold, uint32 red, uint32 green, uint32 blue, uint32 target_red, uint32 target_green, uint32 target_blue);
uint32 sub_80050C78(uint32 flags, uint32 delay, uint32 duration, uint32 hold, uint32 red, uint32 green, uint32 blue, uint32 target_red, uint32 target_green, uint32 target_blue);


void sub_8004FDA8(uint32 owner, uint32 view);


void sub_800501B8(uint32 display);
void sub_800501CC(uint32 display, uint32 x, uint32 y);
void sub_80050FA8(uint32 display, uint32 unused, uint32 height_value);
void sub_80050FCC(uint32 display, uint32 x, uint32 y);


void sub_800502B4(uint32 display, uint32 width, uint32 height, uint32 depth);
void sub_80051120(uint32 display, uint32 width, uint32 height, uint32 distance);


void level_draw_scene(void);
void sub_800504A0(void);
void sub_8005154C(void);
void sub_800504F8(void);
void level_begin_scene(uint32 view);
uint32 sub_80050658(uint32 owner, uint32 target);
uint32 sub_800517E8(uint32 owner, uint32 target);
void sub_800506B0(uint32 owner);


void sub_80051240(uint32 display, uint32 edge);
void sub_8005134C(void);
void sub_800515A4(void);
void sub_800515F0(uint32 owner, uint32 buffer);
void sub_8005173C(void);


uint32 sub_80050720(uint32 object, uint32 resources);


void sub_8005081C(uint32 owner, uint32 model, uint32 attachment, uint32 bone);
void sub_80051840(uint32 owner, uint32 model, uint32 attachment, uint32 bone);
void attachment_point_native(uint32 target, uint32 owner, uint32 model, uint32 bone, SVECTOR *point, uint32 zero0, uint32 zero1);
void attachment_scale_native(MATRIX *matrix, VECTOR *scale);
void attachment_normalize_native(SVECTOR *vector);

/* src/batch_37.c */
uint32 sub_80050E34(uint32 state, sint32 floor_limit);
void sub_80051200(uint32 state, uint32 owner, sint32 speed, uint32 vertical_velocity, uint32 lifetime, uint32 friction, uint32 unused, uint32 gravity, uint32 max_bounces, uint32 spin_range, uint32 flags);

/* src/batch_38.c */
void sub_80051408(uint32 attachment, uint32 angles);
void sub_800514E8(uint32 owner, uint32 other);

/* pending LEVEL projectile factory, eleven semantic arguments */
uint32 sub_80045CA0(uint32 owner, uint32 first_bone, uint32 second_bone, uint32 explicit_point, uint32 first_parameter, uint32 second_parameter, uint32 timed, uint32 kind, uint32 object_flags, uint32 role_flags, uint32 state);

/* src/batch_39.c */
void sub_80052084(uint32 owner, uint32 state, uint32 bone, uint32 simple_effect, uint32 effect);
void sub_800523E4(uint32 owner, uint32 flags, uint32 parameters, uint32 bone);

/* pending ordinary game callees */
void sub_80072244(uint32 effect, uint32 position);
void sub_800727B4(uint32 pool, uint32 position, sint32 count, uint32 lifetime, uint32 horizontal_spread, uint32 vertical_spread, uint32 size, uint32 parameter, uint32 extra_flags);
uint32 sub_80045808(uint32 owner, uint32 identity, uint32 first_bone, uint32 second_bone, uint32 lifetime, uint32 speed, uint32 point, uint32 parameter8, uint32 parameter9);

/* src/batch_40.c */
void sub_80052DA4(uint32 owner);

/* pending resident callback and LEVEL game callees */
PsxInterruptCallback sound_set_irq_callback(PsxInterruptCallback callback);
void sub_8005F068(uint32 value);

/* src/batch_41.c */
void sub_80052F14(uint32 owner, uint32 instance, uint32 command);
uint32 sub_800533D4(uint32 owner, uint32 unused, uint32 command, uint32 bank, uint32 sample, uint32 pitch, uint32 pitch_random, uint32 volume, uint32 volume_random);

/* pending LEVEL no-argument factory */
uint32 sub_80074A60(void);

/* src/batch_42.c */
void sub_80053444(uint32 channel);
void sub_80053464(uint32 unused_instance, uint32 unused_owner, uint32 text_id);
uint32 sub_8005351C(uint32 owner, uint32 instance, uint32 category);

/* src/batch_43.c */
uint32 sub_800539A8(uint32 owner);
uint32 sub_800539B4(uint32 owner);

/* src/batch_44.c */
void sub_8005380C(uint32 id);
void sub_800538B0(uint32 id);
void sub_8005390C(uint32 id);
void sub_8005392C(uint32 first, uint32 second);
uint32 sub_8005394C(uint32 id);

/* pending LEVEL animation controllers */
void level_advance_face_animation(uint32 id);
void level_set_face_frame(uint32 first, uint32 second);

/* src/batch_45.c */
void sub_800539C8(uint32 owner, uint32 instance, uint32 source);

/* pending LEVEL object refresh */
void sub_8006D788(uint32 owner);

/* frame submission and resource cleanup */
void sub_80053C20(uint32 owner, uint32 view);
void level_clear_compartment(uint32 index);
void level_release_compartments(uint32 owner);
void sub_800536A8(uint32 owner, uint32 view);
void multiplayer_clear_compartment(uint32 index);
void multiplayer_release_compartments(uint32 owner);
void sub_8008C8F4(uint32 index);

/* TSP resource owners and native filename boundary */
void level_load_initial_compartments(void);
uint32 level_create_compartments(void);
void multiplayer_load_initial_compartments(void);
uint32 multiplayer_create_compartments(void);
const char *tsp_prefix_native(uint32 resource);
char *tsp_filename_native(uint32 resource, sint32 number);
FILE_ENTRY *file_list_add_path_native(const char *path, uint32 path_bytes);
FILE_ENTRY *file_list_add_name_native(const char *filename, uint32 filename_bytes);
uint32 file_name_path_native(char *path, uint32 capacity, const char *filename, uint32 filename_bytes);
uint32 file_load_refs_native(uint32 image, XportMemoryRef filename, uint32 filename_bytes, uint32 *size, uint32 buffer);
void tsp_material_load_refs_native(uint32 peer_overlay, XportMemoryRef filename, uint32 filename_bytes, uint32 index);
uint8 *file_stream_begin_refs_native(uint32 peer_overlay, XportMemoryRef filename, uint32 filename_bytes, uint32 slot, uint32 count, uint8 *buffer, uint32 *tsp_address);
void tsp_stream_load_refs_native(uint32 peer_overlay, XportMemoryRef filename, uint32 filename_bytes, uint32 index);
void tsp_resource_register_native(uint32 peer_overlay, uint32 index, uint32 data, uint32 bytes, uint32 streaming);
void tsp_resource_forget_native(uint32 allocation);
sint32 tsp_resource_span_native(uint32 root, uint32 *data, uint32 *bytes);
void printf_host_string_integer_guest(uint32 format, uint32 format_bytes, const char *string, uint32 string_bytes, sint32 value);

/* four-slot texture residency selection */
void level_reset_compartment_request(void);
void multiplayer_reset_compartment_request(void);
uint32 level_has_compartment(uint32 texture);
uint32 multiplayer_has_compartment(uint32 texture);
void level_find_missing_compartments(void);
void multiplayer_find_missing_compartments(void);
uint32 level_compartment_not_requested(uint32 texture);
uint32 multiplayer_compartment_not_requested(uint32 texture);
void level_find_replaceable_compartments(void);

/* texture requests and animation records */
void level_update_compartments(void);
void multiplayer_update_compartments(void);
void level_apply_face_frame(const TSP_ANIMATION *entry, uint32 group);
void multiplayer_apply_face_frame(const TSP_ANIMATION *entry, uint32 group);
void level_clear_face_animations(uint32 index);
void multiplayer_clear_face_animations(uint32 index);
void level_reset_face_animations(void);
void multiplayer_reset_face_animations(void);
void level_load_face_animations(uint32 data, uint32 offset, uint32 count, uint32 index);
void multiplayer_load_face_animations(uint32 data, uint32 offset, uint32 count, uint32 index);
void sub_80089B04(uint32 category, uint32 code);
/* animation advancement and frame assignment */
void multiplayer_advance_face_animation(uint32 id);
void level_set_face_frame(uint32 id, uint32 frame);
void multiplayer_set_face_frame(uint32 id, uint32 frame);

/* object effects, rendering, contact and teardown */
void sub_80054AB8(uint32 owner);
void sub_80054B80(uint32 owner, uint32 view);
uint32 sub_80054C24(uint32 owner, uint32 value, uint32 target, uint32 target_index);
void sub_80054D70(uint32 owner);
void sub_8008EE60(uint32 owner, uint32 mode);

/* pending effect renderers */
void level_sub_80072310(uint32 effects, uint32 view);
void sub_800729C0(uint32 effects, uint32 view);

/* object constructor and recovered flag callbacks */
uint32 sub_80054E14(uint32 owner, uint32 flags);
uint32 sub_80054E4C(uint32 trigger, uint32 definition);
uint32 sub_80056250(uint32 owner, uint32 flags);

/* enemy component updates and property scaling */
void sub_80055198(uint32 owner);
void sub_80055528(uint32 owner);
uint32 sub_80083728(uint32 object, uint32 position, uint32 rotation, uint32 resource, uint32 kind);

/* enemy update and original empty callback */
void sub_80055628(uint32 owner);
void sub_800563E8(void);

/* enemy contact response */
uint32 level_handle_part_hit(uint32 owner, uint32 part, uint32 target, uint32 target_index);

/* enemy rendering and teardown */
void sub_8005608C(uint32 owner, uint32 view);
void sub_80056288(uint32 owner);

/* enemy construction and flag setting */
uint32 sub_800563F0(uint32 trigger, uint32 definition);
void sub_80056AEC(uint32 owner);

/* direction classification and scalar vector utilities */
uint32 sub_80056B00(uint32 owner, uint32 point, uint32 angle_output);
uint32 relative_bearing_refs_native(uint32 owner, XportMemoryRef point, XportMemoryRef angle_output);
uint32 sub_80054510(uint32 owner, uint32 point, uint32 angle_output);
sint32 sub_80056E40(uint32 angle);
uint32 sub_80054850(uint32 angle);
uint32 sub_80056EA0(uint32 value);
uint32 sub_800548B0(uint32 value);
sint32 sub_80056EB4(uint32 vector);
uint32 sub_800548C4(uint32 vector);

/* bounded local sight queries */
uint32 sub_80056D08(uint32 owner, uint32 target, uint32 limit);
uint32 sub_80054718(uint32 owner, uint32 target, uint32 limit);

/* src/batch_56.c */
uint32 sub_80056F38(uint32 owner);
uint32 sub_80056F60(uint32 owner, uint32 target);

/* src/batch_57.c */
uint32 sub_80057474(uint32 owner, uint32 state, uint32 index);
uint32 record_bearing_state_refs_native(uint32 peer_overlay, uint32 owner, XportMemoryRef state, uint32 index);

uint32 sub_80054EB0(uint32 owner, uint32 state, uint32 index);

/* src/batch_58.c */
uint32 sub_80057768(uint32 owner, uint32 kind);
uint32 sub_8005788C(uint32 owner, uint32 first_mask, uint32 second_mask);
uint32 sub_800579F4(uint32 owner, uint32 flags, uint32 step);

uint32 sub_800551A4(uint32 owner, uint32 kind);

uint32 sub_800552C8(uint32 owner, uint32 first_mask, uint32 second_mask);

uint32 sub_80055430(uint32 owner, uint32 flags, uint32 step);

sint32 sub_80057C24(uint32 identifier);

sint32 sub_80057C8C(uint32 owner, uint32 index);

uint32 sub_80057D9C(uint32 owner, uint32 command);

uint32 sub_80055660(uint32 identifier);

uint32 sub_800556C8(uint32 owner, uint32 index);

uint32 sub_800557D8(uint32 owner, uint32 command);

/* src/batch_59.c */
uint32 sub_800580D0(uint32 owner, uint32 command, uint32 flags);
uint32 sub_800586EC(uint32 owner, uint32 command, uint32 flags);

uint32 sub_80055B0C(uint32 owner, uint32 command, uint32 flags);

uint32 sub_80058420(uint32 owner, uint32 command, uint32 flags);

uint32 sub_80055E5C(uint32 owner, uint32 command, uint32 flags);

uint32 sub_80056128(uint32 owner, uint32 command, uint32 flags);

uint32 sub_80058734(uint32 owner, uint32 command, uint32 flags);

uint32 sub_80056170(uint32 owner, uint32 command, uint32 flags);

uint32 sub_80056238(uint32 owner, uint32 command, uint32 flags);

uint32 sub_800562F0(uint32 owner, uint32 command, uint32 flags);

uint32 sub_8005898C(uint32 command);

uint32 sub_80059C2C(uint32 command);

/* src/batch_60.c */
uint32 sub_800587FC(uint32 owner, uint32 command, uint32 flags);
uint32 sub_800588B4(uint32 owner, uint32 command, uint32 flags);

uint32 sub_800589E8(uint32 owner, uint32 command, uint32 flags);

uint32 sub_80056424(uint32 owner, uint32 command, uint32 flags);

uint32 sub_800564F0(uint32 owner, uint32 command, uint32 flags);

uint32 sub_80058C38(uint32 owner, uint32 command);

uint32 sub_80058C58(uint32 owner, uint32 command);

uint32 sub_80056674(uint32 owner, uint32 command);

uint32 sub_80056694(uint32 owner, uint32 command);

uint32 sub_80058C78(uint32 owner, uint32 command);

uint32 sub_800566B4(uint32 owner, uint32 command);

uint32 sub_8008034C(uint32 owner);

/* src/batch_61.c */
uint32 sub_80058AB4(uint32 owner, uint32 command, uint32 flags);

/* src/batch_62.c */
uint32 sub_80058A84(uint32 command);
uint32 sub_80058A8C(uint32 owner, uint32 command);
uint32 sub_80058AAC(uint32 command);
uint32 sub_800564C0(uint32 command);
uint32 sub_800564C8(uint32 owner, uint32 command);
uint32 sub_800564E8(uint32 command);

/* src/batch_63.c */
uint32 sub_80058F7C(uint32 command);
uint32 sub_80059884(uint32 command);
uint32 sub_80059F30(uint32 command);
uint32 sub_8005C654(uint32 owner, uint32 command);
uint32 sub_8005C974(void);
uint32 sub_800563C8(uint32 command);
uint32 sub_800569B8(uint32 command);
uint32 sub_800572C0(uint32 command);
uint32 sub_80057668(uint32 command);
uint32 sub_8005796C(uint32 command);
uint32 sub_80059808(uint32 command);
uint32 sub_80059A2C(uint32 owner, uint32 command);
uint32 sub_8005A0EC(uint32 owner, uint32 command);
uint32 sub_8005A1A8(uint32 command);
uint32 sub_8005A1B0(void);

void sub_8006D544(uint32 owner);

/* src/batch_64.c */
uint32 sub_80059008(uint32 owner, uint32 command, uint32 flags);
uint32 sub_8005908C(uint32 owner, uint32 command);
uint32 sub_80059484(uint32 owner, uint32 command);

uint32 sub_80058F84(uint32 owner, uint32 command, uint32 flags);
uint32 sub_800590B4(uint32 owner, uint32 command, uint32 flags);
uint32 sub_800569C0(uint32 owner, uint32 command, uint32 flags);
uint32 sub_80056A44(uint32 owner, uint32 command, uint32 flags);
uint32 sub_80056AC8(uint32 owner, uint32 command);
uint32 sub_80056AF0(uint32 owner, uint32 command, uint32 flags);
uint32 sub_80056EC0(uint32 owner, uint32 command);

uint32 sub_80059218(uint32 owner, uint32 command, uint32 flags);
uint32 sub_80056B68(uint32 owner, uint32 command, uint32 flags);
uint32 sub_80056C00(uint32 owner, uint32 command, uint32 flags);
uint32 sub_80056C54(uint32 owner, uint32 command, uint32 flags);
uint32 sub_80056CA8(uint32 owner, uint32 command);

/* src/batch_65.c */
uint32 sub_8005912C(uint32 owner, uint32 command, uint32 flags);
uint32 sub_800591C4(uint32 owner, uint32 command, uint32 flags);
uint32 sub_8005926C(uint32 owner, uint32 command);

uint32 sub_800594AC(uint32 owner, uint32 command, uint32 flags);
uint32 sub_80059500(uint32 owner, uint32 command, uint32 flags);
void sub_8008DAA8(uint32 model, uint32 value);
uint32 sub_80056CDC(uint32 owner, uint32 command, uint32 flags);
uint32 sub_80056D8C(uint32 owner, uint32 command, uint32 flags);
uint32 sub_80056E3C(uint32 owner, uint32 command, uint32 flags);
uint32 sub_80056EE8(uint32 owner, uint32 command, uint32 flags);
uint32 sub_80056F3C(uint32 owner, uint32 command, uint32 flags);
void sub_8008BCDC(uint32 model, uint32 value);

/* src/batch_66.c */
uint32 sub_800592A0(uint32 owner, uint32 command, uint32 flags);
uint32 sub_80059350(uint32 owner, uint32 command, uint32 flags);
uint32 sub_80059400(uint32 owner, uint32 command, uint32 flags);

uint32 sub_8005959C(uint32 owner, uint32 command, uint32 flags);
uint32 sub_80056FD8(uint32 owner, uint32 command, uint32 flags);
uint32 sub_80057154(uint32 owner, uint32 command, uint32 flags);

/* src/batch_67.c */
uint32 sub_80059718(uint32 owner, uint32 command, uint32 flags);

uint32 sub_800599E4(uint32 owner, uint32 command, uint32 flags);
uint32 sub_800572D8(uint32 owner, uint32 command, uint32 flags);
uint32 sub_80057420(uint32 owner, uint32 command, uint32 flags);
uint32 sub_800574A4(uint32 owner, uint32 command, uint32 flags);
uint32 sub_80057544(uint32 owner, uint32 command, uint32 flags);
uint32 sub_800575C8(uint32 owner, uint32 command, uint32 flags);

/* src/batch_68.c */
uint32 sub_8005989C(uint32 owner, uint32 command, uint32 flags);
uint32 sub_80059A68(uint32 owner, uint32 command, uint32 flags);
uint32 sub_80059B08(uint32 owner, uint32 command, uint32 flags);
uint32 sub_80059B8C(uint32 owner, uint32 command, uint32 flags);

uint32 sub_80059C88(uint32 owner, uint32 command, uint32 flags);
uint32 sub_80059E40(uint32 owner, uint32 command, uint32 flags);
uint32 sub_800576C4(uint32 owner, uint32 command, uint32 flags);
uint32 sub_80057804(uint32 owner, uint32 command, uint32 flags);
uint32 sub_8005787C(uint32 owner, uint32 command, uint32 flags);
uint32 sub_800578F4(uint32 owner, uint32 command, uint32 flags);
void sub_8005CAAC(uint32 owner, uint32 field, uint32 value);
void sub_8005CB54(uint32 owner, uint32 field, uint32 value);

/* src/batch_69.c */
uint32 sub_80059DC8(uint32 owner, uint32 command, uint32 flags);
uint32 sub_80059EB8(uint32 owner, uint32 command, uint32 flags);

uint32 sub_80059F38(uint32 owner, uint32 command, uint32 flags);
uint32 sub_80057974(uint32 owner, uint32 command, uint32 flags);
uint32 sub_800579F8(uint32 owner, uint32 command, uint32 flags);
uint32 sub_80057A7C(uint32 owner, uint32 command, uint32 flags);

/* src/batch_70.c */
uint32 sub_80059FBC(uint32 owner, uint32 command, uint32 flags);
uint32 sub_8005A040(uint32 owner, uint32 command, uint32 flags);

uint32 sub_8005A574(uint32 owner, uint32 command, uint32 flags);
uint32 sub_80057FB0(uint32 owner, uint32 command, uint32 flags);

void sub_8005AB04(uint32 owner);
void sub_8005ABA0(uint32 owner);
void sub_8005ABEC(uint32 state);
void sub_80058540(uint32 owner);
void sub_800585DC(uint32 owner);
void sub_80058628(uint32 state);
uint32 sub_8005AC00(uint32 owner, uint32 command, uint32 flags);
uint32 sub_8005863C(uint32 owner, uint32 command, uint32 flags);

uint32 sub_8005B23C(uint32 owner, uint32 command, uint32 flags);
uint32 sub_80058BF4(uint32 owner, uint32 command, uint32 flags);

/* src/batch_71.c */
uint32 sub_8005B1B8(uint32 owner, uint32 command, uint32 flags);

/* src/batch_72.c */
uint32 sub_8005B7F0(uint32 owner, uint32 command, uint32 flags);
uint32 sub_8005B8EC(uint32 owner, uint32 command, uint32 flags);
uint32 sub_8005BAC4(uint32 owner, uint32 command, uint32 flags);

/* retained command record handlers */
uint32 sub_80059288(uint32 owner, uint32 command, uint32 flags);
uint32 sub_80059384(uint32 owner, uint32 command, uint32 flags);
uint32 sub_8005955C(uint32 owner, uint32 command, uint32 flags);

/* retained interpreter control handlers */
uint32 sub_8005BC74(uint32 owner, uint32 command, uint32 flags);
uint32 sub_8005BD70(uint32 command);
uint32 sub_8005970C(uint32 owner, uint32 command, uint32 flags);

/* retained command animation, masks and query handlers */
uint32 sub_8005BF2C(uint32 owner, uint32 command, uint32 flags);
uint32 sub_8005BF94(uint32 owner, uint32 command);
uint32 sub_8005985C(uint32 owner, uint32 command, uint32 flags);
uint32 sub_800599C4(uint32 owner, uint32 command, uint32 flags);
uint32 sub_80059A44(uint32 owner, uint32 command, uint32 flags);
uint32 sub_80059A98(uint32 owner, uint32 command, uint32 flags);
uint32 sub_80059B44(uint32 owner, uint32 command, uint32 flags);
uint32 sub_80059BC8(uint32 owner, uint32 command, uint32 flags);
uint32 sub_80059C4C(uint32 owner, uint32 command, uint32 flags);

/* src/batch_73.c */
uint32 sub_8005BDC4(uint32 owner, uint32 command, uint32 flags);
uint32 sub_8005BFAC(uint32 owner, uint32 command, uint32 flags);
uint32 sub_8005C000(uint32 owner, uint32 command, uint32 flags);
uint32 sub_8005C0AC(uint32 owner, uint32 command, uint32 flags);
uint32 sub_8005C130(uint32 owner, uint32 command, uint32 flags);
uint32 sub_8005C1B4(uint32 owner, uint32 command, uint32 flags);

/* retained command restore, model and event handlers */
uint32 sub_8005C210(uint32 owner, uint32 command, uint32 flags);
uint32 sub_80059CA8(uint32 owner, uint32 command, uint32 flags);
uint32 sub_80059D00(uint32 owner, uint32 command, uint32 flags);
uint32 sub_80059D98(uint32 owner, uint32 command, uint32 flags);
uint32 sub_80059E30(uint32 owner, uint32 command, uint32 flags);
uint32 sub_8005A130(uint32 owner, uint32 command, uint32 flags);

/* src/batch_74.c */
uint32 sub_8005C268(uint32 owner, uint32 command, uint32 flags);
uint32 sub_8005C300(uint32 owner, uint32 command, uint32 flags);
uint32 sub_8005C398(uint32 owner, uint32 command, uint32 flags);
uint32 sub_8005C698(uint32 owner, uint32 command, uint32 flags);

/* pending ordinary game creation boundary */
uint32 sub_8005EA54(uint32 kind, sint32 identifier, uint32 type, uint32 parameter4, uint32 parameter5, uint32 parameter6, uint32 parameter7, uint32 parameter8, uint32 parameter9);

/* src/batch_75.c */
uint32 sub_8005C710(uint32 owner, uint32 command, uint32 flags);

/* reviewed property mutation primitives */
void sub_8005C97C(uint32 owner, uint32 field, uint32 value);
void sub_8005A1B8(uint32 owner, uint32 field, uint32 value);
void sub_8005CB00(uint32 owner, uint32 field, uint32 value);
void sub_8005A2E8(uint32 owner, uint32 field, uint32 value);
void sub_8005A33C(uint32 owner, uint32 field, uint32 value);
void sub_8005A390(uint32 owner, uint32 field, uint32 value);

/* reviewed property addressing and interpreter boundaries */
void sub_8005D104(uint32 owner);
uint32 sub_8005D138(uint32 index, uint32 owner);
uint32 sub_8005D148(uint32 position, uint32 flags, uint32 value, uint32 owner);
uint32 sub_8005D18C(uint32 cursor, uint32 owner, uint32 state, uint32 frame, uint32 mode, uint32 layer);
void sub_8005A940(uint32 owner);
uint32 sub_8005A974(uint32 index, uint32 owner);
uint32 sub_8005A984(uint32 position, uint32 flags, uint32 value, uint32 owner);
uint32 sub_8005A9C8(uint32 cursor, uint32 owner, uint32 state, uint32 frame, uint32 mode, uint32 layer);

/* src/batch_77.c */
void sub_8005D238(uint32 owner, uint32 first_point, uint32 second_point);

/* retained peer actor callbacks and factory */
void sub_8005AA78(uint32 owner);
uint32 sub_8005AAA4(uint32 instance, uint32 data);

/* src/batch_78.c */
uint32 sub_8005D678(uint32 instance, uint32 data);
void sub_8005D8B0(uint32 owner, uint32 render_context);

/* src/batch_79.c */
void sub_8005DA24(uint32 owner);

/* src/batch_80.c */
uint32 sub_8005E288(uint32 owner, uint32 other);
uint32 sub_8005E2AC(uint32 instance, uint32 data);
void sub_8005E4E4(uint32 owner);
uint32 sub_8005E510(uint32 instance, uint32 data);
void sub_8005E61C(uint32 owner);
uint32 sub_8005E648(uint32 instance, uint32 data);

/* src/batch_81.c */
void sub_8005E760(uint32 owner);

/* src/batch_82.c */
void sub_8005EDF8(uint32 owner);
void sub_8005F008(uint32 owner);


/* retained text record families */
void sub_8005F260(void);
void sub_8008A554(void);
void sub_8005ABD0(void);
void sub_80089004(void);
sint32 sub_8005F28C(uint32 text, uint32 x, uint32 y, uint32 red, uint32 green, uint32 blue, uint32 kind, uint32 duration, uint32 identifier, uint32 mask, uint32 output);
uint32 sub_8005ABFC(uint32 text, uint32 x, uint32 y, uint32 red, uint32 green, uint32 blue, uint32 kind, uint32 duration, uint32 identifier, uint32 mask, uint32 output);

/* retained text fade and removal families */
uint32 sub_8005F3E8(uint32 text, uint32 x, uint32 y, uint32 red, uint32 green, uint32 blue, uint32 kind, uint32 size, uint32 identifier, uint32 mask, uint32 tag, uint32 duration, uint32 red_step, uint32 green_step, uint32 blue_step, uint32 output);
uint32 sub_8005AD58(uint32 text, uint32 x, uint32 y, uint32 red, uint32 green, uint32 blue, uint32 kind, uint32 size, uint32 identifier, uint32 mask, uint32 tag, uint32 duration, uint32 red_step, uint32 green_step, uint32 blue_step, uint32 output);
void sub_8005F5A0(uint32 index);
void sub_8005AF10(uint32 index);
void sub_8005F60C(uint32 type);
void sub_8005AF7C(uint32 tag);

/* retained text update pair */
void sub_8005F69C(void);
void sub_8005B00C(void);

/* retained text rendering and spatial selection */
sint32 sub_8005F86C(uint32 ordering_table, uint32 buffer, uint32 channel);
uint32 sub_8005B1DC(uint32 ordering_table, uint32 buffer, uint32 channel);
void sub_8005FB20(void);
void sub_8005B490(void);
uint32 sub_8005FB94(sint32 x, sint32 z, uint32 index);
uint32 sub_8005B504(uint32 x, uint32 z, uint32 group);
uint32 text_buffer_begin_native(uint32 image, uint32 buffer, uint32 *limit);

/* retained ground query families */
uint32 sub_8005FC00(uint32 point, uint32 polygon);
uint32 sub_8005B570(uint32 point, uint32 polygon);
sint32 sub_8005FDCC(uint32 polygon, uint32 point);
sint32 sub_8005B73C(uint32 face, uint32 position);
sint32 sub_8005FEA0(uint32 point, uint32 polygons, uint32 indices, sint32 count, uint32 face_out);
uint32 sub_8005B810(uint32 position, uint32 faces, uint32 indices, uint32 count, uint32 index_out);

/* retained ground tree and normal wrappers */
sint32 sub_80060034(uint32 point, uint32 leaf_out, uint32 face_out);
uint32 sub_8005B9A4(uint32 point, uint32 leaf_out, uint32 face_out);
sint32 sub_80060138(uint32 position, uint32 leaf_out, uint32 normal_out);
uint32 sub_8005BAA8(uint32 position, uint32 leaf_out, uint32 normal_out);
void sub_800604D0(uint32 buffer);
sint32 ground_tree_point_native(uint32 image, const sint16 *point, uint32 leaf_out, uint32 face_out);
/* TODO bind native semantic outputs without recreating a guest CPU frame */
sint16 ground_candidate_native(uint32 image, uint32 position, uint32 *leaf, uint32 *normal);
sint16 ground_query_position_native(uint32 image, const uint32 *position, uint32 index_out, uint32 *normal, uint32 position_alias);
sint32 level_sub_8006028C(uint32 position, uint32 index_out, uint32 normal_out);
sint32 level_sub_800603DC(uint32 object, uint32 normal_out);

/* retained radial GPU effects */
void sub_80060548(void);
void sub_800606E0(uint32 color);
uint32 sub_80060924(uint32 object, uint32 buffer_index);

/* retained radial HUD renderer */
void sub_80060AFC(uint32 object);

/* retained trigger factory families */
void sub_80061158(void);
uint32 sub_80061168(uint32 type, uint32 resource);
uint32 sub_8005C838(uint32 kind, uint32 parameter);
void sub_8005C8A0(uint32 owner);
uint32 sub_8005C968(uint32 instance, uint32 parameter);

/* src/batch_85.c */
void sub_80061160(void);
void sub_800611D0(uint32 owner);
uint32 sub_80061244(uint32 resource, uint32 parameter);

/* retained material dispatch and ordered initialization */
uint32 sub_80061350(uint32 trigger, uint32 material);
void sub_80061568(void);
void sub_8005CB80(void);
void sub_80061590(void);
void sub_80061598(void);
uint32 sub_800905C0(uint32 trigger, uint32 material);
uint32 sub_8005E7B0(uint32 instance, uint32 data);

/* retained frame loop and slot reset */
void sub_800616D4(void);
void level_reset_statistics(void);
void level2p_reset_statistics(void);
/* retained shutdown boundary */
void sub_8005CC20(void);

/* src/batch_86.c */
void sub_80061600(void);

/* retained player inventory and mission reset */
void sub_80061A2C(uint32 player, uint32 state);
void sub_8005D0DC(uint32 owner, uint32 state);
void sub_80061D08(uint32 player, uint32 mode);
void sub_80061DE0(void);
void sub_8005D45C(void);

/* src/level_exit.c */
void level_publish_result(void);
void level_exit(uint32 mode);

/* src/batch_88.c */
void sub_80062358(void);
uint32 sub_800624AC(void);

/* src/batch_89.c */
uint32 sub_800624CC(uint32 controller);
uint32 sub_80062544(uint32 controller);
uint32 sub_80075E7C(uint32 controller, uint32 record, uint32 source, uint32 gated);

/* src/batch_91.c */
void sub_8008B3C4(void);
void sub_8008B3CC(void);
void sub_8008B3DC(void);

/* src/batch_92.c */
void level_show_return_screen(uint32 mode);
void sub_8006488C(uint32 object, uint32 property);

/* src/batch_93.c */
void sub_80064AE4(uint32 object, uint32 property);
void sub_80064EC8(uint32 object, uint32 property);

/* src/batch_94.c */
void sub_800654E8(uint32 object, uint32 property);
void sub_800658A0(uint32 object, uint32 property);
void sub_80065B24(uint32 object, uint32 property);

/* src/batch_95.c */
void sub_80065F34(uint32 owner, uint32 instance, uint32 property);

/* src/batch_96.c */
void sub_800660F4(uint32 flags, uint32 object);

uint32 level_message_owner_matches(uint32 handle, uint32 owner);
uint32 level2p_message_owner_matches(uint32 handle, uint32 owner);

/* src/batch_97.c */
uint32 sub_8006949C(uint32 offset, uint32 alignment);

/* src/batch_98.c */
void sub_800698F0(uint32 packet_view);
void sub_80069968(uint32 packet_view);
void sub_80069A08(uint32 packet_view);

/* src/batch_99.c */
void sub_80069F6C(void);

/* src/batch_100.c */
void sub_80069ACC(void);
void sub_80069B14(uint32 packet_view);
void sub_80069B88(uint32 packet_view);
void sub_80069CC4(void);
void sub_80069FC4(uint32 packet_view);

uint32 sub_800536F4(uint32 owner, uint32 instance, uint32 selector);

/* src/batch_101.c */
void sub_80069D5C(void);
void sub_80069E44(void);
void sub_80069E84(void);
void sub_80069EC4(void);
void sub_80069F2C(void);
void sub_8006A038(void);
void sub_8006A0C8(void);
void sub_8006A184(uint32 packet_view);

/* dispatch known selector callbacks for the active overlay */
uint32 script_selector_call_native(uint32 target, uint32 owner, uint32 instance, uint32 entry);

/* src/batch_103.c */
uint32 sub_800158AC(uint32 destination, uint32 value, sint32 bytes);
void sub_8008EC4C(uint32 allocation);
void sub_8008ECA0(uint32 allocation, uint32 deferred);


/* pending LEVEL movement callees */
void sub_800404E8(uint32 owner, uint32 target, uint32 property, uint32 reverse);
void sub_80040618(uint32 owner, uint32 index, uint32 property, uint32 threshold);
void sub_800408B4(uint32 owner, uint32 target, uint32 property, uint32 threshold);

/* src/batch_104.c */
void level_reset_sample_banks(void);
void level_release_sample_bank(uint32 index);

/* src/batch_105.c */
uint32 level_restart_voice(uint32 bank, sint32 sample, uint32 owner, uint32 volume, uint32 spread, uint32 pitch, uint32 variation, uint32 unused, uint32 repeat, uint32 channel, uint32 mode);
void sub_800427CC(void);

/* src/batch_106.c */
uint32 level_play_voice_zero(uint32 bank, sint32 sample, uint32 owner, uint32 volume, uint32 spread, uint32 pitch, uint32 variation, uint32 state, uint32 priority, uint32 mode, uint32 flags);

/* src/batch_108.c */
void sub_80044120(uint32 owner);

/* src/batch_109.c */
uint32 sub_80045F14(uint32 owner, uint32 yaw, uint32 pitch, uint32 roll, uint32 offset, uint32 first, uint32 second, uint32 damage, uint32 resource, uint32 object_flags, uint32 extra_flags, uint32 final);

/* src/batch_113.c */
uint32 sub_80074898(uint32 kind);

/* src/batch_115.c */
void sub_8009053C(uint32 owner, uint32 render_context);
void sub_80090578(uint32 owner);

/* src/batch_116.c */
uint32 sub_800708F0(uint32 x, uint32 y, uint32 z, uint32 direction, uint32 red, uint32 green, uint32 blue, uint32 end_red, uint32 end_green, uint32 end_blue, sint32 count, uint32 lifetime, uint32 parameter);
uint32 sub_8006BB08(uint32 x, uint32 y, uint32 z, uint32 direction, uint32 red, uint32 green, uint32 blue, uint32 end_red, uint32 end_green, uint32 end_blue, sint32 count, uint32 lifetime, uint32 parameter);

void shell_fade_out(void);

/* src/audio_menu.c */
void audio_menu_event(SCREEN_STATE *screen, uint32 event);

void shell_load_screen_resource(SCREEN_STATE *screen, const char *name, uint8 generated_path);
void calibration_select_feedback(SCREEN_STATE *screen, sint32 selection);
void calibration_set_mode(SCREEN_STATE *screen, uint32 mode);
void calibration_show_group_images(SCREEN_STATE *screen, uint32 enabled);

/* src/batch_119.c */
void calibration_enter(SCREEN_STATE *screen);

void calibration_reset_stick(void);
void calibration_sample(SCREEN_STATE *screen, uint32 axis, STICK_POINT *output);

/* src/batch_120.c */
void calibration_event(SCREEN_STATE *screen, uint32 event);


/* src/batch_122.c */
void calibration_draw(SCREEN_STATE *screen);


/* src/batch_123.c */
uint32 calibration_input(SCREEN_STATE *screen);

uint32 movie_is_briefing(SCREEN_STATE *screen);
uint32 movie_is_gallery(SCREEN_STATE *screen);
uint32 draft_missing_call(uint32 address, ...);

/* src/batch_124.c */
void movie_screen_event(SCREEN_STATE *screen);

/* src/batch_126.c */
void shell_copy_frame_border(const DVECTOR *position);
void layout_menu_event(SCREEN_STATE *screen, uint32 event);

/* src/controls_menu.c */
void controls_menu_event(SCREEN_STATE *screen, uint32 event);
void controls_bind_player(SCREEN_STATE *screen);
void controls_update_visibility(SCREEN_STATE *screen);

void enigma_reset(void);
void enigma_disarm(void);
void enigma_open(SCREEN_STATE *screen);
void enigma_clear_letters(SCREEN_STATE *screen);
void enigma_close(SCREEN_STATE *screen);
void enigma_handle_event(SCREEN_STATE *screen, uint32 event);

typedef struct
{
    uint16 mode, width, x, y, image_width, image_height;
    uint32 final_frame, stream_parameter;
    uint16 volume;
    uint32 (*poll_input)(void);
    uint8 export_frame;
    uint16 export_x, export_y;
} MOVIE_SETTINGS;

typedef struct
{
    char path[28];
    uint32 last_frame;
    uint8 script_flag, framed, present;
    MOVIE_SETTINGS settings;
} SHELL_MOVIE;

/* src/batch_133.c */
uint32 shell_configure_movie(SCREEN_STATE *screen, const MOVIE_SETTINGS *descriptor);

/* src/shell_render.c */
void shell_draw_image(SHELL_IMAGE *image, uint32 mode);
void shell_draw_widget(const SHELL_WIDGET *widget);
uint32 shell_draw_animations(SCREEN_STATE *screen);

/* src/shell_group_render.c */
void shell_draw_group_selection(SHELL_GROUP *group, uint32 mode);
void shell_draw_selection_when_focused(SHELL_GROUP *group, uint32 mode);
void shell_draw_focus_alternatives(SHELL_GROUP *group, uint32 mode);
void shell_draw_all_with_highlight(SHELL_GROUP *group);
void shell_draw_list_with_focus(SHELL_GROUP *group);
void shell_draw_focused_selection(SHELL_GROUP *group);
void shell_draw_selection_end_color(SHELL_GROUP *group);
void shell_draw_all_group_items(SHELL_GROUP *group);
void shell_draw_selected_list_image(SHELL_GROUP *group);
void shell_draw_focused_images(SHELL_GROUP *group);
void shell_draw_current_image(SHELL_GROUP *group);
void shell_draw_list_when_focused(SHELL_GROUP *group);
void shell_draw_highlight_on_focus(SHELL_GROUP *group);
uint32 shell_draw_groups(SCREEN_STATE *screen, uint32 override);


/* src/batch_137.c */
void gallery_menu_enter(SCREEN_STATE *screen);
void gallery_menu_leave(SCREEN_STATE *screen);
void gallery_menu_release(SCREEN_STATE *screen);

/* src/batch_138.c */
void gallery_menu_event(SCREEN_STATE *screen, uint32 event);

/* src/batch_139.c */
void gallery_menu_draw(SCREEN_STATE *screen);
uint32 gallery_menu_input(SCREEN_STATE *screen);

/* src/batch_140.c */
void mission_menu_enter(SCREEN_STATE *screen);
void mission_menu_leave(SCREEN_STATE *screen);
void mission_menu_release(SCREEN_STATE *screen);

/* src/batch_141.c */
void mission_menu_event(SCREEN_STATE *screen, uint32 event);

/* src/batch_142.c */
void mission_hide_detail_images(SCREEN_STATE *screen);
uint32 mission_stage_available(uint32 mission, uint32 level);
sint32 mission_medal_count(uint32 mission, uint32 level);

void mission_menu_show_missions(SCREEN_STATE *screen, uint32 show);
void mission_menu_set_page(SCREEN_STATE *screen, uint32 mode, uint32 mission);
void mission_menu_draw(SCREEN_STATE *screen);
void mission_menu_show_stages(SCREEN_STATE *screen, uint32 mission, uint32 show);

SHELL_MODEL *shell_create_animated_model(const uint8 *data, uint32 bytes, sint16 flags);

void shell_draw_normals_noop(void);
void shell_draw_bounds(SHELL_MODEL *model, uint32 *ordering);
uint32 shell_prepare_blended_faces(SHELL_MODEL *model, const SHELL_TEXTURE_LIST *list);
sint32 shell_update_normal_uv(SHELL_MODEL *model, const SHELL_TEXTURE_LIST *list);

void options_enter(SCREEN_STATE *screen);
void options_leave(SCREEN_STATE *screen);
void options_release(SCREEN_STATE *screen);
void options_event(SCREEN_STATE *screen, uint32 event);
void options_draw(SCREEN_STATE *screen);

/* src/batch_147.c */
void play_menu_enter(SCREEN_STATE *screen);
void play_menu_leave(SCREEN_STATE *screen);
void play_menu_release(SCREEN_STATE *screen);
void play_menu_event(SCREEN_STATE *screen, uint32 event);
void play_menu_draw(SCREEN_STATE *screen);

/* src/batch_148.c */
void uniform_menu_apply_unlocks(SHELL_GROUP *group);
void uniform_menu_enter(SCREEN_STATE *screen);
void uniform_menu_leave(SCREEN_STATE *screen);
void uniform_menu_release(SCREEN_STATE *screen);
void uniform_menu_draw(SCREEN_STATE *screen);

/* src/batch_149.c */
void uniform_menu_event(SCREEN_STATE *screen, uint32 event);

/* src/batch_150.c */
void war_menu_show_confirmation(SCREEN_STATE *screen, uint8 visible, uint8 primary);
void war_menu_enter(SCREEN_STATE *screen);
void war_menu_leave(SCREEN_STATE *screen);
void war_menu_release(SCREEN_STATE *screen);
void war_menu_draw(SCREEN_STATE *screen);

/* src/batch_151.c */
void war_menu_event(SCREEN_STATE *screen, uint32 event);

/* src/campaign.c */
void progress_apply_result(uint8 advance);
void progress_advance(void);
void progress_carry_supplies(void);
void progress_update_stats(void);
void progress_grant_awards(void);
void progress_unlock_rewards(void);
uint32 progress_earned_cheat(uint8 stored_scores);
uint32 progress_new_awards(uint8 stored_scores);


/* src/batch_155.c */
void shell_mix_cd_audio(uint8 volume, uint8 crossmix);

/* src/batch_156.c */
void video_menu_enter(SCREEN_STATE *screen);
void video_menu_leave(SCREEN_STATE *screen);
void video_menu_release(SCREEN_STATE *screen);
void video_menu_event(SCREEN_STATE *screen, uint32 event);
void video_menu_draw(SCREEN_STATE *screen);

/* src/batch_157.c */
uint32 video_menu_input(SCREEN_STATE *screen);

/* src/batch_158.c */
void secret_menu_enter(SCREEN_STATE *screen);
void secret_menu_leave(SCREEN_STATE *screen);
void secret_menu_release(SCREEN_STATE *screen);
void secret_menu_refresh_cheats(SCREEN_STATE *screen);
void secret_menu_draw(SCREEN_STATE *screen);

/* src/batch_159.c */
void secret_menu_event(SCREEN_STATE *screen, uint32 event);
uint32 secret_menu_input(SCREEN_STATE *screen);

/* src/batch_160.c */
void multiplayer_options_enter(SCREEN_STATE *screen);
void multiplayer_refresh_maps(SCREEN_STATE *screen);
void multiplayer_options_leave(SCREEN_STATE *screen);
void multiplayer_options_release(SCREEN_STATE *screen);
void multiplayer_options_draw(SCREEN_STATE *screen);

/* src/multiplayer_options.c */
void multiplayer_options_event(SCREEN_STATE *screen, uint32 event);
uint32 multiplayer_options_input(SCREEN_STATE *screen);

/* src/batch_162.c */
void medals_menu_enter(SCREEN_STATE *screen);
void medals_menu_leave(SCREEN_STATE *screen);
void medals_menu_release(SCREEN_STATE *screen);
void medals_menu_event(SCREEN_STATE *screen, uint32 event);
void medals_menu_draw(SCREEN_STATE *screen);

/* src/batch_163.c */
uint32 medals_menu_input(SCREEN_STATE *screen);
void postmission_enter(SCREEN_STATE *screen);
void postmission_leave(SCREEN_STATE *screen);
void postmission_release(SCREEN_STATE *screen);
void postmission_enable_group(SCREEN_STATE *screen, SHELL_GROUP *item, uint8 enabled);
void postmission_set_prompt(SCREEN_STATE *screen, uint8 hidden, uint32 mode);

/* src/batch_164.c */
void postmission_draw(SCREEN_STATE *screen);

/* src/batch_165.c */
void postmission_event(SCREEN_STATE *screen, uint32 event);

/* src/batch_166.c */
uint32 postmission_input(SCREEN_STATE *screen);
void slide_menu_leave(SCREEN_STATE *screen);
void slide_menu_release(SCREEN_STATE *screen);
void slide_menu_event(SCREEN_STATE *screen, uint32 event);
void slide_menu_draw(SCREEN_STATE *screen);


/* src/batch_167.c */
void video_select_sequence(const SHELL_GROUP *descriptor);
void shell_load_slide(SCREEN_STATE *screen, const char *prefix, sint32 chapter, sint32 page);
void slide_menu_enter(SCREEN_STATE *screen);

/* src/batch_168.c */
void dwiemp_menu_leave(SCREEN_STATE *screen);
void dwiemp_menu_release(SCREEN_STATE *screen);
void dwiemp_menu_event(SCREEN_STATE *screen, uint32 event);
void dwiemp_menu_draw(SCREEN_STATE *screen);

/* src/batch_169.c */
uint32 slide_menu_input(SCREEN_STATE *screen);
uint32 dwiemp_menu_input(SCREEN_STATE *screen);

/* src/batch_170.c */
void developer_enter(SCREEN_STATE *screen);
void developer_leave(SCREEN_STATE *screen);
void developer_release(SCREEN_STATE *screen);
void developer_event(SCREEN_STATE *screen, uint32 event);
void developer_hide_images(SCREEN_STATE *screen);
void developer_draw(SCREEN_STATE *screen);

/* src/batch_171.c */
void developer_show_missions(SCREEN_STATE *screen);
void developer_show_stages(SCREEN_STATE *screen, uint32 category);
uint32 developer_input(SCREEN_STATE *screen);

/* src/batch_172.c */
void evaluation_enter(SCREEN_STATE *screen);
void evaluation_leave(SCREEN_STATE *screen);
void evaluation_release(SCREEN_STATE *screen);
void evaluation_select_gun_image(SCREEN_STATE *screen);
void evaluation_event(SCREEN_STATE *screen, uint32 event);
void evaluation_draw(SCREEN_STATE *screen);

/* src/batch_173.c */
void evaluation_format_number(SCREEN_STATE *screen, uint32 value, uint32 row);
void evaluation_layout_stat_frame(SCREEN_STATE *screen, uint32 frame);
void evaluation_layout_digits(SCREEN_STATE *screen, uint32 row, uint32 frame, uint32 x, uint32 y);
uint32 evaluation_input(SCREEN_STATE *screen);

/* src/batch_175.c */
void commendation_enter(SCREEN_STATE *screen);
void commendation_leave(SCREEN_STATE *screen);
void commendation_release(SCREEN_STATE *screen);
void commendation_refresh_page(SCREEN_STATE *screen);
void commendation_show_awards(SCREEN_STATE *screen, SHELL_GROUP *group);
void commendation_event(SCREEN_STATE *screen, uint32 event);
void commendation_draw(SCREEN_STATE *screen);

/* src/batch_176.c */
uint32 commendation_input(SCREEN_STATE *screen);
void postmission_evaluation_enter(SCREEN_STATE *screen);
void postmission_evaluation_leave(SCREEN_STATE *screen);
void postmission_evaluation_release(SCREEN_STATE *screen);
void postmission_show_awards(SCREEN_STATE *screen);
void postmission_show_failure(SCREEN_STATE *screen);
void postmission_show_cheat(SCREEN_STATE *screen);

/* src/batch_178.c */
void postmission_format_number(SCREEN_STATE *screen, uint32 value, uint32 row);
void postmission_layout_stat_frame(SCREEN_STATE *screen, uint32 frame);
void postmission_layout_digits(SCREEN_STATE *screen, uint32 row, uint32 frame, uint32 x, uint32 y);

/* src/batch_179.c */
void postmission_evaluation_event(SCREEN_STATE *screen, uint32 event);
void postmission_evaluation_draw(SCREEN_STATE *screen);
void postmission_submit_stat_packets(SCREEN_STATE *screen);
uint32 postmission_evaluation_input(SCREEN_STATE *screen);

/* src/name_entry.c */
void name_entry_begin(SCREEN_STATE *screen);
void name_entry_clear_images(SCREEN_STATE *screen);
void name_entry_release(SCREEN_STATE *screen);

/* src/batch_181.c */
void name_entry_select(SCREEN_STATE *screen);
void name_entry_draw(SCREEN_STATE *screen);
uint32 name_entry_input(SCREEN_STATE *screen);

/* src/batch_182.c */
void name_entry_event(SCREEN_STATE *screen, uint32 event);

/* src/shell_session.c */
void shell_restore_progress(void);

/* src/game_progress_save.c */
sint32 progress_save(void);
sint32 progress_load(void);

/* src/game_progress_save.c */
sint32 progress_save_action(void);
sint32 progress_load_action(void);

/* src/game_progress_save.c */
uint32 progress_register_screen(uint32 load);
void progress_enter_screen(SCREEN_STATE *screen, uint32 load);

/* src/game_shell.c */
SHELL_STATISTICS *shell_allocate_statistics(uint32 rows);
uint32 shell_allocate_arena(uint32 bytes);
sint32 shell_allocate_work_buffer(uint32 bytes);
uint32 shell_init_display(uint32 packet_count, uint32 secondary);
uint32 shell_set_display_mode(uint32 mode, uint32 background, uint32 red, uint32 green, uint32 blue);
void shell_draw_loading(void);
const SHELL_DIRECTORY *shell_open_archive(const char *filename, uint8 work_buffer);
void shell_update_loading(uint32 mode);
uint32 shell_decode_tim(uint8 *data, uint32 bytes, SHELL_TIM *tim);
SHELL_TEXTURE *shell_append_texture(SHELL_TEXTURE_LIST *list);
sint32 shell_upload_texture(SHELL_TEXTURE *texture, uint32 flags, uint8 *data, uint32 bytes, uint32 *consumed);
SHELL_TEXTURE_LIST *shell_load_texture_list(uint8 *data, uint32 flags, uint32 bytes);
SHELL_TEXTURE_LIST *shell_load_textures(uint8 *data, uint32 bytes, uint32 flags);
SHELL_GROUP *shell_append_group(SCREEN_STATE *screen);
SHELL_GROUP_ITEM *shell_append_group_item(SHELL_GROUP *owner);
SHELL_IMAGE *shell_append_image(SHELL_GROUP *owner);
SHELL_WIDGET *shell_append_widget(SHELL_GROUP *owner);
SHELL_MOVIE *shell_create_movie(SCREEN_STATE *screen);
uint32 movie_screens_create(void);
void movie_screen_enter(SCREEN_STATE *screen);
void shell_set_movie_buffers(uint8 *first, uint8 *second);
uint32 shell_run_screen(void);
typedef struct
{
    uint32 record;
    uint32 stage;
    uint32 stage_count;
} MISSION;

typedef struct
{
    uint16 ammo;
    uint16 count;
} WEAPON_RESULT;

typedef struct
{
    uint8 objectives;
    uint8 completed;
    uint32 health;
    uint32 success;
    WEAPON_RESULT weapons[13];
} MISSION_RESULT;

extern MISSION_RESULT mission_result;
extern MISSION missions[8];

typedef struct
{
    uint16 ammo[13];
    sint16 score;
    uint32 health;
    uint32 available;
} STAGE_PROGRESS;

typedef struct
{
    STAGE_PROGRESS stages[4];
    uint32 gallery;
    uint32 complete;
} MISSION_PROGRESS;

extern MISSION_PROGRESS campaign[10];

typedef struct
{
    uint8 name[11];
    uint8 player_mode;
    uint32 shots;
    uint32 hits;
    uint32 evaluation_totals[10];
    uint32 weapon_totals[13];
    uint32 captain_dye;
    uint32 characters;
    uint32 maps;
    uint32 refresh_evaluation;
    uint32 evaluation_image;
    uint32 mission;
    uint32 stage;
    uint32 awards;
    uint32 unlocked_cheats;
    uint32 active_cheats;
} PLAYER_PROGRESS;

extern PLAYER_PROGRESS player_progress;

typedef struct
{
    uint32 shots;
    uint32 hits;
    uint32 hits_taken;
    uint32 scripted_actions;
    uint32 score;
    uint32 reloads;
    uint32 hit_groups[4];
    uint32 part_hits[16];
    uint32 objects_destroyed;
} MISSION_STATS;

extern MISSION_STATS mission_stats;

typedef struct
{
    uint32 flow;
    uint32 first_entry;
    uint32 uniform[2];
    uint32 stage;
    uint32 mission;
    uint32 unsaved;
    uint32 has_profile;
    uint32 mode;
    uint32 previous_flow;
} SHELL_SESSION;

extern SHELL_SESSION shell_session;

typedef struct
{
    uint8 input_enabled;
    uint8 complete;
    uint32 direction;
    uint32 duration;
    uint32 input_delay;
    SHELL_COLOR fade;
} SCREEN_TRANSITION;

extern SCREEN_TRANSITION screen_transition;

typedef struct
{
    uint32 variant, initial_selection;
    uint8 demo_toggle, demo_requested, developer_requested;
    uint16 sample_pair_delay, sample_zero_delay, pitch_sample_delay;
    uint32 loop_voice, selection_voice, voice_frames, idle_frames;
    uint8 waiting_for_voice;
} TITLE_MENU;

extern TITLE_MENU title_menu;

typedef struct
{
    uint8 launch, choosing_mission;
    uint32 mission, stage;
} MISSION_MENU;

typedef struct
{
    uint8 confirming;
    uint32 choice;
} WAR_MENU;

typedef struct
{
    uint8 confirmed;
    uint32 character;
} UNIFORM_CHOICE;

typedef struct
{
    uint8 return_to_title, return_to_evaluation, from_gallery, medals, skip_intro;
} MOVIE_ROUTE;

extern MISSION_MENU mission_menu;
extern WAR_MENU war_menu;
extern UNIFORM_CHOICE uniform_choices[2];
extern MOVIE_ROUTE movie_route;
SHELL_IMAGE *shell_find_image(SHELL_GROUP *group, uint32 index);
SHELL_GROUP *shell_find_group(SCREEN_STATE *screen, const char *name);

typedef struct
{
    uint32 invert_y;
    uint32 auto_aim;
    uint32 vibration;
    uint32 auto_center;
    uint32 zoom;
    uint32 layout;
} CONTROL_SETTINGS;

typedef struct
{
    uint32 music_volume;
    uint32 sound_mode;
    uint32 effects_volume;
    uint32 dialogue;
    uint32 camera;
    uint32 shake;
    uint32 flash;
    uint32 current_player;
    CONTROL_SETTINGS controls[2];
} GAME_SETTINGS;

typedef struct
{
    uint32 game_type;
    uint32 weapons;
    uint32 map;
} MULTIPLAYER_SETTINGS;

typedef struct
{
    uint32 *items[8];
} MENU_SETTINGS;

extern GAME_SETTINGS game_settings;
extern MULTIPLAYER_SETTINGS multiplayer_settings;
extern const MENU_SETTINGS audio_options;
extern const MENU_SETTINGS video_options;
extern const MENU_SETTINGS multiplayer_options;
extern const MENU_SETTINGS *control_options;
typedef struct
{
    uint32 category, stage, choosing_stage, saved_category;
    uint8 return_to_title;
} DEVELOPER_MENU;

extern DEVELOPER_MENU developer_menu;
void shell_cycle_image(SHELL_GROUP *group, uint32 forward, const MENU_SETTINGS *options);
void shell_move_selection(SCREEN_STATE *screen, uint32 forward);
uint32 *menu_setting(const MENU_SETTINGS *options, uint32 item_id);
void progress_clear_records(void);
void progress_clear_metadata(void);
void progress_default_name(void);

typedef struct
{
    uint32 cursor;
    uint8 text[11];
    uint8 cancelled;
} NAME_ENTRY;

extern NAME_ENTRY name_entry;
void missions_reset(void);
void shell_reset_defaults(void);
void shell_set_camera(const VECTOR *position, const SVECTOR *rotation);
uint32 shell_select_settings(SCREEN_STATE *screen);
sint32 shell_remove_texture(SHELL_TEXTURE *node);
sint32 shell_release_textures(SHELL_TEXTURE_LIST *list);
uint32 shell_release_work_buffer(void);
void shell_link_screens(void);
uint32 controls_menu_create(void);
uint32 audio_menu_create(void);
uint32 dwiemp_menu_create(void);
uint32 slide_menu_create(void);
uint32 postmission_create(void);
uint32 postmission_evaluation_create(void);
uint32 load_screen_create(void);
uint32 commendation_create(void);
uint32 evaluation_create(void);
uint32 medals_menu_create(void);
uint32 save_screen_create(void);
uint32 name_entry_create(void);
uint32 secret_menu_create(void);
uint32 multiplayer_options_create(void);
uint32 video_menu_create(void);
uint32 mission_menu_create(void);
uint32 calibration_create(void);
uint32 layout_menu_create(void);
uint32 briefing_create(void);
uint32 enigma_menu_create(void);
uint32 uniform_menu_create(void);
uint32 options_create(void);
uint32 war_menu_create(void);
uint32 play_menu_create(void);
uint32 developer_create(void);
uint32 gallery_menu_create(void);
uint32 title_menu_create(void);
void shell_initialize(void);
uint32 shell_run(void);
void title_menu_update_availability(SCREEN_STATE *screen);
void title_menu_enter(SCREEN_STATE *screen);
uint32 shell_load_image(SHELL_IMAGE *image, const SHELL_DIRECTORY *primary, const SHELL_DIRECTORY *secondary, uint8 fallback);
uint32 shell_load_backgrounds(SCREEN_STATE *screen, const SHELL_DIRECTORY *primary, const SHELL_DIRECTORY *secondary);
uint32 shell_load_groups(SCREEN_STATE *screen, const SHELL_DIRECTORY *primary, const SHELL_DIRECTORY *secondary);
uint32 shell_load_animations(SCREEN_STATE *screen, const SHELL_DIRECTORY *primary, const SHELL_DIRECTORY *secondary);

/* src/batch_185.c */
void dwiemp_menu_enter(SCREEN_STATE *screen);

/* src/game_batch5.c */
const SHELL_DIRECTORY *shell_load_archive_file(const char *name, uint8 reuse_buffer);
const SHELL_DIRECTORY *shell_read_archive_file(const char *name, SHELL_DIRECTORY *directory);
char *shell_format_disc_path(char *output, uint32 capacity, const char *name, uint32 device_prefix);
void audio_menu_enter(SCREEN_STATE *screen);
void audio_menu_leave(SCREEN_STATE *screen);
void audio_menu_release(SCREEN_STATE *screen);
void audio_menu_draw(SCREEN_STATE *screen);
void calibration_leave(SCREEN_STATE *screen);
void calibration_release(SCREEN_STATE *screen);
void movie_screen_leave(SCREEN_STATE *screen);
void movie_screen_release(SCREEN_STATE *screen);
void layout_menu_enter(SCREEN_STATE *screen);
void layout_menu_leave(SCREEN_STATE *screen);
void layout_menu_release(SCREEN_STATE *screen);
void layout_menu_draw(SCREEN_STATE *screen);
void controls_menu_leave(SCREEN_STATE *screen);
void controls_menu_release(SCREEN_STATE *screen);
void controls_menu_draw(SCREEN_STATE *screen);
uint32 movie_poll_skip(void);
void controls_menu_enter(SCREEN_STATE *screen);
void enigma_menu_draw(SCREEN_STATE *screen);
uint32 shell_draw_foreground(SCREEN_STATE *screen);
void level2p_sub_80049D88(void);
uint32 level2p_sub_80049E24(void);
void level2p_sub_8005C828(void);
void level2p_sub_8005C830(void);
void level2p_sub_8005CBA8(void);
void sub_8005D788(void);
void sub_8005F9D4(uint32 object, uint32 property);
void sub_8005FC2C(uint32 object, uint32 property);
void level2p_sub_80066C08(void);
void level2p_sub_800684D4(uint32 object, uint32 first, uint32 second, uint32 third);
uint32 level2p_sub_80068974(uint32 value);
uint32 level2p_sub_80068A40(uint32 unused, uint32 low, uint32 high);
uint32 sub_80068A50(uint32 object);
void level2p_sub_80068A5C(uint32 object);
void level2p_sub_80068E58(uint32 object);
void level2p_sub_8006A9C4(uint32 object, uint32 first, uint32 second, uint32 third);
void level2p_sub_8006F44C(uint32 object);
void level2p_sub_80085F78(void);
void level2p_sub_800864D8(void);
uint32 level2p_sub_80087870(void);
void level2p_sub_80089E74(void);
void level2p_sub_80089E7C(void);
uint32 level2p_sub_80089E84(void);
void level2p_sub_80089E8C(void);
uint32 level2p_sub_8008AFF4(uint32 object);
void sub_8008BCC4(void);
void sub_8008BCCC(void);
void level2p_sub_8008BCD4(void);
void sub_80060010(uint32 object, uint32 property);
void sub_80060630(uint32 object, uint32 property);
void sub_800609E8(uint32 object, uint32 property);
void sub_80060C6C(uint32 object, uint32 property);
void sub_8006107C(uint32 owner, uint32 instance, uint32 property);
uint32 sub_8005309C(uint32 owner, uint32 instance, uint32 category);
uint32 sub_8005311C(uint32 left_owner, uint32 left_instance, uint32 right_owner, uint32 right_instance, uint32 category);
void level2p_sub_8005F984(void);
void sub_8005F9A0(uint32 format, ...);
uint32 sub_8005F9B8(uint32 object);
uint32 sub_80061148(uint32 owner, uint32 instance, uint32 offset);
uint32 sub_80061174(uint32 owner, uint32 instance);
void sub_8006123C(uint32 flags, uint32 object);
uint32 sub_80061250(void);
void sub_800613D4(void);
uint32 sub_80061410(uint32 event, uint32 owner, uint32 instance, uint32 payload);
uint32 sub_80061430(void);
uint32 sub_8006145C(void);
uint32 sub_800614FC(void);
void sub_800615E4(uint32 owner, uint32 instance, uint32 event);
#define level2p_sub_800615E4 sub_800615E4
void sub_80061700(uint32 owner, uint32 instance);
void sub_80061740(uint32 owner, uint32 instance);
uint32 sub_800618D4(void);
void sub_800619A0(void);
uint32 sub_800619D8(void);
void sub_80061A5C(uint32 entry);
uint32 sub_80061FE4(uint32 event, uint32 owner, uint32 instance, uint32 payload, uint32 receiver);
uint32 sub_8006222C(uint32 registration, uint32 owner, uint32 instance, uint32 sender, uint32 event);
uint32 sub_8006460C(uint32 index, uint32 handlers);
uint32 sub_800652C8(uint32 message);
uint32 level2p_sub_80068A04(uint32 destination, uint32 source);
uint32 sub_80068A64(uint32 handle);
uint32 sub_800645E0(uint32 offset, uint32 alignment);
uint32 sub_8001D590(uint32 value);
uint32 sub_8001D7B0(uint32 first, uint32 second);
uint32 sub_8001D880(uint32 first, uint32 second);
uint32 sub_8001D7E0(uint32 first, uint32 second);
uint32 sub_8001D700(uint32 first, uint32 second);
uint32 sub_8001D660(uint32 first, uint32 second);
void sub_80062424(uint32 message);
#define level2p_sub_80062424 sub_80062424

/* src/batch_187.c */
uint32 mission_menu_input(SCREEN_STATE *screen);

/* src/game_native_video.c */
void native_render_movie_screen(SCREEN_STATE *screen);
sint32 shell_play_movie(const SHELL_MOVIE *movie);

/* src/game_native_video.c */
void native_movie_initialize(void);

/* src/game_batch1.c */
void title_menu_release(SCREEN_STATE *screen);
void briefing_release(SCREEN_STATE *screen);
uint32 shell_release_arena(void);
void shell_release_display(uint32 clear);
void title_menu_leave(SCREEN_STATE *screen);
uint32 shell_draw_fade(void);
SHELL_SEQUENCE *shell_append_sequence(SHELL_MODEL *model);
SHELL_MODEL_FRAME *shell_append_model_frame(SHELL_SEQUENCE *sequence);
uint32 shell_model_build_packets(SHELL_MODEL *model, uint32 flags, const uint8 *color);
void shell_fade_in(void);
void title_menu_draw(SCREEN_STATE *screen);
uint32 shell_draw_background(SCREEN_STATE *screen);
void shell_step_color(SHELL_COLOR *color);
void shell_apply_lighting(SHELL_TRANSFORM *parameters);
void shell_apply_transform(SHELL_TRANSFORM *parameters);
typedef struct SHELL_ANIM_ITEM SHELL_ANIM_ITEM;
typedef struct SHELL_ANIMATION SHELL_ANIMATION;
typedef struct SHELL_KEYFRAME SHELL_KEYFRAME;

typedef struct
{
    uint32 vectors[16][4];
    uint32 projection[3];
} SHELL_POSE;

_Static_assert(sizeof(SHELL_POSE) == 0x10C, "SST pose size");

struct SHELL_KEYFRAME
{
    SHELL_ANIMATION *owner;
    SHELL_KEYFRAME *next, *previous;
    SHELL_POSE initial, current, step;
    uint32 index, morph, sequence, elapsed, duration, vertex_shift;
    sint32 event;
    uint32 argument;
};

struct SHELL_ANIMATION
{
    SHELL_ANIM_ITEM *owner;
    SHELL_KEYFRAME *first, *last, *current;
    uint32 count;
    uint8 alternate, prepared, allocate_vertices;
    SVECTOR *vertices;
    uint32 capacity;
    uint32 (*accumulators)[4], (*steps)[4];
};

typedef struct
{
    SHELL_ANIM_ITEM *first, *last;
    uint32 count;
} SHELL_ANIM_LIST;

struct SHELL_ANIM_ITEM
{
    SHELL_ANIM_LIST *owner;
    SHELL_ANIM_ITEM *next, *previous;
    SHELL_ANIMATION *animation;
    char model_name[28], texture_name[28], second_texture_name[28];
    uint32 flags, copy_transform[4], depth_bias, index;
    uint8 hidden, shared, draw_copy;
    SHELL_MODEL *model, *copy;
    SHELL_TEXTURE_LIST *texture, *second_texture;
};

typedef void (*SHELL_ANIMATION_EVENT)(sint32 sample);
void shell_animation_vector_step(const uint32 *first, const uint32 *second, sint32 duration, uint32 *output);
void shell_animation_scalar_step(uint32 first, uint32 second, sint32 duration, uint32 *output);
sint32 shell_prepare_animation(SHELL_ANIMATION *animation);
void shell_apply_animation_pose(SHELL_MODEL *model, const SHELL_POSE *pose, uint32 alternate);
sint32 shell_advance_animation(SHELL_ANIMATION *animation, SHELL_ANIMATION_EVENT on_event);
uint32 shell_remove_animation_item(SHELL_ANIM_ITEM *item);
sint32 shell_remove_animation_frame(SHELL_KEYFRAME *frame);
sint32 shell_destroy_animation(SHELL_ANIMATION *animation);
sint32 shell_skip_animation_frame(SHELL_ANIMATION *animation);
SHELL_ANIMATION *shell_create_animation(SHELL_ANIM_ITEM *owner);
SHELL_KEYFRAME *shell_append_animation_frame(SHELL_ANIMATION *animation, sint32 mode);
SHELL_ANIM_ITEM *shell_append_animation_item(SCREEN_STATE *screen);

/* src/game_batch2.c */
uint32 shell_draw_model(SHELL_MODEL *model, uint32 flags);
void title_menu_event(SCREEN_STATE *screen, uint32 result);
uint32 shell_release_layer_assets(SCREEN_STATE *screen);
void briefing_set_image_names(SCREEN_STATE *screen);
void briefing_enter(SCREEN_STATE *screen);
void shell_shutdown(void);
uint32 shell_remove_group(SHELL_GROUP *group);

/* src/game_native_gpu.c */
uint32 native_draw_sync(uint32 mode);
uint32 native_put_draw_env(uint32 guest_environment);
uint32 native_put_disp_env(uint32 guest_environment);
uint32 native_put_scanout_disp_env(uint32 guest_environment);
uint32 native_draw_otag(uint32 guest_ordering_table);
uint32 shell_release_animation_assets(SCREEN_STATE *screen);
void briefing_draw(SCREEN_STATE *screen);
uint32 briefing_input(SCREEN_STATE *screen);
uint32 native_draw_sync_callback(uint32 callback);

/* src/game_batch3.c */
uint32 shell_step_lighting(SHELL_MODEL *model);
void shell_expand_lighting(const SHELL_LIGHTING *source, SHELL_LIGHT_VALUES *destination);
void shell_pack_lighting(const SHELL_LIGHT_VALUES *source, SHELL_LIGHTING *destination);
uint32 title_menu_input(SCREEN_STATE *screen);
uint32 shell_release_group_assets(SCREEN_STATE *screen);
uint32 shell_release_model(SHELL_MODEL *model);
uint32 shell_remove_model_frame(SHELL_MODEL_FRAME *frame);
uint32 shell_clear_model_frames(SHELL_SEQUENCE *sequence);
uint32 shell_remove_sequence(SHELL_SEQUENCE *sequence);
uint32 shell_clear_sequences(SHELL_MODEL *model);
void briefing_leave(SCREEN_STATE *screen);
void briefing_event(SCREEN_STATE *screen, uint32 result);
uint32 shell_release_shared_archive(void);
uint32 shell_destroy_screen(SCREEN_STATE *screen);
uint32 shell_destroy_screens(void);
sint32 shell_remove_group_item(SHELL_GROUP *owner, SHELL_GROUP_ITEM *node);
uint32 shell_remove_image(SHELL_GROUP *owner, SHELL_IMAGE *node);
sint32 shell_release_movie(SCREEN_STATE *screen);
uint32 shell_remove_widget(SHELL_GROUP *owner, SHELL_WIDGET *node);

/* src/game_level_camera.c */
uint32 level_sub_8008E354(uint32 object, uint32 bone, uint32 output, uint32 offset, uint32 matrix);
uint32 level_sub_8008DABC(uint32 object, uint32 render, uint32 bone, uint32 output, uint32 offset, uint32 matrix);
void level_sub_80044E0C(uint32 object, uint32 anchor, uint32 first_bone, uint32 second_bone,
    uint32 model, uint32 first_offset, uint32 second_offset, uint32 first_out, uint32 second_out);
uint32 level_sub_8003DC10(uint32 context);
uint32 level_sub_8003E3F0(uint32 start, uint32 end, uint32 normal_out, uint32 hit_out,
    uint32 distance_out, uint32 material_out, uint32 flags);
void level_sub_8003EC04(void);
uint32 level_sub_8003EC78(sint32 x, sint32 z, uint32 index);
uint32 level_sub_8003ECE4(uint32 end, uint32 start, uint32 index);
uint32 sub_80016A10(uint32 input, uint32 output);
uint32 sub_80016578(uint32 left, uint32 right, uint32 output);
uint32 sub_800163E8(uint32 matrix, uint32 input, uint32 output);
uint32 sub_80016248(sint32 angle, uint32 matrix);
uint32 sub_80016218(uint32 matrix, uint32 translation);
uint32 sub_80016B30(uint32 input, uint32 output, uint32 flags_out);
void level_sub_8008CCC8(uint32 input, uint32 output);
void camera_normalize_native(const uint32 *input, uint32 *output);
void camera_plane_corners_native(uint32 plane, const uint32 *first, uint32 origin, const uint32 *second);
void level_sub_8008D604(uint32 plane);
void level_sub_8008CE28(uint32 plane, uint32 first, uint32 origin, uint32 second);
void level_sub_8008D0CC(uint32 view);
void level_sub_80048EEC(uint32 view, uint32 object);
void level_sub_8004913C(uint32 object);
void level_sub_800482A4(uint32 object, uint32 target);
void level_sub_800479D8(uint32 object, uint32 target);
void level_sub_80046C64(uint32 state);
void level_sub_800473DC(uint32 object);

/* src/game_batch11.c */
void level2p_sub_800470FC(uint32 destination, uint32 owner);
void level2p_sub_80047678(uint32 owner);
void level2p_sub_8008B000(uint32 allocation, uint32 mode);
void level2p_sub_8008B250(uint32 allocation, uint32 mode);
void level2p_sub_80047DC8(uint32 owner);
void level2p_sub_80047E10(uint32 state);
uint32 level2p_sub_8008B1E8(uint32 allocation);
void level2p_sub_80047EC8(uint32 owner);
uint32 level2p_sub_80048038(void);
void level2p_sub_8004819C(uint32 owner, uint32 target);
void level2p_sub_80048B98(uint32 owner, uint32 target);
void level2p_sub_80047BA0(uint32 owner);
void level2p_sub_800497AC(uint32 owner, uint32 target, uint32 offset);
void level2p_sub_800498D0(uint32 view, uint32 owner);
void level2p_sub_8008AEC8(uint32 input, uint32 output);
void level2p_sub_8008B804(uint32 plane);
void level2p_sub_8008B028(uint32 output, uint32 first_point, uint32 origin, uint32 second_point);
void level2p_sub_8008B2CC(uint32 view);
void level2p_sub_80049B20(uint32 object);
void multiplayer_read_stream(uint32 offset, uint32 bytes, uint32 slot);
void multiplayer_continue_stream(void);
void multiplayer_initialize_files(void);
void multiplayer_refill_music(uint32 slot, uint32 count);
uint32 level2p_sub_80049E2C(uint32 output, uint32 input);
FILE_ENTRY *multiplayer_cache_file(uint32 filename);
uint8 *multiplayer_begin_stream(uint32 filename, uint32 slot, uint32 count, uint8 *buffer);
void multiplayer_wait_for_read(void);
FILE_ENTRY *multiplayer_find_cached_file(const char *filename, uint32 bytes);
uint32 multiplayer_load_cached_file(uint32 filename, uint32 size_output, uint32 supplied_buffer);
uint32 level2p_sub_8004ACE8(XportMemoryRef header, uint32 count_out);
uint32 level2p_sub_8004AD5C(uint32 filename, uint32 selected);
void level2p_sub_8004B01C(void);
void level2p_sub_8004B180(uint32 owner);
void level2p_sub_8004B820(uint32 owner, uint32 input, uint32 output);
void level2p_sub_8004B8F8(uint32 owner, uint32 first, uint32 first_output, uint32 second, uint32 second_output, uint32 third, uint32 third_output);

/* src/game_level_camera.c */
void level_attachment_point_native(uint32 owner, uint32 model, uint32 bone,
    XportMemoryRef output, XportMemoryRef offset, XportMemoryRef matrix);
void level_sub_80044E0C(uint32 object, uint32 anchor, uint32 first_bone, uint32 second_bone,
    uint32 model, uint32 first_offset, uint32 second_offset, uint32 first_out, uint32 second_out);
uint32 level_sub_8003E3F0(uint32 start, uint32 end, uint32 normal_out, uint32 hit_out,
    uint32 distance_out, uint32 material_out, uint32 flags);
uint32 level_sub_8003EACC(uint32 end, uint32 start, uint32 normal_out, uint32 hit_out,
    uint32 distance_out, uint32 material_out, uint32 flags);
/* native attachment buffers */
void bone_rotation(uint32 first, uint32 second, uint32 matrix[5]);
void level2p_attachment_point_native(uint32 owner, uint32 model, uint32 bone, XportMemoryRef output, XportMemoryRef offset, XportMemoryRef matrix);

/* src/game_batch7.c */
void multiplayer_start_sample(uint32 bank, uint32 choice, uint32 channel, uint32 left, uint32 right, uint32 parameter6, uint32 parameter7);
void multiplayer_relative_sound_position(uint32 owner, const uint16 *position, sint16 *output);
sint32 level2p_sub_80042D90(sint32 distance, sint32 mode);
void multiplayer_pan_voice(uint32 channel, sint16 *left_out, sint16 *right_out, sint32 mode);
void level2p_sub_80069AF0(uint32 data, uint32 parameter2, uint32 parameter3, uint32 parameter4, uint32 parameter5, uint32 parameter6, uint32 parameter7, uint32 parameter8, uint32 parameter9, uint32 parameter10, uint32 parameter11, uint32 parameter12, uint32 parameter13, uint32 parameter14, uint32 parameter15, uint32 parameter16, uint32 parameter17, uint32 parameter18, uint32 parameter19, uint32 parameter20, uint32 parameter21, uint32 parameter22, uint32 parameter23, uint32 parameter24, uint32 parameter25, uint32 parameter26, uint32 parameter27, uint32 parameter28, uint32 parameter29, uint32 parameter30);
uint32 level2p_sub_80066934(uint32 flags, uint32 extra_bytes, uint32 resource_id,
    uint32 resource_arg, uint32 count72, uint32 count120, uint32 count28, uint32 material);
uint32 level2p_sub_800688DC(uint32 data, uint32 instance);
uint32 level2p_sub_800828C0(uint32 instance, uint32 data, uint32 id);
void level2p_sub_80068AE8(uint32 owner, uint32 value);
void level2p_sub_800666C4(uint32 owner);
uint32 level2p_sub_8005CA84(uint32 instance, uint32 data);
void sub_8006543C(uint32 owner);
void sub_800653D8(uint32 owner);
void level2p_sub_8004B2AC(uint32 owner, uint32 lower, uint32 upper, uint32 padding);
void level2p_sub_800665BC(uint32 model, uint32 owner, uint32 mode);
void sub_80088FA8(uint32 allocation, uint32 kind);
uint32 level2p_sub_8003FF0C(uint32 owner);
uint32 level2p_sub_8003F764(uint32 owner, uint32 animation, uint32 enabled, uint32 mode);
void level2p_sub_8003FC00(uint32 owner);
void level2p_sub_8003F508(uint32 owner);
uint32 level2p_sub_80065C9C(uint32 instance, uint32 material, uint32 flags, uint32 object);
void sub_8006591C(uint32 owner);
void level2p_sub_8004DFBC(uint32 owner);
void level2p_sub_800824D4(uint32 kind, uint32 index_out, uint32 id_out);
uint32 sub_80082518(uint32 geometry, uint32 identity, uint32 resource);
#define level2p_sub_80082518 sub_80082518
void sub_8008BB44(uint32 position, uint32 rotation, uint32 scale, uint32 output);
uint32 level2p_sub_8008C5E4(uint32 owner, uint32 bone, uint32 output, uint32 offset, uint32 matrix);
uint32 level2p_sub_8005BDE4(uint32 owner, uint32 output);
sint32 level2p_sub_8005BD4C(uint32 owner, uint32 output);
sint32 level2p_sub_8005BBFC(uint32 position, uint32 surface_out, uint32 data_out);
void level2p_sub_8004DA08(uint32 owner, uint32 model, uint32 matrix, uint32 records, uint32 count, uint32 attached);

/* src/game_level_player.c */
void level_sub_80044470(uint32 object);
void level_sub_80087FA0(uint32 object);
void level_sub_8004492C(uint32 object, uint32 render);
void level_sub_80044B0C(uint32 object, uint32 render);
uint32 level_effect_quad_native(XportMemoryRef position, uint32 scale, uint32 rotation, XportMemoryRef color, uint32 texture, uint32 render, uint32 packet, uint32 rate, uint32 depth_bias, uint32 vertical_scale, uint32 centered);
uint32 level_sub_8006E058(uint32 position, uint32 scale, uint32 rotation, uint32 color, uint32 texture, uint32 render, uint32 packet, uint32 rate, uint32 depth_bias, uint32 vertical_scale, uint32 centered);
uint32 level_sub_80088040(uint32 owner, uint32 position, uint32 kind);
void level_sub_8006DCA0(uint32 effect);
void level_sub_8004572C(uint32 object, uint32 red, uint32 green, uint32 blue, uint32 end_red, uint32 end_green, uint32 end_blue);
void level_sub_8006B854(uint32 object);
sint32 level_sub_8006D6A0(uint32 origin, uint32 target);
void level_sub_80044D18(uint32 origin, uint32 target, uint32 angles, sint32 height);
void level_sub_80045084(uint32 owner, uint32 object);
void level_sub_800451B0(uint32 owner, uint32 object, uint32 first_bone, uint32 second_bone, uint32 explicit_point, uint32 model, uint32 first_offset, uint32 second_offset, uint32 alternate);
uint32 level_sub_8004532C(uint32 owner, uint32 resource, uint32 model, uint32 speed, uint32 yaw, uint32 pitch, uint32 roll, uint32 unused, uint32 flags, uint32 effect, uint32 state_size, uint32 offset, uint32 first, uint32 second, uint32 damage, uint32 object_flags, uint32 extra_flags, uint32 final);
uint32 level_sub_8003FFA4(uint32 object);
uint32 sub_80081CDC(uint32 model, uint32 ordering, uint32 index, uint32 pass, sint32 *depth);
void level_sub_8006D398(uint32 part);
void level_sub_8006D460(uint32 part, uint32 render_context);
void level_sub_8006D4DC(uint32 parts, uint32 render_context);
void sub_80050E08(uint32 object, uint32 part, uint32 bone);
uint32 sub_80082CA8(uint32 model, uint32 draw, uint32 index);
uint32 level_sub_800730D4(uint32 object, uint32 effects);
uint32 level_sub_8007B4B8(uint32 object, uint32 flags);
void level_sub_8007E034(uint32 object, uint32 state);
uint32 sub_8001DB60(uint32 value);
uint32 level_sub_800760AC(uint32 controller);
uint32 level_sub_800759EC(uint32 controller, uint32 axis);
uint32 sub_80075FB4(uint32 controller, uint32 axis, uint32 gated);
uint32 level_sub_80076008(uint32 controller, uint32 axis, uint32 modifier, uint32 enabled);
uint32 level_sub_80075A30(uint32 controller, uint32 axis, uint32 gated);
void level_sub_8007F300(uint32 object, uint32 controller);
uint32 level_sub_8007570C(uint32 controller, uint32 action);
uint32 level_sub_80075778(uint32 controller, uint32 action);
void level_sub_80075118(uint32 object);
void level_sub_8007A6B0(uint32 object);

/* src/game_batch17.c */
uint32 level2p_effect_quad_native(XportMemoryRef position, uint32 scale, uint32 angle, XportMemoryRef color, uint32 texture, uint32 scene, uint32 packet, uint32 period, uint32 depth_bias, uint32 vertical_scale, uint32 centered);
uint32 level2p_sub_80069270(uint32 position, uint32 scale, uint32 angle, uint32 color, uint32 texture, uint32 scene, uint32 packet, uint32 period, uint32 depth_bias, uint32 vertical_scale, uint32 centered);
void level2p_sub_80068F0C(uint32 effect, uint32 scene);

/* src/game_level_native.c */
uint32 sub_80080480(uint32 render, sint32 *depth_out, uint32 direct);
uint32 sub_80080DD4(uint32 model, uint32 ordering, uint32 index, uint32 temporary);
uint32 sub_800814C4(uint32 model, uint32 ordering, uint32 index, uint32 temporary);
uint32 sub_8001BC68(uint32 input);
void level_sub_80085648(uint32 object, uint32 render);
uint32 level_sub_8008492C(uint32 render, uint32 animation, uint32 frame, uint32 output);
uint32 level_sub_800847CC(uint32 input, uint32 output, uint32 count);
uint32 sub_80082948(uint32 model, uint32 draw, uint32 index, uint32 mode);
uint32 sub_800824D0(uint32 render, uint32 ordering_table, uint32 buffer_index, uint32 shade);
void sub_8006D2E4(uint32 object, uint32 render_context, uint32 shade);
void sub_8006A5B4(uint32 object, uint32 render_context);
void level_sub_8006DD54(uint32 effect, uint32 scene);
void level_sub_8007B8F4(uint32 object, uint32 render_context);
void level_sub_8008BFFC(uint32 packet, uint32 x, uint32 y, uint32 width, uint32 height, uint32 clut_x, uint32 clut_y);
void level_sub_8008C0C8(void);
uint32 sub_80010A7C(uint32 triangle, uint32 packet, uint32 first_depth, uint32 second_depth, uint32 third_depth, uint32 state);
uint32 sub_80010000(uint32 triangle, uint32 packet, uint32 mask, uint32 depth);
uint32 sub_80010B60(uint32 packet, uint32 end, uint32 region, uint32 ordering_table);
uint32 sub_80011AB0(uint32 node);
uint32 sub_80011214(uint32 next_triangle, uint32 vertices);
void sub_800114B0(uint32 region, uint32 vertices, uint32 state, uint32 colors[3]);
uint32 level_sub_8004943C(void);
void sub_80015B68(uint32 left, uint32 right);
void sub_8001586C(uint32 enabled);
void sub_80015BE8(uint32 left, uint32 right);
uint32 level_upload_taf_images(const uint8 *data, uint32 bytes);
void level_upload_taf_banks(const uint8 *table, uint32 bytes, uint32 first_slot);
void level_sub_80087294(void);
void level_sub_8006B834(uint32 scene);
void sub_80061130(void);
void level_sub_800412E0(void);
uint32 level_sample_pitch(uint32 sample, uint32 programs, const uint8 *header);
uint32 level_sub_8006A8FC(uint32 index);
void level_sub_8006D8A4(uint32 handle_out);
uint32 level_sub_8006D84C(uint32 handle_out, uint32 object);
void level_sub_8006B350(uint32 object);
void sub_8006A76C(uint32 object);
void level_sub_800467EC(uint32 player);
void level_sub_800469E0(void);
void level_sub_800758B4(uint32 controller, uint32 slot, uint32 scale, uint32 mode);
void level_sub_80075810(uint32 controller, uint32 slot, uint32 negative_button,
    uint32 positive_button, uint32 modifier, uint32 mode, uint32 scale,
    uint32 invert, uint32 enabled);
uint32 sub_80066894(void);
void sub_80069514(uint32 packet_view, uint32 script, uint32 selected);
uint32 sub_80066000(uint32 object, uint32 trigger, uint32 offset);
uint32 sub_800694C8(uint32 index, uint32 table);
uint32 sub_8006602C(uint32 object, uint32 trigger);
uint32 level_script_step_native(XportMemoryRef cursor, uint32 owner, uint32 state, uint32 frame, uint32 mode, uint32 layer);
uint32 level_sub_8008CDF4(uint32 state);
uint32 level_sub_8008CFE8(uint32 state);
uint32 level_sub_8006A910(uint32 identity);
uint32 level_sub_80074BB8(uint32 type, uint32 resource);
void level_stop_voice(uint32 voice);
void level_sub_80087080(uint32 material, uint32 bsd, uint32 base);

/* src/game_batch7.c */
uint32 level2p_sub_80066934(uint32 flags, uint32 extra_bytes, uint32 resource_id,
    uint32 resource_arg, uint32 count72, uint32 count120, uint32 count28, uint32 material);
uint32 level2p_script_step_native(XportMemoryRef cursor, uint32 owner, uint32 state, uint32 frame, uint32 mode, uint32 layer);

/* src/game_level_camera.c */
void level_attachment_point_native(uint32 owner, uint32 model, uint32 bone,
    XportMemoryRef output, XportMemoryRef offset, XportMemoryRef matrix);
void level_sub_80044E0C(uint32 object, uint32 anchor, uint32 first_bone, uint32 second_bone,
    uint32 model, uint32 first_offset, uint32 second_offset, uint32 first_out, uint32 second_out);
uint32 level_segment_native(XportMemoryRef start, XportMemoryRef end, uint32 normal_out, uint32 hit_out,
    uint32 distance_out, uint32 material_out, uint32 flags);
uint32 level_sub_8003E3F0(uint32 start, uint32 end, uint32 normal_out, uint32 hit_out,
    uint32 distance_out, uint32 material_out, uint32 flags);
uint32 level_sub_8003EACC(uint32 end, uint32 start, uint32 normal_out, uint32 hit_out,
    uint32 distance_out, uint32 material_out, uint32 flags);
/* src/game_batch9.c */
uint32 sub_8007F31C(uint32 model, uint32 ordering, uint32 index, uint32 pass, sint32 *depth);
uint32 sub_8007DAC0(uint32 model, sint32 *minimum_output, uint32 temporary);
uint32 sub_8007DE4C(uint32 model, uint32 ordering, uint32 index, uint32 pass, sint32 *depth, uint32 temporary);
uint32 level2p_sub_8003DF20(uint32 context);
uint32 level2p_segment_native(XportMemoryRef start, XportMemoryRef end, uint32 normal, uint32 point,
    uint32 fraction_output, uint32 hit, uint32 flags);
uint32 level2p_sub_8003E700(uint32 start, uint32 end, uint32 normal, uint32 point,
    uint32 fraction_output, uint32 hit, uint32 flags);
uint32 level2p_sub_8003EE54(uint32 source);
uint32 level2p_sub_8003EFF4(uint32 start, uint32 end, uint32 index);
uint32 level2p_sub_8003F4C8(uint32 source, uint32 index);
sint32 level2p_sub_8003FA98(uint32 owner);
sint32 level2p_sub_8003FB68(uint32 owner, uint32 target);
uint32 level2p_sub_800402B4(uint32 owner);
void level2p_sub_80041104(uint32 owner);
void multiplayer_initialize_audio(void);
void level2p_sub_800416A8(void);
void multiplayer_reset_sample_banks(void);
void multiplayer_release_sample_bank(uint32 index);
void multiplayer_reset_bank_slots(void);
void multiplayer_reserve_music_blocks(void);
uint32 multiplayer_upload_sample_bank(const uint8 *vab, uint32 bytes, uint32 slot);
uint32 multiplayer_sample_pitch(uint32 sample, uint32 programs, const uint8 *header);
void multiplayer_update_voices(void);
uint32 multiplayer_restart_voice(uint32 bank, uint32 choice, uint32 owner, uint32 volume, uint32 spread, uint32 pitch, uint32 variation, uint32 parameter8, uint32 repeat, uint32 channel, uint32 mode);
void multiplayer_queue_voice_stop(uint32 channel, uint32 *mask);
void multiplayer_fade_object_voices(uint32 owner, uint32 fade);
void multiplayer_detach_object_voices(uint32 owner);
void level2p_sub_8004285C(uint32 delay, uint32 choice, uint32 kind, uint32 owner, uint32 volume, uint32 spread, uint32 pitch, uint32 variation, uint32 repeat, uint32 mode, uint32 parameter11, uint32 parameter12);
void level2p_sub_8004294C(void);
void level2p_sub_80042BC4(void);
void level2p_sub_800433C4(uint32 owner, uint32 index, uint32 amount);
void level2p_sub_800434E8(uint32 owner);
void level2p_sub_80046AF8(uint32 output, sint32 number, uint32 offset, uint32 width);
void level2p_sub_80046BE4(uint32 owner);

/* src/batch_191.c */
uint32 level2p_sub_8006DC9C(uint32 object, uint32 group);

/* src/batch_192.c */
void level2p_sub_80066C64(uint32 owner);
void level2p_sub_8006DE44(uint32 owner);

/* reviewed resource relocation boundaries */
uint32 level_sub_8007529C(uint32 scene);
uint32 level2p_sub_8006F5D0(uint32 owner);
uint32 level_sub_8007540C(uint32 data);
uint32 level2p_sub_8006F740(uint32 data);
void level_sub_80075120(uint32 geometry);
void level_sub_800751B4(uint32 geometry);
void level_sub_800751D0(uint32 geometry);
void level_sub_800751EC(uint32 geometry);
void level2p_sub_8006F454(uint32 data);
void level2p_sub_8006F4E8(uint32 data);
void level2p_sub_8006F504(uint32 data);
void level2p_sub_8006F520(uint32 data);
uint32 sub_80036BF0(uint32 size);

/* reviewed descriptor lookup and player placement */
void level_sub_80075208(void);
void level2p_sub_8006F53C(void);
uint32 level_sub_800754CC(sint32 id);
uint32 level2p_sub_8006F800(uint32 player);
uint32 level_sub_8007555C(uint32 player);
uint32 level2p_sub_8006F890(uint32 owner);
void level_sub_80075684(void);
void level2p_sub_8006FD40(void);
void level_sub_800756D8(uint32 controller, uint32 slot, uint32 buttons, uint32 mode);
void level2p_sub_8006FD98(uint32 player, uint32 button, uint32 mask, uint32 mode);
uint32 level2p_sub_8006FDCC(uint32 group, uint32 index);

/* reviewed input edge and axis configuration boundaries */
void level2p_sub_8006FF1C(uint32 player, uint32 axis, uint32 positive, uint32 negative, uint32 parameter5, uint32 parameter6, uint32 sensitivity, uint32 inverted, uint32 reset);
void level2p_sub_8006FFC0(uint32 player, uint32 axis, uint32 value, uint32 mode);
void level_sub_800759A4(uint32 controller, uint32 slot, uint32 scale);
void level2p_sub_800700B0(uint32 player, uint32 axis, uint32 gain);
uint32 level2p_sub_800700F8(uint32 player, uint32 axis);

/* src/batch_193.c */
uint32 level2p_sub_8006FE38(uint32 controller, uint32 action);

/* src/batch_194.c */
uint32 level2p_sub_8007013C(uint32 player, uint32 axis, uint32 gated);

/* reviewed analog configuration and calibration boundaries */
void level_sub_80075C6C(uint32 controller, uint32 slot, uint32 axis, uint32 threshold, uint32 mode, uint32 scale, uint32 invert);
void level2p_sub_800703AC(uint32 player, uint32 axis, uint32 source, uint32 parameter4, uint32 parameter5, uint32 sensitivity, uint32 inverted);
void level_sub_80075D1C(uint32 controller, uint32 slot, uint32 scale, uint32 mode);
void level2p_sub_8007045C(uint32 player, uint32 axis, uint32 value, uint32 mode);

/* src/batch_195.c */
uint32 level2p_sub_80070748(uint32 player, uint32 axis, uint32 modifier, uint32 gated);
uint32 level2p_sub_800707EC(uint32 player);

/* src/batch_196.c */
sint32 level_sub_8007A290(uint32 owner);
sint32 level2p_sub_80076378(uint32 owner);
sint32 level2p_sub_80074E9C(uint32 owner, uint32 state, uint32 descriptor, uint32 first, uint32 second, uint32 third);

/* src/batch_197.c */
uint32 level2p_sub_80074F84(uint32 owner, uint32 state, uint32 previous, uint32 output, uint32 source_third, uint32 source_first, uint32 source_second);
void level2p_sub_80075074(uint32 owner, uint32 state, uint32 first, uint32 second);

void level2p_sub_80075894(uint32 owner, uint32 state);
void level2p_sub_8007D0DC(uint32 owner, uint32 state);
void level2p_sub_80075438(uint32 owner, uint32 state);

/* src/batch_198.c */
void level_sub_80079A50(uint32 owner);
void level2p_sub_80074648(uint32 owner);
void level_sub_80080478(void);

/* src/batch_199.c */
uint32 level2p_sub_80074A2C(uint32 owner);
void level2p_sub_80082270(uint32 owner);

/* src/batch_200.c */
uint32 level_sub_80079D10(uint32 owner, uint32 unused, uint32 reason);

/* src/batch_201.c */
void level2p_sub_80074C50(uint32 owner, uint32 unused, uint32 output_x, uint32 output_y, uint32 output_z);

/* src/batch_202.c */
void level_sub_8007A32C(uint32 owner);
void level2p_sub_800751BC(uint32 unused, uint32 state, uint32 changed, uint32 model, uint32 animation);

void level_sub_80080380(uint32 owner, uint32 state);
void level_sub_80084670(uint32 owner);
void level_sub_8007CF4C(uint32 owner, uint32 first_bone, uint32 second_bone, uint32 trigger, uint32 parameter5);

/* src/batch_203.c */
uint32 level2p_sub_8007774C(uint32 owner, uint32 flags);

/* src/batch_204.c */
uint32 level_sub_8007B534(uint32 owner);
void level_sub_8007BA00(uint32 owner);

/* src/batch_205.c */
void level_sub_8007C71C(uint32 owner);

/* src/batch_206.c */
uint32 level_sub_8007C1D0(uint32 owner, uint32 damage, uint32 other, uint32 descriptor_index);

/* src/batch_207.c */
void level2p_sub_80079290(uint32 owner);

/* src/batch_208.c */
uint32 level2p_sub_80078D50(uint32 owner, uint32 damage, uint32 other, uint32 descriptor_index);

void level2p_sub_80083618(uint32 owner);

/* src/batch_209.c */
void level2p_sub_8007966C(uint32 object, uint32 first, uint32 second);

/* src/batch_211.c */
uint32 sub_8001573C(uint32 value);
void level_sub_8007F084(uint32 object, uint32 state, uint32 controller);
uint32 level_sub_8007F1E0(uint32 object, uint32 state, uint32 controller);

/* src/batch_212.c */
uint32 level_sub_80082E90(uint32 object, uint32 other);

/* src/batch_213.c */
uint32 level_sub_800832C0(uint32 object);

/* src/batch_214.c */
void level_sub_800845DC(uint32 owner, uint32 trigger);
void level2p_sub_80083584(uint32 owner, uint32 trigger);

uint32 sub_800363FC(uint32 filename, uint32 *size_out, uint32 destination);
void sub_80036E44(uint32 buffer);
/* TODO resolve the live resource extent and retarget the legacy count alias */
/* TODO query the live resource allocation without extending its readable span */
uint32 tim_resource_extent_native(uint32 data);
void tim_upload_payload_native(const uint8 *resource, uint32 readable_bytes, PSX_RECT *rectangle, const uint8 *pixels);
void printf_no_arguments_guest(uint32 format, uint32 format_bytes);

/* src/batch_215.c */
uint32 level_load_return_image(const char *filename);

uint32 resource_lwl_lwr(uint32 address);
void resource_swl_swr(uint32 address, uint32 value);

/* src/batch_216.c */
uint32 level_sub_80086798(uint32 owner);
void level_sub_80086B18(void);

uint32 sub_80016B60(uint32 mode);
uint32 sub_80036AF8(void);
uint32 draft_indirect_call(uint32 target, ...);
void printf_integer_guest(uint32 format, uint32 format_bytes, sint32 value);

/* src/batch_217.c */
void level2p_sub_80087880(uint32 object);

void printf_integer_hex_guest(uint32 format, uint32 format_bytes, sint32 decimal, uint32 hexadecimal);
uint32 sky_step(uint32 color, uint32 divisor);
void sky_band(uint32 packet, uint32 red, uint32 green, uint32 blue, uint32 dr, uint32 dg, uint32 db);

/* src/batch_218.c */
void level_sub_80089174(uint32 buffer_index);

/* src/batch_219.c */
uint32 level_sub_80089D68(uint32 packet, uint32 end, uint32 object, uint32 ordering_table, uint32 channel);

void level_rewind_music(void);
void multiplayer_rewind_music(void);
void level_refill_music(uint32 slot, uint32 count);

/* src/batch_220.c */
void level_music_transfer_complete(void);
void level_music_irq(void);
void multiplayer_music_transfer_complete(void);
void multiplayer_music_irq(void);

/* native path transport: TODO borrow it through the original stream initializer */
uint32 music_stream_start_path_native(uint32 image, const char *path, uint32 path_bytes);
uint32 level2p_music_start_refs_native(XportMemoryRef filename, uint32 filename_bytes);
uint32 level_music_start_refs_native(XportMemoryRef filename, uint32 filename_bytes);
/* native loader transports: TODO bind real prefix objects and exact spans */
const char *level_resource_prefix_native(uint32 image, uint32 address);
uint32 resource_load_path_native(uint32 image, const char *path, uint32 path_bytes);
uint32 bsd_load_path_native(uint32 image, const char *path, uint32 path_bytes, uint32 *selected);
void level2p_sub_8005D490(void);
void spu_voice_adsr_native(sint32 voice, uint16 attack, uint16 decay, uint16 sustain, uint16 release, uint16 level, sint32 attack_mode, sint32 sustain_mode, sint32 release_mode);
uint8 *level_begin_stream(uint32 filename, uint32 slot, uint32 count, uint8 *buffer);
void level_initialize_files(void);
void level_wait_for_read(void);

/* src/batch_221.c */
uint32 level_sub_8008A838(uint32 filename);
void level_start_music_voice(uint32 channel);

uint32 sub_8008ABF8(uint32 x, uint32 y, uint32 width, uint32 height, uint32 fade_in, uint32 fade_out, sint32 duration, sint32 input_delay, uint32 brightness, uint32 fade_target, uint32 input_mask);
#define level_sub_8008ABF8 sub_8008ABF8

/* src/batch_222.c */
uint32 sub_8008B35C(uint32 width, uint32 height, uint32 fade_out, sint32 duration, sint32 input_delay, uint32 fade_target);

void printf_guest_string_integer_guest(uint32 format, uint32 format_bytes, uint32 string, sint32 value);
void printf_integer_pair_guest(uint32 format, uint32 format_bytes, sint32 first, sint32 second);
uint32 level_load_cached_file(uint32 filename, uint32 size_output, uint32 supplied_buffer);

/* src/batch_223.c */
void level_sub_8008C718(uint32 filename, uint32 index);
void level_finish_compartment_read(uint32 index);

void sub_8008A4F8(uint32 allocation, uint32 deferred);
uint32 level_sub_8008C964(uint32 node, sint32 x, sint32 y, sint32 z, uint32 bound_out);
uint32 level_sub_8008C9F0(uint32 node, sint32 x, sint32 y, sint32 z, uint32 bound_out, uint32 result, uint32 visible_out);
uint32 level_sub_8008CB10(uint32 node, uint32 position, uint32 visible_out);
void sub_8001DFB0(uint32 allocation);

/* src/batch_225.c */
void sub_8008CE00(uint32 allocation, uint32 mode);

void level_sub_8008EDDC(uint32 index);
uint32 sub_80053BD4(uint32 buffer_index, uint32 *end_out);
void sub_80053BF4(uint32 cursor);
void level_sub_8008D9D8(uint32 position, uint32 rotation, uint32 scale);

/* src/batch_226.c */
void sub_8008EE0C(uint32 allocation);

/* src/batch_227.c */
void sub_8008F5B0(uint32 unused, uint32 particle, uint32 owner);
void sub_8008F7E4(uint32 unused, uint32 particle, uint32 owner, uint32 lifetime);
uint32 sub_8008FA60(uint32 owner, uint32 group);

sint32 level_sub_80060474(uint32 object, uint32 normal_out);
uint32 level_sub_8003FBFC(uint32 player);
void level_sub_8003F8F0(uint32 object);
uint32 sub_80066318(void);
uint32 sub_800663B8(void);
uint32 level_sub_80074F9C(void);
void level_sub_80075034(void);
void level_sub_8006DA88(void);
void level_sub_80090A30(void);
void level_sub_80090AEC(void);

/* src/batch_228.c */
void sub_8008FDF8(uint32 owner);

sint32 file_poll_read(void);
uint32 level2p_sub_80058C78(uint32 owner, uint32 command, uint32 flags);
void level2p_sub_8005C7F0(void);
void level2p_sub_8005CBB8(void);
void level2p_sub_8005D3B8(uint32 owner, uint32 mode);
void level2p_sub_8005D708(uint32 owner);
void level2p_sub_8005D904(void);
void level2p_sub_8005D944(void);
uint32 level2p_sub_8005D9F4(void);
uint32 level2p_sub_8005DB48(void);
void spu_get_voice_volume_guest(uint32 voice, uint32 left, uint32 right);
void level2p_sub_8005F088(void);
void level2p_sub_8005F418(void);
void level2p_sub_8005F760(void);
uint32 level2p_sub_80087824(uint32 index);
void sprintf_guest_string_integer_guest(uint32 destination, uint32 format, uint32 format_bytes, uint32 string, sint32 value);
void level2p_sub_80065A20(uint32 owner);
uint32 level2p_sub_80065BB8(uint32 index);
uint32 level2p_sub_80065BF8(uint32 id);
void level2p_sub_800677FC(uint32 view, uint32 object);
void level2p_sub_800678F0(uint32 owner);
void level2p_sub_800685CC(uint32 owner);
uint32 sub_8005365C(uint32 kind, uint32 *limit_output);
void sub_8005367C(uint32 cursor);
void level2p_sub_8006B91C(uint32 data, uint32 parameter2, uint32 parameter3, uint32 parameter4, uint32 parameter5, uint32 parameter6, uint32 parameter7, uint32 parameter8);

/* src/batch_229.c */
void level2p_sub_8006A9D4(uint32 owner, uint32 render);
void level2p_sub_8006AE08(uint32 owner, uint32 render);
void level2p_sub_8006B3F4(uint32 owner);
void level2p_sub_8006B4BC(uint32 owner);

/* src/batch_230.c */
uint32 level2p_sub_8006C4B8(uint32 owner, uint32 group);

void level2p_sub_80066BA8(uint32 owner);
uint32 particle_bank_native_direction(uint32 x, uint32 y, uint32 z, const SVECTOR *direction, sint32 red, sint32 green, sint32 blue, sint32 end_red, sint32 end_green, sint32 end_blue, sint32 count, uint32 lifetime, uint32 parameter);
uint32 level_particle_bank_native_direction(uint32 x, uint32 y, uint32 z, const SVECTOR *direction, sint32 red, sint32 green, sint32 blue, sint32 end_red, sint32 end_green, sint32 end_blue, sint32 count, uint32 lifetime, uint32 parameter);
uint32 effect_quad_native_texture(uint32 position, uint32 scale, sint32 angle, const uint8 *color, const uint8 *texture, uint32 render, uint32 packet, uint32 period, uint32 depth_bias, uint32 vertical_scale, uint32 centered);

/* src/batch_231.c */
uint32 level2p_sub_8006C004(uint32 position, uint32 direction, uint32 scale, uint32 count, uint32 lifetime, uint32 parameter, uint32 start_color, uint32 end_color);
void level2p_sub_8006C13C(uint32 owner, uint32 render);

/* src/batch_232.c */
void level2p_sub_8006CCB8(uint32 owner);
void level2p_sub_8006DEE4(uint32 owner);

void level2p_sub_80046E98(uint32 owner, uint32 first, uint32 second);
uint32 particle_burst_native_colors(uint32 position, uint32 direction, uint32 scale, uint32 count, uint32 lifetime, uint32 parameter, const uint8 *start_color, const uint8 *end_color);
uint32 level_particle_burst_native_colors(uint32 position, uint32 direction, uint32 scale, uint32 count, uint32 lifetime, uint32 parameter, const uint8 *start_color, const uint8 *end_color);
uint32 fixed_particle_direction_refs_native(uint32 peer_overlay, uint32 x, uint32 y, uint32 z, XportMemoryRef direction, uint32 red, uint32 green, uint32 blue, uint32 unused_red, uint32 unused_green, uint32 unused_blue, sint32 count, uint32 lifetime);
uint32 fixed_particle_burst_refs_native(uint32 peer_overlay, uint32 position, uint32 normal, uint32 strength, XportMemoryRef start_color, XportMemoryRef end_color);
uint32 particle_burst_refs_native(uint32 peer_overlay, uint32 position, uint32 direction, uint32 scale, sint32 count, uint32 lifetime, uint32 parameter, XportMemoryRef start_color, XportMemoryRef end_color);

/* src/batch_233.c */
void level2p_sub_8006C7EC(uint32 owner);

void built_scene_matrix_native_vectors(uint32 position, const VECTOR *rotation, const VECTOR *scale);

/* src/batch_234.c */
void level2p_sub_8006D634(uint32 owner, uint32 render);

/* src/batch_235.c */
uint32 level2p_sub_8006E544(uint32 owner, uint32 render, uint32 work);

uint32 level2p_sub_80069CD8(uint32 owner);

/* src/batch_236.c */
void level2p_sub_8006EB64(uint32 owner, uint32 render);
void level2p_sub_8006EBF4(uint32 owner);

uint32 level2p_sub_8006EDF8(void);
uint32 level2p_sub_8006EF50(uint32 kind, uint32 descriptor);
uint32 level2p_sub_8006EFEC(uint32 table, uint32 instance);
void level2p_sub_8006F1DC(void);
uint32 level2p_sub_8006F2D0(void);
void level2p_sub_8006F368(void);

/* src/batch_237.c */
void level2p_sub_8006EDD0(uint32 owner);

sint32 distance_native_origin(const uint32 *origin, uint32 target);
uint32 level2p_sub_8006F9B8(uint32 owner);

void level2p_sub_8006FED0(uint32 player, uint32 axis, uint32 positive, uint32 negative, uint32 inverted);

void level2p_sub_80070378(uint32 player, uint32 axis, uint32 source, uint32 inverted);
void local_motion_native_outputs(uint32 owner, uint32 unused, uint32 *output_x, uint32 *output_y, uint32 *output_z);

/* src/batch_240.c */
void level2p_sub_80075D04(uint32 owner, uint32 state);

void level2p_sub_80076118(uint32 owner, uint32 state, uint32 port);

/* src/batch_241.c */
void level2p_sub_80076414(uint32 owner);

void level2p_sub_8007D430(uint32 owner, uint32 state);
void level2p_sub_8007D74C(uint32 owner, uint32 state);
void level2p_sub_8007BED8(uint32 owner, uint32 port);

/* src/batch_242.c */
void level2p_sub_800767D8(uint32 owner);

void sub_80065698(uint32 owner, uint32 draw);
uint32 sub_800802E8(uint32 model, uint32 draw, uint32 index);

/* src/batch_243.c */
void level2p_sub_800777C8(uint32 owner);
void level2p_sub_80077D70(uint32 owner, uint32 render);

void sub_8006543C(uint32 owner);
void level2p_sub_80078060(uint32 owner, uint32 state, uint32 target_state);
void level2p_sub_80078148(uint32 owner, uint32 bind_player);

/* src/batch_244.c */
void level2p_sub_80077F84(uint32 owner);

uint32 memcpy_guest(uint32 destination, uint32 source, sint32 bytes);
uint32 level2p_sub_80078320(uint32 owner, uint32 state, uint32 reset);
void level2p_sub_80078428(uint32 owner, uint32 state);
void level2p_sub_800784A8(uint32 owner, uint32 state);
uint32 level2p_sub_800784E4(uint32 owner);

void level2p_sub_800786F4(uint32 owner);
uint32 contact_native_normal(uint32 moving, uint32 owner, SVECTOR *normal_output, uint32 force);

/* src/batch_245.c */
uint32 level2p_sub_80078958(uint32 owner, uint32 other);

uint32 level2p_ray_native_outputs(uint32 start, const uint32 *end, uint8 *normal_output, SVECTOR *point_output, uint32 *fraction_output, uint8 *hit_output, uint32 flags);
uint32 sphere_line_native_direction(uint32 owner, uint32 target, const SVECTOR *direction, uint32 *distance_output);
void level2p_sub_80079AC0(uint32 owner, uint32 first_bone, uint32 second_bone, uint32 trigger, uint32 parameter5);

void level2p_sub_8007A150(uint32 owner, uint32 first_bone, uint32 second_bone, uint32 trigger);

uint32 level2p_ray_native_points(const uint32 *start, const uint32 *end, uint8 *normal_output, SVECTOR *point_output, uint32 *fraction_output, uint8 *hit_output, uint32 flags);
uint32 sphere_line_native_points(const uint32 *point, uint32 target, const SVECTOR *direction, uint32 *distance_output);
uint32 shape_line_native_points(const uint32 *point, const SVECTOR *direction, uint32 squared_length, uint32 target, uint32 *shape_output);
uint32 level2p_planes_native_points(const SVECTOR *start, const SVECTOR *end, uint32 owner, uint32 *best, SVECTOR *point_output, SVECTOR *normal_output, uint32 *flags_output);
void level2p_attachment_native_points(uint32 owner, uint32 *output, uint32 first_bone, uint32 second_bone, uint32 model, uint32 first_parameter, uint32 second_parameter, SVECTOR *first_output, SVECTOR *second_output);

/* src/batch_246.c */
void level2p_sub_8007ABB4(uint32 owner, uint32 state);

uint32 sub_800706F4(uint32 player, uint32 axis, uint32 gated);

/* src/batch_247.c */
void level2p_sub_8007BC3C(uint32 unused_owner, uint32 state, uint32 controller);
uint32 level2p_sub_8007BD98(uint32 owner, uint32 state, uint32 controller);

void level2p_sub_8007CE34(uint32 owner, uint32 view);
void level2p_sub_8007CED8(uint32 owner, uint32 model);
uint32 level2p_sub_8007D038(uint32 owner);
void level2p_sub_8007D0A4(uint32 player, uint32 data);

void sprintf_guest_two_unsigned_guest(uint32 destination, uint32 format, uint32 format_bytes, uint32 first, uint32 second);

void level2p_sub_8007D528(void);
void level2p_sub_8007D5E4(void);
void level2p_sub_800804C8(uint32 owner);
void level2p_sub_80080508(uint32 owner);
void level2p_sub_800807DC(uint32 owner, uint32 data);

void level2p_sub_80080614(uint32 unused_owner, uint32 target);
void level2p_sub_800806A8(uint32 unused_owner, uint32 target, uint32 record, uint32 offset_mode);
uint32 level2p_sub_80080830(uint32 unused_pickup, uint32 target);
uint32 level2p_sub_80080844(uint32 pickup, uint32 target);

uint32 level2p_sub_800808E8(uint32 pickup, uint32 target);
uint32 level2p_sub_800809D8(uint32 pickup, uint32 target);
uint32 level2p_sub_80080B00(uint32 pickup, uint32 target);
uint32 level2p_sub_80080B98(uint32 pickup, uint32 target);
uint32 level2p_sub_80080C30(uint32 pickup, uint32 target);
uint32 level2p_sub_80081C10(uint32 target, uint32 record, uint32 mode);
void level2p_sub_800885B8(uint32 category, uint32 code);

uint32 level2p_sub_80080CC8(uint32 pickup, uint32 target);
uint32 level2p_sub_80080D60(uint32 pickup, uint32 target);
uint32 level2p_sub_80080DF8(uint32 pickup, uint32 target);
uint32 level2p_sub_80080E90(uint32 pickup, uint32 target);
uint32 level2p_sub_8008109C(uint32 pickup, uint32 target);

uint32 level2p_sub_80081134(uint32 pickup, uint32 target);
uint32 level2p_sub_800811CC(uint32 pickup, uint32 target);
uint32 level2p_sub_80081264(uint32 pickup, uint32 target);
uint32 level2p_sub_800812FC(uint32 pickup, uint32 target);
uint32 level2p_sub_80081394(uint32 pickup, uint32 target);

void level2p_sub_80081A70(uint32 owner);
void level2p_sub_80082138(uint32 owner, uint32 state, uint32 kind);
void level2p_sub_80082300(uint32 owner);
uint32 level2p_sub_800717E4(uint32 player, uint32 layout, uint32 inverted, uint32 mode);
uint32 strcpy_guest(uint32 destination, uint32 source);

/* src/batch_256.c */
void level2p_sub_8008D008(void);

uint32 strcat_guest(uint32 destination, uint32 source);
uint32 strlen_guest(uint32 string);

uint32 native_load_bsd_asset(uint32 filename, uint32 count_out, uint32 (*choose_variant)(XportMemoryRef, uint32));
sint32 native_asset_path(uint32 file_id, char *name, uint32 capacity, uint32 *logical_size);
sint32 asset_read_bytes_native(uint32 file_id, uint32 offset, uint32 bytes, void *output);
uint32 file_read_range_native(uint32 image, uint32 file_id, uint32 offset, uint32 bytes, uint8 *output);
void file_stream_read_native(uint32 image, uint32 offset, uint32 bytes, uint32 slot);
void file_read_complete_native(void);
void sequence_bind_native(void);
uint32 read_cached_asset(uint32 lba, uint32 requested, uint32 destination, uint32 *size);
FILE_ENTRY *file_cache_lookup(const char *path, uint32 path_bytes);
FILE_ENTRY *cached_file_info_native(uint32 image, uint32 filename);
uint32 filename_path_refs_native(uint32 resident_profile, XportMemoryRef destination, uint32 capacity, uint32 filename, uint32 cdrom_prefix);
uint32 file_list_path_refs_native(XportMemoryRef destination, uint32 capacity, uint32 filename);
uint32 level_file_list_path_native(uint32 filename, char *path, uint32 capacity);
uint32 level2p_file_list_path_native(uint32 filename, char *path, uint32 capacity);
uint32 native_find_asset_host(FILE_ENTRY *result, const char *path, uint32 path_bytes);
uint32 strcpy_guest_from_native(uint32 destination, uint32 destination_bytes, const char *source, uint32 source_bytes);
sint32 strcmp_guest_native(uint32 left, uint32 left_bytes, const char *right, uint32 right_bytes);
uint32 strlen_guest_bounded(uint32 string, uint32 string_bytes);

/* src/batch_258.c */
void level_continue_stream(void);
void level_read_stream(uint32 offset, uint32 bytes, uint32 slot);

/* src/batch_260.c */
uint32 sound_set_mono(void);
void sound_set_stereo(void);

/* src/batch_261.c */
void sub_80016168(uint32 packet);
void sub_80016548(uint32 input, uint32 output, uint32 flags);

/* src/batch_262.c */
uint32 sub_800169FC(uint32 input, uint32 output);

/* src/batch_263.c */
sint32 sub_80015B28(uint32 format, ...);

/* src/batch_264.c */
void sub_80019350(uint32 interrupt);
void sub_80019710(uint32 mode);

/* src/batch_265.c */
void sub_8001B9A8(uint32 packet);
void sub_8001B9C8(uint32 packet, sint32 dfe, sint32 dtd, uint32 tpage);
void sub_8001B9F8(uint32 packet);
uint16 sub_8001BA18(sint32 x, sint32 y);
void sub_8001BA38(uint32 packet, uint32 enabled);
void sub_8001BA68(sint32 distance);
void sub_8001BA78(sint32 x, sint32 y);

/* src/batch_266.c */
uint32 sub_8001BB28(uint32 environment, sint32 x, sint32 y, sint32 width, sint32 height);
void sub_8001C748(uint32 packet);

/* src/batch_267.c */
void sub_8001D120(sint32 voice, uint32 output);

/* src/batch_268.c */
uint32 subtract_float_bits(uint32 left, uint32 right);

/* src/batch_269.c */
void sub_8001DB40(uint32 packet);
sint32 sub_8001DD50(sint32 mode);
uint32 sub_8001DF70(uint32 address);

/* src/batch_270.c */
uint16 upload_palette_256(const uint8 *pixels, sint32 x, sint32 y);
uint16 upload_palette_16(const uint8 *pixels, sint32 x, sint32 y);
sint8 sub_8001E2AC(uint32 character);
uint32 sub_8001E3FC(uint32 destination, sint32 bytes);

/* src/batch_271.c */
void sub_8001E5EC(uint32 matrix);
sint32 sub_8001E61C(uint32 vector, uint32 screen, uint32 projection, uint32 flags);
sint8 sub_8001E64C(uint32 character);

/* src/batch_272.c */
sint16 sub_8001FC28(sint16 mode);

/* src/batch_273.c */
void sub_800203C8(uint32 attributes);

/* src/batch_274.c */
void sub_80020A28(uint32 matrix);
void sub_80020A58(sint32 red, sint32 green, sint32 blue);
void sub_80020A78(uint32 matrix);
void sub_80020BB8(uint32 matrix);

/* src/batch_275.c */
void sub_80022480(uint32 destination, uint32 words);
void sub_800224B0(uint32 text);

/* src/batch_276.c */
void sub_80025CB8(uint32 state);

/* src/batch_277.c */
void sub_80026980(uint32 destination, uint32 words);

/* src/batch_278.c */
void sub_8002B0F8(sint32 voice, uint32 output);
uint32 sub_8002B118(sint32 mode, uint32 mask);
uint32 sub_8002B148(void);
uint32 sub_8002B178(sint32 mode, uint32 mask);
uint32 sub_8002B1A8(void);

/* src/batch_279.c */
uint32 sub_8001AB2C(uint32 counter);

/* src/batch_280.c */
sint32 sub_8001A2B4(uint8 mode, uint32 position, uint8 command, uint32 callback, sint32 count);

/* src/batch_281.c */
void sub_8001B634(uint32 state);
void sub_8001B7C4(uint32 state);

/* src/batch_282.c */
void sub_800702A4(uint32 object);
void sub_8007485C(uint32 object);
void sub_80074A38(uint32 object);

/* src/batch_283.c */
void sub_8007192C(uint32 object);

/* src/batch_286.c */
uint32 sub_800741AC(uint32 effect, uint32 view, uint32 scratch);
void sub_800747CC(uint32 object, uint32 view);

/* src/batch_287.c */
uint32 sub_80070DEC(uint32 position, uint32 direction, uint32 scale, sint32 count,
    uint32 lifetime, uint32 parameter, uint32 start_color, uint32 end_color);

/* src/batch_289.c */
void sub_8006FBF0(uint32 object, uint32 render);

/* src/batch_290.c */
uint32 sub_800712A0(uint32 object, uint32 group);

/* src/batch_291.c */
void sub_80070F24(uint32 object, uint32 render);

/* src/batch_292.c */
void sub_800715D4(uint32 object);

/* src/batch_295.c */
void sub_80072EEC(uint32 particle);

/* src/batch_297.c */
uint32 sub_8001A8DC(void);
PsxInterruptCallback sound_set_transfer_callback(PsxInterruptCallback callback);

/* src/batch_298.c */
void sub_8001EFA8(uint32 destination, uint32 source, uint32 words);

/* src/batch_299.c */
uint32 sub_80022AB4(void);
uint32 sub_8002B0E8(void);

void level2p_sub_8004E178(uint32 owner);

void sub_8001AF68(void);
void level2p_sub_8004B60C(uint32 owner, uint32 damage, uint32 target);

void level2p_sub_8005C624(uint32 owner);

uint32 level2p_sub_8005C1A8(uint32 owner, uint32 channel, uint32 ordering_table, uint32 buffer);

void level2p_sub_8005CCF4(void);
uint32 sound_transfer_bank_body(const uint8 *source, uint32 bytes);
void multiplayer_finish_compartment_read(uint32 index);

void level2p_sub_8005BE40(uint32 buffer_index);
void level2p_sub_8005BF8C(uint32 buffer_index);

uint32 level2p_sub_8004CC0C(uint32 owner, uint32 index, uint32 target, uint32 target_index);

void level2p_sub_8004B21C(uint32 target);

/* src/batch_301.c */
uint32 sub_80022664(uint32 value);
uint32 sub_80023BF8(void);
uint32 sub_8002AE48(uint32 a0);

/* src/batch_302.c */
sint32 sub_80022A0C(void);
uint32 sub_80022A84(uint8 status);
uint32 sub_80022AC4(void);
uint32 sub_80022B1C(uint32 destination);
uint32 sub_80028B90(uint32 callback);

/* src/batch_303.c */
uint32 sub_80026000(uint32 port);

/* src/batch_304.c */
sint32 sub_8002C148(uint32 value);
uint32 sub_8001D180(void);
uint32 sub_80022D34(void);
uint32 sub_80027A18(void);
uint32 sub_8001CB3C(uint32 slot, uint32 callback);

/* src/batch_305.c */
uint32 sub_80022454(uint32 slot, uint32 callback);
uint32 vsync_callback_image_guest(uint32 slot, uint32 callback, const char *image);
uint32 sub_8001CB08(uint32 a0);

/* src/batch_306.c */
void sub_8002A980(uint8 voices);
void sub_8002B758(void);
void sound_quit_vm(void);
void sound_enable_reverb(void);
void sound_disable_reverb(void);
void sound_quit_sequence_driver(void);

/* src/batch_307.c */
sint32 sub_8001DD80(sint32 mode);

uint32 sub_8002BA68(uint32 first, uint32 second);
void sound_start_sequence_clock(void);
void sub_8002ADFC(void);
sint32 bios_write_guest_native(sint32 descriptor, uint32 buffer, sint32 bytes);
void sound_start_sequence_timer(uint32 vblank_counter);

/* src/batch_308.c */
void sound_set_tick_mode(sint32 mode);

/* src/batch_309.c */
void sub_80021C68(void);
uint32 sub_80029530(uint32 header, uint32 bank, uint32 allocation_callback, uint32 allocation_argument);

/* src/batch_310.c */
sint32 sub_8001FD18(uint32 header, sint16 bank);
uint32 sub_8002BFC8(uint32 sequence, uint32 track);
uint32 sdk_sequence_key_off_protected_native(sint16 sequence);

/* src/batch_311.c */
void sound_stop_sequence_clock(void);
uint32 sub_80022B7C(uint32 destination, uint32 words);
uint32 sub_80022B9C(uint32 destination, uint32 words);
sint32 CD_getsector(uint32 guest_destination, uint32 words);

/* src/batch_312.c */
uint32 sub_8001AA64(uint32 status, uint32 response);

/* src/batch_313.c */
sint32 sub_80021940(sint32 mode);

/* src/batch_314.c */
uint32 sub_8001F360(void);

/* src/batch_315.c */
void sub_80025D84(uint32 owner);

/* src/batch_316.c */
void sub_80028544(void);

/* src/batch_317.c */
sint32 sub_80028F40(uint32 attributes);

/* src/batch_318.c */
void sub_80028A94(uint32 start, uint32 count);

/* src/batch_319.c */
void sub_8001F46C(uint32 ring_address, uint32 ring_sectors);
void sub_80028EE0(void);

/* src/batch_320.c */
void sub_8001F1FC(uint32 mode, uint32 start, uint32 end, uint32 complete_callback, uint32 limit_callback);

/* src/batch_322.c */
sint16 sub_8001FB68(const uint8 *body, uint32 readable_bytes, sint16 bank);

/* src/batch_323.c */
char *sub_8001ABC8(char *destination, uint32 destination_bytes, const char *source, uint32 source_bytes);

/* src/batch_324.c */
void sub_80025A6C(void);

/* src/batch_325.c */
uint32 level_upload_return_images(const uint8 *resource, uint32 readable_bytes);

/* src/batch_326.c */
uint32 sub_8001DBF4(uint32 data, uint32 metadata);

/* src/batch_327.c */
sint32 sub_8001F28C(uint32 position, uint32 mode);

/* src/batch_328.c */
uint32 sub_80019B00(void);

/* src/batch_329.c */
uint32 sub_80019674(uint32 cleanup_mode);

/* src/batch_330.c */
uint32 sub_8001A848(uint32 result_buffer);

/* src/batch_331.c */
uint32 sub_8001A658(uint32 request_id, uint32 result_buffer);

/* src/batch_332.c */
NATIVE_CALLBACK_INSTALLER sub_80022390(void);

/* src/batch_333.c */
uint32 sub_8001A8EC(void);

/* src/batch_335.c */
sint32 sub_8002257C(uint32 callback, sint32 count);
void sub_80022954(uint8 status, uint32 result);

/* src/batch_336.c */
sint32 sub_8001FD4C(sint32 bytes, sint16 bank);

/* src/batch_337.c */
void sound_close_vab(sint16 bank);

/* src/batch_338.c */
NATIVE_CALLBACK_INSTALLER sub_80026708(void);

/* src/batch_339.c */
uint32 sub_8001BE18(uint32 output, uint32 format, ...);

/* src/multiplayer_maps.c */
void resume_multiplayer_map_3(uint32 module, LEVEL_SELECTION *selection, uint32 pad_buffers, uint32 module_records, uint32 diagnostic_format);
void resume_multiplayer_map_1(uint32 module, LEVEL_SELECTION *selection, uint32 pad_buffers, uint32 module_records, uint32 diagnostic_format);
void resume_multiplayer_map_2(uint32 module, LEVEL_SELECTION *selection, uint32 pad_buffers, uint32 module_records, uint32 diagnostic_format);
void resume_multiplayer_map_5(uint32 module, LEVEL_SELECTION *selection, uint32 pad_buffers, uint32 module_records, uint32 diagnostic_format);
void resume_multiplayer_map_4(uint32 module, LEVEL_SELECTION *selection, uint32 pad_buffers, uint32 module_records, uint32 diagnostic_format);
void resume_multiplayer_map_0(uint32 module, LEVEL_SELECTION *selection, uint32 pad_buffers, uint32 module_records, uint32 diagnostic_format);
void resume_multiplayer_map_6(uint32 module, LEVEL_SELECTION *selection, uint32 pad_buffers, uint32 module_records, uint32 diagnostic_format);

/* src/batch_341.c */
uint32 sub_8005FC28(uint32 point, uint32 polygon, uint32 vertices, uint32 group, uint32 second_offset, sint32 x, uint32 first);

uint32 sub_8003EF5C(uint32 end, uint32 start, uint32 normal_out, uint32 point_out, uint32 distance_out, uint32 material_out, uint32 flags);
uint32 sub_8003F26C(uint32 end, uint32 start, uint32 normal_out, uint32 point_out, uint32 distance_out, uint32 material_out, uint32 flags);
#define level_sub_8003EF5C sub_8003EF5C
#define level2p_sub_8003F26C sub_8003F26C
uint32 level_ray_native_start(uint32 end, const uint32 *start, uint32 normal_output, uint32 point_output, uint32 fraction_output, uint32 hit_output, uint32 flags);

uint32 sub_8005CBA8(uint32 property, uint32 object);
uint32 sub_8005A3E4(uint32 property, uint32 object);
#define level_sub_8005CBA8 sub_8005CBA8
#define level2p_sub_8005A3E4 sub_8005A3E4
uint32 level_ray_query_native(XportMemoryRef end, XportMemoryRef start, XportMemoryRef normal_out, XportMemoryRef point_out, XportMemoryRef distance_out, XportMemoryRef material_out, uint32 flags);
uint32 level2p_ray_query_native(XportMemoryRef end, XportMemoryRef start, XportMemoryRef normal_out, XportMemoryRef point_out, XportMemoryRef distance_out, XportMemoryRef material_out, uint32 flags);

void sub_80040A0C(uint32 object);
void sub_80040D1C(uint32 object);
#define level_sub_80040A0C sub_80040A0C
#define level2p_sub_80040D1C sub_80040D1C
sint32 route_planar_distance(uint32 x, uint32 z);

uint32 sub_80040F48(uint32 object, uint32 radius, uint32 excluded, uint32 mask);
uint32 sub_80041258(uint32 owner, uint32 range, uint32 excluded_index, uint32 mask);
#define level_sub_80040F48 sub_80040F48
#define level2p_sub_80041258 sub_80041258

uint32 sub_8004D268(uint32 point, uint32 direction, uint32 squared_length, uint32 target, uint32 shape_output);
#define level2p_sub_8004D268 sub_8004D268
uint32 shape_line_refs_native(XportMemoryRef point, XportMemoryRef direction, uint32 squared_length, uint32 target, XportMemoryRef shape_output, uint32 shapes, uint32 count);
uint32 level_shape_line_native(uint32 owner, const SVECTOR *direction, uint32 squared_length, uint32 target, uint32 *shape_output);
uint32 level2p_shape_line_native(uint32 owner, const SVECTOR *direction, uint32 squared_length, uint32 target, uint32 *shape_output);

void sub_80067404(uint32 head);
#define level2p_sub_80067404 sub_80067404
uint32 level2p_shape_pair_native(uint32 owner, uint32 *owner_shape_output, uint32 target, uint32 *target_shape_output);

uint32 level_shape_line_native_points(const uint32 *point, const SVECTOR *direction, uint32 squared_length, uint32 target, uint32 *shape_output);

uint32 sub_8005A0C8(uint32 owner, uint32 target, uint32 property, uint32 range, uint32 check_actors, uint32 store_result);
uint32 sub_80057B04(uint32 owner, uint32 target, uint32 property, uint32 range, uint32 check_actors, uint32 store_result);
#define level_sub_8005A0C8 sub_8005A0C8
#define level2p_sub_80057B04 sub_80057B04

uint32 sub_8005291C(uint32 owner, uint32 target);
uint32 level_contact_native_normal(uint32 moving, uint32 owner, SVECTOR *normal_output, uint32 force);

uint32 sub_80054978(uint32 owner, uint32 target);
#define level2p_sub_80054978 sub_80054978

uint32 sub_8004B6DC(uint32 object, uint32 other, uint32 normal_out, uint32 mode);
#define level_sub_8004B6DC sub_8004B6DC
void inverse_object_vector_native(uint32 owner, XportMemoryRef input, XportMemoryRef output);
void inverse_object_points_native(uint32 owner, XportMemoryRef first, XportMemoryRef first_output, XportMemoryRef second, XportMemoryRef second_output, XportMemoryRef third, XportMemoryRef third_output);

uint32 sub_8004C134(uint32 moving, uint32 owner, uint32 normal_output, uint32 force);
#define level2p_sub_8004C134 sub_8004C134
uint32 convex_contact_refs_native(uint32 object, uint32 other, XportMemoryRef normal_out, uint32 mode, uint32 peer_overlay);

void inverse_object_point_pair_native(uint32 owner, XportMemoryRef first, XportMemoryRef first_output, XportMemoryRef second, XportMemoryRef second_output);
uint32 segment_planes_refs_native(XportMemoryRef start, XportMemoryRef end, uint32 owner, XportMemoryRef best, XportMemoryRef point, XportMemoryRef normal, XportMemoryRef flags, uint32 original_address);

uint32 sub_8004BB48(uint32 start, uint32 end, uint32 owner, uint32 best, uint32 point_output, uint32 normal_output, uint32 flags_output);
#define level2p_sub_8004BB48 sub_8004BB48

uint32 moving_contact_refs_native(uint32 moving, uint32 owner, XportMemoryRef best, XportMemoryRef point, XportMemoryRef normal, XportMemoryRef flags, uint32 original_query_address);
uint32 sub_8004C07C(uint32 moving, uint32 owner, uint32 best, uint32 point, uint32 normal, uint32 flags);
#define level2p_sub_8004C07C sub_8004C07C

uint32 sub_8006D8AC(uint32 handle);
void level_sub_80043140(uint32 object);
uint32 level_sub_80073BA8(uint32 position, uint32 spread, sint32 count, uint32 velocity_base, uint32 velocity_range, uint32 color, uint32 color_range, uint32 texture_x, uint32 texture_y, uint32 clut_x, uint32 clut_y, uint32 texture_mode, uint32 scale, uint32 smoke_enabled, sint32 smoke_count);
void level2p_sub_800431A0(uint32 owner);
uint32 level2p_sub_8006CD4C(uint32 parent, sint32 fire_count, sint32 smoke_count, uint32 radius, uint32 scale, uint32 property, uint32 intensity, uint32 collision_scale, uint32 geometry);
uint32 level2p_sub_8006DF10(uint32 position, uint32 spread, sint32 count, uint32 velocity_base, uint32 velocity_range, uint32 color, uint32 color_range, uint32 texture_x, uint32 texture_y, uint32 clut_x, uint32 clut_y, uint32 texture_mode, uint32 scale, uint32 smoke_enabled, sint32 smoke_count);
uint32 multiplayer_play_voice(uint32 bank, uint32 choice, uint32 owner, uint32 parameter4, uint32 parameter5, uint32 parameter6, uint32 parameter7, uint32 parameter8, uint32 parameter9, uint32 parameter10, uint32 parameter11);
uint32 sub_8006D7D0(uint32 handle, uint32 object_view);
#define level_sub_8006D7D0 sub_8006D7D0
uint32 sub_80068988(uint32 handle, uint32 object_view);
#define level2p_sub_80068988 sub_80068988
uint32 sub_80043AD4(uint32 moving, uint32 other);
uint32 sub_80043E7C(uint32 moving, uint32 other);
#define level2p_sub_80043E7C sub_80043E7C
uint32 object_handle_equals_refs_native(uint32 handle, XportMemoryRef object, uint32 peer_overlay);
uint32 contact_response_native(uint32 moving, uint32 other, uint32 peer_overlay);

uint32 sub_80043284(uint32 owner, uint32 events);
#define level_sub_80043284 sub_80043284
uint32 sub_8004362C(uint32 owner, uint32 events);
#define level2p_sub_8004362C sub_8004362C
void sub_80043594(uint32 vector, uint32 pitch_output, uint32 heading_output);
#define level2p_sub_80043594 sub_80043594
void vector_angles_refs_native(XportMemoryRef vector, uint32 pitch_output, uint32 heading_output);
uint32 actor_reaction_native(uint32 owner, uint32 events, uint32 peer_overlay);


uint32 level2p_dispatch_native(uint32 address);
void level2p_sub_8003EF14(void);
sint32 multiplayer_find_free_voice(void);
void level2p_sub_80046DD8(void);
void multiplayer_clear_file_cache(void);
void level2p_sub_8004EBA8(void);
void sub_80053548(void);
void sub_80053688(void);
void multiplayer_find_replaceable_compartments(void);
void level2p_sub_8005CAB8(void);
void sub_8005D850(void);
void sub_8005F45C(void);
void level2p_sub_80068C40(void);
void level2p_sub_80071C58(void);
void level2p_sub_80077BFC(void);
uint32 level2p_sub_8007863C(void);
void level2p_sub_800866F4(void);
void level2p_sub_80087A50(void);
void level2p_sub_80087CE0(void);
void level2p_sub_80087D9C(void);
void level2p_sub_80089030(void);
void level2p_sub_800890E4(void);
void multiplayer_stop_music(void);
void level2p_sub_8008A62C(void);
void level2p_sub_8008CD00(void);
void level2p_sub_8008CDBC(void);
void level2p_sub_8008CE50(void);


void level2p_object_draw_native(uint32 callback, uint32 owner, uint32 view);
void level2p_object_destroy_native(uint32 callback, uint32 owner);
void level2p_sub_80044EB4(uint32 owner, uint32 context);
void level2p_sub_80044FA4(uint32 owner);

/* src/batch_360.c */
void sub_800805C4(uint32 owner);


void level2p_object_update_native(uint32 callback, uint32 owner);
void level2p_object_events_native(uint32 callback, uint32 owner, uint32 events);
void level2p_object_touch_native(uint32 callback, uint32 owner, uint32 other);
void level2p_object_contact_native(uint32 callback, uint32 owner, uint32 shape, uint32 other, uint32 other_shape);
void level2p_sub_80044818(uint32 owner);
uint32 level2p_sub_800441E0(uint32 owner, uint32 parameter2, uint32 target, uint32 index);
uint32 level2p_sub_800443BC(uint32 owner, uint32 parameter2, uint32 target, uint32 parameter4);

void gte_transform_refs_native(XportMemoryRef input, XportMemoryRef output, XportMemoryRef flags);

void aim_angles_refs_native(XportMemoryRef origin, XportMemoryRef target, XportMemoryRef angles, sint32 height);

void attachment_anchor_refs_native(uint32 object, XportMemoryRef anchor, uint32 first_bone, uint32 second_bone, uint32 model, XportMemoryRef first_offset, XportMemoryRef second_offset, XportMemoryRef first_out, XportMemoryRef second_out);

void point_pair_aim_native(uint32 origin, uint32 output, XportMemoryRef explicit_point, XportMemoryRef first_point, XportMemoryRef second_point);

/* src/batch_287.c */
uint32 sub_80070DEC(uint32 position, uint32 direction, uint32 scale, sint32 count,
    uint32 lifetime, uint32 parameter, uint32 start_color, uint32 end_color);

/* src/batch_361.c */
void sub_8008142C(uint32 geometry, uint32 state);
void sub_80081474(uint32 geometry, uint32 state);
void sub_80081514(uint32 geometry, uint32 state);
void sub_8008151C(uint32 geometry, uint32 state);
void sub_80081554(uint32 geometry, uint32 state);
void sub_80081560(uint32 geometry, uint32 state);
void sub_8008156C(uint32 geometry, uint32 state);
void sub_800815A4(uint32 geometry, uint32 state);
void sub_800815DC(uint32 geometry, uint32 state);
void sub_80081614(uint32 geometry, uint32 state);
void sub_8008161C(uint32 geometry, uint32 state);
void sub_80081628(uint32 geometry, uint32 state);
void sub_80081660(uint32 geometry, uint32 state);
void sub_8008166C(uint32 geometry, uint32 state);
void sub_80081678(uint32 geometry, uint32 state);
void sub_800816B0(uint32 geometry, uint32 state);

/* src/batch_362.c */
void sub_800816BC(uint32 geometry, uint32 state);

/* src/batch_363.c */
void sub_80083058(uint32 object, uint32 mode, uint32 geometry, uint32 state);
void sub_800832B8(uint32 object, uint32 mode, uint32 geometry, uint32 state);

/* src/batch_365.c */
void sub_80087E78(uint32 buffer_index);

/* src/batch_366.c */
uint32 audio_menu_input(SCREEN_STATE *screen);
uint32 layout_menu_input(SCREEN_STATE *screen);

/* src/batch_366.c */

/* src/batch_367.c */
uint32 controls_menu_input(SCREEN_STATE *screen);

/* src/batch_368.c */
uint32 enigma_menu_input(SCREEN_STATE *screen);

/* src/batch_176.c */
uint32 options_input(SCREEN_STATE *screen);

/* src/batch_369.c */
uint32 play_menu_input(SCREEN_STATE *screen);
uint32 uniform_menu_input(SCREEN_STATE *screen);
uint32 war_menu_input(SCREEN_STATE *screen);

/* src/batch_370.c */
uint32 sub_800476E8(uint32 object, uint32 flags);

/* src/game_batch10.c */
uint32 level2p_sub_8006B4F8(uint32 x, uint32 y, uint32 z, uint32 direction, uint32 red, uint32 green, uint32 blue, uint32 parameter8, uint32 parameter9, uint32 parameter10, sint32 count, uint32 mode);
uint32 level2p_sub_8006B804(uint32 position, uint32 rotation, uint32 scale, uint32 first_color, uint32 second_color);
void level2p_sub_8007D310(uint32 player, uint32 change);
void level2p_sub_8007D3EC(uint32 player);
void level2p_sub_800444C8(uint32 owner);
void level2p_sub_80044CD4(uint32 owner, uint32 context);
void level2p_sub_800450D8(uint32 origin, uint32 target, uint32 output, sint32 height);
void level2p_sub_800451CC(uint32 owner, uint32 output, uint32 first_bone, uint32 second_bone, uint32 model, uint32 first_parameter, uint32 second_parameter, uint32 first_output, uint32 second_output);
void level2p_sub_800452B0(uint32 owner, uint32 output);
void level2p_sub_800466FC(uint32 owner, uint32 context);
uint32 level2p_sub_8008C61C(uint32 model, uint32 bone, uint32 output);
void level2p_sub_80045444(uint32 owner, uint32 moving);
void level2p_sub_80045520(uint32 owner, uint32 output);
void level2p_sub_80045544(uint32 owner, uint32 origin, uint32 output);
sint32 level2p_sub_8006883C(uint32 origin, uint32 target);
void level2p_sub_800452D0(uint32 owner, uint32 origin, uint32 output, uint32 explicit_point, uint32 model, uint32 first_point, uint32 second_point);
void level2p_sub_80045570(uint32 owner, uint32 moving, uint32 first_bone, uint32 second_bone, uint32 explicit_point, uint32 model, uint32 first_parameter, uint32 second_parameter, uint32 timed);
uint32 level2p_sub_80045718(uint32 owner, uint32 kind, uint32 model, uint32 speed, uint32 first_bone, uint32 second_bone, uint32 explicit_point, uint32 parameter8, uint32 damage, uint32 duration, uint32 extra_bytes, uint32 draw_model, uint32 first_parameter, uint32 second_parameter, uint32 timed, uint32 object_flags, uint32 role_flags, uint32 state);
void level2p_sub_80045B1C(uint32 owner, uint32 red, uint32 green, uint32 blue, uint32 end_red, uint32 end_green, uint32 end_blue);
void level2p_sub_80066BC8(uint32 owner);
uint32 level2p_sub_80045BF8(uint32 owner, uint32 model, uint32 first_bone, uint32 second_bone, uint32 timer, uint32 speed, uint32 explicit_point, uint32 first_parameter, uint32 second_parameter);
uint32 level2p_sub_80045E68(uint32 owner, uint32 first_bone, uint32 second_bone, uint32 explicit_point, uint32 model, uint32 first_parameter, uint32 second_parameter, uint32 damage, uint32 spread, uint32 timed, uint32 kind, uint32 object_flags, uint32 role_flags, uint32 state);
uint32 level2p_sub_8004609C(uint32 owner, uint32 first_bone, uint32 second_bone, uint32 explicit_point, uint32 first_parameter, uint32 second_parameter, uint32 timed, uint32 kind, uint32 object_flags, uint32 role_flags, uint32 state);
uint32 level2p_sub_80046318(uint32 owner, uint32 first_bone, uint32 second_bone, uint32 explicit_point, uint32 model, uint32 first_parameter, uint32 second_parameter, uint32 timed, uint32 kind, uint32 object_flags, uint32 role_flags, uint32 state);
uint32 level2p_sub_80046500(uint32 owner);
void level2p_sub_8004696C(uint32 owner);
void level2p_sub_80046C6C(uint32 owner);
void level2p_sub_80046E80(uint32 owner, uint32 x, uint32 y, uint32 z);
void level2p_sub_80046EAC(uint32 state);

/* src/game_level_motion.c */
void level_sub_80040DF4(uint32 object);
void level_detach_object_voices(uint32 object);
void level_sub_8006B89C(uint32 object);
void level_sub_8006DA50(uint32 object);
void sub_8006A37C(uint32 object);
void sub_80066918(uint32 message);
void sub_800665FC(uint32 owner, uint32 instance);
uint32 level_sub_8007C030(uint32 object, uint32 other);
uint32 level_sub_80083988(uint32 point, uint32 extra, uint32 center, uint32 radius);
uint32 level_sub_800839F0(uint32 point, uint32 center, uint32 radius, uint32 lower, uint32 upper);
uint32 level_sub_80083D30(uint32 point, uint32 extra, uint32 descriptor);
void level_sub_800840E0(uint32 object);
void level_sub_80083EF0(uint32 object, uint32 descriptor);
void level_sub_80083DE8(uint32 object, uint32 descriptor);
void level_sub_80074E10(uint32 descriptor);
uint32 sub_80066EA0(uint32 event, uint32 owner, uint32 instance, uint32 payload, uint32 receiver);
uint32 sub_800662CC(uint32 message, uint32 actor, uint32 trigger, uint32 sender);
uint32 sub_8005359C(uint32 left_owner, uint32 left_instance, uint32 right_owner, uint32 right_instance, uint32 category);
uint32 sub_80064870(uint32 object);
uint32 level_sub_800830BC(uint32 object, uint32 other);
void level_sub_8004301C(uint32 object, uint32 index, uint32 amount);
uint32 sub_800670E8(uint32 registration, uint32 owner, uint32 instance, uint32 sender, uint32 event);
void level_sub_80088A5C(uint32 buffer_index);
void sub_80064550(void);
uint32 sub_8007711C(uint32 point, uint32 radius, uint32 height, uint32 first, uint32 second, uint32 third, uint32 plane);
uint32 sub_800776C0(uint32 point, uint32 radius, uint32 height, uint32 mode, uint32 first, uint32 second, uint32 third, uint32 plane);
sint32 level_sub_8007848C(uint32 point, uint32 radius, uint32 height, uint32 faces, uint32 indices, uint32 face_count, uint32 movement, uint32 filter, uint32 auxiliary, uint32 planes, uint32 distances, uint32 capacity, uint32 initial_count, uint32 mode);
sint32 level_sub_800787C0(uint32 point, uint32 radius, uint32 height, uint32 movement,
    uint32 auxiliary, uint32 planes, uint32 distances, uint32 capacity, uint32 filter, uint32 mode);
void level_sub_80089A0C(uint32 view);
void level_sub_80088280(uint32 view, uint32 buffer_index, uint32 ordering_table);
uint32 level_draw_background(uint32 view);
void level_select_packet_buffer(uint32 buffer);
void level_sub_8006C08C(uint32 head);
void level_sub_8007D5C8(uint32 object, uint32 yaw, uint32 pitch, uint32 enabled);
void level_sub_8007B350(uint32 object);
void level_sub_80084400(uint32 object);
void level_sub_800845A8(uint32 object);
uint32 level_sub_80078A38(uint32 x, uint32 z, uint32 index);
uint32 level_sub_80078AA4(uint32 x, uint32 z, uint32 radius, uint32 index);
void level_sub_800770A8(void);
sint32 level_sub_80078E2C(uint32 point, uint32 radius, uint32 height, uint32 movement, uint32 auxiliary,
                        uint32 planes, uint32 distances, uint32 capacity, uint32 filter, uint32 mode);
sint32 level_sub_80078D1C(uint32 start, uint32 count, uint32 previous, uint32 position, uint32 radius,
                        uint32 height, uint32 planes, uint32 distances);
void level_sub_80078C4C(uint32 plane, uint32 position, uint32 previous, uint32 height, uint32 radius);
sint32 sub_80078F60(uint32 object, uint32 movement, uint32 previous, uint32 mode_out);
uint32 sub_800165D8(uint32 matrix, uint32 scale);
uint32 sub_8001AF98(uint32 rotation, uint32 matrix);
void level_sub_8006C808(uint32 object);
void object_angle_matrix_native(uint32 object, XportMemoryRef output);
void level_sub_8006A870(uint32 object, uint32 matrix);
void sub_8008D918(uint32 position, uint32 rotation, uint32 scale, uint32 output);

/* src/game_batch15.c */
uint32 sub_80071CCC(uint32 point, uint32 radius, uint32 height, uint32 first_vertex, uint32 second_vertex, uint32 third_vertex, uint32 plane);
uint32 sub_80072270(uint32 point, uint32 radius, uint32 height, uint32 mode, uint32 first_vertex, uint32 second_vertex, uint32 third_vertex, uint32 plane);
uint32 level2p_sub_8007377C(uint32 plane, uint32 position, uint32 height, uint32 radius);
void level2p_sub_800737FC(uint32 plane, uint32 position, uint32 previous_position, uint32 height, uint32 radius);
uint32 level2p_sub_800738CC(uint32 begin, uint32 count, uint32 previous_position, uint32 position, uint32 radius, uint32 height, uint32 planes, uint32 distances);
uint32 level2p_sub_80073370(uint32 point, uint32 radius, uint32 height, uint32 normal, uint32 auxiliary_output, uint32 plane_output, uint32 distance_output, uint32 capacity, uint32 parameter9, uint32 parameter10);
uint32 level2p_sub_800735E8(uint32 x, uint32 z, uint32 index);
uint32 level2p_sub_80073654(uint32 x, uint32 z, uint32 radius, uint32 index);
uint32 level2p_sub_800739DC(uint32 point, uint32 radius, uint32 height, uint32 normal, uint32 auxiliary_output, uint32 plane_output, uint32 distance_output, uint32 capacity, uint32 parameter9, uint32 parameter10);
uint32 level2p_sub_8007303C(uint32 point, uint32 radius, uint32 height, uint32 triangles, uint32 indices, uint32 index_count, uint32 normal, uint32 mode, uint32 auxiliary_output, uint32 plane_output, uint32 distance_output, uint32 capacity, uint32 previous_count, uint32 filter);
uint32 sub_80073B10(uint32 owner, uint32 normal, uint32 previous_position, uint32 contact_output);
void level2p_sub_80065B2C(uint32 owner, uint32 output);
void level2p_sub_800742C8(uint32 owner, uint32 player);
void level2p_sub_80082394(uint32 owner, uint32 force);
void level2p_sub_8006921C(uint32 output, uint32 parameter2, uint32 parameter3, uint32 parameter4, uint32 parameter5, uint32 parameter6, uint32 parameter7, uint32 parameter8, uint32 parameter9, uint32 parameter10);
void level2p_sub_80068E64(uint32 effect, uint32 owner, uint32 mode, uint32 kind, uint32 parameters);
void level2p_sub_8007A898(uint32 owner);
uint32 level2p_sub_80087920(uint32 owner, uint32 point, uint32 parameter);

/* src/game_level_motion.c */



void level_matrix_vectors_native(uint32 position, const VECTOR *rotation, const VECTOR *scale, MATRIX *output);

/* src/game_batch16.c */
void level2p_sub_8008BC04(uint32 position, uint32 rotation, uint32 scale);
void level2p_sub_80068694(uint32 owner, uint32 scene);
void level2p_sub_800708A0(uint32 player, uint32 source);
void level2p_sub_80070808(uint32 player, uint32 source);
void level2p_sub_80070858(uint32 player);
void level2p_sub_80074480(uint32 owner, uint32 port);
uint32 level2p_sub_8008695C(uint32 mission, uint32 level);
uint32 level2p_sub_80085BF8(uint32 owner);
uint32 level2p_sub_80077FA4(uint32 owner, uint32 state);
void level2p_sub_800864E0(uint32 owner, uint32 scene, uint32 base);
void level2p_sub_800867C0(uint32 filename);
uint32 multiplayer_upload_taf_images(const uint8 *data, uint32 bytes);
void multiplayer_upload_taf_banks(const uint8 *table, uint32 bytes, uint32 first_slot);
void level2p_sub_800860FC(uint32 scene);
void level2p_sub_80086178(uint32 scene);
void level2p_sub_800861EC(uint32 scene);
void level2p_sub_80086294(uint32 scene);
void level2p_sub_80086310(uint32 scene);
void level2p_sub_80086384(uint32 scene);
void level2p_sub_800863F8(uint32 data);
uint32 sub_8005DA58(uint32 player);
uint32 sub_8005DAD0(uint32 player);
uint32 sub_800705BC(uint32 player, uint32 record, uint32 source, uint32 gated);
uint32 multiplayer_upload_return_images(const uint8 *resource, uint32 readable_bytes);
uint32 multiplayer_load_return_image(const char *filename);
void multiplayer_show_return_screen(uint32 mode);
uint32 level2p_sub_80089E0C(uint32 width, uint32 height, uint32 fade_out, sint32 duration, sint32 input_delay, uint32 fade_target);
void sub_8005D790(uint32 mode);
void level2p_sub_80085F80(uint32 mode);
void level2p_sub_80087B60(uint32 positions, uint32 count);
void multiplayer_start_music_voice(uint32 channel);
uint32 level2p_sub_800892E8(uint32 filename);
void level2p_sub_800707D4(uint32 player, uint32 mode);
uint32 level2p_sub_80070980(uint32 player, uint32 layout, uint32 inverted);

/* src/batch_5.c */
sint32 ground_face_height_native(uint32 image, uint32 face, XportMemoryRef point);

/* src/batch_6.c */
uint32 ground_face_contains_native(uint32 image, XportMemoryRef point, uint32 face);

/* src/game_level_life.c */
void sub_80053AC0(void);
void sub_80053C00(uint32 object);
void level_sub_80082E88(uint32 object);
void sub_80066290(void);
void level_sub_8008A634(void);
void level_sub_80074EA8(void);
void sub_80052C18(void);
void level_sub_800888C4(void);
void level_sub_80088980(void);
void level_sub_80088744(uint32 positions, uint32 count);
void level_sub_8007DD4C(uint32 player);
void level_sub_80080240(uint32 object, uint32 delta);
uint32 level_sub_8006B1C4(uint32 instance, uint32 identity, uint32 flags, uint32 object);
void level_fade_object_voices(uint32 object, uint32 value);
void level_sub_8006DCAC(uint32 destination, uint32 object, uint32 mode, uint32 kind, uint32 values);
void level_sub_8006E004(uint32 destination, uint32 x, uint32 y, uint32 width,
    uint32 height, uint32 depth, uint32 clut_x, uint32 clut_y, uint32 mode, uint32 enabled);
sint32 level_find_free_voice(void);
void level_start_sample(sint32 bank, sint32 sample, uint32 voice, sint32 left, sint32 right, uint32 pitch, uint32 pitch_random);
void level_relative_sound_position(uint32 camera, const uint16 *position, sint16 *output);
sint32 level_sub_80042998(sint32 distance, sint32 mode);
void level_pan_voice(uint32 voice, sint16 *left_out, sint16 *right_out, sint32 mode);
void sub_80069D04(void);
void sub_80052DC4(uint32 operation, uint32 value);
void sub_80069DEC(void);
void sub_8005372C(uint32 id, uint32 text_id);
void sub_80069A74(void);
void sub_80052D70(uint32 trigger);
uint32 level_sub_80074C54(uint32 identity, uint32 trigger);
uint32 level_sub_80074CE8(uint32 identity, uint32 trigger);
void level_sub_80074EE8(uint32 trigger);
void level_sub_8008335C(uint32 identity, uint32 index_out, uint32 resource_out);
void level_sub_800830B0(uint32 object, uint32 mode, uint32 geometry, uint32 state);
uint32 level_sub_80083960(uint32 trigger, uint32 identity, uint32 resource);
sint32 ground_faces_native(uint32 image, XportMemoryRef point, uint32 polygons, uint32 indices, sint32 count, uint32 face_out);
sint32 ground_tree_refs_native(uint32 image, XportMemoryRef point, XportMemoryRef leaf_out, uint32 face_out);
void level_sub_80088170(void);
void level_sub_8008C850(uint32 filename, uint32 index);
uint32 level_sub_8008C514(uint32 material, uint32 index);
uint32 level_sub_8003EB44(uint32 data);
uint32 level_sub_8003F1B8(uint32 data, uint32 index);
void level_sub_8008A580(void);
void level_sub_8008EAC8(void);
void level_sub_8004DE3C(void);
void sub_80052C38(void);
void level_sub_8004A828(uint32 object);
void level_sub_8006BA20(uint32 object);

/* src/game_batch8.c */
uint32 level2p_sub_8008BCF0(uint32 owner, uint32 model, uint32 bone, uint32 output, uint32 offset, uint32 matrix);
uint32 level2p_sub_8006654C(uint32 destination, uint32 id, uint32 kind, uint32 mode);
void level2p_sub_800855FC(uint32 owner, uint32 model);
void sub_8008561C(uint32 owner);
void sub_80065630(uint32 owner);
uint32 level2p_sub_8008CC6C(uint32 owner);
uint32 level2p_sub_8008C840(uint32 minimum, uint32 maximum);
uint32 model_visibility_bounds_native(uint32 peer_overlay, const uint16 *minimum, const uint16 *maximum);
void level2p_sub_80083774(uint32 first, uint32 second, uint32 output, uint32 count);
void level2p_sub_80085658(uint32 first, uint32 second, uint32 output, uint32 count);
uint32 level2p_sub_80083794(uint32 source, uint32 output, uint32 count);
uint32 level2p_sub_800838F4(uint32 model, uint32 animation, uint32 frame, uint32 output);
sint32 level2p_sub_8003F140(uint32 position, uint32 surface_output, uint32 mode, uint32 normal_output, uint32 flag1, uint32 flag2);
void sub_8008BA7C(uint32 owner);
void level2p_sub_80084610(uint32 owner, uint32 model);
uint32 level2p_sub_8003EF88(sint32 x, sint32 z, uint32 index);
sint32 level2p_sub_8003EC18(uint32 position, uint32 surface, uint32 mode, uint32 info, uint32 flag1, uint32 flag2);
sint32 level2p_sub_8003DEE0(uint32 position, uint32 surface, uint32 index_output, uint32 flags);
sint32 level2p_sub_8003DDCC(uint32 position, uint32 surface, uint32 index_output, uint32 flags);
sint32 level2p_sub_8003DC48(uint32 position, uint32 faces, uint32 indices, sint16 count, uint32 index_output, uint32 flag1, uint32 flag2);
uint32 level2p_sub_8003D9A8(uint32 position, uint32 face);
sint32 level2p_sub_8003DB74(uint32 face, uint32 position);
uint32 sub_8007FB10(uint32 model, uint32 draw1, uint32 draw2, uint32 mode);
uint32 sub_8007FF88(uint32 model, uint32 draw, uint32 index, uint32 mode);
uint32 sub_8007E414(uint32 model, uint32 ordering, uint32 index, uint32 temporary);
void sub_800836C0(uint32 model, uint32 format, uint32 source, uint32 output);
uint32 sub_8007EB04(uint32 model, uint32 ordering, uint32 index, uint32 temporary);

/* src/game_level_life.c */
void level_sub_8006E004(uint32 destination, uint32 x, uint32 y, uint32 width,
    uint32 height, uint32 depth, uint32 clut_x, uint32 clut_y, uint32 mode, uint32 enabled);
sint32 ground_candidate_refs_native(uint32 image, XportMemoryRef position, uint32 position_alias, XportMemoryRef leaf_out, XportMemoryRef normal_out);

/* src/game_level_life.c */
void level_sub_8006E004(uint32 destination, uint32 x, uint32 y, uint32 width,
    uint32 height, uint32 depth, uint32 clut_x, uint32 clut_y, uint32 mode, uint32 enabled);
sint32 ground_query_refs_native(uint32 image, XportMemoryRef position, uint32 position_alias, uint32 index_out, XportMemoryRef normal_out);
sint32 ground_owner_refs_native(uint32 image, uint32 object, XportMemoryRef normal_out);

/* src/game_batch7.c */
uint32 level2p_sub_80066934(uint32 flags, uint32 extra_bytes, uint32 resource_id,
    uint32 resource_arg, uint32 count72, uint32 count120, uint32 count28, uint32 material);

/* src/game_batch17.c */
uint32 effect_quad_refs_native(uint32 image, XportMemoryRef position, uint32 scale, uint32 angle, XportMemoryRef color, XportMemoryRef texture, uint32 scene, uint32 packet, uint32 period, uint32 depth_bias, uint32 vertical_scale, uint32 centered);

/* src/game_level_assets.c */
uint32 level_sub_80072704(uint32 effects);
void sub_80052AF4(uint32 object);
void sub_8005163C(uint32 owner, uint32 target, uint32 kind, uint32 model);
uint32 level_sub_8006D600(uint32 kind, uint32 id);
uint32 sub_8008ED30(void);
uint32 level_sub_8008EEF0(void);
uint32 level_sub_80045A78(uint32 owner, uint32 yaw, uint32 pitch, uint32 roll, uint32 offset, uint32 first, uint32 second, uint32 flags, uint32 spread, uint32 damage, uint32 resource, uint32 mode, uint32 extra, uint32 final);
void sub_8006A570(uint32 object);
uint32 level_sub_8006D670(void);
void level_sub_80083F64(uint32 object, uint32 packet);
void level_sub_80083FE8(uint32 object, uint32 packet);
void level_sub_80074DC4(uint32 packet);
void level_sub_8008406C(uint32 object, uint32 packet);
uint32 level_sub_80087308(uint32 mission, uint32 level);
void level_sub_80086B20(uint32 mode);
uint32 level_sub_8004A300(XportMemoryRef header, uint32 count_out);
sint32 level_upload_sample_bank(const uint8 *vab, uint32 bytes, uint32 slot);
void level_sub_80086C9C(uint32 bsd);
void level_sub_80086D18(uint32 bsd);
void level_sub_80086D8C(uint32 bsd);
void level_sub_80086E34(uint32 bsd);
void level_sub_80086EB0(uint32 bsd);
void level_sub_80086F24(uint32 bsd);
sint32 level_sub_8003F788(uint32 material);
uint32 level_sub_8006D888(uint32 slot, uint32 generation);
void level_sub_8006D930(uint32 handle_out, uint32 object);
uint32 sub_80066108(void);
uint32 sub_80066790(void);
void sub_8006685C(void);
uint32 level_sub_8004787C(void);

/* src/game_batch15.c */
sint32 collision_select_refs_native(uint32 peer_overlay, uint32 first, uint32 count, uint32 previous, uint32 position, uint32 radius, uint32 lower_height, XportMemoryRef planes, XportMemoryRef distances);
uint32 collision_region_refs_native(uint32 peer_overlay, XportMemoryRef point, uint32 radius, uint32 height, XportMemoryRef normal, XportMemoryRef auxiliary, XportMemoryRef planes, XportMemoryRef distances, uint32 capacity, uint32 parameter9, uint32 parameter10, uint32 output_base);
uint32 collision_candidates_refs_native(uint32 peer_overlay, XportMemoryRef point, uint32 radius, uint32 height, XportMemoryRef normal, XportMemoryRef auxiliary, XportMemoryRef planes, XportMemoryRef distances, uint32 capacity, uint32 parameter9, uint32 parameter10);
uint32 collision_leaf_refs_native(uint32 peer_overlay, XportMemoryRef point, uint32 radius, uint32 height, uint32 triangles, uint32 indices, uint32 index_count, XportMemoryRef normal, uint32 mode, XportMemoryRef auxiliary, XportMemoryRef planes, XportMemoryRef distances, uint32 capacity, uint32 previous_count, uint32 filter, uint32 output_base);

/* src/game_level_motion.c */
sint32 level_sub_800787C0(uint32 point, uint32 radius, uint32 height, uint32 movement, uint32 auxiliary, uint32 planes, uint32 distances, uint32 capacity, uint32 filter, uint32 mode);
sint32 level_sub_80078E2C(uint32 point, uint32 radius, uint32 height, uint32 movement, uint32 auxiliary, uint32 planes, uint32 distances, uint32 capacity, uint32 filter, uint32 mode);
sint32 level_sub_80078D1C(uint32 start, uint32 count, uint32 previous, uint32 position, uint32 radius, uint32 height, uint32 planes, uint32 distances);

/* src/game_level_render.c */
uint32 level_sub_8008BF00(uint32 region, uint32 ordering_table, uint32 buffer_index, uint32 region_index);
void sub_8008D850(uint32 object);
uint32 level_sub_8008CB58(uint32 region, uint32 visible_out);
uint32 level_sub_8008CBE4(uint32 visible_out);
void sub_8008DA98(void);
void sub_80086634(uint32 object);
void sub_80084718(uint32 model, uint32 format, uint32 source, uint32 output);
void level_sub_80046DD4(uint32 object);
void level_sub_8006C714(uint32 render_context, uint32 object);
void level_sub_80046574(uint32 player);
void level_sub_8007A050(uint32 player, uint32 state, uint32 controller);
void level_sub_800798AC(uint32 object, uint32 controller);
void level_sub_80079718(uint32 player, sint32 mode);
uint32 sub_8006692C(uint32 event, uint32 owner, uint32 instance, uint32 filter, uint32 other_owner, uint32 other_instance, uint32 category, uint32 code, uint32 handler_id);
void level_sub_8003F1F8(uint32 object);
uint32 level_sub_8007BD68(void);
void level_sub_8004770C(uint32 camera);
void level_sub_80048DC8(uint32 camera, uint32 player, uint32 position);
void level_sub_8007BE04(uint32 player);
void level_sub_80086F98(uint32 record);
uint32 level_sub_80049444(uint32 destination, uint32 filename);
uint32 level_sub_8006B5B8(uint32 flags, uint32 extra_bytes, uint32 resource_id,
    uint32 resource_arg, uint32 count72, uint32 count120, uint32 count28, uint32 material);
FILE_ENTRY *level_cache_file(uint32 filename);
uint32 level_sub_8004A374(uint32 filename, uint32 count_out);
uint32 sub_800625BC(void);
void level_sub_80090D38(void);
void sub_800640B4(void);
void level_sub_8007B780(void);
void level_sub_8008EA70(void);

/* src/game_level_assets.c */
uint32 bsd_choose_variant_refs_native(XportMemoryRef header, XportMemoryRef count_out);

/* src/game_runtime.c */
uint32 native_music_enabled(void);
void draft_fail_fast(const char *operation, uint32 address);
void xport_bind_native_spu_transfer(void);
void native_irq_prepare(uint32 environment, uint32 (*handler)(void));
void load_executable(void);
void *draft_guest_pointer(uint32 address, uint32 bytes);
uint32 native_irq_return(void);
void dma_completion_notify_native(uint32 channel);
uint32 native_reset_graph(uint32 mode);
uint32 native_find_asset(uint32 result, uint32 filename);
uint32 read_asset(uint32 filename, uint32 destination, uint32 *size);
uint32 native_load_file(uint32 filename, uint32 size_address, uint32 destination);
uint32 native_load_resource(uint32 filename, uint32 destination, uint32 capacity);
sint32 native_load_overlay(uint32 filename, uint32 destination);
uint32 native_cd_reset(void);

/* src/game_batch16.c */
void bsd_append_path_native(uint32 image, const char *path, uint32 path_bytes);

const uint8 *cd_command_parameter_native(uint8 command, uint32 parameters);

/* src/game_batch15.c */
uint32 level2p_shape_pair_refs_native(uint32 owner, XportMemoryRef owner_shape_output, uint32 target, XportMemoryRef target_shape_output);
uint32 level2p_sphere_line_refs_native(XportMemoryRef point, uint32 target, XportMemoryRef direction, XportMemoryRef distance_output);

/* native CD SDK scalar update remains unresolved */
void sdk_cd_scalar_352ec_native(uint32 value);

/* src/batch_371.c */
void sub_80027DBC(uint32 value);

/* src/batch_372.c */
uint32 shell_read_mdec_status(void);

/* src/batch_373.c */
uint32 script_command_dispatch_native(uint32 handler, uint32 owner, uint32 command, uint32 flags, uint32 peer_overlay);

/* src/batch_374.c */
uint32 level_object_contact_native(uint32 callback, uint32 owner, uint32 shape, uint32 other, uint32 other_shape);
uint32 level_object_events_native(uint32 callback, uint32 owner, uint32 events);
uint32 level_object_touch_native(uint32 callback, uint32 owner, uint32 other);

/* src/batch_375.c */
void level_object_update_native(uint32 callback, uint32 owner);
void level_object_draw_native(uint32 callback, uint32 owner, uint32 view);
void level_object_destroy_native(uint32 callback, uint32 owner);

/* src/screen_callbacks.c */
typedef enum
{
    SCREEN_NORMAL,
    SCREEN_SAVE,
    SCREEN_LOAD
} SCREEN_PROGRESS;

typedef struct
{
    void (*release)(SCREEN_STATE *screen);
    void (*enter)(SCREEN_STATE *screen);
    void (*leave)(SCREEN_STATE *screen);
    void (*draw)(SCREEN_STATE *screen);
    uint32 (*input)(SCREEN_STATE *screen);
    void (*event)(SCREEN_STATE *screen, uint32 result);
    void (*movie_event)(SCREEN_STATE *screen);
    SCREEN_PROGRESS progress;
} SCREEN_CALLBACKS;

typedef struct
{
    uint32 left, top, right, bottom;
} CALIBRATION_BOUNDS;

typedef union
{
    uint32 title_enabled[2][7];
    CALIBRATION_BOUNDS stick;
    uint32 slot_positions[15][2];
} SCREEN_LAYOUT;

typedef struct
{
    SHELL_IMAGE *images[6];
    uint32 frame, ticks;
} PLAY_MENU;

typedef struct
{
    uint32 action;
    uint8 saved, saving, final_stage;
} POSTMISSION_MENU;

typedef struct
{
    uint32 mission, page;
    uint32 bonus_mode, bonus_page;
} SLIDE_MENU;

typedef struct
{
    const uint8 *sequence;
    uint32 frame, timer;
} VIDEO_PREVIEW;

typedef struct
{
    SCREEN_STATE *active, *first, *last;
    VIDEO_PREVIEW preview;
    POSTMISSION_MENU postmission;
    SLIDE_MENU slides;
    uint32 count, frames;
    uint16 rating;
    uint8 exit_requested, progress_loaded, audio_menu_initialized;
} SCREEN_LIST;

extern SCREEN_LIST shell_screens;

struct SCREEN_STATE
{
    const char *name;
    SCREEN_STATE *next, *previous;
    SHELL_GROUP *first_group, *last_group, *selected;
    SHELL_GROUP *layers[2];
    uint32 group_count;
    const SCREEN_CALLBACKS *callbacks;
    PLAY_MENU play;
    SHELL_GROUP *title_selection;
    SHELL_STATISTICS *statistics;
    SHELL_ANIMATION_EVENT animation_event;
    SHELL_ANIM_LIST animations;
    SHELL_MOVIE movie;
    SCREEN_LAYOUT layout;
    uint32 feedback_frames, disconnect_frames;
    uint32 *selection;
    uint8 volume_forward[2], launch_mission;
    uint32 gallery_selection, saved_layout;
    uint8 advance_after_feedback, back_requested;
    uint8 has_layout;
    uint8 enter;
    uint8 leave;
    uint8 draw;
    uint8 input;
    uint8 event;
};

SCREEN_STATE *shell_screen_slot(const char *name);
uint32 shell_name_equal(const char *left, const char *right);
void shell_reset_screens(void);
void shell_bind_screen(SCREEN_STATE *screen, SHELL_ANIMATION_EVENT on_event);
uint8 shell_enable_screen(SCREEN_STATE *screen, uint32 state_bytes);
uint32 shell_run_callbacks(SCREEN_STATE *screen);

/* src/game_level_camera.c */
void level_attachment_point_native(uint32 owner, uint32 model, uint32 bone,
    XportMemoryRef output, XportMemoryRef offset, XportMemoryRef matrix);
void level_sub_80044E0C(uint32 object, uint32 anchor, uint32 first_bone, uint32 second_bone,
    uint32 model, uint32 first_offset, uint32 second_offset, uint32 first_out, uint32 second_out);
uint32 level_segment_native(XportMemoryRef start, XportMemoryRef end, uint32 normal_out, uint32 hit_out,
    uint32 distance_out, uint32 material_out, uint32 flags);
uint32 level_sub_8003E3F0(uint32 start, uint32 end, uint32 normal_out, uint32 hit_out,
    uint32 distance_out, uint32 material_out, uint32 flags);

/* src/game_level_camera.c */
void level_attachment_point_native(uint32 owner, uint32 model, uint32 bone,
    XportMemoryRef output, XportMemoryRef offset, XportMemoryRef matrix);
void level_sub_80044E0C(uint32 object, uint32 anchor, uint32 first_bone, uint32 second_bone,
    uint32 model, uint32 first_offset, uint32 second_offset, uint32 first_out, uint32 second_out);
uint32 level_segment_native(XportMemoryRef start, XportMemoryRef end, uint32 normal_out, uint32 hit_out,
    uint32 distance_out, uint32 material_out, uint32 flags);
uint32 level_sub_8003E3F0(uint32 start, uint32 end, uint32 normal_out, uint32 hit_out,
    uint32 distance_out, uint32 material_out, uint32 flags);

/* src/game_level_motion.c */
void scaled_matrix_refs_native(XportMemoryRef position, XportMemoryRef rotation, XportMemoryRef scale, XportMemoryRef output);

/* src/game_level_projectile.c */
uint32 level_sub_80078BCC(uint32 plane, uint32 position, uint32 height, uint32 radius);
uint32 level_sub_80073960(uint32 object, uint32 group);
void level_sub_80073B08(uint32 object);
void level_sub_800701DC(uint32 object);
void level_scene_matrix_refs_native(uint32 position, XportMemoryRef rotation, XportMemoryRef scale);
void level_sub_800732F8(uint32 object, uint32 render);
void level_sub_8006F7BC(uint32 object, uint32 render);
void level_sub_80044BE4(uint32 object);
uint32 level_sub_800702E0(uint32 x, uint32 y, uint32 z, uint32 direction, uint32 red, uint32 green, uint32 blue, uint32 unused_red, uint32 unused_green, uint32 unused_blue, sint32 count, uint32 lifetime, uint32 unused);
uint32 level_sub_800705EC(uint32 position, uint32 normal, uint32 strength, uint32 start_color, uint32 end_color);

/* src/batch_284.c */
void simple_particle_position_refs_native(uint32 pool, XportMemoryRef position);

/* src/batch_293.c */
void spread_particle_position_refs_native(uint32 pool, XportMemoryRef position, sint32 count, uint32 lifetime,
    uint32 horizontal_spread, uint32 vertical_spread, uint32 size,
    uint32 parameter, uint32 extra_flags);

/* src/game_level_assets.c */
uint32 actor_attachment_resources_refs_native(uint32 object, XportMemoryRef resources);

/* src/game_level_life.c */
void level_sub_8006E004(uint32 destination, uint32 x, uint32 y, uint32 width,
    uint32 height, uint32 depth, uint32 clut_x, uint32 clut_y, uint32 mode, uint32 enabled);
void music_start_current_path_native(void);

/* src/game_level_motion.c */
uint32 level_region_sphere_refs_native(XportMemoryRef point, uint32 extra, uint32 center, uint32 radius);
uint32 level_region_cylinder_refs_native(XportMemoryRef point, uint32 center, uint32 radius, uint32 lower, uint32 upper);
uint32 level_region_contains_refs_native(XportMemoryRef point, uint32 extra, uint32 descriptor);

/* src/batch_2.c */
uint32 level_region_box_refs_native(XportMemoryRef point, uint32 descriptor);

/* src/game_level_player.c */
void projectile_aim_point_refs_native(uint32 owner, uint32 object, uint32 first_bone, uint32 second_bone,
    XportMemoryRef explicit_point, uint32 model, uint32 first_offset, uint32 second_offset, uint32 alternate);
uint32 projectile_create_point_refs_native(uint32 owner, uint32 resource, uint32 model, uint32 speed, uint32 yaw, uint32 pitch, XportMemoryRef point, uint32 unused, uint32 flags, uint32 effect, uint32 state_size, uint32 offset, uint32 first, uint32 second, uint32 damage, uint32 object_flags, uint32 extra_flags, uint32 final);
void steer_vectors_native(uint32 object, XportMemoryRef velocity, XportMemoryRef direction, uint32 turn, uint32 distance, uint32 scaled_turn_offset, uint32 (*update)(uint32));

/* src/game_level_assets.c */
uint32 bullet_create_point_refs_native(uint32 owner, uint32 yaw, uint32 pitch, XportMemoryRef point, uint32 offset, uint32 first, uint32 second, uint32 flags, uint32 spread, uint32 damage, uint32 resource, uint32 mode, uint32 extra, uint32 final);

/* src/batch_110.c */
uint32 rocket_create_point_refs_native(uint32 owner, uint32 first_bone, uint32 second_bone, XportMemoryRef explicit_point, uint32 first_parameter, uint32 second_parameter, uint32 timed, uint32 kind, uint32 object_flags, uint32 role_flags, uint32 state);

/* src/batch_8.c */
sint32 surface_floor_point_refs_native(XportMemoryRef position, XportMemoryRef surface_output, uint32 mode, XportMemoryRef normal_output, uint32 flag1, uint32 flag2);

/* src/game_batch10.c */
void level2p_projectile_aim_point_refs_native(uint32 owner, uint32 moving, uint32 first_bone, uint32 second_bone, XportMemoryRef explicit_point, uint32 model, uint32 first_parameter, uint32 second_parameter, uint32 timed);
uint32 level2p_projectile_create_point_refs_native(uint32 owner, uint32 kind, uint32 model, uint32 speed, uint32 first_bone, uint32 second_bone, XportMemoryRef explicit_point, uint32 parameter8, uint32 damage, uint32 duration, uint32 extra_bytes, uint32 draw_model, uint32 first_parameter, uint32 second_parameter, uint32 timed, uint32 object_flags, uint32 role_flags, uint32 state);
uint32 level2p_bullet_create_point_refs_native(uint32 owner, uint32 first_bone, uint32 second_bone, XportMemoryRef explicit_point, uint32 model, uint32 first_parameter, uint32 second_parameter, uint32 damage, uint32 spread, uint32 timed, uint32 kind, uint32 object_flags, uint32 role_flags, uint32 state);
uint32 level2p_rocket_create_point_refs_native(uint32 owner, uint32 first_bone, uint32 second_bone, XportMemoryRef explicit_point, uint32 first_parameter, uint32 second_parameter, uint32 timed, uint32 kind, uint32 object_flags, uint32 role_flags, uint32 state);

/* src/batch_5.c */
sint32 face_height_group_native(uint32 face, XportMemoryRef position, uint32 group_address);

/* src/batch_6.c */
uint32 face_contains_group_native(XportMemoryRef position, uint32 face, uint32 group_address);
sint32 surface_faces_height_group_native(XportMemoryRef position, uint32 faces, uint32 indices, sint16 count, uint32 index_output, uint32 flag1, uint32 flag2, uint32 group_address);

/* src/batch_7.c */
sint32 surface_tree_height_group_native(XportMemoryRef position, XportMemoryRef surface, uint32 index_output, uint32 flags, uint32 group_address);

/* src/batch_8.c */
sint32 surface_height_copy_native(uint32 position, XportMemoryRef surface, uint32 index_output, uint32 flags, uint32 group_address);
sint32 surface_normal_native(uint32 image, XportMemoryRef position, XportMemoryRef surface, uint32 mode, XportMemoryRef info, uint32 flag1, uint32 flag2);
sint32 surface_floor_image_refs_native(uint32 image, XportMemoryRef position, XportMemoryRef surface_output, uint32 mode, XportMemoryRef normal_output, uint32 flag1, uint32 flag2);

/* src/game_asset_index.c */
uint32 native_asset_info(const char *source, uint32 *byte_count);

/* src/game_runtime.c */
void native_irq_prepare(uint32 environment, uint32 (*handler)(void));
uint32 native_load_bsd_asset(uint32 filename, uint32 count_out,
    uint32 (*choose_variant)(XportMemoryRef, uint32));
uint32 xport_libsnd_sequence_call(uint32 target, uint32 argc, const uint32 *arguments);

#endif
