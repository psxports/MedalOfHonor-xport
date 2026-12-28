#ifndef MOH_SHELL_ARCHIVE_H
#define MOH_SHELL_ARCHIVE_H

#include "psx.h"
#include "game_types.h"
#include "shell_loading.h"
#include "shell_models.h"
#include "shell_postmission.h"

typedef struct SHELL_TEXTURE SHELL_TEXTURE;
typedef struct SHELL_DIRECTORY SHELL_DIRECTORY;

struct SHELL_TEXTURE_LIST
{
    SHELL_TEXTURE *first, *last;
    uint32 count;
};

struct SHELL_TEXTURE
{
    SHELL_TEXTURE_LIST *owner;
    SHELL_TEXTURE *prev, *next;
    uint32 mode, width, height, depth, blend;
    uint16 clut, page;
    sint16 x, y;
    uint8 uv[8];
};

typedef struct
{
    DRAWENV draw;
    DISPENV disp;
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
} SHELL_SCREEN_PACKETS;

typedef struct
{
    PSX_RECT area;
    const uint8 *pix;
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
    uint32 center_x, center_y, proj;
    uint8 widescreen;
    uint32 multiplier, divisor, draw_sync, vertical_sync;
    uint8 page, secondary_enabled, queue_enabled;
    SHELL_UPLOAD *queue;
    uint32 capacity, queued;
} SHELL_DISPLAY;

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
    SHELL_DIRECTORY work, shared;
    SHELL_LOADING loading;
    sint32 tex_error;
    uint32 arena_used, arena_capacity, image_count;
    POLY_FT4 (*image_packets)[2];
    uint8 *movie_buffers[2];
    uint8 building_scrs;
    sint32 allocation_error, archive_error, element_error, frame_error;
} SHELL_RESOURCES;

extern SHELL_DISPLAY shell_disp;
extern SHELL_RESOURCES shell_res;

sint32 shell_release_shared_archive(void);
const SHELL_DIRECTORY *shell_load_res_directory(const char *filename, SHELL_DIRECTORY *directory);
sint32 shell_allocate_work_buffer(uint32 bytes);
const SHELL_DIRECTORY *shell_open_archive(const char *filename, uint8 work_buffer);
const SHELL_ARCHIVE_ENTRY *shell_res_find(const SHELL_DIRECTORY *directory, const char *name);
uint32 shell_release_work_buffer(void);
void shell_flush_uploads(void);
SHELL_TEXTURE_LIST *shell_load_textures(uint8 *tim_bytes, uint32 bytes, uint32 flags);
sint32 shell_release_textures(SHELL_TEXTURE_LIST *list);

#endif
