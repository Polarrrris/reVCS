// CRadar: blips and the radar map. In VCS an object with ordinary members
#pragma once
#include "singleton.h"
#include "vector.h"
#include "rgba.h"
#include "sprite2d.h"
#include "preferences.h"
#include "stl.h"
class CEmpireObject;
enum eBlipType {
	BLIP_NONE,
	BLIP_CAR,
	BLIP_CHAR,
	BLIP_OBJECT,
	BLIP_COORD,
	BLIP_CONTACT_POINT,
	BLIP_6 /* only in the switches of DrawBlips */
};
// the last one is new, name ours
enum eBlipDisplay {
	BLIP_DISPLAY_NEITHER,
	BLIP_DISPLAY_MARKER_ONLY,
	BLIP_DISPLAY_BLIP_ONLY,
	BLIP_DISPLAY_BOTH,
	BLIP_DISPLAY_CROSSHAIR
};
enum { BLIP_MODE_TRIANGULAR_UP, BLIP_MODE_TRIANGULAR_DOWN, BLIP_MODE_SQUARE };
enum { NUMRADARBLIPS = 75 };
// the names are those of the textures (CRadar::LoadTextures)
enum eRadarSprite {
	RADAR_SPRITE_ENTITY_BLIP = -2,
	RADAR_SPRITE_COORD_BLIP,
	RADAR_SPRITE_NONE,
	RADAR_SPRITE_CENTRE,
	RADAR_SPRITE_ARROW,
	RADAR_SPRITE_NORTH,
	RADAR_SPRITE_GUN,
	RADAR_SPRITE_HARDWARE,
	RADAR_SPRITE_SAVE,
	RADAR_SPRITE_PROPERTY,
	RADAR_SPRITE_SPRAY,
	RADAR_SPRITE_PHONE,
	RADAR_SPRITE_BOMB,
	RADAR_SPRITE_CLOTHES_SHOP,
	RADAR_SPRITE_POWERUP,
	RADAR_SPRITE_MP_BASE,
	RADAR_SPRITE_MP_CHECKPOINT,
	RADAR_SPRITE_MP_PLAYER,
	RADAR_SPRITE_MP_OBJECTIVE,
	RADAR_SPRITE_MP_CAR,
	RADAR_SPRITE_MP_TANK,
	RADAR_SPRITE_MP_CARLOCKUP,
	RADAR_SPRITE_MP_TARGETPLAYER,
	RADAR_SPRITE_ARROW_00,
	RADAR_SPRITE_ARROW_01,
	RADAR_SPRITE_ARROW_02,
	RADAR_SPRITE_ARROW_03,
	RADAR_SPRITE_ARROW_04,
	RADAR_SPRITE_ARROW_05,
	RADAR_SPRITE_ARROW_06,
	RADAR_SPRITE_ARROW_07,
	RADAR_SPRITE_EMPIRE,
	RADAR_SPRITE_EMPIRE_DAM,
	RADAR_SPRITE_EMPIRE_CON,
	RADAR_SPRITE_EMPIRE_ATTACK_01,
	RADAR_SPRITE_EMPIRE_ATTACK_02,
	RADAR_SPRITE_EMPIRE_ATTACK_03,
	RADAR_SPRITE_BRYAN,
	RADAR_SPRITE_GONZ,
	RADAR_SPRITE_LANCE,
	RADAR_SPRITE_LOUISE,
	RADAR_SPRITE_MARTY,
	RADAR_SPRITE_PHIL,
	RADAR_SPRITE_RENI,
	RADAR_SPRITE_DIAZ,
	RADAR_SPRITE_JERRY,
	RADAR_SPRITE_MENDEZ,
	RADAR_SPRITE_UMBERTO,
	RADAR_SPRITE_PLANE,
	RADAR_SPRITE_GUNSHOP,
	RADAR_SPRITE_USJ,
	RADAR_SPRITE_RAMPAGE,
	RADAR_SPRITE_BALLOON,
	RADAR_SPRITE_BCASE,
	RADAR_SPRITE_MPBOMB,
	RADAR_SPRITE_BOAT,
	RADAR_SPRITE_HELI,
	NUM_RADAR_SPRITES
};
struct tBlipFlags { // name ours; a struct of its own, because the flags are copied in one
	uint8 m_bHidden : 1; // not drawn
	uint8 m_bDim : 1;
	uint8 m_bInUse : 1;
	uint8 m_bShortRange : 1;
	uint8 m_bInterior : 1; // name ours: keeps its place on the map while the player is inside, see unk_1AF0
	uint8 m_eBlipDisplay : 3;
};
struct sRadarTrace { // 0x30 bytes, offsets from CRadar::SetCoordBlip
	uint32 m_nColor;
	int32 m_eBlipType; // 0x04
	int32 m_nEntityHandle; // 0x08
	CVector m_vecPos; // 0x10
	tBlipFlags m_flags; // 0x20
	float m_Radius;  // 0x24
	uint8 m_wScale;  // 0x28
	uint8 m_eRadarSprite; // 0x29
	uint16 m_BlipIndex; // 0x2A
	uint8 unk_2C;  // 255 in Initialise
};
struct sLegend {
	int16 sprite;
	CRGBA colour;
	~sLegend() {}
}; // 8 bytes
class CRadar : public base::cSingleton<CRadar> {
public: // size 0x1b20, pointer 0x48f548, CreateInstance 0x471a48
	sLegend MapLegendList[75]; // 0x0C
	uint8 bLegendRed, bLegendGreen, bLegendBlue; // 0x264, names ours: already in the legend
	uint16 MapLegendCounter; // 0x268
	CRGBA ArrowBlipColour1, ArrowBlipColour2; // 0x26C, 0x270
	sRadarTrace ms_RadarTrace[NUMRADARBLIPS]; // 0x280
	CVector2D m_paths[3][100]; // 0x1090, name ours: ends with FLT_MAX
	// 0x19F0
	CSprite2d CentreSprite, MapHereSprite, NorthSprite, GunSprite, HardwareSprite, SaveSprite, PropertySprite,
		SpraySprite;
	CSprite2d PhoneSprite, BombSprite, CShopSprite, PowerupSprite, MpBaseSprite, MpCheckpointSprite, MpPlayerSprite,
		MpObjectiveSprite;
	CSprite2d MpCarSprite, MpTankSprite, MpCarlockupSprite, MpTargetplayerSprite, Arrow00Sprite, Arrow01Sprite,
		Arrow02Sprite, Arrow03Sprite;
	CSprite2d Arrow04Sprite, Arrow05Sprite, Arrow06Sprite, Arrow07Sprite, EmpireSprite, EmpireDamSprite,
		EmpireConSprite, EmpireAttack01Sprite;
	CSprite2d EmpireAttack02Sprite, EmpireAttack03Sprite, BryanSprite, GonzSprite, LanceSprite, LouiseSprite,
		MartySprite, PhilSprite;
	CSprite2d ReniSprite, DiazSprite, JerrySprite, MendezSprite, UmbertoSprite, PlaneSprite, GunShopSprite, UsjSprite;
	CSprite2d RampageSprite, BalloonSprite, BcaseSprite, MpBombSprite, BoatSprite, HeliSprite;
	float m_radarRange; // 0x1AC8
	float m_fixedRange; // 0x1ACC, name ours: used by DrawMap while it is greater than 0
	uint8 m_RadarAlpha; // 0x1AD0
	int32 m_bSubtitleShown; // 0x1AD4, 1 while a subtitle is drawn beside the radar
	uint8 m_bShowPlayer; // 0x1AD8, name ours
	uint8 m_bMenuMap; // 0x1AD9, name ours: the map of the menu is drawn, not the radar
	CVector2D m_mapCentre; // 0x1ADC, of the menu, on the screen
	float m_mapSize; // 0x1AE4
	CVector m_entrance; // 0x1AF0, name ours: where the interior is on the map in which the player is, 0: outside
	CVector m_interiorOrigin; // 0x1B00, name ours: the point of the interior that belongs to it, 0: the player
	// 0x1B10, type of the pointer: a guess from RemoveObjects (its member 0x160 is read)
	_STL::list<CEmpireObject *> m_empireObjects;
	void **m_pTiles; // 0x1B18, 64 compressed pictures, from the resource image
	uint8 m_loadedTile[4]; // 0x1B1C, name ours: tile in each of the four buffers, 255: none

	CRadar();
	virtual ~CRadar() {} // 0x471A90
	void BlipIsBeingReplaced() {}
	void SetData(void *data); // 110a88
	CVector GetEntrance() { return m_entrance; }
	void SetEntrance(const CVector &pos) { m_entrance = pos; }
	void SetFixedRange(float range); // 111128
	void DrawBlipsAroundSight(float radius); // 119918, name ours: the blips outside of the sight, at its edge
	void ClearAllBlips(); // 115430
	void SetInteriorBlips(float radius); // 1156a0, name ours
	int32 unk_117E28(int32 area, uint32 id); // 117e28
	int32 RemoveObjects(int32 area, uint32 id); // 117e38, name ours
	void DrawPath(int32 path, uint32 sprite); // 117f80, name ours
	void AddPathPoint(int32 path, const CVector2D *point); // 1180a0, name ours
	void ClearPaths(); // 118148, name ours
	void SavePaths(uint8 *buf, uint32 *size); // 1181a8, name ours
	void LoadPaths(uint8 *buf, uint32 size); // 118288, name ours
	// 118360, name ours: the map of the page of the empire
	void DrawEmpireMap(
		float x, float y, int32 left, int32 top, int32 width, int32 height, float textScale, CRGBA colour, bool info);
	void DrawAttackSprite(const CVector2D &pos, CRGBA colour); // 1197c0, name ours
	void Initialise();
	void LoadTextures();
	int32 GetNewUniqueBlipIndex(int32 i);
	int32 GetActualBlipArrayIndex(int32 i);
	void SetBlipHidden(int32 index, bool hidden) { ms_RadarTrace[index].m_flags.m_bHidden = hidden; } // name ours
	void DrawMap();
	void InitFrontEndMap();
	// names of both ours, inline in the item of the map
	void SetMapCentre(const float &x, const float &y)
	{
		m_mapCentre.x = x;
		m_mapCentre.y = y;
	}
	void SetMapSize(float size) { m_mapSize = size; }
	void unk_1112B8(); // empty, called after the map of the menu
	void DrawCoordBlip(int32 blipId);
	void DrawEntityBlip(int32 blipId);
	bool DrawLegend(int32 x, int32 y, sLegend legend);
	void DrawBlips();
	void Draw3dMarkers();
	float LimitRadarPoint(CVector2D &point);
	uint8 CalculateBlipAlpha(float dist);
	void TransformRadarPointToScreenSpace(CVector2D &out, const CVector2D &in);
	void TransformScreenSpaceToRadarPoint(CVector2D &out, const CVector2D &in);
	void CalculateCachedSinCos();
	void TransformRealWorldPointToRadarSpace(CVector2D &out, const CVector2D &in, float scale);
	void TransformRadarPointToRealWorldSpace(CVector2D &out, const CVector2D &in, float scale);
	void TransformRealWorldToTexCoordSpace(CVector2D &out, const CVector2D &in, int32 x, int32 y);
	int32 SetCoordBlip(eBlipType type, CVector pos, uint32 color, eBlipDisplay display);
	static CVector2D TargetMarkerPos;
	int32 SetTargetBlip(CVector pos);
	int32 SetShortRangeCoordBlip(eBlipType type, CVector pos, uint32 color, eBlipDisplay display);
	int32 SetEntityBlip(eBlipType type, int32 handle, uint32 color, eBlipDisplay display);
	void ClearBlipForEntity(eBlipType type, int32 id);
	void ClearBlip(int32 i);
	void ChangeBlipColour(int32 i, uint32 color);
	void ChangeBlipBrightness(int32 i, int32 bright);
	void ChangeBlipScale(int32 i, int32 scale);
	void ChangeBlipDisplay(int32 i, eBlipDisplay display);
	void SetBlipSprite(int32 i, int32 icon); // 1195b8
	void ShowRadarTraceWithHeight(
		float x, float y, uint32 size, uint8 red, uint8 green, uint8 blue, uint8 alpha, uint8 mode);
	void ShowRadarMarker(CVector pos, uint32 color, float radius); // 1199d8
	uint32 GetRadarTraceColour(uint32 color, uint8 bright); // 119aa0
	void SetRadarMarkerState(int32 counter, uint8 flag);
	void DrawRotatingRadarSprite(
		CSprite2d *sprite, float x, float y, float angle, uint8 alpha, uint8 red, uint8 green, uint8 blue);
	void DrawRadarSprite(uint16 sprite, float x, float y, uint8 alpha, uint8 red, uint8 green, uint8 blue);
	void DrawYouAreHereSprite(float x, float y, float angle);
	void RemoveRadarSections(); // 117110, empty now
	void DrawRadarSection(int32 x, int32 y);
	void DrawRadarMask();
	void DrawRadarMap();
};
