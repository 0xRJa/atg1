#include <stdint.h>
#include <stdarg.h>
#include <stdio.h>
#include <SDL3/SDL.h>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

#include "ail_internal.h"
#include "redbook_bridge.h"
#include "pcm_stream.h"
#ifdef ATG_ENHANCEMENTS
#include "campaign.h"
#endif

#define REDBOOK_ERROR    0
#define REDBOOK_PLAYING  1
#define REDBOOK_PAUSED   2
#define REDBOOK_STOPPED  3

#define REDBOOK_HANDLE           ((void*)(intptr_t)1)
#define REDBOOK_CD_TRACKS        11 /* retail mixed-mode disc, track 1 is data */
#define REDBOOK_CD_TRACKS_MAX    16 /* London audio is CD tracks 2..16 */
#define REDBOOK_WAV_COUNT        10
#define REDBOOK_PATH_MAX         512

typedef struct RedbookTocTrack {
    uint32_t start_ms;
    uint32_t end_ms;
    char     path[REDBOOK_PATH_MAX];
    bool     has_file;
} RedbookTocTrack;

typedef struct RedbookState {
    bool         opened;
    int32_t      status;
    int32_t      track_count; /* 1-based last TOC entry, including the data track */
    int32_t      volume;
    uint32_t     play_end_ms;
    uint32_t     last_pos_ms;
    int32_t      loaded_cd_track; /* 2..11, or 0 if none */
    void*        stream;
    RedbookTocTrack tracks[REDBOOK_CD_TRACKS_MAX + 1]; /* 1-based */
} RedbookState;

static RedbookState g_redbook;

/* One line to SDL's log (debugger / stderr) and the same line to the
   stdout console trace. */
static void RedbookLog(SDL_PRINTF_FORMAT_STRING const char* fmt, ...) SDL_PRINTF_VARARG_FUNC(1);
static void RedbookLog(SDL_PRINTF_FORMAT_STRING const char* fmt, ...)
{
    char line[1024];
    va_list ap;

    va_start(ap, fmt);
    SDL_vsnprintf(line, sizeof(line), fmt, ap);
    va_end(ap);
    SDL_Log("%s", line);
    printf("%s\n", line);
    fflush(stdout);
}

static bool RedbookHandleOk(void* cd)
{
    return g_redbook.opened && cd != NULL;
}

/* Parses the file with the playback reader, so TOC lengths use the same
   clamped data size and byte rate as stream positions. */
static bool RedbookProbeDurationMs(const char* path, uint32_t* out_ms)
{
    PcmReader* reader;

    if (!path || !out_ms)
        return false;
    reader = PcmReader_Open(path);
    if (!reader)
        return false;
    *out_ms = PcmReader_DurationMs(reader);
    PcmReader_Close(reader);
    return *out_ms > 0;
}

/*
 * Official Classics PCM dumps keep unique sizes even when filenames move
 * (Track8/9/10 rotation, GTAFixer Track1<->Track10). Duration is a worse key:
 * CD 4/5 are only a few seconds apart. KiB values are Explorer bytes/1024.
 */
static const uint32_t kRedbookCdTrackSizeKiB[REDBOOK_CD_TRACKS + 1] = {
    0,
    0,     /* CD 1: data, no WAV */
    11801, /* CD 2: title / pause */
    38330, /* CD 3 */
    50044, /* CD 4 */
    49699, /* CD 5 */
    38846, /* CD 6 */
    56762, /* CD 7 */
    16452, /* CD 8: Fergus */
    45220, /* CD 9: Brooklyn Underground */
    5255,  /* CD 10: cop radio */
    6202   /* CD 11: city bed / on-foot */
};

#define REDBOOK_SIZE_MATCH_KIB 64u /* min gap between known sizes is ~345 KiB */

static uint32_t RedbookWavSizeKiB(const char* path)
{
    SDL_IOStream* io;
    int64_t size;

    if (!path)
        return 0;

    io = SDL_IOFromFile(path, "rb");
    if (!io)
        return 0;

    size = SDL_GetIOSize(io);
    SDL_CloseIO(io);
    if (size < 1024)
        return 0;
    return (uint32_t)(size / 1024);
}

static bool RedbookMapWavToCdTrack(const char* music_dir, int32_t wav_for_cd[REDBOOK_CD_TRACKS + 1])
{
    uint32_t kib[REDBOOK_WAV_COUNT + 1];
    bool used[REDBOOK_WAV_COUNT + 1];
    int32_t wav;
    int32_t cd_track;

    SDL_memset(wav_for_cd, 0, sizeof(wav_for_cd[0]) * (REDBOOK_CD_TRACKS + 1));
    SDL_memset(kib, 0, sizeof(kib));
    SDL_memset(used, 0, sizeof(used));

    for (wav = 1; wav <= REDBOOK_WAV_COUNT; ++wav)
    {
        char path[REDBOOK_PATH_MAX];
        SDL_snprintf(path, sizeof(path), "%s\\Track%d.wav", music_dir, wav);
        kib[wav] = RedbookWavSizeKiB(path);
        if (kib[wav] < 1)
            return false;
    }

    for (cd_track = 2; cd_track <= REDBOOK_CD_TRACKS; ++cd_track)
    {
        uint32_t expected = kRedbookCdTrackSizeKiB[cd_track];
        int32_t best = 0;
        uint32_t best_dist = 0xffffffffu;

        for (wav = 1; wav <= REDBOOK_WAV_COUNT; ++wav)
        {
            uint32_t dist;

            if (used[wav])
                continue;
            dist = (kib[wav] > expected) ? (kib[wav] - expected) : (expected - kib[wav]);
            if (dist < best_dist)
            {
                best_dist = dist;
                best = wav;
            }
        }

        if (best < 1 || best_dist > REDBOOK_SIZE_MATCH_KIB)
            return false;

        wav_for_cd[cd_track] = best;
        used[best] = true;
    }

    RedbookLog("AIL_redbook_open: size map CD2-11 <- Track%d,%d,%d,%d,%d,%d,%d,%d,%d,%d.wav",
        wav_for_cd[2], wav_for_cd[3], wav_for_cd[4], wav_for_cd[5], wav_for_cd[6],
        wav_for_cd[7], wav_for_cd[8], wav_for_cd[9], wav_for_cd[10], wav_for_cd[11]);
    return true;
}

static bool RedbookDirHasTrack1(const char* dir)
{
    char path[REDBOOK_PATH_MAX];
    SDL_IOStream* io;

    if (!dir || !dir[0])
        return false;

    SDL_snprintf(path, sizeof(path), "%s\\Track1.wav", dir);
    io = SDL_IOFromFile(path, "rb");
    if (!io)
        return false;
    SDL_CloseIO(io);
    return true;
}

static bool RedbookFindMusicDir(char* out, size_t outlen)
{
    const char* base;
    char candidate[REDBOOK_PATH_MAX];
    static const char* kRel[] = {
        "..\\Music",
        "Music",
    };
    int32_t i;

    if (!out || outlen < 2)
        return false;

    for (i = 0; i < (int32_t)(sizeof(kRel) / sizeof(kRel[0])); ++i)
    {
        if (RedbookDirHasTrack1(kRel[i]))
        {
            SDL_strlcpy(out, kRel[i], outlen);
            return true;
        }
    }

    base = SDL_GetBasePath();
    if (base && base[0])
    {
        SDL_snprintf(candidate, sizeof(candidate), "%sMusic", base);
        if (RedbookDirHasTrack1(candidate))
        {
            SDL_strlcpy(out, candidate, outlen);
            return true;
        }
        SDL_snprintf(candidate, sizeof(candidate), "%s..\\Music", base);
        if (RedbookDirHasTrack1(candidate))
        {
            SDL_strlcpy(out, candidate, outlen);
            return true;
        }
    }

    return false;
}

static void RedbookClearToc(void)
{
    SDL_zero(g_redbook.tracks);
    g_redbook.track_count = 0;
}

static int32_t RedbookTrackCount(void)
{
    if (g_redbook.track_count >= 2 && g_redbook.track_count <= REDBOOK_CD_TRACKS_MAX)
        return g_redbook.track_count;
    return REDBOOK_CD_TRACKS;
}

/* Host filename policy, not an executable patch. Match whole digit runs,
   preferring Track02, then a leading02, then an unambiguous number anywhere. */
static int32_t RedbookNameTrack(const char* filename, int32_t* priority)
{
    const char* p;
    int32_t chosen = 0;
    int32_t best = 0;
    bool ambiguous = false;
    if (!filename)
        return 0;
    for (p = filename; *p; )
    {
        const char* digits;
        const char* prefix;
        int32_t number = 0;
        int32_t rank = 1;
        if (*p < '0' || *p > '9')
        {
            ++p;
            continue;
        }
        digits = p;
        while (*p >= '0' && *p <= '9')
        {
            if (number <= REDBOOK_CD_TRACKS_MAX)
                number = number * 10 + (*p - '0');
            ++p;
        }
        if (number < 2 || number > REDBOOK_CD_TRACKS_MAX)
            continue;
        prefix = digits;
        while (prefix > filename && (prefix[-1] == ' ' || prefix[-1] == '_' || prefix[-1] == '-'))
            --prefix;
        if (prefix - filename >= 5 && SDL_strncasecmp(prefix - 5, "track", 5) == 0)
            rank = 3;
        else if (digits == filename)
            rank = 2;
        if (rank > best)
        {
            best = rank;
            chosen = number;
            ambiguous = false;
        }
        else if (rank == best && number != chosen)
            ambiguous = true;
    }
    if (ambiguous)
        return 0;
    if (priority)
        *priority = best;
    return chosen;
}

#ifdef _WIN32
static int32_t RedbookScanNumberedWavs(const char* dir, char found[][REDBOOK_PATH_MAX])
{
    char spec[REDBOOK_PATH_MAX];
    WIN32_FIND_DATAA fd;
    HANDLE handle;
    int32_t count = 0;
    int32_t priorities[REDBOOK_CD_TRACKS_MAX + 1] = { 0 };
    char choices[REDBOOK_CD_TRACKS_MAX + 1][REDBOOK_PATH_MAX] = { { 0 } };

    /* The header decides whether it is playable PCM WAVE, not the extension. */
    SDL_snprintf(spec, sizeof(spec), "%s\\*", dir);
    handle = FindFirstFileA(spec, &fd);
    if (handle == INVALID_HANDLE_VALUE)
        return 0;
    do
    {
        int32_t track;
        int32_t priority;
        uint32_t duration;
        char path[REDBOOK_PATH_MAX];
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
            continue;
        track = RedbookNameTrack(fd.cFileName, &priority);
        if (!track || found[track][0])
            continue;
        if (choices[track][0] && (priority < priorities[track]
            || (priority == priorities[track] && SDL_strcasecmp(fd.cFileName, choices[track]) >= 0)))
            continue;
        SDL_snprintf(path, sizeof(path), "%s\\%s", dir, fd.cFileName);
        if (!RedbookProbeDurationMs(path, &duration))
            continue;
        SDL_strlcpy(choices[track], fd.cFileName, sizeof(choices[track]));
        priorities[track] = priority;
    } while (FindNextFileA(handle, &fd));
    FindClose(handle);
    {
        int32_t track;
        for (track = 2; track <= REDBOOK_CD_TRACKS_MAX; ++track)
            if (choices[track][0])
            {
                SDL_snprintf(found[track], REDBOOK_PATH_MAX, "%s\\%s", dir, choices[track]);
                ++count;
            }
    }
    return count;
}

static int32_t RedbookBuildLondonToc(const char files[][REDBOOK_PATH_MAX],
                                  const char* retail_dir, const int32_t* wav_for_cd)
{
    int32_t track;
    int32_t available = 0;
    uint32_t cursor_ms = 0;
    RedbookClearToc();
    for (track = 2; track <= REDBOOK_CD_TRACKS_MAX; ++track)
    {
        RedbookTocTrack* tr = &g_redbook.tracks[track];
        uint32_t duration_ms = 0;
        SDL_strlcpy(tr->path, files[track], sizeof(tr->path));
        if (!tr->path[0] && retail_dir && wav_for_cd)
        {
            /* GTA1 has no CD12..16. Use its on-foot/background track11. */
            int32_t fallback = track <= REDBOOK_CD_TRACKS ? track : REDBOOK_CD_TRACKS;
            SDL_snprintf(tr->path, sizeof(tr->path), "%s\\Track%d.wav",
                         retail_dir, wav_for_cd[fallback]);
        }
        tr->has_file = tr->path[0] && RedbookProbeDurationMs(tr->path, &duration_ms);
        if (tr->has_file)
            ++available;
        else
        {
            tr->path[0] = 0;
            duration_ms = 1; /* Keep sparse track numbers distinct in the virtual TOC. */
        }
        tr->start_ms = cursor_ms;
        tr->end_ms = cursor_ms + duration_ms;
        cursor_ms = tr->end_ms;
    }
    if (!available)
    {
        RedbookClearToc();
        return 0;
    }
    g_redbook.track_count = REDBOOK_CD_TRACKS_MAX;
    return 1;
}

static int32_t RedbookLoadLondonToc(void)
{
    static const char* const roots[] = { "..\\Music\\UK", "Music\\UK", "..\\GTADATA\\UK", "GTADATA\\UK" };
    char files[REDBOOK_CD_TRACKS_MAX + 1][REDBOOK_PATH_MAX] = { { 0 } };
    char retail_dir[REDBOOK_PATH_MAX];
    int32_t wav_for_cd[REDBOOK_CD_TRACKS + 1];
    int32_t root;
    bool retail;
    const char* base = SDL_GetBasePath();
    for (root = 0; root < (int32_t)(sizeof(roots) / sizeof(roots[0])); ++root)
        RedbookScanNumberedWavs(roots[root], files);
    if (base)
    {
        char path[REDBOOK_PATH_MAX];
        SDL_snprintf(path, sizeof(path), "%s..\\Music\\UK", base);
        RedbookScanNumberedWavs(path, files);
        SDL_snprintf(path, sizeof(path), "%sMusic\\UK", base);
        RedbookScanNumberedWavs(path, files);
        SDL_snprintf(path, sizeof(path), "%s..\\GTADATA\\UK", base);
        RedbookScanNumberedWavs(path, files);
    }
    retail = RedbookFindMusicDir(retail_dir, sizeof(retail_dir))
        && RedbookMapWavToCdTrack(retail_dir, wav_for_cd);
    if (!RedbookBuildLondonToc(files, retail ? retail_dir : NULL, retail ? wav_for_cd : NULL))
        return 0;
    for (root = 2; root <= REDBOOK_CD_TRACKS_MAX; ++root)
        if (g_redbook.tracks[root].has_file)
            printf("AIL_redbook_open: London CD%d -> %s%s\n", root, g_redbook.tracks[root].path,
                   files[root][0] ? "" : " (GTA1 fallback)");
    return 1;
}
#endif

/* Retail Track1-10.wav, matched to CD tracks 2-11 by file size. */
static bool RedbookLoadRetailToc(const char* music_dir)
{
    int32_t wav_for_cd[REDBOOK_CD_TRACKS + 1];
    uint32_t cursor_ms = 0;
    int32_t cd_track;

    if (!RedbookMapWavToCdTrack(music_dir, wav_for_cd))
    {
        RedbookLog("AIL_redbook_open: could not map Track1-10.wav by unique file size");
        return false;
    }

    /* CD track 1 is the mixed-mode data track (zero length, no file);
       freeware WAVs start at CD track 2. */
    RedbookClearToc();

    for (cd_track = 2; cd_track <= REDBOOK_CD_TRACKS; ++cd_track)
    {
        uint32_t duration_ms = 0;
        RedbookTocTrack* tr = &g_redbook.tracks[cd_track];
        int32_t wav = wav_for_cd[cd_track];

        if (wav < 1 || wav > REDBOOK_WAV_COUNT)
        {
            SDL_Log("AIL_redbook_open: no WAV mapping for CD track %d", cd_track);
            return false;
        }

        SDL_snprintf(tr->path, sizeof(tr->path), "%s\\Track%d.wav", music_dir, wav);
        if (!RedbookProbeDurationMs(tr->path, &duration_ms))
        {
            RedbookLog("AIL_redbook_open: missing or invalid '%s'", tr->path);
            return false;
        }

        tr->start_ms = cursor_ms;
        tr->end_ms = cursor_ms + duration_ms;
        tr->has_file = true;
        cursor_ms = tr->end_ms;
    }

    g_redbook.track_count = REDBOOK_CD_TRACKS;
    return true;
}

static void RedbookStopPlayback(void)
{
    if (g_redbook.stream)
        AIL_end_stream(g_redbook.stream);
    g_redbook.status = REDBOOK_STOPPED;
}

void RedbookReleasePlayback(void)
{
    if (g_redbook.stream)
    {
        AIL_close_stream(g_redbook.stream);
        g_redbook.stream = NULL;
    }
    g_redbook.loaded_cd_track = 0;
    g_redbook.status = g_redbook.opened ? REDBOOK_STOPPED : REDBOOK_ERROR;
}

static int32_t RedbookFindTrackForMs(uint32_t msec)
{
    int32_t t;
    for (t = 2; t <= RedbookTrackCount(); ++t)
    {
        if (g_redbook.tracks[t].has_file
            && msec >= g_redbook.tracks[t].start_ms
            && msec < g_redbook.tracks[t].end_ms)
        {
            return t;
        }
    }

    {
        RedbookTocTrack* last = &g_redbook.tracks[RedbookTrackCount()];
        if (last->has_file && msec == last->end_ms && last->end_ms > last->start_ms)
            return RedbookTrackCount();
    }
    return 0;
}

static uint32_t RedbookPositionFromStream(void)
{
    void* stream = g_redbook.stream;
    int32_t track = g_redbook.loaded_cd_track;
    uint32_t cursor;
    uint32_t offset_ms;
    int32_t datarate = 0;

    if (!AIL_stream_ok(stream) || track < 2 || track > RedbookTrackCount())
        return g_redbook.last_pos_ms;

    AIL_stream_info(stream, &datarate, NULL, NULL, NULL);
    if (datarate < 1)
        datarate = 1;

    cursor = (uint32_t)AIL_stream_position(stream);
    offset_ms = (uint32_t)(((uint64_t)cursor * 1000u) / (uint64_t)datarate);
    g_redbook.last_pos_ms = g_redbook.tracks[track].start_ms + offset_ms;
    if (g_redbook.last_pos_ms > g_redbook.tracks[track].end_ms)
        g_redbook.last_pos_ms = g_redbook.tracks[track].end_ms;
    return g_redbook.last_pos_ms;
}

static bool RedbookEnsureTrackLoaded(int32_t cd_track)
{
    void* stream;

    if (cd_track < 2 || cd_track > RedbookTrackCount() || !g_redbook.tracks[cd_track].has_file)
        return false;

    if (g_redbook.stream && g_redbook.loaded_cd_track == cd_track)
        return true;

    RedbookReleasePlayback();

    stream = AIL_open_redbook_stream(g_redbook.tracks[cd_track].path);
    if (!AIL_stream_ok(stream))
    {
        if (stream)
            AIL_close_stream(stream);
        SDL_Log("AIL_redbook: failed to load '%s'", g_redbook.tracks[cd_track].path);
        return false;
    }

    g_redbook.stream = stream;
    g_redbook.loaded_cd_track = cd_track;
    AIL_set_stream_volume(stream, g_redbook.volume);
    return true;
}

static void RedbookSyncStatus(void)
{
    uint32_t pos;

    if (!g_redbook.opened)
        return;
    if (g_redbook.status != REDBOOK_PLAYING || !AIL_stream_ok(g_redbook.stream))
        return;

    pos = RedbookPositionFromStream();
    if (AIL_stream_is_playing(g_redbook.stream) && pos < g_redbook.play_end_ms)
        return;

    /* The range is fully rendered. The cursor runs ahead of the speaker by
       whatever the device still has queued, so stay PLAYING until that tail
       has been heard instead of clearing it. */
    if (AIL_stream_drain(g_redbook.stream))
        return;

    RedbookStopPlayback();
    g_redbook.last_pos_ms = (pos > g_redbook.play_end_ms) ? g_redbook.play_end_ms : pos;
    g_redbook.status = REDBOOK_STOPPED;
}

/* Common tail of a successful open: TOC built, nothing loaded yet. */
static void* RedbookFinishOpen(const char* source)
{
    uint32_t total_ms = g_redbook.tracks[g_redbook.track_count].end_ms;

    g_redbook.opened = true;
    g_redbook.status = REDBOOK_STOPPED;
    g_redbook.volume = AIL_VOL_MAX;
    g_redbook.play_end_ms = 0;
    g_redbook.last_pos_ms = 0;
    g_redbook.loaded_cd_track = 0;
    g_redbook.stream = NULL;

    RedbookLog("AIL_redbook_open: virtual CD, %d tracks, audio from '%s' (%u ms)",
        g_redbook.track_count, source, total_ms);
    return REDBOOK_HANDLE;
}

void* AIL_CALL AIL_redbook_open(uint32_t drive)
{
    char music_dir[REDBOOK_PATH_MAX];

    (void)drive;

    RedbookReleasePlayback();
    g_redbook.opened = false;
    g_redbook.status = REDBOOK_ERROR;
    g_redbook.last_pos_ms = 0;
    RedbookClearToc();

#if defined(_WIN32) && defined(ATG_ENHANCEMENTS)
    if (Campaign_IsLondon() && RedbookLoadLondonToc())
        return RedbookFinishOpen("London files with per-track GTA1 fallback");
#endif

    if (!RedbookFindMusicDir(music_dir, sizeof(music_dir)))
    {
        RedbookLog("AIL_redbook_open: no Music\\Track1.wav (tried ..\\Music, Music, exe dir)");
        return NULL;
    }

    if (!RedbookLoadRetailToc(music_dir))
    {
        RedbookClearToc();
        return NULL;
    }

    return RedbookFinishOpen(music_dir);
}

void AIL_CALL AIL_redbook_close(void* cd)
{
    (void)cd;
    if (g_redbook.opened)
    {
        printf("AIL_redbook_close\n");
        fflush(stdout);
    }
    RedbookReleasePlayback();
    g_redbook.opened = false;
    g_redbook.status = REDBOOK_ERROR;
    g_redbook.last_pos_ms = 0;
    RedbookClearToc();
}

uint32_t AIL_CALL AIL_redbook_status(void* cd)
{
    if (!RedbookHandleOk(cd))
        return REDBOOK_ERROR;
    RedbookSyncStatus();
    return (uint32_t)g_redbook.status;
}

uint32_t AIL_CALL AIL_redbook_tracks(void* cd)
{
    if (!RedbookHandleOk(cd))
        return 0;
    return (uint32_t)g_redbook.track_count;
}

void AIL_CALL AIL_redbook_track_info(void* cd, uint32_t track, uint32_t* start_msec, uint32_t* end_msec)
{
    uint32_t start = 0;
    uint32_t end = 0;

    if (RedbookHandleOk(cd) && track >= 1 && track <= (uint32_t)RedbookTrackCount())
    {
        start = g_redbook.tracks[track].start_ms;
        end = g_redbook.tracks[track].end_ms;
    }

    if (start_msec)
        *start_msec = start;
    if (end_msec)
        *end_msec = end;
}

uint32_t AIL_CALL AIL_redbook_position(void* cd)
{
    if (!RedbookHandleOk(cd))
        return 0;
    if (g_redbook.status == REDBOOK_PLAYING)
        return RedbookPositionFromStream();
    return g_redbook.last_pos_ms;
}

uint32_t AIL_CALL AIL_redbook_play(void* cd, uint32_t start_msec, uint32_t end_msec)
{
    int32_t cd_track;
    uint32_t track_start;
    uint32_t offset_ms;
    uint32_t start_byte;
    uint32_t end_byte;
    uint32_t clamp_end;
    int32_t datarate = 0;

    if (!RedbookHandleOk(cd))
        return REDBOOK_ERROR;
    if (end_msec <= start_msec)
        return REDBOOK_ERROR;

    cd_track = RedbookFindTrackForMs(start_msec);
    if (cd_track < 2)
        return REDBOOK_ERROR;

    if (!RedbookEnsureTrackLoaded(cd_track) || !AIL_stream_ok(g_redbook.stream))
        return REDBOOK_ERROR;

    track_start = g_redbook.tracks[cd_track].start_ms;
    clamp_end = end_msec;
    if (clamp_end > g_redbook.tracks[cd_track].end_ms)
        clamp_end = g_redbook.tracks[cd_track].end_ms;
    if (clamp_end <= start_msec)
        return REDBOOK_ERROR;

    AIL_stream_info(g_redbook.stream, &datarate, NULL, NULL, NULL);
    if (datarate < 1)
        datarate = 1;

    offset_ms = start_msec - track_start;
    start_byte = (uint32_t)(((uint64_t)offset_ms * (uint64_t)datarate) / 1000u);
    end_byte = (uint32_t)(((uint64_t)(clamp_end - track_start) * (uint64_t)datarate) / 1000u);

    AIL_start_stream_range(g_redbook.stream, start_byte, end_byte);
    AIL_set_stream_volume(g_redbook.stream, g_redbook.volume);

    g_redbook.play_end_ms = clamp_end;
    g_redbook.last_pos_ms = start_msec;
    g_redbook.status = REDBOOK_PLAYING;
    printf("AIL_redbook_play: %u-%u ms (CD track %d %s)\n",
        start_msec, clamp_end, cd_track, g_redbook.tracks[cd_track].path);
    fflush(stdout);
    return REDBOOK_PLAYING;
}

uint32_t AIL_CALL AIL_redbook_stop(void* cd)
{
    if (!RedbookHandleOk(cd))
        return REDBOOK_ERROR;
    if (g_redbook.status == REDBOOK_PLAYING)
        g_redbook.last_pos_ms = RedbookPositionFromStream();
    RedbookStopPlayback();
    g_redbook.status = REDBOOK_STOPPED;
    return REDBOOK_STOPPED;
}

int32_t AIL_CALL AIL_redbook_volume(void* cd)
{
    if (!RedbookHandleOk(cd))
        return 0;
    return g_redbook.volume;
}

int32_t AIL_CALL AIL_redbook_set_volume(void* cd, int32_t volume)
{
    if (!RedbookHandleOk(cd))
        return 0;
    if (volume < 0)
        volume = 0;
    if (volume > AIL_VOL_MAX)
        volume = AIL_VOL_MAX;
    g_redbook.volume = volume;
    if (g_redbook.stream)
        AIL_set_stream_volume(g_redbook.stream, volume);
    return g_redbook.volume;
}
