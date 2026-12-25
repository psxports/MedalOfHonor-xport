#ifndef GAME_SHELL_SIGNATURES_H
#define GAME_SHELL_SIGNATURES_H

#include "game_draft_signatures.h"
#include "shell_input.h"
#include "shell_group.h"
#include "xport_trace.h"
const SHELL_DIRECTORY *shell_load_archive_file(const char *name, uint8 reuse_buffer);
const SHELL_DIRECTORY *shell_read_archive_file(const char *name, SHELL_DIRECTORY *directory);
char *shell_format_disc_path(char *output, uint32 capacity, const char *name, uint32 device_prefix);
void audio_menu_enter(SCREEN_STATE *screen);
void audio_menu_leave(SCREEN_STATE *screen);
void audio_menu_release(SCREEN_STATE *screen);
void audio_menu_draw(SCREEN_STATE *screen);
void calibration_leave(SCREEN_STATE *screen);
void calibration_release(SCREEN_STATE *screen);
void calibration_show_group_images(SCREEN_STATE *screen, uint32 enabled);
void movie_screen_leave(SCREEN_STATE *screen);
void movie_screen_release(SCREEN_STATE *screen);
void layout_menu_enter(SCREEN_STATE *screen);
void layout_menu_leave(SCREEN_STATE *screen);
void layout_menu_release(SCREEN_STATE *screen);
void layout_menu_draw(SCREEN_STATE *screen);
void controls_menu_leave(SCREEN_STATE *screen);
void controls_menu_release(SCREEN_STATE *screen);
void controls_menu_draw(SCREEN_STATE *screen);
void calibration_select_feedback(SCREEN_STATE *screen, sint32 selection);
uint32 movie_poll_skip(void);
void controls_menu_enter(SCREEN_STATE *screen);
void enigma_menu_draw(SCREEN_STATE *screen);
uint32 shell_draw_foreground(SCREEN_STATE *screen);
SCREEN_STATE *shell_find_screen(const char *name);

uint32 shell_run(void);
void shell_initialize(void);
uint32 shell_allocate_arena(uint32 bytes);
SHELL_STATISTICS *shell_allocate_statistics(uint32 rows);
sint32 shell_allocate_work_buffer(uint32 bytes);
uint32 shell_init_display(uint32 packet_count, uint32 secondary);
uint32 shell_set_display_mode(uint32 mode, uint32 background, uint32 red, uint32 green, uint32 blue);
void shell_update_loading(uint32 mode);
void shell_draw_loading(void);
const SHELL_DIRECTORY *shell_open_archive(const char *filename, uint8 work_buffer);
SHELL_TEXTURE_LIST *shell_load_textures(uint8 *data, uint32 bytes, uint32 flags);
SHELL_TEXTURE_LIST *shell_load_texture_list(uint8 *data, uint32 flags, uint32 bytes);
SHELL_TEXTURE *shell_append_texture(SHELL_TEXTURE_LIST *list);
sint32 shell_upload_texture(SHELL_TEXTURE *texture, uint32 flags, uint8 *data, uint32 bytes, uint32 *consumed);
uint32 shell_decode_tim(uint8 *data, uint32 bytes, SHELL_TIM *tim);
void shell_set_camera(const VECTOR *position, const SVECTOR *rotation);
void calibration_reset_stick(void);
void shell_reset_defaults(void);
uint32 movie_screens_create(void);
SCREEN_STATE *shell_create_screen(const char *name);
SHELL_GROUP *shell_append_group(SCREEN_STATE *screen);
SHELL_GROUP_ITEM *shell_append_group_item(SHELL_GROUP *owner);
SHELL_IMAGE *shell_append_image(SHELL_GROUP *owner);
SHELL_WIDGET *shell_append_widget(SHELL_GROUP *owner);
uint32 title_menu_create(void);
uint32 developer_create(void);
uint32 gallery_menu_create(void);
uint32 war_menu_create(void);
uint32 play_menu_create(void);
uint32 uniform_menu_create(void);
uint32 options_create(void);
uint32 briefing_create(void);
uint32 enigma_menu_create(void);
uint32 controls_menu_create(void);
uint32 layout_menu_create(void);
void controls_bind_player(SCREEN_STATE *screen);
uint32 shell_select_settings(SCREEN_STATE *screen);
void shell_release_statistics(SHELL_STATISTICS *stats);


uint32 mission_menu_create(void);
uint32 calibration_create(void);
uint32 audio_menu_create(void);

uint32 video_menu_create(void);

uint32 secret_menu_create(void);
uint32 multiplayer_options_create(void);

uint32 name_entry_create(void);

uint32 save_screen_create(void);

uint32 medals_menu_create(void);

uint32 evaluation_create(void);

uint32 commendation_create(void);

uint32 load_screen_create(void);

uint32 postmission_evaluation_create(void);

uint32 postmission_create(void);

uint32 slide_menu_create(void);

uint32 dwiemp_menu_create(void);

void shell_link_screens(void);

uint32 shell_release_work_buffer(void);

void progress_new_campaign(void);

sint32 shell_remove_texture(SHELL_TEXTURE *node);
sint32 shell_release_textures(SHELL_TEXTURE_LIST *list);

uint32 shell_run_screen(void);

void shell_set_movie_buffers(uint8 *first, uint8 *second);

void movie_screen_enter(SCREEN_STATE *screen);

void title_menu_enter(SCREEN_STATE *screen);
void title_menu_update_availability(SCREEN_STATE *screen);
void shell_load_screen_resource(SCREEN_STATE *screen, const char *name, uint8 generated_path);

uint32 shell_load_image(SHELL_IMAGE *image, const SHELL_DIRECTORY *primary, const SHELL_DIRECTORY *secondary, uint8 fallback);
uint32 shell_load_backgrounds(SCREEN_STATE *screen, const SHELL_DIRECTORY *primary, const SHELL_DIRECTORY *secondary);
uint32 shell_load_groups(SCREEN_STATE *screen, const SHELL_DIRECTORY *primary, const SHELL_DIRECTORY *secondary);


uint32 shell_load_animations(SCREEN_STATE *screen, const SHELL_DIRECTORY *primary, const SHELL_DIRECTORY *secondary);

SHELL_SEQUENCE *shell_append_sequence(SHELL_MODEL *model);
SHELL_MODEL_FRAME *shell_append_model_frame(SHELL_SEQUENCE *sequence);

uint32 shell_model_build_packets(SHELL_MODEL *model, uint32 flags, const uint8 *color);



void shell_fade_in(void);

void title_menu_draw(SCREEN_STATE *screen);
void shell_draw_screen(SCREEN_STATE *screen, uint32 mode);

uint32 shell_draw_background(SCREEN_STATE *screen);

void shell_step_color(SHELL_COLOR *color);
uint32 shell_draw_fade(void);
uint32 shell_step_lighting(SHELL_MODEL *model);
void shell_expand_lighting(const SHELL_LIGHTING *source, SHELL_LIGHT_VALUES *destination);
void shell_pack_lighting(const SHELL_LIGHT_VALUES *source, SHELL_LIGHTING *destination);
void shell_vector_delta(const uint32 first[3], const uint32 second[3], sint32 duration, uint32 output[3]);
uint32 shell_draw_model(SHELL_MODEL *model, uint32 flags);
uint32 title_menu_input(SCREEN_STATE *screen);
void title_menu_event(SCREEN_STATE *screen, uint32 result);
void shell_fade_out(void);
void shell_prepare_level(uint32 mode);
void title_menu_leave(SCREEN_STATE *screen);
void shell_release_screen_resources(SCREEN_STATE *screen);
uint32 shell_release_animation_assets(SCREEN_STATE *screen);
uint32 shell_release_group_assets(SCREEN_STATE *screen);
uint32 shell_release_layer_assets(SCREEN_STATE *screen);
uint32 shell_release_model(SHELL_MODEL *model);
void briefing_enter(SCREEN_STATE *screen);
void briefing_set_image_names(SCREEN_STATE *screen);
void briefing_leave(SCREEN_STATE *screen);
void briefing_event(SCREEN_STATE *screen, uint32 result);
void briefing_draw(SCREEN_STATE *screen);
uint32 briefing_input(SCREEN_STATE *screen);
void shell_shutdown(void);
uint32 shell_release_shared_archive(void);
uint32 shell_destroy_screens(void);
uint32 shell_destroy_screen(SCREEN_STATE *screen);
void shell_release_display(uint32 clear);
uint32 shell_release_arena(void);
uint32 native_draw_sync(uint32 mode);
uint32 native_put_draw_env(uint32 guest_env);
uint32 native_put_disp_env(uint32 guest_env);
uint32 native_draw_otag(uint32 guest_ot);


void shell_apply_lighting(SHELL_TRANSFORM *parameters);
void shell_apply_transform(SHELL_TRANSFORM *parameters);

uint32 native_draw_sync_callback(uint32 callback);
void title_menu_release(SCREEN_STATE *screen);
void briefing_release(SCREEN_STATE *screen);
uint32 shell_remove_group(SHELL_GROUP *group);
sint32 shell_remove_group_item(SHELL_GROUP *owner, SHELL_GROUP_ITEM *node);
uint32 shell_remove_image(SHELL_GROUP *owner, SHELL_IMAGE *node);
sint32 shell_release_movie(SCREEN_STATE *screen);
uint32 shell_remove_widget(SHELL_GROUP *owner, SHELL_WIDGET *node);
#endif
