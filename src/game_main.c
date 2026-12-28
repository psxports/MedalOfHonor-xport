#include "game_main.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "psx_gpu.h"

#include "actors.h"
#include "animation.h"
#include "assets.h"
#include "audio.h"
#include "callbacks.h"
#include "controls.h"
#include "diagnostics.h"
#include "effects.h"
#include "graphics.h"
#include "heap.h"
#include "hud.h"
#include "level2p_match.h"
#include "level_scene.h"
#include "maps.h"
#include "models.h"
#include "render.h"
#include "scripts.h"
#include "shell_archive.h"
#include "shell_audio.h"
#include "shell_callbacks.h"
#include "shell_gallery.h"
#include "shell_input.h"
#include "shell_mission.h"
#include "shell_progress.h"
#include "shell_render.h"
#include "shell_secret.h"
#include "shell_session.h"
#include "shell_title.h"
#include "shell_video.h"
#include "surfaces.h"
#include "terrain.h"
#include "triangles.h"

static uint32 modules_initialized;

/* original sha256: 83d2302b3be675ba1a2c3be2ee0efb2d84d38e687d77eca1733aecc1b661e9b1 */
static void game_boot(void)
{
    uint32 heap_size;

    FUNCTION_MARKER(0x8001DFD4, "SLUS_009.74");
    random_reset();

    /* original loaded stack metadata makes the subtraction non-overflowing */
    heap_size = 1226768;
    game_heap.module_size = heap_size;
    game_heap.module_base = 0x800D17E8;

    game_heap_initialize(0x800D17EC, heap_size);
    game_start_modules();
    /* preserve the original break if main unexpectedly returns */
    runtime_error("Original startup break 0,1", 0x8001E078);
}

void game_mark_initialized(void)
{
    FUNCTION_MARKER(0x8001E07C, "SLUS_009.74");
    if (!modules_initialized)
        modules_initialized = 1;
}

void xport_main(void)
{
    /* boot metadata is bound to the previously reviewed cold-disc BIOS profile */
    psx_root_counter_bind(0, 0);
    psx_native_bus_bind();
    modules_initialized = 0;
    shell_input_reset();
    game_settings = (GAME_SETTINGS){0};
    multiplayer_settings = (MULTIPLAYER_SETTINGS){0};
    shell_session = (SHELL_SESSION){.flow = 4, .first_entry = 1};
    player_progress = (PLAYER_PROGRESS){0};
    level_selection = (LEVEL_SELECTION){0};
    progress_clear_metadata();
    progress_clear_records();
    mission_result = (MISSION_RESULT){0};
    mission_stats = (MISSION_STATS){0};
    for (uint32 i = 0; i < 8; ++i)
    {
        missions[i] = (MISSION){0};
    }
    game_boot();
}

static void initialize_game_module(uint32 module);
static void reset_module_state(uint32 module);
static void run_game_module(uint32 module);

static const LEVEL_WEAPON single_weapon_defaults[13] = {
    {0x6FF70F21, 12,  65535, 999, 8,  26,  28,  {2, 1},  {20, 0},  {20, 0},  {3, 1},   1, 0xC,  0x18000,  0, 11, {-29, 90, -50, 0}   },
    {0x6138B27C, 4,   65535, 999, 32, 38,  19,  {0, 1},  {21, 0},  {21, 0},  {1, 1},   1, 0x8,  0x13333,  0, 26, {-62, -85, 40, 0}   },
    {0x1E57C9E7, -15, 65535, 99,  1,  18,  11,  {9, 1},  {22, 0},  {22, 0},  {10, 1},  0, 0xA,  0x1E0000, 0, 2,  {-30, 250, -85, 0}  },
    {0x194A049F, -60, 65535, 99,  1,  48,  50,  {6, 1},  {23, 0},  {23, 0},  {23, 0},  0, 0x0,  0xA0000,  0, 0,  {0, 0, 0, 0}        },
    {0x9D04B4CF, 25,  65535, 99,  8,  122, 126, {0, -1}, {24, 0},  {24, 0},  {1, -1},  1, 0x8,  0x20000,  0, 26, {-110, -40, -100, 0}},
    {0xFF616D23, 50,  65535, 999, 5,  38,  19,  {0, -1}, {24, 0},  {24, 0},  {1, -1},  1, 0x8,  0x50000,  0, 22, {-70, -53, -70, 0}  },
    {0x9C3E508F, 2,   65535, 999, 20, 38,  19,  {0, -1}, {21, 0},  {21, 0},  {1, -1},  1, 0x8,  0x13333,  0, 26, {-40, -60, 100, 0}  },
    {0xBB96E6B3, -45, 0,     0,   0,  38,  19,  {33, 0}, {-1, -1}, {-1, -1}, {-1, -1}, 0, 0x1,  0x0,      0, 0,  {0, 0, 0, 0}        },
    {0x334A2AE5, 12,  65535, 999, 7,  26,  28,  {0, -1}, {20, 0},  {20, 0},  {1, -1},  1, 0xC,  0x18000,  0, 11, {-40, 140, -65, 0}  },
    {0x5FE822FD, 12,  65535, 999, 7,  26,  28,  {0, -1}, {20, 0},  {20, 0},  {1, -1},  1, 0x1C, 0x18000,  0, 11, {-38, 70, -70, 0}   },
    {0xB8A56418, -60, 65535, 99,  1,  48,  50,  {6, 1},  {23, 0},  {23, 0},  {23, 0},  0, 0x0,  0xA0000,  0, 0,  {0, 0, 0, 0}        },
    {0xA0737F88, 3,   65535, 999, 20, 38,  19,  {0, -1}, {21, 0},  {21, 0},  {1, -1},  1, 0x8,  0x38000,  0, 25, {-75, -70, 600, 0}  },
    {0x4F124773, 20,  65535, 999, 8,  38,  19,  {0, -1}, {24, 0},  {24, 0},  {1, -1},  1, 0x8,  0x28000,  0, 22, {-75, -58, 0, 0}    },
};
static const LEVEL_WEAPON multiplayer_weapon_defaults[13] = {
    {0x6FF70F21, 12,  65535, 999, 8,  26,  28,  {2, 1},   {20, 0},  {20, 0},  {3, 1},   1, 0xC,  0x18000, 0, 11, {-29, 90, -50, 0}   },
    {0x6138B27C, 4,   65535, 999, 32, 38,  19,  {0, 1},   {21, 0},  {21, 0},  {1, 1},   1, 0x8,  0x13333, 0, 26, {-62, -85, 40, 0}   },
    {0x1E57C9E7, -15, 65535, 99,  1,  18,  11,  {9, 1},   {22, 0},  {22, 0},  {10, 1},  0, 0xA,  0x40000, 0, 2,  {-30, 250, -85, 0}  },
    {0x194A049F, -60, 65535, 99,  1,  48,  50,  {6, 1},   {23, 0},  {23, 0},  {23, 0},  0, 0x0,  0x4000,  0, 0,  {0, 0, 0, 0}        },
    {0x9D04B4CF, 25,  65535, 99,  8,  122, 126, {6, 2},   {24, 0},  {24, 0},  {7, 2},   1, 0x8,  0x20000, 0, 26, {-110, -40, -100, 0}},
    {0xFF616D23, 50,  65535, 999, 5,  38,  19,  {8, 2},   {24, 0},  {24, 0},  {9, 2},   1, 0x8,  0x80000, 0, 22, {-70, -53, -70, 0}  },
    {0x9C3E508F, 2,   65535, 999, 20, 38,  19,  {10, 2},  {21, 0},  {21, 0},  {11, 2},  1, 0x8,  0x13333, 0, 26, {-40, -60, 100, 0}  },
    {0xBB96E6B3, -45, 0,     0,   0,  38,  19,  {33, 0},  {-1, -1}, {-1, -1}, {-1, -1}, 0, 0x1,  0x0,     0, 0,  {0, 0, 0, 0}        },
    {0x334A2AE5, 12,  65535, 999, 7,  26,  28,  {2, 2},   {20, 0},  {20, 0},  {3, 2},   1, 0xC,  0x18000, 0, 11, {-40, 140, -65, 0}  },
    {0x5FE822FD, 12,  65535, 999, 7,  26,  28,  {-1, -1}, {20, 0},  {20, 0},  {-1, -1}, 1, 0x1C, 0x18000, 0, 11, {-38, 70, -70, 0}   },
    {0xB8A56418, -60, 65535, 99,  1,  48,  50,  {6, 1},   {23, 0},  {23, 0},  {23, 0},  0, 0x0,  0x4000,  0, 0,  {0, 0, 0, 0}        },
    {0xA0737F88, 3,   65535, 999, 20, 38,  19,  {0, 2},   {21, 0},  {21, 0},  {1, 2},   1, 0x8,  0x13333, 0, 25, {-75, -70, 600, 0}  },
    {0x4F124773, 20,  65535, 999, 8,  38,  19,  {4, 2},   {24, 0},  {24, 0},  {5, 2},   1, 0x8,  0x28000, 0, 22, {-75, -58, 0, 0}    },
};
LEVEL_ASSETS level_assets;
LEVEL_PARAMETERS level_parameters;
uint32 active_module;
static uint32 module_pending;

static void prepare_game_module(uint32 module)
{
    FUNCTION_MARKER(0x80037318, "SLUS_009.74");
    initialize_game_module(module);
    xport_bios_enter_critical();
    FlushCache();
    xport_bios_exit_critical();
}

static void initialize_game_module(uint32 module)
{
    FUNCTION_MARKER(0x800363FC, "SLUS_009.74");
    reset_module_state(module);
}

void run_module_loop(uint32 module, LEVEL_SELECTION *selection)
{
    uint32 i, map_idx;
    for (;;)
    {
        game_heap_initialize(game_heap.module_base, game_heap.module_size);
        start_module_pads();
        for (i = 0; i < 5; ++i)
        {
            VSync(0);
        }
        initialize_asset_reader();
        VSync(0);
        prepare_game_module(module);
        cancel_asset_reads();
        reset_asset_reader();
        stop_disc_service();
        VSync(0);
        game_heap_reset();
        PadStopCom();
        for (i = 0; i < 4; ++i)
        {
            VSync(0);
        }
        run_game_module(module);
        reset_graphics(3);
        DrawSync(0);
        for (i = 0; i < 4; ++i)
        {
            VSync(0);
        }
        xport_bios_enter_critical();
        for (i = 0; i < 4; ++i)
        {
            stop_module_counter(0xF2000000 | i);
        }
        reset_graphics(1);
        clear_disc_dma_callback();
        file_set_read_callback(FILE_MODULE_ANY, NULL);
        clear_draw_callback();
        set_game_vblank(NULL);
        for (i = 0; i < 10; ++i)
        {
            clear_interrupt_callback(i);
#ifdef _DEBUG
            printf(" %d", (sint32)i);
            fflush(stdout);
#endif
        }
        stop_game_callbacks();
        xport_bios_exit_critical();
        reset_graphics(3);
        if (module)
        {
            module = 0;
            continue;
        }
        module = 1;
        if ((sint32)selection->mission < 11)
            continue;
        module = 2;
        map_idx = multiplayer_settings.map;
        selection->level = map_idx;
        switch (map_idx)
        {
            case 0:
                selection->level = 3;
                break;
            case 1:
                selection->level = 1;
                break;
            case 2:
                selection->level = 2;
                break;
            case 3:
                selection->level = 5;
                break;
            case 4:
                selection->level = 4;
                break;
            case 5:
                selection->level = 0;
                break;
            case 6:
                selection->level = 6;
                break;
            default:
                break;
        }
    }
}

void game_start_modules(void)
{
    FUNCTION_MARKER(0x80037060, "SLUS_009.74");
    game_mark_initialized();
    reset_game_callbacks();
    reset_graphics(0);
    SetGraphDebug(0);
    run_module_loop(0, &level_selection);
}

void require_active_level(uint32 module)
{
    if (active_module != module)
        runtime_error("Inactive level module", module);
}

static void reset_module_state(uint32 module)
{
    module_pending = 0;
    if (module >= 3 || !asset_reader.ready)
        runtime_error("Invalid module request", module);
    asset_reader.status = 0;
    tsp_res_forget(0);
    clear_file_cache();
    level_files = (LEVEL_FILES){0};
    memset(&compartments, 0, sizeof(compartments));
    terrain = (TERRAIN_RENDER){.near_depth = 250, .subdiv_depth = 1, .alternate_walk = module == 2, .region_bits = 0xFFFFFFFF, .region_mask = 0xFFFFFFFF};
    compartments.reading = 0xFFFFFFFF;
    memset(&level_audio, 0, sizeof(level_audio));
    memset(&anim_command, 0, sizeof(anim_command));
    memset(&level_text, 0, sizeof(level_text));
    level_assets = (LEVEL_ASSETS){0};
    level_parameters = (LEVEL_PARAMETERS){0};
    level_loadout = (LEVEL_LOADOUT){0};
    if (module == 1 || module == 2)
        memcpy(level_weapons, module == 1 ? single_weapon_defaults : multiplayer_weapon_defaults, sizeof(level_weapons));
    level_input = (LEVEL_INPUT){0};
    level_input.ports[0].align_pending = level_input.ports[1].align_pending = 1;
    level_audio.queue.channel = -1;
    level_audio.starting_life = 1;
    level_timing = (LEVEL_TIMING){0};
    memset(&script_handlers, 0, sizeof(script_handlers));
    script_queue = (SCRIPT_QUEUE){0};
    script_stack = (SCRIPT_STACK){.top = 0xFFFFFFFF};
    release_vertex_animations();
    memset(&level_scene, 0, sizeof(level_scene));
    level_actor_pools = (LEVEL_ACTOR_POOLS){.limit = 5};
    static const DETACHED_PART_PROFILE part_defaults[3] = {
        {60, 1, 0, 0x40000, -1,      0xFFE20000, 0x50000, 0x20000, 0, 26,         1, 0xFFFFFFFF, {.axis = {0, 0, 0}}},
        {60, 1, 0, 0x40000, 0xA0000, 0xFFE20000, 0xA0000, 0x20000, 0, 15,         0, 0,          {.axis = {0, 0, 0}}},
        {60, 1, 0, 0x40000, -1,      0xFFE20000, 0x50000, 0x20000, 0, 0xFFFFFFFF, 0, 0xFFFFFFFF, {.axis = {0, 0, 0}}},
    };
    memset(&actors, 0, sizeof(actors));
    actors.voice_rec = 0xFFFFFFFF;
    memcpy(actors.part_profiles, part_defaults, sizeof(part_defaults));
    level_disp = (LEVEL_DISPLAY){.second_view_sent = 1, .width = 512, .height = 240};
    multiplayer_match = (MULTIPLAYER_MATCH){
        {10, 18000},
        0
    };
    level_pause = (LEVEL_PAUSE){0};
    level_pause.cancel_sel = 1;
    level_pause.resume_sel = 1;
    gpu_packet_free(level_packets.data);
    level_packets = (LEVEL_PACKETS){0};
    memset(actor_effects, 0, sizeof(actor_effects));
    memset(player_ordering, 0, sizeof(player_ordering));
    memset(&level_sky, 0, sizeof(level_sky));
    level_sky.gradient_buffer = level_sky.star_buffer = 9;
    level_sky.horizon = 3;
    memset(&impact_marks, 0, sizeof(impact_marks));
    cached_model_depths = 0;
    memset(&col_world, 0, sizeof(col_world));
    ray_triangle_count = 0;
    impact_marks.cursor = 0xFFFFFFFF;
    memset(&level_panels, 0, sizeof(level_panels));
    level_panels.pause_panel[0] = level_panels.pause_panel[1] = 0xFFFFFFFF;
    if (!gpu_register_packet_range(level_disp.tables, sizeof(level_disp.tables)) || !gpu_register_packet_range(actor_effects, sizeof(actor_effects)) || !gpu_register_packet_range(player_ordering, sizeof(player_ordering)) || !gpu_register_packet_range(level_sky.bands, sizeof(level_sky.bands)) || !gpu_register_packet_range(level_sky.moon, sizeof(level_sky.moon)) || !gpu_register_packet_range(impact_marks.packets, sizeof(impact_marks.packets)) || !gpu_register_packet_range(&level_panels, sizeof(level_panels)))
        abort();
    level_text.message_y = 120;
    level_audio.next_spu_address = 0x1010;
    active_module = module;
    if (module == 0)
    {
        shell_init_pads();
        enigma_reset();
    }
    module_pending = 1;
}

static void run_game_module(uint32 module)
{
    if (module >= 3 || module != active_module || !module_pending)
        runtime_error("Game module has not been initialized", module);
    module_pending = 0;
    switch (module)
    {
        case 0:
            shell_reset_screens();
            shell_res = (SHELL_RESOURCES){0};
            shell_renderer = (SHELL_RENDERER){
                .bounds_color = {0, 16, 32}
            };
            shell_audio = (SHELL_AUDIO){0};
            mission_menu = (MISSION_MENU){.choosing_mission = 1};
            war_menu = (WAR_MENU){0};
            movie_route = (MOVIE_ROUTE){0};
            uniform_choices[0] = (UNIFORM_CHOICE){0};
            uniform_choices[1] = (UNIFORM_CHOICE){0};
            title_menu = (TITLE_MENU){.variant = 2, .initial_selection = 1, .demo_toggle = 1};
            name_entry = (NAME_ENTRY){0};
            scr_transition = (SCREEN_TRANSITION){.input_enabled = 1, .duration = 6, .input_delay = 8};
            developer_menu = (DEVELOPER_MENU){0};
            control_options = NULL;
            shell_run();
            break;
        case 1:
            run_single_player();
            break;
        case 2:
            run_multiplayer();
            break;
    }
}

void bios_exit(sint32 status)
{
    runtime_error("Unimplemented BIOS game-context exit", (uint32)status);
}

static uint32 random_state;

void random_reset(void)
{
    random_state = 0;
}

void random_seed(uint32 seed)
{
    FUNCTION_MARKER(0x8001555C, "SLUS_009.74");
    random_state = seed;
}

uint32 random_next(void)
{
    FUNCTION_MARKER(0x8001552C, "SLUS_009.74");
    return psyq_rand_next(&random_state);
}
