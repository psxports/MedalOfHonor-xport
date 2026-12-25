#include "psx.h"
#include "psx_gpu.h"
#include "game_draft_signatures.h"
#include "batch.h"
#include "xport.h"
#include "xport_trace.h"

const uint32 xport_gpu_graph_type_address = 0u;

void load_executable(void);

/* admitted cold-disc BIOS link stored in game RAM */
static const uint32 boot_return_link = 0xBFC03D60;

/* original sha256: 83d2302b3be675ba1a2c3be2ee0efb2d84d38e687d77eca1733aecc1b661e9b1 */
void sub_8001DFD4(void)
{
    uint32 address = 0x800CA2A8u;
    uint32 stack_top;
    uint32 reserved_stack;
    uint32 heap_size;

    FUNCTION_MARKER(0x8001DFD4u, "SLUS_009.74");
    w_u32(0x800CA2A0u, 0u);
    random_reset();
    do
    {
        w_u32(address, 0u);
        address += 4u;
    } while (address < 0x800D0A90u);

    pad_serial_reset();
    for (address = 0x800D0AA4u; address < 0x800D17E8u; address += 4u)
    {
        w_u32(address, 0u);
    }

    /* original loaded stack metadata makes the subtraction non-overflowing */
    stack_top = r_u32(0x80039C38u) - 8u;
    reserved_stack = r_u32(0x80039C3Cu);
    heap_size = stack_top - reserved_stack - 0x000D17E8u;
    w_u32(0x8002F280u, heap_size);
    w_u32(0x8002F27Cu, 0x800D17E8u);
    w_u32(0x800CA2A0u, boot_return_link);

    sub_80036B20(0x800D17ECu, heap_size);
    game_start_modules();
    /* preserve the original break if main unexpectedly returns */
    draft_fail_fast("Original startup break 0,1", 0x8001E078u);
}

void sub_8001E07C(void)
{
    FUNCTION_MARKER(0x8001E07C, "SLUS_009.74");
    if (!r_u32(0x8002F278u)) w_u32(0x8002F278u, 1u);
}

void xport_main(void)
{
    /* boot metadata is bound to the previously reviewed cold-disc BIOS profile */
    load_executable();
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
    sub_8001DFD4();
}
