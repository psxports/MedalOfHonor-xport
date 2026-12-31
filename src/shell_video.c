#include "shell_video.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "psx_spu.h"

#include "diagnostics.h"
#include "shell_archive.h"
#include "shell_audio.h"
#include "shell_callbacks.h"
#include "shell_input.h"
#include "shell_progress.h"
#include "shell_render.h"
#include "shell_screens.h"
#include "shell_session.h"

static uint8 movie_volume;
static sint32 movie_error;

void movie_init(void)
{
    CdlATV volume = {127, 127, 127, 127};
    uint8 response[8];
    shell_res.movie_buffers[0] = NULL;
    shell_res.movie_buffers[1] = NULL;
    movie_volume = 110;
    movie_error = 0;
    CdControl(CdlDemute, NULL, response);
    CdMix(&volume);
}

void movie_scr_draw(SCREEN_STATE *scr)
{
    uint32 volume = game_settings.effects_volume << 5;
    if ((volume & 0xFFE0) >= 128)
        volume = 127;
    MOVIE_SETTINGS settings = {.width = 320, .image_width = 320, .image_height = 240, .final_frame = 0x7FFFFFFF, .stream_parameter = 0x20400, .volume = (uint16)volume, .poll_input = movie_poll_skip, .export_x = 512};
    shell_configure_movie(scr, &settings);
    shell_mix_cd_audio(127, game_settings.sound_mode == 1);
    movie_volume = 127;
    if (shell_draw_background(scr) < 0)
        fprintf(stderr, "Movie skipped: %s (status %d)\n", scr->movie.path, movie_error);
}

static sint32 movie_run(const char *media, uint32 last_frame, const XportFmvPlayback *playback, sint32 serial_volume)
{
    char path[260];
    uint32 i;
    uint32 *saved_vram;
    sint32 playback_status;
    PSX_RECT video_area = {0, 0, 960, 480};
    SpuCommonAttr saved_audio = {0}, movie_audio = {0};
    SpuReverbControl saved_control;
#if !defined(AP_WEB)
    size_t movie_bytes;
#endif
    if (!media)
        return -3;
    while (*media == 0x5Cu || *media == '/')
    {
        ++media;
    }
    memcpy(path, "DATA/", 5);
    for (i = 0; i < sizeof(path) - 5u; ++i)
    {
        uint8 byte = (uint8)media[i];
        if (byte == 0 || byte == ';')
            break;
        if (byte >= 'a' && byte <= 'z')
            byte -= 'a' - 'A';
        path[i + 5] = byte == 0x5C ? '/' : byte;
    }
    if (i == 0 || i == sizeof(path) - 5u)
        return -3;
    path[i + 5] = 0;
#if defined(AP_WEB)
    if (!strcmp(path, "DATA/MOVIE/INTRO/EA_LOGO.STR") || !strcmp(path, "DATA/MOVIE/INTRO/DWI.STR"))
    {
    #if 0
        return xport_fmv_play_configured(path, last_frame, 0, playback);
    #else
        return 1;
    #endif
    }
#endif
#if !defined(AP_WEB)
    if (!xport_file_size(path, &movie_bytes) || !movie_bytes)
        return -3;
#endif
    saved_vram = malloc(460800 * sizeof(uint16));
    if (saved_vram == NULL)
        return -1;
    StoreImage(&video_area, saved_vram);
    SpuGetCommonAttr(&saved_audio);
    spu_reverb_export(&saved_control);
    saved_audio.mask = SPU_COMMON_CDVOLL | SPU_COMMON_CDVOLR | SPU_COMMON_CDMIX;
    saved_audio.cd.mix = saved_control.control & 1;
    if (serial_volume < 0)
    {
        movie_audio.mask = saved_audio.mask;
        movie_audio.cd.volume.left = movie_audio.cd.volume.right = (sint16)(game_settings.effects_volume >= 4 ? 0x3FFF : game_settings.effects_volume * 4096);
        movie_audio.cd.mix = 1;
        SpuSetCommonAttr(&movie_audio);
    }
    else
    {
        SsSetSerialVol(0, serial_volume, serial_volume);
    }
    playback_status = xport_fmv_play_configured(path, last_frame, 0, playback);
    SpuSetCommonAttr(&saved_audio);
    LoadImagePSX(&video_area, saved_vram);
    free(saved_vram);
    return playback_status == 1 || playback_status == 2 ? playback_status : -1;
}

typedef struct
{
    uint32 mode, width, x, y, image_width, image_height;
    uint32 pending, overlay, number;
    uint32 (*poll_input)(void);
    uint32 *border;
} MOVIE_CONTEXT;

static sint32 movie_frame(void *opaque, uint32 frame_number)
{
    MOVIE_CONTEXT *movie = opaque;
    PSX_RECT src = {512, 0, 320, 240};
    movie->number = frame_number;
    movie->pending = 1;
    if (!movie->overlay)
        return 1;
    if (movie->mode != 0 || movie->width != 320 || movie->x != 0 || movie->y != 0 || movie->image_width != 320 || movie->image_height != 240)
        runtime_error("Unsupported movie border geometry", movie->width);
    if (movie->border == NULL)
        movie->border = malloc(76800 * sizeof(uint16));
    if (movie->border == NULL)
        return -1;
    StoreImage(&src, movie->border);
    return 1;
}

static sint32 movie_strip(void *opaque, uint32 word_x, uint8 *rgb, uint32 rows)
{
    MOVIE_CONTEXT *movie = opaque;
    const uint8 *src = (const uint8 *)movie->border;
    uint32 x, y, start_column;
    if (movie->overlay == 0)
        return 1;
    if (rows != 240 || word_x > 456 || word_x % 24 != 0 || src == NULL)
        return -1;
    start_column = word_x / 24 * 16;
    for (y = 0; y < rows; ++y)
    {
        for (x = 0; x < 16; ++x)
        {
            uint32 column = start_column + x;
            if (y < 39 || y >= 208 || column < 49 || column >= 275)
            {
                uint32 offset = (y * 320 + column) * 2;
                uint32 color = src[offset] | (uint32)src[offset + 1] << 8;
                uint32 r = color & 31;
                uint32 g = color >> 5 & 31;
                uint32 b = color >> 10 & 31;
                rgb[y * 48 + x * 3] = r << 3 | r >> 2;
                rgb[y * 48 + x * 3 + 1] = g << 3 | g >> 2;
                rgb[y * 48 + x * 3 + 2] = b << 3 | b >> 2;
            }
        }
    }
    return 1;
}

static uint32 movie_buttons(void *opaque, sint32 pad_idx)
{
    MOVIE_CONTEXT *movie = opaque;
    uint32 button_event;

    if (movie->pending == 0 || !xport_fmv_ready())
        return 0;
    movie->pending = 0;
    if (!movie->poll_input)
        return 0;
    button_event = movie->poll_input();
    return button_event == 2 ? PADRdown : 0;
}

sint32 shell_play_movie(const SHELL_MOVIE *movie)
{
    MOVIE_CONTEXT movie_ctx = {0};
    XportFmvPresentation presentation = {0};
    XportFmvPlayback playback = {0};
    uint32 final_frame;
    sint32 playback_status;
    const MOVIE_SETTINGS *settings = &movie->settings;
    movie_error = 0;
    movie_ctx.mode = settings->mode;
    movie_ctx.width = settings->width;
    movie_ctx.x = settings->x;
    movie_ctx.y = settings->y;
    movie_ctx.image_width = settings->image_width;
    movie_ctx.image_height = settings->image_height;
    movie_ctx.overlay = movie->framed;
    movie_ctx.poll_input = settings->poll_input;
    final_frame = movie->last_frame;
    if (settings->export_frame)
        runtime_error("Unsupported movie frame export", final_frame);
    if (movie_ctx.mode > 1 || movie_ctx.width == 0 || movie_ctx.width > 640 || movie_ctx.width & 15 || movie_ctx.x > movie_ctx.width || movie_ctx.y >= 240 || movie_ctx.image_width == 0 || movie_ctx.image_width > movie_ctx.width - movie_ctx.x || movie_ctx.image_width & 15 || movie_ctx.image_height == 0 || movie_ctx.image_height > 240 - movie_ctx.y)
        return -1;
    presentation.width = movie_ctx.width;
    presentation.height = 240;
    presentation.video_x = movie_ctx.x;
    presentation.video_y = movie_ctx.y;
    presentation.screen_height = 240;
    presentation.controllers = 1;
    presentation.skip_buttons = PADRdown;
    presentation.skip_held = 1;
    presentation.context = &movie_ctx;
    presentation.frame = movie_frame;
    presentation.strip = movie_strip;
    presentation.read_buttons = movie_buttons;
    playback.presentation = &presentation;
    playback.page_stride = 240;
    playback.skip_after_present = 1;
    playback.preserve_volume = 1;
    playback_status = movie_run(movie->path, final_frame, &playback, movie_volume);
    if (getenv("MOH_VIDEO_TRACE"))
        fprintf(stderr, "MOVIE %s status %d frame %u target %u\n", movie->path, playback_status, movie_ctx.number, final_frame);
    free(movie_ctx.border);
    if (playback_status < 0)
    {
        movie_error = playback_status;
        return playback_status;
    }
    shell_res.movie_buffers[0] = NULL;
    shell_res.movie_buffers[1] = NULL;
    return 0;
}

static uint32 movie_is_briefing(SCREEN_STATE *scr);
static uint32 movie_is_gallery(SCREEN_STATE *scr);
static void shell_set_movie_buffers(uint8 *movie_page0, uint8 *movie_page1);

MOVIE_ROUTE movie_route;

void movie_scr_event(SCREEN_STATE *scr)
{
    SCREEN_STATE *target;
    FUNCTION_MARKER(0x80041E68, "SHELL.BIN");

    SCREEN_STATE *phases = scr;
    phases->leave = 1;
    phases->event = 0;
    phases->input = 0;
    SsSetSerialVol(0, 0, 0);
    if (movie_route.skip_intro && (scr && shell_name_equal("m_movie_ea", scr->name) || scr && shell_name_equal("m_movie_dwi", scr->name) || scr && shell_name_equal("m_movie_moh", scr->name)))
    {
        target = shell_find_scr("m_title");
        shell_scrs.active = target;
        return;
    }
    if (movie_is_briefing(scr) & 255)
    {
        if (movie_route.return_to_title)
        {
            target = shell_find_scr("m_title");
            shell_scrs.active = target;
            movie_route.return_to_title = 0;
            return;
        }
    }
    else if (movie_is_gallery(scr) & 255)
    {
        if (movie_route.return_to_evaluation)
        {
            target = shell_find_scr("m_pmeval");
            shell_scrs.active = target;
            movie_route.return_to_evaluation = 0;
            return;
        }
    }
    else
    {
        if ((uint32)movie_route.medals == 2 || (uint32)movie_route.medals == 1)
        {
            if (!movie_route.from_gallery)
            {
                target = shell_find_scr("m_postmis");
                shell_scrs.active = target;
                return;
            }
        }
        else if ((uint32)movie_route.medals == 3)
        {
            target = shell_find_scr("m_movie_mov_medal");
            shell_scrs.active = target;
            movie_route.medals = 2;
            return;
        }
    }
    shell_scrs.active = scr->sel->target;
}

static uint32 movie_is_briefing(SCREEN_STATE *scr)
{
    sint32 idx;
    char name[16];
    FUNCTION_MARKER(0x80042710, "SHELL.BIN");

    for (idx = 0; idx < 8; ++idx)
    {
        snprintf(name, sizeof(name), "m_i_b%d", idx + 1);
        if (shell_find_grp(scr, name))
            return 1;
    }
    return 0;
}

static uint32 movie_is_gallery(SCREEN_STATE *scr)
{
    sint32 idx;
    char name[16];
    FUNCTION_MARKER(0x80042858, "SHELL.BIN");

    for (idx = 0; idx < 8; ++idx)
    {
        snprintf(name, sizeof(name), "m_i_g%d", idx + 1);
        if (shell_find_grp(scr, name))
            return 1;
    }
    return 0;
}

static void shell_copy_frame_border(const DVECTOR *pos)
{
    struct PSX_RECT rect;
    FUNCTION_MARKER(0x80042A88, "SHELL.BIN");

    rect.x = 512;
    rect.y = 0;
    rect.w = 320;
    rect.h = 39;
    MoveImage(&rect, pos->vx, pos->vy);
    DrawSync(0);

    rect.x = 512;
    rect.y = 208;
    rect.w = 320;
    rect.h = 32;
    MoveImage(&rect, pos->vx, (sint32)((sint16)(((uint16)pos->vy) + 208)));
    DrawSync(0);

    rect.x = 512;
    rect.y = 39;
    rect.w = 49;
    rect.h = 169;
    MoveImage(&rect, pos->vx, (sint32)((sint16)(((uint16)pos->vy) + 39)));
    DrawSync(0);

    rect.x = 787;
    rect.y = 39;
    rect.w = 45;
    rect.h = 169;
    MoveImage(&rect, (sint32)((sint16)(((uint16)pos->vx) + 275)), (sint32)((sint16)(((uint16)pos->vy) + 39)));
}

sint32 shell_configure_movie(SCREEN_STATE *scr, const MOVIE_SETTINGS *desc)
{
    SCREEN_STATE *movie_scr;
    FUNCTION_MARKER(0x8004BCD8, "SHELL.BIN");
    if (!scr)
        return -2;
    if (!scr->layers[0])
        return 1;
    movie_scr = scr;
    if (movie_scr && movie_scr->movie.present)
    {
        movie_scr->movie.settings = desc ? *desc : (MOVIE_SETTINGS){.width = 320, .image_width = 320, .image_height = 240, .final_frame = 0x7FFFFFFF, .volume = 127};
    }
    return 0;
}

void movie_scr_leave(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80041DF0, "SHELL.BIN");
    shell_set_disp_mode(2, 1, 0, 0, 0);
    SCREEN_STATE *phases = scr;
    phases->enter = 1;
    phases->leave = 0;
    shell_res.allocation_error = -2;
}

void movie_scr_release(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80041E44, "SHELL.BIN");
}

uint32 movie_poll_skip(void)
{
    FUNCTION_MARKER(0x80042BAC, "SHELL.BIN");
    shell_poll_input();
    if ((uint8)shell_consume_button(12))
    {
        movie_route.skip_intro = 1;
        return 2;
    }
    if ((uint8)shell_consume_button(6) || (uint8)shell_consume_button(7) || (uint8)shell_consume_button(8) || (uint8)shell_consume_button(9))
        return 2;
    return 1;
}

sint32 movie_screens_create(void)
{
    FUNCTION_MARKER(0x80041790, "SHELL.BIN");
    shell_parse_script("global\\script\\mcinema.sst");
    for (SCREEN_STATE *scr = shell_scrs.first; scr; scr = scr->next)
    {
        char prefix[8];
        memcpy(prefix, scr->name, 7);
        prefix[7] = 0;
        if (!shell_name_equal(prefix, "m_movie"))
            continue;
        shell_bind_scr(scr, NULL);
        if (!shell_enable_scr(scr, 4))
            return -1;
    }
    return 0;
}

static SHELL_TEXTURE_LIST *shell_frame_image(const char *name, const SHELL_DIRECTORY *frame_archive)
{
    const SHELL_ARCHIVE_ENTRY *frame_tex = shell_res_find(frame_archive, name);
    if (!frame_tex)
        return 0;
    return shell_load_textures(frame_tex->data, frame_tex->size, 8);
}

void movie_scr_enter(SCREEN_STATE *scr)
{
    static const char *const frame_names[] = {"mframe\\l.tim", "mframe\\r.tim", "mframe\\t.tim", "mframe\\b.tim"};
    uint32 idx;
    const SHELL_DIRECTORY *frame_archive;
    FUNCTION_MARKER(0x800419E8, "SHELL.BIN");
    SCREEN_STATE *phases = scr;
    phases->draw = 1;
    phases->event = 1;
    phases->input = 1;
    phases->enter = 0;
    phases->leave = 0;
    movie_route.skip_intro = 0;
    phases->movie.framed = shell_name_equal("m_movie_moh_medal", scr->name) || shell_name_equal("m_movie_mov_medal", scr->name) || movie_is_briefing(scr);
    if (phases->movie.framed)
    {
        frame_archive = shell_open_archive("data\\scr3\\mframe.rsc", 1);
        for (idx = 0; idx < 4; ++idx)
        {
            shell_release_textures(shell_frame_image(frame_names[idx], frame_archive));
        }
    }
    SHELL_DIRECTORY *work = &shell_res.work;
    shell_set_movie_buffers(work->file, work->capacity >= 0x40000 ? work->file + 0x40000 : NULL);
}

static void shell_set_movie_buffers(uint8 *movie_page0, uint8 *movie_page1)
{
    FUNCTION_MARKER(0x80056CB4, "SHELL.BIN");
    shell_res.movie_buffers[0] = movie_page0;
    shell_res.movie_buffers[1] = movie_page1;
}
