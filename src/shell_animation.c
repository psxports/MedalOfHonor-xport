#include <string.h>
#include "psx.h"
#include "batch.h"
#include "game_shell_signatures.h"
#include "xport_trace.h"
#include <stdlib.h>

SHELL_ANIM_ITEM *shell_append_animation_item(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x80048FB0, "SHELL.BIN");
    if (!screen)
    {
        shell_resources.element_error = -2;
        return NULL;
    }
    SHELL_ANIM_LIST *list = &screen->animations;
    shell_resources.arena_used += 0x94;
    SHELL_ANIM_ITEM *item = NULL;
    if ((sint32)shell_resources.arena_used < (sint32)shell_resources.arena_capacity)
        item = calloc(1, sizeof(*item));
    if (!item)
    {
        shell_resources.element_error = -3;
        return NULL;
    }
    item->owner = list;
    item->previous = list->last;
    if (list->last)
        list->last->next = item;
    else
        list->first = item;
    list->last = item;
    item->index = list->count++;
    return item;
}

SHELL_ANIMATION *shell_create_animation(SHELL_ANIM_ITEM *owner)
{
    FUNCTION_MARKER(0x8003BE58, "SHELL.BIN");
    shell_resources.arena_used += 0x70;
    SHELL_ANIMATION *animation = NULL;
    if ((sint32)shell_resources.arena_used < (sint32)shell_resources.arena_capacity)
        animation = calloc(1, sizeof(*animation));
    if (animation)
        animation->owner = owner;
    else
        shell_resources.element_error = -3;
    return animation;
}

SHELL_KEYFRAME *shell_append_animation_frame(SHELL_ANIMATION *animation, sint32 mode)
{
    FUNCTION_MARKER(0x8003BEE8, "SHELL.BIN");
    if (!animation)
    {
        shell_resources.frame_error = -2;
        return NULL;
    }
    if (mode < 0)
        mode = 0;
    if (mode > 1)
        mode = 1;
    if (mode)
        animation->allocate_vertices = 1;
    shell_resources.arena_used += 0x350;
    SHELL_KEYFRAME *frame = NULL;
    if ((sint32)shell_resources.arena_used < (sint32)shell_resources.arena_capacity)
        frame = calloc(1, sizeof(*frame));
    if (!frame)
    {
        shell_resources.frame_error = -3;
        return NULL;
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        frame->initial.vectors[0][axis] = 0x800000;
        frame->current.vectors[0][axis] = 0x800000;
    }
    frame->initial.projection[0] = shell_display.center_x << 16;
    frame->initial.projection[1] = shell_display.center_y << 16;
    frame->current.projection[0] = shell_display.center_x << 16;
    frame->current.projection[1] = shell_display.center_y << 16;
    frame->initial.projection[2] = frame->current.projection[2] = 0x10000000;
    frame->morph = mode;
    frame->previous = animation->last;
    if (animation->last)
        animation->last->next = frame;
    else
        animation->first = animation->current = frame;
    animation->last = frame;
    frame->index = animation->count++;
    frame->owner = animation;
    return frame;
}

void shell_animation_vector_step(const uint32 *first, const uint32 *second, sint32 duration, uint32 *output)
{
    float start[3], end[3], divisor, delta;
    uint32 axis, bits;
    FUNCTION_MARKER(0x8003C30C, "SHELL.BIN");
    for (axis = 0; axis < 3; ++axis)
    {
        start[axis] = __floatsisf((sint32)first[axis]);
    }
    for (axis = 0; axis < 3; ++axis)
    {
        end[axis] = __floatsisf((sint32)second[axis]);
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

void shell_animation_scalar_step(uint32 first, uint32 second, sint32 duration, uint32 *output)
{
    float delta, divisor;
    sint32 difference;
    FUNCTION_MARKER(0x8003C448, "SHELL.BIN");
    if (duration < 1)
    {
        *output = 0;
        return;
    }
    difference = second - first;
    delta = __floatsisf(difference);
    divisor = __floatsisf(duration);
    delta = __divsf3(delta, divisor);
    *output = __fixsfsi(delta);
}

void shell_select_sequence(SHELL_MODEL *model, sint32 index)
{
    if (index > (sint32)(model->sequence_count - 1)) return;
    SHELL_SEQUENCE *sequence = model->first;
    for (sint32 i = 0; i < index; ++i) {
        sequence = sequence->next;
    }
    model->current = sequence;
    model->wrapped = 0;
    model->frame_time = model->frame_start;
    sequence->current = sequence->first;
}

static void shell_begin_morph(SHELL_ANIMATION *animation, SHELL_MODEL *model)
{
    SHELL_KEYFRAME *frame = animation->current;
    SHELL_KEYFRAME *next = frame->next ? frame->next : animation->first;
    SHELL_SEQUENCE *sequence = animation->owner->model->first;
    while (sequence && sequence->index != next->sequence) {
        sequence = sequence->next;
    }
    if (!sequence || animation->capacity < model->vertex_count) abort();
    const SVECTOR *target = sequence->first->vertices;
    uint32 shift = frame->vertex_shift & 31;
    for (uint32 i = 0; i < model->vertex_count; ++i) {
        sint16 start[3], end[3];
        memcpy(start, &model->vertices[i], sizeof(start));
        memcpy(end, &target[i], sizeof(end));
        for (uint32 axis = 0; axis < 3; ++axis) {
            uint32 value = (uint32)start[axis] << 16;
            sint32 difference = (sint32)(((uint32)end[axis] << 16) - value);
            animation->accumulators[i][axis] = value;
            animation->steps[i][axis] = (uint32)(difference >> shift);
        }
    }
    memcpy(animation->vertices, model->vertices, model->vertex_count * sizeof(SVECTOR));
}

sint32 shell_prepare_animation(SHELL_ANIMATION *animation)
{
    SHELL_MODEL *model;
    uint32 axis;
    SHELL_KEYFRAME *frame, *next, *tail;
    uint32 first_value, second_value;
    sint32 duration;
    FUNCTION_MARKER(0x8003C110, "SHELL.BIN");
    if (!animation)
        return -2;
    model = animation->owner->model;
    if (!model)
        return -5;
    frame = animation->first;
    tail = animation->last;
    if (frame == tail)
        return -6;
    if (animation->allocate_vertices)
    {
        uint32 count = model->vertex_count;
        animation->vertices = calloc(count, sizeof(*animation->vertices));
        animation->accumulators = calloc(count, sizeof(*animation->accumulators));
        animation->steps = calloc(count, sizeof(*animation->steps));
        if (!animation->vertices || !animation->accumulators || !animation->steps) abort();
        animation->capacity = count;
        animation->allocate_vertices = 0;
    }
    for (frame = animation->first; frame; frame = frame->next)
    {
        next = frame->next;
        if (!next)
            next = animation->first;
        for (axis = 0; axis < 16; ++axis)
        {
            shell_animation_vector_step(frame->initial.vectors[axis], next->initial.vectors[axis], (sint32)frame->duration, frame->step.vectors[axis]);
        }
        for (axis = 0; axis < 3; ++axis)
        {
            first_value = frame->initial.projection[axis];
            second_value = next->initial.projection[axis];
            duration = (sint32)frame->duration;
            shell_animation_scalar_step(first_value, second_value, duration, &frame->step.projection[axis]);
        }
    }
    animation->prepared = 1;
    frame = animation->current;
    model = animation->owner->model;
    shell_select_sequence(model, (sint32)frame->sequence);
    return 0;
}

void shell_apply_animation_pose(SHELL_MODEL *model, const SHELL_POSE *pose, uint32 alternate)
{
    uint32 axis, row, column, bank = alternate ? 7u : 0u;
    sint32 offset_x, offset_y, shade;
    FUNCTION_MARKER(0x8003CCECu, "SHELL.BIN");
    SHELL_TRANSFORM *transform = &model->transform;
    transform->position.vx = (sint16)(pose->vectors[14][0] >> 16);
    transform->position.vy = (sint16)(pose->vectors[14][1] >> 16);
    transform->position.vz = (sint16)(pose->vectors[14][2] >> 16);
    transform->angles.vx = (sint16)(pose->vectors[15][0] >> 16);
    transform->angles.vy = (sint16)(pose->vectors[15][1] >> 16);
    transform->angles.vz = (sint16)(pose->vectors[15][2] >> 16);
    offset_x = (sint16)(pose->projection[0] >> 16);
    offset_y = (sint16)(pose->projection[1] >> 16);
    SetGeomOffset(offset_x, offset_y);
    transform->scaled = 1;
    shade = (sint16)(pose->projection[2] >> 16);
    transform->scale.vz = transform->scale.vy = transform->scale.vx = shade;
    for (axis = 0u; axis < 3u; ++axis)
    {
        transform->lighting.ambient[axis] = (uint8)(pose->vectors[bank][axis] >> 16);
    }
    for (row = 0u; row < 3u; ++row)
    {
        for (column = 0u; column < 3u; ++column)
        {
            transform->lighting.light.m[row][column] = (sint16)(0u - (uint32)(sint16)(pose->vectors[bank + 1 + row][column] >> 16));
        }
    }
    for (row = 0u; row < 3u; ++row)
    {
        for (column = 0u; column < 3u; ++column)
        {
            transform->lighting.color.m[column][row] = (sint16)(pose->vectors[bank + 4 + row][column] >> 16);
        }
    }
}

sint32 shell_advance_animation(SHELL_ANIMATION *animation, SHELL_ANIMATION_EVENT on_event)
{
    SHELL_KEYFRAME *frame, *next;
    SHELL_MODEL *model;
    FUNCTION_MARKER(0x8003C4AC, "SHELL.BIN");
    if (!animation)
        return -2;
    model = animation->owner->model;
    if (!model)
        return -5;
    if (!animation->prepared)
        return -7;
    uint8 scaled = model->transform.scaled;
    VECTOR saved = model->transform.scale;
    frame = animation->current;
    shell_apply_animation_pose(model, &frame->current, animation->alternate);
    if ((sint32)frame->duration < (sint32)++frame->elapsed) {
        frame->elapsed = 0;
        frame->current = frame->initial;
        next = frame->next;
        animation->current = next ? next : animation->first;
        frame = animation->current;
        shell_select_sequence(model, (sint32)frame->sequence);
        if (on_event) {
            sint32 event = (sint32)frame->event;
            if (event > 0) on_event(event);
        }
        frame = animation->current;
        if (frame->morph == 1) shell_begin_morph(animation, model);
    } else {
        for (uint32 row = 0; row < 16; ++row) {
            for (uint32 axis = 0; axis < 3; ++axis) {
                frame->current.vectors[row][axis] += frame->step.vectors[row][axis];
            }
        }
        for (uint32 axis = 0; axis < 3; ++axis) {
            frame->current.projection[axis] += frame->step.projection[axis];
        }
        if (frame->morph == 1) {
            if (animation->capacity < model->vertex_count) abort();
            for (uint32 i = 0; i < model->vertex_count; ++i) {
                uint32 *v = animation->accumulators[i];
                for (uint32 axis = 0; axis < 3; ++axis) {
                    v[axis] += animation->steps[i][axis];
                }
                animation->vertices[i].vx = (sint16)(v[0] >> 16);
                animation->vertices[i].vy = (sint16)(v[1] >> 16);
                animation->vertices[i].vz = (sint16)(v[2] >> 16);
            }
        }
    }
    model->morph = frame->morph == 1;
    if (model->morph) model->morph_vertices = animation->vertices;
    if (model->type - 5 < 2)
        shell_update_normal_uv(model, (animation->owner->flags & 63) == 6 ? animation->owner->second_texture : animation->owner->texture);
    if (model->type == 1 || model->type == 3 || model->type == 4)
        shell_apply_lighting(&model->transform);
    shell_apply_transform(&model->transform);
    shell_draw_model(model, 1);
    SetGeomOffset((sint32)shell_display.center_x, (sint32)shell_display.center_y);
    model->transform.scaled = scaled;
    model->transform.scale = saved;
    return 0;
}

sint32 shell_skip_animation_frame(SHELL_ANIMATION *animation)
{
    SHELL_KEYFRAME *frame, *next;
    SHELL_MODEL *model;
    FUNCTION_MARKER(0x8003CA30u, "SHELL.BIN");
    if (!animation)
        return -2;
    model = animation->owner->model;
    if (!model)
        return -5;
    if (!animation->prepared)
        return -7;
    frame = animation->current;
    frame->elapsed = 0u;
    frame = animation->current;
    frame->current = frame->initial;
    next = animation->current->next;
    animation->current = next;
    if (!next)
        animation->current = animation->first;
    frame = animation->current;
    shell_select_sequence(model, (sint32)frame->sequence);
    if (frame->morph == 1) shell_begin_morph(animation, model);
    return 0;
}

uint32 shell_release_animation_assets(SCREEN_STATE *screen)
{
    SHELL_ANIM_ITEM *animation;
    SHELL_MODEL *resource;
    FUNCTION_MARKER(0x8004B894u, "SHELL.BIN");
    if (!screen)
        return (uint32)-2;
    animation = screen->animations.first;
    if (!animation)
        return 2u;
    do
    {
        SHELL_TEXTURE_LIST *texture = animation->texture;
        if (texture)
        {
            if (shell_release_textures(texture) < 0)
                return (uint32)-4;
            animation->texture = 0u;
        }
        texture = animation->second_texture;
        if (texture)
        {
            if (shell_release_textures(texture) < 0)
                return (uint32)-4;
            animation->second_texture = 0u;
        }
        resource = animation->model;
        if (resource)
        {
            if ((sint32)shell_release_model(resource) < 0)
                return (uint32)-4;
            animation->model = 0u;
        }
        resource = animation->copy;
        if (resource)
        {
            if ((sint32)shell_release_model(resource) < 0)
                return (uint32)-4;
            animation->copy = 0u;
        }
        animation = animation->next;
    } while (animation);
    return 0u;
}

sint32 shell_remove_animation_frame(SHELL_KEYFRAME *frame)
{
    FUNCTION_MARKER(0x8003C028, "SHELL.BIN");
    if (!frame)
        return -2;
    SHELL_ANIMATION *owner = frame->owner;
    if (frame->next)
        frame->next->previous = frame->previous;
    if (frame->previous)
        frame->previous->next = frame->next;
    if (owner->first == frame)
        owner->first = frame->next;
    if (owner->last == frame)
        owner->last = frame->previous;
    if (owner->current == frame)
        owner->current = NULL;
    free(frame);
    --owner->count;
    return 0;
}

sint32 shell_destroy_animation(SHELL_ANIMATION *animation)
{
    FUNCTION_MARKER(0x8003BE8C, "SHELL.BIN");
    if (!animation)
        return -2;
    while (animation->first)
    {
        if (shell_remove_animation_frame(animation->first) < 0)
            return -4;
    }
    free(animation->vertices);
    free(animation->accumulators);
    free(animation->steps);
    free(animation);
    return 0;
}

uint32 shell_remove_animation_item(SHELL_ANIM_ITEM *item)
{
    FUNCTION_MARKER(0x800498E8u, "SHELL.BIN");
    if (!item)
        return (uint32)-2;
    SHELL_ANIM_LIST *owner = item->owner;
    if (item->texture)
    {
        if (shell_release_textures(item->texture) < 0)
            return (uint32)-4;
        item->texture = 0;
    }
    if (item->second_texture)
    {
        if (shell_release_textures(item->second_texture) < 0)
            return (uint32)-4;
        item->second_texture = 0;
    }
    if (item->model)
    {
        if ((sint32)shell_release_model(item->model) < 0)
            return (uint32)-4;
        item->model = 0;
    }
    if (item->animation && shell_destroy_animation(item->animation) < 0)
        return (uint32)-4;
    if (item->next)
        item->next->previous = item->previous;
    if (item->previous)
        item->previous->next = item->next;
    if (owner->first == item)
        owner->first = item->next;
    if (owner->last == item)
        owner->last = item->previous;
    free(item);
    --owner->count;
    return 0;
}
