#include "game_shell_signatures.h"
#include "batch.h"
#include "psx.h"
#include "psx_spu.h"
#include "psx_gpu.h"
#include "xport_trace.h"

uint32 sub_8001AB5C(uint32 counter)
{
    FUNCTION_MARKER(0x8001AB5Cu, "SLUS_009.74");
    return psx_root_counter_stop(counter);
}

uint32 sub_8001D140(uint32 callback)
{
    uint32 previous;
    FUNCTION_MARKER(0x8001D140u, "SLUS_009.74");
    previous = r_u32(0x800D0A80u);
    w_u32(0x800D0A80u, callback);
    return previous;
}

uint32 sub_80016D40(uint32 callback)
{
    PsxInterruptCallback previous;
    FUNCTION_MARKER(0x80016D40u, "SLUS_009.74");
    if (callback)
        draft_fail_fast("TODO: nonnull guest DrawSyncCallback adapter", 0x80016D40u);
    previous = DrawSyncCallback(NULL);
    if (!previous) return 0u;
    if (previous == sub_8005173C) return 0x8005173Cu;
    draft_fail_fast("TODO: previous native DrawSyncCallback identity", 0x80016D40u);
    return 0u;
}

void sub_8001CB6C(void)
{
    FUNCTION_MARKER(0x8001CB6Cu, "SLUS_009.74");
    stopIntr();
}

void sound_quit_vm(void)
{
    FUNCTION_MARKER(0x8001D160u, "SLUS_009.74");
    sound_quit_sequence_driver();
}

void native_spu_quit(void)
{
    sound_quit_vm();
}

uint32 sub_8001CFB4(void)
{
    uint32 interrupt_mask, interrupt_status, dma_control;
    FUNCTION_MARKER(0x8001CFB4u, "SLUS_009.74");
    if (!r_u16(0x8002E1D0u)) return 0u;
    /* TODO Raw callback teardown requires a native interrupt adapter */
    draft_missing_call(0x8001AF88u);
    interrupt_mask = r_u32(0x8002F260u);
    dma_control = r_u32(0x8002F264u);
    w_u16(0x8002E202u, r_u16(interrupt_mask));
    interrupt_status = r_u32(0x8002F25Cu);
    w_u32(0x8002E204u, r_u32(dma_control));
    w_u16(interrupt_mask, 0u);
    w_u16(interrupt_status, r_u16(interrupt_mask));
    dma_control = r_u32(0x8002F264u);
    w_u32(dma_control, r_u32(dma_control) & 0x77777777u);
    draft_missing_call(0x800269B8u);
    w_u16(0x8002E1D0u, 0u);
    return 0x8002E1D0u;
}

void sub_8001AF68(void)
{
    FUNCTION_MARKER(0x8001AF68u, "SLUS_009.74");
    sub_80021B80(1);
}

uint32 sub_80016D30(void)
{
    FUNCTION_MARKER(0x80016D30u, "SLUS_009.74");
    return (uint8)graph_debug_level;
}

PsxInterruptCallback set_spu_interrupt_callback(PsxInterruptCallback callback)
{
    FUNCTION_MARKER(0x8002666Cu, "SLUS_009.74");
    return set_interrupt_callback(9, callback);
}

uint32 sub_80022E54(void)
{
    FUNCTION_MARKER(0x80022E54u, "SLUS_009.74");
    return r_u8(0x80034607u);
}

void sub_8001DFB0(uint32 allocation)
{
    FUNCTION_MARKER(0x8001DFB0u, "SLUS_009.74");
    if (allocation) sub_80036E44(allocation);
}

void sound_quit_sequence_driver(void)
{
    FUNCTION_MARKER(0x800269C8u, "SLUS_009.74");
    spu_sequence_vm_quit();
}
