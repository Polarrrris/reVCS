#include "formats.h"
#include "zones.h"
#include "streaming.h"
#include "heap.h"
#include "modelindices.h"
#include "cutscenemgr.h"
#include "camera.h"
#include "colstore.h"
#include "tempcolmodels.h"
#include "waterlevel.h"
#include "ped.h"
#include "world.h"
#include "netped.h"
#include "collective.h"
#include "effects.h"
#include "glass.h"
#include "weather.h"
#include "empire.h"
#include "pedmisc.h"

// until collective.h of the scripts group is here

extern int32 gBuildings;

CEntity::CEntity()
{
	m_type = ENTITY_TYPE_NOTHING;
	m_status = STATUS_ABANDONED;

	bUsesCollision = false;
	bCollisionProcessed = false;
	bIsStatic = false;
	bHasContacted = false;
	bPedPhysics = false;
	bIsStuck = false;
	bIsInSafePosition = false;
	bUseCollisionRecords = false;

	bWasPostponed = false;
	bExplosionProof = false;
	bIsVisible = true;
	bHasCollided = false;
	bRenderScorched = false;
	bHasBlip = false;
	bIsBIGBuilding = false;
	bStreamBIGBuilding = false;

	bRenderDamaged = false;
	bBulletProof = false;
	bFireProof = false;
	bCollisionProof = false;
	bMeleeProof = false;
	bOnlyDamagedByPlayer = false;
	bStreamingDontDelete = false;
	bRemoveFromWorld = false;

	bHasHitWall = false;
	bIsSubway = false;
	bDrawLast = false;
	bNoBrightHeadLights = false;
	bDoNotRender = false;
	bImBeingRendered = false;
	bDistanceFade = false;

	m_flagE1 = false;
	bDontCastShadowsOn = false;
	bOffscreen = false;
	bIsStaticWaitingForCollision = false;
	bDontStream = false;
	bUnderwater = false;
	bHasPreRenderEffects = false;
	bWaitsForCollision = false;
	bIsTreeModel = false;
	bIsNetVehicle = false;
	bIsNetPed = false;
	bHiddenByCamera = false;
	bIsHidden = false;

	m_scanCode = 0;
	m_modelIndex = -1;
	m_rslObject = nil;
	m_area = 0;
	bCanHangOnRope = false;
	m_randomSeed = base::Random();
	m_pFirstReference = nil;
}

CEntity::~CEntity()
{
	CCollectives::GetInstance()->RemovePedFromAll((CPed *)this);
	DeleteRslObject();
	ResolveReferences();
}

void
CEntity::SetModelIndex(uint32 id)
{
	m_modelIndex = id;
	m_modelIndex2 = id;
	bIsTreeModel = ::IsTreeModel(m_modelIndex);
	if (bIsTreeModel == true)
		bDrawLast = true;
	bHasPreRenderEffects = HasPreRenderEffects();
	CreateRslObject();
}

void
CEntity::SetModelIndexNoCreate(uint32 id)
{
	m_modelIndex = id;
	m_modelIndex2 = id;
	bIsTreeModel = ::IsTreeModel(m_modelIndex);
	if (bIsTreeModel == true)
		bDrawLast = true;
	bHasPreRenderEffects = HasPreRenderEffects();
}

int32
CEntity::GetModelIndex2()
{
	return m_modelIndex2;
}

// a leftover: always true, the caller does not look at the result
bool
IsTextureLoaded(int id, CBaseModelInfo *mi)
{
	int32 slot = mi->m_texlistSlot;
	//! GUESS: the original reads the slot and compares it with 1, nothing else is left
	if (slot == 1)
		slot = 0;
	else
		slot = -1;
	return true;
}

void
CEntity::CreateRslObject()
{
	CBaseModelInfo *mi = CModelInfo::GetModelInfo(m_modelIndex);

	m_rslObject = mi->CreateInstance();

	if (m_rslObject) {
		if (IsBuilding())
			gBuildings++;
		if (RslObjectGetType(m_rslObject) == RSL_ELEMENT)
			AttachRW(RslNodeGetMatrix(RslObjectGetParent(m_rslObject)), false);
		else if (RslObjectGetType(m_rslObject) == RSL_ELEMENTGROUP)
			AttachRW(RslNodeGetMatrix(RslObjectGetParent(m_rslObject)), false);

		IsTextureLoaded(m_modelIndex, mi);
		mi->AddRef();
	}
}

void
CEntity::AttachToRslObject(RslObject *obj)
{
	m_rslObject = obj;
	if (m_rslObject) {
		if (RslObjectGetType(m_rslObject) == RSL_ELEMENT || RslObjectGetType(m_rslObject) == RSL_ELEMENTGROUP)
			Attach(RslNodeGetMatrix(RslObjectGetParent(m_rslObject)), false);

		CModelInfo::GetModelInfo(m_modelIndex)->AddRef();
	}
}

void
CEntity::DetachFromRslObject()
{
	if (m_rslObject)
		CModelInfo::GetModelInfo(m_modelIndex)->RemoveRef();
	m_rslObject = nil;
	Detach();
}

RslElement *
ElementRemoveAnimFromSkinCB(RslElement *element, void *data)
{
	if (RslSkinGeometryGetSkin(RslElementGetGeometry(element))) {
		RslTAnimTree *hier = RslSkinElementGetTAnimTree(element);
		if (hier) {
			if (RslTAnimTreeGetAnim(hier))
				RslTAnimAnimationDestroy(RslTAnimTreeGetAnim(hier));
			RslTAnimTreeClearAnim(hier);
		}
	}
	return element;
}

void
CEntity::DeleteRslObject()
{
	Detach();
	RslObject *obj = m_rslObject;
	if (obj) {
		if (RslObjectGetType(obj) == RSL_ELEMENT) {
			RslNode *node = RslObjectGetParent(obj);
			CStreaming::UnregisterInstance((RslElement *)obj, nil);
			RslElementDestroy((RslElement *)obj);
			RslNodeDestroy(node);
		} else if (RslObjectGetType(obj) == RSL_ELEMENTGROUP) {
			CStreaming::UnregisterInstance((RslElementGroup *)obj);
			if (IsElementGroupSkinned((RslElementGroup *)obj))
				RslElementGroupForAllElements((RslElementGroup *)obj, ElementRemoveAnimFromSkinCB, nil);
			RslElementGroupDestroy((RslElementGroup *)obj);
		}
		m_rslObject = nil;
		CModelInfo::GetModelInfo(m_modelIndex)->RemoveRef();
		if (IsBuilding())
			gBuildings--;
	}
}

CRect
CEntity::GetBoundRect()
{
	CRect rect;
	if (CModelInfo::GetModelInfo(m_modelIndex)->GetColModel() == nil)
		return rect;

	CVector min(GetColModel()->boundingBox.min);
	CVector max(GetColModel()->boundingBox.max);

	CVector point;
	RslV3 *p = (RslV3 *)&point;

	point = min;
	RslV3TransformPoints(p, p, 1, (RslMatrix *)(CMatrix *)this);
	rect.ContainPoint(point.x, point.y);

	point = max;
	RslV3TransformPoints(p, p, 1, (RslMatrix *)(CMatrix *)this);
	rect.ContainPoint(point.x, point.y);

	float x = min.x;
	min.x = max.x;
	max.x = x;

	point = min;
	RslV3TransformPoints(p, p, 1, (RslMatrix *)(CMatrix *)this);
	rect.ContainPoint(point.x, point.y);

	point = max;
	RslV3TransformPoints(p, p, 1, (RslMatrix *)(CMatrix *)this);
	rect.ContainPoint(point.x, point.y);

	return rect;
}

void
CEntity::UpdateRslNode()
{
	if (m_rslObject) {
		if (RslObjectGetType(m_rslObject) == RSL_ELEMENT)
			RslNodeUpdateObjects(RslObjectGetParent(m_rslObject));
		else
			RslNodeUpdateObjects(RslObjectGetParent(m_rslObject));
	}
}

void
CEntity::UpdateRslTAnim()
{
	if (IsElementGroupSkinned((RslElementGroup *)m_rslObject))
		RslTAnimTreeUpdateMatrices(GetAnimTreeFromSkinElementGroup((RslElementGroup *)m_rslObject));
}

bool
CEntity::HasPreRenderEffects()
{
	if (::IsTreeModel(GetModelIndex()))
		return true;
	// the last eight are the street lamps and traffic lights
	if (GetModelIndex() == gpModelIndices->MI_COLLECTABLE1 || GetModelIndex() == gpModelIndices->MI_MONEY ||
		GetModelIndex() == gpModelIndices->MI_CARMINE || GetModelIndex() == gpModelIndices->MI_NAUTICALMINE ||
		GetModelIndex() == gpModelIndices->MI_BRIEFCASE || GetModelIndex() == MI_MISSILE ||
		GetModelIndex() == MI_GRENADE || GetModelIndex() == MI_MOLOTOV ||
		GetModelIndex() == gpModelIndices->MI_GOLFBALL || GetModelIndex() == gpModelIndices->MI_BEACHBALL ||
		IsGlass(GetModelIndex()) || IsObject() && ((CObject *)this)->bIsPickup ||
		GetModelIndex() == gpModelIndices->MI_TRAFFICLIGHTS ||
		GetModelIndex() == gpModelIndices->MI_TRAFFICLIGHTS_VERTICAL ||
		GetModelIndex() == gpModelIndices->MI_TRAFFICLIGHTS_MIAMI ||
		GetModelIndex() == gpModelIndices->MI_TRAFFICLIGHTS_TWOVERTICAL ||
		GetModelIndex() == gpModelIndices->MI_SINGLESTREETLIGHTS1 ||
		GetModelIndex() == gpModelIndices->MI_SINGLESTREETLIGHTS2 ||
		GetModelIndex() == gpModelIndices->MI_SINGLESTREETLIGHTS3 ||
		GetModelIndex() == gpModelIndices->MI_DOUBLESTREETLIGHTS)
		return true;
	return false;
}

bool
CEntity::IsTree()
{
	if (m_type == ENTITY_TYPE_BUILDING && bIsTreeModel == true)
		return true;
	return ::IsTreeModel(m_modelIndex);
}

void
CEntity::PreRender()
{
	if (bWaitsForCollision)
		return;

	if (CModelInfo::GetModelInfo(GetModelIndex())->m_num2dEffects != 0)
		ProcessLightsForEntity();

	if (bHasPreRenderEffects == false)
		return;

	switch (m_type) {
	case ENTITY_TYPE_BUILDING:
		if (bIsTreeModel == true) {
			float dx = TheCamera.px - px;
			float dy = TheCamera.py - py;
			float dist = sqrtf(dx * dx + dy * dy);
			CObject::fDistToNearestTree = Min(CObject::fDistToNearestTree, dist);
			ModifyMatrixForTreeInWind();
		}
		break;
	case ENTITY_TYPE_OBJECT:
		if (GetModelIndex() == gpModelIndices->MI_COLLECTABLE1) {
			CPickups::DoCollectableEffects(this);
			UpdateRW();
			UpdateRslNode();
		} else if (GetModelIndex() == gpModelIndices->MI_MONEY) {
			CPickups::DoMoneyEffects(this);
			UpdateRW();
			UpdateRslNode();
		} else if (GetModelIndex() == gpModelIndices->MI_CARMINE ||
			GetModelIndex() == gpModelIndices->MI_NAUTICALMINE || GetModelIndex() == gpModelIndices->MI_BRIEFCASE) {
			if (((CObject *)this)->bIsPickup) {
				UpdateRW();
				UpdateRslNode();
			}
		} else if (GetModelIndex() == MI_MISSILE) {
			CVector pos = GetPosition();
			float flicker = (base::Random() & 0xF) / (float)0x10;
			CShadows::StoreShadowToBeRendered(CShadows::SHADOWTYPE_ADDITIVE, gpShadowExplosionTex, &pos, 8.0f, 0.0f,
				0.0f, -8.0f, 255, 200.0f * flicker, 160.0f * flicker, 120.0f * flicker, 20.0f, false, 1.0f);
			CPointLights::AddLight(CPointLights::LIGHT_POINT, pos, CVector(0.0f, 0.0f, 0.0f), 8.0f, 1.0f * flicker,
				0.8f * flicker, 0.6f * flicker, CPointLights::FOG_NONE, true);
			CCoronas::RegisterCorona((uint32)this, 255.0f * flicker, 220.0f * flicker, 190.0f * flicker, 255, pos,
				6.0f * flicker, 80.0f, gpCoronaTexture[CCoronas::TYPE_STAR], CCoronas::FLARE_NONE,
				CCoronas::REFLECTION_ON, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
		} else if (IsGlass(GetModelIndex())) {
			PreRenderForGlassWindow();
		} else if (((CObject *)this)->bIsPickup) {
			CPickups::DoPickUpEffects(this);
			UpdateRW();
			UpdateRslNode();
		} else if (GetModelIndex() == MI_GRENADE) {
			CVector left, right;
			left = GetPosition() - 0.07f * TheCamera.GetRight();
			right = GetPosition() + 0.07f * TheCamera.GetRight();
			CMotionBlurStreaks::RegisterStreak((uint32)this, 100, 100, 100, 255, left, right);
		} else if (GetModelIndex() == gpModelIndices->MI_GOLFBALL) {
			CVector left, right;
			left = GetPosition() - 0.07f * TheCamera.GetRight();
			right = GetPosition() + 0.07f * TheCamera.GetRight();
			CMotionBlurStreaks::RegisterStreak((uint32)this, 100, 100, 100, 255, left, right);
		} else if (GetModelIndex() == MI_MOLOTOV) {
			CVector left, right;
			left = GetPosition() - 0.07f * TheCamera.GetRight();
			right = GetPosition() + 0.07f * TheCamera.GetRight();
			CMotionBlurStreaks::RegisterStreak((uint32)this, 0, 100, 0, 255, left, right);
		} else if (GetModelIndex() == gpModelIndices->MI_BEACHBALL) {
			if ((TheCamera.GetPosition() - GetPosition()).Magnitude() < 50.0f) {
				CVector pos = GetPosition();
				CShadows::StoreShadowToBeRendered(CShadows::SHADOWTYPE_DARK, gpShadowPedTex, &pos, 0.4f, 0.0f, 0.0f,
					0.4f, pTimeCycle->m_nCurrentShadowStrength, pTimeCycle->m_nCurrentShadowStrength,
					pTimeCycle->m_nCurrentShadowStrength, pTimeCycle->m_nCurrentShadowStrength, 20.0f, false, 1.0f);
			}
		}
		// fall through
	case ENTITY_TYPE_DUMMY:
		if (GetModelIndex() == gpModelIndices->MI_TRAFFICLIGHTS)
			CTrafficLights::DisplayActualLight(this);
		else if (GetModelIndex() == gpModelIndices->MI_TRAFFICLIGHTS_VERTICAL)
			CTrafficLights::DisplayActualLight(this);
		else if (GetModelIndex() == gpModelIndices->MI_TRAFFICLIGHTS_MIAMI)
			CTrafficLights::DisplayActualLight(this);
		else if (GetModelIndex() == gpModelIndices->MI_TRAFFICLIGHTS_TWOVERTICAL)
			CTrafficLights::DisplayActualLight(this);
		break;
	}
}

void
CEntity::Render()
{
	if (m_rslObject) {
		if (IsObject() && ((CObject *)this)->bIsPickup && CCutsceneMgr::GetRunning())
			return;
		if (bWaitsForCollision)
			return;
		if (RslObjectGetType(m_rslObject) == RSL_ELEMENT)
			RslElementRender((RslElement *)m_rslObject);
		else
			RslElementGroupRender((RslElementGroup *)m_rslObject);
	}
}

bool
CEntity::GetIsTouching(CEntity *other)
{
	CVector centre1, centre2;
	GetBoundCentre(centre1);
	other->GetBoundCentre(centre2);
	return sq(GetBoundRadius() + other->GetBoundRadius()) > (centre1 - centre2).MagnitudeSqr();
}

bool
CEntity::GetIsTouching(const CVector &center, float radius)
{
	CVector boundCentre;
	GetBoundCentre(boundCentre);
	return sq(radius + GetBoundRadius()) > (boundCentre -= center).MagnitudeSqr();
}

bool
CEntity::IsVisible()
{
	if (m_rslObject && bIsVisible != false && !bWaitsForCollision)
		return GetIsOnScreen();
	return false;
}

bool
CEntity::GetIsOnScreen()
{
	CVector center;
	GetBoundCentre(center);
	if (IsTree() && center.z < -150.0f && center.x > 0.0f)
		center.z = -190.0f;
	return TheCamera.IsSphereVisible(center, GetBoundRadius(), &TheCamera.m_cameraMatrix);
}

// The player ped of another player of the network game: it is the first thing of its owner. Only the Lua scripts call
// it
bool
CEntity::IsNetPlayer()
{
	if (!Is7())
		return false;
	return ((CNetEntity *)this)->GetStates()->m_nNumber == 1;
}

void
CEntity::Add()
{
	int x, xstart, xmid, xend;
	int y, ystart, ymid, yend;
	CSector *s;
	CPtrList *list;

	CRect bounds = GetBoundRect();
	xstart = GetSectorIndexX(bounds.left);
	ystart = GetSectorIndexY(bounds.top);
	xend = GetSectorIndexX(bounds.right);
	yend = GetSectorIndexY(bounds.bottom);
	xmid = GetSectorIndexX((bounds.left + bounds.right) / 2.0f);
	ymid = GetSectorIndexY((bounds.top + bounds.bottom) / 2.0f);

	for (y = ystart; y <= yend; y++)
		for (x = xstart; x <= xend; x++) {
			s = CWorld::GetSector(x, y);
			if (x == xmid && y == ymid)
				switch (GetType()) {
				case ENTITY_TYPE_BUILDING: list = &s->m_lists[ENTITYLIST_BUILDINGS]; break;
				case ENTITY_TYPE_VEHICLE: list = &s->m_lists[ENTITYLIST_VEHICLES]; break;
				case ENTITY_TYPE_PED: list = &s->m_lists[ENTITYLIST_PEDS]; break;
				case ENTITY_TYPE_OBJECT: list = &s->m_lists[ENTITYLIST_OBJECTS]; break;
				case ENTITY_TYPE_5: list = &s->m_lists[ENTITYLIST_TYPE_5]; break;
				case ENTITY_TYPE_DUMMY: list = &s->m_lists[ENTITYLIST_DUMMIES]; break;
				}
			else
				switch (GetType()) {
				case ENTITY_TYPE_BUILDING: list = &s->m_lists[ENTITYLIST_BUILDINGS_OVERLAP]; break;
				case ENTITY_TYPE_VEHICLE: list = &s->m_lists[ENTITYLIST_VEHICLES_OVERLAP]; break;
				case ENTITY_TYPE_PED: list = &s->m_lists[ENTITYLIST_PEDS_OVERLAP]; break;
				case ENTITY_TYPE_OBJECT: list = &s->m_lists[ENTITYLIST_OBJECTS_OVERLAP]; break;
				case ENTITY_TYPE_5: list = &s->m_lists[ENTITYLIST_TYPE_5_OVERLAP]; break;
				case ENTITY_TYPE_DUMMY: list = &s->m_lists[ENTITYLIST_DUMMIES_OVERLAP]; break;
				}
			list->InsertItem(this);
		}
}

void
CEntity::Remove()
{
	int x, xstart, xmid, xend;
	int y, ystart, ymid, yend;
	CSector *s;
	CPtrList *list;

	CRect bounds = GetBoundRect();
	xstart = GetSectorIndexX(bounds.left);
	ystart = GetSectorIndexY(bounds.top);
	xend = GetSectorIndexX(bounds.right);
	yend = GetSectorIndexY(bounds.bottom);
	xmid = GetSectorIndexX((bounds.left + bounds.right) / 2.0f);
	ymid = GetSectorIndexY((bounds.top + bounds.bottom) / 2.0f);

	for (y = ystart; y <= yend; y++)
		for (x = xstart; x <= xend; x++) {
			s = CWorld::GetSector(x, y);
			if (x == xmid && y == ymid)
				switch (GetType()) {
				case ENTITY_TYPE_BUILDING: list = &s->m_lists[ENTITYLIST_BUILDINGS]; break;
				case ENTITY_TYPE_VEHICLE: list = &s->m_lists[ENTITYLIST_VEHICLES]; break;
				case ENTITY_TYPE_PED: list = &s->m_lists[ENTITYLIST_PEDS]; break;
				case ENTITY_TYPE_OBJECT: list = &s->m_lists[ENTITYLIST_OBJECTS]; break;
				case ENTITY_TYPE_5: list = &s->m_lists[ENTITYLIST_TYPE_5]; break;
				case ENTITY_TYPE_DUMMY: list = &s->m_lists[ENTITYLIST_DUMMIES]; break;
				}
			else
				switch (GetType()) {
				case ENTITY_TYPE_BUILDING: list = &s->m_lists[ENTITYLIST_BUILDINGS_OVERLAP]; break;
				case ENTITY_TYPE_VEHICLE: list = &s->m_lists[ENTITYLIST_VEHICLES_OVERLAP]; break;
				case ENTITY_TYPE_PED: list = &s->m_lists[ENTITYLIST_PEDS_OVERLAP]; break;
				case ENTITY_TYPE_OBJECT: list = &s->m_lists[ENTITYLIST_OBJECTS_OVERLAP]; break;
				case ENTITY_TYPE_5: list = &s->m_lists[ENTITYLIST_TYPE_5_OVERLAP]; break;
				case ENTITY_TYPE_DUMMY: list = &s->m_lists[ENTITYLIST_DUMMIES_OVERLAP]; break;
				}
			list->RemoveItem(this);
		}
}

float
CEntity::GetDistanceFromCentreOfMassToBaseOfModel()
{
	return -CModelInfo::GetColModel(m_modelIndex)->boundingBox.min.z;
}

// clang-format off
float WindTabel[] = {
	1.0f, 0.5f, 0.2f, 0.7f, 0.4f, 1.0f, 0.5f, 0.3f,
	0.2f, 0.1f, 0.7f, 0.6f, 0.3f, 1.0f, 0.5f, 0.2f,
};
int32 gBuildings = 0; // number of buildings with an RSL object
// clang-format on

void
CEntity::ModifyMatrixForTreeInWind()
{
	if (CTimer::m_UserPause || CTimer::m_CodePause)
		return;

	CMatrix mat(m_attachment);

	if (CWeather::Wind < 0.5f) {
		if (CWeather::Wind < 0.2f)
			mat.ux = Sin((CTimer::GetTimeInMilliseconds() + (uint32)this & 0xFFF) / (float)0x1000 * 6.28f) * -0.005f;
		else
			mat.ux = Sin((CTimer::GetTimeInMilliseconds() + (uint32)this & 0xFFF) / (float)0x1000 * 6.28f) * -0.008f;
	} else {
		uint32 t = 8 * CTimer::GetTimeInMilliseconds() + m_randomSeed;
		int i = (uint16)t >> 12;
		float f = (t & 0xFFF) / (float)0x1000;
		float strength = CWeather::Wind * -0.015f;
		mat.ux = ((1.0f - f) * WindTabel[i] + 1.0f + f * WindTabel[i + 1 & 0xF]) * strength;
	}
	if (IsTreeModel2(m_modelIndex))
		mat.ux += CWeather::Wind * -0.07f;
	mat.uy = mat.ux;

	CWindModifiers::FindWindModifier(GetPosition(), &mat.ux, &mat.uy);

	mat.UpdateRW();
	UpdateRslNode();
}

void
CEntity::PreRenderForGlassWindow()
{
	if (((CSimpleModelInfo *)CModelInfo::GetModelInfo(m_modelIndex))->m_flags & CSimpleModelInfo::FLAG_IS_ARTIST_GLASS)
		return;
	CGlass::AskForObjectToBeRenderedInGlass(this);
	bIsVisible = false;
}

bool
IsEntityPointerValid(CEntity *entity)
{
	if (entity == nil)
		return false;
	switch (entity->GetType()) {
	case ENTITY_TYPE_NOTHING: return false;
	case ENTITY_TYPE_BUILDING: return IsBuildingPointerValid((CBuilding *)entity);
	case ENTITY_TYPE_VEHICLE: return IsVehiclePointerValid((CVehicle *)entity);
	case ENTITY_TYPE_PED: return IsPedPointerValid((CPed *)entity);
	case ENTITY_TYPE_OBJECT: return IsObjectPointerValid((CObject *)entity);
	case ENTITY_TYPE_DUMMY: return IsDummyPointerValid((CDummy *)entity);
	case ENTITY_TYPE_5: return IsEntity5PointerValid(entity);
	case ENTITY_TYPE_7: return true;
	}
	return false;
}

void
CEntity::UpdateAnim()
{
	if (CSpecialFX::bSnapShotActive == true)
		return;
	if (m_rslObject && RslObjectGetType(m_rslObject) == RSL_ELEMENTGROUP &&
		RslAnimBlendElementGroupGetFirstAssociation((RslElementGroup *)m_rslObject)) {
		if (m_type == ENTITY_TYPE_OBJECT)
			RslAnimBlendElementGroupUpdateAnimations(
				(RslElementGroup *)m_rslObject, CTimer::GetTimeStepNonClippedInSeconds(), true);
		else {
			if (bOffscreen == false)
				bOffscreen = !GetIsOnScreen();
			bool update = false;
			if (bOffscreen == false)
				update = true;
			RslAnimBlendElementGroupUpdateAnimations(
				(RslElementGroup *)m_rslObject, CTimer::GetTimeStepInSeconds(), update);
		}
	}
}

#define IsClose(a, b) IsZeroF((a) - (b)) // name ours
inline bool
IsZeroF(float f)
{
	return f > -0.000001f && f <= 0.000001f;
}

// Keeps an entity that stands where the collision is not loaded waiting below the map, and puts it on the ground once
// it is
CSector *
CEntity::WaitForCollision()
{
	if (Is7())
		return nil;
	if (CModelInfo::IsBoatModel(GetModelIndex()))
		return nil;
	if (IsCutsceneObject())
		return nil;
	if (!GetUsesCollision())
		return nil;

	CVector pos = GetPosition();
	if (!CColStore::HasCollisionLoaded(this)) {
		if (IsPed() && ((CPed *)this)->CharCreatedBy == RANDOM_CHAR)
			bRemoveFromWorld = true;
		if (bWaitsForCollision && GetPosition().z < CTempColModels::ms_groundHeight) {
			bWaitsForCollision = false;
			CVector up(0.0f, 0.0f, 1.0f);
			CVector forward = CrossProduct(up, GetRight());
			CVector right = CrossProduct(forward, up);
			CMatrix mat(*this);
			mat.SetAxes(right, forward, up);
			GetMatrix() = mat;
		}
		if (!bWaitsForCollision) {
			bIsStatic = false;
			SetWaitsForCollision(true);
			pos.z = CTempColModels::ms_groundHeight + 0.5f;
			pos.z += GetBoundRadius();
			SetPosition(pos);
		}
	} else if (bWaitsForCollision) {
		bWaitsForCollision = false;
		float z2 = 10000.0f;
		float z1 = 10000.0f;
		CColPoint point;
		CVector normal1, normal2;
		CEntity *entity;

		if (FindPlayerPed()) {
			pos.z = FindPlayerPed()->GetPosition().z;
			if (CWorld::ProcessVerticalLine(
					pos, pos.z - 60.0f, point, entity, true, false, false, false, false, false, nil)) {
				z1 = point.GetPoint().z;
				normal1 = point.GetNormal().z > 0.0f ? point.GetNormal() : -point.GetNormal();
			}
			if (CWorld::ProcessVerticalLine(
					pos, pos.z + 40.0f, point, entity, true, false, false, false, false, false, nil)) {
				z2 = point.GetPoint().z;
				normal2 = point.GetNormal().z > 0.0f ? point.GetNormal() : -point.GetNormal();
			}
		}
		if (IsClose(z1, 10000.0f) && IsClose(z2, 10000.0f)) {
			pos.z = 9.6f;
			if (CWorld::ProcessVerticalLine(
					pos, 9.6f - 60.0f, point, entity, true, false, false, false, false, false, nil)) {
				z1 = point.GetPoint().z;
				normal1 = point.GetNormal().z > 0.0f ? point.GetNormal() : -point.GetNormal();
			}
			if (CWorld::ProcessVerticalLine(
					pos, pos.z + 40.0f, point, entity, true, false, false, false, false, false, nil)) {
				z2 = point.GetPoint().z;
				normal2 = point.GetNormal().z > 0.0f ? point.GetNormal() : -point.GetNormal();
			}
		}

		bool found = false;
		CVector normal;
		float z;
		if (IsClose(z1, 10000.0f)) {
			if (!IsClose(z2, 10000.0f)) {
				z = z2;
				normal = normal2;
				found = true;
			} else {
				float waterZ;
				if (CWaterLevel::GetWaterLevel(px, py, 9.6f, &waterZ, false))
					pz = waterZ;
				else
					SetWaitsForCollision(true);
			}
		} else if (IsClose(z2, 10000.0f)) {
			z = z1;
			normal = normal1;
			found = true;
		} else if (Abs(z2 - GetPosition().z) < Abs(z1 - GetPosition().z)) {
			z = z2;
			normal = normal2;
			found = true;
		} else {
			z = z1;
			normal = normal1;
			found = true;
		}
		if (found) {
			float dot = DotProduct(normal, CVector(0.0f, 0.0f, 1.0f));
			if (dot < 0.7071f) {
				normal = CVector(0.0f, 0.0f, 1.0f);
				dot = 1.0f;
			}
			pz = z + GetDistanceFromCentreOfMassToBaseOfModel() / dot;
			CVector forward = CrossProduct(normal, GetRight());
			CMatrix mat(*this);
			mat.SetAxes(forward, normal);
			GetMatrix() = mat;
		}
		OnCollisionLoaded();
	}

	if (bWaitsForCollision)
		return CWorld::GetSector(GetSectorIndexX(pos.x), GetSectorIndexY(pos.y));
	return nil;
}

bool
CVehicle::IsSphereTouchingVehicle(float sx, float sy, float sz, float radius)
{
	float x, y, z;
	// quick and dirty check
	CVector dist(sx - GetPosition().x, sy - GetPosition().y, sz - GetPosition().z);

	x = DotProduct(dist, GetRight());
	if (x < GetColModel()->boundingBox.GetMin().x - radius)
		return false;
	if (x > GetColModel()->boundingBox.GetMax().x + radius)
		return false;
	x = DotProduct(dist, GetForward());
	if (x < GetColModel()->boundingBox.GetMin().y - radius)
		return false;
	if (x > GetColModel()->boundingBox.GetMax().y + radius)
		return false;
	x = DotProduct(dist, GetUp());
	if (x < GetColModel()->boundingBox.GetMin().z - radius)
		return false;
	if (x > GetColModel()->boundingBox.GetMax().z + radius)
		return false;
	return true;
}

//! MAYBE: a helper of ours, whether the original had one is not known
static inline cPedFight *
GetFightIfPed(CEntity *ped)
{
	cPedFight *fight;
	if (ped->IsPed())
		fight = GetFight((CPed *)ped);
	else
		fight = nil;
	return fight;
}

// Which sphere of the ped touches something of the world, and what is it?
int32
CPed::FindCollidingSphere(CEntity **hit) // 0x3C6000
{
	CColModel *colModel = (CColModel *)gpTempColModels + 2; // after ms_colModelPed1
	GetFightIfPed(this);
	for (int32 i = 0; i < colModel->numSpheres; i++) {
		CVector pos = GetPosition() + Multiply3x3(GetMatrix(), colModel->GetSphere(i).center);
		CEntity *entity = CWorld::TestSphereAgainstWorld(
			pos, colModel->GetSphere(i).radius, this, true, true, false, true, true, false);
		if (entity) {
			*hit = entity;
			return i;
		}
	}
	return 0;
}

// Puts the entity on the ground at the point and turns it by the normal there
void
CEntity::AlignToGround(const CColPoint &colPoint)
{
	CVector normal = colPoint.GetNormal().z > 0.0f ? colPoint.GetNormal() : -colPoint.GetNormal();
	float dot = normal.z;
	if (dot == 0.0f)
		dot = 1.0f;
	SetPosition(
		colPoint.point.x, colPoint.point.y, colPoint.point.z + GetDistanceFromCentreOfMassToBaseOfModel() / dot);
	CVector forward = CrossProduct(normal, GetRight());
	CMatrix mat(*this);
	mat.SetAxes(forward, normal);
	GetMatrix() = mat;
}

bool
CEntity::IsProjectile()
{
	return false;
}

bool
CEntity::IsCutsceneObject()
{
	return false;
}

void
CEntity::OnCollisionLoaded()
{
}

void
CEntity::ProcessControl()
{
}

void
CEntity::ProcessCollision()
{
}

void
CEntity::ProcessShift()
{
}

void
CEntity::Teleport(CVector)
{
}

void
CEntity::FlagToDestroyWhenNextProcessed()
{
}

// CEntity::SetupLighting and RemoveLighting are in Renderer.cpp in VCS (0x35D930, 0x35DA40; world group)
