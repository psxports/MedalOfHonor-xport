#include "batch.h"
#include "psx_spu.h"

/* original sha256: 575839f23285900e906f4d305749d2bea488a44d17d72690a544aaefc647c01e */
sint16 sub_8001FB68(const uint8 *body, uint32 readable_bytes, sint16 bank)
{
    FUNCTION_MARKER(0x8001FB68, "SLUS_009.74");

    return spu_vab_trans_body_native(body, readable_bytes, bank);
}
