// CCoronas
#pragma once
#include "vector.h"
enum { NUMCORONAS = 56 };
struct CRegisteredCorona { // 0x90 bytes
	bool clipped;  // 0x00: drawn with clipping at the edges of the screen; name ours
	CVector coors;  // 0x10
	uint32 id;  // 0x20
	uint32 lastLOScheck; // 0x24
	RslTexture *texture; // 0x28
	float size;  // 0x2C
	float someAngle; // 0x30
	float drawDist;  // 0x34
	float nearDist;  // 0x38
	float heightAboveRoad; // 0x3C
	uint8 red, green, blue; // 0x40
	uint8 alpha;  // 0x43 alpha when fully visible
	uint8 fadeAlpha; // 0x44 actual value used for rendering, faded
	uint8 registeredThisFrame; // 0x45
	uint8 flareType; // 0x46
	uint8 reflection; // 0x47
	// 0x48
	uint8 LOScheck : 1, offScreen : 1, firstUpdate : 1, drawStreak : 1, sightClear : 1, useNearDist : 1,
		renderReflection : 1;
	int16 prevX[6];  // 0x4A
	int16 prevY[6];  // 0x56
	uint8 prevRed[6], prevGreen[6], prevBlue[6]; // 0x62
	bool hasValue[6]; // 0x74
	void Update();
};

class CCoronas {
public:
	enum { SUN_CORE = 1, SUN_CORONA };
	enum {
		TYPE_STAR,
		TYPE_NORMAL,
		TYPE_MOON,
		TYPE_REFLECT,
		TYPE_HEADLIGHT,
		TYPE_HEX,
		TYPE_CIRCLE,
		TYPE_RING,
		TYPE_STREAK,
		NUM_TYPES
	};
	enum { FLARE_NONE, FLARE_SUN, FLARE_HEADLIGHTS };
	enum { REFLECTION_OFF, REFLECTION_ON };
	enum { LOSCHECK_OFF, LOSCHECK_ON };
	enum { STREAK_OFF, STREAK_ON };
	static CRegisteredCorona aCoronas[NUMCORONAS];
	static float LightsMult, SunScreenX, SunScreenY;
	static bool SunBlockedByClouds;
	static int32 bChangeBrightnessImmediately;
	static uint32 MoonSize;
	static void Update();
	static void Render();
	static void RenderReflections();
	static void RenderSunReflection();
	static void Init();
	static void RegisterCorona(uint32 id, uint8 red, uint8 green, uint8 blue, uint8 alpha, const CVector &coors,
		float size, float drawDist, uint8 type, uint8 flareType, uint8 reflection, uint8 LOScheck, uint8 drawStreak,
		float someAngle, bool useNearDist = false, float nearDist = 1.5f, bool clipped = false);
	static void RegisterCorona(uint32 id, uint8 red, uint8 green, uint8 blue, uint8 alpha, const CVector &coors,
		float size, float drawDist, RslTexture *texture, uint8 flareType, uint8 reflection, uint8 LOScheck,
		uint8 drawStreak, float someAngle, bool useNearDist = false, float nearDist = 1.5f, bool clipped = false);
	static void UpdateCoronaCoors(uint32 id, const CVector &coors, float drawDist, float someAngle);
	static void DoSunAndMoon();
};
extern RslTexture *gpCoronaTexture[CCoronas::NUM_TYPES];
