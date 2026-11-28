#ifndef NETPLAYER_H
#define NETPLAYER_H

#include "compat_stdint.h"

#pragma pack(push, 1)

typedef struct NetPlayerSlot
{
	int32_t playerNetworkId;
	int32_t isActive;
} NetPlayerSlot;

#pragma pack(pop)

extern int32_t g_ActiveNetworkPlayerLiveCount;
extern int32_t g_LocalNetPlayerId;
extern NetPlayerSlot g_NetPlayers[4];

void Game_ChangeDirectplayState();
int32_t PlayerList_GetNextId(int32_t netPlayerId);
int32_t PlayerList_GetFirstId(void);
int32_t NetPlayer_GetFirstPeerIndexIfActive(void);
int32_t NetPlayer_GetNextPeerIndex_Wrapped(int32_t startIndex);
int32_t NetPlayer_GetActivePlayerCountPlusOneIfActive(void);
void NetPlayer_DisconnectSlot(int32_t param_1);
void Network_InitializeLobbyState(int32_t playerRole);
void NetPlayer_dpBroadcastPacketToPeersIfActive(void* param_1, uint32_t param_2);
int32_t NetPlayer_GetUsingDirectPlayNotZero();
void NetPlayer_dpSendIfInitialized(uint8_t netPlayerId, void* messageData, uint32_t messageSize);
int32_t NetPlayer_dpPoolIncomingPacketIfActive(uint8_t* pSenderIndex, void** ppOutData, uint8_t* pSize);
int32_t NetPlayer_GetNextActiveIndexIfUsingDp(int32_t startIndex);
int32_t NetPlayer_GetLocalPlayerIndexIfUsingDirectPlay(void);
char* Menu_BuildMultiplayerHeaderString();
bool Network_GetActivePlayerCountIfNetworkRole1();
void Network_HostInitiateMatchStart();
void Network_SetLobbyReadyPlayersTo1();
int32_t Network_PollLobbyEvents();
char* Menu_BuildLobbyStatusString();

#endif