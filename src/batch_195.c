#include "batch.h"

/* originals and full ghidra baselines: status/decomp-inputs/LEVEL2P.BIN/functions and status/ghidra/runs/decomp-full-v3-LEVEL2P.BIN/exports/pseudocode */
uint32 level2p_sub_80070748(uint32 player, uint32 axis, uint32 modifier, uint32 gated)
{
    uint32 records;
    uint32 source;
    FUNCTION_MARKER(0x80070748, "LEVEL2P.BIN");
    if (!r_u32(0x8009A188 + player * 4))
        return 0;
    records = 0x800B5D48 + player * 0xA0;
    source = r_u32(records + axis * 0x28);
    return sub_800705BC(player, records + modifier * 0x28, source, gated);
}

uint32 level2p_sub_800707EC(uint32 player)
{
    FUNCTION_MARKER(0x800707EC, "LEVEL2P.BIN");
    return r_u32(0x8009A190 + player * 4);
}
