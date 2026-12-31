// The places of the peds that follow in a formation
#include "tostring.h"
#include "ped.h"
#include "general.h"
#include "pools.h"

void
CPed::SetFormation(eFormation type)
{
	switch (m_pedFormation) {
	case FORMATION_UNDEFINED:
	case FORMATION_REAR:
	case FORMATION_REAR_LEFT:
	case FORMATION_REAR_RIGHT:
	case FORMATION_FRONT_LEFT:
	case FORMATION_FRONT_RIGHT:
	case FORMATION_LEFT:
	case FORMATION_RIGHT: break;
	default: Error("Unknown formation type, PedAI.cpp"); break;
	}
	m_pedFormation = type;
}

CVector
CPed::GetFormationPosition()
{
	if (m_pedInObjective == NULL)
		return GetPosition();
	if (m_pedInObjective->GetPedState() == PED_DEAD) {
		if (m_pedInObjective->m_pedInObjective == NULL) {
			m_pedInObjective = NULL;
			return GetPosition();
		}
		m_pedInObjective = m_pedInObjective->m_pedInObjective;
	}
	CVector leaderPos = m_pedInObjective->GetPosition();
	CVector formationOffset;
	CVector result;
	float offset = 1.75f * (1.0f + CGeneral::GetRandomNumberInRange(0.0f, 0.25f));
	switch (m_pedFormation) {
	case FORMATION_FRONT: formationOffset = CVector(0.0f, offset, 0.0f); break;
	case FORMATION_REAR: formationOffset = CVector(0.0f, -offset, 0.0f); break;
	case FORMATION_FRONT_LEFT: formationOffset = CVector(-offset, offset, 0.0f); break;
	case FORMATION_FRONT_RIGHT: formationOffset = CVector(offset, offset, 0.0f); break;
	case FORMATION_REAR_LEFT: formationOffset = CVector(-offset, -offset, 0.0f); break;
	case FORMATION_REAR_RIGHT: formationOffset = CVector(offset, -offset, 0.0f); break;
	case FORMATION_LEFT: formationOffset = CVector(-offset, 0.0f, 0.0f); break;
	case FORMATION_RIGHT: formationOffset = CVector(offset, 0.0f, 0.0f); break;
	case FORMATION_UNDEFINED:
	default: formationOffset = CVector(0.0f, 0.0f, 0.0f); break;
	}
	result = Multiply3x3(m_pedInObjective->GetMatrix(), formationOffset) + leaderPos;
	return result;
}
