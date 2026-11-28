#include "netplayer.h"
#include "network.h"
#include "system.h"
#include "text.h"
#include "language.h"
#include <string.h>
#include <stdio.h>

#include "platform/netlobby.h"

char s_Key_foundnjoin[11] = "foundnjoin";
char s_Key_found1join[11] = "found1join";
char s_Key_foundgather[12] = "foundgather";
char s_Key_gather[7] = "gather";
char s_Key_join[5] = "join";

int g_UsingDirectPlay = 0;

NetPlayerSlot g_NetPlayers[4];

int g_LocalNetPlayerId;

int g_ActiveNetworkPlayerLiveCount;
int g_NetworkPlayerRole;

int g_LobbyReadyPlayers;
int g_LobbyConnectionFlags;

char g_MultiplayerMenuHeaderBuffer[40]; // idb
char g_LobbyStatusTextBuffer[40]; // idb

//----- (00499200) --------------------------------------------------------
int NetPlayer_GetUsingDirectPlayNotZero()
{
    return g_UsingDirectPlay != 0;
}

//----- (00499260) --------------------------------------------------------
void NetPlayer_dpSendIfInitialized(uint8_t netPlayerId, void* messageData, uint32_t messageSize)
{
    if (g_UsingDirectPlay == 2)
        NetPlayer_dpSend(netPlayerId, messageData, messageSize);
}

//----- (00499290) --------------------------------------------------------
void NetPlayer_dpBroadcastPacketToPeersIfActive(void* param_1, uint32_t param_2)
{
    if (g_UsingDirectPlay == 2)
        NetPlayer_dpBroadcastPacketToPeers(param_1, param_2);
}

//----- (004992B0) --------------------------------------------------------
int NetPlayer_dpPoolIncomingPacketIfActive(uint8_t* pSenderIndex, void** ppOutData, uint8_t* pSize)
{
    if (g_UsingDirectPlay == 2)
        return NetPlayer_PollIncomingPacket(pSenderIndex, ppOutData, pSize);
    else
        return 0;
}

static int32_t NetPlayer_GetFirstPeerIndex(void)
{
    int32_t i;
    for (i = 0; i < 4; ++i)
        if (g_NetPlayers[i].isActive && g_LocalNetPlayerId != g_NetPlayers[i].playerNetworkId)
            return i;
    return -1;
}

//----- (00499310) --------------------------------------------------------
int32_t NetPlayer_GetFirstPeerIndexIfActive(void)
{
    if (g_UsingDirectPlay == 2)
        return NetPlayer_GetFirstPeerIndex();
    return -1;
}

//----- (00499330) --------------------------------------------------------
int NetPlayer_GetNextPeerIndex_Wrapped(int startIndex)
{
    if (g_UsingDirectPlay == 2)
        return NetLobby_GetNextPeerIndex(startIndex);
    else
        return -1;
}

static int32_t Net_FindFirstActivePlayer(void)
{
    int32_t i;
    for (i = 0; i < 4; ++i)
        if (g_NetPlayers[i].isActive)
            return i;
    return -1;
}

//----- (00499350) --------------------------------------------------------
int32_t PlayerList_GetFirstId(void)
{
    if (g_UsingDirectPlay == 2)
        return Net_FindFirstActivePlayer();
    return 0;
}

//----- (00499370) --------------------------------------------------------
int PlayerList_GetNextId(int netPlayerId)
{
    if (g_UsingDirectPlay == 2)
        return NetLobby_FindNextActivePlayer(netPlayerId);
    else
        return -1;
}

//----- (00499390) --------------------------------------------------------
int NetPlayer_GetNextActiveIndexIfUsingDp(int startIndex)
{
    if (g_UsingDirectPlay == 2)
        return NetLobby_GetNextActiveIndex(startIndex);
    else
        return 0;
}

static int32_t NetPlayer_GetAcitvePlayerCountPlusOne(void)
{
    return g_ActiveNetworkPlayerLiveCount - 1;
}

//----- (004993B0) --------------------------------------------------------
int32_t NetPlayer_GetActivePlayerCountPlusOneIfActive(void)
{
    if (g_UsingDirectPlay == 2)
        return NetPlayer_GetAcitvePlayerCountPlusOne();
    return 0;
}

static int32_t NetPlayer_GetLocalPlayerIndex(void)
{
    int32_t i;
    for (i = 0; i < 4; ++i)
        if (g_NetPlayers[i].isActive && g_LocalNetPlayerId == g_NetPlayers[i].playerNetworkId)
            return i;
    return -1;
}

//----- (004993D0) --------------------------------------------------------
int32_t NetPlayer_GetLocalPlayerIndexIfUsingDirectPlay(void)
{
    if (g_UsingDirectPlay == 2)
        return NetPlayer_GetLocalPlayerIndex();
    return 0;
}

//----- (004993F0) --------------------------------------------------------
void NetPlayer_DisconnectSlot(int param_1)
{
    if (g_UsingDirectPlay == 2)
        NetLobby_UnregisterPlayerSlot(param_1);
}

//----- (00499410) --------------------------------------------------------
void Network_InitializeLobbyState(int playerRole)
{
    g_NetworkPlayerRole = playerRole;
    if (g_UsingDirectPlay == 1)
        g_UsingDirectPlay = 2;
    g_LobbyReadyPlayers = 0;
    g_LobbyConnectionFlags = 0;
}

//----- (00499450) --------------------------------------------------------
void Network_HostInitiateMatchStart()
{
    NetLobby_RefreshAndSortPlayers();
    if (NetLobby_GetActiveNetworkPlayerCount() > 1)
    {
        NetLobby_BroadcastLoadSignal();
        g_LobbyConnectionFlags = 1;
    }
#ifdef ATG_ENHANCEMENTS
    else if (NetLobby_GetActiveNetworkPlayerCount() == 1)
        g_LobbyConnectionFlags = 1;
#endif
}

//----- (00499470) --------------------------------------------------------
void Network_SetLobbyReadyPlayersTo1()
{
    g_LobbyReadyPlayers = 1;
}

//----- (00499480) --------------------------------------------------------
int32_t Network_PollLobbyEvents()
{
    if (Network_GetNetSystemErrorCode())
        return 4;
    if (g_LobbyReadyPlayers)
        return 5;
    switch (g_NetworkPlayerRole)
    {
    case 0:
        return !NetLobby_CheckForLoadSignal() ? 0 : 3;
    case 1:
        return g_LobbyConnectionFlags == 0 ? 1 : 3;
    default:
        return 4;
    }
}

//----- (004994E0) --------------------------------------------------------
char* Menu_BuildLobbyStatusString()
{
    int32_t playerCount;

    playerCount = NetLobby_GetActiveNetworkPlayerCount() - 1;
    if (!g_NetworkPlayerRole)
        sprintf(g_LobbyStatusTextBuffer, GetLanguageTextString(s_Key_foundgather));
    else if (playerCount == 1)
        sprintf(g_LobbyStatusTextBuffer, GetLanguageTextString(s_Key_found1join));
    else
        sprintf(g_LobbyStatusTextBuffer, GetLanguageTextString(s_Key_foundnjoin), playerCount);
    return g_LobbyStatusTextBuffer;
}

//----- (00499560) --------------------------------------------------------
char* Menu_BuildMultiplayerHeaderString()
{
    sprintf(g_MultiplayerMenuHeaderBuffer, "");
    switch (g_NetworkPlayerRole)
    {
    case 0:
        strcat(g_MultiplayerMenuHeaderBuffer, GetLanguageTextString(s_Key_join));
        break;
    case 1:
        strcat(g_MultiplayerMenuHeaderBuffer, GetLanguageTextString(s_Key_gather));
        break;
    default:
        sys_FatalEngineError(ERR_INVALID_CASE, 235, g_NetworkPlayerRole);
        break;
    }
    return g_MultiplayerMenuHeaderBuffer;
}

//----- (00499630) --------------------------------------------------------
bool Network_GetActivePlayerCountIfNetworkRole1()
{
#ifdef ATG_ENHANCEMENTS
    return g_NetworkPlayerRole == 1 && NetLobby_GetActiveNetworkPlayerCount() >= 1;
#else
    return g_NetworkPlayerRole == 1 && NetLobby_GetActiveNetworkPlayerCount() > 1;
#endif
}

//----- (00499650) --------------------------------------------------------
void Game_ChangeDirectplayState()
{
    if (g_UsingDirectPlay == 2)
        g_UsingDirectPlay = 1;
}

