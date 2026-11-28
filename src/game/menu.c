#include <stdio.h> /* TU-state: first include shifts MSVC 4.2 tie-breaks; enables UI_DrawNetplayResultsScreen */
#include "menu.h"
#include "image.h"
void j_Gfx_FramePresent(); /* image.c 004889A0: wrapper the menu code calls instead of Gfx_FramePresent */
#include "text.h"
#include "font.h"
#include "language.h"
#include "system.h"
#include "player.h"
#include "netplayer.h"
#include "scriptparse.h"
#include "network.h"
#include "script.h"
#include "platform/audio.h"
#include "sound.h"
#include "triggers.h"
#include "vehicleai.h" /* TU-state: include shifts MSVC 4.2 tie-breaks; enables UI_ProcessAudioAndPerformanceMenuInput with UI_DrawIntroBanner */
#include <string.h>
#include <ctype.h>

#include "platform/netlobby.h"
#ifdef ATG_ENHANCEMENTS
#include "atg_menu.h"
#include "campaign_cutscene.h"
#include "campaign.h"
#endif
#include "platform/mglimpl.h"
#include "platform/cdaudio.h"
#include "input.h" /* TU-state: include shifts MSVC 4.2 tie-breaks; enables Character_AdvanceNextLevel */

#define CUR_PROFILE g_PlayerSettings.profile[g_PlayerSettings.SelectedCharacterIndex]

char g_CutsceneTimelines[6][5][193] =
{
  {
    {
      '7',
      '7',
      '7',
      '7',
      '7',
      '7',
      '7',
      '7',
      '1',
      '1',
      '1',
      '0',
      '8',
      '0',
      '1',
      '1',
      '1',
      '1',
      '0',
      '2',
      '6',
      '6',
      '4',
      '6',
      '3',
      '3',
      '0',
      '0',
      '0',
      '1',
      '1',
      '1',
      '0',
      '8',
      '2',
      '3',
      '4',
      '8',
      '6',
      '6',
      '3',
      '0',
      '2',
      '0',
      '5',
      '2',
      '3',
      '6',
      '6',
      '5',
      '5',
      '0',
      '1',
      '7',
      '3',
      '3',
      '3',
      '0',
      '7',
      '1',
      '8',
      '2',
      '0',
      '4',
      '4',
      '2',
      '4',
      '4',
      '2',
      '0',
      '0',
      '0',
      '0',
      '0',
      '0',
      '0',
      '0',
      '0',
      '3',
      '2',
      '2',
      '4',
      '4',
      '1',
      '2',
      '4',
      '8',
      '8',
      '8',
      '8',
      '2',
      '1',
      '1',
      '1',
      '1',
      '8',
      '8',
      '8',
      '2',
      '4',
      '4',
      '4',
      '2',
      '8',
      '8',
      '4',
      '8',
      '3',
      '0',
      '7',
      '6',
      '3',
      '2',
      '4',
      '8',
      '8',
      '8',
      '4',
      '4',
      '4',
      '4',
      '4',
      '8',
      '8',
      '7',
      '3',
      '6',
      '6',
      '0',
      '3',
      '5',
      '8',
      '2',
      '0',
      '2',
      '8',
      '8',
      '8',
      '8',
      '7',
      '0',
      '3',
      '3',
      '2',
      '4',
      '8',
      '8',
      '6',
      '4',
      '1',
      '1',
      '1',
      '1',
      '1',
      '1',
      '0',
      '2',
      '7',
      '2',
      '4',
      '4',
      '4',
      '2',
      '6',
      '6',
      '6',
      '3',
      '3',
      '0',
      '7',
      '7',
      '7',
      '7',
      '2',
      '2',
      '2',
      '2',
      '2',
      '2',
      '2',
      '2',
      '2',
      '2',
      '2',
      '2',
      '2',
      '2',
      '2',
      '2',
      '2',
      '2',
      '2',
      '\0'
    },
    "444444444411333111144444444441111111111111111111111111111111111111111111444444444444444444444133333333333333333333333333333333333333333333333333333333333311121111111111144444444444444444444444",
    "000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000",
    "000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000",
    "000000000000000000000000000000111111111111111111111111111111111111111111111111222222222222222222222222222222222222222333333333333333333333333333333333333333333333333333333333333333333333333333"
  },
  {
    "777777777631645533626613315688356833366666665537133463253314853163144584335777777773245438354133635351467777777777777777777777777777777777777777777777777777777777777777777777777777777777777777",
    "111133331222222222222222222222222222222322212121111111111122121122222232222221121211111111212121222233111122222222244442222222222222222222222222222222222222222222222222222222222222222222222222",
    "111121221222222222222222222222222222222222212121111111111122121122222222222221121211111111212121222222111122222222222222222222222222222222222222222222222222222222222222222222222222222222222222",
    "553342112233445566112233445566112233445566553344112233445566555522334455661155533344221122334455661122334455661122334456611223344000000000000000000000000000000000000000000000000000000000000000",
    "000000000000111111111111111111111111111111111112222222222222222222222222222222222223333333333333333333333333333333333333333333333333333333333333333333333333333333333333333333333333333333333333"
  },
  {
    "881111111111143513237334531732448823276623515327442811111143537246215323237376248555535573737721111124466445335553831232111111246643558555343573442222221111111111111111111111111111111111111111",
    "333332222222112222222222112222222222221112221112222222222222222222232222222211221112233333333333332222222112222222222222222222222222222222211333333333332222223333333333333333333333333333333333",
    "111111143333333331113333222222122222211111111434343434343434341111111322222222224242433333333331311133312144442111111144444441414221322223331111333311233333333333332222222222222222222222222222",
    "000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000",
    "000000000000011111111111111111111111111111111111111111111122222222222222222222222222222222222222222233333333333333333333333333444444444444444444444444444444444444444444444444444444444444444444"
  },
  {
    "666631133028334428:999::40775888430344445588556823448::877700589:8468311326488486135388147335822444713588113544111337741731113311112531445813585281445335744431112444444444444444444444444444444",
    "111554455535555555544411115555555555511111445555555554445555555544455444536666666445666666666666545666222222224444555556666666666456666666666666654666666666666666666666666666666666666666666666",
    "334435522112233222332211123443355113322155444331123443555121122334435544331221213344355221122332223322111234433551133221554443311234435551211223344355443312212155443123455555555555555555555555",
    "000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000",
    "000000000000000000000000001111111111111111111111111111111111122222222222222222222222222222222222222222222222222222222222222222233333333333333333333333333333333333333333333333333333333333333333"
  },
  {
    "0000003685841557669466131448:43723735435321074753696485174451771777323:77859667777182::43356668327297785517729933377847:437732175547333333333333333333333333333333333333333333333333333333333333",
    "333333111111111111333333333333333333333333211111111111111111111111111111111111111111113333333333333333333333333111111133333333333333333333333333333333333333333333333333333333333333333333333333",
    "000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000",
    "000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000",
    "000000111111111111111111111111111111111111112222222222222222222222222233333333333333333333333333333333333333333333444444444444444444444444444444444444444444444444444444444444444444444444444444"
  },
  {
    "333333222222515444441552333361155126152652656161165613451665223335111351366154156212123326525256162635262645333336441152233333333316426513225645151261523333333333000000000000000000000000000000",
    "000000000000000000001100000000001100001100000000000000000011000000000000000000000000000011000000000011000000000000000011111111000000000000000000000000000000000000000000000000000000000000000000",
    "112200001100112200001111001122002211220011220000111100001122001100112200001100001122000011000011220000110011220000112222222222222222222222220000112200111100000000000000000000000000000000000000",
    "112233445566554433221122334455665544332211223344556655443322112233445566554433221122334455665544332211223344556655443322112233445566554433221122334455665544332211223344000000000000000000000000",
    "000000000000000000000000000011111111111111111111111111111111111112222222222222222222222233333333333333333333333333333333333333333344444444444444444444444444444444444444000000000000000000000000"
  }
};

Position2D g_CutsceneTextPositions[6][4] =
{
  { { 53, 69 }, { 59, 47 }, { 0, 0 }, { 0, 0 } },
  { { 395, 146 }, { 366, 82 }, { 228, 10 }, { 275, 277 } },
  { { 124, 122 }, { 126, 88 }, { 535, 66 }, { 0, 0 } },
  { { 381, 84 }, { 376, 14 }, { 164, 191 }, { 0, 0 } },
  { { 354, 71 }, { 358, 5 }, { 0, 0 }, { 0, 0 } },
  { { 357, 88 }, { 357, 49 }, { 377, 360 }, { 100, 285 } }
};

char g_EmptyString[4] = { '\0', '\0', '\0', '\0' }; // idb
char* g_CreditsTextLines[176] =
{
  &g_EmptyString,
  &g_EmptyString,
  &g_EmptyString,
  &g_EmptyString,
  &g_EmptyString,
  &g_EmptyString,
  &g_EmptyString,
  &g_EmptyString,
  &g_EmptyString,
  &g_EmptyString,
  &g_EmptyString,
  "Grand Theft Auto",
  &g_EmptyString,
  "Copyright *1997 DMA Design Ltd.",
  "The DMA logo is a trademark of DMA Design Ltd.",
  "Package artwork and design Copyright *1997 BMG Music",
  "d/b/a BMG Interactive International.",
  "The BMG logo is a trademark of BMG Music.",
  "All rights reserved.",
  &g_EmptyString,
  "Portions copyright *1993-1997, SciTech Software",
  "Uses Miles Sound System from RAD Software.",
  "Copyright *1994-1996 by Miles Design, Inc.",
  "Uses Smacker Video Technology.",
  "Copyright *1994-1996 by Invisible,Inc. d/b/a RAD Software",
  &g_EmptyString,
  "Team Leader and Lead Programmer",
  "@Keith Hamilton",
  &g_EmptyString,
  "Lead Artist",
  "@Ian McQue",
  &g_EmptyString,
  "Programming",
  "@Alan Campbell",
  "@Toby Atkin",
  "@Brian Baird",
  "@Iain Ross",
  "@Ian Johnson",
  "@Cameron Rattray",
  "@James Watson",
  "@David Kivlin",
  &g_EmptyString,
  "Artwork",
  "@Donald Robertson",
  "@Craig Moore",
  "@Stewart Waterson",
  &g_EmptyString,
  "Map Design and Mission Programming:",
  &g_EmptyString,
  "San Andreas",
  "@Steve Banks",
  &g_EmptyString,
  "Liberty City",
  "@Paul Farley",
  &g_EmptyString,
  "Vice City",
  "@Billy Thomson",
  &g_EmptyString,
  "Writers",
  "@Brian Baglow",
  "@Brian Lawson",
  &g_EmptyString,
  "Music Written, Produced and Performed by",
  "@Craig Conner",
  "@Colin Anderson",
  "@Grant Middleton",
  &g_EmptyString,
  "Audio Programming",
  "@Raymond Usher",
  "@Grant Middleton",
  &g_EmptyString,
  "Sound Effects",
  "@Allan Walker",
  "@Raymond Usher",
  "@Colin Anderson",
  "@Craig Conner",
  "@Grant Middleton",
  &g_EmptyString,
  "Additional Musicians",
  "@Brian Baglow",
  "@Robert De Negro",
  "@John Gurney",
  "@Eugene Henderson",
  "@Michael James",
  "@Drew Larg",
  "@Paul Mackie",
  "@Chris Marra",
  "@Gennine Peirce",
  "@Stephen Porter",
  "@Melissa Ripley",
  "@Ciaran Rooney",
  "@Stuart Ross",
  "@Brian Socha",
  "@Heather Sowards",
  "@Karen Taylor",
  "@Allan Walker",
  "@Julie Wemyss",
  &g_EmptyString,
  "Graphics Engine",
  "@Mike Dailly",
  "@Aaron Puzey",
  &g_EmptyString,
  "Physics Programming",
  "@Pat Kerr",
  &g_EmptyString,
  "Tools Programming",
  "@Iain Macdonald",
  "@Andrew Patterson",
  "@Robert Parsons",
  &g_EmptyString,
  "Additional Artwork",
  "@Darren Baines",
  "@Jamie Bryan",
  "@Jeff Cairns",
  "@Ken Fee",
  "@Aaron Garbut",
  "@Martin Good",
  "@Andy Hay",
  "@Stacey Jamieson",
  "@Rob Jeffrey",
  "@Lenny Lane",
  "@Pat McGovern",
  "@Liam O'Neill",
  "@Paul Reeves",
  "@Andrew Strachan",
  &g_EmptyString,
  "Quality Assurance",
  "@Craig Arbuthnott",
  "@William Mills",
  "@Michael Stirling",
  "@John Ree",
  "@Sean Taylor",
  "@Graeme Laws",
  "@Fiona Robertson",
  "@Kevin Finnigan",
  "@Alan Dobson",
  "@Gordon Ross",
  "@Lee Bekier",
  &g_EmptyString,
  "Additional Design",
  "@Lesley Firth",
  &g_EmptyString,
  "BMG Chief Whip",
  "@Sam Houser",
  &g_EmptyString,
  "BMG Senior Technical Manager",
  "@Gary J. Foreman",
  &g_EmptyString,
  "BMG Technical Manager",
  "@Mark Crane",
  &g_EmptyString,
  "BMG Production Co-ordinator",
  "@Claire Cuthill",
  &g_EmptyString,
  "BMG QA Manager",
  "@Steve Mann",
  &g_EmptyString,
  "BMG QA Department",
  "@Darren Lloyd",
  "@Mike Wenn",
  "@Adam Rabin",
  "@Ken Jordan",
  "@Paul Cuthill",
  "@Ronnie Jackson",
  "@Sean James",
  "@Jeremy Goldstein",
  &g_EmptyString,
  &g_EmptyString,
  "Project Blokes",
  "@Gary Penn",
  "@Brian Lawson",
  &g_EmptyString,
  "Capo Di Tutte Cappa",
  "@David Jones",
  &g_EmptyString,
  NULL
};

CityMissionData g_MultiplayerCityTable[3] =
{
  {
    NULL,
    '\x04',
    "\x00\x01\x02\x03",
    { 1001, 1002, 1003, 1004 },
    { 0u, 1u, 1u, 1u },
    { NULL, NULL, NULL, NULL },
    3u
  },
  {
    NULL,
    '\x04',
    "\x04\x05\x06\a",
    { 1101, 1102, 1103, 1104 },
    { 0u, 1u, 1u, 1u },
    { NULL, NULL, NULL, NULL },
    3u
  },
  {
    NULL,
    '\x04',
    "\b\t\n\v",
    { 1201, 1202, 1203, 1204 },
    { 0u, 1u, 1u, 1u },
    { NULL, NULL, NULL, NULL },
    3u
  }
};

CityMissionData g_SinglePlayerCityTable[3] =
{
  {
    NULL,
    '\x02',
    "\x00\x01",
    { 1, 2, 0, 0 },
    { 0u, 0u, 0u, 0u },
    { NULL, NULL, NULL, NULL },
    255u
  },
  {
    NULL,
    '\x02',
    "\x02\x03",
    { 102, 103, 0, 0 },
    { 0u, 0u, 0u, 0u },
    { NULL, NULL, NULL, NULL },
    255u
  },
  {
    NULL,
    '\x02',
    "\x04\x05",
    { 202, 203, 0, 0 },
    { 0u, 0u, 0u, 0u },
    { NULL, NULL, NULL, NULL },
    255u
  }
};

CharacterMenuEntry g_CharacterPortraits[8] =
{
  { "..\\gtadata\\f_play1", "Ulrika" },
  { "..\\gtadata\\f_play2", "Travis" },
  { "..\\gtadata\\f_play3", "Katie" },
  { "..\\gtadata\\f_play4", "Mikki" },
  { "..\\gtadata\\f_play5", "Divine" },
  { "..\\gtadata\\f_play6", "Bubba" },
  { "..\\gtadata\\f_play7", "Troy" },
  { "..\\gtadata\\f_play8", "Kivlov" }
};

char* g_CutsceneFilePaths[6] =
{
  "..\\gtadata\\cut0",
  "..\\gtadata\\cut1",
  "..\\gtadata\\cut2",
  "..\\gtadata\\cut3",
  "..\\gtadata\\cut4",
  "..\\gtadata\\cut5"
};

char* g_CutsceneFontNames_LowColor[6][4] =
{
  { "cut00", "cut01", NULL, NULL },
  { "cut10", "cut11", "cut12", "cut13" },
  { "cut20", "cut21", "cut22", NULL },
  { "cut30", "cut31", "cut32", NULL },
  { "cut40", "cut41", NULL, NULL },
  { "cut50", "cut51", "cut52", "cut53" }
};

char* g_CutsceneFontNames_HighColor[6][4] =
{
  { "cut00t", "cut01t", NULL, NULL },
  { "cut10t", "cut11t", "cut12t", "cut13t" },
  { "cut20t", "cut21t", "cut22t", NULL },
  { "cut30t", "cut31t", "cut32t", NULL },
  { "cut40t", "cut41t", NULL, NULL },
  { "cut50t", "cut51t", "cut52t", "cut53t" }
};

/* Subtitle keys. Original code addresses this as g_CutsceneFontNames_HighColor+5Ch. */
char* g_CutsceneTextResourceIDs[6][4] =
{
  { "cut00", "cut01", "cut02", NULL },
  { "cut10", "cut11", "cut12", NULL },
  { "cut20", "cut21", "cut22", "cut23" },
  { "cut30", "cut31", "cut32", NULL },
  { "cut40", "cut41", "cut42", "cut43" },
  { "cut50", "cut51", "cut52", "cut53" }
};

char aGtadataFDma[] = "..\\gtadata\\f_dma"; // idb
char aGtadataFBmg[] = "..\\gtadata\\f_bmg"; // idb
char assetNameStrAddress[] = "..\\gtadata\\f_playn"; // idb
char s_SaveProfileSignatureText[] = "GTA Game"; // idb

int g_DefaultHighScores[3] = { 1, 2, 3 };
int32_t g_CutsceneFrameCounts[6] = { 2, 4, 3, 3, 2, 4 };

int g_RequestedCutsceneIndex = 0;
int g_CutsceneFallbackTimer = 0;
uint8_t g_RecordBlinkFrame = 0u;
uint8_t g_NetPlayerRowBlinkFrame[4] = { 0u, 0u, 0u, 0u };

int g_CityMenuAnimFrames[4] = { 0, 0, 0, 0 };
int g_UIBlinkAnimFrame = 0;
int g_CreditsScrollPixelY = 0;
/* Player name is compared to even bytes only (nineinarow, iamgarypenn, ...).
   Odd bytes concatenate into a hidden message from Keith. */
char* g_CheatCodes[16] =
{
  "nhienreei naarrtohwe",
  "scuhpeeart  wceoldle",
  "ist s.g aflilnuds ",
  "6t0h3e1m7 6i9f",
  "iytosut acnatnr u.m ",
  "isaommteh eolfa wt",
  "shteemv easrmea tneost",
  "csaalflem etnoi guesle",
  "bsuoc kpflaesats",
  "peo rbkec hcaarrseufiu",
  "Hle awrith tohfe mG o.l dy",
  "ioanmegvaerry pkennonw",
  "i aqmunioet gwahraytp einsn ",
  "hgaotien gm atcoh ihnaep",
  "iptecno u!l dbbee yfoour",
  "snuocwk m.y rkoecikteht."
};

char g_Gfx_WinnerAnimFrame = '\0';

char* s_PlayerDatFilePath = "..\\gtadata\\player_a.dat"; // idb
char* g_PlayerDefaultNames[3] = { "BILLY", "PAUL", "STEVE" };
char g_IsSplashLoaded = '\0';
int g_IsMultiplayer = 0;
char g_IsMissionScoreProcessed = '\0';
int g_ActiveCutsceneIndex = -1;
int g_NetworkRoleState = 0;
char g_bSkipCDAudioWarning = '\0';
int g_MenuNetworkServerCurrentSelectionIndex = 0;
int g_MenuNetworkServerScrollOffset = 0; // idb
int g_bLobbyNeedsInitialization = 1;


uint8_t G_UI_BlinkTimer = 0u;
int g_MenuCursorBlinkTimer = 0;
int g_MenuCursorAnimFrame = 0;

bool G_IsLanguageInitialized = 0;

char* G_Text_Story;
char* G_Text_DidNotFinish;
int16_t g_MenuDefaultCityIndex;
char* G_Text_Shighest;
char* G_Text_MultiOptions;
char* G_Text_CDText;
char* g_Text_Play;
char* G_Text_Kills;
int g_CurrentMenuState;
char* G_Text_Cancel;
char* G_Text_NoWin;
char* G_Text_CrimeSHO;
char* G_Text_CrimeRTA;
char g_CreditsSystemInitialized;
char* g_Text_Save;
char* G_Text_Normal;
char G_TextEntryNameBuffer[16];
char* G_Text_EndGame;
char* G_Text_Winner; // idb
char* G_Text_MissionsComp;
char* G_Text_RKey;
char* G_Text_GatherNetwork; // idb
char* G_Text_LoadingDemo;
ImageSurface g_Image_fplaynSplashScreen;
char* G_Text_Radio;
char* G_Text_Scores;
char* G_Text_CDMessage; // idb
char* G_Text_CommsVerError; // idb
int g_PendingLevelLoadAction;
char* g_Text_Text;
char* G_Text_RaceResults; // idb
char* g_Text_Quit;
char* g_Text_Slow;
char* g_Text_Fast;
char* G_Text_WinScore;
char* g_Text_Off;
char* G_Text_Abandon;
char* G_Text_JoinNetwork; // idb
char* G_Text_Rename;
char* g_Text_Fix1; // idb
char* g_Text_Fix4;
char* g_Text_Fix5; // idb
char* g_Text_Fix2;
char* g_Text_Fix3; // idb
char* G_Text_SDColon;
char* G_Text_FinalScores; // idb
ImageSurface g_Image_fbmgSplashScreen;
char* G_Text_Crimes; // idb
char* G_Text_Music;
uint8_t g_NewChapterRecordFlags[6];
PlayerProfile g_PlayerSettings;
ImageSurface g_Image_fdmaSplashScreen;
char* G_Text_DelKey;
char pText[12]; // idb
int g_PostCutsceneStateTarget;
char* G_Text_CrimeBAN;
char* G_Text_EscapeKey;
char* G_Text_CrimeCAR;
char* G_Text_SecretsFound;
FontSpriteSheet* g_LoadedCutsceneResources[ATG_CUTSCENE_RESOURCE_COUNT];
char* G_Text_CDMessage_0;
ImageSurface g_CharacterPortraitImageSurfaces[8];
char* G_Text_SSColon;
char* g_Text_On;
char* G_Text_EndScore;
char g_szMenuErrorText[256]; // idb
char* G_Text_DemoMessage;
char* G_Text_Loading; // idb
char* G_Text_DSColon;
char* G_Text_Constant;
char g_UIString_MissionEndText[1024]; // idb
char* G_Text_WinKills;
char g_MenuSharedTextBuffer[1024]; // idb
int g_bForceMenuCursorReset;
char* G_Text_Sound;
char* G_Text_CDTitle; // idb
CityMissionData* g_MultiplerCityTablePtr;
char* G_Text_WinRace;
char* G_Text_Reset; // idb
char* G_Text_SvgaError; // idb
char* G_Text_Chapter;
char* G_Text_HighScores;
char* G_Text_ReturnKey;
int G_MenuVerticalSelectionIndex; // idb
char* G_Text_SpaceKey;
char* G_Text_CrimeMUR;
uint8_t g_HighScoreNewEntryBlinkFlags[4];
char* g_Text_Menu;
int g_MenuLifecycleReturnValue;
uint8_t g_PlayerNetmatchOutcome[4];
char* G_Text_Loser;
char* G_Text_Options; // idb
char* G_Text_CommsFailed;
char* G_Text_Score;
char* G_Text_MusicMode;
char* G_Text_Finish;
char* G_Text_EndKills;
char* G_Text_CrimeHIJ;
char* G_Text_TransEffects;
int g_NetMatchOutcome;
char* G_Text_StatusStr;
int g_CreditsLineHeight;
int g_MenuSelectedPlayerNetworkRole; // idb
char* G_Text_Colour; // idb
char* G_Text_CrimeHAR;


/* Inlined into UI_LoadOrCreatePlayerSettings in retail, at its start, and into
   UI_ProcessAudioAndPerformanceMenuInput (result ignored: lone cmp eax,3F1h). */
static __inline int32_t UI_ReadPlayerSettingsFile(void)
{
    FILE* file;

    file = fopen(s_PlayerDatFilePath, "rb");
    if (!file)
        return 0;
    if (fread(&g_PlayerSettings, 1, sizeof(g_PlayerSettings), file) != sizeof(g_PlayerSettings))
    {
        fclose(file);
        return 0;
    }
    fclose(file);
    return 1;
}

/* Retail inlines Audio_SyncMixerToSettings into UI_ProcessAudioAndPerformanceMenuInput. */
static __inline void Audio_SyncMixerInline(void)
{
    if (g_PlayerSettings.SFXVolume < 0 || g_PlayerSettings.SFXVolume > 7 ||
        g_PlayerSettings.MusicVolume < 0 || g_PlayerSettings.MusicVolume > 7)
    {
        sys_FatalEngineError(ERR_VOLUME_OUT_OF_RANGE, 478, 0);
    }

    if (g_PlayerSettings.SFXVolume == 0)
        Audio_SetSfxEnabled(0);
    else
        Audio_SetSfxEnabled(1);

    Audio_SetSfxVolumeFromPlayerSettings(g_PlayerSettings.SFXVolume);

    if (g_PlayerSettings.MusicVolume == 0)
    {
        Audio_SetMusicEnabled(0);
        Audio_SetMusicVolumeFromPlayerSettings(g_PlayerSettings.MusicVolume);
    }
    else
    {
        Audio_SetMusicEnabled(1);
        Audio_SetMusicVolumeFromPlayerSettings(g_PlayerSettings.MusicVolume);
    }
}

//----- (004070A0) --------------------------------------------------------
void Menu_DrawBottomRightEnterPrompt(char* pTextAction)
{
    int TextWidth; // eax

    sprintf(g_MenuSharedTextBuffer, G_Text_SSColon, G_Text_ReturnKey, pTextAction);
    TextWidth = UI_GetTextWidth(g_FontSheet_MenuText, g_MenuSharedTextBuffer);
    UI_DrawText(g_FontSheet_MenuText, 640 - TextWidth, 480 - g_FontSheet_MenuText->charHeight, g_MenuSharedTextBuffer);
}

//----- (00407110) --------------------------------------------------------
void Menu_DrawBottomLeftEscapePrompt(const char* text)
{
    sprintf(g_MenuSharedTextBuffer, G_Text_SSColon, G_Text_EscapeKey, text);
    UI_DrawText(g_FontSheet_MenuText, 0, 480 - g_FontSheet_MenuText->charHeight, g_MenuSharedTextBuffer);
}

//----- (00405DE0) --------------------------------------------------------
void MenuLanguage_Initialize()
{
    int32_t cityIndex;
    int32_t spCity;
    int32_t spMission;
    int32_t mpCity;
    int32_t mpMission;
    char* languageTextString;
    char* spMissionName;
    char* mpMissionName;

    if (!G_IsLanguageInitialized)
    {
        G_IsLanguageInitialized = 1;

        // Clean city name table loop (indices 0 to 2)
        for (cityIndex = 0; cityIndex < 3; ++cityIndex)
        {
            sprintf(g_szStringScratchpad, "city%d", cityIndex);
            languageTextString = GetLanguageTextString(g_szStringScratchpad);
            g_SinglePlayerCityTable[cityIndex].pszCityName = languageTextString;
            g_MultiplayerCityTable[cityIndex].pszCityName = languageTextString;
        }

        // Single-player missions loop
        for (spCity = 0; spCity < 3; ++spCity)
        {
            for (spMission = 0; spMission < g_SinglePlayerCityTable[spCity].missionCount; ++spMission)
            {
                sprintf(g_szStringScratchpad, "mission%d", g_SinglePlayerCityTable[spCity].missionIds[spMission]);
                spMissionName = GetLanguageTextString(g_szStringScratchpad);
                g_SinglePlayerCityTable[spCity].pszMissionNames[spMission] = spMissionName;
            }
        }

        // Multiplayer missions loop
        for (mpCity = 0; mpCity < 3; ++mpCity)
        {
            for (mpMission = 0; mpMission < g_MultiplayerCityTable[mpCity].missionCount; ++mpMission)
            {
                sprintf(g_szStringScratchpad, "mission%d", g_MultiplayerCityTable[mpCity].missionIds[mpMission]);
                mpMissionName = GetLanguageTextString(g_szStringScratchpad);
                g_MultiplayerCityTable[mpCity].pszMissionNames[mpMission] = mpMissionName;
            }
        }

        G_Text_SSColon = GetLanguageTextString("sscolon");
        G_Text_SDColon = GetLanguageTextString("sdcolon");
        G_Text_DSColon = GetLanguageTextString("dscolon");
        G_Text_CDMessage_0 = GetLanguageTextString("cd-message");
        G_Text_HighScores = GetLanguageTextString("high-scores");
        G_Text_WinScore = GetLanguageTextString("win-score");
        G_Text_WinRace = GetLanguageTextString("win-race");
        G_Text_WinKills = GetLanguageTextString("win-kills");
        g_Text_On = GetLanguageTextString("On");
        g_Text_Off = GetLanguageTextString("Off");
        G_Text_Chapter = GetLanguageTextString("chapter:");
        G_Text_SpaceKey = GetLanguageTextString("spc-key");
        G_Text_ReturnKey = GetLanguageTextString("rtn-key");
        G_Text_EscapeKey = GetLanguageTextString("esc-key");
        G_Text_StatusStr = GetLanguageTextString("status");
        g_Text_Quit = GetLanguageTextString("Quit");
        g_Text_Play = GetLanguageTextString("Play");
        G_Text_Cancel = GetLanguageTextString("Cancel");
        G_Text_CommsFailed = GetLanguageTextString("commsfail");
        G_Text_CommsVerError = GetLanguageTextString("commsversionerror");
        G_Text_SvgaError = GetLanguageTextString("svgaerror");
        G_Text_Loading = GetLanguageTextString("Loading");
        G_Text_LoadingDemo = GetLanguageTextString("LoadingDemo");
        G_Text_GatherNetwork = GetLanguageTextString("GatherNetwork");
        G_Text_JoinNetwork = GetLanguageTextString("JoinNetwork");
        G_Text_Options = GetLanguageTextString("Options");
        G_Text_Sound = GetLanguageTextString("Sound");
        G_Text_Music = GetLanguageTextString("Music");
        g_Text_Text = GetLanguageTextString("Text");
        g_Text_Slow = GetLanguageTextString("Slow");
        G_Text_Normal = GetLanguageTextString("Normal");
        g_Text_Fast = GetLanguageTextString("Fast");
        G_Text_MusicMode = GetLanguageTextString("music-mode");
        G_Text_TransEffects = GetLanguageTextString("trans-effects");
        G_Text_Constant = GetLanguageTextString("constant");
        G_Text_Radio = GetLanguageTextString("radio");
        g_Text_Save = GetLanguageTextString("save");
        G_Text_MultiOptions = GetLanguageTextString("multi-options");
        G_Text_EndGame = GetLanguageTextString("end-game");
        G_Text_EndScore = GetLanguageTextString("end-score");
        G_Text_Score = GetLanguageTextString("Score");
        G_Text_Kills = GetLanguageTextString("kills");
        G_Text_EndKills = GetLanguageTextString("end-kills");
        G_Text_Scores = GetLanguageTextString("scores");
        G_Text_DelKey = GetLanguageTextString("del-key");
        G_Text_Rename = GetLanguageTextString("rename");
        G_Text_RKey = GetLanguageTextString("r-key");
        G_Text_Reset = GetLanguageTextString("Reset");
        G_Text_Finish = GetLanguageTextString("finish");
        G_Text_CrimeRTA = GetLanguageTextString("crimeRTA");
        G_Text_CrimeHAR = GetLanguageTextString("crimeHAR");
        G_Text_CrimeHIJ = GetLanguageTextString("crimeHIJ");
        G_Text_CrimeCAR = GetLanguageTextString("crimeCAR");
        G_Text_CrimeSHO = GetLanguageTextString("crimeSHO");
        G_Text_CrimeMUR = GetLanguageTextString("crimeMUR");
        G_Text_CrimeBAN = GetLanguageTextString("crimeBAN");
        G_Text_DidNotFinish = GetLanguageTextString("did-not-finish");
        G_Text_Shighest = GetLanguageTextString("shighest");
        G_Text_Crimes = GetLanguageTextString("crimes");
        G_Text_MissionsComp = GetLanguageTextString("missions-comp");
        G_Text_SecretsFound = GetLanguageTextString("secrets_found");
        G_Text_RaceResults = GetLanguageTextString("race-results");
        G_Text_FinalScores = GetLanguageTextString("final-scores");
        G_Text_Abandon = GetLanguageTextString("abandon");
        G_Text_Winner = GetLanguageTextString("winner");
        G_Text_Loser = GetLanguageTextString("loser");
        G_Text_NoWin = GetLanguageTextString("no-win");
        g_Text_Menu = GetLanguageTextString("menu");
        G_Text_Story = GetLanguageTextString("story");
        G_Text_Colour = GetLanguageTextString("colour");
        G_Text_CDTitle = GetLanguageTextString("cd-title");
        G_Text_CDText = GetLanguageTextString("cd-text");
        G_Text_CDMessage = GetLanguageTextString("cd-message");
        G_Text_DemoMessage = GetLanguageTextString("demo-message");
        g_Text_Fix1 = GetLanguageTextString("fix1");
        g_Text_Fix2 = GetLanguageTextString("fix2");
        g_Text_Fix3 = GetLanguageTextString("fix3");
        g_Text_Fix4 = GetLanguageTextString("fix4");
        g_Text_Fix5 = GetLanguageTextString("fix5");
    }
}

//----- (00406470) --------------------------------------------------------
void PlayerSettings_InitializeMultiplayerRulesByMapId(int16_t targetMapId, uint8_t requestedGameMode, int rulesLimitValue)
{
    int map;
    int city;

    for (city = 0; city < 3; city++)
    {
        for (map = 0; map < g_MultiplerCityTablePtr[city].missionCount; map++)
        {
            if (g_MultiplerCityTablePtr[city].missionIds[map] == targetMapId)
            {
                CUR_PROFILE.selectedMap[g_IsMultiplayer] = map;
                CUR_PROFILE.selectedCity[g_IsMultiplayer] = city;
                break;
            }
        }
    }

    if (!g_MultiplerCityTablePtr[CUR_PROFILE.selectedCity[g_IsMultiplayer]]
        .mapFlags[CUR_PROFILE.selectedMap[g_IsMultiplayer]])
    {
        g_PlayerSettings.game_mode = requestedGameMode;
        if (requestedGameMode == 0)
            g_PlayerSettings.default_frag_limit = rulesLimitValue;
        else
            g_PlayerSettings.default_time_limit = rulesLimitValue;
    }
}

//----- (00406550) --------------------------------------------------------
CharacterProfile* PlayerSettings_GetSelectedCharacterProfile()
{
    return &g_PlayerSettings.profile[g_PlayerSettings.SelectedCharacterIndex];
}

//----- (00406570) --------------------------------------------------------
char PlayerSettings_GetSelectedCharacterIndex()
{
    return g_PlayerSettings.SelectedCharacterIndex;
}

//----- (00406580) --------------------------------------------------------
void PlayerSettings_GetSessionWinConditions(uint8_t* out_winConditionType, int* out_targetLimitValue)
{
    // Early guard clause places '-1' block inline at 0x0B-0x15
    if (!g_NetworkRoleState)
    {
        *out_winConditionType = (uint8_t)-1;
        return;
    }

    if (g_MultiplerCityTablePtr[g_PlayerSettings.profile[g_PlayerSettings.SelectedCharacterIndex].selectedCity[g_IsMultiplayer]].mapFlags[g_PlayerSettings.profile[g_PlayerSettings.SelectedCharacterIndex].selectedMap[g_IsMultiplayer]])
    {
        *out_winConditionType = 2;
    }
    else
    {
        *out_winConditionType = g_PlayerSettings.game_mode;
    }

    // Inverted check generates 'jne short 82' branch to time limit
    if (!g_PlayerSettings.game_mode)
    {
        *out_targetLimitValue = g_PlayerSettings.default_frag_limit;
    }
    else
    {
        *out_targetLimitValue = g_PlayerSettings.default_time_limit;
    }
}

//----- (00406D10) --------------------------------------------------------
/* gta_uk.exe 00437E20: UK name/score column spacing below. */
void UI_DrawHighScores(int renderX, int renderY, int highScoreIdx)
{
    int32_t y;
    HighScoreEntry* entry;
    FontSpriteSheet* font;
    uint8_t blink;
    int32_t scoreX;
    int32_t i;

    Font_DrawCenteredString(g_FontSheet_MenuText, G_Text_HighScores, renderX, renderY, 184);
    i = 0;
    entry = g_PlayerSettings.highScores[highScoreIdx].top3;
    y = 48;
    font = g_FontSheet_MMiss;
    blink = G_UI_BlinkTimer;
    do
    {
        if (entry->score)
        {
            G_UI_BlinkTimer = blink;
            if (!g_HighScoreNewEntryBlinkFlags[i])
                goto draw;
            G_UI_BlinkTimer = ++blink;
            if (blink == 6)
            {
                blink = 0;
                G_UI_BlinkTimer = 0;
            }
            if (blink < 3u)
            {
            draw:
#ifdef ATG_ENHANCEMENTS
                /* gta_uk.exe 00437E20: London shifts names, widens the score field. */
                UI_RenderText(font, renderX + Campaign_MenuLayout()->scoreNameDX, y + renderY, entry->name);
#else
                UI_RenderText(font, renderX, y + renderY, entry->name);
#endif
                sprintf(g_szStringScratchpad, "%d", entry->score);
#ifdef ATG_ENHANCEMENTS
                scoreX = Campaign_MenuLayout()->scoreFieldWidth - Font_GetStringWidth(g_FontSheet_MMiss, g_szStringScratchpad);
#else
                scoreX = 72 - Font_GetStringWidth(g_FontSheet_MMiss, g_szStringScratchpad);
#endif
                font = g_FontSheet_MMiss;
                if (scoreX < 0)
                    scoreX = 0;
#ifdef ATG_ENHANCEMENTS
                UI_RenderText(font, renderX + scoreX + Campaign_MenuLayout()->scoreValueDX, y + renderY, g_szStringScratchpad);
#else
                UI_RenderText(font, renderX + scoreX + 112, y + renderY, g_szStringScratchpad);
#endif
                font = g_FontSheet_MMiss;
                blink = G_UI_BlinkTimer;
            }
        }
        ++entry;
        y -= 12;
        G_UI_BlinkTimer = blink;
        ++i;
    } while (y > 12);
}

//----- (00406E40) --------------------------------------------------------
void UI_DrawNetplayResultsScreen()
{
    int32_t y;
    char* pText;
    char game_mode;
    char* pCityName;
    char* pMissionName;

    if (!g_NetworkRoleState)
    {
        y = 330;
    }
    else
    {
        y = 300;
        pText = NULL;
        game_mode = g_MultiplerCityTablePtr[CUR_PROFILE.selectedCity[g_IsMultiplayer]].mapFlags[CUR_PROFILE.selectedMap[g_IsMultiplayer]] ? 2 : g_PlayerSettings.game_mode;

        switch (game_mode)
        {
        case 0:
            sprintf(g_szStringScratchpad, G_Text_WinScore, g_PlayerSettings.default_frag_limit);
            pText = g_szStringScratchpad;
            break;

        case 1:
            sprintf(g_szStringScratchpad, G_Text_WinKills, g_PlayerSettings.default_time_limit);
            pText = g_szStringScratchpad;
            break;

        case 2:
            pText = G_Text_WinRace;
            break;
        }

        UI_DrawText(g_FontSheet_MenuText, 320 - UI_GetTextWidth(g_FontSheet_MenuText, pText) / 2, 360, pText);

        sprintf(g_szStringScratchpad, G_Text_Colour, UI_GetNetPlayerColorString());
        UI_DrawText(g_FontSheet_MenuText, 320 - UI_GetTextWidth(g_FontSheet_MenuText, g_szStringScratchpad) / 2, 390, g_szStringScratchpad);
    }

    pCityName = g_MultiplerCityTablePtr[CUR_PROFILE.selectedCity[g_IsMultiplayer]].pszCityName;

    if (!g_NetworkRoleState)
    {
        if (G_IsJapaneseFontEnabled)
        {
            sprintf(g_szStringScratchpad, G_Text_Chapter, CUR_PROFILE.selectedMap[g_IsMultiplayer] + 1, pCityName);
        }
        else
        {
            sprintf(g_szStringScratchpad, G_Text_Chapter, pCityName, CUR_PROFILE.selectedMap[g_IsMultiplayer] + 1);
        }
        pCityName = g_szStringScratchpad;
    }

    UI_DrawText(g_FontSheet_MenuText, 320 - UI_GetTextWidth(g_FontSheet_MenuText, pCityName) / 2, y, pCityName);

    pMissionName = g_MultiplerCityTablePtr[CUR_PROFILE.selectedCity[g_IsMultiplayer]].pszMissionNames[CUR_PROFILE.selectedMap[g_IsMultiplayer]];
    UI_RenderText(g_FontSheet_MenuText, 320 - Font_GetStringWidth(g_FontSheet_MenuText, pMissionName) / 2, y + 30, pMissionName);
}

//----- (00407160) --------------------------------------------------------
void Menu_DrawLobbyStatus()
{
    char* v0; // eax
    char* v1; // eax

    v0 = Menu_BuildMultiplayerHeaderString();
    UI_DrawHeaderString(360, v0);
    v1 = Menu_BuildLobbyStatusString();
    sprintf(g_MenuSharedTextBuffer, G_Text_SSColon, G_Text_StatusStr, v1);
    Font_DrawCenteredToScreenBuffer(428, g_MenuSharedTextBuffer);
}

//----- (004071B0) --------------------------------------------------------
void Audio_SyncMixerToSettings()
{
    if (g_PlayerSettings.SFXVolume < 0 || g_PlayerSettings.SFXVolume > 7 ||
        g_PlayerSettings.MusicVolume < 0 || g_PlayerSettings.MusicVolume > 7)
    {
        sys_FatalEngineError(ERR_VOLUME_OUT_OF_RANGE, 478, 0);
    }

    if (g_PlayerSettings.SFXVolume == 0)
        Audio_SetSfxEnabled(0);
    else
        Audio_SetSfxEnabled(1);

    Audio_SetSfxVolumeFromPlayerSettings(g_PlayerSettings.SFXVolume);

    if (g_PlayerSettings.MusicVolume == 0)
    {
        Audio_SetMusicEnabled(0);
        Audio_SetMusicVolumeFromPlayerSettings(g_PlayerSettings.MusicVolume);
    }
    else
    {
        Audio_SetMusicEnabled(1);
        Audio_SetMusicVolumeFromPlayerSettings(g_PlayerSettings.MusicVolume);
    }
}

/* Retail reset inlines this mission lookup at 004078FA through 00407918. */
static __inline bool Menu_IsCityMissionUnlockedInline(int32_t cityIndex, int32_t missionIndex)
{
    int32_t playerIndex = g_PlayerSettings.SelectedCharacterIndex;
    int32_t chapterIndex = g_MultiplerCityTablePtr[cityIndex].highScoreIndices[missionIndex];
    return g_PlayerSettings.profile[playerIndex].chapterUnlocked[chapterIndex] != -1;
}

//----- (004078B0) --------------------------------------------------------

void UI_ResetMenuBuffers()
{
    int32_t v0; // ecx
    int32_t v1; // si
    int32_t v2; // edx

    v0 = 0;
    if (!g_NetworkRoleState)
    {
        g_MultiplerCityTablePtr = g_SinglePlayerCityTable;
        g_MenuDefaultCityIndex = -1;
        v1 = 0;
        do
        {
            v2 = g_MultiplerCityTablePtr[v0].missionCount - 1;
            if (v2 >= 0)
            {
                while (1)
                {
                    g_MultiplerCityTablePtr[v0].citySelectionState = -1;
                    if (Menu_IsCityMissionUnlockedInline(v0, v2))
                        break;
                    if (--v2 < 0)
                        goto LABEL_8;
                }
                g_MenuDefaultCityIndex = v1;
                g_MultiplerCityTablePtr[v0].citySelectionState = v2;
            }
        LABEL_8:
            ++v0;
            ++v1;
        } while (v0 < 3);
        if (g_IsDemoTimeLimitActive)
        {
            g_MenuDefaultCityIndex = 0;
            g_MultiplerCityTablePtr->citySelectionState = 0;
        }
    }
    else
    {
        g_MultiplerCityTablePtr = g_MultiplayerCityTable;
        g_MenuDefaultCityIndex = 2;
    }
}

//----- (00407240) --------------------------------------------------------
void GameState_InitializeMenuGameState(int32_t targetState)
{
    CharacterProfile* profile;
    char Buffer[32];
    int32_t bestPlayer;
    int32_t i;
    FILE* fp;
    int32_t chapter;
    int32_t value;
    int32_t bestScore;
    int32_t winners;
    char* fontName;
    int32_t pos;
    int32_t bestFrags;
    HighScoreEntry* entry;
    int32_t shift;
    int32_t score;

    if (targetState == 1)
    {
        g_CutsceneFallbackTimer = 0;
        if (!g_IsMultiplayer && g_MissionEndStatus == 1)
        {
            g_RequestedCutsceneIndex = g_MultiplerCityTablePtr[CUR_PROFILE.selectedCity[g_IsMultiplayer]].highScoreIndices[CUR_PROFILE.selectedMap[g_IsMultiplayer]];
            CUR_PROFILE.cutsceneUnlocks[g_RequestedCutsceneIndex] = 1;
        }
        else
        {
            targetState = 13;
        }
    }

    switch (targetState)
    {
    case 1:
        for (i = 0; i < g_CutsceneFrameCounts[g_RequestedCutsceneIndex]; i++)
        {
#ifdef ATG_ENHANCEMENTS
            /* Gta_61.exe 00436B10 loads five layers, host keeps retail
               four-wide font-name tables and selects 1961 separately. */
            if (Campaign_IsLondon61())
                fontName = (char*)Campaign_1961CutsceneFont(i, g_CurrentBitDepth == 257);
            else
#endif
            fontName = g_CurrentBitDepth == 257 ? g_CutsceneFontNames_HighColor[g_RequestedCutsceneIndex][i] : g_CutsceneFontNames_LowColor[g_RequestedCutsceneIndex][i];
            sprintf(Buffer, "..\\gtadata\\%s.fon", fontName);
            Font_LoadIndexedSpriteSheet(&g_LoadedCutsceneResources[i], Buffer, 1, 1);
        }
        if (g_RequestedCutsceneIndex != g_ActiveCutsceneIndex)
        {
            SplashScreen_LoadForCutscene(g_CutsceneFilePaths[g_RequestedCutsceneIndex]);
            g_ActiveCutsceneIndex = g_RequestedCutsceneIndex;
        }
        Audio_BeginPlayCutsceneAudio(g_RequestedCutsceneIndex);
        break;
    case 4:
        if (g_CheckForGameCD)
            g_bSkipCDAudioWarning = Audio_ValidateGameCD();
        else
            g_bSkipCDAudioWarning = 1;
        break;
    case 5:
    case 6:
    case 7:
        g_IsMissionScoreProcessed = 0;
        break;
    case 8:
        if (g_CurrentMenuState == 1)
        {
            for (i = 0; i < g_CutsceneFrameCounts[g_RequestedCutsceneIndex]; i++)
                Font_PaletteResourceDestructor(&g_LoadedCutsceneResources[i]);
        }
        memset(g_HighScoreNewEntryBlinkFlags, 0, 3);
        memset(g_NewChapterRecordFlags, 0, 6);
        UI_ResetMenuBuffers();
        break;
    case 11:
        UI_ResetMenuBuffers();
        memset(g_HighScoreNewEntryBlinkFlags, 0, 3);
        memset(g_NewChapterRecordFlags, 0, 6);
        break;
    case 12:
        G_TextEntryNameBuffer[0] = 0;
        break;
    case 13:
        if (g_CurrentMenuState == 1)
        {
            for (i = 0; i < g_CutsceneFrameCounts[g_RequestedCutsceneIndex]; i++)
                Font_PaletteResourceDestructor(&g_LoadedCutsceneResources[i]);
        }
        g_UIString_MissionEndText[0] = 0;
        score = Game_SetupMissionEndText(g_UIString_MissionEndText);
        chapter = g_MultiplerCityTablePtr[CUR_PROFILE.selectedCity[g_IsMultiplayer]].highScoreIndices[CUR_PROFILE.selectedMap[g_IsMultiplayer]];
        memset(g_HighScoreNewEntryBlinkFlags, 0, 3);
        memset(g_NewChapterRecordFlags, 0, 6);
        if (!g_NetworkRoleState && !g_IsMissionScoreProcessed)
        {
            if (CUR_PROFILE.chapterUnlocked[chapter] < score)
            {
                g_NewChapterRecordFlags[chapter] = 1;
                CUR_PROFILE.chapterUnlocked[chapter] = score;
            }
            profile = &CUR_PROFILE;
            entry = &g_PlayerSettings.highScores[chapter].top3[2];
            for (pos = 2; pos >= 0; entry--, pos--)
            {
                if (entry->score < score)
                {
                    for (shift = 0; shift < pos; shift++)
                    {
                        g_PlayerSettings.highScores[chapter].top3[shift].score = g_PlayerSettings.highScores[chapter].top3[shift + 1].score;
                        strcpy(g_PlayerSettings.highScores[chapter].top3[shift].name, g_PlayerSettings.highScores[chapter].top3[shift + 1].name);
                    }
                    g_PlayerSettings.highScores[chapter].top3[pos].score = score;
                    strcpy(g_PlayerSettings.highScores[chapter].top3[pos].name, profile->characterName);
                    g_HighScoreNewEntryBlinkFlags[pos] = 1;
                    break;
                }
            }
            chapter = g_MultiplerCityTablePtr[CUR_PROFILE.selectedCity[g_IsMultiplayer]].highScoreIndices[CUR_PROFILE.selectedMap[g_IsMultiplayer]];
            if (g_MissionEndStatus == 1 && chapter < 5 && CUR_PROFILE.chapterUnlocked[chapter + 1] == -1)
                CUR_PROFILE.chapterUnlocked[chapter + 1] = 0;
            g_IsMissionScoreProcessed = 1;
        }
        else
        {
            bestFrags = 1;
            bestPlayer = -1;
            bestScore = 1;
            winners = 0;
            memset(g_PlayerNetmatchOutcome, 0, 4);
            if (g_MultiplerCityTablePtr[CUR_PROFILE.selectedCity[g_IsMultiplayer]].mapFlags[CUR_PROFILE.selectedMap[g_IsMultiplayer]])
            {
                for (i = 0; i < 4; i++)
                {
                    if (Player_GetCurrentScore(i) != -1 && !Player_GetRacePlacement(i))
                        bestPlayer = i;
                }
                if (g_MissionEndStatus == 7)
                    g_NetMatchOutcome = 3;
                else if (bestPlayer == g_LocalPlayerId)
                    g_NetMatchOutcome = 0;
                else if (bestPlayer == -1)
                    g_NetMatchOutcome = 2;
                else
                    g_NetMatchOutcome = 1;
            }
            else
            {
                switch (g_PlayerSettings.game_mode)
                {
                case 0:
                    for (i = 0; i < 4; i++)
                    {
                        value = Player_GetCurrentScore(i);
                        if (value >= bestScore)
                            bestScore = value;
                    }
                    for (i = 0; i < 4; i++)
                    {
                        if (Player_GetCurrentScore(i) == bestScore)
                        {
                            g_PlayerNetmatchOutcome[i] = 1;
                            winners++;
                        }
                    }
                    break;
                case 1:
                    for (i = 0; i < 4; i++)
                    {
                        if (Player_GetCurrentScore(i) != -1)
                        {
                            value = Player_GetFragCount(i);
                            if (value >= bestFrags)
                                bestFrags = value;
                        }
                    }
                    for (i = 0; i < 4; i++)
                    {
                        if (Player_GetCurrentScore(i) != -1 && bestFrags == Player_GetFragCount(i))
                        {
                            g_PlayerNetmatchOutcome[i] = 1;
                            winners++;
                        }
                    }
                    break;
                }
                if (g_MissionEndStatus == 7)
                    g_NetMatchOutcome = 3;
                else if (!winners)
                    g_NetMatchOutcome = 2;
                else
                {
                    g_NetMatchOutcome = 0;
                    if (!g_PlayerNetmatchOutcome[g_LocalPlayerId])
                        g_NetMatchOutcome = 1;
                }
            }
        }
        UI_ResetMenuBuffers();
        g_PlayerSettings.displayModeId = Video_GetCurrentDisplayModeIdx();
        fp = fopen(s_PlayerDatFilePath, "wb");
        if (!fp)
            sys_FatalEngineError(ERR_CANNOT_OPEN_FILE, 478, s_PlayerDatFilePath);
        if (fwrite(&g_PlayerSettings, 1, sizeof(g_PlayerSettings), fp) != sizeof(g_PlayerSettings))
            sys_FatalEngineError(ERR_CANNOT_WRITE_DATA, 478, s_PlayerDatFilePath);
        fclose(fp);
        break;
    case 19:
        g_bForceMenuCursorReset = 1;
        break;
    }
    g_bForceMenuCursorReset = 1;
    g_CurrentMenuState = targetState;
}


//----- (00407970) --------------------------------------------------------
void Menu_TickNetworkErrorScreen(uint32_t inputFlags, int32_t errorCode)
{
    int32_t textWidth;

    if ((inputFlags & 0x230) != 0)
        GameState_InitializeMenuGameState(7);
    UI_BlitMenuBuffers(1, 0);
    UI_DrawHeaderString(360, Menu_BuildMultiplayerHeaderString());
    if (errorCode == 19)
        UI_DrawText(g_FontSheet_MenuText, 320 - UI_GetTextWidth(g_FontSheet_MenuText, G_Text_CommsVerError) / 2, 428, G_Text_CommsVerError);
    else
        UI_DrawText(g_FontSheet_MenuText, 320 - UI_GetTextWidth(g_FontSheet_MenuText, G_Text_CommsFailed) / 2, 428, G_Text_CommsFailed);
    sprintf(g_MenuSharedTextBuffer, G_Text_SSColon, G_Text_EscapeKey, g_Text_Quit);
    textWidth = UI_GetTextWidth(g_FontSheet_MenuText, g_MenuSharedTextBuffer);
    UI_DrawText(g_FontSheet_MenuText, 640 - textWidth, 480 - g_FontSheet_MenuText->charHeight, g_MenuSharedTextBuffer);
    j_Gfx_FramePresent();
}

//----- (00407A60) --------------------------------------------------------
/* gta_uk.exe 00437A30: extracted draw routine supplies UK coordinates and cursor offsets. */
void ProcessLevelSelectionMenuInput(uint32_t inputBitmask)
{
    int32_t card;
    int32_t x;
    int32_t mission;
    int32_t textWidth;
    FILE* fp;
    char animFrameStr[2];
    char cursorFrameStr[2];
    int32_t cityIdx;
    int32_t cardY[3];
    int32_t drawY;
    int32_t drawX;
    int32_t cardFont[3];
    int32_t cardX[3];
    int32_t missionIndent[3];

    if (inputBitmask & 4)
    {
        Audio_ConditionalPlaySoundEffect(0);
        CUR_PROFILE.selectedMap[g_IsMultiplayer] = 0;
        CUR_PROFILE.selectedCity[g_IsMultiplayer]--;
        if (CUR_PROFILE.selectedCity[g_IsMultiplayer] < 0)
            CUR_PROFILE.selectedCity[g_IsMultiplayer] = g_MenuDefaultCityIndex;
    }
    if (inputBitmask & 8)
    {
        Audio_ConditionalPlaySoundEffect(1);
        CUR_PROFILE.selectedMap[g_IsMultiplayer] = 0;
        CUR_PROFILE.selectedCity[g_IsMultiplayer]++;
        if (g_MenuDefaultCityIndex < CUR_PROFILE.selectedCity[g_IsMultiplayer])
            CUR_PROFILE.selectedCity[g_IsMultiplayer] = 0;
    }
    if (inputBitmask & 1)
    {
        Audio_ConditionalPlaySoundEffect(7);
        CUR_PROFILE.selectedMap[g_IsMultiplayer]--;
        if (CUR_PROFILE.selectedMap[g_IsMultiplayer] < 0)
            CUR_PROFILE.selectedMap[g_IsMultiplayer] = g_MultiplerCityTablePtr[CUR_PROFILE.selectedCity[g_IsMultiplayer]].citySelectionState;
    }
    if (inputBitmask & 2)
    {
        Audio_ConditionalPlaySoundEffect(8);
        CUR_PROFILE.selectedMap[g_IsMultiplayer]++;
        if (g_MultiplerCityTablePtr[CUR_PROFILE.selectedCity[g_IsMultiplayer]].citySelectionState < CUR_PROFILE.selectedMap[g_IsMultiplayer])
            CUR_PROFILE.selectedMap[g_IsMultiplayer] = 0;
    }
    if (inputBitmask & 0x20)
    {
        GameState_InitializeMenuGameState(11);
        Audio_ConditionalPlaySoundEffect(4);
    }
    if (inputBitmask & 0x10)
    {
        Audio_ConditionalPlaySoundEffect(2);
        if (!g_NetworkRoleState)
        {
            Game_OverrideCurrentMissionId(g_MultiplerCityTablePtr[CUR_PROFILE.selectedCity[g_IsMultiplayer]].missionIds[CUR_PROFILE.selectedMap[g_IsMultiplayer]]);
            Mission_LoadCurrent();
            g_PendingLevelLoadAction = 1;
            GameState_InitializeMenuGameState(6);
            Audio_SyncMixerInline();
        }
        else
        {
            Game_OverrideCurrentMissionId(g_MultiplerCityTablePtr[CUR_PROFILE.selectedCity[g_IsMultiplayer]].missionIds[CUR_PROFILE.selectedMap[g_IsMultiplayer]]);
            Mission_LoadCurrent();
            if (g_MultiplerCityTablePtr[CUR_PROFILE.selectedCity[g_IsMultiplayer]].mapFlags[CUR_PROFILE.selectedMap[g_IsMultiplayer]])
            {
                Net_SetNetworkRole(0);
                g_MenuSelectedPlayerNetworkRole = 1;
                g_bLobbyNeedsInitialization = 1;
                if (NetLobby_EnumerateNetworkProviders())
                {
                    if (NetLobby_GetDiscoveredSessionCount() <= g_MenuNetworkServerCurrentSelectionIndex)
                        g_MenuNetworkServerCurrentSelectionIndex = 0;
                    GameState_InitializeMenuGameState(0);
                }
                fp = fopen(s_PlayerDatFilePath, "wb");
                if (!fp)
                    sys_FatalEngineError(ERR_CANNOT_OPEN_FILE, 478, s_PlayerDatFilePath);
                if (fwrite(&g_PlayerSettings, 1, sizeof(g_PlayerSettings), fp) != sizeof(g_PlayerSettings))
                    sys_FatalEngineError(ERR_CANNOT_WRITE_DATA, 478, s_PlayerDatFilePath);
                fclose(fp);
            }
            else
            {
                GameState_InitializeMenuGameState(18);
            }
        }
    }
    if ((inputBitmask & 0x200) && !g_IsMultiplayer
        && CUR_PROFILE.cutsceneUnlocks[g_MultiplerCityTablePtr[CUR_PROFILE.selectedCity[g_IsMultiplayer]].highScoreIndices[CUR_PROFILE.selectedMap[g_IsMultiplayer]]] == 1)
    {
        g_PostCutsceneStateTarget = 0;
        g_MissionEndStatus = 1;
        GameState_InitializeMenuGameState(1);
        Audio_ConditionalPlaySoundEffect(4);
    }

    UI_BlitMenuBuffers(1, 1);
    drawX = 0;
    drawY = 0;
#ifdef ATG_ENHANCEMENTS
    /* gta_uk.exe 00437A30: city zero card. */
    cardX[0] = Campaign_MenuLayout()->cityCard0X;
#else
    cardX[0] = 470;
#endif
    cardY[0] = 242;
    cardX[1] = 80;
    cardY[1] = 230;
    cardX[2] = 368;
    cardY[2] = 338;
    if (g_NetworkRoleState)
        cardY[2] = 310;
    missionIndent[0] = 20;
    missionIndent[1] = 8;
    missionIndent[2] = 0;
    cardFont[1] = 0;
    animFrameStr[1] = 0;
    cardFont[0] = 3;
    cardFont[2] = 2;
    if (!g_NetworkRoleState)
        UI_DrawHighScores(
#ifdef ATG_ENHANCEMENTS
            /* gta_uk.exe 00437A30: level-select high-score origin. */
            Campaign_MenuLayout()->levelScoresX,
            Campaign_MenuLayout()->levelScoresY,
#else
            440,
            130,
#endif
            g_MultiplerCityTablePtr[CUR_PROFILE.selectedCity[g_IsMultiplayer]].highScoreIndices[CUR_PROFILE.selectedMap[g_IsMultiplayer]]);

    for (cityIdx = 0, card = 0; g_MenuDefaultCityIndex >= cityIdx; card++, cityIdx++)
    {
        if (CUR_PROFILE.selectedCity[g_IsMultiplayer] == cityIdx || g_CityMenuAnimFrames[cardFont[card]])
        {
            g_CityMenuAnimFrames[cardFont[card]]++;
            if (g_FontSheet_CityArray[cardFont[card]]->numChars == g_CityMenuAnimFrames[cardFont[card]])
                g_CityMenuAnimFrames[cardFont[card]] = 0;
        }
        animFrameStr[0] = g_CityMenuAnimFrames[cardFont[card]] + 1;
        x = cardX[card];
        UI_DrawText(g_FontSheet_CityArray[cardFont[card]], x, cardY[card], animFrameStr);
        cardY[card] += g_FontSheet_CityArray[cardFont[card]]->charHeight;
        UI_RenderText(g_FontSheet_MenuText, x, cardY[card], g_MultiplerCityTablePtr[cityIdx].pszCityName);
        x = missionIndent[card] + x;
        cardX[card] = x;
        cardY[card] += g_FontSheet_MenuText->charHeight;
        if (cityIdx == CUR_PROFILE.selectedCity[g_IsMultiplayer])
        {
            mission = 0;
            while (mission <= g_MultiplerCityTablePtr[CUR_PROFILE.selectedCity[g_IsMultiplayer]].citySelectionState)
            {
                if (CUR_PROFILE.selectedMap[g_IsMultiplayer] == mission)
                {
#ifdef ATG_ENHANCEMENTS
                    /* gta_uk.exe 00437A30: mission key offset. */
                    drawX = x - Campaign_MenuLayout()->missionKeyDX;
                    drawY = cardY[card] - Campaign_MenuLayout()->missionKeyDY;
#else
                    drawX = x - 69;
                    drawY = cardY[card] - 32;
#endif
                }
                mission++;
                sprintf(g_szStringScratchpad, G_Text_DSColon, mission, g_MultiplerCityTablePtr[cityIdx].pszMissionNames[mission - 1]);
                UI_RenderText(g_FontSheet_MMiss, x, cardY[card], g_szStringScratchpad);
                cardY[card] += g_FontSheet_MMiss->charHeight;
            }
        }
    }

    if (++g_MenuCursorAnimFrame > 12)
        g_MenuCursorAnimFrame = 0;
    cursorFrameStr[1] = 0;
    cursorFrameStr[0] = g_MenuCursorAnimFrame + 1;
    UI_DrawText(g_FontSheet_FKey, drawX, drawY, cursorFrameStr);
    sprintf(g_MenuSharedTextBuffer, G_Text_SSColon, G_Text_EscapeKey, G_Text_Cancel);
    UI_DrawText(g_FontSheet_MenuText, 0, 480 - g_FontSheet_MenuText->charHeight, g_MenuSharedTextBuffer);
    sprintf(g_MenuSharedTextBuffer, G_Text_SSColon, G_Text_ReturnKey, g_Text_Play);
    textWidth = UI_GetTextWidth(g_FontSheet_MenuText, g_MenuSharedTextBuffer);
    UI_DrawText(g_FontSheet_MenuText, 640 - textWidth, 480 - g_FontSheet_MenuText->charHeight, g_MenuSharedTextBuffer);
    if (!g_IsMultiplayer
        && CUR_PROFILE.cutsceneUnlocks[g_MultiplerCityTablePtr[CUR_PROFILE.selectedCity[g_IsMultiplayer]].highScoreIndices[CUR_PROFILE.selectedMap[g_IsMultiplayer]]] == 1)
    {
        sprintf(g_MenuSharedTextBuffer, G_Text_SSColon, G_Text_SpaceKey, G_Text_Story);
        textWidth = UI_GetTextWidth(g_FontSheet_MenuText, g_MenuSharedTextBuffer);
        UI_DrawText(g_FontSheet_MenuText, (640 - textWidth) / 2, 480 - g_FontSheet_MenuText->charHeight, g_MenuSharedTextBuffer);
    }
    j_Gfx_FramePresent();
}

//----- (004083D0) --------------------------------------------------------
void Menu_TickNetworkServerBrowser(uint32_t inputFlags)
{
    char* header;
    int32_t i;
    int32_t count;

    UI_BlitMenuBuffers(1, 0);
    if (NetLobby_GetDiscoveredSessionCount() > 0)
        header = g_Text_Fix1;
    else
        header = g_Text_Fix2;
    UI_DrawHeaderString(176, header);
    count = NetLobby_GetDiscoveredSessionCount();
    if (count > 8)
        count = 8;
    for (i = 1; i <= count; i++)
        UI_DrawMenuOptionLine(i, g_MenuNetworkServerCurrentSelectionIndex + 1,
            NetLobby_GetLinkedListItemByIndex(NetLobby_GetDiscoveredSessionCount() - i));

    j_Gfx_FramePresent();

    if ((inputFlags & 0x20) != 0)
    {
        GameState_InitializeMenuGameState(11);
        Audio_ConditionalPlaySoundEffect(4);
    }
    if ((inputFlags & 0x210) != 0)
    {
        Audio_ConditionalPlaySoundEffect(2);
        if (NetLobby_GetDiscoveredSessionCount() > 0
            && NetLobby_InitializeDirectPlayConnection(NetLobby_GetDiscoveredSessionCount() - g_MenuNetworkServerCurrentSelectionIndex - 1))
        {
            switch (g_NetworkRoleState)
            {
            case 1:
                GameState_InitializeMenuGameState(16);
                break;
            case 2:
#ifdef ATG_ENHANCEMENTS
                if (NetBridge_SelectedProviderIsDirect())
                {
                    AtgMenu_ResetDirectConnect();
                    GameState_InitializeMenuGameState(21);
                    break;
                }
#endif
                Gfx_PrepareMenuBackground(0);
                j_Gfx_FramePresent();
                if (NetLobby_RefreshAvailableSessions())
                {
                    if (NetLobby_GetAvailableServerCount() <= g_MenuNetworkServerScrollOffset)
                        g_MenuNetworkServerScrollOffset = 0;
                    GameState_InitializeMenuGameState(15);
                }
                break;
            }
        }
    }
    if ((inputFlags & 1) != 0)
    {
        if (--g_MenuNetworkServerCurrentSelectionIndex < 0)
            g_MenuNetworkServerCurrentSelectionIndex = NetLobby_GetDiscoveredSessionCount() - 1;
        Audio_ConditionalPlaySoundEffect(7);
    }
    if ((inputFlags & 2) != 0)
    {
        ++g_MenuNetworkServerCurrentSelectionIndex;
        if (NetLobby_GetDiscoveredSessionCount() <= g_MenuNetworkServerCurrentSelectionIndex)
            g_MenuNetworkServerCurrentSelectionIndex = 0;
        Audio_ConditionalPlaySoundEffect(8);
    }
}

//----- (00408550) --------------------------------------------------------
void Menu_TickServerSelectionScreen(uint32_t inputFlags)
{
    char* sessionName;

    if ((inputFlags & 0x20) != 0)
    {
        GameState_InitializeMenuGameState(0);
        Audio_ConditionalPlaySoundEffect(4);
    }
    if ((inputFlags & 0x210) != 0)
    {
        Audio_ConditionalPlaySoundEffect(2);
        if (NetLobby_GetAvailableServerCount() > 0
            && NetLobby_ConnectToSession(g_MenuNetworkServerScrollOffset)
            && NetLobby_CreateLocalPlayer(g_PlayerSettings.profile[g_PlayerSettings.SelectedCharacterIndex].characterName))
        {
            g_MenuSelectedPlayerNetworkRole = 0;
            g_bLobbyNeedsInitialization = 1;
            GameState_InitializeMenuGameState(5);
        }
    }
    if ((inputFlags & 1) != 0)
    {
        Audio_ConditionalPlaySoundEffect(7);
        if (--g_MenuNetworkServerScrollOffset < 0)
            g_MenuNetworkServerScrollOffset = NetLobby_GetAvailableServerCount() - 1;
    }
    if ((inputFlags & 2) != 0)
    {
        Audio_ConditionalPlaySoundEffect(8);
        ++g_MenuNetworkServerScrollOffset;
        if (NetLobby_GetAvailableServerCount() <= g_MenuNetworkServerScrollOffset)
            g_MenuNetworkServerScrollOffset = 0;
    }
    sessionName = NetLobby_GetSessionNameByIndex(g_MenuNetworkServerScrollOffset);
    UI_BlitMenuBuffers(1, 0);
    if (NetLobby_GetAvailableServerCount() > 0)
        UI_DrawText(g_FontSheet_MenuText, 320 - UI_GetTextWidth(g_FontSheet_MenuText, g_Text_Fix3) / 2, 240, g_Text_Fix3);
    else
        UI_DrawText(g_FontSheet_MenuText, 320 - UI_GetTextWidth(g_FontSheet_MenuText, g_Text_Fix4) / 2, 240, g_Text_Fix4);
    if (sessionName)
    {
        sprintf(g_MenuSharedTextBuffer, "'%s'", sessionName);
        UI_DrawText(g_FontSheet_MenuText, 320 - UI_GetTextWidth(g_FontSheet_MenuText, g_MenuSharedTextBuffer) / 2,
            g_FontSheet_MenuText->charHeight + 240, g_MenuSharedTextBuffer);
    }
    j_Gfx_FramePresent();
}

/* Retail 00408782-00408790 calls islower; avoid the multibyte CRT macro. */
static __inline bool Menu_IsLowerCharacterInline(char character)
{
    return (islower)(character) != 0;
}

//----- (00408700) --------------------------------------------------------
void Menu_TickJoinIpInputScreen(uint32_t inputFlags)
{
    uint32_t length = strlen(g_PlayerSettings.joinIpAddress);
    char character;

    if (++g_MenuCursorBlinkTimer > 7)
        g_MenuCursorBlinkTimer = 0;
    if ((inputFlags & 0x80) != 0)
    {
        Audio_ConditionalPlaySoundEffect(13);
        if (length != 0)
            g_PlayerSettings.joinIpAddress[length - 1] = 0;
        --length;
    }
    if ((inputFlags & 0x240) != 0 && length < 15)
    {
        Audio_ConditionalPlaySoundEffect(12);
        if ((inputFlags & 0x200) != 0)
            character = ' ';
        else
        {
            character = inputFlags >> 16;
            if ((inputFlags & 0x100) != 0 && Menu_IsLowerCharacterInline(character))
                character -= 'a' - 'A';
        }
        g_PlayerSettings.joinIpAddress[length++] = character;
        g_PlayerSettings.joinIpAddress[length] = 0;
    }
    if ((inputFlags & 0x20) != 0)
    {
        GameState_InitializeMenuGameState(0);
        Audio_PlaySoundEffect(4);
    }
    if ((inputFlags & 0x10) != 0)
    {
        Audio_ConditionalPlaySoundEffect(2);
        if (length)
        {
            Gfx_PrepareMenuBackground(0);
            j_Gfx_FramePresent();
            if (NetLobby_ConnectToHostSession(g_PlayerSettings.joinIpAddress))
            {
                if (NetLobby_CreateLocalPlayer(g_PlayerSettings.profile[g_PlayerSettings.SelectedCharacterIndex].characterName))
                {
                    g_MenuSelectedPlayerNetworkRole = 1;
                    g_bLobbyNeedsInitialization = 1;
                    GameState_InitializeMenuGameState(3);
                }
            }
        }
    }
    UI_BlitMenuBuffers(1, 0);
    UI_DrawText(g_FontSheet_MenuText, 320 - UI_GetTextWidth(g_FontSheet_MenuText, g_Text_Fix5) / 2, 240, g_Text_Fix5);
    UI_DrawText(g_FontSheet_MenuText, 320 - UI_GetTextWidth(g_FontSheet_MenuText, g_PlayerSettings.joinIpAddress) / 2,
        g_FontSheet_MenuText->charHeight + 240, g_PlayerSettings.joinIpAddress);
    if (g_MenuCursorBlinkTimer < 4)
        UI_DrawText(g_FontSheet_MenuText, UI_GetTextWidth(g_FontSheet_MenuText, g_PlayerSettings.joinIpAddress) / 2 + 320,
            g_FontSheet_MenuText->charHeight + 240, "<");
    j_Gfx_FramePresent();
}

#ifndef ATG_ENHANCEMENTS

//----- (00408910) --------------------------------------------------------
void UI_HandleMainMenuInput(uint32_t param_1)
{
    int32_t UsingDirectPlayNotZero;

    UsingDirectPlayNotZero = NetPlayer_GetUsingDirectPlayNotZero();
    if (g_IsDemoTimeLimitActive)
        UsingDirectPlayNotZero = 0;
    if ((param_1 & 1) != 0)
    {
        Audio_ConditionalPlaySoundEffect(7);
        if (--G_MenuVerticalSelectionIndex < 1)
            G_MenuVerticalSelectionIndex = UsingDirectPlayNotZero == 0 ? 2 : 4;
    }
    if ((param_1 & 2) != 0)
    {
        Audio_ConditionalPlaySoundEffect(8);
        if ((UsingDirectPlayNotZero == 0 ? 2 : 4) < ++G_MenuVerticalSelectionIndex)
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
            if (!UsingDirectPlayNotZero)
                goto LABEL_21;
            if (g_bSkipCDAudioWarning)
            {
                g_NetworkRoleState = 1;
                g_IsMultiplayer = 1;
                GameState_InitializeMenuGameState(11);
            }
            break;
        case 3:
            if (UsingDirectPlayNotZero)
            {
                g_NetworkRoleState = 2;
                g_IsMultiplayer = 1;
                GameState_InitializeMenuGameState(11);
            }
            break;
        case 4:
            if (UsingDirectPlayNotZero)
                LABEL_21 :
                GameState_InitializeMenuGameState(9);
            break;
        default:
            break;
        }
    }
    UI_BlitMenuBuffers(1, 0);
    Renderer_UpdateMenuTextHighlight(1, G_MenuVerticalSelectionIndex, g_Text_Play);
    if (UsingDirectPlayNotZero)
    {
        Renderer_UpdateMenuTextHighlight(2, G_MenuVerticalSelectionIndex, G_Text_GatherNetwork);
        Renderer_UpdateMenuTextHighlight(3, G_MenuVerticalSelectionIndex, G_Text_JoinNetwork);
        Renderer_UpdateMenuTextHighlight(4, G_MenuVerticalSelectionIndex, G_Text_Options);
    }
    else
    {
        Renderer_UpdateMenuTextHighlight(2, G_MenuVerticalSelectionIndex, G_Text_Options);
    }
    Gfx_BlitOpaqueSurfaceClipped(27, 408, &g_Image_fbmgSplashScreen);
    Gfx_BlitOpaqueSurfaceClipped(538, 360, &g_Image_fdmaSplashScreen);
    if (!g_bSkipCDAudioWarning)
        UI_DrawText(g_FontSheet_MenuText, (640 - UI_GetTextWidth(g_FontSheet_MenuText, G_Text_CDMessage)) / 2, 2 * (240 - g_FontSheet_MenuText->charHeight), G_Text_CDMessage);
    else if (g_IsDemoTimeLimitActive)
        UI_DrawText(g_FontSheet_MenuText, (640 - UI_GetTextWidth(g_FontSheet_MenuText, G_Text_DemoMessage)) / 2, 2 * (240 - g_FontSheet_MenuText->charHeight), G_Text_DemoMessage);
    sprintf(g_MenuSharedTextBuffer, G_Text_SSColon, G_Text_EscapeKey, g_Text_Quit);
    UI_DrawText(g_FontSheet_MenuText, (640 - UI_GetTextWidth(g_FontSheet_MenuText, g_MenuSharedTextBuffer)) / 2, 480 - g_FontSheet_MenuText->charHeight, g_MenuSharedTextBuffer);
    j_Gfx_FramePresent();
}

#endif

//----- (00408BF0) --------------------------------------------------------
void UI_ProcessAudioAndPerformanceMenuInput(uint32_t inputFlags)
{
    int32_t delta;
    FILE* file;
    char* text;
    int32_t TextWidth;

    delta = 0;
    if ((inputFlags & 1) != 0)
    {
        Audio_ConditionalPlaySoundEffect(7);
        if (--G_MenuVerticalSelectionIndex < 1)
            G_MenuVerticalSelectionIndex = 5;
    }
    if ((inputFlags & 2) != 0)
    {
        Audio_ConditionalPlaySoundEffect(8);
        if (++G_MenuVerticalSelectionIndex > 5)
            G_MenuVerticalSelectionIndex = 1;
    }
    if ((inputFlags & 8) != 0)
        delta = 1;
    if ((inputFlags & 4) != 0)
        --delta;
    if ((inputFlags & 0x10) != 0)
    {
        Audio_ConditionalPlaySoundEffect(2);
        GameState_InitializeMenuGameState(7);
        file = fopen(s_PlayerDatFilePath, "wb");
        if (!file)
            sys_FatalEngineError(ERR_CANNOT_OPEN_FILE, 478, s_PlayerDatFilePath);
        if (fwrite(&g_PlayerSettings, 1, sizeof(g_PlayerSettings), file) != sizeof(g_PlayerSettings))
            sys_FatalEngineError(ERR_CANNOT_WRITE_DATA, 478, s_PlayerDatFilePath);
        fclose(file);
    }
    else if ((inputFlags & 0x20) != 0)
    {
        GameState_InitializeMenuGameState(7);
        UI_ReadPlayerSettingsFile();
        Audio_SyncMixerInline();
        Audio_ConditionalPlaySoundEffect(4);
    }
    if (delta > 0)
    {
        switch (G_MenuVerticalSelectionIndex)
        {
        case 1:
            if (g_PlayerSettings.SFXVolume < 7)
            {
                ++g_PlayerSettings.SFXVolume;
                Audio_SyncMixerInline();
                Audio_ConditionalPlaySoundEffect(14);
            }
            break;
        case 2:
            if (g_PlayerSettings.MusicVolume < 7)
            {
                ++g_PlayerSettings.MusicVolume;
                Audio_SyncMixerInline();
            }
            break;
        case 3:
            if (++g_PlayerSettings.frameSkipMode > 3)
                g_PlayerSettings.frameSkipMode = 1;
            Audio_ConditionalPlaySoundEffect(g_PlayerSettings.frameSkipMode + 8);
            break;
        case 4:
            if (!g_IsDemoTimeLimitActive)
            {
                if (!g_PlayerSettings.useCdAudio)
                {
                    Audio_ConditionalPlaySoundEffect(5);
                    g_PlayerSettings.useCdAudio = 1;
                }
                else
                {
                    Audio_ConditionalPlaySoundEffect(6);
                    g_PlayerSettings.useCdAudio = 0;
                }
            }
            break;
        case 5:
            g_PlayerSettings.renderOverlayToggle = !g_PlayerSettings.renderOverlayToggle;
            break;
        }
    }
    else if (delta < 0)
    {
        switch (G_MenuVerticalSelectionIndex)
        {
        case 1:
            if (g_PlayerSettings.SFXVolume > 0)
            {
                --g_PlayerSettings.SFXVolume;
                Audio_SyncMixerInline();
                Audio_ConditionalPlaySoundEffect(14);
            }
            break;
        case 2:
            if (g_PlayerSettings.MusicVolume > 0)
            {
                --g_PlayerSettings.MusicVolume;
                Audio_SyncMixerInline();
            }
            break;
        case 3:
            if (--g_PlayerSettings.frameSkipMode < 1)
                g_PlayerSettings.frameSkipMode = 3;
            Audio_ConditionalPlaySoundEffect(g_PlayerSettings.frameSkipMode + 8);
            break;
        case 4:
            if (!g_IsDemoTimeLimitActive)
            {
                if (!g_PlayerSettings.useCdAudio)
                {
                    Audio_ConditionalPlaySoundEffect(5);
                    g_PlayerSettings.useCdAudio = 1;
                }
                else
                {
                    Audio_ConditionalPlaySoundEffect(6);
                    g_PlayerSettings.useCdAudio = 0;
                }
            }
            break;
        case 5:
            g_PlayerSettings.renderOverlayToggle = !g_PlayerSettings.renderOverlayToggle;
            break;
        }
    }
    UI_BlitMenuBuffers(1, 0);
    UI_DrawHeaderString(176, G_Text_Options);
    if (g_PlayerSettings.SFXVolume > 0)
        sprintf(g_MenuSharedTextBuffer, G_Text_SDColon, G_Text_Sound, g_PlayerSettings.SFXVolume);
    else
        sprintf(g_MenuSharedTextBuffer, G_Text_SSColon, G_Text_Sound, g_Text_Off);
    UI_AudioPerf_DrawMenuOptionLine(1, G_MenuVerticalSelectionIndex, g_MenuSharedTextBuffer);
    if (g_PlayerSettings.MusicVolume > 0)
        sprintf(g_MenuSharedTextBuffer, G_Text_SDColon, G_Text_Music, g_PlayerSettings.MusicVolume);
    else
        sprintf(g_MenuSharedTextBuffer, G_Text_SSColon, G_Text_Music, g_Text_Off);
    UI_AudioPerf_DrawMenuOptionLine(2, G_MenuVerticalSelectionIndex, g_MenuSharedTextBuffer);
    switch (g_PlayerSettings.frameSkipMode)
    {
    case 1:
        sprintf(g_MenuSharedTextBuffer, G_Text_SSColon, g_Text_Text, g_Text_Slow);
        break;
    case 2:
        sprintf(g_MenuSharedTextBuffer, G_Text_SSColon, g_Text_Text, G_Text_Normal);
        break;
    case 3:
        sprintf(g_MenuSharedTextBuffer, G_Text_SSColon, g_Text_Text, g_Text_Fast);
        break;
    }
    UI_AudioPerf_DrawMenuOptionLine(3, G_MenuVerticalSelectionIndex, g_MenuSharedTextBuffer);
    if (g_PlayerSettings.useCdAudio)
        text = G_Text_Constant;
    else
        text = G_Text_Radio;
    sprintf(g_MenuSharedTextBuffer, G_Text_SSColon, G_Text_MusicMode, text);
    UI_AudioPerf_DrawMenuOptionLine(4, G_MenuVerticalSelectionIndex, g_MenuSharedTextBuffer);
    if (g_PlayerSettings.renderOverlayToggle)
        text = g_Text_On;
    else
        text = g_Text_Off;
    sprintf(g_MenuSharedTextBuffer, G_Text_SSColon, G_Text_TransEffects, text);
    UI_AudioPerf_DrawMenuOptionLine(5, G_MenuVerticalSelectionIndex, g_MenuSharedTextBuffer);
    sprintf(g_MenuSharedTextBuffer, G_Text_SSColon, G_Text_EscapeKey, G_Text_Cancel);
    UI_DrawText(g_FontSheet_MenuText, 0, 480 - g_FontSheet_MenuText->charHeight, g_MenuSharedTextBuffer);
    sprintf(g_MenuSharedTextBuffer, G_Text_SSColon, G_Text_ReturnKey, g_Text_Save);
    TextWidth = UI_GetTextWidth(g_FontSheet_MenuText, g_MenuSharedTextBuffer);
    UI_DrawText(g_FontSheet_MenuText, 640 - TextWidth, 480 - g_FontSheet_MenuText->charHeight, g_MenuSharedTextBuffer);
    j_Gfx_FramePresent();
}

//----- (004093D0) --------------------------------------------------------
void ProcessOptionsOrTargetMenuInput(uint32_t param_1)
{
    int32_t delta;
    FILE* file;
    int32_t textWidth;

    if ((param_1 & 1) != 0)
    {
        if (--G_MenuVerticalSelectionIndex < 1)
            G_MenuVerticalSelectionIndex = 2;
    }
    else if ((param_1 & 2) != 0 && ++G_MenuVerticalSelectionIndex > 2)
    {
        G_MenuVerticalSelectionIndex = 1;
    }
    if ((param_1 & 8) != 0)
    {
        Audio_ConditionalPlaySoundEffect(1);
        delta = 1;
    }
    else if ((param_1 & 4) != 0)
    {
        Audio_ConditionalPlaySoundEffect(0);
        delta = -1;
    }
    else
    {
        delta = 0;
    }
    if ((param_1 & 0x20) != 0)
    {
        GameState_InitializeMenuGameState(8);
        file = fopen(s_PlayerDatFilePath, "rb");
        if (file)
        {
            if (fread(&g_PlayerSettings, 1, 0x3F1, file) == 0x3F1)
                fclose(file);
            else
                fclose(file);
        }
        Audio_ConditionalPlaySoundEffect(4);
    }
    else if ((param_1 & 0x10) != 0)
    {
        Audio_ConditionalPlaySoundEffect(2);
        Net_SetNetworkRole(0);
        g_MenuSelectedPlayerNetworkRole = 1;
        g_bLobbyNeedsInitialization = 1;
        if (NetLobby_EnumerateNetworkProviders())
        {
            if (NetLobby_GetDiscoveredSessionCount() <= g_MenuNetworkServerCurrentSelectionIndex)
                g_MenuNetworkServerCurrentSelectionIndex = 0;
            GameState_InitializeMenuGameState(0);
        }
        file = fopen(s_PlayerDatFilePath, "wb");
        if (!file)
            sys_FatalEngineError(ERR_CANNOT_OPEN_FILE, 478, s_PlayerDatFilePath);
        if (fwrite(&g_PlayerSettings, 1, 0x3F1, file) != 0x3F1)
            sys_FatalEngineError(ERR_CANNOT_WRITE_DATA, 478, s_PlayerDatFilePath);
        fclose(file);
    }
    if (delta)
    {
        switch (G_MenuVerticalSelectionIndex)
        {
        case 1:
            if (!g_PlayerSettings.game_mode)
                g_PlayerSettings.game_mode = 1;
            else
                g_PlayerSettings.game_mode = 0;
            break;
        case 2:
            switch (g_PlayerSettings.game_mode)
            {
            case 0:
                g_PlayerSettings.default_frag_limit += 10000 * delta;
                if (g_PlayerSettings.default_frag_limit < 10000)
                    g_PlayerSettings.default_frag_limit = 10000;
                else if (g_PlayerSettings.default_frag_limit > 999999999)
                    g_PlayerSettings.default_frag_limit = 999999999;
                break;
            case 1:
                g_PlayerSettings.default_time_limit += delta;
                if (g_PlayerSettings.default_time_limit < 1)
                    g_PlayerSettings.default_time_limit = 1;
                else if (g_PlayerSettings.default_time_limit > 1000)
                    g_PlayerSettings.default_time_limit = 1000;
                break;
            }
            break;
        }
    }
    UI_BlitMenuBuffers(1, 0);
    UI_DrawHeaderString(176, G_Text_MultiOptions);
    switch (g_PlayerSettings.game_mode)
    {
    case 0:
        sprintf(g_MenuSharedTextBuffer, G_Text_SSColon, G_Text_EndGame, G_Text_Score);
        UI_AudioPerf_DrawMenuOptionLine(1, G_MenuVerticalSelectionIndex, g_MenuSharedTextBuffer);
        sprintf(g_MenuSharedTextBuffer, G_Text_SDColon, G_Text_EndScore, g_PlayerSettings.default_frag_limit);
        UI_AudioPerf_DrawMenuOptionLine(2, G_MenuVerticalSelectionIndex, g_MenuSharedTextBuffer);
        break;
    case 1:
        sprintf(g_MenuSharedTextBuffer, G_Text_SSColon, G_Text_EndGame, G_Text_Kills);
        UI_AudioPerf_DrawMenuOptionLine(1, G_MenuVerticalSelectionIndex, g_MenuSharedTextBuffer);
        sprintf(g_MenuSharedTextBuffer, G_Text_SDColon, G_Text_EndKills, g_PlayerSettings.default_time_limit);
        UI_AudioPerf_DrawMenuOptionLine(2, G_MenuVerticalSelectionIndex, g_MenuSharedTextBuffer);
        break;
    }
    sprintf(g_MenuSharedTextBuffer, G_Text_SSColon, G_Text_EscapeKey, G_Text_Cancel);
    UI_DrawText(g_FontSheet_MenuText, 0, 480 - g_FontSheet_MenuText->charHeight, g_MenuSharedTextBuffer);
    sprintf(g_MenuSharedTextBuffer, G_Text_SSColon, G_Text_ReturnKey, g_Text_Play);
    textWidth = UI_GetTextWidth(g_FontSheet_MenuText, g_MenuSharedTextBuffer);
    UI_DrawText(g_FontSheet_MenuText, 640 - textWidth, 480 - g_FontSheet_MenuText->charHeight, g_MenuSharedTextBuffer);
    j_Gfx_FramePresent();
}

//----- (004097D0) --------------------------------------------------------
void UI_DrawIntroBanner(uint32_t inputFlags)
{
    int32_t y;
    char* text;
    int32_t i;
    int32_t line;
    int32_t end;
    int32_t top;

    if ((g_CreditsSystemInitialized & 1) == 0)
    {
        g_CreditsSystemInitialized |= 1u;
        g_CreditsLineHeight = g_FontSheet_MenuText->charHeight;
    }
    Menu_SetClipRect(0, 192, 639, 479);
    y = 0;
    g_CreditsScrollPixelY += 2;
    top = 192 - g_CreditsScrollPixelY % g_CreditsLineHeight;
    line = g_CreditsScrollPixelY / g_CreditsLineHeight;
    end = line + 12;
    if (!g_CreditsTextLines[line] || (inputFlags & 0x230) != 0)
        g_MenuLifecycleReturnValue = 4;
    UI_BlitMenuBuffers(1, 0);
    for (i = line; i < end; i++)
    {
        text = g_CreditsTextLines[i];
        if (!text)
            break;
        switch (*text)
        {
        case 0:
            break;
        case '@':
            UI_DrawTextSegment(g_FontSheet_MenuText, 128, y + top, text + 1);
            break;
        default:
            UI_DrawTextSegment(g_FontSheet_MenuText, 64, y + top, text);
            break;
        }
        y += g_FontSheet_MenuText->charHeight;
    }
    j_Gfx_FramePresent();
}

//----- (00409E90) --------------------------------------------------------
void Renderer_DrawPlayerCharacterAvatar(int32_t baseX, int32_t baseY, int32_t charIndex, char* pOverrideText, int32_t isEditing)
{
    int32_t slot;

    while (charIndex < 0)
        charIndex += 8;
    slot = charIndex % 8;
    if (++g_UIBlinkAnimFrame > 7)
        g_UIBlinkAnimFrame = 0;
    Gfx_BlitOpaqueSurfaceClipped(
        2 * ((baseX - g_CharacterPortraitImageSurfaces[slot].width / 2) / 2),
        baseY,
        &g_CharacterPortraitImageSurfaces[slot]);
    if (pOverrideText)
    {
        UI_RenderText(g_FontSheet_MHead, baseX - Font_GetStringWidth(g_FontSheet_MHead, pOverrideText) / 2, baseY + 164, pOverrideText);
        if (isEditing)
        {
            if (g_UIBlinkAnimFrame < 4)
                UI_RenderText(g_FontSheet_MHead, baseX + Font_GetStringWidth(g_FontSheet_MHead, pOverrideText) / 2, baseY + 164, "<");
        }
    }
    else
    {
        Gfx_BlitOpaqueSurfaceClipped(
            2 * ((baseX - g_Image_fplaynSplashScreen.width / 2) / 2),
            baseY + 150,
            &g_Image_fplaynSplashScreen);
        if (isEditing)
        {
            if (g_UIBlinkAnimFrame < 4)
            {
                UI_RenderText(g_FontSheet_MenuText, baseX - 2 * Font_GetStringWidth(g_FontSheet_MenuText, "<") - g_Image_fplaynSplashScreen.width / 2, baseY + 164, "<");
                UI_RenderText(g_FontSheet_MenuText, baseX + g_Image_fplaynSplashScreen.width / 2 + Font_GetStringWidth(g_FontSheet_MenuText, ">"), baseY + 164, ">");
            }
        }
        UI_RenderText(g_FontSheet_MenuText, baseX - Font_GetStringWidth(g_FontSheet_MenuText, g_PlayerSettings.profile[slot].characterName) / 2, baseY + 164, g_PlayerSettings.profile[slot].characterName);
    }
}

//----- (00409D10) --------------------------------------------------------
void UI_RenderProfileHighScoresList(int drawX, int baseY, int profileIdx, char* pString)
{
    int32_t mapIdx;
    int32_t chapterIdx;
    int32_t score;
    int32_t scoreX;
    int32_t city;
    int32_t totalLinesDrawn;
#ifdef ATG_ENHANCEMENTS
    int32_t headerX = drawX - 26;
    int32_t labelX = drawX;
    int32_t scoreWidth = 72;
    int32_t scoreOffset = 128;

    /* UK 00439FF0; 1961 0043A2C0: wider London chapter titles and scores. */
    if (Campaign_IsLondon())
    {
        headerX = drawX;
        labelX = drawX - 8;
        scoreWidth = 108;
        scoreOffset = 156;
    }
#endif

    totalLinesDrawn = -1;
#ifdef ATG_ENHANCEMENTS
    Font_DrawCenteredString(g_FontSheet_MenuText, pString, headerX, baseY, 224);
#else
    Font_DrawCenteredString(g_FontSheet_MenuText, pString, drawX - 26, baseY, 224);
#endif
    for (city = 0; city < 3; city++)
    {
        for (mapIdx = 0; mapIdx < g_MultiplerCityTablePtr[city].missionCount; mapIdx++)
        {
            chapterIdx = g_MultiplerCityTablePtr[city].highScoreIndices[mapIdx];
            score = g_PlayerSettings.profile[profileIdx].chapterUnlocked[chapterIdx];
            if (score == -1)
                continue;
            ++totalLinesDrawn;
            if (g_NewChapterRecordFlags[chapterIdx])
            {
                if (++g_RecordBlinkFrame == 6)
                    g_RecordBlinkFrame = 0;
                if (g_RecordBlinkFrame >= 3u)
                    continue;
            }
            /* Each counted line advances 12 pixels from baseY + 24, even while a new record blinks off. */
#ifdef ATG_ENHANCEMENTS
            UI_RenderText(g_FontSheet_MMiss, labelX, baseY + 12 * totalLinesDrawn + 24, g_MultiplerCityTablePtr[city].pszMissionNames[mapIdx]);
#else
            UI_RenderText(g_FontSheet_MMiss, drawX, baseY + 12 * totalLinesDrawn + 24, g_MultiplerCityTablePtr[city].pszMissionNames[mapIdx]);
#endif
            sprintf(g_szStringScratchpad, "%d", score);
#ifdef ATG_ENHANCEMENTS
            scoreX = scoreWidth - Font_GetStringWidth(g_FontSheet_MMiss, g_szStringScratchpad);
#else
            scoreX = 72 - Font_GetStringWidth(g_FontSheet_MMiss, g_szStringScratchpad);
#endif
            if (scoreX < 0)
                scoreX = 0;
#ifdef ATG_ENHANCEMENTS
            UI_RenderText(g_FontSheet_MMiss, scoreX + drawX + scoreOffset, baseY + 12 * totalLinesDrawn + 24, g_szStringScratchpad);
#else
            UI_RenderText(g_FontSheet_MMiss, scoreX + drawX + 128, baseY + 12 * totalLinesDrawn + 24, g_szStringScratchpad);
#endif
        }
    }
}

//----- (004098F0) --------------------------------------------------------
void ProcessCharacterSelectionMenuInput(uint32_t param_1)
{
    FILE* v1; // eax
    FILE* v2; // edi
    FILE* v3; // eax
    FILE* v4; // edi
    int TextWidth; // eax

    if ((param_1 & 4) != 0)
    {
        Audio_ConditionalPlaySoundEffect(3);
        if (--g_PlayerSettings.SelectedCharacterIndex < 0)
            g_PlayerSettings.SelectedCharacterIndex = 7;
        if (Engine_CheckIsNormalLanguage())
        {
            if (!g_PlayerSettings.SelectedCharacterIndex)
                g_PlayerSettings.SelectedCharacterIndex = 7;
            else if (g_PlayerSettings.SelectedCharacterIndex >= 2 && g_PlayerSettings.SelectedCharacterIndex <= 4)
                g_PlayerSettings.SelectedCharacterIndex = 1;
        }
    }
    if ((param_1 & 8) != 0)
    {
        Audio_ConditionalPlaySoundEffect(3);
        if (++g_PlayerSettings.SelectedCharacterIndex > 7)
            g_PlayerSettings.SelectedCharacterIndex = 0;
        if (Engine_CheckIsNormalLanguage())
        {
            if (!g_PlayerSettings.SelectedCharacterIndex)
                g_PlayerSettings.SelectedCharacterIndex = 1;
            else if (g_PlayerSettings.SelectedCharacterIndex >= 2 && g_PlayerSettings.SelectedCharacterIndex <= 4)
                g_PlayerSettings.SelectedCharacterIndex = 5;
        }
    }
    if ((param_1 & 0x20) != 0)
    {
        GameState_InitializeMenuGameState(7);
        v1 = fopen(s_PlayerDatFilePath, "wb");
        v2 = v1;
        if (!v1)
            sys_FatalEngineError(ERR_CANNOT_OPEN_FILE, 478, s_PlayerDatFilePath);
        if (fwrite(&g_PlayerSettings, 1u, 0x3F1u, v1) != 1009)
            sys_FatalEngineError(ERR_CANNOT_WRITE_DATA, 478, s_PlayerDatFilePath);
        fclose(v2);
        Audio_ConditionalPlaySoundEffect(4);
    }
    if ((param_1 & 0x10) != 0)
    {
        Audio_ConditionalPlaySoundEffect(2);
        Player_SelectCharacter(
            0,
            g_PlayerSettings.profile[g_PlayerSettings.SelectedCharacterIndex].characterName,
            g_PlayerSettings.SelectedCharacterIndex);
        if (g_NetworkRoleState == 2)
        {
            Net_SetNetworkRole(1);
            g_MenuSelectedPlayerNetworkRole = 0;
            g_bLobbyNeedsInitialization = 1;
            if (NetLobby_EnumerateNetworkProviders())
            {
                if (NetLobby_GetDiscoveredSessionCount() <= g_MenuNetworkServerCurrentSelectionIndex)
                    g_MenuNetworkServerCurrentSelectionIndex = 0;
                GameState_InitializeMenuGameState(0);
            }
        }
        else
        {
            GameState_InitializeMenuGameState(8);
        }
    }
    if ((param_1 & 0x80) != 0)
    {
        Audio_ConditionalPlaySoundEffect(12);
        v3 = fopen(s_PlayerDatFilePath, "wb");
        v4 = v3;
        if (!v3)
            sys_FatalEngineError(ERR_CANNOT_OPEN_FILE, 478, s_PlayerDatFilePath);
        if (fwrite(&g_PlayerSettings, 1u, 0x3F1u, v3) != 1009)
            sys_FatalEngineError(ERR_CANNOT_WRITE_DATA, 478, s_PlayerDatFilePath);
        fclose(v4);
        GameState_InitializeMenuGameState(12);
    }
    if ((param_1 & 0x40) != 0 && (param_1 & 0xFF0000) == 0x720000 && !g_NetworkRoleState)
    {
        Audio_ConditionalPlaySoundEffect(13);
        GameState_InitializeMenuGameState(14);
    }
    UI_BlitMenuBuffers(1, 0);
    Renderer_DrawPlayerCharacterAvatar(319, 192, g_PlayerSettings.SelectedCharacterIndex, 0, 1);
    if (!g_NetworkRoleState)
        /* UK 00439E98 / 1961 0043A169: the wider panel starts at (369,212). */
        UI_RenderProfileHighScoresList(
#ifdef ATG_ENHANCEMENTS
            Campaign_MenuLayout()->profileScoresX, Campaign_MenuLayout()->profileScoresY,
#else
            414, 202,
#endif
            g_PlayerSettings.SelectedCharacterIndex, G_Text_Scores);
    sprintf(g_MenuSharedTextBuffer, G_Text_SSColon, G_Text_DelKey, G_Text_Rename);
    UI_DrawText(g_FontSheet_MMiss, 440, 400, g_MenuSharedTextBuffer);
    if (!g_NetworkRoleState)
    {
        sprintf(g_MenuSharedTextBuffer, G_Text_SSColon, G_Text_RKey, G_Text_Reset);
        UI_DrawText(g_FontSheet_MMiss, 440, g_FontSheet_MMiss->charHeight + 400, g_MenuSharedTextBuffer);
    }
    sprintf(g_MenuSharedTextBuffer, G_Text_SSColon, G_Text_EscapeKey, G_Text_Cancel);
    UI_DrawText(g_FontSheet_MenuText, 0, 480 - g_FontSheet_MenuText->charHeight, g_MenuSharedTextBuffer);
    sprintf(g_MenuSharedTextBuffer, G_Text_SSColon, G_Text_ReturnKey, g_Text_Play);
    TextWidth = UI_GetTextWidth(g_FontSheet_MenuText, g_MenuSharedTextBuffer);
    UI_DrawText(g_FontSheet_MenuText, 640 - TextWidth, 480 - g_FontSheet_MenuText->charHeight, g_MenuSharedTextBuffer);
    j_Gfx_FramePresent();
}

/* Original (0040A21A): name[i] vs interleaved[2*i], including case.
   ATG_ENHANCEMENTS also accepts FAQ-style caps; the menu font looks uppercase anyway. */
/* Placed before ProcessPlayerNameInputAndCheats for MSVC 4.2 TU state (makes it instruction-equivalent; nothing else moves). */
static __inline void Menu_SavePlayerSettingsInline(int32_t errorLine)
{
    FILE* fp;

    fp = fopen(s_PlayerDatFilePath, "wb");
    if (!fp)
        sys_FatalEngineError(ERR_CANNOT_OPEN_FILE, errorLine, s_PlayerDatFilePath);
    if (fwrite(&g_PlayerSettings, 1, sizeof(g_PlayerSettings), fp) != sizeof(g_PlayerSettings))
        sys_FatalEngineError(ERR_CANNOT_WRITE_DATA, errorLine, s_PlayerDatFilePath);
    fclose(fp);
}

static __inline bool Menu_CheatNameMatches(const char* name, const char* interleaved)
{
    while (*name)
    {
        if (*name != *interleaved)
            return false;
        name++;
        interleaved += 2;
    }
    if (*interleaved)
        return false;
    return true;
}

//----- (0040A080) --------------------------------------------------------
void ProcessPlayerNameInputAndCheats(uint32_t inputFlags)
{
    uint32_t nameLength;
    char newChar;
    FILE* fp;
    int32_t character;
    int32_t cityIndex;
    int32_t mission;
    int32_t i;
    int32_t textWidth;

    nameLength = strlen(G_TextEntryNameBuffer);
    if ((inputFlags & 0x80) && nameLength)
    {
        Audio_ConditionalPlaySoundEffect(13);
        G_TextEntryNameBuffer[nameLength - 1] = 0;
    }
    if ((inputFlags & 0x240) && nameLength < 14)
    {
        Audio_ConditionalPlaySoundEffect(12);
        if (inputFlags & 0x200)
        {
            newChar = ' ';
        }
        else
        {
            newChar = (char)(inputFlags >> 16);
            if ((inputFlags & 0x100) && (islower)(newChar))
                newChar -= 32;
        }
        G_TextEntryNameBuffer[nameLength] = newChar;
        G_TextEntryNameBuffer[nameLength + 1] = 0;
    }
    if (inputFlags & 0x20)
    {
        GameState_InitializeMenuGameState(11);
        UI_ReadPlayerSettingsFile();
        Audio_ConditionalPlaySoundEffect(4);
    }
    else if (inputFlags & 0x10)
    {
        GameState_InitializeMenuGameState(11);
        if (nameLength)
            strcpy(CUR_PROFILE.characterName, G_TextEntryNameBuffer);
        else
            strcpy(CUR_PROFILE.characterName, g_CharacterPortraits[g_PlayerSettings.SelectedCharacterIndex].characterName);
        if (g_IsDemoTimeLimitActive)
        {
            Audio_ConditionalPlaySoundEffect(2);
        }
        else
        {
            character = g_PlayerSettings.SelectedCharacterIndex;
            if (Menu_CheatNameMatches(g_PlayerSettings.profile[character].characterName, g_CheatCodes[0])
                || Menu_CheatNameMatches(g_PlayerSettings.profile[character].characterName, g_CheatCodes[1])
                || Menu_CheatNameMatches(g_PlayerSettings.profile[character].characterName, g_CheatCodes[2]))
            {
                for (cityIndex = 0; cityIndex < 3; cityIndex++)
                {
                    for (mission = 0; mission < g_MultiplerCityTablePtr[cityIndex].missionCount; mission++)
                    {
                        if (g_PlayerSettings.profile[character].chapterUnlocked[g_MultiplerCityTablePtr[cityIndex].highScoreIndices[mission]] == -1)
                            g_PlayerSettings.profile[character].chapterUnlocked[g_MultiplerCityTablePtr[cityIndex].highScoreIndices[mission]] = 0;
                    }
                }
                Audio_ConditionalPlaySoundEffect(7);
            }
            else if (Menu_CheatNameMatches(g_PlayerSettings.profile[character].characterName, g_CheatCodes[3])
                || Menu_CheatNameMatches(g_PlayerSettings.profile[character].characterName, g_CheatCodes[4]))
            {
                g_Cheat_InfiniteLivesActive = 1;
                Audio_ConditionalPlaySoundEffect(7);
            }
            else if (Menu_CheatNameMatches(g_PlayerSettings.profile[character].characterName, g_CheatCodes[5])
                || Menu_CheatNameMatches(g_PlayerSettings.profile[character].characterName, g_CheatCodes[6]))
            {
                g_Cheat_NoPoliceActive = 1;
                Audio_ConditionalPlaySoundEffect(7);
            }
            else if (Menu_CheatNameMatches(g_PlayerSettings.profile[character].characterName, g_CheatCodes[7])
                || Menu_CheatNameMatches(g_PlayerSettings.profile[character].characterName, g_CheatCodes[8]))
            {
                g_Cheat_AllWeaponsActive = 1;
                Audio_ConditionalPlaySoundEffect(7);
            }
            else if (Menu_CheatNameMatches(g_PlayerSettings.profile[character].characterName, g_CheatCodes[9]))
            {
                g_IsDeveloperGameModeActive = 1;
                Audio_ConditionalPlaySoundEffect(7);
            }
            else if (Menu_CheatNameMatches(g_PlayerSettings.profile[character].characterName, g_CheatCodes[10]))
            {
                for (i = 0; i < 6; i++)
                    CUR_PROFILE.cutsceneUnlocks[i] = 1;
                Audio_ConditionalPlaySoundEffect(7);
            }
            else if (Menu_CheatNameMatches(g_PlayerSettings.profile[character].characterName, g_CheatCodes[11]))
            {
                g_PlayerSettings.selectedLanguage = 99;
                Audio_ConditionalPlaySoundEffect(7);
            }
            else if (Menu_CheatNameMatches(g_PlayerSettings.profile[character].characterName, g_CheatCodes[12]))
            {
                g_PlayerSettings.selectedLanguage = -1;
                Audio_ConditionalPlaySoundEffect(7);
            }
            else if (Menu_CheatNameMatches(g_PlayerSettings.profile[character].characterName, g_CheatCodes[13]))
            {
                g_Cheat_TenTimesScore = 1;
                Audio_ConditionalPlaySoundEffect(7);
            }
            else if (Menu_CheatNameMatches(g_PlayerSettings.profile[character].characterName, g_CheatCodes[14]))
            {
                g_Cheat_InstantMaxPoints = 1;
                Audio_ConditionalPlaySoundEffect(7);
            }
            else if (Menu_CheatNameMatches(g_PlayerSettings.profile[character].characterName, g_CheatCodes[15]))
            {
                g_Cheat_AllItemsBundle = 1;
                Audio_ConditionalPlaySoundEffect(7);
            }
            else
            {
                Audio_ConditionalPlaySoundEffect(2);
            }
        }
        fp = fopen(s_PlayerDatFilePath, "wb");
        if (!fp)
            sys_FatalEngineError(ERR_CANNOT_OPEN_FILE, 478, s_PlayerDatFilePath);
        if (fwrite(&g_PlayerSettings, 1, sizeof(g_PlayerSettings), fp) != sizeof(g_PlayerSettings))
            sys_FatalEngineError(ERR_CANNOT_WRITE_DATA, 478, s_PlayerDatFilePath);
        fclose(fp);
    }
    UI_BlitMenuBuffers(1, 0);
    Renderer_DrawPlayerCharacterAvatar(319, 192, g_PlayerSettings.SelectedCharacterIndex, G_TextEntryNameBuffer, 1);
    if (!g_NetworkRoleState)
        /* UK 0043AAEA / 1961 0043AE01: rename screen uses the same panel. */
        UI_RenderProfileHighScoresList(
#ifdef ATG_ENHANCEMENTS
            Campaign_MenuLayout()->profileScoresX, Campaign_MenuLayout()->profileScoresY,
#else
            414, 202,
#endif
            g_PlayerSettings.SelectedCharacterIndex, G_Text_Scores);
    sprintf(g_MenuSharedTextBuffer, G_Text_SSColon, G_Text_EscapeKey, G_Text_Cancel);
    UI_DrawText(g_FontSheet_MenuText, 0, 480 - g_FontSheet_MenuText->charHeight, g_MenuSharedTextBuffer);
    if (nameLength)
        sprintf(g_MenuSharedTextBuffer, G_Text_SSColon, G_Text_ReturnKey, G_Text_Finish);
    else
        sprintf(g_MenuSharedTextBuffer, G_Text_SSColon, G_Text_ReturnKey, G_Text_Reset);
    textWidth = UI_GetTextWidth(g_FontSheet_MenuText, g_MenuSharedTextBuffer);
    UI_DrawText(g_FontSheet_MenuText, 640 - textWidth, 480 - g_FontSheet_MenuText->charHeight, g_MenuSharedTextBuffer);
    j_Gfx_FramePresent();
}

//----- (0040A860) --------------------------------------------------------
/* gta_uk.exe 0043ADB0: UK timeline stride, duration, overlays and subtitle cues. */
void Movie_TickCutsceneFrame(uint32_t inputFlags)
{
    int32_t frame;
    int32_t layer;
    int32_t syncPosition;
    char cue;
    char textCue;
    char pText[2];

    syncPosition = Audio_GetCutsceneSyncPosition_Wrapped();
    if (syncPosition != -1)
    {
        Gfx_PrepareMenuBackground(2);
        if (syncPosition == -2)
        {
            frame = g_CutsceneFallbackTimer++;
#ifdef ATG_ENHANCEMENTS
            if (g_CutsceneFallbackTimer == Campaign_CutsceneFallbackLength())
#else
            if (g_CutsceneFallbackTimer == 192)
#endif
                g_CutsceneFallbackTimer = 0;
        }
        else
        {
            frame = syncPosition / 100;
        }
#ifdef ATG_ENHANCEMENTS
        if (!Campaign_DrawLondonCutsceneFrames(frame))
#endif
        {
            for (layer = 0; layer < g_CutsceneFrameCounts[g_RequestedCutsceneIndex]; layer++)
            {
                cue = g_CutsceneTimelines[g_RequestedCutsceneIndex][layer][frame];
                if (cue != '0')
                {
                    pText[1] = 0;
                    pText[0] = cue - '0';
                    UI_DrawText(
                        g_LoadedCutsceneResources[layer],
                        g_CutsceneTextPositions[g_RequestedCutsceneIndex][layer].world_x,
                        g_CutsceneTextPositions[g_RequestedCutsceneIndex][layer].world_y,
                        pText);
                }
            }
            textCue = g_CutsceneTimelines[g_RequestedCutsceneIndex][4][frame] - '0';
            if (textCue)
                Font_DrawCenteredString(g_FontSheet_CutText,
                    GetLanguageTextString(g_CutsceneTextResourceIDs[g_RequestedCutsceneIndex][textCue - 1]),
                    0, 2 * (240 - g_FontSheet_CutText->charHeight), 640);
        }
        j_Gfx_FramePresent();
    }
    if (syncPosition == -1 || (inputFlags & 0x230) != 0)
    {
        Audio_CloseCutsceneStream_Wrapped();
        Audio_ConditionalPlaySoundEffect(2);
        switch (g_PostCutsceneStateTarget)
        {
        case 0:
            GameState_InitializeMenuGameState(8);
            break;
        case 1:
            GameState_InitializeMenuGameState(13);
            break;
        }
    }
}

//----- (0040B560) --------------------------------------------------------
void Character_AdvanceNextLevel(void)
{
   // int city =;
    int score = g_MultiplerCityTablePtr[CUR_PROFILE.selectedCity[g_IsMultiplayer]].highScoreIndices[CUR_PROFILE.selectedMap[g_IsMultiplayer]];

    if (g_MissionEndStatus == 1 && score < 5)
    {
        if (g_MultiplerCityTablePtr[CUR_PROFILE.selectedCity[g_IsMultiplayer]].missionCount - CUR_PROFILE.selectedMap[g_IsMultiplayer] == 1)
        {
            CUR_PROFILE.selectedMap[g_IsMultiplayer] = 0;
            CUR_PROFILE.selectedCity[g_IsMultiplayer]++;
        }
        else
        {
            CUR_PROFILE.selectedMap[g_IsMultiplayer]++;
        }
    }
}

//----- (0040AA00) --------------------------------------------------------
/* gta_uk.exe 0043AFB0 (call 0043B03C): high scores at (388,112). */
void UI_DrawMissionResultsScreen(uint32_t inputFlags)
{
    int32_t crimeLabelX = 64;
    int32_t portraitCenterWidth = 640;
    int32_t profileX = 401;
    int32_t i;
    int32_t y;
    int32_t textWidth;
    int32_t lineHeight;
    int32_t activePlayers;
#ifdef ATG_ENHANCEMENTS
    int32_t profileY = G_IsJapaneseFontEnabled ? 175 : 172;
    int32_t missionsY = G_IsJapaneseFontEnabled ? 277 : 265;
    int32_t secretsY = G_IsJapaneseFontEnabled ? 294 : 277;
#endif

#ifdef ATG_ENHANCEMENTS
    /* UK 0043AFB0; 1961 0043B280: shared London results layout. */
    if (Campaign_IsLondon())
    {
        crimeLabelX = 24;
        portraitCenterWidth = 590;
        profileX = 361;
        profileY = G_IsJapaneseFontEnabled ? 175 : 182;
        missionsY = G_IsJapaneseFontEnabled ? 277 : 275;
        secretsY = G_IsJapaneseFontEnabled ? 294 : 287;
    }
#endif
    UI_BlitMenuBuffers(0, 0);

    if (!g_NetworkRoleState)
    {
        sprintf(g_szStringScratchpad, G_Text_SDColon, G_Text_Score, Player_GetCurrentScore(0));
        UI_DrawHeaderString(26, g_szStringScratchpad);

        UI_DrawHighScores(
#ifdef ATG_ENHANCEMENTS
            Campaign_MenuLayout()->resultsScoresX,
#else
            418,
#endif
            112,
            g_MultiplerCityTablePtr[g_PlayerSettings.profile[g_PlayerSettings.SelectedCharacterIndex].selectedCity[g_IsMultiplayer]].highScoreIndices[g_PlayerSettings.profile[g_PlayerSettings.SelectedCharacterIndex].selectedMap[g_IsMultiplayer]]
        );

        sprintf(g_szStringScratchpad, G_Text_Shighest, &g_PlayerSettings.profile[g_PlayerSettings.SelectedCharacterIndex]);
        UI_RenderProfileHighScoresList(
            profileX,
#ifdef ATG_ENHANCEMENTS
            profileY,
#else
            G_IsJapaneseFontEnabled ? 175 : 172,
#endif
            g_PlayerSettings.SelectedCharacterIndex,
            g_szStringScratchpad
        );

        Font_DrawCenteredString(g_FontSheet_MenuText, G_Text_Crimes, 64, 120, 120);

        Font_SelectContext(g_FontSheet_MMiss);
        lineHeight = Font_GetLineHeight();

        UI_DrawText(g_FontSheet_MMiss, crimeLabelX, 158, G_Text_CrimeRTA);

        y = lineHeight + 158;
        UI_DrawText(g_FontSheet_MMiss, crimeLabelX, y, G_Text_CrimeHAR);

        y += lineHeight;
        UI_DrawText(g_FontSheet_MMiss, crimeLabelX, y, G_Text_CrimeHIJ);

        y += lineHeight;
        UI_DrawText(g_FontSheet_MMiss, crimeLabelX, y, G_Text_CrimeCAR);

        y += lineHeight;
        UI_DrawText(g_FontSheet_MMiss, crimeLabelX, y, G_Text_CrimeSHO);

        y += lineHeight;
        UI_DrawText(g_FontSheet_MMiss, crimeLabelX, y, G_Text_CrimeMUR);

        y += lineHeight;
        UI_DrawText(g_FontSheet_MMiss, crimeLabelX, y, G_Text_CrimeBAN);

        if (G_IsJapaneseFontEnabled)
            Font_DrawString(g_FontSheet_MenuText, 64, 327, 540, g_UIString_MissionEndText);
        else
            Font_DrawString(g_FontSheet_MenuText, 64, 312, 510, g_UIString_MissionEndText);

        Font_SelectContext(g_FontSheet_MMiss);
        lineHeight = Font_GetLineHeight();

        sprintf(g_MenuSharedTextBuffer, "%d", Player_GetHistoricalCrimeCount(0, 2));
        UI_DrawText(g_FontSheet_MMiss, 192, 158, g_MenuSharedTextBuffer);

        y = lineHeight + 158;
        sprintf(g_MenuSharedTextBuffer, "%d", Player_GetHistoricalCrimeCount(0, 3));
        UI_DrawText(g_FontSheet_MMiss, 192, y, g_MenuSharedTextBuffer);

        y += lineHeight;
        sprintf(g_MenuSharedTextBuffer, "%d", Player_GetHistoricalCrimeCount(0, 4));
        UI_DrawText(g_FontSheet_MMiss, 192, y, g_MenuSharedTextBuffer);

        y += lineHeight;
        sprintf(g_MenuSharedTextBuffer, "%d", Player_GetHistoricalCrimeCount(0, 5));
        UI_DrawText(g_FontSheet_MMiss, 192, y, g_MenuSharedTextBuffer);

        y += lineHeight;
        sprintf(g_MenuSharedTextBuffer, "%d", Player_GetHistoricalCrimeCount(0, 7));
        UI_DrawText(g_FontSheet_MMiss, 192, y, g_MenuSharedTextBuffer);

        y += lineHeight;
        sprintf(g_MenuSharedTextBuffer, "%d", Player_GetHistoricalCrimeCount(0, 8));
        UI_DrawText(g_FontSheet_MMiss, 192, y, g_MenuSharedTextBuffer);

        y += lineHeight;
        sprintf(g_MenuSharedTextBuffer, "%d", Player_GetHistoricalCrimeCount(0, 9));
        UI_DrawText(g_FontSheet_MMiss, 192, y, g_MenuSharedTextBuffer);

        Gfx_BlitOpaqueSurfaceClipped(
            (portraitCenterWidth - g_CharacterPortraitImageSurfaces[g_PlayerSettings.SelectedCharacterIndex].width) / 2,
            110,
            &g_CharacterPortraitImageSurfaces[g_PlayerSettings.SelectedCharacterIndex]
        );

        sprintf(g_szStringScratchpad, "%s %d / %d", G_Text_MissionsComp, Mission_GetPrimaryTargetCurrent(), Mission_GetPrimaryTargetTotal());
        UI_DrawText(
            g_FontSheet_MMiss,
            (640 - UI_GetTextWidth(g_FontSheet_MMiss, g_szStringScratchpad)) / 2 - 2,
#ifdef ATG_ENHANCEMENTS
            missionsY,
#else
            G_IsJapaneseFontEnabled ? 277 : 265,
#endif
            g_szStringScratchpad
        );

        sprintf(g_szStringScratchpad, "%s %d / %d", G_Text_SecretsFound, Mission_GetSecondaryTargetCurrent(), Mission_GetSecondaryTargetTotal());
        UI_DrawText(
            g_FontSheet_MMiss,
            (640 - UI_GetTextWidth(g_FontSheet_MMiss, g_szStringScratchpad)) / 2 - 2,
#ifdef ATG_ENHANCEMENTS
            secretsY,
#else
            G_IsJapaneseFontEnabled ? 294 : 277,
#endif
            g_szStringScratchpad
        );
    }
    else
    {
        if (g_MultiplerCityTablePtr[g_PlayerSettings.profile[g_PlayerSettings.SelectedCharacterIndex].selectedCity[g_IsMultiplayer]].mapFlags[g_PlayerSettings.profile[g_PlayerSettings.SelectedCharacterIndex].selectedMap[g_IsMultiplayer]])
        {
            UI_DrawHeaderString(26, G_Text_RaceResults);
            for (i = 0; i < 4; ++i)
            {
                if (Player_GetCurrentScore(i) != -1)
                {
                    int32_t placement = Player_GetRacePlacement(i);
                    int32_t finishTime = Player_GetRaceFinishTime(i);

                    if (finishTime == -1)
                    {
                        UI_DrawText(g_FontSheet_MenuText, 368, 36 * placement + 110, G_Text_DidNotFinish);
                    }
                    else
                    {
                        int32_t mins = finishTime / 1500;
                        int32_t secs = (finishTime - 1500 * mins) / 25;
                        int32_t millis = 100 * (finishTime + 25 * (-60 * mins - secs)) / 25;
                        if (mins > 99) mins = 99;

                        sprintf(pText, "%02d:%02d:%02d", mins, secs, millis);
                        UI_DrawText(g_FontSheet_MenuText, 368, 36 * placement + 110, pText);
                    }

                    if (i == g_LocalPlayerId)
                        sprintf(g_MenuSharedTextBuffer, "%s", Player_GetPlayerName(i));
                    else
                        sprintf(g_MenuSharedTextBuffer, "(%s)", Player_GetPlayerName(i));

                    UI_DrawText(g_FontSheet_MenuText, 208, 36 * placement + 110, g_MenuSharedTextBuffer);

                    sprintf(g_MenuSharedTextBuffer, "%d", placement + 1);
                    UI_DrawText(g_FontSheet_MenuText, 176, 36 * placement + 110, g_MenuSharedTextBuffer);
                }
            }
        }
        else
        {
            activePlayers = 0;
            for (i = 0; i < 4; ++i)
            {
                if (Player_GetCurrentScore(i) != -1)
                    activePlayers++;
            }

            switch (activePlayers)
            {
            case 2:
                y = 146;
                break;
            case 3:
                y = 73;
                break;
            default:
                y = 0;
                break;
            }

            UI_DrawHeaderString(26, G_Text_FinalScores);
            UI_DrawText(g_FontSheet_MenuText, y, 172, G_Text_Score);
            UI_DrawText(g_FontSheet_MenuText, y, 196, G_Text_Kills);

            y += 56;
            for (i = 0; i < 4; ++i)
            {
                if (Player_GetCurrentScore(i) != -1)
                {
                    if (g_PlayerNetmatchOutcome[i])
                    {
                        g_NetPlayerRowBlinkFrame[i]++;
                        if (g_NetPlayerRowBlinkFrame[i] == 6)
                            g_NetPlayerRowBlinkFrame[i] = 0;

                        if (g_NetPlayerRowBlinkFrame[i] >= 3)
                        {
                            y += 146;
                            continue;
                        }
                    }

                    if (i == g_LocalPlayerId)
                        sprintf(g_MenuSharedTextBuffer, "%s", Player_GetPlayerName(i));
                    else
                        sprintf(g_MenuSharedTextBuffer, "(%s)", Player_GetPlayerName(i));

                    Font_DrawCenteredString(g_FontSheet_MenuText, g_MenuSharedTextBuffer, y, 136, 116);

                    sprintf(g_MenuSharedTextBuffer, "%d", Player_GetCurrentScore(i));
                    Font_DrawCenteredString(g_FontSheet_MenuText, g_MenuSharedTextBuffer, y, 172, 116);

                    sprintf(g_MenuSharedTextBuffer, "%d", Player_GetFragCount(i));
                    Font_DrawCenteredString(g_FontSheet_MenuText, g_MenuSharedTextBuffer, y, 196, 116);

                    y += 146;
                }
            }
        }

        switch (g_NetMatchOutcome)
        {
        case 0:
        {
            char pTextWinner[2]; // byte ptr -2; sub esp, 4

            pTextWinner[1] = 0;
            pTextWinner[0] = g_Gfx_WinnerAnimFrame + 1;
            UI_DrawText(g_FontSheet_CityArray[1], 64, 316, pTextWinner);
            g_Gfx_WinnerAnimFrame++;
            if (g_Gfx_WinnerAnimFrame == g_FontSheet_CityArray[1]->numChars)
                g_Gfx_WinnerAnimFrame = 0;
            UI_DrawHeaderString(316, G_Text_Winner);
            break;
        }

        case 1:
            UI_DrawHeaderString(316, G_Text_Loser);
            break;

        case 2:
            UI_DrawHeaderString(316, G_Text_NoWin);
            break;

        case 3:
            UI_DrawHeaderString(316, G_Text_Abandon);
            break;

        default:
            break;
        }
    }

    sprintf(g_MenuSharedTextBuffer, G_Text_SSColon, G_Text_ReturnKey, g_Text_Play);
    textWidth = UI_GetTextWidth(g_FontSheet_MenuText, g_MenuSharedTextBuffer);
    UI_DrawText(g_FontSheet_MenuText, 640 - textWidth, 480 - g_FontSheet_MenuText->charHeight, g_MenuSharedTextBuffer);

    sprintf(g_MenuSharedTextBuffer, G_Text_SSColon, G_Text_EscapeKey, g_Text_Menu);
    UI_DrawText(g_FontSheet_MenuText, 0, 480 - g_FontSheet_MenuText->charHeight, g_MenuSharedTextBuffer);

    if (g_PlayerSettings.profile[g_PlayerSettings.SelectedCharacterIndex].cutsceneUnlocks[g_RequestedCutsceneIndex])
    {
        if (g_MissionEndStatus == 1)
        {
            sprintf(g_MenuSharedTextBuffer, G_Text_SSColon, G_Text_SpaceKey, G_Text_Story);
            textWidth = UI_GetTextWidth(g_FontSheet_MenuText, g_MenuSharedTextBuffer);
            UI_DrawText(g_FontSheet_MenuText, (640 - textWidth) / 2, 480 - g_FontSheet_MenuText->charHeight, g_MenuSharedTextBuffer);
        }
    }

    j_Gfx_FramePresent();

    if ((inputFlags & 0x20) != 0)
    {
        GameState_InitializeMenuGameState(7);
        Character_AdvanceNextLevel();
        Audio_ConditionalPlaySoundEffect(4);
        return;
    }

    if ((inputFlags & 0x10) != 0)
    {
        Audio_ConditionalPlaySoundEffect(2);
        switch (g_NetworkRoleState)
        {
        case 0:
            GameState_InitializeMenuGameState(8);
            Character_AdvanceNextLevel();
            return;

        case 1:
            GameState_InitializeMenuGameState(8);
            return;

        case 2:
            Net_SetNetworkRole(1);
            g_MenuSelectedPlayerNetworkRole = 0;
            g_bLobbyNeedsInitialization = 1;
            if (NetLobby_EnumerateNetworkProviders())
            {
                if (NetLobby_GetDiscoveredSessionCount() <= g_MenuNetworkServerCurrentSelectionIndex)
                    g_MenuNetworkServerCurrentSelectionIndex = 0;
                GameState_InitializeMenuGameState(0);
            }
            return;
        }
        return;
    }

    if (g_PlayerSettings.profile[g_PlayerSettings.SelectedCharacterIndex].cutsceneUnlocks[g_RequestedCutsceneIndex])
    {
        if ((inputFlags & 0x200) != 0 && g_MissionEndStatus == 1)
        {
            GameState_InitializeMenuGameState(1);
            Audio_ConditionalPlaySoundEffect(4);
        }
    }
}

/* Retail inlines this settings save at 0040B7BE through 0040B82A. */
//----- (0040B600) --------------------------------------------------------
void ProcessPlayerSelectionMenuInput(uint32_t param_1)
{
    int32_t i;

    if ((param_1 & 1) != 0)
    {
        Audio_ConditionalPlaySoundEffect(7);
        if (--G_MenuVerticalSelectionIndex < 1)
            G_MenuVerticalSelectionIndex = 2;
    }
    if ((param_1 & 2) != 0)
    {
        Audio_ConditionalPlaySoundEffect(8);
        if (++G_MenuVerticalSelectionIndex > 2)
            G_MenuVerticalSelectionIndex = 1;
    }
    if ((param_1 & 0x20) != 0)
    {
        Audio_ConditionalPlaySoundEffect(4);
        param_1 |= 0x10;
        G_MenuVerticalSelectionIndex = 1;
    }
    if ((param_1 & 0x210) != 0)
    {
        Audio_ConditionalPlaySoundEffect(2);
        switch (G_MenuVerticalSelectionIndex)
        {
        case 1:
            GameState_InitializeMenuGameState(11);
            break;
        case 2:
            strcpy(g_PlayerSettings.profile[g_PlayerSettings.SelectedCharacterIndex].characterName,
                g_CharacterPortraits[g_PlayerSettings.SelectedCharacterIndex].characterName);
            g_PlayerSettings.profile[g_PlayerSettings.SelectedCharacterIndex].chapterUnlocked[0] = 0;
            for (i = 1; i < 6; i++)
                g_PlayerSettings.profile[g_PlayerSettings.SelectedCharacterIndex].chapterUnlocked[i] = -1;
            for (i = 0; i < 6; i++)
                g_PlayerSettings.profile[g_PlayerSettings.SelectedCharacterIndex].cutsceneUnlocks[i] = 0;
            g_PlayerSettings.profile[g_PlayerSettings.SelectedCharacterIndex].selectedCity[0] = 0;
            g_PlayerSettings.profile[g_PlayerSettings.SelectedCharacterIndex].selectedMap[0] = 0;
            g_PlayerSettings.profile[g_PlayerSettings.SelectedCharacterIndex].selectedCity[1] = 0;
            g_PlayerSettings.profile[g_PlayerSettings.SelectedCharacterIndex].selectedMap[1] = 0;
            GameState_InitializeMenuGameState(11);
            Menu_SavePlayerSettingsInline(478);
            break;
        }
    }
    UI_BlitMenuBuffers(1, 0);
    Renderer_UpdateMenuTextHighlight(1, G_MenuVerticalSelectionIndex, G_Text_Cancel);
    Renderer_UpdateMenuTextHighlight(2, G_MenuVerticalSelectionIndex, G_Text_Reset);
    Renderer_DrawPlayerCharacterAvatar(447, 192, g_PlayerSettings.SelectedCharacterIndex, 0, 0);
    j_Gfx_FramePresent();
}

//----- (0040B8A0) --------------------------------------------------------
void UI_LoadOrCreatePlayerSettings(void)
{
    FILE* file;
    int32_t i, j;

    if (!UI_ReadPlayerSettingsFile())
    {
        g_PlayerSettings.SelectedCharacterIndex = 1;
        g_PlayerSettings.SFXVolume = 7;
        g_PlayerSettings.MusicVolume = 6;
        g_PlayerSettings.frameSkipMode = 2;
        if (g_IsDemoTimeLimitActive)
            g_PlayerSettings.useCdAudio = 1;
        else
            g_PlayerSettings.useCdAudio = 0;
        g_PlayerSettings.renderOverlayToggle = 1;
        g_PlayerSettings.default_frag_limit = 100000;
        g_PlayerSettings.displayModeId = 0;
        g_PlayerSettings.field5_0x5 = 0;
        g_PlayerSettings.game_mode = 0;
        g_PlayerSettings.default_time_limit = 10;
        g_PlayerSettings.selectedLanguage = -1;

        for (i = 0; i < 8; ++i)
        {
            strcpy(g_PlayerSettings.profile[i].characterName, g_CharacterPortraits[i].characterName);
            g_PlayerSettings.profile[i].chapterUnlocked[0] = 0;
            g_PlayerSettings.profile[i].selectedCity[0] = 0;
            g_PlayerSettings.profile[i].selectedMap[0] = 0;
            g_PlayerSettings.profile[i].selectedCity[1] = 0;
            g_PlayerSettings.profile[i].selectedMap[1] = 0;
            for (j = 1; j < 6; ++j)
                g_PlayerSettings.profile[i].chapterUnlocked[j] = -1;
            memset(g_PlayerSettings.profile[i].cutsceneUnlocks, 0, sizeof(g_PlayerSettings.profile[i].cutsceneUnlocks));
        }

        for (i = 0; i < 6; ++i)
        {
            for (j = 0; j < 3; ++j)
            {
                g_PlayerSettings.highScores[i].top3[j].score = g_DefaultHighScores[j];
                strcpy(g_PlayerSettings.highScores[i].top3[j].name, g_PlayerDefaultNames[j]);
            }
        }

        sprintf(g_PlayerSettings.joinIpAddress, s_SaveProfileSignatureText);

        file = fopen(s_PlayerDatFilePath, "wb");
        if (!file)
            sys_FatalEngineError(ERR_CANNOT_OPEN_FILE, 478, s_PlayerDatFilePath);
        if (fwrite(&g_PlayerSettings, 1, sizeof(g_PlayerSettings), file) != sizeof(g_PlayerSettings))
            sys_FatalEngineError(ERR_CANNOT_WRITE_DATA, 478, s_PlayerDatFilePath);
        fclose(file);
    }

    if (g_PlayerSettings.selectedLanguage != -1)
        Game_SetLanguage(g_PlayerSettings.selectedLanguage);

    MenuLanguage_Initialize();
    UI_ResetMenuBuffers();
    Gfx_ResolveDisplayModeIndex(&g_PlayerSettings.displayModeId);

    if (g_PlayerSettings.SFXVolume < 0 || g_PlayerSettings.SFXVolume > 7
        || g_PlayerSettings.MusicVolume < 0 || g_PlayerSettings.MusicVolume > 7)
        sys_FatalEngineError(ERR_VOLUME_OUT_OF_RANGE, 478, 0);

    if (!g_PlayerSettings.SFXVolume)
        Audio_SetSfxEnabled(0);
    else
        Audio_SetSfxEnabled(1);
    Audio_SetSfxVolumeFromPlayerSettings(g_PlayerSettings.SFXVolume);

    if (!g_PlayerSettings.MusicVolume)
    {
        Audio_SetMusicEnabled(0);
        Audio_SetMusicVolumeFromPlayerSettings(g_PlayerSettings.MusicVolume);
    }
    else
    {
        Audio_SetMusicEnabled(1);
        Audio_SetMusicVolumeFromPlayerSettings(g_PlayerSettings.MusicVolume);
    }
}

//----- (0040BB70) --------------------------------------------------------
void Startup_ReinitializeMenu(uint32_t gameState)
{
    CharacterMenuEntry* v1; // edi
    ImageSurface* v2; // esi
    int i;

    Audio_ResetAndInitialize();
    Audio_SetSfxVolumeFromPlayerSettings(g_PlayerSettings.SFXVolume);
    if (!g_IsDemoTimeLimitActive || g_bDemoTimerOverride)
        Audio_SetMusicVolumeFromPlayerSettings(g_PlayerSettings.MusicVolume);
    Graphics_InitSplashScreenBuffers();
    if (!g_IsSplashLoaded)
    {
        for (i = 0; i < 8; ++i)
        {
            Graphics_AllocSurface(&g_CharacterPortraitImageSurfaces[i], 102, 141);
            SplashScreen_Load(&g_CharacterPortraitImageSurfaces[i], g_CharacterPortraits[i].portraitFilePath, 0);
        }

        Graphics_AllocSurface(&g_Image_fplaynSplashScreen, 180, 50);
        SplashScreen_Load(&g_Image_fplaynSplashScreen, assetNameStrAddress, 0);
#ifdef ATG_ENHANCEMENTS
        /* UK 0043C38D-0043C3D2: London publisher surfaces have different dimensions. */
        AtgMenu_LoadPublisherLogos(aGtadataFBmg, aGtadataFDma);
#else
        Graphics_AllocSurface(&g_Image_fbmgSplashScreen, 100, 50);
        SplashScreen_Load(&g_Image_fbmgSplashScreen, aGtadataFBmg, 0);
        Graphics_AllocSurface(&g_Image_fdmaSplashScreen, 78, 109);
        SplashScreen_Load(&g_Image_fdmaSplashScreen, aGtadataFDma, 0);
#endif
        g_IsSplashLoaded = 1;
    }
    g_ActiveCutsceneIndex = -1;
    g_PostCutsceneStateTarget = 1;
    g_MenuLifecycleReturnValue = 0;
    Startup_LoadFonts();
    GameState_InitializeMenuGameState(gameState);
}

//----- (0040BCA0) --------------------------------------------------------
void Menu_DisposeSurfaceResources()
{
    ImageSurface* v0; // esi
    int i;

    Fonts_DisposeAllLoaded();
    if (g_IsSplashLoaded)
    {
        for (i = 0; i < 8; ++i)
        {
            SplashScreen_Dispose(&g_CharacterPortraitImageSurfaces[i]);
        }

        SplashScreen_Dispose(&g_Image_fplaynSplashScreen);
        SplashScreen_Dispose(&g_Image_fbmgSplashScreen);
        SplashScreen_Dispose(&g_Image_fdmaSplashScreen);
        g_IsSplashLoaded = 0;
    }
    Menu_DisposeBackbuffers();
}

//----- (00499440) --------------------------------------------------------
void Menu_TickLifecycle_NoopFunc() {}

//----- (00406610) --------------------------------------------------------
/* gta_uk.exe 00438B60 (call 00438C05): loading high scores at (388,170). */
int Menu_TickLifecycle(uint32_t inputFlags)
{
    int32_t TextWidth;

    g_bForceMenuCursorReset = 0;
    switch (g_CurrentMenuState)
    {
    case 0:
        Menu_TickNetworkServerBrowser(inputFlags);
        break;
    case 1:
        Movie_TickCutsceneFrame(inputFlags);
        break;
    case 2:
        if ((inputFlags & 0x230) != 0)
            GameState_InitializeMenuGameState(7);
        UI_BlitMenuBuffers(1, 0);
        UI_DrawHeaderString(408, "Error");
        UI_DrawText(g_FontSheet_MenuText, 320 - UI_GetTextWidth(g_FontSheet_MenuText, g_szMenuErrorText) / 2, 240, g_szMenuErrorText);
        j_Gfx_FramePresent();
        break;
    case 3:
        if (g_bLobbyNeedsInitialization)
        {
            Network_InitializeLobbyState(g_MenuSelectedPlayerNetworkRole);
            NetLobby_RefreshAndSortPlayers();
            UI_BlitMenuBuffers(1, 0);
            Menu_DrawLobbyStatus();
            Menu_DrawBottomLeftEscapePrompt(g_Text_Quit);
            if (Network_GetActivePlayerCountIfNetworkRole1())
                Menu_DrawBottomRightEnterPrompt(g_Text_Play);
            j_Gfx_FramePresent();
            Menu_TickLifecycle_NoopFunc();
            g_bLobbyNeedsInitialization = 0;
        }
        if ((inputFlags & 0x20) != 0)
        {
            Network_SetLobbyReadyPlayersTo1();
            Audio_ConditionalPlaySoundEffect(4);
        }
        if ((inputFlags & 0x210) != 0)
        {
            Audio_ConditionalPlaySoundEffect(2);
            Network_HostInitiateMatchStart();
        }
        NetLobby_RefreshAndSortPlayers();
        UI_BlitMenuBuffers(1, 0);
        Menu_DrawLobbyStatus();
        Menu_DrawBottomLeftEscapePrompt(g_Text_Quit);
        if (Network_GetActivePlayerCountIfNetworkRole1())
            Menu_DrawBottomRightEnterPrompt(g_Text_Play);
        j_Gfx_FramePresent();
        if (g_MenuSelectedPlayerNetworkRole == 3)
        {
            g_PendingLevelLoadAction = 2;
            NetPlayer_InitializeSessionState();
            if (!NetPlayer_SynchronizeStage_GameConfig())
            {
                DirectPlay_DisposeIfNetGame();
                GameState_InitializeMenuGameState(17);
            }
            else
            {
                GameState_InitializeMenuGameState(6);
            }
            Audio_SyncMixerToSettings();
        }
        else
        {
            g_MenuSelectedPlayerNetworkRole = Network_PollLobbyEvents();
            if (g_MenuSelectedPlayerNetworkRole == 5)
            {
                NetLobby_DisconnectSession();
                GameState_InitializeMenuGameState(16);
            }
            else if (g_MenuSelectedPlayerNetworkRole == 4)
            {
                GameState_InitializeMenuGameState(17);
            }
            else if (g_MenuSelectedPlayerNetworkRole == 8)
            {
                GameState_InitializeMenuGameState(19);
            }
        }
        break;
    case 4:
        if (g_bSkipCDAudioWarning)
        {
            GameState_InitializeMenuGameState(7);
            Gfx_PrepareMenuBackground(0);
        }
        else
        {
            if ((inputFlags & 0x230) != 0)
                GameState_InitializeMenuGameState(7);
            UI_BlitMenuBuffers(1, 0);
            UI_DrawHeaderString(176, G_Text_CDTitle);
            Font_DrawString(g_FontSheet_MenuText, 120, 224, 400, G_Text_CDText);
            Menu_DrawBottomRightEnterPrompt(g_Text_Play);
        }
        j_Gfx_FramePresent();
        break;
    case 5:
        if (g_bLobbyNeedsInitialization)
        {
            Network_InitializeLobbyState(g_MenuSelectedPlayerNetworkRole);
            NetLobby_RefreshAndSortPlayers();
            UI_BlitMenuBuffers(1, 0);
            Menu_DrawLobbyStatus();
            Menu_DrawBottomLeftEscapePrompt(g_Text_Quit);
            if (Network_GetActivePlayerCountIfNetworkRole1())
                Menu_DrawBottomRightEnterPrompt(g_Text_Play);
            j_Gfx_FramePresent();
            Menu_TickLifecycle_NoopFunc();
            g_bLobbyNeedsInitialization = 0;
        }
        else if (g_MenuSelectedPlayerNetworkRole == 3)
        {
            g_PendingLevelLoadAction = 3;
            NetPlayer_InitializeSessionState();
            if (!NetPlayer_SynchronizeStage_GameConfig())
            {
                DirectPlay_DisposeIfNetGame();
                GameState_InitializeMenuGameState(17);
            }
            else
            {
                GameState_InitializeMenuGameState(6);
            }
            Audio_SyncMixerToSettings();
        }
        else
        {
            g_MenuSelectedPlayerNetworkRole = Network_PollLobbyEvents();
            if (g_MenuSelectedPlayerNetworkRole == 5)
            {
                NetLobby_DisconnectSession();
                GameState_InitializeMenuGameState(15);
            }
            else if (g_MenuSelectedPlayerNetworkRole == 4)
            {
                GameState_InitializeMenuGameState(17);
            }
            else if (g_MenuSelectedPlayerNetworkRole == 8)
            {
                GameState_InitializeMenuGameState(19);
            }
        }
        if ((inputFlags & 0x20) != 0)
        {
            Network_SetLobbyReadyPlayersTo1();
            Audio_ConditionalPlaySoundEffect(4);
        }
        NetLobby_RefreshAndSortPlayers();
        UI_BlitMenuBuffers(1, 0);
        Menu_DrawLobbyStatus();
        Menu_DrawBottomLeftEscapePrompt(g_Text_Quit);
        if (Network_GetActivePlayerCountIfNetworkRole1())
            Menu_DrawBottomRightEnterPrompt(g_Text_Play);
        j_Gfx_FramePresent();
        break;
    case 6:
        g_MenuLifecycleReturnValue = g_PendingLevelLoadAction;
        Graphics_SetFrameSkipMode(g_PlayerSettings.frameSkipMode);
        g_RenderOverlayToggle = g_PlayerSettings.renderOverlayToggle;
        if (!g_IsDemoTimeLimitActive || g_bDemoTimerOverride)
        {
            if (g_PlayerSettings.useCdAudio)
                Audio_SetUseCdAudio(1);
            else
                Audio_SetUseCdAudio(0);
        }
        UI_BlitMenuBuffers(1, 0);
        if (!g_NetworkRoleState)
            UI_DrawHighScores(
#ifdef ATG_ENHANCEMENTS
                /* gta_uk.exe 00438B60 (call 00438C05): loading reuses the level-select origin. */
                Campaign_MenuLayout()->levelScoresX,
                Campaign_MenuLayout()->levelScoresY,
#else
                440,
                130,
#endif
                g_MultiplerCityTablePtr[g_PlayerSettings.profile[g_PlayerSettings.SelectedCharacterIndex].selectedCity[g_IsMultiplayer]].highScoreIndices[g_PlayerSettings.profile[g_PlayerSettings.SelectedCharacterIndex].selectedMap[g_IsMultiplayer]]);
        UI_DrawNetplayResultsScreen();
        UI_DrawHeaderString(408, G_Text_Loading);
        j_Gfx_FramePresent();
        break;
    case 7:
        UI_HandleMainMenuInput(inputFlags);
        break;
    case 8:
        ProcessLevelSelectionMenuInput(inputFlags);
        break;
    case 9:
        UI_ProcessAudioAndPerformanceMenuInput(inputFlags);
        break;
    case 10:
        UI_DrawIntroBanner(inputFlags);
        break;
    case 11:
        ProcessCharacterSelectionMenuInput(inputFlags);
        break;
    case 12:
        ProcessPlayerNameInputAndCheats(inputFlags);
        break;
    case 13:
        UI_DrawMissionResultsScreen(inputFlags);
        break;
    case 14:
        ProcessPlayerSelectionMenuInput(inputFlags);
        break;
    case 15:
        Menu_TickServerSelectionScreen(inputFlags);
        break;
    case 16:
        Menu_TickJoinIpInputScreen(inputFlags);
        break;
    case 17:
        Menu_TickNetworkErrorScreen(inputFlags, 17);
        break;
    case 18:
        ProcessOptionsOrTargetMenuInput(inputFlags);
        break;
    case 19:
        Menu_TickNetworkErrorScreen(inputFlags, 19);
        break;
#ifdef ATG_ENHANCEMENTS
    case 21:
        AtgMenu_TickDirectConnect(inputFlags);
        break;
#endif
    case 20:
        if ((inputFlags & 0x230) != 0)
            GameState_InitializeMenuGameState(7);
        UI_BlitMenuBuffers(1, 0);
        UI_DrawText(g_FontSheet_MenuText, 320 - UI_GetTextWidth(g_FontSheet_MenuText, G_Text_SvgaError) / 2, 428, G_Text_SvgaError);
        sprintf(g_MenuSharedTextBuffer, G_Text_SSColon, G_Text_EscapeKey, g_Text_Quit);
        TextWidth = UI_GetTextWidth(g_FontSheet_MenuText, g_MenuSharedTextBuffer);
        UI_DrawText(g_FontSheet_MenuText, 640 - TextWidth, 480 - g_FontSheet_MenuText->charHeight, g_MenuSharedTextBuffer);
        j_Gfx_FramePresent();
        break;
    default:
        break;
    }

    if (g_bForceMenuCursorReset == 1)
        G_MenuVerticalSelectionIndex = 1;

    Menu_UpdateAudioContext();

    return g_MenuLifecycleReturnValue;
}
