// CutsceneMgr.cpp: the part of CCutsceneMgr that is always in memory in LCS
#include "formats.h"
#include "tinyxml.h"
#include "cutscenemgr.h"
#include "camera.h"
#include "colstore.h"
#include "game.h"
#include "heap.h"
#include "ped.h"
#include "playerinfo.h"
#include "preferences.h"
#include "radar.h"
#include "sprite2d.h"
#include "streaming.h"
#include "weapon.h"
#include "world.h"

// 0x280028
CCutsceneMgr::CCutsceneMgr()
	: m_bUnk14(false), m_animLoaded(false), m_running(false), m_cutsceneProcessing(false), m_useLodMultiplier(false),
	  m_useCutsceneShadows(true), m_wasCutsceneSkipped(false), m_cutscenePlayStatus(CUTSCENE_PLAY_NONE),
	  m_cutsceneLoadStatus(CUTSCENE_NOT_LOADED)
{
	m_numLoadObjectNames = 0;
	m_numTextOutput = 0;
	m_currTextOutput = 0;
	m_iNumHiddenEntities = 0;
	m_numParticleEffects = 0;
	m_numCutsceneObjs = 0;
	m_numUncompressedCutsceneAnims = 0;
	m_iSavedExtraColour = 0;
	m_bSavedExtraColourOn = false;
	m_iSkipFadeTime = 0;
	m_bSkipping = false;
	m_bWeaponsSaved = false;
	m_loaded = false;
	m_pData = nil;
}

// 0x2800B8
CCutsceneMgr::~CCutsceneMgr() {}

// 0x280138
void
CCutsceneMgr::Initialise(void *dir)
{
	m_pCutsceneDir = (CDirectory *)dir;
	m_running = false;
	m_animLoaded = false;
	m_cutsceneProcessing = false;
	m_useLodMultiplier = false;
	m_wasCutsceneSkipped = false;
	m_bUnk14 = false;
	m_bReloadEverything = false;
	m_cutsceneLoadStatus = CUTSCENE_NOT_LOADED;
}

// 0x280160
void
CCutsceneMgr::LoadAnimationUncompressed(const char *name)
{
	strcpy(m_pData->m_aUncompressedCutsceneAnims[m_numUncompressedCutsceneAnims], name);
	m_numUncompressedCutsceneAnims++;
	m_pData->m_aUncompressedCutsceneAnims[m_numUncompressedCutsceneAnims][0] = '\0';
}

// 0x2801B8
void
CCutsceneMgr::LoadCutsceneData(const char *name)
{
	LoadCutsceneData_overlay(name);
}

// 0x2801D8
void
CCutsceneMgr::DeleteCutsceneData()
{
	DeleteCutsceneData_overlay();
}

// 0x2801F8
void
CCutsceneMgr::DeleteEverything()
{
	if (m_bReloadEverything)
		return;
	cSmallHeap::msInstance.GetFreeMemory();
	CWorld::ClearExcitingStuffFromArea(FindPlayerCoors(), 4000.0f, true);
	CColStore::RemoveAllCollision();
	CRadar::Instance()->RemoveRadarSections();
	CPlayerPed *player = FindPlayerPed();
	player->RemoveWeaponAnims(0, -1000.0f);
	m_numSavedWeapons = 0;
	for (int32 i = 0; i < TOTAL_WEAPON_SLOTS; i++) {
		CWeapon *weapon = &player->m_weapons[i];
		if (weapon->m_eWeaponType != WEAPONTYPE_UNARMED) {
			m_pData->m_savedWeaponIDs[m_numSavedWeapons] = weapon->m_eWeaponType;
			m_pData->m_savedWeaponAmmo[m_numSavedWeapons] = weapon->m_nAmmoTotal;
			m_numSavedWeapons++;
		}
	}
	player->ClearWeapons();
	m_bReloadEverything = true;
}

// 0x280308
void
CCutsceneMgr::LoadEverythingBecauseCutsceneDeletedAllOfIt()
{
	m_bReloadEverything = false;
	CPlayerPed *player = FindPlayerPed();
	for (int32 i = 0; i < m_numSavedWeapons; i++) {
		int32 model = CWeaponInfo::GetWeaponInfo((eWeaponType)m_pData->m_savedWeaponIDs[i])->m_nModelId;
		CStreaming::GetModelFlags(model);
		CStreaming::RequestModel(model, STREAMFLAGS_DONT_REMOVE, "Weapon");
		if (CWeaponInfo::GetWeaponInfo((eWeaponType)m_pData->m_savedWeaponIDs[i])->m_nModel2Id != -1)
			CStreaming::RequestModel(CWeaponInfo::GetWeaponInfo((eWeaponType)m_pData->m_savedWeaponIDs[i])->m_nModel2Id,
				STREAMFLAGS_DONT_REMOVE, "Weapon");
	}
	CStreaming::LoadAllRequestedModels(false);
	for (int32 i = 0; i < m_numSavedWeapons; i++)
		player->GiveWeapon((eWeaponType)m_pData->m_savedWeaponIDs[i], m_pData->m_savedWeaponAmmo[i], true);
	m_numSavedWeapons = 0;
}

// 0x280450
void
CCutsceneMgr::Update()
{
	if (m_cutsceneLoadStatus != CUTSCENE_NOT_LOADED)
		Update_overlay();
}

// 0x280478
bool
CCutsceneMgr::IsCutsceneSkipButtonBeingPressed()
{
	return CPad::GetPad(0)->GetCrossJustDown_();
}

// 0x2804B0
CCutsceneObject *
CCutsceneMgr::GetObject(int32 id)
{
	return m_pData->m_pCutsceneObjects[id];
}

// 0x2804C8
void
CCutsceneMgr::DrawLetterbox()
{
	if (m_cutsceneLoadStatus == CUTSCENE_NOT_LOADED || cPreferences::Instance()->GetWidescreen())
		return;
	CSprite2d::DrawRect(CRect(0.0f, 34.0f, 480.0f, 0.0f), CRGBA(0, 0, 0, 255), true);
	CSprite2d::DrawRect(CRect(0.0f, 272.0f, 480.0f, 238.0f), CRGBA(0, 0, 0, 255), true);
}
