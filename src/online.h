#pragma once
#include "xport.h"

#if USE_NET
    #include "net.h"

enum
{
    ONLINE_BACK,
    ONLINE_LOCAL,
    ONLINE_START
};

extern NET_SESSION *online, *directory_session, *nearby_session;
extern char online_status[96];
sint32 online_menu(void);
sint32 online_begin(void);
sint32 online_step(XportDesktopInput inputs[4]);
void online_end(void);
void online_close(void);
void online_poll(void);
void online_watch_quit(void);
uint32 online_capacity(void);
uint32 online_present(uint32 slot);
uint32 online_slot(void);
sint32 online_coop(void);
void online_hit(uint32 slot, uint32 direction);
void online_reset_npcs(void);
void online_kill_npc(uint32 object);
void online_sync_npc(uint32 object);
sint32 online_playing(void);
sint32 online_paused(void);
void online_pause_draw(void);
void online_loading(const char *text);
const char *online_name(uint32 slot);
const char *online_character(uint32 index);
#else
    #define online_hit(slot, direction) ((void)0)
    #define online_reset_npcs() ((void)0)
    #define online_kill_npc(object) ((void)0)
    #define online_sync_npc(object) ((void)0)
    #define online_capacity() 2u
    #define online_present(slot) 1
    #define online_playing() 0
    #define online_poll() ((void)0)
    #define online_paused() 0
    #define online_pause_draw() ((void)0)
#endif
