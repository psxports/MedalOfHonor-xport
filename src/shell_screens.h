#ifndef MOH_SHELL_SCREENS_H
#define MOH_SHELL_SCREENS_H

#include "psx.h"
#include "game_types.h"
#include "shell_archive.h"
#include "shell_models.h"
#include "shell_play.h"
#include "shell_postmission.h"
#include "shell_video.h"

typedef struct SHELL_WIDGET SHELL_WIDGET;
typedef struct SHELL_GROUP_ITEM SHELL_GROUP_ITEM;
typedef struct SHELL_GROUP SHELL_GROUP;

typedef struct
{
    uint8 color[4];
    uint16 dirs[9], matrix[3][3];
    uint8 ambient[4];
} WIDGET_LIGHTING;

struct SHELL_WIDGET
{
    SHELL_WIDGET *prev, *next;
    uint32 idx;
    char model_name[28], tex_name[28], tex1_name[28];
    SHELL_MODEL *model;
    SHELL_TEXTURE_LIST *tex, *tex1;
    uint8 single, shared_model, shared_tex, tex_mode, hidden;
    uint32 flags, scr_x, scr_y;
    AXIS_VECTOR pos, rot;
    WIDGET_LIGHTING lighting[2];
    uint32 lighting_idx, options, depth_bias;
    uint32 model_options[3], transform_words[3];
    uint16 transform_halves[3];
    uint32 transform_mode;
    VECTOR scale;
};

typedef struct
{
    uint32 start, end, current;
    uint32 value[4], delta[3];
    uint32 duration, count;
    uint8 reverse;
} SHELL_COLOR;

struct SHELL_IMAGE
{
    SHELL_IMAGE *prev, *next;
    char name[28];
    SHELL_TEXTURE_LIST *tex;
    uint32 idx, depth;
    POLY_FT4 *packets;
    uint16 region[4], x, y, width, height, blend_mode;
    uint8 has_region, rotated, use_size, shared, hidden, disabled, translucent;
    SHELL_COLOR color;
};

struct SHELL_GROUP_ITEM
{
    SHELL_GROUP_ITEM *prev, *next;
    char name[28];
    uint32 idx, values[4], parameters[3], order_value;
    uint8 flags[2];
    SHELL_COLOR color;
};

struct SHELL_GROUP
{
    SCREEN_STATE *owner;
    SHELL_GROUP *prev, *next;
    char name[28], dst[28];
    SCREEN_STATE *target;
    uint32 idx, draw_mode;
    uint8 hidden, disabled, highlight;
    SHELL_GROUP_ITEM *single_item, *item, *first_item, *last_item;
    uint32 item_count;
    SHELL_IMAGE *single_image, *image, *first_image, *last_image;
    uint32 image_count;
    SHELL_WIDGET *single_widget, *widget, *first_widget, *last_widget;
    uint32 widget_count;
};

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

struct SCREEN_STATE
{
    const char *name;
    SCREEN_STATE *next, *prev;
    SHELL_GROUP *first_grp, *last_grp, *sel;
    SHELL_GROUP *layers[2];
    uint32 grp_count;
    const SCREEN_CALLBACKS *callbacks;
    PLAY_MENU play;
    SHELL_GROUP *title_selection;
    SHELL_STATISTICS *statistics;
    SHELL_ANIMATION_EVENT anim_event;
    SHELL_ANIM_LIST anims;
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

void shell_release_scr_res(SCREEN_STATE *scr);
sint32 shell_destroy_screens(void);
SCREEN_STATE *shell_create_scr(const char *name);
SHELL_GROUP *shell_allocate_grp(SCREEN_STATE *scr);
SHELL_GROUP *shell_append_grp(SCREEN_STATE *scr);
SHELL_GROUP_ITEM *shell_allocate_grp_item(void);
SHELL_GROUP_ITEM *shell_append_grp_item(SHELL_GROUP *owner);
SHELL_IMAGE *shell_allocate_image(void);
SHELL_IMAGE *shell_append_image(SHELL_GROUP *owner);
SHELL_WIDGET *shell_allocate_widget(void);
SHELL_WIDGET *shell_append_widget(SHELL_GROUP *owner);
SHELL_MOVIE *shell_create_movie(SCREEN_STATE *scr);
uint32 shell_name_equal(const char *left, const char *right);
SHELL_GROUP *shell_find_grp(SCREEN_STATE *scr, const char *name);
SCREEN_STATE *shell_find_scr(const char *name);
void shell_cycle_image(SHELL_GROUP *grp, uint32 forward, const MENU_SETTINGS *options);
void shell_move_selection(SCREEN_STATE *scr, uint32 forward);
SHELL_GROUP *shell_grp_by_idx(SCREEN_STATE *scr, uint32 idx);
SHELL_IMAGE *shell_find_image(SHELL_GROUP *grp, uint32 idx);
void shell_load_scr_res(SCREEN_STATE *scr, const char *name, uint8 generated_path);
sint32 shell_load_image(SHELL_IMAGE *image, const SHELL_DIRECTORY *primary, const SHELL_DIRECTORY *secondary, uint8 fallback);
sint32 shell_load_widget(SHELL_WIDGET *widget, const SHELL_DIRECTORY *primary, const SHELL_DIRECTORY *secondary, uint8 fallback);

#endif
