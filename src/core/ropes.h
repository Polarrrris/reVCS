#pragma once
#include "vector.h"

class CEntity;
class CObject;
class CVehicle;
enum { // VCS, names ours
	ROPE_NONE,
	ROPE_SWAT,
	ROPE_WINCH1,
	ROPE_WINCH2,
	ROPE_WINCH3
};
class CRope {
public: // 0x440 bytes in VCS
	int32 m_type;  // 0x00, new
	bool m_bActive;  // 0x04
	bool m_bWasRegistered; // 0x08
	bool m_unk;  // 0x0C, only ever cleared
	uint32 m_id;  // 0x10
	uint32 m_updateTimer; // 0x14
	CVector m_pos[32]; // 0x20
	CVector m_speed[32]; // 0x220
	// new: the rope of a helicopter that can pick up things
	CEntity *m_pOwner; // 0x420, the third argument of RegisterRope
	CObject *m_pHook; // 0x424
	CEntity *m_pAttached; // 0x428
	int32 m_nAttachDelay; // 0x42C, frames until something can be picked up again
	float m_fLength; // 0x430, 0.01 to 0.9
	CRope(); // 0x226000
	void Update();
	void UpdateHook(); // 0x226360
	void AttachVehicle(); // 0x227008, name ours
	void Render();
	void CreateHook(); // 0x227560
	void Init();  // 0x2276A8
	void Destroy();  // 0x227700
	void ReleaseAttached(); // 0x227770
	// 0x227828, name ours: solves the rope between its two ends, true = taut
	bool SetEnd(CVector pos, CVector *end, float unused);
	void AttachObject(); // 0x227E80, name ours
};
#define NUMROPES 8
class CRopes {
public:
	static CRope aRopes[NUMROPES];
	static void Init();
	static void Update();
	static void Render();
	static CRope *FindRope(uint32 id); // 0x225BE8, new, name ours
	// two new parameters in VCS
	static bool RegisterRope(uint32 id, int32 type, CVector pos, CEntity *owner, bool setUpdateTimer);
	static void SetSpeedOfTopNode(uint32 id, CVector speed);
	static bool FindCoorsAlongRope(uint32 id, float t, CVector *coors);
	static bool CreateRopeWithSwatComingDown(CVector pos);
};
