#ifndef NETWORK_H
#define NETWORK_H

#include "compat_stdint.h"

#pragma pack(push, 1)

typedef struct NetPacket_GameInputData
{
	uint8_t frameTick;
	uint8_t checksum;
	uint32_t commandMask;
} NetPacket_GameInputData;

/* 591 */
typedef union NetPacket_GameInputUnion
{
	uint32_t requestedFrame;
	NetPacket_GameInputData input;
} NetPacket_GameInputUnion;

/* 589 */
typedef struct NetPacket_GameInput
{
	uint8_t packetType;
	NetPacket_GameInputUnion data;
} NetPacket_GameInput;

typedef struct NetPacket_HostConfig
{
  uint8_t packetType;
  uint8_t characterId;
  char playerName[15];
  int16_t mapId;
  uint8_t winConditionType;
  int32_t targetLimitValue;
} NetPacket_HostConfig;

/* 596 */
typedef struct NetPacket_ClientSync
{
  uint8_t packetType;
  uint8_t characterId;
  char playerName[15];
} NetPacket_ClientSync;

/* 597 */
typedef union NetLobbyPacket
{
  NetPacket_HostConfig host;
  NetPacket_ClientSync client;
  char raw[24];
} NetLobbyPacket;

#pragma pack(pop)

#pragma pack(push, 1)

typedef struct PeerPacketStaging
{
	uint8_t packetType;
	uint8_t frameTick;
	uint8_t checksum;
	uint32_t commandPacket;
} PeerPacketStaging;

#pragma pack(pop)

extern int32_t g_UsingDirectPlay;

void Startup_SetupDirectplayGlobals();
void Net_SetNetworkRole(int32_t role);
void NetPlayer_InitializeSessionState();
void Shutdown_Network();
int32_t NetPlayer_BeginSyncronizeStageIfNetworkGame(void);
int32_t NetPlayer_SynchronizeStage_GameConfig(void);
void Net_SyncSessionHeartbeat(int32_t* pPlayerCommandTable);
void HUD_SetupChatPromptLine(int32_t commandCode);

void DirectPlay_DisposeIfNetGame();

#endif
