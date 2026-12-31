// CObject, CBuilding. Layouts settled for VCS: CObject 0x1F0, CCutsceneObject 0x220, CBuilding and CDummy 0x60
#pragma once
#include "physical.h"
#include "rgba.h"
// ObjectCreatedBy, as in Vice City; 1 ok
enum { UNKNOWN_OBJECT, GAME_OBJECT, MISSION_OBJECT, TEMP_OBJECT, CUTSCENE_OBJECT, CONTROLLED_SUB_OBJECT };
// m_nSpecialCollisionResponseCases, as in Vice City
enum {
	COLLRESPONSE_NONE,
	COLLRESPONSE_LAMPOST,
	COLLRESPONSE_SMALLBOX,
	COLLRESPONSE_BIGBOX,
	COLLRESPONSE_FENCEPART,
	COLLRESPONSE_UNKNOWN5
};
// m_nCollisionDamageEffect, ok (jump table of CObject::ObjectDamage); the many kinds of LCS are the eBreakEffect values
// now
enum {
	DAMAGE_EFFECT_NONE,
	DAMAGE_EFFECT_CHANGE_MODEL,
	DAMAGE_EFFECT_SPLIT_MODEL,
	DAMAGE_EFFECT_SMASH_COMPLETELY,
	DAMAGE_EFFECT_CHANGE_THEN_SMASH
};
// m_breakEffect, m_destroyEffect; name and names ours, numbers ok (jump table of CObject::BreakEffect); 6 has no effect
enum eBreakEffect {
	BREAK_EFFECT_NONE,
	BREAK_EFFECT_1,
	BREAK_EFFECT_2,
	BREAK_EFFECT_3,
	BREAK_EFFECT_4,
	BREAK_EFFECT_5,
	BREAK_EFFECT_7 = 7,
	BREAK_EFFECT_8,
	BREAK_EFFECT_9,
	BREAK_EFFECT_10
};
class CDummyObject;
class CObject : public CPhysical {
public:
	static float fDistToNearestTree;
	static uint16 nNoTempObjects; // ok
	CMatrix m_objectMatrix; // 0x160 ok; its position is the offset of an attached object now (m_vecAttachOffset of LCS)
	CRGBA m_colour1, m_colour2; // 0x1B0 ok (CAutomobile::SpawnFlyingComponent), numbers in LCS
	CEntity *m_pCurSurface; // 0x1B8 ok
	CEntity *m_pCollidingEntity; // 0x1BC ok
	CEntity *m_attachedTo; // 0x1C0 ok, name as in CPed
	class CFire *m_pFire; // 0x1C4, new, name ours: extinguished by the destructor
	float m_fUprootLimit; // 0x1C8 ok (CPhysical::ApplyCollision)
	float m_fCollisionDamageMultiplier; // 0x1CC ok
	uint32 m_nEndOfLifeTime; // 0x1D0 ok
	uint16 m_nCostValue; // 0x1D4 ok
	int16 m_nRefModelIndex; // 0x1D6 ok
	uint8 m_nBonusValue; // 0x1D8 ok
	uint8 m_nCollisionDamageEffect; // 0x1D9 ok
	uint8 m_nSpecialCollisionResponseCases; // 0x1DA ok
	uint8 m_nBeachballBounces; // 0x1DB ok
	uint8 ObjectCreatedBy; // 0x1DC ok
	int8 unk_1DD; // -1 in ProcessControl
	int8 m_nHealth; // 0x1DE, new, name ours: from the object data, 0 = does not break by it (CObject::Damage)
	int8 m_attachType; // 0x1DF, new, name ours: third parameter of AttachObjectToEntity, the bone of a ped
	// 0x1E0, new, names ours: eBreakEffect when it is damaged and when it is destroyed
	uint8 m_breakEffect, m_destroyEffect;
	// 0x1E2, order as in Vice City; ok
	bool bIsPickup : 1;
	uint32 bAmmoCollected : 1;
	uint32 bPickupObjWithMessage : 1;
	uint32 bOutOfStock : 1;
	bool bGlassCracked : 1;
	bool bGlassBroken : 1;
	bool bHasBeenDamaged : 1;
	bool bUseVehicleColours : 1;
	uint32 bIsWeapon : 1;
	bool bIsStreetLight : 1; // 0x1E3
	bool bIsProjectile : 1; // new, a projectile
	uint8 m_bCameraToAvoidThisObject : 1; // a byte in LCS
	bool bRenderWithAlpha : 1; // new
	bool GetHasBeenDamaged() const { return bHasBeenDamaged; }
	uint8 GetSpecialCollisionResponseCases() const { return m_nSpecialCollisionResponseCases; }
	uint8 GetObjectCreatedBy() const { return ObjectCreatedBy; }
	int32 GetCollisionDamageEffect() const { return m_nCollisionDamageEffect; } // name ours
	void SetHasBeenDamaged(bool x) { bHasBeenDamaged = x; } // name ours
	void SetGlassCracked(bool x) { bGlassCracked = x; } // name ours
	void SetGlassBroken(bool x) { bGlassBroken = x; } // name ours
	void SetIsProjectile(bool x) { bIsProjectile = x; } // name ours
	bool GetIsStreetLight() const { return bIsStreetLight; } // name ours
	void SetIsStreetLight(bool x) { bIsStreetLight = x; } // name ours
	// the pickup members, names ours: the original clears and sets the bits separately, as for a value that comes
	// through an inline (CPickup::GiveUsAPickUpObject)
	void SetIsPickup(bool x) { bIsPickup = x; }
	void SetAmmoCollected(bool x) { bAmmoCollected = x; }
	bool GetPickupObjWithMessage() const { return bPickupObjWithMessage; }
	void SetPickupObjWithMessage(bool x) { bPickupObjWithMessage = x; }
	bool GetOutOfStock() const { return bOutOfStock; }
	void SetOutOfStock(bool x) { bOutOfStock = x; }
	void SetBonusValue(uint8 x) { m_nBonusValue = x; }
	void SetCostValue(uint16 x) { m_nCostValue = x; }
	static void *operator new(size_t size);
	static void *operator new(size_t size, int32 handle);
	static void operator delete(void *p);
	CObject();
	CObject(int32 mi, bool createRsl);
	CObject(CDummyObject *dummy);
	virtual ~CObject();
	virtual void ProcessControl();
	virtual void Teleport(CVector vecPos);
	virtual void Render();
	virtual bool SetupLighting();
	virtual void RemoveLighting(bool reset);
	void BreakEffect(float amount, CVector pos, bool destroyed); // 0x132C50, name ours
	void Destroy(); // 0x132E68, name ours
	bool Damage(float amount, bool fire); // 0x132F30, name ours
	void ObjectDamage(float amount, CColPoint *colpoint);
	void RefModelInfo(int32 modelId);
	void Init();
	bool CanBeDeleted();
	CEntity *AttachObjectToEntity(CEntity *entity, CVector offset, int32 bone);
	void DettachObjectFromEntity(); // 0x132318
	void PositionAttachedObject();
	static void DeleteAllTempObjects();
	static void DeleteAllMissionObjects();
	static void DeleteAllTempObjectsInArea(CVector point, float radius);
}; // size 0x1F0 ok
// 0x290C98..0x291ED0, names ours: particles and sound of a broken object
void BreakEffect1(CVector pos, CObject *object, float amount); // 0x291250
void RedWhiteDebris(CVector pos, CObject *object, float amount); // 0x291078, name ours
void BreakEffect2(CVector pos, CObject *object, float amount); // 0x2912B8
void BreakEffect3(CVector pos, CObject *object, float amount); // 0x291548
void BreakEffect4(CVector pos, CObject *object, float amount); // 0x291A88
void BreakEffect5(CVector pos, CObject *object, float amount); // 0x2917D8
void BreakEffect7(CVector pos, CObject *object, float amount); // 0x291C78
void BreakEffect8(CVector pos); // 0x291ED0
void BreakEffect9(CVector pos, CObject *object, float amount); // 0x290C98
void BreakEffect10(CVector pos, CObject *object, float amount); // 0x290E88
bool IsObjectPointerValid(CObject *object);
bool IsObjectPointerValid_NotInWorld(CObject *object);
class CCutsceneObject : public CObject {
public: // size 0x220
	// 0x1F0, name ours: node, or with m_pAttachTo the number of the matrix of its skeleton
	union {
		RslNode *m_pAttachNode;
		int32 m_attachMatrix;
	};
	CEntity *m_pAttachTo; // 0x1F4, name ours
	uint8 unk_1F8[8];
	CVector m_vecOffset; // 0x200, name ours; never set here
	CVector m_vecMoved; // 0x210, name ours: sum of the movements of the animation
	CCutsceneObject();
	virtual ~CCutsceneObject();
	virtual bool IsCutsceneObject(); // vtable 0x18, name ours
	virtual void SetModelIndex(uint32 id);
	virtual void ProcessControl();
	virtual void PreRender();
	virtual bool SetupLighting();
	virtual void RemoveLighting(bool reset);
	void CreateShadow();
};
// size 0x60
class CBuilding : public CEntity {
public:
	static void operator delete(void *p);
	CBuilding();
	virtual ~CBuilding();
	void ReplaceWithNewModel(int32 id);
	virtual bool GetIsATreadable() { return false; }
};
// size 0x60
class CTreadable : public CBuilding {
public:
	static void operator delete(void *p);
	CTreadable();
	virtual ~CTreadable();
	virtual bool GetIsATreadable() { return true; }
};
class CDummy : public CEntity {
public:
	static void *operator new(size_t size);
	static void operator delete(void *p);
	CDummy();
	virtual ~CDummy();
	virtual void Add();
	virtual void Remove();
	// size 0x60; the word of the references (0x44) is the entry list of the dummies (Add, Remove, IsDummyPointerValid)
	CEntryInfoList &GetEntryInfoList() { return *(CEntryInfoList *)&m_pFirstReference; }
};
bool IsBuildingPointerValid(CBuilding *building);
bool IsDummyPointerValid(CDummy *dummy);
class CDummyObject : public CDummy {
public:
	CDummyObject();
	CDummyObject(CObject *obj);
	virtual ~CDummyObject();
};
