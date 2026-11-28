#ifndef REGISTRY_H
#define REGISTRY_H

#include "compat_stdint.h"

char* Config_GetLanguageStringWrapper();

void Input_RemapKeysToActions(int32_t* pActionTable);

#endif
