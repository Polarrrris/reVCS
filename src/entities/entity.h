// CPlaceable, CEntity and the references to entities. Offsets in comments; "ok" = proven by matching code
#pragma once
#include "matrix.h"
class CEntity;
class CColModel;
class CColPoint;
class CPlaceable : public CMatrix {
public:
	CPlaceable();
	CMatrix &GetMatrix() { return *this; }
	void SetHeading(float angle);
	void SetRotation(float x, float y, float z); // 2748b0, name ours: the same as SetOrientation, a function of its own
	void SetRotation(const CVector &rotation) { SetRotation(rotation.x, rotation.y, rotation.z); } // name ours
	float GetHeading() { return Atan2(-fx, fy); } // name ours
	void SetOrientation(float x, float y, float z)
	{
		CVector pos = GetPosition();
		SetRotate(x, y, z);
		Translate(pos.x, pos.y, pos.z);
	}
	bool IsWithinArea(float x1, float y1, float x2, float y2);
	bool IsWithinArea(float x1, float y1, float z1, float x2, float y2, float z2);
};

// ok: 5 is new (written at 0x17EE80, "cNavArrow"), CDummy::CDummy writes 6, 7 is ENTITY_TYPE_6 of LCS (CPhysical::Add)
enum eEntityType {
	ENTITY_TYPE_NOTHING,
	ENTITY_TYPE_BUILDING,
	ENTITY_TYPE_VEHICLE,
	ENTITY_TYPE_PED,
	ENTITY_TYPE_OBJECT,
	ENTITY_TYPE_5,
	ENTITY_TYPE_DUMMY,
	ENTITY_TYPE_7
};
// from the constructors; 3 (train) and 7 (ferry) are assumed from the order: VCS has no classes for them
enum eVehicleType {
	VEHICLE_TYPE_CAR,
	VEHICLE_TYPE_BOAT,
	VEHICLE_TYPE_JETSKI,
	VEHICLE_TYPE_TRAIN,
	VEHICLE_TYPE_HELI,
	VEHICLE_TYPE_PLANE,
	VEHICLE_TYPE_BIKE,
	VEHICLE_TYPE_FERRY,
	VEHICLE_TYPE_BICYCLE,
	VEHICLE_TYPE_QUAD
};
enum eEntityStatus {
	STATUS_PLAYER,
	STATUS_PLAYER_PLAYBACKFROMBUFFER,
	STATUS_SIMPLE,
	STATUS_PHYSICS,
	STATUS_ABANDONED,
	STATUS_WRECKED,
	STATUS_TRAIN_MOVING,
	STATUS_TRAIN_NOT_MOVING,
	STATUS_FERRY_MOVING,
	STATUS_FERRY_NOT_MOVING,
	STATUS_HELI,
	STATUS_PLANE,
	STATUS_PLAYER_REMOTE,
	STATUS_PLAYER_DISABLED
};

struct CReference {
	CReference *next;
	CEntity **pentity;
}; // size 0x8
class CReferences {
public:
	enum { NUMREFERENCES = 800 };
	static CReference aRefs[NUMREFERENCES];
	static CReference *pEmptyList;
	static void Init();
	static void RemoveReferencesToPlayer();
	static void PruneAllReferencesInWorld();
};

class CEntity : public CPlaceable {
public:
	RslObject *m_rslObject; // 0x50 ok
	uint16 m_scanCode; // 0x54 ok
	int16 m_modelIndex; // 0x56 ok
	int16 m_modelIndex2; // 0x58, a second model index, set together with the first by SetModelIndex; getter 0x3C29D0
	uint8 m_level : 3; // 0x5A
	uint8 m_area : 5;
	int8 m_nLastWeaponToDamage; // 0x5B, -1; m_lastWepDam of CPed and m_nLastWeaponToDamage of CObject in LCS
	// 0x5C: vtable (4-byte entries, -fvtable-thunks)
	CEntity();
	virtual void Add(); // vtable 0x08
	virtual void Remove(); // 0x0C
	virtual ~CEntity(); // 0x10
	virtual bool IsProjectile() { return false; } // 0x14, new
	virtual bool IsCutsceneObject() { return false; } // 0x18, 0x20 in LCS (CCutsceneObject has one of its own)
	virtual void SetModelIndex(uint32 id); // 0x1C
	virtual void SetModelIndexNoCreate(uint32 id); // 0x20
	virtual void CreateRslObject(); // 0x24
	virtual void DeleteRslObject(); // 0x28
	virtual CRect GetBoundRect(); // 0x2C
	virtual void ProcessControl() {} // 0x30
	virtual void ProcessCollision() {} // 0x34
	virtual void ProcessShift() {} // 0x38
	virtual void Teleport(CVector) {} // 0x3C
	virtual void PreRender(); // 0x40
	virtual void Render(); // 0x44
	virtual void UpdateAnim(); // 0x48
	virtual bool SetupLighting(); // 0x4C
	virtual void RemoveLighting(bool); // 0x50
	virtual void FlagToDestroyWhenNextProcessed() {} // 0x54
	// 0x58, new (0x3C51C0, 824 instructions; CPhysical and CPed have their own): finds the ground below when the
	// collision around is not loaded; returns the sector with a hidden building (ENTITYLIST_11) or nil
	virtual class CSector *WaitForCollision();
	virtual void OnCollisionLoaded() {} // 0x5C, new (CAutomobile has one of its own)
	uint32 GetType() const { return m_type; }
	// ok, names ours: the constructor of CPed clears and sets these two bits, so the value went through a parameter
	void SetPedPhysics(bool set) { bPedPhysics = set; }
	void SetUseCollisionRecords(bool set) { bUseCollisionRecords = set; } // ok
	uint32 GetStatus() const { return m_status; }
	void SetStatus(uint32 status) { m_status = status; }
	bool IsBuilding() { return m_type == ENTITY_TYPE_BUILDING ? true : false; }
	bool IsVehicle() { return m_type == ENTITY_TYPE_VEHICLE ? true : false; }
	bool IsPed() { return m_type == ENTITY_TYPE_PED ? true : false; }
	bool IsObject() { return m_type == ENTITY_TYPE_OBJECT ? true : false; }
	bool IsDummy() { return m_type == ENTITY_TYPE_DUMMY ? true : false; }
	bool Is5() { return m_type == ENTITY_TYPE_5 ? true : false; } // a building of an empire (group world: empire.h)
	bool Is7() { return m_type == ENTITY_TYPE_7 ? true : false; }
	bool IsPlayerStatus()
	{
		if (m_status == STATUS_PLAYER)
			return true;
		return false;
	}
	bool GetRemoveFromWorld() const { return bRemoveFromWorld; }
	bool GetHasHitWall() const { return bHasHitWall; }
	bool GetImBeingRendered() const { return bImBeingRendered; }
	bool GetIsSubway() const { return bIsSubway; }
	bool GetDrawLast() const { return bDrawLast; }
	void SetExplosionProof(bool b) { bExplosionProof = b; } // inline, name ours
	bool GetDoNotRender() const { return bDoNotRender; }
	bool GetDistanceFade() const { return bDistanceFade; }
	bool GetOffscreen() const { return bOffscreen; }
	bool IsStatic() const
	{
		if (bIsStatic)
			return true;
		else
			return false;
	} // name ours, one flag only
	bool IsStaticWaitingForCollision() const { return bIsStaticWaitingForCollision ? true : false; } // name ours
	bool GetIsStaticWaitingForCollision() const { return bIsStaticWaitingForCollision; }
	bool GetDontStream() const { return bDontStream; }
	bool GetUnderwater() const { return bUnderwater; }
	bool GetHasPreRenderEffects() const { return bHasPreRenderEffects; }
	bool GetIsStatic() const { return bIsStatic != 0 || bIsStaticWaitingForCollision != 0; }
	void SetIsStatic(bool state) { bIsStatic = state; }
	void SetIsStuck(bool state) { bIsStuck = state; } // name ours
	void SetIsInSafePosition(bool state) { bIsInSafePosition = state; }
	void SetWasPostponed(bool state) { bWasPostponed = state; } // name ours
	void SetHasContacted(bool state) { bHasContacted = state; }
	void SetUsesCollision(bool state) { bUsesCollision = state; }
	void SetCollisionProcessed(bool state) { bCollisionProcessed = state; }
	void SetHasHitWall(bool state) { bHasHitWall = state; }
	// has to be inline: it passes the constants on without a register
	void SetOrientation(float x, float y, float z)
	{
		CVector pos = GetPosition();
		SetRotate(x, y, z);
		Translate(pos);
	}
	void SetPosition(float x, float y, float z)
	{
		px = x;
		py = y;
		pz = z;
	} // ok: CCrane::SetHookMatrix
	void SetPosition(const CVector &v) { SetTranslateOnly(v.x, v.y, v.z); }
	uint16 GetScanCode() const { return m_scanCode; }
	int32 GetModelIndex() const { return m_modelIndex; }
	CColModel *GetColModel();
	void GetBoundCentre(CVector &out);
	CVector GetBoundCentre();
	float GetBoundRadius();
	void AttachToRslObject(RslObject *obj);
	void DetachFromRslObject();
	void RegisterReference(CEntity **pent);
	void CleanUpOldReference(CEntity **pent);
	void ResolveReferences();
	void PruneReferences();
	bool HasPreRenderEffects();
	bool IsTree(); // 0x3C34D0, name ours
	void UpdateRslNode();
	void UpdateRslTAnim();
	bool GetIsTouching(CEntity *other);
	bool GetIsTouching(const CVector &center, float radius);
	bool IsVisible();
	bool GetIsOnScreen();
	bool IsNetPlayer(); // 0x3C44A8, name ours
	bool IsEntityOccluded();
	bool IsEmpireObject() { return m_type == ENTITY_TYPE_5 ? true : false; } // name ours, VCS
	void AlignToGround(const CColPoint &colPoint); // 0x3C61E0, name ours: turns the matrix by the normal of the ground
	float GetDistanceFromCentreOfMassToBaseOfModel();
	void ModifyMatrixForTreeInWind();
	void PreRenderForGlassWindow();
	void AddSteamsFromGround(CVector *unused);
	void ProcessLightsForEntity();
	// 0x32E750, 810 instructions: a second, slightly different ProcessLightsForEntity (816 at 0x27E430), called by the
	// renderer for buildings with effects; not written yet
	void unk_32E750();
	void SetupBigBuilding();
	int32 GetModelIndex2(); // 0x3C29D0, name ours: the second model index (0x58)
};
const CVector &EntityPos(CEntity *entity); // 0x2774B0, position of the entity
inline int32
ModelIndexOf(const CEntity *entity)
{
	return entity->GetModelIndex();
} // name ours
inline void
SetLastWeaponToDamage(CEntity *entity, int8 weapon)
{
	entity->m_nLastWeaponToDamage = weapon;
}
