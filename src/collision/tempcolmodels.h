// CTempColModels: in LCS one object, made by InitHelis' and HandlingMgr's use of gpTempColModels
#pragma once
#include "collision.h"
class CTempColModels {
public:
	CColModel ms_colModelBBox, ms_colModelPed1; // 0x60 ok (CHeli::InitHelis)
	// 0x4E6B50, name ours: a flat ground at the height 107.5 under the whole map (the docked ferry of LCS is gone)
	static CColModel ms_colModelGround;
	static float ms_groundHeight; // 0x4CD2E4, name ours
	static CColModel ms_colModelPedGroundHit; // 0x4E67F0 (CWeapon::FireMelee, 0x2C22CC)
	static CColModel ms_colModelCutObj[10], ms_colModelPed2, ms_colModelDoor1, ms_colModelBumper1, ms_colModelPanel1;
	static CColModel ms_colModelBonnet1, ms_colModelBoot1, ms_colModelWheel1, ms_colModelBodyPart1,
		ms_colModelBodyPart2;
	void Initialise();
};
extern CTempColModels *gpTempColModels;
