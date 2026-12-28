#include "shell_models.h"

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "psx_gpu.h"

#include "arithmetic.h"
#include "shell_archive.h"
#include "shell_postmission.h"
#include "shell_render.h"
#include "shell_screens.h"

static sint32 shell_step_lighting(SHELL_MODEL *model);
static void shell_expand_lighting(const SHELL_LIGHTING *src, SHELL_LIGHT_VALUES *dst);
static void shell_pack_lighting(const SHELL_LIGHT_VALUES *src, SHELL_LIGHTING *dst);
static void shell_lighting_delta(SHELL_LIGHT_ANIMATION *parameters, const SHELL_LIGHTING *src, const SHELL_LIGHTING *dst);
static sint32 shell_clear_sequences(SHELL_MODEL *model);

/* the original wrapper sign-extends flags and returns the created object */
SHELL_MODEL *shell_create_animated_model(const uint8 *model_bytes, uint32 bytes, sint16 flags)
{
    FUNCTION_MARKER(0x80051EC0, "SHELL.BIN");
    return shell_create_model(model_bytes, bytes, NULL, flags, NULL, 0);
}

/* the original body contains only jr ra and nop */
static void shell_draw_normals_noop(void)
{
    FUNCTION_MARKER(0x80055A00, "SHELL.BIN");
}

static void shell_draw_bounds(SHELL_MODEL *model, uint32 *ordering)
{
    uint32 buffer = shell_disp.page;
    static const uint8 endpoints[24] = {0, 1, 1, 2, 2, 3, 3, 0, 4, 5, 5, 6, 6, 7, 7, 4, 0, 4, 1, 5, 2, 6, 3, 7};
    uint32 i;
    FUNCTION_MARKER(0x80055A08, "SHELL.BIN");
    if (!model || !ordering)
        return;
    for (i = 0; i < 12; ++i)
    {
        LINE_F2 *line = &model->packets->bounds[buffer][i];
        sint32 xy1, xy2;
        SVECTOR *line_start = &model->bounds[endpoints[i * 2]];
        SVECTOR *line_end = &model->bounds[endpoints[i * 2 + 1]];
        sint32 projection1, projection2, flags1, flags2;
        uint32 depth1 = RotTransPers(line_start, &xy1, &projection1, &flags1);
        uint32 depth2 = RotTransPers(line_end, &xy2, &projection2, &flags2);
        line->p[0].xy = xy1;
        line->p[1].xy = xy2;
        if (depth1 < 1249 && flags1 >= 0 && depth2 < 1249 && flags2 >= 0)
        {
            setLineF2(line);
            setRGB0(line, shell_renderer.bounds_color[0], shell_renderer.bounds_color[1], shell_renderer.bounds_color[2]);
            AddPrim(&ordering[((depth1 + depth2) >> 1) + 256], line);
        }
    }
    {
        shell_renderer.bounds_color[0] += 1u;
        shell_renderer.bounds_color[1] += 2u;
        shell_renderer.bounds_color[2] += 3u;
    }
}

sint32 shell_prepare_blended_faces(SHELL_MODEL *model, const SHELL_TEXTURE_LIST *list)
{
    const SHELL_TEXTURE *tex;
    uint32 face, buffer;
    uint16 clut, page;
    FUNCTION_MARKER(0x80055BFC, "SHELL.BIN");
    if (!model || (model->type & 0x3F) != 6)
        return -2;
    tex = list->first;
    clut = tex->clut;
    page = GetTPage(((sint32)tex->mode), 1, tex->x, tex->y);
    for (face = 0; face < model->face_count; ++face)
    {
        SHELL_FACE_PACKETS *packets = &model->packets->faces[face];
        for (buffer = 0; buffer < 2; ++buffer)
        {
            POLY_FT3 *poly = &packets->textured.blend[buffer];
            *poly = packets->textured.base[buffer];
            poly->p[0].attr = clut;
            poly->p[1].attr = page;
            setSemiTrans(poly, 1);
        }
    }
    return 0;
}

static uint32 model_n_uv(uint32 aligned, uint32 shift, uint32 mask)
{
    uint32 biased = aligned + 0x1000;
    return (biased << shift & mask - (biased << 4) & mask) >> 17;
}

sint32 shell_update_n_uv(SHELL_MODEL *model, const SHELL_TEXTURE_LIST *list)
{
    MATRIX matrix;
    const SHELL_TEXTURE *tex;
    uint32 shift, mask, i;
    FUNCTION_MARKER(0x80055CF8, "SHELL.BIN");
    /* only native matrix padding is cleared; control4 consumes its low half */
    memset(&matrix, 0, sizeof(matrix));
    RotMatrix(&model->transform.angles, &matrix);
    SetRotMatrix(&matrix);
    if (!list)
        return -9;
    tex = list->first;
    if (tex->width == 32)
    {
        shift = 9;
        mask = 0xFFFFFFF0;
    }
    else if (tex->width == 64)
    {
        shift = 10;
        mask = 0xFFFFFFF0;
    }
    else if (tex->width == 128)
    {
        shift = 11;
        mask = 0xFFFFFF00;
    }
    else
    {
        shift = 12;
        mask = 0xFFFFFFF0;
    }
    for (i = 0; (sint32)i < model->vertex_count; ++i)
    {
        uint16 components[3];
        uint32 mac_x, mac_y, mac_z, u;
        memcpy(components, &model->vertex_normals[i], sizeof(components));
        components[0] = (uint16)(components[0] << 2);
        components[1] = (uint16)(components[1] << 2);
        components[2] = (uint16)(components[2] << 2);
        xport_gte_write_data(0, components[0] | (uint32)components[1] << 16);
        xport_gte_write_data(1, components[2]);
        xport_gte_execute(0x480012);
        mac_x = xport_gte_read_data(25);
        mac_y = xport_gte_read_data(26);
        mac_z = xport_gte_read_data(27);
        mac_x = (sint32)mac_x >> 2 & 0xFFFFFFF0;
        mac_y = (sint32)mac_y >> 2 & 0xFFFFFFF0;
        mac_z = (sint32)mac_z >> 2 & 0xFFFFFFF0;
        u = model_n_uv(mac_x, shift, mask);
        model->n_uv[i][0] = (uint8)u;
        model->n_uv[i][1] = (uint8)model_n_uv(mac_y, shift, mask);
    }
    return 0;
}

void shell_free_retired_packets(void)
{
    while (shell_disp.retired_models)
    {
        SHELL_MODEL *model = shell_disp.retired_models;
        shell_disp.retired_models = model->next_release;
        gpu_packet_free(model->packets);
        free(model);
    }
    while (shell_disp.retired_stats)
    {
        SHELL_STATISTICS *stats = shell_disp.retired_stats;
        shell_disp.retired_stats = stats->next_release;
        gpu_packet_free(stats->digits);
        free(stats);
    }
}

static SHELL_SEQUENCE *shell_append_sequence(SHELL_MODEL *model)
{
    FUNCTION_MARKER(0x80053150, "SHELL.BIN");
    SHELL_SEQUENCE *sequence = calloc(1, sizeof(*sequence));
    if (!sequence)
    {
        shell_renderer.error = -3;
        return NULL;
    }
    sequence->prev = model->last;
    if (model->last)
        model->last->next = sequence;
    else
        model->first = model->current = sequence;
    model->last = sequence;
    ++model->sequence_count;
    sequence->owner = model;
    return sequence;
}

static SHELL_MODEL_FRAME *shell_append_model_frame(SHELL_SEQUENCE *sequence)
{
    FUNCTION_MARKER(0x80052FE8, "SHELL.BIN");
    SHELL_MODEL_FRAME *frame = calloc(1, sizeof(*frame));
    if (!frame)
    {
        shell_renderer.error = -3;
        return NULL;
    }
    frame->prev = sequence->last;
    if (sequence->last)
        sequence->last->next = frame;
    else
        sequence->first = sequence->current = frame;
    sequence->last = frame;
    ++sequence->count;
    frame->owner = sequence;
    return frame;
}

static sint32 shell_model_build_packets(SHELL_MODEL *model, uint32 flags, const uint8 *color)
{
    uint32 type = model->type;
    if (type > 6)
        return 0;
    uint64 bytes = sizeof(SHELL_MODEL_PACKETS) + (uint64)model->face_count * sizeof(SHELL_FACE_PACKETS);
    if (bytes > 0xFFFFFFFF || !(model->packets = gpu_packet_alloc((uint32)bytes)))
    {
        shell_renderer.error = -3;
        return -3;
    }
    memset(model->packets, 0, (size_t)bytes);
    for (uint32 i = 0; i < model->face_count; ++i)
    {
        const SHELL_FACE *face = &model->faces[i];
        SHELL_FACE_PACKETS *packets = &model->packets->faces[i];
        for (uint32 buffer = 0; buffer < 2; ++buffer)
        {
            if (type == 0)
            {
                POLY_F3 *poly = &packets->flat[buffer];
                setPolyF3(poly);
                setSemiTrans(poly, flags & 0x40);
                memcpy(&poly->rgbc, color ? color : face->color[0], 3);
            }
            else if (type == 1)
            {
                POLY_G3 *poly = &packets->shaded[buffer];
                setPolyG3(poly);
                setSemiTrans(poly, flags & 0x40);
                for (uint32 j = 0; j < 3; ++j)
                {
                    memcpy(&poly->p[j].rgbc, color ? color : face->color[j], 3);
                }
            }
            else if (type == 3 || type == 4)
            {
                POLY_GT3 *poly = &packets->lit.base[buffer];
                setPolyGT3(poly);
                setSemiTrans(poly, flags & 0x40);
                for (uint32 j = 0; j < 3; ++j)
                {
                    if (type == 3)
                        memcpy(&poly->p[j].uv, face->uv[j], 2);
                    memcpy(&poly->p[j].rgbc, color ? color : face->color[j], 3);
                }
                poly->p[1].attr = face->page;
                poly->p[0].attr = face->clut;
            }
            else
            {
                POLY_FT3 *poly = &packets->textured.base[buffer];
                setPolyFT3(poly);
                setSemiTrans(poly, flags & 0x40);
                for (uint32 j = 0; j < 3; ++j)
                {
                    memcpy(&poly->p[j].uv, face->uv[j], 2);
                }
                poly->p[1].attr = face->page;
                poly->p[0].attr = face->clut;
                if (color)
                    memcpy(&poly->rgbc, color, 3);
                else
                    setRGB0(poly, 128, 128, 128);
            }
        }
    }
    return 0;
}

SHELL_MODEL *shell_create_model(const uint8 *model_bytes, uint32 bytes, const SHELL_TRANSFORM *parameters, uint32 flags, const uint8 *color, uint32 depth_bias)
{
    FUNCTION_MARKER(0x80051EF4, "SHELL.BIN");
    _Static_assert(sizeof(SHELL_FACE) == 36 && sizeof(SVECTOR) == 8 && sizeof(VECTOR) == 16, "GFX layout");
    _Static_assert(offsetof(SHELL_FACE, vertex) == 2 && offsetof(SHELL_FACE, n) == 8 && offsetof(SHELL_FACE, uv) == 14 && offsetof(SHELL_FACE, color) == 20 && offsetof(SHELL_FACE, page) == 32 && offsetof(SHELL_FACE, clut) == 34, "GFX face");
    uint32 counts[5];
    if (bytes < 40 || ((uintptr)model_bytes & 3))
        abort();
    memcpy(counts, model_bytes, sizeof(counts));
    uint32 vertices = counts[0], normals = counts[1], faces = counts[2], sequences = counts[4];
    uint64 base = 40 + 4ull * sequences + 8ull * vertices + 8ull * normals + 36ull * faces;
    if (!vertices || !sequences || base > bytes)
        abort();
    const uint32 *lengths = (const uint32 *)(model_bytes + 40);
    uint64 end = base;
    for (uint32 i = 0; i < sequences; ++i)
    {
        if (!lengths[i] || lengths[i] > (bytes - end) / (8ull * vertices))
            abort();
        end += 8ull * vertices * lengths[i];
    }
    if (end != bytes)
        abort();
    SHELL_MODEL *model = calloc(1, sizeof(*model));
    if (!model)
    {
        shell_renderer.error = -3;
        return NULL;
    }
    model->type = flags & 63;
    model->draw_mode = 5;
    model->depth_bias = depth_bias;
    model->vertex_count = vertices;
    model->n_count = normals;
    model->face_count = faces;
    model->vertices = (const SVECTOR *)(model_bytes + 40 + sequences * 4);
    model->normals = model->vertices + vertices;
    model->faces = (const SHELL_FACE *)(model->normals + normals);
    for (uint32 i = 0; i < faces; ++i)
    {
        for (uint32 j = 0; j < 3; ++j)
        {
            if ((uint32)model->faces[i].vertex[j] >= vertices || (uint32)model->faces[i].n[j] >= normals)
                abort();
        }
    }
    if (color)
        memcpy(model->tint, color, 4);
    else
        memset(model->tint, 128, 3);
    model->lit = model->type == 1 || model->type == 3;
    if (parameters)
        model->transform = *parameters;
    else
    {
        SHELL_LIGHTING *lighting = &model->transform.lighting;
        lighting->light.m[0][2] = -ONE;
        for (uint32 i = 0; i < 3; ++i)
        {
            lighting->color.m[i][0] = ONE;
            lighting->ambient[i] = 128;
        }
    }
    if (shell_model_build_packets(model, flags, color) < 0)
        goto free_model;
    const SVECTOR *cursor = (const SVECTOR *)(model_bytes + base);
    for (uint32 i = 0; i < sequences; ++i)
    {
        SHELL_SEQUENCE *sequence = shell_append_sequence(model);
        if (!sequence)
        {
            shell_renderer.error = -7;
            goto release_buffers;
        }
        sequence->idx = i;
        for (uint32 j = 0; j < lengths[i]; ++j)
        {
            SHELL_MODEL_FRAME *frame = shell_append_model_frame(sequence);
            if (!frame)
            {
                shell_renderer.error = -6;
                goto release_buffers;
            }
            frame->idx = j;
            frame->vertices = cursor;
            cursor += vertices;
        }
    }
    SVECTOR minimum = model->first->first->vertices[0], maximum = minimum;
    for (SHELL_MODEL_FRAME *frame = model->first->first; frame; frame = frame->next)
    {
        for (uint32 i = 0; i < vertices; ++i)
        {
            const SVECTOR *v = &frame->vertices[i];
            if (v->vx < minimum.vx)
                minimum.vx = v->vx;
            if (v->vy < minimum.vy)
                minimum.vy = v->vy;
            if (v->vz < minimum.vz)
                minimum.vz = v->vz;
            if (v->vx > maximum.vx)
                maximum.vx = v->vx;
            if (v->vy > maximum.vy)
                maximum.vy = v->vy;
            if (v->vz > maximum.vz)
                maximum.vz = v->vz;
        }
    }
    for (uint32 i = 0; i < 8; ++i)
    {
        model->bounds[i].vx = (i + 1 & 2) ? maximum.vx : minimum.vx;
        model->bounds[i].vy = (i & 4) ? maximum.vy : minimum.vy;
        model->bounds[i].vz = (i & 2) ? maximum.vz : minimum.vz;
    }
    model->frame_limit = 1;
    model->frame_step = 2;
    if (model->type - 5 < 2)
    {
        model->n_uv = calloc(vertices, sizeof(*model->n_uv));
        if (model->n_uv)
            model->vertex_normals = calloc(vertices, sizeof(*model->vertex_normals));
        if (!model->vertex_normals)
        {
            shell_renderer.error = -3;
            goto release_buffers;
        }
        for (uint32 i = 0; i < vertices; ++i)
        {
            uint32 count = 0;
            VECTOR normal_sum = {0}, vertex_n = {0};
            for (uint32 j = 0; j < faces; ++j)
            {
                const SHELL_FACE *face = &model->faces[j];
                for (uint32 slot = 0; slot < 3; ++slot)
                {
                    if ((uint32)face->vertex[slot] != i)
                        continue;
                    if (count == 64)
                    {
                        shell_renderer.error = -10;
                        goto release_buffers;
                    }
                    const SVECTOR *face_n = &model->normals[face->n[0]];
                    normal_sum.vx += face_n->vx;
                    normal_sum.vy += face_n->vy;
                    normal_sum.vz += face_n->vz;
                    ++count;
                }
            }
            if (!count)
                abort();
            normal_sum.vx /= (sint32)count;
            normal_sum.vy /= (sint32)count;
            normal_sum.vz /= (sint32)count;
            VectorNormal(&normal_sum, &vertex_n);
            model->vertex_normals[i].vx = (sint16)vertex_n.vx;
            model->vertex_normals[i].vy = (sint16)vertex_n.vy;
            model->vertex_normals[i].vz = (sint16)vertex_n.vz;
        }
    }
    return model;
release_buffers:
    free(model->vertex_normals);
    free(model->n_uv);
    shell_clear_sequences(model);
    shell_res.allocation_error = -2;
free_model:
    gpu_packet_free(model->packets);
    free(model);
    return NULL;
}

void shell_apply_lighting(SHELL_TRANSFORM *parameters)
{
    MATRIX matrix = {0}, light = {0};
    FUNCTION_MARKER(0x80063A3C, "SHELL.BIN");
    RotMatrix(&parameters->angles, &matrix);
    MulMatrix0(&parameters->lighting.light, &matrix, &light);
    SetLightMatrix(&light);
    SetColorMatrix(&parameters->lighting.color);
    SetBackColor(parameters->lighting.ambient[0], parameters->lighting.ambient[1], parameters->lighting.ambient[2]);
}

void shell_apply_transform(SHELL_TRANSFORM *parameters)
{
    MATRIX *model, *camera;
    VECTOR negative = {0}, translated = {0}, rotated_pos = {0};
    SHELL_CAMERA *view_camera = &shell_renderer.camera;
    FUNCTION_MARKER(0x80063AA8, "SHELL.BIN");
    model = &parameters->matrix;
    RotMatrix(&parameters->angles, model);
    if (parameters->scaled)
        ScaleMatrix(model, &parameters->scale);
    camera = &view_camera->view;
    RotMatrix(&view_camera->rot, camera);
    for (uint32 row = 0; row < 3; ++row)
    {
        view_camera->row_sum[row] = (uint16)(camera->m[row][0] + camera->m[row][1] + camera->m[row][2]);
    }
    if (shell_disp.widescreen)
    {
        sint32 divisor = shell_disp.divisor;
        for (uint32 column = 0; column < 3; ++column)
        {
            sint32 product = camera->m[1][column] * shell_disp.multiplier;
            if (!divisor || divisor == -1 && product == -2147483647 - 1)
                abort();
            camera->m[1][column] = (sint16)(product / divisor);
        }
    }
    negative.vx = 0u - view_camera->pos.vx;
    negative.vy = 0u - view_camera->pos.vy;
    negative.vz = 0u - view_camera->pos.vz;
    ApplyMatrixLV(camera, &negative, &translated);
    ApplyMatrixLV(camera, &parameters->pos, &rotated_pos);
    view_camera->translation.vx = (uint32)translated.vx + (uint32)rotated_pos.vx;
    view_camera->translation.vy = (uint32)translated.vy + (uint32)rotated_pos.vy;
    view_camera->translation.vz = (uint32)translated.vz + (uint32)rotated_pos.vz;
    MulMatrix0(camera, model, camera);
    TransMatrix(camera, &view_camera->translation);
    SetRotMatrix(camera);
    SetTransMatrix(camera);
}

static void shell_renderer_load_vector(const SVECTOR *vertex, uint32 slot)
{
    uint32 words[2];
    memcpy(words, vertex, sizeof(words));
    xport_gte_write_data(slot * 2, words[0]);
    xport_gte_write_data(slot * 2 + 1, words[1]);
}

static uint32 shell_renderer_project(const SVECTOR *vertex, uint32 *xy, uint32 *proj, uint32 *flag)
{
    sint32 scr, depth_cue, status;
    SVECTOR point = *vertex;
    sint32 depth = RotTransPers(&point, &scr, &depth_cue, &status);
    *xy = scr;
    *proj = depth_cue;
    *flag = status;
    return depth;
}

static uint32 shell_renderer_outside(const XY points[3])
{
    return points[0].y < 0 && points[1].y < 0 && points[2].y < 0 || points[0].y > 239 && points[1].y > 239 && points[2].y > 239 || points[0].x < 0 && points[1].x < 0 && points[2].x < 0 || points[0].x > 511 && points[1].x > 511 && points[2].x > 511;
}

static void shell_renderer_store_rgb(RGBC *dst, uint32 color)
{
    dst->r = (uint8)color;
    dst->g = (uint8)(color >> 8);
    dst->b = (uint8)(color >> 16);
}

uint32 shell_draw_model(SHELL_MODEL *model, uint32 flags)
{
    uint32 alternate, buffer, *ordering = NULL, type, depth_bias;
    uint32 face, vertex, plane, flag, clip, depth;
    const SVECTOR *vertices;
    uint32 colors[3], *ot_slot, proj;
    uint32 u_offset = 0, v_offset = 0;
    PSX_RECT disabled_window;
    FUNCTION_MARKER(0x80053C8C, "SHELL.BIN");
    alternate = model->alternate;
    buffer = shell_disp.page;
    if (alternate != 0)
        ordering = shell_disp.current->secondary_ot;
    if (!ordering)
        ordering = shell_disp.current->primary_ot;
    if (model->packets)
        shell_renderer.submitted_faces += model->face_count;
    if (model->skip_bounds == 0)
    {
        for (plane = 0; plane < 4; ++plane)
        {
            uint32 visible = 0;
            for (vertex = 0; vertex < 8; ++vertex)
            {
                uint32 xy;
                depth = shell_renderer_project(&model->bounds[vertex], &xy, &proj, &flag);
                if (depth < 1249 && (sint32)flag >= 0)
                {
                    sint32 coord;
                    if (plane == 0)
                        coord = (sint16)(xy >> 16);
                    else if (plane == 1)
                        coord = 511 - (sint16)xy;
                    else if (plane == 2)
                        coord = 239 - (sint16)(xy >> 16);
                    else
                        coord = (sint16)xy;
                    if (coord >= 0)
                    {
                        visible = 1;
                        break;
                    }
                }
            }
            if (visible == 0)
                return 1;
        }
    }
    depth_bias = model->depth_bias;
    shell_step_lighting(model);
    type = model->type;
    if (type <= 6)
    {
        if (type == 4)
        {
            memset(&disabled_window, 0, sizeof(disabled_window));
            u_offset = model->scroll_mask[0] & model->scroll[0] >> 16;
            v_offset = model->scroll_mask[1] & model->scroll[1] >> 16;
            model->scroll[0] += model->scroll_step[0];
            model->scroll[1] += model->scroll_step[1];
        }
        model->vertices = model->current->current->vertices;
        vertices = (type == 3 || type == 4) && model->morph ? model->morph_vertices : model->vertices;
        for (face = 0; face < model->face_count; ++face)
        {
            const SHELL_FACE *triangle = &model->faces[face];
            SHELL_FACE_PACKETS *packets = &model->packets->faces[face];
            XY points[3];
            if (type == 2 && flags & 2)
                memcpy(&packets->textured.base[buffer].rgbc, model->tint, 3);
            for (vertex = 0; vertex < 3; ++vertex)
            {
                shell_renderer_load_vector(&vertices[triangle->vertex[vertex]], vertex);
            }
            xport_gte_execute(0x280030);
            flag = xport_gte_read_control(31);
            xport_gte_execute(0x1400006);
            clip = xport_gte_read_data(24);
            for (vertex = 0; vertex < 3; ++vertex)
            {
                points[vertex].xy = xport_gte_read_data(12 + vertex);
                if (type == 0)
                    packets->flat[buffer].p[vertex] = points[vertex];
                else if (type == 1)
                    packets->shaded[buffer].p[vertex].xy = points[vertex];
                else if (type == 3 || type == 4)
                    packets->lit.base[buffer].p[vertex].xy = points[vertex];
                else
                    packets->textured.base[buffer].p[vertex].xy = points[vertex];
            }
            proj = xport_gte_read_data(8);
            xport_gte_execute(0x158002D);
            depth = xport_gte_read_data(7);
            if (depth >= 1249 || (sint32)flag < 0 || (sint32)clip <= 0)
                goto rejected;
            if (type == 1 || type == 3 || type == 4)
            {
                for (vertex = 0; vertex < 3; ++vertex)
                {
                    shell_renderer_load_vector(&model->normals[triangle->n[vertex]], vertex);
                }
                uint32 tint;
                memcpy(&tint, model->tint, sizeof(tint));
                xport_gte_write_data(6, tint);
                xport_gte_execute(0x118043F);
            }
            if (shell_renderer_outside(points) != 0)
                goto rejected;
            uint32 slot = depth - depth_bias + 256;
            if (slot >= 1536 || type == 6 && !slot)
                abort();
            ot_slot = &ordering[slot];
            if (type == 0)
            {
                AddPrim(ot_slot, &packets->flat[buffer]);
            }
            else if (type == 2 || type == 5 || type == 6)
            {
                POLY_FT3 *poly = &packets->textured.base[buffer];
                if (type == 6)
                {
                    AddPrim(ot_slot, poly);
                    poly = &packets->textured.blend[buffer];
                    for (vertex = 0; vertex < 3; ++vertex)
                    {
                        poly->p[vertex].xy = points[vertex];
                    }
                    --ot_slot;
                }
                if (type != 2)
                {
                    for (vertex = 0; vertex < 3; ++vertex)
                    {
                        const uint8 *uv = model->n_uv[triangle->vertex[vertex]];
                        poly->p[vertex].uv.u = uv[0];
                        poly->p[vertex].uv.v = uv[1];
                    }
                }
                AddPrim(ot_slot, poly);
            }
            else
            {
                if (type == 1)
                {
                    AddPrim(ot_slot, &packets->shaded[buffer]);
                }
                else
                {
                    POLY_GT3 *poly = &packets->lit.base[buffer];
                    if (type == 4)
                    {
                        DR_TWIN *disable = &packets->lit.disable[buffer];
                        SetTexWindow(disable, &disabled_window);
                        AddPrim(ot_slot, disable);
                        for (vertex = 0; vertex < 3; ++vertex)
                        {
                            poly->p[vertex].uv.u = (uint8)(triangle->uv[vertex][0] + u_offset);
                            poly->p[vertex].uv.v = (uint8)(triangle->uv[vertex][1] + v_offset);
                        }
                    }
                    AddPrim(ot_slot, poly);
                    if (type == 4)
                    {
                        DR_TWIN *enable = &packets->lit.enable[buffer];
                        SetTexWindow(enable, &model->window);
                        AddPrim(ot_slot, enable);
                    }
                }
                for (vertex = 0; vertex < 3; ++vertex)
                {
                    colors[vertex] = xport_gte_read_data(20 + vertex);
                }
                for (vertex = 0; vertex < 3; ++vertex)
                {
                    RGBC *rgb = type == 1 ? &packets->shaded[buffer].p[vertex].rgbc : &packets->lit.base[buffer].p[vertex].rgbc;
                    shell_renderer_store_rgb(rgb, colors[vertex]);
                }
            }
            continue;
        rejected:
            ++shell_renderer.rejected_faces;
        }
        if (shell_renderer.draw_bounds != 0)
            shell_draw_bounds(model, ordering);
        if (type == 1 || type == 3 || type == 4)
            if (shell_renderer.draw_normals != 0)
                shell_draw_normals_noop();
    }
    if (!model->morph)
    {
        model->frame_time += model->frame_step;
        model->wrapped = 0;
        if ((sint32)model->frame_limit < (sint32)model->frame_time)
        {
            SHELL_SEQUENCE *sequence = model->current;
            model->frame_time = model->frame_start;
            sequence->current = sequence->current->next;
            if (sequence->current)
                return 0;
            sequence->current = sequence->first;
            model->wrapped = 1;
        }
    }
    return 0;
}

static sint32 shell_step_lighting(SHELL_MODEL *model)
{
    FUNCTION_MARKER(0x80053418, "SHELL.BIN");
    if (!model)
        return -2;
    SHELL_LIGHT_ANIMATION *lighting = &model->lighting;
    if ((sint32)lighting->duration <= 0)
        return -8;
    if (!lighting->enabled)
        return 2;
    if (!lighting->mode)
        return 3;
    if ((sint32)lighting->counter < 0)
        return -8;
    if (!lighting->counter)
    {
        if (lighting->mode != 2)
            return 0;
        const SHELL_LIGHTING *src = lighting->reverse ? &lighting->second : &lighting->first;
        const SHELL_LIGHTING *dst = lighting->reverse ? &lighting->first : &lighting->second;
        shell_lighting_delta(lighting, src, dst);
        shell_expand_lighting(src, &lighting->values);
        lighting->reverse = !lighting->reverse;
    }
    shell_pack_lighting(&lighting->values, &lighting->current);
    model->transform.lighting = lighting->current;
    memcpy(model->tint, lighting->current.tint, 4);
    if (++lighting->counter == lighting->duration)
        lighting->counter = 0;
    for (uint32 row = 0; row < 3; ++row)
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            lighting->values.light[row][axis] += lighting->delta.light[row][axis];
            lighting->values.color[row][axis] += lighting->delta.color[row][axis];
        }
    }
    for (uint32 row = 0; row < 2; ++row)
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            lighting->values.rgb[row][axis] += lighting->delta.rgb[row][axis];
        }
    }
    return 0;
}

static void shell_expand_lighting(const SHELL_LIGHTING *src, SHELL_LIGHT_VALUES *dst)
{
    FUNCTION_MARKER(0x80053798, "SHELL.BIN");
    for (uint32 row = 0; row < 3; ++row)
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            dst->light[row][axis] = (uint32)src->light.m[row][axis] << 4;
            dst->color[row][axis] = (uint32)src->color.m[axis][row] << 4;
        }
    }
    for (uint32 row = 0; row < 2; ++row)
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            dst->rgb[row][axis] = (uint32)src->ambient[axis] << 16;
        }
    }
}

static void shell_pack_lighting(const SHELL_LIGHT_VALUES *src, SHELL_LIGHTING *dst)
{
    FUNCTION_MARKER(0x800538C4, "SHELL.BIN");
    for (uint32 row = 0; row < 3; ++row)
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            dst->light.m[row][axis] = (sint16)((sint32)src->light[row][axis] >> 4);
            dst->color.m[axis][row] = (sint16)((sint32)src->color[row][axis] >> 4);
        }
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        dst->ambient[axis] = dst->tint[axis] = (uint8)(src->rgb[0][axis] >> 16);
    }
}

void shell_vector_delta(const uint32 src[3], const uint32 dst[3], sint32 duration, uint32 output[3])
{
    uint32 start[3], end[3], axis, divisor, delta;
    FUNCTION_MARKER(0x80063CF4, "SHELL.BIN");
    for (axis = 0; axis < 3; ++axis)
    {
        start[axis] = psx_float_bits(__floatsisf((sint32)src[axis]));
    }
    for (axis = 0; axis < 3; ++axis)
    {
        end[axis] = psx_float_bits(__floatsisf((sint32)dst[axis]));
    }
    if (duration < 1)
    {
        for (axis = 0; axis < 3; ++axis)
        {
            output[axis] = 0;
        }
        return;
    }
    delta = subtract_float_bits(end[0], start[0]);
    divisor = psx_float_bits(__floatsisf(duration));
    for (axis = 0; axis < 3; ++axis)
    {
        if (axis != 0)
            delta = subtract_float_bits(end[axis], start[axis]);
        delta = psx_float_bits(__divsf3(psx_float_value(delta), psx_float_value(divisor)));
        output[axis] = __fixsfsi(psx_float_value(delta));
    }
}

static void shell_lighting_delta(SHELL_LIGHT_ANIMATION *parameters, const SHELL_LIGHTING *src, const SHELL_LIGHTING *dst)
{
    FUNCTION_MARKER(0x800539F4, "SHELL.BIN");
    uint32 row, axis, start[3], end[3], *output;
    sint32 duration = parameters->duration;
    for (row = 0; row < 3; ++row)
    {
        for (axis = 0; axis < 3; ++axis)
        {
            start[axis] = (uint32)src->light.m[row][axis] << 4;
        }
        for (axis = 0; axis < 3; ++axis)
        {
            end[axis] = (uint32)dst->light.m[row][axis] << 4;
        }
        output = parameters->delta.light[row];
        /* legacy repair: the original fourth private output word has no producer */
        output[3] = 0;
        shell_vector_delta(start, end, duration, output);
        for (axis = 0; axis < 3; ++axis)
        {
            start[axis] = (uint32)src->color.m[axis][row] << 4;
        }
        for (axis = 0; axis < 3; ++axis)
        {
            end[axis] = (uint32)dst->color.m[axis][row] << 4;
        }
        output = parameters->delta.color[row];
        output[3] = 0;
        shell_vector_delta(start, end, duration, output);
    }
    for (row = 0; row < 2; ++row)
    {
        for (axis = 0; axis < 3; ++axis)
        {
            start[axis] = src->ambient[axis] << 16;
        }
        for (axis = 0; axis < 3; ++axis)
        {
            end[axis] = dst->ambient[axis] << 16;
        }
        output = parameters->delta.rgb[row];
        output[3] = 0;
        shell_vector_delta(start, end, duration, output);
    }
}

sint32 shell_release_model(SHELL_MODEL *model)
{
    FUNCTION_MARKER(0x80053358, "SHELL.BIN");
    if (shell_clear_sequences(model) < 0)
        return -4;
    shell_res.allocation_error = -2;
    free(model->n_uv);
    free(model->vertex_normals);
    /* the leave callback can precede the last draw of this ordering table */
    SHELL_MODEL_PACKETS *packets = model->packets;
    *model = (SHELL_MODEL){.packets = packets, .next_release = shell_disp.retired_models};
    shell_disp.retired_models = model;
    return 0;
}

static uint32 shell_remove_model_frame(SHELL_MODEL_FRAME *frame)
{
    FUNCTION_MARKER(0x80053070, "SHELL.BIN");
    SHELL_SEQUENCE *sequence = frame->owner;
    if (frame->next)
        frame->next->prev = frame->prev;
    if (frame->prev)
        frame->prev->next = frame->next;
    if (sequence->first == frame)
        sequence->first = frame->next;
    if (sequence->last == frame)
        sequence->last = frame->prev;
    free(frame);
    --sequence->count;
    return 0;
}

static sint32 shell_clear_model_frames(SHELL_SEQUENCE *sequence)
{
    FUNCTION_MARKER(0x800532D0, "SHELL.BIN");
    while (sequence->first)
    {
        if ((sint32)shell_remove_model_frame(sequence->first) < 0)
            return -4;
    }
    return 0;
}

static uint32 shell_remove_sequence(SHELL_SEQUENCE *sequence)
{
    FUNCTION_MARKER(0x800531D8, "SHELL.BIN");
    SHELL_MODEL *model = sequence->owner;
    shell_clear_model_frames(sequence);
    if (sequence->next)
        sequence->next->prev = sequence->prev;
    if (sequence->prev)
        sequence->prev->next = sequence->next;
    if (model->first == sequence)
        model->first = sequence->next;
    if (model->last == sequence)
        model->last = sequence->prev;
    free(sequence);
    --model->sequence_count;
    return 0;
}

static sint32 shell_clear_sequences(SHELL_MODEL *model)
{
    FUNCTION_MARKER(0x80053314, "SHELL.BIN");
    while (model->first)
    {
        if ((sint32)shell_remove_sequence(model->first) < 0)
            return -4;
    }
    return 0;
}

void shell_set_camera(const VECTOR *pos, const SVECTOR *rot)
{
    FUNCTION_MARKER(0x80063940, "SHELL.BIN");
    SHELL_CAMERA *camera = &shell_renderer.camera;
    *camera = (SHELL_CAMERA){0};
    if (pos)
        camera->pos = *pos;
    if (rot)
        camera->rot = *rot;
}

SHELL_ANIM_ITEM *shell_append_anim_item(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80048FB0, "SHELL.BIN");
    if (!scr)
    {
        shell_res.element_error = -2;
        return NULL;
    }
    SHELL_ANIM_LIST *list = &scr->anims;
    shell_res.arena_used += 0x94;
    SHELL_ANIM_ITEM *item = NULL;
    if ((sint32)shell_res.arena_used < (sint32)shell_res.arena_capacity)
        item = calloc(1, sizeof(*item));
    if (!item)
    {
        shell_res.element_error = -3;
        return NULL;
    }
    item->owner = list;
    item->prev = list->last;
    if (list->last)
        list->last->next = item;
    else
        list->first = item;
    list->last = item;
    item->idx = list->count++;
    return item;
}

SHELL_ANIMATION *shell_create_anim(SHELL_ANIM_ITEM *owner)
{
    FUNCTION_MARKER(0x8003BE58, "SHELL.BIN");
    shell_res.arena_used += 0x70;
    SHELL_ANIMATION *anim = NULL;
    if ((sint32)shell_res.arena_used < (sint32)shell_res.arena_capacity)
        anim = calloc(1, sizeof(*anim));
    if (anim)
        anim->owner = owner;
    else
        shell_res.element_error = -3;
    return anim;
}

SHELL_KEYFRAME *shell_append_anim_frame(SHELL_ANIMATION *anim, sint32 mode)
{
    FUNCTION_MARKER(0x8003BEE8, "SHELL.BIN");
    if (!anim)
    {
        shell_res.frame_error = -2;
        return NULL;
    }
    if (mode < 0)
        mode = 0;
    if (mode > 1)
        mode = 1;
    if (mode)
        anim->allocate_vertices = 1;
    shell_res.arena_used += 0x350;
    SHELL_KEYFRAME *frame = NULL;
    if ((sint32)shell_res.arena_used < (sint32)shell_res.arena_capacity)
        frame = calloc(1, sizeof(*frame));
    if (!frame)
    {
        shell_res.frame_error = -3;
        return NULL;
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        frame->initial.vectors[0][axis] = 0x800000;
        frame->current.vectors[0][axis] = 0x800000;
    }
    frame->initial.proj[0] = shell_disp.center_x << 16;
    frame->initial.proj[1] = shell_disp.center_y << 16;
    frame->current.proj[0] = shell_disp.center_x << 16;
    frame->current.proj[1] = shell_disp.center_y << 16;
    frame->initial.proj[2] = frame->current.proj[2] = 0x10000000;
    frame->morph = mode;
    frame->prev = anim->last;
    if (anim->last)
        anim->last->next = frame;
    else
        anim->first = anim->current = frame;
    anim->last = frame;
    frame->idx = anim->count++;
    frame->owner = anim;
    return frame;
}

static void shell_anim_vector_step(const uint32 *src, const uint32 *dst, sint32 duration, uint32 *output)
{
    float start[3], end[3], divisor, delta;
    uint32 axis, bits;
    FUNCTION_MARKER(0x8003C30C, "SHELL.BIN");
    for (axis = 0; axis < 3; ++axis)
    {
        start[axis] = __floatsisf((sint32)src[axis]);
    }
    for (axis = 0; axis < 3; ++axis)
    {
        end[axis] = __floatsisf((sint32)dst[axis]);
    }
    if (duration < 1)
    {
        for (axis = 0; axis < 3; ++axis)
        {
            output[axis] = 0;
        }
        return;
    }
    bits = subtract_float_bits(psx_float_bits(end[0]), psx_float_bits(start[0]));
    delta = psx_float_value(bits);
    divisor = __floatsisf(duration);
    delta = __divsf3(delta, divisor);
    output[0] = __fixsfsi(delta);
    for (axis = 1; axis < 3; ++axis)
    {
        bits = subtract_float_bits(psx_float_bits(end[axis]), psx_float_bits(start[axis]));
        delta = __divsf3(psx_float_value(bits), divisor);
        output[axis] = __fixsfsi(delta);
    }
}

static void shell_anim_scalar_step(uint32 src, uint32 dst, sint32 duration, uint32 *output)
{
    float delta, divisor;
    FUNCTION_MARKER(0x8003C448, "SHELL.BIN");
    if (duration < 1)
    {
        *output = 0;
        return;
    }
    delta = __floatsisf((sint32)(dst - src));
    divisor = __floatsisf(duration);
    delta = __divsf3(delta, divisor);
    *output = __fixsfsi(delta);
}

void shell_select_sequence(SHELL_MODEL *model, sint32 idx)
{
    if (idx > (sint32)(model->sequence_count - 1))
        return;
    SHELL_SEQUENCE *sequence = model->first;
    for (sint32 i = 0; i < idx; ++i)
    {
        sequence = sequence->next;
    }
    model->current = sequence;
    model->wrapped = 0;
    model->frame_time = model->frame_start;
    sequence->current = sequence->first;
}

static void shell_begin_morph(SHELL_ANIMATION *anim, SHELL_MODEL *model)
{
    SHELL_KEYFRAME *frame = anim->current;
    SHELL_KEYFRAME *next = frame->next ? frame->next : anim->first;
    SHELL_SEQUENCE *sequence = anim->owner->model->first;
    while (sequence && sequence->idx != next->sequence)
    {
        sequence = sequence->next;
    }
    if (!sequence || anim->capacity < model->vertex_count)
        abort();
    const SVECTOR *target = sequence->first->vertices;
    uint32 shift = frame->vertex_shift & 31;
    for (uint32 i = 0; i < model->vertex_count; ++i)
    {
        sint16 start[3], end[3];
        memcpy(start, &model->vertices[i], sizeof(start));
        memcpy(end, &target[i], sizeof(end));
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 start_fixed = (uint32)start[axis] << 16;
            sint32 difference = ((uint32)end[axis] << 16) - start_fixed;
            anim->accumulators[i][axis] = start_fixed;
            anim->steps[i][axis] = difference >> shift;
        }
    }
    memcpy(anim->vertices, model->vertices, model->vertex_count * sizeof(SVECTOR));
}

sint32 shell_prepare_anim(SHELL_ANIMATION *anim)
{
    SHELL_MODEL *model;
    uint32 axis;
    SHELL_KEYFRAME *frame, *next;
    uint32 start_proj, end_proj;
    sint32 duration;
    FUNCTION_MARKER(0x8003C110, "SHELL.BIN");
    if (!anim)
        return -2;
    model = anim->owner->model;
    if (!model)
        return -5;
    if (anim->first == anim->last)
        return -6;
    if (anim->allocate_vertices)
    {
        uint32 count = model->vertex_count;
        anim->vertices = calloc(count, sizeof(*anim->vertices));
        anim->accumulators = calloc(count, sizeof(*anim->accumulators));
        anim->steps = calloc(count, sizeof(*anim->steps));
        if (!anim->vertices || !anim->accumulators || !anim->steps)
            abort();
        anim->capacity = count;
        anim->allocate_vertices = 0;
    }
    for (frame = anim->first; frame; frame = frame->next)
    {
        next = frame->next;
        if (!next)
            next = anim->first;
        for (axis = 0; axis < 16; ++axis)
        {
            shell_anim_vector_step(frame->initial.vectors[axis], next->initial.vectors[axis], (sint32)frame->duration, frame->step.vectors[axis]);
        }
        for (axis = 0; axis < 3; ++axis)
        {
            start_proj = frame->initial.proj[axis];
            end_proj = next->initial.proj[axis];
            duration = frame->duration;
            shell_anim_scalar_step(start_proj, end_proj, duration, &frame->step.proj[axis]);
        }
    }
    anim->prepared = 1;
    shell_select_sequence(anim->owner->model, (sint32)anim->current->sequence);
    return 0;
}

static void shell_apply_anim_pose(SHELL_MODEL *model, const SHELL_POSE *pose, uint32 alternate)
{
    uint32 axis, row, column, bank = alternate ? 7 : 0;
    sint32 shade;
    FUNCTION_MARKER(0x8003CCEC, "SHELL.BIN");
    SHELL_TRANSFORM *transform = &model->transform;
    transform->pos.vx = (sint16)(pose->vectors[14][0] >> 16);
    transform->pos.vy = (sint16)(pose->vectors[14][1] >> 16);
    transform->pos.vz = (sint16)(pose->vectors[14][2] >> 16);
    transform->angles.vx = (sint16)(pose->vectors[15][0] >> 16);
    transform->angles.vy = (sint16)(pose->vectors[15][1] >> 16);
    transform->angles.vz = (sint16)(pose->vectors[15][2] >> 16);
    SetGeomOffset((sint32)((sint16)(pose->proj[0] >> 16)), (sint32)((sint16)(pose->proj[1] >> 16)));
    transform->scaled = 1;
    shade = (sint16)(pose->proj[2] >> 16);
    transform->scale.vz = transform->scale.vy = transform->scale.vx = shade;
    for (axis = 0; axis < 3; ++axis)
    {
        transform->lighting.ambient[axis] = (uint8)(pose->vectors[bank][axis] >> 16);
    }
    for (row = 0; row < 3; ++row)
    {
        for (column = 0; column < 3; ++column)
        {
            transform->lighting.light.m[row][column] = (sint16)(0 - (uint32)(sint16)(pose->vectors[bank + 1 + row][column] >> 16));
        }
    }
    for (row = 0; row < 3; ++row)
    {
        for (column = 0; column < 3; ++column)
        {
            transform->lighting.color.m[column][row] = (sint16)(pose->vectors[bank + 4 + row][column] >> 16);
        }
    }
}

sint32 shell_advance_anim(SHELL_ANIMATION *anim, SHELL_ANIMATION_EVENT on_event)
{
    SHELL_KEYFRAME *frame, *next;
    SHELL_MODEL *model;
    FUNCTION_MARKER(0x8003C4AC, "SHELL.BIN");
    if (!anim)
        return -2;
    model = anim->owner->model;
    if (!model)
        return -5;
    if (!anim->prepared)
        return -7;
    uint8 scaled = model->transform.scaled;
    VECTOR saved = model->transform.scale;
    frame = anim->current;
    shell_apply_anim_pose(model, &frame->current, anim->alternate);
    if ((sint32)frame->duration < (sint32)++frame->elapsed)
    {
        frame->elapsed = 0;
        frame->current = frame->initial;
        next = frame->next;
        anim->current = next ? next : anim->first;
        frame = anim->current;
        shell_select_sequence(model, (sint32)frame->sequence);
        if (on_event)
        {
            sint32 event = frame->event;
            if (event > 0)
                on_event(event);
        }
        frame = anim->current;
        if (frame->morph == 1)
            shell_begin_morph(anim, model);
    }
    else
    {
        for (uint32 row = 0; row < 16; ++row)
        {
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                frame->current.vectors[row][axis] += frame->step.vectors[row][axis];
            }
        }
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            frame->current.proj[axis] += frame->step.proj[axis];
        }
        if (frame->morph == 1)
        {
            if (anim->capacity < model->vertex_count)
                abort();
            for (uint32 i = 0; i < model->vertex_count; ++i)
            {
                uint32 *v = anim->accumulators[i];
                for (uint32 axis = 0; axis < 3; ++axis)
                {
                    v[axis] += anim->steps[i][axis];
                }
                anim->vertices[i].vx = (sint16)(v[0] >> 16);
                anim->vertices[i].vy = (sint16)(v[1] >> 16);
                anim->vertices[i].vz = (sint16)(v[2] >> 16);
            }
        }
    }
    model->morph = frame->morph == 1;
    if (model->morph)
        model->morph_vertices = anim->vertices;
    if (model->type - 5 < 2)
        shell_update_n_uv(model, (anim->owner->flags & 63) == 6 ? anim->owner->tex1 : anim->owner->tex);
    if (model->type == 1 || model->type == 3 || model->type == 4)
        shell_apply_lighting(&model->transform);
    shell_apply_transform(&model->transform);
    shell_draw_model(model, 1);
    SetGeomOffset((sint32)shell_disp.center_x, (sint32)shell_disp.center_y);
    model->transform.scaled = scaled;
    model->transform.scale = saved;
    return 0;
}

sint32 shell_skip_anim_frame(SHELL_ANIMATION *anim)
{
    SHELL_KEYFRAME *frame, *next;
    SHELL_MODEL *model;
    FUNCTION_MARKER(0x8003CA30, "SHELL.BIN");
    if (!anim)
        return -2;
    model = anim->owner->model;
    if (!model)
        return -5;
    if (!anim->prepared)
        return -7;
    frame = anim->current;
    frame->elapsed = 0;
    frame = anim->current;
    frame->current = frame->initial;
    next = anim->current->next;
    anim->current = next;
    if (!next)
        anim->current = anim->first;
    frame = anim->current;
    shell_select_sequence(model, (sint32)frame->sequence);
    if (frame->morph == 1)
        shell_begin_morph(anim, model);
    return 0;
}

sint32 shell_release_anim_assets(SCREEN_STATE *scr)
{
    SHELL_ANIM_ITEM *anim;
    SHELL_MODEL *model;
    FUNCTION_MARKER(0x8004B894, "SHELL.BIN");
    if (!scr)
        return -2;
    anim = scr->anims.first;
    if (!anim)
        return 2;
    do
    {
        SHELL_TEXTURE_LIST *tex = anim->tex;
        if (tex)
        {
            if (shell_release_textures(tex) < 0)
                return -4;
            anim->tex = 0;
        }
        tex = anim->tex1;
        if (tex)
        {
            if (shell_release_textures(tex) < 0)
                return -4;
            anim->tex1 = 0;
        }
        model = anim->model;
        if (model)
        {
            if (shell_release_model(model) < 0)
                return -4;
            anim->model = 0;
        }
        model = anim->copy;
        if (model)
        {
            if (shell_release_model(model) < 0)
                return -4;
            anim->copy = 0;
        }
        anim = anim->next;
    } while (anim);
    return 0;
}

static sint32 shell_remove_anim_frame(SHELL_KEYFRAME *frame)
{
    FUNCTION_MARKER(0x8003C028, "SHELL.BIN");
    if (!frame)
        return -2;
    SHELL_ANIMATION *owner = frame->owner;
    if (frame->next)
        frame->next->prev = frame->prev;
    if (frame->prev)
        frame->prev->next = frame->next;
    if (owner->first == frame)
        owner->first = frame->next;
    if (owner->last == frame)
        owner->last = frame->prev;
    if (owner->current == frame)
        owner->current = NULL;
    free(frame);
    --owner->count;
    return 0;
}

static sint32 shell_destroy_anim(SHELL_ANIMATION *anim)
{
    FUNCTION_MARKER(0x8003BE8C, "SHELL.BIN");
    if (!anim)
        return -2;
    while (anim->first)
    {
        if (shell_remove_anim_frame(anim->first) < 0)
            return -4;
    }
    free(anim->vertices);
    free(anim->accumulators);
    free(anim->steps);
    free(anim);
    return 0;
}

sint32 shell_remove_anim_item(SHELL_ANIM_ITEM *item)
{
    FUNCTION_MARKER(0x800498E8, "SHELL.BIN");
    if (!item)
        return -2;
    SHELL_ANIM_LIST *owner = item->owner;
    if (item->tex)
    {
        if (shell_release_textures(item->tex) < 0)
            return -4;
        item->tex = 0;
    }
    if (item->tex1)
    {
        if (shell_release_textures(item->tex1) < 0)
            return -4;
        item->tex1 = 0;
    }
    if (item->model)
    {
        if (shell_release_model(item->model) < 0)
            return -4;
        item->model = 0;
    }
    if (item->anim && shell_destroy_anim(item->anim) < 0)
        return -4;
    if (item->next)
        item->next->prev = item->prev;
    if (item->prev)
        item->prev->next = item->next;
    if (owner->first == item)
        owner->first = item->next;
    if (owner->last == item)
        owner->last = item->prev;
    free(item);
    --owner->count;
    return 0;
}
