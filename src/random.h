#ifndef GAME_RANDOM_H
#define GAME_RANDOM_H

#include "xport.h"

void random_reset(void);
void random_seed(uint32 seed);
uint32 random_next(void);

#endif
