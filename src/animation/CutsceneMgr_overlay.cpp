// CCutsceneMgr, the part that is needed only around a cutscene: loading, playing and removing it. The rest is
// CutsceneMgr.cpp
#define ISLOWER_FUNCTION
#include "cutscenemgr.h"
#include "formats.h"
#include "tinyxml.h"
#include "animation.h"
#include "animblend.h"
#include "camera.h"
#include "carctrl.h"
#include "dmaudio.h"
#include "entityext.h"
#include "filemgr.h"
#include "game.h"
#include "general.h"
#include "chunk.h"
#include "heap.h"
#include "hud.h"
#include "messages.h"
#include "modelinfo.h"
#include "object.h"
#include "ped.h"
#include "playerinfo.h"
#include "population.h"
#include "rubbish.h"
#include "streaming.h"
#include "text.h"
#include "timecycle.h"
#include "timer.h"
#include "weapon.h"
#include "world.h"
#ifdef LCS_64
#include "../rw/DiscObjects.h"
#endif

enum { MI_CUTOBJ01 = 380, NUM_CUTSCENE_MODELS = 10 }; // second name ours
inline bool
IsCutsceneModel(int32 id)
{
	return (uint32)(id - MI_CUTOBJ01) < NUM_CUTSCENE_MODELS;
} // name ours

// 4e63d0, 10 models (TempColModels.cpp). The code has the address of model 0 (4dd550)
class CTempColModels {
public:
	static CColModel ms_colModelCutObj[];
};
// in this form the subtraction goes into the address, as in the original
#define CUTOBJ_COLMODEL(id) (CTempColModels::ms_colModelCutObj - MI_CUTOBJ01)[id]
extern char gString[];
// 145d88, name ours; 145e90 is the same with the key of the name
AnimBlendNodeData *RslAnimBlendElementGroupFindNodeByName(RslElementGroup *group, const char *name);

struct CutsceneMusic {
	const char *name;
	int32 track;
}; // names ours
static const CutsceneMusic gCutsceneMusic[] = { // 48a788
	{ "INTRO", 53 }, { "JERA1", 54 }, { "JERA2", 55 }, { "JERA3", 56 }, { "PHILA1", 57 }, { "PHILA2", 58 },
	{ "PHILA3", 59 }, { "PHILA4", 60 }, { "MARA1", 61 }, { "MARA2", 62 }, { "MARA3", 63 }, { "MARA4", 64 },
	{ "MARA5", 65 }, { "LOUA1", 66 }, { "LOUA2", 67 }, { "LOUA3", 68 }, { "LANB1", 69 }, { "LANB2", 70 },
	{ "LANB4", 71 }, { "LANB5", 72 }, { "LANB6", 73 }, { "UMBB1", 74 }, { "UMBB2", 75 }, { "UMBB3", 76 },
	{ "UMBB4", 77 }, { "BRYB1", 78 }, { "BRYB2", 79 }, { "BRYB4", 80 }, { "LANC1", 81 }, { "LANC2", 82 },
	{ "LANC3", 83 }, { "LANC4", 84 }, { "LANC5", 85 }, { "LANC6", 86 }, { "LANC7", 87 }, { "LANC8", 88 },
	{ "LANC11A", 89 }, { "LANC11B", 90 }, { "RENIC1", 91 }, { "RENIC2", 92 }, { "RENIC3", 93 }, { "RENIC4", 94 },
	{ "RENIC5", 95 }, { "RENIC6", 96 }, { "RENIC7", 97 }, { "MENC1", 98 }, { "MENC2", 99 }, { "MENC3", 100 },
	{ "MENC5", 101 }, { "MENC6", 102 }, { "DIAC1", 103 }, { "DIAC2", 104 }, { "DIAC3", 105 }, { "DIAC4", 106 },
	{ "DIAC5", 107 }, { "DIAC5B", 108 }, { nil, 0 }
};

// 0x426088
int32
FindCutsceneAudioTrackId(const char *name)
{
	for (const CutsceneMusic *music = gCutsceneMusic; music->name; music++) {
		if (!CGeneral::faststricmp(name, music->name)) {
			return music->track;
		}
	}
	return -1;
}

// 0x426188: copies the next line that is not empty and returns the position behind it, nil at the end
char *
ReadCutsceneLine(char *src, char *dst, int32 size)
{
	while (*src == '\n' || *src == '\r')
		src++;
	if (*src == '\0')
		return nil;
	while (*src != '\n' && *src != '\r' && *src != '\0')
		*dst++ = *src++;
	*dst = '\0';
	return src;
}

#define CUTSCENE_IMAGE "RUNDATA\\%s\\MOCAP%s.IMG"
extern const char gLevelName[]; // 4b8038, "PS2", name ours: also used by CStreaming
enum {
	SECTION_NONE,
	SECTION_INFO,
	SECTION_MODEL,
	SECTION_TEXT,
	SECTION_UNCOMPRESS,
	SECTION_ATTACH,
	SECTION_REMOVE,
	SECTION_PEFFECT,
	SECTION_EXTRACOL
};

//! MAYBE: this helper and the next one are ours, whether the original had them is not known
static inline void
SetCutsceneModelIndex(CCutsceneMgr *mgr, int32 value)
{
	mgr->m_pData->m_iModelIndex[mgr->m_numLoadObjectNames] = value;
}

static inline void
SetCutsceneAnimOnly(CCutsceneMgr *mgr, bool value)
{
	mgr->m_pData->m_bAnimOnly[mgr->m_numLoadObjectNames] = value;
}

// 0x426220
void
CCutsceneMgr::LoadCutsceneData_preload()
{
	char line[1024];
	uint32 offset, size;
	char *p;
	int32 numSpecialModels = 0;
	char *buffer;
	int32 i;

	m_pData = new CCutsceneData;
	DeleteEverything();

	if (CGeneral::faststricmp(m_cutsceneName, "finale")) {
		DMAudio.ChangeMusicMode(2);
		int32 track = FindCutsceneAudioTrackId(m_cutsceneName);
		if (track != -1)
			DMAudio.PreloadCutSceneMusic(track);
	}

	for (i = MI_CUTOBJ01; i < MI_CUTOBJ01 + NUM_CUTSCENE_MODELS; i++) {
		if (CModelInfo::GetModelInfo(i)->GetNumRefs() <= 0) {
			if (CStreaming::HasModelLoaded(i))
				CStreaming::RemoveModel(i);
			CModelInfo::GetModelInfo(i)->SetModelName("&*%");
		}
	}

	m_iSavedExtraColour = pTimeCycle->m_ExtraColour;
	m_bSavedExtraColourOn = pTimeCycle->m_bExtraColourOn != 0;
	m_fSavedPedDensity = CPopulation::PedDensityMultiplier;
	m_fSavedCarDensity = CCarCtrl::CarDensityMultiplier;
	m_cutsceneOffset = CVector(0.0f, 0.0f, 0.0f);
	m_numTextOutput = 0;
	m_currTextOutput = 0;
	m_numLoadObjectNames = 0;
	m_numUncompressedCutsceneAnims = 0;
	m_numAttachedObjects = 0;
	m_iNumHiddenEntities = 0;
	m_numParticleEffects = 0;
	m_bFadeStarted = false;
	for (i = 0; i < 8; i++)
		m_pData->m_aUncompressedCutsceneAnims[i][0] = '\0';
	for (i = 0; i < CCutsceneData::NUMCUTSCENEOBJECTS; i++)
		m_pData->m_iModelIndex[i] = 0;

	CRubbish::SetVisibility(false);
	CPlayerPed *player = FindPlayerPed();
	CPlayerInfo *info = &CWorld::Players[CWorld::PlayerInFocus];
	player->m_Wanted.ClearQdCrimes();
	player->bIsVisible = false;
	player->m_fCurrentStamina = player->m_fMaxStamina;
	CPad::GetPad(0)->SetDisablePlayerControls(PLAYERCONTROL_CUTSCENE);
	info->MakePlayerSafe(true);

	sprintf(gString, "%s.CUT", m_cutsceneName);
	if (m_pCutsceneDir->FindItem(gString, offset, size) < 0) {
		LoadCutsceneData_postload();
		return;
	}

	bool extraColourSet = false;
	int32 section = SECTION_NONE;
	offset <<= 11;
	size <<= 11;
	buffer = new char[size];
	p = buffer;
	sprintf(gString, CUTSCENE_IMAGE, gLevelName, gLevelName);
	RslStream *stream = RslStreamOpen(rslSTREAMFILENAME, rslSTREAMREAD, gString);
	RslStreamSkip(stream, offset);
	RslStreamRead(stream, buffer, size);
	{
		base::cRelocatableChunk chunk('cut');
		p = (char *)chunk.Load(buffer);
	}
	RslStreamClose(stream, nil);

	while ((p = ReadCutsceneLine(p, line, sizeof(line))) != nil) {
		if (!CGeneral::faststrcmp(line, "end"))
			section = SECTION_NONE;
		else
			switch (section) {
			case SECTION_NONE:
				if (!CGeneral::faststrcmp(line, "info"))
					section = SECTION_INFO;
				if (!CGeneral::faststrcmp(line, "model"))
					section = SECTION_MODEL;
				if (!CGeneral::faststrcmp(line, "text"))
					section = SECTION_TEXT;
				if (!CGeneral::faststrcmp(line, "uncompress"))
					section = SECTION_UNCOMPRESS;
				if (!CGeneral::faststrcmp(line, "attach"))
					section = SECTION_ATTACH;
				if (!CGeneral::faststrcmp(line, "remove"))
					section = SECTION_REMOVE;
				if (!CGeneral::faststrcmp(line, "peffect"))
					section = SECTION_PEFFECT;
				if (!CGeneral::faststrcmp(line, "extracol"))
					section = SECTION_EXTRACOL;
				break;
			case SECTION_EXTRACOL:
				if (!extraColourSet) {
					int32 colour;
					sscanf(line, "%d", &colour);
					if (colour != 0) {
						colour--;
						pTimeCycle->StartExtraColour(colour, false);
						extraColourSet = true;
					}
				}
				break;
			case SECTION_INFO:
				if (!CGeneral::faststrncmp(line, "offset", 6)) {
					float x, y, z;
					sscanf(line + 7, "%f %f %f", &x, &y, &z);
					FindPlayerPed()->InVehicle();
					m_cutsceneOffset = CVector(x, y, z);
				}
				break;
			case SECTION_MODEL: {
				int32 id;
				char objectName[32], animName[32];
				bool first = true;
				sscanf(strtok(line, " ,"), "%d", &id);
				char *token = strtok(nil, " ,");
				strcpy(objectName, token);
				token = strtok(nil, " ,");
				strlwr(objectName);
				while (token) {
					animName[0] = '\0';
					strcpy(animName, token);
					strlwr(animName);
					strcpy(m_pData->m_cLoadObjectName[m_numLoadObjectNames], objectName);
					strcpy(m_pData->m_cLoadAnimName[m_numLoadObjectNames], animName);
					if (first) {
						first = false;
						SetCutsceneModelIndex(this, 2);
						SetCutsceneAnimOnly(this, false);
					} else {
						SetCutsceneAnimOnly(this, true);
						SetCutsceneModelIndex(this, 3);
					}
					m_numLoadObjectNames++;
					token = strtok(nil, " ,");
				}
				break;
			}
			case SECTION_TEXT: {
				int32 start, end;
				char key[16];
				sscanf(line, "%d %d %s", &start, &end, key);
				for (uint8 i = 0; i < strlen(key); i++)
					if (key[i] >= 'a' && key[i] <= 'z')
						key[i] -= 'a' - 'A';
				strcpy(m_pData->m_cTextOutput[m_numTextOutput].key, key);
				m_pData->m_iTextStartTime[m_numTextOutput] = start;
				m_pData->m_iTextDuration[m_numTextOutput] = end - start;
				m_numTextOutput++;
				break;
			}
			case SECTION_UNCOMPRESS: LoadAnimationUncompressed(strtok(line, " ,")); break;
			case SECTION_ATTACH: {
				int32 attachTo, object, bone;
				sscanf(line, "%d %d %d", &attachTo, &object, &bone);
				m_pData->m_attachInfo[m_numAttachedObjects].m_attachTo = attachTo;
				m_pData->m_attachInfo[m_numAttachedObjects].m_object = object;
				m_pData->m_attachInfo[m_numAttachedObjects].m_bone = bone;
				m_numAttachedObjects++;
				break;
			}
			case SECTION_REMOVE: {
				float x, y, z;
				char name[32];
				sscanf(line, "%f %f %f %s", &x, &y, &z, name);
				m_pData->m_hideInfo[m_iNumHiddenEntities].x = x;
				m_pData->m_hideInfo[m_iNumHiddenEntities].y = y;
				m_pData->m_hideInfo[m_iNumHiddenEntities].z = z;
				strcpy(m_pData->m_hideInfo[m_iNumHiddenEntities].name, name);
				m_iNumHiddenEntities++;
				break;
			}
			case SECTION_PEFFECT: {
				char name[32], name2[32];
				memset(name, 0, sizeof(name));
				memset(name2, 0, sizeof(name2));
				strncpy(name, strtok(line, ","), 31);
				int32 a = atoi(strtok(nil, ","));
				int32 b = atoi(strtok(nil, ","));
				int32 c = atoi(strtok(nil, ","));
				strncpy(name2, strtok(nil, ","), 31);
				float f1 = atof(strtok(nil, ","));
				float f2 = atof(strtok(nil, ","));
				float f3 = atof(strtok(nil, ","));
				float f4 = atof(strtok(nil, ","));
				float f5 = atof(strtok(nil, ","));
				float f6 = atof(strtok(nil, ","));
				m_pData->m_particleEffects[m_numParticleEffects].unk_20 = 0;
				m_pData->m_particleEffects[m_numParticleEffects].unk_24[0] = a;
				m_pData->m_particleEffects[m_numParticleEffects].unk_24[1] = b;
				m_pData->m_particleEffects[m_numParticleEffects].unk_24[2] = c;
				strcpy(m_pData->m_particleEffects[m_numParticleEffects].name2, name2);
				m_pData->m_particleEffects[m_numParticleEffects].unk_50[0] = f1;
				m_pData->m_particleEffects[m_numParticleEffects].unk_50[1] = f2;
				m_pData->m_particleEffects[m_numParticleEffects].unk_50[2] = f3;
				m_pData->m_particleEffects[m_numParticleEffects].unk_50[3] = f4;
				m_pData->m_particleEffects[m_numParticleEffects].unk_50[4] = f5;
				m_pData->m_particleEffects[m_numParticleEffects].unk_50[5] = f6;
				m_pData->m_particleEffects[m_numParticleEffects].unk_68 = 0;
				m_pData->m_particleEffects[m_numParticleEffects].unk_6C = 0;
				strcpy(m_pData->m_particleEffects[m_numParticleEffects].name, name);
				m_numParticleEffects++;
				break;
			}
			}
	}
	delete[] buffer;

	if (m_numLoadObjectNames == 0) {
		LoadCutsceneData_postload();
		return;
	}

	for (i = 0; i < m_numLoadObjectNames; i++) {
		if (strcasecmp(m_pData->m_cLoadObjectName[i], "csplay") == 0)
			m_pData->m_iModelIndex[i] = 1;
		else if (m_pData->m_iModelIndex[i] == 2) {
			int32 id;
			if (CModelInfo::GetModelInfo(m_pData->m_cLoadObjectName[i], &id)) {
				m_pData->m_iModelIndex[i] = id;
				CStreaming::RequestModel(m_pData->m_iModelIndex[i],
					STREAMFLAGS_SCRIPTOWNED | STREAMFLAGS_DEPENDENCY | STREAMFLAGS_PRIORITY, "Cutscene Object");
			} else {
				m_pData->m_iModelIndex[i] = MI_CUTOBJ01 + numSpecialModels;
				CStreaming::RequestSpecialModel(m_pData->m_iModelIndex[i], m_pData->m_cLoadObjectName[i],
					STREAMFLAGS_SCRIPTOWNED | STREAMFLAGS_DEPENDENCY | STREAMFLAGS_PRIORITY);
				numSpecialModels++;
				while (CStreaming::HasModelLoaded(MI_CUTOBJ01 + numSpecialModels))
					numSpecialModels++;
			}
		} else if (m_pData->m_iModelIndex[i] == 3)
			m_pData->m_iModelIndex[i] = m_pData->m_iModelIndex[i - 1];
	}
	CStreaming::LoadAllRequestedModels(false);
	m_cutsceneLoadStatus = CUTSCENE_LOADING;
}

// 0x427170
void
CCutsceneMgr::HideRequestedObjects()
{
	int32 num = m_iNumHiddenEntities;
	m_iNumHiddenEntities = 0;
	for (int32 i = 0; i < num; i++) {
		int32 id;
		if (CModelInfo::GetModelInfo(m_pData->m_hideInfo[i].name, &id)) {
			CEntity *objects[32];
			int16 numObjects;
			CWorld::FindObjectsOfTypeInRange(id,
				CVector(m_pData->m_hideInfo[i].x, m_pData->m_hideInfo[i].y, m_pData->m_hideInfo[i].z), 1.5f, true,
				&numObjects, 32, objects, true, false, false, true, true);
			for (int32 j = 0; j < numObjects; j++) {
				if (objects[j]->bIsVisible) {
					m_pData->m_pHiddenEntities[m_iNumHiddenEntities] = objects[j];
					if (m_pData->m_pHiddenEntities[m_iNumHiddenEntities])
						m_pData->m_pHiddenEntities[m_iNumHiddenEntities]->RegisterReference(
							&m_pData->m_pHiddenEntities[m_iNumHiddenEntities]);
					m_pData->m_pHiddenEntities[m_iNumHiddenEntities]->bIsVisible = false;
					m_iNumHiddenEntities++;
				}
			}
		}
	}
}

// 0x427318
void
CCutsceneMgr::LoadCutsceneData_postload()
{
	uint32 offset, size;

	CMessages::ClearThisBigPrintNow(0);
	CPopulation::PedDensityMultiplier = 0.0f;
	CCarCtrl::CarDensityMultiplier = 0.0f;
	CStreaming::Enable();

	sprintf(gString, CUTSCENE_IMAGE, gLevelName, gLevelName);
	RslStream *stream = RslStreamOpen(rslSTREAMFILENAME, rslSTREAMREAD, gString);
	sprintf(gString, "%s.ANIM", m_cutsceneName);
	if (m_pCutsceneDir->FindItem(gString, offset, size) >= 0) {
		CStreaming::MakeSpaceFor(size << 11);
		RslStreamSkip(stream, offset << 11);
	}
	//! @bug size has no value if there is no such file
	if (size != 0) {
		uint32 bytes = size << 11;
		CStreaming::MakeSpaceFor(bytes);
		void *buffer = cSmallHeap::msInstance.Allocate(bytes);
		RslStreamRead(stream, buffer, bytes);
		base::cRelocatableChunk chunk('anim');
#ifdef LCS_64
		void *data = (base::sChunkHeader *)cDiscObjects::CopyChunk(buffer) + 1;
#else
		void *data = chunk.Load(buffer);
#endif
		int32 block = CAnimManager::Instance()->GetAnimationBlockIndex(m_cutsceneName);
		CAnimManager::Instance()->LoadAnimBlock(block, data, buffer);
		cSmallHeap::msInstance.SetMovable(buffer, true);
		RslStreamClose(stream, nil);
		m_cutsceneAssociations.CreateAssociations(
			m_cutsceneName, m_pData->m_cLoadAnimName[0], m_pData->m_cLoadObjectName[0], 32);
		m_animLoaded = true;
	} else
		m_animLoaded = false; // the stream stays open

	sprintf(gString, CUTSCENE_IMAGE, gLevelName, gLevelName);
	uint32 file = CFileMgr::OpenFile(gString, "rb");
	sprintf(gString, "%s.CAM", m_cutsceneName);
	if (m_pCutsceneDir->FindItem(gString, offset, size) >= 0) {
		CFileMgr::Seek(file, offset << 11, 0);
		uint32 bytes = size << 11;
		CStreaming::MakeSpaceFor(bytes);
		char *buffer = (char *)cSmallHeap::msInstance.Allocate(bytes);
		CFileMgr::Read(file, buffer, bytes);
		base::cRelocatableChunk chunk('cam');
		CCamPathSplines *splines = (CCamPathSplines *)chunk.Load(buffer);
		TheCamera.LoadPathSplines(splines);
		cSmallHeap::msInstance.SetMovable(buffer, true);
		m_loaded = true;
	} else
		m_loaded = false;
	CFileMgr::CloseFile(file);

	m_cutsceneTimer = 0.0f;
	m_cutsceneLoadStatus = CUTSCENE_LOADED;
	FindPlayerPed()->m_Wanted.ClearQdCrimes();
}

// 0x427640
void
CCutsceneMgr::LoadCutsceneData_loading()
{
	int32 i;
	for (i = 0; i < m_numLoadObjectNames; i++)
		if (IsCutsceneModel(m_pData->m_iModelIndex[i]) && !CStreaming::HasModelLoaded(m_pData->m_iModelIndex[i]))
			return;

	LoadCutsceneData_postload();
	//! @bug no value if the first entry has only an animation
	CCutsceneObject *object PC_ONLY(= nil);
	for (i = 0; i < m_numLoadObjectNames; i++) {
		if (!m_pData->m_bAnimOnly[i])
			object = CreateCutsceneObject(m_pData->m_iModelIndex[i]);
		if (PC_ONLY(object &&) m_pData->m_cLoadAnimName[i][0] != '\0')
			SetCutsceneAnim(m_pData->m_cLoadAnimName[i], object);
	}
	for (i = 0; i < m_numAttachedObjects; i++)
		AttachObjectToBone(m_pData->m_pCutsceneObjects[m_pData->m_attachInfo[i].m_object],
			m_pData->m_pCutsceneObjects[m_pData->m_attachInfo[i].m_attachTo], m_pData->m_attachInfo[i].m_bone);
}

// 0x4277B8
void
CCutsceneMgr::LoadCutsceneData_overlay(const char *name)
{
	CTimer::Suspend();
	m_cutsceneProcessing = true;
	m_wasCutsceneSkipped = false;
	if (!m_bWeaponsSaved)
		CStreaming::RemoveCurrentZonesModels();
	strcpy(m_cutsceneName, name);
	LoadCutsceneData_preload();
	CTimer::Resume();
}

// 0x427820
void
CCutsceneMgr::DeleteCutsceneData_overlay()
{
	if (m_cutsceneLoadStatus == CUTSCENE_NOT_LOADED)
		return;

	CTimer::Suspend();
	CPopulation::PedDensityMultiplier = m_fSavedPedDensity;
	CCarCtrl::CarDensityMultiplier = m_fSavedCarDensity;
	if (m_bSavedExtraColourOn)
		pTimeCycle->StartExtraColour(m_iSavedExtraColour, false);
	else
		pTimeCycle->StopExtraColour(false);

	for (int32 i = 0; i < m_iNumHiddenEntities; i++) {
		if (m_pData->m_pHiddenEntities[i]) {
			m_pData->m_pHiddenEntities[i]->CleanUpOldReference(&m_pData->m_pHiddenEntities[i]);
			bool visible = true;
			m_pData->m_pHiddenEntities[i]->bIsVisible = visible;
		}
	}
	m_iNumHiddenEntities = 0;
	m_numParticleEffects = 0;
	CMessages::ClearMessages();
	CRubbish::SetVisibility(true);
	m_cutsceneProcessing = false;
	m_useLodMultiplier = false;
	m_useCutsceneShadows = false;

	for (--m_numCutsceneObjs; m_numCutsceneObjs != -1; --m_numCutsceneObjs) {
		CWorld::Remove(m_pData->m_pCutsceneObjects[m_numCutsceneObjs]);
		m_pData->m_pCutsceneObjects[m_numCutsceneObjs]->DeleteRslObject();
		delete m_pData->m_pCutsceneObjects[m_numCutsceneObjs];
		m_pData->m_pCutsceneObjects[m_numCutsceneObjs] = nil;
	}
	m_numCutsceneObjs = 0;

	m_cutsceneAssociations.DestroyAssociations();
	if (m_animLoaded) {
		int32 block = CAnimManager::Instance()->GetAnimationBlockIndex(m_cutsceneName);
		CAnimManager::Instance()->RemoveAnimBlock(block);
	}
	m_animLoaded = false;
	m_pData->m_aUncompressedCutsceneAnims[0][0] = '\0';
	m_numUncompressedCutsceneAnims = 0;

	if (m_loaded) {
		TheCamera.RestoreWithJumpCut();
		TheCamera.SetWideScreenOff();
		TheCamera.DeleteCutSceneCamDataMemory();
	}
	m_cutsceneLoadStatus = CUTSCENE_NOT_LOADED;
	m_running = false;
	CEntity *ped = FindPlayerPed();
	CPlayerInfo *info = &CWorld::Players[CWorld::PlayerInFocus];
	ped->bIsVisible = true;
	CPad::GetPad(0)->SetEnablePlayerControls(PLAYERCONTROL_CUTSCENE);
	info->MakePlayerSafe(false);

	if (CGeneral::faststricmp(m_cutsceneName, "finale")) {
		DMAudio.StopCutSceneMusic();
		DMAudio.ChangeMusicMode(1);
	}
	CStreaming::Enable();
	CWorld::bProcessCutsceneOnly = false;
	CPad::GetPad(0)->Clear(false);

	if (m_bWeaponsSaved) {
		CStreaming::LoadInitialPeds();
		CStreaming::LoadInitialWeapons();
		CStreaming::LoadInitialVehicles();
		m_bWeaponsSaved = false;
		CPlayerPed *player = FindPlayerPed();
		for (int32 i = 0; i < m_numSavedWeapons; i++) {
			int32 model = CWeaponInfo::GetWeaponInfo((eWeaponType)m_pData->m_savedWeaponIDs[i])->m_nModelId;
			uint8 flags = CStreaming::GetModelFlags(model);
			CStreaming::RequestModel(model, STREAMFLAGS_DONT_REMOVE);
			CStreaming::LoadAllRequestedModels(false);
			if (CWeaponInfo::GetWeaponInfo((eWeaponType)m_pData->m_savedWeaponIDs[i])->m_nModel2Id != -1) {
				CStreaming::RequestModel(
					CWeaponInfo::GetWeaponInfo((eWeaponType)m_pData->m_savedWeaponIDs[i])->m_nModel2Id, 0);
				CStreaming::LoadAllRequestedModels(false);
			}
			if (!(flags & STREAMFLAGS_DONT_REMOVE))
				CStreaming::SetModelIsDeletable(model);
			player->GiveWeapon((eWeaponType)m_pData->m_savedWeaponIDs[i], m_pData->m_savedWeaponAmmo[i], true);
		}
		m_numSavedWeapons = 0;
	}

	for (int32 i = 0; i < m_numLoadObjectNames; i++)
		CStreaming::SetMissionDoesntRequireModel(m_pData->m_iModelIndex[i]);
	if (m_pData) {
		LoadEverythingBecauseCutsceneDeletedAllOfIt();
		delete m_pData;
		m_pData = nil;
	}
	CStreaming::StreamZoneModels(FindPlayerCoors());
	CStreaming::LoadAllRequestedModels(false);
	CTimer::Resume();
}

// 0x427D50
RslElement *
CalculateBoundingSphereRadiusCB(RslElement *element, void *data)
{
	float radius = RslElementGetBoundingSphere(element)->radius;
	RslV3 centre = RslElementGetBoundingSphere(element)->center;
	RslNode *node = RslElementGetNode(element);
	while (RslNodeGetParent(node)) {
		RslV3TransformPoints(&centre, &centre, 1, RslNodeGetMatrix(node));
		node = RslNodeGetParent(node);
	}
	radius += Sqrt(centre.x * centre.x + centre.y * centre.y + centre.z * centre.z);
	if (*(float *)data < radius)
		*(float *)data = radius;
	return element;
}

// 0x427E38
void
UpdateCutsceneObjectBoundingBox(RslElementGroup *group, int32 modelId)
{
	float radius = CTempColModels::ms_colModelCutObj[modelId - MI_CUTOBJ01].GetBoundSphere().radius;
	float limit = radius;
	RslElementGroupForAllElements(group, CalculateBoundingSphereRadiusCB, &radius);
	if (limit < 20.0f)
		limit = 20.0f;
	if (radius > limit) {
		radius = limit;
	}
	CTempColModels::ms_colModelCutObj[modelId - MI_CUTOBJ01].GetBoundSphere().radius = radius;
	CTempColModels::ms_colModelCutObj[modelId - MI_CUTOBJ01].GetBoundBox().min = CVector(-radius, -radius, -radius);
	CTempColModels::ms_colModelCutObj[modelId - MI_CUTOBJ01].GetBoundBox().max = CVector(radius, radius, radius);
}

// 0x427F50
CCutsceneObject *
CCutsceneMgr::CreateCutsceneObject(int32 modelId)
{
	if (IsCutsceneModel(modelId)) {
		CModelInfo::GetModelInfo(modelId)->SetColModel(&CUTOBJ_COLMODEL(modelId));
		RslElementGroup *group = (RslElementGroup *)CModelInfo::GetModelInfo(modelId)->GetRslObject();
		CUTOBJ_COLMODEL(modelId).boundingSphere.radius = 0.0f;
		UpdateCutsceneObjectBoundingBox(group, modelId);
	}
	CCutsceneObject *object = new CCutsceneObject;
	object->SetModelIndex(modelId);
	if (m_useCutsceneShadows)
		object->CreateShadow();
	m_pData->m_pCutsceneObjects[m_numCutsceneObjs] = object;
	m_numCutsceneObjs++;
	return object;
}

// 0x428098
void
CCutsceneMgr::SetCutsceneAnim(const char *animName, CObject *object)
{
	RslElementGroup *group = (RslElementGroup *)object->m_rslObject;
	CAnimBlendAssociation *assoc = m_cutsceneAssociations.CopyAnimation(animName);
	assoc->SetCurrentTime(0.0f);
	assoc->flags |= ASSOC_HAS_TRANSLATION;
	assoc->flags &= ~ASSOC_RUNNING;
	RslElementGroupGetAnimBlend(group)->PrependLink((CAnimBlendLink *)assoc);
}

// 0x428110
void
CCutsceneMgr::AttachObjectToBone(CObject *object, CObject *attachTo, int32 bone)
{
	RslTAnimTree *tree = GetAnimTreeFromSkinElementGroup((RslElementGroup *)attachTo->m_rslObject);
	int32 id = RslTAnimIDGetIndex(tree, bone);
	((CCutsceneObject *)object)->m_pAttachTo = attachTo;
	((CCutsceneObject *)object)->m_attachMatrix = id;
}

// 0x428170
void
CCutsceneMgr::StartCutscene()
{
	m_cutscenePlayStatus = CUTSCENE_PLAY_START;
	if (m_loaded) {
		TheCamera.SetCamCutSceneOffSet(m_cutsceneOffset);
		TheCamera.TakeControlWithSpline(2);
		TheCamera.SetWideScreenOn();
		CHud::Instance()->SetHelpMessage(nil, true, false, true);
	}
}

inline void
GetTranslation(CVector &v, const CompressedAnimVector &c)
{
	v.x = CompressedFloatToFloat(c.x);
	v.y = CompressedFloatToFloat(c.y);
	v.z = CompressedFloatToFloat(c.z);
}

// 0x428200
bool
CCutsceneMgr::SetupCutsceneToStart()
{
	int32 i = m_numCutsceneObjs;
	m_cutsceneOffset.z += 1.0f;
	for (; i--;) {
		CAnimBlendAssociation *assoc =
			RslAnimBlendElementGroupGetFirstAssociation((RslElementGroup *)m_pData->m_pCutsceneObjects[i]->m_rslObject);
		if (assoc) {
			if (m_pData->m_pCutsceneObjects[i]->m_pAttachNode)
				assoc->flags &= ~ASSOC_HAS_TRANSLATION;
			else {
				CVector trans;
				GetTranslation(trans, ((KeyFrameTrans *)assoc->hierarchy->sequences->GetKeyFrame(0))->translation);
				m_pData->m_pCutsceneObjects[i]->SetTranslateOnly(m_cutsceneOffset + trans);
				m_pData->m_pCutsceneObjects[i]->m_vecOffset = m_cutsceneOffset + trans;
			}
			assoc->SetRun();
		} else {
			m_pData->m_pCutsceneObjects[i]->SetTranslateOnly(m_cutsceneOffset);
			m_pData->m_pCutsceneObjects[i]->m_vecOffset = m_cutsceneOffset;
		}
		CWorld::Add(m_pData->m_pCutsceneObjects[i]);
		if (RslObjectGetType((RslObject *)m_pData->m_pCutsceneObjects[i]->m_rslObject) == RSL_ELEMENTGROUP)
			m_pData->m_pCutsceneObjects[i]->UpdateRslTAnim();
	}
	CTimer::Update();
	CTimer::Update();
	m_cutsceneTimer = 0.0f;
	m_running = true;
	m_iSkipFadeTime = 0;
	m_bSkipping = false;
	return true;
}

// 0x428470
void
CCutsceneMgr::Update_overlay()
{
	if (m_cutsceneLoadStatus == CUTSCENE_LOADING) {
		CTimer::Suspend();
		LoadCutsceneData_loading();
		CTimer::Resume();
		return;
	}
	if (m_cutsceneLoadStatus != CUTSCENE_LOADED) {
		return;
	}

	switch (m_cutscenePlayStatus) {
	case 1:
		SetupCutsceneToStart();
		HideRequestedObjects();
		m_cutscenePlayStatus++;
		break;
	case 2:
	case 3: m_cutscenePlayStatus++; break;
	case 4:
		m_cutscenePlayStatus = 0;
		if (CGeneral::faststricmp(m_cutsceneName, "finale"))
			DMAudio.PlayPreloadedCutSceneMusic();
		break;
	}

	if (m_running) {
		m_cutsceneTimer += CTimer::GetTimeStepNonClippedInSeconds();
		uint32 time = GetCutsceneTimeInMilleseconds();
		if (m_currTextOutput < m_numTextOutput && m_pData->m_iTextStartTime[m_currTextOutput] < time) {
			CMessages::AddMessageJumpQ(TheText.Get(m_pData->m_cTextOutput[m_currTextOutput].key),
				m_pData->m_iTextDuration[m_currTextOutput], 1, false, true);
			m_currTextOutput++;
		}

		for (int32 i = 0; i < m_numCutsceneObjs; i++) {
			int32 id = m_pData->m_pCutsceneObjects[i]->GetModelIndex();
			if (IsCutsceneModel(id))
				UpdateCutsceneObjectBoundingBox((RslElementGroup *)m_pData->m_pCutsceneObjects[i]->m_rslObject, id);
		}

		if (m_loaded && CGeneral::faststricmp(m_cutsceneName, "finale") &&
			TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_FLYBY && m_cutsceneLoadStatus == CUTSCENE_LOADED) {
			uint32 finishTime = TheCamera.GetCutSceneFinishTime();
			uint32 fadeTime = 1000;
			if (!CGeneral::faststricmp(m_cutsceneName, "RENIC4"))
				fadeTime = 1400;
			if (!CGeneral::faststricmp(m_cutsceneName, "MARA2"))
				fadeTime = 5000;
			if (finishTime < time + fadeTime && !m_bFadeStarted) {
				m_bFadeStarted = true;
				TheCamera.Fade(1.0f, 0);
			}
			if (m_bSkipping) {
				m_iSkipFadeTime -= CTimer::GetTimeStepInMilliseconds();
				if (m_iSkipFadeTime < 0) {
					CHud::Instance()->SetBigMessage(nil, 1);
					m_wasCutsceneSkipped = true;
					FinishCutscene();
					m_bSkipping = false;
					m_iSkipFadeTime = 0;
				}
			} else if (IsCutsceneSkipButtonBeingPressed()) {
				m_bSkipping = true;
				m_iSkipFadeTime = 1000;
				TheCamera.Fade(1.0f, 0);
			}
		}
	}
}

// 0x4289D0
void
CCutsceneMgr::FinishCutscene()
{
	if (m_loaded) {
		m_cutsceneTimer = TheCamera.GetCutSceneFinishTime() * 0.001f;
		TheCamera.FinishCutscene();
	}
	CPlayerPed *player = FindPlayerPed();
	CPlayerInfo *info = &CWorld::Players[CWorld::PlayerInFocus];
	player->bIsVisible = true;
	info->MakePlayerSafe(false);
}

// 0x428A98
uint32
CCutsceneMgr::GetCutsceneTimeInMilleseconds()
{
	return m_cutsceneTimer * 1000.0f;
}

// 0x428AC0
bool
CCutsceneMgr::HasCutsceneFinished()
{
	if (m_loaded)
		return TheCamera.GetPositionAlongSpline() == 1.0f;
	return true;
}
