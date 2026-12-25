#include "batch.h"
#include "xport_trace.h"

void level_reset_sample_banks(void)
{
    uint32 index;
    FUNCTION_MARKER(0x8004131Cu, "LEVEL.BIN");
    for (index = 1u; index < 24u; ++index) {
        level_stop_voice(index);
    }
    level_audio.pending_keys = 0u;
    for (index = 0u; index < 8u; ++index) {
        level_release_sample_bank(index);
    }
    level_audio.next_spu_address = 0xB010u;
}

void level_release_sample_bank(uint32 index)
{
    FUNCTION_MARKER(0x800418B8u, "LEVEL.BIN");
    if (level_audio.banks[index].loaded) level_audio.banks[index].loaded = 0;
}
