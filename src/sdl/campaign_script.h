#ifndef ATG_CAMPAIGN_SCRIPT_H
#define ATG_CAMPAIGN_SCRIPT_H
#include "compat_stdint.h"
int16_t Campaign_FindScriptCommand(const char* keyword);
bool Campaign_ExecuteScriptCommand(uint16_t opcode);
#endif
