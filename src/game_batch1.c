#include "psx_gpu.h"
#include <stddef.h>
#include "psx.h"
#include "batch.h"
#include "game_shell_signatures.h"
#include "xport_trace.h"

void title_menu_release(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x80058FB0u, "SHELL.BIN");
    title_menu_leave(screen);
}

void briefing_release(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x8003F038u, "SHELL.BIN");
    briefing_leave(screen);
}
#include <stdlib.h>
#include <string.h>

uint32 shell_release_arena(void)
{
    FUNCTION_MARKER(0x80045234u, "SHELL.BIN");
    shell_resources.arena_used = 0;
    shell_resources.image_count = 0;
    if (!shell_resources.image_packets) shell_resources.allocation_error = -2;
    gpu_packet_free(shell_resources.image_packets);
    shell_resources.image_packets = NULL;
    return 0;
}

void shell_free_retired_packets(void)
{
    while (shell_display.retired_models) {
        SHELL_MODEL *model = shell_display.retired_models;
        shell_display.retired_models = model->next_release;
        gpu_packet_free(model->packets);
        free(model);
    }
    while (shell_display.retired_stats) {
        SHELL_STATISTICS *stats = shell_display.retired_stats;
        shell_display.retired_stats = stats->next_release;
        gpu_packet_free(stats->digits);
        free(stats);
    }
}

void shell_release_display(uint32 clear)
{
    PSX_RECT rectangle = {0, 0, 1024, 512};
    FUNCTION_MARKER(0x8005FB50, "SHELL.BIN");
    if ((uint8)clear != 0) {
        ClearImage(&rectangle, 0, 0, 0);
    } else {
        DrawSync(0);
        VSync(2);
        PutDispEnv(&shell_display.frames[1].display);
    }
    shell_free_retired_packets();
    free(shell_display.queue);
    if (!shell_display.frames[1].secondary_ot || !shell_display.frames[0].secondary_ot ||
        !shell_display.frames[1].primary_ot || !shell_display.frames[0].primary_ot) shell_resources.allocation_error = -2;
    gpu_packet_free(shell_display.frames[1].secondary_ot);
    gpu_packet_free(shell_display.frames[0].secondary_ot);
    gpu_packet_free(shell_display.frames[1].primary_ot);
    gpu_packet_free(shell_display.frames[0].primary_ot);
    memset(&shell_display, 0, sizeof(shell_display));
}

void shell_release_screen_resources(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x8004E16Cu, "SHELL.BIN");
    screen_transition.input_enabled = 0u;
    shell_release_animation_assets(screen); shell_release_group_assets(screen); shell_release_layer_assets(screen);
    SCREEN_STATE *phases = screen;
    phases->enter = 1;
    phases->leave = 0;
}

void title_menu_leave(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x80058F8Cu, "SHELL.BIN");
    shell_release_screen_resources(screen);
}

void shell_fade_out(void)
{
    FUNCTION_MARKER(0x8004DE14u, "SHELL.BIN");
    memset(shell_display.packets.fade, 0, sizeof(shell_display.packets.fade));
    screen_transition.fade = (SHELL_COLOR){
        .end = 0xFFFFFFu,
        .duration = screen_transition.duration
    };
    screen_transition.complete = 0;
    screen_transition.direction = 2;
    screen_transition.input_enabled = 0;
}

void shell_begin_color(SHELL_COLOR *color, uint32 first, uint32 second)
{
    uint32 start[3], end[3];
    FUNCTION_MARKER(0x8004D794, "SHELL.BIN");
    for (uint32 i = 0; i < 3; ++i) {
        start[i] = ((first >> (8 * i)) & 255u) << 16;
        end[i] = ((second >> (8 * i)) & 255u) << 16;
    }
    shell_vector_delta(start, end, (sint32)color->duration, color->delta);
    memcpy(color->value, start, sizeof(start));
    /* legacy repair: the original fourth private word has no producer */
    color->value[3] = 0;
}

uint32 shell_draw_fade(void)
{
    uint32 buffer, page;
    SHELL_COLOR *color = &screen_transition.fade;
    uint32 before, after, initially_idle;
    FUNCTION_MARKER(0x8004DE8C, "SHELL.BIN");
    buffer = shell_display.page;
    page = GetTPage(0, 2, 0, 0);
    initially_idle = !color->count && !color->reverse;
    before = color->reverse;
    shell_step_color(color);
    after = color->reverse;
    SHELL_FRAME *draw = shell_display.current;
    SHELL_FADE_PACKETS *packets = &shell_display.packets.fade[buffer];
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

SHELL_SEQUENCE *shell_append_sequence(SHELL_MODEL *model)
{
    FUNCTION_MARKER(0x80053150u, "SHELL.BIN");
    SHELL_SEQUENCE *sequence = calloc(1, sizeof(*sequence));
    if (!sequence) {
        shell_renderer.error = -3;
        return NULL;
    }
    sequence->previous = model->last;
    if (model->last) model->last->next = sequence;
    else model->first = model->current = sequence;
    model->last = sequence;
    ++model->sequence_count;
    sequence->owner = model;
    return sequence;
}

SHELL_MODEL_FRAME *shell_append_model_frame(SHELL_SEQUENCE *sequence)
{
    FUNCTION_MARKER(0x80052FE8u, "SHELL.BIN");
    SHELL_MODEL_FRAME *frame = calloc(1, sizeof(*frame));
    if (!frame) {
        shell_renderer.error = -3;
        return NULL;
    }
    frame->previous = sequence->last;
    if (sequence->last) sequence->last->next = frame;
    else sequence->first = sequence->current = frame;
    sequence->last = frame;
    ++sequence->count;
    frame->owner = sequence;
    return frame;
}

/* build both buffered primitives from each original model face */
uint32 shell_model_build_packets(SHELL_MODEL *model, uint32 flags, const uint8 *color)
{
    uint32 type = model->type;
    if (type > 6) return 0;
    uint64 bytes = sizeof(SHELL_MODEL_PACKETS) + (uint64)model->face_count * sizeof(SHELL_FACE_PACKETS);
    if (bytes > 0xFFFFFFFFu || !(model->packets = gpu_packet_alloc((uint32)bytes))) {
        shell_renderer.error = -3;
        return (uint32)-3;
    }
    memset(model->packets, 0, (size_t)bytes);
    for (uint32 i = 0; i < model->face_count; ++i) {
        const SHELL_FACE *face = &model->faces[i];
        SHELL_FACE_PACKETS *packets = &model->packets->faces[i];
        for (uint32 buffer = 0; buffer < 2; ++buffer) {
            if (type == 0) {
                POLY_F3 *poly = &packets->flat[buffer];
                setPolyF3(poly);
                setSemiTrans(poly, flags & 0x40);
                memcpy(&poly->rgbc, color ? color : face->color[0], 3);
            } else if (type == 1) {
                POLY_G3 *poly = &packets->shaded[buffer];
                setPolyG3(poly);
                setSemiTrans(poly, flags & 0x40);
                for (uint32 j = 0; j < 3; ++j) {
                    memcpy(&poly->p[j].rgbc, color ? color : face->color[j], 3);
                }
            } else if (type == 3 || type == 4) {
                POLY_GT3 *poly = &packets->lit.base[buffer];
                setPolyGT3(poly);
                setSemiTrans(poly, flags & 0x40);
                for (uint32 j = 0; j < 3; ++j) {
                    if (type == 3) memcpy(&poly->p[j].uv, face->uv[j], 2);
                    memcpy(&poly->p[j].rgbc, color ? color : face->color[j], 3);
                }
                poly->p[1].attr = face->page;
                poly->p[0].attr = face->clut;
            } else {
                POLY_FT3 *poly = &packets->textured.base[buffer];
                setPolyFT3(poly);
                setSemiTrans(poly, flags & 0x40);
                for (uint32 j = 0; j < 3; ++j) {
                    memcpy(&poly->p[j].uv, face->uv[j], 2);
                }
                poly->p[1].attr = face->page;
                poly->p[0].attr = face->clut;
                if (color) memcpy(&poly->rgbc, color, 3);
                else setRGB0(poly, 128, 128, 128);
            }
        }
    }
    return 0;
}


SHELL_MODEL *shell_create_model(const uint8 *data, uint32 bytes, const SHELL_TRANSFORM *parameters, uint32 flags, const uint8 *color, uint32 depth_bias)
{
    FUNCTION_MARKER(0x80051EF4, "SHELL.BIN");
    _Static_assert(sizeof(SHELL_FACE) == 36 && sizeof(SVECTOR) == 8 && sizeof(VECTOR) == 16, "GFX layout");
    _Static_assert(offsetof(SHELL_FACE, vertex) == 2 && offsetof(SHELL_FACE, normal) == 8 &&
        offsetof(SHELL_FACE, uv) == 14 && offsetof(SHELL_FACE, color) == 20 &&
        offsetof(SHELL_FACE, page) == 32 && offsetof(SHELL_FACE, clut) == 34, "GFX face");
    uint32 counts[5];
    if (bytes < 40 || ((uintptr)data & 3)) abort();
    memcpy(counts, data, sizeof(counts));
    uint32 vertices = counts[0], normals = counts[1], faces = counts[2], sequences = counts[4];
    uint64 base = 40 + 4ull * sequences + 8ull * vertices + 8ull * normals + 36ull * faces;
    if (!vertices || !sequences || base > bytes) abort();
    const uint32 *lengths = (const uint32 *)(data + 40);
    uint64 end = base;
    for (uint32 i = 0; i < sequences; ++i) {
        if (!lengths[i] || lengths[i] > (bytes - end) / (8ull * vertices)) abort();
        end += 8ull * vertices * lengths[i];
    }
    if (end != bytes) abort();
    SHELL_MODEL *model = calloc(1, sizeof(*model));
    if (!model) {
        shell_renderer.error = -3;
        return NULL;
    }
    model->type = flags & 63;
    model->draw_mode = 5;
    model->depth_bias = depth_bias;
    model->vertex_count = vertices;
    model->normal_count = normals;
    model->face_count = faces;
    model->vertices = (const SVECTOR *)(data + 40 + sequences * 4);
    model->normals = model->vertices + vertices;
    model->faces = (const SHELL_FACE *)(model->normals + normals);
    for (uint32 i = 0; i < faces; ++i) {
        for (uint32 j = 0; j < 3; ++j) {
            if ((uint32)model->faces[i].vertex[j] >= vertices || (uint32)model->faces[i].normal[j] >= normals) abort();
        }
    }
    if (color) memcpy(model->tint, color, 4);
    else memset(model->tint, 128, 3);
    model->lit = model->type == 1 || model->type == 3;
    if (parameters) model->transform = *parameters;
    else {
        SHELL_LIGHTING *lighting = &model->transform.lighting;
        lighting->light.m[0][2] = -4096;
        for (uint32 i = 0; i < 3; ++i) {
            lighting->color.m[i][0] = 4096;
            lighting->ambient[i] = 128;
        }
    }
    if ((sint32)shell_model_build_packets(model, flags, color) < 0) goto free_model;
    const SVECTOR *cursor = (const SVECTOR *)(data + base);
    for (uint32 i = 0; i < sequences; ++i) {
        SHELL_SEQUENCE *sequence = shell_append_sequence(model);
        if (!sequence) {
            shell_renderer.error = -7;
            goto release_buffers;
        }
        sequence->index = i;
        for (uint32 j = 0; j < lengths[i]; ++j) {
            SHELL_MODEL_FRAME *frame = shell_append_model_frame(sequence);
            if (!frame) {
                shell_renderer.error = -6;
                goto release_buffers;
            }
            frame->index = j;
            frame->vertices = cursor;
            cursor += vertices;
        }
    }
    SVECTOR minimum = model->first->first->vertices[0], maximum = minimum;
    for (SHELL_MODEL_FRAME *frame = model->first->first; frame; frame = frame->next) {
        for (uint32 i = 0; i < vertices; ++i) {
            const SVECTOR *v = &frame->vertices[i];
            if (v->vx < minimum.vx) minimum.vx = v->vx;
            if (v->vy < minimum.vy) minimum.vy = v->vy;
            if (v->vz < minimum.vz) minimum.vz = v->vz;
            if (v->vx > maximum.vx) maximum.vx = v->vx;
            if (v->vy > maximum.vy) maximum.vy = v->vy;
            if (v->vz > maximum.vz) maximum.vz = v->vz;
        }
    }
    for (uint32 i = 0; i < 8; ++i) {
        model->bounds[i].vx = ((i + 1) & 2) ? maximum.vx : minimum.vx;
        model->bounds[i].vy = (i & 4) ? maximum.vy : minimum.vy;
        model->bounds[i].vz = (i & 2) ? maximum.vz : minimum.vz;
    }
    model->frame_limit = 1;
    model->frame_step = 2;
    if (model->type - 5 < 2) {
        model->normal_uv = calloc(vertices, sizeof(*model->normal_uv));
        if (model->normal_uv) model->vertex_normals = calloc(vertices, sizeof(*model->vertex_normals));
        if (!model->vertex_normals) {
            shell_renderer.error = -3;
            goto release_buffers;
        }
        for (uint32 i = 0; i < vertices; ++i) {
            uint32 count = 0;
            VECTOR average = {0}, normalized = {0};
            for (uint32 j = 0; j < faces; ++j) {
                const SHELL_FACE *face = &model->faces[j];
                for (uint32 slot = 0; slot < 3; ++slot) {
                    if ((uint32)face->vertex[slot] != i) continue;
                    if (count == 64) {
                        shell_renderer.error = -10;
                        goto release_buffers;
                    }
                    const SVECTOR *normal = &model->normals[face->normal[0]];
                    average.vx += normal->vx;
                    average.vy += normal->vy;
                    average.vz += normal->vz;
                    ++count;
                }
            }
            if (!count) abort();
            average.vx /= (sint32)count;
            average.vy /= (sint32)count;
            average.vz /= (sint32)count;
            VectorNormal(&average, &normalized);
            model->vertex_normals[i].vx = (sint16)normalized.vx;
            model->vertex_normals[i].vy = (sint16)normalized.vy;
            model->vertex_normals[i].vz = (sint16)normalized.vz;
        }
    }
    return model;
release_buffers:
    free(model->vertex_normals);
    free(model->normal_uv);
    shell_clear_sequences(model);
    shell_resources.allocation_error = -2;
free_model:
    gpu_packet_free(model->packets);
    free(model);
    return NULL;
}

void shell_fade_in(void)
{
    FUNCTION_MARKER(0x8004DD9Cu, "SHELL.BIN");
    memset(shell_display.packets.fade, 0, sizeof(shell_display.packets.fade));
    screen_transition.fade = (SHELL_COLOR){
        .start = 0xFFFFFFu,
        .duration = screen_transition.duration
    };
    screen_transition.complete = 0;
    screen_transition.direction = 1;
    screen_transition.input_enabled = 0;
}



void title_menu_draw(SCREEN_STATE *screen)
{
    SHELL_GROUP *group = screen->layers[0];
    SHELL_IMAGE *image, *next;
    uint32 selected, variant, enabled;
    FUNCTION_MARKER(0x8005A1EC, "SHELL.BIN");
    image = shell_find_image(group, 3);
    selected = screen->selected->index;
    next = image->next;
    image->hidden = selected == 6;
    next->hidden = selected != 6;
    variant = title_menu.variant;
    if (variant == 1) {
        image = shell_find_image(group, 6);
        selected = screen->selected->index;
        image->hidden = selected != 2;
    } else if (variant == 2) {
        image = shell_find_image(group, 5);
        selected = screen->selected->index;
        next = image->next;
        image->hidden = selected == 5;
        next->hidden = selected != 5;
    } else {
        abort();
    }
    selected = screen->selected->index;
    enabled = selected < 2;
    for (SHELL_ANIM_ITEM *item = screen->animations.first; item; item = item->next) {
        item->animation->alternate = enabled;
    }
    shell_draw_screen(screen, 0);
}

void shell_draw_screen(SCREEN_STATE *screen, uint32 mode)
{
    uint32 delay;
    FUNCTION_MARKER(0x8004E1B8u, "SHELL.BIN");
    shell_draw_background(screen);
    shell_draw_groups(screen, mode);
    shell_draw_animations(screen);
    if (!screen_transition.complete) {
        screen_transition.input_delay = 8u; screen_transition.input_enabled = 0u;
    } else {
        delay = screen_transition.input_delay - 1u; screen_transition.input_delay = delay;
        if ((sint32)delay < 0) { screen_transition.input_enabled = 1u; screen_transition.input_delay = (uint32)-1; }
    }
    if ((sint32)screen->feedback_frames < 1 && !screen_transition.complete)
        screen_transition.complete = (uint8)shell_draw_fade();
}

uint32 shell_draw_background(SCREEN_STATE *screen)
{
    SHELL_IMAGE *item;
    SCREEN_STATE *state;
    FUNCTION_MARKER(0x8004BDB4u, "SHELL.BIN");
    if (!screen) return (uint32)-2;
    SHELL_GROUP *group = screen->layers[0];
    if (screen->layers[1]) shell_draw_foreground(screen);
    if (!group) return 1u;
    state = screen;
    if (state && state->movie.present) {
        return shell_play_movie(&state->movie) < 0 ? (uint32)-9 : 0;
    }
    for (item = group->first_image; item; item = item->next) {
        shell_draw_image(item, 1u);
    }
    for (SHELL_WIDGET *widget = group->first_widget; widget; widget = widget->next) {
        shell_draw_widget(widget);
    }
    return 0u;
}

void shell_step_color(SHELL_COLOR *color)
{
    FUNCTION_MARKER(0x8004D694, "SHELL.BIN");
    if ((sint32)color->duration <= 0) {
        color->current = color->start;
        return;
    }
    if (!color->count) {
        shell_begin_color(color, color->reverse ? color->end : color->start,
            color->reverse ? color->start : color->end);
        color->reverse = !color->reverse;
    }
    uint32 rgb = color->current & 0xFF000000u;
    for (uint32 i = 0; i < 3; ++i) {
        rgb |= ((color->value[i] >> 16) & 255u) << (8 * i);
        color->value[i] += color->delta[i];
    }
    color->current = rgb;
    if (++color->count == color->duration) color->count = 0;
}







void shell_apply_lighting(SHELL_TRANSFORM *parameters)
{
    MATRIX rotation = {0}, light = {0};
    uint8 red, green, blue;
    FUNCTION_MARKER(0x80063A3C, "SHELL.BIN");
    RotMatrix(&parameters->angles, &rotation);
    MulMatrix0(&parameters->lighting.light, &rotation, &light);
    SetLightMatrix(&light);
    SetColorMatrix(&parameters->lighting.color);
    red = parameters->lighting.ambient[0];
    green = parameters->lighting.ambient[1];
    blue = parameters->lighting.ambient[2];
    SetBackColor(red, green, blue);
}

void shell_apply_transform(SHELL_TRANSFORM *parameters)
{
    MATRIX *model, *camera;
    VECTOR negative = {0}, translated = {0}, result = {0};
    SHELL_CAMERA *state = &shell_renderer.camera;
    FUNCTION_MARKER(0x80063AA8, "SHELL.BIN");
    model = &parameters->rotation;
    RotMatrix(&parameters->angles, model);
    if (parameters->scaled) ScaleMatrix(model, &parameters->scale);
    camera = &state->view;
    RotMatrix(&state->rotation, camera);
    for (uint32 row = 0; row < 3; ++row) {
        state->row_sum[row] = (uint16)(camera->m[row][0] + camera->m[row][1] + camera->m[row][2]);
    }
    if (shell_display.widescreen) {
        sint32 divisor = (sint32)shell_display.divisor;
        for (uint32 column = 0; column < 3; ++column) {
            sint32 product = (sint32)(camera->m[1][column] * shell_display.multiplier);
            if (!divisor || (divisor == -1 && product == (-2147483647 - 1))) abort();
            camera->m[1][column] = (sint16)(product / divisor);
        }
    }
    negative.vx = (sint32)(0u - (uint32)state->position.vx);
    negative.vy = (sint32)(0u - (uint32)state->position.vy);
    negative.vz = (sint32)(0u - (uint32)state->position.vz);
    ApplyMatrixLV(camera, &negative, &translated);
    ApplyMatrixLV(camera, &parameters->position, &result);
    state->translation.vx = (sint32)((uint32)translated.vx + (uint32)result.vx);
    state->translation.vy = (sint32)((uint32)translated.vy + (uint32)result.vy);
    state->translation.vz = (sint32)((uint32)translated.vz + (uint32)result.vz);
    MulMatrix0(camera, model, camera);
    TransMatrix(camera, &state->translation);
    SetRotMatrix(camera);
    SetTransMatrix(camera);
}
