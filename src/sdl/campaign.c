#include "campaign.h"
#include "campaign_cutscene.h"
#include "settings.h"
#include "player_a.h"
#include "menu.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <dirent.h>
#endif

#define CAMPAIGN_REQ_UNSET  -1
#define CAMPAIGN_REQ_RETAIL 0
#define CAMPAIGN_REQ_LONDON 1
#define CAMPAIGN_REQ_LONDON61 2

/* Kept in the 1997 spelling; HostFopen applies the host's path form. */
#define LONDON_MISSION_SRC "..\\gtadata\\uk\\missuk.ini"
#define LONDON61_MISSION   "..\\gtadata\\uk\\missuke.ini"
#define LONDON61_STYLE     "..\\gtadata\\uk\\Sty001.g24"
#define RETAIL_MISSION     "..\\gtadata\\mission.ini"

static int32_t s_req = CAMPAIGN_REQ_UNSET;
static int32_t s_saw;
static int32_t s_has_retail;
static int32_t s_has_london;
static int32_t s_has_london61;
static int32_t s_london;
static int32_t s_restart;
static char s_mapped[CAMPAIGN_PATH_SIZE];

static uint8_t FoldChar(char c)
{
    uint8_t value = (uint8_t)c;
    if (value >= 'A' && value <= 'Z')
        value = (uint8_t)(value - 'A' + 'a');
    return value;
}

/* ASCII case-insensitive equality; GTADATA names are ASCII. */
static bool StrEqI(const char* a, const char* b)
{
    while (*a && *b)
    {
        if (FoldChar(*a) != FoldChar(*b))
            return false;
        a++;
        b++;
    }
    return *a == *b;
}

static bool IsSep(char c)
{
    return c == '\\' || c == '/';
}

/* Case-insensitive prefix test. */
static bool MatchI(const char* s, const char* lit)
{
    while (*lit)
    {
        if (FoldChar(*s++) != FoldChar(*lit++))
            return false;
    }
    return true;
}

static bool EndsWithI(const char* s, const char* suffix)
{
    size_t length = strlen(s);
    size_t suffixLength = strlen(suffix);
    return length >= suffixLength && StrEqI(s + length - suffixLength, suffix);
}

#ifndef _WIN32
static bool HostPathExists(const char* path)
{
    struct stat st;
    return stat(path, &st) == 0;
}

/* Replace each missing component with a case-insensitive directory match.
   Stops at the first component without a match and leaves the remainder as
   given, so a file about to be created keeps its spelling. */
static void ResolveCaseInsensitive(char* path)
{
    char* component = path;

    if (*component == '/')
        ++component;
    while (*component)
    {
        char* end = strchr(component, '/');
        if (end)
            *end = '\0';
        if (*component && !HostPathExists(path))
        {
            DIR* dir;
            struct dirent* entry;
            bool found = false;

            if (component == path)
                dir = opendir(".");
            else if (component - 1 == path)
                dir = opendir("/");
            else
            {
                component[-1] = '\0';
                dir = opendir(path);
                component[-1] = '/';
            }
            if (dir)
            {
                while ((entry = readdir(dir)) != NULL)
                {
                    /* Equal ignoring ASCII case implies equal length. */
                    if (StrEqI(entry->d_name, component))
                    {
                        memcpy(component, entry->d_name, strlen(component));
                        found = true;
                        break;
                    }
                }
                closedir(dir);
            }
            if (!found)
            {
                if (end)
                    *end = '/';
                return;
            }
        }
        if (!end)
            return;
        *end = '/';
        component = end + 1;
    }
}
#endif

const char* Campaign_HostPath(const char* path, char* out, size_t outSize)
{
#ifdef _WIN32
    (void)out;
    (void)outSize;
    return path;
#else
    size_t i;
    size_t length;

    if (!path || !out)
        return path;
    length = strlen(path);
    if (length + 1 > outSize)
        return path;
    for (i = 0; i <= length; ++i)
        out[i] = path[i] == '\\' ? '/' : path[i];
    if (!HostPathExists(out))
        ResolveCaseInsensitive(out);
    return out;
#endif
}

/* The one host-side open. Windows keeps the CRT behaviour unchanged. */
static FILE* HostFopen(const char* path, const char* mode)
{
#ifdef _WIN32
    return fopen(path, mode);
#else
    char host[CAMPAIGN_PATH_SIZE];
    return fopen(Campaign_HostPath(path, host, sizeof(host)), mode);
#endif
}

/* Probes skip pack remapping: Finalize may run again after a pack is active. */
static bool FileExists(const char* path)
{
    FILE* fp = HostFopen(path, "rb");
    if (!fp)
        return false;
    fclose(fp);
    return true;
}

typedef struct LeafAlias
{
    const char* from;
    const char* to;
} LeafAlias;

/* 1961 renames the audio leaf in place. Both the gtadata and gtadata/uk
   forms use this rule, with either separator. */
static const char* London61AudioLeaf(const char* leaf)
{
    return Campaign_IsLondon61() && StrEqI(leaf, "0.wav") ? "0e.wav" : NULL;
}

static const char* AliasLeaf(const char* leaf)
{
    static const LeafAlias k_london[] = {
        { "mission.ini", "missuk.ini" },
        { "english.fxt", "enguk.fxt" },
        { "french.fxt", "freuk.fxt" },
        { "german.fxt", "geruk.fxt" },
        { "italian.fxt", "itauk.fxt" },
        { "japanese.fxt", "japuk.fxt" },
        { "special.fxt", "enguk.fxt" },
        { "player_a.dat", "player_sdl.dat" }
    };
    /* Gta_61.exe path strings: mission 0050136C, text 005030DC,
       profile 004FE890, style format 00502EE8, logo0 leaf 004FFA7E.
       player_61_sdl.dat is a separate host-format progress file. */
    static const LeafAlias k_london61[] = {
        { "mission.ini", "missuke.ini" },
        { "player_a.dat", "player_61_sdl.dat" },
        { "style001.g24", "Sty001.g24" },
        { "f_logo0.raw", "f_logoe0.raw" },
        { "f_logo1.raw", "f_logoe1.raw" },
        { "f_logo2.raw", "f_logoe2.raw" },
        { "f_logo3.raw", "f_logoe3.raw" },
        { "f_logo4.raw", "f_logoe4.raw" },
        { "f_logo5.raw", "f_logoe5.raw" },
        { "f_logo6.raw", "f_logoe6.raw" },
        { "f_logo7.raw", "f_logoe7.raw" }
    };
    const char* audio;
    size_t i;

    if (Campaign_IsLondon61())
    {
        audio = London61AudioLeaf(leaf);
        if (audio)
            return audio;
        for (i = 0; i < sizeof(k_london61) / sizeof(k_london61[0]); ++i)
        {
            if (StrEqI(leaf, k_london61[i].from))
                return k_london61[i].to;
        }
        /* The supplied 1961 text is English only. */
        if (EndsWithI(leaf, ".fxt"))
            return "enguke.fxt";
    }
    for (i = 0; i < sizeof(k_london) / sizeof(k_london[0]); ++i)
    {
        if (StrEqI(leaf, k_london[i].from))
            return k_london[i].to;
    }
    return NULL;
}

static bool LeaveOnRetailRoot(const char* leaf)
{
    return StrEqI(leaf, "kanji.bit") || StrEqI(leaf, "kanji.idx");
}

/* out = path[0, keep) + insert + dir[0, dirLen) + leaf; path itself if it does not fit. */
static const char* WriteMapped(char* out, size_t outSize, const char* path, size_t keep,
                               const char* insert, const char* dir, size_t dirLen, const char* leaf)
{
    size_t insertLen = strlen(insert);

    if (!out || keep + insertLen + dirLen + strlen(leaf) + 1 > outSize)
        return path;
    memcpy(out, path, keep);
    memcpy(out + keep, insert, insertLen);
    memcpy(out + keep + insertLen, dir, dirLen);
    strcpy(out + keep + insertLen + dirLen, leaf);
    return out;
}

const char* Campaign_MapPathTo(const char* path, char* out, size_t outSize)
{
    const char* p;
    const char* rest;
    const char* leaf;
    const char* alias;
    const char* q;
    char ukDir[4] = { 'u', 'k', '\\', '\0' };

    if (!s_london || !path)
        return path;

    rest = NULL;
    for (p = path; *p; ++p)
    {
        if ((p == path || IsSep(p[-1])) && MatchI(p, "gtadata") && IsSep(p[7]))
        {
            rest = p + 8;
            break;
        }
    }
    if (!rest)
        return path;

    leaf = rest;
    for (q = rest; *q; ++q)
    {
        if (IsSep(*q))
            leaf = q + 1;
    }

    q = rest;
    while (*q && !IsSep(*q))
        ++q;
    if ((size_t)(q - rest) == 2 && MatchI(rest, "uk") && (*q == '\0' || IsSep(*q)))
    {
        /* Already inside the London pack; only 1961's uk/audio/0.wav changes. */
        alias = (*q && leaf - (q + 1) == 6 && MatchI(q + 1, "audio") && IsSep(q[6]))
            ? London61AudioLeaf(leaf) : NULL;
        return alias ? WriteMapped(out, outSize, path, (size_t)(leaf - path), "", "", 0, alias) : path;
    }

    if (LeaveOnRetailRoot(leaf))
        return path;

    /* The inserted directory reuses the separator that follows gtadata. */
    ukDir[2] = rest[-1];
    alias = AliasLeaf(leaf);
    return WriteMapped(out, outSize, path, (size_t)(rest - path), ukDir,
                       rest, (size_t)(leaf - rest), alias ? alias : leaf);
}

const char* Campaign_MapPath(const char* path)
{
    return Campaign_MapPathTo(path, s_mapped, sizeof(s_mapped));
}

FILE* Atg_fopen(const char* filename, const char* mode)
{
    char mapped[CAMPAIGN_PATH_SIZE];
    return HostFopen(Campaign_MapPathTo(filename, mapped, sizeof(mapped)), mode);
}

void Campaign_BeginLoad(void)
{
    s_req = CAMPAIGN_REQ_UNSET;
    s_saw = 0;
    s_restart = 0;
}

void Campaign_SetFromIni(const char* value)
{
    s_saw = 1;
    if (!value)
    {
        s_req = CAMPAIGN_REQ_UNSET;
        return;
    }
    if (StrEqI(value, "london") || StrEqI(value, "uk") || StrEqI(value, "1969"))
        s_req = CAMPAIGN_REQ_LONDON;
    else if (StrEqI(value, "london61") || StrEqI(value, "1961"))
        s_req = CAMPAIGN_REQ_LONDON61;
    else if (StrEqI(value, "retail") || StrEqI(value, "gta"))
        s_req = CAMPAIGN_REQ_RETAIL;
    else
        s_req = CAMPAIGN_REQ_UNSET;
}

void Campaign_Finalize(void)
{
    int32_t wanted = s_req;

    s_has_retail = FileExists(RETAIL_MISSION);
    s_has_london = FileExists(LONDON_MISSION_SRC);
    s_has_london61 = s_has_london && FileExists(LONDON61_MISSION) &&
        FileExists(LONDON61_STYLE);

    if (wanted == CAMPAIGN_REQ_LONDON61 && s_has_london61)
        s_london = 2;
    else if (wanted == CAMPAIGN_REQ_LONDON && s_has_london)
        s_london = 1;
    else if (wanted == CAMPAIGN_REQ_RETAIL && s_has_retail)
        s_london = 0;
    else if (s_has_retail)
        s_london = 0;
    else
        s_london = s_has_london ? 1 : 0;

    if (Campaign_IsLondon61())
        Settings_SetLanguage(0); /* Supplied 1961 text is English only. */
    if (s_london)
    {
        /* speuk.fxt on this disc is the retail special.fxt. It still says
           Liberty City and it has no London brief [3000]. */
        if (Settings_GetLanguage() == 99)
        {
            printf("[campaign] London special text is the retail file; using English\n");
            Settings_SetLanguage(0);
        }
    }

    if (wanted == CAMPAIGN_REQ_LONDON && !s_london)
        printf("[campaign] London data is not installed; using Classic\n");
    else if (wanted == CAMPAIGN_REQ_LONDON61 && s_london != 2)
        printf("[campaign] London 1961 data is not installed; using %s\n", Campaign_Label());
    else if (wanted == CAMPAIGN_REQ_RETAIL && s_london)
        printf("[campaign] retail data is not installed; using London 1969\n");
    else
        printf("[campaign] %s\n", Campaign_Label());
}

/* A recognised saved choice is kept when its pack is missing this run, so a
   fallback pack is never written back. Only an absent or unknown key resaves. */
int32_t Campaign_ShouldResave(void)
{
    return !s_saw || s_req == CAMPAIGN_REQ_UNSET;
}

int32_t Campaign_IsLondon(void)
{
    return s_london != 0;
}

/* Menu coordinates read from the retail and London executables. 1961 shares the London layout
   (1961 0043A169 / 0043AE01 / 0043B280 for the profile, rename and results panels). */
static const CampaignMenuLayout k_retail_menu_layout = {
    0, 72, 112,     /* high scores */
    470, 440, 130,  /* city card, level/loading scores */
    69, 32,         /* mission key */
    414, 202,       /* profile scores */
    418             /* results scores */
};
static const CampaignMenuLayout k_london_menu_layout = {
    -36, 108, 124,  /* gta_uk.exe 00437E20 */
    400, 388, 170,  /* gta_uk.exe 00437A30; loading 00438B60 (call 00438C05) */
    75, 25,         /* gta_uk.exe 00437A30 */
    369, 212,       /* gta_uk.exe 00439E98 / 0043AAEA */
    388             /* gta_uk.exe 0043AFB0 (call 0043B03C) */
};

const CampaignMenuLayout* Campaign_MenuLayout(void)
{
    return s_london ? &k_london_menu_layout : &k_retail_menu_layout;
}

int32_t Campaign_IsLondon61(void)
{
    return s_london == 2;
}

/* Defined in menu.c. Not declared in menu.h: adding them there shifts MSVC 4.2 code
   generation in the matching units that include it. */
extern CityMissionData g_SinglePlayerCityTable[3];
extern CityMissionData g_MultiplayerCityTable[3];

static void FillLondonCity(CityMissionData* city, const int16_t* ids, int32_t count, bool sequentialChapters)
{
    int32_t i;

    city->missionCount = (int8_t)count;
    for (i = 0; i < 4; ++i)
    {
        /* Chapter index gates the next mission and the end-of-city cutscene.
           All zeros makes every mission look like the finale. */
        city->highScoreIndices[i] = sequentialChapters ? (int8_t)i : 0;
        city->mapFlags[i] = 0;
        city->missionIds[i] = (i < count) ? ids[i] : 0;
    }
}

void Campaign_ApplyLondonMenu(void)
{
    /* gta_uk.exe SP table 004FB108: IDs 1..4 and chapter indices 0..3.
       1961 host table derives its single chapter from missuke.ini [1];
       MP derives its single entry from [1001], not a claimed EXE table match. */
    static const int16_t spIds[4] = { 1, 2, 3, 4 };
    /* Host MP adaptation; this table has not yet been verified against London. */
    static const int16_t mpIds[4] = { 1001, 1002, 1003, 1004 };
    int32_t i;

    Campaign_ApplyLondonCutsceneResources();
    Host_ApplyLondonPlayerNames();
    FillLondonCity(&g_SinglePlayerCityTable[0], spIds, Campaign_IsLondon61() ? 1 : 4, 1);
    g_SinglePlayerCityTable[1].missionCount = 0;
    g_SinglePlayerCityTable[2].missionCount = 0;
    for (i = 0; i < 3; ++i)
        FillLondonCity(&g_MultiplayerCityTable[i], mpIds, Campaign_IsLondon61() ? 1 : 4, 0);
}

/* Host bounds validation for the expanded profile, not a copied UK routine. */
void Campaign_ClampLondonProfile(void)
{
    int32_t i;

    for (i = 0; i < 8; ++i)
    {
        struct CharacterProfile* profile = &g_PlayerSettings.profile[i];

        profile->selectedCity[0] = 0;
        if (profile->selectedMap[0] > (Campaign_IsLondon61() ? 0u : 3u))
            profile->selectedMap[0] = 0;
        if (profile->selectedCity[1] > 2)
            profile->selectedCity[1] = 0;
        if (profile->selectedMap[1] > (Campaign_IsLondon61() ? 0u : 3u))
            profile->selectedMap[1] = 0;
    }
}

int32_t Campaign_BothInstalled(void)
{
    return (s_has_retail + s_has_london + s_has_london61) > 1;
}

const char* Campaign_Label(void)
{
    int32_t selected = s_restart ? s_req : s_london;
    return selected == 2 ? "London 1961" : selected ? "London 1969" : "Classic";
}

const char* Campaign_IniKey(void)
{
    /* Persist a recognised request (pending restart or a pack missing this
       run) instead of the fallback; otherwise the active pack. */
    int32_t selected = s_req != CAMPAIGN_REQ_UNSET ? s_req : s_london;
    return selected == 2 ? "london61" : selected ? "london" : "retail";
}

void Campaign_Toggle(void)
{
    int32_t next;
    if (!Campaign_BothInstalled())
        return;
    next = s_restart ? s_req : s_london;
    do { next = (next + 1) % 3; }
    while (!(next == 0 ? s_has_retail : next == 1 ? s_has_london : s_has_london61));
    /* Keep the active pack fixed until shutdown. Fonts, profiles and mission
       tables already belong to it; only the next process may use the new pack. */
    s_req = next;
    s_saw = 1;
    s_restart = 1;
    Settings_Save();
    printf("[campaign] restarting into %s\n", Campaign_Label());
}

int32_t Campaign_RestartRequested(void)
{
    return s_restart;
}

void Campaign_Relaunch(void)
{
#ifdef _WIN32
    char exe[MAX_PATH];
    char* cmd;
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    const char* line;
    size_t lineLen;

    if (!GetModuleFileNameA(NULL, exe, MAX_PATH))
    {
        fprintf(stderr, "[campaign] restart could not find this executable\n");
        return;
    }
    line = GetCommandLineA();
    if (!line)
        return;
    lineLen = strlen(line) + 1;
    cmd = (char*)malloc(lineLen);
    if (!cmd)
        return;
    memcpy(cmd, line, lineLen);
    memset(&si, 0, sizeof(si));
    si.cb = sizeof(si);
    memset(&pi, 0, sizeof(pi));
    if (!CreateProcessA(exe, cmd, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi))
    {
        fprintf(stderr, "[campaign] restart failed (%lu)\n", GetLastError());
        free(cmd);
        return;
    }
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    free(cmd);
#else
    fprintf(stderr, "[campaign] restart is only implemented on Windows\n");
#endif
}
