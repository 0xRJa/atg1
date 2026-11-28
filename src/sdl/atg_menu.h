#ifndef ATG_MENU_H
#define ATG_MENU_H

#include "compat_stdint.h"
#include "net_bridge.h"

/* UI_HandleMainMenuInput is declared in menu.h.
   This file defines it when ATG_ENHANCEMENTS keeps the 1997 body out of menu.c. */

void AtgMenu_NoteKey(int32_t keyPress);
void AtgMenu_ResetDirectConnect(void);
void AtgMenu_LoadPublisherLogos(const char* bmgAsset, const char* dmaAsset);
void AtgMenu_TickDirectConnect(uint32_t inputFlags);

#endif
