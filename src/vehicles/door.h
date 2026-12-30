// CDoor
#pragma once
#include "vector.h"
class CVehicle;
enum eDoorState { DOORST_SWINGING, DOORST_OPEN, DOORST_CLOSED }; // OPEN is really the maximum angle, CLOSED the minimum
// size 0x30 ok, members in another order than in LCS (0x2F40B0 and the constructor of CAutomobile)
class CDoor {
public:
	float m_fAngle; // 0x00 ok
	float m_fPrevAngle; // 0x04 ok
	float m_fAngVel; // 0x08 ok
	CVector m_vecSpeed; // 0x10 ok
	float m_fMaxAngle; // 0x20 ok
	float m_fMinAngle; // 0x24 ok
	uint8 m_nDirn; // 0x28 ok
	uint8 m_nAxis; // 0x29 ok
	uint8 m_nDoorState; // 0x2A ok
	CDoor() { memset(this, 0, sizeof(*this)); }
	void Init(float minAngle, float maxAngle, int32 dir, uint8 axis)
	{
		m_fMinAngle = minAngle;
		m_fMaxAngle = maxAngle;
		m_nDirn = dir;
		m_nAxis = axis;
	}
	float GetAngle() const { return m_fAngle; }
	uint8 GetAxis() const { return m_nAxis; }
	void Open(float ratio);
	void Process(CVehicle *vehicle);
	float RetAngleWhenClosed();
	float RetAngleWhenOpen();
	float GetAngleOpenRatio();
	bool IsFullyOpen();
	int32 IsClosed();
};
