#include "netlobby.h"
#include "../netplayer.h"
#include "../network.h"
#include "../globals.h"
#include <string.h>
#include <time.h>

/* Original DirectPlay link. Leave ATG_COMP_ALL unset for the SDL host and msvc42 objects. */
#ifdef ATG_COMP_ALL
#pragma comment(lib, "dplayx.lib")
#pragma comment(lib, "dxguid.lib")
#endif

GUID GTA1_DirectPlay_AppGUID = { 585055040u, 13842u, 4559u, { 174u, 200u, 0u, 0u, 192u, 102u, 145u, 173u } };

char* ptr_s_LetsGoText = "Let's go!";
char* ptr_s_IsYourSeatbeltFastened = "Is your seatbelt fastened?";

/* C linkage: network.c (DirectPlay_DisposeIfNetGame) uses these. */
extern "C" {
LPDIRECTPLAY g_pDirectPlayBase;
LPDIRECTPLAY2 g_pDirectPlay;

int g_bIsNetPlayerCreated;
int g_NetSystemErrorCode;
}

DiscoveredSessionNode* g_NetProviderListHead;

int g_NetLobbyDiscoveredSessionCount;
int g_pNetworkAvailableServerCount;

NetworkSessionNode* g_pNetworkSessionListHead;

void* g_NetIncomingPacketBuffer;

int g_NetSystemHasErrorCode;

//----- (004664B0) --------------------------------------------------------
BOOL __stdcall NetLobby_EnumProvidersCallback(
    LPGUID pProviderGuid,
    LPSTR pProviderName,
    DWORD dwMajorVersion,
    DWORD dwMinorVersion,
    LPVOID pContext)
{
    // 1. Allocate new node (0x18 = 24 bytes) using C++ operator new
    DiscoveredSessionNode* pNewNode = new DiscoveredSessionNode;

    // 2. Direct struct copy of 16-byte GUID (replaces raw DWORD array offset math)
    pNewNode->sessionGuid = *pProviderGuid;

    // 3. Allocate and copy provider name string buffer
    pNewNode->pProviderName = new char[strlen(pProviderName) + 1];
    strcpy(pNewNode->pProviderName, pProviderName);

    // 4. Prepend new node to head of linked list
    pNewNode->pNext = g_NetProviderListHead;
    g_NetProviderListHead = pNewNode;

    // 5. Update session counter
    ++g_NetLobbyDiscoveredSessionCount;

    return TRUE;
}

//----- (00466410) --------------------------------------------------------
BOOL NetLobby_EnumerateNetworkProviders()
{
    // 1. Free existing linked list and allocated string buffers
    DiscoveredSessionNode* pCurr = g_NetProviderListHead;
    while (pCurr != NULL)
    {
        DiscoveredSessionNode* pNext = pCurr->pNext;
        delete[] pCurr->pProviderName; // Matches new char[] from callback
        delete pCurr;                   // Matches new DiscoveredSessionNode
        pCurr = pNext;
    }

    g_NetProviderListHead = NULL;
    g_NetLobbyDiscoveredSessionCount = 0;

    // 2. Enumerate installed DirectPlay service providers
    HRESULT hr = DirectPlayEnumerate(NetLobby_EnumProvidersCallback, NULL);

    // 3. Handle expected/non-fatal DirectPlay HRESULT values:
    // - 0x00000000 (0)           : DP_OK
    // - 0x88760118 (-2005466856) : DPERR_NONEWSESSIONS
    // - 0x887600F0 (-2005466896) : DPERR_USERCANCEL
    // - 0x887600DC (-2005466916) : DPERR_NOCONNECTION
    if (hr == DP_OK ||
        hr == (HRESULT)0x88760118 ||
        hr == (HRESULT)0x887600F0 ||
        hr == (HRESULT)0x887600DC)
    {
        g_NetSystemErrorCode = 0;
        return TRUE;
    }

    g_NetSystemErrorCode = 1;
    return FALSE;
}

//----- (00466550) --------------------------------------------------------
int NetLobby_GetDiscoveredSessionCount()
{
    return g_NetLobbyDiscoveredSessionCount;
}

//----- (00466560) --------------------------------------------------------
char* NetLobby_GetLinkedListItemByIndex(int32_t index)
{
    DiscoveredSessionNode* v1; // ecx
    int32_t v2; // eax

    v1 = g_NetProviderListHead;
    v2 = index;
    if (index > 0)
    {
        do
        {
            v1 = v1->pNext;
            --v2;
        } while (v2);
    }
    if (v1)
        return v1->pProviderName;
    else
        return 0;
}

//----- (00466580) --------------------------------------------------------
int NetLobby_InitializeDirectPlayConnection(int providerIndex)
{
    int v1; // eax
    DiscoveredSessionNode* v2; // esi
    int v3; // eax
    int v4; // eax
    int v5; // eax
    int v7; // eax

    v1 = providerIndex;
    v2 = g_NetProviderListHead;
    if (providerIndex > 0)
    {
        do
        {
            v2 = v2->pNext;
            --v1;
        } while (v1);
    }
    if (g_pDirectPlayBase)
    {
        if (!g_bIsNetPlayerCreated)
            goto LABEL_14;

        v3 = g_pDirectPlay->DestroyPlayer(g_LocalNetPlayerId);

        if (v3 > -2005466896)
        {
            if (v3 != -2005466856 && v3)
                goto LABEL_11;
        }
        else if (v3 != -2005466896 && v3 != -2005466916)
        {
        LABEL_11:
            g_NetSystemErrorCode = 1;
        LABEL_13:
            g_LocalNetPlayerId = 0;
            g_bIsNetPlayerCreated = 0;
        LABEL_14:
            v4 = g_pDirectPlay->Close();

            if (v4 > -2005466896)
            {
                if (v4 != -2005466856 && v4)
                    goto LABEL_20;
            }
            else if (v4 != -2005466896 && v4 != -2005466916)
            {
            LABEL_20:
                g_NetSystemErrorCode = 1;
            LABEL_22:
                g_pDirectPlay->Release();
                g_pDirectPlayBase->Release();
                g_pDirectPlayBase = 0;
                g_pDirectPlay = 0;
                goto LABEL_23;
            }
            g_NetSystemErrorCode = 0;
            goto LABEL_22;
        }
        g_NetSystemErrorCode = 0;
        goto LABEL_13;
    }
LABEL_23:
    v5 = DirectPlayCreate(&v2->sessionGuid, &g_pDirectPlayBase, 0);

    if (v5 > -2005466896)
    {
        if (v5 != -2005466856 && v5)
            goto LABEL_29;
    }
    else if (v5 != -2005466896 && v5 != -2005466916)
    {
    LABEL_29:
        g_NetSystemErrorCode = 1;
        goto LABEL_31;
    }
    g_NetSystemErrorCode = 0;
LABEL_31:
    if (g_NetSystemErrorCode)
    {
        if (g_pDirectPlayBase)
        {
            g_pDirectPlayBase->Release();
            g_pDirectPlayBase = 0;
        }
        return 0;
    }

    v7 = g_pDirectPlayBase->QueryInterface(IID_IDirectPlay2A, (void**)&g_pDirectPlay);

    if (v7 > -2005466896)
    {
        if (v7 != -2005466856 && v7)
            goto LABEL_41;
    }
    else if (v7 != -2005466896 && v7 != -2005466916)
    {
    LABEL_41:
        g_NetSystemErrorCode = 1;
        goto LABEL_43;
    }
    g_NetSystemErrorCode = 0;
LABEL_43:
    if (!g_NetSystemErrorCode)
        return 1;
    if (g_pDirectPlay)
    {
        g_pDirectPlay->Release();
        g_pDirectPlayBase->Release();
        g_pDirectPlayBase = 0;
        g_pDirectPlay = 0;
    }
    return 0;
}

//----- (00466870) --------------------------------------------------------
BOOL __stdcall NetLobby_DiscoverSessionCallback(
    LPCDPSESSIONDESC2   pDiscoveredSession,
    LPDWORD             lpdwTimeOut,
    DWORD               dwFlags,
    LPVOID              lpContext)
{
    struct NetworkSessionNode* v5; // ebx

    if ((dwFlags & 1) != 0)
        return 0;
    v5 = g_pNetworkSessionListHead;
    g_pNetworkSessionListHead = new NetworkSessionNode();
    g_pNetworkSessionListHead->guidInstance = pDiscoveredSession->guidInstance;
    strcpy(g_pNetworkSessionListHead->sessionName, pDiscoveredSession->lpszSessionNameA);
    g_pNetworkSessionListHead->pNextNode = v5;
    ++g_pNetworkAvailableServerCount;
    return 1;
}

//----- (00466770) --------------------------------------------------------
BOOL NetLobby_RefreshAvailableSessions()
{
    // 1. Initialize DPSESSIONDESC2 structure (80 bytes)
    DPSESSIONDESC2 sessionDesc;
    memset(&sessionDesc, 0, sizeof(sessionDesc));
    sessionDesc.dwSize = sizeof(DPSESSIONDESC2);
    sessionDesc.guidApplication = GTA1_DirectPlay_AppGUID;

    // 2. Free existing network session list using 'delete'
    NetworkSessionNode* pCurrNode = g_pNetworkSessionListHead;
    while (pCurrNode != NULL)
    {
        NetworkSessionNode* pNextNode = pCurrNode->pNextNode;
        delete pCurrNode;
        pCurrNode = pNextNode;
    }

    g_pNetworkSessionListHead = NULL;
    g_pNetworkAvailableServerCount = 0;

    ShowCursor(TRUE);

    // 3. Enumerate available DirectPlay sessions for this application
    HRESULT hr = g_pDirectPlay->EnumSessions(
        &sessionDesc,
        0,
        (LPDPENUMSESSIONSCALLBACK2)NetLobby_DiscoverSessionCallback,
        NULL,
        0);

    // 4. Handle expected/non-fatal DirectPlay HRESULT codes:
    // - 0x00000000 (0)           : DP_OK
    // - 0x88760118 (-2005466856) : DPERR_NONEWSESSIONS
    // - 0x887600F0 (-2005466896) : DPERR_USERCANCEL
    // - 0x887600DC (-2005466916) : DPERR_NOCONNECTION
    if (hr == DP_OK ||
        hr == (HRESULT)0x88760118 ||
        hr == (HRESULT)0x887600F0 ||
        hr == (HRESULT)0x887600DC)
    {
        g_NetSystemErrorCode = 0;
    }
    else
    {
        g_NetSystemErrorCode = 1;
    }

    ShowCursor(FALSE);

    return (g_NetSystemErrorCode == 0);
}

//----- (00466900) --------------------------------------------------------
int NetLobby_ConnectToHostSession(const char* a1)
{
    int v1; // ebx
    int v2; // ebp
    int v3; // eax
    int v4; // eax
    int v5; // eax
    int v6; // eax

    DPSESSIONDESC2 sessionDesc;
    memset(&sessionDesc, 0, sizeof(sessionDesc));

    sessionDesc.dwSize = sizeof(DPSESSIONDESC2); // 80 bytes
    sessionDesc.dwFlags = 0;
    sessionDesc.guidApplication = GTA1_DirectPlay_AppGUID;
    sessionDesc.lpszSessionNameA = (LPSTR)a1;
    sessionDesc.dwMaxPlayers = 4;

    ShowCursor(1);
    v4 = g_pDirectPlay->Open(&sessionDesc, 2);

    if (v4 > -2005466896)
    {
        if (v4 != -2005466856 && v4)
            goto LABEL_7;
    }
    else if (v4 != -2005466896 && v4 != -2005466916)
    {
    LABEL_7:
        g_NetSystemErrorCode = 1;
        goto LABEL_9;
    }
    g_NetSystemErrorCode = 0;
LABEL_9:
    ShowCursor(0);
    if (!g_NetSystemErrorCode)
    {
        g_NetSystemHasErrorCode = 1;
        return 1;
    }
    if (g_bIsNetPlayerCreated)
    {
        v5 = g_pDirectPlay->DestroyPlayer(g_LocalNetPlayerId);

        if (v5 > -2005466896)
        {
            if (v5 != -2005466856 && v5)
                goto LABEL_17;
        }
        else if (v5 != -2005466896 && v5 != -2005466916)
        {
        LABEL_17:
            g_NetSystemErrorCode = 1;
        LABEL_19:
            g_LocalNetPlayerId = 0;
            g_bIsNetPlayerCreated = 0;
            goto LABEL_20;
        }
        g_NetSystemErrorCode = 0;
        goto LABEL_19;
    }
LABEL_20:
    v6 = g_pDirectPlay->Close();
    if (v6 > -2005466896)
    {
        if (v6 != -2005466856 && v6)
            goto LABEL_26;
    }
    else if (v6 != -2005466896 && v6 != -2005466916)
    {
    LABEL_26:
        g_NetSystemErrorCode = 1;
        return 0;
    }
    g_NetSystemErrorCode = 0;
    return 0;
}

//----- (00466A90) --------------------------------------------------------
int NetLobby_GetAvailableServerCount()
{
    return g_pNetworkAvailableServerCount;
}

//----- (00466AA0) --------------------------------------------------------
char* NetLobby_GetSessionNameByIndex(int param_1)
{
    NetworkSessionNode* v1; // eax
    int v2; // ecx

    v1 = g_pNetworkSessionListHead;
    v2 = param_1;
    if (param_1 > 0)
    {
        do
        {
            v1 = v1->pNextNode;
            --v2;
        } while (v2);
    }
    if (v1)
        return v1->sessionName;
    else
        return 0;
}

//----- (00466AC0) --------------------------------------------------------
int NetLobby_ConnectToSession(int sessionIndex)
{
    int v3; // eax
    int v4; // eax
    int v5; // eax

    NetworkSessionNode* pCurrNode = g_pNetworkSessionListHead;
    for (int i = 0; i < sessionIndex && pCurrNode != NULL; ++i)
    {
        pCurrNode = pCurrNode->pNextNode;
    }

    if (pCurrNode == NULL)
    {
        return DPERR_INVALIDPARAMS;
    }

    // 2. Initialize DPSESSIONDESC2 structure (80 bytes / 0x50)
    DPSESSIONDESC2 sessionDesc;
    memset(&sessionDesc, 0, sizeof(sessionDesc));
    sessionDesc.dwSize = sizeof(DPSESSIONDESC2); // 80 bytes
    sessionDesc.guidInstance = pCurrNode->guidInstance;

    v3 = g_pDirectPlay->Open(&sessionDesc, DPOPEN_JOIN);
    if (v3 > -2005466896)
    {
        if (v3 != -2005466856 && v3)
            goto LABEL_9;
    }
    else if (v3 != -2005466896 && v3 != -2005466916)
    {
    LABEL_9:
        g_NetSystemErrorCode = 1;
        goto LABEL_11;
    }
    g_NetSystemErrorCode = 0;
LABEL_11:
    if (!g_NetSystemErrorCode)
    {
        g_NetSystemHasErrorCode = 0;
        return 1;
    }
    if (g_bIsNetPlayerCreated)
    {
        v4 = g_pDirectPlay->DestroyPlayer(g_LocalNetPlayerId);

        if (v4 > -2005466896)
        {
            if (v4 != -2005466856 && v4)
                goto LABEL_19;
        }
        else if (v4 != -2005466896 && v4 != -2005466916)
        {
        LABEL_19:
            g_NetSystemErrorCode = 1;
        LABEL_21:
            g_LocalNetPlayerId = 0;
            g_bIsNetPlayerCreated = 0;
            goto LABEL_22;
        }
        g_NetSystemErrorCode = 0;
        goto LABEL_21;
    }
LABEL_22:
    v5 = g_pDirectPlay->Close();

    if (v5 > -2005466896)
    {
        if (v5 != -2005466856 && v5)
            goto LABEL_28;
    }
    else if (v5 != -2005466896 && v5 != -2005466916)
    {
    LABEL_28:
        g_NetSystemErrorCode = 1;
        return 0;
    }
    g_NetSystemErrorCode = 0;
    return 0;
}

//----- (00466C30) --------------------------------------------------------
void NetLobby_DisconnectSession()
{
    int v0; // eax
    int v1; // eax

    if (g_bIsNetPlayerCreated)
    {
        v0 = g_pDirectPlay->DestroyPlayer(g_LocalNetPlayerId);

        if (v0 > -2005466896)
        {
            if (v0 != -2005466856 && v0)
                goto LABEL_8;
        }
        else if (v0 != -2005466896 && v0 != -2005466916)
        {
        LABEL_8:
            g_NetSystemErrorCode = 1;
        LABEL_10:
            g_LocalNetPlayerId = 0;
            g_bIsNetPlayerCreated = 0;
            goto LABEL_11;
        }
        g_NetSystemErrorCode = 0;
        goto LABEL_10;
    }
LABEL_11:
    v1 = g_pDirectPlay->Close();

    if (v1 > -2005466896)
    {
        if (v1 != -2005466856 && v1)
            goto LABEL_17;
    }
    else if (v1 != -2005466896 && v1 != -2005466916)
    {
    LABEL_17:
        g_NetSystemErrorCode = 1;
        return;
    }
    g_NetSystemErrorCode = 0;
}

//----- (00466DA0) --------------------------------------------------------
BOOL __stdcall NetLobby_EnumPlayersCallback(
    DPID            dpId,
    DWORD           dwPlayerType,
    LPCDPNAME       lpName,
    DWORD           dwFlags,
    LPVOID          lpContext)
{
    int v5; // ecx

    v5 = g_ActiveNetworkPlayerLiveCount + 1;
    g_ActiveNetworkPlayerLiveCount = v5;
    g_NetPlayers[v5 - 1].playerNetworkId = dpId;
    g_NetPlayers[v5 - 1].isActive = 1;
    return 1;
}

//----- (00466CE0) --------------------------------------------------------
void NetLobby_RefreshAndSortPlayers()
{
    NetPlayerSlot* v0; // eax
    int v1; // eax
    int v2; // edi
    int v3; // ebx
    NetPlayerSlot* v4; // edx
    int v5; // eax
    unsigned int playerNetworkId; // ecx

    v0 = g_NetPlayers;
    do
    {
        v0->playerNetworkId = 0;
        ++v0;
        v0[-1].isActive = 0;
    } while (v0 < (NetPlayerSlot*)&g_ActiveNetworkPlayerLiveCount);// TODO: this just iterates over g_NetPlayers list
    g_ActiveNetworkPlayerLiveCount = 0;
    v1 = g_pDirectPlay->EnumPlayers(
        0,
        NetLobby_EnumPlayersCallback,
        0,
        0);

    if (v1 > -2005466896)
    {
        if (v1 != -2005466856 && v1)
            goto LABEL_9;
    }
    else if (v1 != -2005466896 && v1 != -2005466916)
    {
    LABEL_9:
        g_NetSystemErrorCode = 1;
        goto LABEL_11;
    }
    g_NetSystemErrorCode = 0;
LABEL_11:
    if (!g_NetSystemErrorCode)
    {
        v2 = g_ActiveNetworkPlayerLiveCount - 1;
        if (g_ActiveNetworkPlayerLiveCount - 1 > 0)
        {
            v3 = g_ActiveNetworkPlayerLiveCount - 1;
            do
            {
                if (v2 > 0)
                {
                    v4 = &g_NetPlayers[1];
                    v5 = v2;
                    do
                    {
                        playerNetworkId = v4[-1].playerNetworkId;
                        if (v4->playerNetworkId < playerNetworkId)
                        {
                            v4[-1].playerNetworkId = v4->playerNetworkId;
                            v4->playerNetworkId = playerNetworkId;
                        }
                        ++v4;
                        --v5;
                    } while (v5);
                }
                --v3;
            } while (v3);
        }
    }
}

//----- (00466DD0) --------------------------------------------------------
int NetLobby_GetActiveNetworkPlayerCount()
{
    return g_ActiveNetworkPlayerLiveCount;
}

//----- (00466DE0) --------------------------------------------------------
int NetLobby_CreateLocalPlayer(char* pPlayerName)
{
    int v1; // eax
    int v2; // eax
    int v3; // eax
    int v4; // eax
    DPNAME v6;
    v6.dwSize = sizeof(DPNAME);
    v6.dwFlags = 0;
    v6.lpszShortNameA = pPlayerName;
    v6.lpszLongNameA = 0;

    if (g_bIsNetPlayerCreated)
    {
        v1 = g_pDirectPlay->DestroyPlayer(g_LocalNetPlayerId);

        if (v1 > -2005466896)
        {
            if (v1 != -2005466856 && v1)
                goto LABEL_8;
        }
        else if (v1 != -2005466896 && v1 != -2005466916)
        {
        LABEL_8:
            g_NetSystemErrorCode = 1;
        LABEL_10:
            g_LocalNetPlayerId = 0;
            goto LABEL_11;
        }
        g_NetSystemErrorCode = 0;
        goto LABEL_10;
    }
LABEL_11:
    g_bIsNetPlayerCreated = 1;
    v2 = g_pDirectPlay->CreatePlayer(
        (LPDPID)&g_LocalNetPlayerId,
        &v6,
        0,
        0,
        0,
        0);

    if (v2 > -2005466896)
    {
        if (v2 != -2005466856 && v2)
            goto LABEL_17;
    }
    else if (v2 != -2005466896 && v2 != -2005466916)
    {
    LABEL_17:
        g_NetSystemErrorCode = 1;
        goto LABEL_19;
    }
    g_NetSystemErrorCode = 0;
LABEL_19:
    if (!g_NetSystemErrorCode)
        return 1;
    v3 = g_pDirectPlay->DestroyPlayer(g_LocalNetPlayerId);
    if (v3 > -2005466896)
    {
        if (v3 != -2005466856 && v3)
            goto LABEL_26;
    LABEL_27:
        g_NetSystemErrorCode = 0;
        goto LABEL_28;
    }
    if (v3 == -2005466896 || v3 == -2005466916)
        goto LABEL_27;
LABEL_26:
    g_NetSystemErrorCode = 1;
LABEL_28:
    g_LocalNetPlayerId = 0;
    g_bIsNetPlayerCreated = 0;
    v4 = g_pDirectPlay->Close();
    if (v4 > -2005466896)
    {
        if (v4 != -2005466856 && v4)
            goto LABEL_34;
    }
    else if (v4 != -2005466896 && v4 != -2005466916)
    {
    LABEL_34:
        g_NetSystemErrorCode = 1;
        return 0;
    }
    g_NetSystemErrorCode = 0;
    return 0;
}

//----- (00466F90) --------------------------------------------------------
void NetLobby_ZeroNetworkDirectplayGlobals()
{
    g_pDirectPlayBase = 0;
    g_pDirectPlay = 0;
    g_LocalNetPlayerId = 0;
    g_bIsNetPlayerCreated = 0;
    g_NetProviderListHead = 0;
    g_pNetworkSessionListHead = 0;
    g_NetSystemHasErrorCode = 1;
}

//----- (00466FC0) --------------------------------------------------------
void NetLobby_ShutdownDirectPlay()
{
    int v0; // eax
    int v1; // eax

    if (g_pDirectPlayBase)
    {
        if (!g_bIsNetPlayerCreated)
            goto LABEL_12;
        v0 = g_pDirectPlay->DestroyPlayer(g_LocalNetPlayerId);

        if (v0 > -2005466896)
        {
            if (v0 != -2005466856 && v0)
                goto LABEL_9;
        }
        else if (v0 != -2005466896 && v0 != -2005466916)
        {
        LABEL_9:
            g_NetSystemErrorCode = 1;
        LABEL_11:
            g_LocalNetPlayerId = 0;
            g_bIsNetPlayerCreated = 0;
        LABEL_12:
            v1 = g_pDirectPlay->Close();

            if (v1 > -2005466896)
            {
                if (v1 != -2005466856 && v1)
                    goto LABEL_18;
            }
            else if (v1 != -2005466896 && v1 != -2005466916)
            {
            LABEL_18:
                g_NetSystemErrorCode = 1;
            LABEL_20:
                g_pDirectPlay->Release();
                g_pDirectPlayBase->Release();
                g_pDirectPlayBase = 0;
                g_pDirectPlay = 0;
                return;
            }
            g_NetSystemErrorCode = 0;
            goto LABEL_20;
        }
        g_NetSystemErrorCode = 0;
        goto LABEL_11;
    }
}

//----- (004670A0) --------------------------------------------------------
void NetPlayer_dpSend(byte playerIdx, LPVOID pMessageData, DWORD messageSize)
{
    int v3; // eax

    if (g_pDirectPlay && g_bIsNetPlayerCreated)
    {
        v3 = g_pDirectPlay->Send(
            g_LocalNetPlayerId,
            g_NetPlayers[playerIdx].playerNetworkId,
            0,
            pMessageData,
            messageSize);

        if (v3 > -2005466896)
        {
            if (v3 != -2005466856 && v3)
                goto LABEL_9;
        }
        else if (v3 != -2005466896 && v3 != -2005466916)
        {
        LABEL_9:
            g_NetSystemErrorCode = 1;
            return;
        }
        g_NetSystemErrorCode = 0;
    }
}

//----- (00467120) --------------------------------------------------------
void NetPlayer_dpBroadcastPacketToPeers(LPVOID messageData, DWORD messageSize)
{
    uint8_t i; // bl
    int playerNetworkId; // eax
    int v4; // eax

    for (i = 0; i < 4u; ++i)
    {
        if (g_NetPlayers[i].isActive)
        {
            playerNetworkId = g_NetPlayers[i].playerNetworkId;
            if (g_LocalNetPlayerId != playerNetworkId && g_pDirectPlay && g_bIsNetPlayerCreated)
            {
                v4 = g_pDirectPlay->Send(
                    g_LocalNetPlayerId,
                    playerNetworkId,
                    0,
                    messageData,
                    messageSize);

                if (v4 > -2005466896)
                {
                    if (v4 != -2005466856 && v4)
                    {
                        g_NetSystemErrorCode = 1;
                        continue;
                    }
                }
                else if (v4 != -2005466896 && v4 != -2005466916)
                {
                    g_NetSystemErrorCode = 1;
                    continue;
                }
                g_NetSystemErrorCode = 0;
            }
        }
    }
}

//----- (004671D0) --------------------------------------------------------
int NetPlayer_PollIncomingPacket(byte* pSenderIndex, void** outpPacketData, byte* outPacketSize)
{
    int v4; // eax
    byte v5; // cl
    byte v6; // bl
    int* p_isActive; // eax
    DWORD v8; // [esp+18h] [ebp-Ch] BYREF
    DWORD v9; // [esp+1Ch] [ebp-8h] BYREF
    DWORD v10; // [esp+20h] [ebp-4h] BYREF

    v8 = 256;
    if (!g_pDirectPlay)
        return 0;

    v4 = g_pDirectPlay->Receive(&v9, &v10, 1u, &g_NetIncomingPacketBuffer, &v8);

    if (v4 > -2005466896)
    {
        if (v4 != -2005466856 && v4)
            goto LABEL_9;
    }
    else if (v4 != -2005466896 && v4 != -2005466916)
    {
    LABEL_9:
        g_NetSystemErrorCode = 1;
        goto LABEL_11;
    }
    g_NetSystemErrorCode = 0;
LABEL_11:
    if (g_NetSystemErrorCode)
        return 0;
    if (g_LocalNetPlayerId != v10)
        return 0;
    if (g_LocalNetPlayerId == v9)
        return 0;
    if (!v8)
        return 0;
    if (v8 > 0x100)
        return 0;
    v5 = v8;
    v6 = 0;
    *outpPacketData = &g_NetIncomingPacketBuffer;
    *pSenderIndex = 0;
    *outPacketSize = v5;
    p_isActive = &g_NetPlayers[0].isActive;
    while (!*p_isActive || *(p_isActive - 1) != v9)
    {
        p_isActive += 2;
        ++v6;
        if (p_isActive >= &g_NetSystemErrorCode)
            return 0;
    }
    *pSenderIndex = v6;
    return 1;
}

//----- (00467430) --------------------------------------------------------
int NetLobby_FindNextActivePlayer(int startingPlayerId)
{
    int result; // eax
    int* p_isActive; // ecx

    result = startingPlayerId + 1;
    if (startingPlayerId + 1 >= 4)
        return -1;
    p_isActive = &g_NetPlayers[result].isActive;
    while (!*p_isActive)
    {
        p_isActive += 2;
        ++result;
        if (p_isActive >= &g_NetSystemErrorCode)
            return -1;
    }
    return result;
}

//----- (00467460) --------------------------------------------------------
int NetLobby_GetNextPeerIndex(int startingPlayerId)
{
    int result; // eax
    int* p_isActive; // ecx

    result = startingPlayerId + 1;
    if (startingPlayerId + 1 >= 4)
        return -1;
    p_isActive = &g_NetPlayers[result].isActive;
    while (!*p_isActive || *(p_isActive - 1) == g_LocalNetPlayerId)
    {
        p_isActive += 2;
        ++result;
        if (p_isActive >= &g_NetSystemErrorCode)
            return -1;
    }
    return result;
}

//----- (004674A0) --------------------------------------------------------
int NetLobby_GetNextActiveIndex(int startIndex)
{
    int result; // eax
    int* p_isActive; // ecx

    result = startIndex;
    if (startIndex >= 4)
        return 0;
    p_isActive = &g_NetPlayers[startIndex].isActive;
    while (!*p_isActive)
    {
        p_isActive += 2;
        ++result;
        if (p_isActive >= &g_NetSystemErrorCode)
            return 0;
    }
    return result;
}

//----- (00467510) --------------------------------------------------------
void NetLobby_UnregisterPlayerSlot(int playerSlotIdx)
{
    --g_ActiveNetworkPlayerLiveCount;
    g_NetPlayers[playerSlotIdx].playerNetworkId = 0;
    g_NetPlayers[playerSlotIdx].isActive = 0;
}

//----- (00467530) --------------------------------------------------------
int NetPlayer_SynchronizeStage_PingHandshake()
{
    int v0; // ebp
    DWORD v1; // esi
    char* v2; // edi
    uint8_t v3; // bl
    DPID playerNetworkId; // eax
    int v5; // eax
    byte outPacketSize; // [esp+18h] [ebp-1Eh] BYREF
    byte pSenderIndex; // [esp+19h] [ebp-1Dh] BYREF
    int v9; // [esp+1Ah] [ebp-1Ch]
    clock_t v10; // [esp+1Eh] [ebp-18h]
    void* outpPacketData; // [esp+22h] [ebp-14h] BYREF
    int v12[4]; // [esp+26h] [ebp-10h] BYREF

    memset(v12, 0, sizeof(v12));
    v0 = 1;
    v10 = 0;
    v9 = 0;
    while (clock() <= v10 + 1000)
    {
    LABEL_18:
        if (NetPlayer_PollIncomingPacket(&pSenderIndex, &outpPacketData, &outPacketSize) == 1
            && !strcmp(ptr_s_IsYourSeatbeltFastened, (const char*)outpPacketData)
            && !v12[pSenderIndex])
        {
            ++v0;
            v12[pSenderIndex] = 1;
        }
        if (g_ActiveNetworkPlayerLiveCount <= v0)
            return 1;
    }
    v10 = clock();
    if (++v9 <= 60)
    {
        v1 = strlen(ptr_s_IsYourSeatbeltFastened) + 1;
        v2 = ptr_s_IsYourSeatbeltFastened;
        v3 = 0;
        while (1)
        {
            if (!g_NetPlayers[v3].isActive)
                goto LABEL_17;
            playerNetworkId = g_NetPlayers[v3].playerNetworkId;
            if (g_LocalNetPlayerId == playerNetworkId || !g_pDirectPlay || !g_bIsNetPlayerCreated)
                goto LABEL_17;

            v5 = g_pDirectPlay->Send(g_LocalNetPlayerId, playerNetworkId, 0, v2, v1);

            if (v5 > -2005466896)
            {
                if (v5 == -2005466856 || !v5)
                {
                LABEL_16:
                    g_NetSystemErrorCode = 0;
                    goto LABEL_17;
                }
            }
            else if (v5 == -2005466896 || v5 == -2005466916)
            {
                goto LABEL_16;
            }
            g_NetSystemErrorCode = 1;
        LABEL_17:
            if (++v3 >= 4u)
                goto LABEL_18;
        }
    }
    return 0;
}

//----- (004676C0) --------------------------------------------------------
void NetLobby_BroadcastLoadSignal()
{
    unsigned int v0; // esi
    char* v1; // edi
    uint8_t i; // bl
    int playerNetworkId; // eax
    int v4; // eax

    v0 = strlen(ptr_s_LetsGoText) + 1;
    v1 = ptr_s_LetsGoText;
    for (i = 0; i < 4u; ++i)
    {
        if (g_NetPlayers[i].isActive)
        {
            playerNetworkId = g_NetPlayers[i].playerNetworkId;
            if (g_LocalNetPlayerId != playerNetworkId && g_pDirectPlay && g_bIsNetPlayerCreated)
            {
                v4 = g_pDirectPlay->Send(
                    g_LocalNetPlayerId,
                    playerNetworkId,
                    1,
                    v1,
                    v0);

                if (v4 > -2005466896)
                {
                    if (v4 != -2005466856 && v4)
                    {
                        g_NetSystemErrorCode = 1;
                        continue;
                    }
                }
                else if (v4 != -2005466896 && v4 != -2005466916)
                {
                    g_NetSystemErrorCode = 1;
                    continue;
                }
                g_NetSystemErrorCode = 0;
            }
        }
    }
}

//----- (00467780) --------------------------------------------------------
BOOL NetLobby_CheckForLoadSignal()
{
    byte pSenderIndex; // [esp+2h] [ebp-6h] BYREF
    byte outPacketSize; // [esp+3h] [ebp-5h] BYREF
    void* outpPacketData; // [esp+4h] [ebp-4h] BYREF

    return NetPlayer_PollIncomingPacket(&pSenderIndex, &outpPacketData, &outPacketSize) == 1
        && !strcmp(ptr_s_LetsGoText, (const char*)outpPacketData);
}

//----- (004677E0) --------------------------------------------------------
int Network_GetNetSystemErrorCode()
{
    return g_NetSystemErrorCode;
}


