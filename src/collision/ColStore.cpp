#include "collision.h"
#include "modelinfo.h"
#include "streaming.h"
#include "heap.h"
#include "world.h"
#include "zones.h"
#include "pools.h"
#include "game.h"
#include "timer.h"
#include "garages.h"
#include "colstore.h"

enum { MODELINFOSIZE = 9000 };
enum { NUM_COMMON_COLS = 24 }; // name ours; the slots after them belong to one level each

struct ColModelEntry {
	int32 modelIndex;
	CColModel *colModel;
};

CPool<ColDef, ColDef> *CColStore::ms_pColPool = 0;
bool CColStore::m_onlyBB = false;

// the original order of the stores shows that it is not a plain variable
static struct {
	int32 active;
} bLoadAtSecondPosition;
static CVector secondPosition;

void
CColStore::Initialise()
{
	bLoadAtSecondPosition.active = false;
}

#ifdef LCS_64
#include "../rw/DiscObjects.h"
enum { NUM_COL_CHUNKS = 64 }; // 27 slots in the image
static void *gColChunks[NUM_COL_CHUNKS], *gColObjects[NUM_COL_CHUNKS]; // copy of the chunk, the models made from it
#endif

void
CColStore::LoadColCHK(int32 slot, void *data, void *chunk)
{
	ColDef *def = GetSlot(slot);
	def->chunk = chunk;
	CStreaming::RegisterPointer(&def->chunk, 1, true);
	uint8 level = slot;
#ifdef LCS_64
	{
		base::sChunkHeader *header = (base::sChunkHeader *)data - 1;
		cDiscObjects disc(header, "collision");
		int32 num = 0;
		while (((const int32 *)data)[num * 2] != -1) // 8 bytes for each in the file
			num++;
		ColModelEntry *entries = (ColModelEntry *)disc.Array(cDiscObjects::Address(data), DISC_ColModelEntry, num + 1);
		disc.Finish();
		disc.NumUnused();
		gColChunks[slot] = header;
		gColObjects[slot] = disc.TakeMemory();
		data = entries;
	}
#endif
	for (; ((ColModelEntry *)data)->modelIndex != -1; data = (ColModelEntry *)data + 1) {
		CBaseModelInfo *mi = CModelInfo::GetModelInfo(((ColModelEntry *)data)->modelIndex);
		((ColModelEntry *)data)->colModel->level = level;
		mi->m_colModel = ((ColModelEntry *)data)->colModel;
		mi->m_bOwnsColModel = true;
		CStreaming::RegisterPointer(&mi->m_colModel, 1, true);
	}
	def->isLoaded = true;
}

void
CColStore::RemoveCol(int32 slot)
{
	int32 id;
	ColDef *def = GetSlot(slot);
	def->isLoaded = false;
	for (id = 0; id < MODELINFOSIZE; id++)
		if (CModelInfo::GetModelInfo(id) && CModelInfo::GetModelInfo(id)->GetColModel() &&
			CModelInfo::ms_modelInfoPtrs[id]->GetColModel()->level == slot)
			CModelInfo::ms_modelInfoPtrs[id]->GetColModel()->RemoveCollisionVolumes();
	for (id = 0; id < MODELINFOSIZE; id++)
		if (CModelInfo::GetModelInfo(id) && CModelInfo::GetModelInfo(id)->GetColModel() &&
			CModelInfo::ms_modelInfoPtrs[id]->GetColModel()->level == slot) {
			CBaseModelInfo *mi = CModelInfo::GetModelInfo(id);
			mi->m_colModel = &nullCollision;
			mi->m_bOwnsColModel = false;
			CStreaming::UnregisterPointer(&mi->m_colModel, 1);
		}
	if (def->chunk) {
		CCollision::RemoveAllTrianglePlanes();
		CStreaming::UnregisterPointer(&def->chunk, 1);
		cSmallHeap::msInstance.Free(def->chunk);
		def->chunk = 0;
	}
#ifdef LCS_64
	if (gColChunks[slot]) {
		cMainMemoryManager::Instance()->Free(gColChunks[slot]);
		cDiscObjects::FreeMemory(gColObjects[slot]);
		gColChunks[slot] = gColObjects[slot] = nil;
	}
#endif
}

CColRect &
CColStore::GetBoundingBox(int32 slot)
{
	return GetSlot(slot)->bounds;
}

void
CColStore::AddCollisionNeededAtPosn(const CVector &pos)
{
	bLoadAtSecondPosition.active = true;
	secondPosition = pos;
}

void
CColStore::LoadCollision(const CVector &pos, eLevelName level)
{
	int32 i;
	bool requested = false;

	if (CStreaming::IsDisabled())
		return;

	for (i = 1; i < ms_pColPool->GetSize(); i++)
		if (GetSlot(i) && !DoScriptsWantThisIn(i, pos))
			CStreaming::SetModelIsDeletable(CStreaming::ColToStreamId(i));

	for (i = 1; i < ms_pColPool->GetSize(); i++)
		if (GetSlot(i) && DoScriptsWantThisIn(i, pos)) {
			if (!CStreaming::HasModelLoaded(CStreaming::ColToStreamId(i)) && GetBoundingBox(i).IsPointInside(pos))
				requested = true;
			CStreaming::RequestCol(i, STREAMFLAGS_20 | STREAMFLAGS_DONT_REMOVE);
		}

	bLoadAtSecondPosition.active = false;
	if (requested) {
		CTimer::Suspend();
		CStreaming::LoadAllRequestedModels(true);
		CGarages::SetupAnyGaragesForThisIsland();
		CTimer::Resume();
	}
}

void
CColStore::EnsureCollisionIsInMemory(const CVector &pos)
{
}

void
CColStore::RequestCollision(const CVector &pos)
{
	for (int32 i = 1; i < ms_pColPool->GetSize(); i++)
		if (GetSlot(i) && DoScriptsWantThisIn(i, pos))
			CStreaming::RequestCol(i, STREAMFLAGS_PRIORITY | STREAMFLAGS_DONT_REMOVE);
}

bool
CColStore::HasCollisionLoaded(CEntity *entity)
{
	return HasCollisionLoaded(entity->GetPosition());
}

bool
CColStore::HasCollisionLoaded(const CVector &pos)
{
	return gpTheZones->GetCollisionLevelFromPosition(&pos) == CGame::currLevel;
}

// The rest of the test by level: the borders are still in the stack frame
bool
CColStore::HasCollisionLoaded(eLevelName level)
{
	CVector min, max;
	return true;
}

void
CColStore::RemoveAllCollision()
{
	for (int32 i = 1; i < ms_pColPool->GetSize(); i++)
		if (GetSlot(i) && !(CStreaming::GetColFlags(i) & (STREAMFLAGS_SCRIPTOWNED | STREAMFLAGS_AMBIENT_SCRIPT_OWNED)))
			CStreaming::SetModelIsDeletable(CStreaming::ColToStreamId(i));
}

void
CColStore::Load(bool onlyBB, CPool<ColDef, ColDef> *pool)
{
	ms_pColPool = pool;
	m_onlyBB = onlyBB;
}

// The common files are always wanted, of the others only that of the current level
bool
CColStore::DoScriptsWantThisIn(int32 slot, const CVector &pos)
{
	if (GetSlot(slot)) {
		if (slot < NUM_COMMON_COLS)
			return true;
		return slot == CGame::currLevel + NUM_COMMON_COLS - 1;
	}
	return false;
}

// Data that is declared elsewhere; values from the original executable (pc/data.py)
CColModel nullCollision; // 0x3DF510
