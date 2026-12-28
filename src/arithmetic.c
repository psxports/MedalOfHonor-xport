#include "arithmetic.h"

uint32 subtract_float_bits(uint32 left, uint32 right)
{
    FUNCTION_MARKER(0x8001D3F0, "SLUS_009.74");
    return psx_float_bits(psx_float_value(left) - psx_float_value(right));
}

uint32 script_float_not_equal(uint32 left, uint32 right)
{
    FUNCTION_MARKER(0x8001D7B0, "SLUS_009.74");
    if (left == right)
        return 0;
    return (left & 0x7FFFFFFF) != 0 || (right & 0x7FFFFFFF) != 0;
}

uint32 sdk_fixunssfsi_bits(uint32 float_bits)
{
    if (float_bits & 0x80000000)
        _err_math(0x21, 0x14);
    if ((float_bits & 0x7FFFFFFF) >= 0x4F800000)
    {
        _err_math(0x22, 0x14);
        return 0xFFFFFFFF;
    }
    return (uint32)(sint64)psx_float_value(float_bits);
}

uint32 sdk_divsf3_bits(uint32 left, uint32 right)
{
    return psx_float_bits(__divsf3(psx_float_value(left), psx_float_value(right)));
}

sint32 sdk_ltsf2_bits(uint32 left, uint32 right)
{
    return -__gtdf2PSX((uint64)right << 32, (uint64)left << 32);
}

sint32 sdk_gtsf2_bits(uint32 left, uint32 right)
{
    return __gtdf2PSX((uint64)left << 32, (uint64)right << 32);
}

sint32 sdk_lesf2_bits(uint32 left, uint32 right)
{
    return __gtdf2PSX((uint64)left << 32, (uint64)right << 32);
}

sint32 sdk_gesf2_bits(uint32 left, uint32 right)
{
    return -__gtdf2PSX((uint64)right << 32, (uint64)left << 32);
}

uint32 sdk_floatsisf_bits(sint32 integer)
{
    return psx_float_bits(__floatsisf(integer));
}
