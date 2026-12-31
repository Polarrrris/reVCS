// CRope, CRopes (0x146fc0-0x147950)
#include "tostring.h"
#include "types.h"
#include "ropes.h"
#include "object.h"
#include "world.h"
#include "ped.h"
#include "render.h"
#include "camera.h"
#include "timer.h"
#include "streaming.h"
#include "population.h"
#include "animation.h"
#include "modelindices.h"
#include "modelinfo.h"
#include "vehicle.h"
#include "pools.h"

CRope CRopes::aRopes[NUMROPES];
struct tRopeType {
	int32 type;
	float length;
};
// 486EA0, name ours
static tRopeType gaRopeTypes[] = { { ROPE_NONE, 0.0f }, { ROPE_SWAT, 20.0f }, { ROPE_WINCH1, 4.0f },
	{ ROPE_WINCH2, 6.0f }, { ROPE_WINCH3, 6.0f } };
static float gHookWeight = 0.06f; // 486EC8, names ours: share of the load in the change of speed
static float gLoadWeight = 0.13f; // 486ECC
// clang-format off
static uint16 RopeIndices[64] = {
	0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13, 14, 14, 15, 15, 16,
	16, 17, 17, 18, 18, 19, 19, 20, 20, 21, 21, 22, 22, 23, 23, 24, 24, 25, 25, 26, 26, 27, 27, 28, 28, 29, 29,
	30, 30, 31, 31, 32
};
static uint32 gRopeId = 0; // 3d0310, name ours
// clang-format on

float GetTop(CEntity *entity);
float GetBottom(CEntity *entity);

float
GetRopeLength(int32 type) // 0x225AF0, name ours
{
	return gaRopeTypes[type].length;
}

void
CRopes::Init()
{
	for (int32 i = 0; i < NUMROPES; i++)
		aRopes[i].m_bActive = false;
}

void
CRopes::Update()
{
	for (int32 i = 0; i < NUMROPES; i++)
		if (aRopes[i].m_bActive)
			aRopes[i].Update();
}

void
CRopes::Render()
{
	for (int32 i = 0; i < NUMROPES; i++)
		if (aRopes[i].m_bActive)
			aRopes[i].Render();
}

CRope *
CRopes::FindRope(uint32 id)
{
	for (int32 i = 0; i < NUMROPES; i++)
		if (aRopes[i].m_id == id)
			return &aRopes[i];
	return nil;
}

bool
CRopes::RegisterRope(uint32 id, int32 type, CVector pos, CEntity *owner, bool setUpdateTimer)
{
	int32 i, j;
	for (i = 0; i < NUMROPES; i++) {
		if (aRopes[i].m_bActive && aRopes[i].m_id == id) {
			aRopes[i].m_pos[0] = pos;
			aRopes[i].m_speed[0] = CVector(0.0f, 0.0f, 0.0f);
			aRopes[i].m_bWasRegistered = true;
			aRopes[i].CreateHook();
			return true;
		}
	}
	for (i = 0; i < NUMROPES; i++) {
		if (!aRopes[i].m_bActive) {
			aRopes[i].m_id = id;
			aRopes[i].m_type = type;
			aRopes[i].m_pos[0] = pos;
			aRopes[i].m_pOwner = owner;
			aRopes[i].Init();
			if (setUpdateTimer)
				aRopes[i].m_updateTimer = CTimer::GetTimeInMilliseconds() + 20000;
			else
				aRopes[i].m_updateTimer = 0;
			for (j = 1; j < 32; j++) {
				float segment = GetRopeLength(aRopes[i].m_type) / 32.0f;
				if (j & 1)
					aRopes[i].m_pos[j] = aRopes[i].m_pos[j - 1] + CVector(segment, 0.0f, 0.0f);
				else
					aRopes[i].m_pos[j] = aRopes[i].m_pos[j - 1] - CVector(segment, 0.0f, 0.0f);
				aRopes[i].m_speed[j] = CVector(0.0f, 0.0f, 0.0f);
			}
			aRopes[i].m_bActive = true;
			aRopes[i].CreateHook();
			return true;
		}
	}
	return false;
}

void
CRopes::SetSpeedOfTopNode(uint32 id, CVector speed)
{
	for (int32 i = 0; i < NUMROPES; i++) {
		if (aRopes[i].m_bActive && aRopes[i].m_id == id) {
			aRopes[i].m_speed[0] = speed;
			return;
		}
	}
}

bool
CRopes::FindCoorsAlongRope(uint32 id, float t, CVector *coors)
{
	for (int32 i = 0; i < NUMROPES; i++) {
		if (aRopes[i].m_bActive && aRopes[i].m_id == id) {
			t = FMax(t, 0.0f);
			t = FMin(t, 0.999f);
			float f = t * 31.0f;
			int32 j = f;
			int32 k = j + 1;
			f -= j;
			*coors = aRopes[i].m_pos[j] * (1.0f - f) + aRopes[i].m_pos[k] * f;
			return true;
		}
	}
	return false;
}

CRope::CRope() // 0x226000
{
	m_pHook = nil;
	m_pAttached = nil;
}

void
CRope::Update()
{
	CVector prevPos;
	if (CTimer::GetTimeStep() <= 0.0f)
		return;
	float step = Pow(0.85f, CTimer::GetTimeStep());
	if (!m_bWasRegistered && CTimer::GetTimeInMilliseconds() > m_updateTimer) {
		m_speed[0].z -= 0.0015f * CTimer::GetTimeStep();
		m_pos[0] += m_speed[0] * CTimer::GetTimeStep();
	}
	for (int32 i = 1; i < 32; i++) {
		prevPos = m_pos[i];
		m_pos[i] += m_speed[i] * CTimer::GetTimeStep() * step;
		m_pos[i].z -= 0.05f * CTimer::GetTimeStep();
		float segment = GetRopeLength(m_type) / 32.0f;
		m_pos[i] = m_pos[i - 1] + (m_pos[i] - m_pos[i - 1]) * (segment / (m_pos[i] - m_pos[i - 1]).Magnitude());
		m_speed[i] = (m_pos[i] - prevPos) * (1.0f / CTimer::GetTimeStep());
	}
	if (m_type > ROPE_SWAT)
		UpdateHook();
	if (!m_bWasRegistered && m_pos[0].z < 0.0f)
		Destroy();
	m_bWasRegistered = false;
}

// The hook, or what hangs on it, is at the end of the rope: when the rope is taut, load and helicopter pull at each
// other
void
CRope::UpdateHook()
{
	CPhysical *load;
	float weight;
	m_fLength = FMin(FMax(m_fLength, 0.01f), 0.9f);
	if (m_pAttached) {
		load = (CPhysical *)m_pAttached;
		float mass = load->m_fMass * (1.0f / 1200.0f);
		weight = FMin(gHookWeight + mass * gLoadWeight, 0.5f);
		load->m_nStaticFrames = 0;
		m_pAttached->SetUsesCollision(true);
		m_pHook->SetUsesCollision(false);
	} else {
		load = m_pHook;
		weight = gHookWeight;
		m_pHook->SetUsesCollision(true);
	}
	if (load) {
		CVector end;
		CVector pos = load->GetPosition();
		if (m_pAttached == load)
			pos = *load * CVector(0.0f, 0.0f, GetTop(load) - GetBottom(m_pHook));
		if (SetEnd(pos, &end, 0.1f)) {
			CVector move = end - pos;
			load->SetTranslateOnly(load->GetPosition() + move);
			CVector speed = load->m_vecMoveSpeed;
			CVector hookPos = end;
			CVector ownerPos = m_pos[0] - hookPos;
			CVector ownerSpeed = ((CPhysical *)m_pOwner)->GetSpeed(ownerPos);
			speed -= ownerSpeed;
			CVector dir = hookPos - m_pos[0];
			dir.Normalise();
			float along = DotProduct(dir, speed);
			if (along > 0.0f)
				speed -= dir * along;
			speed += ownerSpeed;
			CVector change = speed - load->m_vecMoveSpeed;
			load->SetMoveSpeed(load->m_vecMoveSpeed + change * (1.0f - weight));
			((CPhysical *)m_pOwner)->SetMoveSpeed(((CPhysical *)m_pOwner)->m_vecMoveSpeed - change * weight);
			if (m_pAttached) {
				CMatrix old(*load);
				CVector up = -dir;
				CVector right;
				right.x = dir.y * load->fz + up.z * load->fy;
				right.y = up.x * load->fz - up.z * load->fx;
				right.z = dir.x * load->fy + up.y * load->fx;
				CVector forward;
				forward.x = up.y * right.z - up.z * right.y;
				forward.y = dir.x * right.z + up.z * right.x;
				forward.z = up.x * right.y - up.y * right.x;
				load->rx = right.x;
				load->ry = right.y;
				load->rz = right.z;
				load->fx = forward.x;
				load->fy = forward.y;
				load->fz = forward.z;
				load->ux = up.x;
				load->uy = up.y;
				load->uz = up.z;
				CMatrix now(*load);
				load->rx = now.rx * 0.1f + old.rx * 0.9f;
				load->ry = now.ry * 0.1f + old.ry * 0.9f;
				load->rz = now.rz * 0.1f + old.rz * 0.9f;
				load->fx = now.fx * 0.1f + old.fx * 0.9f;
				load->fy = now.fy * 0.1f + old.fy * 0.9f;
				load->fz = now.fz * 0.1f + old.fz * 0.9f;
				load->ux = now.ux * 0.1f + old.ux * 0.9f;
				load->uy = now.uy * 0.1f + old.uy * 0.9f;
				load->uz = now.uz * 0.1f + old.uz * 0.9f;
			} else {
				CVector up = -dir;
				CVector right;
				right.x = dir.y * load->fz + up.z * load->fy;
				right.y = up.x * load->fz - up.z * load->fx;
				right.z = dir.x * load->fy + up.y * load->fx;
				CVector forward;
				forward.x = up.y * right.z - up.z * right.y;
				forward.y = dir.x * right.z + up.z * right.x;
				forward.z = up.x * right.y - up.y * right.x;
				load->rx = right.x;
				load->ry = right.y;
				load->rz = right.z;
				load->fx = forward.x;
				load->fy = forward.y;
				load->fz = forward.z;
				load->ux = up.x;
				load->uy = up.y;
				load->uz = up.z;
			}
			load->UpdateRW();
			if (load->GetIsStatic()) {
				load->SetIsStatic(false);
				load->AddToMovingList();
			}
		}
		if (m_pAttached) {
			CMatrix matrix(*m_pAttached);
			m_pHook->SetMoveSpeed(((CPhysical *)m_pAttached)->m_vecMoveSpeed);
			CVector pos = *m_pAttached * CVector(0.0f, 0.0f, GetTop(m_pAttached) - GetBottom(m_pHook));
			matrix.GetPosition() = pos;
			*(CMatrix *)m_pHook = matrix;
		}
		if (m_pHook && m_pHook->GetIsStatic()) {
			m_pHook->SetIsStatic(false);
			m_pHook->AddToMovingList();
		}
	}
	if (m_pAttached) {
		if (!m_pAttached->bCanHangOnRope)
			ReleaseAttached();
		if (m_pAttached && m_pAttached->bRenderScorched)
			ReleaseAttached();
		if (m_pAttached && m_pAttached->IsVehicle() && ((CVehicle *)m_pAttached)->m_vehType == VEHICLE_TYPE_BIKE &&
			((CVehicle *)m_pAttached)->pDriver)
			ReleaseAttached();
	} else if (m_nAttachDelay)
		m_nAttachDelay--;
	else {
		AttachVehicle();
		AttachObject();
	}
}

void
CRope::AttachVehicle()
{
	CVehiclePool *pool = CPools::GetVehiclePool();
	int32 i = pool->GetSize();
	while (i--) {
		CVehicle *vehicle = pool->GetSlot(i);
		if (vehicle && vehicle->bCanHangOnRope &&
			(vehicle->GetVehicleType() == VEHICLE_TYPE_CAR || vehicle->GetVehicleType() == VEHICLE_TYPE_BIKE) &&
			!vehicle->bRenderScorched) {
			CVector hookPos = m_pos[31];
			CVector top = *vehicle * CVector(0.0f, 0.0f, GetTop(vehicle));
			float distance = (top - hookPos).Magnitude();
			if (distance < 1.5f) {
				m_pAttached = vehicle;
				vehicle->RegisterReference(&m_pAttached);
				((CPhysical *)m_pAttached)->bIsHangingOnRope = true;
				if (vehicle->GetStatus() == STATUS_SIMPLE)
					vehicle->SetStatus(STATUS_PHYSICS);
				m_pHook->SetTranslateOnly(*m_pAttached * CVector(0.0f, 0.0f, GetTop(vehicle)));
				m_pHook->SetUsesCollision(false);
				float height = hookPos.z - top.z;
				if (height > 0.0f) {
					float length = GetRopeLength(m_type);
					float segment = length / 32.0f;
					m_fLength = FMax(0.01f, m_fLength - height / length - segment / length);
				}
				return;
			}
		}
	}
}

void
CRope::Render()
{
	if (!TheCamera.IsSphereVisible(m_pos[16], 20.0f))
		return;
	for (int32 i = 0; i < 32; i++) {
		TempVertexBuffer[i].SetRGBA(128, 128, 128, 100);
		TempVertexBuffer[i].SetPos(m_pos[i].x, m_pos[i].y, m_pos[i].z);
	}
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)true);
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, nil);
	if (Draw3DBegin(TempVertexBuffer, 32, nil, 24)) {
		REPLAY(ReplayKey((uintptr)this);)
		Draw3DIndexedPrimitive(rslPRIMTYPEPOLYLINE, RopeIndices, 62);
		REPLAY(ReplayKey(0);)
		Draw3DEnd();
	}
}

bool
CRopes::CreateRopeWithSwatComingDown(CVector pos)
{
	if (!CStreaming::HasModelLoaded(MI_SWAT))
		return false;
	if (RegisterRope(gRopeId + 100, ROPE_SWAT, pos, nil, true)) {
		CCopPed *swat = (CCopPed *)CPopulation::AddPed(PEDTYPE_COP, COP_HELI_SWAT, pos, 0, true);
		swat->bUsesCollision = false;
		swat->m_pRopeEntity = (CEntity *)1;
		swat->m_nRopeID = 100 + gRopeId;
		CAnimManager::Instance()->BlendAnimation(
			(RslElementGroup *)swat->m_rslObject, ASSOCGRP_STD, ANIM_STD_ABSEIL, 4.0f);
		gRopeId = (gRopeId + 1) & 0xFF;
	} else
		return false;
	return true;
}

void
CRope::CreateHook()
{
	int32 model;
	if (m_pHook)
		return;
	switch (m_type) {
	case ROPE_WINCH1: model = gpModelIndices->MI_ROPE[2]; break;
	case ROPE_WINCH2: model = gpModelIndices->MI_ROPE[0]; break;
	case ROPE_WINCH3: model = gpModelIndices->MI_ROPE[1]; break;
	default: return;
	}
	m_pHook = new CObject(model, true);
	if (m_pHook)
		m_pHook->RegisterReference((CEntity **)&m_pHook);
	m_pHook->SetTranslateOnly(m_pos[31]);
	m_pHook->ObjectCreatedBy = 5;
	m_pHook->SetUsesCollision(true);
	m_pHook->SetStatus(STATUS_PHYSICS);
	CWorld::Add(m_pHook);
	m_pHook->SetIsStatic(false);
	m_pHook->AddToMovingList();
	m_pAttached = nil;
	m_nAttachDelay = 0;
}

void
CRope::Init()
{
	m_speed[0] = CVector(0.0f, 0.0f, 0.0f);
	m_fLength = 0.5f;
	m_pHook = nil;
	m_bWasRegistered = true;
	m_pAttached = nil;
	m_unk = false;
}

void
CRope::Destroy()
{
	m_type = ROPE_NONE;
	if (m_pAttached)
		ReleaseAttached();
	if (m_pHook) {
		CWorld::Remove(m_pHook);
		delete m_pHook;
		m_pHook = nil;
	}
	m_bActive = false;
}

void
CRope::ReleaseAttached()
{
	if (m_pAttached) {
		((CPhysical *)m_pAttached)->bIsHangingOnRope = false;
		m_pAttached = nil;
	}
	m_pHook->SetUsesCollision(true);
	m_nAttachDelay = 60;
}

float
GetTop(CEntity *entity) // 0x2277D8, name ours
{
	return CModelInfo::GetColModel(entity->GetModelIndex())->boundingBox.max.z;
}

float
GetBottom(CEntity *entity) // 0x227800, name ours
{
	return CModelInfo::GetColModel(entity->GetModelIndex())->boundingBox.min.z;
}

bool
CRope::SetEnd(CVector pos, CVector *end, float unused)
{
	float segment = GetRopeLength(m_type) / 32.0f;
	float maxLength = segment * 31.0f;
	CVector first = m_pos[0];
	CVector dist = pos - first;
	float length = dist.Magnitude();
	m_pos[31] = pos;
	if (length < maxLength) {
		for (int32 i = 0, last = 0; i < 6; i++) {
			int32 j;
			//! MAYBE: the limit is written this way for the match
			for (j = 31; j > last + 1; j--) {
				CVector prev = m_pos[j - 1];
				float distance = (m_pos[j] - m_pos[j - 1]).Magnitude();
				if (distance > segment) {
					m_pos[j - 1] =
						m_pos[j] + (m_pos[j - 1] - m_pos[j]) * (segment / (m_pos[j] - m_pos[j - 1]).Magnitude());
					m_speed[j - 1] = (m_pos[j - 1] - prev) * (1.0f / CTimer::GetTimeStep());
				} else
					j = 0;
			}
			for (int32 j = 1; j < 31; j++) {
				CVector cur = m_pos[j];
				float distance = (m_pos[j] - m_pos[j - 1]).Magnitude();
				if (distance > segment)
					m_pos[j] =
						m_pos[j - 1] + (m_pos[j] - m_pos[j - 1]) * (segment / (m_pos[j] - m_pos[j - 1]).Magnitude());
			}
		}
		int32 j = 31, last = 1;
		for (; j > last; j--) {
			CVector prev = m_pos[j - 1];
			float distance = (m_pos[j] - m_pos[j - 1]).Magnitude();
			if (distance > segment)
				m_pos[j - 1] = m_pos[j] + (m_pos[j - 1] - m_pos[j]) * (segment / (m_pos[j] - m_pos[j - 1]).Magnitude());
			else
				return false;
		}
		return false;
	}
	*end = first + dist * (maxLength / length);
	for (int32 j = 1; j < 32; j++) {
		dist.Normalise();
		dist *= segment;
		m_pos[j] = first + dist * j;
	}
	return true;
}

void
CRope::AttachObject()
{
	if (m_pAttached)
		return;
	CObjectPool *pool = CPools::GetObjectPool();
	int32 i = pool->GetSize();
	while (i--) {
		CObject *object = pool->GetSlot(i);
		if (object && object->bCanHangOnRope && object != m_pHook) {
			CVector top = *object * CVector(0.0f, 0.0f, GetTop(object));
			CVector hookPos = m_pos[31];
			CVector bottom(0.0f, 0.0f, GetBottom(m_pHook));
			CMatrix matrix(*m_pHook);
			matrix.px = matrix.py = matrix.pz = 0.0f;
			hookPos += matrix * bottom;
			float distance = (top - hookPos).Magnitude();
			if (distance < 1.5f) {
				m_pAttached = object;
				if (m_pAttached)
					object->RegisterReference(&m_pAttached);
				((CPhysical *)m_pAttached)->bIsHangingOnRope = true;
				m_pHook->SetTranslateOnly(*m_pAttached * CVector(0.0f, 0.0f, GetTop(object) - GetBottom(m_pHook)));
				m_pHook->SetUsesCollision(false);
				if (m_pAttached->GetIsStatic()) {
					m_pAttached->SetIsStatic(false);
					((CPhysical *)m_pAttached)->AddToMovingList();
				}
				m_pAttached->SetStatus(STATUS_PHYSICS);
				m_pAttached->SetUsesCollision(true);
				object->DettachObjectFromEntity();
				float height = hookPos.z - top.z;
				if (height > 0.0f) {
					float length = GetRopeLength(m_type);
					float segment = GetRopeLength(m_type) / 32.0f;
					m_fLength = FMax(0.01f, m_fLength - height / length - segment / length);
				}
				return;
			}
		}
	}
}
