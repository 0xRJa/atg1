#ifdef _WIN32
/* Before compat_stdint.h, which keeps the Win32 LOBYTE/HIWORD macros then.
   platform/netlobby.h needs <Windows.h> and the DirectPlay types. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "platform/netlobby.h"
#else
/* net_bridge.c defines the NetLobby_* entry points on every platform. */
int32_t NetLobby_RefreshAvailableSessions(void);
int32_t NetLobby_GetAvailableServerCount(void);
#endif

#include "atg_menu.h"

#include "settings.h"
#include "campaign.h"
#include "gamepad.h"
#include "hw_render.h"
#include "menu.h"
#include "text.h"
#include "image.h"
#include "sound.h"
#include "netplayer.h"
#include "hud.h"
#include "platform/mglimpl.h"

#include <stdio.h>

/* PS/2 codes the menu sees as keys. */
#define ATG_KEY_ESCAPE 1

static bool s_atg_open;
static int32_t s_atg_selection = 1;
static char s_atg_row[] = "ATG1";
static char s_atg_title[] = "ATG1";
static char s_atg_back[] = "Back";

typedef enum AtgPage
{
    ATG_PAGE_MAIN,
    ATG_PAGE_CONTROLS,
    ATG_PAGE_CHEATS,
    ATG_PAGE_GAMEPAD
} AtgPage;

typedef struct AtgMenuItem
{
    const char* label;
    void (*write_value)(char* dst, size_t dstLen);
    /* Returns true when the setting changed. */
    bool (*nudge)(int32_t direction);
    AtgPage opens_page;
} AtgMenuItem;

static const int s_hide_pl = 1;

void AtgMenu_LoadPublisherLogos(const char* bmgAsset, const char* dmaAsset)
{
    /* Host campaign selection. UK 0043C38D-0043C3D2 (1961
       0043C65D-0043C6A2) loads f_bmg at 75x90 and f_dma at 225x38.
       GTA1 0040BC16-0040BC58 uses 100x50 and 78x109 instead. */
    int32_t london = Campaign_IsLondon();
    Graphics_AllocSurface(&g_Image_fbmgSplashScreen,
        london ? 75 : 100, london ? 90 : 50);
    SplashScreen_Load(&g_Image_fbmgSplashScreen, bmgAsset, 0);
    Graphics_AllocSurface(&g_Image_fdmaSplashScreen,
        london ? 225 : 78, london ? 38 : 109);
    SplashScreen_Load(&g_Image_fdmaSplashScreen, dmaAsset, 0);
}

static void WriteRendererValue(char* dst, size_t dstLen)
{
    snprintf(dst, dstLen, "%s", Settings_GetRendererIsHardware() ? "Hardware" : "Software");
}

static bool NudgeRenderer(int32_t direction)
{
    (void)direction;
    Settings_SetRendererIsHardware(!Settings_GetRendererIsHardware());
    Hw_SetEnabled(Settings_GetRendererIsHardware());
    return true;
}

static void WriteWidescreenValue(char* dst, size_t dstLen)
{
    snprintf(dst, dstLen, "%s", Settings_GetWidescreen() ? "On" : "Off");
}

static bool NudgeWidescreen(int32_t direction)
{
    (void)direction;
    Settings_SetWidescreen(!Settings_GetWidescreen());
    return true;
}

static void WriteTilesValue(char* dst, size_t dstLen)
{
    snprintf(dst, dstLen, "%s", Settings_GetTilesUseNearest() ? "Nearest" : "Linear");
}

static bool NudgeTiles(int32_t direction)
{
    (void)direction;
    Settings_SetTilesUseNearest(!Settings_GetTilesUseNearest());
    return true;
}

static void WriteLanguageValue(char* dst, size_t dstLen)
{
    snprintf(dst, dstLen, "%s", Settings_GetLanguageLabel());
}

static bool NudgeLanguage(int32_t direction)
{
    return Settings_CycleLanguage(direction);
}

static void WriteGameModeValue(char* dst, size_t dstLen)
{
    snprintf(dst, dstLen, "%s", Settings_GetGameModeLabel());
}

static bool NudgeGameMode(int32_t direction)
{
    (void)direction;
    Settings_SetGameModeIsModern(!Settings_GetGameModeIsModern());
    return true;
}

static void WriteSteadierCamValue(char* dst, size_t dstLen)
{
    snprintf(dst, dstLen, "%s", Settings_GetSteadierCamLabel());
}

static bool NudgeSteadierCam(int32_t direction)
{
    Settings_CycleSteadierCam(direction);
    return direction != 0;
}

static void WriteExtendTimersValue(char* dst, size_t dstLen)
{
    snprintf(dst, dstLen, "%s", Settings_GetExtendTimersLabel());
}

static bool NudgeExtendTimers(int32_t direction)
{
    Settings_CycleExtendTimers(direction);
    return direction != 0;
}

static void WriteCampaignValue(char* dst, size_t dstLen)
{
    snprintf(dst, dstLen, "%s", Campaign_Label());
}

static bool NudgeCampaign(int32_t direction)
{
    if (direction == 0 || !Campaign_BothInstalled())
        return false;
    Campaign_Toggle();
    return true;
}

static const AtgMenuItem s_atg_items[] = {
    { "Campaign", WriteCampaignValue, NudgeCampaign, ATG_PAGE_MAIN },
    { "Game Mode", WriteGameModeValue, NudgeGameMode, ATG_PAGE_MAIN },
    { "Extend Timers", WriteExtendTimersValue, NudgeExtendTimers, ATG_PAGE_MAIN },
    { "Steadier Cam", WriteSteadierCamValue, NudgeSteadierCam, ATG_PAGE_MAIN },
    { "Renderer", WriteRendererValue, NudgeRenderer, ATG_PAGE_MAIN },
    { "Widescreen", WriteWidescreenValue, NudgeWidescreen, ATG_PAGE_MAIN },
    { "Tiles", WriteTilesValue, NudgeTiles, ATG_PAGE_MAIN },
    { "Language", WriteLanguageValue, NudgeLanguage, ATG_PAGE_MAIN },
    { "Controls", NULL, NULL, ATG_PAGE_CONTROLS },
    { "Gamepad", NULL, NULL, ATG_PAGE_GAMEPAD },
    { "Cheats", NULL, NULL, ATG_PAGE_CHEATS },
};

#define ATG_ITEM_COUNT ((int32_t)(sizeof(s_atg_items) / sizeof(s_atg_items[0])))
/* Seven 32px rows from y=224 leave y=448 for Back and the scroll hint. */
#define ATG_LIST_VISIBLE 7
#define CONTROLS_COUNT SETTINGS_BINDING_COUNT

static AtgPage s_page;
static int32_t s_controls_sel = 1;
static bool s_listening;
static int32_t s_listen_arm;
static int32_t s_noted_key;
static bool s_noted_from_pad;
static int32_t s_pad_sel = 1;
static bool s_pad_listening;

static const char* k_action_labels[CONTROLS_COUNT] = {
    "Steer Left",
    "Steer Right",
    "Accelerate",
    "Brake",
    "Handbrake",
    "Enter Exit",
    "Attack",
    "Next Weapon",
    "Prev Weapon",
    "Horn"
};

static char s_controls_title[] = "CONTROLS";

void AtgMenu_NoteKey(int32_t keyPress)
{
    s_noted_key = keyPress;
    s_noted_from_pad = AtgGamepad_IsMenuKeyFromPad(keyPress);
}

static bool IsBindableKeyDown(int32_t keyPress)
{
    if (keyPress > 0 && keyPress < 128)
        return true;
    if (keyPress >= 256 && keyPress < 384)
        return true;
    return false;
}

static int32_t CapturedToStored(int32_t keyPress)
{
    if (keyPress >= 256 && keyPress < 384)
        return keyPress - 128;
    return keyPress;
}

static void StoredKeyName(int32_t stored, char* dst, size_t dstLen)
{
    int32_t base = stored;
    bool extended = false;

    if (stored > 127 && stored <= 255)
    {
        extended = true;
        base = stored - 128;
    }

    switch (base)
    {
    case 1: snprintf(dst, dstLen, "ESC"); return;
    case 14: snprintf(dst, dstLen, "BKSP"); return;
    case 15: snprintf(dst, dstLen, "TAB"); return;
    case 28: snprintf(dst, dstLen, extended ? "KP ENTER" : "ENTER"); return;
    case 29: snprintf(dst, dstLen, extended ? "RCTRL" : "CTRL"); return;
    case 42: snprintf(dst, dstLen, "SHIFT"); return;
    case 54: snprintf(dst, dstLen, "RSHIFT"); return;
    case 56: snprintf(dst, dstLen, extended ? "RALT" : "ALT"); return;
    case 57: snprintf(dst, dstLen, "SPACE"); return;
    case 58: snprintf(dst, dstLen, "CAPS"); return;
    case 72: if (extended) { snprintf(dst, dstLen, "UP"); return; } break;
    case 75: if (extended) { snprintf(dst, dstLen, "LEFT"); return; } break;
    case 77: if (extended) { snprintf(dst, dstLen, "RIGHT"); return; } break;
    case 80: if (extended) { snprintf(dst, dstLen, "DOWN"); return; } break;
    case 71: if (extended) { snprintf(dst, dstLen, "HOME"); return; } break;
    case 73: if (extended) { snprintf(dst, dstLen, "PGUP"); return; } break;
    case 79: if (extended) { snprintf(dst, dstLen, "END"); return; } break;
    case 81: if (extended) { snprintf(dst, dstLen, "PGDN"); return; } break;
    case 82: if (extended) { snprintf(dst, dstLen, "INS"); return; } break;
    case 83: if (extended) { snprintf(dst, dstLen, "DEL"); return; } break;
    default: break;
    }

    /* Labels follow the physical keys in SDLToPS2Scancode (stubs.c), not the
       1997 F-numbers. F7-F11 belong to the host, and no key sends 59-61, 66
       or 87, so those stay numbers below. */
    if (!extended)
    {
        switch (base)
        {
        case 62: snprintf(dst, dstLen, "F1"); return;
        case 65: snprintf(dst, dstLen, "F2"); return;
        case 67: snprintf(dst, dstLen, "F3"); return;
        case 68: snprintf(dst, dstLen, "F4"); return;
        case 64: snprintf(dst, dstLen, "F5"); return;
        case 63: snprintf(dst, dstLen, "F6"); return;
        case 88: snprintf(dst, dstLen, "F12"); return;
        default: break;
        }
    }
    if (base >= 16 && base <= 25)
    {
        snprintf(dst, dstLen, "%c", "QWERTYUIOP"[base - 16]);
        return;
    }
    if (base >= 30 && base <= 38)
    {
        snprintf(dst, dstLen, "%c", "ASDFGHJKL"[base - 30]);
        return;
    }
    if (base >= 44 && base <= 50)
    {
        snprintf(dst, dstLen, "%c", "ZXCVBNM"[base - 44]);
        return;
    }
    if (base >= 2 && base <= 11)
    {
        snprintf(dst, dstLen, "%c", "1234567890"[base - 2]);
        return;
    }

    snprintf(dst, dstLen, "%d", stored);
}

static void AssignBinding(int32_t slot, int32_t stored)
{
    int32_t previous;
    int32_t i;

    if (stored < 1 || stored > 255)
        return;

    previous = Settings_GetBinding(slot);
    if (previous == stored)
        return;

    for (i = 0; i < CONTROLS_COUNT; ++i)
    {
        if (i != slot && Settings_GetBinding(i) == stored)
            Settings_SetBinding(i, previous);
    }
    Settings_SetBinding(slot, stored);
    Settings_CommitBindings();
}

static void DrawCenteredMenuLine(char* text, int32_t y)
{
    int32_t textWidth = UI_GetTextWidth(g_FontSheet_MenuText, text);
    UI_DrawText(g_FontSheet_MenuText, (640 - textWidth) / 2, y, text);
}

static void DrawMenuScrollHint(int32_t scroll, int32_t visible, int32_t total)
{
    char hint[32];
    bool above = scroll > 0;
    bool below = scroll + visible < total;
    int32_t width;

    if (!above && !below)
        return;
    snprintf(hint, sizeof(hint), "More: %s", above ? (below ? "Up/Down" : "Up") : "Down");
    width = UI_GetTextWidth(g_FontSheet_MenuText, hint);
    UI_DrawText(g_FontSheet_MenuText, 640 - width,
        480 - g_FontSheet_MenuText->charHeight, hint);
}

/* Writes the text of one list row. */
typedef void (*AtgRowWriter)(int32_t index, char* dst, size_t dstLen);

/* Header, a window of rows that keeps the selection visible, Back, and the
   scroll hint. selection is 1-based. */
static void DrawListPage(char* title, int32_t selection, int32_t count, AtgRowWriter writeRow)
{
    int32_t scroll = 0;
    int32_t i;

    if (selection > ATG_LIST_VISIBLE)
        scroll = selection - ATG_LIST_VISIBLE;

    UI_BlitMenuBuffers(1, 0);
    UI_DrawHeaderString(176, title);
    for (i = 0; i < ATG_LIST_VISIBLE; ++i)
    {
        int32_t dataIndex = scroll + i;
        char line[128];

        if (dataIndex >= count)
            break;

        writeRow(dataIndex, line, sizeof(line));
        UI_AudioPerf_DrawMenuOptionLine(i + 1, selection - scroll, line);
    }
    Menu_DrawBottomLeftEscapePrompt(s_atg_back);
    DrawMenuScrollHint(scroll, ATG_LIST_VISIBLE, count);
    Gfx_FramePresent();
}

/* Up and down move a 1-based selection and wrap at either end. */
static void StepListSelection(uint32_t inputFlags, int32_t* selection, int32_t count)
{
    if ((inputFlags & 1) != 0)
    {
        Audio_ConditionalPlaySoundEffect(7);
        if (--*selection < 1)
            *selection = count;
    }
    if ((inputFlags & 2) != 0)
    {
        Audio_ConditionalPlaySoundEffect(8);
        if (++*selection > count)
            *selection = 1;
    }
}

static void DrawMainMenuChrome(bool networkMenu)
{
    int32_t messageY;

    UI_BlitMenuBuffers(1, 0);
    Renderer_UpdateMenuTextHighlight(1, G_MenuVerticalSelectionIndex, g_Text_Play);
    if (networkMenu)
    {
        Renderer_UpdateMenuTextHighlight(2, G_MenuVerticalSelectionIndex, G_Text_GatherNetwork);
        Renderer_UpdateMenuTextHighlight(3, G_MenuVerticalSelectionIndex, G_Text_JoinNetwork);
        Renderer_UpdateMenuTextHighlight(4, G_MenuVerticalSelectionIndex, G_Text_Options);
        Renderer_UpdateMenuTextHighlight(5, G_MenuVerticalSelectionIndex, s_atg_row);
    }
    else
    {
        Renderer_UpdateMenuTextHighlight(2, G_MenuVerticalSelectionIndex, G_Text_Options);
        Renderer_UpdateMenuTextHighlight(3, G_MenuVerticalSelectionIndex, s_atg_row);
    }

    if (!s_hide_pl)
    {
        /* UK 004390B3-004390D6; 1961 00439383-004393A6:
           f_bmg at (545,370), f_dma at (8,420). */
        Gfx_BlitOpaqueSurfaceClipped(Campaign_IsLondon() ? 545 : 27,
            Campaign_IsLondon() ? 370 : 408, &g_Image_fbmgSplashScreen);
        Gfx_BlitOpaqueSurfaceClipped(Campaign_IsLondon() ? 8 : 538,
            Campaign_IsLondon() ? 420 : 360, &g_Image_fdmaSplashScreen);
    }

    messageY = 2 * (240 - g_FontSheet_MenuText->charHeight);
    if (!g_bSkipCDAudioWarning)
        DrawCenteredMenuLine(G_Text_CDMessage, messageY);
    else if (g_IsDemoTimeLimitActive)
        DrawCenteredMenuLine(G_Text_DemoMessage, messageY);

    sprintf(g_MenuSharedTextBuffer, G_Text_SSColon, G_Text_EscapeKey, g_Text_Quit);
    DrawCenteredMenuLine(g_MenuSharedTextBuffer, 480 - g_FontSheet_MenuText->charHeight);
    Gfx_FramePresent();
}

static void WriteControlsRow(int32_t index, char* dst, size_t dstLen)
{
    char value[32];

    if (s_listening && index == s_controls_sel - 1)
        snprintf(value, sizeof(value), "PRESS KEY");
    else
        StoredKeyName(Settings_GetBinding(index), value, sizeof(value));
    snprintf(dst, dstLen, "%s: %s", k_action_labels[index], value);
}

#define PAD_ROW_COUNT (1 + CONTROLS_COUNT)

static char s_gamepad_title[] = "GAMEPAD";

static void AssignPadBinding(int32_t slot, int32_t code)
{
    int32_t previous;
    int32_t i;

    if (code <= 0)
        return;

    previous = Settings_GetPadBinding(slot);
    if (previous == code)
        return;

    for (i = 0; i < CONTROLS_COUNT; ++i)
    {
        if (i != slot && Settings_GetPadBinding(i) == code)
            Settings_SetPadBinding(i, previous);
    }
    Settings_SetPadBinding(slot, code);
    Settings_Save();
}

static void WritePadRow(int32_t dataIndex, char* dst, size_t dstLen)
{
    char value[32];

    if (dataIndex == 0)
    {
        snprintf(dst, dstLen, "Deadzone: %d%%", Settings_GetGamepadDeadzone());
        return;
    }
    if (s_pad_listening && dataIndex == s_pad_sel - 1)
        snprintf(value, sizeof(value), "PRESS PAD");
    else
        AtgGamepad_FormatBinding(Settings_GetPadBinding(dataIndex - 1), value, sizeof(value));
    snprintf(dst, dstLen, "%s: %s", k_action_labels[dataIndex - 1], value);
}

static bool HandleGamepadInput(uint32_t inputFlags)
{
    int32_t captured;

    if (s_pad_listening)
    {
        if ((inputFlags & 0x20) != 0)
        {
            Audio_ConditionalPlaySoundEffect(4);
            s_pad_listening = false;
            AtgGamepad_EndCapture();
            return true;
        }
        captured = AtgGamepad_PollCapture();
        if (captured > 0)
        {
            AssignPadBinding(s_pad_sel - 2, captured);
            Audio_ConditionalPlaySoundEffect(14);
            s_pad_listening = false;
            AtgGamepad_EndCapture();
        }
        return true;
    }

    StepListSelection(inputFlags, &s_pad_sel, PAD_ROW_COUNT);
    if ((inputFlags & 0x10) != 0 && s_pad_sel > 1 && AtgGamepad_CanBindSlot(s_pad_sel - 2))
    {
        Audio_ConditionalPlaySoundEffect(2);
        s_pad_listening = true;
        AtgGamepad_BeginCapture();
    }
    if ((inputFlags & 0x20) != 0)
    {
        Audio_ConditionalPlaySoundEffect(4);
        s_page = ATG_PAGE_MAIN;
        s_pad_listening = false;
        AtgGamepad_EndCapture();
    }
    if (s_pad_sel == 1 && ((inputFlags & 0x0C) != 0))
    {
        int32_t before = Settings_GetGamepadDeadzone();
        int32_t next = before;

        if ((inputFlags & 8) != 0)
            next += 5;
        if ((inputFlags & 4) != 0)
            next -= 5;
        if (next < 0)
            next = 0;
        if (next > 50)
            next = 50;
        if (next != before)
        {
            Settings_SetGamepadDeadzone(next);
            Settings_Save();
            Audio_ConditionalPlaySoundEffect(14);
        }
    }
    return true;
}

static void WriteAtgItemRow(int32_t index, char* dst, size_t dstLen)
{
    char value[64];

    if (s_atg_items[index].write_value)
        s_atg_items[index].write_value(value, sizeof(value));
    else
        value[0] = '\0';

    if (value[0])
        snprintf(dst, dstLen, "%s: %s", s_atg_items[index].label, value);
    else
        snprintf(dst, dstLen, "%s", s_atg_items[index].label);
}

static bool HandleControlsInput(uint32_t inputFlags)
{
    int32_t keyPress;

    if (s_listening)
    {
        keyPress = s_noted_key;
        /* Pad menu keys are not keyboard keys. Its Back still cancels. */
        if (s_noted_from_pad && keyPress != ATG_KEY_ESCAPE)
            keyPress = 0;
        if (s_listen_arm)
        {
            if (keyPress == s_listen_arm)
                return true;
            if (keyPress == 0)
                return true;
            if (keyPress == s_listen_arm + 128)
            {
                s_listen_arm = 0;
                return true;
            }
            s_listen_arm = 0;
        }
        if (!IsBindableKeyDown(keyPress))
            return true;
        if (keyPress == ATG_KEY_ESCAPE)
        {
            Audio_ConditionalPlaySoundEffect(4);
            s_listening = false;
            return true;
        }

        AssignBinding(s_controls_sel - 1, CapturedToStored(keyPress));
        Audio_ConditionalPlaySoundEffect(14);
        s_listening = false;
        return true;
    }

    StepListSelection(inputFlags, &s_controls_sel, CONTROLS_COUNT);
    if ((inputFlags & 0x10) != 0)
    {
        Audio_ConditionalPlaySoundEffect(2);
        s_listening = true;
        s_listen_arm = s_noted_key;
    }
    if ((inputFlags & 0x20) != 0)
    {
        Audio_ConditionalPlaySoundEffect(4);
        s_page = ATG_PAGE_MAIN;
        s_listening = false;
    }
    return true;
}

enum
{
    CHEAT_INFINITE_LIVES,
    CHEAT_NO_POLICE,
    CHEAT_ALL_WEAPONS,
    CHEAT_MAX_SCORE,
    CHEAT_SCORE_X10,
    CHEAT_FULL_KIT,
    CHEAT_SHOW_HUD,
    CHEAT_RENDER_MAP,
    CHEAT_RENDER_SPRITES,
    CHEAT_DEVELOPER,
    CHEAT_FREEZE_CAMERA,
    CHEAT_CAR_COUNTS,
    CHEAT_WANTED_POINTS,
    CHEAT_VEHICLE_INFO,
    CHEAT_TRAFFIC,
    CHEAT_TRAINS,
    CHEAT_PURSUIT,
    CHEAT_OBJECTS,
    CHEAT_COUNT
};

static int32_t s_cheats_sel = 1;
static char s_cheats_title[] = "CHEATS";

static const char* k_cheat_labels[CHEAT_COUNT] = {
    "Infinite Lives",
    "No Police",
    "All Weapons",
    "Max Score",
    "Score x10",
    "Full Kit",
    "Show HUD",
    "Render Map",
    "Render Sprites",
    "Developer",
    "Freeze Camera",
    "Car Counts",
    "Wanted Points",
    "Vehicle Info",
    "Traffic",
    "Trains",
    "Pursuit",
    "Objects"
};

static bool AtgCheat_Get(int32_t id)
{
    switch (id)
    {
    case CHEAT_INFINITE_LIVES: return g_Cheat_InfiniteLivesActive != 0;
    case CHEAT_NO_POLICE: return g_Cheat_NoPoliceActive != 0;
    case CHEAT_ALL_WEAPONS: return g_Cheat_AllWeaponsActive != 0;
    case CHEAT_MAX_SCORE: return g_Cheat_InstantMaxPoints != 0;
    case CHEAT_SCORE_X10: return g_Cheat_TenTimesScore != 0;
    case CHEAT_FULL_KIT: return g_Cheat_AllItemsBundle != 0;
    case CHEAT_SHOW_HUD: return g_HideHUDToggle == 0;
    case CHEAT_RENDER_MAP: return g_RenderMapEnabled != 0;
    case CHEAT_RENDER_SPRITES: return g_RenderSpritesEnabled != 0;
    case CHEAT_DEVELOPER: return g_IsDeveloperGameModeActive != 0;
    case CHEAT_FREEZE_CAMERA: return g_IsCameraFrozen != 0;
    case CHEAT_CAR_COUNTS: return g_bShowVehicleDebugOverlay != 0;
    case CHEAT_WANTED_POINTS: return g_ShowWantedDebugPoints != 0;
    case CHEAT_VEHICLE_INFO: return g_DebugVehicleOverlayActive != 0;
    case CHEAT_TRAFFIC: return g_MultiplayerSplitScreen != 0;
    case CHEAT_TRAINS: return g_RenderDynamicEntitiesFx != 0;
    case CHEAT_PURSUIT: return g_LevelPursuitEngineEnabled != 0;
    case CHEAT_OBJECTS: return g_TickGameObjectsEnabled != 0;
    default: return false;
    }
}

static void AtgCheat_Set(int32_t id, bool on)
{
    switch (id)
    {
    case CHEAT_INFINITE_LIVES: g_Cheat_InfiniteLivesActive = (char)on; break;
    case CHEAT_NO_POLICE: g_Cheat_NoPoliceActive = (char)on; break;
    case CHEAT_ALL_WEAPONS: g_Cheat_AllWeaponsActive = (char)on; break;
    case CHEAT_MAX_SCORE: g_Cheat_InstantMaxPoints = (char)on; break;
    case CHEAT_SCORE_X10: g_Cheat_TenTimesScore = (char)on; break;
    case CHEAT_FULL_KIT: g_Cheat_AllItemsBundle = (char)on; break;
    case CHEAT_SHOW_HUD: g_HideHUDToggle = on ? 0 : 1; break;
    case CHEAT_RENDER_MAP: g_RenderMapEnabled = on; break;
    case CHEAT_RENDER_SPRITES: g_RenderSpritesEnabled = on; break;
    case CHEAT_DEVELOPER: g_IsDeveloperGameModeActive = on; break;
    case CHEAT_FREEZE_CAMERA: g_IsCameraFrozen = on; break;
    case CHEAT_CAR_COUNTS: g_bShowVehicleDebugOverlay = (char)on; break;
    case CHEAT_WANTED_POINTS: g_ShowWantedDebugPoints = (char)on; break;
    case CHEAT_VEHICLE_INFO: g_DebugVehicleOverlayActive = (char)on; break;
    case CHEAT_TRAFFIC: g_MultiplayerSplitScreen = on; break;
    case CHEAT_TRAINS: g_RenderDynamicEntitiesFx = on; break;
    case CHEAT_PURSUIT: g_LevelPursuitEngineEnabled = on; break;
    case CHEAT_OBJECTS: g_TickGameObjectsEnabled = on; break;
    default: break;
    }
}

static void WriteCheatRow(int32_t index, char* dst, size_t dstLen)
{
    snprintf(dst, dstLen, "%s: %s", k_cheat_labels[index], AtgCheat_Get(index) ? "On" : "Off");
}

static bool HandleCheatsInput(uint32_t inputFlags)
{
    int32_t index;

    /* Back leaves the page and nothing else this frame. */
    if ((inputFlags & 0x20) != 0)
    {
        Audio_ConditionalPlaySoundEffect(4);
        s_page = ATG_PAGE_MAIN;
        return true;
    }
    StepListSelection(inputFlags, &s_cheats_sel, CHEAT_COUNT);
    if ((inputFlags & 0x1C) != 0)
    {
        index = s_cheats_sel - 1;
        AtgCheat_Set(index, !AtgCheat_Get(index));
        Audio_ConditionalPlaySoundEffect(14);
    }
    return true;
}

static void DrawAtgMenu(void)
{
    switch (s_page)
    {
    case ATG_PAGE_CONTROLS:
        DrawListPage(s_controls_title, s_controls_sel, CONTROLS_COUNT, WriteControlsRow);
        return;
    case ATG_PAGE_CHEATS:
        DrawListPage(s_cheats_title, s_cheats_sel, CHEAT_COUNT, WriteCheatRow);
        return;
    case ATG_PAGE_GAMEPAD:
        DrawListPage(s_gamepad_title, s_pad_sel, PAD_ROW_COUNT, WritePadRow);
        return;
    case ATG_PAGE_MAIN:
    default:
        DrawListPage(s_atg_title, s_atg_selection, ATG_ITEM_COUNT, WriteAtgItemRow);
        return;
    }
}

static bool HandleAtgMenuInput(uint32_t inputFlags)
{
    const AtgMenuItem* item;
    int32_t delta = 0;

    if (s_page == ATG_PAGE_CONTROLS)
        return HandleControlsInput(inputFlags);
    if (s_page == ATG_PAGE_CHEATS)
        return HandleCheatsInput(inputFlags);
    if (s_page == ATG_PAGE_GAMEPAD)
        return HandleGamepadInput(inputFlags);

    if ((inputFlags & 0x20) != 0)
    {
        Audio_ConditionalPlaySoundEffect(4);
        return false;
    }
    StepListSelection(inputFlags, &s_atg_selection, ATG_ITEM_COUNT);
    item = &s_atg_items[s_atg_selection - 1];
    if ((inputFlags & 0x10) != 0 && item->opens_page != ATG_PAGE_MAIN)
    {
        Audio_ConditionalPlaySoundEffect(2);
        s_page = item->opens_page;
        s_controls_sel = 1;
        s_cheats_sel = 1;
        s_pad_sel = 1;
        s_listening = false;
        s_pad_listening = false;
        s_listen_arm = 0;
        AtgGamepad_EndCapture();
        return true;
    }
    if ((inputFlags & 8) != 0)
        delta = 1;
    if ((inputFlags & 4) != 0)
        delta -= 1;

    if (delta != 0 && item->nudge && item->nudge(delta))
        Audio_ConditionalPlaySoundEffect(14);
    return true;
}

void UI_HandleMainMenuInput(uint32_t param_1)
{
    bool networkMenu;
    int32_t optionCount;

    if (s_atg_open)
    {
        if (!HandleAtgMenuInput(param_1))
        {
            s_atg_open = false;
            s_page = ATG_PAGE_MAIN;
            s_listening = false;
            s_pad_listening = false;
            AtgGamepad_EndCapture();
            networkMenu = NetPlayer_GetUsingDirectPlayNotZero() != 0;
            if (g_IsDemoTimeLimitActive)
                networkMenu = false;
            DrawMainMenuChrome(networkMenu);
            return;
        }

        DrawAtgMenu();
        return;
    }

    networkMenu = NetPlayer_GetUsingDirectPlayNotZero() != 0;
    if (g_IsDemoTimeLimitActive)
        networkMenu = false;
    optionCount = networkMenu ? 5 : 3;

    if ((param_1 & 1) != 0)
    {
        Audio_ConditionalPlaySoundEffect(7);
        if (--G_MenuVerticalSelectionIndex < 1)
            G_MenuVerticalSelectionIndex = optionCount;
    }
    if ((param_1 & 2) != 0)
    {
        Audio_ConditionalPlaySoundEffect(8);
        if (++G_MenuVerticalSelectionIndex > optionCount)
            G_MenuVerticalSelectionIndex = 1;
    }
    if ((param_1 & 0x20) != 0)
    {
        GameState_InitializeMenuGameState(10);
        Audio_ConditionalPlaySoundEffect(4);
    }
    if ((param_1 & 0x10) != 0)
    {
        Audio_ConditionalPlaySoundEffect(2);
        if (G_MenuVerticalSelectionIndex == optionCount)
        {
            s_atg_open = true;
            s_atg_selection = 1;
            s_page = ATG_PAGE_MAIN;
            s_listening = false;
            DrawAtgMenu();
            return;
        }

        switch (G_MenuVerticalSelectionIndex)
        {
        case 1:
            if (g_bSkipCDAudioWarning)
            {
                g_NetworkRoleState = 0;
                g_IsMultiplayer = 0;
                GameState_InitializeMenuGameState(11);
            }
            break;
        case 2:
            if (networkMenu)
            {
                if (g_bSkipCDAudioWarning)
                {
                    g_NetworkRoleState = 1;
                    g_IsMultiplayer = 1;
                    GameState_InitializeMenuGameState(11);
                }
            }
            else
            {
                GameState_InitializeMenuGameState(9);
            }
            break;
        case 3:
            if (networkMenu)
            {
                g_NetworkRoleState = 2;
                g_IsMultiplayer = 1;
                GameState_InitializeMenuGameState(11);
            }
            break;
        case 4:
            if (networkMenu)
                GameState_InitializeMenuGameState(9);
            break;
        default:
            break;
        }
    }

    DrawMainMenuChrome(networkMenu);
}

#define DIRECT_ADDR_MAX 48

static char s_direct_addr[DIRECT_ADDR_MAX];
static int32_t s_direct_len;
static int32_t s_direct_blink;

/* No src/game header declares this. */
extern int32_t g_MenuNetworkServerScrollOffset;

static bool DirectAddressCharOk(uint8_t ch)
{
    if (ch >= '0' && ch <= '9')
        return true;
    if (ch >= 'a' && ch <= 'z')
        return true;
    if (ch >= 'A' && ch <= 'Z')
        return true;
    return ch == '.' || ch == ':' || ch == '-';
}

void AtgMenu_ResetDirectConnect(void)
{
    s_direct_len = 0;
    s_direct_addr[0] = 0;
    s_direct_blink = 0;
}

void AtgMenu_TickDirectConnect(uint32_t inputFlags)
{
    static char s_title[] = "TCP/IP (UDP)";
    static char s_prompt[] = "Enter IP";
    static char s_back[] = "Back";
    static char s_join[] = "Join";
    static char s_cursor[] = "<";
    int32_t textWidth;

    if (++s_direct_blink > 7)
        s_direct_blink = 0;

    if ((inputFlags & 0x80) != 0 && s_direct_len > 0)
    {
        Audio_ConditionalPlaySoundEffect(13);
        s_direct_addr[--s_direct_len] = 0;
    }

    if ((inputFlags & 0x40) != 0 && s_direct_len + 1 < DIRECT_ADDR_MAX)
    {
        uint8_t ch = (uint8_t)((inputFlags >> 16) & 0xFF);
        if ((inputFlags & 0x100) != 0 && ch == ';')
            ch = ':';
        else if ((inputFlags & 0x100) != 0 && ch >= 'a' && ch <= 'z')
            ch = (uint8_t)(ch - ('a' - 'A'));
        if (DirectAddressCharOk(ch))
        {
            Audio_ConditionalPlaySoundEffect(12);
            s_direct_addr[s_direct_len++] = (char)ch;
            s_direct_addr[s_direct_len] = 0;
        }
    }

    if ((inputFlags & 0x20) != 0)
    {
        Audio_ConditionalPlaySoundEffect(4);
        GameState_InitializeMenuGameState(0);
        return;
    }

    if ((inputFlags & 0x10) != 0 && s_direct_len > 0)
    {
        Audio_ConditionalPlaySoundEffect(2);
        NetBridge_SetDirectConnect(s_direct_addr);
        Gfx_PrepareMenuBackground(0);
        Gfx_FramePresent();
        if (NetLobby_RefreshAvailableSessions())
        {
            if (NetLobby_GetAvailableServerCount() <= g_MenuNetworkServerScrollOffset)
                g_MenuNetworkServerScrollOffset = 0;
            GameState_InitializeMenuGameState(15);
        }
        return;
    }

    UI_BlitMenuBuffers(1, 0);
    UI_DrawHeaderString(176, s_title);
    textWidth = UI_GetTextWidth(g_FontSheet_MenuText, s_prompt);
    UI_DrawText(g_FontSheet_MenuText, 320 - textWidth / 2, 220, s_prompt);
    textWidth = UI_GetTextWidth(g_FontSheet_MenuText, s_direct_addr);
    UI_DrawText(g_FontSheet_MenuText, 320 - textWidth / 2, 220 + g_FontSheet_MenuText->charHeight, s_direct_addr);
    if (s_direct_blink < 4)
        UI_DrawText(g_FontSheet_MenuText, 320 + textWidth / 2, 220 + g_FontSheet_MenuText->charHeight, s_cursor);
    Menu_DrawBottomLeftEscapePrompt(s_back);
    Menu_DrawBottomRightEnterPrompt(s_join);
    Gfx_FramePresent();
}
