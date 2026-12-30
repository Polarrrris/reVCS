// C3dMarkers
#pragma once
#include "matrix.h"
#include "rgba.h"
extern uint8 gMarkerRed, gMarkerGreen, gMarkerBlue; // names ours: colour of the marker cylinders
#define SPHERE_MARKER_A 228
#define SPHERE_MARKER_PULSE_PERIOD 2048
#define NUM3DMARKERS 32
// VCS has a second arrow of the first kind (2, smaller corona) and two new types behind the cylinder; the types behind
// 1 moved
enum {
	MARKERTYPE_0,
	MARKERTYPE_ARROW,
	MARKERTYPE_ARROW_B /* name ours */,
	MARKERTYPE_ARROW2 /* name ours */,
	MARKERTYPE_4,
	MARKERTYPE_5,
	MARKERTYPE_CYLINDER,
	MARKERTYPE_7,
	MARKERTYPE_8,
	MARKERTYPE_INVALID = 257
};
class C3dMarker {
public: // size 0x90 ok
	CMatrix m_Matrix; // 0x00
	RslElement *m_pElement; // 0x50
	RslMaterial *m_pMaterial; // 0x54
	uint32 m_nIdentifier; // 0x58
	RslRGBA m_Color; // 0x5C
	uint32 m_nStartTime; // 0x60
	float m_fPulseFraction; // 0x64
	float m_fStdSize; // 0x68
	float m_fSize; // 0x6C
	float m_fBrightness; // 0x70
	float m_fCameraRange; // 0x74
	float m_fSizeZ; // 0x78, name ours: scale of the z axis, otherwise m_fSize
	uint16 m_nType; // 0x7C
	uint16 m_nPulsePeriod; // 0x7E
	int16 m_nRotateRate; // 0x80
	uint8 m_bIsUsed : 1; // 0x80, bit 16
	uint8 m_bFindZOnNextPlacement : 1;
	uint8 m_bFadeOut : 1; // name ours: stays without being placed again and fades away
	int32 unk_84[3]; // no use seen, the size is 0x90
	bool AddMarker(uint32 identifier, uint16 type, float size, uint8 r, uint8 g, uint8 b, uint8 a, uint16 pulsePeriod,
		float pulseFraction, int16 rotateRate);
	void DeleteMarkerObject();
	void Render();
};
class C3dMarkers {
public:
	static C3dMarker m_aMarkerArray[NUM3DMARKERS];
	static int32 NumActiveMarkers;
	static RslElementGroup **m_pRslElementGroupArray;
	static void Init(void *data);
	static void Shutdown();
	static void Render();
	// names of the last four ours
	static C3dMarker *PlaceMarker(uint32 id, uint16 type, CVector &pos, float size, uint8 r, uint8 g, uint8 b, uint8 a,
		uint16 pulsePeriod, float pulseFraction, int16 rotateRate, const CVector *target, float sizeZ, uint8 movePos,
		uint8 fadeOut);
	static C3dMarker *PlaceMarkerSet(uint32 id, uint16 type, CVector &pos, float size, uint8 r, uint8 g, uint8 b,
		uint8 a, uint16 pulsePeriod, float pulseFraction, int16 rotateRate);
	static C3dMarker *CopyMarker(uint32 id, uint32 newId, uint8 movePos, uint8 fadeOut);
};
