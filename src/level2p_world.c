#include "level2p_world.h"
#include "online.h"
#include "hd.h"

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
#include "heap.h"
#include "hud.h"
#include "level2p_actors.h"
#include "level2p_body.h"
#include "level2p_contacts.h"
#include "level2p_display.h"
#include "level2p_effects.h"
#include "level2p_hud.h"
#include "level2p_messages.h"
#include "level2p_models.h"
#include "level2p_music.h"
#include "level2p_scene.h"
#include "level2p_terrain.h"
#include "level2p_view.h"
#include "maps.h"
#include "models.h"
#include "render.h"
#include "shell_progress.h"
#include "shell_session.h"
#include "sound.h"
#include "surfaces.h"
#include "terrain.h"
#include "triangles.h"

static void multiplayer_append_bsd(const char *path, uint32 path_bytes);
static void multiplayer_after_bsd_load(void);
static uint32 load_additional_bsd(const char *path, uint32 path_bytes, uint32 *count);

static const struct
{
    const char *path, *name;
} multiplayer_characters[29] = {
    {"D\\WermA", "GUNTHER"  },
    {"B\\GI",    "JIMMY"    },
    {"A\\Airma", "ROBBIE"   },
    {"B\\Manno", "MANON"    },
    {"D\\WermC", "ULF"      },
    {"D\\Trenc", "HELMUT"   },
    {"B\\GestO", "HEINRICH" },
    {"C\\Rivet", "ROSIE"    },
    {"A\\GestA", "KURT"     },
    {"C\\Sailo", "JENS"     },
    {"A\\DockW", "JOHAN"    },
    {"B\\NavyO", "JURGEN"   },
    {"A\\DockG", "MANFRED"  },
    {"A\\GasMa", "KARL"     },
    {"B\\IndSn", "FELIX"    },
    {"B\\LabTe", "VON BRAUN"},
    {"D\\SSTro", "ERNST"    },
    {"A\\DemoM", "EGON"     },
    {"C\\SnowT", "WOLFGANG" },
    {"B\\Mulle", "MULLER"   },
    {"A\\Churc", "WINSTON"  },
    {"C\\Shock", "OTTO"     },
    {"B\\Noah",  "NOAH"     },
    {"A\\DogMa", "BISMARK"  },
    {"C\\Rizal", "RIZAL"    },
    {"C\\Panze", "PANZER"   },
    {"C\\Rapto", "STEVEN"   },
    {"C\\Shake", "WILL"     },
    {"D\\WermD", "NOMAN"    },
};

static uint32 multiplayer_has_compartment(uint32 tex)
{
    uint32 idx;
    FUNCTION_MARKER(0x80053B20, "LEVEL2P.BIN");
    for (idx = 0; idx < 4; ++idx)
    {
        if (compartments.loaded[idx] == tex)
            return 1;
    }
    return 0;
}

static void multiplayer_find_missing_compartments(void)
{
    uint32 idx, count = 0, tex;
    FUNCTION_MARKER(0x80053B58, "LEVEL2P.BIN");
    for (idx = 4; idx; --idx)
    {
        compartments.missing[idx - 1] = 0xFFFFFFFF;
    }
    if (!compartments.has_request)
        return;
    for (idx = 0; idx < 4; ++idx)
    {
        tex = compartments.requested[idx];
        if (!multiplayer_has_compartment(tex))
        {
            compartments.missing[count] = tex;
            ++count;
        }
    }
    compartments.missing_count = count;
}

static uint32 multiplayer_compartment_not_requested(uint32 tex)
{
    uint32 idx;
    FUNCTION_MARKER(0x80053C90, "LEVEL2P.BIN");
    for (idx = 0; idx < 4; ++idx)
    {
        if ((uint32)compartments.requested[idx] == tex)
            return 0;
    }
    return 1;
}

static void multiplayer_find_replaceable_compartments(void)
{
    uint32 idx, resource, count;
    FUNCTION_MARKER(0x80053CF0, "LEVEL2P.BIN");
    compartments.replaceable_count = 0;
    for (idx = 4; idx; --idx)
    {
        compartments.replaceable[idx - 1] = 0xFFFFFFFF;
    }
    if (!compartments.has_request)
        return;
    for (idx = 0; idx < 4; ++idx)
    {
        resource = compartments.loaded[idx];
        if (resource != 0xFFFFFFFF && multiplayer_compartment_not_requested(resource))
        {
            count = compartments.replaceable_count;
            compartments.replaceable[count] = idx;
            compartments.replaceable_count = count + 1;
        }
    }
}

static void multiplayer_release_compartment_model(uint32 idx)
{
    TSP_REGION *region;
    FUNCTION_MARKER(0x8008AE58, "LEVEL2P.BIN");
    region = tsp_region(idx);
    if (region->model_allocation)
        multiplayer_release_after_delay(region->model_allocation, 0);
    region->model_allocation = 0;
}

static void multiplayer_stream_compartment(const char *filename, uint32 idx)
{
    FUNCTION_MARKER(0x8008AC7C, "LEVEL2P.BIN");
    stream_compartment_file(1, filename, (uint32)strlen(filename) + 1, idx);
}

void multiplayer_update_compartments(void)
{
    char *filename;
    uint32 idx, identifier;
    FUNCTION_MARKER(0x80053DF4, "LEVEL2P.BIN");
    idx = compartments.reading;
    if (idx != 0xFFFFFFFF)
    {
        if (!multiplayer_compartment_not_requested(compartments.loaded[idx]))
            return;
        printf("I am about to interrupt a compartment load \n");
    }
    multiplayer_find_missing_compartments();
    multiplayer_find_replaceable_compartments();
    if (!compartments.missing_count)
        return;
    if (compartments.missing_count != compartments.replaceable_count)
        multiplayer_fatal_gradient(5, 0x20);
    idx = compartments.replaceable[0];
    multiplayer_release_compartment_model(idx);
    filename = compartment_filename((sint32)compartments.missing[0]);
    multiplayer_stream_compartment(filename, idx);
    free(filename);
    identifier = compartments.missing[0];
    compartments.loaded[idx] = identifier;
}

static void multiplayer_clear_compartment(uint32 idx)
{
    FUNCTION_MARKER(0x80053748, "LEVEL2P.BIN");
    if (compartments.loaded[idx] != 0xFFFFFFFF)
        multiplayer_release_compartment_model(idx);
    compartments.loaded[idx] = 0xFFFFFFFF;
}

static void multiplayer_release_compartments(uint32 owner)
{
    uint32 idx = 0, count;
    FUNCTION_MARKER(0x80053798, "LEVEL2P.BIN");
    count = compartments.slot_count;
    if ((sint32)count > 0)
    {
        do
        {
            multiplayer_clear_compartment(idx);
            count = compartments.slot_count;
            ++idx;
        } while ((sint32)idx < (sint32)count);
    }
    multiplayer_clear_file_cache();
    multiplayer_release_actor(owner);
}

static void multiplayer_draw_compartments(uint32 owner)
{
    uint32 idx = 0, count;
    FUNCTION_MARKER(0x800536A8, "LEVEL2P.BIN");
    multiplayer_install_actor_matrix(owner);
    count = compartments.slot_count;
    if ((sint32)count > 0)
    {
        do
        {
            if (idx != compartments.reading)
            {
                multiplayer_draw_compartment(tsp_region(idx), level_disp.ordering, level_disp.packet_idx, idx);
            }
            count = compartments.slot_count;
            ++idx;
        } while ((sint32)idx < (sint32)count);
    }
    terrain.light_enabled = 0;
    multiplayer_draw_impact_marks();
}

uint32 multiplayer_create_compartments(void)
{
    char *filename;
    uint32 owner, flags, file_size, reservation, next_id = 1, initial_slot = 0;
    FILE_ENTRY *cached_file;
    uint32 scanned = 0, identifier, row = 0;
    FUNCTION_MARKER(0x800538C0, "LEVEL2P.BIN");
    compartments.largest_file = 0;
    owner = multiplayer_allocate_actor(0, 0x1C, 0xFFFFFFFF, 0, 0, 0, 0, 0);
    if (!owner)
        return 0;
    registered_actor_slot(owner)->kind = 3;
    registered_actor_slot(owner)->roles = 0x203;
    registered_actor_slot(owner)->update = multiplayer_update_scene_colors;
    registered_actor_slot(owner)->draw = multiplayer_draw_compartments;
    registered_actor_slot(owner)->destroy = multiplayer_release_compartments;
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
            cached_file = multiplayer_cache_file(filename, (uint32)strlen(filename) + 1);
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

void multiplayer_reset_compartment_request(void)
{
    FUNCTION_MARKER(0x80053B04, "LEVEL2P.BIN");
    compartments.has_request = 0;
    compartments.missing_count = 0;
    compartments.replaceable_count = 0;
}

void multiplayer_request_compartments(const SCENE_DESCRIPTOR *desc)
{
    FUNCTION_MARKER(0x80053DD0, "LEVEL2P.BIN");
    compartments.requested[0] = desc->requested_pair[0];
    compartments.requested[1] = desc->requested_pair[1];
    compartments.requested[2] = desc->placement.selector;
    compartments.requested[3] = desc->requested_last;
    compartments.has_request = 1;
    multiplayer_update_compartments();
}

uint32 multiplayer_decode_compartment(uint32 idx)
{
    TSP_REGION *region = tsp_region(idx);
    uint32 offset, count, col;
    FUNCTION_MARKER(0x8008AA78, "LEVEL2P.BIN");
    decode_tsp_geometry(region, idx);
    if (!region->bytes)
        return 0;
    memcpy(&offset, region->file + 56, 4);
    memcpy(&count, region->file + 52, 4);
    multiplayer_load_face_animations(offset, count, idx);
    memcpy(&col, region->file + 60, 4);
    if (col & 3 || col > region->bytes)
        runtime_error("Invalid TSP collision offset", col);
    if (multiplayer_load_col_grp(region->file + col, region->bytes - col, idx))
        return 1;
    fputs(" ABSP Initialization Failed \n", stdout);
    return 0;
}

static void multiplayer_load_compartment(const char *filename, uint32 idx)
{
    FUNCTION_MARKER(0x8008ADB4, "LEVEL2P.BIN");
    load_compartment_file(1, filename, (uint32)strlen(filename) + 1, idx);
}

void multiplayer_load_initial_compartments(void)
{
    char *filename;
    uint32 idx = 0;
    FUNCTION_MARKER(0x80053808, "LEVEL2P.BIN");
    if ((sint32)compartments.slot_count <= 0)
        return;
    do
    {
        filename = compartment_filename((sint32)compartments.initial[idx]);
        multiplayer_load_compartment(filename, idx);
        free(filename);
        compartments.loaded[idx] = compartments.initial[idx];
        ++idx;
    } while ((sint32)idx < (sint32)compartments.slot_count);
}

void multiplayer_finish_compartment_read(uint32 idx)
{
    sint32 id, frame;
    FUNCTION_MARKER(0x8008ACFC, "LEVEL2P.BIN");
    id = compartments.loaded[idx];
    frame = level_timing.frames;
    printf("Finished Loading Compartment %d at frame %d\n", id, frame);
    if (!multiplayer_decode_compartment(idx))
        fputs("TSP DATA is bogus\n", stdout);
    compartments.reading = 0xFFFFFFFF;
}

void multiplayer_reset_deferred_releases(void)
{
    FUNCTION_MARKER(0x80089004, "LEVEL2P.BIN");
    for (uint32 i = 275; i; --i)
    {
        level_scene.pending[i - 1].allocation = 0;
    }
    level_scene.pending_count = 0;
}

void multiplayer_tick_deferred_releases(void)
{
    FUNCTION_MARKER(0x80089030, "LEVEL2P.BIN");
    for (uint32 i = 0; (sint32)i < (sint32)level_scene.pending_count; ++i)
    {
        DEFERRED_RELEASE *entry = &level_scene.pending[i];
        if ((sint32)--entry->delay <= 0)
        {
            game_heap_release(entry->allocation);
            /* the swapped entry waits for the next tick */
            uint32 last = --level_scene.pending_count;
            *entry = level_scene.pending[last];
        }
    }
}

void multiplayer_flush_deferred_releases(void)
{
    FUNCTION_MARKER(0x800890E4, "LEVEL2P.BIN");
    for (uint32 i = 0; (sint32)i < (sint32)level_scene.pending_count; ++i)
    {
        game_heap_release(level_scene.pending[i].allocation);
    }
    level_scene.pending_count = 0;
}

void multiplayer_release_after_delay(uint32 allocation, uint32 deferred)
{
    FUNCTION_MARKER(0x80088FA8, "LEVEL2P.BIN");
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

static char *multiplayer_format_file_path(char *path, uint32 capacity, const char *filename, uint32 filename_bytes)
{
    FUNCTION_MARKER(0x80049E2C, "LEVEL2P.BIN");
    asset_cache_path(path, capacity, filename, filename_bytes);
    return path;
}

FILE_ENTRY *multiplayer_cache_file(const char *filename, uint32 filename_bytes)
{
    FUNCTION_MARKER(0x80049F28, "LEVEL2P.BIN");
    char path[128];
    multiplayer_format_file_path(path, sizeof(path), filename, filename_bytes);
    return file_list_add_path(path, (uint32)strlen(path) + 1);
}

uint8 *multiplayer_begin_stream(const char *filename, uint32 filename_bytes, uint32 slot, uint32 count, uint8 *buffer)
{
    FUNCTION_MARKER(0x8004A29C, "LEVEL2P.BIN");
    return begin_asset_stream(1, filename, filename_bytes, slot, count, buffer, NULL);
}

uint32 multiplayer_choose_bsd_variant(const uint32 header[512], uint32 *sel)
{
    FUNCTION_MARKER(0x8004ACE8, "LEVEL2P.BIN");
    return allocate_scene_variant(header, sel);
}

uint32 multiplayer_load_bsd(const char *path, uint32 path_bytes, uint32 *sel)
{
    FUNCTION_MARKER(0x8004AD5C, "LEVEL2P.BIN");
    return load_scene_file(1, path, path_bytes, sel);
}

void multiplayer_read_parameters(void)
{
    uint32 mission, music, volume, difficulty, life, perfect, auto_aim;
    FUNCTION_MARKER(0x8004B01C, "LEVEL2P.BIN");
    sound_reset_for_level();
    level_parameters.mode = (uint8)0;
    level_parameters.game = (uint8)1;
    mission = level_selection.mission;
    level_input.vibration_strength = 3;
    level_parameters.impact_effect_mode = (uint8)0;
    level_parameters.mission = mission + 1;
    music = (uint8)game_settings.music_volume;
    volume = game_settings.effects_volume;
    level_parameters.stage = level_selection.level + 1;
    level_parameters.music_volume = (uint8)music;
    difficulty = level_selection.difficulty;
    life = (uint8)level_selection.lives;
    perfect = level_selection.perfect;
    level_parameters.effects_volume = (uint8)(volume * 42);
    level_parameters.difficulty = (uint8)difficulty;
    level_parameters.lives = (uint8)life;
    level_parameters.perfect = (uint8)perfect;
    auto_aim = (uint8)game_settings.controls[0].auto_aim;
    level_parameters.stereo = (uint8)(game_settings.sound_mode == 0);
    level_parameters.auto_aim = (uint8)auto_aim;
    log_parameters();
}

void multiplayer_clear_file_cache(void)
{
    FUNCTION_MARKER(0x8004A0BC, "LEVEL2P.BIN");
    clear_file_cache();
}

uint32 multiplayer_after_services(void)
{
    FUNCTION_MARKER(0x80049E24, "LEVEL2P.BIN");
    return 0;
}

void load_campaign_partner(uint32 slot)
{
    char path[96];
    uint32 size, count;
    const char *stem = multiplayer_characters[slot ^ 1].path;
    snprintf(path, sizeof(path), "DATA\\TwoPlayr\\Players\\%s_p%u.BSD", stem, (slot & 1) + 1);
    uint8 *bsd = read_asset_bytes(path, &size);
    if (!bsd || size < 0xDA8)
        runtime_error("Missing partner model", slot);
    memcpy(&count, bsd + 0xDA4, 4);
    if (count != 2 || level_scene.appended_count)
        runtime_error("Invalid partner model directory", count);
    // keep the extra materials outside campaign actor lookups
    decode_scene_materials(level_scene.extra_materials + 14 + slot * 2, count, bsd + 0x800, size - 0x800);
    free(bsd);
    SCENE_MATERIAL *body = &level_scene.extra_materials[15 + slot * 2];
    if (!body->clips || !body->skeleton || !body->mesh_vertices || !body->mesh_polygons)
        runtime_error("Missing partner mesh", slot);
    snprintf(path, sizeof(path), "DATA\\TwoPlayr\\Players\\%s_p%u.TAF", stem, (slot & 1) + 1);
    uint8 *taf = read_asset_bytes(path, &size);
    if (!taf)
        runtime_error("Missing partner textures", slot);
    // all split-screen maps carry the same third-person weapon set
    uint32 bytes;
    bsd = read_asset_bytes("DATA\\MSN12\\LVL1\\12_1.BSD", &bytes);
    if (!bsd || bytes < 0xDA8)
        runtime_error("Missing partner weapons", slot);
    memcpy(&count, bsd + 0xDA4, 4);
    if (count > (bytes - 0xDA8) / 256)
        runtime_error("Invalid partner weapons", count);
    for (uint32 i = 0; i < count; ++i)
    {
        uint32 id;
        memcpy(&id, bsd + 0xDA8 + i * 256, 4);
        for (uint32 kind = 0; kind < 13; ++kind)
        {
            if (!slot && id != 0xFFFFFFFF && id == player_weapon_mounts[kind].model)
                decode_model_geometry(&level_scene.extra_materials[2 + kind - (kind > 7)], bsd + 0x800, bytes - 0x800, i);
        }
    }
    free(bsd);
    uint8 *textures = read_asset_bytes("DATA\\MSN12\\LVL1\\12_10.TAF", &bytes);
    if (!textures)
        runtime_error("Missing partner weapon textures", slot);
    hd_partner_assets(slot, body, taf, size, textures, bytes);
    free(textures);
    free(taf);
}

static const char *multiplayer_asset_stem(uint32 idx)
{
    static const char *const sets[5] = {"Set1", "Set2", "Set3", "Set4", "Set5"};
    if (idx == 2)
    {
        if (level_assets.weapon_set >= 5)
            runtime_error("Invalid weapon set", level_assets.weapon_set);
        return sets[level_assets.weapon_set];
    }
    uint32 uniform = level_assets.uniforms[idx];
    if (uniform >= 29)
        runtime_error("Invalid player uniform", uniform);
    return multiplayer_characters[uniform].path;
}

#if USE_NET
const char *online_character(uint32 idx)
{
    return idx < 29 ? multiplayer_characters[idx].name : "-";
}
#endif

const char *multiplayer_player_name(uint32 idx)
{
    uint32 sel;
    FUNCTION_MARKER(0x80087824, "LEVEL2P.BIN");
#if USE_NET
    if (online_playing() && idx < online_capacity())
        return online_name(idx);
#endif
    sel = level_assets.uniforms[(uint8)idx != 0];
    if (sel >= 29)
        runtime_error("Invalid player name", sel);
    return multiplayer_characters[sel].name;
}

uint32 multiplayer_load_scene(uint32 mission, uint32 level)
{
    static const char *const taf_formats[3] = {"%s%s_p1.TAF", "%s%s_p2.TAF", "%s%s.TAF"};
    static const uint32 banks[3] = {4, 5, 1};
    static const char *const bsd_formats[3] = {"%s%s_p1.BSD", "%s%s_p2.BSD", "%s%s.BSD"};
    uint8 *taf;
    uint32 taf_bytes, banks_offset;
    char filename[128];
    const char *prefix;
    int len;
    sint32 fog;
    uint32 sel;
    uint32 idx, base;
    uint32 count, total, parent_idx, id, inner;
    SCENE_MATERIAL *ancestor = NULL;
    uint32 registered = 0, owner, g, b;
    FUNCTION_MARKER(0x8008695C, "LEVEL2P.BIN");
    level_assets.uniforms[0] = shell_session.uniform[0];
    level_assets.uniforms[1] = shell_session.uniform[1];
    level_assets.weapon_set = multiplayer_settings.weapons;
    multiplayer_unload_scene(0);
    len = snprintf(filename, sizeof(filename), "data\\msn%ld\\lvl%ld\\%ld_%ld%d.taf", (long)(sint32)mission, (long)(sint32)level, (long)(sint32)mission, (long)(sint32)level, level_assets.tex_variant);
    if (len < 0 || len >= sizeof(filename))
        abort();
    require_active_level(2);
    taf = read_asset_bytes(filename, &taf_bytes);
    if (taf)
    {
        banks_offset = multiplayer_upload_taf_images(taf, taf_bytes);
        multiplayer_upload_taf_banks(taf + banks_offset, taf_bytes - banks_offset, 0);
        free(taf);
    }
    loading_bar(90);
    for (idx = 0; idx < 3; ++idx)
    {
        prefix = multiplayer_asset_stem(idx);
        len = snprintf(filename, sizeof(filename), taf_formats[idx], idx == 2 ? "DATA\\TwoPlayr\\Weapons\\" : "DATA\\TwoPlayr\\Players\\", prefix);
        if (len < 0 || len >= sizeof(filename))
            abort();
        taf = read_asset_bytes(filename, &taf_bytes);
        if (!taf)
            abort();
        banks_offset = multiplayer_upload_taf_images(taf, taf_bytes);
        multiplayer_upload_taf_banks(taf + banks_offset, taf_bytes - banks_offset, banks[idx]);
        free(taf);
    }
    len = snprintf(filename, sizeof(filename), "data\\msn%ld\\lvl%ld\\%ld_%ld.bsd", (long)(sint32)mission, (long)(sint32)level, (long)(sint32)mission, (long)(sint32)level);
    if (len < 0 || len >= sizeof(filename))
        abort();
    base = multiplayer_load_bsd(filename, len + 1, &sel);
    loading_bar(120);
    if (!base)
        runtime_error("Missing primary scene", mission);
    multiplayer_after_bsd_load();
    level_scene.appended_count = 0;
    level_scene.material_count = sel + 1;
    prefix = multiplayer_asset_stem(0);
    len = snprintf(filename, sizeof(filename), bsd_formats[0], "DATA\\TwoPlayr\\Players\\", prefix);
    if (len < 0 || len >= sizeof(filename))
        abort();
    multiplayer_append_bsd(filename, len + 1);
    for (idx = 1; idx < 3; ++idx)
    {
        prefix = multiplayer_asset_stem(idx);
        len = snprintf(filename, sizeof(filename), bsd_formats[idx], idx == 2 ? "DATA\\TwoPlayr\\Weapons\\" : "DATA\\TwoPlayr\\Players\\", prefix);
        if (len < 0 || len >= sizeof(filename))
            abort();
        multiplayer_append_bsd(filename, len + 1);
    }
    loading_bar(0x96);
    count = level_scene.material_count;
    idx = 0;
    if (count)
    {
        do
        {
            multiplayer_relocate_material(multiplayer_material_at(idx));
            count = level_scene.material_count;
            idx += 1;
        } while (idx < count);
    }
    idx = 0;
    for (;;)
    {
        if (idx >= level_scene.material_count + level_scene.appended_count)
            break;
        SCENE_MATERIAL *material = multiplayer_material_at(idx);
        if (material->parent_identity != 0xFFFFFFFF)
        {
            ancestor = NULL;
            parent_idx = 0;
            if (level_scene.material_count + level_scene.appended_count)
            {
                do
                {
                    ancestor = multiplayer_material_at(parent_idx);
                    if (ancestor->identity == material->parent_identity)
                        break;
                    parent_idx += 1;
                    total = level_scene.material_count + level_scene.appended_count;
                } while (parent_idx < total);
            }
            inherit_scene_material(material, ancestor);
        }
        if (material->kind == 1)
        {
            id = material->identity;
            for (inner = 0; inner < 13; ++inner)
            {
                if (level_weapons[inner].model_id == id)
                {
                    level_loadout.kinds[registered] = (uint8)inner;
                    registered += 1;
                    level_weapons[inner].material_number = idx + 1;
                    break;
                }
            }
        }
        idx += 1;
    }
    loading_bar(0xB4);
    level_loadout.count = registered;
    owner = multiplayer_create_compartments();
    actors.scene = owner;
    if (level_scene.triggers.present)
        multiplayer_reserve_trigger_lists();
    if (level_scene.routes.present)
        multiplayer_reserve_routes();
    fog = level_scene.lighting.fog_depth;
    if (fog)
    {
        g = level_scene.lighting.background[1];
        b = level_scene.lighting.background[2];
        xport_gte_write_control(13, (uint32)level_scene.lighting.background[0] << 4);
        xport_gte_write_control(14, g << 4);
        xport_gte_write_control(15, b << 4);
        if (level_scene.lighting.fog_override)
        {
            xport_gte_write_control(21, 0x800);
            xport_gte_write_control(22, 0x800);
            xport_gte_write_control(23, 0x800);
        }
        else
        {
            g = level_scene.lighting.background[1];
            b = level_scene.lighting.background[2];
            xport_gte_write_control(21, (uint32)level_scene.lighting.background[0] << 4);
            xport_gte_write_control(22, g << 4);
            xport_gte_write_control(23, b << 4);
        }
        fog = level_scene.lighting.fog_depth;
    }
    else
    {
        xport_gte_write_control(13, 0);
        xport_gte_write_control(14, 0);
        xport_gte_write_control(15, 0);
        g = level_scene.lighting.background[1];
        b = level_scene.lighting.background[2];
        xport_gte_write_control(21, (uint32)level_scene.lighting.background[0] << 4);
        xport_gte_write_control(22, g << 4);
        xport_gte_write_control(23, b << 4);
    }
    SetFogNear(fog, 400);
    multiplayer_initialize_scripts();
    multiplayer_create_player_cameras();
    multiplayer_insert_after_cameras(actors.scene);
    multiplayer_register_players_ammo();
    loading_bar(0xD2);
    multiplayer_stop_effect_voices();
    level_scene.loaded = 1;
    return 0;
}

static void relocate_additional_bsd(uint32 file, uint32 count)
{
    uint32 idx, prev;
    if (!file)
        runtime_error("Additional BSD file load failed", 0x800867C0);
    prev = level_scene.appended_count;
    for (idx = 0; idx < count; ++idx)
    {
        SCENE_MATERIAL *entry = &level_scene.extra_materials[prev + idx];
        multiplayer_relocate_material(entry);
        if ((entry->identity == 0xB94537A4 || entry->identity == 0x96FE167F) && entry->shape_count != ACTOR_SHAPE_LIMIT)
            runtime_error("Player body shapes", entry->identity);
    }
    level_scene.appended_count = prev + count;
}

static void multiplayer_append_bsd(const char *path, uint32 path_bytes)
{
    uint32 count = 0, file;
    FUNCTION_MARKER(0x800867C0, "LEVEL2P.BIN");
    file = load_additional_bsd(path, path_bytes, &count);
    relocate_additional_bsd(file, count);
}

void multiplayer_unload_scene(uint32 mode)
{
    ACTOR_DESTROY destroy;
    uint32 free_units, owner, next, kind;
    FUNCTION_MARKER(0x80085F80, "LEVEL2P.BIN");
    if (!level_scene.loaded)
        return;
    if ((sint32)level_parameters.stage > 0)
    {
        free_units = game_heap.free_units;
        printf("Curr Free Memory: %d\n", (sint32)(free_units << 4));
        ResetGraph(1);
        multiplayer_after_graphics_reset();
        multiplayer_before_text_cleanup();
        fputs("Cleaning Up Font Strings\n", stdout);
        multiplayer_clear_text();
        owner = actor_id(actors.head);
        /* TODO: Original actor list assumes valid pointers and no cycles */
        while (owner)
        {
            destroy = registered_actor_slot(owner)->destroy;
            next = actor_id(registered_actor_slot(owner)->next);
            if (destroy)
            {
                kind = registered_actor_slot(owner)->kind;
                printf("Deleting Object Type: %d\n", (sint32)kind);
                destroy = registered_actor_slot(owner)->destroy;
                destroy(owner);
            }
            owner = next;
        }
        free_units = game_heap.free_units;
        printf("Curr Free Memory: %d\n", (sint32)(free_units << 4));
        multiplayer_release_scripts();
        actors.head = NULL;
        level_scene.material_count = 0;
        level_scene.appended_count = 0;
        fputs("Flushing Slow Free List\n", stdout);
        multiplayer_flush_deferred_releases();
        fputs("ReInit Heap\n", stdout);
        game_heap_reset();
        free_units = game_heap.free_units;
        printf("Curr Free Memory: %d\n", (sint32)(free_units << 4));
        multiplayer_show_return_scr(mode & 0xFF);
        fputs("Resetting Audio System\n", stdout);
        multiplayer_reset_audio_banks();
    }
    level_scene.loaded = 0;
}

static void multiplayer_after_bsd_load(void)
{
    FUNCTION_MARKER(0x800864D8, "LEVEL2P.BIN");
}

static uint32 load_additional_bsd(const char *path, uint32 path_bytes, uint32 *count)
{
    FILE *file;
    long bytes;
    uint8 *bsd;
    uint32 size, asset, image = 1, prev = level_scene.appended_count;
    if (image > 1 || active_module != image + 1)
        runtime_error("Resource path belongs to a different overlay", image);
    if (!path || !path_bytes || !xport_memory_readable(path, path_bytes) || memchr(path, 0, path_bytes) != path + path_bytes - 1)
        runtime_error("Invalid bounded native resource path", image);
    file = open_host_asset(path);
    if (!file)
        return 0;
    if (fseek(file, 0, SEEK_END) || (bytes = ftell(file)) < 0 || (uint64)bytes > 0xFFFFFFFE || fseek(file, 0, SEEK_SET))
    {
        fclose(file);
        return 0;
    }
    size = (uint32)bytes;
    asset = game_heap_allocate(size + 1);
    if (!asset)
    {
        fclose(file);
        return 0;
    }
    bsd = malloc(size + 1);
    if (!bsd)
    {
        fclose(file);
        game_heap_release(asset);
        return 0;
    }
    size_t received = xport_fread(bsd, 1, size, file);
    uint32 failed = received != size || ferror(file);
    if (fclose(file) || failed)
    {
        free(bsd);
        game_heap_release(asset);
        return 0;
    }
    bsd[size] = 0;
    if (size < 0xDA8)
        runtime_error("Truncated additional BSD", size);
    memcpy(count, bsd + 0xDA4, 4);
    if (prev > EXTRA_MATERIAL_LIMIT || *count > EXTRA_MATERIAL_LIMIT - prev)
        runtime_error("Additional material count", *count);
    decode_scene_materials(level_scene.extra_materials + prev, *count, bsd + 0x800, size - 0x800);
    free(bsd);
    return asset;
}

uint32 multiplayer_intersect_ray_leaf(RAY_CONTEXT *context)
{
    FUNCTION_MARKER(0x8003DF20, "LEVEL2P.BIN");
    return intersect_surface_leaf(context, 1);
}

uint32 multiplayer_trace_seg(const SVECTOR *start, const SVECTOR *end, RAY_RESULT *hit, uint32 flags)
{
    FUNCTION_MARKER(0x8003E700, "LEVEL2P.BIN");
    return trace_seg(start, end, hit, flags, 1);
}

COLLISION_GROUP *multiplayer_ray_boundary_grp(const uint32 *start, const uint32 *end, uint32 idx)
{
    FUNCTION_MARKER(0x8003EFF4, "LEVEL2P.BIN");
    return trace_boundary_grp(start, end, idx);
}

uint32 multiplayer_trace_world(const uint32 *end, const uint32 *start, SVECTOR *n, SVECTOR *point, uint32 *distance, ACTOR_IMPACT *impact, uint32 flags)
{
    FUNCTION_MARKER(0x8003F26C, "LEVEL2P.BIN");
    return trace_world(end, start, n, point, distance, impact, flags, 1);
}
