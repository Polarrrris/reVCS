// cWorldStream: reads the sectors of the level resource around the camera and draws them
#include "formats.h"
#include "tinyxml.h"
#include "lights.h"
#include "worldstream.h"
#include "texturematrix.h"
#include "world.h"
#include "camera.h"
#include "zones.h"
#include "clock.h"
#include "pools.h"
#include "playerinfo.h"
#include "heap.h"
#include "cdstream.h"
#include "cdfile.h"
#include "render.h"
#include "timecycle.h"
#include "volatileram.h"
#include "inflate.h"
#include "menu.h"
#include "general.h"
#include "vertexformats.h"
#include "main.h"
#include "vumath.h"

#ifdef LCS_LIBRW
#include "worldmodels.h" // fakersl: native objects in sResource::allocation instead of display lists
#include "wholecity.h" // fakersl: the near models of the whole island
#undef FLT_MAX
inline void
FreeModel(void *model)
{
	DestroyWorldResource(model);
}
#else
inline void
FreeModel(void *model)
{
	gLevelMemory.Free(model);
}
#endif

void DelayThread(int32 usec);
void AreaCallback(cUmdRequest *request); // 0x2413F8, names of these ours
void SectorCallback(cUmdRequest *request); // 0x241440
void SetTextureScale(float u, float v); // 0x1FE3C8
static uint32 gWorldAmbient; // 0x3D98A4
inline int32
ClampInt(int32 v, int32 low, int32 high)
{
	int32 r;
	if (v < low)
		r = low;
	else {
		r = v;
		int32 m = high;
		if (m < r)
			r = m;
	}
	return r;
}
inline int32
ToByte(float f)
{
	int32 v = f * 255.0f, r;
	if (v < 0)
		r = 0;
	else {
		r = v;
		int32 m = 255;
		if (m < r)
			r = m;
	}
	return r;
}
inline void
SetAmbient(uint8 r, uint8 g, uint8 b, int32 unk, int32 unk2)
{
	GetDisplayState()->material->SetAmbient(r, g, b, unk, unk2);
}
inline void
SetDiffuse(uint8 r, uint8 g, uint8 b)
{
	GetDisplayState()->material->SetDiffuse(r, g, b);
}
static const float FLT_MAX = 3.402823466e+38f; // 0x4ADB9C
enum { GU_NEVER, GU_ALWAYS, GU_EQUAL, GU_NOTEQUAL, GU_LESS, GU_LEQUAL, GU_GREATER, GU_GEQUAL };

#define SECTOR_WIDTH (125.0f)
#define SECTOR_HEIGHT (108.25f)

inline int32
GetSectorY(float y)
{
	return (y - -2000.0f) * (1.0f / SECTOR_HEIGHT);
}
inline int32
GetSectorX(float x, int32 y)
{
	return (x - -2400.0f) * (1.0f / SECTOR_WIDTH) + (y & 1) * 0.5f;
}
CVector GetSectorPosition(float x, float y);

// names of these ours
uint32 gMinLevelList = 256;  // 0x487010, shorter display lists are not kept
int32 gFadeForever = false; // 0x487014, names of these ours: the two sectors are faded to and fro
int32 gFadeSpeed = 6; // 0x487018

cWorldStream::cWorldStream()
	: unk_10(0), m_levelSize(0), m_level(nil), m_levelBuffer(nil), m_interior(nil), mFade(0), m_swapsRequested(0),
	  m_cancel(0), m_request(nil)
{
	m_deletedSize = WORLDSTREAM_NUM_DELETED;
	_STL::fill(m_swapStates, m_swapStates + WORLDSTREAM_NUM_SWAPS, 0);
	m_numQueued = 0;
	ClearDynamics();
	m_current = &m_sectors[0];
	m_next = &m_sectors[1];
	m_stream = &m_sectors[2];
	m_currentArea = &m_areas[0];
	m_nextArea = &m_areas[1];
	m_streamArea = &m_areas[2];
	m_memoryUsed = 0;
	cVolatileRam *volatileRam = &cVolatileRam::msInstance;
	volatileRam->AddCallback(MakeVolatileCallback2(&cWorldStream::Suspend, this));
	m_sorted = new sSortedInstance[WORLDSTREAM_NUM_SORTED];
}

sResource *
cWorldStream::GetResource(int32 id)
{
	return &m_level->resources[id];
}

sResource *
cWorldStream::CheckResource(sResource *resource)
{
	return resource;
}

void
cWorldStream::DeleteLater(void *model)
{
	m_deleted[m_deletedIndex] = model;
	m_deletedIndex = m_deletedIndex + 1 & m_deletedSize - 1;
}

void
cWorldStream::Reset()
{
	CancelStreaming(true);
	ResetSwapBuildings();
	_STL::fill(m_swapStates, m_swapStates + WORLDSTREAM_NUM_SWAPS, 0);
	m_current->loaded = false;
	m_next->loaded = false;
	m_stream->loaded = false;
	m_interior = nil;
	m_scroll1 = 0.0f;
	m_scroll2 = 0.0f;
}

void
cWorldStream::Suspend(eVolatileCallbackState state)
{
	cLevelMemoryManager *memory = &gLevelMemory;
	if (!memory->m_initialised)
		memory->Init();
	if (state == VOLATILE_RESUME || state == VOLATILE_SUSPEND) {
		uint8 *buffers = (uint8 *)cMainMemoryManager::Instance()->Allocate(4 * WORLDSTREAM_BUFFER_SIZE);
		m_streamBuffers = buffers;
		if (!m_current->buffer) {
			m_sectors[0].buffer = buffers;
			m_sectors[1].buffer = buffers + WORLDSTREAM_BUFFER_SIZE;
			m_sectors[2].buffer = buffers + 2 * WORLDSTREAM_BUFFER_SIZE;
			m_areas[1].buffer = buffers + 3 * WORLDSTREAM_BUFFER_SIZE;
		}
		m_deleted = (void **)memory->Allocate(m_deletedSize * sizeof(void *));
		memset(m_deleted, 0, m_deletedSize * sizeof(void *));
		m_deletedStart = 0;
		m_deletedEnd = 0;
		m_deletedLast = 0;
		m_deletedIndex = 0;
	} else {
		CancelStreaming(true);
		RemoveOldSectorModels();
		m_stream->Clear();
		m_streamArea->Clear();
		m_next->Clear();
		m_nextArea->Clear();
		if (m_level)
			for (int32 i = 0; i < m_level->numResources; i++)
#ifdef LCS_LIBRW
			{
				if (m_level->resources[i].allocation)
					FreeModel(m_level->resources[i].allocation);
#endif
				m_level->resources[i].allocation = nil;
#ifdef LCS_LIBRW
			}
		for (int32 i = 0; i < m_deletedSize; i++) // the list goes with the memory
			if (m_deleted[i])
				FreeModel(m_deleted[i]);
		memset(m_deleted, 0, m_deletedSize * sizeof(void *));
#endif
	}
}

void
cWorldStream::Init()
{
	if (m_levelBuffer)
		return;
	m_levelSize = WORLDSTREAM_LEVEL_SIZE;
	m_levelBuffer = (uint8 *)cMainMemoryManager::Instance()->Allocate(m_levelSize);
	m_areas[0].buffer = m_levelRest = m_levelBuffer + WORLDSTREAM_LEVEL_USED;
	m_events = 0;
	if (!cVolatileRam::msInstance.m_locked)
		cVolatileRam::msInstance.Lock(false);
}

#ifdef LCS_64
#include "../rw/DiscObjects.h"
#include <vector>
static void *gLevelObjects;
// what was made from the data of a sector or an area
struct sStreamObjects {
	const uint8 *data;
	uint32 size;
	void *memory;
};
static std::vector<sStreamObjects> gStreamObjects;

static sLevelData *
MakeLevelObjects(void *chunk)
{
	cDiscObjects disc(chunk, "level");
	sLevelData *level = (sLevelData *)disc.Root(DISC_sLevelData);
	disc.Of(level->resources, DISC_sResource, level->numResources);
	disc.Of(level->swapBuildings, DISC_sSwapBuilding, level->numSwapBuildings);
	disc.Finish();
	disc.NumUnused();
	cDiscObjects::FreeMemory(gLevelObjects);
	gLevelObjects = disc.TakeMemory();
	return level;
}

static void
KeepStreamObjects(const base::sChunkHeader &header, void *data, void *memory)
{
	for (uint32 i = 0; i < gStreamObjects.size();) // those whose data have been written over now
		if (gStreamObjects[i].data < (uint8 *)data + header.dataSize &&
			(uint8 *)data < gStreamObjects[i].data + gStreamObjects[i].size) {
			cDiscObjects::FreeMemory(gStreamObjects[i].memory);
			gStreamObjects[i] = gStreamObjects.back();
			gStreamObjects.pop_back();
		} else
			i++;
	sStreamObjects objects = { (uint8 *)data, header.dataSize, memory };
	gStreamObjects.push_back(objects);
}

static sSector *
MakeSectorObjects(const base::sChunkHeader &header, void *data, bool swap)
{
	cDiscObjects disc(header, data, "sector");
	sSector *sector;
	if (swap) { // has only the resources and their number, other data begin behind that
		const uint32 *file = (const uint32 *)data;
		sector = (sSector *)disc.Allocate(sizeof(sSector));
		sector->numResources = file[1];
		sector->resources = (sResourceData *)disc.Array(file[0], DISC_sResourceData, sector->numResources);
	} else {
		sector = (sSector *)disc.Root(DISC_sSector);
		disc.Of(sector->resources, DISC_sResourceData, sector->numResources);
		disc.Of(sector->passes[0], DISC_sInstance,
			(disc.At(&sector->passes[WORLDSTREAM_NUM_PASSES]) - disc.At(&sector->passes[0])) / 0x50);
	}
	disc.Finish();
	disc.NumUnused();
	KeepStreamObjects(header, data, disc.TakeMemory());
	return sector;
}

static sAreaData *
MakeAreaObjects(void *chunk)
{
	cDiscObjects disc(chunk, "area");
	sAreaData *area = (sAreaData *)disc.Root(DISC_sAreaData);
	disc.Of(area->resources, DISC_sResourceData, area->numResources);
	disc.Finish();
	disc.NumUnused();
	KeepStreamObjects(*(base::sChunkHeader *)chunk, chunk, disc.TakeMemory());
	return area;
}
#endif

void
cWorldStream::LoadLevel(eLevelName level, bool reload)
{
	CancelStreaming(true);
	if (m_currentLevel == level)
		return;

	const char *lvz = nil;
	const char *img = nil;
	switch (level) {
	case LEVEL_BEACH:
		lvz = "cdrom0:/RUNDATA/BEACH.LVZ";
		img = "cdrom0:/RUNDATA/BEACH.IMG";
		break;
	case LEVEL_MAINLAND:
		lvz = "cdrom0:/RUNDATA/MAINLA.LVZ";
		img = "cdrom0:/RUNDATA/MAINLA.IMG";
		break;
	case LEVEL_UNDERGROUND:
		lvz = "cdrom0:/RUNDATA/MALL.LVZ";
		img = "cdrom0:/RUNDATA/MALL.IMG";
		break;
	}

	if (m_level) {
		mFade = 0;
		FreeAllDeletedModels();
		for (int32 i = 0; i < m_level->numResources; i++) {
			if (m_level->resources[i].allocation)
				FreeModel(m_level->resources[i].allocation);
			m_level->resources[i].allocation = nil;
		}
		m_level = nil;
		UmdClose(m_file);
	}

	cUmdFile *file = UmdOpen(lvz);
	uint8 *buffer = m_levelBuffer + m_levelSize - (UmdLength(file) + 15 & ~15);
	UmdLength(file); // sic
	UmdRead(file, buffer, UmdLength(file));
	UmdClose(file);
	Inflate(m_levelBuffer, buffer, m_levelSize, (uint32 *)&m_inflatedSize);
	uint8 *data = m_levelBuffer;
	base::cRelocatableChunk chunk(CHUNK_LEVEL);
#ifdef LCS_64
	chunk.Fixup(data);
	m_level = MakeLevelObjects(data);
#else
	m_level = (sLevelData *)chunk.Load(data);
#endif
	sResource *resource = m_level->resources;
	for (int32 i = 0; i < m_level->numResources; i++, resource++)
		CheckResource(resource);
	m_file = UmdOpen(img);
	REPLAY(WholeCityLevel(this);)
	FindSwapBuildings();

	bool hadCurrent = false;
	if (reload)
		hadCurrent = m_current->x > 0;
	int32 x = m_current->x;
	int32 y = m_current->y;
	m_currentLevel = level;
	mFade = 0;
	m_current->Clear();
	m_currentArea->Clear();
	m_next->Clear();
	m_nextArea->Clear();
	m_stream->Clear();
	m_streamArea->Clear();
	CheckForInteriors(-1);
	if (hadCurrent)
		LoadScene(GetSectorPosition(x, y));
}

bool
cWorldStream::StreamArea(int32 x, int32 y)
{
	cMenu::Instance()->UnloadCompressedTextures(false);
	if (!IsAreaAvailable(x, y)) {
		if (!m_streamArea->buffer) {
			if (m_stream->numLists)
				return false;
			m_streamArea->Clear();
			m_stream->Clear();
			_STL::swap(m_streamArea->buffer, m_stream->buffer);
		}
		if (m_level) {
			sMapArea *area = m_level->GetArea(x, y);
			if (area && area->size) {
				m_streamArea->x = x;
				m_streamArea->y = y;
				ReadArea(area);
			}
		}
	}
	return true;
}

sAreaData *
cWorldStream::FixupArea(uint8 *data)
{
	base::cRelocatableChunk chunk(CHUNK_AREA);
#ifdef LCS_64
	chunk.Fixup(data);
	return m_streamArea->data = MakeAreaObjects(data); // only called for this one
#else
	return (sAreaData *)chunk.Load(data);
#endif
}

void
cWorldStream::FindSwapBuildings()
{
	CPool<CBuilding> *pool = CPools::GetBuildingPool();
	for (int32 i = 0; i < m_level->numSwapBuildings; i++)
		m_level->swapBuildings[i].building = pool->GetSlot((intptr)m_level->swapBuildings[i].building);
}

void
cWorldStream::UseArea(sAreaData *area, uint32 origin)
{
	sResourceData *res = area->resources;
	for (int32 i = 0; i < area->numResources; i++, res++) {
		sResource *resource = GetResource((uint16)res->id);
		if (resource->allocation) {
			DeleteLater(resource->allocation);
			resource->allocation = nil;
		}
		resource->data = res->data;
		resource->origin = origin | 0x80000000;
		CheckResource(resource);
	}
}

void
cWorldStream::ForgetArea(sAreaData *area)
{
	if (area) {
		sResourceData *res = area->resources;
		for (int32 i = 0; i < area->numResources; i++, res++) {
			sResource *resource = CheckResource(GetResource((uint16)res->id));
			if (resource->data == res->data) {
				DeleteLater(resource->allocation);
				resource->allocation = nil;
				resource->data = nil;
			}
		}
	}
	Validate();
}

void
cWorldStream::LoadScene(const CVector &pos)
{
	if (m_currentLevel != CGame::currLevel)
		LoadLevel(CGame::currLevel, false);
	int32 y = GetSectorY(pos.y);
	int32 x = GetSectorX(pos.x, y);
	if (m_interior) {
		x = m_interior->x;
		y = m_interior->y;
	}
	int32 areaY = y / WORLDSTREAM_AREA_SIZE;
	int32 areaX = x / WORLDSTREAM_AREA_SIZE;
	if (m_level->GetSector(x, y) == nil)
		return;
	if (m_next->Is(x, y) && m_next->loaded && IsAreaAvailable(areaX, areaY))
		SwapToStreamedSector();
	RemoveOldSectorModels();
	if (m_current->Is(x, y) && m_current->loaded)
		return;
	if (!IsStreamingComplete()) {
		if (m_streamArea->buffer) {
			if (!m_streamArea->Is(areaX, areaY))
				CancelStreaming(false);
		} else if (!m_stream->Is(x, y) || !m_stream->loaded)
			CancelStreaming(false);
		while (!IsStreamingComplete())
			PollStreaming(true);
	}
	while (!StreamArea(areaX, areaY))
		FreeAllDeletedModels();
	while (!IsStreamingComplete())
		PollStreaming(true);
	while (!Stream(x, y))
		FreeAllDeletedModels();
	while (!IsStreamingComplete())
		PollStreaming(true);
	while (!IsSectorAvailable(x, y)) {
		while (!Stream(x, y))
			FreeAllDeletedModels();
		while (!IsStreamingComplete())
			PollStreaming(true);
	}
	if (m_stream->Is(x, y))
		_STL::swap(m_next, m_stream);
	SwapToStreamedSector();
}

void
cWorldStream::UpdateBlips()
{
}

void
cWorldStream::FinishedList()
{
	if (m_current->numLists)
		m_current->numLists--;
	if (m_next->numLists)
		m_next->numLists--;
	if (m_stream->numLists)
		m_stream->numLists--;
	if (m_currentArea->numLists)
		m_currentArea->numLists--;
	if (m_nextArea->numLists)
		m_nextArea->numLists--;
	if (m_streamArea->numLists)
		m_streamArea->numLists--;
}

// Called once per frame: what was given up two frames ago is not used by any display list any more
void
cWorldStream::FreeDeletedModels()
{
	if (mFade)
		return;
	if (m_deletedStart != m_deletedEnd) {
		void **model = &m_deleted[m_deletedStart];
		if (m_deletedEnd < m_deletedStart) {
			for (void **end = m_deleted + m_deletedSize; model != end; model++) {
				if (*model)
					FreeModel(*model);
				*model = nil;
			}
			model = m_deleted;
		}
		for (void **end = m_deleted + m_deletedEnd; model != end; model++) {
			if (*model)
				FreeModel(*model);
			*model = nil;
		}
	}
	m_deletedStart = m_deletedEnd;
	m_deletedEnd = m_deletedLast;
	m_deletedLast = m_deletedIndex;
}

void
cWorldStream::FreeAllDeletedModels()
{
	gpuFlush();
	for (int32 i = 0; i < 3; i++) {
		FinishedList();
		FreeDeletedModels();
	}
}

void
SetTextureScale(float u, float v)
{
	static cTextureMatrix matrix;
	int32 wrapU, wrapV;

	gGSDevice.GetWrap(wrapU, wrapV);
	float offsetU = wrapU == 0 ? -floorf(u * 0.5f) : 0.0f;
	float offsetV = wrapV == 0 ? -floorf(v * 0.5f) : 0.0f;
	matrix.Set(u, offsetU, v, offsetV);
	Draw3DSetTextureMatrix(&matrix);
}

void
cWorldStream::Update()
{
	FinishedList();
	Validate();
	if (m_level == nil)
		return;
	if ((gLevelMemory.GetFreeMemory() < 64 * 1024 || gLevelMemory.GetLargestFreeBlock() < 512) && mFade == 0)
		FreeLevelModels();
	if (m_request && !CdStreamGetStatus(4))
		cWorldStream::Instance()->StreamingCallback(m_request);
	if (mFade) {
		mFade = mFade - CTimer::GetTimeStepNonClipped() * gFadeSpeed;
		if (mFade >= 512) {
			mFade = 511;
			gFadeSpeed = -gFadeSpeed;
		}
		if (mFade <= 0) {
			if (gFadeForever) {
				mFade = 1 - mFade;
				gFadeSpeed = -gFadeSpeed;
			} else
				RemoveOldSectorModels();
		}
	} else
		FreeDeletedModels();

	CVector pos = TheCamera.GetPosition();
	if (m_current->x <= 0)
		LoadScene(pos);
	float currentDist;
	{
		CVector dist = GetSectorPosition(m_current->x, m_current->y) - pos;
		currentDist = dist.Magnitude2D();
	}
	float nextDist = FLT_MAX;
	if (m_next->x > 0 && m_next->loaded &&
		IsAreaAvailable(m_next->x / WORLDSTREAM_AREA_SIZE, m_next->y / WORLDSTREAM_AREA_SIZE)) {
		CVector dist = GetSectorPosition(m_next->x, m_next->y) - pos;
		nextDist = dist.Magnitude2D();
	}
	float streamDist = FLT_MAX;
	if (m_stream->x > 0 && m_stream->loaded && IsStreamingComplete() &&
		IsAreaAvailable(m_stream->x / WORLDSTREAM_AREA_SIZE, m_stream->y / WORLDSTREAM_AREA_SIZE)) {
		CVector dist = GetSectorPosition(m_stream->x, m_stream->y) - pos;
		streamDist = dist.Magnitude2D();
		if (streamDist < nextDist && mFade == 0) {
			nextDist = streamDist;
			_STL::swap(m_stream, m_next);
		}
	}
	if (nextDist < currentDist || !m_current->loaded && nextDist < FLT_MAX)
		SwapToStreamedSector();
	if (streamDist < nextDist)
		return;
	if (m_interior && m_current->x > 0 && m_current->loaded)
		return;
	if (m_stream->numLists)
		return;
	if (m_streamArea->numLists)
		return;
	if (m_swapsRequested)
		return;
	if (!IsStreamingComplete()) {
		PollStreaming(false);
		Validate();
	} else if (FindPlayerPed()) {
		CVector ahead =
			pos + TheCamera.GetForward() * 50.0f + CWorld::Players[CWorld::PlayerInFocus].GetSpeed() * 150.0f;
		int32 y = GetSectorY(ahead.y);
		int32 x = GetSectorX(ahead.x, y);
		Stream(x, y);
		UpdateBlips();
		Validate();
	}
}

void
cWorldStream::FreeLevelModels()
{
	RemoveOldSectorModels();
	FreeAllDeletedModels();
	for (int32 i = 0; i < m_level->numResources; i++) {
		if (m_level->resources[i].allocation)
			FreeModel(m_level->resources[i].allocation);
		m_level->resources[i].allocation = nil;
	}
}

void
cWorldStream::RemoveOldSectorModels()
{
	if (m_level == nil)
		return;
	mFade = 0;
	if (m_next->active) {
		sSector **sector = m_next->sectors;
		sSector **end = sector + m_next->numSectors;
		for (; sector != end; sector++)
			if (*sector) {
				sResourceData *res = (*sector)->resources;
				sResourceData *resEnd = res + (*sector)->numResources;
				for (; res != resEnd; res++) {
					sResource *resource = &m_level->resources[res->id];
					if (resource->data == res->data) {
						resource->data = nil;
						if (resource->allocation) {
							DeleteLater(resource->allocation);
							resource->allocation = nil;
						}
					}
				}
			}
		m_next->active = false;
	}
	RemoveOldArea();
}

void
cWorldStream::RemoveOldArea()
{
	if (m_nextArea->buffer && m_nextArea->active) {
		ForgetArea(m_nextArea->GetData());
		m_nextArea->active = false;
		Validate();
	}
}

bool
cWorldStream::StreamBuildingSwaps()
{
	Validate();
	if (mFade)
		return false;
	CancelStreaming(true);
	m_swapsRequested = true;
	Stream(m_current->x, m_current->y);
	Validate();
	return true;
}

void
cWorldStream::CheckForInteriors(int32 swap)
{
	if (m_level == nil)
		return;
	m_interior = nil;
	for (sInterior *interior = m_level->interiors; interior != m_level->interiors + m_level->numInteriors; interior++) {
		if (m_swapStates[interior->swap] == interior->state) {
			if (m_interior == nil)
				m_interior = interior;
			else if (interior->swap == swap) {
				m_swapStates[m_interior->swap] = 0;
				m_interior = interior;
			}
		}
	}
}

uint32
cWorldStream::GetSwapBuildingIndex(int32 swap)
{
	Validate();
	for (int32 i = 0; i < m_level->numSwapBuildings; i++)
		if (m_level->swapBuildings[i].building && swap == m_level->swapBuildings[i].id)
			return CPools::GetBuildingPool()->GetJustIndex_NoFreeAssert(m_level->swapBuildings[i].building);
	return 0xFFFFFFFF;
}

void
cWorldStream::GetSwapBuildingSphere(int32 swap, CVector *pos, float *radius)
{
	Validate();
	for (int32 i = 0; i < m_level->numSwapBuildings; i++)
		if (m_level->swapBuildings[i].building && swap == m_level->swapBuildings[i].id) {
			CBuilding *building = m_level->swapBuildings[i].building;
			*radius = building->GetBoundRadius();
			*pos = *building * CVector(building->GetColModel()->boundingSphere.center);
			return;
		}
	*radius = 0.0f;
	pos->x = 0.0f;
	pos->y = 0.0f;
	pos->z = 0.0f;
	pos->w = 1.0f;
}

void
cWorldStream::SetSwapBuildingState(int32 swap, int32 value)
{
	bool found = false;

	Validate();
	for (int32 i = 0; i < m_level->numSwapBuildings; i++)
		if (m_level->swapBuildings[i].building) {
			if (swap == m_level->swapBuildings[i].id) {
				if (value == 0) {
					found = true;
					SwapBuilding(m_level->swapBuildings[i].swap, 0);
					m_level->swapBuildings[i].building->ReplaceWithNewModel(m_level->swapBuildings[i].modelOff);
				} else if (m_level->swapBuildings[i].state == value) {
					found = true;
					SwapBuilding(m_level->swapBuildings[i].swap, value);
					m_level->swapBuildings[i].building->ReplaceWithNewModel(m_level->swapBuildings[i].modelOn);
				}
			} else if (found == true) {
				Validate();
				return;
			}
		}
}

void
cWorldStream::ResetSwapBuildings()
{
	Validate();
	for (int32 i = 0; i < m_level->numSwapBuildings; i++)
		if (m_level->swapBuildings[i].building) {
			SwapBuilding(m_level->swapBuildings[i].swap, 0);
			m_level->swapBuildings[i].building->ReplaceWithNewModel(m_level->swapBuildings[i].modelOff);
		}
}

bool
cWorldStream::SwapBuilding(int32 swap, int32 state)
{
	Validate();
	if (m_swapStates[swap] != state) {
		m_swapStates[swap] = state;
		m_stream->loaded = false;
		m_next->loaded = false;
		m_current->loaded = false;
		CheckForInteriors(swap);
		Validate();
		return true;
	}
	return false;
}

void
cWorldStream::QueueBuildingSwaps()
{
	Validate();
	sBuildingSwap *first = m_stream->sectors[0]->swaps;
	sBuildingSwap *swap = first + m_stream->sectors[0]->numSwaps;
	while (swap-- != first) {
		bool on = false;
		if (swap->type == SWAP_BY_TIME_ALWAYS)
			on = true;
		else if (swap->type & SWAP_BY_TIME)
			on = CClock::GetIsTimeInRange(swap->state, swap->type & 0x7F);
		else if (swap->state == m_swapStates[swap->type])
			on = true;
		if (on) {
			m_queue[m_numQueued].kind = STREAMKIND_SECTOR;
			m_queue[m_numQueued].header = &m_level->rows[0].sectors[swap->id];
			m_numQueued++;
		}
	}
	Validate();
}

inline sAnimatedMatrix *
cWorldStream::GetAnimated(int32 i)
{
	return &m_animated[i];
}

void
cWorldStream::SwapToStreamedSector()
{
	bool newArea = false;

	Validate();
	CVector offset = GetSectorPosition(m_next->x, m_next->y);
	_STL::swap(m_current, m_next);
	UpdateBlips();
	int32 areaX = m_current->x / WORLDSTREAM_AREA_SIZE;
	int32 areaY = m_current->y / WORLDSTREAM_AREA_SIZE;
	if (m_level->GetArea(areaX, areaY)) {
		if (!m_currentArea->Is(areaX, areaY)) {
			if (IsStreamingComplete() && m_streamArea->Is(areaX, areaY))
				_STL::swap(m_nextArea, m_streamArea);
			newArea = true;
			_STL::swap(m_currentArea, m_nextArea);
		} else
			newArea = !m_currentArea->active;
	} else {
		_STL::swap(m_currentArea, m_nextArea);
		m_currentArea->Clear();
	}
	if (m_next->x > 0 && m_next->active && !m_swapsRequested && TheCamera.GetScreenFadeStatus() != FADE_2 &&
		!TheCamera.Get_Just_Switched_Status()) {
		if (mFade > 0)
			mFade = 510 - mFade;
		else
			mFade = 479;
	} else
		RemoveOldSectorModels();

	if (mFade > 0)
		for (int32 i = 0; i < m_next->numSectors; i++)
			if (m_next->sectors[i]) {
				sResourceData *res = m_next->sectors[i]->resources;
				sResourceData *resEnd = res + m_next->sectors[i]->numResources;
				for (; res != resEnd; res++)
					m_level->GetResource(res->id)->data = nil;
			}
	for (sSector **sector = m_current->sectors; sector != m_current->sectors + m_current->numSectors; sector++) {
		sResourceData *res = (*sector)->resources;
		sResourceData *resEnd = res + (*sector)->numResources;
		for (; res != resEnd; res++) {
			sResource *resource = &m_level->resources[res->id];
			resource->data = res->data;
			resource->origin = 0x40000000 | m_current->y << 16 | m_current->x;
			if (resource->allocation) {
				DeleteLater(resource->allocation);
				resource->allocation = nil;
			}
		}
	}
	m_current->active = true;
	if (newArea) {
		UseArea(m_currentArea->GetData(), areaY << 16 | areaX);
		m_currentArea->active = true;
	}
	sInstance *instEnd = m_current->sectors[0]->passes[WORLDSTREAM_NUM_PASSES];
	for (sInstance *inst = m_current->sectors[0]->passes[0]; inst != instEnd; inst++) {
		if (m_level->resources[inst->resource].data == nil)
			inst->hidden = true;
		else {
			inst->hidden = false;
			for (sBuildingSwap *swap = m_level->swaps; swap != m_level->swaps + m_level->numSwaps; swap++)
				if (swap->id == inst->GetId()) {
					if (swap->type == SWAP_BY_TIME_ALWAYS)
						inst->hidden = true;
					else if ((swap->type & SWAP_BY_TIME) == 0)
						inst->hidden = m_swapStates[swap->type] != swap->state;
					else
						inst->hidden = !CClock::GetIsTimeInRange(swap->state, swap->type & 0x7F);
				}
		}
	}
	if (mFade > 0)
		for (sSector **sector = m_next->sectors; sector != m_next->sectors + m_next->numSectors; sector++)
			if (*sector) {
				sResourceData *res = (*sector)->resources;
				sResourceData *resEnd = res + (*sector)->numResources;
				for (; res != resEnd; res++)
					if (m_level->GetResource(res->id)->data == nil)
						m_level->GetResource(res->id)->data = res->data;
			}
	Validate();
	for (int32 pass = 0; pass < WORLDSTREAM_NUM_PASSES; pass++) {
		sInstance *inst = m_current->sectors[0]->passes[pass];
		sInstance *instEnd = m_current->sectors[0]->passes[pass + 1];
		for (; inst != instEnd && (inst->idBits & 0x7FFF) < WORLDSTREAM_NUM_ANIMATED; inst++) {
			sAnimatedMatrix *anim = GetAnimated(inst->GetId());
			if (!anim->active) {
				RslMatrix *matrix = inst->matrix;
				inst->matrix = nil;
				anim->active = true;
				if (matrix == nil)
					matrix = (RslMatrix *)inst->ownMatrix;
				anim->matrix.rx = matrix->right.x;
				anim->matrix.ry = matrix->right.y;
				anim->matrix.rz = matrix->right.z;
				anim->matrix.fx = matrix->up.x;
				anim->matrix.fy = matrix->up.y;
				anim->matrix.fz = matrix->up.z;
				anim->matrix.ux = matrix->at.x;
				anim->matrix.uy = matrix->at.y;
				anim->matrix.uz = matrix->at.z;
				anim->matrix.px = matrix->pos.x + offset.x;
				anim->matrix.py = matrix->pos.y + offset.y;
				anim->matrix.pz = matrix->pos.z;
				anim->scale.x = anim->matrix.GetRight().Magnitude();
				anim->scale.y = anim->matrix.GetForward().Magnitude();
				anim->scale.z = anim->matrix.GetUp().Magnitude();
				anim->matrix.GetRight() *= 1.0f / anim->scale.x;
				anim->matrix.GetForward() *= 1.0f / anim->scale.y;
				anim->matrix.GetUp() *= 1.0f / anim->scale.z;
				anim->matrix.GetPosition() -=
					Multiply3x3(CVector(m_level->animatedCentres[inst->GetId()]), anim->matrix);
				CMatrix inverse;
				Invert(anim->matrix, inverse);
				RslV4 &sphere = anim->sphere;
				sphere.x = inst->GetBound(0);
				sphere.y = inst->GetBound(1);
				sphere.z = inst->GetBound(2);
				sphere.w = inst->GetBound(3) * 1.1f;
				(RslV3 &)sphere = inverse * CVector((RslV3 &)sphere);
				if (!anim->changed)
					anim->original = anim->matrix;
			}
		}
	}
}

void
cWorldStream::SetViewMatrix()
{
	CVector offset;
	CVector pos = GetSectorPosition(m_current->x, m_current->y);
	offset.x = -pos.x;
	offset.y = -pos.y;
	offset.z = -pos.z;
	gCurrentViewOffs = offset;
	SetViewOffset(offset);
}

void
PS2WorldStreamDepthMask(bool on)
{
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)!on);
}

// name ours, GU_* are the values of the PSP version
void
PS2AlphaFunc(int32 func, int32 ref, int32 mask, bool writeColour)
{
	uint64 test = 1;
	switch (func) {
	case GU_NEVER: break;
	case GU_ALWAYS: test |= 1 << 1; break;
	case GU_EQUAL: test |= 4 << 1; break;
	case GU_NOTEQUAL: test |= 7 << 1; break;
	case GU_LESS: test |= 2 << 1; break;
	case GU_LEQUAL: test |= 3 << 1; break;
	case GU_GREATER: test |= 6 << 1; break;
	case GU_GEQUAL: test |= 5 << 1; break;
	}
	test |= (ref >> 1 & 0xFF) << 4;
	if (writeColour)
		test |= 1 << 12;
	test |= 1 << 16;
	test |= 2 << 17;
	SetGSRegister(&gDisplayList, 0x47, test);
}

void
PS2VehicleAlphaFunc()
{
	PS2AlphaFunc(GU_GEQUAL, 240, 255, true);
}

void
AlphaFuncReset() // 0x23E498
{
	PS2AlphaFunc(GU_GEQUAL, 16, 255, false);
}

void
PS2SetDecal(bool on)
{
} // 0x2006D8, empty in this version; name ours

void
PS2SetDepthOffset(float offset) // name ours
{
	if (offset == 0.0f)
		EnableDepthOffset(false);
	else {
		EnableDepthOffset(true);
		SetDepthRange(0.01f - offset * 0.000001f, 0.99f - offset * 0.000001f);
	}
}

inline void
cWorldStream::SetDepthOffset(float offset)
{
	m_depthOffset = offset;
	PS2SetDepthOffset(m_depthOffset);
}
inline void
cWorldStream::SetDecal(bool on)
{
	m_decal = on;
	PS2SetDecal(on);
}

inline void
cWorldStream::SetupPass(int32 pass)
{
	PS2AlphaFunc(GU_GEQUAL, 16, 255, false);
	switch (pass) {
	case 0:
		SetDecal(true);
		SetDepthOffset(-4.0f);
		break;
	case 1: SetDepthOffset(-4.0f); break;
	case 2: SetDepthOffset(-2.0f); break;
	case 5:
		PS2WorldStreamDepthMask(true);
		SetDepthOffset(2.0f);
		SetDecal(true);
		break;
	case 6:
		SetDecal(true);
		PS2AlphaFunc(GU_GEQUAL, 16, 255, false);
		RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
		RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDONE);
		SetDepthOffset(2.0f);
		PS2WorldStreamDepthMask(true);
		break;
	case 7: break;
	}
}

inline void
cWorldStream::FinishPass(int32 pass)
{
	switch (pass) {
	case 0:
		SetDecal(false);
		SetDepthOffset(0.0f);
		break;
	case 1: SetDepthOffset(0.0f); break;
	case 2:
		SetDepthOffset(0.0f);
		PS2AlphaFunc(GU_GEQUAL, 16, 255, false);
		break;
	case 5:
		PS2WorldStreamDepthMask(false);
		SetDepthOffset(0.0f);
		SetDecal(false);
		break;
	case 6:
		PS2AlphaFunc(GU_GEQUAL, 16, 255, false);
		RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
		RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
		SetDecal(false);
		SetDepthOffset(0.0f);
		PS2WorldStreamDepthMask(false);
		break;
	case 7: PS2AlphaFunc(GU_GEQUAL, 16, 255, false); break;
	}
}

inline void
cWorldStream::ResetPassState()
{
	SetDecal(false);
	PS2WorldStreamDepthMask(false);
	SetDepthOffset(0.0f);
	gGSDevice.Flush();
	gGSDevice.SetWrap(0, 0);
	PS2AlphaFunc(GU_GEQUAL, 16, 255, false);
}

sInstance *gSkipInstance = nil;  // 0x48701C, never written
float gBoundScale = 1.02f;  // 0x487020
int32 gFullAmbient = true;  // 0x487024
int32 gMaxSorted = 0;   // 0x487028, most transparent instances so far

void
cWorldStream::AddSorted(sInstance *instance, int32 pass, int32 alpha, bool old)
{
	if (gDisplayList.GetFree() <= 0x12BFF)
		return;
	RslV4 bound;
	bound.x = instance->GetBound(0);
	bound.y = instance->GetBound(1);
	bound.z = instance->GetBound(2);
	bound.w = instance->GetBound(3) * gBoundScale;
	if (TheCamera.IsSphereVisible(CVector(bound.x, bound.y, bound.z), bound.w)) {
		sSortedInstance *sorted = m_sortedEnd;
		sorted->instance = instance;
		sorted->pass = pass;
		sorted->alpha = alpha;
		sorted->old = old;
		sorted->dynamic = false;
		sorted->dist = (CVector(bound.x, bound.y, bound.z) - TheCamera.GetPosition()).MagnitudeSqr();
		sorted->visible = GetCurrentVisibility();
		m_sortedEnd++;
	}
}

void
EnableAlphaBlending(int32 on)
{
	SetPrimitiveBits(0, 0x40, on);
} // 0x200760
void
EnableTextureMapping(int32 on)
{
	SetPrimitiveBits(0, 0x10, on);
} // 0x200788

inline void
cWorldStream::RenderIfVisible(sInstance *instance)
{
	if (gDisplayList.GetFree() <= 0x12BFF)
		return;
	RslV4 bound;
	bound.x = instance->GetBound(0);
	bound.y = instance->GetBound(1);
	bound.z = instance->GetBound(2);
	bound.w = instance->GetBound(3);
	if (TheCamera.IsSphereVisible(CVector(bound.x, bound.y, bound.z), bound.w)) {
		if (instance == gSkipInstance)
			return;
		RenderInstance(instance);
	}
}

inline void
cWorldStream::AddSorted(sDynamicItem *item)
{
	if (gDisplayList.GetFree() <= 0x12BFF)
		return;
	m_sortedEnd->dist = item->dist;
	m_sortedEnd->instance = (sInstance *)item;
	m_sortedEnd->pass = 7;
	m_sortedEnd->alpha = 255;
	m_sortedEnd->old = false;
	m_sortedEnd->dynamic = true;
	m_sortedEnd++;
}

inline void
cWorldStream::RenderDynamics(int32 pass)
{
	if (pass >= 6) {
		for (int32 i = (int16)m_dynamicLists[pass]; i >= 0; i = (int16)m_dynamics[i].next) {
			AddSorted(&m_dynamics[i]);
		}
	} else {
		for (int32 i = (int16)m_dynamicLists[pass]; i >= 0; i = (int16)m_dynamics[i].next)
			RenderDynamic(&m_dynamics[i]);
	}
}

inline void
SetCurrentViewOffset(const CVector &offset) // name ours
{
	SetViewOffset(offset);
	gCurrentViewOffs = offset;
}
struct sUnalignedMatrix {
	float f[4][4];
}; // name ours

void
cWorldStream::Render(int32 pass)
{
	cVolatileRam::msInstance.WaitForLock();
	if (pass == 0) {
		m_scroll1 += 0.05f;
		if (m_scroll1 >= 1.0f)
			m_scroll1 -= 1.0f;
		m_scroll2 += 0.05f;
		if (m_scroll2 >= 1.0f)
			m_scroll2 -= 1.0f;
	}
	if (m_current->x <= 0)
		return;

	if (m_current->height != -gCurrentViewOffs.z) {
		float diff = m_current->height + gCurrentViewOffs.z;
		sInstance *end = m_current->sectors[0]->passes[WORLDSTREAM_NUM_PASSES];
		for (sInstance *inst = m_current->sectors[0]->passes[0]; inst != end; inst++)
			inst->ownMatrix[14] += diff;
		m_current->height = -gCurrentViewOffs.z;
	}

	int32 firstPass = 0, lastPass = WORLDSTREAM_NUM_PASSES;
	switch (pass) {
	case 0:
		firstPass = 0;
		lastPass = 4;
		break;
	case 1:
		firstPass = 4;
		lastPass = 6;
		break;
	case 2: firstPass = 6; break;
	}

	CVector offset = -GetSectorPosition(m_current->x, m_current->y);
	{
		for (int32 i = firstPass; i < lastPass; i++) {
			sInstance *inst = m_current->sectors[0]->passes[i];
			sInstance *end = m_current->sectors[0]->passes[i + 1];
			for (; inst != end && (inst->idBits & 0x7FFF) < WORLDSTREAM_NUM_ANIMATED; inst++) {
				sAnimatedMatrix *anim = GetAnimated(inst->idBits & 0x7FFF);
				if (anim->changed) {
					CMatrix matrix(anim->original);
					matrix.GetPosition() = anim->original * CVector(m_level->animatedCentres[inst->idBits & 0x7FFF]);
					matrix.GetRight() *= anim->scale.x;
					matrix.GetForward() *= anim->scale.y;
					matrix.GetUp() *= anim->scale.z;
					offset.z += m_current->height + gCurrentViewOffs.z;
					matrix.Translate(offset.x, offset.y, offset.z);
					matrix.rw = matrix.fw = matrix.uw = 0.0f;
					matrix.pw = 1.0f;
					*(sUnalignedMatrix *)inst->ownMatrix = *(sUnalignedMatrix *)&matrix;
					CVector centre = anim->original * CVector(anim->centre);
					inst->bound[0] = FloatToHalf(centre.x);
					inst->bound[1] = FloatToHalf(centre.y);
					inst->bound[2] = FloatToHalf(centre.z);
					inst->bound[3] = FloatToHalf(anim->sphere.w);
				}
			}
		}
	}

	RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)true);
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
	DeActivateDirectional();
	SetAmbientColours();
	CVector currentOffset = -GetSectorPosition(m_current->x, m_current->y);
	cGuList list; // not used
	gWorldAmbient = ToByte(pTimeCycle->m_fCurrentAmbientRed) << 16 | ToByte(pTimeCycle->m_fCurrentAmbientGreen) << 8 |
		ToByte(pTimeCycle->m_fCurrentAmbientBlue);
	SetAmbient(gWorldAmbient >> 16, gWorldAmbient >> 8, gWorldAmbient, 1, 1);
	SetDiffuse(gWorldDiffuse >> 16, gWorldDiffuse >> 8, gWorldDiffuse);
	EnableTextureMapping(1);
	SetVertexFormat(VERTEXFORMAT_PRELIT);
	SetMaterialColour(0x80FFFFFF);
	SetShader(GetDisplayState()->shader);
	SetClipping(false);
	if (pass == 0)
		m_sortedEnd = m_sorted;

	CVector oldOffset = -GetSectorPosition(m_next->x, m_next->y);
	m_current->numLists = 3;
	m_currentArea->numLists = 3;
#ifdef LCS_LIBRW
	sResource *levelResources = nil;
	if (IsWholeCityDrawn(this)) {
		if (pass == 0)
			UpdateWholeCity(this);
		// the streaming waits for the sector that is faded out, as if it were drawn
		if (mFade > 0 && m_next->x > 0) {
			m_next->numLists = 3;
			if (m_nextArea->active)
				m_nextArea->numLists = 3;
		}
		levelResources = SetWholeCityResources(this, nil);
		currentOffset = CVector(0.0f, 0.0f, 0.0f);
		SetCurrentViewOffset(currentOffset);
		for (int32 i = firstPass; i < lastPass; i++) {
			if (i < 6)
				SetupPass(i);
			int32 next = -1;
			RslV4 bound;
			while (sInstance *inst = NextOfWholeCity(i, &next, &bound)) {
				if (i < 6)
					RenderInstance(inst);
				else if (m_sortedEnd != m_sorted + WORLDSTREAM_NUM_SORTED) {
					sSortedInstance *sorted = m_sortedEnd++;
					sorted->instance = inst;
					sorted->pass = i;
					sorted->alpha = 255;
					sorted->old = false;
					sorted->dynamic = false;
					sorted->dist = (CVector(bound.x, bound.y, bound.z) - TheCamera.GetPosition()).MagnitudeSqr();
					sorted->visible = GetCurrentVisibility();
					// Pass 6 is light and comes first, so that plants behind it cover it. Those from which the original
					// has nothing yet come before it.
					if (i == 7 && sorted->dist > SQR(150.0f))
						sorted->pass = WHOLECITY_FAR_PASS;
				}
			}
			RenderDynamics(i);
			FinishPass(i);
		}
		ResetPassState();
	} else
#endif
		if (mFade > 0 && m_next->x > 0) {
		m_next->numLists = 3;
		if (m_nextArea->active)
			m_nextArea->numLists = 3;
		int32 alpha = mFade < 255 ? mFade : Min(255, 512 - mFade);
		sInstance *old = m_next->sectors[0]->passes[firstPass];
		sInstance *inst = m_current->sectors[0]->passes[firstPass];
		for (int32 i = firstPass; i < lastPass; i++) {
			if (i < 6)
				SetupPass(i);
			sInstance *oldEnd = m_next->sectors[0]->passes[i + 1];
			sInstance *end = m_current->sectors[0]->passes[i + 1];
			if (mFade >= 255) {
				gCurrentViewOffs = oldOffset;
				SetCurrentViewOffset(oldOffset);
				while (inst != end || old != oldEnd) {
					while (inst != end && (old == oldEnd || inst->GetId() < old->GetId())) {
						if (!inst->hidden)
							AddSorted(inst, i, alpha, false);
						inst++;
					}
					if (i >= 6) {
						while (old != oldEnd && (inst == end || old->GetId() < inst->GetId())) {
							if (!old->hidden)
								AddSorted(old, i, 255, true);
							old++;
						}
						while (inst != end && old != oldEnd && old->id == inst->id) {
							if (!old->hidden)
								AddSorted(inst, i, 255, false);
							else if (!inst->hidden)
								AddSorted(inst, i, alpha, false);
							inst++;
							old++;
						}
					} else {
						while (old != oldEnd && (inst == end || old->GetId() < inst->GetId())) {
							if (!old->hidden)
								RenderIfVisible(old);
							old++;
						}
						while (inst != end && old != oldEnd && old->id == inst->id) {
							if (!old->hidden)
								RenderIfVisible(old);
							else if (!inst->hidden)
								AddSorted(inst, i, alpha, false);
							inst++;
							old++;
						}
					}
				}
				gCurrentViewOffs = currentOffset;
				SetViewOffset(currentOffset);
				gCurrentViewOffs = currentOffset;
			} else {
				while (inst != end || old != oldEnd) {
					if (i >= 6) {
						while (inst != end && (old == oldEnd || inst->GetId() < old->GetId())) {
							if (!inst->hidden)
								AddSorted(inst, i, 255, false);
							inst++;
						}
						while (old != oldEnd && (inst == end || old->GetId() < inst->GetId())) {
							if (!old->hidden)
								AddSorted(old, i, alpha, true);
							old++;
						}
						while (inst != end && old != oldEnd && old->id == inst->id) {
							if (!inst->hidden)
								AddSorted(inst, i, 255, false);
							else if (!old->hidden)
								AddSorted(inst, i, alpha, false);
							inst++;
							old++;
						}
					} else {
						while (inst != end && (old == oldEnd || inst->GetId() < old->GetId())) {
							if (!inst->hidden)
								RenderIfVisible(inst);
							inst++;
						}
						while (old != oldEnd && (inst == end || old->GetId() < inst->GetId())) {
							if (!old->hidden)
								AddSorted(old, i, alpha, true);
							old++;
						}
						while (inst != end && old != oldEnd && old->id == inst->id) {
							if (!inst->hidden)
								RenderIfVisible(inst);
							else if (!old->hidden)
								AddSorted(inst, i, alpha, false);
							inst++;
							old++;
						}
					}
				}
			}
			RenderDynamics(i);
			FinishPass(i);
		}
		ResetPassState();
	} else {
		Validate();
		sInstance *inst = m_current->sectors[0]->passes[firstPass];
		for (int32 i = firstPass; i < lastPass; i++) {
			if (i < 6)
				SetupPass(i);
			sInstance *end = m_current->sectors[0]->passes[i + 1];
			if (i < 6) {
				for (; inst != end; inst++)
					if (!inst->hidden)
						RenderIfVisible(inst);
			} else {
				for (; inst != end; inst++)
					if (!inst->hidden)
						AddSorted(inst, i, 255, false);
			}
			RenderDynamics(i);
			FinishPass(i);
		}
		ResetPassState();
	}

	if (pass == 2) {
		//! MAYBE: MaxV in place of Max is chosen for the match
		gMaxSorted = MaxV(gMaxSorted, (int32)(m_sortedEnd - m_sorted));
		_STL::sort(m_sorted, m_sortedEnd);
		int32 currentPass = -1;
		int32 alpha = 255;
		int32 alphaRef = 240;
		int32 old = false;
		for (sSortedInstance *sorted = m_sorted; sorted != m_sortedEnd; sorted++) {
			if (sorted->old != old) {
				old = sorted->old;
				if (old)
					SetCurrentViewOffset(oldOffset);
				else {
					SetViewOffset(currentOffset);
					gCurrentViewOffs = currentOffset;
				}
			}
			if (sorted->alpha != alpha) {
				alpha = sorted->alpha;
				GetDisplayState()->material->SetAlpha(alpha);
				alphaRef = ClampInt(alpha - 16, 0, 240);
			}
			if (sorted->pass != currentPass) {
				if (currentPass != -1)
					FinishPass(currentPass);
				currentPass = sorted->pass;
				SetupPass(currentPass);
				if (currentPass == 7 REPLAY(|| currentPass == WHOLECITY_FAR_PASS))
					PS2AlphaFunc(GU_GEQUAL, alphaRef, 255, true);
			}
			if (sorted->dynamic)
				RenderDynamic((sDynamicItem *)sorted->instance);
			else
				RenderInstance(sorted->instance);
		}
	}
#ifdef LCS_LIBRW
	if (levelResources) {
		SetWholeCityResources(this, levelResources);
		currentOffset = -GetSectorPosition(m_current->x, m_current->y);
	}
#endif
	PS2AlphaFunc(GU_GREATER, 16, 255, false);
	PS2WorldStreamDepthMask(false);
	PS2SetDepthOffset(m_depthOffset = 0.0f);
	SetViewOffset(currentOffset);
	gCurrentViewOffs = currentOffset;
	if (gFullAmbient)
		SetAmbient(128, 128, 128, 0, 0);
	else
		SetAmbient(255, 255, 255, 0, 0);
	GetDisplayState()->material->SetAlpha(255);
	SetDiffuse(0, 0, 0);
}

// The raster as it is in VCS (display.h has the form of LCS); names of the new members ours
struct sLevelTexture { // size 0x10
	int32 unk_0;
	union {
		uint32 flags2; // 0x04
		struct {
			uint32 unk_4 : 24;
			uint32 scrollU : 2;
			uint32 scrollV : 2;
		}; // how the texture moves
	};
	uint32 data; // 0x08, address of the pixels; not used here
	int32 flags; // 0x0C, as in LCS
	int32 GetWrapU() { return flags >> 18 & 1; }
	int32 GetWrapV() { return flags >> 19 & 1; }
	uint32 GetNumMipmaps() { return (uint32)flags >> 20 & 0xF; }
	bool IsScrolling() { return (flags2 & 0x0F000000) != 0; }
};
enum { SCROLL_NONE, SCROLL_SMOOTH, SCROLL_STEPS, SCROLL_NEVER };

// 0x2407B8: such textures are lit with the brightness of the sprites
static void
SetTextureScroll(sLevelTexture *texture, float scrollU, float scrollV, float scaleU, float scaleV, uint32 *lastMode,
	bool *matrixChanged, bool *ambientChanged)
{
	uint32 mode = 0;
	if (texture->scrollV || texture->scrollU << 2)
		mode = 1;
	if (mode == *lastMode)
		return;
	if (mode == 0)
		SetTextureScale(scaleU, scaleV);
	else {
		uint32 u = texture->flags2 >> 24 & 3;
		uint32 v = texture->flags2 >> 26 & 3;
		float offsetU = 0.0f, offsetV = 0.0f;
		if (u == SCROLL_SMOOTH)
			offsetU = scrollU;
		if (v == SCROLL_SMOOTH)
			offsetV = scrollV;
		if (u == SCROLL_STEPS)
			offsetU = (int32)(scrollU * 2.0f) * 0.25f;
		if (v == SCROLL_STEPS)
			offsetV = (int32)(scrollV * 2.0f) * 0.25f;
		if (u == SCROLL_NEVER || v == SCROLL_NEVER)
			SetTextureScale(scaleU, scaleV);
		else {
			cTextureMatrix matrix;
			matrix.Set(scaleU, offsetU, scaleV, offsetV);
			Draw3DSetTextureMatrix(&matrix);
			*matrixChanged = true;
		}
		int32 colour = ToByte(pTimeCycle->m_fCurrentSpriteBrightness);
		GetDisplayState()->material->SetAmbient(colour, colour, colour, 1, 1);
		*ambientChanged = true;
	}
	*lastMode = mode;
}

// DMA tag `ret`
inline void
EndList(uint8 *tag)
{
	*(uint64 *)tag = 0x60000000;
	((uint32 *)tag)[2] = 0;
	((uint32 *)tag)[3] = 0;
}

#ifdef LCS_LIBRW
static gfx::Mesh *gWorldMesh; // the vertices of `model`
#endif

bool
cWorldStream::RenderModel(sModelData *model, bool clip)
{
	if (gDisplayList.GetFree() <= 0x12BFF)
		return true;
	sModelStrip *strip = model->strips;
	sModelStrip *end = strip + model->numStrips;
	uint8 *data = (uint8 *)strip + model->stripsSize;
	uint32 lastMode = 0xFFFFFFFF;
	bool matrixChanged = false;
	bool ambientChanged = false;
#ifdef LCS_LIBRW
	sWorldStrips strips(gWorldMesh);
#endif

	while (strip != end) {
		if (clip) {
			RslV4 bound[2];
			bound[0].x = strip->boundMin[0];
			bound[0].y = strip->boundMin[1];
			bound[0].z = strip->boundMin[2];
			bound[1].x = strip->boundMax[0];
			bound[1].y = strip->boundMax[1];
			bound[1].z = strip->boundMax[2];
			ScaleV4(&bound[0], 1.0f / 32768.0f);
			ScaleV4(&bound[1], 1.0f / 32768.0f);
			bound[0].w = 1.0f;
			bound[1].w = 1.0f;
			int32 visible = TestBound(bound, 1);
			if (visible == 0) {
				data += strip->size;
				strip++;
				continue;
			}
			SetClipping(visible == 2);
		}
		uint32 texId = strip->texture;
		if (texId != 0xFFFF && m_level->resources[texId].data) {
			sResource *resource = &m_level->resources[texId];
			cGSDevice *device = &gGSDevice;
			device->SetShaderConstantArrayVec4F(strip->unk_A);
			sLevelTexture *texture = (sLevelTexture *)resource->data;
#ifdef LCS_LIBRW
			if (!strips.DrawKept(strip, strip - model->strips, resource)) {
				RslRaster *raster = GetWorldTexture(resource);
				device->Flush();
				device->SetWrap(texture->GetWrapU(), texture->GetWrapV());
				float u = HalfToFloat(strip->uvScale[0]) * 2.0f;
				float v = HalfToFloat(strip->uvScale[1]) * 2.0f;
				if (texture->IsScrolling())
					SetTextureScroll(texture, m_scroll1, m_scroll2, u, v, &lastMode, &matrixChanged, &ambientChanged);
				else
					SetTextureScale(u, v);
				SetTexture((C_Texture *)raster, 1.0f);
				TakeGSRegisters(); // a model can have more than a hundred strips
				strips.Start(strip, strip - model->strips, resource);
			}
#else
			if (resource->allocation) {
				device->Flush();
				device->SetWrap(texture->GetWrapU(), texture->GetWrapV());
				float u = HalfToFloat(strip->uvScale[0]) * 2.0f;
				float v = HalfToFloat(strip->uvScale[1]) * 2.0f;
				if (texture->IsScrolling())
					SetTextureScroll(texture, m_scroll1, m_scroll2, u, v, &lastMode, &matrixChanged, &ambientChanged);
				else
					SetTextureScale(u, v);
				gDisplayList.AddCall(resource->allocation);
				ClearDirty(DIRTY_TEX0);
				SetTextureMipmaps(0, ((sLevelTexture *)resource->data)->GetNumMipmaps());
			} else {
				SetDirty(DIRTY_TEX0);
				ResetGSState();
				device->Flush();
				device->SetWrap(texture->GetWrapU(), texture->GetWrapV());
				float u = HalfToFloat(strip->uvScale[0]) * 2.0f;
				float v = HalfToFloat(strip->uvScale[1]) * 2.0f;
				if (texture->IsScrolling())
					SetTextureScroll(texture, m_scroll1, m_scroll2, u, v, &lastMode, &matrixChanged, &ambientChanged);
				else
					SetTextureScale(u, v);
				uint8 *start = gDisplayList.m_current;
				SetTexture((C_Texture *)texture, 1.0f);
				FlushGSRegisters();
				uint8 *listEnd = gDisplayList.m_current;
				uint32 size = listEnd - start + 16;
				if (size > gMinLevelList && size < gLevelMemory.GetLargestFreeBlock()) {
					EndList(listEnd);
					resource->allocation = gLevelMemory.Allocate(size);
					m_memoryUsed += cMainMemoryManager::Instance()->GetBlockSize(resource->allocation);
					memcpy(resource->allocation, start, size);
				}
			}
#endif
		} else
			SetTexture(nil, 1.0f);
		float offset = m_depthOffset;
		if (strip->decal) {
			PS2SetDepthOffset(offset + 2.0f);
			SetDecal(true);
		}
#ifdef LCS_LIBRW
		strips.Draw(strip - model->strips);
#else
		DrawStrip(data, strip->size >> 4);
#endif
		data += strip->size;
		if (strip->decal) {
			PS2SetDepthOffset(m_depthOffset);
			SetDecal(false);
		}
		strip++;
	}
#ifdef LCS_LIBRW
	if (strips.skipped) { // the state stays as if it had been set for each strip
		sResource *resource = &m_level->resources[strips.skipped->texture];
		sLevelTexture *texture = (sLevelTexture *)resource->data;
		gGSDevice.Flush();
		gGSDevice.SetWrap(texture->GetWrapU(), texture->GetWrapV());
		SetTextureScale(HalfToFloat(strips.skipped->uvScale[0]) * 2.0f, HalfToFloat(strips.skipped->uvScale[1]) * 2.0f);
		SetTexture((C_Texture *)GetWorldTexture(resource), 1.0f);
	}
#endif
	if (clip)
		SetClipping(false);
	if (ambientChanged)
		SetAmbient(gWorldAmbient >> 16, gWorldAmbient >> 8, gWorldAmbient, 1, 1);
	return matrixChanged | ambientChanged;
}

void
cWorldStream::RenderInstance(sInstance *instance)
{
	if (gDisplayList.GetFree() <= 0x12BFF)
		return;
	if (instance == nil)
		return;
	if (instance->resource == 0)
		return;
	sResource *resource = m_level->GetResource(instance->resource);
	sModelData *model = (sModelData *)resource->data;
	if (model == nil)
		return;
#ifdef LCS_LIBRW
	sWorldInstance still(instance, resource);
	if (still.kept)
		return;
#endif
	FlushState();
	SetWorldMatrix(instance->matrix ? instance->matrix : (RslMatrix *)instance->ownMatrix);
	RslV4 bound[2];
	bound[0].x = -1.0f;
	bound[0].y = -1.0f;
	bound[0].z = -1.0f;
	bound[0].w = 1.0f;
	bound[1].x = 1.0f;
	bound[1].y = 1.0f;
	bound[1].z = 1.0f;
	bound[1].w = 1.0f;
	int32 visible = TestBound(bound, 1);
	if (visible == 0)
		return;
#ifdef LCS_LIBRW
	gGSDevice.Flush();
	gWorldMesh = GetWorldMesh(resource);
	still.drawn = true;
#endif
	if (visible == 2) {
		RenderModel(model, true);
		return;
	}
	if (CDraw::ms_fFOV < 60.0f) {
		RenderModel(model, false);
		return;
	}
// nothing is recorded. As in the original below, a model that cannot be recorded (scrolling texture) is drawn twice:
// the attempt stays in the display list
#ifdef LCS_LIBRW
	if (RenderModel(model, false))
		RenderModel(model, false);
	gGSDevice.Flush();
#else
	bool useList = true;
	if (resource->allocation == nil) {
		gGSDevice.Flush();
		SetDirty(DIRTY_TEX1 | DIRTY_TEX0);
		ResetGSState();
		uint8 *start = gDisplayList.m_current;
		useList = !RenderModel((sModelData *)resource->data, false);
		if (useList) {
			uint8 *listEnd = gDisplayList.m_current;
			int32 size = listEnd - start + 16;
			if (size > (int32)gMinLevelList && size < gLevelMemory.GetLargestFreeBlock()) {
				EndList(listEnd);
				resource->allocation = gLevelMemory.Allocate(size);
				m_memoryUsed += cMainMemoryManager::Instance()->GetBlockSize(resource->allocation);
				memcpy(resource->allocation, start, size);
				gDisplayList.AllocQuads(1 - size / 16);
			} else
				useList = false;
		}
	}
	if (useList)
		CallDisplayList(resource->allocation);
	else
		RenderModel(model, false);
	gGSDevice.Flush();
	SetDirty(DIRTY_TEX1 | DIRTY_TEX0);
	ResetGSState();
#endif
}

void
cWorldStream::Validate()
{
}

void
cWorldStream::PollStreaming(bool wait)
{
	if (wait) {
		if (m_request) {
			do {
				CdStreamUpdate();
				DelayThread(1000);
			} while (CdStreamGetStatus(4));
			if (!m_cancel)
				cWorldStream::Instance()->StreamingCallback(m_request);
		}
		m_events = 0;
	} else if (m_events & (STREAMEVENT_COMPLETE | STREAMEVENT_ERROR))
		m_events = 0;
}

void
cWorldStream::StreamingCallback(cUmdRequest *request)
{
	int32 result = -1;

	UmdWait(request, &result);
	if (m_request != request || IsStreamingComplete())
		return;
	int32 kind = m_streamKind;
	m_request = nil;
	int32 expected = mStreamSectorLen;
	if (kind == STREAMKIND_SECTOR && mpHeader->ident == CHUNK_TEXLIST)
		expected -= sizeof(base::sChunkHeader);
	if (result < expected) {
		SignalError();
		return;
	}
	if (kind == STREAMKIND_SECTOR) {
		if (m_stream->numSectors == 0)
			return;
		base::sChunkHeader *header = mpHeader;
		sSector *sector = m_stream->sectors[m_stream->numSectors - 1];
		base::cRelocatableChunk chunk(header->ident, header->shrink);
		chunk.m_data = sector;
		chunk.Fixup(*header, sector);
#ifdef LCS_64
		if (sector)
			m_stream->sectors[m_stream->numSectors - 1] = MakeSectorObjects(*header, sector, m_stream->numSectors > 1);
#endif
		if (chunk.m_data == nil) {
			SignalError();
			return;
		}
		if (m_stream->numSectors == 1)
			QueueBuildingSwaps();
	} else if (kind == STREAMKIND_AREA)
		FixupArea(m_streamArea->buffer);
	m_streamKind = STREAMKIND_NONE;
	mpHeader = nil;
	if (m_numQueued) {
		m_numQueued--;
		ReadQueued(&m_queue[m_numQueued]);
		if (m_request == nil)
			SignalError();
	} else
		SignalComplete();
}

void
AreaCallback(cUmdRequest *request)
{
	cWorldStream::Instance()->StreamingCallback(request);
}

void
SectorCallback(cUmdRequest *request)
{
	cWorldStream::Instance()->StreamingCallback(request);
}

void
cWorldStream::ReadQueued(sStreamRequest *request)
{
	if (request)
		switch (request->kind) {
		case STREAMKIND_NONE: break;
		case STREAMKIND_SECTOR: ReadSector((base::sChunkHeader *)request->header); break;
		case STREAMKIND_AREA: ReadArea((sMapArea *)request->header); break;
		}
}

void
cWorldStream::ReadArea(sMapArea *area)
{
	if (area == nil)
		return;
	if (m_cancel)
		return;
	AcquireLock();
	if (m_request)
		PollStreaming(true);
	mpHeader = (base::sChunkHeader *)area;
	m_streamKind = STREAMKIND_AREA;
	mStreamSector = area->position;
	mStreamSectorLen = area->size;
	UmdSeek(m_file, mStreamSector, 0);
	m_request = CdFileReadAsync((int32)m_file, m_streamArea->buffer, mStreamSectorLen, 500, AreaCallback, nil);
	unk_221540(m_request, "World Area");
	m_events = STREAMEVENT_READING;
	ReleaseLock();
}

bool
cWorldStream::Stream(int32 x, int32 y)
{
	if (IsSectorAvailable(x, y))
		return true;
	cMenu::Instance()->UnloadCompressedTextures(false);
	int32 areaX = x / WORLDSTREAM_AREA_SIZE;
	int32 areaY = y / WORLDSTREAM_AREA_SIZE;
	StreamArea(areaX, areaY);
	if (!IsStreamingComplete())
		return true;
	if (m_streamArea->Is(areaX, areaY)) {
		if (m_nextArea->active)
			return false;
		_STL::swap(m_nextArea, m_streamArea);
	}
	if (!m_stream->buffer) {
		if (m_streamArea->numLists)
			return false;
		m_streamArea->Clear();
		m_stream->Clear();
		_STL::swap(m_streamArea->buffer, m_stream->buffer);
	}
	if (m_stream->numLists)
		return false;
	m_streamPosition = m_stream->buffer;
	m_numQueued = 0;
	m_stream->numSectors = 0;
	m_stream->height = 0.0f;
	m_stream->loaded = true;
	if (m_interior) {
		m_stream->x = m_interior->x;
		m_stream->y = m_interior->y;
		ReadSector(&m_level->rows[0].sectors[m_interior->sector]);
	} else {
		m_stream->x = x;
		m_stream->y = y;
		ReadSector(m_level->GetSector(x, y));
	}
	return true;
}

void
cWorldStream::ReadSector(base::sChunkHeader *header)
{
	if (header == nil) {
		m_stream->Clear();
		return;
	}
	if (m_cancel)
		return;
	if (m_request)
		PollStreaming(true);
	AcquireLock();
	mpHeader = header;
	m_streamKind = STREAMKIND_SECTOR;
	mStreamSector = header->globalTab;
	mStreamSectorLen = header->fileSize;
	UmdSeek(m_file, mStreamSector, 0);
	uint8 *buffer = m_streamPosition;
	m_stream->sectors[m_stream->numSectors++] = (sSector *)buffer;
	m_streamPosition += header->dataSize + 15 & ~15;
	m_request = CdFileReadAsync((int32)m_file, buffer, mStreamSectorLen, 500, SectorCallback, nil);
	unk_221540(m_request, "World Sector");
	ReleaseLock();
	m_events = STREAMEVENT_READING;
}

void
cWorldStream::CancelStreaming(bool removeOld)
{
	if (removeOld) {
		if (m_next->numLists || m_current->numLists)
			FreeAllDeletedModels();
		if (mFade)
			RemoveOldSectorModels();
	}
	if (!IsStreamingComplete()) {
		AcquireLock();
		m_cancel = true;
		UmdCancel(m_request);
		ReleaseLock();
		PollStreaming(true);
		m_streamKind = STREAMKIND_NONE;
		m_cancel = false;
		m_streamArea->Clear();
		m_stream->Clear();
	}
	m_streamKind = STREAMKIND_NONE;
	mpHeader = nil;
	m_numQueued = 0;
	m_events = 0;
	m_request = nil;
}

void
cWorldStream::AcquireLock()
{
}

void
cWorldStream::ReleaseLock()
{
}

void
cWorldStream::SignalError()
{
	m_events |= STREAMEVENT_ERROR;
}

void
cWorldStream::SignalComplete()
{
	m_events |= STREAMEVENT_COMPLETE;
}

bool
cWorldStream::IsStreamingComplete() const
{
	return m_events == 0 && m_request == nil;
}

void *
cWorldStream::GrabFrontendMemory()
{
	CancelStreaming(true);
	m_stream->Clear();
	m_streamArea->Clear();
	if (m_stream->buffer)
		return m_stream->buffer;
	return m_streamArea->buffer;
}

const sDynamic *
cWorldStream::HasInstanceOfModel(int32 id, int32 damaged)
{
	return nil;
}

// whose matrix it is
REPLAY(static struct {
	const CMatrix *thing;
	const sDynamic *dynamic;
} gDynamicThings[WORLDSTREAM_NUM_DYNAMICS];)

int32 gRenderDynamics = true; // 0x48702C, name ours

void
cWorldStream::RenderDynamic(sDynamicItem *item)
{
	if (gDisplayList.GetFree() <= 0x12BFF)
		return;
	sInstance instance;
	uint16 resource = item->resource;
	if (gRenderDynamics) {
		instance.resource = resource;
		instance.matrix = (RslMatrix *)item->matrix;
		REPLAY(ReplayMover(gDynamicThings[item - m_dynamics].thing, item->matrix,
			&gDynamicThings[item - m_dynamics].dynamic->centre.x, &gDynamicThings[item - m_dynamics].dynamic->scale.x);)
		RenderInstance(&instance);
		REPLAY(ReplayMover(nil, nil, nil, nil);)
	}
}

void
cWorldStream::ClearDynamics()
{
	_STL::fill(m_dynamicLists, m_dynamicLists + WORLDSTREAM_NUM_PASSES, -1);
	m_numDynamics = 0;
}

void
MakePs2DynamicMatrix(float *out, const CMatrix &matrix, const RslV3 &scale, const RslV3 &centre)
{
	CVector offset = Multiply3x3(matrix, centre) + gCurrentViewOffs;
	*out++ = matrix.rx * scale.x;
	*out++ = matrix.ry * scale.x;
	*out++ = matrix.rz * scale.x;
	*out++ = 0.0f;
	*out++ = matrix.fx * scale.y;
	*out++ = matrix.fy * scale.y;
	*out++ = matrix.fz * scale.y;
	*out++ = 0.0f;
	*out++ = matrix.ux * scale.z;
	*out++ = matrix.uy * scale.z;
	*out++ = matrix.uz * scale.z;
	*out++ = 0.0f;
	*out++ = matrix.px + offset.x;
	*out++ = matrix.py + offset.y;
	*out++ = matrix.pz + offset.z;
	*out++ = 1.0f;
}

void
cWorldStream::AddDynamic(const sDynamic *dynamic, const CMatrix *matrix)
{
	if (m_numDynamics >= WORLDSTREAM_NUM_DYNAMICS)
		return;
	float dist = (matrix->GetPosition() - TheCamera.GetPosition()).MagnitudeSqr();
	if (dist > SQR(100.0f))
		return;
	sDynamicItem *item = &m_dynamics[m_numDynamics];
	item->resource = dynamic->resource;
	item->visible = GetCurrentVisibility();
	item->matrix = (float *)gDisplayList.AllocFromEnd(1024);
	MakePs2DynamicMatrix(item->matrix, *matrix, dynamic->scale, dynamic->centre);
	REPLAY(gDynamicThings[m_numDynamics].thing = matrix; gDynamicThings[m_numDynamics].dynamic = dynamic;)
	item->next = m_dynamicLists[dynamic->pass];
	m_dynamicLists[dynamic->pass] = m_numDynamics++;
	if (dynamic->pass == 7)
		item->dist = sqrtf(dist);
	else if (dynamic->resource2 != 0 && m_numDynamics < WORLDSTREAM_NUM_DYNAMICS) {
		float distance = sqrtf(dist);
		sDynamicItem *item2 = &m_dynamics[m_numDynamics];
		item2->resource = dynamic->resource2;
		item2->visible = item->visible;
		item2->matrix = item->matrix;
		REPLAY(gDynamicThings[m_numDynamics].thing = matrix; gDynamicThings[m_numDynamics].dynamic = dynamic;)
		item2->next = m_dynamicLists[7];
		item->dist = distance;
		m_dynamicLists[7] = m_numDynamics++;
	}
}

// Origin of a sector; the rows are shifted by half a sector against each other. Name ours, inline functions in LCS
CVector
GetSectorPosition(float x, float y)
{
	float z = (int32)(TheCamera.GetPosition().z + 16.0f) & ~31;
	if (!CCutsceneMgr::Instance()->HasLoaded())
		z = 0.0f;
	if (CGame::currLevel == LEVEL_UNDERGROUND)
		z = -230.0f;
	return CVector(
		(x + 0.5f - ((int32)y & 1) * 0.5f) * SECTOR_WIDTH + -2400.0f, (y + 0.5f) * SECTOR_HEIGHT + -2000.0f, z);
}

bool
cWorldStream::IsAreaAvailable(int32 x, int32 y)
{
	if (m_level->GetArea(x, y) == nil)
		return true;
	if (m_currentArea->Is(x, y))
		return true;
	if (m_nextArea->Is(x, y))
		return true;
	if (IsStreamingComplete() && m_streamArea->Is(x, y))
		return true;
	return false;
}

bool
cWorldStream::IsSectorAvailable(int32 x, int32 y)
{
	if (m_current->Is(x, y) && m_current->loaded)
		return true;
	if (!IsAreaAvailable(x / WORLDSTREAM_AREA_SIZE, y / WORLDSTREAM_AREA_SIZE))
		return false;
	if (m_next->Is(x, y) && m_next->loaded)
		return true;
	if (IsStreamingComplete() && m_stream->Is(x, y) && m_stream->loaded)
		return true;
	return false;
}

void
cWorldStream::ProcessLightsForEntities()
{
	if (gDisplayList.GetFree() > 0x12BFF && m_level && m_level->swapBuildings)
		for (int32 i = 0; i < m_level->numSwapBuildings; i++)
			if (m_level->swapBuildings[i].building)
				m_level->swapBuildings[i].building->unk_32E750();
}

//! GUESS: vectors of the C++ library, of what is not known: nothing reads them, only the constructors are left
_STL::vector<CEntity *> gUnk50ABC0;
_STL::vector<CEntity *> gUnk50ABD0;

#include "compressedfloat.h" // behind the functions of this file, which call its functions
