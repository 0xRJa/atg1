#include "registry.h"
#include "system.h"
#include <windows.h>
/* TU-state: include shifts MSVC 4.2 tie-breaks; enables Input_RemapKeysToActions */
#include "menu.h" /* TU-state: unused include; shifts MSVC 4.2 tie-breaks for byte-exact codegen */

int g_InputTranslationTable[10] = { 0, 1, 2, 3, 4, 6, 5, 8, 9, 7 };
char* g_RegistryControlValueNames[10] =
{
  "Control 0",
  "Control 1",
  "Control 2",
  "Control 3",
  "Control 4",
  "Control 5",
  "Control 6",
  "Control 7",
  "Control 8",
  "Control 9"
};
char s_HKeyGtaControls[46] = "SOFTWARE\\DMA Design\\Grand Theft Auto\\Controls";
char s_HKeyLanguage[9] = "Language";
char s_HKeyGta[37] = "SOFTWARE\\DMA Design\\Grand Theft Auto";

//----- (00461F10) --------------------------------------------------------
void WindowsLoadRegistrySettings()
{
    int i; // esi
    const CHAR* v1; // edx
    HKEY phkResult; // [esp+10h] [ebp-8h] BYREF
    DWORD cbData; // [esp+14h] [ebp-4h] BYREF

    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, s_HKeyGta, 0, 0x20019u, &phkResult))
        sys_FatalEngineError(ERR_PLEASE_RUN_SETTINGS_FIRST_101, 426, 0);
    cbData = 4;
    if (RegQueryValueExA(phkResult, s_HKeyLanguage, 0, 0, &g_SystemLanguageID, &cbData))
        sys_FatalEngineError(ERR_PLEASE_RUN_SETTINGS_FIRST_102, 426, 0);
    if (RegCloseKey(phkResult))
        sys_FatalEngineError(ERR_CANNOT_CLOSE_REGISTRY_KEY, 426, 0);
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, s_HKeyGtaControls, 0, 0x20019u, &phkResult))
        sys_FatalEngineError(ERR_PLEASE_RUN_SETTINGS_FIRST_101, 426, 0);

    for (i = 0; i < 10; ++i)
    {
        v1 = g_RegistryControlValueNames[i];
        cbData = 4;
        if (RegQueryValueExA(phkResult, v1, 0, 0, (LPBYTE)&g_ControlKeyMappings[i], &cbData))
            sys_FatalEngineError(ERR_PLEASE_RUN_SETTINGS_FIRST_102, 426, 0);
    }

    if (RegCloseKey(phkResult))
        sys_FatalEngineError(ERR_CANNOT_CLOSE_REGISTRY_KEY, 426, 0);
}

//----- (00462060) --------------------------------------------------------
void Input_RemapKeysToActions(int32_t* pActionTable)
{
    int32_t i;
    int32_t key;
    int32_t action;
    for (i = 0; i < 10; ++i)
    {
        key = g_ControlKeyMappings[i];
        if (key > 255)
        {
            if (key <= 287)
                key += 753;
            else if (key > 319 && key <= 325)
                key += 681;
            else
                key = 0;
        }
        else if (key > 127)
            key += 128;
        action = g_InputTranslationTable[i];
        pActionTable[action] = key;
    }
}

//----- (004620C0) --------------------------------------------------------
char* Config_GetLanguageStringWrapper()
{
    s_LanguageCharBuffer[0] = g_SystemLanguageID + 48;
    return (char*)s_LanguageCharBuffer;
}
