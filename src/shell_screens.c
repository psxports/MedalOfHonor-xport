#include "shell_screens.h"

#include <stdlib.h>
#include <string.h>

#include "diagnostics.h"
#include "shell_archive.h"
#include "shell_callbacks.h"
#include "shell_models.h"
#include "shell_render.h"
#include "shell_session.h"
#include "shell_video.h"

static sint32 shell_release_grp_assets(SCREEN_STATE *scr);
static sint32 shell_remove_grp_item(SHELL_GROUP *owner, SHELL_GROUP_ITEM *node);
static sint32 shell_remove_image(SHELL_GROUP *owner, SHELL_IMAGE *node);
static sint32 shell_release_movie(SCREEN_STATE *scr);
static sint32 shell_remove_widget(SHELL_GROUP *owner, SHELL_WIDGET *node);
static sint32 shell_load_groups(SCREEN_STATE *scr, const SHELL_DIRECTORY *primary, const SHELL_DIRECTORY *secondary);
static sint32 shell_load_animations(SCREEN_STATE *scr, const SHELL_DIRECTORY *primary, const SHELL_DIRECTORY *secondary);

void shell_release_scr_res(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x8004E16C, "SHELL.BIN");
    scr_transition.input_enabled = 0;
    shell_release_anim_assets(scr);
    shell_release_grp_assets(scr);
    shell_release_layer_assets(scr);
    SCREEN_STATE *phases = scr;
    phases->enter = 1;
    phases->leave = 0;
}

static sint32 shell_remove_grp_children(SHELL_GROUP *grp)
{
    while (grp->first_item)
    {
        if (shell_remove_grp_item(grp, grp->first_item) < 0)
            return -4;
    }
    while (grp->first_image)
    {
        if (shell_remove_image(grp, grp->first_image) < 0)
            return -4;
    }
    while (grp->first_widget)
    {
        if (shell_remove_widget(grp, grp->first_widget) < 0)
            return -4;
    }
    return 0;
}

static sint32 shell_remove_grp(SHELL_GROUP *grp)
{
    FUNCTION_MARKER(0x800496A0, "SHELL.BIN");
    if (!grp)
        return -2;
    SCREEN_STATE *group_owner = grp->owner;
    if (shell_remove_grp_children(grp) < 0)
        return -4;
    SHELL_IMAGE *image = grp->single_image;
    if (image)
    {
        SHELL_TEXTURE_LIST *tex = image->tex;
        if (tex)
            shell_release_textures(tex);
        free(image);
    }
    SHELL_WIDGET *widget = grp->single_widget;
    if (widget)
    {
        SHELL_MODEL *model = widget->model;
        if (model)
            shell_release_model(model);
        SHELL_TEXTURE_LIST *tex = widget->tex;
        if (tex)
            shell_release_textures(tex);
        tex = widget->tex1;
        if (tex)
            shell_release_textures(tex);
        free(widget);
    }
    if (grp->next)
        grp->next->prev = grp->prev;
    if (grp->prev)
        grp->prev->next = grp->next;
    if (group_owner->first_grp == grp)
        group_owner->first_grp = grp->next;
    if (group_owner->last_grp == grp)
        group_owner->last_grp = grp->prev;
    if (group_owner->sel == grp)
        group_owner->sel = NULL;
    if (group_owner->title_selection == grp)
        group_owner->title_selection = NULL;
    free(grp->single_item);
    free(grp);
    --group_owner->grp_count;
    return 0;
}

static sint32 shell_release_grp_assets(SCREEN_STATE *scr)
{
    SHELL_GROUP *grp;
    SHELL_IMAGE *image;
    SHELL_TEXTURE_LIST *tex;
    SHELL_MODEL *model;
    SHELL_WIDGET *widget;
    FUNCTION_MARKER(0x8004C328, "SHELL.BIN");
    if (!scr)
        return -2;
    for (grp = scr->first_grp; grp; grp = grp->next)
    {
        image = grp->single_image;
        if (image)
        {
            tex = image->tex;
            if (tex)
            {
                if (shell_release_textures(tex) < 0)
                    return -4;
                image->tex = 0;
            }
        }
        widget = grp->single_widget;
        if (widget)
        {
            model = widget->model;
            if (model)
            {
                if (shell_release_model(model) < 0)
                    return -4;
                grp->single_widget->model = 0;
            }
            tex = grp->single_widget->tex;
            if (tex)
            {
                if (shell_release_textures(tex) < 0)
                    return -4;
                grp->single_widget->tex = 0;
            }
            tex = grp->single_widget->tex1;
            if (tex)
            {
                if (shell_release_textures(tex) < 0)
                    return -4;
                grp->single_widget->tex1 = 0;
            }
        }
        for (image = grp->first_image; image; image = image->next)
        {
            tex = image->tex;
            if (tex)
            {
                if (shell_release_textures(tex) < 0)
                    return -4;
                image->tex = 0;
            }
        }
        for (widget = grp->first_widget; widget; widget = widget->next)
        {
            model = widget->model;
            if (model)
            {
                if (shell_release_model(model) < 0)
                    return -4;
                widget->model = 0;
            }
            tex = widget->tex;
            if (tex)
            {
                if (shell_release_textures(tex) < 0)
                    return -4;
                widget->tex = 0;
            }
            tex = widget->tex1;
            if (tex)
            {
                if (shell_release_textures(tex) < 0)
                    return -4;
                widget->tex1 = 0;
            }
        }
    }
    return 0;
}

static sint32 shell_destroy_scr(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80049324, "SHELL.BIN");
    if (!scr)
        return -2;
    if (scr->callbacks && scr->callbacks->release)
        scr->callbacks->release(scr);
    if (shell_release_grp_assets(scr) < 0)
        return -4;
    while (scr->first_grp)
    {
        if (shell_remove_grp(scr->first_grp) < 0)
            return -4;
    }
    while (scr->anims.first)
    {
        if (shell_remove_anim_item(scr->anims.first) < 0)
            return -4;
    }
    for (uint32 layer = 0; layer < 2; ++layer)
    {
        SHELL_GROUP *grp = scr->layers[layer];
        if (!grp)
            continue;
        while (grp->first_item)
        {
            if (shell_remove_grp_item(grp, grp->first_item) < 0)
                return -4;
        }
        while (grp->first_image)
        {
            if (shell_remove_image(grp, grp->first_image) < 0)
                return -4;
        }
        if (!layer && scr->movie.present && shell_release_movie(scr) < 0)
            return -4;
        while (grp->first_widget)
        {
            if (shell_remove_widget(grp, grp->first_widget) < 0)
                return -4;
        }
        free(grp->single_item);
        free(grp);
        scr->layers[layer] = NULL;
    }
    if (scr->next)
        scr->next->prev = scr->prev;
    if (scr->prev)
        scr->prev->next = scr->next;
    if (shell_scrs.first == scr)
        shell_scrs.first = scr->next;
    if (shell_scrs.last == scr)
        shell_scrs.last = scr->prev;
    if (shell_scrs.active == scr)
        shell_scrs.active = NULL;
    *scr = (SCREEN_STATE){0};
    --shell_scrs.count;
    return 0;
}

sint32 shell_destroy_screens(void)
{
    FUNCTION_MARKER(0x800492D0, "SHELL.BIN");
    if (!shell_scrs.first)
        return 0;
    do
    {
        if (shell_destroy_scr(shell_scrs.first) < 0)
            return -4;
    } while (shell_scrs.first);
    return 0;
}

static sint32 shell_remove_grp_item(SHELL_GROUP *owner, SHELL_GROUP_ITEM *node)
{
    FUNCTION_MARKER(0x80049A6C, "SHELL.BIN");
    if (!node)
        return -2;
    if (node->next)
        node->next->prev = node->prev;
    if (node->prev)
        node->prev->next = node->next;
    if (owner->first_item == node)
        owner->first_item = node->next;
    if (owner->last_item == node)
        owner->last_item = node->prev;
    free(node);
    --owner->item_count;
    return 0;
}

static sint32 shell_remove_image(SHELL_GROUP *owner, SHELL_IMAGE *node)
{
    FUNCTION_MARKER(0x80049B54, "SHELL.BIN");
    if (!node)
        return -2;
    if (node->tex)
        shell_release_textures(node->tex);
    if (node->next)
        node->next->prev = node->prev;
    if (node->prev)
        node->prev->next = node->next;
    if (owner->first_image == node)
        owner->first_image = node->next;
    if (owner->last_image == node)
        owner->last_image = node->prev;
    free(node);
    --owner->image_count;
    return 0;
}

static sint32 shell_release_movie(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80049DA8, "SHELL.BIN");
    if (!scr)
        return -2;
    if (!scr || !scr->movie.present)
        return -2;
    scr->movie = (SHELL_MOVIE){0};
    return 0;
}

static sint32 shell_remove_widget(SHELL_GROUP *owner, SHELL_WIDGET *node)
{
    FUNCTION_MARKER(0x80049C60, "SHELL.BIN");
    if (!node)
        return -2;
    if (node->model)
        shell_release_model(node->model);
    if (node->tex)
        shell_release_textures(node->tex);
    if (node->tex1)
        shell_release_textures(node->tex1);
    if (node->next)
        node->next->prev = node->prev;
    if (node->prev)
        node->prev->next = node->next;
    if (owner->first_widget == node)
        owner->first_widget = node->next;
    if (owner->last_widget == node)
        owner->last_widget = node->prev;
    if (owner->widget == node)
        owner->widget = NULL;
    free(node);
    --owner->widget_count;
    return 0;
}

SCREEN_STATE *shell_create_scr(const char *name)
{
    FUNCTION_MARKER(0x80048E98, "SHELL.BIN");
    shell_res.arena_used += 132;
    if ((sint32)shell_res.arena_used >= (sint32)shell_res.arena_capacity)
    {
        shell_res.element_error = -3;
        return NULL;
    }
    SCREEN_STATE *scr = shell_scr_slot(name);
    if (!scr)
    {
        shell_res.element_error = -3;
        return NULL;
    }
    scr->prev = shell_scrs.last;
    if (scr->prev)
        scr->prev->next = scr;
    else
        shell_scrs.first = scr;
    shell_scrs.last = scr;
    ++shell_scrs.count;
    return scr;
}

SHELL_GROUP *shell_allocate_grp(SCREEN_STATE *scr)
{
    if (!scr)
    {
        shell_res.element_error = -2;
        return NULL;
    }
    shell_res.arena_used += 188;
    SHELL_GROUP *grp = NULL;
    if ((sint32)shell_res.arena_used < (sint32)shell_res.arena_capacity)
        grp = calloc(1, sizeof(*grp));
    if (!grp)
    {
        shell_res.element_error = -3;
        return NULL;
    }
    grp->owner = scr;
    return grp;
}

SHELL_GROUP *shell_append_grp(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80048F14, "SHELL.BIN");
    SHELL_GROUP *grp = shell_allocate_grp(scr);
    if (!grp)
        return NULL;
    SCREEN_STATE *group_owner = grp->owner;
    grp->prev = group_owner->last_grp;
    if (grp->prev)
    {
        grp->prev->next = grp;
    }
    else
    {
        group_owner->sel = grp;
        group_owner->first_grp = grp;
    }
    group_owner->last_grp = grp;
    grp->idx = group_owner->grp_count++;
    return grp;
}

SHELL_GROUP_ITEM *shell_allocate_grp_item(void)
{
    shell_res.arena_used += 140;
    if ((sint32)shell_res.arena_used >= (sint32)shell_res.arena_capacity)
        return NULL;
    return calloc(1, sizeof(SHELL_GROUP_ITEM));
}

SHELL_GROUP_ITEM *shell_append_grp_item(SHELL_GROUP *owner)
{
    FUNCTION_MARKER(0x8004904C, "SHELL.BIN");
    if (!owner)
    {
        shell_res.element_error = -2;
        return NULL;
    }
    SHELL_GROUP_ITEM *item = shell_allocate_grp_item();
    if (!item)
    {
        shell_res.element_error = -3;
        return NULL;
    }
    item->prev = owner->last_item;
    if (item->prev)
    {
        item->prev->next = item;
    }
    else
    {
        owner->item = item;
        owner->first_item = item;
    }
    owner->last_item = item;
    item->idx = owner->item_count++;
    return item;
}

SHELL_IMAGE *shell_allocate_image(void)
{
    SHELL_IMAGE *image = calloc(1, sizeof(*image));
    if (!image)
        return NULL;
    /* retain the script budget independently of the two GPU packets */
    shell_res.arena_used += 220;
    if ((sint32)shell_res.arena_used >= (sint32)shell_res.arena_capacity || !shell_res.image_packets || shell_res.image_count >= shell_res.arena_capacity / 220)
    {
        free(image);
        return NULL;
    }
    image->packets = shell_res.image_packets[shell_res.image_count++];
    return image;
}

SHELL_IMAGE *shell_append_image(SHELL_GROUP *owner)
{
    FUNCTION_MARKER(0x800490F0, "SHELL.BIN");
    if (!owner)
    {
        shell_res.element_error = -2;
        return NULL;
    }
    SHELL_IMAGE *image = shell_allocate_image();
    if (!image)
    {
        shell_res.element_error = -3;
        return NULL;
    }
    image->prev = owner->last_image;
    if (owner->last_image)
    {
        owner->last_image->next = image;
    }
    else
    {
        owner->image = image;
        owner->first_image = image;
    }
    owner->last_image = image;
    image->idx = owner->image_count++;
    return image;
}

SHELL_WIDGET *shell_allocate_widget(void)
{
    shell_res.arena_used += 320;
    if ((sint32)shell_res.arena_used >= (sint32)shell_res.arena_capacity)
        return NULL;
    return calloc(1, sizeof(SHELL_WIDGET));
}

SHELL_WIDGET *shell_append_widget(SHELL_GROUP *owner)
{
    FUNCTION_MARKER(0x80049190, "SHELL.BIN");
    if (!owner)
    {
        shell_res.element_error = -2;
        return NULL;
    }
    SHELL_WIDGET *widget = shell_allocate_widget();
    if (!widget)
    {
        shell_res.element_error = -3;
        return NULL;
    }
    widget->prev = owner->last_widget;
    if (widget->prev)
    {
        widget->prev->next = widget;
    }
    else
    {
        owner->widget = widget;
        owner->first_widget = widget;
    }
    owner->last_widget = widget;
    widget->idx = owner->widget_count++;
    return widget;
}

SHELL_MOVIE *shell_create_movie(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x80049230, "SHELL.BIN");
    if (!scr || scr->movie.present)
    {
        shell_res.element_error = -2;
        return NULL;
    }
    /* retain the script allocation budget without storing a second movie */
    if (shell_res.building_scrs)
    {
        shell_res.arena_used += 0x60;
        if ((sint32)shell_res.arena_used >= (sint32)shell_res.arena_capacity)
        {
            shell_res.element_error = -3;
            return NULL;
        }
    }
    scr->movie = (SHELL_MOVIE){.present = 1};
    return &scr->movie;
}

uint32 shell_name_equal(const char *left, const char *right)
{
    while (*left)
    {
        if (game_lowercase((uint8)*left) != game_lowercase((uint8)*right))
            return 0;
        ++left;
        ++right;
    }
    return !*right;
}

SHELL_GROUP *shell_find_grp(SCREEN_STATE *scr, const char *name)
{
    SHELL_GROUP *grp;
    for (grp = scr->first_grp; grp; grp = grp->next)
    {
        if (shell_name_equal(name, grp->name))
            return grp;
    }
    return NULL;
}

SCREEN_STATE *shell_find_scr(const char *name)
{
    SCREEN_STATE *scr;
    if (!name)
        return NULL;
    for (scr = shell_scrs.first; scr; scr = scr->next)
    {
        if (shell_name_equal(name, scr->name))
            return scr;
    }
    return NULL;
}

void shell_cycle_image(SHELL_GROUP *grp, uint32 forward, const MENU_SETTINGS *options)
{
    if (!grp)
        return;
    uint32 *setting = options ? menu_setting(options, grp->idx) : NULL;
    SHELL_IMAGE *endpoint = forward ? grp->first_image : grp->last_image;
    if (endpoint)
    {
        sint32 count = grp->image_count;
        SHELL_IMAGE *image = grp->image;
        for (sint32 visited = 0; visited < count; ++visited)
        {
            image = (forward ? image->next : image->prev);
            if (!image)
                image = endpoint;
            if (image->disabled)
                continue;
            grp->image = image;
            if (setting)
                *setting = image->idx;
            return;
        }
    }
    if (forward && setting)
        *setting = grp->image->idx;

    SHELL_WIDGET *widget = grp->widget;
    if (widget)
    {
        widget = forward ? widget->next : widget->prev;
        if (!widget)
            widget = forward ? grp->first_widget : grp->last_widget;
        grp->widget = widget;
    }
    SHELL_GROUP_ITEM *item = grp->item;
    if (item)
    {
        item = forward ? item->next : item->prev;
        if (!item)
            item = forward ? grp->first_item : grp->last_item;
        grp->item = item;
    }
}

void shell_move_selection(SCREEN_STATE *scr, uint32 forward)
{
    if (!scr)
        return;
    SHELL_GROUP *endpoint = forward ? scr->first_grp : scr->last_grp;
    if (!endpoint)
        return;
    sint32 count = scr->grp_count;
    SHELL_GROUP *grp = scr->sel;
    for (sint32 visited = 0; visited < count; ++visited)
    {
        grp = forward ? grp->next : grp->prev;
        if (!grp)
            grp = endpoint;
        if (grp->disabled)
            continue;
        uint32 *selection = scr->selection;
        scr->sel = grp;
        if (selection)
            *selection = grp->idx;
        return;
    }
}

SHELL_GROUP *shell_grp_by_idx(SCREEN_STATE *scr, uint32 idx)
{
    if (!scr || (sint32)(scr->grp_count - 1) < (sint32)idx)
        return NULL;
    for (SHELL_GROUP *grp = scr->first_grp; grp; grp = grp->next)
    {
        if (grp->idx == idx)
            return grp;
    }
    return NULL;
}

SHELL_IMAGE *shell_find_image(SHELL_GROUP *grp, uint32 idx)
{
    if (!grp || (sint32)idx < 0 || (sint32)(grp->image_count - 1) < (sint32)idx)
        return 0;
    for (SHELL_IMAGE *image = grp->first_image; image; image = image->next)
    {
        if (image->idx == idx)
            return image;
    }
    return 0;
}

static void shell_prepare_scr_res(const SHELL_DIRECTORY *directory, SCREEN_STATE *scr)
{
    const SHELL_DIRECTORY *shared = shell_res.shared.size ? &shell_res.shared : NULL;
    shell_load_backgrounds(scr, directory, shared);
    shell_load_groups(scr, directory, shared);
    shell_load_animations(scr, directory, shared);
    SCREEN_STATE *phases = scr;
    phases->enter = 0;
    phases->leave = 0;
    phases->draw = 1;
    phases->event = 1;
    phases->input = 1;
    shell_select_settings(scr);
    scr_transition.duration = 6;
    shell_fade_in();
}

void shell_load_scr_res(SCREEN_STATE *scr, const char *name, uint8 generated_path)
{
    const SHELL_DIRECTORY *directory = NULL;
    FUNCTION_MARKER(0x8004E0BC, "SHELL.BIN");
    if (name)
    {
        if (generated_path)
        {
            /* generated paths skip the allocator error on a failed read */
            directory = shell_load_res_directory(name, &shell_res.work);
            if (!directory)
                shell_res.archive_error = -3;
        }
        else
        {
            directory = shell_open_archive(name, 1);
        }
    }
    shell_prepare_scr_res(directory, scr);
}

sint32 shell_load_image(SHELL_IMAGE *image, const SHELL_DIRECTORY *primary, const SHELL_DIRECTORY *secondary, uint8 fallback)
{
    uint8 shared;
    const SHELL_ARCHIVE_ENTRY *entry;
    sint32 mode;
    FUNCTION_MARKER(0x8004B10C, "SHELL.BIN");
    if (shell_name_equal(image->name, "NULL"))
    {
        image->tex = 0;
        return 0;
    }
    shared = fallback ? (!primary || secondary && image->shared) : image->shared != 0;
    const SHELL_DIRECTORY *directory = shared ? secondary : primary;
    entry = shell_res_find(directory && directory->count ? directory : NULL, image->name);
    if (!entry)
        return -7;
    if (image->translucent)
        mode = (sint16)(image->blend_mode | 4);
    else
        mode = 8;
    image->tex = shell_load_textures(entry->data, entry->size, mode);
    return image->tex ? 0 : -7;
}

static sint32 shell_load_grp_assets(SHELL_GROUP *grp, const SHELL_DIRECTORY *primary, const SHELL_DIRECTORY *secondary)
{
    SHELL_IMAGE *item;
    sint32 load_status;
    for (item = grp->first_image; item; item = item->next)
    {
        load_status = shell_load_image(item, primary, secondary, 0);
        if (load_status < 0)
            return load_status;
    }
    for (SHELL_WIDGET *widget = grp->first_widget; widget; widget = widget->next)
    {
        load_status = shell_load_widget(widget, primary, secondary, 0);
        if (load_status < 0)
            return load_status;
    }
    return 0;
}

static sint32 shell_load_groups(SCREEN_STATE *scr, const SHELL_DIRECTORY *primary, const SHELL_DIRECTORY *secondary)
{
    SHELL_GROUP *grp;
    SHELL_IMAGE *item;
    sint32 load_status;
    FUNCTION_MARKER(0x8004C21C, "SHELL.BIN");
    if (!scr)
        return -2;
    for (grp = scr->first_grp; grp; grp = grp->next)
    {
        if (grp->single_widget)
        {
            load_status = shell_load_widget(grp->single_widget, primary, secondary, 0);
            if (load_status < 0)
                return load_status;
        }
        item = grp->single_image;
        if (item)
        {
            load_status = shell_load_image(item, primary, secondary, 0);
            if (load_status < 0)
                return load_status;
        }
        load_status = shell_load_grp_assets(grp, primary, secondary);
        if (load_status < 0)
            return load_status;
    }
    return 0;
}

static void shell_widget_parameters(const SHELL_WIDGET *widget, SHELL_TRANSFORM *parameters, uint8 color[4])
{
    FUNCTION_MARKER(0x8004AAA4, "SHELL.BIN");
    const WIDGET_LIGHTING *lighting = &widget->lighting[widget->lighting_idx];
    memset(parameters, 0, sizeof(*parameters));
    memcpy(&parameters->pos, &widget->pos, sizeof(widget->pos));
    parameters->angles.vx = (sint16)widget->rot.wrap.x;
    parameters->angles.vy = (sint16)widget->rot.wrap.y;
    parameters->angles.vz = (sint16)widget->rot.wrap.z;
    memcpy(color, lighting->color, 3);
    for (uint32 row = 0; row < 3; ++row)
    {
        for (uint32 column = 0; column < 3; ++column)
        {
            parameters->lighting.light.m[row][column] = (sint16)(0u - lighting->dirs[row * 3 + column]);
            parameters->lighting.color.m[column][row] = (sint16)lighting->matrix[row][column];
        }
    }
    memcpy(parameters->lighting.ambient, lighting->ambient, 3);
}

sint32 shell_load_widget(SHELL_WIDGET *widget, const SHELL_DIRECTORY *primary, const SHELL_DIRECTORY *secondary, uint8 fallback)
{
    SHELL_TEXTURE_LIST *tex;
    const SHELL_DIRECTORY *directory;
    SHELL_MODEL *model;
    uint8 shared;
    const SHELL_ARCHIVE_ENTRY *entry;
    SHELL_TRANSFORM parameters;
    uint8 color[4];
    FUNCTION_MARKER(0x8004AC98, "SHELL.BIN");
    if (!shell_name_equal(widget->tex_name, "NULL"))
    {
        shared = fallback ? (!primary || secondary && widget->shared_tex) : widget->shared_tex != 0;
        directory = shared ? secondary : primary;
        entry = shell_res_find(directory && directory->count ? directory : NULL, widget->tex_name);
        if (!entry)
            return -7;
        widget->tex = shell_load_textures(entry->data, entry->size, (widget->tex_mode ? 4 : 8));
        if (!widget->tex)
            return -7;
    }
    if (!shell_name_equal(widget->tex1_name, "NULL"))
    {
        shared = fallback ? (!primary || secondary && widget->shared_tex) : widget->shared_tex != 0;
        directory = shared ? secondary : primary;
        entry = shell_res_find(directory && directory->count ? directory : NULL, widget->tex1_name);
        if (!entry)
            return -7;
        tex = shell_load_textures(entry->data, entry->size, 4);
        widget->tex1 = tex;
        if (!tex)
            return -7;
    }
    if (shell_name_equal(widget->model_name, "NULL"))
        return 0;
    shared = fallback ? (!primary || secondary && widget->shared_model) : widget->shared_model != 0;
    directory = shared ? secondary : primary;
    entry = shell_res_find(directory && directory->count ? directory : NULL, widget->model_name);
    if (!entry)
        return -7;
    shell_widget_parameters(widget, &parameters, color);
    /* legacy repair: the original fourth color byte has no producer */
    color[3] = 0;
    if (widget->tex_mode)
        widget->flags |= 64;
    model = shell_create_model(entry->data, entry->size, &parameters, (uint32)((sint16)widget->flags), color, widget->depth_bias);
    widget->model = model;
    if (!model)
        return -7;
    if ((widget->flags & 63) == 6)
        shell_prepare_blended_faces(model, widget->tex1);
    return 0;
}

static sint32 shell_load_animations(SCREEN_STATE *scr, const SHELL_DIRECTORY *primary, const SHELL_DIRECTORY *secondary)
{
    SHELL_ANIM_ITEM *item;
    const char *name;
    SHELL_TEXTURE_LIST *tex;
    SHELL_MODEL *model, *copy;
    uint8 shared;
    const SHELL_ARCHIVE_ENTRY *entry;
    FUNCTION_MARKER(0x8004B2DC, "SHELL.BIN");
    if (!scr || !primary && !secondary)
        return -2;
    if (!scr->anims.first)
        return 2;
    for (item = scr->anims.first; item; item = item->next)
    {
        name = item->tex_name;
        if (strcmp(name, "NULL") != 0)
        {
            shared = !primary || secondary && item->shared;
            const SHELL_DIRECTORY *directory = shared ? secondary : primary;
            entry = shell_res_find(directory && directory->count ? directory : NULL, name);
            if (!entry)
                return -7;
            item->tex = shell_load_textures(entry->data, entry->size, (item->flags & 0x40 || item->draw_copy ? 4 : 8));
            if (!item->tex)
                return -7;
        }
        name = item->tex1_name;
        if (strcmp(name, "NULL") != 0)
        {
            shared = !primary || secondary && item->shared;
            const SHELL_DIRECTORY *directory = shared ? secondary : primary;
            entry = shell_res_find(directory && directory->count ? directory : NULL, name);
            if (!entry)
                return -7;
            tex = shell_load_textures(entry->data, entry->size, 4);
            item->tex1 = tex;
            if (!tex)
                return -7;
        }
        name = item->model_name;
        if (strcmp(name, "NULL") != 0)
        {
            shared = !primary || secondary && item->shared;
            const SHELL_DIRECTORY *directory = shared ? secondary : primary;
            entry = shell_res_find(directory && directory->count ? directory : NULL, name);
            if (!entry)
                return -7;
            model = shell_create_animated_model(entry->data, entry->size, (sint16)(sint32)((sint16)item->flags));
            item->model = model;
            if (!model)
                return -7;
            if ((item->flags & 0x3F) == 6)
                shell_prepare_blended_faces(model, item->tex1);
            model = item->model;
            model->depth_bias = item->depth_bias;
            if (item->draw_copy)
            {
                copy = shell_create_animated_model(entry->data, entry->size, (sint16)(sint32)((sint16)((uint16)item->flags | 0x40)));
                item->copy = copy;
                if (!copy)
                    return -7;
                memcpy(&copy->transform.scale, item->copy_transform, sizeof(item->copy_transform));
                copy->transform.scaled = 1;
                copy->depth_bias = item->depth_bias;
                if ((item->flags & 0x3F) == 6)
                    shell_prepare_blended_faces(copy, item->tex1);
            }
        }
        shell_prepare_anim(item->anim);
    }
    return 0;
}
