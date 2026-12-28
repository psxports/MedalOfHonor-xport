#include "level_world.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "actors.h"
#include "assets.h"
#include "callbacks.h"
#include "controls.h"
#include "diagnostics.h"
#include "game_main.h"
#include "graphics.h"
#include "heap.h"
#include "hud.h"
#include "level_actors.h"
#include "level_body.h"
#include "level_contacts.h"
#include "level_display.h"
#include "level_effects.h"
#include "level_hud.h"
#include "level_messages.h"
#include "level_models.h"
#include "level_music.h"
#include "level_scene.h"
#include "level_terrain.h"
#include "level_view.h"
#include "maps.h"
#include "models.h"
#include "render.h"
#include "shell_progress.h"
#include "sound.h"
#include "surfaces.h"
#include "terrain.h"
#include "triangles.h"

static void level_load_compartment(const char *filename, uint32 idx);
static void level_after_bsd_load(void);

static void level_stream_compartment(const char *filename, uint32 idx)
{
    FUNCTION_MARKER(0x8008C718, "LEVEL.BIN");
    stream_compartment_file(0, filename, (uint32)strlen(filename) + 1, idx);
}

void level_finish_compartment_read(uint32 idx)
{
    sint32 id, frame;
    FUNCTION_MARKER(0x8008C798, "LEVEL.BIN");
    id = compartments.loaded[idx];
    frame = level_timing.frames;
    printf("Finished Loading Compartment %d at frame %d\n", id, frame);
    if (!level_decode_compartment(idx))
        fputs("TSP DATA is bogus\n", stdout);
    compartments.reading = 0xFFFFFFFF;
}

static void level_release_compartment_model(uint32 idx)
{
    TSP_REGION *region;
    FUNCTION_MARKER(0x8008C8F4, "LEVEL.BIN");
    region = tsp_region(idx);
    if (region->model_allocation)
        level_release_after_delay(region->model_allocation, 0);
    region->model_allocation = 0;
}

void level_request_compartments(const SCENE_DESCRIPTOR *desc)
{
    FUNCTION_MARKER(0x80054378, "LEVEL.BIN");
    compartments.requested[0] = desc->requested_pair[0];
    compartments.requested[1] = desc->requested_pair[1];
    compartments.requested[2] = desc->placement.selector;
    compartments.requested[3] = desc->requested_last;
    compartments.has_request = 1;
    level_update_compartments();
}

static void level_clear_compartment(uint32 idx)
{
    FUNCTION_MARKER(0x80053CF0, "LEVEL.BIN");
    if (compartments.loaded[idx] != 0xFFFFFFFF)
        level_release_compartment_model(idx);
    compartments.loaded[idx] = 0xFFFFFFFF;
}

static void level_release_compartments(uint32 owner)
{
    uint32 idx = 0, count;
    FUNCTION_MARKER(0x80053D40, "LEVEL.BIN");
    count = compartments.slot_count;
    if ((sint32)count > 0)
    {
        do
        {
            level_clear_compartment(idx);
            count = compartments.slot_count;
            ++idx;
        } while ((sint32)idx < (sint32)count);
    }
    level_clear_file_cache();
    level_release_actor(owner);
}

static uint32 level_has_compartment(uint32 tex)
{
    uint32 idx;
    FUNCTION_MARKER(0x800540C8, "LEVEL.BIN");
    for (idx = 0; idx < 4; ++idx)
    {
        if (compartments.loaded[idx] == tex)
            return 1;
    }
    return 0;
}

static uint32 level_compartment_not_requested(uint32 tex)
{
    uint32 idx;
    FUNCTION_MARKER(0x80054238, "LEVEL.BIN");
    for (idx = 0; idx < 4; ++idx)
    {
        if ((uint32)compartments.requested[idx] == tex)
            return 0;
    }
    return 1;
}

static void level_find_missing_compartments(void)
{
    uint32 idx, count = 0, tex;
    FUNCTION_MARKER(0x80054100, "LEVEL.BIN");
    for (idx = 4; idx; --idx)
    {
        compartments.missing[idx - 1] = 0xFFFFFFFF;
    }
    if (!compartments.has_request)
        return;
    for (idx = 0; idx < 4; ++idx)
    {
        tex = compartments.requested[idx];
        if (!level_has_compartment(tex))
        {
            compartments.missing[count] = tex;
            ++count;
        }
    }
    compartments.missing_count = count;
}

static void level_find_replaceable_compartments(void)
{
    uint32 idx, tex, count;
    FUNCTION_MARKER(0x80054298, "LEVEL.BIN");
    compartments.replaceable_count = 0;
    for (idx = 4; idx; --idx)
    {
        compartments.replaceable[idx - 1] = 0xFFFFFFFF;
    }
    if (!compartments.has_request)
        return;
    for (idx = 0; idx < 4; ++idx)
    {
        tex = compartments.loaded[idx];
        if (tex != 0xFFFFFFFF && level_compartment_not_requested(tex))
        {
            count = compartments.replaceable_count;
            compartments.replaceable[count] = idx;
            compartments.replaceable_count = count + 1;
        }
    }
}

void level_reset_compartment_request(void)
{
    FUNCTION_MARKER(0x800540AC, "LEVEL.BIN");
    compartments.has_request = 0;
    compartments.missing_count = 0;
    compartments.replaceable_count = 0;
}

void level_load_initial_compartments(void)
{
    char *filename;
    uint32 idx = 0;
    FUNCTION_MARKER(0x80053DB0, "LEVEL.BIN");
    if ((sint32)compartments.slot_count <= 0)
        return;
    do
    {
        filename = compartment_filename((sint32)compartments.initial[idx]);
        level_load_compartment(filename, idx);
        free(filename);
        compartments.loaded[idx] = compartments.initial[idx];
        ++idx;
    } while ((sint32)idx < (sint32)compartments.slot_count);
}

static void level_load_compartment(const char *filename, uint32 idx)
{
    FUNCTION_MARKER(0x8008C850, "LEVEL.BIN");
    load_compartment_file(0, filename, (uint32)strlen(filename) + 1, idx);
}

uint32 level_decode_compartment(uint32 idx)
{
    TSP_REGION *region = tsp_region(idx);
    uint32 offset, count, col;
    FUNCTION_MARKER(0x8008C514, "LEVEL.BIN");
    decode_tsp_geometry(region, idx);
    if (!region->bytes)
        return 0;
    memcpy(&offset, region->file + 56, 4);
    memcpy(&count, region->file + 52, 4);
    level_load_face_animations(offset, count, idx);
    memcpy(&col, region->file + 60, 4);
    if (col & 3 || col > region->bytes)
        runtime_error("Invalid TSP collision offset", col);
    if (!level_load_col_grp(region->file + col, region->bytes - col, idx))
    {
        fputs(" ABSP Initialization Failed \n", stdout);
        return 0;
    }
    return 1;
}

void level_update_compartments(void)
{
    char *filename;
    uint32 idx, identifier;
    FUNCTION_MARKER(0x8005439C, "LEVEL.BIN");
    idx = compartments.reading;
    if (idx != 0xFFFFFFFF)
    {
        if (!level_compartment_not_requested(compartments.loaded[idx]))
            return;
        printf("I am about to interrupt a compartment load \n");
    }
    level_find_missing_compartments();
    level_find_replaceable_compartments();
    if (!compartments.missing_count)
        return;
    if (compartments.missing_count != compartments.replaceable_count)
        level_fatal_gradient(5, 0x20);
    idx = compartments.replaceable[0];
    level_release_compartment_model(idx);
    filename = compartment_filename((sint32)compartments.missing[0]);
    level_stream_compartment(filename, idx);
    free(filename);
    identifier = compartments.missing[0];
    compartments.loaded[idx] = identifier;
}

static void level_draw_compartments(uint32 owner)
{
    uint32 idx = 0, count, visible;
    FUNCTION_MARKER(0x80053C20, "LEVEL.BIN");
    level_draw_health_ring(actors.players[0]);
    visible = level_camera_region_mask(&terrain.region_mask);
    terrain.region_bits = visible;
    level_install_actor_matrix(owner);
    count = compartments.slot_count;
    if ((sint32)count > 0)
    {
        do
        {
            if (idx != compartments.reading)
            {
                level_draw_compartment(tsp_region(idx), level_disp.ordering, level_disp.packet_idx, idx);
            }
            count = compartments.slot_count;
            ++idx;
        } while ((sint32)idx < (sint32)count);
    }
    terrain.light_enabled = 0;
    level_draw_impact_marks();
}

uint32 level_create_compartments(void)
{
    char *filename;
    uint32 owner, flags, file_size, reservation, next_id = 1, initial_slot = 0;
    FILE_ENTRY *cached_file;
    uint32 scanned = 0, identifier, row = 0;
    FUNCTION_MARKER(0x80053E68, "LEVEL.BIN");
    compartments.largest_file = 0;
    owner = level_allocate_actor(0, 0x1C, 0xFFFFFFFF, 0, 0, 0, 0, 0);
    if (!owner)
        return 0;
    registered_actor_slot(owner)->kind = 3;
    registered_actor_slot(owner)->roles = 0x203;
    registered_actor_slot(owner)->update = level_update_scene_colors;
    registered_actor_slot(owner)->draw = level_draw_compartments;
    registered_actor_slot(owner)->destroy = level_release_compartments;
    registered_actor_slot(owner)->scale.wrap.x = 0x10000;
    registered_actor_slot(owner)->scale.wrap.y = 0x10000;
    registered_actor_slot(owner)->scale.wrap.z = 0x10000;
    flags = registered_actor_slot(owner)->flags;
    registered_actor_slot(owner)->col_mask = 0;
    registered_actor_slot(owner)->hit = NULL;
    registered_actor_slot(owner)->events = NULL;
    registered_actor_slot(owner)->motion.pos.wrap.x = 0;
    registered_actor_slot(owner)->motion.pos.wrap.y = 0;
    registered_actor_slot(owner)->motion.pos.wrap.z = 0;
    registered_actor_slot(owner)->motion.rot.wrap.x = 0;
    registered_actor_slot(owner)->motion.rot.wrap.y = 0;
    registered_actor_slot(owner)->motion.rot.wrap.z = 0;
    registered_actor_slot(owner)->motion.grounded = 1;
    registered_actor_slot(owner)->flags = flags | 0x08020000;
    allocate_level_packets(compartments.packet_bytes);
    while ((sint32)scanned < (sint32)compartments.file_count)
    {
        do
        {
            identifier = next_id++;
            filename = compartment_filename((sint32)identifier);
            cached_file = level_cache_file(filename, (uint32)strlen(filename) + 1);
            free(filename);
        } while (!cached_file);
        if ((sint32)compartments.first_file < (sint32)next_id)
        {
            if ((sint32)initial_slot < (sint32)compartments.slot_count)
            {
                compartments.initial[initial_slot] = next_id - 1;
                ++initial_slot;
            }
        }

        if (compartments.largest_file < cached_file->size)
            compartments.largest_file = cached_file->size;
        ++scanned;
    }
    if ((sint32)compartments.slot_count > 0)
    {
        do
        {
            file_size = compartments.largest_file;
            ++row;
            reservation = game_heap_allocate(file_size + 0x7FF);
            tsp_region(row - 1)->reservation = reservation;
        } while ((sint32)row < (sint32)compartments.slot_count);
    }
    return owner;
}

void level_reset_deferred_releases(void)
{
    FUNCTION_MARKER(0x8008A554, "LEVEL.BIN");
    for (uint32 i = 275; i; --i)
    {
        level_scene.pending[i - 1].allocation = 0;
    }
    level_scene.pending_count = 0;
}

void level_flush_deferred_releases(void)
{
    FUNCTION_MARKER(0x8008A634, "LEVEL.BIN");
    for (uint32 i = 0; (sint32)i < (sint32)level_scene.pending_count; ++i)
    {
        game_heap_release(level_scene.pending[i].allocation);
    }
    level_scene.pending_count = 0;
}

void level_release_after_delay(uint32 allocation, uint32 deferred)
{
    FUNCTION_MARKER(0x8008A4F8, "LEVEL.BIN");
    if (!deferred)
    {
        game_heap_release(allocation);
        return;
    }
    uint32 idx = level_scene.pending_count;
    if (idx >= 275)
        runtime_error("Deferred release list full", idx);
    level_scene.pending[idx] = (DEFERRED_RELEASE){allocation, deferred};
    level_scene.pending_count = idx + 1;
}

void level_tick_deferred_releases(void)
{
    FUNCTION_MARKER(0x8008A580, "LEVEL.BIN");
    for (uint32 i = 0; (sint32)i < (sint32)level_scene.pending_count; ++i)
    {
        DEFERRED_RELEASE *pending_release = &level_scene.pending[i];
        if ((sint32)--pending_release->delay <= 0)
        {
            game_heap_release(pending_release->allocation);
            /* the swapped entry waits for the next tick */
            uint32 last = --level_scene.pending_count;
            *pending_release = level_scene.pending[last];
        }
    }
}

void level_clear_file_cache(void)
{
    FUNCTION_MARKER(0x800496D4, "LEVEL.BIN");
    clear_file_cache();
}

void level_continue_stream(void)
{
    FUNCTION_MARKER(0x800493A8, "LEVEL.BIN");
    LEVEL_STREAM *level = &level_files.streams[0];
    if (!level->active || !level_files.resume_level)
        return;
    level_files.resume_level = 0;
    level_read_stream(level->offset, 0x19000, 0);
}

void level_read_stream(uint32 offset, uint32 bytes, uint32 slot)
{
    FUNCTION_MARKER(0x8004977C, "LEVEL.BIN");
    file_stream_read(0, offset, bytes, slot);
}

void level_refill_music(uint32 slot, uint32 bytes)
{
    FUNCTION_MARKER(0x80049854, "LEVEL.BIN");
    LEVEL_STREAM *state = &level_files.streams[slot];
    state->failed = 0;
    state->remaining = bytes;
    state->written = 0;
    level_read_stream(state->offset, 0xA000, 1);
    level_files.resume_level = 1;
    file_read_complete();
}

uint8 *level_begin_stream(const char *filename, uint32 filename_bytes, uint32 slot, uint32 count, uint8 *buffer)
{
    FUNCTION_MARKER(0x800498B4, "LEVEL.BIN");
    return begin_asset_stream(0, filename, filename_bytes, slot, count, buffer, NULL);
}

uint32 level_choose_bsd_variant(const uint32 header[512], uint32 *sel)
{
    FUNCTION_MARKER(0x8004A300, "LEVEL.BIN");
    return allocate_scene_variant(header, sel);
}

void level_read_parameters(void)
{
    uint32 mission, level, idx, music, sound, difficulty, life, perfect, auto_aim;
    FUNCTION_MARKER(0x8004A634, "LEVEL.BIN");
    sound_reset_for_level();
    level_parameters.mode = (uint8)0;
    level_parameters.game = (uint8)1;
    mission = level_selection.mission;
    level_input.vibration_strength = 3;
    level_parameters.impact_effect_mode = (uint8)0;
    level = level_selection.level;
    level_parameters.mission = mission + 1;
    music = (uint8)game_settings.music_volume;
    sound = game_settings.effects_volume;
    level_parameters.stage = level + 1;
    level_parameters.music_volume = (uint8)music;
    difficulty = level_selection.difficulty;
    life = (uint8)level_selection.lives;
    perfect = level_selection.perfect;
    level_parameters.effects_volume = (uint8)(sound * 42);
    level_parameters.difficulty = (uint8)difficulty;
    level_parameters.lives = (uint8)life;
    level_parameters.perfect = (uint8)perfect;
    auto_aim = (uint8)game_settings.controls[0].auto_aim;
    level_parameters.stereo = (uint8)(game_settings.sound_mode == 0);
    level_parameters.auto_aim = (uint8)auto_aim;
    for (idx = 0; idx < 13; ++idx)
    {
        level_weapons[idx].ammo = campaign[mission].stages[level].ammo[idx];
        mission_result.weapons[idx].ammo = 0xFFFF;
        mission_result.weapons[idx].count = 0;
    }
    mission_result.completed = 0;
    mission_result.objectives = 0;
    mission_result.success = 0;
    mission_result.health = 0;
    log_parameters();
}

void level_initialize_files(void)
{
    FUNCTION_MARKER(0x80049410, "LEVEL.BIN");
    initialize_asset_reader();
    file_set_read_callback(FILE_MODULE_LEVEL, level_continue_stream);
}

void level_wait_for_read(void)
{
    sint32 status;
    FUNCTION_MARKER(0x80049A9C, "LEVEL.BIN");
    do
    {
        status = file_poll_read();
    } while (status > 0);
}

uint32 level_after_services(void)
{
    FUNCTION_MARKER(0x8004943C, "LEVEL.BIN");
    return 0;
}

static char *level_format_file_path(char *path, uint32 capacity, const char *filename, uint32 filename_bytes)
{
    FUNCTION_MARKER(0x80049444, "LEVEL.BIN");
    build_disc_path(path, capacity, filename, filename_bytes, 0);
    return path;
}

FILE_ENTRY *level_cache_file(const char *filename, uint32 filename_bytes)
{
    FUNCTION_MARKER(0x80049540, "LEVEL.BIN");
    char path[128];
    level_format_file_path(path, sizeof(path), filename, filename_bytes);
    return file_list_add_path(path, (uint32)strlen(path) + 1);
}

uint32 level_load_bsd(const char *path, uint32 path_bytes, uint32 *sel)
{
    FUNCTION_MARKER(0x8004A374, "LEVEL.BIN");
    return load_scene_file(0, path, path_bytes, sel);
}

uint32 level_load_scene(uint32 mission, uint32 level)
{
    uint8 *taf;
    uint32 taf_bytes, banks_offset;
    char filename[128];
    uint32 sel;
    uint32 asset, idx;
    SCENE_MATERIAL *parent;
    uint32 parent_idx, sel_count = 0, scene;
    uint32 color[3], axis, material_identity;
    sint32 fog;
    int len;
    FUNCTION_MARKER(0x80087308, "LEVEL.BIN");
    level_unload_scene(0);
    len = snprintf(filename, sizeof(filename), "data\\msn%ld\\lvl%ld\\%ld_%ld%d.taf", (long)(sint32)mission, (long)(sint32)level, (long)(sint32)mission, (long)(sint32)level, level_assets.tex_variant);
    if (len < 0 || len >= 128)
        abort();
    require_active_level(1);
    taf = read_asset_bytes(filename, &taf_bytes);
    if (taf)
    {
        banks_offset = level_upload_taf_images(taf, taf_bytes);
        level_upload_taf_banks(taf + banks_offset, taf_bytes - banks_offset, 0);
        free(taf);
    }
    loading_bar(90);
    len = snprintf(filename, sizeof(filename), "data\\msn%ld\\lvl%ld\\%ld_%ld.bsd", (long)(sint32)mission, (long)(sint32)level, (long)(sint32)mission, (long)(sint32)level);
    if (len < 0 || len >= 128)
        abort();
    asset = level_load_bsd(filename, len + 1, &sel);
    loading_bar(120);
    if (!asset)
        runtime_error("Missing primary scene", mission);
    level_after_bsd_load();
    level_scene.material_count = sel + 1;
    loading_bar(150);
    for (idx = 0; idx < level_scene.material_count; ++idx)
    {
        level_relocate_material(level_material_at(idx));
    }
    for (idx = 0; idx < level_scene.material_count; ++idx)
    {
        SCENE_MATERIAL *material = level_material_at(idx);
        if (material->parent_identity != 0xFFFFFFFF)
        {
            parent = 0;
            for (parent_idx = 0; parent_idx < level_scene.material_count; ++parent_idx)
            {
                parent = level_material_at(parent_idx);
                if (parent->identity == material->parent_identity)
                    break;
            }
            inherit_scene_material(material, parent);
        }
        if (material->kind == 1)
        {
            material_identity = material->identity;
            for (parent_idx = 0; parent_idx < 13; ++parent_idx)
            {
                if (level_weapons[parent_idx].model_id == material_identity)
                {
                    level_loadout.kinds[sel_count] = (uint8)parent_idx;
                    ++sel_count;
                    level_weapons[parent_idx].material_number = idx + 1;
                    break;
                }
            }
        }
    }
    loading_bar(180);
    level_loadout.count = sel_count;
    scene = level_create_compartments();
    actors.scene = scene;
    if (level_scene.triggers.present)
        level_reserve_trigger_lists();
    if (level_scene.routes.present)
        level_reserve_routes();
    fog = level_scene.lighting.fog_depth;
    if (fog)
    {
        for (axis = 0; axis < 3; ++axis)
        {
            color[axis] = level_scene.lighting.background[axis];
        }
        for (axis = 0; axis < 3; ++axis)
        {
            xport_gte_write_control(13 + axis, color[axis] << 4);
        }
        if (level_scene.lighting.fog_override)
        {
            for (axis = 0; axis < 3; ++axis)
            {
                xport_gte_write_control(21 + axis, 0x800);
            }
        }
        else
        {
            for (axis = 0; axis < 3; ++axis)
            {
                color[axis] = level_scene.lighting.background[axis];
            }
            for (axis = 0; axis < 3; ++axis)
            {
                xport_gte_write_control(21 + axis, color[axis] << 4);
            }
        }
        fog = level_scene.lighting.fog_depth;
    }
    else
    {
        for (axis = 0; axis < 3; ++axis)
        {
            xport_gte_write_control(13 + axis, 0);
        }
        for (axis = 0; axis < 3; ++axis)
        {
            color[axis] = level_scene.lighting.background[axis];
        }
        for (axis = 0; axis < 3; ++axis)
        {
            xport_gte_write_control(21 + axis, color[axis] << 4);
        }
    }
    SetFogNear(fog, 400);
    level_initialize_scripts();
    level_create_player_cameras();
    level_insert_after_cameras(actors.scene);
    level_register_players_ammo();
    loading_bar(210);
    level_stop_effect_voices();
    level_scene.loaded = 1;
    return 0;
}

void level_unload_scene(uint32 mode)
{
    ACTOR_DESTROY destroy;
    uint32 object, next;
    FUNCTION_MARKER(0x80086B20, "LEVEL.BIN");
    if (!level_scene.loaded)
        return;
    if ((sint32)level_parameters.stage > 0)
    {
        printf("Curr Free Memory: %d\n", (sint32)(game_heap.free_units << 4));
        reset_graphics(1);
        level_after_graphics_reset();
        level_before_text_cleanup();
        fputs("Cleaning Up Font Strings\n", stdout);
        level_clear_text();
        for (object = actor_id(actors.head); object; object = next)
        {
            destroy = registered_actor_slot(object)->destroy;
            next = actor_id(registered_actor_slot(object)->next);
            if (destroy)
            {
                printf("Deleting Object Type: %d\n", (sint32)registered_actor_slot(object)->kind);
                destroy = registered_actor_slot(object)->destroy;
                destroy(object);
            }
        }
        printf("Curr Free Memory: %d\n", (sint32)(game_heap.free_units << 4));
        level_release_scripts();
        actors.head = NULL;
        level_scene.material_count = 0;
        fputs("Flushing Slow Free List\n", stdout);
        level_flush_deferred_releases();
        level_reset_actor_pools();
        fputs("ReInit Heap\n", stdout);
        game_heap_reset();
        printf("Curr Free Memory: %d\n", (sint32)(game_heap.free_units << 4));
        level_show_return_scr(mode & 255);
        fputs("Resetting Audio System\n", stdout);
        level_reset_audio_banks();
    }
    level_scene.loaded = 0;
}

static void level_after_bsd_load(void)
{
    FUNCTION_MARKER(0x80087078, "LEVEL.BIN");
}

uint32 level_intersect_ray_leaf(RAY_CONTEXT *context)
{
    FUNCTION_MARKER(0x8003DC10, "LEVEL.BIN");
    return intersect_surface_leaf(context, 0);
}

uint32 level_trace_seg(const SVECTOR *start, const SVECTOR *end, RAY_RESULT *hit, uint32 flags)
{
    FUNCTION_MARKER(0x8003E3F0, "LEVEL.BIN");
    return trace_seg(start, end, hit, flags, 0);
}

COLLISION_GROUP *level_ray_boundary_grp(const uint32 *start, const uint32 *end, uint32 idx)
{
    FUNCTION_MARKER(0x8003ECE4, "LEVEL.BIN");
    return trace_boundary_grp(start, end, idx);
}

uint32 level_trace_world(const uint32 *end, const uint32 *start, SVECTOR *n, SVECTOR *point, uint32 *distance, ACTOR_IMPACT *impact, uint32 flags)
{
    FUNCTION_MARKER(0x8003EF5C, "LEVEL.BIN");
    return trace_world(end, start, n, point, distance, impact, flags, 0);
}
