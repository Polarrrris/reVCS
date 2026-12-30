// CStreaming
#include "stl.h"
#include "streaming.h"
#include "vcsmodels.h"
#include "world.h"
#include "pools.h"
#include "modelinfo.h"
#include "modelindices.h"
#include "general.h"
#include "timer.h"
#include "camera.h"
#include "zones.h"
#include "gangs.h"
#include "population.h"
#include "carctrl.h"
#include "wanted.h"
#include "radar.h"
#include "renderer.h"
#include "dmaudio.h"
#include "game.h"
#include "script.h"
#include "pad.h"
#include "animation.h"
#include "heap.h"
#include "display.h"
#include "chunk.h"
#include "cdstream.h"
#include "cutscenemgr.h"
#include "menu.h"
#include "worldstream.h"
#include "entityext.h"

void DebugBreak(int32 data);	// Stubs.cpp

class CColStore { public:
	static void LoadColCHK(int32 slot, void *data, void *chunk);
	static void RemoveCol(int32 slot);
	static void AddCollisionNeededAtPosn(const CVector &pos);
	static void LoadCollision(const CVector &pos, eLevelName level = LEVEL_GENERIC);
};
class CMattRenderer : public base::cSingleton<CMattRenderer> { public: void Reset(); };
inline TexListDef *GetTexList(int32 slot) { return CTexListStore::ms_pTexListPool->GetSlot(slot); }	// name ours
void debugstub(const char *fmt, ...);	// name ours: empty function with variable arguments
const char *GetLevelSplashScreen(int level);
void LoadSplash(const char *name);
void LoadingIslandScreen(const char *name);
void gpuFlush();	// name ours
extern "C" int sprintf(char *str, const char *fmt, ...);
extern char gString[];
extern char gPlayerModelName[];	// 0x487408 "plr", name ours: the clothes of the player
extern int32 gNumBlocksMoved;	// name ours: set by cMemoryManager::Defragment
extern bool gbLoadingSplash;	// 0x486de4, Main.cpp: cleared by CCamera::Fade
#ifdef LCS_64
#include "../rw/DiscObjects.h"
#define CHUNK_ADDRESS(p) cDiscObjects::Address(p)	// a pointer as it stands in a chunk
#else
#define CHUNK_ADDRESS(p) (uint32)(p)
#endif
struct sPointerKey { uintptr address; sPointerKey(void *p) : address((uintptr)p) {} sPointerKey(uintptr a) : address(a) {} operator uintptr() const { return address; } };	// name ours: a class of its own, the lookups make a temporary
namespace _STL { template<> struct hash<sPointerKey> { uint32 operator()(uintptr x) const { return x; } uint32 operator()(void *p) const { return (uintptr)p; } }; }
extern _STL::hash_set<sPointerKey> gRegisteredPointers;	// names ours: pointers into the heap that have to follow when a block is moved
extern int32 gNumRegisteredPointers[];
RslTexList *RslTexListForAllTextures(const RslTexList *texList, RslTexture *(*callback)(RslTexture *, void *), void *data);
void gpuReleaseReferences();	// name ours: gives up the references of the finished display lists to models and texture lists

template<class T> inline void Fill(T *first, T *last, const T &value) { for(; first != last; ++first) *first = value; }	// std::fill
RslElement *SetElementModelId(RslElement *element, void *data);	// 0x3C7660, name ours


const char *gLevelSplashNames[]	/* 0x48A000, name ours */ = { "", "IND_ZON", "COM_ZON", "IND_ZON" };
int32 gTimeToStreamZoneModels = 0;	// 0x48A010, name ours

CStreamingData *CStreaming::mspInst = nil;

const char *IGnames[]	/* 0x48A048 */ = { "plr", "plr2", "plr3", "plr4", "plr5", "plr6", "plr7", "plr8", "plr9", "plr10", "plr11", "plr12", "plr13", "plr14", "plr15", "plr16", "" };
const char *CSnames[]	/* 0x48A090 */ = { "csplr", "csplr2", "csplr3", "csplr4", "csplr5", "csplr6", "csplr7", "csplr8", "csplr9", "csplr10", "csplr11", "csplr12", "csplr13", "csplr14", "csplr15", "csplr16", "" };

RslElement *CStreaming::RegisterInstance(RslElement *element, void *data)
{
	RegisterPointer(&element->geometry, 2, true);
	return element;
}

void CStreaming::RegisterInstance(RslElementGroup *group)
{
	RslElementGroupForAllElements(group, RegisterInstance, nil);
}

RslElement *CStreaming::UnregisterInstance(RslElement *element, void *data)
{
	UnregisterPointer(&element->geometry, 2);
	return element;
}

void CStreaming::UnregisterInstance(RslElementGroup *group)
{
	RslElementGroupForAllElements(group, UnregisterInstance, nil);
}

void CStreaming::_MoveMemory(int32 size, bool all)
{
	if(cSmallHeap::msInstance.GetLargestFreeBlock() >= (uint32)size)
		return;
	if(!all && cSmallHeap::msInstance.GetFreeMemory() < 400000)
		return;

	UmdFinish(true, false);
	cSmallHeap::msInstance.Defragment(size);
	if(gNumBlocksMoved == 0){
		if(!all){
			UmdFinish(false, false);
			return;
		}
		gpuFlush();
		cSmallHeap::msInstance.Defragment(size);
		if(gNumBlocksMoved == 0){
			UmdFinish(true, true);
			if(cSmallHeap::msInstance.GetNumFixedBlocks())
				cSmallHeap::msInstance.GetFirstFixedBlock();
			cSmallHeap::msInstance.Defragment(size);
			if(gNumBlocksMoved == 0){
				UmdFinish(false, false);
				return;
			}
		}
	}
	FixupAfterDefrag();
	UmdFinish(false, false);
}

// 0x2E58B8, name ours: the first word of a raster has to be 0 when its texture list is moved
static RslTexture *FixupTexture(RslTexture *texture, void *data)
{
	if(((C_Texture*)texture->raster)->unk_0){
		DebugBreak(((C_Texture*)texture->raster)->unk_0);
		((C_Texture*)texture->raster)->unk_0 = 0;
	}
	return texture;
}

void CStreaming::FixupAfterDefrag()
{
	int32 numBlocks = gNumBlocksMoved;
	_STL::vector<intptr> moved;

	_STL::hash_set<sPointerKey>::iterator it = gRegisteredPointers.begin();
	while(it != gRegisteredPointers.end()){
		intptr pointer = *it;
		_STL::hash_set<sPointerKey>::iterator next = it;
		++next;

		intptr newPointer = pointer;
		cSmallHeap::msInstance.UpdatePointer(&newPointer);
		if(newPointer != pointer){
			gRegisteredPointers.erase(it);
			moved.push_back(newPointer);
		}
		cSmallHeap::msInstance.UpdatePointer((void*)newPointer);
		it = next;
	}
	gRegisteredPointers.insert(moved.begin(), moved.end());

	sMovedBlock *block = gMovedBlocks;
	for(; numBlocks--; block++){
		base::sChunkHeader *header = (base::sChunkHeader*)block->to;
		int32 offset = block->to - block->from;
		bool relocate = true;
		int32 slot = -1;

		switch(header->ident){
		case CHUNK_MODEL:
			break;
		case CHUNK_TEXLIST:
			for(int32 i = 0; i < TXDSTORESIZE; i++)
				if(GetTexList(i) && GetTexList(i)->texList == (RslTexList*)(header + 1)){
					slot = i;
					break;
				}
			break;
		case CHUNK_COLLISION:
			break;
		case CHUNK_CAM:
			break;
		case CHUNK_ANIM:
			break;
		default:
			relocate = false;
			break;
		}

		if(relocate){
			uint32 *relocs = (uint32*)((uint8*)header + header->relocTab);
			for(uint32 *reloc = relocs; reloc != relocs + header->numRelocs; reloc++)
				if(*reloc)
					*(int32*)((uint8*)header + *reloc) += offset;
			if(slot != -1)
				RslTexListForAllTextures(GetTexList(slot)->texList, FixupTexture, nil);
		}
	}
}

void CStreaming::RegisterPointer(void *pointer, int32 type, bool onlyInSmallHeap)
{
	if(!onlyInSmallHeap || cSmallHeap::msInstance.IsInside(*(void**)pointer))
		if(gRegisteredPointers.insert((intptr)pointer).second)
			gNumRegisteredPointers[type]++;
}

void CStreaming::UnregisterPointer(void *pointer, int32 type)
{
	_STL::hash_set<sPointerKey>::iterator it = gRegisteredPointers.find(pointer);
	if(it != gRegisteredPointers.end()){
		gRegisteredPointers.erase(it);
		gNumRegisteredPointers[type]--;
	}
}

#ifndef LCS_LIBRW
RslElement *CStreaming::RegisterElement(RslElement *element, void *data)
{
	RslMaterialList *materials = &element->geometry->materials;
	int32 i;

	for(i = 0; i < materials->num; i++){
		if(materials->materials[i]->texture)
			RegisterPointer(&materials->materials[i]->texture, 2, true);
		if(materials->materials[i]->matfx && materials->materials[i]->matfx->texture)
			RegisterPointer(&materials->materials[i]->matfx->texture, 2, true);
	}
	return element;
}

RslElement *CStreaming::UnregisterElement(RslElement *element, void *data)
{
	RslMaterialList *materials = &element->geometry->materials;
	int32 i;

	for(i = 0; i < materials->num; i++){
		if(materials->materials[i]->texture)
			UnregisterPointer(&materials->materials[i]->texture, 2);
		if(materials->materials[i]->matfx && materials->materials[i]->matfx->texture)
			UnregisterPointer(&materials->materials[i]->matfx->texture, 2);
	}
	return element;
}
#else	// `pc`: materials are not in the heap of the streaming
RslElement *CStreaming::RegisterElement(RslElement *element, void *data) { return element; }
RslElement *CStreaming::UnregisterElement(RslElement *element, void *data) { return element; }
#endif

void CStreaming::RegisterElementGroup(RslElementGroup *group)
{
	RslElementGroupForAllElements(group, RegisterElement, nil);
}

void CStreaming::UnregisterElementGroup(RslElementGroup *group)
{
	RslElementGroupForAllElements(group, UnregisterElement, nil);
}


CStreamingRequest::CStreamingRequest(int32 streamId, uint32 size)
{
	m_streamId = streamId;
	m_buffer = size ? (uint8*)cSmallHeap::msInstance.Allocate(size) : nil;
	m_request = nil;
	if(m_buffer){
		cSmallHeap::msInstance.SetMovable(m_buffer, true);
		CStreaming::RegisterPointer(&m_buffer, 0, true);
		cSmallHeap::msInstance.SetMovable(m_buffer, false);
	}
}

CStreamingRequest::~CStreamingRequest()
{
	CStreaming::UnregisterPointer(&m_buffer, 0);
	if(m_buffer)
		cSmallHeap::msInstance.Free(m_buffer);
}

void CStreamingData::Init()
{
	sprintf(gString, "cdrom0:/RUNDATA/GTA3%s.IMG", "PS2");
	m_file = UmdOpen(gString);
	m_processing = false;
}

void CStreamingData::ReInit()
{
	FlushRequestList();
	DeleteAllRslObjects();
	for(int32 i = 0; i < CModelInfo::GetNumModelInfos(); i++)
		if(CModelInfo::GetModelInfo(i)){
			SetMissionDoesntRequireModel(i);
			SetAmbientMissionDoesntRequireModel(i);
		}
	RemoveAllUnusedModels();
	m_disabled = false;
}

CStreamingInfo *CStreamingData::GetInfo(int32 id)
{
	return &ms_aInfoForModel[id];
}

int32 CStreamingData::ColToStreamId(int32 slot)
{
	return slot + m_firstCol;
}

int32 CStreamingData::TexListToStreamId(int32 slot)
{
	return slot + m_firstTexList;
}

int32 CStreamingData::AnimToStreamId(int32 slot)
{
	return slot + m_firstAnim;
}

int32 CStreamingData::StreamIdToCol(int32 id)
{
	return id - m_firstCol;
}

int32 CStreamingData::StreamIdToTexList(int32 id)
{
	return id - m_firstTexList;
}

int32 CStreamingData::StreamIdToAnim(int32 id)
{
	return id - m_firstAnim;
}

bool CStreamingData::HasModelLoaded(int32 id)
{
	return GetInfo(id)->m_loadState == STREAMSTATE_LOADED;
}

void CStreamingData::Enable()
{
	m_disabled = false;
}

void CStreamingData::Disable()
{
	m_disabled = true;
}

bool CStreamingData::IsDisabled()
{
	return m_disabled;
}

void CStreamingData::SetModelIsDeletable(int32 id)
{
	GetInfo(id)->m_flags &= ~STREAMFLAGS_DONT_REMOVE;
	if((id >= m_firstTexList && id < m_firstAnim || CModelInfo::GetModelInfo(id)->GetModelType() != MITYPE_VEHICLE) &&
	   (GetInfo(id)->m_flags & (STREAMFLAGS_SCRIPTOWNED | STREAMFLAGS_AMBIENT_SCRIPT_OWNED)) == 0){
		if(HasModelLoaded(id)){
			if(!GetInfo(id)->IsLinked())
				m_loadedList.Add(GetInfo(id));
		}else
			RemoveModel(id);
	}
}

void CStreamingData::SetModelTexListIsDeletable(int32 id)
{
	SetModelIsDeletable(CStreaming::TexListToStreamId(CModelInfo::GetModelInfo(id)->GetTexListSlot()));
}

void CStreamingData::SetMissionDoesntRequireModel(int32 id)
{
	if(id >= m_numInfos)
		return;
	if(GetInfo(id)->m_flags & STREAMFLAGS_SCRIPTOWNED)
		debugstub("SETTING MISSION DOESN'T REQUIRE MODEL %i\n", id);
	GetInfo(id)->m_flags &= ~STREAMFLAGS_SCRIPTOWNED;

	bool isVehicle = false;
	if(id < m_firstTexList && CModelInfo::GetModelInfo(id))
		isVehicle = CModelInfo::GetModelInfo(id)->GetModelType() == MITYPE_VEHICLE;
	if((id >= m_firstTexList && id < m_firstCol || !isVehicle) &&
	   (GetInfo(id)->m_flags & (STREAMFLAGS_DONT_REMOVE | STREAMFLAGS_AMBIENT_SCRIPT_OWNED)) == 0){
		if(HasModelLoaded(id)){
			if(!GetInfo(id)->IsLinked())
				m_loadedList.Add(GetInfo(id));
		}else
			RemoveModel(id);
	}
	if(id < m_firstTexList){
		int32 slot = CModelInfo::GetModelInfo(id)->GetTexListSlot();
		if(slot != -1)
			SetMissionDoesntRequireModel(TexListToStreamId(slot));
	}
}

void CStreamingData::SetAmbientMissionDoesntRequireModel(int32 id)
{
	if(GetInfo(id)->m_flags & STREAMFLAGS_AMBIENT_SCRIPT_OWNED)
		debugstub("SETTING AMBIENT MISSION DOESN'T REQUIRE MODEL %i\n", id);
	GetInfo(id)->m_flags &= ~STREAMFLAGS_AMBIENT_SCRIPT_OWNED;
	if((id >= m_firstTexList && id < m_firstCol || CModelInfo::GetModelInfo(id)->GetModelType() != MITYPE_VEHICLE) &&
	   (GetInfo(id)->m_flags & (STREAMFLAGS_DONT_REMOVE | STREAMFLAGS_SCRIPTOWNED)) == 0){
		if(HasModelLoaded(id)){
			if(!GetInfo(id)->IsLinked())
				m_loadedList.Add(GetInfo(id));
		}else
			RemoveModel(id);
	}
	if(id < m_firstTexList){
		int32 slot = CModelInfo::GetModelInfo(id)->GetTexListSlot();
		if(slot != -1)
			SetAmbientMissionDoesntRequireModel(TexListToStreamId(slot));
	}
}

CDirectory *CStreamingData::GetExtraObjectsDir()
{
	return &m_extraObjectsDir;
}

void CStreamingData::Update()
{
	if(!CTimer::m_UserPause && !CTimer::m_CodePause){
		cWorldStream::Instance()->Update();
		LoadBigBuildingsWhenNeeded();
		UpdateZoneModels();
		UpdateCollision();
		ProcessRequests(false, false);
	}
}

void CStreamingData::LoadBigBuildingsWhenNeeded()
{
	// Very much like CCollision::Update and CCollision::LoadCollisionWhenINeedIt
	if(CCutsceneMgr::GetProcessing())
		return;

	eLevelName level = gpTheZones->m_CurrLevel;
	if(level == LEVEL_GENERIC || level == CGame::currLevel)
		return;

	bool noScreen = level == 3 || CGame::currLevel == 3;
	CTimer::Suspend();
	CGame::currLevel = level;
	DMAudio.ChangeMusicMode(2);
	DMAudio.SetEffectsFadeVol(0);
	CPad::StopPadsShaking();
	if(!noScreen && !m_noSplash && !gbLoadingSplash){
		DMAudio.Service();
		LoadingIslandScreen(gLevelSplashNames[CGame::currLevel]);
		CMattRenderer::Instance()->Reset();
		if(CGame::currLevel != LEVEL_GENERIC)
			LoadSplash(GetLevelSplashScreen(CGame::currLevel));
	}
	cWorldStream::Instance()->LoadLevel(CGame::currLevel, true);
	CStreaming::LoadAllRequestedModels(false);
	CTimer::Resume();
	DMAudio.ChangeMusicMode(1);
	DMAudio.SetEffectsFadeVol(127);
}

void CStreamingData::UpdateZoneModels()
{
	// wait a few frames after the world stream was busy
	if(!cWorldStream::Instance()->IsStreamingComplete())
		gTimeToStreamZoneModels = 3;
	else if(gTimeToStreamZoneModels != 0)
		gTimeToStreamZoneModels--;
	if(gTimeToStreamZoneModels != 0)
		return;

	if(!m_disabled && !CCutsceneMgr::GetProcessing() && GetCount(m_requests) < 5 &&
	   !CRenderer::m_loadingPriority && CGame::currArea == AREA_MAIN_MAP){
		StreamVehiclesAndPeds();
		StreamZoneModels(FindPlayerCoors());
	}
}

void CStreamingData::UpdateCollision()
{
	if(CCutsceneMgr::GetProcessing())
		return;

	if(CWorld::Players[0].m_pRemoteVehicle){
		CColStore::AddCollisionNeededAtPosn(FindPlayerCoors());
		CColStore::LoadCollision(CWorld::Players[0].m_pRemoteVehicle->GetPosition());
	}else
		CColStore::LoadCollision(FindPlayerCoors());
}

bool CStreamingData::ProcessRequests(bool wait, bool priority)
{
	int32 ids[64];
	int32 flags[64];
	int32 result;
	bool loaded, done;

	m_processing = true;
	loaded = false;
	do{
		CStreamingRequest *request, *next;

		done = true;
		int32 numFailed = 0;
		for(request = m_requests.GetFirst(); request != m_requests.Head(); request = next){
			int32 id = request->m_streamId;
			next = request->next;
			CStreamingInfo *info = id < 0 ? nil : GetInfo(id);
			if(priority && (info == nil || (info->m_flags & STREAMFLAGS_20) == 0))
				continue;

			done = false;
			if(request->m_buffer == nil || !HaveDependenciesLoaded(id)){
				if(request->m_buffer == nil)
					delete request;
				ids[numFailed] = id;
				flags[numFailed++] = info->m_flags;
				continue;
			}

			result = 0;
			if(!wait){
				if(!UmdPoll(request->m_request, &result))
					continue;
			}else
				result = UmdWaitForRequest(request->m_request);
			request->m_request = nil;
			cSmallHeap::msInstance.SetMovable(request->m_buffer, false);
			if(info == nil){
				delete request;
				continue;
			}

			int32 size = result > 0 ? (result + CDSTREAM_SECTOR_SIZE - 1) / CDSTREAM_SECTOR_SIZE : 0;
			if(size == info->m_size && ConvertBuffer(id, request->m_buffer)){
				request->m_buffer = nil;
				delete request;
				loaded = true;
			}else{
				RemoveModel(id);
				ids[numFailed] = id;
				flags[numFailed++] = info->m_flags;
			}
		}
		for(int32 i = 0; i < numFailed; i++)
			RequestModel(ids[i], flags[i], nil);
	}while(wait && !done);
	m_processing = false;
	return loaded;
}

bool CStreamingData::ConvertBuffer(int32 id, uint8 *buf)
{
	CStreamingInfo *info = GetInfo(id);
	int32 size = info->GetCdSize() * CDSTREAM_SECTOR_SIZE;
	bool success;

	if(id < m_firstTexList)
		success = ConvertModel(id, buf, false);
	else if(id < m_firstCol)
		success = ConvertTexList(id, buf, false);
	else if(id < m_firstAnim)
		success = ConvertCollision(id, buf, false);
	else
		success = ConvertAnim(id, buf, false);
	if(!success)
		return false;

	uint8 oldState = info->m_loadState;
	info->m_loadState = STREAMSTATE_LOADED;
	if(info->IsLinked())
		info->Remove();
	if(id < m_firstTexList){
		CBaseModelInfo *mi = CModelInfo::GetModelInfo(id);
		if(mi->GetModelType() == MITYPE_VEHICLE){
			if(!AddToLoadedVehiclesList(id)){
				info->m_loadState = oldState;
				return false;
			}
		}else if(mi->GetModelType() != MITYPE_PED){
			if((info->m_flags & STREAMFLAGS_CANT_REMOVE) == 0)
				m_loadedList.Add(info);
		}
	}else if(info->CanRemove())
		m_loadedList.Add(info);
	AddMemoryUsed(id, size);
	return true;
}

void CStreamingData::AddMemoryUsed(int32 id, int32 size)
{
	ms_memoryUsed += size;
}

bool CStreamingData::ConvertModel(int32 id, uint8 *buf, bool unk)
{
	CBaseModelInfo *mi = CModelInfo::GetModelInfo(id);
	int32 animId = mi->GetAnimFileIndex();
	bool success;

	// Texture list and animations have to be there
	if(GetTexList(mi->GetTexListSlot())->texList &&
	   (animId == -1 || CAnimManager::Instance()->GetAnimationBlock(animId)->isLoaded)){
		CTexListStore::AddRef(mi->GetTexListSlot());
		if(animId != -1)
			CAnimManager::Instance()->AddAnimBlockRef(animId);
		CTexListStore::SetCurrentTexList(mi->GetTexListSlot());
		success = ConvertModelBufferChunk(buf, id);
		CTexListStore::RemoveRefWithoutDelete(mi->GetTexListSlot());
		if(animId != -1)
			CAnimManager::Instance()->RemoveAnimBlockRefWithoutDelete(animId);
	}else
		success = false;
	return success;
}

RslElement *
SetElementModelId(RslElement *element, void *id)	// a callback
{
	if(RslElementGetModelId(element) == -1)
		RslElementSetModelId(element, (int16)(intptr)id);
	return element;
}

bool CStreamingData::ConvertModelBufferChunk(uint8 *buf, int32 id)
{
	CBaseModelInfo *mi = CModelInfo::GetModelInfo(id);
	base::sChunkHeader *header = (base::sChunkHeader*)buf;
	uint32 cdSize = GetInfo(id)->GetCdSize() * CDSTREAM_SECTOR_SIZE;

	if(header->ident != CHUNK_MODEL || header->fileSize > cdSize || header->relocTab > cdSize ||
	   header->relocTab + header->numRelocs * sizeof(uint32) > cdSize)
		return false;

	base::cRelocatableChunk chunk(header->ident);
	chunk.m_data = chunk.Fixup(buf, false);
	mi->LoadModel(chunk.m_data, buf);

	if(RslObjectGetType(mi->GetRslObject()) == RSL_ELEMENTGROUP)
		RslElementGroupForAllElements((RslElementGroup*)mi->GetRslObject(), SetElementModelId, (void*)(intptr)id);
	else if(RslObjectGetType(mi->GetRslObject()) == RSL_ELEMENT)
		SetElementModelId((RslElement*)mi->GetRslObject(), (void*)(intptr)id);

	mi->GetRslObject();
	mi->GetNumTexListRefs();
	GetTexList(mi->GetTexListSlot());
	mi->GetNumTexListRefs();
	mi->AddTexListRef();
	if(mi->GetAnimFileIndex() != -1)
		CAnimManager::Instance()->AddAnimBlockRef(mi->GetAnimFileIndex());

	// forget the relocations that do not point into the data any more
	uint32 *relocs = (uint32*)(buf + header->relocTab);
	for(uint32 *reloc = relocs; reloc != relocs + header->numRelocs; reloc++){
		uint32 *ptr = (uint32*)(buf + *reloc);
		if(*reloc < sizeof(base::sChunkHeader) || *reloc >= header->dataSize ||
		   *ptr < CHUNK_ADDRESS(buf + sizeof(base::sChunkHeader)) || *ptr >= CHUNK_ADDRESS(buf + header->dataSize))
			*reloc = 0;
	}
	cSmallHeap::msInstance.Reallocate(buf, header->fileSize, false);
	cSmallHeap::msInstance.SetMovable(buf, true);
	return true;
}

bool CStreamingData::ConvertTexList(int32 id, uint8 *buf, bool unk)
{
	return ConvertTextureBufferChunk(buf, id);
}

bool CStreamingData::ConvertTextureBufferChunk(uint8 *buf, int32 id)
{
	base::sChunkHeader *header = (base::sChunkHeader*)buf;

	cSmallHeap::msInstance.Reallocate(buf, header->fileSize, false);
	CTexListStore::LoadChunk(buf, StreamIdToTexList(id));
	return true;
}

bool CStreamingData::ConvertCollision(int32 id, uint8 *buf, bool unk)
{
	return ConvertCollisionBufferChunk(buf, id);
}

bool CStreamingData::ConvertCollisionBufferChunk(uint8 *buf, int32 id)
{
	base::sChunkHeader *header = (base::sChunkHeader*)buf;
	uint32 cdSize = GetInfo(id)->GetCdSize() * CDSTREAM_SECTOR_SIZE;

	if(header->ident != CHUNK_COLLISION || header->fileSize > cdSize || header->relocTab > cdSize ||
	   header->relocTab + header->numRelocs * sizeof(uint32) > cdSize)
		return false;

	base::cRelocatableChunk chunk(header->ident);
#ifdef LCS_64
	void *data = (base::sChunkHeader*)cDiscObjects::CopyChunk(buf) + 1;
#else
	void *data = chunk.Fixup(buf, false);
#endif
	chunk.m_data = data;
	CColStore::LoadColCHK(StreamIdToCol(id), data, buf);
	cSmallHeap::msInstance.Reallocate(buf, header->fileSize, false);
	cSmallHeap::msInstance.SetMovable(buf, true);
	return true;
}

bool CStreamingData::ConvertAnim(int32 id, uint8 *buf, bool unk)
{
	ConvertAnimBufferChunk(buf, id);
	CAnimManager::Instance()->CreateAnimAssocGroups();
	return true;
}

bool CStreamingData::ConvertAnimBufferChunk(uint8 *buf, int32 id)
{
	base::sChunkHeader *header = (base::sChunkHeader*)buf;
	uint32 cdSize = GetInfo(id)->GetCdSize() * CDSTREAM_SECTOR_SIZE;

	if(header->ident != CHUNK_ANIM || header->fileSize > cdSize || header->relocTab > cdSize ||
	   header->relocTab + header->numRelocs * sizeof(uint32) > cdSize)
		return false;

	base::cRelocatableChunk chunk(header->ident);
#ifdef LCS_64
	void *data = (base::sChunkHeader*)cDiscObjects::CopyChunk(buf) + 1;
#else
	void *data = chunk.Fixup(buf, false);
#endif
	chunk.m_data = data;
	CAnimManager::Instance()->LoadAnimBlock(StreamIdToAnim(id), data, buf);
	cSmallHeap::msInstance.Reallocate(buf, header->fileSize, false);
	cSmallHeap::msInstance.SetMovable(buf, true);
	return true;
}

void CStreamingData::FlushRequestList()
{
	for(CStreamingRequest *request = m_requests.GetFirst(); request != m_requests.Head(); request = request->next){
		if(request->m_streamId == -1)
			continue;
		CStreamingInfo *info = GetInfo(request->m_streamId);
		if(info->m_loadState == STREAMSTATE_READING && (info->m_flags & STREAMFLAGS_CANT_REMOVE) == 0){
			GetInfo(request->m_streamId)->m_loadState = STREAMSTATE_NOTLOADED;
			request->m_streamId = -1;
			UmdCancel(request->m_request);
		}
	}
}

bool CStreamingData::HaveDependenciesLoaded(int32 id)
{
	if(id >= 0 && id < m_firstTexList){
		CBaseModelInfo *mi = CModelInfo::GetModelInfo(id);
		int32 slot = mi->GetTexListSlot();
		if(slot != -1){
			CStreamingInfo *info = GetInfo(m_firstTexList + slot);
			if(info && info->GetCdSize() != 0 && !HasModelLoaded(m_firstTexList + slot))
				return false;
		}
		int32 animId = mi->GetAnimFileIndex();
		if(animId != -1 && !HasModelLoaded(m_firstAnim + animId))
			return false;
	}
	return true;
}

void CStreamingData::RequestDependencies(int32 id)
{
	if(id < m_firstTexList){
		CBaseModelInfo *mi = CModelInfo::GetModelInfo(id);
		int32 slot = mi->GetTexListSlot();
		if(slot != -1)
			CStreaming::RequestTexList(slot, GetInfo(id)->m_flags);
		int32 animId = mi->GetAnimFileIndex();
		if(animId != -1)
			CStreaming::RequestAnim(animId, GetInfo(id)->m_flags & STREAMFLAGS_20 | STREAMFLAGS_DEPENDENCY);
	}
}

void CStreamingData::RequestModel(int32 id, int32 flags, const char *name)
{
	if(id < m_firstTexList && cWorldStream::Instance()->m_level && cWorldStream::Instance()->HasInstanceOfModel(id, false))
		return;

	CStreamingInfo *info = GetInfo(id);
	if(info == nil || info->GetCdSize() == 0)
		return;

	if(info->IsLinked()){
		info->Remove();
		if((flags & STREAMFLAGS_CANT_REMOVE) == 0)
			m_loadedList.Add(info);
	}
	info->m_flags |= flags;
	if(info->m_loadState != STREAMSTATE_NOTLOADED){
		RequestDependencies(id);
		return;
	}

	info->m_flags = info->m_flags & ~(STREAMFLAGS_PRIORITY | STREAMFLAGS_20) | flags;
	info->m_loadState = STREAMSTATE_READING;
	if(GetCount(m_requests) > MAXSTREAMREQUESTS)
		RemoveRequest(STREAMFLAGS_CANT_REMOVE);

	int32 size = info->GetCdSize() * CDSTREAM_SECTOR_SIZE;
	MakeSpaceFor(size);
	CStreamingRequest *request = new CStreamingRequest(id, size);
	cUmdFile *file = m_file;
	UmdSeek(file, info->m_position * CDSTREAM_SECTOR_SIZE, 0);
	uint32 time = 0;
	if(flags & STREAMFLAGS_20)
		time = 1;
	if(id >= m_firstCol && id < m_firstAnim && time == 0)
		time = 500;
	cUmdRequest *umdRequest = CdFileReadAsync((int32)file, request->m_buffer, size, time, nil, (void*)1);
	if(name)
		unk_221540(umdRequest, name);
	else if(id < m_firstTexList)
		unk_221540(umdRequest, "Model");
	else if(id < m_firstCol)
		unk_221540(umdRequest, "Texture");
	else if(id < m_firstAnim)
		unk_221540(umdRequest, "Collision");
	else
		unk_221540(umdRequest, "Anims");
	request->m_request = umdRequest;
	m_requests.Add(request);
	RequestDependencies(id);
}

void CStreamingData::RequestSpecialModel(int32 modelId, const char *modelName, int32 flags)
{
	CBaseModelInfo *mi = CModelInfo::GetModelInfo(modelId);
	uint32 posn, size;
	int32 i;

	uint32 key = CKeyGen::GetUppercaseKey(modelName);
	uint32 playerKey = CKeyGen::GetUppercaseKey(gPlayerModelName);
	if(key == CKeyGen::GetUppercaseKey("csplr")){
		// cutscene model for the clothes that the player wears
		for(int32 i = 0; CSnames[i][0]; i++)
			if(playerKey == CKeyGen::GetUppercaseKey(IGnames[i])){
				modelName = CSnames[i];
				break;
			}
	}
	uint32 newKey = CKeyGen::GetUppercaseKey(modelName);
	if(newKey == mi->m_nameKey){
		// Already have the correct name, just request it
		RequestModel(modelId, flags, nil);
		return;
	}
	for(int32 i = 0; IGnames[i][0]; i++)
		if(newKey == CKeyGen::GetUppercaseKey(IGnames[i])){
			RequestModel(modelId, flags, nil);
			return;
		}

	if(mi->GetNumRefs() > 0){
		i = CPools::GetPedPool()->GetSize();
		while(i-- && mi->GetNumRefs() > 0){
			CPed *ped = CPools::GetPedPool()->GetSlot(i);
			if(ped && ped->GetModelIndex() == modelId &&
			   !ped->IsPlayer() && ped->CanBeDeletedEvenInVehicle())
				CTheScripts::RemoveThisPed(ped);
		}
		i = CPools::GetObjectPool()->GetSize();
		while(i-- && mi->GetNumRefs() > 0){
			CObject *obj = CPools::GetObjectPool()->GetSlot(i);
			if(obj && obj->GetModelIndex() == modelId && obj->CanBeDeleted()){
				CWorld::Remove(obj);
				CWorld::RemoveReferencesToDeletedObject(obj);
				delete obj;
			}
		}
	}

	uint32 oldKey = mi->m_nameKey;
	mi->SetModelName(modelName);

	// What exactly is going on here?
	CBaseModelInfo *other = CModelInfo::GetModelInfoFromHashKey(oldKey, nil);
	if(other){
		int32 slot = other->GetTexListSlot();
		if(slot != -1 && GetTexList(slot)->texList){
			CTexListStore::AddRef(slot);
			RemoveModel(modelId);
			CTexListStore::RemoveRefWithoutDelete(slot);
		}else
			RemoveModel(modelId);
	}else
		RemoveModel(modelId);

	GetExtraObjectsDir()->FindItem(modelName, posn, size);
	mi->ClearTexList();
	if(CTexListStore::FindTexListSlot(modelName) == -1)
		mi->SetTexList("generic");
	else
		mi->SetTexList(modelName);
	ms_aInfoForModel[modelId].m_position = posn;
	ms_aInfoForModel[modelId].m_size = size;
	ms_aInfoForModel[modelId].m_loadState = STREAMSTATE_NOTLOADED;
	RequestModel(modelId, flags, nil);
}

void CStreamingData::RemoveModel(int32 id)
{
	for(int32 i = 0; i < MAXVEHICLESLOADED; i++)
		if(ms_vehiclesLoaded[i] == id){
			ms_lastVehicleDeleted = i;
			ms_numVehiclesLoaded--;
			ms_vehiclesLoaded[i] = -1;
			CVehicleModelInfo *mi = (CVehicleModelInfo*)CModelInfo::GetModelInfo(id);
			if(mi->m_vehicleClass != -1)
				CCarCtrl::RemoveFromLoadedVehicleArray(id, mi->m_vehicleClass);
			break;
		}

	CStreamingInfo *info = GetInfo(id);
	if(info->m_loadState == STREAMSTATE_NOTLOADED){
		if(info->IsLinked())
			info->Remove();
		return;
	}
	if(id >= m_firstAnim && AreAnimsUsedByRequestedModels(StreamIdToAnim(id)))
		return;

	if(info->m_loadState != STREAMSTATE_LOADED){
		// is still being read
		for(cRing<CStreamingRequest>::iterator it = m_requests.begin(); !(it == m_requests.end()); it.node = it.node->next){
			CStreamingRequest *request = it.node;
			if(request->m_streamId == id){
				if(request->m_request){
					request->m_streamId = -1;
					UmdCancel(request->m_request);
				}else
					delete request;
				break;
			}
		}
		info->m_loadState = STREAMSTATE_NOTLOADED;
		return;
	}

	if(id < m_firstTexList){
		CModelInfo::GetModelInfo(id)->DeleteRslObject();
		debugstub("UNLOADING MODEL ID %i \n", id);
	}else if(id < m_firstCol)
		CTexListStore::RemoveTexList(StreamIdToTexList(id));
	else if(id < m_firstAnim)
		CColStore::RemoveCol(StreamIdToCol(id));
	else
		CAnimManager::Instance()->RemoveAnimBlock(StreamIdToAnim(id));
	if(info->IsLinked())
		info->Remove();
	info->m_loadState = STREAMSTATE_NOTLOADED;
	AddMemoryUsed(id, -(GetInfo(id)->GetCdSize() * CDSTREAM_SECTOR_SIZE));
}

void CStreamingData::RemoveAllUnusedModels()
{
	int32 i;

	for(i = 0; i < MAXVEHICLESLOADED; i++)
		CStreaming::RemoveLoadedVehicle();

	for(i = VCS_NUM_DEFAULT_MODELS; i < m_firstTexList; i++)
		if(HasModelLoaded(i) && CModelInfo::GetModelInfo(i)->GetNumRefs() == 0){
			RemoveModel(i);
			GetInfo(i)->m_flags = 0;
		}
}

void CStreamingData::LoadSceneCollision(const CVector &pos)
{
	CColStore::LoadCollision(pos);
	ProcessRequests(true, false);
}

void CStreamingData::LoadScene(const CVector &pos)
{
	eLevelName level = gpTheZones->GetLevelFromPosition(&pos);
	if(level == LEVEL_GENERIC)
		level = CGame::currLevel;
	CGame::currLevel = level;
	cWorldStream::Instance()->LoadScene(pos);
	CMattRenderer::Instance()->Reset();
	FlushRequestList();
	CRenderer::m_loadingPriority = false;
	DeleteAllRslObjects();
	CRenderer::RequestObjectsInFrustum();
	if(CGame::currArea == AREA_MAIN_MAP)
		for(int32 i = 0; i < 5; i++)
			LoadZoneVehicle(pos);
	StreamZoneModels(pos);
	if(!CCutsceneMgr::GetProcessing())
		CColStore::LoadCollision(pos);
	ProcessRequests(true, false);
	cMenu::Instance()->unk_3B6B20(false);
}

bool CStreamingData::IsTexListUsedByRequestedModels(int32 slot)
{
	for(CStreamingRequest *request = m_requests.GetFirst(); request != m_requests.Head(); request = request->next){
		int32 id = request->m_streamId;
		if(id != -1 && id < m_firstTexList &&
		   CModelInfo::GetModelInfo(id)->GetTexListSlot() == slot)
			return true;
	}
	return false;
}

bool CStreamingData::AreAnimsUsedByRequestedModels(int32 block)
{
	for(CStreamingRequest *request = m_requests.GetFirst(); request != m_requests.Head(); request = request->next){
		int32 id = request->m_streamId;
		if(id != -1 && id < m_firstTexList &&
		   CModelInfo::GetModelInfo(id)->GetAnimFileIndex() == block)
			return true;
	}
	return false;
}

void CStreamingData::LoadInitialVehicles()
{
	ms_numVehiclesLoaded = 0;
	ms_lastVehicleDeleted = 0;
	RequestModel(VCS_MI_POLICE, STREAMFLAGS_DONT_REMOVE, nil);
}

bool CStreamingData::AddToLoadedVehiclesList(int32 modelId)
{
	int32 i;

	if(ms_numVehiclesLoaded < desiredNumVehiclesLoaded){
		// still room for vehicles
		for(i = 0; i < MAXVEHICLESLOADED && ms_vehiclesLoaded[ms_lastVehicleDeleted] != -1; i++){
			ms_lastVehicleDeleted++;
			if(ms_lastVehicleDeleted == MAXVEHICLESLOADED)
				ms_lastVehicleDeleted = 0;
		}
	}else{
		// find vehicle we can remove
		int32 id = -1;
		for(i = 0; i < MAXVEHICLESLOADED; i++){
			int32 model = ms_vehiclesLoaded[ms_lastVehicleDeleted];
			if(model != -1 && CanRemoveModel(model) && CModelInfo::GetModelInfo(model)->GetNumRefs() == 0){
				id = model;
				break;
			}
			ms_lastVehicleDeleted++;
			if(ms_lastVehicleDeleted == MAXVEHICLESLOADED)
				ms_lastVehicleDeleted = 0;
		}
		if(id != -1)
			RemoveModel(id);
		else{
			// didn't find anything, try a free slot
			int32 slot = GetAvailableVehicleSlot();
			if(slot == -1)
				return false;	// still no luck
			ms_lastVehicleDeleted = slot;
		}
	}
	ms_numVehiclesLoaded++;

	ms_vehiclesLoaded[ms_lastVehicleDeleted] = modelId;
	ms_lastVehicleDeleted++;
	if(ms_lastVehicleDeleted == MAXVEHICLESLOADED)
		ms_lastVehicleDeleted = 0;
	CVehicleModelInfo *mi = (CVehicleModelInfo*)CModelInfo::GetModelInfo(modelId);
	if(mi->m_vehicleClass != -1)
		CCarCtrl::AddToLoadedVehicleArray(modelId, mi->m_vehicleClass, mi->m_frequency);
	return true;
}

int32 CStreamingData::GetAvailableVehicleSlot()
{
	int32 i;

	for(i = 0; i < MAXVEHICLESLOADED; i++)
		if(ms_vehiclesLoaded[i] == -1)
			return i;
	return -1;
}

bool CStreamingData::RemoveLoadedVehicle()
{
	int32 i, id;

	i = 0;
	do{
		ms_lastVehicleDeleted++;
		if(ms_lastVehicleDeleted == MAXVEHICLESLOADED)
			ms_lastVehicleDeleted = 0;
		id = ms_vehiclesLoaded[ms_lastVehicleDeleted];
		if(++i > MAXVEHICLESLOADED)
			return false;
	}while(id == -1 || !CanRemoveModel(id) || CModelInfo::GetModelInfo(id)->GetNumRefs() > 0 || !HasModelLoaded(id));

	RemoveModel(id);
	return true;
}

int32 CStreamingData::GetLoadedVehicle(int32 i)
{
	return ms_vehiclesLoaded[i];
}

void CStreamingData::LoadZoneVehicle(const CVector &pos)
{
	CZoneInfo zone;

	gpTheZones->GetZoneInfoForTimeOfDay(&pos, &zone);
	int32 model = CCarCtrl::ChooseCarModelToLoad(CCarCtrl::ChooseCarRating(&zone));
	RequestModel(model, STREAMFLAGS_DEPENDENCY, "ZoneVehicle");
}

void CStreamingData::StreamVehiclesAndPeds()
{
	int32 i, model;
	static int32 timeBeforeNextLoad = 0;	// 0x48A014

	if(CRecordDataForGame::RecordingState == RECORDSTATE_1 || CRecordDataForGame::RecordingState == RECORDSTATE_2)
		return;

	RequestModel(VCS_MI_PCJ_POLICE, STREAMFLAGS_DONT_REMOVE, "PoliceBike");
	RequestModel(VCS_MI_BIKECOP, STREAMFLAGS_DONT_REMOVE, "BikeCop");

	if(FindPlayerPed() && FindPlayerPed()->m_Wanted.AreSwatRequired()){
		RequestModel(VCS_MI_ENFORCER, STREAMFLAGS_DONT_REMOVE, "Enforcer");
		RequestModel(VCS_MI_SWAT, STREAMFLAGS_DONT_REMOVE, "Swat");
	}else{
		SetModelIsDeletable(VCS_MI_ENFORCER);
		if(!HasModelLoaded(VCS_MI_ENFORCER))
			SetModelIsDeletable(VCS_MI_SWAT);
	}

	if(FindPlayerPed() && FindPlayerPed()->m_Wanted.AreFbiRequired()){
		RequestModel(VCS_MI_FBICAR, STREAMFLAGS_DONT_REMOVE, "FbiCar");
		RequestModel(VCS_MI_FBI, STREAMFLAGS_DONT_REMOVE, "FbiPed");
	}else{
		SetModelIsDeletable(VCS_MI_FBICAR);
		if(!HasModelLoaded(VCS_MI_FBICAR))
			SetModelIsDeletable(VCS_MI_FBI);
	}

	if(FindPlayerPed() && FindPlayerPed()->m_Wanted.AreArmyRequired()){
		RequestModel(VCS_MI_RHINO, STREAMFLAGS_DONT_REMOVE, "Rhino");
		RequestModel(VCS_MI_BARRACKS, STREAMFLAGS_DONT_REMOVE, "Barracks");
		RequestModel(VCS_MI_ARMY, STREAMFLAGS_DONT_REMOVE, "ArmyPed");
	}else{
		SetModelIsDeletable(VCS_MI_BARRACKS);
		SetModelIsDeletable(VCS_MI_RHINO);
		if(!HasModelLoaded(VCS_MI_BARRACKS) && !HasModelLoaded(VCS_MI_RHINO))
			SetModelIsDeletable(VCS_MI_ARMY);
	}

	if(FindPlayerPed() && FindPlayerPed()->m_Wanted.NumOfHelisRequired() > 0)
		RequestModel(VCS_MI_CHOPPER, STREAMFLAGS_DONT_REMOVE, "PoliceHeli");
	else
		SetModelIsDeletable(VCS_MI_CHOPPER);

	if(FindPlayerPed() && FindPlayerPed()->m_Wanted.AreMiamiViceRequired()){
		SetModelIsDeletable(VCS_MI_VICE1);
		SetModelIsDeletable(VCS_MI_VICE2);
		RequestModel(VCS_MI_VICECAR, STREAMFLAGS_DONT_REMOVE, nil);
		if(CPopulation::NumMiamiViceCops == 0)
			switch(CCarCtrl::MiamiViceCycle){
			case 0: case 1: case 2: case 3:
				RequestModel(VCS_MI_VICE1, STREAMFLAGS_DONT_REMOVE, "Vice");
				RequestModel(VCS_MI_VICE2, STREAMFLAGS_DONT_REMOVE, "Vice");
				break;
			}
	}else{
		SetModelIsDeletable(VCS_MI_VICECAR);
		SetModelIsDeletable(VCS_MI_VICE1);
		SetModelIsDeletable(VCS_MI_VICE2);
	}

	if(timeBeforeNextLoad < 0){
		if(ms_numVehiclesLoaded <= desiredNumVehiclesLoaded){
			CVector coors = FindPlayerCoors();
			CZoneInfo zone;
			gpTheZones->GetZoneInfoForTimeOfDay(&coors, &zone);
			int32 maxReq = -1;
			int32 mostRequestedRating = -1;
			for(i = 1; i < CCarCtrl::TOTAL_CUSTOM_CLASSES; i++){
				if(CCarCtrl::TotalNumOfCarsOfRating[i] != 0 && CCarCtrl::NumRequestsOfCarRating[i] > maxReq &&
				   (i == 0 && zone.carThreshold[0] != 0 ||
				    i > 0 && zone.carThreshold[i] != zone.carThreshold[i - 1])){
					maxReq = CCarCtrl::NumRequestsOfCarRating[i];
					mostRequestedRating = i;
				}
			}
			model = CCarCtrl::ChooseCarModelToLoad(mostRequestedRating);
			if(!HasModelLoaded(model)){
				CVehicleModelInfo *mi = (CVehicleModelInfo*)CModelInfo::GetModelInfo(model);
				int32 level = 1 << (CGame::currLevel - 1);
				if(mi->m_levels & level){
					RequestModel(model, STREAMFLAGS_DEPENDENCY, "AmbVehicle");
					timeBeforeNextLoad = 350;
				}
			}
			CCarCtrl::NumRequestsOfCarRating[mostRequestedRating] = 0;
		}
	}else
		timeBeforeNextLoad--;
}

void CStreamingData::StreamZoneModels(const CVector &pos)
{
	int32 i, model;
	int32 gangsToLoad, gangCarsToLoad, bit;
	CZoneInfo info;
	static int32 timeBeforeNextLoad = 0;	// 0x48A01C

	gpTheZones->GetZoneInfoForTimeOfDay(&pos, &info);

	if(info.pedGroup != ms_currentPedGrp){
		// unload previous group
		if(ms_currentPedGrp != -1)
			for(i = 0; i < NUMMODELSPERPEDGROUP; i++){
				ms_bIsPedFromPedGroupLoaded[i] = false;
				model = CPopulation::GetModelOfPedGroup(ms_currentPedGrp, i);
				if(model != -1){
					SetModelIsDeletable(model);
					SetModelTexListIsDeletable(model);
				}
			}

		ms_currentPedGrp = info.pedGroup;

		for(i = 0; i < MAXZONEPEDSLOADED; i++){
			do
				model = CGeneral::GetRandomNumberInRange(0, NUMMODELSPERPEDGROUP);
			while(ms_bIsPedFromPedGroupLoaded[model]);
			ms_bIsPedFromPedGroupLoaded[model] = true;
			model = CPopulation::GetModelOfPedGroup(ms_currentPedGrp, model);
			if(model != -1)
				RequestModel(model, STREAMFLAGS_DEPENDENCY, "NewZonePed");
		}
		timeBeforeNextLoad = 300;
		ms_numPedsLoaded = MAXZONEPEDSLOADED;
	}

	if(timeBeforeNextLoad < 0){
		// Switch a ped
		// Find a ped to unload
		for(i = 0; i < NUMMODELSPERPEDGROUP; i++)
			if(ms_bIsPedFromPedGroupLoaded[i]){
				model = CPopulation::GetModelOfPedGroup(ms_currentPedGrp, i);
				if(model != -1 && CModelInfo::GetModelInfo(model)->GetNumRefs() == 0)
					break;
			}
		// And load a new one
		if(i != NUMMODELSPERPEDGROUP || ms_numPedsLoaded < MAXZONEPEDSLOADED){
			int32 newModel;
			do
				newModel = CGeneral::GetRandomNumberInRange(0, NUMMODELSPERPEDGROUP);
			while(ms_bIsPedFromPedGroupLoaded[newModel]);
			if(ms_numPedsLoaded == MAXZONEPEDSLOADED)
				ms_bIsPedFromPedGroupLoaded[i] = false;
			ms_bIsPedFromPedGroupLoaded[newModel] = true;
			newModel = CPopulation::GetModelOfPedGroup(ms_currentPedGrp, newModel);
			if(newModel != model){
				RequestModel(newModel, STREAMFLAGS_DEPENDENCY, "AmbPed");
				if(ms_numPedsLoaded == MAXZONEPEDSLOADED){
					SetModelIsDeletable(model);
					SetModelTexListIsDeletable(model);
				}else
					ms_numPedsLoaded++;
				timeBeforeNextLoad = 300;
			}
		}
	}else
		timeBeforeNextLoad--;

	if(!CStreaming::HasModelLoaded(VCS_MI_MALE01))
		RequestModel(VCS_MI_MALE01, STREAMFLAGS_DONT_REMOVE, "DefaultPed");
	if(!CStreaming::HasModelLoaded(VCS_MI_TAXI_D))
		RequestModel(VCS_MI_TAXI_D, STREAMFLAGS_DONT_REMOVE, "PedCabbie");

	gangsToLoad = 0;
	gangCarsToLoad = 0;
	if(info.gangPedThreshold[0] != info.copPedThreshold)
		gangsToLoad = 1;
	for(i = 1; i < NUM_GANGS; i++)
		if(info.gangPedThreshold[i] != info.gangPedThreshold[i - 1])
			gangsToLoad |= 1 << i;
	if(info.gangThreshold[0] != info.copThreshold)
		gangCarsToLoad |= 1;
	for(i = 1; i < NUM_GANGS; i++)
		if(info.gangThreshold[i] != info.gangThreshold[i - 1])
			gangCarsToLoad |= 1 << i;

	gangsToLoad |= gangCarsToLoad;
	if(gangsToLoad != ms_loadedGangs || gangCarsToLoad != ms_loadedGangCars){
		for(i = 0; i < NUM_GANGS; i++){
			bit = 1 << i;

			if(gangsToLoad & bit){
				if((ms_loadedGangs & bit) == 0){
					RequestModel(CGangs::GetGangPedModel1(i), STREAMFLAGS_DEPENDENCY, "GangPed");
					RequestModel(CGangs::GetGangPedModel2(i), STREAMFLAGS_DEPENDENCY, "GangPed");
					ms_loadedGangs |= bit;
				}
			}else if(ms_loadedGangs & bit){
				SetModelIsDeletable(CGangs::GetGangPedModel1(i));
				SetModelIsDeletable(CGangs::GetGangPedModel2(i));
				SetModelTexListIsDeletable(CGangs::GetGangPedModel1(i));
				SetModelTexListIsDeletable(CGangs::GetGangPedModel2(i));
				ms_loadedGangs &= ~bit;
			}

			if(CGangs::GetGangVehicleModel(i) != -1){
				if(gangCarsToLoad & bit){
					if((ms_loadedGangCars & bit) == 0)
						RequestModel(CGangs::GetGangVehicleModel(i), STREAMFLAGS_DEPENDENCY, "GangVehicle");
				}else if(ms_loadedGangCars & bit){
					SetModelIsDeletable(CGangs::GetGangVehicleModel(i));
					SetModelTexListIsDeletable(CGangs::GetGangVehicleModel(i));
				}
			}
		}
		ms_loadedGangCars = gangCarsToLoad;
	}
}

void CStreamingData::RemoveCurrentZonesModels()
{
	int32 i;

	if(ms_currentPedGrp != -1)
		for(i = 0; i < NUMMODELSPERPEDGROUP; i++){
			ms_bIsPedFromPedGroupLoaded[i] = false;
			int32 model = CPopulation::GetModelOfPedGroup(ms_currentPedGrp, i);
			if(model != -1){
				SetModelIsDeletable(model);
				SetModelTexListIsDeletable(model);
			}
		}

	RequestModel(VCS_MI_MALE01, STREAMFLAGS_DONT_REMOVE, "DefaultPed");
	RequestModel(VCS_MI_TAXI_D, STREAMFLAGS_DONT_REMOVE, "PedCabbie");

	for(i = 0; i < NUM_GANGS; i++){
		if(CGangs::GetGangPedModel1(i) != -1){
			SetModelIsDeletable(CGangs::GetGangPedModel1(i));
			SetModelTexListIsDeletable(CGangs::GetGangPedModel1(i));
		}
		if(CGangs::GetGangPedModel2(i) != -1){
			SetModelIsDeletable(CGangs::GetGangPedModel2(i));
			SetModelTexListIsDeletable(CGangs::GetGangPedModel2(i));
		}
		if(CGangs::GetGangVehicleModel(i) != -1){
			SetModelIsDeletable(CGangs::GetGangVehicleModel(i));
			SetModelTexListIsDeletable(CGangs::GetGangVehicleModel(i));
		}
	}

	ms_currentPedGrp = -1;
	ms_loadedGangs = 0;
	ms_loadedGangCars = 0;
}

bool CStreamingData::RemoveLoadedZoneModel()
{
	int32 i;

	if(ms_currentPedGrp == -1)
		return false;

	for(i = 0; i < NUMMODELSPERPEDGROUP; i++){
		int32 model = CPopulation::GetModelOfPedGroup(ms_currentPedGrp, i);
		if(model != -1 && ms_bIsPedFromPedGroupLoaded[i] &&
		   HasModelLoaded(model) && CanRemoveModel(model) &&
		   CModelInfo::GetModelInfo(model)->GetNumRefs() == 0){
			RemoveModel(model);
			ms_bIsPedFromPedGroupLoaded[i] = false;
			ms_numPedsLoaded--;
			return true;
		}
	}
	return false;
}

bool CStreamingData::RemoveRequest(uint32 excludeMask)
{
	if(m_processing)
		return false;

	for(CStreamingRequest *request = m_requests.GetFirst(); request != m_requests.Head(); request = request->next){
		int32 id = request->m_streamId;
		if(id < 0)
			continue;
		if(GetInfo(id)->m_flags & excludeMask)
			continue;
		if(id < m_firstTexList){
			RemoveModel(id);
			ProcessRequests(false, false);
			return true;
		}else if(id < m_firstCol){
			if(!IsTexListUsedByRequestedModels(StreamIdToTexList(id))){
				RemoveModel(id);
				ProcessRequests(false, false);
				return true;
			}
		}else if(id < m_firstAnim){
			RemoveModel(id);
			ProcessRequests(false, false);
			return true;
		}else if(!AreAnimsUsedByRequestedModels(StreamIdToAnim(id))){
			RemoveModel(id);
			ProcessRequests(false, false);
			return true;
		}
	}
	return false;
}

bool CStreamingData::RemoveLeastUsedModel(uint32 excludeMask)
{
	CStreamingInfo *si;
	int32 i;

	for(si = m_loadedList.GetFirst(); si != m_loadedList.Head(); si = si->next){
		if(si->m_flags & excludeMask || si->m_loadState == STREAMSTATE_NOTLOADED)
			continue;
		int32 id = GetStreamId(si);
		if(id < m_firstTexList){
			if(CModelInfo::GetModelInfo(id)->GetNumRefs() <= 0){
				RemoveModel(id);
				return true;
			}
		}else if(id < m_firstCol){
			int32 slot = StreamIdToTexList(id);
			if(CTexListStore::GetNumRefs(slot) <= 0 && !IsTexListUsedByRequestedModels(slot)){
				RemoveModel(id);
				return true;
			}
		}else if(id < m_firstAnim){
			RemoveModel(id);
			return true;
		}else{
			int32 block = StreamIdToAnim(id);
			if(CAnimManager::Instance()->GetNumRefsToAnimBlock(block) <= 0 && !AreAnimsUsedByRequestedModels(block)){
				RemoveModel(id);
				return true;
			}
		}
	}

	if(ms_numVehiclesLoaded > 4 && RemoveLoadedVehicle())
		return true;
	if(RemoveRequest(excludeMask))
		return true;

	for(i = m_firstTexList - 1; i > 0; i--)
		if(HasModelLoaded(i) && (GetInfo(i)->m_flags & excludeMask) == 0 &&
		   CModelInfo::GetModelInfo(i)->GetNumRefs() == 0){
			RemoveModel(i);
			return true;
		}
	return false;
}

void CStreamingData::DeleteRslObjectsBehindCamera(int32 size)
{
	int32 ix, iy;
	int32 inc;

	CStreaming::_MoveMemory(size, false);
	if(cSmallHeap::msInstance.GetLargestFreeBlock() >= size)
		return;

	ix = GetSectorIndexX(TheCamera.GetPosition().x);
	iy = GetSectorIndexY(TheCamera.GetPosition().y);
	float forwardX = TheCamera.GetForward().x;
	float forwardY = TheCamera.GetForward().y;

	if(Abs(forwardX) > Abs(forwardY)){
		// looking west/east
		int32 x, y;
		int32 xmin, xmax, ymin, ymax;

		ymin = Max(iy - 10, 0);
		ymax = Min(iy + 10, NUMSECTORS_Y - 1);

		// Delete a block of sectors that we know is behind the camera
		if(forwardX > 0.0f){
			// looking east
			xmin = Max(ix - 10, 0);
			xmax = Max(ix - 2, 0);
			inc = 1;
		}else{
			// looking west
			xmax = Min(ix + 2, NUMSECTORS_X - 1);
			xmin = Min(ix + 10, NUMSECTORS_X - 1);
			inc = -1;
		}
		for(x = xmin; x != xmax; x += inc)
			for(y = ymin; y <= ymax; y++)
				if(DeleteRslObjectsBehindCameraInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_BUILDINGS], size) ||
				   DeleteRslObjectsBehindCameraInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_DUMMIES], size) ||
				   DeleteRslObjectsBehindCameraInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_OBJECTS], size))
					return;

		while(RemoveLoadedZoneModel()){
			CStreaming::_MoveMemory(size, false);
			if(cSmallHeap::msInstance.GetLargestFreeBlock() >= size)
				return;
		}

		// Now a block that intersects with the camera's frustum
		if(forwardX > 0.0f){
			// looking east
			xmin = Max(ix - 2, 0);
			xmax = Min(ix + 10, NUMSECTORS_X - 1);
			inc = 1;
		}else{
			// looking west
			xmin = Min(ix + 2, NUMSECTORS_X - 1);
			xmax = Max(ix - 10, 0);
			inc = -1;
		}
		for(x = xmax; x != xmin; x -= inc)
			for(y = ymin; y <= ymax; y++)
				if(DeleteRslObjectsNotInFrustumInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_BUILDINGS], size) ||
				   DeleteRslObjectsNotInFrustumInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_DUMMIES], size) ||
				   DeleteRslObjectsNotInFrustumInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_OBJECTS], size))
					return;

		if(RemoveReferencedTexLists(size))
			return;

		// As last resort, delete objects from the last step more aggressively
		for(x = xmax; x != xmin; x -= inc)
			for(y = ymin; y <= ymax; y++)
				if(DeleteRslObjectsBehindCameraInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_BUILDINGS], size) ||
				   DeleteRslObjectsBehindCameraInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_DUMMIES], size) ||
				   DeleteRslObjectsBehindCameraInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_OBJECTS], size))
					return;
	}else{
		// looking north/south
		int32 x, y;
		int32 xmin, xmax, ymin, ymax;

		xmin = Max(ix - 10, 0);
		xmax = Min(ix + 10, NUMSECTORS_X - 1);

		// Delete a block of sectors that we know is behind the camera
		if(forwardY > 0.0f){
			// looking north
			ymin = Max(iy - 10, 0);
			ymax = Max(iy - 2, 0);
			inc = 1;
		}else{
			// looking south
			ymax = Min(iy + 2, NUMSECTORS_Y - 1);
			ymin = Min(iy + 10, NUMSECTORS_Y - 1);
			inc = -1;
		}
		for(y = ymin; y != ymax; y += inc)
			for(x = xmin; x <= xmax; x++)
				if(DeleteRslObjectsBehindCameraInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_BUILDINGS], size) ||
				   DeleteRslObjectsBehindCameraInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_DUMMIES], size) ||
				   DeleteRslObjectsBehindCameraInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_OBJECTS], size))
					return;

		while(RemoveLoadedZoneModel()){
			CStreaming::_MoveMemory(size, false);
			if(cSmallHeap::msInstance.GetLargestFreeBlock() >= size)
				return;
		}

		// Now a block that intersects with the camera's frustum
		if(forwardY > 0.0f){
			// looking north
			ymin = Max(iy - 2, 0);
			ymax = Min(iy + 10, NUMSECTORS_Y - 1);
			inc = 1;
		}else{
			// looking south
			ymin = Min(iy + 2, NUMSECTORS_Y - 1);
			ymax = Max(iy - 10, 0);
			inc = -1;
		}
		for(y = ymax; y != ymin; y -= inc)
			for(x = xmin; x <= xmax; x++)
				if(DeleteRslObjectsNotInFrustumInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_BUILDINGS], size) ||
				   DeleteRslObjectsNotInFrustumInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_DUMMIES], size) ||
				   DeleteRslObjectsNotInFrustumInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_OBJECTS], size))
					return;

		if(RemoveReferencedTexLists(size))
			return;

		// As last resort, delete objects from the last step more aggressively
		for(y = ymax; y != ymin; y -= inc)
			for(x = xmin; x <= xmax; x++)
				if(DeleteRslObjectsBehindCameraInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_BUILDINGS], size) ||
				   DeleteRslObjectsBehindCameraInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_DUMMIES], size) ||
				   DeleteRslObjectsBehindCameraInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_OBJECTS], size))
					return;
	}

	while(cSmallHeap::msInstance.GetLargestFreeBlock() < size && RemoveLeastUsedModel(STREAMFLAGS_CANT_REMOVE))
		CStreaming::_MoveMemory(size, false);
	CStreaming::_MoveMemory(size, true);
	while(cSmallHeap::msInstance.GetLargestFreeBlock() < size && RemoveLeastUsedModel(STREAMFLAGS_CANT_REMOVE))
		CStreaming::_MoveMemory(size, false);

	if(cSmallHeap::msInstance.GetLargestFreeBlock() < size){
		int32 models[32];
		int32 counts[32];
		int32 numModels = 0;

		CPedPool *pedPool = CPools::GetPedPool();
		for(int32 i = 0; i < pedPool->GetSize() && numModels < 32; i++){
			CPed *ped = pedPool->GetSlot(i);
			if(ped && ped->CanBeDeleted()){
				int32 model = ped->GetModelIndex();
				if(!CanRemoveModel(model))
					continue;
				int32 j;
				for(j = 0; j < numModels; j++)
					if(models[j] == model)
						break;
				if(j == numModels){
					models[numModels] = model;
					counts[numModels] = 0;
					numModels++;
				}
				if(ped->GetIsOnScreen())
					counts[j] += 5;
				else
					counts[j]++;
			}
		}

		while(cSmallHeap::msInstance.GetLargestFreeBlock() < size){
			int32 minCount = 10000;
			int32 minModel = -1;
			for(int32 j = 0; j < numModels; j++)
				if(models[j] != -1 && counts[j] < minCount){
					minCount = counts[j];
					minModel = j;
				}
			if(minModel == -1){
				break;
			}

			int32 model = models[minModel];
			SetModelIsDeletable(model);
			SetModelTexListIsDeletable(model);
			for(int32 i = 0; i < pedPool->GetSize(); i++){
				CPed *ped = pedPool->GetSlot(i);
				if(ped && ped->CanBeDeleted() && ped->GetModelIndex() == model)
					CPopulation::RemovePed(ped);
			}
			models[minModel] = -1;
			if(RemoveLoadedZoneModel() || RemoveLeastUsedModel(STREAMFLAGS_CANT_REMOVE)){
				CStreaming::_MoveMemory(size, true);
			}
		}
	}

	bool noVehicles = false;
	while(cSmallHeap::msInstance.GetLargestFreeBlock() < size && !noVehicles){
		int32 failed[MAXVEHICLESLOADED];

		CVehiclePool *vehiclePool = CPools::GetVehiclePool();
		Fill(failed, failed + MAXVEHICLESLOADED, 0);
		for(;;){
			int32 minCount = 10000;
			int32 minModel = -1;
			for(int32 j = 0; j < MAXVEHICLESLOADED; j++){
				int32 model = ms_vehiclesLoaded[j];
				if(model != -1 && !failed[j] && HasModelLoaded(model) && CanRemoveModel(model)){
					int32 count = CModelInfo::GetModelInfo(model)->GetNumRefs();
					for(int32 i = 0; i < vehiclePool->GetSize(); i++){
						CVehicle *vehicle = vehiclePool->GetSlot(i);
						if(vehicle && vehicle->GetModelIndex() == model && vehicle->GetIsOnScreen())
							count += 5;
					}
					if(count < minCount){
						minCount = count;
						minModel = j;
					}
				}
			}
			if(minModel == -1){
				noVehicles = true;
				break;
			}

			int32 model = ms_vehiclesLoaded[minModel];
			for(int32 i = 0; i < vehiclePool->GetSize(); i++){
				CVehicle *vehicle = vehiclePool->GetSlot(i);
				if(vehicle && vehicle->GetModelIndex() == model && vehicle->CanBeDeleted()){
					CWorld::Remove(vehicle);
					delete vehicle;
				}
			}
			if(RemoveLoadedVehicle() || RemoveLeastUsedModel(STREAMFLAGS_CANT_REMOVE)){
				CStreaming::_MoveMemory(size, true);
				break;
			}
			failed[minModel] = true;
		}
	}
}

bool CStreamingData::DeleteRslObjectsBehindCameraInSectorList(CPtrList &list, int32 size)
{
	CPtrNode *node = list.first;

	while(node){
		CEntity *e = (CEntity*)node->item;
		node = node->next;
		if(e->bStreamingDontDelete == false && e->bImBeingRendered == false && e->m_rslObject){
			int32 id = e->GetModelIndex();
			if(GetInfo(id)->IsLinked() && FindPlayerPed()->m_pCurSurface != e){
				e->DeleteRslObject();
				if(CModelInfo::GetModelInfo(id)->GetNumRefs() == 0){
					RemoveModel(id);
					CStreaming::_MoveMemory(size, false);
					if(cSmallHeap::msInstance.GetLargestFreeBlock() >= size)
						return true;
				}
			}
		}
	}
	return false;
}

bool CStreamingData::DeleteRslObjectsNotInFrustumInSectorList(CPtrList &list, int32 size)
{
	CPtrNode *node = list.first;

	while(node){
		CEntity *e = (CEntity*)node->item;
		node = node->next;
		if(e->bStreamingDontDelete == false && e->bImBeingRendered == false && e->m_rslObject &&
		   (!e->IsVisible() || e->bOffscreen == true)){
			int32 id = e->GetModelIndex();
			if(GetInfo(id)->IsLinked()){
				e->DeleteRslObject();
				if(CModelInfo::GetModelInfo(id)->GetNumRefs() == 0){
					RemoveModel(id);
					CStreaming::_MoveMemory(size, false);
					if(cSmallHeap::msInstance.GetLargestFreeBlock() >= size)
						return true;
				}
			}
		}
	}
	return false;
}

void CStreamingData::DeleteRslObjectsInSectorList(CPtrList &list)
{
	CPtrNode *node = list.first;

	while(node){
		CEntity *e = (CEntity*)node->item;
		node = node->next;
		if(e->bStreamingDontDelete == false && e->bImBeingRendered == false)
			e->DeleteRslObject();
	}
}

void CStreamingData::DeleteAllRslObjects()
{
	int32 x, y;

	for(x = 0; x < NUMSECTORS_X; x++)
		for(y = 0; y < NUMSECTORS_Y; y++){
			DeleteRslObjectsInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_BUILDINGS]);
			DeleteRslObjectsInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_BUILDINGS_OVERLAP]);
			DeleteRslObjectsInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_OBJECTS]);
			DeleteRslObjectsInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_OBJECTS_OVERLAP]);
			DeleteRslObjectsInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_DUMMIES]);
			DeleteRslObjectsInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_DUMMIES_OVERLAP]);
		}
}

void CStreamingData::DeleteRslObjectsAfterDeath(const CVector &pos)
{
	int32 ix, iy;
	CVector camPos = TheCamera.GetPosition();	// not used

	ix = GetSectorIndexX(pos.x);
	iy = GetSectorIndexY(pos.y);

	for(int32 x = 0; x < NUMSECTORS_X; x++)
		for(int32 y = 0; y < NUMSECTORS_Y; y++){
			if(Abs((float)(ix - x)) <= 3.0f)
				continue;
			if(Abs((float)(iy - y)) <= 3.0f)
				continue;
			DeleteRslObjectsInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_BUILDINGS]);
			DeleteRslObjectsInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_BUILDINGS_OVERLAP]);
			DeleteRslObjectsInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_OBJECTS]);
			DeleteRslObjectsInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_OBJECTS_OVERLAP]);
			DeleteRslObjectsInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_DUMMIES]);
			DeleteRslObjectsInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_DUMMIES_OVERLAP]);
		}
}

void CStreamingData::RemoveUnusedModelsInLoadedList()
{
	int32 i;
	CStreamingInfo *si;

	for(i = 0; i < MAXVEHICLESLOADED; i++)
		CStreaming::RemoveLoadedVehicle();

	si = m_loadedList.GetFirst();
	while(si != m_loadedList.Head()){
		int32 id = GetStreamId(si);
		si = si->next;
		if(id < m_firstTexList){
			if(CModelInfo::GetModelInfo(id)->GetNumRefs() == 0){
				RemoveModel(id);
				si = m_loadedList.GetFirst();
			}
		}else if(id < m_firstCol){
			int32 slot = StreamIdToTexList(id);
			if(CTexListStore::GetNumRefs(slot) == 0 && !IsTexListUsedByRequestedModels(slot))
				RemoveModel(id);
		}else if(id < m_firstAnim){
			StreamIdToCol(id);
			RemoveModel(id);
		}
	}
}

bool CStreamingData::RemoveReferencedTexLists(int32 size)
{
	CStreamingInfo *si, *next;

	for(si = m_loadedList.GetFirst(); si != m_loadedList.Head(); si = next){
		int32 id = GetStreamId(si);
		next = si->next;
		if(id >= m_firstTexList && id < m_firstCol){
			int32 slot = StreamIdToTexList(id);
			if(CTexListStore::GetNumRefs(slot) == 0 && !IsTexListUsedByRequestedModels(slot)){
				RemoveModel(id);
				CStreaming::_MoveMemory(size, false);
				if(cSmallHeap::msInstance.GetLargestFreeBlock() >= size)
					return true;
			}
		}
	}
	return false;
}

void CStreamingData::MakeSpaceFor(int32 size)
{
	gpuReleaseReferences();
	while(cSmallHeap::msInstance.GetLargestFreeBlock() < (uint32)size){
		if(!RemoveLeastUsedModel(STREAMFLAGS_CANT_REMOVE)){
			DeleteRslObjectsBehindCamera(size);
			break;
		}
		CStreaming::_MoveMemory(size, false);
	}
}

void CStreamingData::unk_3CB7D8()
{
}

void CStreaming::Init(CStreamingData *data)
{
	mspInst = data;
	mspInst->Init();
}

void CStreaming::ReInit()
{
	mspInst->ReInit();
}

void CStreaming::LoadInitialPeds()
{
	RequestModel(VCS_MI_MALE01, STREAMFLAGS_DONT_REMOVE, "InitialPed");
	RequestModel(VCS_MI_COP, STREAMFLAGS_DONT_REMOVE, "InitialPed");
	RequestModel(VCS_MI_TAXI_D, STREAMFLAGS_DONT_REMOVE, "InitialPed");
}

void CStreaming::LoadInitialVehicles()
{
	mspInst->LoadInitialVehicles();
}

void CStreaming::LoadInitialWeapons()
{
	RequestModel(VCS_MI_NIGHTSTICK, STREAMFLAGS_DONT_REMOVE, "InitialWep");
	RequestModel(VCS_MI_WEAPON_364, STREAMFLAGS_DONT_REMOVE, "InitialWep");
	RequestModel(VCS_MI_MISSILE, STREAMFLAGS_DONT_REMOVE, "InitialWep");
}

void CStreaming::RequestModel(int32 id, int32 flags, const char *name)
{
	mspInst->RequestModel(id, flags, name);
}

void CStreaming::RequestModel(int32 id, const char *name)
{
	mspInst->RequestModel(id, 0, name);
}

void CStreaming::RequestSpecialModel(int32 modelId, const char *modelName, int32 flags)
{
	mspInst->RequestSpecialModel(modelId, modelName, flags);
}

void CStreaming::RequestSpecialChar(int32 charId, const char *modelName, int32 flags)
{
	mspInst->RequestSpecialModel(VCS_MI_SPECIAL01 + charId, modelName, flags);
}

void CStreaming::Update()
{
	mspInst->Update();
}

void CStreaming::RemoveModel(int32 id)
{
	mspInst->RemoveModel(id);
}

bool CStreaming::LoadRequestedModels()
{
	return mspInst->ProcessRequests(false, false);
}

bool CStreaming::LoadAllRequestedModels(bool priority)
{
	return mspInst->ProcessRequests(true, priority);
}

bool CStreaming::HasModelLoaded(int32 id)
{
	return mspInst->HasModelLoaded(id);
}

bool CStreaming::HasAnimLoaded(int32 slot)
{
	return mspInst->HasModelLoaded(AnimToStreamId(slot));
}

bool CStreaming::HasSpecialCharLoaded(int32 id)
{
	return mspInst->HasModelLoaded(VCS_MI_SPECIAL01 + id);
}

uint8 CStreaming::GetColFlags(int32 slot)
{
	return GetModelFlags(ColToStreamId(slot));
}

int32 CStreaming::ColToStreamId(int32 slot)
{
	return mspInst->ColToStreamId(slot);
}

int32 CStreaming::TexListToStreamId(int32 slot)
{
	return mspInst->TexListToStreamId(slot);
}

int32 CStreaming::AnimToStreamId(int32 slot)
{
	return mspInst->AnimToStreamId(slot);
}

void CStreaming::RequestAnim(int32 slot, int32 flags)
{
	mspInst->RequestModel(mspInst->AnimToStreamId(slot), flags, nil);
}

void CStreaming::RequestCol(int32 slot, int32 flags)
{
	mspInst->RequestModel(mspInst->ColToStreamId(slot), flags, nil);
}

void CStreaming::RequestTexList(int32 slot, int32 flags)
{
	mspInst->RequestModel(mspInst->TexListToStreamId(slot), flags, nil);
}

void CStreaming::RemoveAnim(int32 slot)
{
	mspInst->RemoveModel(mspInst->AnimToStreamId(slot));
}

void CStreaming::RemoveTexList(int32 slot)
{
	mspInst->RemoveModel(mspInst->TexListToStreamId(slot));
}

int32 CStreaming::GetNumRequests()
{
	return GetCount(mspInst->m_requests);
}

bool CStreaming::RemoveLoadedVehicle()
{
	return mspInst->RemoveLoadedVehicle();
}

void CStreaming::RemoveUnusedModelsInLoadedList()
{
	mspInst->RemoveUnusedModelsInLoadedList();
}

void CStreaming::Enable()
{
	mspInst->Enable();
}

void CStreaming::Disable()
{
	mspInst->Disable();
}

uint8 CStreaming::GetModelFlags(int32 id)
{
	return mspInst->GetInfo(id)->m_flags;
}

int32 CStreaming::GetNumInfos()
{
	return mspInst->m_numInfos;
}

void CStreaming::FlushRequestList()
{
	mspInst->FlushRequestList();
}

void CStreaming::unk_3CBE38()
{
	mspInst->unk_3CB7D8();
}

void CStreaming::LoadSceneCollision(const CVector &pos)
{
	mspInst->LoadSceneCollision(pos);
}

void CStreaming::LoadScene(const CVector &pos)
{
	mspInst->LoadScene(pos);
}

void CStreaming::SetModelIsDeletable(int32 id)
{
	mspInst->SetModelIsDeletable(id);
}

void CStreaming::SetModelTexListIsDeletable(int32 id)
{
	mspInst->SetModelTexListIsDeletable(id);
}

void CStreaming::SetMissionDoesntRequireModel(int32 id)
{
	mspInst->SetMissionDoesntRequireModel(id);
}

void CStreaming::SetMissionDoesntRequireAnim(int32 slot)
{
	mspInst->SetMissionDoesntRequireModel(AnimToStreamId(slot));
}

void CStreaming::SetMissionDoesntRequireSpecialChar(int32 id)
{
	mspInst->SetMissionDoesntRequireModel(VCS_MI_SPECIAL01 + id);
}

void CStreaming::SetAmbientMissionDoesntRequireModel(int32 id)
{
	mspInst->SetAmbientMissionDoesntRequireModel(id);
}

void CStreaming::SetAmbientMissionDoesntRequireAnim(int32 slot)
{
	mspInst->SetMissionDoesntRequireModel(AnimToStreamId(slot));	// sic
}

void CStreaming::SetAmbientMissionDoesntRequireSpecialChar(int32 id)
{
	mspInst->SetAmbientMissionDoesntRequireModel(VCS_MI_SPECIAL01 + id);
}

bool CStreaming::IsDisabled()
{
	return mspInst->IsDisabled();
}

void CStreaming::MakeSpaceFor(int32 size)
{
	mspInst->MakeSpaceFor(size);
}

void CStreaming::DeleteRslObjectsAfterDeath(const CVector &pos)
{
	mspInst->DeleteRslObjectsAfterDeath(pos);
}

void CStreaming::RemoveCurrentZonesModels()
{
	mspInst->RemoveCurrentZonesModels();
}

void CStreaming::StreamZoneModels(const CVector &pos)
{
	mspInst->StreamZoneModels(pos);
}

void CStreaming::RemoveBuildingsNotInArea(int32 area)
{
}

void CStreaming::RemoveUnusedBigBuildings(int32 level)
{
}

void CStreaming::RemoveIslandsNotUsed(int32 level)
{
}

int32 CStreaming::GetLoadedVehicle(int32 i)
{
	return mspInst->GetLoadedVehicle(i);
}

void CStreaming::DeleteAllRslObjects()
{
	mspInst->DeleteAllRslObjects();
}

void CStreaming::SetNoSplash(bool noSplash)
{
	mspInst->m_noSplash = noSplash;
}

void CStreaming::SetScriptOfModel(int32 id, uint16 scriptId)
{
	mspInst->GetInfo(id)->m_scriptId = scriptId;
}

// Data that is declared elsewhere; values from the original executable (pc/data.py)
int32 gNumRegisteredPointers[6];	// 0x38E2B0
_STL::hash_set<sPointerKey> gRegisteredPointers;	// 0x40A1D0
