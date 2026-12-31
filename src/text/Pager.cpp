// CPager: messages of the pager. Names after Vice City
#include "formats.h"
#include "onscreentimer.h"
#include "messages.h"
#include "hud.h"
#include "timer.h"
#include "camera.h"

void
CPager::Init()
{
	for (int32 i = 0; i < NUMPAGERMESSAGES; i++)
		m_messages[i].m_pText = nil;
	m_nNumDisplayLetters = 25;
}

void
CPager::Process()
{
	if (m_messages[0].m_pText != nil && m_messages[0].m_nCurrentPosition >= m_messages[0].m_nStringLength) {
		m_messages[0].m_pText = nil;
		int16 i = 0;
		while (i < NUMPAGERMESSAGES - 1 && m_messages[i + 1].m_pText != nil) {
			m_messages[i] = m_messages[i + 1];
			i++;
		}
		m_messages[i].m_pText = nil;
		if (m_messages[0].m_pText != nil)
			CMessages::AddToPreviousBriefArray(m_messages[0].m_pText, m_messages[0].m_nNumber[0],
				m_messages[0].m_nNumber[1], m_messages[0].m_nNumber[2], m_messages[0].m_nNumber[3],
				m_messages[0].m_nNumber[4], m_messages[0].m_nNumber[5], nil);
	}
	Display();
	if (m_messages[0].m_pText != nil) {
		if (TheCamera.m_WideScreenOn == true || !CHud::Instance()->GetWantsToDrawHud() ||
			CHud::Instance()->GetBigMessage(0)[0] || CHud::Instance()->GetBigMessage(2)[0])
			RestartCurrentMessage();
		else if (CTimer::GetTimeInMilliseconds() > m_messages[0].m_nTimeToChangePosition) {
			m_messages[0].m_nTimeToChangePosition = CTimer::GetTimeInMilliseconds() + m_messages[0].m_nSpeedMs;
			m_messages[0].m_nCurrentPosition++;
		}
	}
}

void
CPager::Display()
{
	uint16 outstr1[256];
	uint16 outstr2[256];
	uint16 i = 0;
	if (m_messages[0].m_pText != nil) {
		CMessages::InsertNumberInString(m_messages[0].m_pText, m_messages[0].m_nNumber[0], m_messages[0].m_nNumber[1],
			m_messages[0].m_nNumber[2], m_messages[0].m_nNumber[3], m_messages[0].m_nNumber[4],
			m_messages[0].m_nNumber[5], outstr1);
		bool end = false;
		while (i < m_nNumDisplayLetters && !end) {
			int32 pos = m_messages[0].m_nCurrentPosition + i;
			if (pos < 0) {
				outstr2[i] = ' ';
				i++;
			} else if (outstr1[pos] != '\0') {
				outstr2[i] = outstr1[pos];
				i++;
			} else
				end = true;
		}
	}
	outstr2[i] = '\0';
	CHud::Instance()->SetPagerMessage(outstr2);
}

void
CPager::AddMessage(uint16 *text, uint16 speed, uint16 priority, uint16 unused)
{
	bool added = false;
	uint16 length = CMessages::GetWideStringLength(text);
	int16 i = 0;
	while (!added && i < NUMPAGERMESSAGES) {
		if (m_messages[i].m_pText == nil) {
			m_messages[i].m_pText = text;
			m_messages[i].m_nSpeedMs = speed;
			m_messages[i].m_nPriority = priority;
			m_messages[i].unused = unused;
			m_messages[i].m_nCurrentPosition = -(m_nNumDisplayLetters + 10);
			m_messages[i].m_nTimeToChangePosition = CTimer::GetTimeInMilliseconds() + speed;
			m_messages[i].m_nStringLength = length;
			m_messages[i].m_nNumber[0] = -1;
			m_messages[i].m_nNumber[1] = -1;
			m_messages[i].m_nNumber[2] = -1;
			m_messages[i].m_nNumber[3] = -1;
			m_messages[i].m_nNumber[4] = -1;
			m_messages[i].m_nNumber[5] = -1;
			added = true;
		} else if (m_messages[i].m_nPriority < priority) {
			for (int16 j = NUMPAGERMESSAGES - 1; j > i; j--)
				m_messages[j] = m_messages[j - 1];
			m_messages[i].m_pText = text;
			m_messages[i].m_nSpeedMs = speed;
			m_messages[i].m_nPriority = priority;
			m_messages[i].unused = unused;
			m_messages[i].m_nCurrentPosition = -(m_nNumDisplayLetters + 10);
			m_messages[i].m_nTimeToChangePosition = CTimer::GetTimeInMilliseconds() + speed;
			m_messages[i].m_nStringLength = length;
			m_messages[i].m_nNumber[0] = -1;
			m_messages[i].m_nNumber[1] = -1;
			m_messages[i].m_nNumber[2] = -1;
			m_messages[i].m_nNumber[3] = -1;
			m_messages[i].m_nNumber[4] = -1;
			m_messages[i].m_nNumber[5] = -1;
			added = true;
		}
		if (added && i == 0)
			CMessages::AddToPreviousBriefArray(m_messages[0].m_pText, m_messages[0].m_nNumber[0],
				m_messages[0].m_nNumber[1], m_messages[0].m_nNumber[2], m_messages[0].m_nNumber[3],
				m_messages[0].m_nNumber[4], m_messages[0].m_nNumber[5], nil);
		i++;
	}
}

void
CPager::AddMessageWithNumber(uint16 *text, int32 n1, int32 n2, int32 n3, int32 n4, int32 n5, int32 n6, uint16 speed,
	uint16 priority, uint16 unused)
{
	uint16 string[512];
	bool added = false;
	CMessages::InsertNumberInString(text, n1, n2, n3, n4, n5, n6, string);
	uint16 length = CMessages::GetWideStringLength(string);
	int16 i = 0;
	while (!added && i < NUMPAGERMESSAGES) {
		if (m_messages[i].m_pText == nil) {
			m_messages[i].m_pText = text;
			m_messages[i].m_nSpeedMs = speed;
			m_messages[i].m_nPriority = priority;
			m_messages[i].unused = unused;
			m_messages[i].m_nCurrentPosition = -(m_nNumDisplayLetters + 10);
			m_messages[i].m_nTimeToChangePosition = CTimer::GetTimeInMilliseconds() + speed;
			m_messages[i].m_nStringLength = length;
			m_messages[i].m_nNumber[0] = n1;
			m_messages[i].m_nNumber[1] = n2;
			m_messages[i].m_nNumber[2] = n3;
			m_messages[i].m_nNumber[3] = n4;
			m_messages[i].m_nNumber[4] = n5;
			m_messages[i].m_nNumber[5] = n6;
			added = true;
		} else if (m_messages[i].m_nPriority < priority) {
			for (int16 j = NUMPAGERMESSAGES - 1; j > i; j--)
				m_messages[j] = m_messages[j - 1];
			m_messages[i].m_pText = text;
			m_messages[i].m_nSpeedMs = speed;
			m_messages[i].m_nPriority = priority;
			m_messages[i].unused = unused;
			m_messages[i].m_nCurrentPosition = -(m_nNumDisplayLetters + 10);
			m_messages[i].m_nTimeToChangePosition = CTimer::GetTimeInMilliseconds() + speed;
			m_messages[i].m_nStringLength = length;
			m_messages[i].m_nNumber[0] = n1;
			m_messages[i].m_nNumber[1] = n2;
			m_messages[i].m_nNumber[2] = n3;
			m_messages[i].m_nNumber[3] = n4;
			m_messages[i].m_nNumber[4] = n5;
			m_messages[i].m_nNumber[5] = n6;
			added = true;
		}
		if (added && i == 0)
			CMessages::AddToPreviousBriefArray(m_messages[0].m_pText, m_messages[0].m_nNumber[0],
				m_messages[0].m_nNumber[1], m_messages[0].m_nNumber[2], m_messages[0].m_nNumber[3],
				m_messages[0].m_nNumber[4], m_messages[0].m_nNumber[5], nil);
		i++;
	}
}

void
CPager::ClearMessages()
{
	for (int32 i = 0; i < NUMPAGERMESSAGES; i++)
		m_messages[i].m_pText = nil;
}

void
CPager::RestartCurrentMessage()
{
	if (m_messages[0].m_pText != nil) {
		m_messages[0].m_nCurrentPosition = -(m_nNumDisplayLetters + 10);
		m_messages[0].m_nTimeToChangePosition = CTimer::GetTimeInMilliseconds() + m_messages[0].m_nSpeedMs;
	}
}
