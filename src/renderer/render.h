// Drawing interface used by the weather, corona and cloud code. Numbers proven by the calls in Weather.cpp.
#pragma once
#include "vector.h"
#include "math_vu.h"
class CRGBA;

#define SCREEN_WIDTH 640.0f
#define SCREEN_HEIGHT 448.0f
enum RslRenderState {
	rslRENDERSTATETEXTURERASTER = 1,
	rslRENDERSTATETEXTUREADDRESS = 2,
	rslRENDERSTATETEXTUREPERSPECTIVE = 3,
	rslRENDERSTATEZTESTENABLE = 4,
	rslRENDERSTATESHADEMODE = 5,
	rslRENDERSTATEZWRITEENABLE = 6,
	rslRENDERSTATETEXTUREFILTER = 7,
	rslRENDERSTATESRCBLEND = 8,
	rslRENDERSTATEDESTBLEND = 9,
	rslRENDERSTATEVERTEXALPHAENABLE = 10,
	rslRENDERSTATEFOGENABLE = 11,
	rslRENDERSTATEFOGCOLOR = 12,
	rslRENDERSTATEFOGTYPE = 13,
	rslRENDERSTATE_14 = 14
};
enum {
	rslBLENDZERO = 1,
	rslBLENDONE = 2,
	rslBLENDINVSRCCOLOR = 4,
	rslBLENDSRCALPHA = 5,
	rslBLENDINVSRCALPHA = 6,
	rslBLENDDESTALPHA = 7,
	rslBLENDINVDESTALPHA = 8
};
enum { rslSHADEMODEFLAT = 1, rslSHADEMODEGOURAUD = 2 };
enum { rslFILTERNEAREST = 1, rslFILTERLINEAR = 2 };
enum { rslPRIMTYPEPOLYLINE = 2, rslPRIMTYPETRILIST, rslPRIMTYPETRISTRIP, rslPRIMTYPETRIFAN };
int32 RslRenderStateSet(RslRenderState state, void *value);
void EnableTextureMapping(int32 on); // 200788, name ours: writes state 0x10 of the renderer

#define GS_COLOUR(x) ((x) >> 1) // the GS takes 128 as full brightness
struct cVertex3D {
	float x, y, z, u, v;
	uint8 r, g, b, a; // 0x18 bytes
	void SetPos(float x_, float y_, float z_)
	{
		x = x_;
		y = y_;
		z = z_;
	}
	void SetRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
	{
		r = r_;
		g = g_;
		b = b_;
		a = a_;
	}
	void SetUV(float u_, float v_)
	{
		u = u_;
		v = v_;
	}
	// not inline: 0x4732f8 and 0x473318, names ours (muzzle flashes)
	void SetColour(struct RslRGBA colour);
	void SetPosition(float x_, float y_, float z_);
	void Set(float x, float y, float z, float u, float v, const struct RslRGBA &colour); // name ours
	void SetU(float u_) { u = u_; }
	void SetV(float v_) { v = v_; }
};
bool Draw3DBegin(cVertex3D *vertices, uint32 numVertices, RslMatrix *matrix, uint32 flags);
bool Draw3DIndexedPrimitive(uint32 type, uint16 *indices, int32 numIndices);
bool Draw3DLine(int32 vertex1, int32 vertex2);
bool Draw3DEnd();

extern cVertex3D TempVertexBuffer[];
extern uint16 TempBufferRenderIndexList[];
extern int32 TempBufferIndicesStored, TempBufferVerticesStored;

// two-dimensional vertex: 0x10 bytes, whole pixels
struct cVertex2D {
	uint16 u, v;
	uint8 r, g, b, a;
	int16 x, y; // u and v: 0x8000 is 1.0; z as CalcScreenZ gives it
#ifndef LCS_LIBRW
	int32 z;
	void SetPos(int16 x_, int16 y_)
	{
		x = x_;
		y = y_;
	}
	void SetX(int16 x_) { x = x_; }
	void SetY(int16 y_) { y = y_; }
	void SetZ(int32 z_) { z = z_; }
#else // with more pixels than the PS2 has: 1/16 of a pixel in the upper bits of z, which has 24
	uint32 z : 24, partX : 4, partY : 4;
	static bool fine; // off: whole pixels as in the original
	static bool finePos; // the same for SetPos: the radar, when there are pictures between the ticks
	static int32 Sixteenths(float f) { return (int32)(f * 16.0f + 1048576.0f) - 1048576; }
	template<class X, class Y> void SetPos(X x_, Y y_)
	{
		if (finePos) {
			const int32 i = Sixteenths(x_), k = Sixteenths(y_);
			x = i >> 4;
			partX = i & 15;
			y = k >> 4;
			partY = k & 15;
			return;
		}
		x = (int16)x_;
		y = (int16)y_;
		partX = partY = 0;
	}
	void SetX(float x_)
	{
		x = (int32)x_;
		partX = 0;
		if (fine) {
			int32 i = Sixteenths(x_);
			x = i >> 4;
			partX = i & 15;
		}
	}
	void SetY(float y_)
	{
		y = (int32)y_;
		partY = 0;
		if (fine) {
			int32 i = Sixteenths(y_);
			y = i >> 4;
			partY = i & 15;
		}
	}
	void SetZ(int32 z_) { z = z_; }
#endif
	void SetU(float u_) { u = (int32)(u_ * 32768.0f + 0.5f); }
	void SetV(float v_) { v = (int32)(v_ * 32768.0f + 0.5f); }
	void SetRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
	{
		r = r_;
		g = g_;
		b = b_;
		a = a_;
	}
};
bool Draw2DLine(cVertex2D *vertices, int32 numVertices, int32 vertex1, int32 vertex2);
// name ours; the tables call it SetSprite2DShader()
bool Draw2DPrimitive(uint32 type, cVertex2D *vertices, int32 numVertices);
// name ours
bool Draw2DIndexedPrimitive(uint32 type, cVertex2D *vertices, int32 numVertices, uint16 *indices, int32 numIndices);
float CalcScreenZ(float z);
// name ours; the tables call it Multiply4x4(CVector const&, CMatrix const&)
void RslCameraProjectPoint(float x, float y, float z, float *outx, float *outy, float *outw, float *outz);
uint32 RslCalcScreenZ(float z); // name ours
class CDraw {
public:
	static uint8 FadeRed, FadeGreen, FadeBlue, FadeValue;
	static float ms_fNearClipZ, ms_fFarClipZ, ms_fAspectRatio, ms_fFOV, ms_fLODDistance;
	static void SetFOV(float fov);
	static float CalculateAspectRatio();
	static float GetFOV() { return ms_fFOV; }
	static void SetFadeColour(uint8 r, uint8 g, uint8 b)
	{
		FadeRed = r;
		FadeGreen = g;
		FadeBlue = b;
	}
	static float GetNearClipZ() { return ms_fNearClipZ; }
	static float GetFarClipZ() { return ms_fFarClipZ; }
	static float GetAspectRatio() { return ms_fAspectRatio; }
};

RslNode *RslCameraGetNode(const RslCamera *camera);
RslMatrix *RslCameraGetViewMatrix(RslCamera *camera);
RslCamera *RslCameraSetNearClipPlane(RslCamera *camera, float clip);
RslCamera *RslCameraSetFarClipPlane(RslCamera *camera, float clip);
float RslCameraGetFarClipPlane(const RslCamera *camera);
float RslCameraGetNearClipPlane(const RslCamera *camera);
// the tables show a third parameter (bool), the PS2 callers do not pass it
RslTexture *RslTextureRead(const char *name, const char *maskName);
struct GlobalScene {
	RslCamera *camera;
};
extern GlobalScene Scene;
#define NEAR_SCREEN_Z 0xFFFFFE
inline int32
GetNearScreenZ()
{
	return 0xFFFFFE;
} // an int: the conversion to float stays in the code

class CSprite {
public:
	static float m_f2DNearScreenZ, m_f2DFarScreenZ, m_fRecipNearClipPlane;
	static int32 m_bFlushSpriteBufferSwitchZTest;
	static bool CalcScreenCoors(const CVector &in, CVector *out, float *outw, float *outh, bool farclip);
	static float CalcHorizonCoors();
	static void InitSpriteBuffer();
	static void InitSpriteBuffer2D();
	static void FlushSpriteBuffer();
	static void RenderOneXLUSprite(
		float x, float y, float z, float w, float h, uint8 r, uint8 g, uint8 b, int16 intens, float recipz, uint8 a);
	static void RenderBufferedOneXLUSprite(
		float x, float y, float z, float w, float h, uint8 r, uint8 g, uint8 b, int16 intens, float recipz, uint8 a);
	// the last parameter is new in VCS
	static void RenderOneXLUSprite_Rotate_Aspect(float x, float y, float z, float w, float h, uint8 r, uint8 g, uint8 b,
		int16 intens, float recipz, float roll, uint8 a, bool unk = true);
	// 3A12B0, new, name ours
	static void RenderOneXLUSprite_Rotate_Aspect_Clipped(float x, float y, float z, float w, float h, uint8 r, uint8 g,
		uint8 b, int16 intens, float recipz, float roll, uint8 a, bool unk = true);
	static void RenderBufferedOneXLUSprite_Rotate_Aspect(float x, float y, float z, float w, float h, uint8 r, uint8 g,
		uint8 b, int16 intens, float recipz, float roll, uint8 a);
	static void RenderOneXLUSprite_Rotate_Dimension(float x, float y, float z, float w, float h, uint8 r, uint8 g,
		uint8 b, int16 intens, float recipz, float roll, uint8 a);
	static void RenderBufferedOneXLUSprite_Rotate_Dimension(float x, float y, float z, float w, float h, uint8 r,
		uint8 g, uint8 b, int16 intens, float recipz, float roll, uint8 a);
	static void RenderBufferedOneXLUSprite_Rotate_2Colours(float x, float y, float z, float w, float h, uint8 r1,
		uint8 g1, uint8 b1, uint8 r2, uint8 g2, uint8 b2, float cx, float cy, float recipz, float rotation, uint8 a);
	static void RenderBufferedOneXLUSprite2D(
		float x, float y, float w, float h, const RslRGBA &colour, int16 intens, uint8 a);
	static void RenderBufferedOneXLUSprite2D_Rotate_Dimension(
		float x, float y, float w, float h, const RslRGBA &colour, int16 intens, float rotation, uint8 a);
	static void Set4Vertices2D(
		cVertex2D *verts, const CRect &r, const CRGBA &c0, const CRGBA &c1, const CRGBA &c2, const CRGBA &c3);
	static void Set4Vertices2D(cVertex2D *verts, float x1, float y1, float x2, float y2, float x3, float y3, float x4,
		float y4, const CRGBA &c0, const CRGBA &c1, const CRGBA &c2, const CRGBA &c3);
};
// as RWRGBALONG of Vice City; an inline function here, the original reads the parts from the last argument to the first
inline uint32
MakeColour(int32 r, int32 g, int32 b, int32 a)
{
	return a << 24 | b << 16 | g << 8 | r;
}

// before the two it calls, which are therefore not inline in it
inline void
cVertex3D::Set(float x, float y, float z, float u, float v, const RslRGBA &colour)
{
	SetUV(u, v);
	SetColour(colour);
	SetPosition(x, y, z);
}

inline void
cVertex3D::SetColour(RslRGBA colour)
{
	r = colour.r;
	g = colour.g;
	b = colour.b;
	a = colour.a;
}

inline void
cVertex3D::SetPosition(float x_, float y_, float z_)
{
	SetPos(x_, y_, z_);
} // 0x473318
void gpuFlush(); // 0x31ED18, name ours
RslCamera *RslCameraClear(RslCamera *camera, void *colour, int32 mode); // 0x100740, empty; name after RenderWare
RslCamera *RslCameraSetFogDistance(RslCamera *camera, float distance); // 0x100748, empty
RslCamera *RslCameraBeginUpdate(RslCamera *camera);
RslCamera *RslCameraEndUpdate(RslCamera *camera);
RslTexList *RslTexListSetCurrent(RslTexList *list);
RslTexture *TextureDefaultFind(const char *name);
RslTexture *RslTexListFindNamedTexture(RslTexList *list, const char *name);
void RsSetScreenOffset(int32 x, int32 y); // 100448, name ours
const RslTexList *RslTexListForAllTextures(
	const RslTexList *texList, RslTexture *(*callback)(RslTexture *, void *), void *data);
void
gpuReleaseReferences(); // 0x31EBA0, name ours: gives up those of the finished display lists to models and texture lists
RslTexture *RslTexListFindHashNamedTexture(RslTexList *texList, uint32 key);
void DrawVertices2D(
	uint32 type, uint32 flags, uint32 num, uint16 *indices, cVertex2D *vertices, int32 context, int32 inPixels);
const RslV2 *RslCameraGetViewWindow(const RslCamera *camera);
bool Draw3DPrimitive(uint32 type);
RslMaterial *RslMaterialSetColor(RslMaterial *material, const RslRGBA *color);
void SetViewOffset(const CVector &offset); // 0x100000, name ours
void SetEnvironmentVectors(); // 0x2E8248
class CBaseModelInfo;
void gpuAddReference(CBaseModelInfo *mi); // 0x31EAB0, name ours: keeps the model until the frame is drawn
void InitDrawVertBuffers();
RslCamera *RslCameraCreate();
RslCamera *RslCameraSetNode(RslCamera *camera, RslNode *node);
RslCamera *RslCameraSetViewWindow(RslCamera *camera, const RslV2 *window);
RslTexList *RslTexListGetCurrent();
bool RslEngineInit(uint32 unk);
bool RslEngineOpen(bool offscreenTextures); // 0x1449E0, the table calls it CMenuManager::DeferredApplySettings
bool RslEngineStart();
int32 RslEngineStop(); // 0x144DA8, name after RwEngineStop, returns 0
int32 RslEngineClose(); // 0x144DB0
int32 RslEngineTerm(); // 0x144DB8
RslCamera *RslCameraShowPixelData(RslCamera *camera, void *window, uint32 flags);
RslTexture *RslTextureDestroyDispList(RslTexture *texture, void *data); // 0x3506A8, empty
