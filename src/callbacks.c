#include "callbacks.h"

#include "diagnostics.h"
#include "game_main.h"
#include "level2p_scene.h"
#include "level_scene.h"
#include "sound.h"

static void clear_dma_callback(uint32 channel);
static PsxInterruptCallback exchange_vblank_callback(uint32 slot, PsxInterruptCallback next);

LEVEL_TIMING level_timing;

uint32 start_root_counter(uint32 counter)
{
    FUNCTION_MARKER(0x8001AB2C, "SLUS_009.74");
    return StartRCnt(counter);
}

void clear_interrupt_callback(uint32 idx)
{
    PsxInterruptCallback prev;
    FUNCTION_MARKER(0x8001CAA8, "SLUS_009.74");
#if !defined(XPORT_NATIVE_CALLBACK_BOOTSTRAP) || !XPORT_NATIVE_CALLBACK_BOOTSTRAP
    runtime_error("IRQ callback requires native bootstrap profile", idx);
#endif
    if (!psx_callback_driver.initialized || idx >= 11)
        runtime_error("Invalid IRQ callback registration", idx);
    if (idx == 9)
    {
        sound_set_irq_callback(NULL);
        return;
    }
    prev = InterruptCallback((sint32)idx, NULL);
    if (prev && prev != trapIntrVSync)
    {
        InterruptCallback((sint32)idx, prev);
        runtime_error("Unknown previous interrupt callback", idx);
    }
}

static PsxInterruptCallback set_vblank_slot(uint32 slot, PsxInterruptCallback callback)
{
    FUNCTION_MARKER(0x8001CB3C, "SLUS_009.74");
    return exchange_vblank_callback(slot, callback);
}

void clear_disc_dma_callback(void)
{
    FUNCTION_MARKER(0x8001D0F0, "SLUS_009.74");
    clear_dma_callback(3);
}

PsxInterruptCallback set_game_vblank(PsxInterruptCallback callback)
{
    FUNCTION_MARKER(0x8001CB08, "SLUS_009.74");
    return exchange_vblank_callback(4, callback);
}

static void clear_dma_callback(uint32 channel)
{
    FUNCTION_MARKER(0x8001CAD8, "SLUS_009.74");
    if (channel >= 7 || psx_dma_callback_native(channel))
        runtime_error("Unexpected DMA channel or callback", channel);
    DMACallback(channel, NULL);
}

PsxInterruptCallback stop_disc_callbacks(void)
{
    FUNCTION_MARKER(0x80022D34, "SLUS_009.74");
    CdFlush();
    CdSyncCallback(NULL);
    CdReadyCallback(NULL);
    return set_vblank_slot(0, NULL);
}

void reset_game_callbacks(void)
{
    FUNCTION_MARKER(0x8001CA78, "SLUS_009.74");
    ResetCallback();
}

uint32 stop_module_counter(uint32 counter)
{
    FUNCTION_MARKER(0x8001AB5C, "SLUS_009.74");
    return psx_root_counter_stop(counter);
}

void stop_game_callbacks(void)
{
    FUNCTION_MARKER(0x8001CB6C, "SLUS_009.74");
    stopIntr();
}

static PsxInterruptCallback exchange_vblank_callback(uint32 slot, PsxInterruptCallback next)
{
    PsxInterruptCallback prev, dispatcher = NULL;
    uint16 interrupt_mask = 0;
    sint32 interrupts_enabled;
    if (slot >= 8)
        runtime_error("Invalid VBlank callback slot", slot);
    if (next == level_vsync_callback && active_module != 1 || next == multiplayer_vsync_callback && active_module != 2)
        runtime_error("Inactive VBlank module", active_module);
    if (next && !psx_callback_driver.initialized)
        runtime_error("VBlank callback driver is not initialized", slot);
    interrupts_enabled = xport_bios_enter_critical();
    if (next)
    {
        interrupt_mask = psx_irq_native_mask_exchange(0);
        dispatcher = InterruptCallback(0, trapIntrVSync);
        if (dispatcher && dispatcher != trapIntrVSync)
        {
            InterruptCallback(0, dispatcher);
            psx_irq_native_mask_exchange(interrupt_mask);
            if (interrupts_enabled)
                xport_bios_exit_critical();
            runtime_error("Incompatible VBlank IRQ dispatcher", slot);
        }
    }
    prev = setIntrVSync(slot, next);
    if (prev && prev != level_vsync_callback && prev != multiplayer_vsync_callback)
    {
        setIntrVSync(slot, prev);
        if (next)
        {
            if (!dispatcher)
                InterruptCallback(0, NULL);
            psx_irq_native_mask_exchange(interrupt_mask);
        }
        if (interrupts_enabled)
            xport_bios_exit_critical();
        runtime_error("Unmapped prior VBlank callback", slot);
    }
    if (next)
        psx_irq_native_mask_exchange(dispatcher ? interrupt_mask : interrupt_mask | 1);
    if (interrupts_enabled)
        xport_bios_exit_critical();
    return prev;
}
