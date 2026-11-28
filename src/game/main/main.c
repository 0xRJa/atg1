#include <windows.h>
#include <new.h>
#include "globals.h"
#include "compat_stdint.h"
#include "system.h"
#include "gmath.h"
#include "menu.h"
#include "text.h"
#include "../language.h"
#include "sound.h"
#include "map.h"
#include "scriptparse.h"
#include "input.h"
#include "game.h"
#include "network.h"
#include "netplayer.h"
#include "player.h"
#include "hud.h"
#include "graphics.h"
#include "nav.h"
#include "platform/mglimpl.h"
#include "platform/audio.h"
#include "../audiotimer.h"
#include "platform/cdaudio.h"
#include "platform/video.h"
#include "../registry.h"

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

// Menu Return States
#define MENU_STATE_RUNNING 0
#define MENU_STATE_PLAY    2
#define MENU_STATE_RESTART 3
#define MENU_STATE_QUIT    4

const uint8_t g_HardwareScancodeLookupTable[84] = {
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

HANDLE g_hAppInstanceMutex; // idb
CHAR s_GameWindowTitle[] = "Grand Theft Auto"; // idb

char* s_FileReplayName = "replay.rep";

char s_DefaultPlayerName[7] = "Player";

//----- (00427570) --------------------------------------------------------
void Mem_OutOfMemoryCallback(uint32_t param_1)
{
    if (param_1)
        sys_FatalEngineError(ERR_OUT_OF_MEMORY, 474, param_1);
}

// Helper to translate keyboard scancodes into menu action bitmasks
static uint32_t ProcessMenuInputKey(int keyPress, uint32_t* pShiftState)
{
    uint32_t navFlags = 0;

    switch (keyPress)
    {
    case 1:   // Escape
        navFlags = MENU_NAV_ESCAPE;
        break;
    case 14:  // Backspace
    case 83:  // Delete
    case 339: // ESC / Secondary Back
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

//----- (00427160) --------------------------------------------------------
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    int32_t menuResult = MENU_STATE_RUNNING;
    uint32_t shiftState = 0;
    int32_t activeLevelState = 0;

    _set_new_handler(Mem_OutOfMemoryCallback);

    g_hAppInstanceMutex = CreateMutexA(NULL, TRUE, s_GameWindowTitle);
    if (GetLastError() == ERROR_ALREADY_EXISTS)
    {
        return 0;
    }

    Game_InitMGL(&hInstance);

    ZeroFileHandlingStates();

    SetDebugOptions(
        1, 0, 1, 1, 0, 1, 1, 1, 1, 1,
        0, 0, 1, 0, 1, 0, 0, 0, 1, 0,
        0, 0, 1, 1, 0, 0, 0, 0, 0, 0,
        0, 0, 1, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0
    );

    SetStringGlobalsZero();
    Map_SetGlobalMissionString(0, 2u);

    Game_OverrideCurrentMissionId(0);

    Replay_ResolveDataFilePath(s_FileReplayName);

    WindowsLoadRegistrySettings();

    InitLanguageSettings();

    Math_InitTrigTables();

    Input_ClearAll();

    Startup_SetupDirectplayGlobals();

    Input_JoystickInitializeSystem();

    Audio_ProbeCDRomCapabilities();

    if (g_bMultiplayerOrCmdMode)
    {
        MenuLanguage_Initialize();
    }
    else
    {
        UI_LoadOrCreatePlayerSettings();
    }

    Text_LoadDistrictDirectionPrefixes();

    Player_SelectCharacter(0, s_DefaultPlayerName, 0);

    if (g_bMultiplayerOrCmdMode)
    {
        Font_InitJapaneseFontIfEnabled();
    }
    else
    {
        Video_PlayIntroMovie();
        Startup_ReinitializeMenu(4u);
    }

    do
    {
        Input_ClearAll();

        if (!g_bMultiplayerOrCmdMode)
        {
            shiftState = 0;
            do
            {
                int32_t keyPress = Input_GetNextKeyPress();
                uint32_t navFlags = ProcessMenuInputKey(keyPress, &shiftState);
                menuResult = Menu_TickLifecycle(navFlags);
            } while (menuResult == MENU_STATE_RUNNING);

            Menu_DisposeSurfaceResources();
        }

        if (menuResult == MENU_STATE_QUIT)
        {
            break;
        }

        // Active Level Execution Loop
        do
        {
            /* WinMain 004273C8: SP launch returns 1, not PLAY(2)/RESTART(3). */
            if (menuResult != MENU_STATE_PLAY && menuResult != MENU_STATE_RESTART)
            {
                Game_ChangeDirectplayState();
                NetPlayer_InitializeSessionState();
            }
            if (menuResult == MENU_STATE_RESTART)
            {
                Mission_LoadCurrent();
            }

            activeLevelState = Game_RunActiveLevel();
        } while (activeLevelState == 3); // Level retry/restart state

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

    } while (menuResult != MENU_STATE_QUIT);

    ErrorHandling_SetStateDisabled();

    Shutdown_DisposeFonts();

    Mission_FreeRawDataBuffer();

    Gfx_FreeLevelGraphics();

    Free_AllocatedMapData();

    Audio_ReleaseTimer();

    Shutdown_Network();

    Audio_ShutdownCDVolume();
    Audio_ShutdownSfx();
    Audio_DestroyStreamBuffer();

    Fonts_ShutdownJapanese();

    Replay_ShutdownAndWrite();
    Text_ShutdownFreeTextResources();
    ReleaseMutex(g_hAppInstanceMutex);
    Text_ShutdownFreeTextResources();

    Gfx_ShutdownApplication();

    return 0;
}

//----- (00427110) --------------------------------------------------------
void FreeAllResources()
{
    Shutdown_DisposeFonts();
    Mission_FreeRawDataBuffer();
    Gfx_FreeLevelGraphics();
    Free_AllocatedMapData();
    Audio_ReleaseTimer();
    Shutdown_Network();
    Audio_ShutdownCDVolume();
    Audio_ShutdownSfx();
    Audio_DestroyStreamBuffer();
    Fonts_ShutdownJapanese();
    Replay_ShutdownAndWrite();
    Text_ShutdownFreeTextResources();
    ReleaseMutex(g_hAppInstanceMutex);
}
