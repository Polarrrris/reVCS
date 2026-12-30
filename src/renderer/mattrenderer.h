// CMattRenderer: draws the world (new in LCS). Member names ours
#pragma once
#include "worldstream.h"
class CMattRenderer : public base::cSingleton<CMattRenderer> {
public: // size 0x40
	uint32 m_numFrames; // 0xC
	uint8 unk_10[0x10];
	_STL::list<CEntity *> m_entities; // 0x20; the flag of the entities is reset with the list
	// 8 bytes with an empty destructor: the destructor of the class (0x112868) runs over them
	struct sUnk {
		uint32 unk_0, unk_4;
		~sUnk() {}
	};
	_STL::vector<sUnk> unk_28; // 0x28, never used in the code found
	_STL::list<CEntity *> m_others; // 0x38
	CMattRenderer();
	void Reset();
	void ResetRenderStates();
	void StartWaterMask(); // 0x108F38, names of the next four ours
	void StartWater(); // 0x108FF0
	void EndWater(); // 0x109070
	void RenderBoatMasks(); // 0x1090F8
	void RenderWater(); // 0x1091D0
	void Render();
};
void MattRenderScene();
