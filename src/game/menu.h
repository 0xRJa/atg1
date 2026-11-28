#ifndef MENU_H
#define MENU_H

#include "compat_stdint.h"
#include "globals.h"
#include "image.h"

#pragma pack(push, 1)

typedef struct CharacterMenuEntry
{
  const char* portraitFilePath;
  const char* characterName;
} CharacterMenuEntry;

typedef struct CityMissionData
{
	char* pszCityName;
	int8_t missionCount;
	int8_t highScoreIndices[4];
	int16_t missionIds[4];
	uint8_t mapFlags[4];
	char* pszMissionNames[4];
	int8_t citySelectionState; /* -1 sentinel; signed reads at 00407BC6/00407C2E. */
} CityMissionData;

typedef struct CharacterProfile
{
	char characterName[15];
	int32_t chapterUnlocked[6]; /* signed compares at 00407529, 00407AD9, 00407BB3 */
	int32_t selectedCity[2];
	int32_t selectedMap[2];
	uint32_t cutsceneUnlocks[6];
} CharacterProfile;

typedef struct HighScoreEntry
{
  int32_t score;
  char name[15];
} HighScoreEntry;

typedef struct HighScoreChapterList
{
  HighScoreEntry top3[3];
} HighScoreChapterList;

typedef struct PlayerProfile
{
	int8_t SFXVolume;
	int8_t MusicVolume;
	int8_t frameSkipMode;
	uint8_t useCdAudio;
	uint8_t displayModeId;
	uint8_t field5_0x5;
	uint8_t field6_0x6;
	uint8_t renderOverlayToggle;
	int8_t game_mode; /* signed: retail widens with movsx (004076F8, 004095B0, 00409652) */
	int32_t default_frag_limit;
	int32_t default_time_limit;
	int8_t selectedLanguage;
	HighScoreChapterList highScores[6];
	struct CharacterProfile profile[8];
	int8_t SelectedCharacterIndex;
	char joinIpAddress[16];
} PlayerProfile;

#pragma pack(pop)

extern char g_szStringScratchpad[512];
extern PlayerProfile g_PlayerSettings;
extern CharacterMenuEntry g_CharacterPortraits[8];
extern char* g_PlayerDefaultNames[3];
extern int32_t g_PostCutsceneStateTarget;
extern int32_t g_RequestedCutsceneIndex;
extern int32_t g_CutsceneFrameCounts[6];
extern char* g_CutsceneFilePaths[6];
extern char* g_CutsceneFontNames_LowColor[6][4];
extern char* g_CutsceneFontNames_HighColor[6][4];
#ifdef ATG_ENHANCEMENTS
#define ATG_CUTSCENE_RESOURCE_COUNT 5
#else
#define ATG_CUTSCENE_RESOURCE_COUNT 4
#endif
extern struct FontSpriteSheet* g_LoadedCutsceneResources[ATG_CUTSCENE_RESOURCE_COUNT];

extern int32_t g_IsMultiplayer;
extern int32_t g_NetworkRoleState;
extern char g_bSkipCDAudioWarning;
extern int32_t G_MenuVerticalSelectionIndex;
extern char* g_Text_Play;
extern char* G_Text_GatherNetwork;
extern char* G_Text_JoinNetwork;
extern char* G_Text_Options;
extern char* G_Text_CDMessage;
extern char* G_Text_DemoMessage;
extern char* G_Text_SSColon;
extern char* G_Text_EscapeKey;
extern char* g_Text_Quit;
extern char* G_Text_Cancel;
extern char g_MenuSharedTextBuffer[1024];
extern ImageSurface g_Image_fbmgSplashScreen;
extern ImageSurface g_Image_fdmaSplashScreen;

void Menu_DrawBottomRightEnterPrompt(char* pTextAction);
void Menu_DrawBottomLeftEscapePrompt(const char* text);
void MenuLanguage_Initialize();
void PlayerSettings_InitializeMultiplayerRulesByMapId(int16_t targetMapId, uint8_t requestedGameMode, int32_t rulesLimitValue);
CharacterProfile* PlayerSettings_GetSelectedCharacterProfile();
char PlayerSettings_GetSelectedCharacterIndex();
void PlayerSettings_GetSessionWinConditions(uint8_t* out_winConditionType, int32_t* out_targetLimitValue);
void Menu_DrawLobbyStatus();
void Audio_SyncMixerToSettings();
void UI_ResetMenuBuffers();
void GameState_InitializeMenuGameState(int32_t targetState);
void Menu_TickNetworkErrorScreen(uint32_t inputFlags, int32_t errorCode);
void ProcessLevelSelectionMenuInput(uint32_t inputBitmask);
void Menu_TickNetworkServerBrowser(uint32_t inputFlags);
void Menu_TickServerSelectionScreen(uint32_t inputFlags);
void Menu_TickJoinIpInputScreen(uint32_t inputFlags);
void UI_HandleMainMenuInput(uint32_t param_1);
void UI_ProcessAudioAndPerformanceMenuInput(uint32_t inputFlags);
void ProcessOptionsOrTargetMenuInput(uint32_t param_1);
void UI_DrawIntroBanner(uint32_t inputFlags);
void Renderer_DrawPlayerCharacterAvatar(int32_t baseX, int32_t baseY, int32_t charIndex, char* pOverrideText, int32_t isEditing);
void UI_RenderProfileHighScoresList(int32_t drawX, int32_t baseY, int32_t profileIdx, char* pString);
void ProcessCharacterSelectionMenuInput(uint32_t param_1);
void ProcessPlayerNameInputAndCheats(uint32_t inputFlags);
void Movie_TickCutsceneFrame(uint32_t inputFlags);
void Character_AdvanceNextLevel();
void ProcessPlayerSelectionMenuInput(uint32_t param_1);
void UI_LoadOrCreatePlayerSettings();
void Startup_ReinitializeMenu(uint32_t gameState);
void Menu_DisposeSurfaceResources();
int32_t Menu_TickLifecycle(uint32_t inputFlags);

#endif
