#include "batch.h"
#include "game_draft_signatures.h"

uint32 sub_8004B624(uint32 moving, uint32 owner, uint32 best, uint32 point, uint32 normal, uint32 flags)
{
    FUNCTION_MARKER(0x8004B624, "LEVEL.BIN");
    return moving_contact_refs_native(moving, owner, xport_guest_ref(best), xport_guest_ref(point),
        xport_guest_ref(normal), xport_guest_ref(flags), 0x8004B0F0);
}
