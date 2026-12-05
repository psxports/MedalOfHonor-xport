#include "batch.h"

/* full shell MIPS and Ghidra baseline: 24 words */
void sub_8006EB8C(void)
{
    uint32 mission;
    uint32 stage;
    FUNCTION_MARKER(0x8006EB8C, "SHELL.BIN");
    w_u32(0x80039C58, 5);
    w_u32(0x80039C8C, 0);
    w_u32(0x80039C90, 1);
    mission = r_u32(0x80038674);
    stage = r_u32(0x80038678);
    w_u32(0x80039C88, mission);
    w_u32(0x80039C84, stage);
    w_u32(0x80038D94 + mission * 12, stage);
}
