#ifndef NETLOBBY_H
#define NETLOBBY_H

#include "compat_stdint.h"
#include <Windows.h>
#include "../dx/DPLAY.H"

#pragma pack(push, 1)

typedef struct DiscoveredSessionNode DiscoveredSessionNode;
typedef struct DiscoveredSessionNode
{
	GUID sessionGuid;
	char* pProviderName;
	struct DiscoveredSessionNode* pNext;
} DiscoveredSessionNode;

typedef struct NetworkSessionNode NetworkSessionNode;
typedef struct NetworkSessionNode
{
	GUID guidInstance;
	char sessionName[32];
	struct NetworkSessionNode* pNextNode;
} NetworkSessionNode;

#pragma pack(pop)

#ifdef __cplusplus
extern "C" {
#endif

	void NetLobby_BroadcastLoadSignal();
	char* NetLobby_GetLinkedListItemByIndex(int32_t index);
	int NetLobby_GetAvailableServerCount();
	int NetLobby_ConnectToSession(int sessionIndex);
	char* NetLobby_GetSessionNameByIndex(int param_1);
	BOOL NetLobby_RefreshAvailableSessions();
	int NetLobby_InitializeDirectPlayConnection(int providerIndex);
	void NetLobby_RefreshAndSortPlayers();
	void NetLobby_ShutdownDirectPlay();
	void NetLobby_ZeroNetworkDirectplayGlobals();
	int NetPlayer_SynchronizeStage_PingHandshake();
	int NetLobby_GetActiveNetworkPlayerCount();
	int Network_GetNetSystemErrorCode();
	BOOL NetLobby_CheckForLoadSignal();
	void NetLobby_UnregisterPlayerSlot(int playerSlotIdx);
	int NetLobby_GetNextActiveIndex(int startIndex);
	int NetLobby_FindNextActivePlayer(int startingPlayerId);
	int NetLobby_GetNextPeerIndex(int startingPlayerId);
	int NetPlayer_PollIncomingPacket(byte* pSenderIndex, void** outpPacketData, byte* outPacketSize);
	void NetPlayer_dpBroadcastPacketToPeers(LPVOID messageData, DWORD messageSize);
	void NetPlayer_dpSend(byte playerIdx, LPVOID pMessageData, DWORD messageSize);
	void NetLobby_DisconnectSession();
	int NetLobby_ConnectToHostSession(const char* a1);
	int NetLobby_CreateLocalPlayer(char* pPlayerName);
	int NetLobby_GetDiscoveredSessionCount();
	BOOL NetLobby_EnumerateNetworkProviders();

#ifdef __cplusplus
}
#endif

#endif