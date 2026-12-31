// The two inline functions of CAutoPilot. AutoPilot.cpp expands them, CarCtrl.cpp calls link-once copies (0x47FC60,
// 0x47FCC8): it must see them only behind its last use, so it includes this file at its end. File and place ours
#pragma once
#include "autopilot.h"
#include "timer.h"
// 0x47FC60
inline float
CAutoPilot::GetCurveProgress()
{
	float timeInCurve = (float)CTimer::GetTimeInMilliseconds() - m_nTimeEnteredCurve;
	return timeInCurve / m_nTimeToSpendOnCurrentCurve;
}
// 0x47FCC8
inline void
CAutoPilot::CalculateCurveTime()
{
	m_nTimeToSpendOnCurrentCurve = m_fCurveLength / m_fMaxTrafficSpeed * 1000.0f;
}
