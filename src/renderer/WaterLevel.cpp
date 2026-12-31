// CWaterLevel (Vice City: renderer/WaterLevel.cpp)
#include "formats.h"
#include "stl.h"
#include "waterlevel.h"
#include "camera.h"
#include "render.h"
#include "timer.h"
#include "clock.h"
#include "weather.h"
#include "timecycle.h"
#include "ZoneCull.h"
#include "general.h"
#include "particle.h"
#include "game.h"
#include "vehicle.h"
#include "modelinfo.h"
#include "entityext.h"
#include "texlist.h"
#include "occlusion.h"
#include "display.h"
#include "vumath.h"

// In the tables the parameter is a CVector by value; the code passes the address of the caller's variable without a
// copy, so in this file CVector had no copy constructor of its own. Likewise a CRGBA here is not aligned to 4 as in the
// other files. texture coordinates scale and offset. Names ours
#include "texturematrix.h"
void Draw3DPrimitive(uint32 type);
void DefinedState();
RslCamera *RslCameraGetCurrent();
RslNode *RslCameraGetNode(const RslCamera *camera);
RslMatrix *RslNodeGetLTM(RslNode *node);

// volatileram.h has the same class; with it 25 instead of 11 instructions of WaterLevelInitialise2 are in another place
#ifndef LCS_PC
extern "C" void *__builtin_new(unsigned int size);
extern "C" void __builtin_delete(void *p);
// The callback list of the streaming memory. The original is an STLport vector of base::cCallBack1; only what push_back
// needs is written here.
class cVolatileCallBackBase {
public: // name ours
	int32 m_nRefs; // 0x0
	cVolatileCallBackBase() : m_nRefs(0) {}
	virtual void Call(eVolatileCallbackState state); // 0x4 vtable
	void Release()
	{
		if (--m_nRefs == 0)
			__builtin_delete(this);
	}
};
// base::cCallBack1::Impl<void, eVolatileCallbackState>
class cVolatileCallBackImpl : public cVolatileCallBackBase {
public:
	void (*m_pFunc)(eVolatileCallbackState); // 0x8
	cVolatileCallBackImpl(void (*func)(eVolatileCallbackState)) : m_pFunc(func) {}
	virtual void Call(eVolatileCallbackState state);
};
class cVolatileCallBack {
public: // base::cCallBack1<void, eVolatileCallbackState>
	cVolatileCallBackImpl *m_pImpl;
	cVolatileCallBack(void (*func)(eVolatileCallbackState)) : m_pImpl(new cVolatileCallBackImpl(func))
	{
		if (m_pImpl)
			m_pImpl->m_nRefs++;
	}
	cVolatileCallBack(const cVolatileCallBack &other) : m_pImpl(other.m_pImpl)
	{
		if (m_pImpl)
			m_pImpl->m_nRefs++;
	}
	~cVolatileCallBack()
	{
		if (m_pImpl)
			m_pImpl->Release();
	}
	void operator()(eVolatileCallbackState state) const { m_pImpl->Call(state); }
};
struct cFalseType {};
template<class T> inline const T &
StlMax(const T &a, const T &b)
{
	return a < b ? b : a;
}
template<class T> inline void
Construct(T *p, const T &value)
{
	new (p) T(value);
}
template<class T> inline void
Destroy(T *p)
{
	p->~T();
}
template<class T> class cVector {
public:
	T *m_pStart, *m_pFinish; // 0x0, 0x4
	struct tEnd {
		uint8 alloc;
		T *data;
	} m_end; // 0x8, 0xC
	uint32 size() const { return uint32(m_pFinish - m_pStart); }
	static T *allocate(uint32 n) { return n != 0 ? (T *)_STL::node_alloc::allocate(n * sizeof(T)) : 0; }
	static void deallocate(T *p, uint32 n)
	{
		if (p)
			_STL::node_alloc::deallocate(p, n * sizeof(T));
	}
	static T *UninitializedCopy(T *first, T *last, T *result)
	{
		T *cur = result;
		for (; first != last; ++first, ++cur)
			Construct(cur, *first);
		return cur;
	}
	static T *UninitializedFill(T *first, uint32 n, const T &x)
	{
		T *cur = first;
		for (; n > 0; --n, ++cur)
			Construct(cur, x);
		return cur;
	}
	static void DestroyAux(T *first, T *last)
	{
		for (; first != last; ++first)
			Destroy(first);
	}
	static void DestroyRange(T *first, T *last) { DestroyAux(first, last); }
	void Clear()
	{
		DestroyRange(m_pStart, m_pFinish);
		deallocate(m_pStart, m_end.data - m_pStart);
	}
	void Set(T *start, T *finish, T *end)
	{
		m_pStart = start;
		m_pFinish = finish;
		m_end.data = end;
	}
	void InsertOverflow(T *position, const T &x, const cFalseType &, uint32 fillLen, bool atEnd)
	{
		const uint32 oldSize = size();
		const uint32 len = oldSize + StlMax(oldSize, fillLen);
		T *newStart = allocate(len);
		T *newFinish = newStart;
		newFinish = UninitializedCopy(m_pStart, position, newStart);
		if (fillLen == 1) {
			Construct(newFinish, x);
			++newFinish;
		} else
			newFinish = UninitializedFill(newFinish, fillLen, x);
		if (!atEnd)
			newFinish = UninitializedCopy(position, m_pFinish, newFinish);
		Clear();
		Set(newStart, newFinish, newStart + len);
	}
	void push_back(const T &x)
	{
		if (m_pFinish != m_end.data) {
			Construct(m_pFinish, x);
			++m_pFinish;
		} else
			InsertOverflow(m_pFinish, x, cFalseType(), 1, true);
	}
};
class cVolatileRam {
public:
	static cVolatileRam msInstance;
	static cVolatileRam &Instance() { return msInstance; }
	uint8 unk_0[0x130];
	int32 m_nLocked; // 0x130, name ours
	uint32 unk_134;
	cVector<cVolatileCallBack> m_callBacks; // 0x138
	// name ours
	void AddCallBack(const cVolatileCallBack &callBack)
	{
		m_callBacks.push_back(callBack);
		if (m_nLocked)
			callBack(VOLATILE_SUSPEND);
	}
};
#else
#include "volatileram.h"
#endif
WaterBlock *CWaterLevel::msWavyWaterModel = nil;
CNoise *gpWaterNoise = nil; // name ours
int32 unk_4874B0 = 0; // not used
int32 unk_4874B4 = 0; // not used
int32 unk_4874B8 = 0; // not used
int32 unk_4874BC = 0; // not used
CWaterLevel *CWaterLevel::mspInst = nil;
WaterBlock *CWaterLevel::msWaterModel[4];
int32 unk_4874C4 = 1; // not used
// The names of the third and the fourth follow from their use; "boatwake" is loaded but not used
RslPixelData *gpWaterPixelData = nil;
static RslTexture *gpWaterTex = nil;
RslPixelData *gpWaterSandPixelData = nil;
static RslTexture *gpWaterSandTex = nil;
RslPixelData *gpWaterEnvPixelData = nil;
static RslTexture *gpWaterEnvTex = nil;
RslPixelData *gpWaterWakePixelData = nil;
static RslTexture *gpWaterWakeTex = nil;
RslPixelData *gpBoatWakePixelData = nil;
static RslTexture *gpWaterBoatWakeTex = nil;
int32 unk_4874F0 = 0; // not used
uint8 CWaterLevel::msFrameToggle = 0;
int32 CWaterLevel::mRecentlyRenderedWavySector = 0;
int32 unk_4874FC = 0; // not used
CWaterGrid *CWaterLevel::mspGrid = nil;
CWaterSurface *CWaterLevel::mspSurface = nil;
int32 unk_487508 = 0; // not used
uint8 CWaterLevel::WavesCalculatedThisFrame;

float fBlendFactor = 0.05f, fBlendMinDist = -30.0f; // 0x48750C; this and the following: names ours
int32 gbRenderBoatWakes = 1;  // 0x487514
extern int32 unk_489EAC;
int32 gbMoveWaves = 1;   // 0x487518
int32 unk_48751C = 1; // not used
// 0x487520: heights of the camera between which the water near it becomes opaque
float fOpaqueWaterMinZ = 15.0f, fOpaqueWaterMaxZ = 35.0f;
float fWaterOpacityBase = 0.8f, fWaterOpacity = 0.8f; // 0x487528, the second is written only
float fWaterDrawDistLow = 1200.0f, fWaterDrawDistHigh = 4000.0f; // 0x487530
float fSmallSectorDist = 100.0f, fWavyBlendStart = 70.0f, fWavySectorDist = 120.0f; // 0x487538
float fHugeSectorDist = 500.0f;  // 0x487544
float TEXTURE_ADDU = 0.0f, TEXTURE_ADDV = 0.0f; // 0x487548
float TEXTURE_ADDU2 = 0.0f, TEXTURE_ADDV2 = 0.0f; // 0x487550, no reader found
// 0x487558, not moved any more: BoatWakes.cpp has its own
static float _TEXTURE_WAKE_ADDU = 0.0f, _TEXTURE_WAKE_ADDV = 0.0f;

#define WATER_TO_SMALL_SECTOR(x) ((x) / SMALL_SECTOR_SIZE)
#define WATER_TO_HUGE_SECTOR(x) ((x) / HUGE_SECTOR_SIZE)
#define WATER_ANGLE ((CTimer::GetTimeInMilliseconds() & 4095) * (TWOPI / 4096.0f))

void WaterLevelInitialise2();

void
SetWaterLevel(int32 unk, CWaterLevel *water) // the first argument is not used
{
	CWaterLevel::mspInst = water;
	WaterLevelInitialise2();
}

// Name ours
void
CreateWaterSurface()
{
	CWaterLevel::mspGrid = new CWaterGrid(SMALL_SECTOR_SIZE);
	CWaterLevel::mspSurface = new CWaterSurface(SMALL_SECTOR_SIZE, SMALL_SECTOR_SIZE);
}

void
WaterLevelInitialise2()
{
	CreateWaterSurface();
	CWaterLevel::DoCodeForAmbienceVolume();
#ifndef LCS_PC
	cVolatileRam::Instance().AddCallBack(cVolatileCallBack(CWaterLevel::SuspendHandler));
#else
	cVolatileRam::msInstance.AddCallback(MakeVolatileCallback(CWaterLevel::SuspendHandler));
#endif

	CTexListStore::PushCurrentTexList();
	CTexListStore::SetCurrentTexList(CTexListStore::FindTexListSlot("particle"));
	if (gpWaterTex == nil)
		gpWaterTex = RslTextureRead("waterclear256", nil);
	gpWaterPixelData = (RslPixelData *)RslTextureGetRaster(gpWaterTex);
	if (gpWaterSandTex == nil)
		gpWaterSandTex = RslTextureRead("sand", nil);
	gpWaterSandPixelData = (RslPixelData *)RslTextureGetRaster(gpWaterSandTex);
	if (gpWaterEnvTex == nil)
		gpWaterEnvTex = RslTextureRead("waterreflection2", nil);
	gpWaterEnvPixelData = (RslPixelData *)RslTextureGetRaster(gpWaterEnvTex);
	if (gpWaterWakeTex == nil)
		gpWaterWakeTex = RslTextureRead("waterwake", nil);
	gpWaterWakePixelData = (RslPixelData *)RslTextureGetRaster(gpWaterWakeTex);
	if (gpWaterBoatWakeTex == nil)
		gpWaterBoatWakeTex = RslTextureRead("boatwake", nil);
	gpBoatWakePixelData = (RslPixelData *)RslTextureGetRaster(gpWaterBoatWakeTex);
	CTexListStore::PopCurrentTexList();
	CWaterLevel::CreateWavyElement();
}

bool
CWaterLevel::GetWaterLevel(float fX, float fY, float fZ, float *pfOutLevel, bool bDontCheckZ)
{
	*pfOutLevel = 6.0f;
	if (fX < -2400.0f || fX > 1600.0f || fY < -2000.0f || fY > 2000.0f)
		return true;

	int32 x = WATER_TO_SMALL_SECTOR(fX + WATER_OFFSET + WATER_OFFSET_X);
	int32 y = WATER_TO_SMALL_SECTOR(fY + WATER_OFFSET);

	if (mspInst->aWaterFineBlockList[x][y] != NO_WATER) {
		tSurfaceVertex *vertices[4];
		float fracX = 0.0f, fracY = 0.0f;
		mspSurface->GetVertices(fX, fY, &fracX, &fracY, vertices);
		*pfOutLevel = mspInst->ms_aWaterZs[mspInst->aWaterFineBlockList[x][y]];
		float fWave = vertices[0]->z * ((1.0f - fracX) * (1.0f - fracY)) + vertices[1]->z * (fracX * (1.0f - fracY)) +
			vertices[2]->z * ((1.0f - fracX) * fracY) + vertices[3]->z * (fracX * fracY);
		*pfOutLevel += fWave;

		if (!bDontCheckZ) {
			bool bNoWater = *pfOutLevel - fZ > 50.0f;
			//! @bug never true, the two limits of y are exchanged
			if (fZ >= 2.457f && fX >= -212.0f && fX <= -110.0f && fY >= -1330.0f && fY <= -1451.0f)
				bNoWater = true;
			if (!bNoWater)
				return true;
			*pfOutLevel = 0.0f;
		} else
			return true;
	}
	return false;
}

bool
CWaterLevel::GetWaterLevelNoWaves(float fX, float fY, float fZ, float *pfOutLevel)
{
	if (mspInst == nil) {
		*pfOutLevel = 0.0f;
		return false;
	}
	int32 x = WATER_TO_SMALL_SECTOR(fX + WATER_OFFSET + WATER_OFFSET_X);
	int32 y = WATER_TO_SMALL_SECTOR(fY + WATER_OFFSET);
	//! @bug reads behind the table for ships outside of the map
	PC_ONLY(if (x < 0 || x >= MAX_SMALL_SECTORS || y < 0 || y >= MAX_SMALL_SECTORS) {
		*pfOutLevel = 6.0f;
		return true;
	})
	if (mspInst->aWaterFineBlockList[x][y] == NO_WATER)
		return false;
	*pfOutLevel = mspInst->ms_aWaterZs[mspInst->aWaterFineBlockList[x][y]];
	return true;
}

CVector
CWaterLevel::GetWaterNormal(float fX, float fY)
{
	CVector norm;
	tSurfaceVertex *vertices[4];
	float fracX = 0.0f, fracY = 0.0f;
	mspSurface->GetVertices(fX, fY, &fracX, &fracY, vertices);
	CVector n0(vertices[0]->normal.x, vertices[0]->normal.y, vertices[0]->normal.z);
	CVector n1(vertices[1]->normal.x, vertices[1]->normal.y, vertices[1]->normal.z);
	CVector n2(vertices[2]->normal.x, vertices[2]->normal.y, vertices[2]->normal.z);
	CVector n3(vertices[3]->normal.x, vertices[3]->normal.y, vertices[3]->normal.z);
	n0 *= (1.0f - fracX) * (1.0f - fracY);
	n1 *= fracX * (1.0f - fracY);
	n2 *= (1.0f - fracX) * fracY;
	n3 *= fracX * fracY;
	norm = n0 + n1 + n2 + n3;
	return norm;
}

int32
CWaterLevel::NearWater()
{
	return mRecentlyRenderedWavySector;
}

inline float
_GetWaterDrawDist()
{
	if (TheCamera.GetPosition().z < 15.0f)
		return fWaterDrawDistLow;
	if (TheCamera.GetPosition().z > 60.0f)
		return fWaterDrawDistHigh;
	return fWaterDrawDistLow + (fWaterDrawDistHigh - fWaterDrawDistLow) * (TheCamera.GetPosition().z - 15.0f) / 45.0f;
}

inline void
_GetCamBounds(bool *bUseCamStartY, bool *bUseCamEndY, bool *bUseCamStartX, bool *bUseCamEndX)
{
	if (TheCamera.GetMatrix().GetForward().z > -0.8f) {
		if (Abs(TheCamera.GetMatrix().fx) > Abs(TheCamera.GetMatrix().fy)) {
			if (TheCamera.GetMatrix().GetForward().x > 0.0f)
				*bUseCamStartX = true;
			else
				*bUseCamEndX = true;
		} else {
			if (TheCamera.GetMatrix().GetForward().y > 0.0f)
				*bUseCamStartY = true;
			else
				*bUseCamEndY = true;
		}
	}
}

inline void
BeginWaterBlock(int32 model, const CRGBA &colour)
{
	CWaterLevel::msWaterModel[model]->SetAlphaRef(colour.a);
	CWaterLevel::msWaterModel[model]->SetColour((colour.a << 24) + (colour.b << 16) + (colour.g << 8) | colour.r);
	CWaterLevel::msWaterModel[model]->Begin();
}

inline void
UpdateFlatWaterUVs(int32 first, int32 last)
{
	for (int32 m = first; m < last; m++) {
		CWaterLevel::msWaterModel[m]->BeginVertices();
		float scale = (32 << m) / SMALL_SECTOR_SIZE;
		for (int32 i = 0; i < 2; i++)
			for (int32 j = 0; j < 2; j++) {
				CWaterLevel::msWaterModel[m]->SelectVertex(i, j);
				CWaterLevel::msWaterModel[m]->SetUV(i * scale + TEXTURE_ADDU, j * scale + TEXTURE_ADDV);
			}
		CWaterLevel::msWaterModel[m]->EndVertices();
		CWaterLevel::msWaterModel[m]->End();
		CWaterLevel::msWaterModel[m]->FlipBuffers();
	}
}

// The water texture drifts with the wind; name ours
void
CWaterLevel::UpdateTextureOffsets()
{
	float windAddUV = CWeather::WindClipped * 0.0005f + 0.0006f;
	float fAngle = WATER_ANGLE;

	if (!CTimer::m_UserPause && !CTimer::m_CodePause) {
		TEXTURE_ADDU += windAddUV;
		TEXTURE_ADDV += windAddUV;
		TEXTURE_ADDU2 += windAddUV * 1.1f + Sin(fAngle) * 0.0005f;
		TEXTURE_ADDV2 -= windAddUV * 1.2f + Cos(fAngle * 1.3f) * 0.0005f;
	}
	if (gbRenderBoatWakes)
		UpdateWakes(windAddUV, fAngle);
	if (TEXTURE_ADDU2 >= 1.0f)
		TEXTURE_ADDU2 = 0.0f;
	if (TEXTURE_ADDV2 <= 0.0f)
		TEXTURE_ADDV2 = 1.0f;
	if (TEXTURE_ADDU >= 1.0f)
		TEXTURE_ADDU = 0.0f;
	if (TEXTURE_ADDV >= 1.0f)
		TEXTURE_ADDV = 0.0f;
}

void
CWaterLevel::RenderWater()
{
	CVector unused(-10000.0f, -10000.0f, -100.0f);
	float fZ = 0.0f;

	if (mRecentlyRenderedWavySector > 0)
		mRecentlyRenderedWavySector--;

	if (!CGame::CanSeeWaterFromCurrArea())
		return;

	UpdateTextureOffsets();

	uint8 red = pTimeCycle->m_fCurrentWaterRed;
	uint8 green = pTimeCycle->m_fCurrentWaterGreen;
	uint8 blue = pTimeCycle->m_fCurrentWaterBlue;
	uint32 color = red | (green << 8) | (blue << 16) | 0xFF000000;

	TempBufferIndicesStored = 0;
	TempBufferVerticesStored = 0;
	WavesCalculatedThisFrame = 0;

	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, gpWaterPixelData);
	RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)1);
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDONE);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDZERO);

	float fHugeSectorMaxRenderDist = _GetWaterDrawDist();
	float fHugeSectorMaxRenderDistSqr = SQR(fHugeSectorMaxRenderDist);

	float fCamX = TheCamera.GetPosition().x;
	float fCamY = TheCamera.GetPosition().y;

	int32 nStartX = WATER_TO_HUGE_SECTOR(fCamX - fHugeSectorMaxRenderDist + WATER_OFFSET + WATER_OFFSET_X);
	int32 nEndX = WATER_TO_HUGE_SECTOR(fCamX + fHugeSectorMaxRenderDist + WATER_OFFSET + WATER_OFFSET_X) + 1.0f;
	int32 nStartY = WATER_TO_HUGE_SECTOR(fCamY - fHugeSectorMaxRenderDist + WATER_OFFSET);
	int32 nEndY = WATER_TO_HUGE_SECTOR(fCamY + fHugeSectorMaxRenderDist + WATER_OFFSET) + 1.0f;

	nStartX = Min(Max(nStartX, 0), MAX_HUGE_SECTORS - 1);
	nEndX = Min(Max(nEndX, 0), MAX_HUGE_SECTORS - 1);
	nStartY = Min(Max(nStartY, 0), MAX_HUGE_SECTORS - 1);
	nEndY = Min(Max(nEndY, 0), MAX_HUGE_SECTORS - 1);

	CRGBA blockColour(color, color >> 8, color >> 16, color >> 24);
	blockColour.r /= 2;
	blockColour.g /= 2;
	blockColour.b /= 2;
	for (int32 i = 2; i < 4; i++)
		BeginWaterBlock(i, blockColour);

	float fCentreX, fCentreY, fDist;
	for (int32 x = nStartX; x <= nEndX; x++) {
		for (int32 y = nStartY; y <= nEndY; y++) {
			if (!(mspInst->aWaterBlockList[2 * x + 0][2 * y + 0] & NO_WATER) ||
				!(mspInst->aWaterBlockList[2 * x + 1][2 * y + 0] & NO_WATER) ||
				!(mspInst->aWaterBlockList[2 * x + 0][2 * y + 1] & NO_WATER) ||
				!(mspInst->aWaterBlockList[2 * x + 1][2 * y + 1] & NO_WATER)) {
				float fX = (x - 16) * HUGE_SECTOR_SIZE - WATER_OFFSET_X;
				float fY = (y - 16) * HUGE_SECTOR_SIZE;
				fCentreX = fX + HUGE_SECTOR_SIZE / 2;
				fCentreY = fY + HUGE_SECTOR_SIZE / 2;
				fDist = SQR(fCamX - fCentreX) + SQR(fCamY - fCentreY);

				if (fHugeSectorMaxRenderDistSqr >= fDist) {
					WavesCalculatedThisFrame = 1;

					if (!(mspInst->aWaterBlockList[2 * x + 0][2 * y + 0] & NO_WATER))
						fZ = mspInst->ms_aWaterZs[mspInst->aWaterBlockList[2 * x + 0][2 * y + 0]];
					if (!(mspInst->aWaterBlockList[2 * x + 1][2 * y + 0] & NO_WATER))
						fZ = mspInst->ms_aWaterZs[mspInst->aWaterBlockList[2 * x + 1][2 * y + 0]];
					if (!(mspInst->aWaterBlockList[2 * x + 0][2 * y + 1] & NO_WATER))
						fZ = mspInst->ms_aWaterZs[mspInst->aWaterBlockList[2 * x + 0][2 * y + 1]];
					if (!(mspInst->aWaterBlockList[2 * x + 1][2 * y + 1] & NO_WATER))
						fZ = mspInst->ms_aWaterZs[mspInst->aWaterBlockList[2 * x + 1][2 * y + 1]];

					if (fDist < SQR(fHugeSectorDist - HUGE_SECTOR_SIZE))
						continue;
					RenderOneFlatHugeWaterPoly(fX, fY, fZ, (RslRGBA &)color);
				}
			}
		}
	}

	bool bUseCamStartY = false, bUseCamEndY = false, bUseCamStartX = false, bUseCamEndX = false;
	int32 i, j;
	for (i = 0; i < 26; i++) {
		float fX = i * EXTRAHUGE_SECTOR_SIZE - WATER_OFFSET - 1280.0f;
		fCentreX = fX + EXTRAHUGE_SECTOR_SIZE / 2;
		fCentreX -= WATER_OFFSET_X;
		for (j = 0; j < 5; j++) {
			float fY = j * EXTRAHUGE_SECTOR_SIZE - WATER_OFFSET - 1280.0f;
			if (!bUseCamStartY) {
				fCentreY = fY + EXTRAHUGE_SECTOR_SIZE / 2;
				fDist = Sqrt(SQR(fCentreX - fCamX) + SQR(fCentreY - fCamY));
				if (fDist <= fHugeSectorMaxRenderDistSqr)
					RenderOneFlatExtraHugeWaterPoly(fCentreX - EXTRAHUGE_SECTOR_SIZE / 2,
						fCentreY - EXTRAHUGE_SECTOR_SIZE / 2, 0.0f, (RslRGBA &)color);
			}
			if (!bUseCamEndY) {
				fCentreY = -(fY + EXTRAHUGE_SECTOR_SIZE / 2);
				fDist = Sqrt(SQR(fCentreX - fCamX) + SQR(fCentreY - fCamY));
				if (fDist <= fHugeSectorMaxRenderDistSqr)
					RenderOneFlatExtraHugeWaterPoly(fCentreX - EXTRAHUGE_SECTOR_SIZE / 2,
						fCentreY - EXTRAHUGE_SECTOR_SIZE / 2, 0.0f, (RslRGBA &)color);
			}
		}
	}

	for (i = 5; i < 21; i++) {
		float fY = i * EXTRAHUGE_SECTOR_SIZE - WATER_OFFSET - 1280.0f;
		fCentreY = fY + EXTRAHUGE_SECTOR_SIZE / 2;
		for (j = 0; j < 5; j++) {
			float fX = j * EXTRAHUGE_SECTOR_SIZE - WATER_OFFSET - 1280.0f;
			if (!bUseCamStartX) {
				fCentreX = fX + EXTRAHUGE_SECTOR_SIZE / 2;
				fCentreX -= WATER_OFFSET_X;
				fDist = Sqrt(SQR(fCentreX - fCamX) + SQR(fCentreY - fCamY));
				if (fDist <= fHugeSectorMaxRenderDistSqr)
					RenderOneFlatExtraHugeWaterPoly(fCentreX - EXTRAHUGE_SECTOR_SIZE / 2,
						fCentreY - EXTRAHUGE_SECTOR_SIZE / 2, 0.0f, (RslRGBA &)color);
			}
			if (!bUseCamEndX) {
				float fX2 = -j * EXTRAHUGE_SECTOR_SIZE + WATER_OFFSET + 1280.0f;
				fCentreX = fX2 - EXTRAHUGE_SECTOR_SIZE / 2;
				fCentreX -= WATER_OFFSET_X;
				fDist = Sqrt(SQR(fCentreX - fCamX) + SQR(fCentreY - fCamY));
				if (fDist <= fHugeSectorMaxRenderDistSqr)
					RenderOneFlatExtraHugeWaterPoly(fCentreX - EXTRAHUGE_SECTOR_SIZE / 2,
						fCentreY - EXTRAHUGE_SECTOR_SIZE / 2, 0.0f, (RslRGBA &)color);
			}
		}
	}

	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, gpWaterPixelData);
	UpdateFlatWaterUVs(2, 4);
	RenderAndEmptyRenderBuffer(false);

	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);

	RenderDistantLife();
	DefinedState();
}

// Birds and ships far away; name ours
void
CWaterLevel::RenderDistantLife()
{
	if (WavesCalculatedThisFrame) {
		RenderSeaBirds();
		RenderShips();
		FadeShips();
	}
}

void
CWaterLevel::DoCodeForAmbienceVolume()
{
}

void
unk_26FF38()
{
} // empty in the game, called by MattRenderer

bool
CWaterLevel::IsNearMapEdge(const CVector &pos, int32 border)
{
	int32 x = pos.x / 80.0f + 30.0f;
	int32 y = pos.y / 80.0f + 25.0f;
	x = Max(0, Min(49, x));
	y = Max(0, Min(49, y));
	if (x < border || x >= 50 - border)
		return true;
	if (y < border || y >= 50 - border)
		return true;
	return false;
}

void
CWaterLevel::RenderSeaBirds()
{
	CVector cur_pos = TheCamera.GetPosition();
	int32 hours = CClock::GetHours();

	if (!CCullZones::CamNoRain() && !CCullZones::PlayerNoRain() &&
		(CWeather::NewWeatherType == WEATHER_SUNNY || CWeather::NewWeatherType == WEATHER_EXTRA_SUNNY) &&
		(hours > 6 && hours < 20)) {
		static CVector prev_pos(0.0f, 0.0f, 0.0f);
		static CVector prev_front(0.0f, 0.0f, 0.0f);
		static uint32 timecounter;

		CVector dist = prev_pos - cur_pos;
		if (Abs(dist.x) + Abs(dist.y) + Abs(dist.z) <= 1.5f) {
			if (CTimer::GetTimeInMilliseconds() - timecounter > 5000) {
				static uint32 birdgenTime = 0;
				if (CTimer::GetTimeInMilliseconds() - birdgenTime > 1000) {
					birdgenTime = CTimer::GetTimeInMilliseconds();

					CVector vecPos = cur_pos;
					float fAngle = CGeneral::GetRandomNumberInRange(90.0f, 150.0f);
					uint32 nSinCosIdx = CGeneral::GetRandomNumber() % 1024;
					float fCos = CParticle::Cos(nSinCosIdx);
					float fSin = CParticle::Sin(nSinCosIdx);

					vecPos.x += fAngle * (fCos - fSin);
					vecPos.y += fAngle * (fSin + fCos);
					vecPos.z += CGeneral::GetRandomNumberInRange(10.0f, 30.0f);

					CVector vecDir;
					vecDir.x = CGeneral::GetRandomNumberInRange(-1.0f, 1.0f);
					vecDir.y = CGeneral::GetRandomNumberInRange(-1.0f, 1.0f);
					vecDir.z = 0.0f;
					CParticle::AddParticle(PARTICLE_BIRD_FRONT, vecPos, vecDir);
				}
			}
		} else {
			prev_pos = cur_pos;
			timecounter = CTimer::GetTimeInMilliseconds();
		}
	}
}

// Ships at the edge of the map; new in VCS, name ours
void
CWaterLevel::RenderShips()
{
	CVector cur_pos = FindPlayerPed()->GetPosition();

	static CVector prev_pos(0.0f, 0.0f, 0.0f);
	static CVector prev_front(0.0f, 0.0f, 0.0f);
	static uint32 timecounter;

	CVector dist = prev_pos - cur_pos;
	if (Abs(dist.x) + Abs(dist.y) + Abs(dist.z) <= 1.5f) {
		if (CTimer::GetTimeInMilliseconds() - timecounter > 5000) {
			static uint32 shipgenTime = 0;
			if (CTimer::GetTimeInMilliseconds() - shipgenTime > 4000) {
				shipgenTime = CTimer::GetTimeInMilliseconds();

				CVector vecPos = cur_pos;
				float fDist = CGeneral::GetRandomNumberInRange(450.0f, 750.0f);
				uint32 nSinCosIdx = CGeneral::GetRandomNumber() % 1024;
				float fCos = CParticle::Cos(nSinCosIdx);
				float fSin = CParticle::Sin(nSinCosIdx);

				vecPos.x += fDist * (fCos - fSin);
				vecPos.y += fDist * (fSin + fCos);

				float fLevel;
				if (GetWaterLevelNoWaves(vecPos.x, vecPos.y, vecPos.z, &fLevel) && IsNearMapEdge(vecPos, 1)) {
					vecPos.z = fLevel + 9.5f;
					CVector vecDir;
					vecDir.x = CGeneral::GetRandomNumberInRange(-0.1f, 0.1f);
					vecDir.y = 0.0f;
					vecDir.z = 0.0f;
					int32 rotation = CGeneral::GetRandomNumber() & 7;
					CParticle::AddParticle(PARTICLE_SHIP_SIDE, vecPos, vecDir, nil, 0.0f, 0, 0, rotation);
				}
			}
		}
	} else {
		prev_pos = cur_pos;
		timecounter = CTimer::GetTimeInMilliseconds();
	}
}

// Name ours
void
CWaterLevel::FadeShips()
{
	for (CParticle *ship = mod_ParticleSystemManager.m_aParticles[PARTICLE_SHIP_SIDE].m_pParticles; ship;
		ship = ship->m_pNext) {
		uint32 time = CTimer::GetTimeInMilliseconds();
		uint32 endTime = ship->m_nTimeWhenWillBeDestroyed;
		if (time > endTime - 32000 && time < endTime - 22000) {
			int32 alpha = ship->m_nAlpha + 1;
			if (alpha > 192)
				alpha = 192;
			ship->m_nAlpha = alpha;
		}
		if (time > endTime - 10000)
			ship->m_nFadeAlphaTimer = 1;
	}
}

// names ours; colours are 0xAABBGGRR
inline void
SetColourRed(uint32 &c, uint8 v)
{
	c = c & ~0xFF | v;
}
inline void
SetColourGreen(uint32 &c, uint8 v)
{
	c = c & ~0xFF00 | v << 8;
}
inline void
SetColourBlue(uint32 &c, uint8 v)
{
	c = c & ~0xFF0000 | v << 16;
}
inline void
SetColourAlpha(uint32 &c, uint8 v)
{
	c = c & 0xFFFFFF | v << 24;
}
inline uint8
GetColourAlpha(uint32 c)
{
	return c >> 24;
}

void
CWaterLevel::RenderTransparentWater()
{
	bool bUseCamStartX, bUseCamEndX, bUseCamStartY, bUseCamEndY;
	bUseCamStartX = bUseCamEndX = false;
	bUseCamStartY = bUseCamEndY = false;

	msFrameToggle ^= 1;
	if (!CGame::CanSeeWaterFromCurrArea())
		return;

	float fWaterDrawDist = fWavySectorDist;
	float fWaterDrawDistLarge = fSmallSectorDist + (fWaterDrawDist - fWavyBlendStart);
	float fWavySectorMaxRenderDistSqr = SQR(fWaterDrawDist);

	_GetCamBounds(&bUseCamStartY, &bUseCamEndY, &bUseCamStartX, &bUseCamEndX);

	float fHeight;
	float fHugeSectorMaxRenderDist = _GetWaterDrawDist();
	float fHugeSectorMaxRenderDistSqr = SQR(fHugeSectorMaxRenderDist);

	float fDist;
	float fCX, fCY;
	float fPX, fPY;
	uint32 color = 0; // 0xAABBGGRR
	SetColourRed(color, pTimeCycle->m_fCurrentWaterRed);
	SetColourGreen(color, pTimeCycle->m_fCurrentWaterGreen);
	SetColourBlue(color, pTimeCycle->m_fCurrentWaterBlue);
	color |= 0xFF000000;
	uint32 colorTrans = 0;
	SetColourRed(colorTrans, pTimeCycle->m_fCurrentWaterRed);
	SetColourGreen(colorTrans, pTimeCycle->m_fCurrentWaterGreen);
	SetColourBlue(colorTrans, pTimeCycle->m_fCurrentWaterBlue);
	SetColourAlpha(colorTrans, pTimeCycle->m_fCurrentWaterAlpha);
	if (GetColourAlpha(colorTrans) < 200)
		SetColourAlpha(colorTrans, 200);
	if (TheCamera.GetPosition().z > fOpaqueWaterMaxZ) {
		colorTrans |= 0xFF000000;
		fWaterOpacity = 1.0f;
	} else if (TheCamera.GetPosition().z > fOpaqueWaterMinZ) {
		fHeight = TheCamera.GetPosition().z - fOpaqueWaterMinZ;
		fHeight /= fOpaqueWaterMaxZ - fOpaqueWaterMinZ;
		uint32 alpha = 255 - GetColourAlpha(colorTrans);
		alpha = (uint32)(alpha * fHeight);
		alpha += GetColourAlpha(colorTrans);
		if (alpha > 255)
			alpha = 255;
		SetColourAlpha(colorTrans, alpha);
		fWaterOpacity = fWaterOpacityBase + fHeight * (1.0f - fWaterOpacityBase);
	}

	WavesCalculatedThisFrame = 0;
	TempBufferIndicesStored = 0;
	TempBufferVerticesStored = 0;

	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, gpWaterPixelData);
	RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)1);
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);

	float fCamX = TheCamera.GetPosition().x;
	float fCamY = TheCamera.GetPosition().y;

	int32 nStartX = WATER_TO_HUGE_SECTOR(fCamX - fHugeSectorMaxRenderDist + WATER_OFFSET + WATER_OFFSET_X);
	int32 nEndX = WATER_TO_HUGE_SECTOR(fCamX + fHugeSectorMaxRenderDist + WATER_OFFSET + WATER_OFFSET_X) + 1.0f;
	int32 nStartY = WATER_TO_HUGE_SECTOR(fCamY - fHugeSectorMaxRenderDist + WATER_OFFSET);
	int32 nEndY = WATER_TO_HUGE_SECTOR(fCamY + fHugeSectorMaxRenderDist + WATER_OFFSET) + 1.0f;

	if (bUseCamStartX)
		nStartX = WATER_TO_HUGE_SECTOR(fCamX + WATER_OFFSET + WATER_OFFSET_X);
	if (bUseCamEndX)
		nEndX = WATER_TO_HUGE_SECTOR(fCamX + WATER_OFFSET + WATER_OFFSET_X);
	if (bUseCamStartY)
		nStartY = WATER_TO_HUGE_SECTOR(fCamY + WATER_OFFSET);
	if (bUseCamEndY)
		nEndY = WATER_TO_HUGE_SECTOR(fCamY + WATER_OFFSET);

	nStartX = Min(Max(nStartX, 0), MAX_HUGE_SECTORS - 1);
	nEndX = Min(Max(nEndX, 0), MAX_HUGE_SECTORS - 1);
	nStartY = Min(Max(nStartY, 0), MAX_HUGE_SECTORS - 1);
	nEndY = Min(Max(nEndY, 0), MAX_HUGE_SECTORS - 1);

	CRGBA blockColour(colorTrans, colorTrans >> 8, colorTrans >> 16, colorTrans >> 24);
	blockColour.r /= 2;
	blockColour.g /= 2;
	blockColour.b /= 2;
	BeginWaterBlock(0, blockColour);
	BeginWaterBlock(1, blockColour);

	for (int32 x = nStartX; x <= nEndX; x++) {
		for (int32 y = nStartY; y <= nEndY; y++) {
			if (!(mspInst->aWaterBlockList[2 * x + 0][2 * y + 0] & NO_WATER) ||
				!(mspInst->aWaterBlockList[2 * x + 1][2 * y + 0] & NO_WATER) ||
				!(mspInst->aWaterBlockList[2 * x + 0][2 * y + 1] & NO_WATER) ||
				!(mspInst->aWaterBlockList[2 * x + 1][2 * y + 1] & NO_WATER)) {
				fPX = (x - 16) * HUGE_SECTOR_SIZE - WATER_OFFSET_X;
				fPY = (y - 16) * HUGE_SECTOR_SIZE;
				fCX = fPX + HUGE_SECTOR_SIZE / 2;
				fCY = fPY + HUGE_SECTOR_SIZE / 2;
				fDist = SQR(fCamX - fCX) + SQR(fCamY - fCY);

				if (fDist < fHugeSectorMaxRenderDistSqr &&
					TheCamera.IsSphereVisible(CVector(fCX, fCY, 0.0f), HUGE_SECTOR_SIZE * 1.42f)) {
					if (fDist < SQR(fHugeSectorDist)) {
						for (int32 x2 = 2 * x; x2 <= 2 * x + 1; x2++) {
							for (int32 y2 = 2 * y; y2 <= 2 * y + 1; y2++) {
								CCamera &camera = TheCamera;
								if (!(mspInst->aWaterBlockList[x2][y2] & NO_WATER)) {
									fPX = (x2 - 32) * LARGE_SECTOR_SIZE - WATER_OFFSET_X;
									fPY = (y2 - 32) * LARGE_SECTOR_SIZE;
									fCX = fPX + LARGE_SECTOR_SIZE / 2;
									fCY = fPY + LARGE_SECTOR_SIZE / 2;
									fDist = SQR(fCamX - fCX) + SQR(fCamY - fCY);

									if (fDist < fHugeSectorMaxRenderDistSqr &&
										camera.IsSphereVisible(CVector(fCX, fCY, 0.0f), LARGE_SECTOR_SIZE * 1.42f)) {
										if (fDist < SQR(fWaterDrawDistLarge + 16.0f)) {
											float centreX, centreY;
											if (!(mspInst->aWaterFineBlockList[2 * x2 + 0][2 * y2 + 0] & NO_WATER)) {
												centreX = fPX + SMALL_SECTOR_SIZE / 2;
												centreY = fPY + SMALL_SECTOR_SIZE / 2;
												fDist = SQR(fCamX - centreX) + SQR(fCamY - centreY);
												if (fDist < fWavySectorMaxRenderDistSqr)
													RenderOneWavySector(fPX, fPY,
														mspInst->ms_aWaterZs[mspInst
																->aWaterFineBlockList[2 * x2 + 0][2 * y2 + 0]],
														(RslRGBA &)colorTrans, false);
												else
													RenderOneFlatSmallWaterPolyBlended(fPX, fPY,
														mspInst->ms_aWaterZs[mspInst
																->aWaterFineBlockList[2 * x2 + 0][2 * y2 + 0]],
														fCamX, fCamY, (RslRGBA &)color, (RslRGBA &)colorTrans,
														fWaterDrawDist);
											}
											if (!(mspInst->aWaterFineBlockList[2 * x2 + 1][2 * y2 + 0] & NO_WATER)) {
												centreX = fPX + SMALL_SECTOR_SIZE / 2 + LARGE_SECTOR_SIZE / 2;
												centreY = fPY + SMALL_SECTOR_SIZE / 2;
												fDist = SQR(fCamX - centreX) + SQR(fCamY - centreY);
												if (fDist < fWavySectorMaxRenderDistSqr)
													RenderOneWavySector(fPX + LARGE_SECTOR_SIZE / 2, fPY,
														mspInst->ms_aWaterZs[mspInst
																->aWaterFineBlockList[2 * x2 + 1][2 * y2 + 0]],
														(RslRGBA &)colorTrans, false);
												else
													RenderOneFlatSmallWaterPolyBlended(fPX + LARGE_SECTOR_SIZE / 2, fPY,
														mspInst->ms_aWaterZs[mspInst
																->aWaterFineBlockList[2 * x2 + 1][2 * y2 + 0]],
														fCamX, fCamY, (RslRGBA &)color, (RslRGBA &)colorTrans,
														fWaterDrawDist);
											}
											if (!(mspInst->aWaterFineBlockList[2 * x2 + 0][2 * y2 + 1] & NO_WATER)) {
												centreX = fPX + SMALL_SECTOR_SIZE / 2;
												centreY = fPY + SMALL_SECTOR_SIZE / 2 + LARGE_SECTOR_SIZE / 2;
												fDist = SQR(fCamX - centreX) + SQR(fCamY - centreY);
												if (fDist < fWavySectorMaxRenderDistSqr)
													RenderOneWavySector(fPX, fPY + LARGE_SECTOR_SIZE / 2,
														mspInst->ms_aWaterZs[mspInst
																->aWaterFineBlockList[2 * x2 + 0][2 * y2 + 1]],
														(RslRGBA &)colorTrans, false);
												else
													RenderOneFlatSmallWaterPolyBlended(fPX, fPY + LARGE_SECTOR_SIZE / 2,
														mspInst->ms_aWaterZs[mspInst
																->aWaterFineBlockList[2 * x2 + 0][2 * y2 + 1]],
														fCamX, fCamY, (RslRGBA &)color, (RslRGBA &)colorTrans,
														fWaterDrawDist);
											}
											if (!(mspInst->aWaterFineBlockList[2 * x2 + 1][2 * y2 + 1] & NO_WATER)) {
												centreX = fPX + SMALL_SECTOR_SIZE / 2 + LARGE_SECTOR_SIZE / 2;
												centreY = fPY + SMALL_SECTOR_SIZE / 2 + LARGE_SECTOR_SIZE / 2;
												fDist = SQR(fCamX - centreX) + SQR(fCamY - centreY);
												if (fDist < fWavySectorMaxRenderDistSqr)
													RenderOneWavySector(fPX + LARGE_SECTOR_SIZE / 2,
														fPY + LARGE_SECTOR_SIZE / 2,
														mspInst->ms_aWaterZs[mspInst
																->aWaterFineBlockList[2 * x2 + 1][2 * y2 + 1]],
														(RslRGBA &)colorTrans, false);
												else
													RenderOneFlatSmallWaterPolyBlended(fPX + LARGE_SECTOR_SIZE / 2,
														fPY + LARGE_SECTOR_SIZE / 2,
														mspInst->ms_aWaterZs[mspInst
																->aWaterFineBlockList[2 * x2 + 1][2 * y2 + 1]],
														fCamX, fCamY, (RslRGBA &)color, (RslRGBA &)colorTrans,
														fWaterDrawDist);
											}
										} else
											RenderOneFlatLargeWaterPoly(fPX, fPY,
												mspInst->ms_aWaterZs[mspInst->aWaterBlockList[x2][y2]],
												(RslRGBA &)color);
									}
								}
							}
						}
					}
				}
			}
		}
	}

	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, gpWaterPixelData);
	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, gpWaterPixelData);
	UpdateFlatWaterUVs(0, 2);
	if (WavesCalculatedThisFrame) {
		RslRenderStateSet(rslRENDERSTATETEXTURERASTER, gpWaterPixelData);
		SetGSRegister(0x48, 0x5C002); // TEST_2: no alpha test, depth test on
		gGSDevice.SetTextureStage((C_Texture *)gpWaterEnvPixelData, 1, 1);
		FlushGSRegisters();
		msWavyWaterModel->End();
		msWavyWaterModel->FlipBuffers();
	}
	RenderAndEmptyRenderBuffer(false);
	if (gbRenderBoatWakes)
		RenderBoatWakes();
	DefinedState();
}

inline void
RegisterWaterBlock(int32 model, float fX, float fY, float fZ)
{
	cVuMatrix mat;
	mat.SetIdentity();
	CVector pos(fX + gCurrentViewOffs.x, fY + gCurrentViewOffs.y, fZ - 0.5f + gCurrentViewOffs.z);
	pos.w = 1.0f;
	mat.SetTranslate(pos);
	CWaterLevel::msWaterModel[model]->RegisterInstance((CMatrix &)mat);
}

void
CWaterLevel::RenderOneFlatHugeWaterPoly(float fX, float fY, float fZ, const RslRGBA &color)
{
	RegisterWaterBlock(2, fX, fY, fZ);
}
void
CWaterLevel::RenderOneFlatExtraHugeWaterPoly(float fX, float fY, float fZ, const RslRGBA &color)
{
	RegisterWaterBlock(3, fX, fY, fZ);
}

void
CWaterLevel::RenderOneFlatLargeWaterPoly(float fX, float fY, float fZ, const RslRGBA &color)
{
	RegisterWaterBlock(1, fX, fY, fZ);
}

void
CWaterLevel::RenderOneFlatSmallWaterPolyBlended(float fX, float fY, float fZ, float fCamX, float fCamY,
	const RslRGBA &color, const RslRGBA &colorTrans, float fDrawDist)
{
	float fDistA = Sqrt(SQR(fX - fCamX) + SQR(fY - fCamY));
	float fDistB = Sqrt(SQR(fX - fCamX) + SQR(fY + SMALL_SECTOR_SIZE - fCamY));
	float fDistC = Sqrt(SQR(fX + SMALL_SECTOR_SIZE - fCamX) + SQR(fY + SMALL_SECTOR_SIZE - fCamY));
	float fDistD = Sqrt(SQR(fX + SMALL_SECTOR_SIZE - fCamX) + SQR(fY - fCamY));
	uint8 delta = color.a - colorTrans.a;
	uint8 alphas[4]; // not used any more: the whole model has one colour
	alphas[0] = colorTrans.a + (int32)(MinF(fBlendFactor * MaxF(fDistA - fDrawDist, fBlendMinDist), 1.0f) * delta);
	alphas[1] = colorTrans.a + (int32)(MinF(fBlendFactor * MaxF(fDistB - fDrawDist, fBlendMinDist), 1.0f) * delta);
	alphas[2] = colorTrans.a + (int32)(MinF(fBlendFactor * MaxF(fDistC - fDrawDist, fBlendMinDist), 1.0f) * delta);
	alphas[3] = colorTrans.a + (int32)(MinF(fBlendFactor * MaxF(fDistD - fDrawDist, fBlendMinDist), 1.0f) * delta);
	cVuMatrix mat;
	mat.SetIdentity();
	CVector pos(fX + gCurrentViewOffs.x, fY + gCurrentViewOffs.y, fZ - 0.5f + gCurrentViewOffs.z);
	pos.w = 1.0f;
	mat.SetTranslate(pos);
	CWaterLevel::msWaterModel[0]->RegisterInstance((CMatrix &)mat);
}

float
CWaterLevel::CalcDistanceToWater(float fX, float fY)
{
	const float fSectorMaxRenderDist = 75.0f;

	int32 nStartX = WATER_TO_SMALL_SECTOR(fX - fSectorMaxRenderDist + WATER_OFFSET_X + WATER_OFFSET) - 1.0f;
	int32 nEndX = WATER_TO_SMALL_SECTOR(fX + fSectorMaxRenderDist + WATER_OFFSET_X + WATER_OFFSET) + 1.0f;
	int32 nStartY = WATER_TO_SMALL_SECTOR(fY - fSectorMaxRenderDist + WATER_OFFSET) - 1.0f;
	int32 nEndY = WATER_TO_SMALL_SECTOR(fY + fSectorMaxRenderDist + WATER_OFFSET) + 1.0f;

	nStartX = Min(Max(nStartX, 0), MAX_SMALL_SECTORS - 1);
	nEndX = Min(Max(nEndX, 0), MAX_SMALL_SECTORS - 1);
	nStartY = Min(Max(nStartY, 0), MAX_SMALL_SECTORS - 1);
	nEndY = Min(Max(nEndY, 0), MAX_SMALL_SECTORS - 1);

	float fDistSqr = 1.0e10f;
	for (int32 x = nStartX; x <= nEndX; x++) {
		for (int32 y = nStartY; y <= nEndY; y++) {
			if (!(mspInst->aWaterFineBlockList[x][y] & NO_WATER)) {
				float fSectorX = (x - 64) * SMALL_SECTOR_SIZE;
				float fSectorY = (y - 64) * SMALL_SECTOR_SIZE;
				float distX = fSectorX + SMALL_SECTOR_SIZE - WATER_OFFSET_X - fX;
				float distY = fSectorY + SMALL_SECTOR_SIZE - fY;
				float dist = distX * distX + distY * distY;
				if (dist < fDistSqr)
					fDistSqr = dist;
			}
		}
	}
	return MinF(fSectorMaxRenderDist, MaxF(Sqrt(fDistSqr) - 23.0f, 0.0f));
}

void
CWaterLevel::RenderAndEmptyRenderBuffer(bool bWake)
{
	if (TempBufferVerticesStored) {
		if (Draw3DBegin(TempVertexBuffer, TempBufferVerticesStored, nil, 1)) {
			cTextureMatrix mat;
			if (!bWake)
				mat.Set(1.0f, TEXTURE_ADDU, 1.0f, TEXTURE_ADDV);
			else
				mat.Set(1.0f, _TEXTURE_WAKE_ADDU, 1.0f, _TEXTURE_WAKE_ADDV);
			Draw3DSetTextureMatrix(&mat);
			Draw3DIndexedPrimitive(rslPRIMTYPETRILIST, TempBufferRenderIndexList, TempBufferIndicesStored);
			Draw3DEnd();
		}
	}
	TempBufferVerticesStored = 0;
	TempBufferIndicesStored = 0;
}

void
CWaterLevel::SuspendHandler(eVolatileCallbackState state)
{
	switch (state) {
	case VOLATILE_UNK1:
	case VOLATILE_UNK2: break;
	case VOLATILE_SUSPEND:
	case VOLATILE_RESUME:
		mspGrid->Suspend();
		mspSurface->Suspend();
		break;
	}
}

float
CWaterLevel::RandomFunc()
{
	return CGeneral::GetRandomNumberInRange(-1.0f, 1.0f);
}

void
CWaterLevel::CreateWavyElement()
{
	float step = 2.0f;
	float uvStep = 1.0f / 16.0f;
	msWavyWaterModel = new WaterBlock(17, 17, 100, true);
	gpWaterNoise = new CNoise(3, 3, RandomFunc, 0.25f);

	for (int32 n = 0; n < 2; n++) {
		float y = 0.0f, v = 0.0f;
		msWavyWaterModel->BeginVertices();
		for (int32 j = 0; j < 17; j++, y += step, v += uvStep) {
			float x = 0.0f, u = 0.0f;
			for (int32 i = 0; i < 17; i++, x += step, u += uvStep) {
				msWavyWaterModel->SelectVertex(i, j);
				msWavyWaterModel->SetPosition(x, y, 0.0f);
				msWavyWaterModel->SetUV(u, v);
				msWavyWaterModel->SetNormal(0.0f, 1.0f, 0.0f);
			}
		}
		msWavyWaterModel->EndVertices();
		msWavyWaterModel->FlipBuffers();
	}
	CVuVector min(0.0f, 0.0f, -10.0f, 0.0f);
	CVuVector max(32.0f, 32.0f, 10.0f, 0.0f);
	msWavyWaterModel->SetBoundingBox((CVector &)min, (CVector &)max);

	msWaterModel[0] = new WaterBlock(2, 2, 150, false);
	msWaterModel[1] = new WaterBlock(2, 2, 200, false);
	int32 size = 32;
	msWaterModel[2] = new WaterBlock(2, 2, 150, false);
	msWaterModel[3] = new WaterBlock(2, 2, 50, false);
	for (int32 m = 0; m < 4; m++) {
		float scale = size / SMALL_SECTOR_SIZE;
		for (int32 n = 0; n < 2; n++) {
			msWaterModel[m]->BeginVertices();
			for (int32 i = 0; i < 2; i++)
				for (int32 j = 0; j < 2; j++) {
					msWaterModel[m]->SelectVertex(i, j);
					msWaterModel[m]->SetPosition(i * size, j * size, 0.0f);
					msWaterModel[m]->SetUV(i * scale, j * scale);
				}
			msWaterModel[m]->EndVertices();
			msWaterModel[m]->FlipBuffers();
		}
		CVuVector min(0.0f, 0.0f, -1.2f, 1.0f);
		CVuVector max(size, size, 1.2f, 1.0f);
		msWaterModel[m]->SetBoundingBox((CVector &)min, (CVector &)max);
		size *= 2;
	}
}

void
unk_271fe0()
{
} // 0x271FE0, empty

void
CWaterLevel::RenderOneWavySector(float fX, float fY, float fZ, const RslRGBA &color, bool bDontRender)
{
	mRecentlyRenderedWavySector = 20;
	if (!WavesCalculatedThisFrame) {
		if (gbMoveWaves)
			mspSurface->CalcWaves(CWeather::WindClipped);
		uint32 packed = (uint32 &)color;
		mspSurface->m_colour = (packed >> 24 << 24) + (packed & 0xFF0000) + (packed & 0xFF00) + (packed & 0xFF);
		WavesCalculatedThisFrame = 1;
		unk_271fe0();
		CRGBA blockColour(color.r, color.g, color.b, color.a);
		blockColour.r /= 2;
		blockColour.g /= 2;
		blockColour.b /= 2;
		msWavyWaterModel->SetColour(
			(blockColour.a << 24) + (blockColour.b << 16) + (blockColour.g << 8) | blockColour.r);
		msWavyWaterModel->SetAlphaRef(blockColour.a);
		msWavyWaterModel->Begin();
	}

	CVector pos(fX + SMALL_SECTOR_SIZE / 2, fY + SMALL_SECTOR_SIZE / 2, fZ + 2.0f);
	if (COcclusion::IsAABoxOccluded(pos, SMALL_SECTOR_SIZE, SMALL_SECTOR_SIZE, 4.0f))
		return;
	cVuMatrix mat;
	mat.SetIdentity();
	pos.x = fX + gCurrentViewOffs.x;
	pos.y = fY + gCurrentViewOffs.y;
	pos.z = fZ + gCurrentViewOffs.z;
	pos.w = 1.0f;
	mat.SetTranslate(pos);
	msWavyWaterModel->RegisterInstance((CMatrix &)mat);
	unk_489EAC = 0;
}
