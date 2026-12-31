// CWaterLevel: in LCS one object that is read from the level file, with static members beside it
#pragma once
#include "vector.h"
#include "animblend.h" // CompressedFloat
#include "rgba.h"
#include "rsl.h"
class CMatrix;
struct RslPixelData;
class CBoat;

// A grid of vertices that is drawn many times. Two sets of vertex data: one is written while the other is drawn. Member
// names ours
struct tWaterVertexPair {
	CVuVector first, second;
	tWaterVertexPair() {}
}; // neighbours in the strip
// of the renderer, names ours
class cShader;
class cLightingStage;
class cFadeStage;
class cStageList;
class cVertexList;
class cMatrixState;
class WaterBlock {
public: // 0x90 bytes
	bool m_bLit;   // 0x00
	tWaterVertexPair *m_apPositions[2]; // 0x04
	tWaterVertexPair *m_apUVs[2]; // 0x0C
	tWaterVertexPair *m_apNormals[2]; // 0x14, nil without light
	uint32 m_nNumSelected;  // 0x1C: a vertex inside the grid is in two strips
	uint32 m_aSelected[2];  // 0x20
	cVertexList *m_apVertexLists[2]; // 0x28
	cStageList *m_pStages;  // 0x30
	cShader *m_pShader;  // 0x34
	cLightingStage *m_pLighting; // 0x38
	cFadeStage *m_pFade;  // 0x3C
	CVuVector m_vecMin, m_vecMax; // 0x40
	uint32 m_nNumInside, m_nNumClipped, m_nMaxInstances; // 0x60
	cMatrixState **m_apInside, **m_apClipped; // 0x6C
	uint32 m_nCurrent;  // 0x74, 0 or 1
	uint32 m_nNumX, m_nNumY; // 0x78
	uint32 m_nColour;  // 0x80
	uint8 m_nAlphaRef;  // 0x84
	WaterBlock(uint32 numX, uint32 numY, uint32 maxInstances, bool lit);
	void Open();   // empty
	void SetVertex(uint32 x, uint32 y); // the calls below write to this vertex
	void SetPosition(float x, float y, float z);
	void SetPositionComponent(float value, uint32 component);
	void SetUV(float u, float v);
	void SetNormal(float x, float y, float z);
	void Close();
	void SetBoundingBox(CVector &min, CVector &max);
	void Begin();
	void RegisterInstance(CMatrix &matrix);
	void End();
	void FlipBuffers();
	void SetColour(uint32 colour);  // name ours, 0xAABBGGRR
	void SetAlphaValue(uint8 value);  // always 255
	void SetEnvMapColour(uint32 colour); // 0xRRGGBB
	void SetEnvMapFade(float a, float b, float c);
	void SetEnvMapUVVectors(const CVuVector &right, const CVuVector &up); // 0x154618
} __attribute__((aligned(16)));

// Noise that moves with time; four values for each point. Names ours
typedef CVuVector tNoise;

class CNoise {
public:
	int32 m_logWidth, m_logHeight; // 0x00
	tNoise **m_fields[2];  // 0x08, two random fields: [x][y], the last column and row repeat the first
	uint32 m_current, m_next; // 0x10
	float m_timeCurrent, m_timeNext; // 0x18, seconds from now
	float m_period;   // 0x20
	float m_blend;   // 0x24
	uint32 m_maskX, m_maskY; // 0x28
	float (*m_random)();  // 0x30
	CNoise(int32 logWidth, int32 logHeight, float (*random)(), float period);
	tNoise Get(float x, float y);
	void Update(float timeStep);
	void SetPersistence(float period);
	void GetOctave(tNoise *current, tNoise *next, uint32 octave, float x, float y); // 0x302C10
	void Generate();  // 0x302E78
	void Generate(uint32 field); // 0x302EE0
};

// The moving surface near the camera: one tile of 17 x 17 points that repeats every 32 m. New in VCS
// (0x11A458..0x11B288), names ours
enum { SURFACE_POINTS = 17, SURFACE_STRIPS = 8 };
struct tSurfaceVertex {
	uint8 u, v;
	RslV3 normal;
	float x, y, z;
}; // size 0x1C ok
class CWaterSurface {
public: // size 0x45E0 ok
	uint8 m_current; // 0x00
	int32 unk_4, unk_8, unk_C;
	uint32 m_colour; // 0x10, 0xAABBGGRR
	tSurfaceVertex m_vertices[2][SURFACE_POINTS * SURFACE_POINTS]; // 0x14, [x * 17 + y]
	uint16 m_indices[SURFACE_STRIPS * 2 * 2 * SURFACE_POINTS] __attribute__((aligned(16))); // 0x3F50
	CompressedFloat m_heights[SURFACE_POINTS * SURFACE_POINTS]; // 0x4390, half floats, without the small ripples
	CWaterSurface(float sizeX, float sizeY);
	void Suspend();  // 0x11A680, empty
	void CalcWaves(float wind); // 0x11A690, CWaterLevel::CalcWaves in LCS
	void GetVertices(float fX, float fY, float *fracX, float *fracY, tSurfaceVertex **vertices); // 0x11AEC8
	float GetHeight(float fX, float fY); // 0x11B088
} __attribute__((aligned(16)));

// A flat grid of 33 x 33 points; only created, no use found. New in VCS, names ours
enum { GRID_POINTS = 33, GRID_STRIPS = 16 };
struct tGridVertex {
	float u, v;
	CRGBA colour;
	float x, y, z;
	tGridVertex() {}
}; // size 0x18 ok
class CWaterGrid {
public: // size 0x76B0 ok
	int32 unk_0, unk_4;
	CRGBA m_colour;  // 0x08
	tGridVertex m_vertices[GRID_POINTS * GRID_POINTS] __attribute__((aligned(16))); // 0x10
	uint16 m_indices[GRID_STRIPS * 2 * 2 * GRID_POINTS] __attribute__((aligned(16))); // 0x6630
	CWaterGrid(float size); // 0x3614C8
	void Suspend();  // 0x361770, empty
} __attribute__((aligned(16)));

enum { NO_WATER = 0x80, MAX_HUGE_SECTORS = 32, MAX_LARGE_SECTORS = 64, MAX_SMALL_SECTORS = 128 };
#define SMALL_SECTOR_SIZE 32.0f
#define LARGE_SECTOR_SIZE 64.0f
#define HUGE_SECTOR_SIZE 128.0f
#define EXTRAHUGE_SECTOR_SIZE 256.0f
#define WATER_OFFSET 2048.0f
#define WATER_OFFSET_X 400.0f // new in VCS: the map reaches from -2448 to 1648

#include "volatilestate.h"

class CWaterLevel {
public:
	int32 unk_0;
	float *ms_aWaterZs; // 0x04
	void *unk_8; // points into the image
	uint8 aWaterBlockList[MAX_LARGE_SECTORS][MAX_LARGE_SECTORS];  // 0x0C
	uint8 aWaterFineBlockList[MAX_SMALL_SECTORS][MAX_SMALL_SECTORS]; // 0x100C

	static CWaterLevel *mspInst;
	static WaterBlock *msWavyWaterModel, *msWaterModel[4];
	static CWaterGrid *mspGrid;  // 0x487500, name ours
	static CWaterSurface *mspSurface; // 0x487504, name ours
	static uint8 msFrameToggle;  // 0x4874F4, name ours
	static int32 mRecentlyRenderedWavySector;
	static uint8 WavesCalculatedThisFrame;

	static void CreateWavyElement();
	static bool GetWaterLevel(float fX, float fY, float fZ, float *pfOutLevel, bool bDontCheckZ);
	static bool GetWaterLevelNoWaves(float fX, float fY, float fZ, float *pfOutLevel);
	static CVector GetWaterNormal(float fX, float fY);
	static int32 NearWater();
	static void RenderWater();
	static void UpdateTextureOffsets(); // 0x26F358; this and the next four: names ours
	static void RenderDistantLife(); // 0x26FEF8
	static bool IsNearMapEdge(const CVector &pos, int32 border); // 0x26FF40, in sectors of 80 m
	static void RenderShips();  // 0x2702C0
	static void FadeShips();  // 0x270550
	static void UpdateWakes(float wind, float fAngle); // 0x359BC0
	static void RenderSeaBirds();
	static void RenderTransparentWater();
	static void RenderOneFlatLargeWaterPoly(float fX, float fY, float fZ, const RslRGBA &color);
	static void RenderOneFlatHugeWaterPoly(float fX, float fY, float fZ, const RslRGBA &color);
	static void RenderOneFlatExtraHugeWaterPoly(float fX, float fY, float fZ, const RslRGBA &color);
	static void RenderOneWavySector(float fX, float fY, float fZ, const RslRGBA &color, bool bDontRender);
	static void RenderBoatWakes();
	static void RenderWakeSegment(CVector2D &vecA, CVector2D &vecB, CVector2D &vecC, CVector2D &vecD, float &fSizeA,
		float &fSizeB, float &fAlphaA, float &fAlphaB, CVuVector &heights);
	static void RenderOneFlatSmallWaterPolyBlended(float fX, float fY, float fZ, float fCamX, float fCamY,
		const RslRGBA &color, const RslRGBA &colorTrans, float fDrawDist);
	static float CalcDistanceToWater(float fX, float fY);
	static void RenderAndEmptyRenderBuffer(bool bWake);
	static void SuspendHandler(eVolatileCallbackState state);
	static float RandomFunc();
	static void DoCodeForAmbienceVolume();
};
extern RslPixelData *gpWaterPixelData;
extern class CNoise *gpWaterNoise;
extern float TEXTURE_ADDU, TEXTURE_ADDV;
extern float gfUnk486520; // 0x486520
extern RslPixelData *gpWaterWakePixelData;
extern float fWaveWindOffset;
extern RslPixelData *gpBoatWakePixelData;
void SetWaterLevel(int32 unk, CWaterLevel *water);
void unk_26FF38(); // empty in the game
