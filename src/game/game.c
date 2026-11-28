#include "game.h"
#include "system.h"
#include "globals.h"

#ifdef ATG_ENHANCEMENTS
#include "debuglog.h"
#endif

#include <time.h>

#include "platform/netlobby.h"
#include "platform/cdaudio.h"
#include "platform/audio.h"
#include "platform/mglimpl.h"

#include "gmath.h"
#include "asmutil.h"
#include "thunks.h"
#include "input.h"
#include "netplayer.h"
#include "scriptparse.h"
#include "graphics.h"
#include "styleanim.h"
#include "map.h"
#include "sound.h"
#include "player.h"
#include "network.h"
#include "script.h"
#include "hud.h"
#include "alarms.h"
#include "nav.h"
#include "text.h"
#include "language.h"
#include "hunt.h"
#include "ped.h"
#include "fx.h"
#include "collision.h"
#include "vehicle.h"
#include "traffic.h"
#include "junction.h"
#include "scriptobj.h"
#include "prop.h"
#include "pursuit.h"
#include "projectile.h"
#include "triggers.h"
#include "animface.h"
#include "train.h"
#include "renderstate.h"
#include "spritequeue.h"
#include "pathing.h"
#include "files.h"

int g_FrameSkipMode;
int g_RenderTickCounter;
int g_PauseMenuState;

int g_GameplayFreezeTimer;
char g_DebugFrameStepRequested;

int g_LevelExitStatus;

//----- (0042EAE0) --------------------------------------------------------
void Game_EnableDebugFrameStep()
{
    if (g_GameplayFreezeTimer || g_PauseMenuState == 2)
        g_DebugFrameStepRequested = 1;
}

//----- (0042EB00) --------------------------------------------------------
void Game_SetFreezeIfSinglePlayer(int freezeTimer)
{
    if (g_GamePlayerCount == 1)
        g_GameplayFreezeTimer = freezeTimer;
}

//----- (0042EB20) --------------------------------------------------------
bool Game_IsFreezeTimerActive()
{
    return g_GameplayFreezeTimer != 0;
}

//----- (0042EB30) --------------------------------------------------------
bool Game_CheckPauseMenuState()
{
    return g_PauseMenuState == 2;
}

//----- (0042EB40) --------------------------------------------------------
void Game_SetLevelExit(int missionStatus)
{
    g_LevelExitStatus = 1;
    g_MissionEndStatus = missionStatus;
}

//----- (0042EB60) --------------------------------------------------------
void Replay_SetExitLevel()
{
    g_LevelExitStatus = 2;
    g_MissionEndStatus = 7;
}

/* Original out-of-line audio cleanup at 00458D90 (an IDA function chunk). */
static void Audio_StopAll(void)
{
    if (g_bAudioSubsystemBooted)
    {
        Audio_EndAllVoiceSamples();
        Audio_EndAllSpecialSamples();
        Audio_CD_StopWithPlaybackBookmark();
        Audio_StopOneShot();
        Audio_EndHSampleCityAmbient();
    }
}

//----- (0042EC80) --------------------------------------------------------
void Game_LevelStopAndFreeMemory()
{
    Replay_StopRecordingAndSave();
    Shutdown_DisposeFonts();
    Audio_StopAll();
}
// 7875F8: using guessed type int __stdcall AIL_end_sample(_DWORD);

//----- (0042EC90) --------------------------------------------------------
void Game_ProcessLogic()
{
    int32_t ActiveProcessingPlayer; // eax
    PlayerControlState* ControlStateBuffer; // eax
    uint8_t v2; // al
    uint8_t v3; // al
    uint8_t v4; // al
    uint8_t updated; // al

    if (g_IsDeveloperGameModeActive)
    {
        ActiveProcessingPlayer = Game_GetActiveProcessingPlayer();
        ControlStateBuffer = Player_GetControlStateBuffer(ActiveProcessingPlayer);
        if ((ControlStateBuffer->xAxis
            || ControlStateBuffer->yAxis
            || ControlStateBuffer->action
            || ControlStateBuffer->secondary)
            && (g_GameplayFreezeTimer || g_PauseMenuState == 2))
        {
            g_DebugFrameStepRequested = 1;
        }
    }

    if (g_RenderSpritesEnabled)
        j_Sprite_ResetRenderQueue();

    if (!g_GameplayFreezeTimer)
    {
        switch (g_PauseMenuState)
        {
        case 0:
            if (g_IsDemoTimeLimitActive)
            {
                // Retail uses an unsigned tick comparison and unsigned division.
                if (g_EngineTickCounter > 10000u)
                {
                    g_LevelExitStatus = 1;
                    g_MissionEndStatus = 11;
                }
                else
                {
                    sprintf(g_szStringScratchpad, "%d", (10000u - g_EngineTickCounter) / 25u);
                    HUD_DismissNotificationByType(0xB4u);
                    HUD_PrintTextMessage(g_szStringScratchpad, 0xB4u);
                }
            }
            Level_AnimateMapStyleTextures();
            Alarm_DispatchActiveFrameAlarms();

            if (g_MultiplayerSplitScreen)
            {
                Traffic_ManagerTick();
                Script_UpdateAnimatedMoverPlatform();
            }
            if (g_CinematicMovieMode)
                j_AI_TickWorldEntities();

            if (g_RenderDynamicEntitiesFx)
            {
                v2 = Level_TickRailwaySubsystem();
                if (v2 != 20)
                    sys_FatalEngineError(ERR_PUBLIC_TRANSPORT_ERROR, 381, v2);

                v3 = Traffic_UpdateJunctionSignals();
                if (v3 != 20)
                    sys_FatalEngineError(ERR_TRAFFIC_LIGHTS_ERROR, 381, v3);

                TickTrafficJunctionTimers();
            }

            if (g_TickGameObjectsEnabled)
                World_TickGameObjects();

            if (g_LevelPursuitEngineEnabled)
                Level_ManagerSubsystemTick();

            FX_TickPool();

            Animation_UpdateAnimatedPortraits();

            ScriptSystem_UpdateScheduler();
            HUD_ProcessFrameUpdates();

            Game_IncrementCurrentFrameTick();
            PlayerManager_UpdateSystems();

            Camera_UpdateTrackingLoop(-1000);
            Camera_UpdateLayerRenderBounds();

            g_PauseMenuState = 2;

            Gfx_UpdateCameraState();
            return;
        case 1:
            if (g_IsDemoTimeLimitActive)
            {
                // Retail uses an unsigned tick comparison and unsigned division.
                if (g_EngineTickCounter > 10000u)
                {
                    g_LevelExitStatus = 1;
                    g_MissionEndStatus = 11;
                }
                else
                {
                    sprintf(g_szStringScratchpad, "%d", (10000u - g_EngineTickCounter) / 25u);
                    HUD_DismissNotificationByType(0xB4u);
                    HUD_PrintTextMessage(g_szStringScratchpad, 0xB4u);
                }
            }

            Level_AnimateMapStyleTextures();
            Alarm_DispatchActiveFrameAlarms();

            if (g_MultiplayerSplitScreen)
            {
                Traffic_ManagerTick();
                Script_UpdateAnimatedMoverPlatform();
            }

            if (g_CinematicMovieMode)
                j_AI_TickWorldEntities();

            if (g_RenderDynamicEntitiesFx)
            {
                v4 = Level_TickRailwaySubsystem();
                if (v4 != 20)
                    sys_FatalEngineError(ERR_PUBLIC_TRANSPORT_ERROR, 381, v4);

                updated = Traffic_UpdateJunctionSignals();
                if (updated != 20)
                    sys_FatalEngineError(ERR_TRAFFIC_LIGHTS_ERROR, 381, updated);

                TickTrafficJunctionTimers();
            }

            if (g_TickGameObjectsEnabled)
                World_TickGameObjects();
            if (g_LevelPursuitEngineEnabled)
                Level_ManagerSubsystemTick();

            FX_TickPool();

            Animation_UpdateAnimatedPortraits();

            ScriptSystem_UpdateScheduler();
            HUD_ProcessFrameUpdates();
            Game_IncrementCurrentFrameTick();
            PlayerManager_UpdateSystems();
            Camera_UpdateTrackingLoop(-1000);
            Camera_UpdateLayerRenderBounds();
            Gfx_UpdateCameraState();
            return;
        default:
            if (g_DebugFrameStepRequested)
            {
                g_DebugFrameStepRequested = 0;
                Camera_UpdateTrackingLoop(-1000);
                Camera_UpdateLayerRenderBounds();
                Gfx_UpdateCameraState();
                return;
            }
            goto updateCamera;
        }
    }
    if (g_GameplayFreezeTimer > 0)
    {
        --g_GameplayFreezeTimer;
        HUD_TickSubtitleTimer();
        Level_AnimateMapStyleTextures();
    }
updateCamera:
    Gfx_UpdateCameraState();
}

#ifndef ATG_ENHANCEMENTS

//----- (0042EFE0) --------------------------------------------------------
void Game_Draw()
{
    switch (g_FrameSkipMode)
    {
    case 0:
        if (g_RenderSpritesEnabled)
            World_QuerySpatialSector();
        World_TileSectorBatchAndDraw();
        Game_DrawHUD();
        break;
    case 1:
        if (!g_RenderTickCounter--)
        {
            if (g_RenderSpritesEnabled)
                World_QuerySpatialSector();
            World_TileSectorBatchAndDraw();
            Game_DrawHUD();
            g_RenderTickCounter = 4;
        }
        break;
    }
}

#endif

//----- (0042F040) --------------------------------------------------------
void Gfx_SyncFramePresentation()
{
    switch (g_FrameSkipMode)
    {
    case 0:
        Gfx_FramePresent();
        break;
    case 1:
        if (g_RenderTickCounter == 4)
            Gfx_FramePresent();
        break;
    }
}

//----- (0042F070) --------------------------------------------------------
int32_t Player_DispatchCommand(int32_t rawScancode)
{
    PlayerControlState* control;

    control = Player_GetControlStateBuffer(Game_GetActiveProcessingPlayer());
    if (!Chat_InterceptKeyboardInput(rawScancode))
    {
        switch (rawScancode)
        {
        case 1:
            if (ActivePlayer_IsMenuOverlayOpen())
            {
                UI_ToggleVideoOptionsMenu();
            }
            else if (Player_IsActiveProcessingLocalPlayer())
            {
                if (Game_IsReplaySystemMode1())
                {
                    g_LevelExitStatus = 2;
                    g_MissionEndStatus = 7;
                }
                else
                {
                    UI_ToggleQuitConfirmation();
                }
            }
            break;
        case 26:
            if (g_IsDeveloperGameModeActive)
                control->xAxis = -1;
            break;
        case 27:
            if (g_IsDeveloperGameModeActive)
                control->xAxis = 1;
            break;
        case 37:
            if (g_IsDeveloperGameModeActive)
                control->yAxis = -1;
            break;
        case 38:
            if (g_IsDeveloperGameModeActive)
                control->yAxis = 1;
            break;
        case 46:
            if (g_IsDeveloperGameModeActive && Player_IsActiveProcessingLocalPlayer())
                Debug_ToggleVehicleOverlay();
            break;
        case '7':
            if (g_IsDeveloperGameModeActive || (g_Cheat_AllWeaponsActive && g_GamePlayerCount == 1))
            {
                Player_AddWeaponAmmo(Game_GetActiveProcessingPlayer(), 4, 99);
                Player_AddWeaponAmmo(Game_GetActiveProcessingPlayer(), 3, 99);
                Player_AddWeaponAmmo(Game_GetActiveProcessingPlayer(), 2, 99);
                Player_AddWeaponAmmo(Game_GetActiveProcessingPlayer(), 1, 99);
            }
            break;
        case '8':
            if (g_IsDeveloperGameModeActive)
            {
                g_FrameSkipMode = 1;
                g_RenderTickCounter = 4;
            }
            break;
        case ';':
            HUD_SetupChatPromptLine(1);
            break;
        case '<':
            HUD_SetupChatPromptLine(2);
            break;
        case '=':
            HUD_SetupChatPromptLine(3);
            break;
        case '>':
            HUD_SetupChatPromptLine(-1);
            break;
        case '?':
            /* Retail calls the 5-byte jump thunk at 00458260 (IDA: j_Audio_UpdateMusicLifecycle). */
            if (Player_IsActiveProcessingLocalPlayer())
                j_Audio_UpdateMusicLifecycle();
            break;
        case '@':
            if (g_ActiveNetworkPlayerCount == 1)
            {
                if (g_PauseMenuState == 1)
                {
                    HUD_ShowMissionTelemetry();
                    g_PauseMenuState = 2;
                    Audio_SuspendGameplayAudio();
                }
                else
                {
                    HUD_HideMissionTelemetry();
                    g_PauseMenuState = 1;
                    Audio_ResumeGameplayAudio();
                }
            }
            break;
        case 'A':
            if (Player_IsActiveProcessingLocalPlayer())
                HUD_CommitPendingEvictionSlot();
            break;
        case 'B':
            if (g_ActiveNetworkPlayerCount == 1)
            {
                if (g_IsFrameRateGovernorActive)
                {
                    g_IsFrameRateGovernorActive = 0;
                    HUD_DismissNotificationByType(0xCA);
                    HUD_PrintTextMessage(GetLanguageTextString("speed-limit-off"), 0xCA);
                }
                else
                {
                    g_IsFrameRateGovernorActive = 1;
                    HUD_DismissNotificationByType(0xCA);
                    HUD_PrintTextMessage(GetLanguageTextString("speed-limit-on"), 0xCA);
                }
            }
            break;
        case 'C':
            if (Player_IsActiveProcessingLocalPlayer())
                HUD_ForceBannerUpdateTrue();
            break;
        case 'D':
            if (Player_IsActiveProcessingLocalPlayer())
                HUD_TriggerDispatchNotificationFromGlobals();
            break;
        case 'H':
            if (g_IsDeveloperGameModeActive)
                control->secondary = -1;
            break;
        case 'K':
            if (g_IsDeveloperGameModeActive)
                control->action = -1;
            break;
        case 'M':
            if (g_IsDeveloperGameModeActive)
                control->action = 1;
            break;
        case 'N':
            if (g_IsDeveloperGameModeActive)
                g_PauseMenuState = 0;
            break;
        case 'P':
            if (g_IsDeveloperGameModeActive)
                control->secondary = 1;
            break;
        case 'W':
            UI_ToggleVideoOptionsMenu();
            break;
        case 'X':
            if (g_IsDeveloperGameModeActive)
            {
                HUD_PrintTextMessage(GetLanguageTextString("reload"), 1);
                g_LevelExitStatus = 3;
                g_MissionEndStatus = 0;
            }
            break;
        case 154:
            if (g_IsDeveloperGameModeActive && control->xAxis < 0)
                control->xAxis = 0;
            break;
        case 155:
            if (g_IsDeveloperGameModeActive && control->xAxis > 0)
                control->xAxis = 0;
            break;
        case 165:
            if (g_IsDeveloperGameModeActive && control->yAxis < 0)
                control->yAxis = 0;
            break;
        case 166:
            if (g_IsDeveloperGameModeActive && control->yAxis > 0)
                control->yAxis = 0;
            break;
        case 184:
            if (g_IsDeveloperGameModeActive)
                g_FrameSkipMode = 0;
            break;
        case 200:
            if (g_IsDeveloperGameModeActive && control->secondary < 0)
                control->secondary = 0;
            break;
        case 203:
            if (g_IsDeveloperGameModeActive && control->action < 0)
                control->action = 0;
            break;
        case 205:
            if (g_IsDeveloperGameModeActive && control->action > 0)
                control->action = 0;
            break;
        case 208:
            if (g_IsDeveloperGameModeActive && control->secondary > 0)
                control->secondary = 0;
            break;
        case 327:
            if (g_IsDeveloperGameModeActive)
            {
                Camera_ResetToPlayer(Game_GetActiveProcessingPlayer());
                if (g_GameplayFreezeTimer || g_PauseMenuState == 2)
                    g_DebugFrameStepRequested = 1;
            }
            break;
        default:
            return 0;
        }
    }
    return 1;
}

//----- (0042F7D0) --------------------------------------------------------
void Input_ClearAll()
{
    InputQueue_FlushEventQueue(0xFFFF);
}

//----- (0042F7E0) --------------------------------------------------------
int32_t Input_GetNextKeyPress()
{
    int32_t result; // eax
    InputEvent outEvent; // [esp+Ch] [ebp-24h] BYREF

    do
        InputQueue_GetNextEvent(&outEvent, 0xFFFF);
    while (outEvent.eventType != 1 && outEvent.eventType != 4 && outEvent.eventType);
    if (outEvent.eventType)
    {
        result = BYTE1(outEvent.inputData);
        switch (BYTE1(outEvent.inputData))
        {
        case 'G':
        case 'H':
        case 'I':
        case 'K':
        case 'M':
        case 'O':
        case 'P':
        case 'Q':
        case 'R':
        case 'S':
            if (!LOBYTE(outEvent.inputData))
                result = BYTE1(outEvent.inputData) + 256;
            break;
        default:
            break;
        }
        if (outEvent.eventType == 4)
            result += 128;

#ifdef ATG_ENHANCEMENTS
        if (g_DebugInfoLog && result != 0) {
            printf("[Input_GetNextKeyPress] Resolved Key Code: %d (0x%03X) [type: %d]\n",
                result, result, outEvent.eventType);
        }
#endif

        return result;
    }
    return 0;
}

//----- (0042EB80) --------------------------------------------------------
void Game_InitializeLevelRuntimeState()
{
    int32_t CurrentStyleIdForCity; // eax

    SetPlayerSystemNotInitialized();
    Audio_StartLevelPlaySoundIfConditions();
    Alarm_InitializeSubsystem();
    Engine_ResetInputBuffers();

    g_DebugFrameStepRequested = 0;
    g_GameplayFreezeTimer = 0;

    Player_InitializeManager();
    j_Rand_SeedHistoryInit();

    if (g_CinematicMovieMode)
        Pedestrian_InitializePool();

    if (g_MultiplayerSplitScreen)
    {
        Game_TrafficAndEntityInitializer();
        Multiplayer_ResetMissionObjectProxy();
    }

    if (g_TickGameObjectsEnabled)
        Map_InitializeLevelEntities();

    if (g_RenderDynamicEntitiesFx)
        Traffic_InitializeRailwaySystem();

    Level_InitializeRuntimeState();
    Init_PathfindingRaytracingGlobals();

    if (g_RenderDynamicEntitiesFx)
        Train_Manager_Init();

    Projectile_SetActiveProjectileCountZero();
    Squad_RegistryReset();
    FX_InitializePool();
    Animation_SetActiveAnimFaceCountZero();
    Game_InitializeActiveActorTrackers();

    Mission_LoadLevelScript();
    Mission_FreeRawDataBuffer();
    CurrentStyleIdForCity = World_GetCurrentStyleIdForCity();
    Audio_ResetAndLoadLevelBuffers(CurrentStyleIdForCity);

    g_FrameSkipMode = 0;
    g_LevelExitStatus = 0;
    g_RenderTickCounter = 0;
    g_MissionEndStatus = 0;
    g_PauseMenuState = 1;

    Player_InitializeRuntimeState();

    Camera_ResetToPlayerPosition(-1000);
    Camera_UpdateTrackingLoop(-1000);
}

