#include "globals.h"
#include "game.h"
#ifdef ATG_ENHANCEMENTS
#include "debuglog.h"
#endif
#include <time.h>
#include "platform/cdaudio.h"
#include "audiotimer.h"
#include "platform/mglimpl.h"
#include "input.h"
#include "netplayer.h"
#include "scriptparse.h"
#include "graphics.h"
#include "sound.h"
#include "player.h"
#include "network.h"
#include "pathing.h"
#include "config.h"

/* Defined in game.c. */
extern int g_LevelExitStatus;

// Definition (Allocates bytes in memory)
volatile uint32_t g_EngineTickCounter = 0;

int32_t g_GamePlayerCount;
int32_t g_LocalPlayerId;
int32_t g_ActiveNetworkPlayerCount;

int g_MissionEndStatus;

int g_RenderDynamicEntitiesFx;

int g_IsDeveloperGameModeActive;
char g_Cheat_AllWeaponsActive;
char g_Cheat_NoPoliceActive;
char g_Cheat_InfiniteLivesActive;
char g_Cheat_AllItemsBundle;
char g_Cheat_InstantMaxPoints;

char g_Cheat_TenTimesScore;
int g_TrafficDebugLoggingEnabled;
int g_DebugOptionTogglePolice;

int g_bIsAudioEnabled;

uint8_t* g_VisibleScreenBuffer;
uint16_t* g_FontRenderCurrentConvertedPalette;
uint8_t g_BytesPerPixel;
uint8_t* g_ActiveColorPalettePtr;
int32_t g_ScreenWidthPitch;

// todo: original game has 1700; sized for high-res offscreen interpolators
uint8_t* g_ScanlineBufferTable[SCANLINE_TABLE_SIZE];

int32_t g_RenderColorDepth;
int g_MglStrideBytes;
int16_t g_ModelToCarInfoLookup[100];
int g_CurrentBitDepth;
uint32_t g_CurrentFrameTick;
int g_ControlKeyMappings[10];
uint32_t g_SystemLanguageID; // idb
char s_LanguageCharBuffer[2];

char G_FontRenderMask;
char g_IsFrameRateGovernorActive;
char g_szStringScratchpad[512];

int g_SrcShift_Red;
int g_SrcShift_Green;
int g_SrcShift_Blue;
int g_DstShift_Red;
int g_DstShift_Green;
int g_DstShift_Blue;

int g_Cache_SrcShift_Red;
int g_Cache_SrcShift_Green;
int g_Cache_SrcShift_Blue;
int g_Cache_DstShift_Red;
int g_Cache_DstShift_Green;
int g_Cache_DstShift_Blue;

int g_bMultiplayerOrCmdMode;
int g_MultiplayerSplitScreen;
int g_LevelPursuitEngineEnabled;
int g_HideHUDToggle;
int g_RenderMapEnabled;
int g_CinematicMovieMode;
int g_RenderSpritesEnabled;
int g_IsFrameTimesRunning;
int g_bReplayPlaybackRequested;
int g_IsDemoAttractModeActive;
int g_TickGameObjectsEnabled;
int g_DirectPlayEnabled;
int g_Debug_Unused26; // weak
int g_IsCameraFrozen;
int g_bIsAudioMixerClockActive;
char g_IsScriptCacheDirty;
char g_ShowWantedDebugPoints;
char g_bShowVehicleDebugOverlay;
char g_RenderOverlayToggle;
char g_bDemoTimerOverride;
char g_IsDemoTimeLimitActive;

int g_CheckForGameCD = 1;

char s_ConfigIniFile[11] = "config.ini";
uint32_t g_PlayerCommandBuffers[4];
clock_t g_PreviousFrameClock;
int g_AccumulatedClockTicks;
int g_FrameBenchmarkCounter;
int g_PlaysAudioSamples = 0;

//----- (0045CCC0) --------------------------------------------------------
void Menu_UpdateAudioContext()
{
    if (g_bIsAudioEnabled)
    {
        switch (g_PlaysAudioSamples)
        {
        case 1: Audio_ProcessSimulation(); break;
        case 2: Audio_CDAndStreamingPoll(); break;
        }
    }
}

//----- (0045CCF0) --------------------------------------------------------
void Audio_StartLevelPlaySoundIfConditions()
{
    if (g_bIsAudioEnabled)
    {
        if (g_PlaysAudioSamples == 2)
            Audio_StartLevelPlaySound(0);
        Audio_BootSubsystem();
        g_PlaysAudioSamples = 1;
    }
}

//----- (0045CD20) --------------------------------------------------------
void Audio_ResetAndInitialize()
{
    if (g_bIsAudioEnabled)
    {
        if (g_PlaysAudioSamples == 1)
            Audio_ShutdownCurrent();
        Audio_InitializeGameplay();
        g_PlaysAudioSamples = 2;
    }
}

//----- (0045CD50) --------------------------------------------------------
void Audio_ShutdownSfx()
{
    if (g_bIsAudioEnabled)
    {
        switch (g_PlaysAudioSamples)
        {
        case 1: Audio_ShutdownCurrent(); break;
        case 2: Audio_StartLevelPlaySound(1); break;
        }
    }
}

/* Original debug-option storage; meanings are not yet identified. */
int32_t dword_6552A8;
int32_t dword_65506C;
int32_t dword_6552AC;
int32_t dword_655068;
int32_t dword_65529C;
int32_t dword_6552C8;
int32_t dword_6552EC;
int32_t dword_655040;
int32_t dword_655064;
int32_t dword_655294;
int32_t dword_655300;
int32_t dword_655050;

//----- (0045CD80) --------------------------------------------------------
void SetDebugOptions(
    int32_t cinematicMovieMode,
    int32_t param_2,
    int32_t multiplayerSplitScreen,
    int32_t isAudioEnabled,
    int32_t param_5,
    int32_t enablePursuit,
    int32_t param_7,
    int32_t param_8,
    int32_t togglePolice,
    int32_t param_10,
    int32_t param_11,
    int32_t param_12,
    int32_t renderMapEnabled,
    int32_t multiplayerOrCmdMode,
    int32_t param_15,
    int32_t param_16,
    int32_t param_17,
    int32_t param_18,
    int32_t param_19,
    int32_t param_20,
    int32_t param_21,
    int32_t param_22,
    int32_t param_23,
    int32_t param_24,
    int32_t param_25,
    int32_t param_26,
    int32_t param_27,
    int32_t param_28,
    int32_t param_29,
    int32_t param_30,
    int32_t param_31,
    int32_t param_32,
    uint8_t param_33,
    uint8_t param_34,
    uint8_t param_35,
    uint8_t param_36,
    uint8_t param_37,
    uint8_t param_38,
    uint8_t param_39,
    uint8_t param_40,
    uint8_t param_41,
    uint8_t param_42,
    uint8_t param_43)
{
    g_bIsAudioEnabled = isAudioEnabled;
    g_DebugOptionTogglePolice = togglePolice;
    g_MultiplayerSplitScreen = multiplayerSplitScreen;
    g_HideHUDToggle = param_12;
    g_LevelPursuitEngineEnabled = enablePursuit;
    g_bMultiplayerOrCmdMode = multiplayerOrCmdMode;
    g_RenderMapEnabled = renderMapEnabled;
    dword_6552A8 = param_15;
    dword_65506C = param_2;
    g_CinematicMovieMode = cinematicMovieMode;
    g_RenderSpritesEnabled = param_8;
    g_IsFrameTimesRunning = param_5;
    dword_6552AC = param_11;
    dword_655068 = param_10;
    g_RenderDynamicEntitiesFx = param_7;
    g_bReplayPlaybackRequested = param_16;
    dword_65529C = param_17;
    dword_6552C8 = param_18;
    dword_6552EC = param_19;
    g_TrafficDebugLoggingEnabled = param_20;
    g_IsDemoAttractModeActive = param_21;
    dword_655040 = param_22;
    g_TickGameObjectsEnabled = param_23;
    g_DirectPlayEnabled = param_24;
    g_Debug_Unused26 = param_26;
    dword_655064 = param_27;
    dword_655294 = param_28;
    g_IsCameraFrozen = param_29;
    g_bIsAudioMixerClockActive = param_30;
    g_IsDeveloperGameModeActive = param_25;
    dword_655300 = param_31;
    dword_655050 = param_32;
    g_RenderOverlayToggle = param_33;
    g_bShowVehicleDebugOverlay = param_34;
    g_Cheat_NoPoliceActive = param_35;
    g_Cheat_InfiniteLivesActive = param_36;
    g_IsScriptCacheDirty = param_37;
    g_ShowWantedDebugPoints = param_38;
    g_Cheat_TenTimesScore = param_39;
    g_Cheat_InstantMaxPoints = param_40;
    g_Cheat_AllItemsBundle = param_41;
    g_IsDemoTimeLimitActive = param_42;
    g_bDemoTimerOverride = param_43;
}
//----- (0045CF50) --------------------------------------------------------
int32_t Game_RunActiveLevel()
{
    int32_t i; // esi
    uint32_t v1; // edi
    uint32_t CommandActionId; // eax
    uint8_t pDisplayMode; // [esp+Bh] [ebp-1h] BYREF

    g_IsFrameRateGovernorActive = 1;

    Game_SetActiveMissionZero();

    Mission_LoadCurrent();

    Map_LoadAndProcessGrid();

    Gfx_LoadStyleForCurrentMap();
    Game_InitializeLevelRuntimeState();

    Config_ParseIniFile(s_ConfigIniFile);

    if (NetPlayer_BeginSyncronizeStageIfNetworkGame())
    {
        pDisplayMode = Video_GetCurrentDisplayModeIdx();
        Video_SetDisplayMode(&pDisplayMode);

        Graphics_PaletteConvertAndReload();
        g_AccumulatedClockTicks = 0;
        g_FrameBenchmarkCounter = 0;

        Audio_InitializeTimerLoop();

        do
        {
            if (g_IsFrameTimesRunning)
                g_PreviousFrameClock = clock();

            Gfx_SyncFramePresentation();

            g_PlayerCommandBuffers[g_LocalPlayerId] = Input_TickReplayManager();
            Net_SyncSessionHeartbeat(g_PlayerCommandBuffers);
            Audio_WaitMixerTick(3u);

            for (i = PlayerList_GetFirstId(); i >= 0; i = PlayerList_GetNextId(i))
            {
                Game_SetActiveProcessingPlayer(i);

                v1 = g_PlayerCommandBuffers[i];
                if (v1)
                {
#ifdef ATG_ENHANCEMENTS
                    if (g_DebugInfoLog)
                        printf("[Game Loop] Player %d Command Buffer: 0x%08X\n", i, v1);
#endif

                    Input_ProcessCommandBuffer(g_PlayerCommandBuffers[i]);

                    CommandActionId = Input_GetCommandActionId(v1);
                    if (CommandActionId)
                        Player_DispatchCommand(CommandActionId);
                }

                Player_UpdatePhysicsMomentum(i);
            }

            Game_ProcessLogic();
            Game_Draw();

            if (g_bIsAudioEnabled)
            {
                switch (g_PlaysAudioSamples)
                {
                case 1:
                    Audio_ProcessSimulation();
                    break;
                case 2:
                    Audio_CDAndStreamingPoll();
                    break;
                }
            }

            if (g_IsFrameTimesRunning)
            {
                ++g_FrameBenchmarkCounter;
                g_AccumulatedClockTicks += clock() - g_PreviousFrameClock;
                if (g_FrameBenchmarkCounter == 100)
                {
                    g_AccumulatedClockTicks = 0;
                    g_FrameBenchmarkCounter = 0;
                }
            }
        } while (!g_LevelExitStatus);

        Gfx_FramePresent();
        Audio_ReleaseTimer();
        Game_LevelStopAndFreeMemory();
        DirectPlay_DisposeIfNetGame();
    }
    else
    {
        Game_LevelStopAndFreeMemory();
        DirectPlay_DisposeIfNetGame();
        g_LevelExitStatus = 4;
    }

    Game_ChangeDirectplayState();
    Mission_FreeRawDataBuffer();
    Gfx_FreeLevelGraphics();
    Free_AllocatedMapData();

    if (g_bIsAudioEnabled)
    {
        Audio_StopRedbook();
        Audio_EnsureMusicInitialized();
    }

    return g_LevelExitStatus;
}

