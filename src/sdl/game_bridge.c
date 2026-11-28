#include "game_bridge.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "system.h"
#include "globals.h"
#include "map.h"
#include "scriptparse.h"
#include "input.h"
#include "game.h"
#include "text.h"
#include "language.h"
#include "gmath.h"
#include "menu.h"
#include "player.h"
#include "network.h"
#include "netplayer.h"
#include "graphics.h"
#include "hud.h"
#include "nav.h"
#include "mgl_video.h"
#include "frame_pace.h"
#include "player_a.h"
#include "settings.h"
#include "campaign.h"
#include "atg_menu.h"
#include "gamepad.h"
#include "hw_render.h"
#include "pause_map.h"
#include "intro_movie.h"

/* SDL host copies of the WinMain helpers in src/game/main/main.c, which is not
   part of atg1_sdl. Kept file-local so they cannot clash with that unit. */
static const uint8_t g_HardwareScancodeLookupTable[84] = {
    // 0x00 - 0x0F (0 - 15)
    0,   0,   '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', 0,   0,
    // 0x10 - 0x1F (16 - 31)
    'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', 0,   0,   'a', 's',
    // 0x20 - 0x2F (32 - 47)
    'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`', 0,   '\\', 'z', 'x', 'c', 'v',
    // 0x30 - 0x3F (48 - 63)
    'b', 'n', 'm', ',', '.', '/', 0,   '*', 0,   ' ', 0,   0,   0,   0,   0,   0,
    // 0x40 - 0x4F (64 - 79)
    0,   0,   0,   0,   0,   0,   0,   '7', '8', '9', '-', '4', '5', '6', '+', '1',
    // 0x50 - 0x53 (80 - 83)
    '2', '3', '0', '.'
};

// Menu Return States
#define MENU_STATE_RUNNING 0
#define MENU_STATE_PLAY    2
#define MENU_STATE_RESTART 3
#define MENU_STATE_QUIT    4

static bool g_host_quit_requested = false;

/* Skip the menus and open the first-level cutscene. Space on the city select replays it. */
static const bool g_DebugStartFirstCutscene = false;


// Menu Navigation Action Bitmask Flags
#define MENU_NAV_UP        0x0001
#define MENU_NAV_DOWN      0x0002
#define MENU_NAV_LEFT      0x0004
#define MENU_NAV_RIGHT     0x0008
#define MENU_NAV_ENTER     0x0010
#define MENU_NAV_ESCAPE    0x0020
#define MENU_NAV_CHARACTER 0x0040
#define MENU_NAV_BACK      0x0080
#define MENU_NAV_SHIFT     0x0100
#define MENU_NAV_SPACE     0x0200

static uint32_t ProcessMenuInputKey(int32_t keyPress, uint32_t* pShiftState)
{
    uint32_t navFlags = 0;

    switch (keyPress)
    {
    case 1:   // Escape
        navFlags = MENU_NAV_ESCAPE;
        break;
    case 14:  // Backspace
    case 83:  // Delete
    case 339: // Extended Delete (0x53 + 256)
        navFlags = MENU_NAV_BACK;
        break;
    case 28:  // Enter
        navFlags = MENU_NAV_ENTER;
        break;
    case 42:  // Left Shift Down
        *pShiftState |= 1u;
        break;
    case 54:  // Right Shift Down
        *pShiftState |= 2u;
        break;
    case 170: // Left Shift Up
        *pShiftState &= ~1u;
        break;
    case 182: // Right Shift Up
        *pShiftState &= ~2u;
        break;
    case 57:  // Space
        navFlags = MENU_NAV_SPACE;
        break;

        // Extended Arrow Keys
    case 328: // Up Arrow
        navFlags = MENU_NAV_UP;
        break;
    case 336: // Down Arrow
        navFlags = MENU_NAV_DOWN;
        break;
    case 331: // Left Arrow
        navFlags = MENU_NAV_LEFT;
        break;
    case 333: // Right Arrow
        navFlags = MENU_NAV_RIGHT;
        break;

    default:
        // Route standard typing characters (A-Z, 0-9) for text boxes in menus
        if (keyPress < 84)
        {
            uint8_t charCode = g_HardwareScancodeLookupTable[keyPress];
            if (charCode != 0)
            {
                navFlags = ((uint32_t)charCode << 16) | MENU_NAV_CHARACTER;
            }
        }
        break;
    }

    // Attach shift modifier flag if either shift key is held
    if (*pShiftState != 0)
    {
        navFlags |= MENU_NAV_SHIFT;
    }

    return navFlags;
}

bool Game_Init(void)
{
    printf("[GameBridge] Initializing Game Subsystems...\n");

    g_CheckForGameCD = 0;

    //Game_InitMGL(&hInstance);

    ZeroFileHandlingStates();

    SetDebugOptions(
        1, 0, 1, 1, 0, 1, 1, 1, 1, 1,
        0, 0, 1, 0, 1, 0, 0, 0, 1, 0,
        0, 0, 1, 1, 0, 0, 0, 0, 0, 0,
        0, 0, 1, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0
    );


    //SetDebugOptions(
    //    1, 0, 1, 1, 0, 1, 1, 1, 1, 1,
    //    0, 0, 1, 0, 1, 0, 0, 0, 1, 0,
    //    0, 0, 1, 1, 0, 0, 0, 0, 0, 0,
    //    0, 0, 1, 0, 0, 0, 0, 0, 0, 0,
    //    0, 0, 0
    //);

    //g_bShowVehicleDebugOverlay = 1;

    //g_ControlKeyMappings[0] = 200; /* Up Arrow */
    //g_ControlKeyMappings[1] = 208; /* Down Arrow */
    //g_ControlKeyMappings[2] = 203; /* Left Arrow */
    //g_ControlKeyMappings[3] = 205; /* Right Arrow */
    //g_ControlKeyMappings[4] = 29;  /* Left Ctrl */
    //g_ControlKeyMappings[5] = 57;  /* Space */
    //g_ControlKeyMappings[6] = 56;  /* Left Alt */
    //g_ControlKeyMappings[7] = 44;  /* Z */
    //g_ControlKeyMappings[8] = 45;  /* X */
    //g_ControlKeyMappings[9] = 15;  /* Tab */

    //g_ControlKeyMappings[0] = 331; /* Action 0: Steer Left       (Left Arrow:  0x4B + 256) */
    //g_ControlKeyMappings[1] = 333; /* Action 1: Steer Right      (Right Arrow: 0x4D + 256) */
    //g_ControlKeyMappings[2] = 328; /* Action 2: Forward / Gas    (Up Arrow:    0x48 + 256) */
    //g_ControlKeyMappings[3] = 336; /* Action 3: Reverse / Brake  (Down Arrow:  0x50 + 256) */
    //g_ControlKeyMappings[4] = 57;  /* Action 4: Handbrake        (Spacebar:    0x39)       */
    //g_ControlKeyMappings[5] = 29;  /* Action 5: Attack / Horn    (Left Ctrl:   0x1D)       */
    //g_ControlKeyMappings[6] = 28;  /* Action 6: Enter/Exit Car   (Enter:       0x1C)       */
    //g_ControlKeyMappings[7] = 56;  /* Action 7: Fart / Burp      (Left Alt:    0x38)       */
    //g_ControlKeyMappings[8] = 44;  /* Action 8: Next Weapon      (Z:           0x2C)       */
    //g_ControlKeyMappings[9] = 45;  /* Action 9: Prev Weapon      (X:           0x2D)

    //g_ControlKeyMappings[10] = {
    //203, /* Index 0 -> Action 0: Steer Left       (Left Arrow:  0xCB -> +128 = 331) */
    //205, /* Index 1 -> Action 1: Steer Right      (Right Arrow: 0xCD -> +128 = 333) */
    //200, /* Index 2 -> Action 2: Forward / Gas    (Up Arrow:    0xC8 -> +128 = 328) */
    //208, /* Index 3 -> Action 3: Reverse / Brake  (Down Arrow:  0xD0 -> +128 = 336) */
    //57,  /* Index 4 -> Action 4: Handbrake        (Spacebar:    0x39)               */
    //28,  /* Index 5 -> Action 6: Enter/Exit Car   (Enter:       0x1C)               */
    //29,  /* Index 6 -> Action 5: Attack / Fire    (Left Ctrl:   0x1D)               */
    //44,  /* Index 7 -> Action 8: Next Weapon      (Z:           0x2C)               */
    //45,  /* Index 8 -> Action 9: Prev Weapon      (X:           0x2D)               */
    //56   /* Index 9 -> Action 7: Horn / Fart      (Left Alt:    0x38)               */
    //};

    Settings_ApplyBindings();

    MglSdl_Init();

    SetStringGlobalsZero();
    Map_SetGlobalMissionString(0, 2u);

    Game_OverrideCurrentMissionId(0);
    Replay_ResolveDataFilePath("replay.rep");
    //WindowsLoadRegistrySettings();

    InitLanguageSettings();
    /* atg.ini picks the .fxt before MenuLanguage_Initialize. The retail
       table asks for mission102, which London English does not have. */
    Game_SetLanguage((uint32_t)Settings_GetLanguage());
    if (Campaign_IsLondon())
        Campaign_ApplyLondonMenu();
    Math_InitTrigTables();
    Input_ClearAll();
    Startup_SetupDirectplayGlobals();
    Input_JoystickInitializeSystem();
    //Audio_ProbeCDRomCapabilities();

    if (g_bMultiplayerOrCmdMode)
    {
        MenuLanguage_Initialize();
    }
    else
    {
        Host_NormalizePlayerADat();
        UI_LoadOrCreatePlayerSettings();
        if (Campaign_IsLondon())
            Campaign_ClampLondonProfile();
    }

    Settings_ApplyLanguage();

    Text_LoadDistrictDirectionPrefixes();

    Player_SelectCharacter(0, "Player", 0);

    if (g_bMultiplayerOrCmdMode)
    {
        Font_InitJapaneseFontIfEnabled();
    }
    else
    {
        Host_PlayIntroMovie();
        if (g_host_quit_requested)
            return true;
        if (g_DebugStartFirstCutscene)
        {
            g_MissionEndStatus = 1;
            g_PlayerSettings.profile[g_PlayerSettings.SelectedCharacterIndex].selectedCity[0] = 0;
            g_PlayerSettings.profile[g_PlayerSettings.SelectedCharacterIndex].selectedMap[0] = 0;
            Startup_ReinitializeMenu(1u);
            g_PostCutsceneStateTarget = 0;
        }
        else
        {
            Startup_ReinitializeMenu(4u);
        }
    }

    return true;
}

static int32_t menuResult = MENU_STATE_RUNNING;
static uint32_t shiftState = 0;
static int32_t activeLevelState = 0;

void Game_NotifyHostQuit(void)
{
    g_host_quit_requested = true;
    /* Break Game_RunActiveLevel's inner loop if a city is currently loaded. */
    Game_SetLevelExit(0);
}

static void Menu_PaceFrame(void)
{
    if (g_host_quit_requested)
        return;

    Platform_WaitFrameTicks(3u);
}

bool Game_FrameTick(double delta_time_sec)
{
    (void)delta_time_sec;

    if (g_host_quit_requested)
        return false;

    Input_ClearAll();

    if (!g_bMultiplayerOrCmdMode)
    {
        shiftState = 0;
        do
        {
            int32_t keyPress;
            uint32_t navFlags;

            keyPress = Input_GetNextKeyPress();
            AtgGamepad_PumpMenu();
            if (keyPress == 0)
                keyPress = AtgGamepad_TakeMenuKey();
            navFlags = ProcessMenuInputKey(keyPress, &shiftState);

            AtgMenu_NoteKey(keyPress);
            menuResult = Menu_TickLifecycle(navFlags);
            Menu_PaceFrame();
        } while (menuResult == MENU_STATE_RUNNING && !g_host_quit_requested && !Campaign_RestartRequested());

        Menu_DisposeSurfaceResources();
    }

    /* Return to main's shutdown/relaunch path before starting any mission.
       This menu has its own loop, so main cannot observe the request earlier. */
    if (menuResult == MENU_STATE_QUIT || g_host_quit_requested || Campaign_RestartRequested())
    {
        return false;
    }

    // Active Level Execution Loop
    do
    {
        /* WinMain 004273C8: SP launch returns 1, not PLAY(2)/RESTART(3).
           That path sets g_GamePlayerCount = 1 so weapon cheats apply. */
        if (menuResult != MENU_STATE_PLAY && menuResult != MENU_STATE_RESTART)
        {
            Game_ChangeDirectplayState();
            NetPlayer_InitializeSessionState();
        }
        if (menuResult == MENU_STATE_RESTART)
        {
            Mission_LoadCurrent();
        }

        AtgPauseMap_Reset();
        activeLevelState = Game_RunActiveLevel();
        AtgPauseMap_Reset();
        /* Game_RunActiveLevel ends in Gfx_FreeLevelGraphics. The software
           banks are gone; drop the uploaded copies before the next city. */
        Hw_ReleaseLevelTextures();
    } while (activeLevelState == 3 && !g_host_quit_requested); // Level retry/restart state

    if (g_host_quit_requested)
        return false;

    // Handle Menu Transitions based on level exit status
    if (!g_bMultiplayerOrCmdMode)
    {
        if (activeLevelState == 4)
        {
            Startup_ReinitializeMenu(0x11u);
        }
        else if (activeLevelState == 5)
        {
            Startup_ReinitializeMenu(0x14u);
        }
        else if (g_AllowReplayInterruption)
        {
            g_AllowReplayInterruption = 0;
            g_bReplayPlaybackRequested = 0;
            Startup_ReinitializeMenu(7u);
        }
        else
        {
            Startup_ReinitializeMenu(1u);
        }
    }

    if (g_bMultiplayerOrCmdMode == 1 && activeLevelState != 3)
    {
        menuResult = MENU_STATE_QUIT;
    }

    return (menuResult != MENU_STATE_QUIT);
}

void Game_Shutdown(void)
{

    ErrorHandling_SetStateDisabled();

    Shutdown_DisposeFonts();

    Mission_FreeRawDataBuffer();

    Gfx_FreeLevelGraphics();

    Free_AllocatedMapData();

    //Audio_ReleaseTimer();

    Shutdown_Network();

    //Audio_ShutdownCDVolume();
    //Audio_ShutdownSfx();
    //Audio_DestroyStreamBuffer();

    Fonts_ShutdownJapanese();

    Replay_ShutdownAndWrite();
    Text_ShutdownFreeTextResources();

    MglSdl_Shutdown();
}
