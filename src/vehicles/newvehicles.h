// Vehicle classes that are new in VCS, all names ours: CBicycle (constructor 0x24EBC8, vtable 0x490438) and CQuad (constructor 0x401B58, vtable 0x491AC0)
#pragma once
#include "vehicle.h"
class CBicycle : public CBike { public:	// size 0x6F0
	float m_fJumpTimer;		// 0x6C0, grows up to 25.0 while the button for the jump is held
	union { float m_fPedalSpeed, unk_6C4; };	// 0x6C4, above 5.0 the rider stands up
	float unk_6C8;			// added to the leaning angle of the chassis, always 0
	union { float m_fCrankAngle, unk_6CC; };	// 0x6CC
	union { float m_fRightPedalAngle, unk_6D0; };	// 0x6D0, minus the angle of the crank: the pedals stay level
	union { float m_fLeftPedalAngle, unk_6D4; };	// 0x6D4
	float m_fWheelBase;		// 0x6D8
	float m_fWheelRatio;		// 0x6DC, distance of the front wheel by the wheel base
	union { bool4 m_bFootDown; int32 unk_6E0; };	// 0x6E0

	CBicycle(int32 id, uint8 CreatedBy);
	virtual ~CBicycle();
	virtual void ProcessControl();			// 0x24EDD0
	virtual void PreRender();			// 0x250BF0
	virtual void PedStartOpeningDoor(CPed *ped, eDoors door);	// 0x253118
	virtual void BlowUpCar(CEntity *culprit, bool unk = false);	// 0x252F98
	virtual bool SetUpWheelColModel(CColModel *) { return false; }	// 0x478970
	virtual void BurstTyre(uint8, bool) {}	// 0x478978
	virtual bool unk_vtBC(int32 *, bool);		// 0x24EE20
	virtual void ProcessRiderAnimation(CPed *rider, int32 unk);	// vtable 0xE0, 0x24FCD8
	virtual float unk_vtE4();			// vtable 0xE4, 0x252F80: a constant, nobody calls it by this table

	void ProcessJump();				// 0x2507A8
	static void FinishJumpCB(CAnimBlendAssociation *assoc, void *arg);	// 0x250A88
	void GetChassisOffset(float *height, float *angle);	// 0x250B68
};
class CQuad : public CAutomobile { public:	// size at least 0x858
	tBikeHandlingData *pBikeHandling;	// 0x820
	CRideAnimData m_rideAnim;	// 0x824
	float unk_840, unk_844, unk_848, unk_84C;	// 0.0 in the constructor; 0x840 becomes 1.0
	uint64 unk_850_0 : 1;		// 0x850, cleared in the constructor

	CQuad(int32 id, uint8 CreatedBy);
	virtual ~CQuad();
	virtual void ProcessControl();			// 0x401CD8
	virtual void PreRender();			// 0x4027E8
	virtual void ProcessControlInputs(uint8 pad);	// 0x4026E8
	virtual void PedStartOpeningDoor(CPed *ped, eDoors door);	// 0x402E70
	virtual void ProcessOpenDoor(uint32, uint32, float) {}	// 0x47F4F8
	virtual void PedStartGettingInAfterPullOut(CPed *ped);	// 0x403640
	virtual bool unk_vtBC(int32 *, bool);		// 0x4022D8
	virtual AssocGroupId GetAnimGroupId() { return m_rideAnim.m_animGroup; }	// 0x47F4E8
	virtual tBikeHandlingData *GetBikeHandling() { return pBikeHandling; }	// 0x47F4F0
	virtual void SetupSuspension();			// vtable 0xE0, 0x401C90; the names of the new ones ours
	virtual void ResetQuadSuspension();		// 0xE4, 0x401CB8
	virtual void ProcessRider(CPed *rider, int32 unk);	// 0xE8, 0x4027A0
	virtual void Fix();				// 0xEC, 0x402D28
	virtual void LoseBody();			// 0xF0, 0x402E18
	virtual void DoDriveByShootings();		// 0xF4, 0x2CF840, in CarGun.cpp
};
