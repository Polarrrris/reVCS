// CCutsceneMgr. The part that stays in memory in LCS is CutsceneMgr.cpp, the rest CutsceneMgr_overlay.cpp.
// In VCS one object (as CHud and CRadar): CCutsceneMgr::Instance()->X(). The lists of a cutscene are in a block of
// their own that exists only while one is loaded
#pragma once
#include "vector.h"
#include "singleton.h"
#include "animation.h"
class CObject;
class CEntity;
class CCutsceneObject;
class CDirectory;
enum { CUTSCENENAMESIZE = 8 };
enum { CUTSCENE_NOT_LOADED, CUTSCENE_LOADING, CUTSCENE_LOADED }; // names ours
// m_cutscenePlayStatus: counted up from 1 to 4 by Update, then 0. Names ours
enum { CUTSCENE_PLAY_NONE, CUTSCENE_PLAY_START };

struct CCutsceneData { // 0x2360, name ours
	enum { NUMCUTSCENEOBJECTS = 50 };
	struct TextOutput {
		char key[8];
	}; // names of the structures ours
	struct AttachInfo {
		int32 m_attachTo;
		int32 m_object;
		int32 m_bone;
	};
	struct HideInfo {
		float x, y, z;
		char name[32];
	}; // 0x2C
	// 0x70
	struct ParticleEffectInfo {
		char name[32];
		int32 unk_20;
		int32 unk_24[3];
		char name2[32];
		float unk_50[6];
		int32 unk_68, unk_6C;
	};
	int32 m_bAnimOnly[NUMCUTSCENEOBJECTS];   // 0x0, name ours: a further animation of the object before
	char m_cLoadObjectName[NUMCUTSCENEOBJECTS][32];  // 0xC8
	char m_cLoadAnimName[NUMCUTSCENEOBJECTS][32];  // 0x708
	int32 m_iModelIndex[NUMCUTSCENEOBJECTS];  // 0xD48
	TextOutput m_cTextOutput[64];    // 0xE10
	uint32 m_iTextStartTime[64];    // 0x1010
	int32 m_iTextDuration[64];    // 0x1110
	HideInfo m_hideInfo[50];    // 0x1210
	CEntity *m_pHiddenEntities[50];    // 0x1AA8
	ParticleEffectInfo m_particleEffects[8];  // 0x1B70
	CCutsceneObject *m_pCutsceneObjects[NUMCUTSCENEOBJECTS]; // 0x1EF0
	char m_aUncompressedCutsceneAnims[8][32];  // 0x1FB8
	AttachInfo m_attachInfo[50];    // 0x20B8
	int32 m_savedWeaponIDs[10]; // 0x2310, the weapons that the player had before the cutscene; names after Vice City
	int32 m_savedWeaponAmmo[10]; // 0x2338
};

class CCutsceneMgr : public base::cSingleton<CCutsceneMgr> {
public: // 0xC0, pointer 48F820, CreateInstance 472CF8
	char m_cutsceneName[CUTSCENENAMESIZE]; // 0xC
	bool m_bUnk14; // 0x14, only cleared
	bool m_animLoaded; // 0x18
	bool m_running; // 0x1C
	bool m_cutsceneProcessing; // 0x20
	bool m_useLodMultiplier; // 0x24
	bool m_useCutsceneShadows; // 0x28
	bool m_wasCutsceneSkipped; // 0x2C
	int32 m_cutscenePlayStatus; // 0x30
	int32 m_cutsceneLoadStatus; // 0x34
	float m_cutsceneTimer; // 0x38
	CAnimBlendAssocGroup m_cutsceneAssociations; // 0x3C
	CDirectory *m_pCutsceneDir; // 0x50
	int32 m_numLoadObjectNames; // 0x54
	int32 m_numTextOutput; // 0x58
	int32 m_currTextOutput; // 0x5C
	int32 m_iNumHiddenEntities; // 0x60
	int32 m_numParticleEffects; // 0x64, name ours
	int32 m_numCutsceneObjs; // 0x68
	CVector m_cutsceneOffset; // 0x70
	int32 m_numUncompressedCutsceneAnims; // 0x80
	int32 m_numAttachedObjects; // 0x84, name ours
	int32 m_iSavedExtraColour; // 0x88, name ours
	bool m_bSavedExtraColourOn; // 0x8C, name ours
	float m_fSavedPedDensity; // 0x90, names ours
	float m_fSavedCarDensity; // 0x94
	int32 m_iSkipFadeTime; // 0x98, name ours
	bool m_bSkipping; // 0x9C, name ours
	int32 m_numSavedWeapons; // 0xA0
	int32 unk_A4[2];
	bool m_bReloadEverything; // 0xAC, name ours: set by DeleteEverything
	bool m_bWeaponsSaved; // 0xB0, name ours
	bool m_loaded; // 0xB4: the camera data
	bool m_bFadeStarted; // 0xB8, name ours
	CCutsceneData *m_pData; // 0xBC, name ours

	CCutsceneMgr();
	virtual ~CCutsceneMgr();

	void DisableCutsceneShadows() { m_useCutsceneShadows = false; }
	void StartCutsceneProcessing() { m_cutsceneProcessing = true; }
	bool IsRunning() { return m_running; }
	bool HasLoaded() { return m_cutsceneLoadStatus == CUTSCENE_LOADED; }
	bool IsCutsceneProcessing() { return m_cutsceneProcessing; }
	bool WasCutsceneSkipped() { return m_wasCutsceneSkipped; }
	bool UseLodMultiplier() { return m_useLodMultiplier; }
	char *GetCutsceneName() { return m_cutsceneName; }
	void SetCutsceneOffset(const CVector &vec) { m_cutsceneOffset = vec; }

	void Initialise(void *dir);
	void LoadAnimationUncompressed(const char *name);
	void LoadCutsceneData(const char *name);
	void DeleteCutsceneData();
	void DeleteEverything(); // 0x2801F8, name ours: makes room for the cutscene
	void LoadEverythingBecauseCutsceneDeletedAllOfIt();
	void Update();
	bool IsCutsceneSkipButtonBeingPressed();
	CCutsceneObject *GetObject(int32 id); // 0x2804B0
	CCutsceneObject *GetCutsceneObject(int32 id) { return GetObject(id); } // name of LCS
	static bool GetRunning() { return Instance()->m_running; } // these two for files that use them so (group world)
	static bool GetProcessing() { return Instance()->m_cutsceneProcessing; }
	void DrawLetterbox(); // 0x2804C8, name ours

	void LoadCutsceneData_overlay(const char *name);
	void LoadCutsceneData_preload();
	void LoadCutsceneData_loading();
	void LoadCutsceneData_postload(); // the tables give it a bool, no caller passes one
	void HideRequestedObjects();
	void DeleteCutsceneData_overlay();
	CCutsceneObject *CreateCutsceneObject(int32 modelId);
	void SetCutsceneAnim(const char *animName, CObject *object);
	void AttachObjectToBone(CObject *object, CObject *attachTo, int32 bone);
	void StartCutscene();
	bool SetupCutsceneToStart();
	void Update_overlay();
	void FinishCutscene();
	uint32 GetCutsceneTimeInMilleseconds();
	bool HasCutsceneFinished();
};
