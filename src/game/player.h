#ifndef PLAYER_H
#define PLAYER_H

#include "compat_stdint.h"
#include "globals.h"
#include "map.h"

#pragma pack(push, 1)

typedef struct PlayerStruct
{
	uint8_t respawnState;
	uint8_t is_target_score_met;
	int16_t player_ped_handle;
	struct MapRect view_bounds;
	struct PlayerCamera player_camera;
	struct CameraFollowState camera_follow_state;
	struct PlayerControlState controller_state;
	struct InteractionContext last_interaction;
	uint8_t field9_0xc1;
	uint8_t field10_0xc2;
	uint8_t field11_0xc3;
	uint8_t field12_0xc4;
	uint8_t field13_0xc5;
	uint8_t field14_0xc6;
	uint8_t field15_0xc7;
	uint8_t field16_0xc8;
	uint8_t field17_0xc9;
	uint8_t field18_0xca;
	uint8_t field19_0xcb;
	uint8_t field20_0xcc;
	struct InteractionContext current_interaction;
	int32_t world_pos_x;
	int32_t world_pos_y;
	int32_t world_pos_z;
	char playerName[15];
	int32_t currentScore;
	uint16_t scoreMultiplier;
	uint8_t keep_weapons_perk;
	int16_t session_crime_stats[10];
	int16_t historical_crime_stats[10];
	char hud_string_lives[3];
	char hud_string_score[10];
	char hud_string_target_score[10];
	int16_t score_digit_offsets[9];
	uint8_t field72_0x148;
	uint8_t field73_0x149;
	int16_t wanted_points;
	int32_t wantedLevel;
	uint8_t weapon_slots[4];
	uint8_t machinegun_burst_counter;
	uint8_t flamethrower_stream_scale;
	int32_t current_weapon_slot;
	int32_t backup_weapon_slot_cache;
	uint8_t frenzy_backup_ammo;
	uint8_t frenzy_backup_subframe;
	uint8_t frenzy_backup_seconds;
	int16_t comboExpiryTimer;
	int32_t lastScoreEventType;
	int16_t currentComboCount;
	uint8_t field87_0x169;
	uint8_t field88_0x16a;
	uint8_t field89_0x16b;
	uint8_t field90_0x16c;
	uint8_t field91_0x16d;
	uint8_t field92_0x16e;
	uint8_t field93_0x16f;
	uint8_t field94_0x170;
	int16_t stunt_air_time_ticks;
	int32_t activeInputLineIdx;
	int8_t current_camera_profile_id;
	uint8_t disable_interaction_processing;
	int32_t invincibility_timer;
	uint8_t is_driving_train;
	int8_t is_throttle_active;
	int8_t isFootbrakePressed;
	int8_t isHandbrakePressed;
	int8_t steering_axis_dir;
	int8_t throttle_axis_dir;
	int8_t is_horn_taunt_pressed;
	uint8_t lives_count;
	int16_t steeringTargetForce;
	int32_t frag_count;
	uint8_t is_control_disabled;
	int32_t occupiedVehicleId;
	int16_t is_arrest_locked_time;
	int16_t is_invincible;
	int16_t frenzy_kills_remaining;
	int16_t missionTimer;
	int16_t killFrenzyTimer;
	uint8_t isMenuOverlayOpen;
	uint8_t isDialogPromptOpen;
	uint8_t selectedCharacterIndex;
	int32_t vehicle_abandonment_timer;
} PlayerStruct;

#pragma pack(pop)

void Player_FinalizeVehicleExitHandshake(int16_t driverPedHandle, int16_t vehicleId);

void Player_FinalizeTrainEntryHandshake(int16_t pedIdx);
void Player_FinalizeTrainExitHandshake(int16_t pedHandle);
void Player_IncrementCrimeStatistics(int32_t playerId, CrimeType crimeType);
void Player_SetOccupiedVehicleId(int32_t playerId, int32_t vehicleId);
bool Player_IsVehiclePlayerControlled(int32_t vehicleId);
bool Player_IsVehicleOccupied(int32_t vehicleIdx);
int16_t Player_GetIsHandbrakePressedByPedHandle(int16_t pedHandle);
int16_t Player_GetIsFootbrakePressedByPedHandle(int16_t pedHandle);
void Player_SetTargetVehicleParams(int32_t playerId, VehicleInteractionState interactionState, int32_t vehiclePoolIndex);
void Player_WarpToCoordinates(int32_t worldX, int32_t worldY, int32_t worldZ, int32_t playerIdx);
int16_t Player_GetIsThrottleActiveByPedHandle(int16_t pedHandle);
void Player_ProcessAmmoConsumption(int32_t playerId);
/* 32-bit handles: retail callers widen entity_id with movsx eax,word ptr [esi] (AI_TickWorldEntities, 004517B0). */
void Player_SetSteeringForceByPedHandle(int32_t pedHandle, int16_t steeringForce);
int16_t Player_GetSteeringForceByPedHandle(int32_t pedId);
void Player_LinkPedestrian(int32_t playerIdx, int16_t pedHandle);
void Player_SetupPlayerCamera(int32_t playerId, int32_t screenWidth, int32_t screenHeight);
void SetPlayerSystemNotInitialized();
void Player_SelectCharacter(int32_t playerId, char* characterName, uint8_t playerIndex);
void Game_SetActiveProcessingPlayer(int32_t playerId);
void Input_ProcessCommandBuffer(uint32_t command);
uint32_t Input_GetCommandActionId(uint32_t commandPacket);
void Player_InitializeRuntimeState();
int32_t Game_GetActiveProcessingPlayer();
PlayerControlState* Player_GetControlStateBuffer(int32_t playerId);
uint8_t ActivePlayer_IsMenuOverlayOpen();
int32_t Player_IsActiveProcessingLocalPlayer();
void Player_AddWeaponAmmo(int32_t playerId, int32_t weaponId, uint8_t ammoPayload);
void Player_StartKillFrenzy(int32_t playerId, int32_t weaponId, int32_t targetKillsCount);
void Player_SetDisableInteractionProcessing(int32_t playerId, uint8_t isInteractionEnabled);
bool Player_HasInfiniteAmmo(int32_t playerId);
void Player_TriggerBustedSequence(int32_t playerId);
void PlayerManager_UpdateSystems();
PlayerCamera* Player_GetCameraContext(int32_t playerId);
char Player_GetCameraProfileIndex(int32_t playerId);
CameraFollowState* Player_GetWorldTransform(int32_t playerId);
VehicleInteractionState Player_GetLastVehicleInteractionState(int32_t playerId);
VehicleInteractionState Player_GetVehicleInteractionState(int32_t playerId);
void Player_SetWorldXYZ(int32_t worldX, int32_t worldY, int32_t worldZ, int32_t playerId);
TrackingTargetContext* Player_GetAttachmentData(int32_t playerId);
int16_t Player_GetLastVehiclePoolIndex(int32_t playerId);
void Player_CacheActiveInteraction(int32_t player_id);
void Player_RestoreCachedInteraction(int32_t playerId);
void Player_ResolvePlayerDeathsAndFrags();
bool Player_IsVehicleWithinInteractionViewport(int32_t playerId);
void Player_ProcessAttackOrVehicleActionInput(uint32_t isActionKeyPressed);
MapRect* Player_GetViewBoundsPtr(int32_t playerId);
void Player_SetLastVehicleParams(int32_t playerId, VehicleInteractionState interactionState, int32_t lastVehiclePoolIndex);
int16_t Player_GetThrottleDirectionByPedHandle(int16_t pedHandle);
int16_t Player_GetPedHandle(int32_t playerId);
int16_t Player_GetTargetVehiclePoolIndex(int32_t playerId);
int32_t Player_GetWantedLevelByPedHandle(int16_t pedHandle);
int32_t Player_GetWantedLevel(int32_t playerId);
int16_t Player_GetWantedPoints(int32_t playerId);
int16_t Player_FindWithPedHandle(int16_t pedHandle);
uint8_t Player_GetHudColorStyle(int32_t playerId);
/* Unsigned palette byte: retail zero-extends the result (00480CDE). */
uint8_t Player_GetCharacterPalette(int32_t playerId);
void Player_TickOdometerAnimations();
int32_t Player_GetScore(int32_t playerId);
uint8_t Player_GetSelectedCharacter(int32_t param_1);
bool Player_IsEnteringVehicle(int32_t vehicleId);
void Player_ReleaseSessionOwnership(int32_t playerId);
char* Player_GetPlayerName(int32_t playerIndex);
char* ActivePlayer_GetProcessingPlayerName();
void Player_SetCameraProfile(int32_t playerId, int8_t cameraProfileId);
int32_t Player_GetCurrentWeapon(int32_t playerId);
uint8_t Player_GetWeaponAmmo(int32_t playerId, int32_t weaponType);
int16_t Player_GetFrenzyKillsRemaining(int16_t playerId);
void Player_RestoreInventoryAfterFrenzy(int32_t playerId);
int16_t Player_GetMissionTimer(int16_t playerId);
void Player_SetKillFrenzyTimer(int16_t playerId, int16_t bufferCooldown);
int16_t Player_GetIsInvincible(int16_t a1);
void Player_SetInvincibility(int16_t playerId, int16_t isInvincible);
void Player_SetMissionTimer(int16_t playerId, int16_t weaponState);
int16_t Player_GetKillFrenzyTimer(int16_t playerId);
void Player_SetTargetScoreMet(int32_t playerId);
int16_t Player_GetIsArrestLockedTime(int16_t playerId);
void Player_DecrementArrestLocked(int16_t playerId);
void Player_SetIsArrestLockedTime(int16_t playerId, int16_t isArrestLocked);
uint8_t Player_GetKeepWeaponsPerk(int32_t playerId);
void Player_SetKeepWeaponsTrue(int32_t playerId);
void Player_AwardScoreEvent(int32_t playerIdx, ScoreEventType scoreType, int32_t worldX, int32_t worldY, int32_t worldZ, int16_t showOnHud, int32_t comboContext);
int16_t Player_GetHistoricalCrimeCount(int32_t playerIdx, CrimeType crimeType);
int16_t Player_GetCrimeCount(int32_t playerId, int32_t crimeId);
void Player_SetAllCrimeCountersZero(int32_t playerId);
int32_t Player_GetCurrentScore(int32_t playerId);
void Player_ClearControlLockByPedHandle(int16_t pedId);
bool Player_IsTargetScoreMet(int32_t playerId);
void Player_PickupAddScoreMultiplier(int16_t playerId, int16_t multiplier);
uint32_t Player_GetScoreMultiplier(int16_t playerId);
void Player_AddLife(char playerId);
uint8_t Player_GetLivesCount(char a1);
bool Player_ProcessDeathOrArrestSequence(int8_t playerId);
int32_t Player_GetFragCount(int32_t playerId);
int32_t Player_IsLocalPlayer(char playerId);
void AcitvePlayer_SetIsDialogPromptOpen(uint8_t isPromptOpen);
uint8_t ActivePlayer_IsDialogPromptOpen();
uint8_t LocalPlayer_IsMenuOverlayOpen();
void AcitvePlayer_SetIsDialogPromptOpen(uint8_t isPromptOpen);
uint8_t ActivePlayer_IsDialogPromptOpen();
uint8_t LocalPlayer_IsDialogPromptOpen();
void ActivePlayer_SetActiveInputLineIdx(int32_t chatTarget);
int32_t ActivePlayer_GetActiveInputLineIdx();
int32_t LocalPlayer_GetActiveChatTarget();
void Player_UpdateSteeringInput(int32_t playerId, int32_t inputDirection);
void ActivePlayer_SetMenuOverlayOpen(uint8_t isOpen);
TrackingTargetContext* Player_ResolveLastValidTrackingContext(int32_t playerId);
TrackingTargetContext* Player_ResolveTrackingContext(int32_t playerId);
void Player_SetWantedLevelByPedHandle(uint16_t pedHandle, int32_t wantedLevel);
void Player_FinalizeVehicleEntryHandshake(int16_t occupantHandle, int16_t finalVehicleHandle);
void Player_UpdateInteractionState(VehicleInteractionState oldState, int16_t oldVehicleId, VehicleInteractionState newState, int16_t newVehicleIndex);
bool Train_KillRidingPassengers(uint8_t trainIdx);
void Player_OnVehicleToggleButtonPressed(int32_t playerId);
void Player_ResetWantedPointsByPedHandle(uint16_t targetPedHandle);
int32_t Player_AddWantedPointsByPedHandle(int16_t pedHandle, int16_t wantedPoints);
void Player_ResetWantedLevelByPedHandle(uint16_t pedId);
bool Player_IsAnyPlayerInHighPursuit();
char* UI_GetNetPlayerColorString();
int16_t Player_GetWantedPointsByPedHandle(uint16_t pedHandle);
int16_t Player_GetIsHornTauntPressedByPedHandle(int16_t pedHandle);
void Player_SetInvincibilityTime(int32_t playerId, int32_t invincibilityTime);
int16_t Player_GetSteeringAxisDirectionByPedHandle(int16_t pedHandle);
void Player_GetHudRenderPointers(
	int32_t playerIdx,
	char** ppScoreStr,
	int16_t** ppScrollOffsets,
	char** ppLivesStr);

void Player_AddScore(int32_t playerIdx, int32_t baseScore, int32_t worldX, int32_t worldY, int32_t worldZ, int16_t showFloatingScore);

void Player_DeductScore(int32_t playerId, int32_t score);

#endif