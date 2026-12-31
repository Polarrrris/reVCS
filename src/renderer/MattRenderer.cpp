// CMattRenderer (0x1122c8-0x112860): draws the world with the help of cWorldStream
#include "mattrenderer.h"
#include "renderer.h"
#include "waterlevel.h"
#include "world.h"
#include "clock.h"
#include "camera.h"
#include "worldstream.h"
#include "handling.h"
#include "pools.h"
#include "vehicle.h"
#include "coronas.h"
#include "render.h"
#include "display.h"

extern bool4 gbLighting;
inline void
SetLighting(bool on)
{
	gbLighting = on;
}

// 263fd8, name ours: sets the frame buffer (inverted mask) and depth buffer registers of the contexts
void ClearDepthBuffer(int32 contexts, uint32 mask, bool zwrite);
void DrawFullScreenAlpha(uint32 colour); // 2640e8, name ours: draws a rectangle over the screen
void unk_26FF38(); // empty in the game

namespace base {
template<> void cSingleton<CMattRenderer>::CreateInstance();
}

void
MattRenderScene()
{
	CMattRenderer::Instance()->Render();
}

CMattRenderer::CMattRenderer() : m_numFrames(0) {}

void
CMattRenderer::Reset()
{
	m_numFrames = 0;
	m_others.clear();
	for (_STL::list<CEntity *>::iterator it = m_entities.begin(); it != m_entities.end(); ++it)
		(*it)->bImBeingRendered = false;
	m_entities.clear();
}

void
CMattRenderer::ResetRenderStates()
{
}

// the inside of the boats is written to the alpha of the picture, there is no water where it is set
void
CMattRenderer::StartWaterMask()
{
	ClearDepthBuffer(3, 0xFF000000, true);
	SetGSRegister(GS_TEST_1, 0x30003);
	FlushState();
	DrawFullScreenAlpha(0xFF000000);
	SetGSRegister(GS_TEST_1, 0x50003);
}

void
CMattRenderer::StartWater()
{
	ClearDepthBuffer(3, 0xFFFFFF, false);
	SetGSRegister(GS_TEST_1, 0x5C003);
	SetGSRegister(GS_TEST_2, 0x5C003);
}

void
CMattRenderer::EndWater()
{
	ClearDepthBuffer(3, 0xFFFFFFFF, false);
	SetGSRegister(GS_TEST_1, 0x58003);
	SetGSRegister(GS_TEST_2, 0x58003);
	FlushState();
}

void
CMattRenderer::RenderBoatMasks()
{
	unk_26FF38();
	CClock::CalcEnvMapTimeMultiplicator();
	StartWaterMask();
	CVehiclePool *pool = CPools::ms_pVehiclePool;
	for (int32 i = 0; i < pool->GetSize(); i++) {
		CVehicle *veh = pool->GetSlot(i);
		if (veh && veh->m_vehType == VEHICLE_TYPE_BOAT)
			((CBoat *)veh)->RenderWaterOutPolys();
	}
}

// not behind a black screen
void
CMattRenderer::RenderWater()
{
	if (TheCamera.GetScreenFadeStatus() == FADE_NONE)
		return;
	if (TheCamera.GetScreenFadeStatus() == FADE_IN && TheCamera.m_fFLOATingFade > 240.0f)
		return;
	gbLighting = false;
	RenderBoatMasks();
	StartWater();
	CWaterLevel::RenderTransparentWater();
	EndWater();
	CClock::ms_EnvMapTimeMultiplicator = 1.0f;
	CWaterLevel::RenderWater();
	CVehiclePool *pool = CPools::ms_pVehiclePool;
	for (int32 i = 0; i < pool->GetSize(); i++) {
		CVehicle *veh = pool->GetSlot(i);
		if (veh &&
			(veh->GetVehicleType() == VEHICLE_TYPE_BOAT || veh->GetVehicleType() == VEHICLE_TYPE_JETSKI ||
				veh->pHandling->Flags & 0x800000))
			veh->RenderWakes();
	}
	gbLighting = true;
}

void
CMattRenderer::Render()
{
	CWorld::AdvanceCurrentScanCode();
	m_numFrames++;
	ResetRenderStates();
	CRenderer::ClearLists();
	cWorldStream::Instance()->SetViewMatrix();
	cWorldStream::Instance()->ClearForFrame();
	CRenderer::ConstructRenderList();
	cWorldStream::Instance()->Render(0);
	ResetRenderStates();
	SetLighting(true);
	CRenderer::PreRender();
	CCoronas::RenderReflections();
	cWorldStream::Instance()->Render(1);
	CRenderer::RenderRoads();
	CRenderer::RenderEverythingBarRoads();
	CRenderer::RenderFadingInEntities();
}

namespace base {
// behind its first use; perhaps a template of the header in the original
template<> CMattRenderer *cSingleton<CMattRenderer>::mspInstance = nil;

template<> void
cSingleton<CMattRenderer>::CreateInstance()
{
	mspInstance = new CMattRenderer;
	cResidentList::Instance()->Add(mspInstance);
}
}

//! GUESS: some object whose constructor stores nothing stood here, of which kind is not known
CVector gUnkMattRenderer;
