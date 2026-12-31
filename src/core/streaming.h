// CStreaming. In VCS the lists, tables and functions belong to one object (CStreaming::mspInst, part of the game data
// resource); the static functions of CStreaming only pass their arguments on to it
#pragma once
#include "rsl.h"
#include "ptrlist.h"
#include "cdfile.h"
template<class T> uint32 GetCount(cRing<T> &ring); // 0x47EBF8, name ours; belongs to cRing in cdfile.h
enum { NUM_OF_SPECIAL_CHARS = 21 };
class CEntity;
class CVector;
class CDirectory {
public: // as the files on the disc; names of the members after Vice City
	struct DirectoryInfo {
		uint32 offset, size;
		char name[24];
	};
	DirectoryInfo *entries;
	int32 unk_4;
	int32 numEntries; // 0x8 ok
	int32 FindItem(const char *name, uint32 &posn, uint32 &size);
}; // VCS: number of the entry or -1

// The numbers of the first texture list, collision file and animation block are not constants any more, see
// CStreamingData. These are the values of LCS, for the files that still use them
enum {
	STREAM_OFFSET_MODEL = 0,
	STREAM_OFFSET_TXD = 4900,
	STREAM_OFFSET_COL = 6100,
	STREAM_OFFSET_ANIM = 6115,
	NUMSTREAMINFO = 6175,
	TXDSTORESIZE = 2000,
	NUMCOLFILES = STREAM_OFFSET_ANIM - STREAM_OFFSET_COL,
	NUMANIMBLOCKS = NUMSTREAMINFO - STREAM_OFFSET_ANIM
};
enum StreamFlags {
	STREAMFLAGS_DONT_REMOVE = 1,
	STREAMFLAGS_SCRIPTOWNED = 2,
	STREAMFLAGS_DEPENDENCY = 4, // is this right?
	STREAMFLAGS_PRIORITY = 8, // only passed on in VCS, nothing reads it
	STREAMFLAGS_NOFADE = 0x10,
	STREAMFLAGS_20 = 0x20,  // the requests that ProcessRequests(.., true) waits for; changed meaning
	STREAMFLAGS_IN_LEVEL = 0x40, // name ours: model of the level resource, cannot be removed
	STREAMFLAGS_AMBIENT_SCRIPT_OWNED = 0x80,
	STREAMFLAGS_CANT_REMOVE = STREAMFLAGS_DONT_REMOVE | STREAMFLAGS_SCRIPTOWNED | STREAMFLAGS_AMBIENT_SCRIPT_OWNED,
	STREAMFLAGS_KEEP_IN_MEMORY = STREAMFLAGS_CANT_REMOVE | STREAMFLAGS_DEPENDENCY
};
// 2 is not used any more
enum StreamLoadState { STREAMSTATE_NOTLOADED, STREAMSTATE_LOADED, STREAMSTATE_INQUEUE, STREAMSTATE_READING };
enum { MAXVEHICLESLOADED = 20, NUMMODELSPERPEDGROUP = 16, MAXZONEPEDSLOADED = 8, MAXSTREAMREQUESTS = 50 };

struct CStreamingInfo : cRingNode<CStreamingInfo> { // size 0x18 ok
	uint8 m_loadState; // 0x0C ok
	uint8 m_flags;  // 0x0D ok
	uint16 m_scriptId; // 0x0E, name ours: SetScriptOfModel; nobody reads it
	uint32 m_position; // 0x10 ok, in sectors
	uint32 m_size;  // 0x14 ok, in sectors
	uint32 GetCdSize() { return m_size; }
	bool CanRemove() { return (m_flags & STREAMFLAGS_DONT_REMOVE) == 0; } // name ours
};
// A file that is being read. New in VCS, names ours; replaces the two channels of LCS
struct CStreamingRequest : cRingNode<CStreamingRequest> { // size 0x18 ok
	int32 m_streamId; // 0x0C, -1: given up
	uint8 *m_buffer; // 0x10, block of the small heap
	cUmdRequest *m_request; // 0x14
	CStreamingRequest(int32 streamId, uint32 size); // 0x3C6478
	~CStreamingRequest(); // 0x3C6510
};

class CStreamingData {
public: // size 0xF8, name ours
	bool4 m_disabled;  // 0x00, name ours
	int32 ms_memoryUsed;  // 0x04
	int32 m_firstTexList;  // 0x08, names ours: numbers of the first texture list, collision file and animation block
	int32 m_firstCol;  // 0x0C
	int32 m_firstAnim;  // 0x10
	int32 m_numInfos;  // 0x14
	int32 ms_numVehiclesLoaded; // 0x18
	int32 desiredNumVehiclesLoaded; // 0x1C
	int32 ms_vehiclesLoaded[MAXVEHICLESLOADED]; // 0x20
	int32 ms_lastVehicleDeleted; // 0x70
	int32 ms_numPedsLoaded;  // 0x74
	int32 ms_currentPedGrp;  // 0x78
	bool4 ms_bIsPedFromPedGroupLoaded[NUMMODELSPERPEDGROUP]; // 0x7C
	int32 ms_loadedGangs;  // 0xBC
	int32 ms_loadedGangCars; // 0xC0
	cUmdFile *m_file;  // 0xC4, the image
	CStreamingInfo *ms_aInfoForModel; // 0xC8
	cRing<CStreamingInfo> m_loadedList; // 0xCC
	cRing<CStreamingRequest> m_requests; // 0xD8
	CDirectory m_extraObjectsDir; // 0xE4
	bool4 m_noSplash;  // 0xF0, name ours: LoadBigBuildingsWhenNeeded shows no picture
	bool4 m_processing;  // 0xF4, name ours: inside ProcessRequests

	void Init();     // 0x3C6598
	void ReInit();     // 0x3C65F0
	// 0x3C66B0 (the table calls it CStreamingInfo::AddToList); this and the next: names ours
	CStreamingInfo *GetInfo(int32 id);
	int32 ColToStreamId(int32 slot);  // 0x3C66D0
	int32 TexListToStreamId(int32 slot);  // 0x3C66E0
	int32 AnimToStreamId(int32 slot);  // 0x3C66F0
	int32 StreamIdToCol(int32 id);   // 0x3C6700
	int32 StreamIdToTexList(int32 id);  // 0x3C6710
	int32 StreamIdToAnim(int32 id);   // 0x3C6720
	bool HasModelLoaded(int32 id);   // 0x3C6738
	void Enable();     // 0x3C6760, names ours
	void Disable();     // 0x3C6768
	bool IsDisabled();    // 0x3C6778
	void SetModelIsDeletable(int32 id);  // 0x3C6780
	void SetModelTexListIsDeletable(int32 id); // 0x3C6890
	void SetMissionDoesntRequireModel(int32 id); // 0x3C68F0
	void SetAmbientMissionDoesntRequireModel(int32 id); // 0x3C6AE0
	CDirectory *GetExtraObjectsDir();  // 0x3C6C70, name ours
	void Update();     // 0x3C6C78
	void LoadBigBuildingsWhenNeeded();  // 0x3C6D08
	void UpdateZoneModels();   // 0x3C6EB8, name ours (the table calls it CStreaming::Update)
	void UpdateCollision();    // 0x3C6FB0, name ours
	bool ProcessRequests(bool wait, bool priority); // 0x3C7048, name ours: hands over what has been read
	bool ConvertBuffer(int32 id, uint8 *buf); // 0x3C72A8, name ours
	void AddMemoryUsed(int32 id, int32 size); // 0x3C7488, name ours
	bool ConvertModel(int32 id, uint8 *buf, bool unk); // 0x3C7498, name ours (table: ConvertBufferToObject)
	bool ConvertModelBufferChunk(uint8 *buf, int32 id); // 0x3C7678
	bool ConvertTexList(int32 id, uint8 *buf, bool unk); // 0x3C7918, name ours
	bool ConvertTextureBufferChunk(uint8 *buf, int32 id); // 0x3C7940
	bool ConvertCollision(int32 id, uint8 *buf, bool unk); // 0x3C79A8, name ours
	bool ConvertCollisionBufferChunk(uint8 *buf, int32 id); // 0x3C79D0
	bool ConvertAnim(int32 id, uint8 *buf, bool unk); // 0x3C7AD8, name ours
	bool ConvertAnimBufferChunk(uint8 *buf, int32 id); // 0x3C7B28
	void FlushRequestList();   // 0x3C7C58
	bool HaveDependenciesLoaded(int32 id);  // 0x3C7D00, names ours
	void RequestDependencies(int32 id);  // 0x3C7DF8
	void RequestModel(int32 id, int32 flags, const char *name); // 0x3C7ED8
	void RequestSpecialModel(int32 modelId, const char *modelName, int32 flags); // 0x3C81B0
	void RemoveModel(int32 id);   // 0x3C8618
	void RemoveAllUnusedModels();   // 0x3C88E0
	void LoadSceneCollision(const CVector &pos); // 0x3C89C0
	void LoadScene(const CVector &pos);  // 0x3C8A00
	bool IsTexListUsedByRequestedModels(int32 slot); // 0x3C8B48
	bool AreAnimsUsedByRequestedModels(int32 block); // 0x3C8BC8
	void LoadInitialVehicles();   // 0x3C8CA8
	bool AddToLoadedVehiclesList(int32 modelId); // 0x3C8CD8
	int32 GetAvailableVehicleSlot();  // 0x3C8F28
	bool RemoveLoadedVehicle();   // 0x3C8F60
	int32 GetLoadedVehicle(int32 i);  // 0x3C9080, name ours
	void LoadZoneVehicle(const CVector &pos); // 0x3C9090
	void StreamVehiclesAndPeds();   // 0x3C90E8
	void StreamZoneModels(const CVector &pos); // 0x3C95D0
	void RemoveCurrentZonesModels();  // 0x3C9B08
	bool RemoveLoadedZoneModel();   // 0x3C9C90
	bool RemoveRequest(uint32 excludeMask);  // 0x3C9DE8, name ours
	bool RemoveLeastUsedModel(uint32 excludeMask); // 0x3C9F10
	void DeleteRslObjectsBehindCamera(int32 size); // 0x3CA188
	bool DeleteRslObjectsBehindCameraInSectorList(CPtrList &list, int32 size); // 0x3CAEC8
	bool DeleteRslObjectsNotInFrustumInSectorList(CPtrList &list, int32 size); // 0x3CB010
	void DeleteRslObjectsInSectorList(CPtrList &list); // 0x3CB168
	void DeleteAllRslObjects();   // 0x3CB1D0
	void DeleteRslObjectsAfterDeath(const CVector &pos); // 0x3CB2C8
	void RemoveUnusedModelsInLoadedList();  // 0x3CB4D0
	bool RemoveReferencedTexLists(int32 size); // 0x3CB640
	void MakeSpaceFor(int32 size);   // 0x3CB760
	void unk_3CB7D8();    // empty

	bool CanRemoveModel(int32 id) { return (GetInfo(id)->m_flags & STREAMFLAGS_CANT_REMOVE) == 0; }
	void AddToLoadedList(int32 id)
	{
		if (GetInfo(id)->IsLinked() == false)
			m_loadedList.Add(GetInfo(id));
	} // name ours
	int32 GetStreamId(CStreamingInfo *info) { return info - ms_aInfoForModel; } // name ours
};

template<class T> uint32
GetCount(cRing<T> &ring)
{
	uint32 n = 0;
	for (T *node = ring.next; node != ring.Head(); node = node->next)
		n++;
	return n;
}

class CStreaming {
public:
	static CStreamingData *mspInst; // 0x489FF8
	static void Init(CStreamingData *data);  // 0x3CB7E0
	static void ReInit();
	static void LoadInitialPeds();
	static void LoadInitialVehicles();
	static void LoadInitialWeapons();
	static void RequestModel(int32 id, int32 flags, const char *name); // 0x3CB900
	static void RequestModel(int32 id, const char *name); // 0x3CB938, no flags
	// for the files that do not give the name yet
	static void RequestModel(int32 id, int32 flags) { RequestModel(id, flags, nil); }
	static void RequestSpecialModel(int32 modelId, const char *modelName, int32 flags); // 0x3CB968
	static void RequestSpecialChar(int32 charId, const char *modelName, int32 flags); // 0x3CB9A0
	static void Update();    // 0x3CB9D8
	static void RemoveModel(int32 id);  // 0x3CBA00
	static bool LoadRequestedModels();  // 0x3CBA28
	static bool LoadAllRequestedModels(bool priority); // 0x3CBA50
	static bool HasModelLoaded(int32 id);  // 0x3CBA78
	static bool HasAnimLoaded(int32 slot);  // 0x3CBAA0
	static bool HasSpecialCharLoaded(int32 id); // 0x3CBAD0
	static uint8 GetColFlags(int32 slot);  // 0x3CBAF8, name ours
	static int32 ColToStreamId(int32 slot);  // 0x3CBB20, names ours
	static int32 TexListToStreamId(int32 slot); // 0x3CBB48
	static int32 AnimToStreamId(int32 slot); // 0x3CBB70
	static void RequestAnim(int32 slot, int32 flags); // 0x3CBB98
	static void RequestCol(int32 slot, int32 flags); // 0x3CBBE8
	static void RequestTexList(int32 slot, int32 flags); // 0x3CBC38
	static void RemoveAnim(int32 slot);  // 0x3CBC88
	static void RemoveTexList(int32 slot);  // 0x3CBCC0
	static int32 GetNumRequests();   // 0x3CBCF8, name ours
	static bool RemoveLoadedVehicle();  // 0x3CBD20
	static void RemoveUnusedModelsInLoadedList(); // 0x3CBD50
	static void Enable();    // 0x3CBD78, names ours
	static void Disable();    // 0x3CBDA0
	static uint8 GetModelFlags(int32 id);  // 0x3CBDC8, name ours
	static int32 GetNumInfos();   // 0x3CBDF8, name ours
	static void FlushRequestList();   // 0x3CBE10
	static void unk_3CBE38();
	static void LoadSceneCollision(const CVector &pos); // 0x3CBE68
	static void LoadScene(const CVector &pos); // 0x3CBE90
	static void SetModelIsDeletable(int32 id); // 0x3CBEB8
	static void SetModelTexListIsDeletable(int32 id); // 0x3CBEE0
	static void SetMissionDoesntRequireModel(int32 id); // 0x3CBF08
	static void SetMissionDoesntRequireAnim(int32 slot); // 0x3CBF30, name ours
	static void SetMissionDoesntRequireSpecialChar(int32 id); // 0x3CBF60
	static void SetAmbientMissionDoesntRequireModel(int32 id); // 0x3CBF88
	static void SetAmbientMissionDoesntRequireAnim(int32 slot); // 0x3CBFB0, name ours
	static void SetAmbientMissionDoesntRequireSpecialChar(int32 id); // 0x3CBFE0
	static bool IsDisabled();   // 0x3CC008, name ours
	static void MakeSpaceFor(int32 size);  // 0x3CC030
	static void DeleteRslObjectsAfterDeath(const CVector &pos); // 0x3CC058
	static void RemoveCurrentZonesModels();  // 0x3CC080
	static void StreamZoneModels(const CVector &pos); // 0x3CC0A8
	static void RemoveBuildingsNotInArea(int32 area); // 0x3CC0D0, empty
	// 0x3CC0D8, empty; this and the next: name after the callers of LCS
	static void RemoveUnusedBigBuildings(int32 level);
	static void RemoveIslandsNotUsed(int32 level); // 0x3CC0E0, empty
	static int32 GetLoadedVehicle(int32 i);  // 0x3CC0E8, name ours
	static void DeleteAllRslObjects();  // 0x3CC118
	static void SetNoSplash(bool noSplash);  // 0x3CC148, name ours
	static void SetScriptOfModel(int32 id, uint16 scriptId); // 0x3CC158, name ours

	static void _MoveMemory(int32 size, bool all); // 0x2E5790
	// names of the two pointer functions are ours: they enter / remove a pointer in the table that is fixed up when a
	// chunk moves
	static void FixupAfterDefrag(); // 0x2E5900
	static void RegisterPointer(void *pointer, int32 type, bool onlyInSmallHeap);
	static void UnregisterPointer(void *pointer, int32 type);
	static RslElement *RegisterInstance(RslElement *element, void *data);
	static void RegisterInstance(RslElementGroup *group);
	static RslElement *UnregisterInstance(RslElement *element, void *data);
	static void UnregisterInstance(RslElementGroup *group);
	static RslElement *RegisterElement(RslElement *element, void *data);
	static RslElement *UnregisterElement(RslElement *element, void *data);
	static void RegisterElementGroup(RslElementGroup *group);
	static void UnregisterElementGroup(RslElementGroup *group);
	static bool CanRemoveModel(int32 id) { return (GetModelFlags(id) & STREAMFLAGS_CANT_REMOVE) == 0; }
	static bool HasTexListLoaded(int32 id) { return HasModelLoaded(TexListToStreamId(id)); }
	static int32 IsMissionModel(int32 id) { return GetModelFlags(id) & STREAMFLAGS_SCRIPTOWNED; }

	// Not in VCS any more; only declared until the files that call them are changed
	static int32 ms_disableStreaming; // see Enable, Disable
	static void RemoveUnusedBuildings(int32 level);
	static void ImGonnaUseStreamingMemory();
	static void IHaveUsedStreamingMemory();
	static bool ConvertTextureBufferChunk(uint8 *buf, int32 streamId, bool isStreamId); // see CTexListStore::LoadChunk
	static void CheckPointer(void *pointer); // 0x2E6218, empty; called before a registered pointer is used, name ours
};

// 0x192AA8, name ours: a second empty function with variable arguments
inline void
debugstub(const char *format, ...)
{
}
void unk_18B718(int32); // empty
