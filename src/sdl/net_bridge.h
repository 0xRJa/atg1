#ifndef ATG_NET_BRIDGE_H
#define ATG_NET_BRIDGE_H

#include "compat_stdint.h"

/* Host-only extensions of the UDP lobby in net_bridge.c. The retail
   NetLobby_* / NetPlayer_* entry points are declared in platform/netlobby.h. */

/* Direct-connect target ("host" or "host:port"); NULL or "" clears it. */
void NetBridge_SetDirectConnect(const char* text);
/* Nonzero when the selected provider is the direct TCP/IP entry. */
int32_t NetBridge_SelectedProviderIsDirect(void);

#endif
