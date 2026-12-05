#include "batch.h"

void sub_80020A28(uint32 matrix)
{
    MATRIX *native_matrix;
    FUNCTION_MARKER(0x80020A28, "SLUS_009.74");
    native_matrix = psx_addr(matrix, 20);
    if (!native_matrix || (matrix & 3))
        xport_unimplemented_failfast();
    SetLightMatrix(native_matrix);
}

void sub_80020A58(sint32 red, sint32 green, sint32 blue)
{
    FUNCTION_MARKER(0x80020A58, "SLUS_009.74");
    SetBackColor(red, green, blue);
}

void sub_80020A78(uint32 matrix)
{
    MATRIX *native_matrix;
    FUNCTION_MARKER(0x80020A78, "SLUS_009.74");
    native_matrix = psx_addr(matrix, 20);
    if (!native_matrix || (matrix & 3))
        xport_unimplemented_failfast();
    SetColorMatrix(native_matrix);
}

void sub_80020BB8(uint32 matrix)
{
    MATRIX *native_matrix;
    FUNCTION_MARKER(0x80020BB8, "SLUS_009.74");
    native_matrix = psx_addr(matrix, 32);
    if (!native_matrix || (matrix & 3))
        xport_unimplemented_failfast();
    SetTransMatrix(native_matrix);
}
