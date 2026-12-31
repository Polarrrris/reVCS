#include "tostring.h"
#include "vehicle.h"

CRideAnimData::CRideAnimData()
{
	m_animGroup = (AssocGroupId)0;
	m_fWheelAngle = 0.0f;
	m_fLeanLRAngle = 0.0f;
	m_fLeanLRAngle2 = 0.0f;
	m_fLeanInput = 0.0f;
	m_fPedLeanAmountLR = 0.0f;
	m_fPedLeanAmountUD = 0.0f;
}

CRideAnimData::~CRideAnimData() {}
