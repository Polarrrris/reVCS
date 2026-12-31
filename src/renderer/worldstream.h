// cWorldStream: the models of the level resource (new in LCS). Class and function names from the symbol tables, the
// member names are ours except mFade, mpHeader, mStreamSectorLen (in its messages).
// VCS reads two kinds of blocks from the .IMG file: "World Area" (names in the calls), the resources that 3 x 3 sectors
// have in common, and "World Sector". There are three of each: current, next (the old one while mFade is not 0, or one
// that is loaded in advance) and the one that is being read
#pragma once
#include "display.h"
#include "volatilestate.h"
#include "types.h"
#include "game.h"
#include "matrix.h"
#include "chunk.h"
#include "stl.h"
#include "singleton.h"
#include "cdfile.h"
class CBuilding;
enum {
	WORLDSTREAM_SECTORS_Y = 36,
	WORLDSTREAM_AREAS_X = 11,
	WORLDSTREAM_AREAS_Y = 13,
	WORLDSTREAM_AREA_SIZE = 3,
	WORLDSTREAM_NUM_PASSES = 8,
	WORLDSTREAM_NUM_SWAPS = 100,
	WORLDSTREAM_NUM_ANIMATED = 32,
	WORLDSTREAM_NUM_DYNAMICS = 300,
	WORLDSTREAM_NUM_SORTED = 1024,
	WORLDSTREAM_LEVEL_SIZE = 0x63D400,
	WORLDSTREAM_LEVEL_USED = 0x561400,
	WORLDSTREAM_BUFFER_SIZE = 0xDC000,
	WORLDSTREAM_NUM_DELETED = 0x2000
};
enum { SWAP_BY_TIME_ALWAYS = 0xFF, SWAP_BY_TIME = 0x80 }; // sTimeSwap::type; otherwise the index of a building swap

struct sResource { // size 0x0C ok
	void *data;
	void *allocation; // memory block: display list made from the data
	// 0x08: y << 16 | x of the sector (with bit 30) or of the area (with bit 31) that brought it, only written
	uint32 origin;
};
struct sResourceData {
	int32 id;
	void *data;
}; // a resource in the data of a sector or an area
struct sAreaData {
	int32 numResources;
	sResourceData *resources;
}; // behind a sChunkHeader
struct sModelStrip { // size 0x18 ok
	uint32 decal : 1; // 0x00, drawn in front of what is behind it
	uint32 size : 31; // size of the data
	uint16 texture; // 0x04, resource, 0xFFFF: none
	uint16 uvScale[2]; // 0x06, half floats
	int16 unk_A; // 0x0A, argument of SetShaderConstantArrayVec4F
	int16 boundMin[3], boundMax[3]; // 0x0C, 32768 is 1.0
};
// the display lists follow the strips
struct sModelData {
	uint16 numStrips;
	uint16 stripsSize;
	sModelStrip strips[1];
};
struct sDynamic { // size 0x30 ok: where a movable object of the level stands for the renderer
	RslV3 scale; // 0x00
	uint16 model, resource; // 0x0C
	RslV3 centre; // 0x10
	uint8 damaged; // 0x1C, name ours: second key of the order
	uint8 pass; // 0x1D
	uint16 resource2; // 0x1E, transparent part
	int32 unk_20[4]; // 0x20
};
float HalfToFloat(uint16 half); // compressedfloat.h
uint16 FloatToHalf(float f);
struct sInstance { // size 0x50 ok
	union {
		uint16 idBits; // 0x00
		struct {
			uint32 id : 15;
			uint32 hidden : 1;
			uint32 resource : 16;
		};
	};
	uint16 bound[4]; // 0x04, half floats: centre and radius
	RslMatrix *matrix; // 0x0C, nil: the one that follows
	// 0x10, a RslMatrix; the structure is only aligned to 4 bytes (lw/sw for the bits of the first word)
	float ownMatrix[16];
	uint16 GetId() const { return idBits & 0x7FFF; }
	float GetBound(int32 i) const { return HalfToFloat(bound[i]); } // name ours
};
// size 4 ok; type: index of the swap or start hour with SWAP_BY_TIME; id: instance or extra sector
struct sBuildingSwap {
	uint8 type;
	uint8 state;
	uint16 id;
};
struct sSector {
	sResourceData *resources; // 0x00
	uint16 numResources; // 0x04
	sInstance *passes[WORLDSTREAM_NUM_PASSES + 1]; // 0x08, the last one is the end
	uint16 numSwaps; // 0x2C
	sBuildingSwap *swaps; // 0x30
};
struct sSectorRow {
	base::sChunkHeader *sectors;
	int32 start;
};
struct sInterior {
	uint8 x, y;
	uint8 swap, state;
	uint16 sector;
}; // size 6 ok
struct sSwapBuilding { // size 0x1C ok: a building of the map whose model changes together with a building swap
	CBuilding *building; // 0x00, in the file the index in the pool
	int32 id; // 0x04, scripts
	int32 state; // 0x08
	int32 modelOff, modelOn; // 0x0C
	int32 swap; // 0x14
	int32 unk_18;
};
struct sMapArea {
	uint16 x, y;
	int32 position, size;
	int32 unk_C;
}; // size 0x10 ok, in the .IMG file
struct sLevelData {
	sResource *resources; // 0x000
	sSectorRow rows[WORLDSTREAM_SECTORS_Y + 1]; // 0x004, the sectors of the next row are the end
	int32 numResources; // 0x12C
	RslV3 animatedCentres[WORLDSTREAM_NUM_ANIMATED]; // 0x130
	int32 numSwapBuildings;
	sSwapBuilding *swapBuildings; // 0x2B0
	int32 numSwaps;
	sBuildingSwap *swaps; // 0x2B8
	int32 numInteriors;
	sInterior *interiors; // 0x2C0
	int32 unk_2C8[2];
	int32 numAreas;
	sMapArea *areas; // 0x2D0

	sResource *GetResource(int32 i) { return resources + i; } // name ours
	base::sChunkHeader *GetSector(int32 x, int32 y) // name ours
	{
		if ((uint32)y >= WORLDSTREAM_SECTORS_Y)
			return nil;
		sSectorRow *row = &rows[y];
		x -= row->start;
		if (x < 0)
			return nil;
		base::sChunkHeader *header = &row->sectors[x];
		return header < row[1].sectors ? header : nil;
	}
	sMapArea *GetArea(int32 x, int32 y) // name ours
	{
		if (x < 0 || x >= WORLDSTREAM_AREAS_X || y < 0 || y >= WORLDSTREAM_AREAS_Y)
			return nil;
		for (int32 i = 0; i < numAreas; i++)
			if (areas[i].x == x && areas[i].y == y)
				return &areas[i];
		return nil;
	}
};
struct sAnimatedMatrix { // size 0xD0 ok: instances with an id below 32 can be moved
	CMatrix matrix; // 0x00
	union {
		struct {
			RslV3 centre;
			float radius;
		};
		RslV4 sphere;
	}; // 0x50
	RslV3 scale;
	float unk_6C; // 0x60
	CMatrix original; // 0x70
	int32 active; // 0xC0
	int32 changed; // 0xC4
	int32 unk_C8[2];
	sAnimatedMatrix() : active(0), changed(0) {}
};
struct sSortedInstance { // size 0x0C ok, filled by Render for the transparent passes; names ours
	float dist;
	sInstance *instance;
	// 0x08; old: belongs to the sector that is faded out; dynamic: instance is a sDynamicItem
	uint8 visible : 4;
	uint8 pass : 4;
	uint8 alpha;
	uint8 old;
	uint8 dynamic;
	bool operator<(const sSortedInstance &other) const
	{
		if (pass != other.pass)
			return pass < other.pass;
		return dist > other.dist;
	}
};
struct sDynamicItem {
	float dist;
	uint16 next;
	uint16 resource;
	float *matrix;
	int32 visible;
}; // size 0x10 ok

// One block that was read, names ours
struct sStreamedArea { // size 0x14 ok
	int32 active; // 0x00, its resources are entered in the level
	int32 numLists; // 0x04, display lists that use it
	int32 x, y; // 0x08, x is -1 when it is empty
	uint8 *buffer; // 0x10
#ifdef LCS_64
	sAreaData *data; // made from the buffer
#endif
	sStreamedArea() : active(false), numLists(0), x(-1), buffer(nil) {}
	void Clear()
	{
		x = -1;
		active = false;
	}
	bool Is(int32 x_, int32 y_) { return x == x_ && y == y_; }
#ifdef LCS_64
	sAreaData *GetData() { return data; }
#else
	sAreaData *GetData() { return (sAreaData *)(buffer + sizeof(base::sChunkHeader)); }
#endif
};
struct sStreamedSector { // size 0xA0 ok
	int32 active; // 0x00
	int32 numLists; // 0x04
	int32 x, y; // 0x08
	uint8 *buffer; // 0x10, the stream buffer of the area is used by it too when there is none
	// 0x14, height the matrices of the instances are relative to: -gCurrentViewOffs.z when they were moved last
	float height;
	int32 loaded; // 0x18, false: must be read again because of a building swap
	int32 numSectors; // 0x1C
	sSector *sectors[32]; // 0x20, the first one is the sector itself, the others are building swaps
	sStreamedSector() : active(false), numLists(0), x(-1), buffer(nil), numSectors(0) {}
	void Clear()
	{
		x = -1;
		active = false;
	}
	bool Is(int32 x_, int32 y_) { return x == x_ && y == y_; }
};
// kind: STREAMKIND_..., header: sChunkHeader or sMapArea; names ours
struct sStreamRequest {
	int32 kind;
	void *header;
};
enum { STREAMKIND_NONE, STREAMKIND_SECTOR, STREAMKIND_AREA };
enum { STREAMEVENT_COMPLETE = 1, STREAMEVENT_ERROR = 2, STREAMEVENT_READING = 4 }; // were bits of a PSP event flag

class cWorldStream : public base::cSingleton<cWorldStream> {
public:
	cWorldStream();
	// 0x08 vtable; the destructor is made by the compiler
	int32 m_inflatedSize; // 0x0C, set by Inflate
	int32 unk_10; // 0 in the constructor
	uint32 m_levelSize; // 0x14
	int32 m_currentLevel; // 0x18
	sLevelData *m_level; // 0x1C, nil: no level loaded
	uint8 *m_levelBuffer; // 0x20
	uint8 *m_levelRest; // 0x24, behind the largest level
	uint8 *m_streamBuffers; // 0x28
	sStreamedSector m_sectors[3]; // 0x2C
	sStreamedArea m_areas[3]; // 0x20C
	sStreamedSector *m_current;
	sStreamedArea *m_currentArea; // 0x248
	sStreamedSector *m_next;
	sStreamedArea *m_nextArea; // 0x250
	sStreamedSector *m_stream;
	sStreamedArea *m_streamArea; // 0x258
	sInterior *m_interior; // 0x260
	int32 mFade; // 0x264
	int32 m_swapsRequested; // 0x268
	int32 m_cancel; // 0x26C
	int32 m_events; // 0x270, STREAMEVENT_...
	int32 unk_274;
	cUmdFile *m_file; // 0x278
	cUmdRequest *m_request; // 0x27C
	uint8 *m_streamPosition; // 0x280
	int32 m_streamKind; // 0x284
	base::sChunkHeader *mpHeader; // 0x288, or a sMapArea
	int32 mStreamSector, mStreamSectorLen; // 0x28C
	sStreamRequest m_queue[48]; // 0x294
	int32 m_numQueued; // 0x414
	int32 m_swapStates[WORLDSTREAM_NUM_SWAPS]; // 0x418
	int32 m_memoryUsed; // 0x5A8, 0 in the constructor, probably the memory of the display lists as in LCS
	void **m_deleted; // 0x5AC, ring of the models that are given up when the display lists are through
	// 0x5B0: the part to free now; what is behind the last one waits for one more frame
	uint32 m_deletedStart, m_deletedEnd, m_deletedLast;
	int32 m_deletedIndex; // 0x5BC
	int32 m_deletedSize; // 0x5C0
	uint8 unk_5C4[4];
	float m_depthOffset;
	int32 m_decal; // 0x5C8, set for some passes; names ours
	float m_scroll1, m_scroll2; // 0x5D0, 0 to 1, grows with every frame
	int32 unk_5D8[2];
	sAnimatedMatrix m_animated[WORLDSTREAM_NUM_ANIMATED]; // 0x5E0 ok
	int32 m_numDynamics; // 0x1FE0
	sDynamicItem m_dynamics[WORLDSTREAM_NUM_DYNAMICS]; // 0x1FE4
	uint16 m_dynamicLists[WORLDSTREAM_NUM_PASSES]; // 0x32A4
	sSortedInstance *m_sorted; // 0x32B4 ok, WORLDSTREAM_NUM_SORTED
	sSortedInstance *m_sortedEnd; // 0x32B8

	// names of the functions with an address are ours
	sResource *GetResource(int32 id); // 0x23B810
	sResource *CheckResource(sResource *resource); // 0x23B828, returns it: a test in a debug version
	void DeleteLater(void *model); // 0x23B830
	void Reset();
	void Suspend(eVolatileCallbackState state);
	void Init();
	void LoadLevel(eLevelName level, bool reload);
	bool StreamArea(int32 x, int32 y); // 0x23BDF8, false: the buffer is still in use
	sAreaData *FixupArea(uint8 *data); // 0x23BF38
	void FindSwapBuildings(); // 0x23BF70, indices to pointers
	void UseArea(sAreaData *area, uint32 origin); // 0x23C018
	void ForgetArea(sAreaData *area); // 0x23C0D0
	void LoadScene(const CVector &pos);
	void UpdateBlips();
	void FinishedList();
	void FreeDeletedModels(); // 0x23C5B0
	void FreeAllDeletedModels(); // 0x23C6B0, waits for the display lists
	void Update();
	void FreeLevelModels(); // 0x23CE30: gives the models of the level back to gLevelMemory
	void RemoveOldSectorModels(); // 0x23CED0 (the table calls it sceKernelPollEventFlag)
	void RemoveOldArea(); // 0x23CFE8
	bool StreamBuildingSwaps();
	void CheckForInteriors(int32 swap);
	// 0x23D158, name ours: index in the pool of buildings, -1 if it is not loaded
	uint32 GetSwapBuildingIndex(int32 swap);
	void GetSwapBuildingSphere(int32 swap, CVector *pos, float *radius); // 0x23D1F0
	void SetSwapBuildingState(int32 swap, int32 value); // 0x23D3A0, script command 482
	void ResetSwapBuildings(); // 0x23D4D0
	bool SwapBuilding(int32 swap, int32 state);
	void QueueBuildingSwaps();
	void SwapToStreamedSector();
	void SetViewMatrix();
	void AddSorted(sInstance *instance, int32 pass, int32 alpha, bool old); // 0x23E548
	void Render(int32 pass);
	bool RenderModel(sModelData *model, bool clip); // 0x2409C8, true: do not keep the list
	void RenderInstance(sInstance *instance); // 0x240ED8
	// inline functions of Render
	void RenderIfVisible(sInstance *instance);
	sAnimatedMatrix *GetAnimated(int32 i);
	void SetDepthOffset(float offset);
	void SetDecal(bool on);
	void SetupPass(int32 pass);
	void FinishPass(int32 pass);
	void ResetPassState();
	void AddSorted(sDynamicItem *item);
	void RenderDynamics(int32 pass);
	void Validate();
	void PollStreaming(bool wait);
	void StreamingCallback(cUmdRequest *request);
	void ReadQueued(sStreamRequest *request); // 0x241488
	void ReadArea(sMapArea *area); // 0x2414E8
	bool Stream(int32 x, int32 y); // 0x2415B0, false: a buffer is still in use
	void ReadSector(base::sChunkHeader *header); // 0x2417D0
	void CancelStreaming(bool removeOld);
	void AcquireLock(); // 0x2419C8, empty now, as the next one
	void ReleaseLock(); // 0x2419D0
	void SignalError(); // 0x2419D8
	void SignalComplete(); // 0x2419E8
	bool IsStreamingComplete() const;
	void *GrabFrontendMemory();
	const sDynamic *HasInstanceOfModel(int32 id, int32 damaged); // 0x241A80: always nil now
	void RenderDynamic(sDynamicItem *item); // 0x241A88
	void ClearDynamics(); // 0x241B08
	void AddDynamic(const sDynamic *dynamic, const CMatrix *matrix);
	bool IsAreaAvailable(int32 x, int32 y); // 0x242078
	bool IsSectorAvailable(int32 x, int32 y); // 0x242198
	void ProcessLightsForEntities(); // 0x2422A8

	void SwapNextWithStream()
	{
		sStreamedSector *sector = m_next;
		m_next = m_stream;
		m_stream = sector;
	}
	bool IsCancelled() const { return m_cancel != 0; }
};
#define WorldStream (*cWorldStream::Instance())
void PS2AlphaFunc(int32 func, int32 ref, int32 mask, bool writeColour); // WorldStream.cpp
void PS2VehicleAlphaFunc(); // 0x35CD78, name from the table; draws the environment map of the vehicles
void AlphaFuncReset(); // 0x23E498, name ours
void PS2SetDepthOffset(float offset); // WorldStream.cpp
