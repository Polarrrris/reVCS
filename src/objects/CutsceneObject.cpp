// CutsceneObject.cpp (SetupLighting and RemoveLighting stand in Renderer.cpp)
#include "tostring.h"
#include "object.h"
#include "animation.h"
#include "timer.h"
#include "world.h"
RslTAnimTree *GetAnimTreeFromElementGroup(RslElementGroup *group);
RslMatrix *RslNodeGetLTM(RslNode *node);

CCutsceneObject::CCutsceneObject() : m_vecOffset(0.0f, 0.0f, 0.0f), m_vecMoved(0.0f, 0.0f, 0.0f)
{
	m_status = STATUS_SIMPLE;
	bUsesCollision = false;
	bStreamingDontDelete = true;
	bIsStatic = false;
	ObjectCreatedBy = CUTSCENE_OBJECT;
	m_pAttachNode = nil;
	m_pAttachTo = nil;
}

CCutsceneObject::~CCutsceneObject() {}

void
CCutsceneObject::SetModelIndex(uint32 id)
{
	CEntity::SetModelIndex(id);
	if (RslObjectGetType(m_rslObject) == 2) {
		RslAnimBlendElementGroupInit((RslElementGroup *)m_rslObject);
		RslElementGroupGetAnimBlend((RslElementGroup *)m_rslObject)->velocity3d = &m_vecMoveSpeed;
		RslElementGroupGetAnimBlend((RslElementGroup *)m_rslObject)->nodes->flag |=
			AnimBlendNodeData::VELOCITY_EXTRACTION_3D;
	}
}

void
CCutsceneObject::CreateShadow()
{
}

void
CCutsceneObject::ProcessControl()
{
	if (m_pAttachNode && m_pAttachTo && !bWasPostponed) {
		// wait until the entity it hangs on has been processed
		SetWasPostponed(true);
		return;
	}

	CPhysical::ProcessControl();
	if (m_pAttachNode) {
		if (m_pAttachTo) {
			m_pAttachTo->UpdateRslTAnim();
			RslMatrix *matrices =
				RslTAnimTreeGetMatrixArray(GetAnimTreeFromElementGroup((RslElementGroup *)m_pAttachTo->m_rslObject));
			GetMatrix() = CMatrix(&matrices[m_attachMatrix], false);
			bWasPostponed = false;
		} else
			GetMatrix() = CMatrix(RslNodeGetLTM(m_pAttachNode), false);
	} else {
		if (CTimer::GetTimeStep() < 0.5f)
			SetMoveSpeed(2.0f * GetMoveSpeed());
		else
			SetMoveSpeed(GetMoveSpeed() / CTimer::GetTimeStep());
		CVector pos;
		m_vecMoved += GetMoveSpeed() * CTimer::GetTimeStep();
		pos = m_vecOffset + m_vecMoved;
		px = pos.x;
		py = pos.y;
		pz = pos.z;
	}
}

void
CCutsceneObject::PreRender()
{
	if (m_pAttachNode) {
		if (m_pAttachTo) {
			RslMatrix *matrix =
				RslTAnimTreeGetMatrixArray(GetAnimTreeFromElementGroup((RslElementGroup *)m_pAttachTo->m_rslObject)) +
				m_attachMatrix;
			GetMatrix() = CMatrix(matrix, false);
		} else
			GetMatrix() = CMatrix(RslNodeGetLTM(m_pAttachNode), false);
	}
	if (RslObjectGetType(m_rslObject) == 2)
		UpdateRslTAnim();

	CVector pos = GetPosition();
	pos.z += 0.5f;
	CColPoint point;
	CEntity *entity;
	// the result is not used
	CWorld::ProcessVerticalLine(pos, pos.z - 5.0f, point, entity, true, false, false, false, false, false, nil);
}

bool
CCutsceneObject::IsCutsceneObject()
{
	return true;
}
