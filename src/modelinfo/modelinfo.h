// Model info classes, VCS layout (constructors 0x1CE8E0 and 0x393C80, aligned comparison with LCS). Offsets in
// comments; "ok" = proven by the code.
#pragma once
#include "palette.h"
#include "entity.h"
#include "collision.h"
#include "texlist.h"
#include "visibility.h"
#include "rgba.h"
enum ModelInfoType {
	MITYPE_NA,
	MITYPE_SIMPLE,
	MITYPE_MLO,
	MITYPE_TIME,
	MITYPE_WEAPON,
	MITYPE_CLUMP,
	MITYPE_VEHICLE,
	MITYPE_PED,
	MITYPE_XTRACOMPS
};
class C2dEffect;
// 0x366428
class CKeyGen {
public:
	static uint32 GetUppercaseKey(const char *str);
	static uint32 GetKey(const char *str);
};
#include "animation.h"
class CBaseModelInfo {
public:
	// 0x00: list of the models that a display list uses, one for each of the two lists (FrameReferences.cpp); nil: not
	// used
	CBaseModelInfo *m_nextUsed[2];
	uint32 m_nameKey; // 0x08 ok, CKeyGen::GetUppercaseKey of the name
	void *m_chunk;  // 0x0C ok, resource chunk the model came from
	uint8 m_type;  // 0x10 ok
	uint8 m_num2dEffects; // 0x11 ok
	int32 GetNum2dEffects() { return m_num2dEffects; }
	inline C2dEffect *Get2dEffect(int32 n); // effect2d.h
	uint8 m_bOwnsColModel; // 0x12 ok (sizeof(bool) is 4 in this compiler)
	uint8 unk_13;  // 0x13, 0 in the constructor
	CColModel *m_colModel; // 0x14 ok
	int16 m_2dEffectsID; // 0x18 ok
	int16 m_objectId; // 0x1A ok
	int16 GetObjectID() const { return m_objectId; }
	bool HasObjectData() const { return m_objectId != -1; } // name ours
	int16 m_refCount; // 0x1C ok
	int16 m_texlistSlot; // 0x1E ok
	int16 m_nPointList; // 0x20 ok, new, -1 in the constructor
	// 0x24: vtable

	CBaseModelInfo(ModelInfoType type);
	virtual ~CBaseModelInfo() {}   // vtable 0x08
	virtual void Shutdown();   // 0x0C
	virtual void DeleteRslObject() = 0;  // 0x10
	virtual RslObject *CreateInstance() = 0; // 0x14
	virtual RslObject *CreateInstance(RslMatrix *matrix) = 0; // 0x18
	virtual RslObject *GetRslObject() = 0;  // 0x1C
	virtual void SetAnimFile(const char *file) {} // 0x20
	virtual void ConvertAnimFileIndex() {}  // 0x24
	virtual int GetAnimFileIndex() { return -1; } // 0x28
	virtual void LoadModel(void *atomics, const void *chunk) = 0; // 0x2C
	virtual void DeleteChunk();   // 0x30, name ours

	uint8 GetModelType() const { return m_type; }
	bool IsVehicle() const { return m_type == MITYPE_VEHICLE; }
	bool IsSimple() const { return m_type == MITYPE_SIMPLE || m_type == MITYPE_TIME || m_type == MITYPE_WEAPON; }
	int32 GetNumRefs() const { return m_refCount; }
	int32 GetTexListSlot() const { return m_texlistSlot; } // name ours
	bool IsBuilding() const { return m_type == MITYPE_SIMPLE || m_type == MITYPE_TIME; }
	CColModel *GetColModel() { return m_colModel; }
	void SetColModel(CColModel *col, bool owns = false)
	{
		m_colModel = col;
		m_bOwnsColModel = owns;
	}
	void DeleteCollisionModel();
	void SetTexList(const char *name);
	void ClearTexList();
	int GetNumTexListRefs();
	void AddTexListRef();
	void AddTexListRefGu();
	void RemoveTexListRef();
	void RemoveTexListRefGu();
	void AddRef();
	void RemoveRef();
	void SetModelName(const char *name);
};

class CSimpleModelInfo : public CBaseModelInfo {
public:
	RslElement **m_elements; // 0x28 ok, array inside the chunk
	float m_lodDistances[3]; // 0x2C ok
	uint8 m_numElements;  // 0x38 ok
	uint8 m_alpha;   // 0x39 ok
	uint16 m_flags;   // 0x3A ok, plain 16-bit word (lhu + andi), not a bitfield. Order as in Vice City
	enum {
		FLAG_FIRST_DAMAGED = 3, // 0: no damage model, 1: 1 and 2 are damage models, 2: 2 is the damage model
		FLAG_WET_ROAD_REFLECTION = 4,
		FLAG_IS_DAMAGED = 8, // ok
		FLAG_NO_FADE = 0x20, // ok, Renderer.cpp
		FLAG_DRAW_LAST = 0x40, // ok, Renderer.cpp
		FLAG_NO_ZWRITE = 0x400, // ok, VisibilityPlugins.cpp
		FLAG_IS_CODE_GLASS = 0x2000, // ok
		FLAG_IS_ARTIST_GLASS = 0x4000 // ok
	};

	uint32 IsCodeGlass() const { return m_flags & FLAG_IS_CODE_GLASS; }
	uint32 IsArtistGlass() const { return m_flags & FLAG_IS_ARTIST_GLASS; }
	CSimpleModelInfo(ModelInfoType type = MITYPE_SIMPLE) : CBaseModelInfo(type) {}
	virtual void DeleteRslObject();
	virtual RslObject *CreateInstance();
	virtual RslObject *CreateInstance(RslMatrix *matrix);
	virtual RslObject *GetRslObject();
	virtual void LoadModel(void *atomics, const void *chunk);
	RslElement *GetElementFromDistance(float dist);
	// inline, VCS (CRenderer::RenderAlphaEntities)
	RslElement *GetElement(int n) { return m_elements ? m_elements[n] : nil; }
	int GetNumElements() { return m_numElements; }
	float GetLargestLodDistance();
	RslElement *GetLastElement(float dist);
};

enum eCarPositions {
	CAR_POS_HEADLIGHTS,
	CAR_POS_TAILLIGHTS,
	CAR_POS_HEADLIGHTS2,
	CAR_POS_TAILLIGHTS2,
	CAR_POS_FRONTSEAT,
	CAR_POS_BACKSEAT,
	CAR_POS_EXHAUST,
	CAR_POS_ENGINE,
	CAR_POS_PETROLCAP,
	CAR_POS_HOOKUP,
	CAR_POS_PED_ARM
}; // from the component tables, e.g. 0x489258
enum { BOAT_POS_FRONTSEAT = 0 };
class CTimeModelInfo : public CSimpleModelInfo {
public: // size 0x4C
	int32 unk_3C;
	int32 m_timeOn;  // 0x40 ok
	int32 m_timeOff; // 0x44 ok
	int32 m_otherTimeModelID; // 0x48 ok
	CTimeModelInfo() : CSimpleModelInfo(MITYPE_TIME) { m_otherTimeModelID = -1; }
	int32 GetTimeOn() const { return m_timeOn; }
	int32 GetTimeOff() const { return m_timeOff; }
	int32 GetOtherTimeModel() const { return m_otherTimeModelID; }
};

class CWeaponModelInfo : public CSimpleModelInfo {
public: // size 0x44
	int32 m_weaponId; // 0x3C, name ours: GetWeaponInfo returns it
	union {
		int32 m_animFileIndex;
		char *m_animFileName;
	}; // 0x40 ok, name until ConvertAnimFileIndex

	CWeaponModelInfo() : CSimpleModelInfo(MITYPE_WEAPON) { m_animFileIndex = -1; }
	int32 GetWeaponInfo(); // 333868
	virtual void SetAnimFile(const char *file);
	virtual void ConvertAnimFileIndex();
	virtual int GetAnimFileIndex() { return m_animFileIndex; } // 0x3339D0
};

struct RslObjectIdAssociation {
	int32 id;
	RslNode *node;
}; // as in Vice City
struct RslObjectNameIdAssocation {
	const char *name;
	int32 treeId;
	uint32 flags;
}; // size 0xC ok
class CElementGroupModelInfo : public CBaseModelInfo {
public: // size 0x30
	RslElementGroup *m_group; // 0x28 ok
	union {
		int32 m_animFileIndex;
		char *m_animFileName;
	}; // 0x2C ok, name until ConvertAnimFileIndex

	CElementGroupModelInfo(ModelInfoType type = MITYPE_CLUMP) : CBaseModelInfo(type) { m_animFileIndex = -1; }
	virtual void DeleteRslObject();
	virtual RslObject *CreateInstance();
	virtual RslObject *CreateInstance(RslMatrix *matrix);
	virtual RslObject *GetRslObject();
	virtual void SetAnimFile(const char *file);
	virtual void ConvertAnimFileIndex();
	virtual int GetAnimFileIndex();
	virtual void LoadModel(void *group, const void *chunk);
#ifdef LCS_LIBRW
	// the rest of LoadModel, when the group has been made from the chunk
	void SetGroup(RslElementGroup *group, const void *chunk);
#endif
	static RslNode *GetNodeFromId(RslElementGroup *group, int32 id);
	static RslNode *FillNodeArrayCB(RslNode *node, void *data);
	static void FillNodeArray(RslElementGroup *group, RslNode **nodes);
};

struct tHandlingData;
struct tBikeHandlingData;
struct tFlyingHandlingData;
struct tBoatHandlingData;
struct tVehicleSampleData { // size 0x1C, how a vehicle sounds
	uint32 m_nAccelerationSampleIndex; // 0x00
	uint8 m_nBank;  // 0x04
	uint32 m_nHornSample; // 0x08
	int32 m_nHornFrequency; // 0x0C
	uint32 m_nSirenOrAlarmSample; // 0x10
	int32 m_nSirenOrAlarmFrequency; // 0x14
	uint8 m_bDoorType; // 0x18
	int8 m_nRadioStation; // 0x19, new, name ours: -1 for a random one (CVehicle::ChooseRadioStation)
};
class CVehicleModelInfo : public CElementGroupModelInfo {
public: // size at least 0x2A0
	enum { VEHICLE_FLAG_HOVERCRAFT = 0x40 }; // m_flags, name ours: only the hovercraft has it, a CAirplane
	CVehicleModelInfo();
	CRGBA m_lastColour1, m_lastColour2; // 0x30 ok, colours of the last car (AvoidSameVehicleColour)
	tHandlingData *m_pHandling;  // 0x38 ok, in VCS the model info keeps the pointers to the handling data
	tBikeHandlingData *m_pBikeHandling; // 0x3C ok
	tFlyingHandlingData *m_pFlyingHandling; // 0x40 ok
	tBoatHandlingData *m_pBoatHandling; // 0x44 ok
	void *m_pJetskiHandling; // 0x48 ok, copied to CBoat 0x420
	struct tAmphibiousHandlingData *m_pAmphibiousHandling; // 0x4C ok, copied to CVehicle 0x16C
	float unk_50;  // 0x50 ok, 0.3, unk_184 of LCS
	int32 m_vehicleType; // 0x54 ok
	int32 GetVehicleType() const { return m_vehicleType; }
	float m_wheelScale; // 0x58 ok
	float m_rearWheelScale; // 0x5C ok, new (CAutomobile::SetupSuspensionLines)
	enum { NUM_FIRST_MATERIALS = 30, NUM_SECOND_MATERIALS = 25, NUM_VEHICLE_COLOURS = 8, NUM_VEHICLE_POSITIONS = 15 };
	CVector m_positions[NUM_VEHICLE_POSITIONS]; // 0x60 ok
	uint32 m_compRules; // 0x150 ok
	float m_bikeSteerAngle; // 0x154 ok, degrees
	char m_gameName[9]; // 0x158 ok, the length is not proved
	uint8 m_numColours; // 0x161 ok
	uint8 m_numAlternateColours; // 0x162, new, name ours: number of the pairs at 0x173 as it seems
	struct tColourPair {
		uint8 c1, c2;
	}; // index in the colour table (0x80 is added), from 0xF0 on in m_ownColours
	tColourPair m_colours[NUM_VEHICLE_COLOURS]; // 0x163 ok (0x395E08, 0x395ED0)
	tColourPair m_alternateColours[2]; // 0x173 ok (0x395F98, 0x396060)
	uint8 m_ownColours[4][3]; // 0x177 ok, red, green, blue
	CRGBA m_currentColour1, m_currentColour2; // 0x184 ok, a is 0 after LoadModel
	RslMaterial *m_materials1[NUM_FIRST_MATERIALS]; // 0x18C ok, end of the list: nil
	RslMaterial *m_materials2[NUM_SECOND_MATERIALS]; // 0x204 ok
	RslElement **m_comps; // 0x268 ok
	// 0x26C ok, name until ConvertAnimFileIndex; m_animFileIndex of the base stays -1
	union {
		int32 m_vehAnimFileIndex;
		char *m_vehAnimFileName;
	};
	union {
		int16 m_wheelId, m_planeLodId;
	}; // 0x270 ok
	int16 m_frequency; // 0x272 ok
	int8 m_numDoors; // 0x274 ok, signed (0x152908)
	int8 m_vehicleClass; // 0x275 ok, -1: not used for traffic
	int8 m_levels;  // 0x276 ok, name ours: bit for each island on which the vehicle is used
	int8 m_numComps; // 0x277 ok
	uint8 m_lastColorVariation; // 0x278 ok
	uint32 m_flags;  // 0x27C, new, name ours
	uint32 unk_280;
	tVehicleSampleData m_sampleData; // 0x284
	tVehicleSampleData *GetSampleData() { return &m_sampleData; } // name ours
	void SetWheel(int16 id, float scale)
	{
		m_wheelId = id;
		m_wheelScale = scale;
	} // name ours
	// 0x4 and 0x6 ok (ChooseComponent, ChooseSecondComponent); the colour table is gone (cColourPalette)
	struct Info {
		uint8 unk_0[4];
		int8 m_compsUsed[2];
		int8 m_compsToUse[2];
	};
	static Info *mspInfo;
	static int32 GetMaximumNumberOfPassengersFromNumberOfDoors(int32 id);
	static void SetComponentsToUse(int8 comp1, int8 comp2)
	{
		mspInfo->m_compsToUse[0] = comp1;
		mspInfo->m_compsToUse[1] = comp2;
	}
	CRGBA GetColour1(uint8 n);  // 0x395E08 (the four names ours)
	CRGBA GetColour2(uint8 n);  // 0x395ED0
	CRGBA GetAlternateColour1(uint8 n); // 0x395F98
	CRGBA GetAlternateColour2(uint8 n); // 0x396060
	static RslObjectNameIdAssocation *ms_vehicleDescs[];

	virtual void DeleteRslObject();
	virtual RslObject *CreateInstance();
	virtual void SetAnimFile(const char *file);
	virtual void ConvertAnimFileIndex();
	virtual int GetAnimFileIndex();
	virtual void LoadModel(void *group, const void *chunk);
	void RemoveWheels();
	int32 ChooseComponent();
	int32 ChooseSecondComponent();
	static RslElement *HideDamagedElementCB(RslElement *element, void *data);
	static RslMaterial *HasAlphaMaterialCB(RslMaterial *material, void *data);
	static RslElement *SetElementRendererCB(RslElement *element, void *data);
	static RslElement *SetElementRendererCB_BigVehicle(RslElement *element, void *data);
	static RslElement *SetElementRendererCB_Boat(RslElement *element, void *data);
	static RslElement *SetElementRendererCB_Heli(RslElement *element, void *data);
	static RslElement *SetElementRendererCB_Ferry(RslElement *element, void *data); // 0x2B8A10, name ours
	static bool IsFrontWheel(int32 n) { return n == 0 || n == 2; }
	// name ours; n as in GetWheelPosn
	float GetWheelScale(int32 n) { return IsFrontWheel(n) ? m_wheelScale : m_rearWheelScale; }
	CVector &GetFrontSeatPosn()
	{
		if (m_vehicleType == VEHICLE_TYPE_BOAT)
			return m_positions[BOAT_POS_FRONTSEAT];
		if (m_vehicleType == VEHICLE_TYPE_JETSKI)
			return m_positions[BOAT_POS_FRONTSEAT];
		return m_positions[CAR_POS_FRONTSEAT];
	}
	void SetElementRenderCallbacks();
	// 0x3952B8, returns the number of the pair (100 black cars, 101 pink cars)
	uint8 ChooseVehicleColour(CRGBA &col1, CRGBA &col2);
	void AvoidSameVehicleColour(CRGBA *col1, CRGBA *col2);
	void SetVehicleColour(const CRGBA &col1, const CRGBA &col2);
	// 0x394BA0: every caller gives a third parameter (true: planes), the function ignores it
	void GetWheelPosn(int32 n, CVector &pos, bool unused);
	bool GetNodePosn(CVector &pos, int32 id); // 0x394BF8, name ours
	static RslElement *HideAllComponentsElementCB(RslElement *element, void *data);
	static RslObject *SetElementFlagCB(RslObject *object, void *data);
	static RslObject *ClearElementFlagCB(RslObject *object, void *data);
};

struct ColNodeInfo {
	const char *name;
	int32 pedNode;
	uint8 pieceType;
	float x, z;
	float radius;
}; // size 0x18 ok
class CPedModelInfo : public CElementGroupModelInfo {
public: // from the ped code
	CPedModelInfo() : CElementGroupModelInfo(MITYPE_PED) { m_hitColModel = nil; }
	virtual ~CPedModelInfo() { delete m_hitColModel; }
	int32 m_animGroup; // 0x30 ok
	int32 m_pedType; // 0x34
	int32 m_pedStatType; // 0x38 ok
	uint32 m_carsCanDrive; // 0x3C
	CColModel *m_hitColModel; // 0x40 ok
	int8 radio1, radio2; // 0x44 ok
	// colours: one of the sets is put into up to six materials of the model
	enum {
		NUM_COLOURS = 6,
		COLOURS_PER_SET = 4,
		NUM_SETS = 16,
		NUM_SCRIPT_SETS = 4,
		FIRST_OWN_COLOUR = 240,
		NUM_OWN_COLOURS = 9
	};
	uint8 m_lastColour; // 0x46
	uint8 m_numColours, m_numScriptColours; // 0x47, numbers of sets
	uint8 m_colours[NUM_SETS][COLOURS_PER_SET]; // 0x49, numbers in the palette of the game, from 240 on in m_ownColours
	uint8 m_scriptColours[NUM_SCRIPT_SETS][COLOURS_PER_SET]; // 0x89
	cColourPalette::tColour m_ownColours[NUM_OWN_COLOURS]; // 0x99
	// 0xB4, the materials come from the resource chunk (LoadModel)
	struct {
		RslMaterial *m_material;
		uint8 m_colour;
	} m_materials[NUM_COLOURS];
	enum { NUM_PED_COL_NODES = 10 };
	static ColNodeInfo m_pColNodeInfos[NUM_PED_COL_NODES];
	virtual void DeleteRslObject();
	virtual void LoadModel(void *data, const void *chunk);
	// 0x329330, name ours: writes the colours, returns the number of the set (0x46, 0x47: last set and number of sets)
	uint8 ChoosePedColour(CRGBA *colours);
	bool CreateHitColModelSkinned(RslElementGroup *group);
	CColModel *AnimatePedColModelSkinned(RslElementGroup *group);
	CColModel *AnimatePedColModelSkinnedWorld(RslElementGroup *group);
	// 0x329458, names ours: fills the colours of a ped with one of its sets
	void GetColourSet(int32 set, CRGBA *colours);
	void GetScriptColourSet(int32 set, CRGBA *colours); // 0x329540
	void SetMaterialColours(CRGBA *colours); // 0x329630
	CRGBA GetColour(int32 set, int32 n); // 0x329668
	CRGBA GetScriptColour(int32 set, int32 n); // 0x329708
};

class CModelInfo {
public:
	static CBaseModelInfo **ms_modelInfoPtrs;
	static int32 ms_numModelInfos; // name ours
	// name ours; the loops over all models read the number through it (AnimBlendAssocGroup.cpp)
	static int32 GetNumModelInfos() { return ms_numModelInfos; }
	static C2dEffect *ms_2dEffects; // name ours
	static CBaseModelInfo *GetModelInfo(int id) { return id < ms_numModelInfos ? ms_modelInfoPtrs[id] : nil; }
	static CColModel *GetColModel(int id) { return ms_modelInfoPtrs[id]->GetColModel(); }
	static CBaseModelInfo *GetModelInfo(const char *name, int *id);
	static CBaseModelInfo *GetModelInfoFromHashKey(uint32 key, int *id);
	static void Load2dEffects(uint32 num, C2dEffect *effects);
	static bool IsBoatModel(int32 id);
	static bool IsCarModel(int32 id);
	static bool IsBikeModel(int32 id);
	static void Load(uint32 num, CBaseModelInfo **ptrs);
	static bool IsHeliModel(int32 id); // 0x1A7EA0, new
	static bool IsPlaneModel(int32 id); // 0x1A7F38, new
	static bool IsBicycleModel(int32 id); // 0x1A7FD0, new
	static bool IsQuadModel(int32 id); // 0x1A8068, new
};

inline CColModel *
CEntity::GetColModel()
{
	return CModelInfo::GetColModel(m_modelIndex);
}
inline void
CEntity::GetBoundCentre(CVector &out)
{
	out = GetMatrix() * CVector(GetColModel()->boundingSphere.center);
}
inline CVector
CEntity::GetBoundCentre()
{
	return GetMatrix() * CVector(GetColModel()->boundingSphere.center);
}
inline float
CEntity::GetBoundRadius()
{
	return GetColModel()->boundingSphere.radius;
}

inline RslObject *
CElementGroupModelInfo::GetRslObject()
{
	return (RslObject *)m_group;
}

inline int
CElementGroupModelInfo::GetAnimFileIndex()
{
	return m_animFileIndex;
}

inline RslObject *
CSimpleModelInfo::GetRslObject()
{
	return m_elements ? (RslObject *)m_elements[0] : nil;
}

inline int
CVehicleModelInfo::GetAnimFileIndex()
{
	return m_vehAnimFileIndex;
}
extern bool gbBlackCars;
extern bool gbPinkCars;
void unk_1A7D60();
void SetVehicleModelInfoData(void *data);
RslNode *FindNodeFromIdCB(RslNode *node, void *data);
