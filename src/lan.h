#pragma once
#include "online.h"

#if USE_NET
sint32 lan_start(void);
void lan_close(void);
uint32 lan_slot(void);
sint32 lan_coop(void);
sint32 lan_active(void);
sint32 lan_step(void);
const XportDesktopInput *lan_input(uint32 slot);
#else
    #define lan_slot() 0
    #define lan_coop() 0
    #define lan_active() 0
    #define lan_start() 0
    #define lan_close() ((void)0)
    #define lan_step() 1
#endif
