// CObject: things that are not vehicles or pedestrians but have physics (Object.o, 0x21F9B8)
#include "object.h"
#include "pools.h"
#include "radar.h"
#include "particle.h"
#include "general.h"
#include "objectdata.h"
#include "modelindices.h"
#include "modelinfo.h"
#include "world.h"
#include "buoyancy.h"
#include "render.h"
#include "fire.h"
#include "ped.h"
#include "vehicle.h"
#include "dmaudio.h"
#include "waterlevel.h"
#include "timecycle.h"
#include "timer.h"
#include "stats.h"
#include "specialfx.h"
#include "game.h"
#include "main.h"
#include "rgba.h"
#include "animblend.h"

#define BEACHBALL_MAX_SCORE 250
#define BEACHBALL_SPEED_PROPORTION 0.4f // speed of the ball compared to the player when it is hit

uint16 CObject::nNoTempObjects = 0;
static int16 nBodyCastHealth = 1000; // not used any more
float CObject::fDistToNearestTree = 999999.9f;

void *
CObject::operator new(size_t size)
{
	return CPools::GetObjectPool()->New();
}
void *
CObject::operator new(size_t size, int32 handle)
{
	return CPools::GetObjectPool()->New(handle);
}
void
CObject::operator delete(void *p)
{
	CPools::GetObjectPool()->Delete((CObject *)p);
}

CObject::CObject()
{
	m_type = ENTITY_TYPE_OBJECT;
	m_fUprootLimit = 0.0f;
	m_nCollisionDamageEffect = 0;
	m_nSpecialCollisionResponseCases = COLLRESPONSE_NONE;
	m_bCameraToAvoidThisObject = false;
	ObjectCreatedBy = UNKNOWN_OBJECT;
	m_nEndOfLifeTime = 0;
	m_nRefModelIndex = -1;
	bUseVehicleColours = false;
	m_colour1.r = m_colour1.g = m_colour1.b = m_colour1.a = 0;
	m_colour2.r = m_colour2.g = m_colour2.b = m_colour2.a = 0;
	m_nBonusValue = 0;
	m_nCostValue = 0;
	bIsPickup = false;
	bPickupObjWithMessage = false;
	bOutOfStock = false;
	bGlassCracked = false;
	bGlassBroken = false;
	bHasBeenDamaged = false;
	m_nRefModelIndex = -1;
	bUseVehicleColours = false;
	m_pCurSurface = nil;
	m_pCollidingEntity = nil;
	m_attachedTo = nil;
	m_nBeachballBounces = 0;
	bIsStreetLight = false;
	m_area = AREA_EVERYWHERE;
	m_nLastWeaponToDamage = -1;
	m_nHealth = 0;
	m_breakEffect = BREAK_EFFECT_NONE;
	m_destroyEffect = BREAK_EFFECT_NONE;
	m_pFire = nil;
	bRenderWithAlpha = false;
}

CObject::CObject(int32 mi, bool createRsl)
{
	if (createRsl)
		SetModelIndex(mi);
	else
		SetModelIndexNoCreate(mi);
	Init();
	bRenderWithAlpha = false;
}

CObject::CObject(CDummyObject *dummy)
{
	SetModelIndexNoCreate(dummy->GetModelIndex());
	if (dummy->m_rslObject)
		AttachToRslObject(dummy->m_rslObject);
	else
		GetMatrix() = dummy->GetMatrix();
	m_objectMatrix = dummy->GetMatrix();
	dummy->DetachFromRslObject();
	Init();
	bRenderWithAlpha = false;
	m_level = dummy->m_level;
	m_area = dummy->m_area;
}

CObject::~CObject()
{
	if (m_pFire)
		m_pFire->Extinguish();
	CRadar::Instance()->ClearBlipForEntity(BLIP_OBJECT, CPools::GetObjectPool()->GetIndex(this));
	if (m_nRefModelIndex != -1)
		CModelInfo::GetModelInfo(m_nRefModelIndex)->RemoveRef();
	if (ObjectCreatedBy == TEMP_OBJECT && nNoTempObjects != 0)
		nNoTempObjects--;
}

// like IsLightObject, but tested directly
#define IS_LIGHT_OBJECT(id) \
	((id) == gpModelIndices->MI_TRAFFICLIGHTS_MIAMI || (id) == gpModelIndices->MI_MLAMPPOST || \
		(id) == gpModelIndices->MI_SINGLESTREETLIGHTS1 || (id) == gpModelIndices->MI_SINGLESTREETLIGHTS2 || \
		(id) == gpModelIndices->MI_SINGLESTREETLIGHTS3 || (id) == gpModelIndices->MI_DOUBLESTREETLIGHTS || \
		(id) == gpModelIndices->MI_TRAFFICLIGHTS_TWOVERTICAL || (id) == gpModelIndices->MI_TRAFFICLIGHTS || \
		(id) == gpModelIndices->MI_FENCE || (id) == gpModelIndices->MI_FENCE2)

void
CObject::Init()
{
	CColPoint point;
	CEntity *entity;
	m_breakEffect = BREAK_EFFECT_NONE;
	m_destroyEffect = BREAK_EFFECT_NONE;
	m_type = ENTITY_TYPE_OBJECT;
	CObjectData::SetObjectData(GetModelIndex(), *this);
	ObjectCreatedBy = GAME_OBJECT;
	SetIsStatic(true);
	bIsPickup = false;
	bPickupObjWithMessage = false;
	bOutOfStock = false;
	bGlassCracked = false;
	bGlassBroken = false;
	bHasBeenDamaged = false;
	bUseVehicleColours = false;
	m_nRefModelIndex = -1;
	m_nEndOfLifeTime = 0;
	m_colour1.r = m_colour1.g = m_colour1.b = m_colour1.a = 0;
	m_colour2.r = m_colour2.g = m_colour2.b = m_colour2.a = 0;
	m_nBonusValue = 0;
	bIsWeapon = false;
	m_nCostValue = 0;
	m_pCollidingEntity = nil;
	m_attachedTo = nil;
	const CVector &pos = GetPosition();
	if (CWorld::ProcessVerticalLine(pos, pos.z - 10.0f, point, entity, true, false, false, false, false, false, nil))
		m_pCurSurface = entity;
	else
		m_pCurSurface = nil;

	if (IsBuoyModel(GetModelIndex()))
		bTouchingWater = true;
	if (CModelInfo::GetModelInfo(GetModelIndex())->GetModelType() == MITYPE_WEAPON)
		bIsWeapon = true;
	int16 mi = GetModelIndex();
	if (IS_LIGHT_OBJECT(mi))
		SetIsStreetLight(true);
	else
		SetIsStreetLight(false);
	m_area = AREA_EVERYWHERE;
	m_nHealth = 0;
	m_nLastWeaponToDamage = -1;
	m_pFire = nil;
}

bool
CObject::CanBeDeleted()
{
	switch (ObjectCreatedBy) {
	case GAME_OBJECT: return true;
	case MISSION_OBJECT: return false;
	case TEMP_OBJECT: return true;
	case CUTSCENE_OBJECT: return false;
	case 5: return false;
	case UNKNOWN_OBJECT:
	default: return true;
	}
}

void
CObject::ProcessControl()
{
	unk_1DD = -1;
	if (m_attachedTo)
		return;
	CVector point, impulse;
	if (m_nCollisionDamageEffect)
		ObjectDamage(m_fDamageImpulse, nil);
	CPhysical::ProcessControl();
	if (mod_Buoyancy.ProcessBuoyancy(this, m_fBuoyancy, &point, &impulse)) {
		bTouchingWater = true;
		bIsInWater = true;
		bIsStatic = false;
		ApplyMoveForce(impulse);
		ApplyTurnForce(impulse, point);
		float damp = Pow(0.97f, CTimer::GetTimeStep());
		SetMoveSpeed(damp * GetMoveSpeed());
		m_vecTurnSpeed *= damp;
	}
	if (IsExplosiveThingModel(GetModelIndex()) && bHasBeenDamaged && bIsVisible != 0 &&
		(CGeneral::GetRandomNumber() & 0x1F) == 10) {
		bExplosionProof = true;
		bIsVisible = false;
		bUsesCollision = false;
		SetMoveSpeed(0.0f, 0.0f, 0.0f);
		bAffectedByGravity = false;
	}
	if (GetModelIndex() == gpModelIndices->MI_RCBOMB) {
		float turnForce = m_fTurnMass * -0.05f;
		ApplyTurnForce(GetMoveSpeed() * turnForce, -GetForward());
		float damp = Pow(1.0f - m_vecMoveSpeed.MagnitudeSqr() / 5.0f, CTimer::GetTimeStep());
		SetMoveSpeed(damp * GetMoveSpeed());
	}
	if (GetModelIndex() == gpModelIndices->MI_BEACHBALL && !IsProjectile()) {
		float speed = Sqrt(SQR(GetMoveSpeed().x) + SQR(GetMoveSpeed().y));
		float damp = Pow(0.95f, CTimer::GetTimeStep());
		CVector moveSpeed = GetMoveSpeed();
		moveSpeed.x *= damp;
		moveSpeed.y *= damp;
		moveSpeed.z += speed - Sqrt(SQR(moveSpeed.x) + SQR(moveSpeed.y));
		SetMoveSpeed(moveSpeed);
		if (FindPlayerVehicle() == nil) {
			float distX = FindPlayerCoors().x - GetPosition().x;
			float distY = FindPlayerCoors().y - GetPosition().y;
			float distZ = FindPlayerCoors().z - GetPosition().z;
			if (distZ > 0.0f && distZ < 1.5f && Sqrt(SQR(distX) + SQR(distY)) < 1.0f) {
				CVector playerSpeed = FindPlayerSpeed();
				if (speed < 0.05f && playerSpeed.Magnitude() > 0.1f) {
					playerSpeed.z = 0.0f;
					playerSpeed.Normalise();
					playerSpeed.z = 0.3f;
					SetMoveSpeed(CVector(playerSpeed.x * BEACHBALL_SPEED_PROPORTION,
						playerSpeed.y * BEACHBALL_SPEED_PROPORTION, playerSpeed.z * BEACHBALL_SPEED_PROPORTION));
					PlayOneShotScriptObject(SCRIPT_SOUND_HIT_BALL, GetPosition());
					m_vecTurnSpeed += CVector(((CGeneral::GetRandomNumber() & 0xF) - 7) * 0.1f,
						((CGeneral::GetRandomNumber() & 0xF) - 7) * 0.1f, 0.0f);
					{
						uint8 bounces = m_nBeachballBounces;
						if (bounces != 0)
							m_nBeachballBounces = bounces + 1;
					}
					uint8 bounces = m_nBeachballBounces;
					if (bounces != 0) {
						sprintf(gString, "%d", bounces);
						CMoneyMessages::RegisterOne(GetPosition(), gString, 255, 50, 0, 0.6f, 0.5f);
						CStats::RegisterHighestScore(0, m_nBeachballBounces);
					}
				}
			}
			if (Sqrt(SQR(distX) + SQR(distY)) < 0.9f && distZ < -0.6f && distZ > -1.05f && GetMoveSpeed().z < 0.0f) {
				CVector moveSpeed = GetMoveSpeed();
				moveSpeed.z = Max(0.2f, moveSpeed.z + 0.3f);
				moveSpeed.x += ((CGeneral::GetRandomNumber() & 7) - 3) * 0.01f;
				moveSpeed.y += ((CGeneral::GetRandomNumber() & 7) - 3) * 0.01f;
				SetMoveSpeed(moveSpeed);
				PlayOneShotScriptObject(SCRIPT_SOUND_HIT_BALL, GetPosition());
				m_vecTurnSpeed += CVector(((CGeneral::GetRandomNumber() & 0xF) - 7) * 0.1f,
					((CGeneral::GetRandomNumber() & 0xF) - 7) * 0.1f, 0.0f);
				m_nBeachballBounces = Min(m_nBeachballBounces + 1, BEACHBALL_MAX_SCORE);
				sprintf(gString, "%d", m_nBeachballBounces);
				CMoneyMessages::RegisterOne(GetPosition(), gString, 255, 50, 0, 0.6f, 0.5f);
				CStats::RegisterHighestScore(0, m_nBeachballBounces);
			}
		}
	}
	if (bIsBIGBuilding != 0)
		SetIsInSafePosition(true);
}

void
CObject::Render()
{
	if (bDoNotRender != 0)
		return;

	if (m_nRefModelIndex != -1 && ObjectCreatedBy == TEMP_OBJECT && bUseVehicleColours) {
		CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(m_nRefModelIndex);
		mi->SetVehicleColour(m_colour1, m_colour2);
	}
	if (ObjectCreatedBy == CUTSCENE_OBJECT)
		RslRenderStateSet(rslRENDERSTATEFOGENABLE, nil);
	CEntity::Render();
}

CEntity *
CObject::AttachObjectToEntity(CEntity *entity, CVector offset, int32 bone)
{
	if (entity == nil)
		return nil;
	m_attachedTo = entity;
	m_attachType = bone;
	entity->RegisterReference(&m_attachedTo);
	m_objectMatrix = GetMatrix();
	m_objectMatrix.GetPosition() = offset;
	if (entity->IsVehicle())
		m_pCollidingEntity = entity;
	if (bIsStatic != 0) {
		bIsStatic = false;
		AddToMovingList();
	}
	PositionAttachedObject();
	return entity;
}

void
CObject::DettachObjectFromEntity()
{
	m_attachedTo = nil;
	m_pCollidingEntity = nil;
}

void
CObject::PositionAttachedObject()
{
	if (m_attachedTo) {
		CMatrix offset(m_objectMatrix);
		CVector offsetPos = m_objectMatrix.GetPosition();
		offset.GetPosition() = CVector(0.0f, 0.0f, 0.0f);
		CVector pos;
		CMatrix matrix, unused;
		if (m_attachedTo->IsPed()) {
			CPed *ped = (CPed *)m_attachedTo;
			matrix = CMatrix(ped->GetBoneMatrix(m_attachType));
			pos = Multiply3x3(matrix, offsetPos) + matrix.GetPosition();
			if (ped->m_attachedTo && ped->m_attachedTo->IsVehicle())
				pos += CTimer::GetTimeStep() * ((CVehicle *)ped->m_attachedTo)->GetMoveSpeed();
		} else {
			matrix = m_attachedTo->GetMatrix();
			pos = Multiply3x3(matrix, offsetPos) + m_attachedTo->GetPosition();
		}
		matrix.GetPosition() = CVector(0.0f, 0.0f, 0.0f);
		matrix = matrix * offset;
		matrix.px = pos.x;
		matrix.py = pos.y;
		matrix.pz = pos.z;
		CWorld::Remove(this, 2);
		GetMatrix() = matrix;
		CWorld::Add(this);
		if (m_attachedTo->IsVehicle() || m_attachedTo->IsObject() || m_attachedTo->IsPed()) {
			SetMoveSpeed(((CPhysical *)m_attachedTo)->GetMoveSpeed());
			m_vecTurnSpeed = ((CPhysical *)m_attachedTo)->m_vecTurnSpeed;
		}
	}
}

void
CObject::BreakEffect(float amount, CVector pos, bool destroyed)
{
	switch (destroyed ? m_destroyEffect : m_breakEffect) {
	case BREAK_EFFECT_NONE: break;
	case BREAK_EFFECT_10: BreakEffect10(pos, this, amount); break;
	case BREAK_EFFECT_9: BreakEffect9(pos, this, amount); break;
	case BREAK_EFFECT_1: BreakEffect1(pos, this, amount); break;
	case BREAK_EFFECT_5: BreakEffect5(pos, this, amount); break;
	case BREAK_EFFECT_4: BreakEffect4(pos, this, amount); break;
	case BREAK_EFFECT_2: BreakEffect2(pos, this, amount); break;
	case BREAK_EFFECT_3: BreakEffect3(pos, this, amount); break;
	case BREAK_EFFECT_7: BreakEffect7(pos, this, amount); break;
	case BREAK_EFFECT_8: BreakEffect8(pos); break;
	}
}

void
CObject::Destroy()
{
	if (m_pFire)
		m_pFire->Extinguish();
	bIsVisible = false;
	bUsesCollision = false;
	if (!GetIsStatic())
		RemoveFromMovingList();
	bIsStatic = true;
	SetExplosionProof(true);
	SetMoveSpeed(0.0f, 0.0f, 0.0f);
	SetTurnSpeed(0.0f, 0.0f, 0.0f);
}

bool
CObject::Damage(float amount, bool fire)
{
	int8 health = m_nHealth;
	if (health > 0) {
		amount *= m_fCollisionDamageMultiplier;
		if (amount > 127.0f)
			amount = 127.0f;
		int8 damage = amount;
		m_nHealth = health - damage;
		if (m_nHealth <= 0) {
			if (m_nCollisionDamageEffect == DAMAGE_EFFECT_CHANGE_MODEL ||
				m_nCollisionDamageEffect == DAMAGE_EFFECT_CHANGE_THEN_SMASH)
				bRenderDamaged = true;
			if (bRenderDamaged != 0) {
				m_nHealth = 0;
				bUsesCollision = false;
				BreakEffect(amount, GetPosition(), false);
			} else {
				BreakEffect(amount, GetPosition(), true);
				Destroy();
				CWorld::Remove(this);
				CWorld::RemoveReferencesToDeletedObject(this);
				delete this;
			}
		} else if (!fire)
			BreakEffect(amount, GetPosition(), false);
		return true;
	}
	return false;
}

void
CObject::ObjectDamage(float amount, CColPoint *colpoint)
{
	if (Damage(amount, false))
		return;
	uint8 effect = m_nCollisionDamageEffect;
	if (effect && GetUsesCollision()) {
		if (amount * m_fCollisionDamageMultiplier > 150.0f) {
			switch (effect) {
			case DAMAGE_EFFECT_NONE: break;
			case DAMAGE_EFFECT_CHANGE_MODEL:
				bRenderDamaged = true;
				BreakEffect(amount, GetPosition(), false);
				break;
			case DAMAGE_EFFECT_SPLIT_MODEL: break;
			case DAMAGE_EFFECT_SMASH_COMPLETELY:
				BreakEffect(amount, GetPosition(), true);
				Destroy();
				break;
			case DAMAGE_EFFECT_CHANGE_THEN_SMASH:
				if (bRenderDamaged != 0) {
					BreakEffect(amount, GetPosition(), true);
					Destroy();
				} else {
					bRenderDamaged = true;
					BreakEffect(amount, GetPosition(), false);
				}
				break;
			}
		}
	}
}

void
CObject::RefModelInfo(int32 modelId)
{
	m_nRefModelIndex = modelId;
	CModelInfo::GetModelInfo(modelId)->AddRef();
}

void
CObject::Teleport(CVector pos)
{
	CWorld::Remove(this, 2);
	SetPosition(pos);
	UpdateRW();
	UpdateRslNode();
	CWorld::Add(this);
}

void
CObject::DeleteAllTempObjects()
{
	CObjectPool *pool = CPools::GetObjectPool();
	int32 size = pool->GetSize();
	for (int32 i = 0; i < size; i++) {
		CObject *object = pool->GetSlot(i);
		if (object && object->ObjectCreatedBy == TEMP_OBJECT) {
			CWorld::Remove(object);
			delete object;
		}
	}
}

void
CObject::DeleteAllMissionObjects()
{
	CObjectPool *pool = CPools::GetObjectPool();
	int32 size = pool->GetSize();
	for (int32 i = 0; i < size; i++) {
		CObject *object = pool->GetSlot(i);
		if (object && object->ObjectCreatedBy == MISSION_OBJECT) {
			CWorld::Remove(object);
			delete object;
		}
	}
}

void
CObject::DeleteAllTempObjectsInArea(CVector point, float radius)
{
	CObjectPool *pool = CPools::GetObjectPool();
	int32 size = pool->GetSize();
	for (int32 i = 0; i < size; i++) {
		CObject *object = pool->GetSlot(i);
		if (object && object->ObjectCreatedBy == TEMP_OBJECT &&
			SQR(point.x - object->GetPosition().x) + SQR(point.y - object->GetPosition().y) +
					SQR(point.z - object->GetPosition().z) <
				SQR(radius)) {
			CWorld::Remove(object);
			delete object;
		}
	}
}

bool
IsObjectPointerValid(CObject *object)
{
	if (!IsObjectPointerValid_NotInWorld(object))
		return false;
	if (object->bIsBIGBuilding == 0)
		return object->m_entryInfoList.first != nil;
	return true;
}

bool
IsObjectPointerValid_NotInWorld(CObject *object)
{
	if (object == nil)
		return false;
	int32 index = CPools::GetObjectPool()->GetJustIndex_NoFreeAssert(object);
	return index >= 0 && index <= CPools::GetObjectPool()->GetSize();
}

// Place of a bone in the skeleton of the ped (CPed, 0x1FA7D0)
RslMatrix *
CPed::GetBoneMatrix(int32 bone)
{
	RslTAnimTree *tree = GetAnimTreeFromSkinElementGroup((RslElementGroup *)m_rslObject);
	int32 index = RslTAnimIDGetIndex(tree, bone);
	return RslTAnimTreeGetMatrixArray(tree) + index;
}
