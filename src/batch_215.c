#include <stdio.h>
#include <stdlib.h>
#include "batch.h"

/* full ghidra baseline and full original mips reviewed */
uint32 level_load_return_image(const char *filename)
{
    uint32 bytes;
    FUNCTION_MARKER(0x80086728, "LEVEL.BIN");
    uint8 *data = read_asset_bytes(filename, &bytes);
    if (!data) {
        fputs("Unable to load texture!\n", stdout);
        return 0xFFFFFFFF;
    }
    uint32 result = level_upload_return_images(data, bytes);
    DrawSync(0);
    free(data);
    return result;
}
