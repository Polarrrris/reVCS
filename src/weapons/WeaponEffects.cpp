// CWeaponEffects (0x318ce0-0x31a148): the mark on the target; new in VCS: the flash of a gun of the player seen from
// close
#include "formats.h"
#include "tinyxml.h"
#include "types.h"
#include "weaponeffects.h"
#include "netped.h"
#include "preferences.h"
#include "particle.h"
#include "ped.h"
#include "render.h"
#include "sprite2d.h"
#include "texlist.h"
#include "timer.h"
#include "camera.h"
#include "frontend.h"
#include "math_vu.h"
#include "picture.h"

extern RslRaster *gpFlame5Raster;

static float gfRedScreen = -1.0f; // name ours: a red screen that fades out. Nothing in the game ever starts it
static bool gbGunFlash = false;  // 0x4883D8, name ours
static int32 gbGunFlashMirrored = false; // 0x4883DC, name ours
CWeaponEffects gCrossHair;
static CVector gGunFlashPos = CVector(0.0f, 0.0f, 0.0f); // 0x6EDD70, name ours
static CVector gGunFlashDir = CVector(0.0f, 0.0f, 0.0f); // 0x6EDD80, name ours
RslTexture *gpCrossHairTex;
RslTexture *gpCrossHairTexFirstPerson; // name ours

CRGBA GetHealthColour(float health);

CWeaponEffects::CWeaponEffects() // 318cd0
{
}

void
CWeaponEffects::Init()
{
	gfRedScreen = -1.0f;
	gCrossHair.m_bActive = false;
	gCrossHair.m_vecPos = CVector(0.0f, 0.0f, 0.0f);
	gCrossHair.m_fSize = 1.0f;
	gCrossHair.m_fRotation = 0.0f;
	gCrossHair.m_fRotationLimit = 0.0f;
	gCrossHair.m_fHealth = 0.0f;
	gCrossHair.m_colour.r = 255;
	gCrossHair.m_colour.g = 0;
	gCrossHair.m_colour.b = 0;
	gCrossHair.m_colour.a = 225;
	gCrossHair.m_pEntity = nil;

	CTexListStore::PushCurrentTexList();
	CTexListStore::SetCurrentTexList(CTexListStore::FindTexListSlot("particle"));
	gpCrossHairTex = RslTextureRead("triangle16", "triangle16m");
	CTexListStore::PopCurrentTexList();
	CTexListStore::PushCurrentTexList();
	CTexListStore::SetCurrentTexList(CTexListStore::FindTexListSlot("hud"));
	gpCrossHairTexFirstPerson = RslTextureRead("siteM16", "siteM16");
	CTexListStore::PopCurrentTexList();
}

void
CWeaponEffects::MarkTarget(CVector pos, uint8 red, uint8 green, uint8 blue, uint8 alpha, float size, CEntity *entity)
{
	if (entity && entity != gCrossHair.m_pEntity) {
		gCrossHair.m_pEntity = entity;
		gCrossHair.m_bActive = true;
		gCrossHair.m_vecPos = pos;
		gCrossHair.m_colour.r = red;
		gCrossHair.m_colour.g = green;
		gCrossHair.m_colour.b = blue;
		gCrossHair.m_colour.a = alpha;
		gCrossHair.m_fSize = size;
		gCrossHair.m_fRotation = 0.0f;
		gCrossHair.m_fRotationLimit = 0.0f;
		gCrossHair.m_fHealth = 1.0f;
		float health = 1.0f;
		//! GUESS: unused, inferred from the size of the frame (12 to 16 bytes); LCS has a cHSV here
		CVector unused;
		if (entity->IsPed()) {
			gCrossHair.m_colour.r = 0;
			gCrossHair.m_colour.g = 255;
			gCrossHair.m_colour.b = 0;
			gCrossHair.m_colour.a = 225;
			CPed *ped = (CPed *)entity;
			float maxHealth = ped->m_fMaxHealth;
			health = ped->m_fHealth / maxHealth;
			gCrossHair.m_colour = GetHealthColour(FMax(health, 0.0f));
		}
		gCrossHair.m_fHealth = FMax(health, 0.0f);
	}
}

void
CWeaponEffects::ClearCrossHair()
{
	gCrossHair.m_bActive = false;
	gCrossHair.m_pEntity = nil;
}

// New in VCS, name ours: calls the three parts
void
CWeaponEffects::RenderAll() // 0x318F38
{
	if (gbGunFlash)
		RenderGunFlash();
	if (!TheCamera.m_WideScreenOn) {
		RenderRedScreen();
		Render();
	}
}

void
CWeaponEffects::RenderRedScreen() // 0x318F80, name ours; in LCS a part of Render
{
	if (gfRedScreen >= 0.0f) {
		CSprite2d sprite;
		CRGBA colour;
		colour.r = 255;
		colour.g = 0;
		colour.b = 0;
		colour.a = FMin(gfRedScreen * 2.4f, 160.0f);
		sprite.Draw(0.0f, 0.0f, 480.0f, 272.0f, colour);
		gfRedScreen -= 0.9f * CTimer::GetTimeStep();
	}
}

void
CWeaponEffects::Render()
{
	if (gCrossHair.m_bActive) {
		FindPlayerPed();
		RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)false);
		RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)false);
		RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)true);
		RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
		RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
		CVector out;
		if (gCrossHair.m_pEntity) {
			CVector pos(0.0f, 0.0f, 0.0f);
			float health = 1.0f;
			gCrossHair.m_vecPos = gCrossHair.m_pEntity->GetPosition();
			if (FindPlayerPed()->GetFreeAim())
				pos = gCrossHair.m_vecPos;
			else {
				CEntity *entity = gCrossHair.m_pEntity;
				if (entity->IsPed()) {
					((CPed *)entity)->GetPedBoneWorldPosition(pos, 2);
					float maxHealth = ((CPed *)entity)->m_fMaxHealth;
					health = Max(0.0f, ((CPed *)entity)->m_fHealth / maxHealth);
				} else if (entity->Is7()) {
					CNetEntity *net = (CNetEntity *)entity;
					cNetPedStates *states = net->m_pStates;
					if (states->GetKind() == NETKIND_PED)
						health = FMax(((cNetPedState *)states->Get())->m_nHealth * 0.01f, 0.0f);
				} else if (entity->IsObject()) {
					CRect rect = entity->GetBoundRect();
					pos = gCrossHair.m_vecPos;
					// the extent in y, not the height; negative, so this moves the cross up
					pos.z -= (rect.top - rect.bottom) * 0.33f;
				}
			}
			gCrossHair.m_vecPos.z = pos.z - (pos.z - gCrossHair.m_vecPos.z) * 0.5f;
			if (health < gCrossHair.m_fHealth) {
				gCrossHair.m_fHealth = FMax(gCrossHair.m_fHealth - 0.1f, 0.0f);
				gCrossHair.m_colour = GetHealthColour(gCrossHair.m_fHealth);
			}
		}
		float w, h;
		REPLAY(ReplayKey((uintptr)&gCrossHair);)
		if (CSprite::CalcScreenCoors(gCrossHair.m_vecPos, &out, &w, &h, true)) {
			if (FindPlayerPed()->GetFreeAim()) {
				RslRenderStateSet(rslRENDERSTATETEXTURERASTER, RslTextureGetRaster(gpCrossHairTexFirstPerson));
				int32 width = GetScreenWidth();
				int32 height = GetScreenHeight();
				CSprite::RenderOneXLUSprite_Rotate_Aspect(width >> 1, height >> 1, out.z,
					WIDE_LAYOUT(cPreferences::Instance()->GetWidescreen()) ? 10.5f : 14.0f, 14.0f,
					gCrossHair.m_colour.r, gCrossHair.m_colour.g, gCrossHair.m_colour.b, 255, 1.0f / out.z, 0.0f, 255,
					false);
			} else {
				RslRenderStateSet(rslRENDERSTATETEXTURERASTER, RslTextureGetRaster(gpCrossHairTex));
				float height = 10.0f - FMax(80.0f - w, 0.0f) * 0.08f;
				float width = 10.0f - FMax(80.0f - h, 0.0f) * 0.08f;
				height *= 0.8f;
				REPLAY(ReplayFlare(1.0f);)
				CSprite::RenderOneXLUSprite_Rotate_Dimension(out.x - w * 0.4f, out.y - h * 0.2f, out.z, width, height,
					gCrossHair.m_colour.r, gCrossHair.m_colour.g, gCrossHair.m_colour.b, 158, 1.0f / out.z,
					gCrossHair.m_fRotation + -0.8f, gCrossHair.m_colour.a);
				REPLAY(ReplayFlare(1.0f);)
				CSprite::RenderOneXLUSprite_Rotate_Dimension(out.x + w * 0.4f, out.y - h * 0.2f, out.z, width, height,
					gCrossHair.m_colour.r, gCrossHair.m_colour.g, gCrossHair.m_colour.b, 158, 1.0f / out.z,
					gCrossHair.m_fRotation + 3.9415927f, gCrossHair.m_colour.a);
				REPLAY(ReplayFlare(1.0f);)
				CSprite::RenderOneXLUSprite_Rotate_Dimension(out.x, out.y + h * 0.5f, out.z, width, height,
					gCrossHair.m_colour.r, gCrossHair.m_colour.g, gCrossHair.m_colour.b, 158, 1.0f / out.z,
					gCrossHair.m_fRotation + 1.5707964f, gCrossHair.m_colour.a);
				if (gCrossHair.m_fRotation > gCrossHair.m_fRotationLimit)
					gCrossHair.m_fRotation -= gCrossHair.m_fRotationLimit;
				else if (gCrossHair.m_fRotation < gCrossHair.m_fRotationLimit)
					gCrossHair.m_fRotation = 0.0f;
			}
		}
		REPLAY(ReplayKey(0);)
		RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)false);
		RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)true);
		RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)true);
	}
}

// New in VCS, names ours: from black (0) through red and orange to green (1), in place of the brightness of the colour
// of LCS
CRGBA
GetHealthColour(float health) // 0x319678
{
	CVector colour;
	if (health <= 0.0f)
		colour.x = colour.y = colour.z = 0.0f;
	else {
		CVector colours[3] = { CVector(222.0f, 0.0f, 0.0f), CVector(255.0f, 165.0f, 0.0f),
			CVector(0.0f, 222.0f, 0.0f) };
		float limits[3] = { 0.0f, 0.5f, 1.0f };
		int32 i = 0;
		while (limits[i] < health)
			i++;
		if (i == 0)
			colour = colours[0];
		else {
			float f = (health - limits[i - 1]) * (1.0f / (limits[i] - limits[i - 1]));
			colour = (1.0f - f) * colours[i - 1] + f * colours[i];
		}
	}
	return CRGBA(colour.x, colour.y, colour.z, 255);
}

static inline void
SetVector(CVector &to, CVector from)
{
	to = from;
} // name ours; the copies exist in the original

void
CWeaponEffects::SetGunFlash(CVector pos, CVector dir) // 0x319878, caller 0x2C9E48
{
	gbGunFlash = true;
	SetVector(gGunFlashPos, pos);
	SetVector(gGunFlashDir, dir);
	gGunFlashDir.Normalise();
	gGunFlashPos -= 0.1f * dir;
}

// A piece from the gun forward, wider at the far end
#define ADD_GUN_FLASH_PIECE \
	TempVertexBuffer[TempBufferVerticesStored + 0].SetPos(corner1.x, corner1.y, corner1.z); \
	TempVertexBuffer[TempBufferVerticesStored + 1].SetPos(corner2.x, corner2.y, corner2.z); \
	TempVertexBuffer[TempBufferVerticesStored + 2].SetPos(corner3.x, corner3.y, corner3.z); \
	TempVertexBuffer[TempBufferVerticesStored + 3].SetPos(corner4.x, corner4.y, corner4.z); \
	TempVertexBuffer[TempBufferVerticesStored + 0].SetRGBA(255, 255, 255, 120); \
	TempVertexBuffer[TempBufferVerticesStored + 1].SetRGBA(255, 255, 255, 120); \
	TempVertexBuffer[TempBufferVerticesStored + 2].SetRGBA(255, 255, 255, 120); \
	TempVertexBuffer[TempBufferVerticesStored + 3].SetRGBA(255, 255, 255, 120); \
	if (gbGunFlashMirrored) { \
		TempVertexBuffer[TempBufferVerticesStored + 0].SetU(0.0f); \
		TempVertexBuffer[TempBufferVerticesStored + 0].SetV(0.0f); \
		TempVertexBuffer[TempBufferVerticesStored + 1].SetU(1.0f); \
		TempVertexBuffer[TempBufferVerticesStored + 1].SetV(0.0f); \
		TempVertexBuffer[TempBufferVerticesStored + 2].SetU(0.0f); \
		TempVertexBuffer[TempBufferVerticesStored + 2].SetV(1.0f); \
		TempVertexBuffer[TempBufferVerticesStored + 3].SetU(1.0f); \
		TempVertexBuffer[TempBufferVerticesStored + 3].SetV(1.0f); \
	} else { \
		TempVertexBuffer[TempBufferVerticesStored + 0].SetU(1.0f); \
		TempVertexBuffer[TempBufferVerticesStored + 0].SetV(0.0f); \
		TempVertexBuffer[TempBufferVerticesStored + 1].SetU(0.0f); \
		TempVertexBuffer[TempBufferVerticesStored + 1].SetV(0.0f); \
		TempVertexBuffer[TempBufferVerticesStored + 2].SetU(1.0f); \
		TempVertexBuffer[TempBufferVerticesStored + 2].SetV(1.0f); \
		TempVertexBuffer[TempBufferVerticesStored + 3].SetU(0.0f); \
		TempVertexBuffer[TempBufferVerticesStored + 3].SetV(1.0f); \
	} \
	for (uint8 i = 0; i < 6; i++) \
		TempBufferRenderIndexList[TempBufferIndicesStored + i] = indices[i] + TempBufferVerticesStored; \
	TempBufferIndicesStored += 6; \
	TempBufferVerticesStored += 4;

// Two crossed pieces
void
CWeaponEffects::RenderGunFlash() // 0x3199A8
{
	uint8 indices[6] = { 0, 1, 2, 1, 3, 2 };
	gbGunFlash = false;
	TempBufferIndicesStored = 0;
	TempBufferVerticesStored = 0;
	CVector side = CrossProduct(gGunFlashDir, CVector(0.0f, 0.0f, 1.0f));
	CVector up = CrossProduct(gGunFlashDir, side);
	gbGunFlashMirrored ^= true;
	CVector corner1 = gGunFlashPos + side * 0.1f;
	CVector corner2 = gGunFlashPos - side * 0.1f;
	CVector corner3 = gGunFlashPos + gGunFlashDir * 2.0f + side * 0.16f;
	CVector corner4 = gGunFlashPos + gGunFlashDir * 2.0f - side * 0.16f;
	ADD_GUN_FLASH_PIECE
	corner1 = gGunFlashPos + up * 0.1f;
	corner2 = gGunFlashPos - up * 0.1f;
	corner3 = gGunFlashPos + gGunFlashDir * 2.0f + up * 0.16f;
	corner4 = gGunFlashPos + gGunFlashDir * 2.0f - up * 0.16f;
	ADD_GUN_FLASH_PIECE

	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDONE);
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)true);
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)false);
	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, gpFlame5Raster);
	if (TempBufferIndicesStored != 0) {
		if (Draw3DBegin(TempVertexBuffer, TempBufferVerticesStored, nil, 1)) {
			Draw3DIndexedPrimitive(rslPRIMTYPETRILIST, TempBufferRenderIndexList, TempBufferIndicesStored);
			Draw3DEnd();
		}
	}
}
