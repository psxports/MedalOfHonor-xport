#include "hd.h"
#include "shell_callbacks.h"
#include "shell_render.h"

#include <stdlib.h>
#include <string.h>

#include "psx_gpu.h"

#include "shell_archive.h"
#include "shell_models.h"
#include "shell_screens.h"
#include "shell_session.h"
#include "shell_video.h"

static void shell_step_color(SHELL_COLOR *color);
static sint32 shell_draw_foreground(SCREEN_STATE *scr);
static sint32 shell_draw_animations(SCREEN_STATE *scr);

SHELL_RENDERER shell_renderer;
const MENU_SETTINGS *control_options;

void shell_fade_out(void)
{
    FUNCTION_MARKER(0x8004DE14, "SHELL.BIN");
    memset(shell_disp.packets.fade, 0, sizeof(shell_disp.packets.fade));
    scr_transition.fade = (SHELL_COLOR){.end = 0xFFFFFFu, .duration = scr_transition.duration};
    scr_transition.complete = 0;
    scr_transition.dir = 2;
    scr_transition.input_enabled = 0;
}

static void shell_begin_color(SHELL_COLOR *color, uint32 start_rgb, uint32 end_rgb)
{
    uint32 start[3], end[3];
    FUNCTION_MARKER(0x8004D794, "SHELL.BIN");
    for (uint32 i = 0; i < 3; ++i)
    {
        start[i] = (start_rgb >> (8 * i) & 255u) << 16;
        end[i] = (end_rgb >> (8 * i) & 255u) << 16;
    }
    shell_vector_delta(start, end, (sint32)color->duration, color->delta);
    memcpy(color->value, start, sizeof(start));
    /* legacy repair: the original fourth private word has no producer */
    color->value[3] = 0;
}

static uint32 shell_draw_fade(void)
{
    uint32 buffer, page;
    SHELL_COLOR *color = &scr_transition.fade;
    uint32 before, after, initially_idle;
    FUNCTION_MARKER(0x8004DE8C, "SHELL.BIN");
    buffer = shell_disp.page;
    page = GetTPage(0, 2, 0, 0);
    initially_idle = !color->count && !color->reverse;
    before = color->reverse;
    shell_step_color(color);
    after = color->reverse;
    SHELL_FRAME *draw = shell_disp.current;
    SHELL_FADE_PACKETS *packets = &shell_disp.packets.fade[buffer];
    setDrawMode1(&packets->mode, draw->draw.dfe, draw->draw.dtd, page);
    AddPrim(&draw->primary_ot[1], &packets->mode);
    POLY_F4 *poly = &packets->shade;
    setPolyF4(poly);
    setSemiTrans(poly, 1);
    setRGB0(poly, (uint8)color->current, (uint8)(color->current >> 8), (uint8)(color->current >> 16));
    setXY4(poly, 0, 0, 512, 0, 0, 240, 512, 240);
    AddPrim(draw->primary_ot, poly);
    return before == after ? 0 : initially_idle ^ 1;
}

void shell_fade_in(void)
{
    FUNCTION_MARKER(0x8004DD9C, "SHELL.BIN");
    memset(shell_disp.packets.fade, 0, sizeof(shell_disp.packets.fade));
    scr_transition.fade = (SHELL_COLOR){.start = 0xFFFFFFu, .duration = scr_transition.duration};
    scr_transition.complete = 0;
    scr_transition.dir = 1;
    scr_transition.input_enabled = 0;
}

void shell_draw_scr(SCREEN_STATE *scr, uint32 mode)
{
    uint32 delay;
    FUNCTION_MARKER(0x8004E1B8, "SHELL.BIN");
    shell_draw_background(scr);
    shell_draw_groups(scr, mode);
    shell_draw_animations(scr);
    if (!scr_transition.complete)
    {
        scr_transition.input_delay = 8;
        scr_transition.input_enabled = 0;
    }
    else
    {
        delay = scr_transition.input_delay - 1;
        scr_transition.input_delay = delay;
        if ((sint32)delay < 0)
        {
            scr_transition.input_enabled = 1;
            scr_transition.input_delay = -1;
        }
    }
    if ((sint32)scr->feedback_frames < 1 && !scr_transition.complete)
        scr_transition.complete = (uint8)shell_draw_fade();
}

sint32 shell_draw_background(SCREEN_STATE *scr)
{
    SHELL_IMAGE *image;
    FUNCTION_MARKER(0x8004BDB4, "SHELL.BIN");
    if (!scr)
        return -2;
    SHELL_GROUP *grp = scr->layers[0];
    if (scr->layers[1])
        shell_draw_foreground(scr);
    if (!grp)
        return 1;
    if (scr && scr->movie.present)
    {
        return shell_play_movie(&scr->movie) < 0 ? -9 : 0;
    }
    for (image = grp->first_image; image; image = image->next)
    {
        shell_draw_image(image, 1);
    }
    for (SHELL_WIDGET *widget = grp->first_widget; widget; widget = widget->next)
    {
        shell_draw_widget(widget);
    }
    return 0;
}

static void shell_step_color(SHELL_COLOR *color)
{
    FUNCTION_MARKER(0x8004D694, "SHELL.BIN");
    if ((sint32)color->duration <= 0)
    {
        color->current = color->start;
        return;
    }
    if (!color->count)
    {
        shell_begin_color(color, color->reverse ? color->end : color->start, color->reverse ? color->start : color->end);
        color->reverse = !color->reverse;
    }
    uint32 rgb = color->current & 0xFF000000;
    for (uint32 i = 0; i < 3; ++i)
    {
        rgb |= (color->value[i] >> 16 & 255) << (8 * i);
        color->value[i] += color->delta[i];
    }
    color->current = rgb;
    if (++color->count == color->duration)
        color->count = 0;
}

sint32 shell_release_layer_assets(SCREEN_STATE *scr)
{
    SHELL_GROUP *grp;
    SHELL_IMAGE *image;
    SHELL_TEXTURE_LIST *tex;
    uint32 layer;
    SHELL_MODEL *model;
    SHELL_WIDGET *widget;
    FUNCTION_MARKER(0x8004BAF0, "SHELL.BIN");
    if (!scr)
        return -2;
    for (layer = 0; layer < 2; ++layer)
    {
        grp = scr->layers[layer];
        image = grp ? grp->first_image : 0;
        while (image)
        {
            tex = image->tex;
            if (tex)
            {
                if (shell_release_textures(tex) < 0)
                    return -4;
                image->tex = 0;
            }
            image = image->next;
        }
    }
    for (layer = 0; layer < 2; ++layer)
    {
        grp = scr->layers[layer];
        widget = grp ? grp->first_widget : NULL;
        while (widget)
        {
            model = widget->model;
            if (model)
            {
                shell_release_model(model);
                widget->model = 0;
            }
            tex = widget->tex;
            if (tex)
            {
                shell_release_textures(tex);
                widget->tex = 0;
            }
            tex = widget->tex1;
            if (tex)
            {
                shell_release_textures(tex);
                widget->tex1 = 0;
            }
            widget = widget->next;
        }
    }
    return 0;
}

static sint32 shell_draw_foreground(SCREEN_STATE *scr)
{
    SHELL_GROUP *foreground;
    SHELL_IMAGE *image;
    FUNCTION_MARKER(0x8004BEEC, "SHELL.BIN");
    if (!scr)
        return -2;
    foreground = scr->layers[1];
    if (!foreground)
        return 1;
    for (image = foreground->first_image; image; image = image->next)
    {
        shell_draw_image(image, 1);
    }
    for (SHELL_WIDGET *widget = foreground->first_widget; widget; widget = widget->next)
    {
        shell_draw_widget(widget);
    }
    return 0;
}

sint32 shell_load_backgrounds(SCREEN_STATE *scr, const SHELL_DIRECTORY *primary, const SHELL_DIRECTORY *secondary)
{
    SHELL_GROUP *grp;
    SHELL_IMAGE *image;
    uint32 offset;
    sint32 load_status;
    FUNCTION_MARKER(0x8004B974, "SHELL.BIN");
    if (!scr || !primary && !secondary)
        return -2;
    /* Preserve image lists before widget lists across both fixed groups */
    for (offset = 0; offset < 2; ++offset)
    {
        grp = scr->layers[offset];
        if (!grp)
            continue;
        for (image = grp->first_image; image; image = image->next)
        {
            load_status = shell_load_image(image, primary, secondary, 1);
            if (load_status < 0)
                return load_status;
        }
    }
    for (offset = 0; offset < 2; ++offset)
    {
        grp = scr->layers[offset];
        if (!grp)
            continue;
        for (SHELL_WIDGET *widget = grp->first_widget; widget; widget = widget->next)
        {
            load_status = shell_load_widget(widget, primary, secondary, 1);
            if (load_status < 0)
                return load_status;
        }
    }
    return 0;
}

void shell_draw_image(SHELL_IMAGE *image, uint32 mode)
{
    static const uint8 rot[4] = {2, 0, 3, 1};
    FUNCTION_MARKER(0x8004CFB4, "SHELL.BIN");
    if (!image || image->hidden || !image->tex)
        return;
    const SHELL_TEXTURE *tex = image->tex->first;
    POLY_FT4 *poly = &image->packets[shell_disp.page];
    for (uint32 vertex = 0; vertex < 4; ++vertex)
    {
        uint32 uv = image->rotated ? rot[vertex] : vertex;
        poly->p[vertex].uv.u = tex->uv[uv * 2];
        poly->p[vertex].uv.v = tex->uv[uv * 2 + 1];
    }
    uint32 width = image->use_size ? image->width : (uint16)(image->rotated ? tex->height : tex->width);
    uint32 height = image->use_size ? image->height : (uint16)(image->rotated ? tex->width : tex->height);
    uint32 x = image->x, y = image->y;
    uint32 right = x + width - 1, bottom = y + height - 1;
    setXY4(poly, x, y, right, y, x, bottom, right, bottom);
    setPolyFT4(poly);
    setSemiTrans(poly, image->translucent);
    uint32 color;
    if (mode == 1)
    {
        shell_step_color(&image->color);
        color = image->color.current;
    }
    else
        color = mode == 0 ? image->color.start : image->color.end;
    setRGB0(poly, (uint8)color, (uint8)(color >> 8), (uint8)(color >> 16));
    poly->p[1].attr = tex->page;
    poly->p[0].attr = tex->clut;
    if ((sint32)image->depth < 0)
        image->depth = 0;
    if (image->depth >= 1536)
        image->depth = 1535;
    hd_motion(poly, image, shell_scrs.active);
    AddPrim(&shell_disp.current->primary_ot[image->depth], poly);
}

void shell_draw_widget(const SHELL_WIDGET *widget)
{
    SHELL_MODEL *model;
    uint32 x, y;
    FUNCTION_MARKER(0x8004D508, "SHELL.BIN");
    if (widget->hidden)
        return;
    x = widget->scr_x;
    if (x == 0x7FFFFFFF)
        x = shell_disp.center_x;
    y = widget->scr_y;
    if (y == 0x7FFFFFFF)
        y = shell_disp.center_y;
    SetGeomOffset((sint32)x, (sint32)y);
    model = widget->model;
    if (model)
    {
        if (model->type == 2)
            memset(model->tint, widget->lighting[0].color[0], 3);
        if (widget->scale.vx != ONE || widget->scale.vy != ONE || widget->scale.vz != ONE)
        {
            model->transform.scaled = 1;
            model->transform.scale = widget->scale;
        }
        if (model->type - 5 < 2)
            shell_update_n_uv(model, (widget->flags & 63) == 6 ? widget->tex1 : widget->tex);
        if (model->type == 1 || model->type == 3 || model->type == 4)
            shell_apply_lighting(&model->transform);
        shell_apply_transform(&model->transform);
        shell_draw_model(model, 2);
    }
    SetGeomOffset(((sint32)shell_disp.center_x), ((sint32)shell_disp.center_y));
}

static sint32 shell_draw_animations(SCREEN_STATE *scr)
{
    SHELL_ANIM_ITEM *item;
    SHELL_ANIMATION *anim;
    SHELL_KEYFRAME *frame;
    SHELL_MODEL *src, *model;
    FUNCTION_MARKER(0x8004BF74, "SHELL.BIN");
    if (!scr)
        return -2;
    item = scr->anims.first;
    if (!item)
        return 2;
    for (; item; item = item->next)
    {
        if (item->hidden)
            continue;
        anim = item->anim;
        if (!anim)
            continue;
        shell_advance_anim(anim, scr->anim_event);
        model = item->copy;
        if (!model || !item->draw_copy)
            continue;
        src = item->model;
        model->transform = src->transform;
        model->transform.scaled = 1;
        memcpy(&model->transform.scale, item->copy_transform, sizeof(item->copy_transform));
        model->morph = src->morph;
        model->morph_vertices = src->morph_vertices;
        frame = item->anim->current;
        if (!frame->elapsed)
            shell_select_sequence(model, (sint32)frame->sequence);
        SetGeomOffset((sint32)((sint16)(frame->current.proj[0] >> 16)), (sint32)((sint16)(frame->current.proj[1] >> 16)));
        model = item->copy;
        if (model->type - 5 < 2)
            shell_update_n_uv(model, (item->flags & 63) == 6 ? item->tex1 : item->tex);
        if (model->type == 1 || model->type == 3 || model->type == 4)
            shell_apply_lighting(&model->transform);
        shell_apply_transform(&model->transform);
        shell_draw_model(model, 1);
        SetGeomOffset(((sint32)shell_disp.center_x), ((sint32)shell_disp.center_y));
    }
    return 0;
}

static void shell_draw_grp_selection(SHELL_GROUP *grp, uint32 mode)
{
    SHELL_IMAGE *image;
    FUNCTION_MARKER(0x8004C710, "SHELL.BIN");
    if (!grp)
        return;
    image = grp->single_image;
    if (image)
        shell_draw_image(image, mode);
    image = grp->image;
    if (image)
        shell_draw_image(image, mode);
    if (grp->single_widget)
        shell_draw_widget(grp->single_widget);
    if (grp->widget)
        shell_draw_widget(grp->widget);
}

static void shell_draw_selection_when_focused(SHELL_GROUP *grp, uint32 mode)
{
    SHELL_IMAGE *image;
    uint32 primary;
    FUNCTION_MARKER(0x8004C7A0, "SHELL.BIN");
    if (!grp)
        return;
    primary = grp->owner->sel == grp;
    image = grp->single_image;
    if (image)
        shell_draw_image(image, mode);
    if (primary)
    {
        image = grp->image;
        if (image)
            shell_draw_image(image, mode);
    }
    if (grp->single_widget)
        shell_draw_widget(grp->single_widget);
    if (primary)
    {
        if (grp->widget)
            shell_draw_widget(grp->widget);
    }
}

static void shell_draw_focus_alternatives(SHELL_GROUP *grp, uint32 mode)
{
    SHELL_IMAGE *image;
    uint32 primary;
    FUNCTION_MARKER(0x8004C860, "SHELL.BIN");
    if (!grp)
        return;
    primary = grp->owner->sel == grp;
    if (!primary)
    {
        image = grp->single_image;
        if (image)
            shell_draw_image(image, mode);
    }
    if (primary)
    {
        image = grp->image;
        if (image)
            shell_draw_image(image, mode);
    }
    if (grp->owner->sel != grp)
    {
        if (grp->single_widget)
            shell_draw_widget(grp->single_widget);
    }
    if (primary)
    {
        if (grp->widget)
            shell_draw_widget(grp->widget);
    }
}

static void shell_draw_all_with_highlight(SHELL_GROUP *grp)
{
    SHELL_IMAGE *image;
    uint32 primary;
    FUNCTION_MARKER(0x8004C948, "SHELL.BIN");
    if (!grp)
        return;
    primary = grp->owner->sel == grp;
    image = grp->single_image;
    if (image)
        shell_draw_image(image, primary);
    if (grp->single_widget)
        shell_draw_widget(grp->single_widget);
    for (image = grp->first_image; image; image = image->next)
    {
        shell_draw_image(image, (uint32)(image == grp->image));
    }
    for (SHELL_WIDGET *widget = grp->first_widget; widget; widget = widget->next)
    {
        shell_draw_widget(widget);
    }
}

static void shell_draw_list_with_focus(SHELL_GROUP *grp)
{
    SHELL_IMAGE *image;
    uint32 mode;
    FUNCTION_MARKER(0x8004CA40, "SHELL.BIN");
    if (!grp)
        return;
    image = grp->first_image;
    while (image)
    {
        mode = 0;
        if (image == grp->image)
            mode = grp->owner->sel == grp;
        shell_draw_image(image, mode);
        image = image->next;
    }
    for (SHELL_WIDGET *widget = grp->first_widget; widget; widget = widget->next)
    {
        shell_draw_widget(widget);
    }
}

static void shell_draw_focused_selection(SHELL_GROUP *grp)
{
    SHELL_IMAGE *image;
    FUNCTION_MARKER(0x8004CAF4, "SHELL.BIN");
    if (!grp || grp != grp->owner->sel)
        return;
    image = grp->single_image;
    if (image)
        shell_draw_image(image, 1);
    for (image = grp->first_image; image; image = image->next)
    {
        if (image == grp->image)
            shell_draw_image(image, 1);
    }
    for (SHELL_WIDGET *widget = grp->first_widget; widget; widget = widget->next)
    {
        if (widget == grp->widget)
            shell_draw_widget(widget);
    }
}

static void shell_draw_selection_end_color(SHELL_GROUP *grp)
{
    SHELL_IMAGE *image;
    FUNCTION_MARKER(0x8004CBC0, "SHELL.BIN");
    if (!grp)
        return;
    image = grp->single_image;
    if (image)
    {
        shell_draw_image(image, (uint32)(grp->owner->sel == grp ? 2 : 0));
    }
    for (image = grp->first_image; image; image = image->next)
    {
        if (image == grp->image)
        {
            shell_draw_image(image, (uint32)(grp->owner->sel == grp ? 2 : 0));
        }
    }
    for (SHELL_WIDGET *widget = grp->first_widget; widget; widget = widget->next)
    {
        if (widget == grp->widget)
            shell_draw_widget(widget);
    }
}

static void shell_draw_all_grp_items(SHELL_GROUP *grp)
{
    SHELL_IMAGE *image;
    FUNCTION_MARKER(0x8004CCAC, "SHELL.BIN");
    if (!grp)
        return;
    image = grp->single_image;
    if (image)
        shell_draw_image(image, 1);
    if (grp->single_widget)
        shell_draw_widget(grp->single_widget);
    for (image = grp->first_image; image; image = image->next)
    {
        shell_draw_image(image, 1);
    }
    for (SHELL_WIDGET *widget = grp->first_widget; widget; widget = widget->next)
    {
        shell_draw_widget(widget);
    }
}

static void shell_draw_sel_list_image(SHELL_GROUP *grp)
{
    SHELL_IMAGE *image;
    FUNCTION_MARKER(0x8004CD58, "SHELL.BIN");
    if (!grp)
        return;
    if (grp == grp->owner->sel)
    {
        image = grp->single_image;
        if (image)
            shell_draw_image(image, 1);
    }
    for (image = grp->first_image; image; image = image->next)
    {
        if (image == grp->image)
            shell_draw_image(image, 1);
    }
}

static void shell_draw_focused_images(SHELL_GROUP *grp)
{
    SHELL_IMAGE *image;
    FUNCTION_MARKER(0x8004CDEC, "SHELL.BIN");
    if (!grp || grp != grp->owner->sel)
        return;
    image = grp->single_image;
    if (image)
        shell_draw_image(image, 1);
    for (image = grp->first_image; image; image = image->next)
    {
        shell_draw_image(image, 1);
    }
}

static void shell_draw_cur_image(SHELL_GROUP *grp)
{
    SHELL_IMAGE *image;
    FUNCTION_MARKER(0x8004CE68, "SHELL.BIN");
    if (!grp)
        return;
    if (grp == grp->owner->sel)
    {
        image = grp->single_image;
        if (image)
            shell_draw_image(image, 1);
    }
    shell_draw_image(grp->image, 1);
}

static void shell_draw_list_when_focused(SHELL_GROUP *grp)
{
    SHELL_IMAGE *image;
    FUNCTION_MARKER(0x8004CEC8, "SHELL.BIN");
    if (!grp)
        return;
    image = grp->single_image;
    if (image)
        shell_draw_image(image, 1);
    if (grp == grp->owner->sel)
    {
        for (image = grp->first_image; image; image = image->next)
        {
            shell_draw_image(image, 1);
        }
    }
}

static void shell_draw_highlight_on_focus(SHELL_GROUP *grp)
{
    SHELL_IMAGE *image;
    FUNCTION_MARKER(0x8004CF44, "SHELL.BIN");
    if (!grp)
        return;
    image = grp->single_image;
    if (image)
        shell_draw_image(image, 1);
    image = grp->image;
    if (image)
    {
        shell_draw_image(image, (uint32)(grp == grp->owner->sel));
    }
}

sint32 shell_draw_groups(SCREEN_STATE *scr, uint32 override)
{
    SHELL_GROUP *grp;
    uint32 mode, active;
    FUNCTION_MARKER(0x8004C51C, "SHELL.BIN");
    if (!scr || override >= 16)
        return -2;
    if (override == 4)
    {
        grp = scr->sel;
        if (!grp->hidden)
            shell_draw_grp_selection(grp, 1);
        return 0;
    }
    for (grp = scr->first_grp; grp; grp = grp->next)
    {
        active = grp == scr->sel || grp->highlight;
        mode = override ? override : grp->draw_mode;
        if (grp->hidden)
            continue;
        if (mode < 1 || mode > 15)
            return -10;
        if (mode == 7)
            active = 1;
        switch (mode)
        {
            case 1:
            case 4:
            case 7:
                shell_draw_grp_selection(grp, active);
                break;
            case 2:
                shell_draw_selection_when_focused(grp, active);
                break;
            case 3:
                shell_draw_focus_alternatives(grp, active);
                break;
            case 5:
                shell_draw_all_with_highlight(grp);
                break;
            case 6:
                shell_draw_list_with_focus(grp);
                break;
            case 8:
                shell_draw_focused_selection(grp);
                break;
            case 9:
                shell_draw_selection_end_color(grp);
                break;
            case 10:
                shell_draw_all_grp_items(grp);
                break;
            case 11:
                shell_draw_sel_list_image(grp);
                break;
            case 12:
                shell_draw_focused_images(grp);
                break;
            case 13:
                shell_draw_cur_image(grp);
                break;
            case 14:
                shell_draw_list_when_focused(grp);
                break;
            case 15:
                shell_draw_highlight_on_focus(grp);
                break;
        }
    }
    return 0;
}

void shell_release_disp(uint32 clear)
{
    PSX_RECT rect = {0, 0, 1024, 512};
    FUNCTION_MARKER(0x8005FB50, "SHELL.BIN");
    if ((uint8)clear != 0)
    {
        ClearImage(&rect, 0, 0, 0);
    }
    else
    {
        DrawSync(0);
        psx_native_poll_events();
        PutDispEnv(&shell_disp.frames[1].disp);
    }
    shell_free_retired_packets();
    free(shell_disp.queue);
    if (!shell_disp.frames[1].secondary_ot || !shell_disp.frames[0].secondary_ot || !shell_disp.frames[1].primary_ot || !shell_disp.frames[0].primary_ot)
        shell_res.allocation_error = -2;
    gpu_packet_free(shell_disp.frames[1].secondary_ot);
    gpu_packet_free(shell_disp.frames[0].secondary_ot);
    gpu_packet_free(shell_disp.frames[1].primary_ot);
    gpu_packet_free(shell_disp.frames[0].primary_ot);
    memset(&shell_disp, 0, sizeof(shell_disp));
}

sint32 shell_init_disp(uint32 packet_count, uint32 secondary)
{
    FUNCTION_MARKER(0x8005F7A0, "SHELL.BIN");
    ResetGraph(3);
    SetGraphDebug(0);
    memset(&shell_disp, 0, sizeof(shell_disp));
    SHELL_SCREEN_PACKETS *packets = &shell_disp.packets;
    if (!gpu_register_packet_range(packets, sizeof(*packets)))
        abort();
    for (uint32 i = 0; i < 2; ++i)
    {
        shell_disp.frames[i].primary_ot = gpu_packet_alloc(1536 * sizeof(uint32));
        if (!shell_disp.frames[i].primary_ot)
            return -5;
    }
    if ((uint8)secondary)
    {
        for (uint32 i = 0; i < 2; ++i)
        {
            shell_disp.frames[i].secondary_ot = gpu_packet_alloc(1536 * sizeof(uint32));
            if (!shell_disp.frames[i].secondary_ot)
                return -5;
        }
    }
    if ((sint32)packet_count > 0)
    {
        shell_disp.queue = calloc(packet_count, sizeof(*shell_disp.queue));
        if (!shell_disp.queue)
            return -4;
        shell_disp.capacity = packet_count;
        shell_disp.queued = 0;
        shell_disp.queue_enabled = 1;
    }
    SetDispMask(1);
    return 0;
}

sint32 shell_set_disp_mode(uint32 mode, uint32 background, uint32 r, uint32 g, uint32 b)
{
    uint32 width = 512, height = 240, width_bits, proj_bits, proj, *secondary_ot;
    FUNCTION_MARKER(0x8005F89C, "SHELL.BIN");
    if (mode >= 4)
        return -2;
    if (mode == 0)
        width = 256;
    else if (mode == 1)
        width = 320;
    else if (mode == 2)
    {
        shell_disp.widescreen = 1;
        shell_disp.multiplier = 5;
        shell_disp.divisor = 8;
    }
    else
    {
        height = 256;
        shell_disp.widescreen = 1;
        shell_disp.multiplier = 2;
        shell_disp.divisor = 3;
    }
    shell_disp.mode = mode;
    SetDefDrawEnv(&shell_disp.frames[0].draw, 0, 0, width, height);
    SetDefDrawEnv(&shell_disp.frames[1].draw, 0, height, width, height);
    SetDefDispEnv(&shell_disp.frames[0].disp, 0, height, width, height);
    SetDefDispEnv(&shell_disp.frames[1].disp, 0, 0, width, height);
    shell_disp.right = width - 1;
    shell_disp.bottom = height - 1;
    shell_disp.width = width;
    shell_disp.height = height;
    shell_disp.left = 0;
    shell_disp.top = 0;
    shell_disp.center_x = (width - 1) >> 1;
    shell_disp.center_y = (height - 1) >> 1;
    if ((uint8)background != 0)
    {
        shell_disp.frames[0].draw.isbg = 1;
        shell_disp.frames[1].draw.isbg = 1;
        shell_disp.frames[1].draw.r0 = r;
        shell_disp.frames[1].draw.g0 = g;
        shell_disp.frames[1].draw.b0 = b;
        shell_disp.frames[0].draw.r0 = r;
        shell_disp.frames[0].draw.g0 = g;
        shell_disp.frames[0].draw.b0 = b;
    }
    else
    {
        shell_disp.frames[0].draw.isbg = 0;
        shell_disp.frames[1].draw.isbg = 0;
        shell_disp.color[0] = 0xFF;
        shell_disp.color[1] = 0xFF;
        shell_disp.color[2] = 0xFF;
    }
    shell_disp.background = background;
    shell_disp.current = &shell_disp.frames[0];
    shell_disp.page = 1;
    width_bits = psx_float_bits(__floatsisf((sint32)width));
    proj_bits = __mulsf3PSX(width_bits, 0x3FDDB3D7);
    proj_bits = __mulsf3PSX(proj_bits, 0x3F000000);
    proj = __fixsfsi(psx_float_value(proj_bits));
    shell_disp.proj = proj;
    InitGeom();
    SetGeomOffset(width >> 1, height >> 1);
    SetGeomScreen((sint32)proj);
    ClearOTagR(shell_disp.frames[0].primary_ot, 0x600);
    secondary_ot = shell_disp.frames[0].secondary_ot;
    if (secondary_ot != 0)
        ClearOTagR(secondary_ot, 0x600);
    return 0;
}
