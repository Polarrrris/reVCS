#include "specialfx.h"
#include "3dmarkers.h"
#include "camera.h"
#include "clock.h"
#include "coronas.h"
#include "dmaudio.h"
#include "font.h"
#include "general.h"
#include "main.h"
#include "ped.h"
#include "render.h"
#include "display.h"
#include "shadows.h"
#include "rsl.h"
#include "sprite2d.h"
#include "texlist.h"
#include "timecycle.h"
#include "timer.h"
#include "vehicle.h"
#include "world.h"

class cNavArrow {
public:
	static void Initialise();
	static void AddToScene();
};
#include "flyingdollars.h"
class CColStore {
public:
	static bool HasCollisionLoaded(const CVector &pos);
};
bool FredIsInFirstPersonCam();
void EnableTextureMapping(int32 on); // 200788, name ours: writes state 0x10 of the renderer
void ActivateDirectional();
void SetBrightMarkerColours(float brightness); // the tables show a bool
void ReSetAmbientAndDirectionalColours();
RslMaterial *RslMaterialSetColor(RslMaterial *material, const RslRGBA *color);
RslElement *RslElementDuplicate(RslElement *element, bool unk);
bool RslElementDestroy(RslElement *element);
RslElement *RslElementSetNode(RslElement *element, RslNode *node);
RslElement *ElementDefaultRenderCallBack(RslElement *element);
RslNode *RslNodeCreate();
RslMatrix *RslNodeGetLTM(RslNode *node);
bool RslNodeDestroy(RslNode *node);
RslNode *RslNodeUpdateObjects(RslNode *node);
RslElementGroup *RslElementGroupForAllElements(
	RslElementGroup *group, RslElement *(*callback)(RslElement *, void *), void *data);

#define SOUND_BULLETTRACE_1 185
#define SOUND_BULLETTRACE_2 186

cVertex3D TraceVertices[10];
cVertex3D StreakVertices[4];
uint16 StreakIndexList[12];
// clang-format off
static uint16 TraceIndexList[48] = {
	0, 5, 7, 0, 7, 2, 0, 7, 5, 0, 2, 7, 0, 4, 9, 0, 9, 5, 0, 9, 4, 0, 5, 9,
	0, 1, 6, 0, 6, 5, 0, 6, 1, 0, 5, 6, 0, 3, 8, 0, 8, 5, 0, 8, 3, 0, 5, 8
};
// clang-format on

bool CSpecialFX::bVideoCam = false;
uint8 CSpecialFX::DrunkLevel = 0; // where LCS has bLiftCam
float CSpecialFX::DrunkFOV = 0.0f;
float CSpecialFX::DrunkCos = 0.0f;
float CSpecialFX::DrunkSin = 0.0f;
uint32 CSpecialFX::DrunkStartTime = 0;
uint32 CSpecialFX::DrunkPeriod = 0;
float CSpecialFX::DrunkAmplitude = 0.0f;
uint32 CSpecialFX::SnapShotFrames = 0;
bool CSpecialFX::bSnapShotActive = false;
RslTexture *gpSmokeTrailTexture = nil;
static uint8 gVideoCamField = 0; // 3d6754, name ours: which half of the lines is drawn

void
CSpecialFX::Init()
{
	CBulletTraces::Init();
	CMuzzleFlashes::Init();

	TraceVertices[0].SetU(0.0f);
	TraceVertices[0].SetV(0.0f);
	TraceVertices[1].SetU(1.0f);
	TraceVertices[1].SetV(0.0f);
	TraceVertices[2].SetU(1.0f);
	TraceVertices[2].SetV(0.0f);
	TraceVertices[3].SetU(1.0f);
	TraceVertices[3].SetV(0.0f);
	TraceVertices[4].SetU(1.0f);
	TraceVertices[4].SetV(0.0f);
	TraceVertices[5].SetU(0.0f);
	TraceVertices[6].SetU(1.0f);
	TraceVertices[7].SetU(1.0f);
	TraceVertices[8].SetU(1.0f);
	TraceVertices[9].SetU(1.0f);

	StreakIndexList[0] = 0;
	StreakIndexList[1] = 1;
	StreakIndexList[2] = 2;
	StreakIndexList[3] = 1;
	StreakIndexList[4] = 3;
	StreakIndexList[5] = 2;
	StreakIndexList[6] = 0;
	StreakIndexList[7] = 2;
	StreakIndexList[8] = 1;
	StreakIndexList[9] = 1;
	StreakIndexList[10] = 2;
	StreakIndexList[11] = 3;

	StreakVertices[0].SetU(0.0f);
	StreakVertices[0].SetV(0.0f);
	StreakVertices[1].SetU(1.0f);
	StreakVertices[1].SetV(0.0f);
	StreakVertices[2].SetU(0.0f);
	StreakVertices[2].SetV(0.0f);
	StreakVertices[3].SetU(1.0f);
	StreakVertices[3].SetV(0.0f);
	CMotionBlurStreaks::Init();
	CBrightLights::Init();
	CShinyTexts::Init();
	CMoneyMessages::Init();
	cNavArrow::Initialise();
	CSpecialFX::bVideoCam = false;
	CSpecialFX::DrunkLevel = 0;
	CSpecialFX::SnapShotFrames = 0;
	CSpecialFX::bSnapShotActive = false;
	CTexListStore::PushCurrentTexList();
	CTexListStore::SetCurrentTexList(CTexListStore::FindTexListSlot("particle"));
	if (gpSmokeTrailTexture == nil)
		gpSmokeTrailTexture = RslTextureRead("smoketrail", nil);
	CTexListStore::PopCurrentTexList();
}

void
CSpecialFX::Shutdown()
{
	C3dMarkers::Shutdown();
	CMuzzleFlashes::Shutdown();
	if (gpSmokeTrailTexture)
		gpSmokeTrailTexture = nil;
}

void
CSpecialFX::AddWeaponStreak(int type, CPed *ped)
{
	static CMatrix matrix;

	RslElement *model = (ped ? ped : FindPlayerPed())->m_pWeaponModel;
	if (model != nil) {
		if (type == WEAPONTYPE_BASEBALLBAT) {
			matrix = CMatrix(RslNodeGetLTM(RslObjectGetParent(model)), false);
			CVector start = matrix * CVector(0.02f, 0.05f, 0.07f);
			CVector end = matrix * CVector(0.246f, 0.0325f, 0.796f);
			CMotionBlurStreaks::RegisterStreak((uint32)model, 100, 100, 100, 255, start, end);
		} else if (type == WEAPONTYPE_GOLFCLUB) {
			matrix = CMatrix(RslNodeGetLTM(RslObjectGetParent(model)), false);
			CVector start = matrix * CVector(0.02f, 0.05f, 0.07f);
			CVector end = matrix * CVector(-0.054f, 0.0325f, 0.796f);
			CMotionBlurStreaks::RegisterStreak((uint32)model, 100, 100, 100, 255, start, end);
		} else if (type == WEAPONTYPE_KATANA) {
			matrix = CMatrix(RslNodeGetLTM(RslObjectGetParent(model)), false);
			CVector start = matrix * CVector(0.02f, 0.05f, 0.07f);
			CVector end = matrix * CVector(0.096f, -0.0175f, 1.096f);
			CMotionBlurStreaks::RegisterStreak((uint32)model, 100, 100, 100, 255, start, end);
		}
	}
}

void
CSpecialFX::Update()
{
	if (gpFlyingDollars)
		gpFlyingDollars->Update();
	CMotionBlurStreaks::Update();
	CBulletTraces::Update();
	CMuzzleFlashes::Update();
}

void
CSpecialFX::Render()
{
	CMotionBlurStreaks::Render();
	CMuzzleFlashes::Render();
	CBulletTraces::Render();
	CBrightLights::Render();
	CShinyTexts::Render();
	CMoneyMessages::Render();
	DefinedState();
	cNavArrow::AddToScene();
	C3dMarkers::Render();
	if (gpFlyingDollars)
		gpFlyingDollars->Render();
}

void
CSpecialFX::Render2DFXs()
{
	if (CSpecialFX::bVideoCam) {
		gVideoCamField = gVideoCamField != 1;
		for (int32 i = 0; i < 448; i += 4) {
			gVideoCamField = gVideoCamField != 1;
			RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
			RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
			CSprite2d::Draw2DPolygon(0.0f, i + gVideoCamField, SCREEN_WIDTH, i + gVideoCamField, 0.0f,
				i + 2 + gVideoCamField, SCREEN_WIDTH, i + 2 + gVideoCamField, CRGBA(200, 200, 200, 30));
			RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
			RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
			CSprite2d::Draw2DPolygon(
				0.0f, i + 2, SCREEN_WIDTH, i + 2, 0.0f, i + 3, SCREEN_WIDTH, i + 3, CRGBA(0, 0, 0, 30));
		}
		int32 tmp = (CTimer::GetTimeInMilliseconds() & 0x7ff) * (SCREEN_HEIGHT + 40.0f) / 2048.0f;
		tmp = tmp - 40.0f;
		RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
		RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
		CSprite2d::Draw2DPolygon(
			0.0f, tmp, SCREEN_WIDTH, tmp, 0.0f, tmp + 40.0f, SCREEN_WIDTH, tmp + 40.0f, CRGBA(0, 100, 0, 60));
		for (int32 i = 0; i < 200; i++) {
			int32 posX = CGeneral::GetRandomNumber() % 640u;
			int32 posY = CGeneral::GetRandomNumber() % 448u;
			CSprite2d::DrawRect(CRect(posX, posY, posX + 10, posY + 2), CRGBA(255, 255, 255, 10), true);
		}
	}
	if (CSpecialFX::DrunkLevel != 0) {
		if (CTimer::GetTimeInMilliseconds() - DrunkStartTime > DrunkPeriod) {
			DrunkStartTime += DrunkPeriod;
			DrunkPeriod = CGeneral::GetRandomNumberInRange(0x3000 / DrunkLevel, 0x6000 / DrunkLevel);
			DrunkAmplitude = CGeneral::GetRandomNumberInRange(0.2f, DrunkLevel * 0.5f);
		}
		float angle = (CTimer::GetTimeInMilliseconds() - DrunkStartTime) * TWOPI / DrunkPeriod;
		DrunkCos = cosf(angle);
		DrunkSin = sinf(angle);
		int32 level = DrunkLevel;
		int32 base = 255 - level * 10;
		float wave = DrunkCos * level * 10.0f;
		CTimer::ms_fTimeScale = 0.7f;
		CCamera *camera = &TheCamera;
		camera->m_mblur.SetDrunkBlur(base + wave, base - wave, 255, level * 12);
		DrunkFOV = DrunkSin * DrunkAmplitude + 9.0f;
	} else
		DrunkFOV = 0.0f;
	if (CSpecialFX::bSnapShotActive) {
		if (++CSpecialFX::SnapShotFrames > 20) {
			CSpecialFX::bSnapShotActive = false;
			CTimer::ms_fTimeScale = 1.0f;
			FindPlayerPed()->ClearAttack();
		} else {
			CTimer::ms_fTimeScale = 0.0f;
			if (CSpecialFX::SnapShotFrames < 10) {
				uint32 tmp = 255 - 255 * CSpecialFX::SnapShotFrames / 10;
				RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDONE);
				RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDONE);
				CSprite2d::DrawRect(CRect(0.0f, 0.0f, 480.0f, 272.0f), CRGBA(tmp, tmp, tmp, tmp), true);
				RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
				RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
			}
		}
	}
}

// new in VCS, names ours: the player is drunk, 0 is sober
void
CSpecialFX::SetDrunkLevel(uint8 level)
{
	DrunkLevel = level;
	if (level != 0) {
		DrunkStartTime = CTimer::GetTimeInMilliseconds();
		DrunkPeriod = CGeneral::GetRandomNumberInRange(0x2000 / level, 0x4000 / level);
		DrunkAmplitude = CGeneral::GetRandomNumberInRange(0.2f, DrunkLevel * 0.5f);
	} else {
		CCamera *camera = &TheCamera;
		camera->m_mblur.SetDrunkBlur(-1, -1, -1, -1);
		CTimer::ms_fTimeScale = 1.0f;
	}
}

CBulletTrace CBulletTraces::aTraces[NUMBULLETTRACES];

void
CBulletTraces::Init()
{
	for (int32 i = 0; i < NUMBULLETTRACES; i++)
		aTraces[i].m_bInUse = false;
}

void
CBulletTraces::AddTrace(CVector *start, CVector *end, int32 weaponType, CEntity *shooter)
{
	if (shooter == FindPlayerPed() || (FindPlayerVehicle() != nil && FindPlayerVehicle() == shooter)) {
		int16 camMode = TheCamera.Cams[TheCamera.ActiveCam].Mode;
		if (camMode == CCam::MODE_M16_1STPERSON || camMode == CCam::MODE_SNIPER || camMode == CCam::MODE_CAMERA ||
			camMode == CCam::MODE_ROCKETLAUNCHER || camMode == CCam::MODE_M16_1STPERSON_RUNABOUT ||
			camMode == CCam::MODE_SNIPER_RUNABOUT || camMode == CCam::MODE_ROCKETLAUNCHER_RUNABOUT ||
			camMode == CCam::MODE_HELICANNON_1STPERSON) {
			CVector speed;
			if (FindPlayerVehicle())
				speed = FindPlayerVehicle()->m_vecMoveSpeed;
			else
				speed = FindPlayerPed()->m_vecMoveSpeed;
			if (speed.Magnitude() < 0.05f)
				return;
		}
	}

	switch (weaponType) {
	case WEAPONTYPE_COLT45:
	default: CBulletTraces::AddTrace(start, end, 0.4f, 750, 150); break;
	case WEAPONTYPE_PYTHON:
	case WEAPONTYPE_SHOTGUN:
	case WEAPONTYPE_SPAS12_SHOTGUN:
	case WEAPONTYPE_STUBBY_SHOTGUN: CBulletTraces::AddTrace(start, end, 0.7f, 1000, 200); break;
	case WEAPONTYPE_M4:
	case WEAPONTYPE_RUGER:
	case WEAPONTYPE_SNIPERRIFLE:
	case WEAPONTYPE_LASERSCOPE:
	case WEAPONTYPE_M60:
	case WEAPONTYPE_MINIGUN:
	case WEAPONTYPE_HELICANNON: CBulletTraces::AddTrace(start, end, 1.0f, 2000, 220); break;
	}
}

inline void // name ours: into the space of the camera
TransformInverse(CVector &out, const CVector &v, CMatrix &m)
{
	out.x = DotProduct(m.GetRight(), v);
	out.y = DotProduct(m.GetUp(), v);
	out.z = DotProduct(m.GetForward(), v);
}

void
CBulletTraces::AddTrace(CVector *start, CVector *end, float thickness, uint32 lifeTime, uint8 visibility)
{
	int32 i;
	int32 enabledCount = 0;
	for (i = 0; i < NUMBULLETTRACES; i++)
		if (aTraces[i].m_bInUse)
			enabledCount++;
	if (enabledCount >= 10)
		lifeTime = lifeTime * 0.25f;
	else if (enabledCount >= 5)
		lifeTime = lifeTime * 0.5f;

	for (i = 0; i < NUMBULLETTRACES && aTraces[i].m_bInUse; i++)
		;
	if (i < NUMBULLETTRACES) {
		aTraces[i].m_vecStartPos = *start;
		aTraces[i].m_vecEndPos = *end;
		aTraces[i].m_bInUse = true;
		aTraces[i].m_nCreationTime = CTimer::GetTimeInMilliseconds();
		aTraces[i].m_fVisibility = visibility;
		aTraces[i].m_fThickness = thickness / 60.0f;
		aTraces[i].m_nLifeTime = lifeTime / 10;
	}

	CVector startCam, endCam, pass;
	TransformInverse(startCam, *start - TheCamera.GetPosition(), TheCamera);
	TransformInverse(endCam, *end - TheCamera.GetPosition(), TheCamera);
	if (startCam.z * endCam.z < 0.0f) { // one end is behind us, the other before us
		float f = Abs(startCam.z) / (Abs(startCam.z) + Abs(endCam.z));
		pass = startCam + f * (endCam - startCam);
		float dist = pass.Magnitude2D();
		if (dist < 2.0f) {
			if (pass.x < 0.0f)
				DMAudio.PlayFrontEndSound(SOUND_BULLETTRACE_2, (1.0f - dist * 0.5f) * 127.0f);
			else
				DMAudio.PlayFrontEndSound(SOUND_BULLETTRACE_1, (1.0f - dist * 0.5f) * 127.0f);
		}
	}
}

void
CBulletTraces::Render()
{
	CVector unused1, unused2; // the original has room for two vectors that it does not use
	for (int32 i = 0; i < NUMBULLETTRACES; i++) {
		if (!aTraces[i].m_bInUse)
			continue;
		RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)false);
		RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
		RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
		RslRenderStateSet(rslRENDERSTATETEXTURERASTER, nil);
		EnableTextureMapping(0);

		uint32 timeAlive = CTimer::GetTimeInMilliseconds() - aTraces[i].m_nCreationTime;
		float traceThickness = timeAlive * aTraces[i].m_fThickness / aTraces[i].m_nLifeTime;

		CVector dir = aTraces[i].m_vecEndPos - aTraces[i].m_vecStartPos;
		dir.Normalise();
		dir *= traceThickness;
		CVector offset(dir.y, -dir.x, 0.0f);

		uint8 nAlphaValue = aTraces[i].m_fVisibility * (aTraces[i].m_nLifeTime - timeAlive) / aTraces[i].m_nLifeTime;

		CVector start = aTraces[i].m_vecStartPos;
		CVector end = aTraces[i].m_vecEndPos;
		float startDist = DotProduct(start - TheCamera.GetPosition(), TheCamera.GetForward());
		float endDist = DotProduct(end - TheCamera.GetPosition(), TheCamera.GetForward());
		float startProj = startDist - 0.7f;
		float endProj = endDist - 0.7f;
		if (startProj >= 0.0f || endProj >= 0.0f) { // not behind us
			if (startProj < 0.0f)
				start = (Abs(endProj) * start + Abs(startProj) * end) * (1.0f / (Abs(startProj) + Abs(endProj)));
			else if (endProj < 0.0f)
				end = (Abs(endProj) * start + Abs(startProj) * end) * (1.0f / (Abs(startProj) + Abs(endProj)));

			// three parts
			CVector start2 = (7.0f * start + end) / 8.0f;
			CVector end2 = (start + 7.0f * end) / 8.0f;

			TraceVertices[5].SetV(10.0f);
			TraceVertices[6].SetV(10.0f);
			TraceVertices[7].SetV(10.0f);
			TraceVertices[8].SetV(10.0f);
			TraceVertices[9].SetV(10.0f);

			TraceVertices[0].SetRGBA(255, 152, 34, nAlphaValue);
			TraceVertices[1].SetRGBA(255, 152, 34, nAlphaValue);
			TraceVertices[2].SetRGBA(255, 152, 34, nAlphaValue);
			TraceVertices[3].SetRGBA(255, 152, 34, nAlphaValue);
			TraceVertices[4].SetRGBA(255, 152, 34, nAlphaValue);
			TraceVertices[5].SetRGBA(255, 152, 34, nAlphaValue);
			TraceVertices[6].SetRGBA(255, 152, 34, nAlphaValue);
			TraceVertices[7].SetRGBA(255, 152, 34, nAlphaValue);
			TraceVertices[8].SetRGBA(255, 152, 34, nAlphaValue);
			TraceVertices[9].SetRGBA(255, 152, 34, nAlphaValue);

#define SET_TRACE(a, b) \
	TraceVertices[0].SetPos(a.x, a.y, a.z); \
	TraceVertices[1].SetPos(a.x, a.y, a.z + traceThickness); \
	TraceVertices[2].SetPos(a.x + offset.x, a.y + offset.y, a.z); \
	TraceVertices[3].SetPos(a.x, a.y, a.z - traceThickness); \
	TraceVertices[4].SetPos(a.x - offset.x, a.y - offset.x, a.z); \
	TraceVertices[5].SetPos(b.x, b.y, b.z); \
	TraceVertices[6].SetPos(b.x, b.y, b.z + traceThickness); \
	TraceVertices[7].SetPos(b.x + offset.x, b.y + offset.y, b.z); \
	TraceVertices[8].SetPos(b.x, b.y, b.z - traceThickness); \
	TraceVertices[9].SetPos(b.x - offset.x, b.y - offset.x, b.z);

			SET_TRACE(start2, end2)
			if (Draw3DBegin(TraceVertices, 10, nil, 1)) {
				Draw3DIndexedPrimitive(rslPRIMTYPETRILIST, TraceIndexList, 48);
				Draw3DEnd();
			}

			TraceVertices[5].SetV(2.0f);
			TraceVertices[6].SetV(2.0f);
			TraceVertices[7].SetV(2.0f);
			TraceVertices[8].SetV(2.0f);
			TraceVertices[9].SetV(2.0f);
			TraceVertices[0].SetRGBA(255, 152, 34, 0);
			TraceVertices[1].SetRGBA(255, 152, 34, 0);
			TraceVertices[2].SetRGBA(255, 152, 34, 0);
			TraceVertices[3].SetRGBA(255, 152, 34, 0);
			TraceVertices[4].SetRGBA(255, 152, 34, 0);
			SET_TRACE(start, start2)
			if (Draw3DBegin(TraceVertices, 10, nil, 1)) {
				Draw3DIndexedPrimitive(rslPRIMTYPETRILIST, TraceIndexList, 48);
				Draw3DEnd();
			}

			SET_TRACE(end, end2)
			if (Draw3DBegin(TraceVertices, 10, nil, 1)) {
				Draw3DIndexedPrimitive(rslPRIMTYPETRILIST, TraceIndexList, 48);
				Draw3DEnd();
			}
		}
	}
	EnableTextureMapping(1);
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)true);
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
}

void
CBulletTraces::Update()
{
	for (int32 i = 0; i < NUMBULLETTRACES; i++)
		if (aTraces[i].m_bInUse)
			aTraces[i].Update();
}

void
CBulletTrace::Update()
{
	CVector unused; // the original has room for a local variable that it does not use
	if (CTimer::GetTimeInMilliseconds() - m_nCreationTime >= m_nLifeTime)
		m_bInUse = false;
}

CMuzzleFlash CMuzzleFlashes::aFlashes[NUMMUZZLEFLASHES]; // 4de650, names of the class and its members ours
uint8 CMuzzleFlashes::NumFlashes = 0; // 481cc0
RslTexture *CMuzzleFlashes::pFlashTexture = nil;
RslRaster *CMuzzleFlashes::pFlashRaster = nil;
RslTexture *CMuzzleFlashes::pBackTexture = nil;
RslRaster *CMuzzleFlashes::pBackRaster = nil;

void
CMuzzleFlashes::Init()
{
	int32 slot = CTexListStore::FindTexListSlot("particle");
	CTexListStore::PushCurrentTexList();
	CTexListStore::SetCurrentTexList(slot);
	pFlashTexture = RslTextureRead("muzzleflash", nil);
	pFlashRaster = RslTextureGetRaster(pFlashTexture);
	pBackTexture = RslTextureRead("muzzleflashback", nil);
	pBackRaster = RslTextureGetRaster(pBackTexture);
	CTexListStore::PopCurrentTexList();
}

void
CMuzzleFlashes::Shutdown()
{
	pFlashTexture = nil;
	pBackTexture = nil;
}

void
CMuzzleFlashes::Add(CVector pos, CVector dir, uint8 type)
{
	if (NumFlashes < NUMMUZZLEFLASHES) {
		aFlashes[NumFlashes].m_vecPos = pos;
		aFlashes[NumFlashes].m_vecDir = dir;
		aFlashes[NumFlashes].m_nType = type;
		NumFlashes++;
	}
}

void
CMuzzleFlashes::Update()
{
}

void
CMuzzleFlashes::Render()
{
	RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)false);
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDONE);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDONE);
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)false);
	gGSDevice.SetTextureScale(1.0f, 1.0f);
	for (int32 i = 0; i < NumFlashes; i++) {
		switch (aFlashes[i].m_nType) {
		case MUZZLEFLASH_SMALL: RenderFlash(i, 0.25f, 1.3f); break;
		case MUZZLEFLASH_MEDIUM: RenderFlash(i, 0.2f, 0.8f); break;
		case MUZZLEFLASH_LARGE: RenderFlash(i, 0.3f, 0.8f); break;
		case MUZZLEFLASH_HUGE: RenderFlash(i, 0.5f, 2.0f); break;
		}
	}
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)true);
	NumFlashes = 0;
}

static inline void
SetVertex(cVertex3D &vert, float x, float y, float z, float u, float v, const RslRGBA &colour)
{
	vert.SetUV(u, v);
	vert.SetColour(colour);
	vert.SetPosition(x, y, z);
}

// two crossed quads along the barrel and one across it
void
CMuzzleFlashes::RenderFlash(int32 i, float width, float length)
{
	RslRGBA colour;
	width *= CGeneral::GetRandomNumberInRange(1.0f, 1.2f);
	length *= CGeneral::GetRandomNumberInRange(1.0f, 1.2f);
	uint16 indices[12] = { 0, 1, 3, 0, 3, 2, 4, 5, 7, 4, 7, 6 };
	const CMuzzleFlash &flash = aFlashes[i];
	colour.r = 255;
	colour.g = 255;
	colour.b = 255;
	colour.a = 255;
	CVector up(0.0f, 0.0f, 1.0f);
	CVector right = CrossProduct(flash.m_vecDir, up);
	up = CrossProduct(flash.m_vecDir, right);
	right *= width;
	up *= width;
	CVector dir = flash.m_vecDir * length;
	CVector vertPos;
	CVector pos = flash.m_vecPos;
	if (CGeneral::GetRandomOneInTwo())
		up = -up;
	if (CGeneral::GetRandomOneInTwo())
		right = -right;

	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, pFlashRaster);
	cVertex3D verts[8];
#define SET_FLASH(vert, u, v, p) \
	{ \
		vertPos = p; \
		SetVertex(vert, vertPos.x, vertPos.y, vertPos.z, u, v, colour); \
	}
	SET_FLASH(verts[0], 1.0f, 1.0f, pos - dir + up)
	SET_FLASH(verts[1], 1.0f, 0.0f, pos - dir - up)
	SET_FLASH(verts[2], 0.0f, 1.0f, pos + up)
	SET_FLASH(verts[3], 0.0f, 0.0f, pos - up)
	SET_FLASH(verts[4], 1.0f, 1.0f, pos - dir + right)
	SET_FLASH(verts[5], 1.0f, 0.0f, pos - dir - right)
	SET_FLASH(verts[6], 0.0f, 1.0f, pos + right)
	SET_FLASH(verts[7], 0.0f, 0.0f, pos - right)
	Draw3DBegin(verts, 8, nil, 1);
	Draw3DIndexedPrimitive(rslPRIMTYPETRILIST, indices, 12);
	Draw3DEnd();

	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, pBackRaster);
	cVertex3D backVerts[4];
	pos -= dir * 0.25f;
	SET_FLASH(backVerts[0], 1.0f, 1.0f, pos + right + up)
	SET_FLASH(backVerts[1], 1.0f, 0.0f, pos + right - up)
	SET_FLASH(backVerts[2], 0.0f, 1.0f, pos - right + up)
	SET_FLASH(backVerts[3], 0.0f, 0.0f, pos - right - up)
	Draw3DBegin(backVerts, 4, nil, 1);
	Draw3DIndexedPrimitive(rslPRIMTYPETRILIST, indices, 6);
	Draw3DEnd();
}

CRegisteredMotionBlurStreak CMotionBlurStreaks::aStreaks[NUMMBLURSTREAKS];

void
CMotionBlurStreaks::Init()
{
	for (int32 i = 0; i < NUMMBLURSTREAKS; i++)
		aStreaks[i].m_id = 0;
}

void
CMotionBlurStreaks::Update()
{
	for (int32 i = 0; i < NUMMBLURSTREAKS; i++)
		if (aStreaks[i].m_id != 0)
			aStreaks[i].Update();
}

void
CMotionBlurStreaks::Render()
{
	bool setRenderStates = false;
	for (int32 i = 0; i < NUMMBLURSTREAKS; i++)
		if (aStreaks[i].m_id != 0) {
			if (!setRenderStates) {
				RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)false);
				setRenderStates = true;
				RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)true);
				RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)true);
				RslRenderStateSet(rslRENDERSTATEFOGCOLOR,
					(void *)MakeColour(pTimeCycle->m_nCurrentFogColourRed, pTimeCycle->m_nCurrentFogColourGreen,
						pTimeCycle->m_nCurrentFogColourBlue, 255));
				RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
				RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
				RslRenderStateSet(rslRENDERSTATETEXTURERASTER, nil);
				EnableTextureMapping(0);
			}
			aStreaks[i].Render();
		}
	if (setRenderStates) {
		RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)true);
		RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)false);
		RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)false);
		EnableTextureMapping(1);
	}
}

void
CMotionBlurStreaks::RegisterStreak(uint32 id, uint8 r, uint8 g, uint8 b, uint8 a, CVector p1, CVector p2)
{
	int32 i;

	for (i = 0; i < NUMMBLURSTREAKS; i++) {
		if (aStreaks[i].m_id == id) {
			// found a streak from last frame
			aStreaks[i].m_red = r;
			aStreaks[i].m_green = g;
			aStreaks[i].m_blue = b;
			aStreaks[i].m_pos1[0] = p1;
			aStreaks[i].m_pos2[0] = p2;
			aStreaks[i].m_isValid[0] = true;
			return;
		}
	}

	for (i = 0; i < NUMMBLURSTREAKS; i++) {
		if (aStreaks[i].m_id == 0) {
			aStreaks[i].m_id = id;
			aStreaks[i].m_red = r;
			aStreaks[i].m_green = g;
			aStreaks[i].m_blue = b;
			aStreaks[i].m_pos1[0] = p1;
			aStreaks[i].m_pos2[0] = p2;
			aStreaks[i].m_isValid[0] = true;
			for (int32 j = 1; j < 3; j++)
				aStreaks[i].m_isValid[j] = false;
			return;
		}
	}
}

void
CRegisteredMotionBlurStreak::Update()
{
	bool wasUpdated;
	bool lastWasUpdated = false;
	for (int32 i = 2; i > 0; i--) {
		m_pos1[i] = m_pos1[i - 1];
		m_pos2[i] = m_pos2[i - 1];
		m_isValid[i] = m_isValid[i - 1];
		wasUpdated = false;
		if (lastWasUpdated || m_isValid[i])
			wasUpdated = true;
		lastWasUpdated = wasUpdated;
	}
	m_isValid[0] = false;
	if (!wasUpdated)
		m_id = 0;
}

void
CRegisteredMotionBlurStreak::Render()
{
	for (int32 i = 0; i < 2; i++)
		if (m_isValid[i] && m_isValid[i + 1]) {
			uint8 a1 = 85 * (3 - i) / 3;
			uint8 a2 = 85 * (2 - i) / 3;
			StreakVertices[0].SetRGBA(m_red, m_green, m_blue, a1);
			StreakVertices[1].SetRGBA(m_red, m_green, m_blue, a1);
			StreakVertices[2].SetRGBA(m_red, m_green, m_blue, a2);
			StreakVertices[3].SetRGBA(m_red, m_green, m_blue, a2);
			StreakVertices[0].SetPos(m_pos1[i].x, m_pos1[i].y, m_pos1[i].z);
			StreakVertices[1].SetPos(m_pos2[i].x, m_pos2[i].y, m_pos2[i].z);
			StreakVertices[2].SetPos(m_pos1[i + 1].x, m_pos1[i + 1].y, m_pos1[i + 1].z);
			StreakVertices[3].SetPos(m_pos2[i + 1].x, m_pos2[i + 1].y, m_pos2[i + 1].z);
			if (Draw3DBegin(StreakVertices, 4, nil, 1)) {
				REPLAY(ReplayKey((uintptr)&m_pos1[i]);)
				Draw3DIndexedPrimitive(rslPRIMTYPETRILIST, StreakIndexList, 12);
				REPLAY(ReplayKey(0);)
				Draw3DEnd();
			}
		}
}

#define BRIGHTLIGHTS_MAX_DIST 60.0f
#define BRIGHTLIGHTS_FADE_DIST 45.0f
#define CARLIGHTS_MAX_DIST 30.0f
#define CARLIGHTS_FADE_DIST 15.0f
#define TEMPBUFFERVERTSIZE 512
#define TEMPBUFFERINDEXSIZE 1024

int32 CBrightLights::NumBrightLights;
CBrightLight CBrightLights::aBrightLights[NUMBRIGHTLIGHTS];

static float TrafficLightsSide[6] = { -0.09f, 0.09f, 0.162f, 0.09f, -0.09f, -0.162f };
static float TrafficLightsUp[6] = { 0.162f, 0.162f, 0.0f, -0.162f, -0.162f, 0.0f };
static uint16 TrafficLightIndices[4 * 3] = { 0, 1, 5, 1, 2, 3, 1, 3, 4, 1, 4, 5 };
static float LongCarHeadLightsSide[8] = { -0.2f, 0.2f, -0.2f, 0.2f, -0.2f, 0.2f, -0.2f, 0.2f };
static float LongCarHeadLightsFront[8] = { 0.1f, 0.1f, -0.1f, -0.1f, 0.1f, 0.1f, -0.1f, -0.1f };
static float LongCarHeadLightsUp[8] = { 0.1f, 0.1f, 0.1f, 0.1f, -0.1f, -0.1f, -0.1f, -0.1f };
static float SmallCarHeadLightsSide[8] = { -0.08f, 0.08f, -0.08f, 0.08f, -0.08f, 0.08f, -0.08f, 0.08f };
static float SmallCarHeadLightsFront[8] = { 0.08f, 0.08f, -0.08f, -0.08f, 0.08f, 0.08f, -0.08f, -0.08f };
static float SmallCarHeadLightsUp[8] = { 0.08f, 0.08f, 0.08f, 0.08f, -0.08f, -0.08f, -0.08f, -0.08f };
static float BigCarHeadLightsSide[8] = { -0.15f, 0.15f, -0.15f, 0.15f, -0.15f, 0.15f, -0.15f, 0.15f };
static float BigCarHeadLightsFront[8] = { 0.15f, 0.15f, -0.15f, -0.15f, 0.15f, 0.15f, -0.15f, -0.15f };
static float BigCarHeadLightsUp[8] = { 0.15f, 0.15f, 0.15f, 0.15f, -0.15f, -0.15f, -0.15f, -0.15f };
static float TallCarHeadLightsSide[8] = { -0.08f, 0.08f, -0.08f, 0.08f, -0.08f, 0.08f, -0.08f, 0.08f };
static float TallCarHeadLightsFront[8] = { 0.08f, 0.08f, -0.08f, -0.08f, 0.08f, 0.08f, -0.08f, -0.08f };
static float TallCarHeadLightsUp[8] = { 0.2f, 0.2f, 0.2f, 0.2f, -0.2f, -0.2f, -0.2f, -0.2f };
// clang-format off
static uint16 CubeIndices[12 * 3] = {
	0, 2, 1, 1, 2, 3, 3, 5, 1, 3, 7, 5,
	2, 7, 3, 2, 6, 7, 4, 0, 1, 4, 1, 5,
	6, 0, 4, 6, 2, 0, 6, 5, 7, 6, 4, 5
};
// clang-format on
static float SirenLightsSide[6] = { -0.04f, 0.04f, 0.06f, 0.04f, -0.04f, -0.06f };
static float SirenLightsUp[6] = { 0.06f, 0.06f, 0.0f, -0.06f, -0.06f, 0.0f };

void
CBrightLights::Init()
{
	NumBrightLights = 0;
}

void
CBrightLights::Render()
{
	int32 i, j;

	if (NumBrightLights == 0)
		return;

	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)true);
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)true);
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, nil);
	EnableTextureMapping(0);

	TempBufferIndicesStored = 0;
	TempBufferVerticesStored = 0;

	for (i = 0; i < NumBrightLights; i++) {
		if (TempBufferIndicesStored > TEMPBUFFERINDEXSIZE - 40 || TempBufferVerticesStored > TEMPBUFFERVERTSIZE - 40)
			RenderOutGeometryBuffer();

		uint8 r, g, b, a;
		float flicker = (CGeneral::GetRandomNumber() & 0xFF) * 0.2f;
		switch (aBrightLights[i].m_type) {
		case BRIGHTLIGHT_TRAFFIC_RED:
			r = 255;
			g = 0;
			b = 0;
			break;
		case BRIGHTLIGHT_TRAFFIC_GREEN:
			r = 0;
			g = 255;
			b = 0;
			break;
		case BRIGHTLIGHT_TRAFFIC_YELLOW:
			r = 255;
			g = 128;
			b = 0;
			break;
		case BRIGHTLIGHT_FRONT_LONG:
		case BRIGHTLIGHT_FRONT_SMALL:
		case BRIGHTLIGHT_FRONT_BIG:
		case BRIGHTLIGHT_FRONT_TALL: r = g = b = 255; break;
		case BRIGHTLIGHT_REAR_LONG:
		case BRIGHTLIGHT_REAR_SMALL:
		case BRIGHTLIGHT_REAR_BIG:
		case BRIGHTLIGHT_REAR_TALL:
			r = 255;
			g = flicker;
			b = flicker;
			break;
		case BRIGHTLIGHT_SIREN:
			r = aBrightLights[i].m_red;
			g = aBrightLights[i].m_green;
			b = aBrightLights[i].m_blue;
			break;
		}

		if (aBrightLights[i].m_camDist < BRIGHTLIGHTS_FADE_DIST)
			a = 255;
		else
			a = 255 *
				(1.0f -
					(aBrightLights[i].m_camDist - BRIGHTLIGHTS_FADE_DIST) /
						(BRIGHTLIGHTS_MAX_DIST - BRIGHTLIGHTS_FADE_DIST));
		// fade car lights down to 31 as they come near
		if (aBrightLights[i].m_type >= BRIGHTLIGHT_FRONT_LONG && aBrightLights[i].m_type <= BRIGHTLIGHT_REAR_TALL) {
			if (aBrightLights[i].m_camDist < CARLIGHTS_FADE_DIST)
				a = 31;
			else if (aBrightLights[i].m_camDist < CARLIGHTS_MAX_DIST)
				a = 31 +
					(255 - 31) *
						((aBrightLights[i].m_camDist - CARLIGHTS_FADE_DIST) /
							(CARLIGHTS_MAX_DIST - CARLIGHTS_FADE_DIST));
		}

		switch (aBrightLights[i].m_type) {
		case BRIGHTLIGHT_TRAFFIC_GREEN:
		case BRIGHTLIGHT_TRAFFIC_YELLOW:
		case BRIGHTLIGHT_TRAFFIC_RED:
			for (j = 0; j < 6; j++) {
				TempVertexBuffer[TempBufferVerticesStored + j].SetRGBA(r, g, b, a);
				TempVertexBuffer[TempBufferVerticesStored + j].SetPos(aBrightLights[i].m_pos.x +
						TrafficLightsUp[j] * aBrightLights[i].m_up.x + TrafficLightsSide[j] * aBrightLights[i].m_side.x,
					aBrightLights[i].m_pos.y + TrafficLightsUp[j] * aBrightLights[i].m_up.y +
						TrafficLightsSide[j] * aBrightLights[i].m_side.y,
					aBrightLights[i].m_pos.z + TrafficLightsUp[j] * aBrightLights[i].m_up.z +
						TrafficLightsSide[j] * aBrightLights[i].m_side.z);
				TempVertexBuffer[TempBufferVerticesStored + j].SetU(0.0f);
				TempVertexBuffer[TempBufferVerticesStored + j].SetV(0.0f);
			}
			for (int32 j = 0; j < 4 * 3; j++)
				TempBufferRenderIndexList[TempBufferIndicesStored + j] =
					TempBufferVerticesStored + TrafficLightIndices[j];
			TempBufferIndicesStored += 4 * 3;
			TempBufferVerticesStored += 6;
			break;

		case BRIGHTLIGHT_FRONT_LONG:
		case BRIGHTLIGHT_REAR_LONG:
			for (j = 0; j < 8; j++) {
				TempVertexBuffer[TempBufferVerticesStored + j].SetRGBA(r, g, b, a);
				TempVertexBuffer[TempBufferVerticesStored + j].SetPos(aBrightLights[i].m_pos.x +
						LongCarHeadLightsUp[j] * aBrightLights[i].m_up.x +
						LongCarHeadLightsSide[j] * aBrightLights[i].m_side.x +
						LongCarHeadLightsFront[j] * aBrightLights[i].m_front.x,
					aBrightLights[i].m_pos.y + LongCarHeadLightsUp[j] * aBrightLights[i].m_up.y +
						LongCarHeadLightsSide[j] * aBrightLights[i].m_side.y +
						LongCarHeadLightsFront[j] * aBrightLights[i].m_front.y,
					aBrightLights[i].m_pos.z + LongCarHeadLightsUp[j] * aBrightLights[i].m_up.z +
						LongCarHeadLightsSide[j] * aBrightLights[i].m_side.z +
						LongCarHeadLightsFront[j] * aBrightLights[i].m_front.z);
				TempVertexBuffer[TempBufferVerticesStored + j].SetU(0.0f);
				TempVertexBuffer[TempBufferVerticesStored + j].SetV(0.0f);
			}
			for (int32 j = 0; j < 12 * 3; j++)
				TempBufferRenderIndexList[TempBufferIndicesStored + j] = TempBufferVerticesStored + CubeIndices[j];
			TempBufferIndicesStored += 12 * 3;
			TempBufferVerticesStored += 8;
			break;

		case BRIGHTLIGHT_FRONT_SMALL:
		case BRIGHTLIGHT_REAR_SMALL:
			for (j = 0; j < 8; j++) {
				TempVertexBuffer[TempBufferVerticesStored + j].SetRGBA(r, g, b, a);
				TempVertexBuffer[TempBufferVerticesStored + j].SetPos(aBrightLights[i].m_pos.x +
						SmallCarHeadLightsUp[j] * aBrightLights[i].m_up.x +
						SmallCarHeadLightsSide[j] * aBrightLights[i].m_side.x +
						SmallCarHeadLightsFront[j] * aBrightLights[i].m_front.x,
					aBrightLights[i].m_pos.y + SmallCarHeadLightsUp[j] * aBrightLights[i].m_up.y +
						SmallCarHeadLightsSide[j] * aBrightLights[i].m_side.y +
						SmallCarHeadLightsFront[j] * aBrightLights[i].m_front.y,
					aBrightLights[i].m_pos.z + SmallCarHeadLightsUp[j] * aBrightLights[i].m_up.z +
						SmallCarHeadLightsSide[j] * aBrightLights[i].m_side.z +
						SmallCarHeadLightsFront[j] * aBrightLights[i].m_front.z);
				TempVertexBuffer[TempBufferVerticesStored + j].SetU(0.0f);
				TempVertexBuffer[TempBufferVerticesStored + j].SetV(0.0f);
			}
			for (int32 j = 0; j < 12 * 3; j++)
				TempBufferRenderIndexList[TempBufferIndicesStored + j] = TempBufferVerticesStored + CubeIndices[j];
			TempBufferIndicesStored += 12 * 3;
			TempBufferVerticesStored += 8;
			break;

		case BRIGHTLIGHT_FRONT_BIG:
		case BRIGHTLIGHT_REAR_BIG:
			for (j = 0; j < 8; j++) {
				TempVertexBuffer[TempBufferVerticesStored + j].SetRGBA(r, g, b, a);
				TempVertexBuffer[TempBufferVerticesStored + j].SetPos(aBrightLights[i].m_pos.x +
						BigCarHeadLightsUp[j] * aBrightLights[i].m_up.x +
						BigCarHeadLightsSide[j] * aBrightLights[i].m_side.x +
						BigCarHeadLightsFront[j] * aBrightLights[i].m_front.x,
					aBrightLights[i].m_pos.y + BigCarHeadLightsUp[j] * aBrightLights[i].m_up.y +
						BigCarHeadLightsSide[j] * aBrightLights[i].m_side.y +
						BigCarHeadLightsFront[j] * aBrightLights[i].m_front.y,
					aBrightLights[i].m_pos.z + BigCarHeadLightsUp[j] * aBrightLights[i].m_up.z +
						BigCarHeadLightsSide[j] * aBrightLights[i].m_side.z +
						BigCarHeadLightsFront[j] * aBrightLights[i].m_front.z);
				TempVertexBuffer[TempBufferVerticesStored + j].SetU(0.0f);
				TempVertexBuffer[TempBufferVerticesStored + j].SetV(0.0f);
			}
			for (int32 j = 0; j < 12 * 3; j++)
				TempBufferRenderIndexList[TempBufferIndicesStored + j] = TempBufferVerticesStored + CubeIndices[j];
			TempBufferIndicesStored += 12 * 3;
			TempBufferVerticesStored += 8;
			break;

		case BRIGHTLIGHT_FRONT_TALL:
		case BRIGHTLIGHT_REAR_TALL:
			for (j = 0; j < 8; j++) {
				TempVertexBuffer[TempBufferVerticesStored + j].SetRGBA(r, g, b, a);
				TempVertexBuffer[TempBufferVerticesStored + j].SetPos(aBrightLights[i].m_pos.x +
						TallCarHeadLightsUp[j] * aBrightLights[i].m_up.x +
						TallCarHeadLightsSide[j] * aBrightLights[i].m_side.x +
						TallCarHeadLightsFront[j] * aBrightLights[i].m_front.x,
					aBrightLights[i].m_pos.y + TallCarHeadLightsUp[j] * aBrightLights[i].m_up.y +
						TallCarHeadLightsSide[j] * aBrightLights[i].m_side.y +
						TallCarHeadLightsFront[j] * aBrightLights[i].m_front.y,
					aBrightLights[i].m_pos.z + TallCarHeadLightsUp[j] * aBrightLights[i].m_up.z +
						TallCarHeadLightsSide[j] * aBrightLights[i].m_side.z +
						TallCarHeadLightsFront[j] * aBrightLights[i].m_front.z);
				TempVertexBuffer[TempBufferVerticesStored + j].SetU(0.0f);
				TempVertexBuffer[TempBufferVerticesStored + j].SetV(0.0f);
			}
			for (int32 j = 0; j < 12 * 3; j++)
				TempBufferRenderIndexList[TempBufferIndicesStored + j] = TempBufferVerticesStored + CubeIndices[j];
			TempBufferIndicesStored += 12 * 3;
			TempBufferVerticesStored += 8;
			break;

		case BRIGHTLIGHT_SIREN:
			for (j = 0; j < 6; j++) {
				TempVertexBuffer[TempBufferVerticesStored + j].SetRGBA(r, g, b, a);
				TempVertexBuffer[TempBufferVerticesStored + j].SetPos(aBrightLights[i].m_pos.x +
						SirenLightsUp[j] * TheCamera.GetUp().x + SirenLightsSide[j] * TheCamera.GetRight().x,
					aBrightLights[i].m_pos.y + SirenLightsUp[j] * TheCamera.GetUp().y +
						SirenLightsSide[j] * TheCamera.GetRight().y,
					aBrightLights[i].m_pos.z + SirenLightsUp[j] * TheCamera.GetUp().z +
						SirenLightsSide[j] * TheCamera.GetRight().z);
				TempVertexBuffer[TempBufferVerticesStored + j].SetU(0.0f);
				TempVertexBuffer[TempBufferVerticesStored + j].SetV(0.0f);
			}
			for (int32 j = 0; j < 4 * 3; j++)
				TempBufferRenderIndexList[TempBufferIndicesStored + j] =
					TempBufferVerticesStored + TrafficLightIndices[j];
			TempBufferIndicesStored += 4 * 3;
			TempBufferVerticesStored += 6;
			break;
		}
	}

	RenderOutGeometryBuffer();
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)false);
	EnableTextureMapping(1);
	NumBrightLights = 0;
}

void
CBrightLights::RenderOutGeometryBuffer()
{
	if (TempBufferIndicesStored != 0) {
		if (Draw3DBegin(TempVertexBuffer, TempBufferVerticesStored, 0, 1)) {
			Draw3DIndexedPrimitive(rslPRIMTYPETRILIST, TempBufferRenderIndexList, TempBufferIndicesStored);
			Draw3DEnd();
		}
		TempBufferVerticesStored = 0;
		TempBufferIndicesStored = 0;
	}
}

void
CBrightLights::RegisterOne(
	CVector pos, CVector up, CVector side, CVector front, uint8 type, uint8 red, uint8 green, uint8 blue)
{
	// lights of cars are not drawn any more
	if (type >= BRIGHTLIGHT_FRONT_LONG && type <= BRIGHTLIGHT_REAR_TALL)
		return;
	if (NumBrightLights >= NUMBRIGHTLIGHTS)
		return;

	aBrightLights[NumBrightLights].m_camDist = (pos - TheCamera.GetPosition()).Magnitude();
	if (aBrightLights[NumBrightLights].m_camDist <= BRIGHTLIGHTS_MAX_DIST) {
		aBrightLights[NumBrightLights].m_pos = pos;
		aBrightLights[NumBrightLights].m_up = up;
		aBrightLights[NumBrightLights].m_side = side;
		aBrightLights[NumBrightLights].m_front = front;
		aBrightLights[NumBrightLights].m_type = type;
		aBrightLights[NumBrightLights].m_red = red;
		aBrightLights[NumBrightLights].m_green = green;
		aBrightLights[NumBrightLights].m_blue = blue;
		NumBrightLights++;
	}
}

int32 CShinyTexts::NumShinyTexts;
CShinyText CShinyTexts::aShinyTexts[NUMSHINYTEXTS];

void
CShinyTexts::Init()
{
	NumShinyTexts = 0;
}

void
CShinyTexts::Render()
{
	int32 i;
	RslTexture *lastTex = nil;

	if (NumShinyTexts == 0)
		return;

	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)true);
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)false);
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDONE);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDONE);
	TempBufferIndicesStored = 0;
	TempBufferVerticesStored = 0;

	for (i = 0; i < NumShinyTexts; i++) {
		if (TempBufferIndicesStored > TEMPBUFFERINDEXSIZE - 64 || TempBufferVerticesStored > TEMPBUFFERVERTSIZE - 64)
			RenderOutGeometryBuffer();

		uint8 r = aShinyTexts[i].m_red;
		uint8 g = aShinyTexts[i].m_green;
		uint8 b = aShinyTexts[i].m_blue;
		uint8 a = 255;

		switch (aShinyTexts[i].m_type) {
		case SHINYTEXT_WALK:
			if (lastTex != gpWalkDontTex) {
				RenderOutGeometryBuffer();
				RslRenderStateSet(rslRENDERSTATETEXTURERASTER, RslTextureGetRaster(gpWalkDontTex));
				lastTex = gpWalkDontTex;
			}
			TempVertexBuffer[TempBufferVerticesStored + 0].SetRGBA(r, g, b, a);
			TempVertexBuffer[TempBufferVerticesStored + 0].SetPos(
				aShinyTexts[i].m_verts[0].x, aShinyTexts[i].m_verts[0].y, aShinyTexts[i].m_verts[0].z);
			TempVertexBuffer[TempBufferVerticesStored + 0].SetU(aShinyTexts[i].m_texCoords[0].x);
			TempVertexBuffer[TempBufferVerticesStored + 0].SetV(aShinyTexts[i].m_texCoords[0].y);
			TempVertexBuffer[TempBufferVerticesStored + 1].SetRGBA(r, g, b, a);
			TempVertexBuffer[TempBufferVerticesStored + 1].SetPos(
				aShinyTexts[i].m_verts[1].x, aShinyTexts[i].m_verts[1].y, aShinyTexts[i].m_verts[1].z);
			TempVertexBuffer[TempBufferVerticesStored + 1].SetU(aShinyTexts[i].m_texCoords[1].x);
			TempVertexBuffer[TempBufferVerticesStored + 1].SetV(aShinyTexts[i].m_texCoords[1].y);
			TempVertexBuffer[TempBufferVerticesStored + 2].SetRGBA(r, g, b, a);
			TempVertexBuffer[TempBufferVerticesStored + 2].SetPos(
				aShinyTexts[i].m_verts[2].x, aShinyTexts[i].m_verts[2].y, aShinyTexts[i].m_verts[2].z);
			TempVertexBuffer[TempBufferVerticesStored + 2].SetU(aShinyTexts[i].m_texCoords[2].x);
			TempVertexBuffer[TempBufferVerticesStored + 2].SetV(aShinyTexts[i].m_texCoords[2].y);
			TempVertexBuffer[TempBufferVerticesStored + 3].SetRGBA(r, g, b, a);
			TempVertexBuffer[TempBufferVerticesStored + 3].SetPos(
				aShinyTexts[i].m_verts[3].x, aShinyTexts[i].m_verts[3].y, aShinyTexts[i].m_verts[3].z);
			TempVertexBuffer[TempBufferVerticesStored + 3].SetU(aShinyTexts[i].m_texCoords[3].x);
			TempVertexBuffer[TempBufferVerticesStored + 3].SetV(aShinyTexts[i].m_texCoords[3].y);
			TempBufferRenderIndexList[TempBufferIndicesStored + 0] = TempBufferVerticesStored + 0;
			TempBufferRenderIndexList[TempBufferIndicesStored + 1] = TempBufferVerticesStored + 1;
			TempBufferRenderIndexList[TempBufferIndicesStored + 2] = TempBufferVerticesStored + 2;
			TempBufferRenderIndexList[TempBufferIndicesStored + 3] = TempBufferVerticesStored + 2;
			TempBufferRenderIndexList[TempBufferIndicesStored + 4] = TempBufferVerticesStored + 1;
			TempBufferRenderIndexList[TempBufferIndicesStored + 5] = TempBufferVerticesStored + 3;
			TempBufferIndicesStored += 6;
			TempBufferVerticesStored += 4;
			break;

		case SHINYTEXT_FLAT:
			if (lastTex != nil) {
				RenderOutGeometryBuffer();
				RslRenderStateSet(rslRENDERSTATETEXTURERASTER, nil);
				lastTex = nil;
			}
			TempVertexBuffer[TempBufferVerticesStored + 0].SetRGBA(r, g, b, a);
			TempVertexBuffer[TempBufferVerticesStored + 0].SetPos(
				aShinyTexts[i].m_verts[0].x, aShinyTexts[i].m_verts[0].y, aShinyTexts[i].m_verts[0].z);
			TempVertexBuffer[TempBufferVerticesStored + 0].SetU(aShinyTexts[i].m_texCoords[0].x);
			TempVertexBuffer[TempBufferVerticesStored + 0].SetV(aShinyTexts[i].m_texCoords[0].y);
			TempVertexBuffer[TempBufferVerticesStored + 1].SetRGBA(r, g, b, a);
			TempVertexBuffer[TempBufferVerticesStored + 1].SetPos(
				aShinyTexts[i].m_verts[1].x, aShinyTexts[i].m_verts[1].y, aShinyTexts[i].m_verts[1].z);
			TempVertexBuffer[TempBufferVerticesStored + 1].SetU(aShinyTexts[i].m_texCoords[1].x);
			TempVertexBuffer[TempBufferVerticesStored + 1].SetV(aShinyTexts[i].m_texCoords[1].y);
			TempVertexBuffer[TempBufferVerticesStored + 2].SetRGBA(r, g, b, a);
			TempVertexBuffer[TempBufferVerticesStored + 2].SetPos(
				aShinyTexts[i].m_verts[2].x, aShinyTexts[i].m_verts[2].y, aShinyTexts[i].m_verts[2].z);
			TempVertexBuffer[TempBufferVerticesStored + 2].SetU(aShinyTexts[i].m_texCoords[2].x);
			TempVertexBuffer[TempBufferVerticesStored + 2].SetV(aShinyTexts[i].m_texCoords[2].y);
			TempVertexBuffer[TempBufferVerticesStored + 3].SetRGBA(r, g, b, a);
			TempVertexBuffer[TempBufferVerticesStored + 3].SetPos(
				aShinyTexts[i].m_verts[3].x, aShinyTexts[i].m_verts[3].y, aShinyTexts[i].m_verts[3].z);
			TempVertexBuffer[TempBufferVerticesStored + 3].SetU(aShinyTexts[i].m_texCoords[3].x);
			TempVertexBuffer[TempBufferVerticesStored + 3].SetV(aShinyTexts[i].m_texCoords[3].y);
			TempBufferRenderIndexList[TempBufferIndicesStored + 0] = TempBufferVerticesStored + 0;
			TempBufferRenderIndexList[TempBufferIndicesStored + 1] = TempBufferVerticesStored + 1;
			TempBufferRenderIndexList[TempBufferIndicesStored + 2] = TempBufferVerticesStored + 2;
			TempBufferRenderIndexList[TempBufferIndicesStored + 3] = TempBufferVerticesStored + 2;
			TempBufferRenderIndexList[TempBufferIndicesStored + 4] = TempBufferVerticesStored + 1;
			TempBufferRenderIndexList[TempBufferIndicesStored + 5] = TempBufferVerticesStored + 3;
			TempBufferIndicesStored += 6;
			TempBufferVerticesStored += 4;
			break;
		}
	}

	RenderOutGeometryBuffer();
	NumShinyTexts = 0;

	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)false);
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)true);
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
}

void
CShinyTexts::RenderOutGeometryBuffer()
{
	if (TempBufferIndicesStored != 0) {
		if (Draw3DBegin(TempVertexBuffer, TempBufferVerticesStored, nil, 1)) {
			Draw3DIndexedPrimitive(rslPRIMTYPETRILIST, TempBufferRenderIndexList, TempBufferIndicesStored);
			Draw3DEnd();
		}
		TempBufferVerticesStored = 0;
		TempBufferIndicesStored = 0;
	}
}

// CShinyTexts::RegisterOne is gone in VCS: nothing fills the list any more

CMoneyMessage CMoneyMessages::aMoneyMessages[NUMMONEYMESSAGES];

void
CMoneyMessage::Render()
{
	uint32 nLifeTime = CTimer::GetTimeInMilliseconds() - m_nTimeRegistered;
	if (nLifeTime < 2000) {
		float fLifeTime = nLifeTime / 2000.0f;
		CVector vecIn;
		CVector vecOut;
		vecIn = m_vecPosition + CVector(0.0f, 0.0f, fLifeTime);
		float fDistX, fDistY;
		if (CSprite::CalcScreenCoors(vecIn, &vecOut, &fDistX, &fDistY, true)) {
			fDistX *= (0.7f * fLifeTime + 2.0f) * m_fSize;
			fDistY *= (0.7f * fLifeTime + 2.0f) * m_fSize;
			CFont::SetFontStyle(1);
			CFont::Reset();
			CFont::SetJustify(TEXT_CENTRE);
			CFont::SetColour(cColour(m_Colour.r, m_Colour.g, m_Colour.b, (255.0f - 255.0f * fLifeTime) * m_fOpacity));
			CFont::PrintString(m_aText, vecOut.x, vecOut.y);
		}
	} else
		m_nTimeRegistered = 0;
}

void
CMoneyMessages::Init()
{
	for (int32 i = 0; i < NUMMONEYMESSAGES; i++)
		aMoneyMessages[i].m_nTimeRegistered = 0;
}

void
CMoneyMessages::Render()
{
	for (int32 i = 0; i < NUMMONEYMESSAGES; i++)
		if (aMoneyMessages[i].m_nTimeRegistered != 0)
			aMoneyMessages[i].Render();
}

void
CMoneyMessages::RegisterOne(
	CVector vecPos, char *pText, uint8 bRed, uint8 bGreen, uint8 bBlue, float fSize, float fOpacity)
{
	int32 i;
	for (i = 0; aMoneyMessages[i].m_nTimeRegistered != 0 && i < NUMMONEYMESSAGES; i++)
		;

	if (i < NUMMONEYMESSAGES) {
		aMoneyMessages[i].m_nTimeRegistered = CTimer::GetTimeInMilliseconds();
		AsciiToUnicode(pText, aMoneyMessages[i].m_aText);
		aMoneyMessages[i].m_vecPosition = vecPos;
		aMoneyMessages[i].m_Colour.r = bRed;
		aMoneyMessages[i].m_Colour.g = bGreen;
		aMoneyMessages[i].m_Colour.b = bBlue;
		aMoneyMessages[i].m_fSize = fSize;
		aMoneyMessages[i].m_fOpacity = fOpacity;
	}
}

RslElement *
MarkerElementCB(RslElement *element, void *data)
{
	*(RslElement **)data = element;
	return element;
}

bool
C3dMarker::AddMarker(uint32 identifier, uint16 type, float size, uint8 r, uint8 g, uint8 b, uint8 a, uint16 pulsePeriod,
	float pulseFraction, int16 rotateRate)
{
	m_nIdentifier = identifier;

	m_Matrix.SetUnity();

	RslElement *origElement = nil;
	RslElementGroupForAllElements(C3dMarkers::m_pRslElementGroupArray[type], MarkerElementCB, &origElement);

	RslElement *element = RslElementDuplicate(origElement, false);
	RslNode *node = RslNodeCreate();
	RslElementSetNode(element, node);
	CVisibilityComponents::SetElementRenderCallback(element, nil);

	RslGeometry *geometry = RslElementGetGeometry(element);
	RslGeometryAddFlags(geometry, rslGEOMETRYMODULATEMATERIALCOLOR);

	m_pElement = element;
	m_Matrix.Attach(RslNodeGetMatrix(RslObjectGetParent(element)), false);
	m_pMaterial = RslGeometryGetMaterial(geometry, 0);
	m_fSize = size;
	m_fStdSize = m_fSize;
	m_Color.r = r;
	m_Color.g = g;
	m_Color.b = b;
	m_Color.a = a;
	m_nPulsePeriod = pulsePeriod;
	m_fPulseFraction = pulseFraction;
	m_nRotateRate = rotateRate;
	m_nStartTime = CTimer::GetTimeInMilliseconds();
	m_nType = type;
	return m_pElement != nil;
}

void
C3dMarker::DeleteMarkerObject()
{
	m_nIdentifier = 0;
	m_nStartTime = 0;
	m_bIsUsed = false;
	m_bFindZOnNextPlacement = false;
	m_nType = MARKERTYPE_INVALID;

	RslNode *node = RslObjectGetParent(m_pElement);
	RslElementDestroy(m_pElement);
	RslNodeDestroy(node);
	m_pElement = nil;
}

void
C3dMarker::Render()
{
	if (m_pElement == nil)
		return;

	RslMaterialSetColor(m_pMaterial, &m_Color);

	CMatrix matrix;
	matrix.Attach(m_Matrix.m_attachment, false);
	matrix.Scale(m_fSize, m_fSize, m_fSizeZ);
	matrix.UpdateRW();

	RslNodeUpdateObjects(RslObjectGetParent(m_pElement));
	CVector pos = m_Matrix.GetPosition(); // not used
	SetBrightMarkerColours(m_fBrightness);
	if (m_nType != MARKERTYPE_ARROW && m_nType != MARKERTYPE_ARROW2 && m_nType != MARKERTYPE_ARROW_B)
		RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)false);
	float *sphere = (float *)RslGeometryGetBoundingSphere(RslElementGetGeometry(m_pElement));
	float radius = sphere[3];
	if (m_nType == MARKERTYPE_CYLINDER || m_nType == MARKERTYPE_8)
		sphere[3] = radius * m_fSizeZ;
	RslElementRender(m_pElement);
	if (m_nType != MARKERTYPE_ARROW && m_nType != MARKERTYPE_ARROW2 && m_nType != MARKERTYPE_ARROW_B)
		RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)true);
	ReSetAmbientAndDirectionalColours();
	sphere[3] = radius;
}

C3dMarker C3dMarkers::m_aMarkerArray[NUM3DMARKERS];
int32 C3dMarkers::NumActiveMarkers;
RslElementGroup **C3dMarkers::m_pRslElementGroupArray;

void
C3dMarkers::Init(void *data)
{
	for (int32 i = 0; i < NUM3DMARKERS; i++) {
		m_aMarkerArray[i].m_pElement = nil;
		m_aMarkerArray[i].m_nType = MARKERTYPE_INVALID;
		m_aMarkerArray[i].m_bIsUsed = false;
		m_aMarkerArray[i].m_bFindZOnNextPlacement = false;
		m_aMarkerArray[i].m_nIdentifier = 0;
		m_aMarkerArray[i].m_Color.r = 255;
		m_aMarkerArray[i].m_Color.g = 255;
		m_aMarkerArray[i].m_Color.b = 255;
		m_aMarkerArray[i].m_Color.a = 255;
		m_aMarkerArray[i].m_nPulsePeriod = 1024;
		m_aMarkerArray[i].m_nRotateRate = 5;
		m_aMarkerArray[i].m_nStartTime = 0;
		m_aMarkerArray[i].m_fPulseFraction = 0.25f;
		m_aMarkerArray[i].m_fStdSize = 1.0f;
		m_aMarkerArray[i].m_fSize = 1.0f;
		m_aMarkerArray[i].m_fBrightness = 1.0f;
		m_aMarkerArray[i].m_fCameraRange = 0.0f;
		m_aMarkerArray[i].m_bFadeOut = false;
	}
	m_pRslElementGroupArray = (RslElementGroup **)data;
	NumActiveMarkers = 0;
}

void
C3dMarkers::Shutdown()
{
	for (int32 i = 0; i < NUM3DMARKERS; i++)
		if (m_aMarkerArray[i].m_pElement != nil)
			m_aMarkerArray[i].DeleteMarkerObject();
}

void
C3dMarkers::Render()
{
	NumActiveMarkers = 0;
	ActivateDirectional();
	for (int32 i = 0; i < NUM3DMARKERS; i++) {
		C3dMarker *marker = &m_aMarkerArray[i];
		if (marker->m_bIsUsed) {
			if (marker->m_fSize != marker->m_fSizeZ || marker->m_fCameraRange < 150.0f ||
				marker->m_nType == MARKERTYPE_CYLINDER &&
					marker->m_fCameraRange < marker->m_fStdSize * 10.0f + 150.0f ||
				marker->m_nType == MARKERTYPE_8) {
				marker->m_Matrix.UpdateRW();
				bool render = true;
				if (marker->m_bFadeOut) {
					marker->m_Color.a -= 12;
					if (marker->m_Color.a == 0 || marker->m_Color.a > 243) {
						marker->DeleteMarkerObject();
						continue;
					}
				}
				if (i > 0)
					for (int32 j = 0; j < i; j++)
						if (m_aMarkerArray[j].m_Matrix == marker->m_Matrix) {
							render = false;
							break;
						}
				if (render) {
					marker->Render();
					if (marker->m_nType == MARKERTYPE_ARROW)
						CCoronas::RegisterCorona((uint32)marker, marker->m_Color.r, marker->m_Color.g,
							marker->m_Color.b, 132, marker->m_Matrix.GetPosition(), 2.2f * marker->m_fSize,
							50.0f * TheCamera.LODDistMultiplier, CCoronas::TYPE_STAR, 0, 0, 0, 0, 0.0f, false, 1.5f);
					else if (marker->m_nType == MARKERTYPE_ARROW_B)
						CCoronas::RegisterCorona((uint32)marker, marker->m_Color.r, marker->m_Color.g,
							marker->m_Color.b, 132, marker->m_Matrix.GetPosition(), 1.2f * marker->m_fSize,
							50.0f * TheCamera.LODDistMultiplier, CCoronas::TYPE_STAR, 0, 0, 0, 0, 0.0f, false, 1.5f);
				}
			}
			if (!marker->m_bFadeOut)
				marker->m_bIsUsed = false;
			NumActiveMarkers++;
		} else if (marker->m_pElement != nil)
			marker->DeleteMarkerObject();
	}
}

#define IS_ARROW(type) ((type) == MARKERTYPE_ARROW || (type) == MARKERTYPE_ARROW_B || (type) == MARKERTYPE_ARROW2)

// turn the marker towards the target (the original has this code three times in PlaceMarker). Type 8 points up or down
// as well, the arrows only turn
#define SET_MARKER_AXIS(marker, angle) \
	{ \
		marker->m_Matrix.SetRotateX(angle); \
		marker->m_Matrix.px = 0.0f; \
		marker->m_Matrix.py = 0.0f; \
		marker->m_Matrix.pz = 0.0f; \
		marker->m_Matrix.pw = 1.0f; \
	}
#define SET_MARKER_AXES(marker, right, fwd, up) \
	{ \
		CMatrix mat; \
		mat.rx = right.x; \
		mat.ry = right.y; \
		mat.rz = right.z; \
		mat.fx = fwd.x; \
		mat.fy = fwd.y; \
		mat.fz = fwd.z; \
		mat.ux = up.x; \
		mat.uy = up.y; \
		mat.uz = up.z; \
		mat.rw = 1.0f; \
		mat.fw = 1.0f; \
		mat.uw = 1.0f; \
		mat.pw = 1.0f; \
		mat.px = 0.0f; \
		mat.py = 0.0f; \
		mat.pz = 0.0f; \
		mat *= marker->m_Matrix; \
		marker->m_Matrix = mat; \
	}
#define MARKER_AXES_FLAT(pos, target) \
	{ \
		fwd = *target - pos; \
		fwd.z = 0.0f; \
		if (fwd.MagnitudeSqr() < 0.0001f) \
			fwd.x = 1.0f; \
		fwd.Normalise(); \
		up = CVector(0.0f, 0.0f, 1.0f); \
		right = CrossProduct(up, fwd); \
		right.Normalise(); \
	}
#define DECLARE_MARKER_AXES_FLAT(pos, target) \
	CVector fwd(target->x - pos.x, target->y - pos.y, 0.0f); \
	if (fwd.MagnitudeSqr() < 0.0001f) \
		fwd.x = 1.0f; \
	fwd.Normalise(); \
	CVector up(0.0f, 0.0f, 1.0f); \
	CVector right = CrossProduct(up, fwd); \
	right.Normalise();
#define MARKER_AXES_3D(pos, target) \
	{ \
		fwd = *target - pos; \
		fwd.Normalise(); \
		if (fwd == CVector(0.0f, 0.0f, 1.0f)) \
			up = CVector(1.0f, 0.0f, 0.0f); \
		else \
			up = CVector(0.0f, 0.0f, 1.0f); \
		right = CrossProduct(up, fwd); \
		right.Normalise(); \
		up = CrossProduct(right, fwd); \
		up.Normalise(); \
	}

// name ours
inline void
SetMarkerPos(C3dMarker *marker, const CVector &pos)
{
	marker->m_Matrix.px = pos.x;
	marker->m_Matrix.py = pos.y;
	marker->m_Matrix.pz = pos.z;
}

C3dMarker *
C3dMarkers::PlaceMarker(uint32 identifier, uint16 type, CVector &pos, float size, uint8 r, uint8 g, uint8 b, uint8 a,
	uint16 pulsePeriod, float pulseFraction, int16 rotateRate, const CVector *target, float sizeZ, uint8 movePos,
	uint8 fadeOut)
{
	C3dMarker *pMarker = nil;
	float angle;
	CVector playerPos = FindPlayerCentreOfWorld(0);
	float dist = SQR(pos.x - playerPos.x) + SQR(pos.y - playerPos.y);
	dist = Sqrt(dist);

	if (type != MARKERTYPE_ARROW && type != MARKERTYPE_ARROW_B && type != MARKERTYPE_CYLINDER &&
		type != MARKERTYPE_ARROW2 && type != MARKERTYPE_7 && type != MARKERTYPE_8)
		return nil;

	for (int32 i = 0; i < NUM3DMARKERS; i++)
		if (!m_aMarkerArray[i].m_bIsUsed && m_aMarkerArray[i].m_nIdentifier == identifier) {
			pMarker = &m_aMarkerArray[i];
			break;
		}

	if (pMarker == nil) {
		for (int32 i = 0; i < NUM3DMARKERS; i++)
			if (m_aMarkerArray[i].m_nType == MARKERTYPE_INVALID) {
				pMarker = &m_aMarkerArray[i];
				break;
			}
	}

	if (pMarker == nil && (IS_ARROW(type) || type == MARKERTYPE_8)) {
		for (int32 i = 0; i < NUM3DMARKERS; i++)
			if (dist < m_aMarkerArray[i].m_fCameraRange &&
				(m_aMarkerArray[i].m_nType == MARKERTYPE_ARROW2 || m_aMarkerArray[i].m_nType == MARKERTYPE_ARROW ||
					m_aMarkerArray[i].m_nType == MARKERTYPE_ARROW_B || m_aMarkerArray[i].m_nType == MARKERTYPE_8) &&
				(pMarker == nil || m_aMarkerArray[i].m_fCameraRange > pMarker->m_fCameraRange))
				pMarker = &m_aMarkerArray[i];
		if (pMarker != nil)
			pMarker->m_nType = MARKERTYPE_INVALID;
	}

	if (pMarker != nil) {
		angle = ((CTimer::GetTimeInMilliseconds() - pMarker->m_nStartTime) & (pMarker->m_nPulsePeriod - 1));
		float s = Sin(angle * TWOPI / pMarker->m_nPulsePeriod);
		pMarker->m_fCameraRange = dist;
		if (pMarker->m_nIdentifier == identifier && pMarker->m_nType == type) {
			if (IS_ARROW(type)) {
				pMarker->m_Color.r = r;
				pMarker->m_Color.g = g;
				pMarker->m_Color.b = b;
				if (dist < 25.0f) {
					if (dist > 5.0f) {
						float shrink = (25.0f - dist) * 0.3f;
						pMarker->m_fStdSize = size - size * shrink / 20.0f;
					} else
						pMarker->m_fStdSize = size - size * 0.3f;
				} else
					pMarker->m_fStdSize = size;
			} else if (type == MARKERTYPE_CYLINDER) {
				pMarker->m_Color.r = r;
				pMarker->m_Color.g = g;
				pMarker->m_Color.b = b;
				if (dist < size + 12.0f) {
					if (dist > size + 1.0f)
						pMarker->m_Color.a = a * (1.0f - (size + 12.0f - dist) * 0.7f / 11.0f);
					else
						pMarker->m_Color.a = a * 0.3f;
				} else
					pMarker->m_Color.a = a;
			}
			if (type != MARKERTYPE_7 && type != MARKERTYPE_8)
				pMarker->m_fSize = pMarker->m_fStdSize - pulseFraction * pMarker->m_fStdSize * s;
			if (sizeZ > 0.0f)
				pMarker->m_fSizeZ = sizeZ;
			else
				pMarker->m_fSizeZ = pMarker->m_fSize;

			if (type == MARKERTYPE_ARROW || type == MARKERTYPE_ARROW2) {
				float bob = s * 0.25f;
				pos.z += pMarker->m_fStdSize * bob;
			} else if (type == MARKERTYPE_7) {
				float bob = s * 0.6f;
				pMarker->m_Matrix.px = pos.x;
				pMarker->m_Matrix.py = pos.y;
				pMarker->m_Matrix.pz = pos.z + 0.7f + pMarker->m_fStdSize * bob;
			} else if (type == MARKERTYPE_0) {
				if (s > 0.0f) {
					float bob = s * 0.7f;
					pMarker->m_Color.a = a + a * bob;
				} else {
					float bob = s * 0.4f;
					pMarker->m_Color.a = a + a * bob;
				}
			}
			if (pMarker->m_nRotateRate != 0) {
				CVector oldPos = pMarker->m_Matrix.GetPosition();
				pMarker->m_Matrix.RotateZ(DEGTORAD(pMarker->m_nRotateRate * CTimer::GetTimeStep()));
				SetMarkerPos(pMarker, oldPos);
			}
			if (type == MARKERTYPE_ARROW) {
				if (target) {
					SET_MARKER_AXIS(pMarker, DEGTORAD(-20.0f))
					DECLARE_MARKER_AXES_FLAT(pos, target)
					SET_MARKER_AXES(pMarker, right, fwd, up)
				}
				SetMarkerPos(pMarker, pos);
			}
			if (IS_ARROW(type) || type == MARKERTYPE_8) {
				if (target) {
					CVector fwd, up, right;
					if (type == MARKERTYPE_ARROW || type == MARKERTYPE_ARROW2)
						pMarker->m_Matrix.SetRotateX(DEGTORAD(-20.0f));
					else
						pMarker->m_Matrix.SetRotateX(0.0f);
					pMarker->m_Matrix.px = 0.0f;
					pMarker->m_Matrix.py = 0.0f;
					pMarker->m_Matrix.pz = 0.0f;
					pMarker->m_Matrix.pw = 1.0f;
					if (type == MARKERTYPE_8)
						MARKER_AXES_3D(pos, target)
					else
						MARKER_AXES_FLAT(pos, target)
					SET_MARKER_AXES(pMarker, right, fwd, up)
				}
				SetMarkerPos(pMarker, pos);
			}
			if (movePos)
				SetMarkerPos(pMarker, pos);

			if (pMarker->m_bFindZOnNextPlacement) {
				if (SQR(playerPos.x - pos.x) + SQR(playerPos.y - pos.y) < SQR(100.0f) &&
					CColStore::HasCollisionLoaded(pos)) {
					float z = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z + 1.0f, nil);
					if (z != 0.0f)
						pMarker->m_Matrix.pz = z - 0.05f * size;
					pMarker->m_bFindZOnNextPlacement = false;
				}
			}
		} else {
			if (pMarker->m_nIdentifier != 0)
				pMarker->DeleteMarkerObject();

			pMarker->AddMarker(identifier, type, size, r, g, b, a, pulsePeriod, pulseFraction, rotateRate);
			if (type == MARKERTYPE_CYLINDER || type == MARKERTYPE_0 || type == MARKERTYPE_4) {
				if (SQR(playerPos.x - pos.x) + SQR(playerPos.y - pos.y) < SQR(100.0f) &&
					CColStore::HasCollisionLoaded(pos)) {
					float z = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z + 1.0f, nil);
					if (z != 0.0f)
						pos.z = z - 0.05f * size;
					pMarker->m_bFindZOnNextPlacement = false;
				} else
					pMarker->m_bFindZOnNextPlacement = true;
			}
			if (sizeZ > 0.0f)
				pMarker->m_fSizeZ = sizeZ;
			else
				pMarker->m_fSizeZ = pMarker->m_fSize;
			pMarker->m_Matrix.SetTranslate(pos.x, pos.y, pos.z);
			if (type == MARKERTYPE_4) {
				pMarker->m_Matrix.RotateX(PI);
				SetMarkerPos(pMarker, pos);
			}
			if (IS_ARROW(type) || type == MARKERTYPE_8) {
				if (type != MARKERTYPE_8) {
					if (dist < 25.0f) {
						if (dist > 5.0f) {
							float shrink = (25.0f - dist) * 0.3f;
							pMarker->m_fStdSize = size - size * shrink / 20.0f;
						} else
							pMarker->m_fStdSize = size - size * 0.3f;
					} else
						pMarker->m_fStdSize = size;
					float bob = s * 0.25f;
					pos.z += pMarker->m_fStdSize * bob;
				}
				if (target) {
					CVector fwd, up, right;
					if (type != MARKERTYPE_8)
						SET_MARKER_AXIS(pMarker, DEGTORAD(-20.0f))
					if (type == MARKERTYPE_8)
						MARKER_AXES_3D(pos, target)
					else
						MARKER_AXES_FLAT(pos, target)
					SET_MARKER_AXES(pMarker, right, fwd, up)
				}
				SetMarkerPos(pMarker, pos);
				if (type != MARKERTYPE_8)
					pMarker->m_fSize = pMarker->m_fStdSize - pulseFraction * pMarker->m_fStdSize * s;
			} else if (type == MARKERTYPE_CYLINDER) {
				if (dist < size + 12.0f) {
					if (dist > size + 1.0f)
						pMarker->m_Color.a = a * (1.0f - (size + 12.0f - dist) * 0.7f / 11.0f);
					else
						pMarker->m_Color.a = a * 0.3f;
				} else
					pMarker->m_Color.a = a;
			}
			pMarker->m_Matrix.UpdateRW();
		}
		pMarker->m_bIsUsed = true;
		pMarker->m_bFadeOut = fadeOut;
	}
	return pMarker;
}

C3dMarker *
C3dMarkers::PlaceMarkerSet(uint32 id, uint16 type, CVector &pos, float size, uint8 r, uint8 g, uint8 b, uint8 a,
	uint16 pulsePeriod, float pulseFraction, int16 rotateRate)
{
	C3dMarker *marker = PlaceMarker(id, type, pos, size, r, g, b, a, pulsePeriod, pulseFraction, 1, nil, 0.0f, 0, 0);
	PlaceMarker(id, type, pos, size * 0.93f, r, g, b, a, pulsePeriod, pulseFraction, -1, nil, 0.0f, 0, 0);
	return marker;
}

C3dMarker *
C3dMarkers::CopyMarker(uint32 id, uint32 newId, uint8 movePos, uint8 fadeOut)
{
	for (int32 i = 0; i < NUM3DMARKERS; i++)
		if (m_aMarkerArray[i].m_nIdentifier == id) {
			CVector pos(m_aMarkerArray[i].m_Matrix.px, m_aMarkerArray[i].m_Matrix.py, m_aMarkerArray[i].m_Matrix.pz);
			return PlaceMarker(newId, m_aMarkerArray[i].m_nType, pos, m_aMarkerArray[i].m_fSize,
				m_aMarkerArray[i].m_Color.r, m_aMarkerArray[i].m_Color.g, m_aMarkerArray[i].m_Color.b,
				m_aMarkerArray[i].m_Color.a, m_aMarkerArray[i].m_nPulsePeriod, m_aMarkerArray[i].m_fPulseFraction,
				m_aMarkerArray[i].m_nRotateRate, nil, 100.0f, movePos, fadeOut);
		}
	return nil;
}
