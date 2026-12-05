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
    uint32 address = 0x800CA2A0u;
    uint32 stack_top;
    uint32 reserved_stack;
    uint32 heap_size;

    FUNCTION_MARKER(0x8001DFD4u, "SLUS_009.74");
    do
    {
        w_u32(address, 0u);
        address += 4u;
    } while (address < 0x800D17E8u);

    /* original loaded stack metadata makes the subtraction non-overflowing */
    stack_top = r_u32(0x80039C38u) - 8u;
    reserved_stack = r_u32(0x80039C3Cu);
    heap_size = stack_top - reserved_stack - 0x000D17E8u;
    w_u32(0x8002F280u, heap_size);
    w_u32(0x8002F27Cu, 0x800D17E8u);
    w_u32(0x800CA2A0u, boot_return_link);

    sub_80036B20(0x800D17ECu, heap_size);
    sub_80037060();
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
    sub_8001DFD4();
}
