#include <string.h>
#include "psx.h"
#include "batch.h"
#include "game_shell_signatures.h"
#include "xport_trace.h"

void shell_draw_image(SHELL_IMAGE *image, uint32 mode)
{
    static const uint8 rotation[4] = {2, 0, 3, 1};
    FUNCTION_MARKER(0x8004CFB4, "SHELL.BIN");
    if (!image || image->hidden || !image->texture) return;
    const SHELL_TEXTURE *texture = image->texture->first;
    POLY_FT4 *poly = &image->packets[shell_display.page];
    for (uint32 vertex = 0; vertex < 4; ++vertex) {
        uint32 uv = image->rotated ? rotation[vertex] : vertex;
        poly->p[vertex].uv.u = texture->uv[uv * 2];
        poly->p[vertex].uv.v = texture->uv[uv * 2 + 1];
    }
    uint32 width = image->use_size ? image->width : (uint16)(image->rotated ? texture->height : texture->width);
    uint32 height = image->use_size ? image->height : (uint16)(image->rotated ? texture->width : texture->height);
    uint32 x = image->x, y = image->y;
    uint32 right = x + width - 1, bottom = y + height - 1;
    setXY4(poly, x, y, right, y, x, bottom, right, bottom);
    setPolyFT4(poly);
    setSemiTrans(poly, image->translucent);
    uint32 color;
    if (mode == 1) {
        shell_step_color(&image->color);
        color = image->color.current;
    } else color = mode == 0 ? image->color.start : image->color.end;
    setRGB0(poly, (uint8)color, (uint8)(color >> 8), (uint8)(color >> 16));
    poly->p[1].attr = (uint16)texture->page;
    poly->p[0].attr = (uint16)texture->clut;
    if ((sint32)image->depth < 0) image->depth = 0;
    if (image->depth >= 1536) image->depth = 1535;
    AddPrim(&shell_display.current->primary_ot[image->depth], poly);
}

void shell_draw_widget(const SHELL_WIDGET *widget)
{
    SHELL_MODEL *model;
    uint32 x, y, type;
    sint32 offset_x, offset_y;
    FUNCTION_MARKER(0x8004D508u, "SHELL.BIN");
    if (widget->hidden)
        return;
    x = widget->screen_x;
    if (x == 0x7FFFFFFFu)
        x = shell_display.center_x;
    y = widget->screen_y;
    if (y == 0x7FFFFFFFu)
        y = shell_display.center_y;
    SetGeomOffset((sint32)x, (sint32)y);
    model = widget->model;
    if (model)
    {
        if (model->type == 2) memset(model->tint, widget->lighting[0].color[0], 3);
        if (widget->scale[0] != 4096u || widget->scale[1] != 4096u || widget->scale[2] != 4096u)
        {
            model->transform.scaled = 1;
            memcpy(&model->transform.scale, widget->scale, sizeof(widget->scale));
        }
        if (model->type - 5u < 2u)
            shell_update_normal_uv(model, (widget->flags & 63) == 6 ? widget->second_texture : widget->texture);
        type = model->type;
        if (type == 1u || type == 3u || type == 4u)
            shell_apply_lighting(&model->transform);
        shell_apply_transform(&model->transform);
        shell_draw_model(model, 2u);
    }
    offset_x = (sint32)shell_display.center_x;
    offset_y = (sint32)shell_display.center_y;
    SetGeomOffset(offset_x, offset_y);
}

uint32 shell_draw_animations(SCREEN_STATE *screen)
{
    SHELL_ANIM_ITEM *item;
    SHELL_ANIMATION *animation;
    SHELL_KEYFRAME *frame;
    SHELL_MODEL *source, *model;
    uint32 type;
    sint32 offset_x, offset_y;
    FUNCTION_MARKER(0x8004BF74u, "SHELL.BIN");
    if (!screen)
        return (uint32)-2;
    item = screen->animations.first;
    if (!item)
        return 2u;
    for (; item; item = item->next)
    {
        if (item->hidden)
            continue;
        animation = item->animation;
        if (!animation)
            continue;
        shell_advance_animation(animation, screen->animation_event);
        model = item->copy;
        if (!model || !item->draw_copy)
            continue;
        source = item->model;
        model->transform = source->transform;
        model->transform.scaled = 1;
        memcpy(&model->transform.scale, item->copy_transform, sizeof(item->copy_transform));
        model->morph = source->morph;
        model->morph_vertices = source->morph_vertices;
        frame = item->animation->current;
        if (!frame->elapsed) shell_select_sequence(model, (sint32)frame->sequence);
        offset_x = (sint16)(frame->current.projection[0] >> 16);
        offset_y = (sint16)(frame->current.projection[1] >> 16);
        SetGeomOffset(offset_x, offset_y);
        model = item->copy;
        if (model->type - 5u < 2u)
            shell_update_normal_uv(model, (item->flags & 63) == 6 ? item->second_texture : item->texture);
        type = model->type;
        if (type == 1u || type == 3u || type == 4u)
            shell_apply_lighting(&model->transform);
        shell_apply_transform(&model->transform);
        shell_draw_model(model, 1u);
        offset_x = (sint32)shell_display.center_x;
        offset_y = (sint32)shell_display.center_y;
        SetGeomOffset(offset_x, offset_y);
    }
    return 0u;
}
