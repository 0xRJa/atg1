#ifndef ATG_GAME_MODE_H
#define ATG_GAME_MODE_H

#include "compat_stdint.h"

/* True only for a single-player city with game_mode=modern in atg.ini.
   Network sessions stay on the 1997 rules. */
bool GameMode_IsModern(void);

/* Flag on, armor count 2: two bullets absorbed, the third kills. */
void GameMode_ApplySpawnHearts(int32_t playerId);

/* Vest pickup. Adds 3, clamped so the count cannot wrap or pass 32. */
int32_t GameMode_AddVestCharges(int32_t count);

/* Red hearts left of the score. lineHeight is the score font height. */
void GameMode_DrawHealthHud(int32_t anchorRight, int32_t topY, int32_t lineHeight);

void GameMode_NoteMissionStarted(void);
void GameMode_NotePhoneConsumed(int32_t registryIndex, int32_t objectType);
void GameMode_NoteCounter(int32_t registryIndex, int32_t delta, int32_t param4, int32_t valueBefore);
void GameMode_MissionFailed(void);
void GameMode_MissionSucceeded(void);
void GameMode_ClearMissionAttempt(void);

/* Weapon crates (pistol, machine gun, rocket, flame). Back after 5 minutes. */
void GameMode_NoteCrateBroken(int32_t objectType, int32_t payload, int32_t worldX, int32_t worldY, int32_t worldZ);
void GameMode_TickPickups(void);

void GameMode_TickWanted(void);

#endif
