#ifndef MAP_H
#define MAP_H

#include "compat_stdint.h"

#pragma pack(push, 1)

typedef struct map_file_header
{
	uint32_t version_code;
	uint8_t style_number;
	uint8_t sample_number;
	uint16_t reserved;
	uint32_t route_size;
	uint32_t object_pos_size;
	uint32_t column_size;
	uint32_t block_size;
	uint32_t nav_data_size;
} map_file_header;

typedef struct BlockShapeConfig
{
	uint8_t renderMode;
	uint8_t heightScale;
	uint8_t subStep;
} BlockShapeConfig;

typedef struct col_info
{
	uint16_t height;
	uint16_t blockd[];
} col_info;

typedef struct block_info
{
	uint16_t type_map;
	uint8_t type_map_ext;
	int8_t left;
	int8_t right;
	int8_t top;
	int8_t bottom;
	int8_t lid;
} block_info;

#pragma pack(pop)

extern uint8_t g_WorldGridTileMapArray[6][256][256];

int8_t Map_GetBlockFaceTextureIndex(int32_t x, int32_t y, int32_t z, uint32_t faceType);
block_info* Map_GetBlockAtCoords(int32_t gridX, int32_t gridY, int32_t layerIndex);
void Map_SetBlockType(int32_t x, int32_t y, int32_t z, uint32_t newBlockId);
void Map_ModifyBlockSlope(int32_t x, int32_t y, int32_t z, int32_t newSlopeFlags);
void Map_AddBlockFlags(int32_t x, int32_t y, int32_t z, uint32_t flagAttributeMask);
int32_t Map_GetTileMetaData(int32_t worldX, int32_t worldY, int32_t worldZ);
void Gfx_SetActivePalette(int16_t paletteId);
void Font_SetColorStyle(int32_t colorStyleIdx);
void Gfx_ActivateStylePalette(int32_t cityIndex);
void Gfx_InitializeColorLookupTables(int16_t clutBankOffset);
void Map_ModifyBlockFaceTextureId(int32_t x, int32_t y, int32_t z, uint32_t face_index, int8_t new_texture_id);
void SetStringGlobalsZero();
void Map_SetGlobalMissionString(char* src, uint8_t priorityLevel);
void Free_AllocatedMapData();
void Map_LoadAndProcessGrid();
void World_TileSectorBatchAndDraw();
void Game_DrawHUD();
bool Tile_CheckLaneConnectivity(int32_t worldX, int32_t worldY, int32_t worldZ, int32_t faceDirection);
void Gfx_ResolveSpriteFrame(int32_t spriteId, int32_t currentFrame, int16_t animLookupBase);
void Render_MapBlock(int32_t gridX, int32_t gridY, block_info* pBlockInfo, int32_t depthOffset, uint8_t showLid);
uint8_t Map_GetBlockLidPropertyAtWorldPos(int32_t world_x, int32_t world_y, int32_t world_z);
void World_TileSectorBatchAndDraw();
void Map_CalculateBoundingBox();
uint8_t Map_CheckVerticalVisibility(int32_t worldX, int32_t worldY, int32_t worldZ);
uint32_t Map_GetBlockTypeAtXYZ(int32_t tileX, int32_t tileY, int32_t layerZ);
void Gfx_InitializeSidePageTables(int32_t sideBlockCount);
void Gfx_InitializeLidPageTables(int32_t lidBlockCount, int32_t sideBlockCount);
void Gfx_InitializeAuxPageTables(int32_t auxBlockCount, int32_t lidPlusSideBlockCount);
void Animation_RegisterLidCallback(uint8_t destLidBlockIdx, uint32_t sourceLayerType, uint8_t srcBlockIdx);
void Animation_RegisterSideCallback(
	uint8_t destSideBlockIdx,
	int32_t sourceProfileType,
	uint8_t srcBlockIdx);

/* ---- merged from camera.h ---- */

#pragma pack(push, 1)

typedef struct PlayerControlState
{
	int32_t xAxis;
	int32_t yAxis;
	int32_t secondary;
	int32_t action;
} PlayerControlState;

typedef struct CameraZoomProfile
{
	int32_t min_altitude;
	int32_t max_altitude;
	int32_t interpolation_rate;
	int32_t velocity_trigger;
	int32_t target_grid_x;
	int32_t target_grid_y;
	int32_t matrix_bounds;
	char profile_name[8];
} CameraZoomProfile;

typedef struct CameraFollowState
{
	int32_t camera_base_offset_x;
	int32_t camera_base_offset_y;
	int32_t camera_base_zoom_z;
	int32_t camera_link_state;
	int32_t camera_target_center_x;
	int32_t camera_target_center_y;
	int32_t camera_target_scale;
	int32_t camera_target_height;
	int32_t camera_lag_offset_x;
	int32_t camera_lag_offset_y;
	int32_t camera_lag_offset_scale;
	int32_t camera_lag_offset_height;
	int32_t camera_current_x;
	int32_t camera_current_y;
	int32_t camera_current_scale;
	int32_t camera_current_height;
	int32_t easing_accel_x;
	int32_t easing_accel_y;
	int32_t easing_accel_height;
	int32_t easing_accel_scale;
	int32_t easing_target_scale_step;
	int32_t easing_target_height_step;
	int32_t camera_transition_flag;
	int32_t camera_deadzone_padding;
	int32_t camera_lock_override;
} CameraFollowState;

typedef struct LayerRenderBounds
{
	int32_t startGridY;
	int32_t endGridY;
	int32_t startGridX;
	int32_t endGridX;
	int32_t symmetricCenterY;
	int32_t symmetricCenterX;
	int32_t min_visible_tile_x;
	int32_t min_visible_tile_y;
	int32_t visible_tile_count_x;
	int32_t visible_tile_count_y;
} LayerRenderBounds;

typedef struct PlayerCamera
{
	int32_t position_x;
	int32_t position_y;
	int32_t screen_width_px;
	int32_t screen_height_px;
	int32_t viewport_width;
	int32_t viewport_height;
	int32_t base_depth_z;
	int32_t camera_offset_x;
	int32_t camera_offset_y;
	int32_t focal_zoom_length;
	int32_t camera_target_scale;
	int8_t is_widescreen_mode;
} PlayerCamera;

typedef struct TileGeometry
{
	int32_t screenspace_x;
	int32_t screenspace_y;
} TileGeometry;

#pragma pack(pop)

extern int32_t g_UI_ScreenHeight;
extern int32_t g_UI_ScreenWidth;
extern int32_t g_CameraWorldX;
extern int32_t g_CameraWorldY;
extern int32_t g_CameraWorldZ;

extern char g_IsWidescreenMode2;
extern int32_t g_CameraZoomFactor;
extern int32_t g_ScreenCenterX;
extern int32_t g_ScreenCenterY;

extern LayerRenderBounds g_LayerRenderBoundsTable[7];
extern LayerRenderBounds* g_ViewportState;

extern TileGeometry g_GridPerspectiveMatrixCache[2][65][65];

void Player_UpdatePhysicsMomentum(int32_t playerId);
void Camera_ResetToPlayerPosition(int32_t playerId);
void Camera_UpdateTrackingLoop(int32_t playerId);
void Gfx_UpdateCameraState();
void Camera_UpdateLayerRenderBounds();
void Camera_ResetToPlayer(int32_t playerId);
void Radar_BakePerspectiveProjectionMatrix(int32_t depthOffset, int32_t viewportLayerId);
void Player_SnapToVehicle(int32_t playerId);

#endif