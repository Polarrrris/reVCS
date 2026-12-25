// Escalators, members after Vice City. Size and offsets proved by CEscalator::Update; the level data brings them
#pragma once
#include "types.h"
#include "vector.h"
#include "matrix.h"
class CObject;
class CEscalator { public:	// size 0x150 ok
	CVector m_pos0, m_pos1, m_pos2, m_pos3;	// 0x00
	CMatrix m_matrix;	// 0x40
	int32 m_bIsActive;	// 0x90
	int32 m_bIsMovingDown;	// 0x94
	int32 m_stepsCount;	// 0x98
	float m_lowerEnd, m_upperEnd;	// 0x9C
	CVector m_midPoint;	// 0xB0
	float m_radius;		// 0xC0
	CObject *m_pSteps[32];	// 0xC4
	void Update();
	void SwitchOff();
};
class CEscalators { public:
	static uint32 NumEscalators;	// 0x4CD2E8
	static CEscalator *aEscalators;	// 0x4CD2EC
	static void SetData(CEscalator *escalators, uint32 num);	// 0x246840, name ours
	static void Update();	// 0x2468B0
	static void Shutdown();	// 0x246928
};
