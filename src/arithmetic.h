#ifndef MOH_ARITHMETIC_H
#define MOH_ARITHMETIC_H

#include "psx.h"

uint32 subtract_float_bits(uint32 left, uint32 right);
uint32 script_float_not_equal(uint32 left, uint32 right);
uint32 sdk_fixunssfsi_bits(uint32 float_bits);
uint32 sdk_divsf3_bits(uint32 left, uint32 right);
sint32 sdk_ltsf2_bits(uint32 left, uint32 right);
sint32 sdk_gtsf2_bits(uint32 left, uint32 right);
sint32 sdk_lesf2_bits(uint32 left, uint32 right);
sint32 sdk_gesf2_bits(uint32 left, uint32 right);
uint32 sdk_floatsisf_bits(sint32 integer);

#endif
