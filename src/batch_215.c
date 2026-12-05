#include "batch.h"

/* full ghidra baseline and full original mips reviewed */
uint32 level_sub_80086728(uint32 filename)
{
    uint32 data, result, bytes;
    FUNCTION_MARKER(0x80086728, "LEVEL.BIN");
    data = sub_800363FC(filename, &bytes, 0);
    if (!data) {
        /* TODO: bind the permitted missing printf adapter */
        printf_no_arguments_guest(0x8003D290, 25);
        return 0xFFFFFFFF;
    }
    result = sub_80086670(data, bytes);
    DrawSync(0);
    sub_80036E44(data);
    return result;
}
