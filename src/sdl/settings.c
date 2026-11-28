/* settings.c stays SDL-free so widescreen_settings_test can link it alone.
   windows.h first, so compat_stdint.h keeps the Win32 LOBYTE/HIWORD macros. */
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <strings.h>
#endif

#include "settings.h"
#include "campaign.h"
#include "gamepad.h"

#include "globals.h"
#include "menu.h"
#include "text.h"
#include "language.h"
#include "nav.h"
#include "registry.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SETTINGS_PATH "atg.ini"
#define SETTINGS_TEMP_PATH "atg.ini.tmp"
#define SETTINGS_LINE_MAX 1024

/* Same paths Game_SetLanguage copies into G_LanguageFilePathBuffer. */
static const int32_t k_language_ids[] = { 0, 1, 2, 3, 4, 99 };
static const char* k_language_keys[] = {
    "english", "french", "german", "italian", "japanese", "special"
};
static const char* k_language_labels[] = {
    "English", "French", "German", "Italian", "Japanese", "Special"
};
static const char* k_language_paths[] = {
    "..\\gtadata\\english.fxt",
    "..\\gtadata\\french.fxt",
    "..\\gtadata\\german.fxt",
    "..\\gtadata\\italian.fxt",
    "..\\gtadata\\japanese.fxt",
    "..\\gtadata\\special.fxt"
};

#define LANGUAGE_COUNT ((int32_t)(sizeof(k_language_ids) / sizeof(k_language_ids[0])))

/* No src/game header declares these. */
extern int32_t g_LanguageId;
extern bool G_IsLanguageInitialized;
extern char g_IsDirectionNamesLoaded;
extern int32_t g_ActiveInputTable[SETTINGS_BINDING_COUNT];

static const char* k_bind_keys[SETTINGS_BINDING_COUNT] = {
    "bind_steer_left",
    "bind_steer_right",
    "bind_accelerate",
    "bind_brake",
    "bind_handbrake",
    "bind_enter_exit",
    "bind_attack",
    "bind_next_weapon",
    "bind_prev_weapon",
    "bind_horn"
};

static const int32_t k_bind_defaults[SETTINGS_BINDING_COUNT] = {
    203, 205, 200, 208, 57, 28, 29, 44, 45, 56
};

static const char* k_pad_keys[SETTINGS_BINDING_COUNT] = {
    "pad_steer_left",
    "pad_steer_right",
    "pad_accelerate",
    "pad_brake",
    "pad_handbrake",
    "pad_enter_exit",
    "pad_attack",
    "pad_next_weapon",
    "pad_prev_weapon",
    "pad_horn"
};

/* Known keys, in the order a fresh atg.ini lists them. */
enum
{
    KEY_RENDERER,
    KEY_WIDESCREEN,
    KEY_TILES,
    KEY_LANGUAGE,
    KEY_CAMPAIGN,
    KEY_GAME_MODE,
    KEY_STEADIER_CAM,
    KEY_EXTEND_TIMERS,
    KEY_BIND_FIRST,
    KEY_DEADZONE = KEY_BIND_FIRST + SETTINGS_BINDING_COUNT,
    KEY_PAD_FIRST,
    KEY_COUNT = KEY_PAD_FIRST + SETTINGS_BINDING_COUNT,
    /* Retired: swallowed on load so the next save drops it. */
    KEY_RETIRED = -2,
    /* Comment, blank, or unknown line kept verbatim. */
    KEY_RAW = -1
};

static const char* k_fixed_keys[KEY_BIND_FIRST] = {
    "renderer",
    "widescreen",
    "tiles",
    "language",
    "campaign",
    "game_mode",
    "steadier_cam",
    "extend_timers"
};

/* One atg.ini line. Known keys are rewritten in place on save. */
typedef struct SettingsLine
{
    int32_t key;
    /* KEY_RAW only: start of the line in s_text. */
    size_t textOffset;
} SettingsLine;

static bool s_renderer_hw = true;
static bool s_widescreen;
static bool s_tiles_nearest;
static int32_t s_language;
static bool s_game_mode_modern;
static int32_t s_steadier_cam;
static int32_t s_extend_timers;

static const char* k_steadier_keys[] = { "off", "half", "full" };
static const char* k_steadier_labels[] = { "Off", "Half", "Full" };
static const int32_t k_steadier_extent[] = { 160, 80, 20 };
#define STEADIER_COUNT ((int32_t)(sizeof(k_steadier_extent) / sizeof(k_steadier_extent[0])))
static const char* k_extend_keys[] = { "off", "10", "20", "30" };
static const char* k_extend_labels[] = { "Off", "10", "20", "30" };
static const int32_t k_extend_seconds[] = { 0, 10, 20, 30 };
#define EXTEND_TIMER_COUNT ((int32_t)(sizeof(k_extend_seconds) / sizeof(k_extend_seconds[0])))
#define DEADZONE_DEFAULT 15
#define DEADZONE_MAX 50
static int32_t s_binding[SETTINGS_BINDING_COUNT];
static int32_t s_deadzone = DEADZONE_DEFAULT;
static int32_t s_pad[SETTINGS_BINDING_COUNT];

static SettingsLine* s_lines;
static size_t s_line_count;
static size_t s_line_cap;
static char* s_text;
static size_t s_text_len;
static size_t s_text_cap;

static bool StrEqI(const char* a, const char* b)
{
#ifdef _WIN32
    return _stricmp(a, b) == 0;
#else
    return strcasecmp(a, b) == 0;
#endif
}

static void TrimInPlace(char* text)
{
    char* start = text;
    char* end;

    while (*start == ' ' || *start == '\t')
        start++;
    if (start != text)
        memmove(text, start, strlen(start) + 1);

    end = text + strlen(text);
    while (end > text && (end[-1] == ' ' || end[-1] == '\t' || end[-1] == '\r' || end[-1] == '\n'))
        *--end = '\0';
}

/* Whole-string base-10 integer that fits in int32_t. */
static bool ParseInt(const char* value, int32_t* out)
{
    char* end;
    int64_t parsed;

    parsed = strtoll(value, &end, 10);
    if (end == value || *end != '\0')
        return false;
    if (parsed < INT32_MIN || parsed > INT32_MAX)
        return false;
    *out = (int32_t)parsed;
    return true;
}

static bool IsHardwareToken(const char* value)
{
    return StrEqI(value, "hardware")
        || StrEqI(value, "hw")
        || StrEqI(value, "3dfx")
        || StrEqI(value, "gpu")
        || StrEqI(value, "1");
}

static bool ParseTilesNearest(const char* value, bool* outNearest)
{
    if (StrEqI(value, "linear") || StrEqI(value, "bilinear"))
    {
        *outNearest = false;
        return true;
    }
    if (StrEqI(value, "nearest"))
    {
        *outNearest = true;
        return true;
    }
    return false;
}

static int32_t LanguageIndex(int32_t languageId)
{
    int32_t i;

    for (i = 0; i < LANGUAGE_COUNT; ++i)
    {
        if (k_language_ids[i] == languageId)
            return i;
    }
    return 0;
}

static bool ParseLanguage(const char* value, int32_t* outId)
{
    int32_t i;
    int32_t numeric;

    for (i = 0; i < LANGUAGE_COUNT; ++i)
    {
        if (StrEqI(value, k_language_keys[i]))
        {
            *outId = k_language_ids[i];
            return true;
        }
    }

    if (!ParseInt(value, &numeric))
        return false;

    for (i = 0; i < LANGUAGE_COUNT; ++i)
    {
        if (k_language_ids[i] == numeric)
        {
            *outId = numeric;
            return true;
        }
    }
    return false;
}

static bool LanguageFileExists(int32_t languageId)
{
    FILE* fp;
    int32_t index = -1;
    int32_t i;

    for (i = 0; i < LANGUAGE_COUNT; ++i)
    {
        if (k_language_ids[i] == languageId)
        {
            index = i;
            break;
        }
    }
    if (index < 0)
        return false;
    if (Campaign_IsLondon() && languageId == 99)
        return false;

    fp = Atg_fopen(k_language_paths[index], "rb");
    if (!fp)
        return false;
    fclose(fp);
    return true;
}

static const char* KeyName(int32_t key)
{
    if (key >= 0 && key < KEY_BIND_FIRST)
        return k_fixed_keys[key];
    if (key >= KEY_BIND_FIRST && key < KEY_BIND_FIRST + SETTINGS_BINDING_COUNT)
        return k_bind_keys[key - KEY_BIND_FIRST];
    if (key == KEY_DEADZONE)
        return "gamepad_deadzone";
    if (key >= KEY_PAD_FIRST && key < KEY_COUNT)
        return k_pad_keys[key - KEY_PAD_FIRST];
    return NULL;
}

static int32_t KeyFromName(const char* name)
{
    int32_t key;

    if (StrEqI(name, "gamepad_steer"))
        return KEY_RETIRED;
    for (key = 0; key < KEY_COUNT; ++key)
    {
        if (StrEqI(name, KeyName(key)))
            return key;
    }
    return KEY_RAW;
}

static bool WriteKey(FILE* fp, int32_t key)
{
    const char* name = KeyName(key);
    char token[32];

    switch (key)
    {
    case KEY_RENDERER:
        return fprintf(fp, "%s=%s\n", name, s_renderer_hw ? "hardware" : "software") >= 0;
    case KEY_WIDESCREEN:
        return fprintf(fp, "%s=%s\n", name, s_widescreen ? "on" : "off") >= 0;
    case KEY_TILES:
        return fprintf(fp, "%s=%s\n", name, s_tiles_nearest ? "nearest" : "linear") >= 0;
    case KEY_LANGUAGE:
        return fprintf(fp, "%s=%s\n", name, k_language_keys[LanguageIndex(s_language)]) >= 0;
    case KEY_CAMPAIGN:
        return fprintf(fp, "%s=%s\n", name, Campaign_IniKey()) >= 0;
    case KEY_GAME_MODE:
        return fprintf(fp, "%s=%s\n", name, s_game_mode_modern ? "modern" : "classic") >= 0;
    case KEY_STEADIER_CAM:
        return fprintf(fp, "%s=%s\n", name, k_steadier_keys[s_steadier_cam]) >= 0;
    case KEY_EXTEND_TIMERS:
        return fprintf(fp, "%s=%s\n", name, k_extend_keys[s_extend_timers]) >= 0;
    case KEY_DEADZONE:
        return fprintf(fp, "%s=%d\n", name, s_deadzone) >= 0;
    default:
        break;
    }
    if (key >= KEY_BIND_FIRST && key < KEY_BIND_FIRST + SETTINGS_BINDING_COUNT)
        return fprintf(fp, "%s=%d\n", name, s_binding[key - KEY_BIND_FIRST]) >= 0;
    if (key >= KEY_PAD_FIRST && key < KEY_COUNT)
    {
        AtgGamepad_FormatToken(s_pad[key - KEY_PAD_FIRST], token, sizeof(token));
        return fprintf(fp, "%s=%s\n", name, token) >= 0;
    }
    return true;
}

static bool ReplaceSettingsFile(void)
{
#ifdef _WIN32
    return MoveFileExA(SETTINGS_TEMP_PATH, SETTINGS_PATH,
        MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
    return rename(SETTINGS_TEMP_PATH, SETTINGS_PATH) == 0;
#endif
}

void Settings_Save(void)
{
    FILE* fp;
    bool written[KEY_COUNT];
    bool ok = true;
    size_t line;
    int32_t key;

    /* Write a sibling file, then swap it in, so a failed write keeps the old one. */
    fp = fopen(SETTINGS_TEMP_PATH, "w");
    if (!fp)
    {
        fprintf(stderr, "[settings] could not write %s\n", SETTINGS_TEMP_PATH);
        return;
    }

    memset(written, 0, sizeof(written));
    for (line = 0; ok && line < s_line_count; ++line)
    {
        key = s_lines[line].key;
        if (key == KEY_RAW)
        {
            ok = fprintf(fp, "%s\n", s_text + s_lines[line].textOffset) >= 0;
            continue;
        }
        if (key < 0 || key >= KEY_COUNT || written[key])
            continue;
        written[key] = true;
        ok = WriteKey(fp, key);
    }
    for (key = 0; ok && key < KEY_COUNT; ++key)
    {
        if (!written[key])
            ok = WriteKey(fp, key);
    }

    if (ferror(fp))
        ok = false;
    if (fclose(fp) != 0)
        ok = false;
    if (ok && !ReplaceSettingsFile())
        ok = false;
    if (!ok)
    {
        fprintf(stderr, "[settings] could not save %s; keeping the previous file\n", SETTINGS_PATH);
        remove(SETTINGS_TEMP_PATH);
    }
}

static void ClearLines(void)
{
    free(s_lines);
    s_lines = NULL;
    s_line_count = 0;
    s_line_cap = 0;
    free(s_text);
    s_text = NULL;
    s_text_len = 0;
    s_text_cap = 0;
}

static bool Grow(void** buffer, size_t* cap, size_t need, size_t itemSize)
{
    size_t next;
    void* grown;

    if (need <= *cap)
        return true;
    next = *cap ? *cap : 64;
    while (next < need)
        next *= 2;
    grown = realloc(*buffer, next * itemSize);
    if (!grown)
        return false;
    *buffer = grown;
    *cap = next;
    return true;
}

static void RememberLine(int32_t key, const char* raw)
{
    SettingsLine* line;
    size_t len = 0;

    if (key == KEY_RAW)
        len = strlen(raw) + 1;
    if (!Grow((void**)&s_lines, &s_line_cap, s_line_count + 1, sizeof(*s_lines))
        || (len && !Grow((void**)&s_text, &s_text_cap, s_text_len + len, 1)))
    {
        fprintf(stderr, "[settings] out of memory; a line of %s will not be kept\n", SETTINGS_PATH);
        return;
    }

    line = &s_lines[s_line_count++];
    line->key = key;
    line->textOffset = s_text_len;
    if (len)
    {
        memcpy(s_text + s_text_len, raw, len);
        s_text_len += len;
    }
}

static void BindingsSetDefaults(void)
{
    int32_t i;

    for (i = 0; i < SETTINGS_BINDING_COUNT; ++i)
        s_binding[i] = k_bind_defaults[i];
}

static void PadSetDefaults(void)
{
    int32_t i;

    s_deadzone = DEADZONE_DEFAULT;
    for (i = 0; i < SETTINGS_BINDING_COUNT; ++i)
        s_pad[i] = AtgGamepad_DefaultBinding(i);
}

static bool ParseDeadzone(const char* value, int32_t* outPercent)
{
    int32_t parsed;

    if (!ParseInt(value, &parsed))
        return false;
    if (parsed < 0)
        parsed = 0;
    if (parsed > DEADZONE_MAX)
        parsed = DEADZONE_MAX;
    *outPercent = parsed;
    return true;
}

static bool ParseStoredScancode(const char* value, int32_t* outScancode)
{
    int32_t parsed;

    if (!ParseInt(value, &parsed))
        return false;
    if (parsed < 1 || parsed > 255)
        return false;
    *outScancode = parsed;
    return true;
}

static int32_t FindKeyword(const char* value, const char* const* keys, int32_t count)
{
    int32_t i;

    for (i = 0; i < count; ++i)
    {
        if (StrEqI(value, keys[i]))
            return i;
    }
    return -1;
}

/* Returns true when the stored value can stay as written. */
static bool ApplyKeyValue(int32_t key, const char* value)
{
    int32_t parsed;
    bool flag;

    switch (key)
    {
    case KEY_RENDERER:
        s_renderer_hw = IsHardwareToken(value);
        return true;
    case KEY_WIDESCREEN:
        s_widescreen = StrEqI(value, "on");
        return true;
    case KEY_TILES:
        s_tiles_nearest = ParseTilesNearest(value, &flag) ? flag : false;
        return true;
    case KEY_LANGUAGE:
        s_language = ParseLanguage(value, &parsed) ? parsed : 0;
        return true;
    case KEY_CAMPAIGN:
        Campaign_SetFromIni(value);
        return true;
    case KEY_GAME_MODE:
        s_game_mode_modern = StrEqI(value, "modern") || StrEqI(value, "1");
        return true;
    case KEY_STEADIER_CAM:
        parsed = FindKeyword(value, k_steadier_keys, STEADIER_COUNT);
        s_steadier_cam = parsed >= 0 ? parsed : 0;
        return true;
    case KEY_EXTEND_TIMERS:
        parsed = StrEqI(value, "0") ? 0 : FindKeyword(value, k_extend_keys, EXTEND_TIMER_COUNT);
        s_extend_timers = parsed >= 0 ? parsed : 0;
        return true;
    case KEY_DEADZONE:
        return ParseDeadzone(value, &s_deadzone);
    default:
        break;
    }
    if (key >= KEY_BIND_FIRST && key < KEY_BIND_FIRST + SETTINGS_BINDING_COUNT)
    {
        if (!ParseStoredScancode(value, &parsed))
            return false;
        s_binding[key - KEY_BIND_FIRST] = parsed;
        return true;
    }
    if (key >= KEY_PAD_FIRST && key < KEY_COUNT)
    {
        parsed = AtgGamepad_ParseBinding(value);
        if (parsed < 0)
            return false;
        s_pad[key - KEY_PAD_FIRST] = parsed;
        return true;
    }
    return false;
}

/* Reads one line. Returns false at end of file. An over-long line is
   consumed whole and reported as too long instead of being split. */
static bool ReadLine(FILE* fp, char* line, size_t lineSize, bool* tooLong)
{
    size_t len;
    int32_t ch;

    *tooLong = false;
    if (!fgets(line, (int32_t)lineSize, fp))
        return false;
    len = strlen(line);
    if (len > 0 && line[len - 1] == '\n')
    {
        line[--len] = '\0';
        if (len > 0 && line[len - 1] == '\r')
            line[--len] = '\0';
        return true;
    }

    ch = fgetc(fp);
    if (ch == EOF || ch == '\n')
        return true;
    *tooLong = true;
    while (ch != EOF && ch != '\n')
        ch = fgetc(fp);
    return true;
}

void Settings_Load(void)
{
    FILE* fp;
    bool saw[KEY_COUNT];
    bool resave = false;
    int32_t i;
    char line[SETTINGS_LINE_MAX];

    s_renderer_hw = true;
    s_widescreen = false;
    s_tiles_nearest = false;
    s_language = 0;
    s_game_mode_modern = false;
    s_steadier_cam = 0;
    s_extend_timers = 0;
    ClearLines();
    Campaign_BeginLoad();
    BindingsSetDefaults();
    PadSetDefaults();
    memset(saw, 0, sizeof(saw));

    fp = fopen(SETTINGS_PATH, "r");
    if (!fp)
    {
        Campaign_Finalize();
        Settings_Save();
        return;
    }

    for (;;)
    {
        char parsed[SETTINGS_LINE_MAX];
        char* eq;
        char* value;
        bool tooLong;
        int32_t key;

        if (!ReadLine(fp, line, sizeof(line), &tooLong))
            break;
        if (tooLong)
        {
            fprintf(stderr, "[settings] dropping a line longer than %d characters from %s\n",
                SETTINGS_LINE_MAX - 2, SETTINGS_PATH);
            resave = true;
            continue;
        }

        memcpy(parsed, line, strlen(line) + 1);
        TrimInPlace(parsed);
        eq = parsed[0] == '#' || parsed[0] == ';' ? NULL : strchr(parsed, '=');
        if (!eq)
        {
            RememberLine(KEY_RAW, line);
            continue;
        }

        *eq = '\0';
        value = eq + 1;
        TrimInPlace(parsed);
        TrimInPlace(value);

        key = KeyFromName(parsed);
        if (key == KEY_RETIRED)
        {
            resave = true;
            continue;
        }
        if (key == KEY_RAW)
        {
            RememberLine(KEY_RAW, line);
            continue;
        }
        RememberLine(key, NULL);
        if (ApplyKeyValue(key, value))
            saw[key] = true;
    }
    fclose(fp);

    Campaign_Finalize();

    for (i = 0; i < KEY_COUNT; ++i)
    {
        if (!saw[i])
            resave = true;
    }
    if (resave || Campaign_ShouldResave())
        Settings_Save();
}

bool Settings_GetWidescreen(void)
{
    return s_widescreen;
}

void Settings_SetWidescreen(bool enabled)
{
    if (s_widescreen == enabled)
        return;
    s_widescreen = enabled;
    Settings_Save();
}

int32_t Settings_GetSteadierCam(void)
{
    return s_steadier_cam;
}

int32_t Settings_GetSteadierCamExtent(void)
{
    if (s_steadier_cam < 0 || s_steadier_cam >= STEADIER_COUNT)
        return k_steadier_extent[0];
    return k_steadier_extent[s_steadier_cam];
}

const char* Settings_GetSteadierCamLabel(void)
{
    if (s_steadier_cam < 0 || s_steadier_cam >= STEADIER_COUNT)
        return k_steadier_labels[0];
    return k_steadier_labels[s_steadier_cam];
}

void Settings_CycleSteadierCam(int32_t direction)
{
    if (direction == 0)
        return;
    if (direction < 0)
        s_steadier_cam = (s_steadier_cam + STEADIER_COUNT - 1) % STEADIER_COUNT;
    else
        s_steadier_cam = (s_steadier_cam + 1) % STEADIER_COUNT;
    Settings_Save();
}

int32_t Settings_GetExtendTimersSeconds(void)
{
    if (s_extend_timers < 0 || s_extend_timers >= EXTEND_TIMER_COUNT)
        return 0;
    return k_extend_seconds[s_extend_timers];
}

const char* Settings_GetExtendTimersLabel(void)
{
    if (s_extend_timers < 0 || s_extend_timers >= EXTEND_TIMER_COUNT)
        return k_extend_labels[0];
    return k_extend_labels[s_extend_timers];
}

void Settings_CycleExtendTimers(int32_t direction)
{
    if (direction == 0)
        return;
    if (direction < 0)
        s_extend_timers = (s_extend_timers + EXTEND_TIMER_COUNT - 1) % EXTEND_TIMER_COUNT;
    else
        s_extend_timers = (s_extend_timers + 1) % EXTEND_TIMER_COUNT;
    Settings_Save();
}

bool Settings_IsMultiplayerSession(void)
{
    return g_IsMultiplayer != 0 || g_GamePlayerCount > 1;
}

int32_t Settings_ExtendMissionTimer(int32_t unit)
{
    int32_t seconds = Settings_GetExtendTimersSeconds();

    /* Network and split-screen games keep the 1997 countdowns. */
    if (seconds <= 0 || Settings_IsMultiplayerSession())
        return 0;
    if (unit == SETTINGS_EXTEND_TIMER_FRAMES)
        return SETTINGS_LOGIC_TICKS(seconds);
    /* GOTO_DROPOFF subtracts one step every 8 logic frames. */
    if (unit == SETTINGS_EXTEND_TIMER_DROPOFF)
        return SETTINGS_LOGIC_TICKS(seconds) / 8;
    return seconds;
}

bool Settings_GetGameModeIsModern(void)
{
    return s_game_mode_modern;
}

void Settings_SetGameModeIsModern(bool modern)
{
    if (s_game_mode_modern == modern)
        return;
    s_game_mode_modern = modern;
    Settings_Save();
}

const char* Settings_GetGameModeLabel(void)
{
    return s_game_mode_modern ? "Modern" : "Classic";
}

bool Settings_GetRendererIsHardware(void)
{
    return s_renderer_hw;
}

void Settings_SetRendererIsHardware(bool hardware)
{
    if (s_renderer_hw == hardware)
        return;
    s_renderer_hw = hardware;
    Settings_Save();
}

bool Settings_GetTilesUseNearest(void)
{
    return s_tiles_nearest;
}

void Settings_SetTilesUseNearest(bool nearest)
{
    if (s_tiles_nearest == nearest)
        return;
    s_tiles_nearest = nearest;
    Settings_Save();
}

int32_t Settings_GetLanguage(void)
{
    return s_language;
}

void Settings_SetLanguage(int32_t languageId)
{
    if (LanguageIndex(languageId) == 0 && languageId != 0)
        return;
    if (s_language == languageId)
        return;
    s_language = languageId;
    Settings_Save();
}

const char* Settings_GetLanguageLabel(void)
{
    return k_language_labels[LanguageIndex(s_language)];
}

static void ReloadLanguageStrings(void)
{
    Game_SetLanguage((uint32_t)s_language);
    Text_ShutdownFreeTextResources();
    G_IsLanguageInitialized = 0;
    MenuLanguage_Initialize();

    g_IsDirectionNamesLoaded = 0;
    Text_LoadDistrictDirectionPrefixes();

    /* Startup_LoadFonts owns the first Japanese font load. After the menu
       fonts exist, switching to Japanese has to load that face itself. */
    if (s_language == 4 && g_FontSheet_MenuText && !g_FontSheet_JapaneseMaster)
        Font_InitJapaneseFontIfEnabled();
}

void Settings_ApplyLanguage(void)
{
    if (!LanguageFileExists(s_language))
    {
        if (LanguageFileExists(g_LanguageId))
            s_language = g_LanguageId;
        else
            s_language = 0;
        return;
    }

    if (G_IsLanguageInitialized && g_LanguageId == s_language)
        return;

    ReloadLanguageStrings();
}

int32_t Settings_GetBinding(int32_t index)
{
    if (index < 0 || index >= SETTINGS_BINDING_COUNT)
        return 0;
    return s_binding[index];
}

void Settings_SetBinding(int32_t index, int32_t storedScancode)
{
    if (index < 0 || index >= SETTINGS_BINDING_COUNT)
        return;
    if (storedScancode < 1 || storedScancode > 255)
        return;
    s_binding[index] = storedScancode;
}

void Settings_ApplyBindings(void)
{
    int32_t i;

    for (i = 0; i < SETTINGS_BINDING_COUNT; ++i)
        g_ControlKeyMappings[i] = s_binding[i];
}

void Settings_CommitBindings(void)
{
    Settings_ApplyBindings();
    Input_RemapKeysToActions(g_ActiveInputTable);
    Settings_Save();
}

int32_t Settings_GetGamepadDeadzone(void)
{
    return s_deadzone;
}

void Settings_SetGamepadDeadzone(int32_t percent)
{
    if (percent < 0)
        percent = 0;
    if (percent > DEADZONE_MAX)
        percent = DEADZONE_MAX;
    s_deadzone = percent;
}

int32_t Settings_GetPadBinding(int32_t index)
{
    if (index < 0 || index >= SETTINGS_BINDING_COUNT)
        return 0;
    return s_pad[index];
}

void Settings_SetPadBinding(int32_t index, int32_t code)
{
    if (index < 0 || index >= SETTINGS_BINDING_COUNT)
        return;
    if (code < 0)
        return;
    s_pad[index] = code;
}

bool Settings_CycleLanguage(int32_t direction)
{
    int32_t start;
    int32_t step;

    if (direction == 0)
        return false;
    if (direction < 0)
        direction = -1;
    else
        direction = 1;

    start = LanguageIndex(s_language);
    for (step = 1; step < LANGUAGE_COUNT; ++step)
    {
        int32_t index = start + direction * step;
        int32_t languageId;

        index %= LANGUAGE_COUNT;
        if (index < 0)
            index += LANGUAGE_COUNT;

        languageId = k_language_ids[index];
        if (!LanguageFileExists(languageId))
            continue;

        if (languageId == s_language)
            return false;

        s_language = languageId;
        ReloadLanguageStrings();
        Settings_Save();
        return true;
    }
    return false;
}
