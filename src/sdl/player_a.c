/* windows.h first: compat_stdint.h only defines LOBYTE/LOWORD when absent. */
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

#include "player_a.h"

#include "campaign.h"
#include "menu.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

/* Same path as s_PlayerDatFilePath in menu.c. */
static const char kPlayerADatPath[] = "..\\gtadata\\player_a.dat";
/* Host-only: a save the host cannot use is moved aside here, never deleted. */
static const char kPlayerADatBackupPath[] = "..\\gtadata\\player_a.dat.bak";
/* Host-only: the original Classics file, kept before in-place conversion. */
static const char kPlayerADatClassicsBackupPath[] = "..\\gtadata\\player_a.classics.bak";
static const char kPlayerADatTempPath[] = "..\\gtadata\\player_a.dat.tmp";

#define PLAYER_A_RETAIL_SIZE   0x3F1
#define PLAYER_A_CLASSICS_SIZE 0x414

#pragma pack(push, 1)
typedef struct PlayerAClassicsHighScore
{
    int32_t score;
    char name[16];
} PlayerAClassicsHighScore;

typedef struct PlayerAClassicsPlayer
{
    char characterName[16];
    uint32_t chapterUnlocked[6];
    uint32_t selectedCity[2];
    uint32_t selectedMap[2];
    uint32_t cutsceneUnlocks[6];
} PlayerAClassicsPlayer;

typedef struct PlayerAClassicsFile
{
    int8_t SFXVolume;
    int8_t MusicVolume;
    int8_t frameSkipMode;
    uint8_t useCdAudio;
    uint8_t displayModeId;
    uint8_t field5_0x5;
    uint8_t field6_0x6;
    uint8_t renderOverlayToggle;
    uint32_t game_mode;
    int32_t default_frag_limit;
    int32_t default_time_limit;
    uint32_t selectedLanguage;
    PlayerAClassicsHighScore scores[18];
    PlayerAClassicsPlayer profile[8];
    int8_t SelectedCharacterIndex;
    char joinIpAddress[19];
} PlayerAClassicsFile;
#pragma pack(pop)

/* Compile-time layout checks (the file formats are fixed byte layouts). */
#define PLAYER_A_STATIC_ASSERT(name, cond) typedef char name[(cond) ? 1 : -1]
PLAYER_A_STATIC_ASSERT(PlayerARetailSizeCheck, sizeof(PlayerProfile) == PLAYER_A_RETAIL_SIZE);
PLAYER_A_STATIC_ASSERT(PlayerAClassicsSizeCheck, sizeof(PlayerAClassicsFile) == PLAYER_A_CLASSICS_SIZE);

static void CopyName15(char dst[15], const char* src)
{
    memset(dst, 0, 15);
    strncpy(dst, src, 14);
}

static void ImportClassics(PlayerProfile* dst, const PlayerAClassicsFile* src)
{
    int32_t i;
    int32_t j;
    int32_t n;

    memset(dst, 0, sizeof(*dst));
    dst->SFXVolume = src->SFXVolume;
    dst->MusicVolume = src->MusicVolume;
    dst->frameSkipMode = src->frameSkipMode;
    dst->useCdAudio = src->useCdAudio;
    dst->displayModeId = src->displayModeId;
    dst->field5_0x5 = src->field5_0x5;
    dst->field6_0x6 = src->field6_0x6;
    dst->renderOverlayToggle = src->renderOverlayToggle;
    dst->game_mode = (uint8_t)src->game_mode;
    dst->default_frag_limit = src->default_frag_limit;
    dst->default_time_limit = src->default_time_limit;
    dst->selectedLanguage = (int8_t)src->selectedLanguage;

    n = 0;
    for (i = 0; i < 6; ++i)
    {
        for (j = 0; j < 3; ++j, ++n)
        {
            dst->highScores[i].top3[j].score = src->scores[n].score;
            CopyName15(dst->highScores[i].top3[j].name, src->scores[n].name);
        }
    }

    for (i = 0; i < 8; ++i)
    {
        CopyName15(dst->profile[i].characterName, src->profile[i].characterName);
        memcpy(dst->profile[i].chapterUnlocked, src->profile[i].chapterUnlocked, sizeof(dst->profile[i].chapterUnlocked));
        memcpy(dst->profile[i].selectedCity, src->profile[i].selectedCity, sizeof(dst->profile[i].selectedCity));
        memcpy(dst->profile[i].selectedMap, src->profile[i].selectedMap, sizeof(dst->profile[i].selectedMap));
        memcpy(dst->profile[i].cutsceneUnlocks, src->profile[i].cutsceneUnlocks, sizeof(dst->profile[i].cutsceneUnlocks));
    }

    dst->SelectedCharacterIndex = src->SelectedCharacterIndex;
    memset(dst->joinIpAddress, 0, sizeof(dst->joinIpAddress));
    memcpy(dst->joinIpAddress, src->joinIpAddress, sizeof(dst->joinIpAddress) - 1);
}


/* gta_uk.exe: names 004F3170/004FB078; reader 004397D0 reads 0x2FF.
   Four score chapters and four unlock slots replace GTA1's six. */
static const char* const kLondonNames[8] = {
    "Mick Casey", "Sid Vacant", "Winston Henry", "Wolfie Vilans",
    "Johnny Hawthorn", "Maurice Caine", "Rodney Morash", "Charles Jones"
};
static const char* const kRetailNames[8] = {
    "Ulrika", "Travis", "Katie", "Mikki", "Divine", "Bubba", "Troy", "Kivlov"
};
static char* kLondonScoreNames[3] = { "RONNIE", "REGIE", "FRANKIE" };
static const char* const kRetailScoreNames[3] = { "BILLY", "PAUL", "STEVE" };

#pragma pack(push, 1)
typedef struct PlayerALondonCharacter {
    char characterName[15];
    uint32_t chapterUnlocked[4];
    uint32_t selectedCity[2];
    uint32_t selectedMap[2];
    uint32_t cutsceneUnlocks[4];
} PlayerALondonCharacter;

typedef struct PlayerALondonFile {
    uint8_t settings[18];
    HighScoreChapterList highScores[4];
    PlayerALondonCharacter profile[8];
    int8_t SelectedCharacterIndex;
    char joinIpAddress[16];
} PlayerALondonFile;
typedef struct PlayerA1961Character {
    char characterName[15];
    uint32_t chapterUnlocked;
    uint32_t selectedCity[2];
    uint32_t selectedMap[2];
    uint32_t cutsceneUnlocked;
} PlayerA1961Character;
typedef struct PlayerA1961File {
    uint8_t settings[18];
    HighScoreChapterList highScores;
    PlayerA1961Character profile[8];
    int8_t selectedCharacter;
    char joinIpAddress[16];
} PlayerA1961File;
#pragma pack(pop)

/* gta_uk.exe reader 004397D0 reads 767 bytes; Gta_61.exe reader 00439AA0 reads 404. */
PLAYER_A_STATIC_ASSERT(PlayerALondonSizeCheck, sizeof(PlayerALondonFile) == 767);
PLAYER_A_STATIC_ASSERT(PlayerA1961SizeCheck, sizeof(PlayerA1961File) == 404);

/* gta_uk.exe character table 004F3170; score defaults 004FB078. */
void Host_ApplyLondonPlayerNames(void)
{
    int32_t i;
    for (i = 0; i < 8; ++i)
        g_CharacterPortraits[i].characterName = kLondonNames[i];
    for (i = 0; i < 3; ++i)
        g_PlayerDefaultNames[i] = kLondonScoreNames[i];
}

/* Host layout conversion: UK reader 004397D0/writer 004370F0 use 767 bytes.
   The expanded 1009-byte port format is not a London executable structure. */
static void ImportLondon(PlayerProfile* dst, const PlayerALondonFile* src)
{
    int32_t i;
    memset(dst, 0, sizeof(*dst));
    memcpy(dst, src->settings, sizeof(src->settings));
    memcpy(dst->highScores, src->highScores, sizeof(src->highScores));
    for (i = 0; i < 8; ++i)
    {
        const PlayerALondonCharacter* from = &src->profile[i];
        CharacterProfile* to = &dst->profile[i];
        memcpy(to->characterName, from->characterName, sizeof(to->characterName));
        memcpy(to->chapterUnlocked, from->chapterUnlocked, sizeof(from->chapterUnlocked));
        to->chapterUnlocked[4] = to->chapterUnlocked[5] = (uint32_t)-1;
        memcpy(to->selectedCity, from->selectedCity, sizeof(to->selectedCity));
        memcpy(to->selectedMap, from->selectedMap, sizeof(to->selectedMap));
        memcpy(to->cutsceneUnlocks, from->cutsceneUnlocks, sizeof(from->cutsceneUnlocks));
    }
    dst->SelectedCharacterIndex = src->SelectedCharacterIndex;
    memcpy(dst->joinIpAddress, src->joinIpAddress, sizeof(dst->joinIpAddress));
}

/* Host migration only: preserve existing port progress; no UK routine equivalent. */
static bool MigrateLondonNames(PlayerProfile* data)
{
    int32_t i;
    int32_t j;
    int32_t n;
    bool changed = false;
    for (i = 0; i < 8; ++i)
    {
        if (strncmp(data->profile[i].characterName, kRetailNames[i], 15) == 0)
        {
            /* London fills all 15 bytes for Johnny Hawthorn. */
            strncpy(data->profile[i].characterName, kLondonNames[i], 15);
            changed = true;
        }
    }
    for (i = 0; i < 6; ++i)
        for (j = 0; j < 3; ++j)
            for (n = 0; n < 11; ++n)
            {
                const char* oldName = n < 8 ? kRetailNames[n] : kRetailScoreNames[n - 8];
                const char* newName = n < 8 ? kLondonNames[n] : kLondonScoreNames[n - 8];
                if (strncmp(data->highScores[i].top3[j].name, oldName, 15) == 0)
                {
                    strncpy(data->highScores[i].top3[j].name, newName, 15);
                    changed = true;
                    break;
                }
            }
    return changed;
}

static bool ReadPlayerFile(const char* path, void* data, uint32_t bytes)
{
    FILE* file = fopen(path, "rb");
    bool ok;
    if (!file)
        return false;
    ok = fread(data, 1, bytes, file) == bytes && fgetc(file) == EOF;
    fclose(file);
    return ok;
}

/* Write the whole buffer; a short write or failed close is a failure. */
static bool WritePlayerFile(const char* path, const void* data, uint32_t bytes)
{
    FILE* file = fopen(path, "wb");
    bool ok;
    if (!file)
        return false;
    ok = fwrite(data, 1, bytes, file) == bytes;
    if (fclose(file) != 0)
        ok = false;
    return ok;
}

/* Move src over dst, replacing dst. Windows rename() fails if dst exists. */
static bool ReplacePlayerFile(const char* src, const char* dst)
{
#ifdef _WIN32
    return MoveFileExA(src, dst, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
    return rename(src, dst) == 0;
#endif
}

static void Import1961(PlayerProfile* dst, const PlayerA1961File* source)
{
    int32_t i;
    memset(dst, 0, sizeof(*dst));
    memcpy(dst, source->settings, sizeof(source->settings));
    dst->highScores[0] = source->highScores;
    for (i = 0; i < 8; ++i)
    {
        memcpy(dst->profile[i].characterName, source->profile[i].characterName, 15);
        memset(dst->profile[i].chapterUnlocked, 0xFF, sizeof(dst->profile[i].chapterUnlocked));
        dst->profile[i].chapterUnlocked[0] = source->profile[i].chapterUnlocked;
        memcpy(dst->profile[i].selectedCity, source->profile[i].selectedCity, sizeof(source->profile[i].selectedCity));
        memcpy(dst->profile[i].selectedMap, source->profile[i].selectedMap, sizeof(source->profile[i].selectedMap));
        dst->profile[i].cutsceneUnlocks[0] = source->profile[i].cutsceneUnlocked;
    }
    dst->SelectedCharacterIndex = source->selectedCharacter;
    memcpy(dst->joinIpAddress, source->joinIpAddress, sizeof(source->joinIpAddress));
}

/* Gta_61.exe reader 00439AA0 reads 404 bytes. Host expands to retail layout. */
static void Normalize1961(void)
{
    PlayerA1961File source;
    PlayerProfile data;
    FILE* file;
    const char* path = "..\\gtadata\\uk\\player_61_sdl.dat";
    file = fopen(path, "rb");
    if (file) { fclose(file); return; }
    if (!ReadPlayerFile("..\\gtadata\\uk\\player_e.dat", &source, sizeof(source)))
        return; /* The normal menu initializer creates a fresh profile. */
    Import1961(&data, &source);
    if (!WritePlayerFile(path, &data, sizeof(data)))
    {
        /* Drop only the partial file created above; the next launch retries. */
        remove(path);
        printf("[player_a.dat] failed to write 1961 port profile\n");
    }
}

static void NormalizeLondon(void)
{
    static const char portPath[] = "..\\gtadata\\uk\\player_sdl.dat";
    static const char sourcePath[] = "..\\gtadata\\uk\\player_a.dat";
    static const char backupPath[] = "..\\gtadata\\uk\\player_sdl.before-london.dat";
    PlayerProfile data;
    PlayerALondonFile london;
    FILE* file;
    bool existing;
    existing = ReadPlayerFile(portPath, &data, sizeof(data));
    if (existing)
    {
        PlayerProfile previous = data;
        if (!MigrateLondonNames(&data))
            return;
        /* Keep a one-time copy of the pre-migration port progress. */
        file = fopen(backupPath, "rb");
        if (file)
            fclose(file);
        else
        {
            file = fopen(backupPath, "wb");
            if (!file)
                return;
            if (fwrite(&previous, 1, sizeof(previous), file) != sizeof(previous))
            {
                fclose(file);
                return;
            }
            fclose(file);
        }
    }
    else
    {
        /* An unrecognized existing port file must not be overwritten here. */
        file = fopen(portPath, "rb");
        if (file)
        {
            fclose(file);
            return;
        }
        if (!ReadPlayerFile(sourcePath, &london, sizeof(london)))
            return;
        ImportLondon(&data, &london);
    }
    file = fopen(portPath, "wb");
    if (!file)
        return;
    if (fwrite(&data, 1, sizeof(data), file) != sizeof(data))
        printf("[player_a.dat] failed to write London port profile\n");
    fclose(file);
}

/* Host-only: an unusable player_a.dat is renamed to player_a.dat.bak (replacing
   an older backup) so the menu initializer can create defaults. */
static void MoveAsideUnusable(void)
{
    if (ReplacePlayerFile(kPlayerADatPath, kPlayerADatBackupPath))
        printf("[player_a.dat] kept the old file as %s\n", kPlayerADatBackupPath);
    else
        printf("[player_a.dat] could not move the old file aside; leaving it in place\n");
}

/* Back up the Classics file, write the 1997 layout to a temporary file, then
   replace the original, so a failed write never loses both formats. */
static bool WriteConvertedRetail(const PlayerAClassicsFile* classics, const PlayerProfile* retail)
{
    if (!WritePlayerFile(kPlayerADatClassicsBackupPath, classics, sizeof(*classics)))
    {
        printf("[player_a.dat] failed to back up Classics file\n");
        return false;
    }
    if (!WritePlayerFile(kPlayerADatTempPath, retail, sizeof(*retail))
        || !ReplacePlayerFile(kPlayerADatTempPath, kPlayerADatPath))
    {
        remove(kPlayerADatTempPath);
        return false;
    }
    return true;
}

void Host_NormalizePlayerADat(void)
{
    FILE* file;
    int64_t size;
    PlayerAClassicsFile classics;
    PlayerProfile retail;

    if (Campaign_IsLondon61())
    {
        Normalize1961();
        return;
    }
    if (Campaign_IsLondon())
    {
        NormalizeLondon();
        return;
    }

    file = fopen(kPlayerADatPath, "rb");
    if (!file)
        return;

    if (fseek(file, 0, SEEK_END) != 0)
    {
        fclose(file);
        return;
    }
    size = (int64_t)ftell(file);
    rewind(file);

    if (size == PLAYER_A_RETAIL_SIZE)
    {
        fclose(file);
        return;
    }

    if (size == PLAYER_A_CLASSICS_SIZE)
    {
        bool ok = fread(&classics, 1, sizeof(classics), file) == sizeof(classics);
        fclose(file);
        if (!ok)
        {
            printf("[player_a.dat] Classics file unreadable\n");
            MoveAsideUnusable();
            return;
        }
        ImportClassics(&retail, &classics);
        if (!WriteConvertedRetail(&classics, &retail))
        {
            printf("[player_a.dat] failed to write 1997 file; Classics file left in place\n");
            return;
        }
        printf("[player_a.dat] converted Classics save (%" PRId64 " bytes) to 1997 format (%u bytes); original kept as %s\n",
            size, (uint32_t)PLAYER_A_RETAIL_SIZE, kPlayerADatClassicsBackupPath);
        return;
    }

    fclose(file);
    if (size < 0)
        return; /* ftell failed: leave the file alone. */
    printf("[player_a.dat] unrecognized size %" PRId64 " (want %u or %u); defaults will be created\n",
        size, (uint32_t)PLAYER_A_RETAIL_SIZE, (uint32_t)PLAYER_A_CLASSICS_SIZE);
    MoveAsideUnusable();
}
