#include "random.h"
#include "psx.h"
#include "xport_trace.h"

static uint32 random_state;

void random_reset(void)
{
    random_state = 0u;
}

void random_seed(uint32 seed)
{
    FUNCTION_MARKER(0x8001555C, "SLUS_009.74");
    random_state = seed;
}

uint32 random_next(void)
{
    FUNCTION_MARKER(0x8001552C, "SLUS_009.74");
    return (uint32)psyq_rand_next(&random_state);
}
