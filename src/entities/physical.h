// CPhysical. Layout settled for VCS: size 0x160
#pragma once
#include "entity.h"
#include "ptrlist.h"
#include "collision.h"
#define GRAVITY 0.008f
enum { PHYSICAL_MAX_COLLISIONRECORDS = 6 };
enum eNetFlag { // names ours
	NETFLAG_ON_RADAR = 2,
	NETFLAG_FREEZES_WITHOUT_COLLISION = 4, // while the collision around is not loaded
	NETFLAG_NO_RADAR_FOR_ENEMY = 8 // name of the Lua functions
};
class CPhysical : public CEntity {
public:
	int32 m_audioEntityId; // 0x60 ok
	float m_phys_unused1; // 0x64
	uint32 m_nLastTimeCollided; // 0x68 ok
	CVector m_vecTurnSpeed; // 0x70 ok
	CVector m_vecMoveFriction; // 0x80 ok
	CVector m_vecTurnFriction; // 0x90 ok
	CVector m_vecMoveSpeedAvg; // 0xA0 ok
	CVector m_vecTurnSpeedAvg; // 0xB0 ok
	CVector m_vecCentreOfMass; // 0xC0 ok
	float m_fMass, m_fTurnMass, m_fForceMultiplier, m_fAirResistance, m_fElasticity; // 0xD0 ok
	CEntryInfoList m_entryInfoList; // 0xE4 ok
	CPtrNode *m_movingListNode; // 0xE8 ok
	// flags in the second half of the 64-bit word at 0xE8 (numbers = bits of that word)
	uint64 bIsHeavy : 1, bAffectedByGravity : 1, bInfiniteMass : 1, m_phy_flagA08 : 1; // bits 32 to 35
	uint64 : 4; // new flags or nothing, never set by the constructor
	// bits 40 to 44; 41 is not set by the constructor
	uint64 bIsInWater : 1, bUnkE8_41 : 1, m_phy_flagA20 : 1, bHitByTrain : 1, bSkipLineCol : 1;
	// bits 45 to 47; 45 by the order only
	uint64 bDontLoadCollision : 1, m_bIsVehicleBeingShifted : 1, bJustCheckCollision : 1;
	uint64 : 1;
	// 49 to 53: at the places of San Andreas. Here nothing sets them, the scripts set those of CMatrix (@bug where
	// these are read)
	uint64 bPhysBulletProof : 1; // CHeli::TestSniperCollision
	uint64 : 1;
	uint64 bPhysCollisionProof : 1; // CAirplane::VehicleDamage
	uint64 : 1;
	uint64 bPhysInvulnerable : 1; // only the player and his vehicle can damage it (CVehicle::CanBeHurtBy)
	uint64 : 1;
	uint64 bDontCollideWithFlyers : 1; // new; the name is that of the bit in San Andreas
	uint64 : 1;
	uint64 bAddMovingCollisionSpeed : 1; // the same
	uint64 bTouchingWater : 1; // bit 58 (a flag of CEntity in LCS)
	uint64 : 2;
	uint64 bIsHangingOnRope : 1; // bit 61, name ours (CRope)
	// bit 62 ok (no speed: ApplyMoveSpeed), set by scripts and while the collision around is not loaded (0x3562E8)
	uint64 bIsFrozen : 1;
	// the same effect; set by 0x212030, cleared by 0x211F70 (CPed, together with the attachment)
	uint64 bIsGripping : 1;
	CEntity *m_aCollisionRecords[PHYSICAL_MAX_COLLISIONRECORDS]; // 0xF0 ok
	float m_fDistanceTravelled; // 0x108 ok
	float m_fDamageImpulse; // 0x10C ok
	float unk_110; // -1.0, new
	CVector m_vecDamageNormal; // 0x120 ok
	uint8 bCollidesWithEntities : 1; // 0x130, unk_144 of LCS (an int32 there), set by the constructor
	bool bHasWaitedForCollision : 1; // 0x130, new; the constructors of CPhysical and CPed clear it
	int16 m_nDamagePieceType; // 0x132 ok
	int8 m_phys_unused2; // 0x134
	uint8 m_nStaticFrames, m_nCollisionRecords; // 0x135 ok
	uint8 m_nSurfaceTouched;
	int8 m_nZoneLevel; // 0x137, 0x138 ok
	CVector m_vecMoveSpeed; // 0x140 ok
	CEntity *m_pDamageEntity; // 0x150 ok
	uint8 m_nNetFlags; // new, eNetFlag, name ours
	float m_fBuoyancy; // 0x158 ok
	CPhysical();
	~CPhysical();
	void Add();
	void Remove();
	CRect GetBoundRect();
	void ProcessControl();
	void ProcessCollision();
	void ProcessShift();
	virtual class CSector *WaitForCollision(); // vtable 0x58, name ours, 0x3563D0
	void FreezeWithoutCollision(); // 0x3562E8, name ours
	virtual bool MovesWithoutCollision(); // vtable 0x60, new; CPed returns bMovesWithoutCollision
	virtual void ApplyMoveSpeed();
	virtual void ApplyTurnSpeed();
	virtual int32 ProcessEntityCollision(CEntity *ent, CColPoint *colpoints);
	void RemoveAndAdd();
	void AddToMovingList();
	void RemoveFromMovingList();
	void ApplyMoveForce(float jx, float jy, float jz);
	void ApplyMoveForce(const CVector &j) { ApplyMoveForce(j.x, j.y, j.z); }
	void ApplyTurnForce(float jx, float jy, float jz, float px, float py, float pz);
	void ApplyTurnForce(const CVector &j, const CVector &p) { ApplyTurnForce(j.x, j.y, j.z, p.x, p.y, p.z); }
	void ApplyFrictionMoveForce(float jx, float jy, float jz);
	void ApplyFrictionMoveForce(const CVector &j) { ApplyFrictionMoveForce(j.x, j.y, j.z); }
	void ApplyFrictionTurnForce(float jx, float jy, float jz, float px, float py, float pz);
	void ApplyFrictionTurnForce(const CVector &j, const CVector &p)
	{
		ApplyFrictionTurnForce(j.x, j.y, j.z, p.x, p.y, p.z);
	}
	// CCam::RotCamIfInFrontCar
	CVector GetSpeed()
	{
		return CrossProduct(m_vecTurnSpeed + m_vecTurnFriction, CVector(0.0f, 0.0f, 0.0f)) + m_vecMoveSpeed +
			m_vecMoveFriction;
	}
	//! MAYBE: that this form takes three numbers is inferred from CPed::UpdatePosition
	CVector GetSpeed(float x, float y, float z)
	{
		return CrossProduct(m_vecTurnSpeed + m_vecTurnFriction, CVector(x, y, z)) + m_vecMoveSpeed + m_vecMoveFriction;
	}
	CVector GetSpeed(const CVector &r) { return GetSpeed(r.x, r.y, r.z); }
	float GetMass(const CVector &pos, const CVector &dir)
	{
		CVector com = Multiply3x3(GetMatrix(), m_vecCentreOfMass);
		return 1.0f / (1.0f / m_fMass + CrossProduct(pos - com, dir).MagnitudeSqr() / m_fTurnMass);
	}
	float GetMassAt(const CVector &pos, const CVector &dir)
	{
		CVector c = CrossProduct(pos, dir);
		return 1.0f / (1.0f / m_fMass + c.MagnitudeSqr() / m_fTurnMass);
	}
	float GetMassAt(const CVector &pos, const CVector &dir, const CVector &com)
	{
		CVector c = CrossProduct(pos - com, dir);
		return 1.0f / (1.0f / m_fMass + c.MagnitudeSqr() / m_fTurnMass);
	}
	float GetMassTweak(const CVector &pos, const CVector &dir, const CVector &com, float t)
	{
		CVector c = CrossProduct(pos - com, dir);
		return 1.0f / (1.0f / (m_fMass * t) + c.MagnitudeSqr() / (m_fTurnMass * t));
	}
	CEntity *GetDamageEntity() { return m_pDamageEntity; } // name ours
	void SetDamagedPieceRecord(uint16 piece, float impulse, CEntity *entity, CVector dir)
	{
		if (impulse > m_fDamageImpulse) {
			m_nDamagePieceType = piece;
			m_fDamageImpulse = impulse;
			m_pDamageEntity = entity;
			entity->RegisterReference(&m_pDamageEntity);
			m_vecDamageNormal = dir;
		}
	}
	bool FreezesWithoutCollision() { return m_nNetFlags >> 2 & 1; } // name ours
	CVector &GetMoveSpeed() { return m_vecMoveSpeed; }
	void SetMoveSpeed(float x, float y, float z); // 0x356288, no longer inline
	void SetMoveSpeed(const CVector &speed); // 0x3562C0, the same
	void UnsetIsInSafePosition()
	{
		SetMoveSpeed(CVector(-GetMoveSpeed().x, -GetMoveSpeed().y, -GetMoveSpeed().z));
		m_vecTurnSpeed *= -1.0f;
		ApplyTurnSpeed();
		ApplyMoveSpeed();
		SetMoveSpeed(CVector(-GetMoveSpeed().x, -GetMoveSpeed().y, -GetMoveSpeed().z));
		m_vecTurnSpeed *= -1.0f;
		bIsInSafePosition = false;
	}
	bool GetTouchingWater() const { return bTouchingWater; }
	uint8 GetIsInWater() const { return bIsInWater; } // uint8: read as dsrl32 + andi in ProcessCollisionSectorList
	void SetTurnSpeed(float x, float y, float z)
	{
		m_vecTurnSpeed.x = x;
		m_vecTurnSpeed.y = y;
		m_vecTurnSpeed.z = z;
	}
	void ApplyGravity();
	void ApplyFriction();
	void ApplyAirResistance();
	bool CheckCollision();
	bool CheckCollision_SimpleCar();
	void AddCollisionRecord_Treadable(CEntity *ent);
	void AddCollisionRecord(CEntity *ent);
	bool GetHasCollidedWith(CEntity *ent);
	void RemoveRefsToEntity(CEntity *ent);
	bool ApplyCollision(CColPoint &colpoint, float &impulse);
	bool ApplyCollision(CPhysical *B, CColPoint &colpoint, float &impulseA, float &impulseB);
	bool ApplyCollisionAlt(CEntity *B, CColPoint &colpoint, float &impulse, CVector &moveSpeed, CVector &turnSpeed);
	bool ApplySpringCollision(
		float springConst, CVector &springDir, CVector &point, float springRatio, float bias, float &impulse);
	bool ApplySpringCollisionAlt(float springConst, CVector &springDir, CVector &point, float springRatio, float bias,
		CVector &forceDir, float &impulse);
	bool ApplySpringDampening(float damping, float limit, CVector &springDir, CVector &point, CVector &speed);
	bool ApplyFriction(float adhesiveLimit, CColPoint &colpoint);
	bool ApplyFriction(CPhysical *B, float adhesiveLimit, CColPoint &colpoint);
	void SendMuliVehicleCollision(CEntity *ent, CColPoint *colpoints, float impulse);
	bool ProcessCollisionSectorList(CPtrList *lists);
	bool ProcessShiftSectorList(CPtrList *lists);
	bool ProcessCollisionSectorList_SimpleCar(CSector *lists);
	static void PlacePhysicalRelativeToOtherPhysical(CPhysical *other, CPhysical *phys, CVector localPos);
	CVector &GetTurnSpeed() { return m_vecTurnSpeed; }
};
int32 GetDirection(const CMatrix &matrix, const CVector &dir); // 0x3561C0, eFightDir
