#include "maps.h"

#include "game_main.h"

LEVEL_SELECTION level_selection;

static void resume_multiplayer_map_3(uint32 module, LEVEL_SELECTION *selection)
{
    FUNCTION_MARKER(0x800372C8, "SLUS_009.74");
    selection->level = 3;
    run_module_loop(module, selection);
}

static void resume_multiplayer_map_1(uint32 module, LEVEL_SELECTION *selection)
{
    FUNCTION_MARKER(0x800372D4, "SLUS_009.74");
    selection->level = 1;
    run_module_loop(module, selection);
}

static void resume_multiplayer_map_2(uint32 module, LEVEL_SELECTION *selection)
{
    FUNCTION_MARKER(0x800372E0, "SLUS_009.74");
    selection->level = 2;
    run_module_loop(module, selection);
}

static void resume_multiplayer_map_5(uint32 module, LEVEL_SELECTION *selection)
{
    FUNCTION_MARKER(0x800372EC, "SLUS_009.74");
    selection->level = 5;
    run_module_loop(module, selection);
}

static void resume_multiplayer_map_4(uint32 module, LEVEL_SELECTION *selection)
{
    FUNCTION_MARKER(0x800372F8, "SLUS_009.74");
    selection->level = 4;
    run_module_loop(module, selection);
}

static void resume_multiplayer_map_0(uint32 module, LEVEL_SELECTION *selection)
{
    FUNCTION_MARKER(0x80037304, "SLUS_009.74");
    selection->level = 0;
    run_module_loop(module, selection);
}

static void resume_multiplayer_map_6(uint32 module, LEVEL_SELECTION *selection)
{
    FUNCTION_MARKER(0x8003730C, "SLUS_009.74");
    selection->level = 6;
    run_module_loop(module, selection);
}
