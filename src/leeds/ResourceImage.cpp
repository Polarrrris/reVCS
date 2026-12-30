// The resource image (0x3321F0-0x332828): GAME.DTZ holds the tables that Vice City reads from text files, with the
// pools and the paths
#include "types.h"
#include "inflate.h"
#include "heap.h"
#include "chunk.h"
#include "cdfile.h"
#include "rsl.h"
#include "render.h"
#include "pools.h"
#include "carctrl.h"
#include "zones.h"
#include "world.h"
#include "modelinfo.h"
#include "modelindices.h"
#include "texlist.h"
#include "tempcolmodels.h"
#include "objectdata.h"
#include "animation.h"
#include "streaming.h"
#include "pedtype.h"
#include "ZoneCull.h"
#include "waterlevel.h"
#include "handling.h"
#include "surface.h"
#include "timecycle.h"
#include "weather.h"
#include "population.h"
#include "particle.h"
#include "weapon.h"
#include "3dmarkers.h"
#include "cutscenemgr.h"
#include "plane.h"
#include "frontend.h"
#include "font.h"
#include "colstore.h"
#include "hud.h"
#include "menu.h"
#include "palette.h"
#include "radar.h"
#include "escalator.h"

// not pathfind.h and pedfight.h: the two CPathNode in pathnode.h and ped.h clash
class CPathFind;
extern CPathFind *gpThePaths;
struct sFightMoves;
class cFightStyles;
extern sFightMoves *gpFightMoves; // 0x481960
extern cFightStyles *gpFightStyles; // 0x4860E0

enum { RESOURCE_IMAGE_SIZE = 0x68B000, CHUNK_GAME = 0x47544147 /* 'GTAG' */ };

struct CPedAnimInfo;
#ifdef LCS_LIBRW
// fakersl/NativeImage.cpp
void NativeResourceImage(CPool<TexListDef, TexListDef> *texLists, CBaseModelInfo **models, uint32 numModels,
	C2dEffect *effects, uint32 numEffects, void *markers);
#endif
struct sResourceImage { // all names ours
	CPathFind *paths;   // 0x00
	CPool<CBuilding> *buildingPool;  // 0x04
	CPool<CTreadable> *treadablePool; // 0x08
	CPool<CDummy> *dummyPool;  // 0x0C
	CPool<CEntryInfoNode> *entryInfoNodePool; // 0x10
	CCPtrNodePool *ptrNodePool;  // 0x14
	uint32 numModelInfos;   // 0x18
	CBaseModelInfo **modelInfos;  // 0x1C
	int32 (*carArrays)[CCarCtrl::MAX_CAR_MODELS_IN_ARRAY]; // 0x20
	int32 *totalNumOfCarsOfRating;  // 0x24
	CTheZones *zones;   // 0x28
	CSector *sectors;   // 0x2C
	CPtrList *bigBuildingsList;  // 0x30
	uint32 num2dEffects;   // 0x34
	C2dEffect *effects2d;   // 0x38
	CModelIndices *modelIndices;  // 0x3C
	CPool<TexListDef, TexListDef> *texListPool;  // 0x40
	RslTexList *texList;   // 0x44
	CPool<ColDef, ColDef> *colPool;   // 0x48
	bool4 onlyBoundingBoxes;   // 0x4C
	CTempColModels *tempColModels;  // 0x50
	CObjectInfo *objectInfo;  // 0x54
	void *vehicleModelInfo;   // 0x58: colours and so on
	CStreamingData *streaming;  // 0x5C
	CAnimManager::Data *animManager; // 0x60
	CPedAnimInfo *pedAnimInfo;  // 0x64
	CPedType **pedTypes;   // 0x68
	CPedStats **pedStats;   // 0x6C
	void *palette;    // 0x70: the colours of the cars
	void *unk_74;    // data of the object at 0x48FF48
	int32 numCullZones;   // 0x78
	CAttributeZone *cullZones;  // 0x7C
	void *occluders[2];   // 0x80, the number first (stored as it is)
	CWaterLevel *waterLevel;  // 0x88
	int16 *weatherTypes;   // 0x8C, 256 entries
	float *adhesiveLimits;   // 0x90
	CTimeCycle *timeCycle;   // 0x94, copied
	PedGroup *pedGroups;   // 0x98
	void *particleSystemMgr;  // 0x9C
	CWeaponTables *weaponTables;  // 0xA0
	void *hudTextures;   // 0xA4, new
	void *markers3d;   // 0xA8
	void *cutsceneMgr;   // 0xAC
	void *unk_B0[2];
	CPlaneData *planes;   // 0xB8
	void *unk_BC;
	void *menuTextures;   // 0xC0, compressed
	sFightMoves *fightMoves;  // 0xC4
	cFightStyles *fightStyles;  // 0xC8, new
	CEscalator *escalators;   // 0xCC
	uint32 numEscalators;   // 0xD0
	sFontList *fonts;   // 0xD4, new
	int32 fontTexListSize;   // 0xD8
	void *fontTexList;   // 0xDC, compressed
	void *radarTiles;   // 0xE0, new
};

extern int32 gbInitialisingLanguage; // 48a66c, in Main.cpp
extern cParticleSystemMgr *gpParticleSystemMgr;
// one line each: they set the pointer of their file
void SetVehicleModelInfoData(void *data);
void SetPedAnimInfo(CPedAnimInfo *info); // 0x305FF8
void SetPedTypes(CPedType **types); // 0x3DA438
void SetPedStats(CPedStats **stats); // 0x3DA460
void SetOccluders(void *a, void *b);
void SetWaterLevel(int32 unk, CWaterLevel *water);
void SetWeaponTables(CWeaponTables *tables);
// also in CommandsRecords.cpp, name of the scripts group; the pointer is at 0x48FF48
class cModelPoints : public base::cSingleton<cModelPoints> {
public:
	void *data; // 0xC
	cModelPoints(); // 0x1B50F0
	void SetData(void *p); // 0x1B5150
};
cModelPoints::cModelPoints() { data = nil; }
void
cModelPoints::SetData(void *p)
{
	data = p;
}
// These stand in the files of their classes
void
CAnimManager::SetData(Data *p)
{
	data = p;
} // 0x224D80
void
cColourPalette::SetData(void *colours)
{
	m_colours = (tColour *)colours;
} // 0x3297A8

// The original copies the object as one block; our CVector has an operator=, which keeps the compiler from that
struct sTimeCycleCopy {
	uint8 data[sizeof(CTimeCycle)];
} __attribute__((aligned(16)));

void *gpResourceImage = nil; // 488788, name ours

#ifdef LCS_64
#include "../rw/DiscObjects.h"
#include "pathfind.h"
#include "pedfight.h"
static void *gImageObjects;

// The objects of the image with pointers of 64 bits; tables without pointers are used where they lie in the memory of
// the file. The lengths are those of the pools and arrays in the file: an array that is too short or too long meets the
// next one or leaves pointers over (NumUnused)
static sResourceImage *
MakeImageObjects(void *memory)
{
	int32 i, j;
	cDiscObjects disc(memory, "GAME.DTZ");
	sResourceImage *image = (sResourceImage *)disc.Root(DISC_sResourceImage);
#define POOL(member, type, element) \
	{ \
		CPool<element> *pool = (CPool<element> *)disc.Of(image->member, type, 1); \
		disc.Of(pool->m_entries, DISC_##element, pool->m_size); \
	}
	POOL(buildingPool, DISC_Pool_CBuilding, CBuilding)
	POOL(treadablePool, DISC_Pool_CTreadable, CTreadable)
	POOL(dummyPool, DISC_Pool_CDummy, CDummy)
	POOL(entryInfoNodePool, DISC_Pool_CEntryInfoNode, CEntryInfoNode)
	POOL(ptrNodePool, DISC_Pool_CPtrNode, CPtrNode)
	{
		CPool<TexListDef, TexListDef> *pool = disc.Of(image->texListPool, DISC_Pool_TexListDef, 1);
		disc.Of(pool->m_entries, DISC_TexListDef, pool->m_size);
	}
	{
		CPool<ColDef, ColDef> *pool = disc.Of(image->colPool, DISC_Pool_ColDef, 1);
		disc.Of(pool->m_entries, DISC_ColDef, pool->m_size);
	}
#undef POOL
	disc.Of(image->modelInfos, DISC_POINTERS, image->numModelInfos, DISC_MODEL);
	disc.Of(image->sectors, DISC_CSector, NUMSECTORS);
	disc.Of(image->bigBuildingsList, DISC_CPtrList, 4);
	disc.Of(image->pedTypes, DISC_POINTERS, 23);
	disc.Of(image->pedStats, DISC_POINTERS, 42);
	disc.Of((void **&)image->markers3d, DISC_POINTERS, MARKERTYPE_8 + 1);
	disc.Of((void **&)image->radarTiles, DISC_POINTERS, 64);
	disc.Array(disc.At(&image->tempColModels), DISC_CColModel, 5);
	disc.Array(disc.At(&image->particleSystemMgr), DISC_tParticleSystemData, MAX_PARTICLES);
	disc.Array(disc.At(&image->cutsceneMgr), DISC_CDirectory, 1);
	disc.Array(disc.At(&image->unk_74), DISC_cModelPoints_sData, 1);
	disc.Of(image->escalators, DISC_CEscalator, image->numEscalators);

	CTheZones *zones = disc.Of(image->zones, DISC_CTheZones, 1);
	disc.Of(zones->NavigationZoneArray, DISC_CZone, zones->TotalNumberOfNavigationZones);
	disc.Of(zones->InfoZoneArray, DISC_CZone, zones->TotalNumberOfInfoZones);
	disc.Of(zones->MapZoneArray, DISC_CZone, zones->TotalNumberOfMapZones);

	CStreamingData *streaming = disc.Of(image->streaming, DISC_CStreamingData, 1);
	disc.Of(streaming->ms_aInfoForModel, DISC_CStreamingInfo, streaming->m_numInfos);

	CAnimManager::Data *anims = disc.Of(image->animManager, DISC_CAnimManager_Data, 1);
	CAnimBlendTree *trees = disc.Of(anims->trees, DISC_CAnimBlendTree, anims->numAnimations);
	disc.Of(anims->animBlocks, DISC_CAnimBlock, anims->numAnimBlocks);
	CAnimBlendAssocGroup *groups = disc.Of(anims->assocGroups, DISC_CAnimBlendAssocGroup, anims->numAssocGroups);
	for (i = 0; i < anims->numAnimations; i++)
		if (disc.At(&trees[i].sequences))
			disc.Of(trees[i].sequences, DISC_CAnimBlendSequence, trees[i].numSequences);
	for (i = 0; i < (int32)anims->numAssocGroups; i++)
		if (CAnimBlendAssociation *assocs =
				disc.Of(groups[i].assocList, DISC_CAnimBlendAssociation, groups[i].numAssociations))
			for (j = 0; j < groups[i].numAssociations; j++)
				disc.Of(assocs[j].nodes, DISC_CAnimBlendNode, assocs[j].numNodes);

	enum { NUM_FIGHT_MOVES = 104, NUM_FIGHT_GROUPS = 4 };
	sFightMoves *fight = disc.Of(image->fightMoves, DISC_sFightMoves, 1);
	disc.Of(fight->m_groups, DISC_POINTERS, NUM_FIGHT_GROUPS);
	sFightMove *moves = disc.Of(fight->m_moves, DISC_sFightMove, NUM_FIGHT_MOVES);
	for (i = 0; i < NUM_FIGHT_MOVES; i++) {
		disc.Of(moves[i].m_weapons, DISC_sFightMoveWeapon, moves[i].m_numWeapons);
		disc.Of(moves[i].m_next, DISC_sFightNextMove, moves[i].m_numNext);
	}
	cFightStyles *styles = disc.Of(image->fightStyles, DISC_cFightStyles, 1);
	sFightStyle *style = disc.Of(styles->m_styles, DISC_sFightStyle, styles->m_numStyles);
	for (i = 0; i < styles->m_numStyles; i++)
		disc.Of(style[i].m_moves, DISC_sFightStyleMove, style[i].m_numMoves);
	disc.Finish();
	disc.NumUnused();
	gImageObjects = disc.TakeMemory();
	return image;
}
#endif

bool
LoadResourceImage()
{
	uint8 *memory = (uint8 *)cMainMemoryManager::Instance()->Allocate(RESOURCE_IMAGE_SIZE);
	gpResourceImage = memory;
	cUmdFile *file = UmdOpen("cdrom0:/RUNDATA/PS2/GAME.DTZ");
	// the packed file is read to the end of the memory for the unpacked one
	uint8 *packed = memory - (((UmdGetSize(file) + 15) & ~15) - RESOURCE_IMAGE_SIZE);
	UmdRead(file, packed, UmdGetSize(file));
	UmdClose(file);
	Inflate(memory, packed, RESOURCE_IMAGE_SIZE, nil);

	base::cRelocatableChunk chunk(CHUNK_GAME, true);
#ifdef LCS_64
	chunk.Fixup(memory);
	sResourceImage *image = MakeImageObjects(memory);
	if (!gbInitialisingLanguage)
		chunk.ReleaseRelocations((base::sChunkHeader *)memory);
#else
	sResourceImage *image = (sResourceImage *)chunk.Fixup(memory, !gbInitialisingLanguage);
#endif
	chunk.m_data = image;
	if (image == nil) {
		return false;
	}
#ifdef LCS_LIBRW
	NativeResourceImage(image->texListPool, image->modelInfos, image->numModelInfos, image->effects2d,
		image->num2dEffects, image->markers3d);
#endif
	gpThePaths = image->paths;
	gpFightMoves = image->fightMoves;
	gpFightStyles = image->fightStyles;
	CPools::ms_pBuildingPool = image->buildingPool;
	CPools::ms_pTreadablePool = image->treadablePool;
	CPools::ms_pDummyPool = image->dummyPool;
	CPools::ms_pEntryInfoNodePool = image->entryInfoNodePool;
	CPools::ms_pPtrNodePool = image->ptrNodePool;
	CCarCtrl::CarArrays = image->carArrays;
	CCarCtrl::TotalNumOfCarsOfRating = image->totalNumOfCarsOfRating;
	gpTheZones = image->zones;
	CWorld::ms_aSectors = image->sectors;
	CWorld::ms_bigBuildingsList = image->bigBuildingsList;
	CModelInfo::Load2dEffects(image->num2dEffects, image->effects2d);
	gpModelIndices = image->modelIndices;
	CTexListStore::Load(image->texList, image->texListPool);
	gpTempColModels = image->tempColModels;
	CColStore::Load(image->onlyBoundingBoxes, image->colPool);
	CObjectData::ms_aObjectInfo = image->objectInfo;
	SetVehicleModelInfoData(image->vehicleModelInfo);
	if (!gbInitialisingLanguage)
		CStreaming::Init(image->streaming);
	CAnimManager::Instance()->SetData(image->animManager);
	SetPedAnimInfo(image->pedAnimInfo);
	SetPedTypes(image->pedTypes);
	SetPedStats(image->pedStats);
	cColourPalette::Instance()->SetData(image->palette);
	cModelPoints::Instance()->SetData(image->unk_74);
	CCullZones::Init(image->numCullZones, image->cullZones);
	SetOccluders(image->occluders[0], image->occluders[1]);
	if (!gbInitialisingLanguage)
		SetWaterLevel(0, image->waterLevel);
	CWeather::TypesList = image->weatherTypes;
	CSurfaceTable::ms_aAdhesiveLimitTable = image->adhesiveLimits;
	*(sTimeCycleCopy *)pTimeCycle = *(sTimeCycleCopy *)image->timeCycle;
	CPopulation::ms_pPedGroups = image->pedGroups;
	*(void **)&mod_ParticleSystemManager = image->particleSystemMgr;
	SetWeaponTables(image->weaponTables);
	if (!gbInitialisingLanguage)
		CHud::Instance()->Initialise(image->hudTextures);
	C3dMarkers::Init(image->markers3d);
	CCutsceneMgr::Instance()->Initialise(image->cutsceneMgr);
	CModelInfo::Load(image->numModelInfos, image->modelInfos);
	CRadar::Instance()->SetData(image->radarTiles);
	CEscalators::SetData(image->escalators, image->numEscalators);
	if (!gbInitialisingLanguage)
		CPlane::SetData(image->planes);
	cMenu::Instance()->SetCompressedTextures(image->menuTextures);
	CFont::SetTexListSize(image->fontTexListSize);
	CFont::SetCompressedTexList(image->fontTexList);
	CFont::Initialise(image->fonts);
	return true;
}

bool
UnloadResourceImage()
{
	void *image = gpResourceImage;
	if (image == nil)
		return false;
	cMainMemoryManager::Instance()->Free(image);
#ifdef LCS_64
	cDiscObjects::FreeMemory(gImageObjects);
	gImageObjects = nil;
#endif
	gpResourceImage = nil;
	return true;
}

RslElement *
PatchElementModelInfo(RslElement *element, void *)
{
	return element;
}

#ifndef LCS_LIBRW // `pc`: cNativeReader looks the names up when it makes the materials
// In a file of a model a material holds the names of its textures
void
PatchElementTextures(RslElement *element)
{
	RslGeometry *geometry = element->geometry;
	RslMaterialList *materials = &geometry->materials;
	if (geometry->privateFlags & 0x80)
		return;
	geometry->privateFlags |= 0x80;
	for (uint32 i = 0; i < materials->num; i++) {
		RslMaterial *material = materials->materials[i];
		if (material->matfx && material->matfx->texture)
			material->matfx->texture = RslTextureRead((const char *)material->matfx->texture, nil);
		char *name = (char *)materials->materials[i]->texture;
		if (name && strlen(name)) {
			char *mask = strchr(name, '.'); // `name.mask`
			if (mask)
				*mask++ = '\0';
			materials->materials[i]->texture = RslTextureRead(name, mask);
		} else
			materials->materials[i]->texture = nil;
	}
}

void
PatchElementGroupTextures(RslElementGroup *group)
{
	RslLLLink *end = &group->elements.link;
	RslLLLink *link = end->next;
	while (link != end) {
		RslElement *element = (RslElement *)((uint8 *)link - 0x1C); // RslElement::groupLink
		link = link->next;
		PatchElementTextures(element);
	}
}
#else
void
PatchElementTextures(RslElement *element)
{
}
void
PatchElementGroupTextures(RslElementGroup *group)
{
}
#endif

void
LoadResource(RslElement *element)
{
	PatchElementModelInfo(element, nil);
	PatchElementTextures(element);
}

void
LoadResource(RslElementGroup *group)
{
	RslElementGroupForAllElements(group, PatchElementModelInfo, nil);
	PatchElementGroupTextures(group);
}
