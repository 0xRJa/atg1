#include "network.h"
/* TU-state: keeps HUD_SetupChatPromptLine byte-exact with retail MSVC 4.2. */
#include "script.h"
#include "system.h"
#include "hud.h"
#include <time.h>
#include <stdio.h>
#include "menu.h"
#include "netplayer.h"
#include "player.h"
#include "scriptparse.h"

#include "platform/netlobby.h"
#include "language.h"

char s_ChatPrompt[4] = "->:";

int g_NetworkRole;

int g_IsNetworkSystemInitialized = 0;

uint8_t g_MatchFrameCount;

int g_NetworkSlotConfirmed[4];
int g_NetworkSlotLastHeartbeat[4];

int g_ClientMapConfigReceivedMap[4];
int g_NetPlayerReadyStateMap[4];

int g_ClientRetryTimestampMap[4];
int g_LocalLastPacket;

PeerPacketStaging g_NetworkPeerStagingPool[4];

int g_NetPlayerRetryTimestampMap[4];
int g_NetworkSlotActiveFlags[4];
int g_NetPlayerCharacterSyncedMap[4];
int g_ClientCharacterSyncAckMap[4];

char g_ChatBuffer[20];
int g_LocalPreviousPacket;

//----- (0041D560) --------------------------------------------------------
void Net_SetNetworkRole(int role)
{
    g_NetworkRole = role;
}

//----- (0041D570) --------------------------------------------------------
void NetPlayer_InitializeSessionState()
{
    int32_t ActivePlayerCountPlusOneIfActive; // eax

    if (g_DirectPlayEnabled)
    {
        g_LocalPlayerId = NetPlayer_GetLocalPlayerIndexIfUsingDirectPlay();
        ActivePlayerCountPlusOneIfActive = NetPlayer_GetActivePlayerCountPlusOneIfActive();
        g_ActiveNetworkPlayerCount = ActivePlayerCountPlusOneIfActive + 1;
        g_GamePlayerCount = ActivePlayerCountPlusOneIfActive + 1;
    }
    else
    {
        g_LocalPlayerId = 0;
        g_ActiveNetworkPlayerCount = 1;
        g_GamePlayerCount = 1;
    }
    g_MatchFrameCount = 0;
}

static void Net_CleanupSession(void)
{
    if (g_IsNetworkSystemInitialized)
    {
        if (g_UsingDirectPlay)
            NetLobby_ShutdownDirectPlay();
        g_IsNetworkSystemInitialized = 0;
    }
}

#ifndef ATG_ENHANCEMENTS
/* DirectPlay state lives in platform/netlobby.cpp. The SDL host supplies its own
   DirectPlay_DisposeIfNetGame in src/sdl/net_bridge.c. */
extern LPDIRECTPLAY g_pDirectPlayBase;
extern LPDIRECTPLAY2 g_pDirectPlay;
extern int g_bIsNetPlayerCreated;
extern int g_NetSystemErrorCode;

/* Retail keeps the COM teardown (00467300) and the DirectPlay-mode check
   (004992E0) as separate routines that DirectPlay_DisposeIfNetGame tail-calls. */
static void DirectPlayVirtualInterfaceComDisposal(void)
{
    int v0; // eax
    int v1; // eax

    if (g_pDirectPlayBase)
    {
        if (!g_bIsNetPlayerCreated)
            goto LABEL_14;

        v0 = IDirectPlay2_DestroyPlayer(g_pDirectPlay, g_LocalNetPlayerId);

        if (v0 > -2005466896)
        {
            if (v0 != -2005466856 && v0)
                goto LABEL_11;
        }
        else if (v0 != -2005466896 && v0 != -2005466916)
        {
        LABEL_11:
            g_NetSystemErrorCode = 1;
        LABEL_13:
            g_LocalNetPlayerId = 0;
            g_bIsNetPlayerCreated = 0;
        LABEL_14:

            v1 = IDirectPlay2_Close(g_pDirectPlay);

            if (v1 > -2005466896)
            {
                if (v1 != -2005466856 && v1)
                    goto LABEL_20;
            }
            else if (v1 != -2005466896 && v1 != -2005466916)
            {
            LABEL_20:
                g_NetSystemErrorCode = 1;
            LABEL_22:
                IDirectPlay2_Release(g_pDirectPlay);
                IDirectPlay_Release(g_pDirectPlayBase);

                g_pDirectPlayBase = 0;
                g_pDirectPlay = 0;
                return;
            }
            g_NetSystemErrorCode = 0;
            goto LABEL_22;
        }
        g_NetSystemErrorCode = 0;
        goto LABEL_13;
    }
}

static void DirectPlay_DisposeIfUsing(void)
{
    if (g_UsingDirectPlay == 2)
        DirectPlayVirtualInterfaceComDisposal();
}

//----- (0041D5C0) --------------------------------------------------------
void DirectPlay_DisposeIfNetGame()
{
    if (g_DirectPlayEnabled)
        DirectPlay_DisposeIfUsing();
}
#endif

//----- (0041D5D0) --------------------------------------------------------
void Shutdown_Network()
{
    if (g_DirectPlayEnabled)
        Net_CleanupSession();
}

static void SetupDirectPlayGlobals(void)
{
    NetLobby_ZeroNetworkDirectplayGlobals();
    g_UsingDirectPlay = 1;
    g_IsNetworkSystemInitialized = 1;
}

//----- (0041D5E0) --------------------------------------------------------
void Startup_SetupDirectplayGlobals()
{
    if (g_DirectPlayEnabled)
        SetupDirectPlayGlobals();
}

//----- (00499670) --------------------------------------------------------
void Net_SyncSessionHeartbeat_Noop() {}

//----- (0041D5F0) --------------------------------------------------------
void Net_SyncSessionHeartbeat(int32_t* pPlayerCommandTable)
{
    uint8_t packetType;
    NetPacket_GameInput inputPacket;
    clock_t now;
    int32_t peerCount;
    NetPacket_GameInput* input;
    NetPacket_GameInput* packet;
    uint32_t requestedFrame;
    int32_t packetBytes;
    int32_t confirmedCount;
    int32_t retrySlot;
    NetPacket_GameInput requestPacket;
    uint8_t packetSize;
    uint8_t senderIndex;
    clock_t startTime;
    int32_t slot;
    int32_t lostSlot;

    if (g_DirectPlayEnabled)
    {
        Net_SyncSessionHeartbeat_Noop();
        if (g_ActiveNetworkPlayerCount > 1)
        {
            /* The packets are the packed NetPacket_GameInput, so host compilers
               send the same 7-/5-byte wire layout as retail. */
            g_LocalPreviousPacket = g_LocalLastPacket;
            g_LocalLastPacket = pPlayerCommandTable[g_LocalPlayerId];
            inputPacket.packetType = 0;
            inputPacket.data.input.frameTick = g_MatchFrameCount;
            inputPacket.data.input.commandMask = pPlayerCommandTable[g_LocalPlayerId];
            inputPacket.data.input.checksum = inputPacket.data.input.frameTick + inputPacket.data.input.commandMask + inputPacket.packetType;
            packetBytes = inputPacket.data.input.commandMask == 0 ? 3 : 7;
            NetPlayer_dpBroadcastPacketToPeersIfActive(&inputPacket, packetBytes);
            confirmedCount = 0;
            startTime = clock();
            for (slot = NetPlayer_GetFirstPeerIndexIfActive(); slot >= 0; slot = NetPlayer_GetNextPeerIndex_Wrapped(slot))
            {
                if (g_NetworkSlotActiveFlags[slot])
                {
                    if (g_MatchFrameCount != g_NetworkPeerStagingPool[slot].frameTick)
                        sys_FatalEngineError(ERR_INVALID_CYCLE_RECEIVED, 64, g_NetworkPeerStagingPool[slot].frameTick);
                    pPlayerCommandTable[slot] = g_NetworkPeerStagingPool[slot].commandPacket;
                    g_NetworkSlotActiveFlags[slot] = 0;
                    ++confirmedCount;
                    g_NetworkSlotConfirmed[slot] = 1;
                }
                else
                {
                    g_NetworkSlotConfirmed[slot] = 0;
                    g_NetworkSlotLastHeartbeat[slot] = startTime;
                }
            }
            if (NetPlayer_GetActivePlayerCountPlusOneIfActive() != confirmedCount)
            {
                while (1)
                {
                    now = clock();
                    if (NetPlayer_dpPoolIncomingPacketIfActive(&senderIndex, (void**)&packet, &packetSize))
                    {
                        packetType = packet->packetType;
                        switch (packetType)
                        {
                        case 0:
                            input = packet;
                            if (packetSize < 7)
                                input->data.input.commandMask = 0;
                            if ((uint8_t)(input->packetType + input->data.input.commandMask + input->data.input.frameTick)
                                == input->data.input.checksum)
                            {
                                if (g_MatchFrameCount == input->data.input.frameTick && !g_NetworkSlotConfirmed[senderIndex])
                                {
                                    pPlayerCommandTable[senderIndex] = input->data.input.commandMask;
                                    g_NetworkSlotConfirmed[senderIndex] = 1;
                                    ++confirmedCount;
                                }
                                else if (input->data.input.frameTick == (g_MatchFrameCount == 255 ? 0 : g_MatchFrameCount + 1)
                                         && !g_NetworkSlotActiveFlags[senderIndex])
                                {
                                    g_NetworkSlotActiveFlags[senderIndex] = 1;
                                    g_NetworkPeerStagingPool[senderIndex].commandPacket = input->data.input.commandMask;
                                    g_NetworkPeerStagingPool[senderIndex].frameTick = input->data.input.frameTick;
                                }
                            }
                            break;
                        case 1:
                            requestedFrame = packet->data.requestedFrame;
                            if ((uint8_t)(g_MatchFrameCount ? g_MatchFrameCount - 1 : 255) == requestedFrame
                                || g_MatchFrameCount == requestedFrame)
                            {
                                inputPacket.packetType = 0;
                                if (requestedFrame == g_MatchFrameCount)
                                    inputPacket.data.input.commandMask = g_LocalLastPacket;
                                else if (requestedFrame == (uint32_t)(g_MatchFrameCount == 0 ? 255 : g_MatchFrameCount - 1))
                                    inputPacket.data.input.commandMask = g_LocalPreviousPacket;
                                else
                                    sys_FatalEngineError(ERR_INVALID_CYCLE_RECEIVED, 66, requestedFrame);
                                inputPacket.data.input.frameTick = requestedFrame;
                                inputPacket.data.input.checksum = inputPacket.data.input.commandMask + inputPacket.data.input.frameTick + inputPacket.packetType;
                                NetPlayer_dpSendIfInitialized(senderIndex, &inputPacket, inputPacket.data.input.commandMask == 0 ? 3 : 7);
                                g_NetworkSlotLastHeartbeat[senderIndex] = now;
                            }
                            break;
                        default:
                            break;
                        }
                    }
                    if (NetPlayer_GetActivePlayerCountPlusOneIfActive() == confirmedCount)
                        break;
                    if (now - startTime > 12000)
                    {
                        for (lostSlot = NetPlayer_GetFirstPeerIndexIfActive(); lostSlot >= 0; lostSlot = NetPlayer_GetNextPeerIndex_Wrapped(lostSlot))
                        {
                            if (!g_NetworkSlotConfirmed[lostSlot])
                            {
                                sprintf(g_szStringScratchpad, GetLanguageTextString("connlost"), Player_GetPlayerName(lostSlot));
                                HUD_PrintTextMessage(g_szStringScratchpad, 3u);
                                Player_ReleaseSessionOwnership(lostSlot);
                                NetPlayer_DisconnectSlot(lostSlot);
                            }
                        }
                        break;
                    }
                    for (retrySlot = NetPlayer_GetFirstPeerIndexIfActive(); retrySlot >= 0; retrySlot = NetPlayer_GetNextPeerIndex_Wrapped(retrySlot))
                    {
                        if (!g_NetworkSlotConfirmed[retrySlot] && now - g_NetworkSlotLastHeartbeat[retrySlot] > 250)
                        {
                            requestPacket.data.requestedFrame = g_MatchFrameCount;
                            requestPacket.packetType = 1;
                            NetPlayer_dpSendIfInitialized(retrySlot, &requestPacket, 5u);
                            g_NetworkSlotLastHeartbeat[retrySlot] = now;
                        }
                    }
                }
            }
            peerCount = NetPlayer_GetActivePlayerCountPlusOneIfActive();
            g_ActiveNetworkPlayerCount = peerCount + 1;
        }
    }
    if (g_MatchFrameCount == 255)
        g_MatchFrameCount = 0;
    else
        ++g_MatchFrameCount;
}

/* Retail synchronization tail chunk at 004992F0. */
static int32_t NetPlayer_SyncronizeStageIfUsingDp(void)
{
    if (g_UsingDirectPlay == 2)
        return NetPlayer_SynchronizeStage_PingHandshake();
    return 0;
}

//----- (0041DA10) --------------------------------------------------------
int32_t NetPlayer_BeginSyncronizeStageIfNetworkGame(void)
{
    if (!g_DirectPlayEnabled || g_ActiveNetworkPlayerCount <= 1)
        return 1;
    {
        int32_t slot;
        for (slot = 0; slot < 4; ++slot)
            g_NetworkSlotActiveFlags[slot] = 0;
    }
    return NetPlayer_SyncronizeStageIfUsingDp();
}

//----- (0041DA50) --------------------------------------------------------
int32_t NetPlayer_SynchronizeStage_GameConfig(void)
{
    int32_t result;
    int32_t slot;
    NetPacket_ClientSync* clientSync;
    uint8_t pSize;
    uint8_t ackPacket;
    NetPacket_HostConfig* hostConfig;
    uint8_t senderIndex;
    NetLobbyPacket config;

    if (g_DirectPlayEnabled)
    {
        result = 0;
        if (g_ActiveNetworkPlayerCount > 1)
        {
            if (g_LocalPlayerId)
                Player_SelectCharacter(g_LocalPlayerId, PlayerSettings_GetSelectedCharacterProfile()->characterName,
                                       PlayerSettings_GetSelectedCharacterIndex());
            switch (g_NetworkRole)
            {
            case 0:
            {
                clock_t now;
                int32_t readyCount;
                int32_t syncedCount;
                clock_t retryStart;
                uint8_t* packet;
                readyCount = 0;
                syncedCount = 0;
                ackPacket = 4;
                retryStart = clock();
                config.host.packetType = 2;
                config.host.characterId = Player_GetSelectedCharacter(0);
                strcpy(config.host.playerName, Player_GetPlayerName(0));
                config.host.mapId = Game_GetOverridenMissionId();
                PlayerSettings_GetSessionWinConditions(&config.host.winConditionType, &config.host.targetLimitValue);
                NetPlayer_dpBroadcastPacketToPeersIfActive(&config, 0x18u);
                for (slot = NetPlayer_GetFirstPeerIndexIfActive(); slot >= 0; slot = NetPlayer_GetNextPeerIndex_Wrapped(slot))
                {
                    g_NetPlayerCharacterSyncedMap[slot] = 0;
                    g_NetPlayerReadyStateMap[slot] = 0;
                    g_NetPlayerRetryTimestampMap[slot] = retryStart;
                }
                while (1)
                {
                    if (NetPlayer_GetActivePlayerCountPlusOneIfActive() <= readyCount
                        && NetPlayer_GetActivePlayerCountPlusOneIfActive() <= syncedCount)
                    {
                        result = 1;
                        break;
                    }
                    now = clock();
                    if (NetPlayer_dpPoolIncomingPacketIfActive(&senderIndex, (void**)&packet, &pSize))
                    {
                        switch (*packet)
                        {
                        case 3:
                            if (!g_NetPlayerCharacterSyncedMap[senderIndex])
                            {
                                clientSync = (NetPacket_ClientSync*)packet;
                                ++syncedCount;
                                g_NetPlayerCharacterSyncedMap[senderIndex] = 1;
                                Player_SelectCharacter(senderIndex, clientSync->playerName, clientSync->characterId);
                            }
                            NetPlayer_dpSendIfInitialized(senderIndex, &ackPacket, 1u);
                            break;
                        case 5:
                            if (!g_NetPlayerReadyStateMap[senderIndex])
                            {
                                ++readyCount;
                                g_NetPlayerReadyStateMap[senderIndex] = 1;
                            }
                            break;
                        }
                    }
                    if (now - retryStart > 8000)
                    {
                        result = 0;
                        break;
                    }
                    for (slot = NetPlayer_GetFirstPeerIndexIfActive(); slot >= 0; slot = NetPlayer_GetNextPeerIndex_Wrapped(slot))
                    {
                        if (!g_NetPlayerReadyStateMap[slot] && now - g_NetPlayerRetryTimestampMap[slot] > 500)
                        {
                            g_NetPlayerRetryTimestampMap[slot] = now;
                            NetPlayer_dpSendIfInitialized(slot, &config, 0x18u);
                        }
                    }
                }
                break;
            }
            case 1:
            {
                clock_t now;
                int32_t readyCount;
                clock_t retryStart;
                int32_t syncedCount;
                uint8_t* packet;
                readyCount = 0;
                syncedCount = 0;
                config.client.packetType = 3;
                strcpy(config.client.playerName, Player_GetPlayerName(g_LocalPlayerId));
                config.client.characterId = Player_GetSelectedCharacter(g_LocalPlayerId);
                retryStart = clock();
                NetPlayer_dpBroadcastPacketToPeersIfActive(&config, 0x11u);
                for (slot = NetPlayer_GetFirstPeerIndexIfActive(); slot >= 0; slot = NetPlayer_GetNextPeerIndex_Wrapped(slot))
                {
                    g_ClientCharacterSyncAckMap[slot] = 0;
                    g_ClientMapConfigReceivedMap[slot] = 0;
                    g_ClientRetryTimestampMap[slot] = retryStart;
                }
                while (1)
                {
                    if (NetPlayer_GetActivePlayerCountPlusOneIfActive() <= syncedCount
                        && NetPlayer_GetActivePlayerCountPlusOneIfActive() <= readyCount)
                    {
                        result = 1;
                        break;
                    }
                    now = clock();
                    if (NetPlayer_dpPoolIncomingPacketIfActive(&senderIndex, (void**)&packet, &pSize))
                    {
                        switch (*packet)
                        {
                        case 2:
                            if (!g_ClientMapConfigReceivedMap[senderIndex])
                            {
                                hostConfig = (NetPacket_HostConfig*)packet;
                                ++syncedCount;
                                g_ClientMapConfigReceivedMap[senderIndex] = 1;
                                Player_SelectCharacter(senderIndex, hostConfig->playerName, hostConfig->characterId);
                                Game_OverrideCurrentMissionId(hostConfig->mapId);
                                PlayerSettings_InitializeMultiplayerRulesByMapId(hostConfig->mapId, hostConfig->winConditionType,
                                                                                 hostConfig->targetLimitValue);
                            }
                            ackPacket = 5;
                            NetPlayer_dpSendIfInitialized(senderIndex, &ackPacket, 1u);
                            break;
                        case 3:
                            if (!g_ClientMapConfigReceivedMap[senderIndex])
                            {
                                clientSync = (NetPacket_ClientSync*)packet;
                                ++syncedCount;
                                g_ClientMapConfigReceivedMap[senderIndex] = 1;
                                Player_SelectCharacter(senderIndex, clientSync->playerName, clientSync->characterId);
                            }
                            ackPacket = 4;
                            NetPlayer_dpSendIfInitialized(senderIndex, &ackPacket, 1u);
                            break;
                        case 4:
                            if (!g_ClientCharacterSyncAckMap[senderIndex])
                            {
                                ++readyCount;
                                g_ClientCharacterSyncAckMap[senderIndex] = 1;
                            }
                            break;
                        }
                    }
                    if (now - retryStart > 8000)
                    {
                        result = 0;
                        break;
                    }
                    for (slot = NetPlayer_GetFirstPeerIndexIfActive(); slot >= 0; slot = NetPlayer_GetNextPeerIndex_Wrapped(slot))
                    {
                        if (!g_ClientCharacterSyncAckMap[slot] && now - g_ClientRetryTimestampMap[slot] > 500)
                        {
                            g_ClientRetryTimestampMap[slot] = now;
                            NetPlayer_dpSendIfInitialized(slot, &config, 0x11u);
                        }
                    }
                }
                break;
            }
            default:
                sys_FatalEngineError(ERR_INVALID_CASE, 144, g_NetworkRole);
                break;
            }
        }
#ifdef ATG_ENHANCEMENTS
        else
            result = 1;
#endif
    }
    else
        result = 1;
    return result;
}

//----- (0041DF10) --------------------------------------------------------
void HUD_SetupChatPromptLine(int32_t commandCode)
{
    int32_t ActivePlayerCountPlusOneIfActive; // esi
    int32_t NextActiveIndexIfUsingDp; // ebx
    int32_t v3; // edi
    int32_t ActiveProcessingPlayer; // esi
    char* PlayerName; // eax
    char* ProcessingPlayerName; // eax
    int32_t v8; // edi
    int32_t v9; // esi
    uint32_t prefixLength;

    ActivePlayerCountPlusOneIfActive = NetPlayer_GetActivePlayerCountPlusOneIfActive();
#ifdef ATG_ENHANCEMENTS
    /* A solo host has live count 1, so the count above is 0 and this function
       returns without a prompt. Treat that session as large enough for the
       everyone line ("->:") so the pager can be tried with one player. */
    if (commandCode == -1
        && !ActivePlayerCountPlusOneIfActive
        && g_UsingDirectPlay == 2
        && g_ActiveNetworkPlayerLiveCount >= 1)
        ActivePlayerCountPlusOneIfActive = 2;
#endif
    if (ActivePlayerCountPlusOneIfActive)
    {
        if (Player_IsActiveProcessingLocalPlayer())
        {
            if (commandCode == -1 && ActivePlayerCountPlusOneIfActive > 1)
            {
                NextActiveIndexIfUsingDp = -1;
                strcpy(g_ChatBuffer, s_ChatPrompt);
            }
            else
            {
                v3 = commandCode - 1;
                ActiveProcessingPlayer = Game_GetActiveProcessingPlayer();
                NextActiveIndexIfUsingDp = NetPlayer_GetNextActiveIndexIfUsingDp(ActiveProcessingPlayer);
                if (commandCode - 1 > 0)
                {
                    do
                    {
                        NextActiveIndexIfUsingDp = NetPlayer_GetNextActiveIndexIfUsingDp(NextActiveIndexIfUsingDp);
                        if (NextActiveIndexIfUsingDp == ActiveProcessingPlayer)
                            NextActiveIndexIfUsingDp = NetPlayer_GetNextActiveIndexIfUsingDp(NextActiveIndexIfUsingDp);
                        --v3;
                    } while (v3);
                }
                PlayerName = Player_GetPlayerName(NextActiveIndexIfUsingDp);
                sprintf(g_ChatBuffer, "->%s:", PlayerName);
            }
        }
        else
        {
            ProcessingPlayerName = ActivePlayer_GetProcessingPlayerName();
            sprintf(g_ChatBuffer, "%s:", ProcessingPlayerName);
            if (commandCode == -1 && ActivePlayerCountPlusOneIfActive > 1)
            {
                NextActiveIndexIfUsingDp = -1;
            }
            else
            {
                v8 = commandCode - 1;
                v9 = Game_GetActiveProcessingPlayer();
                NextActiveIndexIfUsingDp = NetPlayer_GetNextActiveIndexIfUsingDp(v9);
                if (commandCode - 1 > 0)
                {
                    do
                    {
                        NextActiveIndexIfUsingDp = NetPlayer_GetNextActiveIndexIfUsingDp(NextActiveIndexIfUsingDp);
                        if (NextActiveIndexIfUsingDp == v9)
                            NextActiveIndexIfUsingDp = NetPlayer_GetNextActiveIndexIfUsingDp(NextActiveIndexIfUsingDp);
                        --v8;
                    } while (v8);
                }
            }
        }

        prefixLength = strlen(g_ChatBuffer);

        HUD_AllocateMessageLine_TickerPager(NextActiveIndexIfUsingDp, g_ChatBuffer, 50 - prefixLength, prefixLength);
    }
}