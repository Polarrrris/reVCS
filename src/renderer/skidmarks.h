// CSkidmark, CSkidmarks (Skidmarks.cpp)
#pragma once
#include "vector.h"
enum { SKIDMARK_LENGTH = 16, NUMSKIDMARKS = 32 };
enum eSkidmarkType { SKIDMARK_NORMAL, SKIDMARK_MUDDY, SKIDMARK_SANDY, SKIDMARK_BLOODY };
class CSkidmark { public:	// size 0x1A0 ok
	CVector m_pos[SKIDMARK_LENGTH];
	float m_sideX[SKIDMARK_LENGTH];	// 0x100
	float m_sideY[SKIDMARK_LENGTH];	// 0x140
	uint32 m_id;		// 0x180
	uint32 m_lastUpdate;	// 0x184
	uint32 m_fadeStart;	// 0x188
	uint32 m_fadeEnd;	// 0x18C
	int32 m_type;		// 0x190, signed: the switch in Render
	int16 m_last;		// 0x194
	uint8 m_state : 7;	// 0x196
	uint8 m_wasUpdated : 1;
};
class CSkidmarks { public:
	static CSkidmark aSkidmarks[NUMSKIDMARKS];
	static void Init();
	static void Update();
	static void Render();
	static void RegisterOne(uint32 id, const CVector &pos, float fwdX, float fwdY, eSkidmarkType type, bool *isBloody);
};
