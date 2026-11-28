#ifndef HUD_H
#define HUD_H

#include "compat_stdint.h"
#include "globals.h"
#include "text.h"
#include "renderstate.h"

extern TargetTrackingContext g_GlobalTrackingContext;
extern TargetTrackingContext g_SecondaryArrowContext;
extern int32_t g_IsObjectiveArrowActive;
extern int32_t g_IsSecondaryArrowActive;
extern int32_t g_ObjectiveArrowAnimationState;
extern int32_t g_SecondaryArrowAnimationState;
extern int8_t g_ShowMissionTelemetryBox;
extern int32_t g_HudSpriteIndexOffset;
void HUD_UpdateObjectiveArrowVector(RenderState* render, TargetTrackingContext* target, int32_t* animationState);

#pragma pack(push, 1)

typedef struct MenuDisplayModeEntry
{
	char modeLabel[20];
	uint8_t colorCategory;
	void* pModeInfo;
} MenuDisplayModeEntry;

typedef struct HUDMessageLine
{
	char textBuffer[1201];
	int32_t textLength;
	int32_t scrollProgressPixels;
	int32_t displayTimer;
	int32_t widthPixels;
	int32_t promptPrefixLength;
	uint32_t creationSequenceId;
	int32_t senderPlayerId;
	int32_t lineState;
	uint32_t textColorHex;
	uint16_t secondsRemaining;
	uint8_t subframeTimer;
	int16_t maxScrollLimit; /* signed: movsx at 00470EE7 */
} HUDMessageLine;

typedef struct HudNotificationSlot
{
	int32_t displayTimer;
	int32_t isActive;
	uint8_t messageType;
	int16_t textWidth;
	uint8_t fontResolution;
	char textBuffer[120];
	uint8_t isCustomFont;
	uint8_t isJapaneseRenderPath;
} HudNotificationSlot;

typedef struct HudFloatingTextEntry
{
	int32_t worldX;
	int32_t worldY;
	int32_t worldZ;
	int32_t screenX;
	int32_t screenY;
	char textString[8];
	int32_t yAnimOffset;
	uint8_t textLength;
	uint8_t animationAge;
	uint8_t textColorStyle;
} HudFloatingTextEntry;

typedef struct PlayerHudMetrics
{
	int32_t scoreboardStatus;
	int32_t comboMultiplier;
	int16_t updateTickDivider;
	int32_t isLeader;
	int32_t currentScore;
	int32_t isHudVisible;
	char formattedScoreStr[9];
} PlayerHudMetrics;

#pragma pack(pop)

extern FontSpriteSheet* g_pFontPager; // idb
extern FontSpriteSheet* g_pFontBig; // idb

extern char g_DebugVehicleOverlayActive;

int32_t Input_IsKeyInterceptedByUI(int32_t nextKeyPress);
void Shutdown_DisposeFonts();
void HUD_TickSubtitleTimer();
void HUD_DismissNotificationByType(uint8_t targetMessageType);
void HUD_ShowVehicleNameNotification(int32_t vehicleEntityHandle);
void Script_SetObjectiveArrowToVehicle(int16_t a1);
void Script_SetObjectiveArrowToLocation(int16_t a1);
void HUD_EnableObjectiveArrow(int16_t tileX, int16_t tileY, int16_t tileZ);
void Script_SetSecondaryArrowToCoordinates(int16_t tileX, int16_t tileY, int16_t tileZ);
void HUD_DisableObjectiveArrow();
void Script_ClearSecondaryArrow();
void HUD_PrintTextMessage(char* textString, uint8_t channelId);
int32_t Chat_InterceptKeyboardInput(int32_t rawScancode);
void UI_ToggleVideoOptionsMenu();
char HUD_GetNeedsRenderUpdate();
void HUD_InitMessageSystem(void);
void UI_ToggleQuitConfirmation();
void HUD_ShowMissionTelemetry();
void HUD_HideMissionTelemetry();
void HUD_QueueFloatingScoreText(int32_t worldX, int32_t worldY, int32_t worldZ, int32_t netAmount, int32_t playerIdx);
void HUD_CommitPendingEvictionSlot();
void HUD_CancelEmergencyDispatches();
void Graphics_SetFrameSkipMode(int32_t frameSkipMode);
void HUD_DisplayLocalizedMessage(int32_t messageType, uint32_t stringId, int32_t formatValue, uint8_t targetPlayerId);
void HUD_ForceBannerUpdateTrue();
void HUD_TriggerDispatchNotification(uint32_t dispatchType, char* pMessageText);
void HUD_TriggerDispatchNotificationFromGlobals();
char* HUD_GetDispatchGlobalTextBuffer();
void Player_InitializeManager();
void Debug_ToggleVehicleOverlay();
void HUD_ProcessFrameUpdates();
void Font_ReLoadResolutionSet(uint8_t target_resolution_mode);
void HUD_AllocateMessageLine_Chat(char* textParam);
void HUD_DismissMessageByAssociatedId(int32_t targetId);
void HUD_RenderPowerupIcons(int32_t* screenY);
void HUD_PrintFormattedMessage(char* pMessage, uint16_t numericValue, uint32_t textColorHex);
TrackingTargetContext* Mission_ResolveTargetCoordinates(TargetTrackingContext* param_1);
void Font_RenderStringRaw(char* pText, FontSpriteSheet* pFont, uint8_t* pDestBuffer, int32_t pitch, char colorStyle);
void Font_RenderStringDirect(char* pText, uint8_t* pDestBuffer, int32_t pitch, int8_t colorStyle);
void Font_RenderStringCentered(char* pText, int32_t targetY);
void HUD_TriggerVoiceSubtitle_Wrapped(char*);
void HUD_TriggerSubtitleWrapped(char*);
void Font_RenderString(
	char* pTextCursor,
	FontSpriteSheet* pFont,
	uint8_t* destBuffer,
	int32_t pitch,
	int8_t colorStyle);
void Font_RenderStringWindowedRaw(
	char* pText,
	FontSpriteSheet* pFont,
	uint8_t* pDestBuffer,
	int32_t pitch,
	int32_t scrollXOffset,
	int32_t windowWidth);
void Font_RenderStringWindowed(
	char* pText,
	uint8_t* pDestBuffer,
	int32_t pitch,
	int32_t scrollXOffset,
	int32_t windowWidth);
void Font_RenderSingleGlyphVerticallyCropped(
	int32_t glyphCode,
	FontSpriteSheet* pFont,
	int32_t screenX,
	int32_t screenY,
	int32_t topCrop,
	int32_t bottomCrop);
void HUD_AllocateMessageLine_TickerPager(
	int32_t senderId,
	char* pPromptPrefix,
	int32_t maxFieldWidth,
	int32_t prefixCharLen);

#endif
