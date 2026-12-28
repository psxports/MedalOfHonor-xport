#ifndef MOH_SHELL_RENDER_H
#define MOH_SHELL_RENDER_H

#include "psx.h"
#include "game_types.h"
#include "shell_archive.h"
#include "shell_screens.h"
#include "shell_session.h"

typedef struct
{
    MATRIX view;
    VECTOR pos, translation;
    SVECTOR rot;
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
extern const MENU_SETTINGS *control_options;

void shell_fade_out(void);
void shell_fade_in(void);
void shell_draw_scr(SCREEN_STATE *scr, uint32 mode);
sint32 shell_draw_background(SCREEN_STATE *scr);
sint32 shell_release_layer_assets(SCREEN_STATE *scr);
sint32 shell_load_backgrounds(SCREEN_STATE *scr, const SHELL_DIRECTORY *primary, const SHELL_DIRECTORY *secondary);
void shell_draw_image(SHELL_IMAGE *image, uint32 mode);
void shell_draw_widget(const SHELL_WIDGET *widget);
sint32 shell_draw_groups(SCREEN_STATE *scr, uint32 override);
void shell_release_disp(uint32 clear);
sint32 shell_init_disp(uint32 packet_count, uint32 secondary);
sint32 shell_set_disp_mode(uint32 mode, uint32 background, uint32 r, uint32 g, uint32 b);

#endif
