#pragma once
#include "vector.h"
#include "rgba.h"
class CEntity;

class CWeaponEffects {
public: // 0x40 bytes
	bool m_bActive;
	CVector m_vecPos; // 0x10
	float m_fSize;  // 0x20, set, not read
	float m_fRotation; // 0x24
	float m_fRotationLimit; // 0x28, name ours; always 0
	CRGBA m_colour;  // 0x2C
	CEntity *m_pEntity; // 0x30
	float m_fHealth; // 0x34, 0..1: the value (brightness) of the colour
	CWeaponEffects(); // 0x318CD0, empty
	static void Init();
	static void MarkTarget(CVector pos, uint8 red, uint8 green, uint8 blue, uint8 alpha, float size, CEntity *entity);
	static void ClearCrossHair();
	static void Render();
	// new in VCS, names ours
	static void RenderAll(); // 0x318F38, in place of Render in the main loop
	static void RenderRedScreen(); // 0x318F80
	static void SetGunFlash(CVector pos, CVector dir); // 0x319878
	static void RenderGunFlash(); // 0x3199A8
};
extern CWeaponEffects gCrossHair; // 0x6EDD30
extern RslTexture *gpCrossHairTex;
extern RslTexture *gpCrossHairTexFirstPerson;
