#include "map.h"
/* TU-state: carinfo.h keeps directional indicators and player-manager init byte-exact. */
#include "carinfo.h"
#include "gmath.h"
#include "graphics.h"
#include "hud.h"
#include "input.h"
#include "netplayer.h"
#include "ped.h"
#include "renderstate.h"
#include "player.h"
#include "system.h"
#include "text.h"
#include "font.h"
#include "glyph.h"
#include "language.h"
#include "vehicle.h"
#include "sound.h"
#ifdef ATG_ENHANCEMENTS
#include "game_mode.h"
#endif
#include "nav.h"
#include "gfx.h"
#include "asmutil.h"
#include "platform/mglimpl.h"
#include "script.h"
#include "game.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pathing.h" /* TU-state: include shifts MSVC 4.2 tie-breaks; enables HUD_TriggerVoiceSubtitle, UI_ToggleVideoOptionsMenu */

/* Defined first: definition order sets the MSVC 4.2 operand order of the HUD sprite-index sums
   (Game_DrawHudTimers blink icons). */
int g_bIsHighResModeActive = 0;

const unsigned char g_ScancodeToAsciiTable[64] = {
    /* 0x00 - 0x0F */
    0,    0,   '1', '2', '3', '4', '5', '6', '7', '8', '9', '0',    0,    0, 0x7F,    0,
    /* 0x10 - 0x1F */
  'Q',  'W',  'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P',   0,   0, 0x0D,    0,  'A',  'S',
  /* 0x20 - 0x2F */
'D',  'F',  'G', 'H', 'J', 'K', 'L',   0,   0,   0,   0,   0,  'Z',  'X',  'C',  'V',
/* 0x30 - 0x3F */
'B',  'N',  'M',   0,   0,   0,   0,   0, ' ',   0,   0,   0,    0,    0,    0,    0
};

char* g_GameTypeStringLookupArray[4] = { "car", "train", "ped", "fix" };

char aQuit3[] = "quit3"; // idb
char aQuit2[] = "quit2"; // idb
char aQuit1[] = "quit1"; // idb
char aSecretsFound[] = "secrets_found"; // idb
char aMissionsComp[] = "missions-comp"; // idb
char aTargetScore[] = "target_score"; // idb
char aPaused[] = "paused"; // idb

char g_DispatchReplayFilterTable[6] = { '\0', '\0', '\0', '\x01', '\x01', '\x01' };
char g_IncomingPriorityTable[6] = { '\0', '\0', '\0', '\x01', '\x01', '\x01' };
char g_QueuedPriorityTable[6] = { '\0', '\0', '\0', '\x01', '\x01', '\x01' };
char g_DispatchImmediateDisplayMap[6] = { '\0', '\0', '\0', '\x01', '\x01', '\x01' };

char s_strcpy_doublecolon[3] = "::";
char g_HudTriggerVoiceStringToken[] = "2504"; // idb
char a2500[] = "2500"; // idb
char a2501[] = "2501"; // idb

int g_FrameTickRate = 2;
int g_UiScrollSpeedMultiplier = 2;

int g_SubtitleLineCount;
char g_HudMapLocationName[44]; // idb
char g_IsLocalPlayerWanted;
char g_IsMenuOverlayActive;
char* g_DispatchWordWrapResult;
int g_TelemetryCycleFrameCounter;
char* g_pMissionSummaryHeaderStr;
int g_IsHudTextLayerRendering;
RenderState g_NetPlayersArrowRenderList[4];
int g_DispatchBannerLifespanFrames;
char g_szActiveDispatchText[959]; // idb
HUDMessageLine g_HUDMessageLineArray[16];
HudNotificationSlot g_ActiveUiWidgetsArray[3];
HudFloatingTextEntry g_HudTextNotificationPool[32];

char* g_Text_String_Quit1; // idb
char g_IsCursorVisible;
char* g_Text_String_Quit2;
char* g_Text_String_Quit3;
char g_SubtitleLineBuffer1[44]; // idb
uint16_t g_MenuTotalOptionsCount;
char g_SubtitleLineBuffer2[48]; // idb
char g_SubtitleLineBuffer3[44]; // idb
uint8_t g_ActiveSubtitlePriority;

int32_t g_HudSpriteIndexOffset = 0;
FontSpriteSheet* g_pFontStreet = NULL; // idb
int g_bIsFontStreetLoaded = 0;
FontSpriteSheet* g_pFontPager = NULL; // idb
int g_bIsFontPagerLoaded = 0;
FontSpriteSheet* g_pFontExpScore = NULL; // idb
int g_bIsFontExpScoreLoaded = 0;
FontSpriteSheet* g_pFontScore = NULL; // idb
int g_bIsFontScoreLoaded = 0;
FontSpriteSheet* g_pFontMissMul = NULL; // idb
int g_bIsFontMissMulLoaded = 0;
FontSpriteSheet* g_pFontSub = NULL; // idb
int g_bIsFontSubLoaded = 0;
FontSpriteSheet* g_pFontBig = NULL; // idb
int g_bIsFontBigLoaded = 0;
uint8_t g_CurrentFontResolutionMode = 0u;

int g_EnablePeerArrows;
char g_IsPlayerFontsLoaded;
char g_IsWantedUiEnabled;
int g_ActiveDispatchType; // idb
int g_QueuedDispatchType;
int g_ShowLocationBanner;
int g_ShouldRenderSecondaryArrow;
int g_IsObjectiveArrowActive;

TargetTrackingContext g_SecondaryArrowContext; // idb
TargetTrackingContext g_SecondaryTrackingContext;

int g_ObjectiveArrowAnimationState;
uint8_t g_CopBribeBlinkCounter;
int g_ShouldRenderPrimaryArrow;
int g_HUDOldestMessageId;
char g_IsDispatchMessageQueued;
char g_szQueuedDispatchText[960];
char g_HudMessageBuffer[40];
uint8_t g_MenuMaxItemTextLength;
RenderState g_SecondaryArrowRenderState; // idb
int g_LastLocationZoneId;
int8_t g_ShowMissionTelemetryBox;
int g_IsLocationDisplayEnabled;
RenderState g_RadarBlipWorldX; // idb
char g_FrenzyHudBlinkCounter;
int g_IsNetSessionActive;
char* g_pObjectiveLabelJapaneseStr;
char g_DebugVehicleOverlayActive;
int g_IsSecondaryArrowActive;
uint16_t g_SubMenuTotalLineCount;
int g_ForceLocationBannerUpdate;
uint8_t g_HudTextRingBufferIdx;
int g_ActiveHUDLineIdx;
char g_DispatchDrawLayerId;
TargetTrackingContext g_GlobalTrackingContext; // idb
uint8_t g_InvincibilityBlinkCounter;
char* g_pObjectiveLabelFractionStr;
int g_HUDEvictionTargetIdx;
int g_CachedHudBannerHeight;
uint8_t g_KeepWeaponsBlinkCounter;
RenderState g_PrimaryArrowRenderState;
PlayerHudMetrics g_PlayerScoreboard[4];
int g_HUDMessageIndentSpaces;
char g_IsSubtitleTimerRunning;
char g_DispatchTextBuffer[960];
int g_HudTelemetryPageIdx;
int g_NetPlayerArrowsAnimationStates[4];
char g_HUDRenderScratchpad[1200];
int g_CursorBlinkFrameCounter;
char g_HUDBufferDirty;
int g_ActiveNotificationCount;
int g_HUDGlobalSequenceCounter;
char g_IsDispatchBannerActive;
char g_IsTextRenderingSystemOpen;
char g_IsSubtitleActive;
char g_RenderRadarBlip;
uint32_t g_TotalWrappedLineCount; // idb

int g_CachedWantedLevel;
char g_IsQuitConfirmOverlayOpen;
char g_HUDNeedsRenderUpdate;
int g_CachedCanvasWidth;
char g_HUDVisibilityActive;
uint8_t* g_MenuLineStrideTable;
int g_IsUiSystemActive;
int g_SubtitleLifespanFrames;
uint8_t g_WantedLevelIconFlashState[4];
int16_t g_SubMenuSelectionIndex;
TrackingTargetContext g_TrackingCoordsScratchpad;
uint8_t g_ArrowFlashColorCounter;
char* g_pObjectiveLabelSingleStr;
int g_SecondaryArrowAnimationState;
uint8_t g_WantedLevelIconFlashTimer[4];
int g_ActiveNotificationDispatchChannel;
char g_IsPlayerMarkerEnabled;

MenuDisplayModeEntry* g_VideoMenuContext;

//----- (0046B7B0) --------------------------------------------------------
void HUD_TriggerVoiceSubtitle(char* pSubtitleText, uint8_t messagePriority)
{
    uint32_t v3; // ebx
    char* v4; // eax
    char* v5; // eax

    v3 = strlen(pSubtitleText);
    if ((int32_t)v3 > 40)
        sys_FatalEngineError(ERR_MESSAGE_TOO_LONG, 471, v3);
    if (!g_IsSubtitleActive || messagePriority >= g_ActiveSubtitlePriority)
    {
        strcpy(g_SubtitleLineBuffer1, pSubtitleText);
        if (!strcmp(pSubtitleText, GetLanguageTextString(a2501)))
        {
            Audio_SetDefaultAmbientVolumes(2);
        }
        else if (!strcmp(pSubtitleText, GetLanguageTextString(a2500)))
        {
            Audio_SetDefaultAmbientVolumes(1);
        }
        else if (!strcmp(pSubtitleText, GetLanguageTextString(g_HudTriggerVoiceStringToken)))
        {
            Audio_SetDefaultAmbientVolumes(5);
        }
        v4 = strchr(g_SubtitleLineBuffer1, 32);
        if (!v4)
        {
            g_SubtitleLineCount = 1;
        }
        else
        {
            g_SubtitleLineCount = 2;
            strcpy(g_SubtitleLineBuffer2, v4 + 1);
            *v4 = 0;
            v5 = strchr(g_SubtitleLineBuffer2, 32);
            if (v5)
            {
                g_SubtitleLineCount = 3;
                strcpy(g_SubtitleLineBuffer3, v5 + 1);
                *v5 = 0;
            }
        }
        g_IsSubtitleActive = 1;
        g_IsSubtitleTimerRunning = 1;
        g_SubtitleLifespanFrames = 5 * v3;
        g_ActiveSubtitlePriority = messagePriority;
    }
}



//----- (0046B9B0) --------------------------------------------------------
void HUD_TriggerSubtitleWrapped(char* pSubtitleText)
{
    HUD_TriggerVoiceSubtitle(pSubtitleText, 1u);
}

//----- (0046B9C0) --------------------------------------------------------
void HUD_ShowMissionTelemetry()
{
    g_ShowMissionTelemetryBox = 1;
    g_HudTelemetryPageIdx = 0;
    g_TelemetryCycleFrameCounter = 40;
}

//----- (0046B9E0) --------------------------------------------------------
void HUD_HideMissionTelemetry()
{
    g_ShowMissionTelemetryBox = 0;
}

//----- (0046B9F0) --------------------------------------------------------
void HUD_QueueFloatingScoreText(int worldX, int worldY, int worldZ, int netAmount, int playerIdx)
{
    uint8_t slot;

    slot = g_HudTextRingBufferIdx;
    if (slot >= 32)
        slot = 0;
    g_HudTextRingBufferIdx = slot;
    sprintf(g_HudTextNotificationPool[slot].textString, "%d", netAmount);
    g_HudTextNotificationPool[g_HudTextRingBufferIdx].textLength = 0;
    while (g_HudTextNotificationPool[g_HudTextRingBufferIdx].textString[g_HudTextNotificationPool[g_HudTextRingBufferIdx].textLength] != 0)
    {
        g_HudTextNotificationPool[g_HudTextRingBufferIdx].textLength++;
    }
    g_HudTextNotificationPool[g_HudTextRingBufferIdx].textColorStyle = Player_GetHudColorStyle(playerIdx);
    g_HudTextNotificationPool[g_HudTextRingBufferIdx].yAnimOffset = 0;
    g_HudTextNotificationPool[g_HudTextRingBufferIdx].animationAge = 0;
    g_HudTextNotificationPool[g_HudTextRingBufferIdx].worldX = worldX;
    g_HudTextNotificationPool[g_HudTextRingBufferIdx].worldY = worldY;
    g_HudTextNotificationPool[g_HudTextRingBufferIdx].worldZ = worldZ;
    g_HudTextRingBufferIdx++;
}

//----- (0046BAD0) --------------------------------------------------------
void HUD_RenderFloatingScores()
{
    int32_t v0; // esi
    uint8_t textLength; // al
    int32_t v2; // edx
    int32_t v3; // edi
    int32_t v4; // ebx
    int32_t v5; // eax
    int16_t v6; // bp
    uint16_t v7; // ax
    uint8_t* v8; // eax
    int32_t yAnimOffset; // ecx
    int32_t v10; // ebx
    int32_t v11; // edi
    int16_t v12; // bp
    uint16_t v13; // ax
    uint8_t* GlyphBitmap; // eax
    int32_t v15; // eax
    uint32_t GlyphWidth; // [esp+10h] [ebp-24h]
    int32_t LineHeight; // [esp+14h] [ebp-20h]
    int32_t v18; // [esp+18h] [ebp-1Ch]
    int16_t leftX; // [esp+1Ch] [ebp-18h]
    int32_t leftXa; // [esp+1Ch] [ebp-18h]
    int16_t rightX; // [esp+24h] [ebp-10h]
    int16_t rightXa; // [esp+24h] [ebp-10h]
    int32_t a4; // [esp+28h] [ebp-Ch] BYREF
    int32_t a5; // [esp+2Ch] [ebp-8h] BYREF
    int32_t v25; // [esp+30h] [ebp-4h]
    int32_t glyphStep;

    Font_SelectContext(g_pFontExpScore);
    v0 = 0;
    GlyphWidth = Font_GetGlyphWidth(0);
    LineHeight = Font_GetLineHeight();
    do
    {
        textLength = g_HudTextNotificationPool[v0].textLength;
        v18 = textLength;
        if (textLength)
        {
            ++g_HudTextNotificationPool[v0].animationAge;
            Gfx_ProjectWorldToScreen(
                g_HudTextNotificationPool[v0].worldX,
                g_HudTextNotificationPool[v0].worldY,
                g_HudTextNotificationPool[v0].worldZ,
                &a4,
                &a5);
            v2 = a5;
            g_HudTextNotificationPool[v0].screenX = a4;
            g_HudTextNotificationPool[v0].screenY = v2;
            Font_SetColorStyle(g_HudTextNotificationPool[v0].textColorStyle);
            if (g_HudTextNotificationPool[v0].animationAge < 5u)
            {
                v3 = g_HudTextNotificationPool[v0].screenX - ((int32_t)(GlyphWidth * v18) >> 1);
                v4 = 0;
                v5 = g_HudTextNotificationPool[v0].screenY - (LineHeight >> 1);
                leftX = v5;
                if (v18 > 0)
                {
                    glyphStep = (int16_t)GlyphWidth;
                    v6 = v3 + GlyphWidth;
                    rightX = LineHeight + v5 - 1;
                    do
                    {
                        v7 = g_HudTextNotificationPool[v0].textString[v4] - 48;
                        ++v4;
                        v8 = Font_GetGlyphBitmap(v7);
                        Gfx_SubmitGlyphPrimitive(v3, v6, leftX, rightX, GlyphWidth - 1, LineHeight - 1, v8);
                        v3 += glyphStep;
                        v6 += glyphStep;
                    } while (v18 > v4);
                }
            }
            else
            {
                yAnimOffset = g_HudTextNotificationPool[v0].yAnimOffset;
                v10 = 0;
                v11 = g_HudTextNotificationPool[v0].screenX - ((int32_t)(v18 * (yAnimOffset + GlyphWidth)) >> 1);
                leftXa = g_HudTextNotificationPool[v0].screenY - ((yAnimOffset + LineHeight) >> 1);
                if (v18 > 0)
                {
                    v12 = v11 + yAnimOffset + GlyphWidth;
                    v25 = (int16_t)(yAnimOffset + GlyphWidth);
                    rightXa = leftXa + yAnimOffset + LineHeight - 1;
                    do
                    {
                        v13 = g_HudTextNotificationPool[v0].textString[v10] - 48;
                        ++v10;
                        GlyphBitmap = Font_GetGlyphBitmap(v13);
                        Gfx_SubmitGlyphPrimitive(v11, v12, leftXa, rightXa, GlyphWidth - 1, LineHeight - 1, GlyphBitmap);
                        v11 += GlyphWidth;
                        v12 += v25;
                    } while (v18 > v10);
                }
                v15 = g_HudTextNotificationPool[v0].yAnimOffset + 6;
                g_HudTextNotificationPool[v0].yAnimOffset = v15;
                if (v15 >= 100)
                    g_HudTextNotificationPool[v0].textLength = 0;
            }
        }
        ++v0;
    } while (v0 < 32);
}

//----- (0046BD30) --------------------------------------------------------
void HUD_InitializeDirectionalIndicators()
{
    int i; // esi
    uint8_t HudColorStyle; // al
    uint8_t v2; // al
    uint8_t v3; // al

    for (i = PlayerList_GetFirstId(); i >= 0; i = PlayerList_GetNextId(i))
    {
        if (i != g_LocalPlayerId)
        {
            RenderState_Initialize(
                &g_NetPlayersArrowRenderList[i],
                0,
                0,
                0,
                0,
                g_HudSpriteIndexOffset + g_SpriteBaseIndex_Start);
            RenderState_SetIsTranslucentTrue(&g_NetPlayersArrowRenderList[i]);
            PhysicsState_SetSpriteVramClut(&g_NetPlayersArrowRenderList[i], g_HardwareTotalClutPages + 1);
            HudColorStyle = Player_GetHudColorStyle(i);
            PhysicsState_SetPaletteId(&g_NetPlayersArrowRenderList[i], HudColorStyle);
        }
    }
    RenderState_Initialize(&g_PrimaryArrowRenderState, 0, 0, 0, 0, g_HudSpriteIndexOffset + g_SpriteBaseIndex_Start);
    PhysicsState_SetSpriteVramClut(&g_PrimaryArrowRenderState, g_HardwareTotalClutPages + 1);
    v2 = Player_GetHudColorStyle(g_LocalPlayerId);
    PhysicsState_SetPaletteId(&g_PrimaryArrowRenderState, v2);
    RenderState_SetIsTranslucentTrue(&g_PrimaryArrowRenderState);
    RenderState_Initialize(&g_SecondaryArrowRenderState, 0, 0, 0, 0, g_HudSpriteIndexOffset + g_SpriteBaseIndex_Start);
    PhysicsState_SetSpriteVramClut(&g_SecondaryArrowRenderState, g_HardwareTotalClutPages + 1);
    v3 = Player_GetHudColorStyle(2);
    PhysicsState_SetPaletteId(&g_SecondaryArrowRenderState, v3);
    RenderState_SetIsTranslucentTrue(&g_SecondaryArrowRenderState);
}

//----- (0046BE80) --------------------------------------------------------
void Script_SetObjectiveArrowToVehicle(int16_t a1)
{
    g_IsObjectiveArrowActive = 1;
    g_GlobalTrackingContext.targetType = TARGET_TYPE_VEHICLE;
    g_GlobalTrackingContext.associatedPoolId = a1;
    g_GlobalTrackingContext.arrowIconStyle = 0;
    g_ObjectiveArrowAnimationState = 0;
}

//----- (0046BEB0) --------------------------------------------------------
void Script_SetObjectiveArrowToLocation(int16_t a1)
{
    g_IsObjectiveArrowActive = 1;
    g_GlobalTrackingContext.associatedPoolId = a1;
    g_GlobalTrackingContext.arrowIconStyle = 0;
    g_GlobalTrackingContext.targetType = TARGET_TYPE_PEDESTRIAN;
    g_ObjectiveArrowAnimationState = 0;
}

//----- (0046BEE0) --------------------------------------------------------
void HUD_EnableObjectiveArrow(int16_t tileX, int16_t tileY, int16_t tileZ)
{
    g_IsObjectiveArrowActive = 1;
    g_GlobalTrackingContext.targetType = TARGET_TYPE_LOCATION;
    g_GlobalTrackingContext.forcedWorldX = tileX << 16;
    g_GlobalTrackingContext.forcedWorldY = tileY << 16;
    g_GlobalTrackingContext.forcedWorldZ = tileZ << 16;
    g_GlobalTrackingContext.arrowIconStyle = 0;
    g_ObjectiveArrowAnimationState = 0;
}

//----- (0046BF30) --------------------------------------------------------
void Script_SetSecondaryArrowToCoordinates(int16_t tileX, int16_t tileY, int16_t tileZ)
{
    g_IsSecondaryArrowActive = 1;
    g_SecondaryArrowContext.targetType = TARGET_TYPE_LOCATION;
    g_SecondaryArrowContext.forcedWorldX = tileX << 16;
    g_SecondaryArrowContext.forcedWorldY = tileY << 16;
    g_SecondaryArrowContext.forcedWorldZ = tileZ << 16;
    g_SecondaryArrowContext.arrowIconStyle = 1;
    g_SecondaryArrowAnimationState = 0;
}

//----- (0046BF80) --------------------------------------------------------
void HUD_DisableObjectiveArrow()
{
    g_IsObjectiveArrowActive = 0;
    g_ShouldRenderPrimaryArrow = 0;
    g_ObjectiveArrowAnimationState = 0;
}

//----- (0046BFA0) --------------------------------------------------------
void Script_ClearSecondaryArrow()
{
    g_IsSecondaryArrowActive = 0;
    g_ShouldRenderSecondaryArrow = 0;
    g_SecondaryArrowAnimationState = 0;
}

//----- (0046BFC0) --------------------------------------------------------
void HUD_PrintTextMessage(char* textString, uint8_t channelId)
{
    size_t textLen;
    int32_t i;
    int32_t slot;

    textLen = strlen(textString);
    if ((int32_t)textLen > 120)
    {
        sys_FatalEngineError(ERR_MESSAGE_TOO_LONG, 139, textLen);
    }

    /* Refresh the timer if the same message is already showing. */
    if (g_IsHudTextLayerRendering)
    {
        for (i = 0; i < 3; ++i)
        {
            if (g_ActiveUiWidgetsArray[i].isActive &&
                g_ActiveUiWidgetsArray[i].messageType == channelId &&
                strcmp(textString, g_ActiveUiWidgetsArray[i].textBuffer) == 0)
            {
                if (channelId == 3)
                    g_ActiveUiWidgetsArray[i].displayTimer = 270;
                else if (channelId == 1)
                    g_ActiveUiWidgetsArray[i].displayTimer = 90;
                else
                    g_ActiveUiWidgetsArray[i].displayTimer = 45;
                return;
            }
        }
    }

    /* Take the first free slot; drop the message if all three are busy. */
    for (slot = 0; slot < 3; ++slot)
    {
        if (!g_ActiveUiWidgetsArray[slot].isActive)
        {
            g_ActiveUiWidgetsArray[slot].isActive = 1;
            g_ActiveUiWidgetsArray[slot].messageType = channelId;
            g_ActiveUiWidgetsArray[slot].fontResolution = g_CurrentFontResolutionMode;
            if (G_IsJapaneseFontEnabled && String_IsJapaneseText(textString))
            {
                if (g_ActiveUiWidgetsArray[slot].messageType == 2)
                    g_ActiveUiWidgetsArray[slot].textWidth = UI_GetTextWidth(g_pFontStreet, textString);
                else
                    g_ActiveUiWidgetsArray[slot].textWidth = UI_GetTextWidth(g_pFontSub, textString);
                g_ActiveUiWidgetsArray[slot].isJapaneseRenderPath = 1;
            }
            else
            {
                if (g_ActiveUiWidgetsArray[slot].messageType == 2)
                    g_ActiveUiWidgetsArray[slot].textWidth = Font_GetStringWidth(g_pFontStreet, textString);
                else
                    g_ActiveUiWidgetsArray[slot].textWidth = Font_GetStringWidth(g_pFontSub, textString);
                g_ActiveUiWidgetsArray[slot].isJapaneseRenderPath = 0;
            }
            strcpy(g_ActiveUiWidgetsArray[slot].textBuffer, textString);
            if (channelId == 3)
                g_ActiveUiWidgetsArray[slot].displayTimer = 270;
            else if (channelId == 1)
                g_ActiveUiWidgetsArray[slot].displayTimer = 90;
            else
                g_ActiveUiWidgetsArray[slot].displayTimer = 45;
            g_IsHudTextLayerRendering = 1;
            g_IsUiSystemActive = 1;
            ++g_ActiveNotificationCount;
            return;
        }
    }
}

//----- (0046C1E0) --------------------------------------------------------
void HUD_DismissNotificationByType(uint8_t targetMessageType)
{
    /* C89 variable declarations strictly at the top of the function */
    int32_t i;
    int32_t count;

    if (g_IsHudTextLayerRendering)
    {
        for (i = 0; i < 3; ++i)
        {
            if (g_ActiveUiWidgetsArray[i].isActive &&
                g_ActiveUiWidgetsArray[i].messageType == targetMessageType)
            {
                g_ActiveUiWidgetsArray[i].isActive = 0;
                count = --g_ActiveNotificationCount;

                if (count == 0)
                {
                    g_IsUiSystemActive = 0;
                    g_IsHudTextLayerRendering = 0;
                    break;
                }
            }
        }
    }
}

//----- (0046C230) --------------------------------------------------------
void HUD_ShowVehicleNameNotification(int32_t vehicleEntityHandle)
{
    /* C89 variable declarations strictly at the top of the function */
    int32_t i;
    int32_t count;
    VehicleEntityMaster* pVehicle;
    char* pLanguageText;

    pVehicle = Vehicle_GetFromId(vehicleEntityHandle);
    sprintf(g_szStringScratchpad, "car%d", pVehicle->model_id);

    /* Dismiss any currently active vehicle name banner (type 0xC8 / 200) */
    if (g_IsHudTextLayerRendering)
    {
        for (i = 0; i < 3; ++i)
        {
            if (g_ActiveUiWidgetsArray[i].isActive &&
                g_ActiveUiWidgetsArray[i].messageType == 0xC8)
            {
                g_ActiveUiWidgetsArray[i].isActive = 0;
                count = --g_ActiveNotificationCount;

                if (count == 0)
                {
                    g_IsUiSystemActive = 0;
                    g_IsHudTextLayerRendering = 0;
                    break;
                }
            }
        }
    }

    HUD_PrintTextMessage(GetLanguageTextString(g_szStringScratchpad), 0xC8u);
}

static __inline bool HUD_IsEmergencyDispatch(uint32_t dispatchType)
{
    bool result;

    switch (dispatchType)
    {
    case 0:
    case 1:
    case 2:
        result = 1;
        break;
    case 3:
    case 4:
    case 5:
        result = 0;
        break;
    default:
        sys_FatalEngineError(ERR_INVALID_CASE, 387, g_ActiveNotificationDispatchChannel);
        result = 0;
    }
    return result;
}
static __inline int32_t HUD_FindFreeMessageLine(void)
{
    int32_t i;

    for (i = 0; i < 16; ++i)
    {
        if (g_HUDMessageLineArray[i].lineState == 1)
            return i;
    }
    return -1;
}

//----- (0046C2C0) --------------------------------------------------------
void HUD_TriggerDispatchNotification(uint32_t dispatchType, char* pMessageText)
{
    int32_t spriteIdx;
    int16_t spriteId;
    sprite_info_struct* pSprite;
    int32_t length;
    int32_t wrapWidth;
    int32_t frameScale;

    spriteIdx = 0;
    switch (dispatchType)
    {
    case 0:
        spriteIdx = 11;
        break;
    case 1:
        spriteIdx = 10;
        break;
    case 2:
        spriteIdx = 12;
        break;
    case 3:
        spriteIdx = 14;
        break;
    case 4:
        spriteIdx = 13;
        break;
    case 5:
        spriteIdx = 15;
        break;
    default:
        sys_FatalEngineError(ERR_INVALID_CASE, 361, g_ActiveNotificationDispatchChannel);
    }
    spriteId = spriteIdx + g_HudSpriteIndexOffset + g_bIsHighResModeActive + g_SpriteBaseIndex_Start;
    pSprite = Sprite_GetSpriteInfoStruct(spriteId);

    if (g_AllowReplayInterruption)
    {
        if (HUD_IsEmergencyDispatch(dispatchType) == 1)
            return;
    }

    length = strlen(pMessageText);
    if (g_DispatchDrawLayerId)
    {
        if (HUD_IsEmergencyDispatch(dispatchType) <= HUD_IsEmergencyDispatch(g_ActiveNotificationDispatchChannel))
        {
            if (!g_IsDispatchMessageQueued
                || HUD_IsEmergencyDispatch(dispatchType) > HUD_IsEmergencyDispatch(g_QueuedDispatchType))
                g_IsDispatchMessageQueued = 1;
            g_QueuedDispatchType = dispatchType;
            strcpy(g_szQueuedDispatchText, pMessageText);
            return;
        }
    }

    if (HUD_IsEmergencyDispatch(dispatchType))
    {
        g_IsDispatchBannerActive = 1;
#ifdef ATG_FIXES
        /* F10 replay passes g_szActiveDispatchText as pMessageText.
           Same-buffer strcpy is undefined; ASAN aborts on it. */
        if (pMessageText != g_szActiveDispatchText)
#endif
            strcpy(g_szActiveDispatchText, pMessageText);
        g_ActiveDispatchType = dispatchType;
    }
    if (G_IsJapaneseFontEnabled)
        wrapWidth = g_CanvasWidth - pSprite->w;
    else
        wrapWidth = g_CanvasWidth - pSprite->w - 2;
    g_CachedCanvasWidth = g_CanvasWidth;
    strcpy(g_DispatchTextBuffer, pMessageText);
    Font_SelectContext(g_pFontSub);
    g_DispatchWordWrapResult = Font_WordWrapString(g_DispatchTextBuffer, wrapWidth, &g_TotalWrappedLineCount);
    g_DispatchDrawLayerId = 1;
    g_IsTextRenderingSystemOpen = 1;
    frameScale = 4 / g_FrameTickRate;
    g_DispatchBannerLifespanFrames = (length + 25) * frameScale / 2;
    g_ActiveNotificationDispatchChannel = dispatchType;
}

//----- (0046C680) --------------------------------------------------------
void HUD_TriggerDispatchNotificationFromGlobals()
{
    if (g_IsDispatchBannerActive)
        HUD_TriggerDispatchNotification(g_ActiveDispatchType, g_szActiveDispatchText);
}

//----- (0046C6A0) --------------------------------------------------------
char* HUD_GetDispatchGlobalTextBuffer()
{
    return g_DispatchTextBuffer;
}

//----- (0046C6B0) --------------------------------------------------------
void HUD_CancelEmergencyDispatches()
{
    if (g_IsTextRenderingSystemOpen)
    {
        if (g_IsDispatchMessageQueued && HUD_IsEmergencyDispatch(g_QueuedDispatchType) == 1)
            g_IsDispatchMessageQueued = 0;
        if (HUD_IsEmergencyDispatch(g_ActiveNotificationDispatchChannel) == 1)
            g_DispatchBannerLifespanFrames = 1;
    }
}

//----- (0046C780) --------------------------------------------------------
void Graphics_SetFrameSkipMode(int frameSkipMode)
{
    switch (frameSkipMode)
    {
    case 0:
        g_FrameTickRate = 0;
        g_UiScrollSpeedMultiplier = 1;
        break;
    case 1:
        g_FrameTickRate = 1;
        g_UiScrollSpeedMultiplier = 1;
        break;
    case 2:
        g_FrameTickRate = 2;
        g_UiScrollSpeedMultiplier = 2;
        break;
    case 3:
        g_FrameTickRate = 4;
        g_UiScrollSpeedMultiplier = 3;
        break;
    default:
        sys_FatalEngineError(ERR_INVALID_CASE, 200, frameSkipMode);
    }
}

//----- (0046C800) --------------------------------------------------------
void HUD_DisplayLocalizedMessage(
    int32_t messageType,
    uint32_t stringId,
    int32_t formatValue,
    uint8_t targetPlayerId)
{
    char* LanguageTextString; // eax

    _itoa(stringId, g_HudMessageBuffer, 10);
    LanguageTextString = GetLanguageTextString(g_HudMessageBuffer);
    sprintf(g_szStringScratchpad, LanguageTextString);
    if (Player_IsLocalPlayer(targetPlayerId))
    {
        switch (messageType)
        {
        case 0:
            HUD_AllocateMessageLine_Chat(g_szStringScratchpad);
            break;
        case 1:
            HUD_TriggerDispatchNotification(0, g_szStringScratchpad);
            Audio_PlayProceduralTextChatterIfBooted(g_szStringScratchpad);
            break;
        case 2:
            HUD_PrintFormattedMessage(g_szStringScratchpad, formatValue, stringId);
            break;
        case 3:
            HUD_TriggerDispatchNotification(2u, g_szStringScratchpad);
            Audio_PlayProceduralTextChatterIfBooted(g_szStringScratchpad);
            break;
        case 4:
            HUD_TriggerDispatchNotification(1u, g_szStringScratchpad);
            Audio_PlayProceduralTextChatterIfBooted(g_szStringScratchpad);
            break;
        case 5:
            HUD_TriggerDispatchNotification(5u, g_szStringScratchpad);
            break;
        default:
            return;
        }
    }
}

//----- (0046C900) --------------------------------------------------------
void HUD_ForceBannerUpdateTrue()
{
    g_ForceLocationBannerUpdate = 1;
}

//----- (0046C910) --------------------------------------------------------
void UI_ToggleQuitConfirmation()
{
    if (!ActivePlayer_IsMenuOverlayOpen())
    {
        if (ActivePlayer_IsDialogPromptOpen())
        {
            AcitvePlayer_SetIsDialogPromptOpen(0);
            if (Player_IsActiveProcessingLocalPlayer())
                g_IsQuitConfirmOverlayOpen = 0;
        }
        else if (ActivePlayer_GetActiveInputLineIdx() == -1)
        {
            AcitvePlayer_SetIsDialogPromptOpen(1u);
            if (Player_IsActiveProcessingLocalPlayer())
            {
                g_IsQuitConfirmOverlayOpen = 1;
                g_Text_String_Quit1 = GetLanguageTextString(aQuit1);
                g_Text_String_Quit2 = GetLanguageTextString(aQuit2);
                g_Text_String_Quit3 = GetLanguageTextString(aQuit3);
            }
        }
    }
}

//----- (0046C9A0) --------------------------------------------------------
void UI_ToggleVideoOptionsMenu(void)
{
    int32_t i;

    if (!ActivePlayer_IsDialogPromptOpen())
    {
        if (ActivePlayer_IsMenuOverlayOpen())
        {
            ActivePlayer_SetMenuOverlayOpen(0);
            if (Player_IsActiveProcessingLocalPlayer())
            {
                g_IsMenuOverlayActive = 0;
            }
        }
        else if (ActivePlayer_GetActiveInputLineIdx() == -1)
        {
            ActivePlayer_SetMenuOverlayOpen(1);
            if (Player_IsActiveProcessingLocalPlayer())
            {
                Menu_InitializeVideoOptionsMenu(
                    &g_VideoMenuContext,
                    &g_MenuTotalOptionsCount,
                    &g_SubMenuTotalLineCount,
                    &g_MenuLineStrideTable);

                /* Dismiss active notifications on channel 1 */
                if (g_IsHudTextLayerRendering)
                {
                    for (i = 0; i < 3; ++i)
                    {
                        if (g_ActiveUiWidgetsArray[i].isActive &&
                            g_ActiveUiWidgetsArray[i].messageType == 1)
                        {
                            g_ActiveUiWidgetsArray[i].isActive = 0;

                            if (--g_ActiveNotificationCount == 0)
                            {
                                g_IsUiSystemActive = 0;
                                g_IsHudTextLayerRendering = 0;
                                break;
                            }
                        }
                    }
                }

                g_IsMenuOverlayActive = 1;
                g_SubMenuSelectionIndex = -1;
                g_MenuMaxItemTextLength = 0;

                /* Calculate maximum string length across active menu lines */
                for (i = 0; i < g_SubMenuTotalLineCount; ++i)
                {
                    uint8_t width = g_MenuLineStrideTable[i];
                    if (g_MenuMaxItemTextLength < width)
                    {
                        g_MenuMaxItemTextLength = width;
                    }
                }
            }
        }
    }
}

//----- (0046CAB0) --------------------------------------------------------
char HUD_GetNeedsRenderUpdate()
{
    return g_HUDNeedsRenderUpdate;
}

//----- (0046CAC0) --------------------------------------------------------
void HUD_InitMessageSystem(void)
{
    /* C89 local variable declaration for MSVC 4.2 */
    int i;

    g_HUDOldestMessageId = -1;
    g_CursorBlinkFrameCounter = 0;
    g_IsCursorVisible = 0;
    g_HUDNeedsRenderUpdate = 0;
    g_HUDBufferDirty = 0;

    /* Initialize lineState to 1 across all 16 message slots */
    for (i = 0; i < 16; ++i)
    {
        g_HUDMessageLineArray[i].lineState = 1;
    }

    g_HUDGlobalSequenceCounter = 0;
    g_HUDEvictionTargetIdx = -1;
    g_ActiveHUDLineIdx = -1;
}

//----- (0046CB20) --------------------------------------------------------
void HUD_AllocateMessageLine_Chat(char* textParam)
{
    int32_t msgLen;
    int32_t i;
    int32_t activeIdx;
    int32_t freeSlot;
    int32_t oldestSlot;
    uint32_t minSeq;


    msgLen = strlen(textParam);
    String_TranslateUTF8(g_HUDRenderScratchpad, textParam);

    for (i = 0; i < 16; ++i)
    {
        if (g_HUDMessageLineArray[i].lineState == 0 && strstr(g_HUDMessageLineArray[i].textBuffer, g_HUDRenderScratchpad) != NULL)
            return;
    }

    activeIdx = g_ActiveHUDLineIdx;
    if (activeIdx != -1 && g_HUDMessageLineArray[activeIdx].lineState == 0)
    {
        if (g_HUDMessageLineArray[activeIdx].textLength + msgLen + 1 > 1200)
            return;
        g_HUDMessageLineArray[activeIdx].textBuffer[g_HUDMessageLineArray[activeIdx].textLength] = ' ';
        strcpy(&g_HUDMessageLineArray[activeIdx].textBuffer[g_HUDMessageLineArray[activeIdx].textLength + 1], g_HUDRenderScratchpad);
        g_HUDMessageLineArray[activeIdx].textLength += msgLen + 1;
        g_HUDMessageLineArray[activeIdx].textBuffer[g_HUDMessageLineArray[activeIdx].textLength] = '\0';
        g_HUDMessageLineArray[activeIdx].scrollProgressPixels = UI_GetTextWidth(g_pFontPager, g_HUDMessageLineArray[activeIdx].textBuffer);
    }
    else
    {
        freeSlot = HUD_FindFreeMessageLine();
        if (freeSlot == -1)
            return;

        g_HUDNeedsRenderUpdate = 1;
        g_HUDBufferDirty = 1;
        g_HUDVisibilityActive = 1;
        if (msgLen + g_HUDMessageIndentSpaces > 1200)
            sys_FatalEngineError(ERR_MESSAGE_TOO_LONG, 191, msgLen);

        memset(g_HUDMessageLineArray[freeSlot].textBuffer, ' ', g_HUDMessageIndentSpaces);
        strcpy(&g_HUDMessageLineArray[freeSlot].textBuffer[g_HUDMessageIndentSpaces], g_HUDRenderScratchpad);
        g_HUDMessageLineArray[freeSlot].textLength = msgLen + g_HUDMessageIndentSpaces;
        g_HUDMessageLineArray[freeSlot].textBuffer[g_HUDMessageLineArray[freeSlot].textLength] = '\0';
        g_HUDMessageLineArray[freeSlot].scrollProgressPixels = UI_GetTextWidth(g_pFontPager, g_HUDMessageLineArray[freeSlot].textBuffer);
        g_HUDMessageLineArray[freeSlot].displayTimer = 0;
        g_HUDMessageLineArray[freeSlot].lineState = 0;
        g_HUDMessageLineArray[freeSlot].creationSequenceId = g_HUDGlobalSequenceCounter++;

        if (g_HUDOldestMessageId == -1)
        {
            minSeq = (uint32_t)-1;
            oldestSlot = -1;
            for (i = 0; i < 16; ++i)
            {
                if (g_HUDMessageLineArray[i].lineState == 3)
                {
                    oldestSlot = i;
                    break;
                }
                if ((g_HUDMessageLineArray[i].lineState == 0 || g_HUDMessageLineArray[i].lineState == 5)
                    && g_HUDMessageLineArray[i].creationSequenceId < minSeq)
                {
                    minSeq = g_HUDMessageLineArray[i].creationSequenceId;
                    oldestSlot = i;
                }
            }
            g_HUDOldestMessageId = oldestSlot;
            g_HUDEvictionTargetIdx = oldestSlot;
        }
        g_ActiveHUDLineIdx = freeSlot;
    }
    Audio_TriggerStaticPagerBeeping();
}

static __inline int32_t HUD_FindOldestMessageLine(void)
{
    int32_t i;
    int32_t oldestSlot;
    uint32_t minSeq;

    minSeq = (uint32_t)-1;
    oldestSlot = -1;
    for (i = 0; i < 16; ++i)
    {
        if (g_HUDMessageLineArray[i].lineState == 3)
            return i;
        if ((g_HUDMessageLineArray[i].lineState == 0 || g_HUDMessageLineArray[i].lineState == 5)
            && g_HUDMessageLineArray[i].creationSequenceId < minSeq)
        {
            minSeq = g_HUDMessageLineArray[i].creationSequenceId;
            oldestSlot = i;
        }
    }
    return oldestSlot;
}

//----- (0046CDC0) --------------------------------------------------------
void HUD_DismissMessageByAssociatedId(int targetId)
{
    int i;
    int32_t oldest;

    for (i = 0; i < 16; ++i)
    {
        if (g_HUDMessageLineArray[i].lineState == 5 &&
            g_HUDMessageLineArray[i].textColorHex == (uint32_t)targetId)
        {
            g_HUDMessageLineArray[i].lineState = 1;

            /* If the dismissed message was the current oldest, find the new oldest active slot */
            if (i == g_HUDOldestMessageId)
            {
                g_HUDEvictionTargetIdx = g_HUDOldestMessageId;
                oldest = HUD_FindOldestMessageLine();
                g_HUDOldestMessageId = oldest;
                if (oldest == -1)
                {
                    g_HUDBufferDirty = 0;
                    g_HUDNeedsRenderUpdate = 0;
                    g_HUDVisibilityActive = 0;
                }
            }

            Audio_SetMuteSystemFlagFalse();
        }
    }
}

//----- (0040BD00) --------------------------------------------------------
int32_t GetIntegerDigitCount(int32_t value)
{
    int32_t v1; // ecx
    int32_t v2; // eax

    v1 = 1;
    v2 = value;
    if (value < 0)
        v2 = -value;
    while (v2 >= 10)
    {
        v2 /= 10;
        ++v1;
    }
    return v1;
}

//----- (0046CE70) --------------------------------------------------------
void HUD_PrintFormattedMessage(char* pMessage, uint16_t numericValue, uint32_t textColorHex)
{
    int32_t idx;
    int32_t digits;
    int32_t length;
    int16_t limit;

    HUD_AllocateMessageLine_Chat(pMessage);
    idx = g_ActiveHUDLineIdx;
    g_HUDMessageLineArray[idx].lineState = 5;
    g_HUDMessageLineArray[idx].secondsRemaining = numericValue;
    g_HUDMessageLineArray[idx].subframeTimer = 25;
    g_HUDMessageLineArray[idx].textColorHex = textColorHex;
    digits = GetIntegerDigitCount(numericValue);
    length = g_HUDMessageLineArray[idx].textLength;
    if (digits > 0)
        memset(&g_HUDMessageLineArray[idx].textBuffer[length], '0', digits);
    g_HUDMessageLineArray[idx].textBuffer[length + digits] = 0;
    g_HUDMessageLineArray[idx].scrollProgressPixels = UI_GetTextWidth(g_pFontPager, g_HUDMessageLineArray[idx].textBuffer);
    limit = g_HUDMessageLineArray[idx].scrollProgressPixels - 58;
    g_HUDMessageLineArray[idx].maxScrollLimit = limit;
    if (limit < 0)
        g_HUDMessageLineArray[idx].maxScrollLimit = 0;
    sprintf(&g_HUDMessageLineArray[idx].textBuffer[g_HUDMessageLineArray[idx].textLength], "%d", g_HUDMessageLineArray[idx].secondsRemaining);
}

//----- (0046CF70) --------------------------------------------------------
void HUD_AllocateMessageLine_TickerPager(
    int32_t senderId,
    char* pPromptPrefix,
    int32_t maxFieldWidth,
    int32_t prefixCharLen)
{
    int32_t activeInputIdx;
    int32_t freeSlot;
    int32_t prefixLen;
    int32_t textEnd;
    int32_t indent;

    activeInputIdx = ActivePlayer_GetActiveInputLineIdx();
    if (activeInputIdx != -1)
    {
        /* An input line is already open: close it */
        ActivePlayer_SetActiveInputLineIdx(-1);
        g_HUDMessageLineArray[activeInputIdx].lineState = 1;
        if (Player_IsActiveProcessingLocalPlayer())
        {
            g_HUDOldestMessageId = HUD_FindOldestMessageLine();
            if (g_HUDOldestMessageId == -1)
            {
                g_HUDBufferDirty = 0;
                g_HUDNeedsRenderUpdate = 0;
                g_HUDVisibilityActive = 0;
            }
        }
    }
    else
    {
        if (Player_IsActiveProcessingLocalPlayer())
        {
            if (g_HUDOldestMessageId != -1)
                g_HUDMessageLineArray[g_HUDOldestMessageId].lineState = 1;
            if (HUD_FindOldestMessageLine() == -1)
                g_HUDVisibilityActive = 0;
        }

        freeSlot = HUD_FindFreeMessageLine();
        if (freeSlot != -1)
        {
            ActivePlayer_SetActiveInputLineIdx(freeSlot);
            if (Player_IsActiveProcessingLocalPlayer())
            {
                g_HUDNeedsRenderUpdate = 1;
                g_HUDBufferDirty = 1;
                g_HUDOldestMessageId = freeSlot;
                g_HUDEvictionTargetIdx = freeSlot;
                g_HUDMessageLineArray[freeSlot].lineState = 3;
            }
            else
            {
                g_HUDMessageLineArray[freeSlot].lineState = 4;
            }

            prefixLen = strlen(pPromptPrefix);
            if (prefixLen + g_HUDMessageIndentSpaces > 1200)
                sys_FatalEngineError(ERR_MESSAGE_TOO_LONG, 191, prefixLen);

            indent = g_HUDMessageIndentSpaces;
            memset(g_HUDMessageLineArray[freeSlot].textBuffer, ' ', indent);
            String_TranslateUTF8(&g_HUDMessageLineArray[freeSlot].textBuffer[g_HUDMessageIndentSpaces], pPromptPrefix);
            textEnd = g_HUDMessageIndentSpaces + prefixLen;
            g_HUDMessageLineArray[freeSlot].textBuffer[textEnd] = '_';
            g_HUDMessageLineArray[freeSlot].textBuffer[textEnd + 1] = 0;
            g_HUDMessageLineArray[freeSlot].textLength = prefixLen + g_HUDMessageIndentSpaces + 1;
            g_HUDMessageLineArray[freeSlot].scrollProgressPixels = UI_GetTextWidth(g_pFontPager, g_HUDMessageLineArray[freeSlot].textBuffer) - 58;
            g_HUDMessageLineArray[freeSlot].displayTimer = 0;
            g_HUDMessageLineArray[freeSlot].widthPixels = maxFieldWidth + g_HUDMessageIndentSpaces + 1;
            g_HUDMessageLineArray[freeSlot].promptPrefixLength = prefixCharLen + g_HUDMessageIndentSpaces + 1;
            g_HUDMessageLineArray[freeSlot].creationSequenceId = g_HUDGlobalSequenceCounter;
            g_HUDMessageLineArray[freeSlot].senderPlayerId = senderId;
        }
    }
}

//----- (0046D200) --------------------------------------------------------
void HUD_HandleChatKeyPress(int32_t lineIdx, int32_t keyChar)
{
    int32_t i;
    int32_t lineState;
    int32_t oldestSlot;
    uint32_t minSeq;
    uint32_t sequence;
    switch (keyChar)
    {
    case 13:

        --g_HUDMessageLineArray[lineIdx].textLength;
        g_HUDMessageLineArray[lineIdx].textBuffer[g_HUDMessageLineArray[lineIdx].textLength] = '\0';

        g_HUDMessageLineArray[lineIdx].scrollProgressPixels = UI_GetTextWidth(g_pFontPager, g_HUDMessageLineArray[lineIdx].textBuffer);

        if (g_HUDMessageLineArray[lineIdx].lineState != 4 || g_HUDMessageLineArray[lineIdx].senderPlayerId == -1 || g_LocalPlayerId == g_HUDMessageLineArray[lineIdx].senderPlayerId)
        {
            g_HUDMessageLineArray[lineIdx].lineState = 0;
            ActivePlayer_SetActiveInputLineIdx(-1);

            if (g_HUDOldestMessageId == -1)
            {
                oldestSlot = -1;
                minSeq = (uint32_t)-1;

                for (i = 0; i < 16; ++i)
                {
                    lineState = g_HUDMessageLineArray[i].lineState;

                    if (lineState == 3)
                    {
                        oldestSlot = i;
                        break;
                    }

                    if (lineState == 0 || lineState == 5)
                    {
                        sequence = g_HUDMessageLineArray[i].creationSequenceId;
                        if (minSeq > sequence)
                        {
                            minSeq = sequence;
                            oldestSlot = i;
                        }
                    }
                }

                g_HUDOldestMessageId = oldestSlot;

                if (oldestSlot != -1)
                {
                    g_HUDBufferDirty = 1;
                    g_HUDNeedsRenderUpdate = 1;
                    g_HUDVisibilityActive = 1;
                }
            }
        }
        else
        {
            g_HUDMessageLineArray[lineIdx].lineState = 1;
        }
        break;
    case 127:
        if (g_HUDMessageLineArray[lineIdx].textLength > g_HUDMessageLineArray[lineIdx].promptPrefixLength)
        {
            --g_HUDMessageLineArray[lineIdx].textLength;
            g_HUDMessageLineArray[lineIdx].textBuffer[g_HUDMessageLineArray[lineIdx].textLength - 1] = '_';
            g_HUDMessageLineArray[lineIdx].textBuffer[g_HUDMessageLineArray[lineIdx].textLength] = '\0';
        }
        g_HUDMessageLineArray[lineIdx].scrollProgressPixels = UI_GetTextWidth(g_pFontPager, g_HUDMessageLineArray[lineIdx].textBuffer) - 58;
        break;
    default:
        if (g_HUDMessageLineArray[lineIdx].textLength < g_HUDMessageLineArray[lineIdx].widthPixels)
        {
            g_HUDMessageLineArray[lineIdx].textBuffer[g_HUDMessageLineArray[lineIdx].textLength - 1] = (char)keyChar;
            g_HUDMessageLineArray[lineIdx].textBuffer[g_HUDMessageLineArray[lineIdx].textLength] = '_';
            ++g_HUDMessageLineArray[lineIdx].textLength;
            g_HUDMessageLineArray[lineIdx].textBuffer[g_HUDMessageLineArray[lineIdx].textLength] = '\0';
        }
        g_HUDMessageLineArray[lineIdx].scrollProgressPixels = UI_GetTextWidth(g_pFontPager, g_HUDMessageLineArray[lineIdx].textBuffer) - 58;
        break;
    }
}

//----- (0046D3E0) --------------------------------------------------------
int32_t Input_IsKeyInterceptedByUI(int32_t nextKeyPress)
{
    if (LocalPlayer_GetActiveChatTarget() != -1 && nextKeyPress <= 57 && g_ScancodeToAsciiTable[nextKeyPress])
        return 1;
    if (LocalPlayer_IsMenuOverlayOpen()
        && (nextKeyPress == 328 || nextKeyPress == 336 || nextKeyPress == 28 || nextKeyPress == 331 || nextKeyPress == 333))
    {
        return 1;
    }
    if (LocalPlayer_IsDialogPromptOpen() && nextKeyPress == 28)
        return 1;
    return 0;
}

/* Retail 0046D5D3-0046D69B widens column widths to uint16_t. */
static __inline uint16_t HUD_GetVideoMenuColumnWidthInline(int32_t column)
{
    return g_MenuLineStrideTable[column];
}

/* Retail 0046D4A9-0046D6F2 inlines this boolean video-menu key handler. */
static __inline bool HUD_HandleVideoMenuKeyInline(int32_t rawScancode)
{
    int32_t offset = 0;
    int32_t width;
    uint16_t stride;
    int32_t column;
    uint8_t displayMode;

    switch (rawScancode)
    {
    case 28:
        ActivePlayer_SetMenuOverlayOpen(0);
        if (Player_IsActiveProcessingLocalPlayer())
        {
            g_IsMenuOverlayActive = 0;
            displayMode = g_SubMenuSelectionIndex;
            Video_SetDisplayMode(&displayMode);
            Graphics_PaletteConvertAndReload();
            HUD_PrintTextMessage(g_VideoMenuContext[Video_GetCurrentDisplayModeIdx()].modeLabel, 1);
            Game_EnableDebugFrameStep();
        }
        return true;
    case 328:
        if (Player_IsActiveProcessingLocalPlayer())
        {
            if (--g_SubMenuSelectionIndex < 0)
                g_SubMenuSelectionIndex = 0;
        }
        return true;
    case 331:
        if (Player_IsActiveProcessingLocalPlayer())
        {
            width = 0;
            column = 0;
            if (g_SubMenuTotalLineCount > 0)
            {
                do
                {
                    offset = g_SubMenuSelectionIndex - width;
                    width += g_MenuLineStrideTable[column];
                    if (width > g_SubMenuSelectionIndex)
                        break;
                    ++column;
                } while (g_SubMenuTotalLineCount > column);
            }
            if (column > 0 && offset + 1 <= HUD_GetVideoMenuColumnWidthInline(column - 1))
            {
                g_SubMenuSelectionIndex -= HUD_GetVideoMenuColumnWidthInline(column - 1);
                return true;
            }
            if (column > 1 && offset + 1 <= HUD_GetVideoMenuColumnWidthInline(column - 2) && !g_MenuLineStrideTable[column - 1])
                g_SubMenuSelectionIndex -= HUD_GetVideoMenuColumnWidthInline(column - 2);
        }
        return true;
    case 333:
        if (Player_IsActiveProcessingLocalPlayer())
        {
            width = 0;
            column = 0;
            if (g_SubMenuTotalLineCount > 0)
            {
                do
                {
                    width += g_MenuLineStrideTable[column];
                    if (width > g_SubMenuSelectionIndex)
                        break;
                    ++column;
                } while (g_SubMenuTotalLineCount > column);
            }
            stride = HUD_GetVideoMenuColumnWidthInline(column);
            if (g_SubMenuSelectionIndex + stride < g_MenuTotalOptionsCount)
                g_SubMenuSelectionIndex += stride;
        }
        return true;
    case 336:
        if (Player_IsActiveProcessingLocalPlayer())
        {
            if (g_MenuTotalOptionsCount <= ++g_SubMenuSelectionIndex)
                g_SubMenuSelectionIndex = g_MenuTotalOptionsCount - 1;
        }
        return true;
    default:
        return false;
    }
}

//----- (0046D460) --------------------------------------------------------
int32_t Chat_InterceptKeyboardInput(int32_t rawScancode)
{
    int32_t lineIndex;
    char keyCharacter;

    lineIndex = ActivePlayer_GetActiveInputLineIdx();
    if (lineIndex != -1 && rawScancode <= 57)
    {
        keyCharacter = g_ScancodeToAsciiTable[rawScancode];
        if (keyCharacter)
        {
            HUD_HandleChatKeyPress(lineIndex, keyCharacter);
            return 1;
        }
    }
    if (ActivePlayer_IsMenuOverlayOpen())
        return HUD_HandleVideoMenuKeyInline(rawScancode);
    if (ActivePlayer_IsDialogPromptOpen())
    {
        if (rawScancode == 28)
        {
            Replay_SetExitLevel();
            return 1;
        }
        return 0;
    }
    return 0;
}

//----- (0046D730) --------------------------------------------------------
void HUD_CommitPendingEvictionSlot()
{
    int32_t v0;
    if (g_HUDEvictionTargetIdx != -1 && ActivePlayer_GetActiveInputLineIdx() == -1)
    {
        v0 = g_HUDEvictionTargetIdx;
        g_HUDOldestMessageId = v0;
        g_HUDNeedsRenderUpdate = 1;
        g_HUDBufferDirty = 1;
        if (g_HUDMessageLineArray[v0].lineState != 5)
            g_HUDMessageLineArray[v0].lineState = 0;
        g_HUDMessageLineArray[v0].displayTimer = 0;
    }
}

//----- (0046D790) --------------------------------------------------------
void Debug_ToggleVehicleOverlay()
{
    g_DebugVehicleOverlayActive = g_DebugVehicleOverlayActive == 0;
}

//----- (0046D7B0) --------------------------------------------------------
void Player_InitializeManager()
{
    int32_t widgetIndex;
    int32_t playerId;
    int16_t playerIndex;
    int16_t activePlayerId;
    int32_t messageLineIndex;

    g_IsDispatchMessageQueued = 0;
    g_IsTextRenderingSystemOpen = 0;
    g_DispatchDrawLayerId = 0;
    memset(g_DispatchTextBuffer, 0, sizeof(g_DispatchTextBuffer));

    g_IsDispatchBannerActive = 0;
    g_IsUiSystemActive = 0;
    g_IsHudTextLayerRendering = 0;
    g_ActiveNotificationCount = 0;

    for (widgetIndex = 0; widgetIndex < 3; ++widgetIndex)
    {
        g_ActiveUiWidgetsArray[widgetIndex].isActive = 0;
    }

    g_IsLocationDisplayEnabled = 1;
    g_ShowLocationBanner = 0;
    g_ForceLocationBannerUpdate = 1;
    g_IsObjectiveArrowActive = 0;
    g_ShouldRenderPrimaryArrow = 0;
    g_IsSecondaryArrowActive = 0;
    g_ShouldRenderSecondaryArrow = 0;
    g_GlobalTrackingContext.targetType = TARGET_TYPE_NONE;
    g_SecondaryArrowContext.targetType = TARGET_TYPE_NONE;
    g_SecondaryTrackingContext.targetType = TARGET_TYPE_NONE;
    g_ObjectiveArrowAnimationState = 0;
    g_SecondaryArrowAnimationState = 0;
    g_ArrowFlashColorCounter = 0;
    g_EnablePeerArrows = 0;
    g_IsNetSessionActive = 0;
    g_LastLocationZoneId = -1;
    for (playerId = PlayerList_GetFirstId(); playerId >= 0; playerId = PlayerList_GetNextId(playerId))
    {
        if (g_LocalPlayerId != playerId)
        {
            g_NetPlayerArrowsAnimationStates[playerId] = 0;
            g_EnablePeerArrows = 1;
            g_IsNetSessionActive = 1;
        }
    }

    playerIndex = 0;
    do
    {
        g_PlayerScoreboard[playerIndex].currentScore = 0;
        g_PlayerScoreboard[playerIndex].isHudVisible = 1;
        g_PlayerScoreboard[playerIndex].comboMultiplier = 0;
        g_PlayerScoreboard[playerIndex].scoreboardStatus = 1;
        g_PlayerScoreboard[playerIndex].isLeader = 0;
        g_PlayerScoreboard[playerIndex].updateTickDivider = 0;
        sprintf(
            g_PlayerScoreboard[playerIndex].formattedScoreStr,
            "%d",
            g_PlayerScoreboard[playerIndex].currentScore);
        ++playerIndex;
    } while (playerIndex < 4);

    for (activePlayerId = PlayerList_GetFirstId(); activePlayerId >= 0; activePlayerId = PlayerList_GetNextId(activePlayerId))
    {
        switch (activePlayerId)
        {
        case 0:
            g_PlayerScoreboard[activePlayerId].scoreboardStatus = 71;
            break;
        case 1:
            g_PlayerScoreboard[activePlayerId].scoreboardStatus = 103;
            break;
        case 2:
            g_PlayerScoreboard[activePlayerId].scoreboardStatus = 39;
            break;
        case 3:
            g_PlayerScoreboard[activePlayerId].scoreboardStatus = 135;
            break;
        default:
            break;
        }
        g_PlayerScoreboard[activePlayerId].isHudVisible = 1;
    }

    g_HUDOldestMessageId = -1;
    g_CursorBlinkFrameCounter = 0;
    g_IsCursorVisible = 0;
    g_HUDNeedsRenderUpdate = 0;
    g_HUDBufferDirty = 0;

    for (messageLineIndex = 0; messageLineIndex < 16; ++messageLineIndex)
    {
        g_HUDMessageLineArray[messageLineIndex].lineState = 1;
    }

    g_HUDGlobalSequenceCounter = 0;
    g_HUDEvictionTargetIdx = -1;
    g_ActiveHUDLineIdx = -1;
    g_HudTextNotificationPool[g_HudTextRingBufferIdx].textLength = 0;
    g_IsMenuOverlayActive = 0;
    g_IsQuitConfirmOverlayOpen = 0;
/* SDL build: keep the debug vehicle overlay across HUD resets so the ATG menu's
   cheat toggle (atg_menu.c) persists between levels. */
#ifndef ATG_ENHANCEMENTS
    g_DebugVehicleOverlayActive = 0;
#endif
    g_RenderRadarBlip = 0;
    g_IsLocalPlayerWanted = 0;
    g_IsPlayerFontsLoaded = 1;
    g_IsPlayerMarkerEnabled = 1;
    g_IsWantedUiEnabled = 1;

    memset(g_WantedLevelIconFlashState, 0, sizeof(g_WantedLevelIconFlashState));

    g_CachedWantedLevel = 5;
    g_FrenzyHudBlinkCounter = 5;
    g_InvincibilityBlinkCounter = 5;
    g_KeepWeaponsBlinkCounter = 5;
    g_CopBribeBlinkCounter = 5;
    g_IsSubtitleActive = 0;
    g_IsSubtitleTimerRunning = 0;

    memset(g_WantedLevelIconFlashTimer, 2, sizeof(g_WantedLevelIconFlashTimer));

    g_pMissionSummaryHeaderStr = GetLanguageTextString(aPaused);
    g_pObjectiveLabelSingleStr = GetLanguageTextString(aTargetScore);
    g_pObjectiveLabelFractionStr = GetLanguageTextString(aMissionsComp);
    g_pObjectiveLabelJapaneseStr = GetLanguageTextString(aSecretsFound);
    g_ShowMissionTelemetryBox = 0;
}

//----- (0046DAC0) --------------------------------------------------------
void Shutdown_DisposeFonts()
{
    if (g_bIsFontBigLoaded)
    {
        g_bIsFontBigLoaded = 0;
        Font_PaletteResourceDestructor(&g_pFontBig);
    }
    if (g_bIsFontSubLoaded)
    {
        g_bIsFontSubLoaded = 0;
        Font_PaletteResourceDestructor(&g_pFontSub);
    }
    if (g_bIsFontStreetLoaded)
    {
        g_bIsFontStreetLoaded = 0;
        Font_PaletteResourceDestructor(&g_pFontStreet);
    }
    if (g_bIsFontPagerLoaded)
    {
        g_bIsFontPagerLoaded = 0;
        Font_PaletteResourceDestructor(&g_pFontPager);
    }
    if (g_bIsFontExpScoreLoaded)
    {
        g_bIsFontExpScoreLoaded = 0;
        Font_PaletteResourceDestructor(&g_pFontExpScore);
    }
    if (g_bIsFontScoreLoaded)
    {
        g_bIsFontScoreLoaded = 0;
        Font_PaletteResourceDestructor(&g_pFontScore);
    }
    if (g_bIsFontMissMulLoaded)
    {
        g_bIsFontMissMulLoaded = 0;
        Font_PaletteResourceDestructor(&g_pFontMissMul);
    }
    g_CurrentFontResolutionMode = 0;
    g_IsPlayerFontsLoaded = 0;
}


//----- (0046B440) --------------------------------------------------------
void Font_ReLoadResolutionSet(uint8_t target_resolution_mode)
{
    int32_t mode;
    int32_t indentPixels;
    uint8_t paletteId;
    int16_t clutPage;
    int32_t glyphWidth;

    if (target_resolution_mode != 1 && target_resolution_mode != 2)
        sys_FatalEngineError(ERR_INVALID_CASE, 249, target_resolution_mode);
    if (target_resolution_mode != g_CurrentFontResolutionMode)
    {
        if (g_bIsFontBigLoaded)
        {
            g_bIsFontBigLoaded = 0;
            Font_PaletteResourceDestructor(&g_pFontBig);
        }
        if (g_bIsFontSubLoaded)
        {
            g_bIsFontSubLoaded = 0;
            Font_PaletteResourceDestructor(&g_pFontSub);
        }
        if (g_bIsFontStreetLoaded)
        {
            g_bIsFontStreetLoaded = 0;
            Font_PaletteResourceDestructor(&g_pFontStreet);
        }
        if (g_bIsFontPagerLoaded)
        {
            g_bIsFontPagerLoaded = 0;
            Font_PaletteResourceDestructor(&g_pFontPager);
        }
        if (g_bIsFontExpScoreLoaded)
        {
            g_bIsFontExpScoreLoaded = 0;
            Font_PaletteResourceDestructor(&g_pFontExpScore);
        }
        if (g_bIsFontScoreLoaded)
        {
            g_bIsFontScoreLoaded = 0;
            Font_PaletteResourceDestructor(&g_pFontScore);
        }
        if (g_bIsFontMissMulLoaded)
        {
            g_bIsFontMissMulLoaded = 0;
            Font_PaletteResourceDestructor(&g_pFontMissMul);
        }
        g_CurrentFontResolutionMode = 0;
        mode = target_resolution_mode;
        sprintf(g_szStringScratchpad, "..\\gtadata\\big%d.fon", mode);
        Font_LoadIndexedSpriteSheet(&g_pFontBig, g_szStringScratchpad, 0x21u, 0);
        g_bIsFontBigLoaded = 1;
        sprintf(g_szStringScratchpad, "..\\gtadata\\sub%d.fon", mode);
        Font_LoadIndexedSpriteSheet(&g_pFontSub, g_szStringScratchpad, 0x21u, 0);
        g_bIsFontSubLoaded = 1;
        sprintf(g_szStringScratchpad, "..\\gtadata\\street%d.fon", mode);
        Font_LoadIndexedSpriteSheet(&g_pFontStreet, g_szStringScratchpad, 0x21u, 0);
        g_bIsFontStreetLoaded = 1;
        sprintf(g_szStringScratchpad, "..\\gtadata\\pager%d.fon", mode);
        Font_LoadIndexedSpriteSheet(&g_pFontPager, g_szStringScratchpad, 0x21u, 0);
        g_bIsFontPagerLoaded = 1;
        g_CurrentFontResolutionMode = target_resolution_mode;
        if (target_resolution_mode == 2)
        {
            g_HudSpriteIndexOffset = 24;
            g_bIsHighResModeActive = 1;
        }
        else
        {
            g_HudSpriteIndexOffset = 0;
            g_bIsHighResModeActive = 0;
        }
        Font_SelectContext(g_pFontPager);
        indentPixels = 58 * g_CurrentFontResolutionMode;
        glyphWidth = Font_GetGlyphWidth(0x6Eu);
        g_HUDMessageIndentSpaces = indentPixels / glyphWidth;
        HUD_InitializeDirectionalIndicators();
        RenderState_Initialize(&g_RadarBlipWorldX, 0, 0, 0, 0, g_HudSpriteIndexOffset + g_SpriteBaseIndex_Start);
        clutPage = g_HardwareTotalClutPages + 1;
        PhysicsState_SetSpriteVramClut(&g_RadarBlipWorldX, clutPage);
        paletteId = Player_GetHudColorStyle(g_LocalPlayerId);
        PhysicsState_SetPaletteId(&g_RadarBlipWorldX, paletteId);
        RenderState_SetIsTranslucentTrue(&g_RadarBlipWorldX);
        sprintf(g_szStringScratchpad, "..\\gtadata\\expscor%d.fon", mode);
        Font_LoadIndexedSpriteSheet(&g_pFontExpScore, g_szStringScratchpad, 0, 0);
        g_bIsFontExpScoreLoaded = 1;
        sprintf(g_szStringScratchpad, "..\\gtadata\\score%d.fon", mode);
        Font_LoadIndexedSpriteSheet(&g_pFontScore, g_szStringScratchpad, 0, 0);
        g_bIsFontScoreLoaded = 1;
        sprintf(g_szStringScratchpad, "..\\gtadata\\missmul%d.fon", mode);
        Font_LoadIndexedSpriteSheet(&g_pFontMissMul, g_szStringScratchpad, 0, 0);
        g_bIsFontMissMulLoaded = 1;
    }
}

//----- (0046E120) --------------------------------------------------------
void Font_RenderStringRaw(char* pText, FontSpriteSheet* pFont, uint8_t* pDestBuffer, int32_t pitch, char colorStyle)
{
    char* textCursor;
    int32_t lineHeight;
    int x;
    int glyph;
    int32_t width;

    Font_SelectContext(pFont);
    if (Font_IsActiveFontKanji())
    {
        if (!colorStyle)
        {
            g_JapaneseFontGlyphScaleOverride = 71;
            colorStyle = 0;
        }
        else
        {
            if (colorStyle == -115)
                g_JapaneseFontGlyphScaleOverride = 39;
            colorStyle = 0;
        }
    }
    textCursor = pText;
    x = 0;
    lineHeight = Font_GetLineHeight();
    if (colorStyle)
        Font_SetColorStyle(1);
    else
        Font_SetColorStyle(0);
    while (*textCursor)
    {
        glyph = Font_GetNextGlyph(&textCursor);
        width = Font_GetGlyphWidth(glyph);
        if (glyph != ' ' && width)
            Gfx_BlitGlyph(Font_GetGlyphBitmap(glyph), width, lineHeight, &pDestBuffer[x * g_BytesPerPixel], pitch);
        x += width;
    }
}


//----- (0046E1F0) --------------------------------------------------------
void Font_RenderStringWindowedRaw(
    char* pText,
    FontSpriteSheet* pFont,
    uint8_t* pDestBuffer,
    int32_t pitch,
    int32_t scrollXOffset,
    int32_t windowWidth)
{
    Font_SelectContext(pFont);
    Font_RenderStringWindowed(pText, pDestBuffer, pitch, scrollXOffset, windowWidth);
}

//----- (0046E220) --------------------------------------------------------
void Font_RenderStringWindowed(
    char* pText,
    uint8_t* pDestBuffer,
    int32_t pitch,
    int32_t scrollXOffset,
    int32_t windowWidth)
{
    int32_t width;
    int32_t skipped;
    int32_t x;
    int32_t overflow;
    int32_t lineHeight;
    int32_t glyph;
    int32_t firstWidth;
    FontSpriteSheet* pFont;

    skipped = 0;
    x = 0;
    pFont = Font_GetActiveFont();
    lineHeight = Font_GetLineHeight();
    if (g_pFontStreet == pFont || pFont == g_pFontSub || g_FontSheet_JapaneseMaster == pFont)
        Font_SetColorStyle(0);
    else if (g_pFontPager == pFont)
        Font_SetColorStyle(3);
    else
        Gfx_SetActivePalette(0);
    if (*pText)
    {
        if (scrollXOffset >= 0)
        {
            do
            {
                if (!*pText)
                    break;
                skipped += Font_GetGlyphWidth(Font_GetNextGlyph(&pText));
            } while (skipped <= scrollXOffset);
        }
        Font_RewindStringCursor(&pText);
        glyph = Font_PeekNextGlyph(pText);
        firstWidth = Font_GetGlyphWidth(glyph);
        skipped = scrollXOffset - skipped + firstWidth;
        if (skipped < firstWidth)
        {
            if (skipped)
            {
                if (glyph != ' ' && firstWidth)
                    Gfx_BlitGlyphPart(Font_GetGlyphBitmap(glyph), firstWidth, lineHeight, pDestBuffer, pitch, skipped, 0);
                x = firstWidth - skipped;
                Font_AdvanceStringCursor(&pText);
            }
            while (*pText)
            {
                glyph = Font_GetNextGlyph(&pText);
                width = Font_GetGlyphWidth(glyph);
                if (windowWidth < width + x)
                {
                    overflow = x - windowWidth + width;
                    if (overflow != width && glyph != ' ' && width)
                        Gfx_BlitGlyphPart(Font_GetGlyphBitmap(glyph), width, lineHeight, &pDestBuffer[x * g_BytesPerPixel], pitch, 0, overflow);
                    return;
                }
                if (glyph != ' ' && width)
                    Gfx_BlitGlyph(Font_GetGlyphBitmap(glyph), width, lineHeight, &pDestBuffer[x * g_BytesPerPixel], pitch);
                x += width;
            }
        }
    }
}

static __inline void Font_RenderStringRawInline(char* pText, FontSpriteSheet* pFont, uint8_t* pDestBuffer, int32_t pitch, char colorStyle)
{
    char* textCursor;
    int32_t lineHeight;
    int32_t x;
    int32_t glyph;
    int32_t width;

    Font_SelectContext(pFont);
    if (Font_IsActiveFontKanji())
    {
        if (!colorStyle)
        {
            g_JapaneseFontGlyphScaleOverride = 71;
            colorStyle = 0;
        }
        else
        {
            if (colorStyle == -115)
                g_JapaneseFontGlyphScaleOverride = 39;
            colorStyle = 0;
        }
    }
    textCursor = pText;
    x = 0;
    lineHeight = Font_GetLineHeight();
    if (colorStyle)
        Font_SetColorStyle(1);
    else
        Font_SetColorStyle(0);
    while (*textCursor)
    {
        glyph = Font_GetNextGlyph(&textCursor);
        width = Font_GetGlyphWidth(glyph);
        if (glyph != ' ' && width)
            Gfx_BlitGlyph(Font_GetGlyphBitmap(glyph), width, lineHeight, &pDestBuffer[x * g_BytesPerPixel], pitch);
        x += width;
    }
}

//----- (0046E410) --------------------------------------------------------
void Font_RenderStringCentered(char* pText, int32_t targetY)
{
    int32_t x;

    x = (g_UI_ScreenWidth - UI_GetTextWidth(g_pFontSub, pText)) / 2;
    Font_RenderStringRawInline(pText, g_pFontSub, &g_ScanlineBufferTable[targetY][x * g_BytesPerPixel], g_ScreenWidthPitch, 0);
}

static __inline void Font_RenderStringInContextInline(FontSpriteSheet* pFont, char* pText, uint8_t* pDestBuffer, int32_t pitch, int8_t colorStyle)
{
    char* textCursor;
    int32_t x;
    int32_t lineHeight;
    int32_t glyph;
    int32_t width;

    Font_SetActiveFontContext(pFont);
    x = 0;
    textCursor = pText;
    lineHeight = Font_GetLineHeight();
    if (colorStyle)
        Font_SetColorStyle(1);
    else
        Font_SetColorStyle(0);
    while (*textCursor)
    {
        glyph = Font_GetNextGlyph(&textCursor);
        width = Font_GetGlyphWidth(glyph);
        if (glyph != ' ' && width)
            Gfx_BlitGlyph(Font_GetGlyphBitmap(glyph), width, lineHeight, &pDestBuffer[x * g_BytesPerPixel], pitch);
        x += width;
    }
}

//----- (0046E510) --------------------------------------------------------
void HUD_RenderSubtitles()
{
    bool isJapanese;
    int32_t lineHeight;
    int32_t x;
    int32_t y;

    isJapanese = String_IsJapaneseText(g_SubtitleLineBuffer1);
    if (g_SubtitleLineCount >= 2)
    {
        isJapanese |= String_IsJapaneseText(g_SubtitleLineBuffer2);
        if (g_SubtitleLineCount == 3)
            isJapanese |= String_IsJapaneseText(g_SubtitleLineBuffer3);
    }
    if (isJapanese)
        Font_SelectContext(g_pFontBig);
    else
        Font_SetActiveFontContext(g_pFontBig);
    lineHeight = Font_GetLineHeight();

    if (isJapanese)
        x = (g_UI_ScreenWidth - UI_GetTextWidth(g_pFontBig, g_SubtitleLineBuffer1)) / 2;
    else
        x = (g_UI_ScreenWidth - Font_GetStringWidth(g_pFontBig, g_SubtitleLineBuffer1)) / 2;
    y = (g_UI_ScreenHeight + g_SubtitleLineCount * (-1 - lineHeight)) / 4;
    if (isJapanese)
        Font_RenderStringRawInline(g_SubtitleLineBuffer1, g_pFontBig, &g_ScanlineBufferTable[y][x * g_BytesPerPixel], g_ScreenWidthPitch, 0);
    else
        Font_RenderStringInContextInline(g_pFontBig, g_SubtitleLineBuffer1, &g_ScanlineBufferTable[y][x * g_BytesPerPixel], g_ScreenWidthPitch, 0);

    if (g_SubtitleLineCount >= 2)
    {
        if (isJapanese)
            x = (g_UI_ScreenWidth - UI_GetTextWidth(g_pFontBig, g_SubtitleLineBuffer2)) / 2;
        else
            x = (g_UI_ScreenWidth - Font_GetStringWidth(g_pFontBig, g_SubtitleLineBuffer2)) / 2;
        y += lineHeight + 1;
        if (isJapanese)
            Font_RenderStringRawInline(g_SubtitleLineBuffer2, g_pFontBig, &g_ScanlineBufferTable[y][x * g_BytesPerPixel], g_ScreenWidthPitch, 0);
        else
            Font_RenderStringInContextInline(g_pFontBig, g_SubtitleLineBuffer2, &g_ScanlineBufferTable[y][x * g_BytesPerPixel], g_ScreenWidthPitch, 0);

        if (g_SubtitleLineCount == 3)
        {
            if (isJapanese)
                x = (g_UI_ScreenWidth - UI_GetTextWidth(g_pFontBig, g_SubtitleLineBuffer3)) / 2;
            else
                x = (g_UI_ScreenWidth - Font_GetStringWidth(g_pFontBig, g_SubtitleLineBuffer3)) / 2;
            y += lineHeight + 1;
            if (isJapanese)
            {
                Font_SelectContext(g_pFontBig);
                if (Font_IsActiveFontKanji())
                    g_JapaneseFontGlyphScaleOverride = 71;
                Font_RenderStringDirect(g_SubtitleLineBuffer3, &g_ScanlineBufferTable[y][x * g_BytesPerPixel], g_ScreenWidthPitch, 0);
            }
            else
                Font_RenderStringInContextInline(g_pFontBig, g_SubtitleLineBuffer3, &g_ScanlineBufferTable[y][x * g_BytesPerPixel], g_ScreenWidthPitch, 0);
        }
    }
}

//----- (0046EAF0) --------------------------------------------------------
void Font_RenderStringDirect(char* pText, uint8_t* pDestBuffer, int32_t pitch, int8_t colorStyle)
{
    int32_t lineHeight;
    int32_t width;
    int32_t glyph;
    int32_t x;

    x = 0;
    lineHeight = Font_GetLineHeight();
    if (colorStyle)
        Font_SetColorStyle(1);
    else
        Font_SetColorStyle(0);
    while (*pText)
    {
        glyph = Font_GetNextGlyph(&pText);
        width = Font_GetGlyphWidth(glyph);
        if (glyph != ' ' && width)
            Gfx_BlitGlyph(Font_GetGlyphBitmap(glyph), width, lineHeight, &pDestBuffer[x * g_BytesPerPixel], pitch);
        x += width;
    }
}


//----- (0046EB80) --------------------------------------------------------
void Game_DrawHudTimers()
{
    int32_t weapon;
    int32_t spriteIdx;
    int32_t yInset;
    int32_t xInset;
    uint8_t ammo;
    int32_t charWidth;
    int32_t charHeight;
    int16_t frenzyKills;
    uint8_t* pAmmoText;
    int16_t missionTimer;
    int16_t frenzyTimer;
    int32_t screenY;
    sprite_info_struct* pSprite;

    xInset = 0;
    spriteIdx = 0;
    yInset = 0;
    if (g_HUDNeedsRenderUpdate)
        screenY = g_CachedHudBannerHeight;
    else
        screenY = 0;
    weapon = Player_GetCurrentWeapon(g_LocalPlayerId);
    if (weapon)
    {
        Font_SetActiveFontContext(g_pFontSub);
        /* Retail (0046EBD1/0046EBD9) calls both font metrics and never reads the results. */
        charWidth = Font_GetGlyphWidth('0');
        charHeight = Font_GetLineHeight();
        switch (weapon)
        {
        case 1:
            spriteIdx = 0;
            yInset = 9 * g_CurrentFontResolutionMode;
            xInset = 13 * g_CurrentFontResolutionMode;
            break;
        case 2:
            spriteIdx = 1;
            yInset = 10 * g_CurrentFontResolutionMode;
            xInset = 12 * g_CurrentFontResolutionMode;
            break;
        case 3:
            spriteIdx = 2;
            yInset = 7 * g_CurrentFontResolutionMode;
            xInset = 13 * g_CurrentFontResolutionMode;
            break;
        case 4:
            spriteIdx = 3;
            yInset = 10 * g_CurrentFontResolutionMode;
            xInset = 16 * g_CurrentFontResolutionMode;
            break;
        default:
            sys_FatalEngineError(ERR_INVALID_CASE, 343, weapon);
            break;
        }
        ammo = Player_GetWeaponAmmo(g_LocalPlayerId, weapon);
        if (ammo == 100)
        {
            frenzyKills = Player_GetFrenzyKillsRemaining(g_LocalPlayerId);
            sprintf(g_szStringScratchpad, "%d", frenzyKills / 25);
            if (!--g_FrenzyHudBlinkCounter)
                g_FrenzyHudBlinkCounter = 5;
        }
        else
        {
            sprintf(g_szStringScratchpad, "%02.2d", ammo);
        }
        pSprite = Sprite_GetSpriteInfoStruct(g_HudSpriteIndexOffset + spriteIdx + g_bIsHighResModeActive + g_SpriteBaseIndex_Start + 5);
        if (ammo != 100 || (uint8_t)g_FrenzyHudBlinkCounter >= 3)
        {
            Gfx_DrawSpriteInstance(0, screenY, pSprite);
            pAmmoText = &g_ScanlineBufferTable[screenY + pSprite->h - yInset][g_BytesPerPixel * (pSprite->w - xInset)];
            Font_RenderStringInContextInline(g_pFontSub, g_szStringScratchpad, pAmmoText, g_ScreenWidthPitch, 0);
        }
        screenY += pSprite->h + 1;
    }
    HUD_RenderPowerupIcons(&screenY);
    missionTimer = Player_GetMissionTimer(g_LocalPlayerId);
    if (missionTimer != -1)
    {
        sprintf(g_szStringScratchpad, "%d", missionTimer / 25);
        Font_RenderStringInContextInline(g_pFontSub, g_szStringScratchpad, g_ScanlineBufferTable[screenY], g_ScreenWidthPitch, 0);
        Font_SetActiveFontContext(g_pFontSub);
        screenY += Font_GetLineHeight();
    }
    frenzyTimer = Player_GetKillFrenzyTimer(g_LocalPlayerId);
    if (frenzyTimer != -1)
    {
        sprintf(g_szStringScratchpad, "%d", frenzyTimer / 25);
        Font_RenderStringInContextInline(g_pFontSub, g_szStringScratchpad, g_ScanlineBufferTable[screenY], g_ScreenWidthPitch, 0);
        Font_SetActiveFontContext(g_pFontSub);
        Font_GetLineHeight();
    }
}



//----- (0046F010) --------------------------------------------------------
void HUD_RenderPowerupIcons(int* screenY)
{
    int16_t isInvincible;
    int16_t bribeCount;
    int32_t rowHeight;
    int32_t screenX;
    sprite_info_struct* pIcon;

    rowHeight = 0;
    screenX = 0;
    isInvincible = Player_GetIsInvincible(g_LocalPlayerId);
    bribeCount = Player_GetIsArrestLockedTime(g_LocalPlayerId);
#ifdef ATG_ENHANCEMENTS
    /* The vest icon prints this count. Base hearts occupy the first two
       charges, so the icon shows only the extra charges from pickups. */
    if (GameMode_IsModern())
    {
        if (bribeCount > 2)
            bribeCount = (int16_t)(bribeCount - 2);
        else
            bribeCount = 0;
    }
#endif
    if (Player_GetKeepWeaponsPerk(g_LocalPlayerId))
    {
        if (!--g_KeepWeaponsBlinkCounter)
            g_KeepWeaponsBlinkCounter = 5;
        pIcon = Sprite_GetSpriteInfoStruct(
            (g_KeepWeaponsBlinkCounter >= 3u)
            + g_HudSpriteIndexOffset
            + g_bIsHighResModeActive
            + g_SpriteBaseIndex_Start
            + 20);
        Gfx_DrawSpriteInstance(0, *screenY, pIcon);
        screenX = pIcon->w + 1;
        if (pIcon->h + 1 > 0)
            rowHeight = pIcon->h + 1;
    }
    if (bribeCount)
    {
        if (!--g_CopBribeBlinkCounter)
            g_CopBribeBlinkCounter = 5;
        pIcon = Sprite_GetSpriteInfoStruct(
            (g_CopBribeBlinkCounter >= 3u)
            + g_HudSpriteIndexOffset
            + g_bIsHighResModeActive
            + g_SpriteBaseIndex_Start
            + 18);
        Gfx_DrawSpriteInstance(screenX, *screenY, pIcon);
        sprintf(g_szStringScratchpad, "%d", bribeCount);
        Font_RenderStringInContextInline(g_pFontSub, g_szStringScratchpad,
            &g_ScanlineBufferTable[pIcon->h - 5 * g_CurrentFontResolutionMode + *screenY]
                [g_BytesPerPixel * (screenX + pIcon->w - 5 * g_CurrentFontResolutionMode)],
            g_ScreenWidthPitch, 1);
        screenX += pIcon->w + 1;
        if (pIcon->h + 1 > rowHeight)
            rowHeight = pIcon->h + 1;
    }
    if (isInvincible)
    {
        if (!--g_InvincibilityBlinkCounter)
            g_InvincibilityBlinkCounter = 5;
        pIcon = Sprite_GetSpriteInfoStruct(
            (g_InvincibilityBlinkCounter >= 3u)
            + g_HudSpriteIndexOffset
            + g_bIsHighResModeActive
            + g_SpriteBaseIndex_Start
            + 22);
        Gfx_DrawSpriteInstance(screenX, *screenY, pIcon);
        if (pIcon->h + 1 > rowHeight)
            rowHeight = pIcon->h + 1;
    }
    *screenY += rowHeight;
}

//----- (0046F2E0) --------------------------------------------------------
void Scoreboard_UpdateScoresAndMultipliers()
{
    int16_t i; // ax
    int v1; // esi
    int v2; // ebx
    int16_t v3; // ax
    int32_t isLeader; // eax
    int32_t v5; // eax
    int32_t v6; // eax
    int CurrentScore; // eax

    for (i = PlayerList_GetFirstId(); i >= 0; i = PlayerList_GetNextId(v1))
    {
        v1 = i;
        v2 = i;
        v3 = g_PlayerScoreboard[v2].updateTickDivider + 1;
        g_PlayerScoreboard[v2].updateTickDivider = v3;
        if (v3 == 2)
        {
            g_PlayerScoreboard[v2].updateTickDivider = 0;
            isLeader = g_PlayerScoreboard[v2].isLeader;
            if (isLeader == 1)
            {
                v5 = g_PlayerScoreboard[v2].comboMultiplier - 1;
                g_PlayerScoreboard[v2].comboMultiplier = v5;
                if (v5 <= -7)
                    g_PlayerScoreboard[v2].isLeader = 2;
            }
            else if (isLeader == 2)
            {
                v6 = g_PlayerScoreboard[v2].comboMultiplier + 1;
                g_PlayerScoreboard[v2].comboMultiplier = v6;
                if (v6 >= 0)
                    g_PlayerScoreboard[v2].isLeader = 1;
            }
            else
            {
                g_PlayerScoreboard[v2].comboMultiplier = 0;
            }
        }
        CurrentScore = Player_GetCurrentScore(v1);
        sprintf(g_PlayerScoreboard[v2].formattedScoreStr, "%8d", CurrentScore);
    }
}

//----- (0046F3A0) --------------------------------------------------------
void HUD_RenderScoreboardCounters()
{
    int32_t playerCount;
    int32_t playerId;
    int32_t score;
    int32_t j;
    int32_t k;
    int32_t y;
    int32_t livesY;
    int32_t crop;
    int32_t glyphCount;
    int32_t fragLength;
    int32_t charIndex;
    int32_t fragX;
    int16_t digits;
    char nextGlyph;
    int32_t maxScore;
    int32_t scoreWidth;
    char c;
    char Buffer[4];
    int32_t netPlayerId;
    int32_t temp;
    int32_t x;
    uint32_t glyphWidth;
    uint32_t multWidth;
    char* ppScoreStr;
    int32_t lineHeight;
    FontSpriteSheet* pFont;
    int32_t glyph;
    uint32_t width;
    char* ppLivesStr;
    int16_t* ppScrollOffsets;

    maxScore = 0;
    playerCount = 0;
    for (playerId = PlayerList_GetFirstId(); playerId >= 0; playerId = PlayerList_GetNextId(playerId))
    {
        ++playerCount;
        score = g_PlayerScoreboard[playerId].currentScore = Player_GetCurrentScore(playerId);
        if (score > maxScore)
            maxScore = score;
    }
    if (playerCount > 1)
    {
        for (playerId = PlayerList_GetFirstId(); playerId >= 0; playerId = PlayerList_GetNextId(playerId))
        {
            if (g_PlayerScoreboard[playerId].currentScore == maxScore && g_PlayerScoreboard[playerId].currentScore)
            {
                if (!g_PlayerScoreboard[playerId].isLeader)
                    g_PlayerScoreboard[playerId].isLeader = 1;
            }
            else
            {
                g_PlayerScoreboard[playerId].isLeader = 0;
                g_PlayerScoreboard[playerId].comboMultiplier = 0;
            }
        }
    }
    for (netPlayerId = PlayerList_GetFirstId(); netPlayerId >= 0; netPlayerId = PlayerList_GetNextId(netPlayerId))
    {
        if (!g_PlayerScoreboard[netPlayerId].isHudVisible)
            continue;
        temp = 1;
        Font_SelectContext(g_pFontScore);
        glyphWidth = Font_GetGlyphWidth(0);
        lineHeight = Font_GetLineHeight();
        Font_SelectContext(g_pFontMissMul);
        multWidth = Font_GetGlyphWidth(0);
        Font_GetLineHeight();
        Player_GetHudRenderPointers(netPlayerId, &ppScoreStr, &ppScrollOffsets, &ppLivesStr);
        Font_SetColorStyle(Player_GetHudColorStyle(Player_IsTargetScoreMet(netPlayerId) ? 2 : netPlayerId));
        y = netPlayerId * lineHeight;
        x = -9 * glyphWidth;
        for (j = 0; j < 9; j++)
        {
            crop = ppScrollOffsets[j] * lineHeight / 16;
            if (temp)
            {
                c = ppScoreStr[j];
                if (c != '0' || j == 8)
                {
                    temp = x + g_UI_ScreenWidth;
                    pFont = g_pFontScore;
                    glyph = c - '0';
                    Font_SelectContext(pFont);
                    width = Font_GetGlyphWidth(glyph);
                    if (width)
                        Gfx_BlitGlyph(Font_GetGlyphBitmap(glyph), width, pFont->charHeight - crop,
                            &g_ScanlineBufferTable[y + crop][temp * g_BytesPerPixel], g_ScreenWidthPitch);
                    temp = 0;
                }
            }
            else
            {
                Font_RenderSingleGlyphVerticallyCropped(ppScoreStr[j] - '0', g_pFontScore, g_UI_ScreenWidth + x, y + crop, 0, crop);
            }
            if (crop > 0)
            {
                c = ppScoreStr[j];
                if (c == '9')
                    nextGlyph = 0;
                else
                    nextGlyph = c - '/';
                Font_RenderSingleGlyphVerticallyCropped(nextGlyph, g_pFontScore, g_UI_ScreenWidth + x, y, lineHeight - crop, 0);
            }
            x += glyphWidth;
        }
        for (k = 0; k < 9; k++)
        {
            if (ppScoreStr[k] != '0' || k == 8)
                break;
        }
        digits = 9 - k;
        if (g_GamePlayerCount == 1)
            livesY = y + 6 * g_CurrentFontResolutionMode;
        else
            livesY = y + 4 * g_CurrentFontResolutionMode;
        scoreWidth = glyphWidth * digits;
        Font_RenderSingleGlyphVerticallyCropped(ppLivesStr[1] - '0', g_pFontMissMul, g_UI_ScreenWidth - scoreWidth - multWidth, livesY, 0, 0);
        glyphCount = 2;
        if (ppLivesStr[0] != '0')
        {
            Font_RenderSingleGlyphVerticallyCropped(ppLivesStr[0] - '0', g_pFontMissMul, g_UI_ScreenWidth - 2 * multWidth - scoreWidth, livesY, 0, 0);
            glyphCount = 3;
        }
        temp = multWidth * glyphCount;
        Font_RenderSingleGlyphVerticallyCropped(10, g_pFontMissMul, g_UI_ScreenWidth - scoreWidth - temp, livesY, 0, 0);
        if (g_GamePlayerCount > 1)
        {
            sprintf(g_szStringScratchpad, "%d", Player_GetFragCount(netPlayerId));
            fragLength = strlen(g_szStringScratchpad);
            fragX = g_UI_ScreenWidth - (digits + fragLength) * glyphWidth - temp;
            for (charIndex = 0; charIndex < fragLength; fragX += glyphWidth)
                Font_RenderSingleGlyphVerticallyCropped(g_szStringScratchpad[charIndex++] - '0', g_pFontScore, fragX, y, 0, 0);
        }
        else
        {
            Font_SetColorStyle(Player_GetHudColorStyle(1));
#ifdef ATG_ENHANCEMENTS
            if (GameMode_IsModern())
            {
                GameMode_DrawHealthHud(g_UI_ScreenWidth, y + lineHeight, lineHeight);
            }
            else
#endif
            {
            score = (char)Player_GetLivesCount(0);
            if (score == -1)
                strcpy(Buffer, s_strcpy_doublecolon);
            else
                sprintf(Buffer, "%02d", score);
            Font_RenderSingleGlyphVerticallyCropped(Buffer[1] - '0', g_pFontMissMul, g_UI_ScreenWidth - scoreWidth - multWidth, y, 0, 0);
            glyphCount = 2;
            if (Buffer[0] != '0')
            {
                Font_RenderSingleGlyphVerticallyCropped(Buffer[0] - '0', g_pFontMissMul, g_UI_ScreenWidth - scoreWidth - temp, y, 0, 0);
                glyphCount = 3;
            }
            Font_RenderSingleGlyphVerticallyCropped(10, g_pFontMissMul, g_UI_ScreenWidth - multWidth * glyphCount - scoreWidth, y, 0, 0);
            }
        }
    }
}

//----- (0046F900) --------------------------------------------------------
void Font_RenderSingleGlyphVerticallyCropped(
    int32_t glyphCode,
    FontSpriteSheet* pFont,
    int32_t screenX,
    int32_t screenY,
    int32_t topCrop,
    int32_t bottomCrop)
{
    int32_t width;

    Font_SelectContext(pFont);
    width = Font_GetGlyphWidth(glyphCode);
    if (width)
        Gfx_BlitGlyph(&Font_GetGlyphBitmap(glyphCode)[topCrop * width], width,
            pFont->charHeight - bottomCrop - topCrop,
            &g_ScanlineBufferTable[screenY][screenX * g_BytesPerPixel], g_ScreenWidthPitch);
}

//----- (0046F980) --------------------------------------------------------
void HUD_RenderActiveWidgets()
{
    int32_t xC;
    int32_t h;
    char* cursorC;
    int32_t widthA;
    int32_t i;
    int32_t widthB;
    int32_t widthC;
    int32_t spriteX;
    int32_t xB;
    int32_t screenY;
    char* cursorB;
    int32_t pitch;
    int32_t windowWidth;
    int8_t colorStyle;
    int32_t lineHeightB;
    uint8_t* pDest;
    int32_t xA;
    int32_t lineHeightA;
    int32_t glyphA;
    sprite_info_struct* pSprite;
    sprite_info_struct* pSprite2;
    int32_t lineHeightC;
    int32_t glyphB;
    int32_t glyphC;
    char* cursorA;
    char* cursorD;
    int32_t xD;
    int32_t lineHeightD;
    int32_t lineGap;

    if (g_IsLocalPlayerWanted)
        screenY = 10 * g_CurrentFontResolutionMode;
    else
        screenY = 0;
    for (i = 2; i >= 0; --i)
    {
        if (!g_ActiveUiWidgetsArray[i].isActive)
            continue;
        if (g_ActiveUiWidgetsArray[i].fontResolution != g_CurrentFontResolutionMode)
        {
            g_ActiveUiWidgetsArray[i].fontResolution = g_CurrentFontResolutionMode;
            if (g_ActiveUiWidgetsArray[i].isJapaneseRenderPath)
            {
                if (g_ActiveUiWidgetsArray[i].messageType == 2)
                    g_ActiveUiWidgetsArray[i].textWidth = UI_GetTextWidth(g_pFontStreet, g_ActiveUiWidgetsArray[i].textBuffer);
                else
                    g_ActiveUiWidgetsArray[i].textWidth = UI_GetTextWidth(g_pFontSub, g_ActiveUiWidgetsArray[i].textBuffer);
            }
            else if (g_ActiveUiWidgetsArray[i].messageType == 2)
            {
                g_ActiveUiWidgetsArray[i].textWidth = Font_GetStringWidth(g_pFontStreet, g_ActiveUiWidgetsArray[i].textBuffer);
            }
            else
            {
                g_ActiveUiWidgetsArray[i].textWidth = Font_GetStringWidth(g_pFontSub, g_ActiveUiWidgetsArray[i].textBuffer);
            }
        }
        switch (g_ActiveUiWidgetsArray[i].messageType)
        {
        case 2:
            pSprite = Sprite_GetSpriteInfoStruct(g_HudSpriteIndexOffset + g_SpriteBaseIndex_Start + 1);
            if (g_bIsHighResModeActive == 1)
            {
                pSprite2 = Sprite_GetSpriteInfoStruct(g_HudSpriteIndexOffset + g_SpriteBaseIndex_Start + 2);
                spriteX = (g_UI_ScreenWidth - pSprite2->w - pSprite->w) / 2;
                Gfx_DrawSpriteInstance(spriteX, screenY, pSprite);
                Gfx_DrawSpriteInstance(spriteX + pSprite->w, screenY, pSprite2);
            }
            else
            {
                Gfx_DrawSpriteInstance((g_UI_ScreenWidth - pSprite->w) / 2, screenY, pSprite);
            }
            h = pSprite->h;
            if (g_ActiveUiWidgetsArray[i].isJapaneseRenderPath)
            {
                colorStyle = 0;
                pitch = g_ScreenWidthPitch;
                pDest = &g_ScanlineBufferTable[screenY + 2 * g_CurrentFontResolutionMode][g_BytesPerPixel
                    * ((g_UI_ScreenWidth - (uint16_t)g_ActiveUiWidgetsArray[i].textWidth) / 2)];
                Font_SelectContext(g_pFontStreet);
                if (Font_IsActiveFontKanji())
                {
                    g_JapaneseFontGlyphScaleOverride = 71;
                    colorStyle = 0;
                }
                cursorC = g_ActiveUiWidgetsArray[i].textBuffer;
                xC = 0;
                lineHeightC = Font_GetLineHeight();
                if (colorStyle)
                    Font_SetColorStyle(1);
                else
                    Font_SetColorStyle(0);
                while (*cursorC)
                {
                    glyphC = Font_GetNextGlyph(&cursorC);
                    widthC = Font_GetGlyphWidth(glyphC);
                    if (glyphC != ' ' && widthC)
                        Gfx_BlitGlyph(Font_GetGlyphBitmap(glyphC), widthC, lineHeightC, &pDest[xC * g_BytesPerPixel], pitch);
                    xC += widthC;
                }
            }
            else
            {
                pitch = g_ScreenWidthPitch;
                pDest = &g_ScanlineBufferTable[screenY + 2 * g_CurrentFontResolutionMode][g_BytesPerPixel
                    * ((g_UI_ScreenWidth - (uint16_t)g_ActiveUiWidgetsArray[i].textWidth) / 2)];
                Font_SetActiveFontContext(g_pFontStreet);
                cursorD = g_ActiveUiWidgetsArray[i].textBuffer;
                xD = 0;
                lineHeightD = Font_GetLineHeight();
                Font_SetColorStyle(0);
                while (*cursorD)
                {
                    glyphC = Font_GetNextGlyph(&cursorD);
                    widthC = Font_GetGlyphWidth(glyphC);
                    if (glyphC != ' ' && widthC)
                        Gfx_BlitGlyph(Font_GetGlyphBitmap(glyphC), widthC, lineHeightD, &pDest[xD * g_BytesPerPixel], pitch);
                    xD += widthC;
                }
            }
            break;
        case 200:
            pSprite = Sprite_GetSpriteInfoStruct(g_HudSpriteIndexOffset + g_bIsHighResModeActive + g_SpriteBaseIndex_Start + 2);
            Gfx_DrawSpriteInstance((g_UI_ScreenWidth - pSprite->w) / 2, screenY, pSprite);
            h = pSprite->h;
            if (g_ActiveUiWidgetsArray[i].isJapaneseRenderPath)
            {
                if (g_CurrentFontResolutionMode == 1)
                    lineGap = 2;
                else
                    lineGap = 4;
                windowWidth = pSprite->w - 6 * g_CurrentFontResolutionMode;
                pitch = g_ScreenWidthPitch;
                pDest = &g_ScanlineBufferTable[screenY + g_CurrentFontResolutionMode * lineGap][g_BytesPerPixel
                    * ((g_UI_ScreenWidth - (uint16_t)g_ActiveUiWidgetsArray[i].textWidth) / 2)];
                Font_SelectContext(g_pFontSub);
            }
            else
            {
                windowWidth = pSprite->w - 6 * g_CurrentFontResolutionMode;
                pitch = g_ScreenWidthPitch;
                pDest = &g_ScanlineBufferTable[screenY + 3 * g_CurrentFontResolutionMode][g_BytesPerPixel
                    * ((g_UI_ScreenWidth - (uint16_t)g_ActiveUiWidgetsArray[i].textWidth) / 2)];
                Font_SetActiveFontContext(g_pFontSub);
            }
            Font_RenderStringWindowed(g_ActiveUiWidgetsArray[i].textBuffer, pDest, pitch, 0, windowWidth);
            break;
        default:
            if (g_ActiveUiWidgetsArray[i].isJapaneseRenderPath)
            {
                Font_SelectContext(g_pFontSub);
                pitch = g_ScreenWidthPitch;
                colorStyle = -115;
                pDest = &g_ScanlineBufferTable[screenY][g_BytesPerPixel
                    * ((g_UI_ScreenWidth - (uint16_t)g_ActiveUiWidgetsArray[i].textWidth) / 2)];
                Font_SelectContext(g_pFontSub);
                if (Font_IsActiveFontKanji())
                {
                    g_JapaneseFontGlyphScaleOverride = 39;
                    colorStyle = 0;
                }
                cursorA = g_ActiveUiWidgetsArray[i].textBuffer;
                xA = 0;
                lineHeightA = Font_GetLineHeight();
                if (colorStyle)
                    Font_SetColorStyle(1);
                else
                    Font_SetColorStyle(0);
                while (*cursorA)
                {
                    glyphA = Font_GetNextGlyph(&cursorA);
                    widthA = Font_GetGlyphWidth(glyphA);
                    if (glyphA != ' ' && widthA)
                        Gfx_BlitGlyph(Font_GetGlyphBitmap(glyphA), widthA, lineHeightA, &pDest[xA * g_BytesPerPixel], pitch);
                    xA += widthA;
                }
            }
            else
            {
                Font_SetActiveFontContext(g_pFontSub);
                pitch = g_ScreenWidthPitch;
                pDest = &g_ScanlineBufferTable[screenY][g_BytesPerPixel
                    * ((g_UI_ScreenWidth - (uint16_t)g_ActiveUiWidgetsArray[i].textWidth) / 2)];
                Font_SetActiveFontContext(g_pFontSub);
                cursorB = g_ActiveUiWidgetsArray[i].textBuffer;
                xB = 0;
                lineHeightB = Font_GetLineHeight();
                Font_SetColorStyle(1);
                while (*cursorB)
                {
                    glyphB = Font_GetNextGlyph(&cursorB);
                    widthB = Font_GetGlyphWidth(glyphB);
                    if (glyphB != ' ' && widthB)
                        Gfx_BlitGlyph(Font_GetGlyphBitmap(glyphB), widthB, lineHeightB, &pDest[xB * g_BytesPerPixel], pitch);
                    xB += widthB;
                }
            }
            h = Font_GetLineHeight();
            break;
        }
        screenY += h + 2;
    }
}


//----- (00470040) --------------------------------------------------------
void HUD_RenderWantedLevelIcons()
{
    int32_t x;
    int32_t i;
    sprite_info_struct* pFlashIcon;
    sprite_info_struct* pIcon;
    int32_t count;
    int32_t spacing;

    pIcon = Sprite_GetSpriteInfoStruct(g_HudSpriteIndexOffset + g_bIsHighResModeActive + g_SpriteBaseIndex_Start + 16);
    pFlashIcon = Sprite_GetSpriteInfoStruct(g_HudSpriteIndexOffset + g_bIsHighResModeActive + g_SpriteBaseIndex_Start + 17);
    count = 0;
    spacing = pIcon->w + 1;
    switch (g_CachedWantedLevel)
    {
    case 0:
        count = 0;
        break;
    case 1:
        count = 1;
        break;
    case 2:
        count = 2;
        break;
    case 3:
        count = 3;
        break;
    case 4:
        count = 4;
        break;
    default:
        sys_FatalEngineError(ERR_INVALID_CASE, 370, g_CachedWantedLevel);
    }
    x = (g_CanvasWidth - spacing * count) / 2;
    for (i = 0; i < count; i++)
    {
        if (!g_WantedLevelIconFlashState[i])
            Gfx_DrawSpriteInstance(x, 0, pIcon);
        else
            Gfx_DrawSpriteInstance(x, 0, pFlashIcon);
        if (--g_WantedLevelIconFlashTimer[i] == 0)
        {
            g_WantedLevelIconFlashTimer[i] = 2;
            if (g_WantedLevelIconFlashState[i] == 0)
                g_WantedLevelIconFlashState[i] = 1;
            else
                g_WantedLevelIconFlashState[i] = 0;
        }
        x += spacing;
    }
}

//----- (00470170) --------------------------------------------------------
void HUD_DrawActiveDispatchBanner()
{
    int wrapWidth;
    int spriteOffset = 0;
    sprite_info_struct* pSprite;
    int lineHeight;

    switch (g_ActiveNotificationDispatchChannel)
    {
    case 0: spriteOffset = 11; break;
    case 1: spriteOffset = 10; break;
    case 2: spriteOffset = 12; break;
    case 3: spriteOffset = 14; break;
    case 4: spriteOffset = 13; break;
    case 5: spriteOffset = 15; break;
    default:
        sys_FatalEngineError(ERR_INVALID_CASE, 361, g_ActiveNotificationDispatchChannel);
        break;
    }

    pSprite = Sprite_GetSpriteInfoStruct(spriteOffset +
        (g_SpriteBaseIndex_Start + g_bIsHighResModeActive + g_HudSpriteIndexOffset));

    Font_SelectContext(g_pFontSub);
    lineHeight = Font_GetLineHeight();

    if (g_CachedCanvasWidth != g_CanvasWidth)
    {
        if (G_IsJapaneseFontEnabled)
            wrapWidth = g_CanvasWidth - pSprite->w;
        else
            wrapWidth = g_CanvasWidth - pSprite->w - 2;
        g_CachedCanvasWidth = g_CanvasWidth;
        g_DispatchWordWrapResult = Font_WordWrapString(g_DispatchTextBuffer, wrapWidth, &g_TotalWrappedLineCount);
    }

    /* Text is drawn upward from the bottom row; Japanese fonts skip the 2px gap. */
    if (G_IsJapaneseFontEnabled)
        Font_RenderString(g_DispatchWordWrapResult, g_pFontSub,
            g_ScanlineBufferTable[g_UI_ScreenHeight + (int)g_TotalWrappedLineCount * (1 - lineHeight) - 1]
            + g_BytesPerPixel * pSprite->w,
            g_ScreenWidthPitch, 0);
    else
        Font_RenderString(g_DispatchWordWrapResult, g_pFontSub,
            g_ScanlineBufferTable[g_UI_ScreenHeight + (int)g_TotalWrappedLineCount * (1 - lineHeight) - 1]
            + g_BytesPerPixel * (pSprite->w + 2),
            g_ScreenWidthPitch, 0);

    Gfx_DrawSpriteInstance(0, g_UI_ScreenHeight - pSprite->h, pSprite);
}

//----- (00470B60) --------------------------------------------------------
void HUD_UpdateObjectiveArrowVector(
    RenderState* pRender,
    TargetTrackingContext* pTracking,
    int* animationState)
{
    int32_t offset;
    int32_t targetX;
    int32_t dy;
    TrackingTargetContext* pPlayer;
    MapRect* pView;
    int32_t dx;
    int32_t targetY;
    int32_t dist;

    offset = 0;
    switch (pTracking->targetType)
    {
    case TARGET_TYPE_VEHICLE:
        memcpy(&g_TrackingCoordsScratchpad, Vehicle_GetTrackingFromVehicle(pTracking->associatedPoolId), sizeof(g_TrackingCoordsScratchpad));
        break;
    case TARGET_TYPE_LOCATION:
        g_TrackingCoordsScratchpad.world_pos_x = pTracking->forcedWorldX;
        g_TrackingCoordsScratchpad.world_pos_y = pTracking->forcedWorldY;
        g_TrackingCoordsScratchpad.world_pos_z_delta = pTracking->forcedWorldZ;
        break;
    case TARGET_TYPE_PEDESTRIAN:
        memcpy(&g_TrackingCoordsScratchpad, Ped_GetTrackingFromPed(pTracking->associatedPoolId), sizeof(g_TrackingCoordsScratchpad));
        break;
    case TARGET_TYPE_PLAYER:
        memcpy(&g_TrackingCoordsScratchpad, Player_ResolveLastValidTrackingContext(pTracking->associatedPoolId), sizeof(g_TrackingCoordsScratchpad));
        break;
    default:
        sys_FatalEngineError(ERR_INVALID_CASE, 92, pTracking->targetType);
    }
    pPlayer = Player_ResolveTrackingContext(g_LocalPlayerId);
    pView = Player_GetViewBoundsPtr(g_LocalPlayerId);
    switch (pTracking->arrowIconStyle)
    {
    case 0:
        offset = 32;
        break;
    case 1:
        offset = 38;
        break;
    case 2:
        offset = 6 * pTracking->associatedPoolId + 38;
        break;
    default:
        sys_FatalEngineError(ERR_INVALID_CASE, 514, pTracking->targetType);
    }
    pRender->angle = Math_Atan2_FixedPoint(
        pPlayer->world_pos_y - g_TrackingCoordsScratchpad.world_pos_y,
        pPlayer->world_pos_x - g_TrackingCoordsScratchpad.world_pos_x);
    targetX = g_TrackingCoordsScratchpad.world_pos_x >> 16;
    targetY = g_TrackingCoordsScratchpad.world_pos_y >> 16;
    if (pView->min_x <= targetX && pView->min_y <= targetY && pView->max_x >= targetX && pView->max_y >= targetY)
    {
        dy = abs((pPlayer->world_pos_y >> 16) - targetY) - offset;
        dx = abs((pPlayer->world_pos_x >> 16) - (g_TrackingCoordsScratchpad.world_pos_x >> 16)) - offset;
        /* retail selects the larger by address (lea/jg/lea at 00470CCF), keeping dx/dy in memory */
        dist = *(dx > dy ? &dx : &dy);
        if (dist < 0)
            dist = 0;
        if ((g_CameraWorldZ >> 2) + offset + *animationState < dist - offset)
            *animationState += 8;
        else
            *animationState = dist - (g_CameraWorldZ >> 2) - offset;
        pRender->worldX = pPlayer->world_pos_x - g_SineTable[pRender->angle] * ((g_CameraWorldZ >> 2) + *animationState + offset);
        pRender->worldY = pPlayer->world_pos_y - g_SineTable[pRender->angle + 256] * ((g_CameraWorldZ >> 2) + *animationState + offset);
        pRender->worldZ = pPlayer->world_pos_z_delta;
        return;
    }
    if (*animationState > 0)
    {
        *animationState -= 8;
        if (*animationState < 0)
            *animationState = 0;
    }
    else if (*animationState < 0)
    {
        *animationState = 0;
    }
    pRender->worldX = pPlayer->world_pos_x - g_SineTable[pRender->angle] * ((g_CameraWorldZ >> 2) + *animationState + offset);
    pRender->worldY = pPlayer->world_pos_y - g_SineTable[pRender->angle + 256] * ((g_CameraWorldZ >> 2) + *animationState + offset);
    pRender->worldZ = pPlayer->world_pos_z_delta;
}

//----- (00470300) --------------------------------------------------------
void Font_RenderString(
    char* pTextCursor,
    FontSpriteSheet* pFont,
    uint8_t* destBuffer,
    int32_t pitch,
    int8_t colorStyle)
{
    int32_t x;
    int32_t lineHeight;
    int32_t glyph;
    int32_t width;

    x = 0;
    Font_SelectContext(pFont);
    if (Font_IsActiveFontKanji())
    {
        if (!colorStyle)
            g_JapaneseFontGlyphScaleOverride = 71;
        else if (colorStyle == -115)
            g_JapaneseFontGlyphScaleOverride = 39;
        colorStyle = 0;
    }
    lineHeight = Font_GetLineHeight();
    if (colorStyle)
        Font_SetColorStyle(1);
    else
        Font_SetColorStyle(0);
    while (*pTextCursor)
    {
        glyph = Font_GetNextGlyph(&pTextCursor);
        switch (glyph)
        {
        case '\n':
            x = 0;
            destBuffer += g_BytesPerPixel * (lineHeight - 1) * pitch;
            break;
        case ' ':
            x += Font_GetGlyphWidth(glyph);
            break;
        default:
            width = Font_GetGlyphWidth(glyph);
            if (width)
            {
                Gfx_BlitGlyph(Font_GetGlyphBitmap(glyph), width, lineHeight, &destBuffer[x * g_BytesPerPixel], pitch);
                x += width;
            }
            break;
        }
    }
}

//----- (00470400) --------------------------------------------------------
void UI_DrawVideoOptionsMenu(void)
{
    int32_t startY;
    MenuDisplayModeEntry* entry;
    uint8_t colorStyle;
    int16_t currentCategory;
    int32_t startX;
    int32_t x;
    int32_t y;
    int32_t columnWidth;
    int32_t i;
    uint16_t category;
    int32_t rowIndex;

    currentCategory = -1;
    rowIndex = 0;
    if (g_SubMenuSelectionIndex == -1)
        g_SubMenuSelectionIndex = (uint8_t)Video_GetCurrentDisplayModeIdx();

    columnWidth = Font_GetStringWidth(g_pFontSub, g_VideoMenuContext[0].modeLabel) + 16;
    startY = (g_UI_ScreenHeight + (-2 - g_pFontSub->charHeight) * g_MenuMaxItemTextLength) / 2;
    startX = (g_UI_ScreenWidth - g_SubMenuTotalLineCount * columnWidth) / 2;

    for (i = 0; i < g_MenuTotalOptionsCount; i++)
    {
        entry = &g_VideoMenuContext[i];
        category = entry->colorCategory;
        if (currentCategory != category)
        {
            rowIndex = 0;
            currentCategory = category;
        }
        x = category * columnWidth + startX;
        y = (g_pFontSub->charHeight + 2) * rowIndex + startY;
        if (g_SubMenuSelectionIndex == i)
            colorStyle = 0;
        else
            colorStyle = 0x8D;
        Font_RenderStringInContextInline(g_pFontSub, entry->modeLabel, g_ScanlineBufferTable[y] + g_BytesPerPixel * x, g_ScreenWidthPitch, colorStyle);
        rowIndex++;
    }
}

//----- (00470E00) --------------------------------------------------------
void HUD_TickNotificationTimers(void)
{
    int32_t i;
    int32_t j;
    int32_t k;
    int32_t activeIdx;
    int32_t oldestSlot;
    int32_t timer;
    uint32_t minCreationSeq;
    int32_t lineState;
    uint16_t remSeconds;
    char* pCursorChar;

    /* -------------------------------------------------------------------- */
    /* 1. Subframe Countdown & Timer Refresh for Active Countdowns          */
    /* -------------------------------------------------------------------- */
    for (i = 0; i < 16; ++i)
    {
        if (g_HUDMessageLineArray[i].lineState == 5)
        {
            Audio_SetMuteSystemFlagTrue();
            if (--g_HUDMessageLineArray[i].subframeTimer == 0)
            {
                g_HUDMessageLineArray[i].subframeTimer = 25;
                remSeconds = g_HUDMessageLineArray[i].secondsRemaining - 1;
                g_HUDMessageLineArray[i].secondsRemaining = remSeconds;

                sprintf(&g_HUDMessageLineArray[i].textBuffer[g_HUDMessageLineArray[i].textLength], "%d", remSeconds);

                if (g_HUDMessageLineArray[i].secondsRemaining <= 0)
                {
                    g_HUDMessageLineArray[i].lineState = 0;
                    Audio_SetMuteSystemFlagFalse();
                }
            }
        }
    }

    /* -------------------------------------------------------------------- */
    /* 2. Find Available Inactive Message Slot                              */
    /* -------------------------------------------------------------------- */
    activeIdx = g_HUDOldestMessageId;
    if (g_HUDMessageLineArray[activeIdx].lineState == 5)
    {
        for (j = 0; j < 16; ++j)
        {
            g_HUDOldestMessageId = activeIdx;
            if (g_HUDMessageLineArray[j].lineState == 0)
            {
                activeIdx = j;
            }
        }
    }

    /* -------------------------------------------------------------------- */
    /* 3. Text Scrolling & Display Lifetime Updates                         */
    /* -------------------------------------------------------------------- */
    timer = g_HUDMessageLineArray[activeIdx].displayTimer + g_UiScrollSpeedMultiplier;
    g_HUDMessageLineArray[activeIdx].displayTimer = timer;

    if (g_HUDMessageLineArray[activeIdx].lineState == 5)
    {
        if (g_HUDMessageLineArray[activeIdx].maxScrollLimit < timer)
        {
            g_HUDMessageLineArray[activeIdx].displayTimer = g_HUDMessageLineArray[activeIdx].maxScrollLimit;
        }
    }

    if (g_HUDMessageLineArray[activeIdx].displayTimer > g_HUDMessageLineArray[activeIdx].scrollProgressPixels)
    {
        g_HUDMessageLineArray[activeIdx].displayTimer = g_HUDMessageLineArray[activeIdx].scrollProgressPixels;
    }

    if (g_HUDMessageLineArray[activeIdx].displayTimer == g_HUDMessageLineArray[activeIdx].scrollProgressPixels)
    {
        if (g_HUDMessageLineArray[activeIdx].lineState == 3)
        {
            g_HUDMessageLineArray[activeIdx].displayTimer = g_HUDMessageLineArray[activeIdx].scrollProgressPixels - 1;
        }
        else
        {
            g_HUDOldestMessageId = activeIdx;
            g_HUDEvictionTargetIdx = activeIdx;
            g_HUDMessageLineArray[activeIdx].lineState = 1;
            minCreationSeq = (uint32_t)-1;
            oldestSlot = -1;
            for (k = 0; k < 16; ++k)
            {
                lineState = g_HUDMessageLineArray[k].lineState;
                if (lineState == 3)
                {
                    oldestSlot = k;
                    break;
                }
                if ((lineState == 0 || lineState == 5)
                    && g_HUDMessageLineArray[k].creationSequenceId < minCreationSeq)
                {
                    minCreationSeq = g_HUDMessageLineArray[k].creationSequenceId;
                    oldestSlot = k;
                }
            }
            activeIdx = oldestSlot;

            if (activeIdx == -1)
            {
                g_HUDBufferDirty = 0;
                g_HUDNeedsRenderUpdate = 0;
                g_HUDVisibilityActive = 0;
            }
        }
    }

    /* -------------------------------------------------------------------- */
    /* 4. Text Entry Blinking Cursor Animation                              */
    /* -------------------------------------------------------------------- */
    if (g_HUDVisibilityActive)
    {
        if (--g_CursorBlinkFrameCounter <= 0)
        {
            g_CursorBlinkFrameCounter = 5;
            g_IsCursorVisible = (g_IsCursorVisible == 0);
        }
    }

    g_HUDOldestMessageId = activeIdx;

#ifdef ATG_ENHANCEMENTS
    /* Host fix: retail reads slot -1 here when no message line is active. */
    if (activeIdx != -1 && g_HUDMessageLineArray[activeIdx].lineState == 3)
#else
    if (g_HUDMessageLineArray[activeIdx].lineState == 3)
#endif
    {
        pCursorChar = &g_HUDMessageLineArray[activeIdx].textBuffer[g_HUDMessageLineArray[activeIdx].textLength - 1];

        if (*pCursorChar == '_')
        {
            *pCursorChar = ' ';
        }
        else
        {
            *pCursorChar = '_';
        }
    }
}

//----- (00470600) --------------------------------------------------------
void HUD_ProcessFrameUpdates(void)
{
    /* All local variables declared strictly at top of block for MSVC 4.2 (C89 compliance) */
    int LocationNameAtCoordinates;
    int i;
    int j;
    int k;
    int16_t rotation_heading;
    int16_t WantedPoints;

    TrackingTargetContext* v3;
    TrackingTargetContext* pTarget;
    TrackingTargetContext* v5;
    TrackingTargetContext* v7;
    TrackingTargetContext* v8;

    TargetTrackingContext a2;

    if (g_IsLocationDisplayEnabled)
    {
        LocationNameAtCoordinates = Map_GetLocationNameAtCoordinates(
            g_CameraWorldX >> 6,
            g_CameraWorldY >> 6,
            g_HudMapLocationName);
        if (LocationNameAtCoordinates == g_LastLocationZoneId && !g_ForceLocationBannerUpdate
            || (g_LastLocationZoneId = LocationNameAtCoordinates,
                g_ForceLocationBannerUpdate = 0,
                g_ShowLocationBanner = 1,
                LocationNameAtCoordinates == -1))
        {
            g_ShowLocationBanner = 0;
        }
    }

    if (g_IsHudTextLayerRendering)
    {
        /* Clean array loop across all 3 notification slots */
        for (i = 0; i < 3; ++i)
        {
            if (g_ActiveUiWidgetsArray[i].isActive)
            {
                if (!g_ActiveUiWidgetsArray[i].displayTimer)
                {
                    g_ActiveUiWidgetsArray[i].isActive = 0;
                    if (!--g_ActiveNotificationCount)
                    {
                        g_IsUiSystemActive = 0;
                        g_IsHudTextLayerRendering = 0;
                        break;
                    }
                }
                else
                {
                    --g_ActiveUiWidgetsArray[i].displayTimer;
                }
            }
        }
    }

    if (g_IsObjectiveArrowActive)
    {
        pTarget = Mission_ResolveTargetCoordinates(&g_GlobalTrackingContext);
        v3 = Player_ResolveTrackingContext(g_LocalPlayerId);
        Player_GetViewBoundsPtr(g_LocalPlayerId);
        if (v3->world_pos_x != pTarget->world_pos_x
            || v3->world_pos_y != pTarget->world_pos_y
            || pTarget->world_pos_z_delta != v3->world_pos_z_delta)
        {
            goto LABEL_25;
        }
        if (g_SecondaryTrackingContext.targetType == TARGET_TYPE_NONE)
        {
            g_ShouldRenderPrimaryArrow = 0;
            goto LABEL_26;
        }
        memcpy(&g_GlobalTrackingContext, &g_SecondaryTrackingContext, sizeof(g_GlobalTrackingContext));
        g_SecondaryTrackingContext.targetType = TARGET_TYPE_NONE;
        pTarget = Mission_ResolveTargetCoordinates(&g_GlobalTrackingContext);
        v5 = Player_ResolveTrackingContext(g_LocalPlayerId);
        if (v5->world_pos_x == pTarget->world_pos_x
            && v5->world_pos_y == pTarget->world_pos_y
            && pTarget->world_pos_z_delta == v5->world_pos_z_delta)
        {
            g_ShouldRenderPrimaryArrow = 0;
        }
        else
        {
        LABEL_25:
            g_ShouldRenderPrimaryArrow = 1;
        }
    LABEL_26:
        if (g_ShouldRenderPrimaryArrow)
            HUD_UpdateObjectiveArrowVector(
                &g_PrimaryArrowRenderState,
                &g_GlobalTrackingContext,
                &g_ObjectiveArrowAnimationState);
    }

    if (g_IsSecondaryArrowActive)
    {
        pTarget = Mission_ResolveTargetCoordinates(&g_SecondaryArrowContext);
        v7 = Player_ResolveTrackingContext(g_LocalPlayerId);
        Player_GetViewBoundsPtr(g_LocalPlayerId);
        g_ShouldRenderSecondaryArrow = v7->world_pos_x != pTarget->world_pos_x
            || v7->world_pos_y != pTarget->world_pos_y
            || v7->world_pos_z_delta != pTarget->world_pos_z_delta;
        if (g_ShouldRenderSecondaryArrow)
            HUD_UpdateObjectiveArrowVector(
                &g_SecondaryArrowRenderState,
                &g_SecondaryArrowContext,
                &g_SecondaryArrowAnimationState);
    }

    if (g_IsPlayerMarkerEnabled)
    {
        v8 = Player_ResolveTrackingContext(g_LocalPlayerId);
        if (Map_CheckVerticalVisibility(v8->world_pos_x, v8->world_pos_y, v8->world_pos_z_delta))
        {
            g_RadarBlipWorldX.worldX = v8->world_pos_x;
            g_RadarBlipWorldX.worldY = v8->world_pos_y;
            g_RadarBlipWorldX.worldZ = v8->world_pos_z_delta;
            rotation_heading = v8->rotation_heading;
            g_RenderRadarBlip = 1;
            g_RadarBlipWorldX.angle = (rotation_heading + 512) & 0x3FF;
        }
        else
        {
            g_RenderRadarBlip = 0;
        }
    }

    if (g_EnablePeerArrows)
    {
        Player_ResolveTrackingContext(g_LocalPlayerId);
        Player_GetViewBoundsPtr(g_LocalPlayerId);
        if (g_IsNetSessionActive)
        {
            a2.targetType = TARGET_TYPE_PLAYER;
            a2.arrowIconStyle = 2;
            for (j = PlayerList_GetFirstId(); j >= 0; j = PlayerList_GetNextId(j))
            {
                if (g_LocalPlayerId != j)
                {
                    a2.associatedPoolId = j;
                    HUD_UpdateObjectiveArrowVector(&g_NetPlayersArrowRenderList[j], &a2, &g_NetPlayerArrowsAnimationStates[j]);
                }
            }
        }
    }

    if (g_IsWantedUiEnabled)
    {
        g_CachedWantedLevel = Player_GetWantedLevel(g_LocalPlayerId);
        g_IsLocalPlayerWanted = 1;
        if (!g_CachedWantedLevel)
            g_IsLocalPlayerWanted = 0;
        if (g_ShowWantedDebugPoints)
        {
            WantedPoints = Player_GetWantedPoints(g_LocalPlayerId);
            sprintf(g_szStringScratchpad, "wanted points : %d", WantedPoints);
            if (g_IsHudTextLayerRendering)
            {
                /* Clean index loop over 3 items checking messageType == 0x58 */
                for (k = 0; k < 3; ++k)
                {
                    if (g_ActiveUiWidgetsArray[k].isActive && g_ActiveUiWidgetsArray[k].messageType == 0x58)
                    {
                        g_ActiveUiWidgetsArray[k].isActive = 0;
                        if (--g_ActiveNotificationCount == 0)
                        {
                            g_IsUiSystemActive = 0;
                            g_IsHudTextLayerRendering = 0;
                            break;
                        }
                    }
                }
            }
            HUD_PrintTextMessage(g_szStringScratchpad, 0x58u);
        }
    }

    if (g_HUDBufferDirty)
        HUD_TickNotificationTimers();

    if (g_IsTextRenderingSystemOpen)
    {
        if (--g_DispatchBannerLifespanFrames <= 0)
        {
            g_DispatchDrawLayerId = 0;
            g_IsTextRenderingSystemOpen = 0;
            if (g_IsDispatchMessageQueued)
            {
                g_IsDispatchMessageQueued = 0;
                HUD_TriggerDispatchNotification(g_QueuedDispatchType, g_szQueuedDispatchText);
            }
        }
    }

    if (g_IsSubtitleTimerRunning)
    {
        if (--g_SubtitleLifespanFrames <= 0)
        {
            g_IsSubtitleActive = 0;
            g_IsSubtitleTimerRunning = 0;
        }
    }
}

//----- (00470A90) --------------------------------------------------------
TrackingTargetContext* Mission_ResolveTargetCoordinates(TargetTrackingContext* param_1)
{
    switch (param_1->targetType)
    {
    case TARGET_TYPE_VEHICLE:
        memcpy(
            &g_TrackingCoordsScratchpad,
            Vehicle_GetTrackingFromVehicle(param_1->associatedPoolId),
            sizeof(g_TrackingCoordsScratchpad));
        break;
    case TARGET_TYPE_LOCATION:
        g_TrackingCoordsScratchpad.world_pos_x = param_1->forcedWorldX;
        g_TrackingCoordsScratchpad.world_pos_y = param_1->forcedWorldY;
        g_TrackingCoordsScratchpad.world_pos_z_delta = param_1->forcedWorldZ;
        break;
    case TARGET_TYPE_PEDESTRIAN:
        memcpy(
            &g_TrackingCoordsScratchpad,
            Ped_GetTrackingFromPed(param_1->associatedPoolId),
            sizeof(g_TrackingCoordsScratchpad));
        break;
    case TARGET_TYPE_PLAYER:
        memcpy(
            &g_TrackingCoordsScratchpad,
            Player_ResolveLastValidTrackingContext(param_1->associatedPoolId),
            sizeof(g_TrackingCoordsScratchpad));
        break;
    default:
        sys_FatalEngineError(ERR_INVALID_CASE, 92, param_1->targetType);
    }
    return &g_TrackingCoordsScratchpad;
}

//----- (00471020) --------------------------------------------------------
void HUD_TickSubtitleTimer()
{
    if (g_IsSubtitleTimerRunning)
    {
        if (--g_SubtitleLifespanFrames <= 0)
        {
            g_IsSubtitleActive = 0;
            g_IsSubtitleTimerRunning = 0;
        }
    }
}

//----- (0046DBB0) --------------------------------------------------------
void Game_DrawHUD()
{
    VehicleInteractionState VehicleInteractionState;
    int16_t TargetVehiclePoolIndex;
    TrackingTargetContext* AttachmentData;
    uint8_t DamagePercent;
    int32_t i;
    sprite_info_struct* SpriteInfoStruct;
    int32_t pagerTextRow;
    int32_t lineHeight;
    char* quitText;
    int32_t screenWidth;
    int32_t quitY;
    int32_t textWidth;
    int32_t lineSpacing;
    int32_t y;
    int32_t quitX;
    sprite_info_struct* cursorSprite;
    int32_t telemetryLineHeight;

    if (!g_HideHUDToggle)
    {
        if (g_ShowLocationBanner)
        {
            HUD_DismissNotificationByType(2u);
            HUD_PrintTextMessage(g_HudMapLocationName, 2u);
        }
        if (g_DebugVehicleOverlayActive)
        {
            VehicleInteractionState = Player_GetVehicleInteractionState(g_LocalPlayerId);
            TargetVehiclePoolIndex = Player_GetTargetVehiclePoolIndex(g_LocalPlayerId);
            AttachmentData = Player_GetAttachmentData(g_LocalPlayerId);
            sprintf(
                g_szStringScratchpad,
                "%s ID %d at (%d,%d,%d)",
                g_GameTypeStringLookupArray[VehicleInteractionState],
                TargetVehiclePoolIndex,
                AttachmentData->world_pos_x >> 22,
                AttachmentData->world_pos_y >> 22,
                AttachmentData->world_pos_z_delta >> 22);
            HUD_DismissNotificationByType(4u);
            HUD_PrintTextMessage(g_szStringScratchpad, 4u);
            if (VehicleInteractionState == VINTERACTION_STATE_DRIVING)
            {
                DamagePercent = Vehicle_GetDamagePercent(TargetVehiclePoolIndex);
                sprintf(g_szStringScratchpad, "speed %d  damage %d", AttachmentData->current_speed, DamagePercent);
                HUD_DismissNotificationByType(5u);
                HUD_PrintTextMessage(g_szStringScratchpad, 5u);
            }
        }
        if (g_IsUiSystemActive)
            HUD_RenderActiveWidgets();
        Player_TickOdometerAnimations();
        Scoreboard_UpdateScoresAndMultipliers();
        HUD_RenderScoreboardCounters();
        if (g_ShouldRenderPrimaryArrow)
        {
            if (g_RenderSpritesEnabled)
            {
                if (g_GamePlayerCount > 1)
                {
                    if (++g_ArrowFlashColorCounter == 4)
                        g_ArrowFlashColorCounter = 0;
                    PhysicsState_SetPaletteId(&g_PrimaryArrowRenderState, Player_GetHudColorStyle(g_ArrowFlashColorCounter));
                }
                Sprite_RenderForceUpdate(&g_PrimaryArrowRenderState);
            }
        }
        if (g_ShouldRenderSecondaryArrow)
        {
            if (g_RenderSpritesEnabled)
                Sprite_RenderForceUpdate(&g_SecondaryArrowRenderState);
        }
        if (g_RenderRadarBlip)
        {
            if (g_RenderSpritesEnabled)
                Sprite_RenderForceUpdate(&g_RadarBlipWorldX);
        }
        if (g_IsNetSessionActive)
        {
            if (g_RenderSpritesEnabled)
            {
                for (i = PlayerList_GetFirstId(); i >= 0; i = PlayerList_GetNextId(i))
                {
                    if (i != g_LocalPlayerId)
                        Sprite_RenderForceUpdate(&g_NetPlayersArrowRenderList[i]);
                }
            }
        }
        if (g_IsLocalPlayerWanted)
            HUD_RenderWantedLevelIcons();
        if (g_HUDNeedsRenderUpdate)
        {
            SpriteInfoStruct = Sprite_GetSpriteInfoStruct(g_HudSpriteIndexOffset
                + g_bIsHighResModeActive
                + g_SpriteBaseIndex_Start + 3);
            g_CachedHudBannerHeight = SpriteInfoStruct->h;
            Gfx_DrawSpriteInstance(0, 0, SpriteInfoStruct);
            if (G_IsJapaneseFontEnabled)
                pagerTextRow = g_CurrentFontResolutionMode == 1 ? 5 : 8;
            else
                pagerTextRow = 6;
            Font_RenderStringWindowedRaw(
                g_HUDMessageLineArray[g_HUDOldestMessageId].textBuffer,
                g_pFontPager,
                &g_ScanlineBufferTable[pagerTextRow * g_CurrentFontResolutionMode][11 * g_CurrentFontResolutionMode * g_BytesPerPixel],
                g_ScreenWidthPitch,
                g_HUDMessageLineArray[g_HUDOldestMessageId].displayTimer,
                58 * g_CurrentFontResolutionMode);
            if (g_IsCursorVisible)
            {
                cursorSprite = Sprite_GetSpriteInfoStruct(g_HudSpriteIndexOffset + g_bIsHighResModeActive + g_SpriteBaseIndex_Start + 4);
                Gfx_DrawSpriteInstance(11 * g_CurrentFontResolutionMode, 19 * g_CurrentFontResolutionMode, cursorSprite);
            }
        }
        Game_DrawHudTimers();
        if (g_DispatchDrawLayerId)
            HUD_DrawActiveDispatchBanner();
        HUD_RenderFloatingScores();
        if (g_IsMenuOverlayActive)
            UI_DrawVideoOptionsMenu();
        if (g_IsSubtitleActive)
            HUD_RenderSubtitles();
        if (g_IsQuitConfirmOverlayOpen)
        {
            Font_SelectContext(g_pFontSub);
            lineHeight = Font_GetLineHeight();
            quitY = (g_UI_ScreenHeight + 3 * (-1 - lineHeight)) / 2;
            quitText = g_Text_String_Quit1;
            screenWidth = g_UI_ScreenWidth;
            textWidth = UI_GetTextWidth(g_pFontSub, quitText);
            quitX = (screenWidth - textWidth) / 2;
            Font_RenderStringRaw(
                quitText,
                g_pFontSub,
                &g_ScanlineBufferTable[quitY][quitX * g_BytesPerPixel],
                g_ScreenWidthPitch,
                0);
            Font_RenderStringCentered(g_Text_String_Quit2, lineHeight + quitY + 1);
            Font_RenderStringCentered(g_Text_String_Quit3, quitY + 2 * lineHeight + 2);
        }
        if (g_ShowMissionTelemetryBox && !LocalPlayer_IsDialogPromptOpen() && !LocalPlayer_IsMenuOverlayOpen())
        {
            Font_SelectContext(g_pFontSub);
            telemetryLineHeight = Font_GetLineHeight();
            lineSpacing = telemetryLineHeight + 1;
            y = (g_UI_ScreenHeight - 3 * lineSpacing) / 2;
            Font_RenderStringCentered(g_pMissionSummaryHeaderStr, y);
            y += 2 * lineSpacing;
            switch (g_HudTelemetryPageIdx)
            {
            case 0:
                sprintf(g_szStringScratchpad, "%s %d", g_pObjectiveLabelSingleStr, Mission_GetObjectiveTargetSingle());
                break;
            case 1:
                sprintf(g_szStringScratchpad, "%s %d/%d", g_pObjectiveLabelFractionStr,
                    Mission_GetPrimaryTargetCurrent(), Mission_GetPrimaryTargetTotal());
                break;
            case 2:
                if (G_IsJapaneseFontEnabled)
                    sprintf(g_szStringScratchpad, "%s%d/%d", g_pObjectiveLabelJapaneseStr,
                        Mission_GetSecondaryTargetCurrent(), Mission_GetSecondaryTargetTotal());
                else
                    sprintf(g_szStringScratchpad, "%s %d/%d", g_pObjectiveLabelJapaneseStr,
                        Mission_GetSecondaryTargetCurrent(), Mission_GetSecondaryTargetTotal());
                break;
            default:
                sys_FatalEngineError(ERR_INVALID_CASE, 472, g_HudTelemetryPageIdx);
                break;
            }
            Font_RenderStringCentered(g_szStringScratchpad, y);
            if (--g_TelemetryCycleFrameCounter <= 0)
            {
                g_TelemetryCycleFrameCounter = 40;
                if (++g_HudTelemetryPageIdx > 2)
                    g_HudTelemetryPageIdx = 0;
            }
        }
    }
}

//----- (0046B9A0) --------------------------------------------------------
void HUD_TriggerVoiceSubtitle_Wrapped(char* pSubtitleText)
{
    HUD_TriggerVoiceSubtitle(pSubtitleText, 0);
}
