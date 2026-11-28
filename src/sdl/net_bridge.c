/* LAN session layer behind the original NetLobby / NetPlayer_dp API.
 * Game packets are unchanged. This file only replaces DirectPlay.
 * Sockets are BSD-style UDP datagrams. On Windows, Winsock starts on first
 * transport use and is cleaned up by NetLobby_ShutdownDirectPlay. */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <mstcpip.h>
#ifdef _MSC_VER
#pragma comment(lib, "ws2_32.lib")
#endif
typedef SOCKET NetSock;
typedef int32_t NetAddrLen;
#define NET_BAD_SOCK INVALID_SOCKET
#define net_close_socket closesocket
#else
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
typedef int32_t NetSock;
typedef socklen_t NetAddrLen;
#define NET_BAD_SOCK (-1)
#define net_close_socket close
#endif

#include "globals.h"
#include "netplayer.h"
#include "network.h"
#ifdef _WIN32
/* The retail prototypes; the header needs <Windows.h> and the DirectPlay types. */
#include "platform/netlobby.h"
#endif
#include "net_bridge.h"

#ifdef _WIN32
/* platform/netlobby.h spells the NetPlayer_dp* message size as DWORD. */
typedef DWORD NetMsgSize;
#else
typedef uint32_t NetMsgSize;
#endif

#define NET_DISCOVERY_PORT 21337
#define NET_MAX_PLAYERS 4
#define NET_MAX_SESSIONS 16
/* Largest game message: NetPlayer_PollIncomingPacket reports sizes in a byte. */
#define NET_RX_CAP 255
#define NET_HDR_SIZE 19
#define NET_MAGIC 0x31475441u /* 'ATG1' little-endian */
#define NET_GAME_Q 64
/* Datagrams handled per socket per service pass; the rest wait for the next. */
#define NET_MAX_DRAIN_PER_CALL 256

/* Liveness. Every session member sends PKT_PING to a peer it has not sent
   anything to for NET_KEEPALIVE_MS. The host drops peers it has not heard
   from for the lobby timeout, or for the much longer timeout once the load
   signal went out, so a slow level load on a client does not drop it. If the
   host itself did not service the sockets for NET_LOCAL_STALL_MS (its own
   level load), every peer gets a fresh grace period instead of being blamed. */
#define NET_KEEPALIVE_MS 2000u
#define NET_PEER_TIMEOUT_LOBBY_MS 10000u
#define NET_PEER_TIMEOUT_LOADING_MS 60000u
#define NET_LOCAL_STALL_MS 3000u

/* NetPlayer_SynchronizeStage_PingHandshake: resend window and retry count. */
#define NET_SYNC_WINDOW_MS 1000u
#define NET_SYNC_MAX_WINDOWS 60
#define NET_SYNC_WAIT_MS 10

enum {
    PKT_DISCOVER = 1,
    PKT_BEACON = 2,
    PKT_JOIN = 3,
    PKT_JOIN_OK = 4,
    PKT_JOIN_DENY = 5,
    PKT_ROSTER = 6,
    PKT_LEAVE = 7,
    PKT_GAME = 8,
    PKT_GAME_REL = 9,
    PKT_REL_ACK = 10,
    PKT_PING = 11
};

typedef struct NetPeer {
    bool inUse;
    uint32_t id;
    struct sockaddr_in addr;
    bool loadAcked;
    uint32_t lastHeardMs;  /* last valid packet from this peer */
    uint32_t lastSentMs;   /* last packet sent to it (keepalive pacing) */
    uint32_t hostIp;       /* host only: our IPv4 as routed toward this peer, 0 if unknown */
    uint16_t relDelivered; /* last reliable sequence queued from this peer */
    bool haveRelDelivered;
} NetPeer;

typedef struct NetSession {
    uint32_t token;
    char name[32];
    struct sockaddr_in gameAddr;
} NetSession;

typedef struct NetGameMsg {
    uint32_t fromId;
    uint8_t size;
    uint8_t data[NET_RX_CAP];
} NetGameMsg;

/* Menu draws providers last-index first, so LAN is index 1 and TCP/IP is index 0. */
static char s_providerDirect[] = "TCP/IP (UDP)";
static char s_providerLan[] = "LAN (UDP)";
static char* s_providers[] = { s_providerDirect, s_providerLan };
#define NET_PROVIDER_COUNT 2
#define NET_PROVIDER_DIRECT 0
static const char kLetsGo[] = "Let's go!";
static const char kSeatbelt[] = "Is your seatbelt fastened?";

static bool g_wsaReady;
static int32_t g_netError;
static bool g_providerReady;
static int32_t g_selectedProvider;
static char g_directOverride[64];
static bool g_haveDirectOverride;
static bool g_transportReady;
static bool g_isHost;
static bool g_inSession;
static bool g_playerCreated;
static bool g_joinsFrozen;
static bool g_haveHost;
static uint32_t g_sessionToken;
static uint32_t g_nextPlayerId;
static uint32_t g_tokenSalt;
static char g_sessionName[32];
static struct sockaddr_in g_hostAddr;

static NetSock g_discoverySock = NET_BAD_SOCK;
static NetSock g_gameSock = NET_BAD_SOCK;
static uint16_t g_gamePort;

static NetPeer g_peers[NET_MAX_PLAYERS];
static NetSession g_sessions[NET_MAX_SESSIONS];
static int32_t g_sessionCount;

static NetGameMsg g_queue[NET_GAME_Q];
static int32_t g_qHead;
static int32_t g_qTail;
static int32_t g_qCount;

static uint8_t g_rx[NET_RX_CAP + 1];

static bool g_relActive;
static uint16_t g_relSeq;
static uint8_t g_relData[NET_RX_CAP];
static uint8_t g_relSize;
static uint32_t g_relLastSendMs;
static uint32_t g_relStartMs;

static uint32_t g_lastBeaconMs;
static uint32_t g_lastServiceMs;
static int32_t g_joinResult;

/* guess_local_ipv4 result, computed once per session. */
static uint32_t g_localIp;
static bool g_haveLocalIp;

static bool net_startup(void);
static void net_shutdown_wsa(void);
static bool ensure_discovery(void);
static bool ensure_game_socket(void);
static void close_game_socket(void);
static void close_discovery_socket(void);
static void service_io(void);
static void send_leave(void);
static void rebuild_slots(void);
static bool send_packet(NetSock sock, const struct sockaddr_in* to, uint8_t type,
    uint32_t fromId, uint32_t toId, const void* payload, uint16_t len);

static uint32_t net_now_ms(void)
{
#ifdef _WIN32
    /* Truncated on purpose: every comparison uses wrapping uint32_t differences. */
    return (uint32_t)GetTickCount64();
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint32_t)(ts.tv_sec * 1000u + (uint32_t)(ts.tv_nsec / 1000000u));
#endif
}

static void wr_u16(uint8_t* p, uint16_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
}

static void wr_u32(uint8_t* p, uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

static uint16_t rd_u16(const uint8_t* p)
{
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

static uint32_t rd_u32(const uint8_t* p)
{
    return (uint32_t)p[0]
        | ((uint32_t)p[1] << 8)
        | ((uint32_t)p[2] << 16)
        | ((uint32_t)p[3] << 24);
}

static void copy_name(char* dst, size_t dstCap, const char* src)
{
    size_t i;
    if (dstCap == 0)
        return;
    if (!src)
        src = "";
    for (i = 0; i + 1 < dstCap && src[i]; ++i)
        dst[i] = src[i];
    dst[i] = 0;
}

static bool is_loopback_ip(uint32_t netIp)
{
    return (ntohl(netIp) >> 24) == 127u;
}

/* A failed sendto that should not count as a send failure. */
static bool net_send_error_is_soft(void)
{
#ifdef _WIN32
    int32_t err = WSAGetLastError();
    return err == WSAEWOULDBLOCK || err == WSAECONNRESET || err == WSAEINTR;
#else
    return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR || errno == ECONNREFUSED;
#endif
}

/* A failed recvfrom that concerns only one datagram (oversized, an ICMP
   error for an earlier send, interrupted): skip it and keep draining.
   Would-block and any other error end the drain. */
static bool net_recv_error_is_transient(void)
{
#ifdef _WIN32
    int32_t err = WSAGetLastError();
    return err == WSAEMSGSIZE || err == WSAECONNRESET || err == WSAENETRESET || err == WSAEINTR;
#else
    return errno == EINTR || errno == ECONNREFUSED || errno == EMSGSIZE;
#endif
}

static bool net_startup(void)
{
#ifdef _WIN32
    WSADATA wsa;
    if (g_wsaReady)
        return true;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
        return false;
#endif
    g_wsaReady = true;
    return true;
}

static void net_shutdown_wsa(void)
{
#ifdef _WIN32
    if (g_wsaReady)
        WSACleanup();
#endif
    g_wsaReady = false;
}

static bool net_set_nonblock(NetSock sock)
{
#ifdef _WIN32
    u_long mode = 1;
    DWORD bytes = 0;
    BOOL disable = FALSE;
#ifndef SIO_UDP_CONNRESET
#define SIO_UDP_CONNRESET 0x9800000C
#endif
    /* ICMP port-unreachable otherwise fails the following recv on Windows. */
    WSAIoctl(sock, SIO_UDP_CONNRESET, &disable, sizeof(disable), NULL, 0, &bytes, NULL, NULL);
    return ioctlsocket(sock, FIONBIO, &mode) == 0;
#else
    int32_t flags = fcntl(sock, F_GETFL, 0);
    if (flags < 0)
        return false;
    return fcntl(sock, F_SETFL, flags | O_NONBLOCK) == 0;
#endif
}

static uint16_t socket_local_port(NetSock sock)
{
    struct sockaddr_in addr;
    NetAddrLen len = (NetAddrLen)sizeof(addr);
    memset(&addr, 0, sizeof(addr));
    if (getsockname(sock, (struct sockaddr*)&addr, &len) != 0)
        return 0;
    return ntohs(addr.sin_port);
}

static NetSock bind_udp(uint16_t port, bool reuse, bool broadcast)
{
    NetSock sock;
    int32_t yes = 1;
    struct sockaddr_in addr;

    sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sock == NET_BAD_SOCK)
        return NET_BAD_SOCK;
    if (reuse) {
        setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, (const char*)&yes, sizeof(yes));
#ifdef SO_REUSEPORT
        setsockopt(sock, SOL_SOCKET, SO_REUSEPORT, (const char*)&yes, sizeof(yes));
#endif
    }
    if (broadcast)
        setsockopt(sock, SOL_SOCKET, SO_BROADCAST, (const char*)&yes, sizeof(yes));
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(port);
    if (bind(sock, (struct sockaddr*)&addr, sizeof(addr)) != 0) {
        net_close_socket(sock);
        return NET_BAD_SOCK;
    }
    if (!net_set_nonblock(sock)) {
        net_close_socket(sock);
        return NET_BAD_SOCK;
    }
    return sock;
}

static bool ensure_discovery(void)
{
    if (!net_startup())
        return false;
    if (g_discoverySock != NET_BAD_SOCK)
        return true;
    g_discoverySock = bind_udp(NET_DISCOVERY_PORT, true, true);
    if (g_discoverySock == NET_BAD_SOCK) {
        printf("[net] discovery bind %d failed\n", NET_DISCOVERY_PORT);
        fflush(stdout);
        return false;
    }
    return true;
}

static bool ensure_game_socket(void)
{
    if (!net_startup())
        return false;
    if (g_gameSock != NET_BAD_SOCK)
        return true;
    g_gameSock = bind_udp(0, false, true);
    if (g_gameSock == NET_BAD_SOCK)
        return false;
    g_gamePort = socket_local_port(g_gameSock);
    return g_gamePort != 0;
}

static void close_game_socket(void)
{
    if (g_gameSock != NET_BAD_SOCK) {
        net_close_socket(g_gameSock);
        g_gameSock = NET_BAD_SOCK;
    }
    g_gamePort = 0;
}

static void close_discovery_socket(void)
{
    if (g_discoverySock != NET_BAD_SOCK) {
        net_close_socket(g_discoverySock);
        g_discoverySock = NET_BAD_SOCK;
    }
}

/* Local IPv4 the OS would use as the source address toward remote, in
   network order, or 0 if unknown. Connecting a UDP socket sends nothing. */
static uint32_t probe_local_ipv4(const struct sockaddr_in* remote)
{
    NetSock sock;
    struct sockaddr_in local;
    NetAddrLen len;
    uint32_t ip = 0;

    sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sock == NET_BAD_SOCK)
        return 0;
    if (connect(sock, (const struct sockaddr*)remote, sizeof(*remote)) == 0) {
        len = (NetAddrLen)sizeof(local);
        memset(&local, 0, sizeof(local));
        if (getsockname(sock, (struct sockaddr*)&local, &len) == 0)
            ip = local.sin_addr.s_addr;
    }
    net_close_socket(sock);
    return ip;
}

/* Our default-route IPv4 (loopback if there is none), computed once per session. */
static uint32_t guess_local_ipv4(void)
{
    struct sockaddr_in remote;
    uint32_t ip = 0;
    if (g_haveLocalIp)
        return g_localIp;
    memset(&remote, 0, sizeof(remote));
    remote.sin_family = AF_INET;
    remote.sin_port = htons(53);
    if (inet_pton(AF_INET, "8.8.8.8", &remote.sin_addr) == 1)
        ip = probe_local_ipv4(&remote);
    g_localIp = ip != 0 ? ip : htonl(INADDR_LOOPBACK);
    g_haveLocalIp = true;
    return g_localIp;
}

static int32_t peer_count(void)
{
    int32_t i;
    int32_t n = 0;
    for (i = 0; i < NET_MAX_PLAYERS; ++i) {
        if (g_peers[i].inUse)
            ++n;
    }
    return n;
}

static NetPeer* peer_find(uint32_t id)
{
    int32_t i;
    for (i = 0; i < NET_MAX_PLAYERS; ++i) {
        if (g_peers[i].inUse && g_peers[i].id == id)
            return &g_peers[i];
    }
    return NULL;
}

static bool same_endpoint(const struct sockaddr_in* a, const struct sockaddr_in* b)
{
    return a->sin_addr.s_addr == b->sin_addr.s_addr && a->sin_port == b->sin_port;
}

static NetPeer* peer_find_endpoint(const struct sockaddr_in* addr)
{
    int32_t i;
    for (i = 0; i < NET_MAX_PLAYERS; ++i) {
        if (g_peers[i].inUse && same_endpoint(&g_peers[i].addr, addr))
            return &g_peers[i];
    }
    return NULL;
}

static bool roster_valid(const uint8_t* payload, uint16_t len, uint32_t localId)
{
    int32_t i;
    int32_t j;
    bool haveHost = false;
    bool haveLocal = false;
    uint32_t id;
    if (len < 1 || payload[0] < 1 || payload[0] > NET_MAX_PLAYERS
        || len != 1 + payload[0] * 10)
        return false;
    for (i = 0; i < payload[0]; ++i) {
        id = rd_u32(payload + 1 + i * 10);
        if (id == 0 || id > 0x7fffffffu || rd_u16(payload + 9 + i * 10) == 0)
            return false;
        for (j = 0; j < i; ++j) {
            if (id == rd_u32(payload + 1 + j * 10))
                return false;
        }
        if (id == 1)
            haveHost = true;
        if (id == localId)
            haveLocal = true;
    }
    return haveHost && haveLocal;
}

static NetPeer* peer_upsert(uint32_t id)
{
    int32_t i;
    NetPeer* freeSlot = NULL;
    for (i = 0; i < NET_MAX_PLAYERS; ++i) {
        if (g_peers[i].inUse && g_peers[i].id == id)
            return &g_peers[i];
        if (!g_peers[i].inUse && !freeSlot)
            freeSlot = &g_peers[i];
    }
    if (!freeSlot)
        return NULL;
    memset(freeSlot, 0, sizeof(*freeSlot));
    freeSlot->inUse = true;
    freeSlot->id = id;
    freeSlot->lastHeardMs = net_now_ms();
    return freeSlot;
}

static void peer_remove(uint32_t id)
{
    NetPeer* peer = peer_find(id);
    if (peer)
        memset(peer, 0, sizeof(*peer));
}

static void peers_clear(void)
{
    memset(g_peers, 0, sizeof(g_peers));
}

static void queue_clear(void)
{
    g_qHead = 0;
    g_qTail = 0;
    g_qCount = 0;
}

static bool queue_push(uint32_t fromId, const uint8_t* data, uint8_t size)
{
    NetGameMsg* msg;
    if (g_qCount >= NET_GAME_Q)
        return false;
    msg = &g_queue[g_qTail];
    msg->fromId = fromId;
    msg->size = size;
    if (size)
        memcpy(msg->data, data, size);
    g_qTail = (g_qTail + 1) % NET_GAME_Q;
    ++g_qCount;
    return true;
}

static bool queue_pop(NetGameMsg* out)
{
    if (g_qCount <= 0)
        return false;
    *out = g_queue[g_qHead];
    g_qHead = (g_qHead + 1) % NET_GAME_Q;
    --g_qCount;
    return true;
}

static bool send_packet(NetSock sock, const struct sockaddr_in* to, uint8_t type,
    uint32_t fromId, uint32_t toId, const void* payload, uint16_t len)
{
    uint8_t buf[NET_HDR_SIZE + NET_RX_CAP + 8];
    int32_t n;
    if (sock == NET_BAD_SOCK || !to)
        return false;
    if ((size_t)len > sizeof(buf) - NET_HDR_SIZE)
        return false;
    wr_u32(buf + 0, NET_MAGIC);
    buf[4] = type;
    wr_u16(buf + 5, len);
    wr_u32(buf + 7, fromId);
    wr_u32(buf + 11, toId);
    wr_u32(buf + 15, g_sessionToken);
    if (len && payload)
        memcpy(buf + NET_HDR_SIZE, payload, len);
    n = (int32_t)sendto(sock, (const char*)buf, NET_HDR_SIZE + len, 0,
        (const struct sockaddr*)to, sizeof(*to));
    if (n < 0 && !net_send_error_is_soft())
        return false;
    if (sock == g_gameSock) {
        NetPeer* peer = peer_find_endpoint(to);
        if (peer)
            peer->lastSentMs = net_now_ms();
    }
    return true;
}

static int32_t build_beacon(uint8_t* dst)
{
    size_t nameLen = strlen(g_sessionName);
    if (nameLen > 31)
        nameLen = 31;
    wr_u16(dst, g_gamePort);
    dst[2] = (uint8_t)peer_count();
    dst[3] = (uint8_t)nameLen;
    if (nameLen)
        memcpy(dst + 4, g_sessionName, nameLen);
    return (int32_t)(4 + nameLen);
}

static void send_beacon_to(const struct sockaddr_in* to)
{
    uint8_t payload[40];
    int32_t n;
    if (!g_isHost || !g_inSession || g_gamePort == 0)
        return;
    n = build_beacon(payload);
    send_packet(g_discoverySock, to, PKT_BEACON, (uint32_t)g_LocalNetPlayerId, 0, payload, (uint16_t)n);
}

static void broadcast_beacon(void)
{
    struct sockaddr_in dest;
    memset(&dest, 0, sizeof(dest));
    dest.sin_family = AF_INET;
    dest.sin_port = htons(NET_DISCOVERY_PORT);
    dest.sin_addr.s_addr = htonl(INADDR_BROADCAST);
    send_beacon_to(&dest);
    dest.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    send_beacon_to(&dest);
    g_lastBeaconMs = net_now_ms();
}

static void send_discover_to(const struct sockaddr_in* to)
{
    send_packet(g_discoverySock, to, PKT_DISCOVER, 0, 0, NULL, 0);
}

static void broadcast_discover(void)
{
    struct sockaddr_in dest;
    memset(&dest, 0, sizeof(dest));
    dest.sin_family = AF_INET;
    dest.sin_port = htons(NET_DISCOVERY_PORT);
    dest.sin_addr.s_addr = htonl(INADDR_BROADCAST);
    send_discover_to(&dest);
    dest.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    send_discover_to(&dest);
}

/* Our address as the roster recipient should use it: loopback for a peer on
   this machine, else the source address the OS picked toward that peer when
   it joined, else the default-route address. */
static uint32_t host_ip_for(const NetPeer* recipient)
{
    if (recipient && is_loopback_ip(recipient->addr.sin_addr.s_addr))
        return htonl(INADDR_LOOPBACK);
    if (recipient && recipient->hostIp != 0)
        return recipient->hostIp;
    return guess_local_ipv4();
}

/* Host only. A peer that joined over loopback runs on the host's machine and
   is recorded as 127.x. A recipient on another machine cannot reach that, so
   it gets our own address as that recipient routes to us, with the peer's
   port: every game socket is bound to INADDR_ANY, so the peer receives there.
   Recipients on this machine keep the loopback address. */
static int32_t build_roster(uint8_t* dst, int32_t cap, const NetPeer* recipient)
{
    int32_t i;
    int32_t count = 0;
    int32_t used;
    uint32_t selfIp;
    bool recipientLocal;
    if (cap < 1)
        return 0;
    selfIp = host_ip_for(recipient);
    recipientLocal = recipient && is_loopback_ip(recipient->addr.sin_addr.s_addr);
    used = 1;
    for (i = 0; i < NET_MAX_PLAYERS; ++i) {
        uint32_t ip;
        uint16_t port;
        if (!g_peers[i].inUse)
            continue;
        if (used + 10 > cap)
            break;
        if (g_peers[i].id == (uint32_t)g_LocalNetPlayerId || g_peers[i].addr.sin_port == 0) {
            ip = selfIp;
            port = g_gamePort;
        } else {
            ip = g_peers[i].addr.sin_addr.s_addr;
            port = ntohs(g_peers[i].addr.sin_port);
            if (is_loopback_ip(ip) && !recipientLocal)
                ip = selfIp;
        }
        wr_u32(dst + used, g_peers[i].id);
        memcpy(dst + used + 4, &ip, 4);
        wr_u16(dst + used + 8, port);
        used += 10;
        ++count;
    }
    dst[0] = (uint8_t)count;
    return used;
}

/* Keep liveness and duplicate-filter state for peers that stay in the roster. */
static void carry_peer_state(NetPeer* peer, const NetPeer* previous)
{
    int32_t i;
    for (i = 0; i < NET_MAX_PLAYERS; ++i) {
        if (previous[i].inUse && previous[i].id == peer->id) {
            peer->lastHeardMs = previous[i].lastHeardMs;
            peer->lastSentMs = previous[i].lastSentMs;
            peer->relDelivered = previous[i].relDelivered;
            peer->haveRelDelivered = previous[i].haveRelDelivered;
            return;
        }
    }
}

static void apply_roster(const uint8_t* payload, int32_t len, bool keepLocal)
{
    NetPeer previous[NET_MAX_PLAYERS];
    int32_t count;
    int32_t i;
    int32_t offset;
    uint32_t localId;
    if (len < 1)
        return;
    count = payload[0];
    if (count > NET_MAX_PLAYERS)
        count = NET_MAX_PLAYERS;
    localId = (uint32_t)g_LocalNetPlayerId;
    memcpy(previous, g_peers, sizeof(previous));
    if (!keepLocal)
        peers_clear();
    else {
        for (i = 0; i < NET_MAX_PLAYERS; ++i) {
            if (g_peers[i].inUse && g_peers[i].id != localId)
                memset(&g_peers[i], 0, sizeof(g_peers[i]));
        }
    }
    offset = 1;
    for (i = 0; i < count; ++i) {
        uint32_t id;
        uint32_t ip;
        uint16_t port;
        NetPeer* peer;
        if (offset + 10 > len)
            break;
        id = rd_u32(payload + offset);
        memcpy(&ip, payload + offset + 4, 4);
        port = rd_u16(payload + offset + 8);
        offset += 10;
        if (id == 0)
            continue;
        peer = peer_upsert(id);
        if (!peer)
            continue;
        if (id == localId)
            continue;
        carry_peer_state(peer, previous);
        if (!g_isHost && id == 1 && g_haveHost) {
            peer->addr = g_hostAddr;
            continue;
        }
        memset(&peer->addr, 0, sizeof(peer->addr));
        peer->addr.sin_family = AF_INET;
        peer->addr.sin_addr.s_addr = ip;
        peer->addr.sin_port = htons(port);
    }
}

static void send_roster(const NetPeer* to)
{
    uint8_t payload[1 + NET_MAX_PLAYERS * 10];
    int32_t n = build_roster(payload, (int32_t)sizeof(payload), to);
    send_packet(g_gameSock, &to->addr, PKT_ROSTER, (uint32_t)g_LocalNetPlayerId, 0, payload, (uint16_t)n);
}

static void send_roster_all(void)
{
    int32_t i;
    for (i = 0; i < NET_MAX_PLAYERS; ++i) {
        if (!g_peers[i].inUse)
            continue;
        if (g_peers[i].id == (uint32_t)g_LocalNetPlayerId)
            continue;
        if (g_peers[i].addr.sin_port == 0)
            continue;
        send_roster(&g_peers[i]);
    }
}

static void send_join_ok(const NetPeer* to)
{
    uint8_t payload[4 + 1 + NET_MAX_PLAYERS * 10];
    int32_t rosterBytes;
    wr_u32(payload, to->id);
    rosterBytes = build_roster(payload + 4, (int32_t)sizeof(payload) - 4, to);
    send_packet(g_gameSock, &to->addr, PKT_JOIN_OK, (uint32_t)g_LocalNetPlayerId, to->id,
        payload, (uint16_t)(4 + rosterBytes));
}

static void rel_send(void)
{
    int32_t i;
    uint8_t payload[2 + NET_RX_CAP];
    if (!g_relActive || g_relSize == 0)
        return;
    wr_u16(payload, g_relSeq);
    memcpy(payload + 2, g_relData, g_relSize);
    for (i = 0; i < NET_MAX_PLAYERS; ++i) {
        if (!g_peers[i].inUse || g_peers[i].loadAcked)
            continue;
        if (g_peers[i].id == (uint32_t)g_LocalNetPlayerId)
            continue;
        if (g_peers[i].addr.sin_port == 0)
            continue;
        send_packet(g_gameSock, &g_peers[i].addr, PKT_GAME_REL,
            (uint32_t)g_LocalNetPlayerId, g_peers[i].id,
            payload, (uint16_t)(2 + g_relSize));
    }
    g_relLastSendMs = net_now_ms();
}

static void service_reliable(void)
{
    int32_t i;
    bool pending = false;
    uint32_t now;
    if (!g_relActive)
        return;
    for (i = 0; i < NET_MAX_PLAYERS; ++i) {
        if (g_peers[i].inUse && !g_peers[i].loadAcked
            && g_peers[i].id != (uint32_t)g_LocalNetPlayerId)
            pending = true;
    }
    if (!pending) {
        g_relActive = false;
        return;
    }
    now = net_now_ms();
    if ((uint32_t)(now - g_relStartMs) > 5000u) {
        g_relActive = false;
        return;
    }
    if ((uint32_t)(now - g_relLastSendMs) >= 100u)
        rel_send();
}

static void session_upsert(uint32_t token, const char* name, const struct sockaddr_in* gameAddr)
{
    int32_t i;
    if (g_isHost && token != 0 && token == g_sessionToken)
        return;
    for (i = 0; i < g_sessionCount; ++i) {
        if (token != 0 && g_sessions[i].token == token) {
            copy_name(g_sessions[i].name, sizeof(g_sessions[i].name), name);
            g_sessions[i].gameAddr = *gameAddr;
            return;
        }
    }
    if (g_sessionCount >= NET_MAX_SESSIONS)
        return;
    g_sessions[g_sessionCount].token = token;
    copy_name(g_sessions[g_sessionCount].name, sizeof(g_sessions[g_sessionCount].name), name);
    g_sessions[g_sessionCount].gameAddr = *gameAddr;
    ++g_sessionCount;
}

static void handle_packet(const uint8_t* buf, int32_t n, const struct sockaddr_in* from, bool fromDiscovery)
{
    uint32_t magic;
    uint8_t type;
    uint16_t payloadLen;
    uint32_t fromId;
    uint32_t toId;
    uint32_t token;
    const uint8_t* payload;
    NetPeer* sender;

    if (n < NET_HDR_SIZE)
        return;
    magic = rd_u32(buf);
    if (magic != NET_MAGIC)
        return;
    type = buf[4];
    payloadLen = rd_u16(buf + 5);
    fromId = rd_u32(buf + 7);
    toId = rd_u32(buf + 11);
    token = rd_u32(buf + 15);
    if ((int32_t)payloadLen > n - NET_HDR_SIZE || payloadLen > NET_RX_CAP + 8)
        return;
    payload = buf + NET_HDR_SIZE;

    if (type == PKT_DISCOVER) {
        if (g_isHost && g_inSession)
            send_beacon_to(from);
        return;
    }

    if (type == PKT_BEACON) {
        struct sockaddr_in gameAddr;
        char name[32];
        uint16_t gamePort;
        uint8_t nameLen;
        if (payloadLen < 4)
            return;
        gamePort = rd_u16(payload);
        nameLen = payload[3];
        if (gamePort == 0 || (int32_t)nameLen > (int32_t)payloadLen - 4)
            return;
        if (nameLen > 31)
            nameLen = 31;
        memcpy(name, payload + 4, nameLen);
        name[nameLen] = 0;
        if (name[0] == 0)
            copy_name(name, sizeof(name), "session");
        memset(&gameAddr, 0, sizeof(gameAddr));
        gameAddr.sin_family = AF_INET;
        gameAddr.sin_addr = from->sin_addr;
        gameAddr.sin_port = htons(gamePort);
        if (g_isHost && g_gamePort == gamePort && from->sin_addr.s_addr == htonl(INADDR_LOOPBACK))
            return;
        session_upsert(token, name, &gameAddr);
        return;
    }

    /* Only discovery is allowed outside a selected session or on its socket. */
    if (!g_inSession || fromDiscovery)
        return;

    if (type == PKT_JOIN) {
        NetPeer* peer;
        uint32_t assigned;
        struct sockaddr_in joiner;
        if (!g_isHost || !g_playerCreated || fromId != 0 || toId != 0
            || (token != 0 && token != g_sessionToken))
            return;
        if (payloadLen < 2) {
            send_packet(g_gameSock, from, PKT_JOIN_DENY, (uint32_t)g_LocalNetPlayerId, 0, NULL, 0);
            return;
        }
        /* JOIN is sent from the client's game socket. Reply to that endpoint,
           also when NAT changes the advertised local port. A retry must reuse
           its assignment even after the lobby fills or loading starts. */
        joiner = *from;
        peer = peer_find_endpoint(&joiner);
        if (peer) {
            peer->lastHeardMs = net_now_ms();
            send_join_ok(peer);
            return;
        }
        if (g_joinsFrozen || peer_count() >= NET_MAX_PLAYERS) {
            send_packet(g_gameSock, from, PKT_JOIN_DENY, (uint32_t)g_LocalNetPlayerId, 0, NULL, 0);
            return;
        }
        assigned = g_nextPlayerId++;
        if (assigned == 0)
            assigned = g_nextPlayerId++;
        peer = peer_upsert(assigned);
        if (!peer) {
            send_packet(g_gameSock, from, PKT_JOIN_DENY, (uint32_t)g_LocalNetPlayerId, 0, NULL, 0);
            return;
        }
        peer->addr = joiner;
        if (!is_loopback_ip(joiner.sin_addr.s_addr))
            peer->hostIp = probe_local_ipv4(&joiner);
        send_join_ok(peer);
        send_roster_all();
        printf("[net] player %u joined\n", assigned);
        fflush(stdout);
        return;
    }

    if (type == PKT_LEAVE && fromId == 0) {
        /* Join cancel: the client gave up before it learned its id. Match it
           by endpoint, as JOIN retries are matched. */
        NetPeer* peer;
        if (!g_isHost || !g_playerCreated || (token != 0 && token != g_sessionToken))
            return;
        peer = peer_find_endpoint(from);
        if (!peer || peer->id == (uint32_t)g_LocalNetPlayerId)
            return;
        printf("[net] player %u cancelled its join\n", peer->id);
        fflush(stdout);
        memset(peer, 0, sizeof(*peer));
        send_roster_all();
        return;
    }

    if (type == PKT_JOIN_OK || type == PKT_JOIN_DENY) {
        uint32_t assigned;
        if (g_isHost || !g_haveHost || g_playerCreated || g_joinResult != 0
            || !same_endpoint(from, &g_hostAddr) || fromId != 1 || token == 0
            || (g_sessionToken != 0 && token != g_sessionToken))
            return;
        if (type == PKT_JOIN_DENY) {
            g_joinResult = -1;
            return;
        }
        if (payloadLen < 5)
            return;
        assigned = rd_u32(payload);
        if (assigned <= 1 || assigned > 0x7fffffffu || toId != assigned
            || !roster_valid(payload + 4, (uint16_t)(payloadLen - 4), assigned))
            return;
        /* Explicit host:port joins start without a discovery token. */
        g_sessionToken = token;
        g_LocalNetPlayerId = (int32_t)assigned;
        apply_roster(payload + 4, payloadLen - 4, false);
        peer_upsert((uint32_t)g_LocalNetPlayerId);
        g_joinResult = 1;
        return;
    }

    /* Everything else comes from a known session member at its recorded
       endpoint. Peer ids are never 0, so fromId 0 has no sender here. */
    if (!g_playerCreated || g_sessionToken == 0 || token != g_sessionToken
        || (toId != 0 && toId != (uint32_t)g_LocalNetPlayerId)
        || fromId == (uint32_t)g_LocalNetPlayerId)
        return;
    sender = peer_find(fromId);
    if (!sender || !same_endpoint(from, &sender->addr))
        return;
    sender->lastHeardMs = net_now_ms();

    if (type == PKT_PING)
        return;

    if (type == PKT_ROSTER) {
        if (g_isHost || fromId != 1
            || !roster_valid(payload, payloadLen, (uint32_t)g_LocalNetPlayerId))
            return;
        apply_roster(payload, payloadLen, true);
        if ((uint32_t)g_LocalNetPlayerId != 0)
            peer_upsert((uint32_t)g_LocalNetPlayerId);
        return;
    }

    if (type == PKT_LEAVE) {
        peer_remove(fromId);
        if (g_isHost) {
            printf("[net] player %u left\n", fromId);
            fflush(stdout);
            send_roster_all();
        } else if (fromId == 1) {
            g_netError = 1;
        }
        return;
    }

    if (type == PKT_REL_ACK) {
        uint16_t seq;
        if (payloadLen < 2)
            return;
        seq = rd_u16(payload);
        if (!g_relActive || seq != g_relSeq)
            return;
        sender->loadAcked = true;
        return;
    }

    if (type == PKT_GAME || type == PKT_GAME_REL) {
        const uint8_t* body = payload;
        uint16_t bodyLen = payloadLen;
        uint16_t seq = 0;
        uint8_t ack[2];
        if (type == PKT_GAME_REL) {
            if (payloadLen < 2)
                return;
            seq = rd_u16(payload);
            body = payload + 2;
            bodyLen = (uint16_t)(payloadLen - 2);
        }
        if (bodyLen == 0 || bodyLen > NET_RX_CAP)
            return;
        if (type == PKT_GAME) {
            queue_push(fromId, body, (uint8_t)bodyLen);
            return;
        }
        /* Ack only what is queued: with a full queue the sender retransmits.
           A repeat of the last sequence from this sender is already queued;
           ack it again because the earlier ack may have been lost. */
        if (!sender->haveRelDelivered || seq != sender->relDelivered) {
            if (!queue_push(fromId, body, (uint8_t)bodyLen))
                return;
            sender->haveRelDelivered = true;
            sender->relDelivered = seq;
        }
        wr_u16(ack, seq);
        send_packet(g_gameSock, &sender->addr, PKT_REL_ACK, (uint32_t)g_LocalNetPlayerId, fromId, ack, 2);
    }
}

static void drain_sock(NetSock sock, bool fromDiscovery)
{
    int32_t handled;
    if (sock == NET_BAD_SOCK)
        return;
    for (handled = 0; handled < NET_MAX_DRAIN_PER_CALL; ++handled) {
        uint8_t buf[NET_HDR_SIZE + NET_RX_CAP + 64];
        struct sockaddr_in from;
        NetAddrLen fromLen = (NetAddrLen)sizeof(from);
        int32_t n;
        memset(&from, 0, sizeof(from));
        n = (int32_t)recvfrom(sock, (char*)buf, (int32_t)sizeof(buf), 0, (struct sockaddr*)&from, &fromLen);
        if (n < 0) {
            if (net_recv_error_is_transient())
                continue;
            break;
        }
        if (n == 0)
            continue;
        handle_packet(buf, n, &from, fromDiscovery);
    }
}

/* The local loop did not service the sockets for a while (level load or a
   blocking menu step): restart every peer's silence clock. */
static void grant_peer_grace(uint32_t now)
{
    int32_t i;
    for (i = 0; i < NET_MAX_PLAYERS; ++i) {
        if (g_peers[i].inUse)
            g_peers[i].lastHeardMs = now;
    }
}

/* Host only: drop peers that went silent and tell the others. */
static void expire_silent_peers(uint32_t now)
{
    int32_t i;
    bool removed = false;
    uint32_t timeout = g_joinsFrozen ? NET_PEER_TIMEOUT_LOADING_MS : NET_PEER_TIMEOUT_LOBBY_MS;
    for (i = 0; i < NET_MAX_PLAYERS; ++i) {
        if (!g_peers[i].inUse || g_peers[i].id == (uint32_t)g_LocalNetPlayerId)
            continue;
        if ((uint32_t)(now - g_peers[i].lastHeardMs) <= timeout)
            continue;
        printf("[net] player %u timed out\n", g_peers[i].id);
        fflush(stdout);
        memset(&g_peers[i], 0, sizeof(g_peers[i]));
        removed = true;
    }
    if (removed)
        send_roster_all();
}

static void send_keepalives(uint32_t now)
{
    int32_t i;
    for (i = 0; i < NET_MAX_PLAYERS; ++i) {
        if (!g_peers[i].inUse || g_peers[i].id == (uint32_t)g_LocalNetPlayerId
            || g_peers[i].addr.sin_port == 0)
            continue;
        if ((uint32_t)(now - g_peers[i].lastSentMs) < NET_KEEPALIVE_MS)
            continue;
        send_packet(g_gameSock, &g_peers[i].addr, PKT_PING,
            (uint32_t)g_LocalNetPlayerId, g_peers[i].id, NULL, 0);
    }
}

static void service_io(void)
{
    uint32_t now = net_now_ms();
    bool live = g_inSession && g_playerCreated && g_gameSock != NET_BAD_SOCK;
    if (live && g_lastServiceMs != 0 && (uint32_t)(now - g_lastServiceMs) > NET_LOCAL_STALL_MS)
        grant_peer_grace(now);
    g_lastServiceMs = now;
    drain_sock(g_discoverySock, true);
    drain_sock(g_gameSock, false);
    service_reliable();
    now = net_now_ms();
    if (live) {
        if (g_isHost)
            expire_silent_peers(now);
        send_keepalives(now);
    }
    if (g_isHost && g_inSession) {
        if (g_lastBeaconMs == 0 || (uint32_t)(now - g_lastBeaconMs) >= 500u)
            broadcast_beacon();
    }
}

/* Tell the session we are going. A client whose join never completed still
   sends a cancel (fromId 0) to the host, which may already hold its slot. */
static void send_leave(void)
{
    int32_t i;
    if (g_gameSock == NET_BAD_SOCK || !g_inSession)
        return;
    if (!g_playerCreated) {
        if (!g_isHost && g_haveHost)
            send_packet(g_gameSock, &g_hostAddr, PKT_LEAVE,
                (uint32_t)g_LocalNetPlayerId, 1, NULL, 0);
        return;
    }
    for (i = 0; i < NET_MAX_PLAYERS; ++i) {
        if (!g_peers[i].inUse)
            continue;
        if (g_peers[i].id == (uint32_t)g_LocalNetPlayerId)
            continue;
        if (g_peers[i].addr.sin_port == 0)
            continue;
        send_packet(g_gameSock, &g_peers[i].addr, PKT_LEAVE,
            (uint32_t)g_LocalNetPlayerId, g_peers[i].id, NULL, 0);
    }
}

static void rebuild_slots(void)
{
    int32_t i;
    int32_t n = 0;
    int32_t a;
    int32_t b;
    for (i = 0; i < NET_MAX_PLAYERS; ++i) {
        g_NetPlayers[i].playerNetworkId = 0;
        g_NetPlayers[i].isActive = 0;
    }
    for (i = 0; i < NET_MAX_PLAYERS; ++i) {
        if (!g_peers[i].inUse || n >= NET_MAX_PLAYERS)
            continue;
        g_NetPlayers[n].playerNetworkId = (int32_t)g_peers[i].id;
        g_NetPlayers[n].isActive = 1;
        ++n;
    }
    g_ActiveNetworkPlayerLiveCount = n;
    for (a = 0; a < n; ++a) {
        for (b = 1; b < n; ++b) {
            if (g_NetPlayers[b].playerNetworkId < g_NetPlayers[b - 1].playerNetworkId) {
                NetPlayerSlot tmp = g_NetPlayers[b - 1];
                g_NetPlayers[b - 1] = g_NetPlayers[b];
                g_NetPlayers[b] = tmp;
            }
        }
    }
}

static void clear_session_state(void)
{
    g_isHost = false;
    g_inSession = false;
    g_playerCreated = false;
    g_joinsFrozen = false;
    g_haveHost = false;
    g_sessionToken = 0;
    g_nextPlayerId = 2;
    g_sessionName[0] = 0;
    g_relActive = false;
    g_relSize = 0;
    g_lastBeaconMs = 0;
    g_lastServiceMs = 0;
    g_joinResult = 0;
    g_haveLocalIp = false;
    g_localIp = 0;
    memset(&g_hostAddr, 0, sizeof(g_hostAddr));
    peers_clear();
    queue_clear();
    g_LocalNetPlayerId = 0;
    g_ActiveNetworkPlayerLiveCount = 0;
    memset(g_NetPlayers, 0, sizeof(g_NetPlayers));
}

static bool resolve_host(const char* host, uint16_t port, struct sockaddr_in* out)
{
    struct addrinfo hints;
    struct addrinfo* res = NULL;
    char portText[8];
    int32_t rc;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_DGRAM;
    snprintf(portText, sizeof(portText), "%u", (uint32_t)port);
    rc = getaddrinfo(host, portText, &hints, &res);
    if (rc != 0 || !res)
        return false;
    memset(out, 0, sizeof(*out));
    if (res->ai_addrlen >= sizeof(*out))
        *out = *(struct sockaddr_in*)res->ai_addr;
    else
        memcpy(out, res->ai_addr, res->ai_addrlen);
    freeaddrinfo(res);
    return out->sin_port != 0;
}

static const char* connect_target_source(void)
{
    if (g_haveDirectOverride && g_directOverride[0])
        return g_directOverride;
    return getenv("ATG_NET_CONNECT");
}

static bool parse_connect_target(char* hostOut, size_t hostCap, uint16_t* portOut, bool* portExplicit)
{
    const char* env = connect_target_source();
    char buf[256];
    char* colon;
    uint64_t port;
    if (!env || !env[0])
        return false;
    copy_name(buf, sizeof(buf), env);
    colon = strrchr(buf, ':');
    *portExplicit = false;
    *portOut = NET_DISCOVERY_PORT;
    if (colon && colon != buf && strchr(buf, ':') == colon) {
        *colon = 0;
        port = (uint64_t)strtoul(colon + 1, NULL, 10);
        if (port > 0 && port <= 65535) {
            *portOut = (uint16_t)port;
            *portExplicit = true;
        }
    }
    copy_name(hostOut, hostCap, buf);
    return hostOut[0] != 0;
}

/* Wait up to timeoutMs for either socket to become readable. */
static int32_t wait_ms(NetSock a, NetSock b, int32_t timeoutMs)
{
    fd_set readSet;
    struct timeval tv;
    NetSock maxSock = NET_BAD_SOCK;
    bool any = false;
    FD_ZERO(&readSet);
    if (a != NET_BAD_SOCK) {
        FD_SET(a, &readSet);
        maxSock = a;
        any = true;
    }
    if (b != NET_BAD_SOCK) {
        FD_SET(b, &readSet);
        if (!any || b > maxSock)
            maxSock = b;
        any = true;
    }
    if (!any)
        return 0;
    tv.tv_sec = timeoutMs / 1000;
    tv.tv_usec = (timeoutMs % 1000) * 1000;
    /* Windows ignores the first argument. */
    return select((int32_t)maxSock + 1, &readSet, NULL, NULL, &tv);
}

/* Retail 0041D5C0 -> 004992E0 -> 00467300: with DirectPlay enabled and
   g_UsingDirectPlay == 2, destroy the local player, close the session and
   release the DirectPlay objects whenever they exist, then clear the error
   code. Here the transport is the discovery and game sockets. */
void DirectPlay_DisposeIfNetGame(void)
{
    if (!g_DirectPlayEnabled || g_UsingDirectPlay != 2)
        return;
    if (!g_inSession && !g_transportReady
        && g_discoverySock == NET_BAD_SOCK && g_gameSock == NET_BAD_SOCK)
        return;
    send_leave();
    clear_session_state();
    close_game_socket();
    close_discovery_socket();
    g_transportReady = false;
    g_netError = 0;
}

int32_t NetLobby_EnumerateNetworkProviders(void)
{
    g_providerReady = true;
    g_netError = 0;
    return 1;
}

int32_t NetLobby_GetDiscoveredSessionCount(void)
{
    return g_providerReady ? NET_PROVIDER_COUNT : 0;
}

char* NetLobby_GetLinkedListItemByIndex(int32_t index)
{
    if (!g_providerReady || index < 0 || index >= NET_PROVIDER_COUNT)
        return NULL;
    return s_providers[index];
}

void NetBridge_SetDirectConnect(const char* text)
{
    if (!text || !text[0]) {
        g_haveDirectOverride = false;
        g_directOverride[0] = 0;
        return;
    }
    copy_name(g_directOverride, sizeof(g_directOverride), text);
    g_haveDirectOverride = true;
}

int32_t NetBridge_SelectedProviderIsDirect(void)
{
    return g_selectedProvider == NET_PROVIDER_DIRECT;
}

int32_t NetLobby_InitializeDirectPlayConnection(int32_t providerIndex)
{
    if (!g_providerReady || providerIndex < 0 || providerIndex >= NET_PROVIDER_COUNT) {
        g_netError = 1;
        return 0;
    }
    g_selectedProvider = providerIndex;
    if (providerIndex != NET_PROVIDER_DIRECT)
        NetBridge_SetDirectConnect(NULL);
    if (!ensure_discovery()) {
        g_netError = 1;
        return 0;
    }
    g_transportReady = true;
    g_netError = 0;
    return 1;
}

int32_t NetLobby_RefreshAvailableSessions(void)
{
    char host[256];
    uint16_t envPort = NET_DISCOVERY_PORT;
    bool portExplicit = false;
    bool haveEnv;
    struct sockaddr_in directAddr;
    struct sockaddr_in discoverAddr;
    uint32_t start;
    uint32_t nextProbe;
    bool haveDirect = false;
    bool haveDiscover = false;

    if (!g_transportReady && !ensure_discovery()) {
        g_netError = 1;
        return 0;
    }
    g_sessionCount = 0;
    memset(g_sessions, 0, sizeof(g_sessions));
    memset(&directAddr, 0, sizeof(directAddr));
    memset(&discoverAddr, 0, sizeof(discoverAddr));
    haveEnv = parse_connect_target(host, sizeof(host), &envPort, &portExplicit);
    if (haveEnv && resolve_host(host, NET_DISCOVERY_PORT, &discoverAddr)) {
        haveDiscover = true;
        send_discover_to(&discoverAddr);
    }
    if (haveEnv && portExplicit && envPort != NET_DISCOVERY_PORT
        && resolve_host(host, envPort, &directAddr))
        haveDirect = true;
    broadcast_discover();
    start = net_now_ms();
    nextProbe = start + 300u;
    while ((uint32_t)(net_now_ms() - start) < 1000u) {
        wait_ms(g_discoverySock, g_gameSock, 50);
        service_io();
        if ((uint32_t)(net_now_ms() - nextProbe) < 0x80000000u) {
            broadcast_discover();
            if (haveDiscover)
                send_discover_to(&discoverAddr);
            nextProbe = net_now_ms() + 300u;
        }
    }
    if (haveDirect) {
        int32_t i;
        bool found = false;
        for (i = 0; i < g_sessionCount; ++i) {
            if (g_sessions[i].gameAddr.sin_addr.s_addr == directAddr.sin_addr.s_addr) {
                found = true;
                break;
            }
        }
        if (!found)
            session_upsert(0, host, &directAddr);
    }
    g_netError = 0;
    return 1;
}

int32_t NetLobby_GetAvailableServerCount(void)
{
    return g_sessionCount;
}

char* NetLobby_GetSessionNameByIndex(int32_t sessionIndex)
{
    if (sessionIndex < 0 || sessionIndex >= g_sessionCount)
        return NULL;
    return g_sessions[sessionIndex].name;
}

int32_t NetLobby_ConnectToHostSession(const char* a1)
{
    if (!ensure_discovery() || !ensure_game_socket()) {
        g_netError = 1;
        return 0;
    }
    peers_clear();
    queue_clear();
    g_isHost = true;
    g_inSession = true;
    g_playerCreated = false;
    g_joinsFrozen = false;
    g_haveHost = false;
    g_nextPlayerId = 2;
    g_relActive = false;
    g_lastServiceMs = 0;
    g_haveLocalIp = false;
    ++g_tokenSalt;
    g_sessionToken = net_now_ms() ^ ((uint32_t)g_gamePort << 16) ^ (g_tokenSalt * 0x9E3779B9u);
    if (g_sessionToken == 0)
        g_sessionToken = 1;
    copy_name(g_sessionName, sizeof(g_sessionName), a1);
    g_netError = 0;
    broadcast_beacon();
    printf("[net] hosting '%s' on UDP port %u\n", g_sessionName, (uint32_t)g_gamePort);
    fflush(stdout);
    return 1;
}

int32_t NetLobby_ConnectToSession(int32_t sessionIndex)
{
    if (sessionIndex < 0 || sessionIndex >= g_sessionCount)
        return 0;
    if (!ensure_game_socket()) {
        g_netError = 1;
        return 0;
    }
    peers_clear();
    queue_clear();
    g_isHost = false;
    g_inSession = true;
    g_playerCreated = false;
    g_joinsFrozen = false;
    g_lastServiceMs = 0;
    g_haveLocalIp = false;
    g_hostAddr = g_sessions[sessionIndex].gameAddr;
    g_haveHost = true;
    g_sessionToken = g_sessions[sessionIndex].token;
    copy_name(g_sessionName, sizeof(g_sessionName), g_sessions[sessionIndex].name);
    g_netError = 0;
    return 1;
}

int32_t NetLobby_CreateLocalPlayer(char* pPlayerName)
{
    uint8_t joinPayload[2 + 32];
    size_t nameLen;
    uint32_t start;
    if (!g_inSession || g_gameSock == NET_BAD_SOCK) {
        g_netError = 1;
        return 0;
    }
    if (g_isHost) {
        NetPeer* selfPeer = peer_upsert(1);
        g_LocalNetPlayerId = 1;
        g_playerCreated = true;
        if (selfPeer)
            memset(&selfPeer->addr, 0, sizeof(selfPeer->addr));
        rebuild_slots();
        g_netError = 0;
        return 1;
    }
    if (!g_haveHost) {
        g_netError = 1;
        return 0;
    }
    nameLen = pPlayerName ? strlen(pPlayerName) : 0;
    if (nameLen > 15)
        nameLen = 15;
    wr_u16(joinPayload, g_gamePort);
    if (nameLen)
        memcpy(joinPayload + 2, pPlayerName, nameLen);
    g_joinResult = 0;
    send_packet(g_gameSock, &g_hostAddr, PKT_JOIN, 0, 0, joinPayload, (uint16_t)(2 + nameLen));
    start = net_now_ms();
    {
        uint32_t nextJoin = start + 400u;
        while (g_joinResult == 0 && (uint32_t)(net_now_ms() - start) < 2000u) {
            uint32_t now;
            wait_ms(g_gameSock, g_discoverySock, 50);
            service_io();
            now = net_now_ms();
            if ((uint32_t)(now - nextJoin) < 0x80000000u) {
                send_packet(g_gameSock, &g_hostAddr, PKT_JOIN, 0, 0, joinPayload, (uint16_t)(2 + nameLen));
                nextJoin = now + 400u;
            }
        }
    }
    if (g_joinResult != 1) {
        printf("[net] join to '%s' failed\n", g_sessionName);
        fflush(stdout);
        /* Free any slot the host assigned to us, then leave the session so a
           late JOIN_OK cannot set an id or roster. */
        send_leave();
        clear_session_state();
        return 0;
    }
    g_playerCreated = true;
    peer_upsert((uint32_t)g_LocalNetPlayerId);
    rebuild_slots();
    printf("[net] joined '%s' as player %d\n", g_sessionName, g_LocalNetPlayerId);
    fflush(stdout);
    g_netError = 0;
    return 1;
}

void NetLobby_RefreshAndSortPlayers(void)
{
    service_io();
    rebuild_slots();
}

void NetLobby_DisconnectSession(void)
{
    send_leave();
    clear_session_state();
    close_game_socket();
    g_netError = 0;
}

void NetLobby_ShutdownDirectPlay(void)
{
    send_leave();
    clear_session_state();
    close_game_socket();
    close_discovery_socket();
    g_transportReady = false;
    g_providerReady = false;
    g_sessionCount = 0;
    net_shutdown_wsa();
    g_netError = 0;
}

void NetLobby_ZeroNetworkDirectplayGlobals(void)
{
    send_leave();
    clear_session_state();
    close_game_socket();
    close_discovery_socket();
    g_transportReady = false;
    g_providerReady = false;
    g_sessionCount = 0;
    g_netError = 0;
}

int32_t NetLobby_GetActiveNetworkPlayerCount(void)
{
    return g_ActiveNetworkPlayerLiveCount;
}

int32_t Network_GetNetSystemErrorCode(void)
{
    return g_netError;
}

/* Messages over NET_RX_CAP cannot be reported through the byte-sized
   receive length, so they are rejected here rather than truncated. */
void NetPlayer_dpSend(uint8_t playerIdx, void* pMessageData, NetMsgSize messageSize)
{
    uint32_t destId;
    NetPeer* peer;
    if (!g_playerCreated || !g_inSession || g_gameSock == NET_BAD_SOCK)
        return;
    if (playerIdx >= NET_MAX_PLAYERS || !g_NetPlayers[playerIdx].isActive)
        return;
    if (!pMessageData || messageSize == 0 || messageSize > NET_RX_CAP)
        return;
    destId = (uint32_t)g_NetPlayers[playerIdx].playerNetworkId;
    if (destId == 0 || destId == (uint32_t)g_LocalNetPlayerId)
        return;
    peer = peer_find(destId);
    if (!peer || peer->addr.sin_port == 0)
        return;
    send_packet(g_gameSock, &peer->addr, PKT_GAME, (uint32_t)g_LocalNetPlayerId, destId,
        pMessageData, (uint16_t)messageSize);
}

void NetPlayer_dpBroadcastPacketToPeers(void* messageData, NetMsgSize messageSize)
{
    uint8_t i;
    for (i = 0; i < NET_MAX_PLAYERS; ++i)
        NetPlayer_dpSend(i, messageData, messageSize);
}

int32_t NetPlayer_PollIncomingPacket(uint8_t* pSenderIndex, void** outpPacketData, uint8_t* outPacketSize)
{
    service_io();
    while (g_qCount > 0) {
        NetGameMsg msg;
        int32_t slot;
        int32_t i;
        if (!queue_pop(&msg))
            break;
        if (msg.size == 0)
            continue;
        if (msg.fromId == (uint32_t)g_LocalNetPlayerId)
            continue;
        slot = -1;
        for (i = 0; i < NET_MAX_PLAYERS; ++i) {
            if (g_NetPlayers[i].isActive
                && (uint32_t)g_NetPlayers[i].playerNetworkId == msg.fromId) {
                slot = i;
                break;
            }
        }
        if (slot < 0)
            continue;
        memset(g_rx, 0, sizeof(g_rx));
        memcpy(g_rx, msg.data, msg.size);
        g_rx[msg.size] = 0;
        if (pSenderIndex)
            *pSenderIndex = (uint8_t)slot;
        if (outpPacketData)
            *outpPacketData = g_rx;
        if (outPacketSize)
            *outPacketSize = msg.size;
        return 1;
    }
    return 0;
}

int32_t NetLobby_FindNextActivePlayer(int32_t startingPlayerId)
{
    int32_t result = startingPlayerId + 1;
    if (result >= NET_MAX_PLAYERS)
        return -1;
    while (result < NET_MAX_PLAYERS && !g_NetPlayers[result].isActive)
        ++result;
    if (result >= NET_MAX_PLAYERS)
        return -1;
    return result;
}

int32_t NetLobby_GetNextPeerIndex(int32_t startingPlayerId)
{
    int32_t result = startingPlayerId + 1;
    if (result >= NET_MAX_PLAYERS)
        return -1;
    while (result < NET_MAX_PLAYERS) {
        if (g_NetPlayers[result].isActive
            && g_NetPlayers[result].playerNetworkId != g_LocalNetPlayerId)
            return result;
        ++result;
    }
    return -1;
}

int32_t NetLobby_GetNextActiveIndex(int32_t startIndex)
{
    int32_t result = startIndex;
    if (startIndex >= NET_MAX_PLAYERS)
        return 0;
    while (result < NET_MAX_PLAYERS && !g_NetPlayers[result].isActive)
        ++result;
    if (result >= NET_MAX_PLAYERS)
        return 0;
    return result;
}

void NetLobby_UnregisterPlayerSlot(int32_t playerSlotIdx)
{
    uint32_t id;
    if (playerSlotIdx < 0 || playerSlotIdx >= NET_MAX_PLAYERS)
        return;
    if (!g_NetPlayers[playerSlotIdx].isActive)
        return;
    id = (uint32_t)g_NetPlayers[playerSlotIdx].playerNetworkId;
    g_NetPlayers[playerSlotIdx].playerNetworkId = 0;
    g_NetPlayers[playerSlotIdx].isActive = 0;
    if (g_ActiveNetworkPlayerLiveCount > 0)
        --g_ActiveNetworkPlayerLiveCount;
    peer_remove(id);
}

void NetLobby_BroadcastLoadSignal(void)
{
    size_t len = strlen(kLetsGo) + 1;
    int32_t i;
    g_joinsFrozen = true;
    if (!g_playerCreated || !g_inSession || len > NET_RX_CAP)
        return;
    if (g_relSeq == 65535)
        g_relSeq = 1;
    else
        ++g_relSeq;
    memcpy(g_relData, kLetsGo, len);
    g_relSize = (uint8_t)len;
    g_relActive = true;
    g_relStartMs = net_now_ms();
    g_relLastSendMs = g_relStartMs - 1000u;
    for (i = 0; i < NET_MAX_PLAYERS; ++i)
        g_peers[i].loadAcked = (!g_peers[i].inUse || g_peers[i].id == (uint32_t)g_LocalNetPlayerId);
    rel_send();
}

int32_t NetLobby_CheckForLoadSignal(void)
{
    uint8_t sender = 0;
    uint8_t size = 0;
    void* data = NULL;
    if (NetPlayer_PollIncomingPacket(&sender, &data, &size) != 1 || !data)
        return 0;
    return strcmp(kLetsGo, (const char*)data) == 0;
}

int32_t NetPlayer_SynchronizeStage_PingHandshake(void)
{
    bool got[NET_MAX_PLAYERS];
    int32_t acked = 1;
    uint32_t windowStart = 0;
    bool windowOpen = false;
    int32_t tries = 0;
    size_t seatbeltLen = strlen(kSeatbelt) + 1;

    memset(got, 0, sizeof(got));
    for (;;) {
        if (windowOpen && (uint32_t)(net_now_ms() - windowStart) <= NET_SYNC_WINDOW_MS) {
            uint8_t sender = 0;
            uint8_t size = 0;
            void* data = NULL;
            if (NetPlayer_PollIncomingPacket(&sender, &data, &size) == 1) {
                if (data
                    && sender < NET_MAX_PLAYERS
                    && !got[sender]
                    && strcmp(kSeatbelt, (const char*)data) == 0) {
                    got[sender] = true;
                    ++acked;
                }
            } else {
                /* Nothing queued: sleep until a datagram arrives or briefly. */
                wait_ms(g_gameSock, NET_BAD_SOCK, NET_SYNC_WAIT_MS);
            }
            if (g_ActiveNetworkPlayerLiveCount <= acked)
                return 1;
            continue;
        }
        windowStart = net_now_ms();
        windowOpen = true;
        if (++tries > NET_SYNC_MAX_WINDOWS)
            return 0;
        {
            uint8_t slot;
            for (slot = 0; slot < NET_MAX_PLAYERS; ++slot) {
                if (!g_NetPlayers[slot].isActive)
                    continue;
                if (g_NetPlayers[slot].playerNetworkId == g_LocalNetPlayerId)
                    continue;
                NetPlayer_dpSend(slot, (void*)kSeatbelt, (NetMsgSize)seatbeltLen);
            }
        }
    }
}
