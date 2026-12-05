#include "batch.h"
#include "game_draft_signatures.h"
#include "psx_spu.h"

/* original sha256: 45dfdeb6163dc079a411bb3f7993adaa7bf41f7ac131ffd294bb315b94961b3e */
uint32 sub_80020268(uint32 bytes)
{
    uint32 begin;
    FUNCTION_MARKER(0x80020268, "SLUS_009.74");

    /* TODO bind the initialized native transfer owner without guest fallback */
    begin = (uint32)spu_native_transfer_state->address_units << 3;
    /* the native service rejects repeated address cycling and missing setup */
    if (spu_clear_reverb_native(begin, bytes) != 0)
        draft_fail_fast("Unsupported SPU zero-transfer span or binding", 0x80020268);
    return (bytes + 63u) & ~63u;
}
