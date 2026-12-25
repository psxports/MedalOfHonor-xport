#include <string.h>
#include "psx.h"
#include "batch.h"
#include "game_shell_signatures.h"
#include "xport_trace.h"
#include <stdlib.h>

void shell_expand_lighting(const SHELL_LIGHTING *source, SHELL_LIGHT_VALUES *destination);
void shell_pack_lighting(const SHELL_LIGHT_VALUES *source, SHELL_LIGHTING *destination);

uint32 shell_step_lighting(SHELL_MODEL *model)
{
    FUNCTION_MARKER(0x80053418u, "SHELL.BIN");
    if (!model) return (uint32)-2;
    SHELL_LIGHT_ANIMATION *state = &model->lighting;
    if ((sint32)state->duration <= 0) return (uint32)-8;
    if (!state->enabled) return 2;
    if (!state->mode) return 3;
    if ((sint32)state->counter < 0) return (uint32)-8;
    if (!state->counter) {
        if (state->mode != 2) return 0;
        const SHELL_LIGHTING *first = state->reverse ? &state->second : &state->first;
        const SHELL_LIGHTING *second = state->reverse ? &state->first : &state->second;
        shell_lighting_delta(state, first, second);
        shell_expand_lighting(first, &state->values);
        state->reverse = !state->reverse;
    }
    shell_pack_lighting(&state->values, &state->current);
    model->transform.lighting = state->current;
    memcpy(model->tint, state->current.tint, 4);
    if (++state->counter == state->duration) state->counter = 0;
    for (uint32 row = 0; row < 3; ++row) {
        for (uint32 axis = 0; axis < 3; ++axis) {
            state->values.light[row][axis] += state->delta.light[row][axis];
            state->values.color[row][axis] += state->delta.color[row][axis];
        }
    }
    for (uint32 row = 0; row < 2; ++row) {
        for (uint32 axis = 0; axis < 3; ++axis) {
            state->values.rgb[row][axis] += state->delta.rgb[row][axis];
        }
    }
    return 0;
}

void shell_expand_lighting(const SHELL_LIGHTING *source, SHELL_LIGHT_VALUES *destination)
{
    FUNCTION_MARKER(0x80053798u, "SHELL.BIN");
    for (uint32 row = 0; row < 3; ++row) {
        for (uint32 axis = 0; axis < 3; ++axis) {
            destination->light[row][axis] = (uint32)source->light.m[row][axis] << 4;
            destination->color[row][axis] = (uint32)source->color.m[axis][row] << 4;
        }
    }
    for (uint32 row = 0; row < 2; ++row) {
        for (uint32 axis = 0; axis < 3; ++axis) {
            destination->rgb[row][axis] = (uint32)source->ambient[axis] << 16;
        }
    }
}

void shell_pack_lighting(const SHELL_LIGHT_VALUES *source, SHELL_LIGHTING *destination)
{
    FUNCTION_MARKER(0x800538C4u, "SHELL.BIN");
    for (uint32 row = 0; row < 3; ++row) {
        for (uint32 axis = 0; axis < 3; ++axis) {
            destination->light.m[row][axis] = (sint16)((sint32)source->light[row][axis] >> 4);
            destination->color.m[axis][row] = (sint16)((sint32)source->color[row][axis] >> 4);
        }
    }
    for (uint32 axis = 0; axis < 3; ++axis) {
        destination->ambient[axis] = destination->tint[axis] = (uint8)(source->rgb[0][axis] >> 16);
    }
}

void shell_vector_delta(const uint32 first[3], const uint32 second[3], sint32 duration, uint32 output[3])
{
    uint32 start[3], end[3], axis, divisor, delta;
    FUNCTION_MARKER(0x80063CF4u, "SHELL.BIN");
    for (axis = 0; axis < 3; ++axis) {
        start[axis] = psx_float_bits(__floatsisf((sint32)first[axis]));
    }
    for (axis = 0; axis < 3; ++axis) {
        end[axis] = psx_float_bits(__floatsisf((sint32)second[axis]));
    }
    if (duration < 1) {
        for (axis = 0; axis < 3; ++axis) {
            output[axis] = 0;
        }
        return;
    }
    delta = subtract_float_bits(end[0], start[0]);
    divisor = psx_float_bits(__floatsisf(duration));
    for (axis = 0; axis < 3; ++axis) {
        if (axis != 0)
            delta = subtract_float_bits(end[axis], start[axis]);
        delta = psx_float_bits(__divsf3(psx_float_value(delta), psx_float_value(divisor)));
        output[axis] = (uint32)__fixsfsi(psx_float_value(delta));
    }
}

void shell_lighting_delta(SHELL_LIGHT_ANIMATION *parameters, const SHELL_LIGHTING *first, const SHELL_LIGHTING *second)
{
    FUNCTION_MARKER(0x800539F4, "SHELL.BIN");
    uint32 row, axis, start[3], end[3], *output;
    sint32 duration = (sint32)parameters->duration;
    for (row = 0; row < 3; ++row) {
        for (axis = 0; axis < 3; ++axis) {
            start[axis] = (uint32)first->light.m[row][axis] << 4;
        }
        for (axis = 0; axis < 3; ++axis) {
            end[axis] = (uint32)second->light.m[row][axis] << 4;
        }
        output = parameters->delta.light[row];
        /* legacy repair: the original fourth private output word has no producer */
        output[3] = 0;
        shell_vector_delta(start, end, duration, output);
        for (axis = 0; axis < 3; ++axis) {
            start[axis] = (uint32)first->color.m[axis][row] << 4;
        }
        for (axis = 0; axis < 3; ++axis) {
            end[axis] = (uint32)second->color.m[axis][row] << 4;
        }
        output = parameters->delta.color[row];
        output[3] = 0;
        shell_vector_delta(start, end, duration, output);
    }
    for (row = 0; row < 2; ++row) {
        for (axis = 0; axis < 3; ++axis) {
            start[axis] = first->ambient[axis] << 16;
        }
        for (axis = 0; axis < 3; ++axis) {
            end[axis] = second->ambient[axis] << 16;
        }
        output = parameters->delta.rgb[row];
        output[3] = 0;
        shell_vector_delta(start, end, duration, output);
    }
}

uint32 title_menu_input(SCREEN_STATE *screen)
{
    uint32 enabled, count, first_button, second_button = 0, pressed, selected;
    FUNCTION_MARKER(0x8005A430, "SHELL.BIN");
    enabled = screen_transition.input_enabled;
    if (!enabled) return 0;
    if (title_menu.waiting_for_voice) return 0;
    count = title_menu.idle_frames;
    if ((sint32)count <= 0) {
        title_menu.demo_requested = 1;
        return 10;
    }
    title_menu.idle_frames = count - 1;
    first_button = shell_consume_button(22) & 255;
    pressed = first_button;
    if (!pressed) {
        second_button = shell_consume_button(24) & 255;
        pressed = second_button;
    }
    if (!pressed) pressed = shell_consume_button(30) & 255;
    if (!pressed) pressed = shell_consume_button(32) & 255;
    if (pressed) {
        title_menu.idle_frames = 960;
        if (first_button || second_button) return 2;
        selected = screen->selected->index;
        if (selected >= 2) return 2;
        shell_play_sample(23);
        return 0;
    }
    if ((shell_consume_button(2) & 255) || (shell_consume_button(14) & 255)) {
        title_menu.idle_frames = 960;
        shell_play_sample(5);
        return 3;
    }
    if ((shell_consume_button(3) & 255) || (shell_consume_button(15) & 255)) {
        title_menu.idle_frames = 960;
        shell_play_sample(5);
        return 4;
    }
    return 0;
}

uint32 shell_release_group_assets(SCREEN_STATE *screen)
{
    SHELL_GROUP *group;
    SHELL_IMAGE *image;
    SHELL_TEXTURE_LIST *texture;
    SHELL_MODEL *model;
    SHELL_WIDGET *widget;
    FUNCTION_MARKER(0x8004C328u, "SHELL.BIN");
    if (!screen) return (uint32)-2;
    for (group = screen->first_group; group; group = group->next) {
        image = group->single_image;
        if (image) {
            texture = image->texture;
            if (texture) {
                if (shell_release_textures(texture) < 0) return (uint32)-4;
                image->texture = 0;
            }
        }
        widget = group->single_widget;
        if (widget) {
            model = widget->model;
            if (model) {
                if ((sint32)shell_release_model(model) < 0) return (uint32)-4;
                group->single_widget->model = 0u;
            }
            widget = group->single_widget;
            texture = widget->texture;
            if (texture) {
                if (shell_release_textures(texture) < 0) return (uint32)-4;
                group->single_widget->texture = 0u;
            }
            widget = group->single_widget;
            texture = widget->second_texture;
            if (texture) {
                if (shell_release_textures(texture) < 0) return (uint32)-4;
                group->single_widget->second_texture = 0u;
            }
        }
        for (image = group->first_image; image; image = image->next) {
            texture = image->texture;
            if (texture) {
                if (shell_release_textures(texture) < 0) return (uint32)-4;
                image->texture = 0u;
            }
        }
        for (widget = group->first_widget; widget; widget = widget->next) {
            model = widget->model;
            if (model) {
                if ((sint32)shell_release_model(model) < 0) return (uint32)-4;
                widget->model = 0u;
            }
            texture = widget->texture;
            if (texture) {
                if (shell_release_textures(texture) < 0) return (uint32)-4;
                widget->texture = 0u;
            }
            texture = widget->second_texture;
            if (texture) {
                if (shell_release_textures(texture) < 0) return (uint32)-4;
                widget->second_texture = 0u;
            }
        }
    }
    return 0u;
}

uint32 shell_clear_sequences(SHELL_MODEL *model);

uint32 shell_release_model(SHELL_MODEL *model)
{
    FUNCTION_MARKER(0x80053358u, "SHELL.BIN");
    if ((sint32)shell_clear_sequences(model) < 0) return (uint32)-4;
    shell_resources.allocation_error = -2;
    free(model->normal_uv);
    free(model->vertex_normals);
    /* the leave callback can precede the last draw of this ordering table */
    SHELL_MODEL_PACKETS *packets = model->packets;
    *model = (SHELL_MODEL){.packets = packets, .next_release = shell_display.retired_models};
    shell_display.retired_models = model;
    return 0;
}

uint32 shell_remove_model_frame(SHELL_MODEL_FRAME *frame)
{
    FUNCTION_MARKER(0x80053070u, "SHELL.BIN");
    SHELL_SEQUENCE *sequence = frame->owner;
    if (frame->next) frame->next->previous = frame->previous;
    if (frame->previous) frame->previous->next = frame->next;
    if (sequence->first == frame) sequence->first = frame->next;
    if (sequence->last == frame) sequence->last = frame->previous;
    free(frame);
    --sequence->count;
    return 0;
}

uint32 shell_clear_model_frames(SHELL_SEQUENCE *sequence)
{
    FUNCTION_MARKER(0x800532D0u, "SHELL.BIN");
    while (sequence->first) {
        if ((sint32)shell_remove_model_frame(sequence->first) < 0) return (uint32)-4;
    }
    return 0;
}

uint32 shell_remove_sequence(SHELL_SEQUENCE *sequence)
{
    FUNCTION_MARKER(0x800531D8u, "SHELL.BIN");
    SHELL_MODEL *model = sequence->owner;
    shell_clear_model_frames(sequence);
    if (sequence->next) sequence->next->previous = sequence->previous;
    if (sequence->previous) sequence->previous->next = sequence->next;
    if (model->first == sequence) model->first = sequence->next;
    if (model->last == sequence) model->last = sequence->previous;
    free(sequence);
    --model->sequence_count;
    return 0;
}

uint32 shell_clear_sequences(SHELL_MODEL *model)
{
    FUNCTION_MARKER(0x80053314u, "SHELL.BIN");
    while (model->first) {
        if ((sint32)shell_remove_sequence(model->first) < 0) return (uint32)-4;
    }
    return 0;
}

void briefing_leave(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x8003F014u, "SHELL.BIN");
    shell_release_screen_resources(screen);
}

void briefing_event(SCREEN_STATE *screen, uint32 result)
{
    SHELL_GROUP *group;
    SCREEN_STATE *target;
    uint32 enabled;
    FUNCTION_MARKER(0x8003F6ECu, "SHELL.BIN");
    enabled = screen_transition.complete;
    if (!enabled) return;
    if (screen_transition.direction == 2u) {
        screen->leave = 1;
        if (!screen->launch_mission) {
            target = screen->selected->target;
            if (target) { shell_screens.active = target; return; }
        }
        shell_screens.exit_requested = 1;
        return;
    }
    if (result == 6u) { shell_fade_out(); return; }
    if (result == 3u) {
        group = screen->selected;
        if (!group->next) {
            screen->launch_mission = 1;
            shell_fade_out();
            return;
        }
        shell_move_selection(screen, 1);
    }
    if (result == 2u) {
        screen->launch_mission = 1;
        shell_fade_out();
        return;
    }
    if (result == 4u && screen->selected->next) {
        shell_play_sample(5);
        shell_move_selection(screen, 1);
    }
    if (result != 5u || !screen->selected->previous) return;
    shell_play_sample(5);
    shell_move_selection(screen, 0);
}

uint32 shell_release_shared_archive(void)
{
    FUNCTION_MARKER(0x8005F5E4u, "SHELL.BIN");
    if (!shell_resources.shared.file) return (uint32)-2;
    free(shell_resources.shared.file);
    shell_resources.shared = (SHELL_DIRECTORY){0};
    return 0;
}

uint32 shell_destroy_screen(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x80049324u, "SHELL.BIN");
    if (!screen) return (uint32)-2;
    if (screen->callbacks && screen->callbacks->release)
        screen->callbacks->release(screen);
    if ((sint32)shell_release_group_assets(screen) < 0) return (uint32)-4;
    while (screen->first_group) {
        if ((sint32)shell_remove_group(screen->first_group) < 0) return (uint32)-4;
    }
    while (screen->animations.first) {
        if ((sint32)shell_remove_animation_item(screen->animations.first) < 0) return (uint32)-4;
    }
    for (uint32 layer = 0; layer < 2; ++layer) {
        SHELL_GROUP *group = screen->layers[layer];
        if (!group) continue;
        while (group->first_item) {
            if (shell_remove_group_item(group, group->first_item) < 0) return (uint32)-4;
        }
        while (group->first_image) {
            if ((sint32)shell_remove_image(group, group->first_image) < 0) return (uint32)-4;
        }
        if (!layer && screen->movie.present && shell_release_movie(screen) < 0) return (uint32)-4;
        while (group->first_widget) {
            if ((sint32)shell_remove_widget(group, group->first_widget) < 0) return (uint32)-4;
        }
        free(group->single_item);
        free(group);
        screen->layers[layer] = NULL;
    }
    if (screen->next) screen->next->previous = screen->previous;
    if (screen->previous) screen->previous->next = screen->next;
    if (shell_screens.first == screen) shell_screens.first = screen->next;
    if (shell_screens.last == screen) shell_screens.last = screen->previous;
    if (shell_screens.active == screen) shell_screens.active = NULL;
    *screen = (SCREEN_STATE){0};
    --shell_screens.count;
    return 0;
}

uint32 shell_destroy_screens(void)
{
    SCREEN_STATE *screen;
    FUNCTION_MARKER(0x800492D0u, "SHELL.BIN");
    if (!shell_screens.first) return 0;
    do {
        screen = shell_screens.first;
        if ((sint32)shell_destroy_screen(screen) < 0) return (uint32)-4;
    } while (shell_screens.first);
    return 0u;
}

sint32 shell_remove_group_item(SHELL_GROUP *owner, SHELL_GROUP_ITEM *node)
{
    FUNCTION_MARKER(0x80049A6C, "SHELL.BIN");
    if (!node) return -2;
    if (node->next) node->next->previous = node->previous;
    if (node->previous) node->previous->next = node->next;
    if (owner->first_item == node) owner->first_item = node->next;
    if (owner->last_item == node) owner->last_item = node->previous;
    free(node);
    --owner->item_count;
    return 0;
}

uint32 shell_remove_image(SHELL_GROUP *owner, SHELL_IMAGE *node)
{
    FUNCTION_MARKER(0x80049B54u, "SHELL.BIN");
    if (!node) return (uint32)-2;
    if (node->texture) shell_release_textures(node->texture);
    if (node->next) node->next->previous = node->previous;
    if (node->previous) node->previous->next = node->next;
    if (owner->first_image == node) owner->first_image = node->next;
    if (owner->last_image == node) owner->last_image = node->previous;
    free(node);
    --owner->image_count;
    return 0u;
}

sint32 shell_release_movie(SCREEN_STATE *screen)
{
    SCREEN_STATE *state;
    FUNCTION_MARKER(0x80049DA8, "SHELL.BIN");
    if (!screen) return -2;
    state = screen;
    if (!state || !state->movie.present) return -2;
    state->movie = (SHELL_MOVIE){0};
    return 0;
}

uint32 shell_remove_widget(SHELL_GROUP *owner, SHELL_WIDGET *node)
{
    FUNCTION_MARKER(0x80049C60u, "SHELL.BIN");
    if (!node) return (uint32)-2;
    if (node->model) shell_release_model(node->model);
    if (node->texture) shell_release_textures(node->texture);
    if (node->second_texture) shell_release_textures(node->second_texture);
    if (node->next) node->next->previous = node->previous;
    if (node->previous) node->previous->next = node->next;
    if (owner->first_widget == node) owner->first_widget = node->next;
    if (owner->last_widget == node) owner->last_widget = node->previous;
    if (owner->widget == node) owner->widget = NULL;
    free(node);
    --owner->widget_count;
    return 0;
}
