// Radar.cpp: CRadar
#include "formats.h"
#include "tinyxml.h"
#include "radar.h"
#include "sprite2d.h"
#include "render.h"
#include "camera.h"
#include "hud.h"
#include "font.h"
#include "text.h"
#include "timer.h"
#include "world.h"
#include "ped.h"
#include "vehicle.h"
#include "object.h"
#include "pools.h"
#include "modelinfo.h"
#include "playerinfo.h"
#include "script.h"
#include "streaming.h"
#include "texlist.h"
#include "preferences.h"
#include "pad.h"
#include "general.h"
#include "3dmarkers.h"
#include "display.h"
#include "chunk.h"
#include "inflate.h"
#include "game.h"
#include "empire.h"
#include "animblend.h"
#include "netped.h"
#include "weaponeffects.h"

// colours of the marks as GetRadarTraceColour gives them, bright and dark; names ours
#define BLIPCOLOUR_RED 0xFF484DFF
#define BLIPCOLOUR_RED_DARK 0x7F0000FF
#define BLIPCOLOUR_GREEN 0x5FA06AFF
#define BLIPCOLOUR_GREEN_DARK 0x007F00FF
#define BLIPCOLOUR_BLUE 0x484DFFFF
#define BLIPCOLOUR_BLUE_DARK 0x00007FFF
#define BLIPCOLOUR_WHITE 0xE1E1E1FF
#define BLIPCOLOUR_WHITE_DARK 0x7F7F7FFF
#define BLIPCOLOUR_YELLOW 0xFFFF00FF
#define BLIPCOLOUR_YELLOW_DARK 0x7F7F00FF

#define NUM_MAP_LEGENDS 75
#define RADAR_NUM_TILES 8
#define RADAR_TILE_SIZE 500.0f
#define RADAR_MIN_SPEED 0.3f
#define RADAR_MAX_SPEED 0.9f
#ifndef FLT_MAX
#define FLT_MAX 3.402823466e+38f
#endif
#define WIDESCREEN WIDE_LAYOUT(cPreferences::Instance()->GetWidescreen())
#define ASPECT(x) (WIDESCREEN ? (x) : (x) * (4.0f / 3.0f)) // a width that looks the same on both screens

// Sprites with an index of their own in the code

#ifdef LCS_LIBRW
#include "native.h"
static RslTexList *gNativeRadarTiles[4]; // made from gRadarTiles
#endif
// 49a808, 49a810, 49a818, 49a820, names ours
extern const RslRGBA gCylinderMarkerColour;
extern const RslRGBA gCarBlipMarkerColour, gCarBlipMarkerColour2, gObjectBlipMarkerColour;

float cachedSin, cachedCos, cachedAngle; // 4d3e70, 4d3e74, 4d3e78
// 4d3e80, name ours: the unpacked tiles around the player, each one a chunk with a texture dictionary
uint8 gRadarTiles[4][0x2200] __attribute__((aligned(16)));

//! GUESS: some inline function that uses the instance stood in front of the table, inferred from the registers of the
//! initialiser of this file; nothing calls it
inline CRadar *
GetRadar()
{
	return CRadar::Instance();
}

#define RADARSPRITE(NAME) &CRadar::Instance()->NAME
CSprite2d *pRadarSprites[] = {
	// 4d3d88
	nil,
	RADARSPRITE(CentreSprite),
	RADARSPRITE(MapHereSprite),
	RADARSPRITE(NorthSprite),
	RADARSPRITE(GunSprite),
	RADARSPRITE(HardwareSprite),
	RADARSPRITE(SaveSprite),
	RADARSPRITE(PropertySprite),
	RADARSPRITE(SpraySprite),
	RADARSPRITE(PhoneSprite),
	RADARSPRITE(BombSprite),
	RADARSPRITE(CShopSprite),
	RADARSPRITE(PowerupSprite),
	RADARSPRITE(MpBaseSprite),
	RADARSPRITE(MpCheckpointSprite),
	RADARSPRITE(MpPlayerSprite),
	RADARSPRITE(MpObjectiveSprite),
	RADARSPRITE(MpCarSprite),
	RADARSPRITE(MpTankSprite),
	RADARSPRITE(MpCarlockupSprite),
	RADARSPRITE(MpTargetplayerSprite),
	RADARSPRITE(Arrow00Sprite),
	RADARSPRITE(Arrow01Sprite),
	RADARSPRITE(Arrow02Sprite),
	RADARSPRITE(Arrow03Sprite),
	RADARSPRITE(Arrow04Sprite),
	RADARSPRITE(Arrow05Sprite),
	RADARSPRITE(Arrow06Sprite),
	RADARSPRITE(Arrow07Sprite),
	RADARSPRITE(EmpireSprite),
	RADARSPRITE(EmpireDamSprite),
	RADARSPRITE(EmpireConSprite),
	RADARSPRITE(EmpireAttack01Sprite),
	RADARSPRITE(EmpireAttack02Sprite),
	RADARSPRITE(EmpireAttack03Sprite),
	RADARSPRITE(BryanSprite),
	RADARSPRITE(GonzSprite),
	RADARSPRITE(LanceSprite),
	RADARSPRITE(LouiseSprite),
	RADARSPRITE(MartySprite),
	RADARSPRITE(PhilSprite),
	RADARSPRITE(ReniSprite),
	RADARSPRITE(DiazSprite),
	RADARSPRITE(JerrySprite),
	RADARSPRITE(MendezSprite),
	RADARSPRITE(UmbertoSprite),
	RADARSPRITE(PlaneSprite),
	RADARSPRITE(GunShopSprite),
	RADARSPRITE(UsjSprite),
	RADARSPRITE(RampageSprite),
	RADARSPRITE(BalloonSprite),
	RADARSPRITE(BcaseSprite),
	RADARSPRITE(MpBombSprite),
	RADARSPRITE(BoatSprite),
	RADARSPRITE(HeliSprite),
};
CVector2D vec2DRadarOrigin; // 4d3e68

inline uint32
ColourToRGB(const CRGBA &c)
{
	return (c.r << 16) + (c.g << 8) + c.b;
} // name ours

CRadar::CRadar() : MapLegendCounter(1), m_bMenuMap(false), m_mapCentre(0.0f, 0.0f), m_mapSize(0.0f) { m_pTiles = nil; }
void
CRadar::Initialise()
{
	int32 i;
	for (i = 0; i < NUMRADARBLIPS; i++) {
		ms_RadarTrace[i].m_BlipIndex = 1;
		SetRadarMarkerState(i, false);
		ms_RadarTrace[i].m_flags.m_bInUse = false;
		ms_RadarTrace[i].m_flags.m_bHidden = 0;
		ms_RadarTrace[i].m_flags.m_bShortRange = false;
		ms_RadarTrace[i].m_eBlipType = BLIP_NONE;
		ms_RadarTrace[i].m_flags.m_eBlipDisplay = BLIP_DISPLAY_NEITHER;
		ms_RadarTrace[i].m_eRadarSprite = 0;
		ms_RadarTrace[i].m_flags.m_bInterior = false;
		ms_RadarTrace[i].unk_2C = 255;
	}
	m_fixedRange = 0.0f;
	m_RadarAlpha = 0;
	m_bSubtitleShown = 0;
	m_radarRange = 256.0f;
	m_bShowPlayer = true;
	m_loadedTile[0] = 255;
	m_loadedTile[1] = 255;
	m_loadedTile[2] = 255;
	m_loadedTile[3] = 255;
	ClearPaths();
	m_entrance = CVector(0.0f, 0.0f, 0.0f);
	m_interiorOrigin = CVector(0.0f, 0.0f, 0.0f);
}

void
CRadar::SetData(void *data)
{
	m_pTiles = (void **)data;
} // 110a88

void
CRadar::LoadTextures()
{
	CTexListStore::PushCurrentTexList();
	CTexListStore::SetCurrentTexList(CTexListStore::FindTexListSlot("hud"));
	CentreSprite.SetTexture("radar_centre");
	MapHereSprite.SetTexture("arrow");
	NorthSprite.SetTexture("radar_north");
	GunSprite.SetTexture("gun");
	HardwareSprite.SetTexture("hardware");
	SaveSprite.SetTexture("radar_save");
	PropertySprite.SetTexture("property");
	SpraySprite.SetTexture("spray");
	PhoneSprite.SetTexture("phone");
	BombSprite.SetTexture("radar_Bomb");
	CShopSprite.SetTexture("radar_cShop");
	PowerupSprite.SetTexture("radar_powerup");
	MpBaseSprite.SetTexture("mp_base");
	MpCheckpointSprite.SetTexture("mp_checkpoint");
	MpPlayerSprite.SetTexture("mp_player");
	MpObjectiveSprite.SetTexture("mp_objective");
	MpCarSprite.SetTexture("mp_car");
	MpTankSprite.SetTexture("mp_tank");
	MpCarlockupSprite.SetTexture("mp_carlockup");
	MpTargetplayerSprite.SetTexture("mp_targetplayer");
	Arrow00Sprite.SetTexture("arrow_00");
	Arrow01Sprite.SetTexture("arrow_01");
	Arrow02Sprite.SetTexture("arrow_02");
	Arrow03Sprite.SetTexture("arrow_03");
	Arrow04Sprite.SetTexture("arrow_04");
	Arrow05Sprite.SetTexture("arrow_05");
	Arrow06Sprite.SetTexture("arrow_06");
	Arrow07Sprite.SetTexture("arrow_07");
	EmpireSprite.SetTexture("radar_empire");
	EmpireDamSprite.SetTexture("radar_empire_dam");
	EmpireConSprite.SetTexture("radar_empire_con");
	EmpireAttack01Sprite.SetTexture("emipreattack01");
	EmpireAttack02Sprite.SetTexture("emipreattack02");
	EmpireAttack03Sprite.SetTexture("emipreattack03");
	BryanSprite.SetTexture("radar_Bryan");
	GonzSprite.SetTexture("radar_Gonz");
	LanceSprite.SetTexture("radar_Lance");
	LouiseSprite.SetTexture("radar_Louise");
	MartySprite.SetTexture("radar_Marty");
	PhilSprite.SetTexture("radar_Phil");
	ReniSprite.SetTexture("radar_Reni");
	DiazSprite.SetTexture("radar_Diaz");
	JerrySprite.SetTexture("radar_Jerry");
	MendezSprite.SetTexture("radar_Mendez");
	UmbertoSprite.SetTexture("radar_Umberto");
	PlaneSprite.SetTexture("radar_plane");
	GunShopSprite.SetTexture("radar_GunShop");
	UsjSprite.SetTexture("radar_usj");
	RampageSprite.SetTexture("radar_Rampage");
	BalloonSprite.SetTexture("radar_balloon");
	BcaseSprite.SetTexture("radar_bcase");
	MpBombSprite.SetTexture("radar_mpBomb");
	BoatSprite.SetTexture("radar_boat");
	HeliSprite.SetTexture("radar_heli");
	CTexListStore::PopCurrentTexList();
}
int32
CRadar::GetNewUniqueBlipIndex(int32 i)
{
	if (ms_RadarTrace[i].m_BlipIndex < 0xFFFF - 1)
		ms_RadarTrace[i].m_BlipIndex++;
	else
		ms_RadarTrace[i].m_BlipIndex = 1;
	return i | (ms_RadarTrace[i].m_BlipIndex << 16);
}
int32
CRadar::GetActualBlipArrayIndex(int32 i)
{
	if (i != -1) {
		if ((uint16)((uint32)i >> 16) != ms_RadarTrace[(uint16)i].m_BlipIndex)
			return -1;
		return (uint16)i;
	}
	return -1;
}
void
CRadar::DrawMap()
{
	m_RadarAlpha = CHud::Instance()->GetHudAlpha();
	if (TheCamera.m_WideScreenOn == true || !CHud::Instance()->GetWantsToDrawHud())
		return;
	CalculateCachedSinCos();
	if (m_fixedRange > 0.0f)
		m_radarRange = m_fixedRange;
	else {
		int32 minRange = 96;
		int32 maxRange = 256;
		if (FindPlayerVehicle()) {
			float speed = FindPlayerSpeed().Magnitude();
			if (speed < RADAR_MIN_SPEED)
				m_radarRange = minRange;
			else if (speed < RADAR_MAX_SPEED)
				m_radarRange =
					(speed - RADAR_MIN_SPEED) * (maxRange - minRange) / (RADAR_MAX_SPEED - RADAR_MIN_SPEED) + minRange;
			else
				m_radarRange = maxRange;
		} else
			m_radarRange = minRange;
	}
	if (TheCamera.WorldViewerBeingUsed) {
		vec2DRadarOrigin = CVector2D(TheCamera.GetPosition().x, TheCamera.GetPosition().y);
		m_radarRange = 256.0f;
	} else {
		const CVector &centre = FindPlayerCentreOfWorld_NoSniperShift();
		vec2DRadarOrigin = CVector2D(centre.x, centre.y);
	}
	if (cPreferences::Instance()->GetRadarMode() != 1 && CHud::Instance()->bScriptDontDisplayRadar != 1 &&
		CHud::Instance()->m_cameraDontDisplayRadar != 1)
		DrawRadarMap();
}

void
CRadar::SetFixedRange(float range)
{
	m_fixedRange = range;
} // 111128

void
CRadar::InitFrontEndMap()
{
	CalculateCachedSinCos();
	m_RadarAlpha = CHud::Instance()->GetHudAlpha();
	vec2DRadarOrigin.x = 0.0f;
	vec2DRadarOrigin.y = 0.0f;
	m_radarRange = 1000.0f;
	for (uint16 i = 0; i < NUM_MAP_LEGENDS; i++) {
		MapLegendList[i].sprite = 0;
		MapLegendList[i].colour = CRGBA(0, 0, 0, m_RadarAlpha);
	}
	MapLegendCounter = 1;
	ArrowBlipColour1 = CRGBA(0, 0, 0, m_RadarAlpha);
	ArrowBlipColour2 = CRGBA(0, 0, 0, m_RadarAlpha);
}
void
CRadar::unk_1112B8()
{
}

void
CRadar::DrawCoordBlip(int32 blipId)
{
	CVector2D in, out;
	if (ms_RadarTrace[blipId].m_eBlipType == BLIP_CONTACT_POINT && CTheScripts::IsPlayerOnAMission())
		return;
	uint32 color = GetRadarTraceColour(ms_RadarTrace[blipId].m_nColor, ms_RadarTrace[blipId].m_flags.m_bDim);
	if (ms_RadarTrace[blipId].m_flags.m_eBlipDisplay == BLIP_DISPLAY_BOTH ||
		ms_RadarTrace[blipId].m_flags.m_eBlipDisplay == BLIP_DISPLAY_MARKER_ONLY) {
		if (CTheScripts::DbgFlag) {
			ShowRadarMarker(ms_RadarTrace[blipId].m_vecPos, color, ms_RadarTrace[blipId].m_Radius);
			ms_RadarTrace[blipId].m_Radius -= 0.1f;
			if (ms_RadarTrace[blipId].m_Radius < 1.0f)
				ms_RadarTrace[blipId].m_Radius = 5.0f;
		}
	}
	if (ms_RadarTrace[blipId].m_flags.m_eBlipDisplay == BLIP_DISPLAY_BLIP_ONLY ||
		ms_RadarTrace[blipId].m_flags.m_eBlipDisplay == BLIP_DISPLAY_BOTH) {
		CVector pos = ms_RadarTrace[blipId].m_vecPos;
		CVector centre = FindPlayerCentreOfWorld_NoSniperShift();
		// the player is inside of a building: the map shows the place of its door
		if (GetEntrance() != CVector(0.0f, 0.0f, 0.0f) && FindPlayerPed()) {
			if (m_bMenuMap) {
				if (!ms_RadarTrace[blipId].m_flags.m_bInterior) {
					CVector d;
					if (m_interiorOrigin.x == 0.0f && m_interiorOrigin.y == 0.0f && m_interiorOrigin.z == 0.0f)
						d = GetEntrance() - centre;
					else
						d = GetEntrance() - m_interiorOrigin;
					pos.x += d.x;
					pos.y += d.y;
					pos.z -= d.z;
				}
			} else if (ms_RadarTrace[blipId].m_flags.m_bInterior) {
				CVector d = GetEntrance() - centre;
				pos.x -= d.x;
				pos.y -= d.y;
				pos.z -= d.z;
			}
		}
		TransformRealWorldPointToRadarSpace(in, CVector2D(pos), 1.0f);
		float dist = LimitRadarPoint(in);
		uint8 a = 0;
		float angle = CGeneral::GetAngleBetweenPoints(0.0f, 0.0f, pos.x - centre.x, pos.y - centre.y);
		if (angle < -170.0f || angle > 170.0f || ms_RadarTrace[blipId].m_eRadarSprite == RADAR_SPRITE_MP_OBJECTIVE)
			a = 255;
		else
			a = CalculateBlipAlpha(dist);
		TransformRadarPointToScreenSpace(out, in);
		if (!ms_RadarTrace[blipId].m_flags.m_bShortRange || dist <= 1.0f || m_bMenuMap)
			;
		else
			return;
		REPLAY(ReplayBlip(blipId, ms_RadarTrace[blipId].m_BlipIndex);)
		if (ms_RadarTrace[blipId].m_eRadarSprite == 0) {
			float blipz = pos.z;
			CVector player = centre;
			uint8 mode;
			if (player.z < blipz - 2.0f)
				mode = BLIP_MODE_TRIANGULAR_UP;
			else if (player.z > blipz + 4.0f)
				mode = BLIP_MODE_TRIANGULAR_DOWN;
			else
				mode = BLIP_MODE_SQUARE;
			ShowRadarTraceWithHeight(
				out.x, out.y, ms_RadarTrace[blipId].m_wScale, color >> 24, color >> 16, color >> 8, 255, mode);
			if (m_bMenuMap) {
				bool found = false;
				for (uint16 i = 0; i < NUM_MAP_LEGENDS; i++) {
					// the same colour with the other brightness is no new entry
					if (MapLegendList[i].sprite == RADAR_SPRITE_COORD_BLIP &&
						((color >> 8) == ColourToRGB(MapLegendList[i].colour) ||
							GetRadarTraceColour(
								ms_RadarTrace[blipId].m_nColor, !ms_RadarTrace[blipId].m_flags.m_bDim) >>
									8 ==
								ColourToRGB(MapLegendList[i].colour)))
						found = true;
				}
				if (!found) {
					ArrowBlipColour1 = CRGBA(color >> 24, color >> 16, color >> 8, m_RadarAlpha);
					MapLegendList[MapLegendCounter].sprite = RADAR_SPRITE_COORD_BLIP;
					MapLegendList[MapLegendCounter].colour = ArrowBlipColour1;
					MapLegendCounter++;
				}
			}
		} else if (ms_RadarTrace[blipId].m_eRadarSprite == RADAR_SPRITE_MP_OBJECTIVE)
			DrawRadarSprite(
				ms_RadarTrace[blipId].m_eRadarSprite, out.x, out.y, a, color >> 24, color >> 16, color >> 8);
		else if (ms_RadarTrace[blipId].m_eRadarSprite >= RADAR_SPRITE_EMPIRE &&
			ms_RadarTrace[blipId].m_eRadarSprite <= RADAR_SPRITE_EMPIRE_CON) {
			if (!m_bMenuMap) { // the page of the empire shows them on the big map
				CRGBA col(255, 255, 255, 255);
				int32 i;
				{
					CVector2D where(ms_RadarTrace[blipId].m_vecPos);
					i = cEmpireManager::Instance()->FindSite(&where);
				}
				if (i >= 0) {
					col = cEmpireManager::Instance()->GetSite(i)->GetColour();
					if (cEmpireManager::Instance()->GetSite(i)->m_state != EMPIRE_SITE_NO_BUSINESS)
						cEmpireManager::Instance()->GetSite(i); // the result is not used
				}
				DrawRadarSprite(ms_RadarTrace[blipId].m_eRadarSprite, out.x, out.y, a, col.r, col.g, col.b);
				if (i >= 0 && cEmpireManager::Instance()->GetSite(i)->m_state == EMPIRE_SITE_UNDER_ATTACK) {
					DrawAttackSprite(CVector2D(out), CRGBA(255, 255, 255, 255));
				}
			}
		} else
			DrawRadarSprite(ms_RadarTrace[blipId].m_eRadarSprite, out.x, out.y, a, 255, 255, 255);
	}
}
void
CRadar::DrawEntityBlip(int32 blipId)
{
	bool havePos = false;
	CEntity *e = nil;
	bool mission = false;
	CVector blipPos;
	CVector2D in, out;
	switch (ms_RadarTrace[blipId].m_eBlipType) {
	case BLIP_CAR: {
		e = CPools::GetVehiclePool()->GetAt(ms_RadarTrace[blipId].m_nEntityHandle);
		if (e)
			if (((CVehicle *)e)->VehicleCreatedBy == MISSION_VEHICLE)
				mission = true;
			else
				mission = false;
		break;
	}
	case BLIP_CHAR: {
		CPed *ped = CPools::GetPedPool()->GetAt(ms_RadarTrace[blipId].m_nEntityHandle);
		if (ped) {
			if (ped->InVehicle()) {
				CVehicle *vehicle = ped->m_pMyVehicle;
				if (vehicle)
					e = vehicle;
				else
					e = nil;
			} else
				e = ped;
			if (ped->CharCreatedBy == MISSION_CHAR)
				mission = true;
			else
				mission = false;
		}
		break;
	}
	case BLIP_OBJECT: {
		e = CPools::GetObjectPool()->GetAt(ms_RadarTrace[blipId].m_nEntityHandle);
		if (e)
			if (((CObject *)e)->ObjectCreatedBy == MISSION_OBJECT)
				mission = true;
			else
				mission = false;
		break;
	}
	default: break;
	}
	if (e) {
		blipPos = e->GetPosition();
		havePos = true;
		if (GetEntrance() != CVector(0.0f, 0.0f, 0.0f) && FindPlayerPed()) {
			if (mission && m_bMenuMap) {
				CVector d;
				if (m_interiorOrigin.x == 0.0f && m_interiorOrigin.y == 0.0f && m_interiorOrigin.z == 0.0f)
					d = GetEntrance() - FindPlayerCentreOfWorld_NoSniperShift();
				else
					d = GetEntrance() - m_interiorOrigin;
				blipPos.x += d.x;
				blipPos.y += d.y;
				blipPos.z -= d.z;
			} else if (ms_RadarTrace[blipId].m_flags.m_bInterior) {
				CVector d = GetEntrance() - FindPlayerCentreOfWorld_NoSniperShift();
				blipPos.x -= d.x;
				blipPos.y -= d.y;
				blipPos.z -= d.z;
			}
		}
	}
	if (!havePos)
		return;
	uint32 color;
	if (ms_RadarTrace[blipId].m_eBlipType == BLIP_6)
		color = (gNetGame.m_flags >> 1) & 1 ? 0 : CRGBA(0).r << 24;
	else
		color = GetRadarTraceColour(ms_RadarTrace[blipId].m_nColor, ms_RadarTrace[blipId].m_flags.m_bDim);
	if (ms_RadarTrace[blipId].m_flags.m_eBlipDisplay == BLIP_DISPLAY_BOTH ||
		ms_RadarTrace[blipId].m_flags.m_eBlipDisplay == BLIP_DISPLAY_MARKER_ONLY) {
		if (CTheScripts::DbgFlag) {
			ShowRadarMarker(blipPos, color, ms_RadarTrace[blipId].m_Radius);
			ms_RadarTrace[blipId].m_Radius -= 0.1f;
			if (ms_RadarTrace[blipId].m_Radius < 1.0f)
				ms_RadarTrace[blipId].m_Radius = 5.0f;
		}
	}
	if (ms_RadarTrace[blipId].m_flags.m_eBlipDisplay == BLIP_DISPLAY_BLIP_ONLY ||
		ms_RadarTrace[blipId].m_flags.m_eBlipDisplay == BLIP_DISPLAY_BOTH) {
		TransformRealWorldPointToRadarSpace(in, CVector2D(blipPos), 1.0f);
		float dist = LimitRadarPoint(in);
		uint8 a = CalculateBlipAlpha(dist);
		TransformRadarPointToScreenSpace(out, in);
		if (ms_RadarTrace[blipId].m_flags.m_bShortRange && dist > 1.0f && !m_bMenuMap)
			return;
		REPLAY(ReplayBlip(blipId, ms_RadarTrace[blipId].m_BlipIndex);)
		if (ms_RadarTrace[blipId].m_eRadarSprite == 0) {
			CVector pos = blipPos;
			float blipz = pos.z;
			CVector centre = FindPlayerCentreOfWorld_NoSniperShift();
			if (e->bWaitsForCollision)
				blipz = centre.z;
			uint8 mode;
			if (centre.z < blipz - 2.0f)
				mode = BLIP_MODE_TRIANGULAR_UP;
			else if (centre.z > blipz + 4.0f)
				mode = BLIP_MODE_TRIANGULAR_DOWN;
			else
				mode = BLIP_MODE_SQUARE;
			ShowRadarTraceWithHeight(
				out.x, out.y, ms_RadarTrace[blipId].m_wScale, color >> 24, color >> 16, color >> 8, 255, mode);
			if (m_bMenuMap) {
				bool found = false;
				for (uint16 i = 0; i < NUM_MAP_LEGENDS; i++) {
					if (MapLegendList[i].sprite == RADAR_SPRITE_ENTITY_BLIP &&
						((color >> 8) == ColourToRGB(MapLegendList[i].colour) ||
							GetRadarTraceColour(
								ms_RadarTrace[blipId].m_nColor, !ms_RadarTrace[blipId].m_flags.m_bDim) >>
									8 ==
								ColourToRGB(MapLegendList[i].colour)))
						found = true;
				}
				if (!found) {
					ArrowBlipColour2 = CRGBA(color >> 24, color >> 16, color >> 8, m_RadarAlpha);
					MapLegendList[MapLegendCounter].sprite = RADAR_SPRITE_ENTITY_BLIP;
					MapLegendList[MapLegendCounter].colour = ArrowBlipColour2;
					MapLegendCounter++;
				}
			}
		} else if (ms_RadarTrace[blipId].m_eRadarSprite == RADAR_SPRITE_MP_OBJECTIVE)
			DrawRadarSprite(
				ms_RadarTrace[blipId].m_eRadarSprite, out.x, out.y, a, color >> 24, color >> 16, color >> 8);
		else
			DrawRadarSprite(ms_RadarTrace[blipId].m_eRadarSprite, out.x, out.y, a, 255, 255, 255);
	}
}
bool
CRadar::DrawLegend(int32 x, int32 y, sLegend legend)
{
	uint32 argb = 0;
	CRGBA color;
	if (legend.sprite >= RADAR_SPRITE_NONE) {
		if (legend.sprite == RADAR_SPRITE_MP_OBJECTIVE)
			color = CRGBA(255, 0, 0, m_RadarAlpha);
		else
			color = CRGBA(255, 255, 255, m_RadarAlpha);
		pRadarSprites[legend.sprite]->Draw(CRect(x, y, x + 12, y + 12), color);
	} else {
		color = legend.colour;
		argb = ((color.r << 24) + (color.g << 16) + (color.b << 8) + color.a) | 0xFF;
		if (!((legend.sprite == RADAR_SPRITE_COORD_BLIP && bLegendBlue &&
				  (argb == BLIPCOLOUR_BLUE || argb == BLIPCOLOUR_BLUE_DARK)) ||
				(legend.sprite == RADAR_SPRITE_ENTITY_BLIP &&
					((bLegendRed && (argb == BLIPCOLOUR_RED || argb == BLIPCOLOUR_RED_DARK)) ||
						(bLegendGreen && (argb == BLIPCOLOUR_GREEN || argb == BLIPCOLOUR_GREEN_DARK)) ||
						(bLegendBlue && (argb == BLIPCOLOUR_BLUE || argb == BLIPCOLOUR_BLUE_DARK)))))) {
			static uint32 lastChange = 0;
			static uint8 blipMode = 0;
			if (CTimer::m_snTimeInMillisecondsPauseMode - lastChange > 600) {
				lastChange = CTimer::m_snTimeInMillisecondsPauseMode;
				if (blipMode == 2)
					blipMode = 0;
				else
					blipMode++;
			}
			y--;
			switch (blipMode) {
			case BLIP_MODE_TRIANGULAR_UP:
				CSprite2d::Draw2DPolygon(
					x + 14, y + 13, x + 2, y + 13, x + 8, y + 2, x + 8, y + 2, CRGBA(0, 0, 0, m_RadarAlpha));
				CSprite2d::Draw2DPolygon(x + 12, y + 12, x + 4, y + 12, x + 8, y + 4, x + 8, y + 4, color);
				break;
			case BLIP_MODE_TRIANGULAR_DOWN:
				CSprite2d::Draw2DPolygon(
					x + 8, y + 14, x + 8, y + 14, x + 14, y + 3, x + 2, y + 3, CRGBA(0, 0, 0, m_RadarAlpha));
				CSprite2d::Draw2DPolygon(x + 8, y + 12, x + 8, y + 12, x + 12, y + 4, x + 4, y + 4, color);
				break;
			case BLIP_MODE_SQUARE:
				CSprite2d::DrawRect(CRect(x + 4, y + 4, x + 12, y + 12), CRGBA(0, 0, 0, m_RadarAlpha), true);
				CSprite2d::DrawRect(CRect(x + 5, y + 5, x + 11, y + 11), color, true);
				break;
			}
			y++;
		} else
			return false;
	}
	uint16 *text = nil;
	switch (legend.sprite) {
	case RADAR_SPRITE_ARROW: text = TheText.Get("LG_02"); break;
	case RADAR_SPRITE_GUN: text = TheText.Get("LG_04"); break;
	case RADAR_SPRITE_HARDWARE: text = TheText.Get("LG_05"); break;
	case RADAR_SPRITE_SAVE: text = TheText.Get("LG_06"); break;
	case RADAR_SPRITE_PROPERTY: text = TheText.Get("LG_07"); break;
	case RADAR_SPRITE_SPRAY: text = TheText.Get("LG_08"); break;
	case RADAR_SPRITE_PHONE: text = TheText.Get("LG_09"); break;
	case RADAR_SPRITE_BOMB: text = TheText.Get("LG_10"); break;
	case RADAR_SPRITE_CLOTHES_SHOP: text = TheText.Get("LG_11"); break;
	case RADAR_SPRITE_POWERUP: text = TheText.Get("LG_12"); break;
	case RADAR_SPRITE_MP_OBJECTIVE: text = TheText.Get("LG_16"); break;
	case RADAR_SPRITE_ARROW_00: text = TheText.Get("LG_02"); break;
	case RADAR_SPRITE_ARROW_01: text = TheText.Get("LG_02"); break;
	case RADAR_SPRITE_ARROW_02: text = TheText.Get("LG_02"); break;
	case RADAR_SPRITE_ARROW_03: text = TheText.Get("LG_02"); break;
	case RADAR_SPRITE_ARROW_04: text = TheText.Get("LG_02"); break;
	case RADAR_SPRITE_ARROW_05: text = TheText.Get("LG_02"); break;
	case RADAR_SPRITE_ARROW_06: text = TheText.Get("LG_02"); break;
	case RADAR_SPRITE_ARROW_07: text = TheText.Get("LG_02"); break;
	case RADAR_SPRITE_EMPIRE: text = TheText.Get("LG_29"); break;
	case RADAR_SPRITE_EMPIRE_DAM: text = TheText.Get("LG_54"); break;
	case RADAR_SPRITE_EMPIRE_CON: text = TheText.Get("LG_55"); break;
	case RADAR_SPRITE_EMPIRE_ATTACK_01: text = TheText.Get("LG_29"); break;
	case RADAR_SPRITE_EMPIRE_ATTACK_02: text = TheText.Get("LG_29"); break;
	case RADAR_SPRITE_EMPIRE_ATTACK_03: text = TheText.Get("LG_29"); break;
	case RADAR_SPRITE_BRYAN: text = TheText.Get("LG_34"); break;
	case RADAR_SPRITE_GONZ: text = TheText.Get("LG_35"); break;
	case RADAR_SPRITE_LANCE: text = TheText.Get("LG_36"); break;
	case RADAR_SPRITE_LOUISE: text = TheText.Get("LG_37"); break;
	case RADAR_SPRITE_MARTY: text = TheText.Get("LG_38"); break;
	case RADAR_SPRITE_PHIL: text = TheText.Get("LG_39"); break;
	case RADAR_SPRITE_RENI: text = TheText.Get("LG_40"); break;
	case RADAR_SPRITE_DIAZ: text = TheText.Get("LG_41"); break;
	case RADAR_SPRITE_JERRY: text = TheText.Get("LG_42"); break;
	case RADAR_SPRITE_MENDEZ: text = TheText.Get("LG_43"); break;
	case RADAR_SPRITE_UMBERTO: text = TheText.Get("LG_44"); break;
	case RADAR_SPRITE_PLANE: text = TheText.Get("LG_45"); break;
	case RADAR_SPRITE_GUNSHOP: text = TheText.Get("LG_46"); break;
	case RADAR_SPRITE_USJ: text = TheText.Get("MO_USJ"); break;
	case RADAR_SPRITE_RAMPAGE: text = TheText.Get("MO_RAMP"); break;
	case RADAR_SPRITE_BALLOON: text = TheText.Get("MO_HP"); break;
	case RADAR_SPRITE_COORD_BLIP:
		text = TheText.Get("LG_50");
		if (argb == BLIPCOLOUR_BLUE || argb == BLIPCOLOUR_BLUE_DARK) {
			text = TheText.Get("LG_52");
			bLegendBlue = true;
		}
		break;
	case RADAR_SPRITE_ENTITY_BLIP:
		if (argb == BLIPCOLOUR_RED || argb == BLIPCOLOUR_RED_DARK) {
			text = TheText.Get("LG_51");
			bLegendRed = true;
		} else if (argb == BLIPCOLOUR_GREEN || argb == BLIPCOLOUR_GREEN_DARK) {
			text = TheText.Get("LG_53");
			bLegendGreen = true;
		} else {
			text = TheText.Get("LG_52");
			bLegendBlue = true;
		}
		break;
	default: break;
	}
	if (text == nil)
		return true;
	CFont::PrintString(text, x + 15, y);
	return true;
}
void
CRadar::DrawBlips()
{
	if (TheCamera.m_WideScreenOn == true || !CHud::Instance()->GetWantsToDrawHud())
		return;
	CVector2D pos, out, in;
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)FALSE);
	RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)FALSE);
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
	RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)FALSE);
	in.x = 0.0f;
	in.y = 0.0f;
	TransformRadarPointToScreenSpace(out, in);
	float angle = FindPlayerHeading();
	if (!m_bMenuMap) {
		CRGBA col(255, 255, 255, m_RadarAlpha);
		if (FindPlayerPed()->m_bCentreBlipVisible) {
			REPLAY(ReplayBlip(NUMRADARBLIPS, 0);)
			if (TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_TOPDOWN)
				DrawRotatingRadarSprite(&CentreSprite, out.x, out.y, angle + PI, m_RadarAlpha, col.r, col.g, col.b);
			else
				DrawRotatingRadarSprite(
					&CentreSprite, out.x, out.y, angle - (cachedAngle + PI), m_RadarAlpha, col.r, col.g, col.b);
		}
		// the second one only leaves a gap in the stack frame of the original
		CVector2D vector(0.0f, m_radarRange * 1.4142135f), unused;
		in.x = vec2DRadarOrigin.x + vector.x;
		in.y = vec2DRadarOrigin.y + vector.y;
		TransformRealWorldPointToRadarSpace(pos, in, 1.0f);
		LimitRadarPoint(pos);
		TransformRadarPointToScreenSpace(out, pos);
		REPLAY(ReplayBlip(NUMRADARBLIPS + 1, 0);)
		DrawRadarSprite(RADAR_SPRITE_NORTH, out.x, out.y, m_RadarAlpha, 255, 255, 255);
	}
	int32 blipId;
	for (blipId = 0; blipId < NUMRADARBLIPS; blipId++) {
		if (!ms_RadarTrace[blipId].m_flags.m_bInUse)
			continue;
		if (ms_RadarTrace[blipId].m_flags.m_bHidden)
			continue;
		switch (ms_RadarTrace[blipId].m_eBlipType) {
		case BLIP_COORD:
		case BLIP_CONTACT_POINT:
			if ((ms_RadarTrace[blipId].m_eRadarSprite == RADAR_SPRITE_PHONE ||
					ms_RadarTrace[blipId].m_eRadarSprite == RADAR_SPRITE_EMPIRE) &&
				(ms_RadarTrace[blipId].m_eRadarSprite != RADAR_SPRITE_EMPIRE || !m_bMenuMap) &&
				(!CTheScripts::bPlayerIsInTheStadium || !m_bMenuMap))
				DrawCoordBlip(blipId);
			break;
		case BLIP_CAR:
		case BLIP_CHAR:
		case BLIP_OBJECT:
		case BLIP_6:
			if (ms_RadarTrace[blipId].m_eRadarSprite == RADAR_SPRITE_PROPERTY &&
				(!CTheScripts::bPlayerIsInTheStadium || !m_bMenuMap))
				DrawEntityBlip(blipId);
			break;
		}
	}
	for (blipId = 0; blipId < NUMRADARBLIPS; blipId++) {
		if (!ms_RadarTrace[blipId].m_flags.m_bInUse)
			continue;
		if (ms_RadarTrace[blipId].m_flags.m_bHidden)
			continue;
		if (ms_RadarTrace[blipId].m_eRadarSprite != RADAR_SPRITE_HARDWARE &&
			ms_RadarTrace[blipId].m_eRadarSprite != RADAR_SPRITE_SAVE &&
			ms_RadarTrace[blipId].m_eRadarSprite != RADAR_SPRITE_SPRAY &&
			ms_RadarTrace[blipId].m_eRadarSprite != RADAR_SPRITE_EMPIRE &&
			ms_RadarTrace[blipId].m_eRadarSprite != RADAR_SPRITE_GUN)
			continue;
		switch (ms_RadarTrace[blipId].m_eBlipType) {
		case BLIP_COORD:
		case BLIP_CONTACT_POINT:
			if (!CTheScripts::bPlayerIsInTheStadium || !m_bMenuMap)
				DrawCoordBlip(blipId);
			break;
		case BLIP_CAR:
		case BLIP_CHAR:
		case BLIP_OBJECT:
		case BLIP_6:
			if (!CTheScripts::bPlayerIsInTheStadium || !m_bMenuMap)
				DrawEntityBlip(blipId);
			break;
		}
	}
	for (blipId = 0; blipId < NUMRADARBLIPS; blipId++) {
		if (!ms_RadarTrace[blipId].m_flags.m_bInUse)
			continue;
		if (ms_RadarTrace[blipId].m_flags.m_bHidden)
			continue;
		switch (ms_RadarTrace[blipId].m_eBlipType) {
		case BLIP_COORD:
		case BLIP_CONTACT_POINT: {
			if (ms_RadarTrace[blipId].m_eRadarSprite != RADAR_SPRITE_HARDWARE &&
				ms_RadarTrace[blipId].m_eRadarSprite != RADAR_SPRITE_SAVE &&
				ms_RadarTrace[blipId].m_eRadarSprite != RADAR_SPRITE_SPRAY &&
				ms_RadarTrace[blipId].m_eRadarSprite != RADAR_SPRITE_PROPERTY &&
				ms_RadarTrace[blipId].m_eRadarSprite != RADAR_SPRITE_PHONE &&
				ms_RadarTrace[blipId].m_eRadarSprite != RADAR_SPRITE_EMPIRE &&
				ms_RadarTrace[blipId].m_eRadarSprite != RADAR_SPRITE_GUN &&
				(!CTheScripts::bPlayerIsInTheStadium || !m_bMenuMap))
				DrawCoordBlip(blipId);
			break;
		}
		case BLIP_CAR:
		case BLIP_CHAR:
		case BLIP_OBJECT:
		case BLIP_6: break;
		}
	}
	for (blipId = 0; blipId < NUMRADARBLIPS; blipId++) {
		if (!ms_RadarTrace[blipId].m_flags.m_bInUse)
			continue;
		if (ms_RadarTrace[blipId].m_flags.m_bHidden)
			continue;
		switch (ms_RadarTrace[blipId].m_eBlipType) {
		case BLIP_COORD:
		case BLIP_CONTACT_POINT: break;
		case BLIP_CAR:
		case BLIP_CHAR:
		case BLIP_OBJECT:
		case BLIP_6: {
			if (ms_RadarTrace[blipId].m_eRadarSprite != RADAR_SPRITE_HARDWARE &&
				ms_RadarTrace[blipId].m_eRadarSprite != RADAR_SPRITE_SAVE &&
				ms_RadarTrace[blipId].m_eRadarSprite != RADAR_SPRITE_SPRAY &&
				ms_RadarTrace[blipId].m_eRadarSprite != RADAR_SPRITE_PROPERTY &&
				ms_RadarTrace[blipId].m_eRadarSprite != RADAR_SPRITE_GUN &&
				(!CTheScripts::bPlayerIsInTheStadium || !m_bMenuMap))
				DrawEntityBlip(blipId);
			break;
		}
		}
	}
	REPLAY(ReplayKey(0);)
	CRect rect;
	rect.left = vec2DRadarOrigin.x - m_radarRange * 1.4142135f;
	rect.right = vec2DRadarOrigin.x + m_radarRange * 1.4142135f;
	rect.top = vec2DRadarOrigin.y - m_radarRange * 1.4142135f;
	rect.bottom = vec2DRadarOrigin.y + m_radarRange * 1.4142135f;
	if (m_bMenuMap) {
		if (GetEntrance() == CVector(0.0f, 0.0f, 0.0f)) {
			if (CTheScripts::bPlayerIsInTheStadium) {
				CVector2D &stadium = in;
				stadium.x = -1302.53f;
				stadium.y = 1332.85f;
				TransformRealWorldPointToRadarSpace(pos, in, 1.0f);
			} else {
				const CVector &centre = FindPlayerCentreOfWorld_NoSniperShift();
				in.x = centre.x;
				in.y = centre.y;
				TransformRealWorldPointToRadarSpace(pos, in, 1.0f);
			}
		} else {
			if (m_interiorOrigin.x == 0.0f && m_interiorOrigin.y == 0.0f && m_interiorOrigin.z == 0.0f) {
				CVector centre = GetEntrance();
				in.x = centre.x;
				in.y = centre.y;
				TransformRealWorldPointToRadarSpace(pos, in, 1.0f);
			} else {
				CVector centre = GetEntrance() + FindPlayerCentreOfWorld_NoSniperShift() - m_interiorOrigin;
				in.x = centre.x;
				in.y = centre.y;
				TransformRealWorldPointToRadarSpace(pos, in, 1.0f);
			}
		}
		LimitRadarPoint(pos);
		TransformRadarPointToScreenSpace(out, pos);
		REPLAY(ReplayKey(0x5D3);)
		if (FindPlayerPed() && m_bShowPlayer)
			DrawYouAreHereSprite(out.x, out.y, FindPlayerPed()->GetForward().Heading());
		REPLAY(ReplayKey(0);)
	}
}

void
CRadar::Draw3dMarkers()
{
	for (int32 i = 0; i < NUMRADARBLIPS; i++) {
		CEntity *entity;
		if (!ms_RadarTrace[i].m_flags.m_bInUse)
			continue;
		if (ms_RadarTrace[i].m_flags.m_bHidden)
			continue;
		switch (ms_RadarTrace[i].m_eBlipType) {
		case BLIP_CONTACT_POINT:
			if (!CTheScripts::IsPlayerOnAMission()) {
				if (ms_RadarTrace[i].m_flags.m_eBlipDisplay == BLIP_DISPLAY_BOTH ||
					ms_RadarTrace[i].m_flags.m_eBlipDisplay == BLIP_DISPLAY_MARKER_ONLY)
					C3dMarkers::PlaceMarkerSet(i | (ms_RadarTrace[i].m_BlipIndex << 16), MARKERTYPE_CYLINDER,
						ms_RadarTrace[i].m_vecPos, 2.0f, gCylinderMarkerColour.r, gCylinderMarkerColour.g,
						gCylinderMarkerColour.b, (int32)(m_RadarAlpha * (228.0f / 255.0f)), SPHERE_MARKER_PULSE_PERIOD,
						0.2f, 0);
			}
			break;
		case BLIP_CAR: {
			CVehicle *vehicle = CPools::GetVehiclePool()->GetAt(ms_RadarTrace[i].m_nEntityHandle);
			if (vehicle == nil)
				break;
			entity = vehicle;
			if (ms_RadarTrace[i].m_flags.m_eBlipDisplay == BLIP_DISPLAY_BOTH ||
				ms_RadarTrace[i].m_flags.m_eBlipDisplay == BLIP_DISPLAY_MARKER_ONLY) {
				float height =
					1.2f * CModelInfo::ms_modelInfoPtrs[entity->GetModelIndex()]->GetColModel()->boundingBox.max.z +
					2.5f;
				CVector pos = entity->GetPosition();
				pos.z += height;
				RslRGBA col;
				if (ms_RadarTrace[i].m_nColor == 0)
					col = gCarBlipMarkerColour;
				else
					col = gCarBlipMarkerColour2;
				C3dMarkers::PlaceMarker(i | (ms_RadarTrace[i].m_BlipIndex << 16),
					CGame::currArea == AREA_MAIN_MAP ? MARKERTYPE_ARROW : 2, pos, 2.5f, col.r, col.g, col.b,
					m_RadarAlpha, 1024, 0.2f, 5, nil, 0.0f, false, false);
			}
			break;
		}
		case BLIP_CHAR: {
			CPed *ped = CPools::GetPedPool()->GetAt(ms_RadarTrace[i].m_nEntityHandle);
			bool inCar = false;
			if (ped) {
				if (ped->InVehicle()) {
					CVehicle *vehicle = ped->m_pMyVehicle;
					if (vehicle) {
						entity = vehicle;
						inCar = true;
					} else
						entity = nil;
				} else
					entity = ped;
			} else
				entity = nil;
			if (ms_RadarTrace[i].m_flags.m_eBlipDisplay == BLIP_DISPLAY_BOTH ||
				ms_RadarTrace[i].m_flags.m_eBlipDisplay == BLIP_DISPLAY_MARKER_ONLY) {
				float size = 0.5f;
				if (CGame::currArea == AREA_MAIN_MAP)
					size = 1.5f;
				CVector pos = entity->GetPosition();
				pos.z += size;
				pos.z += CGame::currArea == AREA_MAIN_MAP ? 1.0f : 0.8f;
				RslRGBA col;
				if (ms_RadarTrace[i].m_nColor == 0)
					col = gCarBlipMarkerColour;
				else
					col = gCarBlipMarkerColour2;
				if (ped &&
					(ped->m_nPedState == PED_EXIT_CAR || ped->m_nPedState == PED_ENTER_CAR ||
						ped->m_nPedState == PED_ENTER_TRAIN || ped->m_nPedState == PED_EXIT_TRAIN)) {
					RslTAnimTree *tree = GetAnimTreeFromSkinElementGroup(ped->GetClump());
					int32 idx = RslTAnimIDGetIndex(tree, ped->m_pFrames[PED_MID]->nodeID);
					RslMatrix *frame = &RslTAnimTreeGetMatrixArray(tree)[idx];
					CMatrix mat(frame, false);
					CVector body = mat.GetPosition();
					pos.x = body.x;
					pos.y = body.y;
				} else if (inCar)
					pos.z = entity->GetPosition().z +
						(1.2f *
								CModelInfo::ms_modelInfoPtrs[entity->GetModelIndex()]
									->GetColModel()
									->boundingBox.max.z +
							size);
				C3dMarkers::PlaceMarker(i | (ms_RadarTrace[i].m_BlipIndex << 16),
					CGame::currArea == AREA_MAIN_MAP ? MARKERTYPE_ARROW : 2, pos, size, col.r, col.g, col.b,
					m_RadarAlpha, 1024, 0.2f, 5, nil, 0.0f, false, false);
			}
			break;
		}
		case BLIP_COORD:
		case BLIP_6: break;
		case BLIP_OBJECT: {
			entity = CPools::GetObjectPool()->GetAt(ms_RadarTrace[i].m_nEntityHandle);
			if (ms_RadarTrace[i].m_flags.m_eBlipDisplay == BLIP_DISPLAY_CROSSHAIR) {
				CVector pos = entity->GetPosition();
				CVector out;
				float w = 0.0f, h = 0.0f;
				if (CSprite::CalcScreenCoors(pos, &out, &w, &h, true)) {
					RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)FALSE);
					RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)FALSE);
					RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
					RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
					RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
					RslRenderStateSet(rslRENDERSTATETEXTURERASTER, RslTextureGetRaster(gpCrossHairTexFirstPerson));
					CRGBA color(GetRadarTraceColour(ms_RadarTrace[i].m_nColor, ms_RadarTrace[i].m_flags.m_bDim));
					CSprite::RenderOneXLUSprite(
						out.x, out.y, out.z, 10.0f, 10.0f, color.r, color.g, color.b, 255, 1.0f / out.z, 255);
					RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)FALSE);
					RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)TRUE);
					RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)TRUE);
				}
			}
			if (ms_RadarTrace[i].m_flags.m_eBlipDisplay == BLIP_DISPLAY_BOTH ||
				ms_RadarTrace[i].m_flags.m_eBlipDisplay == BLIP_DISPLAY_MARKER_ONLY) {
				float size = 0.5f;
				if (CGame::currArea == AREA_MAIN_MAP)
					size = 1.0f;
				float height =
					CModelInfo::ms_modelInfoPtrs[entity->GetModelIndex()]->GetColModel()->boundingBox.max.z + size;
				CVector pos = entity->GetPosition();
				pos.z += height;
				pos.z = CGame::currArea == AREA_MAIN_MAP ? pos.z + 0.5f : pos.z;
				RslRGBA col;
				if (ms_RadarTrace[i].m_nColor == 0)
					col = gCarBlipMarkerColour;
				else if (ms_RadarTrace[i].m_nColor == 2)
					col = gCarBlipMarkerColour2;
				else
					col = gObjectBlipMarkerColour;
				C3dMarkers::PlaceMarker(i | (ms_RadarTrace[i].m_BlipIndex << 16),
					CGame::currArea == AREA_MAIN_MAP ? MARKERTYPE_ARROW : 2, pos, size, col.r, col.g, col.b,
					m_RadarAlpha, 1024, 0.2f, 5, nil, 0.0f, false, false);
			}
			break;
		}
		}
		//! GUESS: not drawn. That a block without code stands here is certain: a loop (its note decides two delay
		//! slots), nine vectors and four to seven words whose address is taken (the frame). What it drew is not known;
		//! a ring around the marker is one form that fits
		const bool showRing = false;
		if (showRing) {
			CVector pos = ms_RadarTrace[i].m_vecPos;
			CVector right = TheCamera.GetRight(), up = TheCamera.GetUp();
			for (int32 j = 0; j < 4; j++) {
				CVector start = pos + 2.0f * (Cos(HALFPI * j) * right + Sin(HALFPI * j) * up);
				CVector end = pos + 2.0f * (Cos(HALFPI * (j + 1)) * right + Sin(HALFPI * (j + 1)) * up);
				CVector startOut, endOut;
				float w1, h1, w2, h2;
				if (CSprite::CalcScreenCoors(start, &startOut, &w1, &h1, true) &&
					CSprite::CalcScreenCoors(end, &endOut, &w2, &h2, true))
					CSprite2d::Draw2DPolygon(startOut.x, startOut.y, startOut.x + 1.0f, startOut.y, endOut.x, endOut.y,
						endOut.x + 1.0f, endOut.y, CRGBA(255, 0, 0, 255));
			}
		}
	}
}
float
CRadar::LimitRadarPoint(CVector2D &point)
{
	if (m_bMenuMap)
		return point.Magnitude();
	float dist = point.Magnitude();
	if (dist > 1.0f)
		point *= 1.0f / dist;
	return dist;
}
uint8
CRadar::CalculateBlipAlpha(float dist)
{
	if (m_bMenuMap)
		return 255;
	if (dist <= 1.0f)
		return 255;
	if (dist > 10.0f)
		return 128;
	{
		dist -= 1.0f;
		dist /= 9.0f;
		float scale = m_RadarAlpha / 255.0f;
		uint8 alpha = (int32)(dist * 128.0f) + (int32)((1.0f - dist) * 255.0f);
		return alpha * scale;
	}
}
void
CRadar::TransformRadarPointToScreenSpace(CVector2D &out, const CVector2D &in)
{
	if (m_bMenuMap) {
		float size = m_mapSize * 0.56f;
		float cx = m_mapCentre.x - 240.0f + 240.0f;
		float px = in.x - -0.42561f;
		float aspect = 4.0f / 3.0f;
		out.x = cx + (WIDESCREEN ? px : px * aspect) * size;
		float py = in.y - -0.11660001f;
		py *= 0.56f;
		out.y = (m_mapCentre.y - 114.0f + 114.0f) - py * m_mapSize;
	} else {
		out.x = CHud::Instance()->GetRadarPosX() + CHud::Instance()->GetRadarSizeX() * 0.5f +
			in.x * CHud::Instance()->GetRadarSizeX() * 0.5f;
		out.y = CHud::Instance()->GetRadarPosY() + CHud::Instance()->GetRadarSizeY() * 0.5f -
			in.y * CHud::Instance()->GetRadarSizeY() * 0.5f;
	}
}
void
CRadar::TransformScreenSpaceToRadarPoint(CVector2D &out, const CVector2D &in)
{
	float size = m_mapSize * 0.56f;
	float px = in.x - (m_mapCentre.x - 240.0f + 240.0f);
	out.x = WIDESCREEN ? px / size + -0.42561f : px / (size * (4.0f / 3.0f)) + -0.42561f;
	out.y = ((m_mapCentre.y - 114.0f + 114.0f) - in.y) / (0.56f * m_mapSize) + -0.11660001f;
}
void
CRadar::CalculateCachedSinCos()
{
	if (m_bMenuMap) {
		cachedSin = 0.0f;
		cachedCos = 1.0f;
		return;
	}
	if (TheCamera.GetLookDirection() != LOOKING_FORWARD) {
		CVector cam;
		if (TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_1STPERSON) {
			cam = TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity->GetForward();
			cam.Normalise();
		} else
			cam = TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity->GetPosition() -
				TheCamera.Cams[TheCamera.ActiveCam].SourceBeforeLookBehind;
		cachedAngle = cam.Heading();
	} else {
		cachedAngle = TheCamera.GetForward().Heading();
	}
	cachedSin = Sin(cachedAngle);
	cachedCos = Cos(cachedAngle);
}
// With a scale other than 1 the origin is moved a little: used for the tiles of the map, which are drawn a little
// larger
void
CRadar::TransformRealWorldPointToRadarSpace(CVector2D &out, const CVector2D &in, float scale)
{
	CVector2D tmp(in.x * scale, in.y * scale);
	if (scale == 1.0f) {
		tmp.x -= vec2DRadarOrigin.x;
		tmp.y -= vec2DRadarOrigin.y;
	} else {
		tmp.x -= vec2DRadarOrigin.x + -1.5f;
		tmp.y -= vec2DRadarOrigin.y + -5.0f;
	}
	tmp *= 1.0f / m_radarRange;
	float s = cachedSin;
	float c = cachedCos;
	out.x = c * tmp.x + s * tmp.y;
	out.y = -s * tmp.x + c * tmp.y;
}
void
CRadar::TransformRadarPointToRealWorldSpace(CVector2D &out, const CVector2D &in, float scale)
{
	float s = cachedSin;
	float c = cachedCos;
	out.x = c * in.x - s * in.y;
	out.y = s * in.x + c * in.y;
	out *= m_radarRange;
	if (scale == 1.0f) {
		out.x += vec2DRadarOrigin.x;
		out.y += vec2DRadarOrigin.y;
	} else {
		out.x += vec2DRadarOrigin.x + -1.5f;
		out.y += vec2DRadarOrigin.y + -5.0f;
	}
	out.x /= scale;
	out.y /= scale;
}
void
CRadar::TransformRealWorldToTexCoordSpace(CVector2D &out, const CVector2D &in, int32 x, int32 y)
{
	out.x = in.x - (x * 500 - 2000);
	out.y = ((RADAR_NUM_TILES - y) * 500 - 2000) - in.y;
	out.x /= RADAR_TILE_SIZE;
	out.y /= RADAR_TILE_SIZE;
	out.x = (out.x * 127.0f + 0.5f) / 128.0f; // half a texel away from the edge
	out.y = (out.y * 127.0f + 0.5f) / 128.0f;
}
int32
CRadar::SetCoordBlip(eBlipType type, CVector pos, uint32 color, eBlipDisplay display)
{
	uint32 nextBlip;
	for (nextBlip = 0; ms_RadarTrace[nextBlip].m_flags.m_bInUse && nextBlip < NUMRADARBLIPS; nextBlip++)
		;
	int32 r;
	if (nextBlip >= NUMRADARBLIPS)
		r = -1;
	else {
		ms_RadarTrace[nextBlip].m_eBlipType = type;
		ms_RadarTrace[nextBlip].m_nColor = color;
		ms_RadarTrace[nextBlip].m_flags.m_bDim = true;
		ms_RadarTrace[nextBlip].m_flags.m_bInUse = true;
		ms_RadarTrace[nextBlip].m_flags.m_bHidden = 0;
		ms_RadarTrace[nextBlip].m_flags.m_bShortRange = false;
		ms_RadarTrace[nextBlip].m_flags.m_bInterior = false;
		ms_RadarTrace[nextBlip].m_Radius = 1.0f;
		ms_RadarTrace[nextBlip].m_vecPos = pos;
		ms_RadarTrace[nextBlip].m_nEntityHandle = 0;
		ms_RadarTrace[nextBlip].m_wScale = 1;
		ms_RadarTrace[nextBlip].m_flags.m_eBlipDisplay = display;
		ms_RadarTrace[nextBlip].m_eRadarSprite = 0;
		r = GetNewUniqueBlipIndex(nextBlip);
	}
	return r;
}
int32
CRadar::SetTargetBlip(CVector pos)
{
	uint32 nextBlip;
	for (nextBlip = 0; ms_RadarTrace[nextBlip].m_flags.m_bInUse && nextBlip < NUMRADARBLIPS; nextBlip++)
		;
	int32 r;
	if (nextBlip >= NUMRADARBLIPS)
		r = -1;
	else {
		ms_RadarTrace[nextBlip].m_eBlipType = BLIP_COORD;
		ms_RadarTrace[nextBlip].m_nColor = 0;
		ms_RadarTrace[nextBlip].m_flags.m_bDim = true;
		ms_RadarTrace[nextBlip].m_flags.m_bInUse = true;
		ms_RadarTrace[nextBlip].m_flags.m_bHidden = 0;
		ms_RadarTrace[nextBlip].m_flags.m_bShortRange = false;
		ms_RadarTrace[nextBlip].m_flags.m_bInterior = true;
		ms_RadarTrace[nextBlip].m_Radius = 1.0f;
		ms_RadarTrace[nextBlip].m_vecPos = pos;
		ms_RadarTrace[nextBlip].m_nEntityHandle = 0;
		ms_RadarTrace[nextBlip].m_wScale = 1;
		ms_RadarTrace[nextBlip].m_flags.m_eBlipDisplay = BLIP_DISPLAY_BLIP_ONLY;
		ms_RadarTrace[nextBlip].m_eRadarSprite = RADAR_SPRITE_MP_OBJECTIVE;
		r = GetNewUniqueBlipIndex(nextBlip);
	}
	return r;
}
int32
CRadar::SetShortRangeCoordBlip(eBlipType type, CVector pos, uint32 color, eBlipDisplay display)
{
	int32 index = SetCoordBlip(type, pos, color, display);
	if (index == -1)
		return -1;
	ms_RadarTrace[GetActualBlipArrayIndex(index)].m_flags.m_bShortRange = true;
	return index;
}
int32
CRadar::SetEntityBlip(eBlipType type, int32 handle, uint32 color, eBlipDisplay display)
{
	uint32 nextBlip;
	for (nextBlip = 0; ms_RadarTrace[nextBlip].m_flags.m_bInUse && nextBlip < NUMRADARBLIPS; nextBlip++)
		;
	int32 r;
	if (nextBlip >= NUMRADARBLIPS)
		r = -1;
	else {
		ms_RadarTrace[nextBlip].m_eBlipType = type;
		ms_RadarTrace[nextBlip].m_nColor = color;
		ms_RadarTrace[nextBlip].m_flags.m_bDim = true;
		ms_RadarTrace[nextBlip].m_flags.m_bInUse = true;
		ms_RadarTrace[nextBlip].m_flags.m_bHidden = 0;
		ms_RadarTrace[nextBlip].m_flags.m_bShortRange = false;
		ms_RadarTrace[nextBlip].m_flags.m_bInterior = false;
		ms_RadarTrace[nextBlip].m_Radius = 1.0f;
		ms_RadarTrace[nextBlip].m_nEntityHandle = handle;
		ms_RadarTrace[nextBlip].m_wScale = 1;
		ms_RadarTrace[nextBlip].m_flags.m_eBlipDisplay = display;
		ms_RadarTrace[nextBlip].m_eRadarSprite = 0;
		r = GetNewUniqueBlipIndex(nextBlip);
	}
	return r;
}
void
CRadar::ClearBlipForEntity(eBlipType type, int32 id)
{
	for (uint32 i = 0; i < NUMRADARBLIPS; i++) {
		if (ms_RadarTrace[i].m_eBlipType == type && ms_RadarTrace[i].m_nEntityHandle == id) {
			SetRadarMarkerState(i, false);
			ms_RadarTrace[i].m_flags.m_bInUse = false;
			ms_RadarTrace[i].m_eBlipType = BLIP_NONE;
			ms_RadarTrace[i].m_flags.m_bInterior = false;
			ms_RadarTrace[i].m_flags.m_eBlipDisplay = BLIP_DISPLAY_NEITHER;
			ms_RadarTrace[i].m_eRadarSprite = 0;
		}
	}
}
void
CRadar::ClearBlip(int32 i)
{
	int32 index = GetActualBlipArrayIndex(i);
	if (index != -1) {
		SetRadarMarkerState(index, false);
		ms_RadarTrace[index].m_flags.m_bInUse = false;
		ms_RadarTrace[index].m_eBlipType = BLIP_NONE;
		ms_RadarTrace[index].m_flags.m_bInterior = false;
		ms_RadarTrace[index].m_flags.m_eBlipDisplay = BLIP_DISPLAY_NEITHER;
		ms_RadarTrace[index].m_eRadarSprite = 0;
	}
}
void
CRadar::ClearAllBlips()
{
	for (int32 i = 0; i < NUMRADARBLIPS; i++) {
		SetRadarMarkerState(i, false);
		ms_RadarTrace[i].m_flags.m_bInUse = false;
		ms_RadarTrace[i].m_eBlipType = BLIP_NONE;
		ms_RadarTrace[i].m_flags.m_bInterior = false;
		ms_RadarTrace[i].m_flags.m_eBlipDisplay = BLIP_DISPLAY_NEITHER;
		ms_RadarTrace[i].m_eRadarSprite = 0;
	}
}
void
CRadar::ChangeBlipColour(int32 i, uint32 color)
{
	int32 index = GetActualBlipArrayIndex(i);
	if (index != -1)
		ms_RadarTrace[index].m_nColor = color;
}
void
CRadar::ChangeBlipBrightness(int32 i, int32 bright)
{
	int32 index = GetActualBlipArrayIndex(i);
	if (index != -1) {
		if (bright == 1)
			ms_RadarTrace[index].m_flags.m_bDim = false;
		else
			ms_RadarTrace[index].m_flags.m_bDim = true;
	}
}
void
CRadar::ChangeBlipScale(int32 i, int32 scale)
{
	int32 index = GetActualBlipArrayIndex(i);
	if (m_bMenuMap)
		scale = 1;
	if (index != -1)
		ms_RadarTrace[index].m_wScale = scale;
}
void
CRadar::ChangeBlipDisplay(int32 i, eBlipDisplay display)
{
	int32 index = GetActualBlipArrayIndex(i);
	if (index != -1)
		ms_RadarTrace[index].m_flags.m_eBlipDisplay = display;
}
void
CRadar::SetBlipSprite(int32 i, int32 icon)
{
	int32 index = GetActualBlipArrayIndex(i);
	if (index != -1)
		ms_RadarTrace[index].m_eRadarSprite = icon;
}
void
CRadar::SetInteriorBlips(float radius)
{
	for (int32 i = 0; i < NUMRADARBLIPS; i++) {
		sRadarTrace &trace = ms_RadarTrace[i];
		if (trace.m_eBlipType != BLIP_NONE) {
			if (radius != 0.0f) {
				float dist = (trace.m_vecPos - FindPlayerCentreOfWorld_NoSniperShift()).MagnitudeSqr();
				if (dist < radius * radius)
					continue;
			}
			trace.m_flags.m_bInterior = true;
		}
	}
}
void
CRadar::ShowRadarTraceWithHeight(
	float x, float y, uint32 size, uint8 red, uint8 green, uint8 blue, uint8 alpha, uint8 mode)
{
	uint32 height = size * 0.85f;
	float w = size * 0.85f;
	uint32 width = ASPECT(w);
	if (CHud::Instance()->GetWantsToDrawHud() == true && !TheCamera.m_WideScreenOn &&
		(!m_bMenuMap || CTimer::m_snTimeInMillisecondsPauseMode % 700 > 350)) {
		switch (mode) {
		case BLIP_MODE_TRIANGULAR_UP:
			CSprite2d::Draw2DPolygon(x + width + 3.0f, y + height + 2.0f, x - width - 3.0f, y + height + 2.0f, x,
				y - height - 3.0f, x, y - height - 3.0f, CRGBA(0, 0, 0, alpha));
			CSprite2d::Draw2DPolygon(x + width + 1.0f, y + height + 1.0f, x - width - 1.0f, y + height + 1.0f, x,
				y - height - 1.0f, x, y - height - 1.0f, CRGBA(255, 255, 255, 255));
			CSprite2d::Draw2DPolygon(x + width + 1.0f, y + height + 1.0f, x - width - 1.0f, y + height + 1.0f, x,
				y - height - 1.0f, x, y - height - 1.0f, CRGBA(red, green, blue, alpha));
			break;
		case BLIP_MODE_TRIANGULAR_DOWN:
			CSprite2d::Draw2DPolygon(x, y + height + 3.0f, x, y + height + 3.0f, x + width + 3.0f, y - height - 2.0f,
				x - width - 3.0f, y - height - 2.0f, CRGBA(0, 0, 0, alpha));
			CSprite2d::Draw2DPolygon(x, y + height + 1.0f, x, y + height + 1.0f, x + width + 1.0f, y - height - 1.0f,
				x - width - 1.0f, y - height - 1.0f, CRGBA(255, 255, 255, 255));
			CSprite2d::Draw2DPolygon(x, y + height + 1.0f, x, y + height + 1.0f, x + width + 1.0f, y - height - 1.0f,
				x - width - 1.0f, y - height - 1.0f, CRGBA(red, green, blue, alpha));
			break;
		case BLIP_MODE_SQUARE:
			CSprite2d::DrawRect(CRect(x - width - 1.0f, y - height - 1.0f, x + width + 1.0f, y + height + 1.0f),
				CRGBA(0, 0, 0, alpha), true);
			CSprite2d::DrawRect(CRect(x - width, y - height, x + width, y + height), CRGBA(255, 255, 255, 255), true);
			CSprite2d::DrawRect(
				CRect(x - width, y - height, x + width, y + height), CRGBA(red, green, blue, alpha), true);
			break;
		}
	}
}
void
CRadar::ShowRadarMarker(CVector pos, uint32 color, float radius)
{
	radius *= 0.85f;
	float f1 = radius * 1.4f;
	float f2 = radius * 0.5f;
	CVector p1, p2;
	p1 = pos - TheCamera.GetRight() * f1;
	p2 = pos - TheCamera.GetRight() * f2;
}
uint32
CRadar::GetRadarTraceColour(uint32 color, uint8 bright)
{
	switch (color) {
	case 0: color = bright ? BLIPCOLOUR_RED : BLIPCOLOUR_RED_DARK; break;
	case 1: color = bright ? BLIPCOLOUR_GREEN : BLIPCOLOUR_GREEN_DARK; break;
	case 2: color = bright ? BLIPCOLOUR_BLUE : BLIPCOLOUR_BLUE_DARK; break;
	case 3: color = bright ? BLIPCOLOUR_WHITE : BLIPCOLOUR_WHITE_DARK; break;
	case 4: color = bright ? BLIPCOLOUR_YELLOW : BLIPCOLOUR_YELLOW_DARK; break;
	case 5: color = bright ? 0xFFA5C9FF : 0x6E103CFF; break;
	case 6: color = bright ? 0x1EFFFFFF : 0x005858FF; break;
	case 7: color = 0x6E103CFF; break;
	}
	return color;
}
void
CRadar::SetRadarMarkerState(int32 counter, uint8 flag)
{
	CEntity *e = nil;
	switch (ms_RadarTrace[counter].m_eBlipType) {
	case BLIP_CAR: e = CPools::GetVehiclePool()->GetAt(ms_RadarTrace[counter].m_nEntityHandle); break;
	case BLIP_CHAR: e = CPools::GetPedPool()->GetAt(ms_RadarTrace[counter].m_nEntityHandle); break;
	case BLIP_OBJECT: e = CPools::GetObjectPool()->GetAt(ms_RadarTrace[counter].m_nEntityHandle); break;
	default: return;
	}
	if (e)
		e->bHasBlip = flag & 1;
}
void
CRadar::DrawRotatingRadarSprite(
	CSprite2d *sprite, float x, float y, float angle, uint8 alpha, uint8 red, uint8 green, uint8 blue)
{
	uint32 width = 6, height = 6;
	CVector2D curPosn[4];
	CVector2D oldPosn(0.0f, 1.0f);
	angle -= DEGTORAD(45.0f);
	for (int32 i = 0; i < 4; i++) {
		curPosn[i].x = x + (Cos(angle + i * HALFPI) * oldPosn.x + Sin(angle + i * HALFPI) * oldPosn.y) * width;
		curPosn[i].y = y + (-Sin(angle + i * HALFPI) * oldPosn.x + Cos(angle + i * HALFPI) * oldPosn.y) * height;
	}
	sprite->Draw(curPosn[3].x, curPosn[3].y, curPosn[2].x, curPosn[2].y, curPosn[0].x, curPosn[0].y, curPosn[1].x,
		curPosn[1].y, CRGBA(red, green, blue, alpha));
}
void
CRadar::DrawRadarSprite(uint16 sprite, float x, float y, uint8 alpha, uint8 red, uint8 green, uint8 blue)
{
	uint32 width = 6, height = 6;
	pRadarSprites[sprite]->Draw(CRect(x - height, y - height, x + width, y + height), CRGBA(red, green, blue, alpha));
	if (m_bMenuMap) {
		bool found = false;
		for (uint16 i = 0; i < NUM_MAP_LEGENDS; i++) {
			if (sprite == MapLegendList[i].sprite)
				found = true;
		}
		if (!found) {
			MapLegendList[MapLegendCounter].sprite = sprite;
			MapLegendCounter++;
		}
	}
}
// The tip of the arrow, not its centre, is at the place of the player
void
CRadar::DrawYouAreHereSprite(float x, float y, float angle)
{
	float size = 16.0f;
	angle = CGeneral::LimitRadianAngle(angle - 1.1780972f);
	if (angle < 0.0f)
		angle += TWOPI;
	uint8 icon = 7.0f - angle * (4.0f / PI);
	if (angle > 5.8904862f)
		icon = 7;
	switch (icon) {
	case 0: y += size - 2.0f; break;
	case 1:
		x -= size * 0.68f - 2.0f;
		y += size * 0.68f - 2.0f;
		break;
	case 2: x -= size - 2.0f; break;
	case 3:
		x -= size * 0.68f - 2.0f;
		y -= size * 0.68f - 2.0f;
		break;
	case 4: y -= size - 2.0f; break;
	case 5:
		x += size * 0.68f - 2.0f;
		y -= size * 0.68f - 2.0f;
		break;
	case 6: x += size - 2.0f; break;
	case 7:
		x += size * 0.68f - 2.0f;
		y += size * 0.68f - 2.0f;
		break;
	}
	int32 sprite = icon + RADAR_SPRITE_ARROW_00;
	if (CTimer::m_snTimeInMillisecondsPauseMode % 700 <= 350) {
		pRadarSprites[sprite]->Draw(
			CRect(x - size + 1.0f, y - size + 1.0f, x + size + 1.0f, y + size + 1.0f), CRGBA(0, 0, 0, m_RadarAlpha));
		pRadarSprites[sprite]->Draw(CRect(x - size, y - size, x + size, y + size), CRGBA(255, 255, 255, m_RadarAlpha));
	}
	MapLegendList[MapLegendCounter].sprite = sprite;
	MapLegendCounter++;
}
void
CRadar::RemoveRadarSections()
{
}
void
GetTextureCorners(int32 x, int32 y, CVector2D *out)
{
	y = 3 - y;
	out[0].x = 500 * (x - 4);
	out[0].y = 500 * y;
	out[1].x = 500 * (x - 3);
	out[1].y = 500 * y;
	out[2].x = 500 * (x - 3);
	out[2].y = 500 * (y + 1);
	out[3].x = 500 * (x - 4);
	out[3].y = 500 * (y + 1);
}
void
CRadar::DrawRadarSection(int32 x, int32 y)
{
	CVector2D worldPoly[8];
	CVector2D texCoords[8];
	CVector2D screenPoly[8];
	CVector2D radarPoly[8];
	CVector2D radarCorners[4]; // not used any more: the tiles are cut by the mask alone
	RslTexture *texture = nil;
	int32 i;
	GetTextureCorners(x, y, worldPoly);
	if (!CTheScripts::bPlayerIsInTheStadium) {
		int32 slot = (x & 1) + (y & 1) * 2;
#ifndef LCS_LIBRW
		RslTexList *texList = (RslTexList *)(gRadarTiles[slot] + sizeof(base::sChunkHeader));
#else
		RslTexList *texList = gNativeRadarTiles[slot];
#endif
		int32 section;
		if (x < 0 || x >= RADAR_NUM_TILES || y < 0 || y >= RADAR_NUM_TILES)
			section = 0;
		else
			section = y * RADAR_NUM_TILES + x;
#ifndef LCS_LIBRW
		if (m_loadedTile[slot] != section || !GetFirstTexture(texList) ||
			!RslTextureGetRaster(GetFirstTexture(texList))) {
			if (m_loadedTile[slot] != 255) {
				texture = GetFirstTexture(texList);
				if (RslTextureGetRaster(texture) && *(void **)RslTextureGetRaster(texture))
					RslTextureDestroyDispList(texture, nil);
			}
#else
		if (m_loadedTile[slot] != section || !texList) {
#endif
			m_loadedTile[slot] = section;
			Inflate(gRadarTiles[slot], m_pTiles[section], sizeof(gRadarTiles[slot]), nil);
			base::cRelocatableChunk chunk(CHUNK_TEXLIST);
			chunk.m_data = chunk.Fixup(gRadarTiles[slot], false);
#ifdef LCS_LIBRW
			if (texList)
				RslTexListDestroy(texList);
			texList = gNativeRadarTiles[slot] = NativeTexList(chunk.m_data, gRadarTiles[slot]);
#endif
		}
		if (texList)
			texture = GetFirstTexture(texList);
		if (!texture)
			return;
	}
	for (i = 0; i < 4; i++)
		TransformRealWorldPointToRadarSpace(radarPoly[i], worldPoly[i], 0.9921875f);
	for (i = 0; i < 4; i++) {
		TransformRadarPointToRealWorldSpace(worldPoly[i], radarPoly[i], 0.9921875f);
		TransformRealWorldToTexCoordSpace(texCoords[i], worldPoly[i], x, y);
		TransformRadarPointToScreenSpace(screenPoly[i], radarPoly[i]);
		screenPoly[i].x *= 1.3333334f;
		screenPoly[i].y *= 1.6470588f;
		screenPoly[i].x = (int32)(screenPoly[i].x * 16.0f) / 16.0f; // the steps of the GS
		screenPoly[i].y = (int32)(screenPoly[i].y * 16.0f) / 16.0f;
	}
	int32 numVertices = 4;
	if (CTheScripts::bPlayerIsInTheStadium) {
		RslRenderStateSet(rslRENDERSTATETEXTURERASTER, nil);
		CSprite2d::SetVertices(4, (float *)screenPoly, (float *)texCoords, CRGBA(204, 204, 204, m_RadarAlpha));
	} else {
		RslRenderStateSet(rslRENDERSTATETEXTURERASTER, RslTextureGetRaster(texture));
		CSprite2d::SetVertices(4, (float *)screenPoly, (float *)texCoords, CRGBA(255, 255, 255, m_RadarAlpha));
	}
#ifdef LCS_LIBRW
	for (i = 0; i < 4; i++) // without the small shift of the tiles
		TransformRadarPointToRealWorldSpace(worldPoly[i], radarPoly[i], 1.0f);
	ReplayRadarTile(&worldPoly[0].x);
#endif
	if (numVertices > 2)
		Draw2DPrimitive(rslPRIMTYPETRIFAN, CSprite2d::maVertices, 4);
}
void
CRadar::DrawRadarMask()
{
	CVector2D corners[4] = { CVector2D(1.0f, -1.0f), CVector2D(1.0f, 1.0f), CVector2D(-1.0f, 1.0f),
		CVector2D(-1.0f, -1.0f) };
	CVector2D out[8];
	CVector2D in;
	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, nil);
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDZERO);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDONE);
	RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)FALSE);
	RslRenderStateSet(rslRENDERSTATETEXTUREFILTER, (void *)rslFILTERLINEAR);
	RslRenderStateSet(rslRENDERSTATESHADEMODE, (void *)rslSHADEMODEFLAT);
	RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)TRUE);
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)TRUE);
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
	for (int32 i = 0; i < 4; i++) {
		in = corners[i];
		TransformRadarPointToScreenSpace(out[0], in);
		out[0].x *= 1.3333334f;
		out[0].y *= 1.6470588f;
		for (int32 j = 0; j < 7; j++) {
			in.x = Cos(j * (HALFPI / 6.0f)) * corners[i].x;
			in.y = Sin(j * (HALFPI / 6.0f)) * corners[i].y;
			TransformRadarPointToScreenSpace(out[j + 1], in);
			out[j + 1].x *= 1.3333334f;
			out[j + 1].y *= 1.6470588f;
		}
		CSprite2d::SetMaskVertices(8, (float *)out);
		Draw2DPrimitive(rslPRIMTYPETRIFAN, CSprite2d::maVertices, 8);
	}
}
// the second operand by reference: decides where the floats are loaded
inline float
MaxOf(float a, const float &b)
{
	return a > b ? a : b;
}
inline float
MinOf(float a, const float &b)
{
	return a < b ? a : b;
}

void
CRadar::DrawRadarMap()
{
	gGSDevice.SetWrap(1, 1);
	CRect rect(CHud::Instance()->GetRadarPosX(), CHud::Instance()->GetRadarPosY(),
		CHud::Instance()->GetRadarPosX() + CHud::Instance()->GetRadarSizeX(),
		CHud::Instance()->GetRadarPosY() + CHud::Instance()->GetRadarSizeY());
	REPLAY(ReplayRadar(&vec2DRadarOrigin.x, cachedAngle, m_radarRange);)
	DrawRadarMask();
	CVector2D unk1; // never used, but its 16 bytes stand in the frame
	CVector2D out[4];
	float r = 1.0f;
	CVector2D in[4] = { CVector2D(r, 0.0f), CVector2D(0.0f, r), CVector2D(-r, 0.0f), CVector2D(0.0f, -r) };
	float minX = FLT_MAX, maxX = -FLT_MAX, minY = FLT_MAX, maxY = -FLT_MAX;
	for (int32 i = 0; i < 4; i++) {
		TransformRadarPointToRealWorldSpace(out[i], in[i], 1.0f);
		out[i].x /= RADAR_TILE_SIZE;
		out[i].y /= RADAR_TILE_SIZE;
		out[i].x += 4.0f;
		out[i].y = 4.0f - out[i].y;
		minX = MinOf(minX, out[i].x);
		maxX = MaxOf(maxX, out[i].x);
		minY = MinOf(minY, out[i].y);
		maxY = MaxOf(maxY, out[i].y);
	}
	// at most two by two tiles are in the circle: the side with the larger part decides
	float restMinY = minY - floorf(minY);
	float restMaxY = ceilf(maxY) - maxY;
	float restMinX = minX - floorf(minX);
	float restMaxX = ceilf(maxX) - maxX;
	minX = floorf(minX);
	maxX = floorf(maxX);
	minY = floorf(minY);
	float y1 = floorf(maxY);
	//! FAKE: the lower edge goes through maxY and back: the original keeps both, what stood between is not known
	maxY = minY;
	minY = y1;
	minY = maxY;
	if (minX == maxX && restMinX < restMaxX)
		minX -= 1.0f;
	if (maxY == y1 && restMinY < restMaxY)
		minY = maxY - 1.0f;
	RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)FALSE);
	int32 x = (int32)minX;
	int32 iy = (int32)minY;
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
	RslRenderStateSet(rslRENDERSTATETEXTUREFILTER, (void *)rslFILTERLINEAR);
	RslRenderStateSet(rslRENDERSTATESHADEMODE, (void *)rslSHADEMODEFLAT);
	RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)TRUE);
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)TRUE);
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)FALSE);
	RslRenderStateSet(rslRENDERSTATETEXTUREADDRESS, (void *)1);
	RslRenderStateSet(rslRENDERSTATETEXTUREPERSPECTIVE, (void *)0);
	CVector2D corners[2];
	TransformRadarPointToScreenSpace(corners[0], CVector2D(-1.0f, -1.0f));
	TransformRadarPointToScreenSpace(corners[1], CVector2D(1.0f, 1.0f));
	int32 left = (int32)corners[0].x, top = (int32)corners[1].y;
	int32 h = (int32)(corners[0].y - corners[1].y - 1.0f);
	int32 w = (int32)(corners[1].x - corners[0].x - 1.0f);
	SetScissor(left, top, w, h);
	REPLAY(cVertex2D::finePos = gReplaying;) // not the mask: it has to fit the scissors
	DrawRadarSection(x, iy);
	DrawRadarSection(x + 1, iy);
	DrawRadarSection(x, iy + 1);
	DrawRadarSection(x + 1, iy + 1);
	REPLAY(cVertex2D::finePos = false;)
	SetScissor(0, 0, 640, 448);
	RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)FALSE);
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)FALSE);
	gGSDevice.SetWrap(1, 1);
}
int32
CRadar::unk_117E28(int32, uint32)
{
	CVector2D in, out; // not used: what is left of a function like DrawPath
	return 0;
}
int32
CRadar::RemoveObjects(int32 area, uint32 id)
{
	_STL::list<CEmpireObject *>::iterator it;
	for (it = m_empireObjects.begin(); it != m_empireObjects.end();) {
		int8 *data = *(int8 **)((uint8 *)*it + 0x160);
		_STL::list<CEmpireObject *>::iterator next = it;
		next++;
		if (area == data[3] && id == *(uint16 *)(data + 8))
			m_empireObjects.remove(*it);
		it = next;
	}
	return 0;
}
void
CRadar::DrawPath(int32 path, uint32 sprite)
{
	CVector2D in, out;
	const CVector2D end(FLT_MAX, FLT_MAX);
	for (int32 i = 0; !(end == m_paths[path][i]) && i < 101; i++) {
		TransformRealWorldPointToRadarSpace(in, m_paths[path][i], 1.0f);
		TransformRadarPointToScreenSpace(out, in);
		REPLAY(ReplayKey((uintptr)i << 16 | 0x5D4);)
		DrawRadarSprite(sprite, out.x, out.y, 255, 255, 255, 255);
	}
	REPLAY(ReplayKey(0);)
}
void
CRadar::AddPathPoint(int32 path, const CVector2D *point)
{
	const CVector2D end(FLT_MAX, FLT_MAX);
	int32 i;
	for (i = 0; end != m_paths[path][i]; i++)
		;
	m_paths[path][i] = CVector2D(point->x, point->y);
}
void
CRadar::ClearPaths()
{
	for (int32 i = 0; i < 3; i++)
		for (int32 j = 0; j < 100; j++) {
			m_paths[i][j].x = FLT_MAX;
			m_paths[i][j].y = FLT_MAX;
		}
}
void
CRadar::SavePaths(uint8 *buf, uint32 *size)
{
	*size = sizeof(m_paths);
	for (int32 i = 0; i < 3; i++) {
		memcpy(buf, m_paths[i], sizeof(m_paths[i]));
		buf += sizeof(m_paths[i]);
	}
}
void
CRadar::LoadPaths(uint8 *buf, uint32 size)
{
	for (int32 i = 0; i < 3; i++) {
		memcpy(m_paths[i], buf, sizeof(m_paths[i]));
		buf += sizeof(m_paths[i]);
	}
}
void
CRadar::DrawEmpireMap(
	float x, float y, int32 left, int32 top, int32 width, int32 height, float textScale, CRGBA colour, bool info)
{
	float cx = x + width / 2;
	float cy = y + height / 2;
	CVector2D in, out, selPos;
	int32 sel = -1;
	uint8 selSize;
	if (cEmpireManager::Instance()->m_numSites <= 0)
		return;
	for (int32 i = 0; i < cEmpireManager::Instance()->m_numSites; i++) {
		sEmpireSite *site = cEmpireManager::Instance()->GetSite(i);
		TransformRealWorldPointToRadarSpace(in, CVector2D(site->m_pos), 1.0f);
		TransformRadarPointToScreenSpace(out, in);
		CRGBA col = site->GetColour();
		REPLAY(ReplayKey((uintptr)i << 16 | 0x5D5);)
		if (site->m_state == EMPIRE_SITE_NO_BUSINESS)
			DrawRadarSprite(RADAR_SPRITE_EMPIRE_CON, out.x, out.y, col.a, col.r, col.g, col.b);
		else if (site->m_bDamaged)
			DrawRadarSprite(RADAR_SPRITE_EMPIRE_DAM, out.x, out.y, col.a, col.r, col.g, col.b);
		else
			DrawRadarSprite(RADAR_SPRITE_EMPIRE, out.x, out.y, col.a, col.r, col.g, col.b);
		// the health beside it: a red bar that is covered from above
		CSprite2d::DrawRect(CRect(out.x + 8.0f - 1.0f, out.y + -2.0f + 8.0f + 1.0f, out.x + 8.0f + ASPECT(3.0f) + 1.0f,
								out.y + -2.0f - 8.0f - 1.0f),
			CRGBA(0, 0, 0, 127), true);
		CSprite2d::DrawRect(
			CRect(out.x + 8.0f, out.y + -2.0f + 8.0f, out.x + 8.0f + ASPECT(3.0f), out.y + -2.0f - 8.0f),
			CRGBA(255, 0, 0, 180), true);
		float barX = out.x + 8.0f;
		CSprite2d::DrawRect(CRect(barX, out.y + -2.0f - 8.0f, barX + ASPECT(3.0f),
								out.y + -2.0f - 8.0f + (1.0f - site->GetHealth()) * 17.0f),
			CRGBA(70, 30, 30, 180), true);
		if (site->m_state == EMPIRE_SITE_UNDER_ATTACK)
			DrawAttackSprite(CVector2D(out), CRGBA(255, 255, 255, 255));
		if (info) {
			if (out.x >= cx - ASPECT(12.0f) && out.x <= cx + ASPECT(12.0f) && out.y >= cy - 12.0f &&
				out.y <= cy + 12.0f) {
				sel = i;
				selPos = CVector2D(out);
				selSize = site->m_size;
			}
		}
	}
	REPLAY(ReplayKey(0);)
	SetScissor(left, top, width, height);
	DrawBlips();
	if (sel < 0)
		return;

	// a frame around the building under the cursor and a box with what is known about it

	CRGBA frame(255, 139, 194, 180);
	CSprite2d::DrawRect(CRect(selPos.x - ASPECT(12.0f) - 4.0f, selPos.y - 12.0f - 4.0f, selPos.x - ASPECT(12.0f),
							selPos.y - 12.0f + 4.0f),
		frame, true);
	CSprite2d::DrawRect(CRect(selPos.x + ASPECT(12.0f) + 4.0f, selPos.y - 12.0f - 4.0f, selPos.x + ASPECT(12.0f),
							selPos.y - 12.0f + 4.0f),
		frame, true);
	CSprite2d::DrawRect(CRect(selPos.x - ASPECT(12.0f) - 4.0f, selPos.y + 12.0f + 4.0f, selPos.x - ASPECT(12.0f),
							selPos.y + 12.0f - 4.0f),
		frame, true);
	CSprite2d::DrawRect(CRect(selPos.x + ASPECT(12.0f) + 4.0f, selPos.y + 12.0f + 4.0f, selPos.x + ASPECT(12.0f),
							selPos.y + 12.0f - 4.0f),
		frame, true);
	CSprite2d::DrawRect(CRect(selPos.x - ASPECT(12.0f), selPos.y - 12.0f - 4.0f,
							selPos.x - ASPECT(12.0f) + ASPECT(4.0f), selPos.y - 12.0f),
		frame, true);
	CSprite2d::DrawRect(CRect(selPos.x + ASPECT(12.0f), selPos.y - 12.0f - 4.0f,
							selPos.x + ASPECT(12.0f) - ASPECT(4.0f), selPos.y - 12.0f),
		frame, true);
	CSprite2d::DrawRect(CRect(selPos.x - ASPECT(12.0f), selPos.y + 12.0f + 4.0f,
							selPos.x - ASPECT(12.0f) + ASPECT(4.0f), selPos.y + 12.0f),
		frame, true);
	CSprite2d::DrawRect(CRect(selPos.x + ASPECT(12.0f), selPos.y + 12.0f + 4.0f,
							selPos.x + ASPECT(12.0f) - ASPECT(4.0f), selPos.y + 12.0f),
		frame, true);
	cy -= height / 2;
	cx -= width / 2;
	frame = CRGBA(100, 100, 100, 190);
	CVector2D p0, p1, tip, text;
	p0.x = width / 2 + 40;
	p1.x = width / 2 + 230;
	tip.x = selPos.x + ASPECT(12.0f) + 4.0f;
	text.x = p0.x;
	if (cx > 0.0f && cy > 0.0f) {
		p0.y = height / 2 - 40;
		p1.y = height / 2 - 109;
		tip.y = selPos.y - 12.0f - 4.0f;
		text.y = p1.y;
	} else {
		p0.y = height / 2 + 40;
		p1.y = height / 2 + 109;
		tip.y = selPos.y + 12.0f + 4.0f;
		text.y = p0.y;
	}
	CSprite2d::DrawRect(CRect(p0.x, p0.y, p1.x, p1.y), frame, true);
	if (cx < 0.0f && cy > 0.0f)
		CSprite2d::Draw2DPolygon(tip.x, tip.y, p0.x, p0.y, p0.x, p1.y, p0.x, p1.y, frame);
	else
		CSprite2d::Draw2DPolygon(tip.x, tip.y, p1.x, p0.y, p0.x, p0.y, p0.x, p0.y, frame);

	CFont::SetFontStyle(FONT_STANDARD);
	CFont::Reset();
	CFont::SetScale(textScale);
	CFont::SetColour(cColour(colour.r, colour.b, colour.g, colour.a));
	uint8 gang = cEmpireManager::Instance()->m_gang[cEmpireManager::Instance()->GetSite(sel)->m_owner];
	int32 business = cEmpireManager::Instance()->GetSite(sel)->m_business;
	bool none = cEmpireManager::Instance()->GetSite(sel)->m_state == EMPIRE_SITE_NO_BUSINESS;
	char ownerKey[16], typeKey[16], sizeKey[16];
	if (gang >= 10) {
		sprintf(ownerKey, "PROPST2");
		sprintf(typeKey, "PR_NONE");
	} else {
		if (gang >= 9)
			sprintf(ownerKey, "PR_GA%d", gang + 1);
		else
			sprintf(ownerKey, "PR_GAN%d", gang + 1);
		sprintf(typeKey, "PROP_T%d", business + 1);
	}
	sprintf(sizeKey, "PROP_S%d", selSize);
	CFont::PrintString(TheText.Get("E_OWNER"), (int32)text.x + 10, (int32)text.y + 5);
	CFont::PrintString(TheText.Get(ownerKey), (int32)text.x + 90, (int32)text.y + 5);
	CFont::PrintString(TheText.Get("PROP_SI"), (int32)text.x + 10, (int32)text.y + 20);
	if (none)
		CFont::PrintString(TheText.Get("PR_NONE"), (int32)text.x + 90, (int32)text.y + 20);
	else
		CFont::PrintString(TheText.Get(sizeKey), (int32)text.x + 90, (int32)text.y + 20);
	CFont::PrintString(TheText.Get("E_BUSIN"), (int32)text.x + 10, (int32)text.y + 35);
	if (none)
		CFont::PrintString(TheText.Get("PR_NONE"), (int32)text.x + 90, (int32)text.y + 35);
	else
		CFont::PrintString(TheText.Get(typeKey), (int32)text.x + 90, (int32)text.y + 35);
	SetScissor(left, top, width, height);
}
// Two halves of a flash that grows, left and right of the building
void
CRadar::DrawAttackSprite(const CVector2D &pos, CRGBA colour)
{
	uint32 time;
	if (m_bMenuMap)
		time = CTimer::GetTimeInMillisecondsPauseMode();
	else
		time = CTimer::GetTimeInMilliseconds();
	uint8 icon = ((time & 511) >> 7) + 31;
	if (icon >= 32) {
		pRadarSprites[icon]->Draw(CRect(pos.x - 4.0f - 8.0f, pos.y - 8.0f, pos.x - 4.0f, pos.y + 8.0f), colour, 0.0f,
			0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f);
		pRadarSprites[icon]->Draw(CRect(pos.x + 4.0f, pos.y - 8.0f, pos.x + 4.0f + 8.0f, pos.y + 8.0f), colour, 1.0f,
			0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f);
	}
}
void
CRadar::DrawBlipsAroundSight(float radius)
{
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)FALSE);
	RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)FALSE);
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
	for (int32 i = 0; i < NUMRADARBLIPS; i++) {
		sRadarTrace *trace = &ms_RadarTrace[i];
		if (!trace->m_flags.m_bInUse)
			continue;
		if (trace->m_eBlipType == BLIP_NONE || trace->m_flags.m_eBlipDisplay == BLIP_DISPLAY_NEITHER)
			continue;
		CVector pos;
		bool havePos = false;
		if (trace->m_eBlipType == BLIP_CHAR) {
			CPed *ped = CPools::GetPedPool()->GetAt(trace->m_nEntityHandle);
			if (ped) {
				if (ped->InVehicle())
					pos = ped->m_pMyVehicle->GetPosition();
				else
					pos = ped->GetPosition();
				havePos = true;
			}
		} else if (trace->m_eBlipType == BLIP_CAR) {
			CVehicle *vehicle = CPools::GetVehiclePool()->GetAt(trace->m_nEntityHandle);
			if (vehicle) {
				pos = vehicle->GetPosition();
				havePos = true;
			}
		}
		if (!havePos)
			continue;
		CVector forward = TheCamera.GetForward();
		if (-DotProduct(forward, TheCamera.GetPosition()) > -DotProduct(forward, pos)) { // in front of the camera
			RslRenderStateSet(rslRENDERSTATETEXTURERASTER, RslTextureGetRaster(gpCrossHairTex));
			CVector out;
			float w = 0.0f, h = 0.0f;
			CSprite::CalcScreenCoors(pos, &out, &w, &h, true);
			out.z = 0.0f;
			CVector centre(320.0f, 224.0f, 0.0f);
			out -= centre;
			float fade = out.Magnitude();
			float dist = fade;
			if (fade > radius) {
				out.Normalise();
				float angle = acosf(DotProduct(out, CVector(-1.0f, 0.0f, 0.0f))) + PI;
				if (out.y < 0.0f)
					angle = -angle;
				out *= radius;
				out += centre;
				out.z = 12.0f;
				uint32 alpha = 255;
				//! FAKE: not used, but the variable is set again here: the original keeps dist apart from it
				fade = 1.0f;
				if (dist > 300.0f)
					alpha = 128;
				else if (dist > radius + 100.0f) {
					fade = dist - (radius + 100.0f);
					fade = 1.0f - fade / (300.0f - (radius + 100.0f));
					alpha = fade * 127.0f + 128.0f;
				}
				CRGBA color(GetRadarTraceColour(trace->m_nColor, trace->m_flags.m_bDim));
				CSprite::RenderOneXLUSprite_Rotate_Aspect(out.x, out.y, out.z, 8.0f, 8.0f, color.r, color.g, color.b,
					alpha, 1.0f / out.z, angle, alpha, false);
			}
		}
	}
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)FALSE);
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)TRUE);
	RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)TRUE);
}

// Data that is declared elsewhere; values from the original executable
const RslRGBA gCylinderMarkerColour = { 237, 130, 180, 255 }; // 0x49A808
const RslRGBA gCarBlipMarkerColour = { 255, 72, 77, 255 }; // 0x49A810
const RslRGBA gCarBlipMarkerColour2 = { 72, 77, 255, 255 }; // 0x49A818
const RslRGBA gObjectBlipMarkerColour = { 128, 255, 128, 255 }; // 0x49A820
