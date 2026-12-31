// CSpecialFX, CBulletTraces, CMotionBlurStreaks, CBrightLights, CMoneyMessages
#pragma once
#include "vector.h"
#include "rgba.h"
#include "game.h"
enum { NUMBRIGHTLIGHTS = 32 };
enum {
	BRIGHTLIGHT_INVALID,
	BRIGHTLIGHT_TRAFFIC_GREEN,
	BRIGHTLIGHT_TRAFFIC_YELLOW,
	BRIGHTLIGHT_TRAFFIC_RED,
	BRIGHTLIGHT_FRONT_LONG,
	BRIGHTLIGHT_FRONT_SMALL,
	BRIGHTLIGHT_FRONT_BIG,
	BRIGHTLIGHT_FRONT_TALL, // white
	BRIGHTLIGHT_REAR_LONG,
	BRIGHTLIGHT_REAR_SMALL,
	BRIGHTLIGHT_REAR_BIG,
	BRIGHTLIGHT_REAR_TALL, // red
	BRIGHTLIGHT_SIREN // colour from the light
};
class CBrightLight {
public: // size 0x50 ok
	CVector m_pos; // 0x00
	CVector m_up; // 0x10
	CVector m_side; // 0x20
	CVector m_front; // 0x30
	float m_camDist; // 0x40
	uint8 m_type; // 0x44
	uint8 m_red, m_green, m_blue; // 0x45
	CBrightLight() {}
};
class CBrightLights {
public:
	static int32 NumBrightLights;
	static CBrightLight aBrightLights[NUMBRIGHTLIGHTS];
	static void Init();
	static void Render();
	static void RenderOutGeometryBuffer();
	static void RegisterOne(
		CVector pos, CVector up, CVector side, CVector front, uint8 type, uint8 red, uint8 green, uint8 blue);
};

#define NUMSHINYTEXTS 32
enum { SHINYTEXT_WALK = 1, SHINYTEXT_FLAT };
class CShinyText {
public: // size 0x70 ok
	CPlainVector m_verts[4]; // 0x00
	RslV2 m_texCoords[4]; // 0x40
	float m_camDist; // 0x60
	uint8 m_type; // 0x64
	uint8 m_red, m_green, m_blue;
	CShinyText() {}
};
class CShinyTexts {
public:
	static int32 NumShinyTexts;
	static CShinyText aShinyTexts[NUMSHINYTEXTS];
	static void Init();
	static void Render();
	static void RenderOutGeometryBuffer();
};

#define NUMBULLETTRACES 16
class CBulletTrace {
public: // size 0x30 ok
	CVector m_vecStartPos; // 0x00
	CVector m_vecEndPos; // 0x10
	uint32 m_nCreationTime; // 0x20
	uint32 m_nLifeTime; // 0x24
	float m_fThickness; // 0x28
	uint8 m_fVisibility; // 0x2C
	uint8 m_bInUse; // 0x2D
	CBulletTrace() {}
	void Update();
};
class CEntity;
class CBulletTraces {
public:
	static CBulletTrace aTraces[NUMBULLETTRACES];
	static void Init();
	static void AddTrace(CVector *start, CVector *end, float thickness, uint32 lifeTime, uint8 visibility);
	static void AddTrace(CVector *start, CVector *end, int32 weaponType, CEntity *shooter);
	static void Render();
	static void Update();
};

// new in VCS, all names ours
enum { MUZZLEFLASH_SMALL, MUZZLEFLASH_MEDIUM, MUZZLEFLASH_LARGE, MUZZLEFLASH_HUGE };
#define NUMMUZZLEFLASHES 8
#include "rsl.h"
class CMuzzleFlash {
public: // size 0x30 ok
	CVector m_vecPos; // 0x00
	CVector m_vecDir; // 0x10
	uint8 m_nType; // 0x20
	CMuzzleFlash() {}
};
class CMuzzleFlashes {
public:
	static CMuzzleFlash aFlashes[NUMMUZZLEFLASHES];
	static uint8 NumFlashes;
	static RslTexture *pFlashTexture;
	static RslRaster *pFlashRaster;
	static RslTexture *pBackTexture;
	static RslRaster *pBackRaster;
	static void Init();
	static void Shutdown();
	static void Add(CVector pos, CVector dir, uint8 type);
	static void Update();
	static void Render();
	static void RenderFlash(int32 i, float width, float length);
};

#define NUMMBLURSTREAKS 4
class CRegisteredMotionBlurStreak {
public: // size 0x80 ok
	uint32 m_id; // 0x00
	uint8 m_red, m_green, m_blue; // 0x04
	CVector m_pos1[3]; // 0x10
	CVector m_pos2[3]; // 0x40
	bool m_isValid[3]; // 0x70
	CRegisteredMotionBlurStreak() {}
	void Update();
	void Render();
};
class CMotionBlurStreaks {
public:
	static CRegisteredMotionBlurStreak aStreaks[NUMMBLURSTREAKS];
	static void Init();
	static void Update();
	static void RegisterStreak(uint32 id, uint8 r, uint8 g, uint8 b, uint8 a, CVector p1, CVector p2); // a is not used
	static void Render();
};

#define NUMMONEYMESSAGES 16
class CMoneyMessage {
public: // size 0x50 ok
	uint32 m_nTimeRegistered; // 0x00
	CVector m_vecPosition; // 0x10
	uint16 m_aText[16]; // 0x20
	RslRGBA m_Colour; // 0x40
	float m_fSize; // 0x44
	float m_fOpacity; // 0x48
	CMoneyMessage() {}
	void Render();
};
class CMoneyMessages {
public:
	static CMoneyMessage aMoneyMessages[NUMMONEYMESSAGES];
	static void Init();
	static void Render();
	static void RegisterOne(
		CVector vecPos, char *pText, uint8 bRed, uint8 bGreen, uint8 bBlue, float fSize, float fOpacity);
};
