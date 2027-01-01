// SCROLLING_ITEM (0x1568f8-0x157fc0): the statistics or the last texts of the mission, running over the screen
#include "tinyxml.h"
#include "tostring.h"
#include "custommenuitems.h"
#include "menu.h"
#include "font.h"
#include "fontface.h"
#include "statlines.h"
#include "messages.h"
#include "menunames.h"
#include "pad.h"
#ifdef LCS_LIBRW
#include "../extras/pcmenu.h"
#endif

#define STICK_LIMIT 5.0f

static inline float
ScaleSpeed(float speed, float stick)
{
	float scale = speed * (3.5f / 123.0f);
	return scale * stick;
}

cScrollingMenuItem::cScrollingMenuItem()
	: m_scrollType(SCROLL_RIGHT), m_source(TEXT_SOURCE_NONE), m_offset(0.0f), m_speed(0.8f), m_handSpeed(2.25f),
	  m_spacing(8), m_numLines(0), m_fontHeight(8)
{
}

cScrollingMenuItem::~cScrollingMenuItem()
{
	m_places.erase_elements();
	unk_108.erase_elements();
	m_wraps.erase_elements();
}

void
cScrollingMenuItem::Update()
{
	int32 wraps = 0;

	if (m_source != TEXT_SOURCE_STATS_TITLES && m_source != TEXT_SOURCE_STATS_VALUES && m_scrollType != SCROLL_LEFT) {
		cTextRect rect(m_x, m_y, (float)m_x + (float)m_width, (float)m_y + (float)m_height);
		SetTextState();
		for (uint16 i = 0; i < m_numLines; i++)
			wraps += m_wraps[i];
	}
	if (cMenu::Instance()->TabsHaveFocus() == true REPLAY(|| DoTextsRun())) {
		if (m_scrollType == SCROLL_BY_HAND)
			m_offset = (int32)(m_height + m_spacing - (m_numLines * (m_spacing + m_fontHeight) + wraps * m_fontHeight));
		else
			m_offset += m_speed;
	} else
		HandlePad();

	float limit = 0.0f;
	if (m_scrollType == SCROLL_UP || m_scrollType == SCROLL_DOWN)
		limit = m_numLines * (m_fontHeight + m_spacing) + wraps * m_fontHeight + (m_y + m_height);
	if (m_scrollType == SCROLL_LEFT || m_scrollType == SCROLL_RIGHT) {
		for (uint32 i = 0; i < m_numLines; i++)
			limit += m_places[i];
		limit += m_width;
	}
	if (m_scrollType != SCROLL_BY_HAND) {
		if (m_offset > limit) {
			Open();
			m_offset = 0.0f;
		} else if (m_offset < 0.0f)
			m_offset = limit;
	}
}

void
cScrollingMenuItem::Draw()
{
	uint32 wraps = 0;
	int32 x = 0, y = 0;

	SetTextState();
	cTextRect rect(m_x, m_y, (float)m_x + (float)m_width, (float)m_y + (float)m_height);
	cColour colour = CFont::GetColour();
	for (uint32 i = 0; i < m_numLines; i++) {
		GetPosition(i, &x, &y, wraps);
		if (x > 0 && x < 480 && y > 0 && y < 272)
			CFont::PrintString(GetLine(i), x, y, colour, rect, true);
		wraps += m_wraps[i];
	}
}

void
cScrollingMenuItem::Open()
{
	if (m_source == TEXT_SOURCE_BRIEF)
		m_offset = 0.0f;
	m_numLines = GetNumLines();
	CountWraps();
}

bool
cScrollingMenuItem::Load(TiXmlElement *element)
{
	if (!cMenuItem::Load(element))
		return false;

	TiXmlElement *child;
	const char *text;
	child = element->FirstChildElement(GetMenuTag(MENUTAG_SCROLL_SOURCE, 0).c_str());
	if (child) {
		text = child->Attribute(GetMenuTag(MENUTAG_VALUE, 0).c_str());
		if (text)
			m_source = GetTextSource(_STL::string(text));
	}
	child = element->FirstChildElement(GetMenuTag(MENUTAG_SCROLL_SPEED, 0).c_str());
	if (child) {
		text = child->Attribute(GetMenuTag(MENUTAG_VALUE, 0).c_str());
		if (text)
			m_speed = atof(text);
	}
	child = element->FirstChildElement(GetMenuTag(MENUTAG_SCROLL_HAND_SPEED, 0).c_str());
	if (child) {
		text = child->Attribute(GetMenuTag(MENUTAG_VALUE, 0).c_str());
		if (text)
			m_handSpeed = atof(text);
	}
	child = element->FirstChildElement(GetMenuTag(MENUTAG_SCROLL_SPACING, 0).c_str());
	if (child) {
		text = child->Attribute(GetMenuTag(MENUTAG_VALUE, 0).c_str());
		if (text)
			m_spacing = atoi(text);
	}
	child = element->FirstChildElement(GetMenuTag(MENUTAG_SCROLL_TYPE, 0).c_str());
	if (child) {
		text = child->Attribute(GetMenuTag(MENUTAG_VALUE, 0).c_str());
		if (text)
			m_scrollType = atoi(text);
	}
	SetTextState();
	m_fontHeight = CFont::GetLineHeight();
	SetPlaces();
	return true;
}

void
cScrollingMenuItem::GetPosition(uint16 line, int32 *px, int32 *py, uint16 wraps)
{
	uint16 x = 0;
	uint16 y = 0;

	if (m_scrollType == SCROLL_UP) {
		x = m_x;
		y = (int32)(m_y + m_height - m_offset) + (line * (m_fontHeight + m_spacing) + wraps * m_fontHeight);
	} else if (m_scrollType == SCROLL_DOWN) {
		x = m_x;
		y = (int32)(m_y + m_offset) - (line * (m_fontHeight + m_spacing) + wraps * m_fontHeight);
	} else if (m_scrollType == SCROLL_LEFT) {
		x = m_x + m_width - m_offset;
		x = x + m_places[line];
		y = m_y;
	} else if (m_scrollType == SCROLL_RIGHT) {
		x = m_x + m_offset;
		x = x - m_places[line];
		y = m_y;
	} else if (m_scrollType == SCROLL_BY_HAND) {
		x = m_x;
		y = m_y;
		y += line * (m_fontHeight + m_spacing) + wraps * m_fontHeight;
		y += m_offset;
	}
	*px = x;
	*py = y;
}

static inline int32
GetNumBriefs()
{
	int32 n;
	for (n = 0; n < NUMPREVIOUSBRIEFS; n++)
		if (CMessages::PreviousBriefs[n].m_pText == nil)
			break;
	return n;
}

uint16 *
cScrollingMenuItem::GetLine(uint16 line)
{
	switch (m_source) {
	case TEXT_SOURCE_NONE: return 0;
	case TEXT_SOURCE_STATS_TITLES: CMenuManager::ConstructStatLine(line); return gUString;
	case TEXT_SOURCE_STATS_VALUES: CMenuManager::ConstructStatLine(line); return gUString2;
	case TEXT_SOURCE_BRIEF: {
		line = GetNumBriefs() - line - 1;
		CMessages::InsertNumberInString(CMessages::PreviousBriefs[line].m_pText,
			CMessages::PreviousBriefs[line].m_nNumber[0], CMessages::PreviousBriefs[line].m_nNumber[1],
			CMessages::PreviousBriefs[line].m_nNumber[2], CMessages::PreviousBriefs[line].m_nNumber[3],
			CMessages::PreviousBriefs[line].m_nNumber[4], CMessages::PreviousBriefs[line].m_nNumber[5], gUString2);
		CMessages::InsertPlayerControlKeysInString(gUString2);
		CMessages::InsertStringInString(gUString2, CMessages::PreviousBriefs[line].m_pString);
		return gUString2;
	}
	}
	return nil;
}

uint16
cScrollingMenuItem::GetNumLines()
{
	switch (m_source) {
	case TEXT_SOURCE_NONE: return 0;
	case TEXT_SOURCE_STATS_TITLES:
	case TEXT_SOURCE_STATS_VALUES: return CMenuManager::ConstructStatLine(0x7FFFFFFF);
	case TEXT_SOURCE_BRIEF: return GetNumBriefs();
	}
	return 0;
}

float
cScrollingMenuItem::GetLineWidth(uint16 line)
{
	uint16 *str = GetLine(line);
	return CFont::GetLineWidth(str, nil, 0, cTextRect(0.0f, 0.0f, 478.0f, 270.0f), true);
}

float
cScrollingMenuItem::GetPlace(uint16 line)
{
	float place = 0.0f;
	for (int32 i = 0; i < line; i++) {
		place += GetLineWidth(i);
		place += m_spacing;
	}
	return place;
}

void
cScrollingMenuItem::SetPlaces()
{
	SetTextState();
	m_places.erase_elements();
	m_numLines = GetNumLines();
	for (uint32 i = 0; i < m_numLines; i++)
		m_places.push_back(GetPlace(i));
	unk_108.clear();
}

// The left button of the cross counts like the stick to the right
void
cScrollingMenuItem::HandlePad()
{
	bool left = false;
	bool right = false;
	bool up = false;
	bool down = false;
	float speed = m_handSpeed;

	if (gbControllerMessageShown)
		return;
	if (CPad::GetPad(0)->GetAnalogueUpDown() > STICK_LIMIT) {
		down = true;
		speed = ScaleSpeed(speed, CPad::GetPad(0)->GetAnalogueUpDown() - STICK_LIMIT);
	} else if (CPad::GetPad(0)->GetAnalogueUpDown() < -STICK_LIMIT) {
		up = true;
		speed = ScaleSpeed(speed, CPad::GetPad(0)->GetAnalogueUpDown() + STICK_LIMIT);
	} else if (CPad::GetPad(0)->GetAnalogueLeftRight() > STICK_LIMIT) {
		right = true;
		speed = ScaleSpeed(speed, CPad::GetPad(0)->GetAnalogueLeftRight() - STICK_LIMIT);
	} else if (CPad::GetPad(0)->GetAnalogueLeftRight() < -STICK_LIMIT) {
		left = true;
		speed = ScaleSpeed(speed, CPad::GetPad(0)->GetAnalogueLeftRight() + STICK_LIMIT);
	} else if (CPad::GetPad(0)->NewState.DPadDown)
		down = true;
	else if (CPad::GetPad(0)->NewState.DPadUp) {
		up = true;
		speed = -speed;
	} else if (CPad::GetPad(0)->NewState.DPadLeft)
		right = true;
	else if (CPad::GetPad(0)->NewState.DPadRight)
		left = true;

	switch (m_scrollType) {
	case SCROLL_LEFT:
	case SCROLL_RIGHT:
		if (right || left)
			m_offset -= speed;
		break;
	case SCROLL_UP:
	case SCROLL_DOWN:
	case SCROLL_BY_HAND:
		if (up || down)
			m_offset -= speed;
		break;
	}
}

void
cScrollingMenuItem::CountWraps()
{
	int32 lines = 0;

	SetTextState();
	cTextRect rect(m_x, m_y, (float)m_x + (float)m_width, (float)m_y + (float)m_height);
	m_wraps.erase_elements();
	if (m_numLines == 0) {
		m_numLines = GetNumLines();
		if (m_numLines == 0) {
			m_wraps.push_back(0);
			return;
		}
	}
	for (uint32 i = 0; i < m_numLines; i++) {
		lines = CFont::GetNumberLines(GetLine(i), m_x, rect, true);
		if (lines > 0)
			lines--;
		m_wraps.push_back(lines);
	}
}

void
cScrollingMenuItem::Close()
{
	m_wraps.clear();
}
