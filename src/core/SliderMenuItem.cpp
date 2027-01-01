// SLIDER_MENU_ITEM (0x2ab508-0x2abcf0)
#include "tinyxml.h"
#include "menuitem.h"
#include "rsl.h"
#include "display.h"
#ifdef LCS_LIBRW
#include "../extras/pcmenu.h"
#endif

cSliderMenuItem::cSliderMenuItem() : m_position(0.0f), m_min(0), m_max(0), m_numSteps(0) {}

cSliderMenuItem::~cSliderMenuItem() {}

void
cSliderMenuItem::Draw()
{
	cMenuItem::Draw();
	DrawBar(m_x, m_y, m_position);
}

void
cSliderMenuItem::DrawFocused()
{
	cMenuItem::DrawFocused();
	DrawBar(m_x, m_y, m_position);
}

void
cSliderMenuItem::Next()
{
	m_position += 1.0f / m_numSteps;
	if (m_position > 1.0f)
		m_position = 1.0f;
	SetValue(m_position * (m_max - m_min) + m_min);
}

void
cSliderMenuItem::Previous()
{
	m_position -= 1.0f / m_numSteps;
	if (m_position < 0.0f)
		m_position = 0.0f;
	SetValue(m_position * (m_max - m_min) + m_min);
}

bool
cSliderMenuItem::Load(TiXmlElement *element)
{
	if (!cMenuItem::Load(element))
		return false;
	TiXmlElement *min = element->FirstChildElement(GetMenuTag(0x9A, 0).c_str());
	if (min)
		m_min = atoi(min->Attribute(GetMenuTag(0xAD, 0).c_str()));
	TiXmlElement *max = element->FirstChildElement(GetMenuTag(0x9B, 0).c_str());
	if (max)
		m_max = atoi(max->Attribute(GetMenuTag(0xAD, 0).c_str()));
	TiXmlElement *steps = element->FirstChildElement(GetMenuTag(0x99, 0).c_str());
	if (steps)
		m_numSteps = atoi(steps->Attribute(GetMenuTag(0xAD, 0).c_str()));
	return true;
}

// returns the x of the last filled box
int32
cSliderMenuItem::DrawBar(float x, float y, float position)
{
	REPLAY(if (DrawPcSlider(this, position)) return 0;)
	int32 last = 0;
	y += 4.0f;
	for (int32 i = 0; i < m_numSteps; i++) {
		float left = x + i * 10;
		if ((float)i / m_numSteps + 0.5f / m_numSteps < position) {
			DrawBox(left, y, 7.0f, 10.0f, true);
			last = left;
		} else
			DrawBox(left, y, 7.0f, 10.0f, false);
	}
	return last;
}

void
cSliderMenuItem::DrawBox(float x, float y, float width, float height, bool filled)
{
	int32 halfColours = gHalfColours2D;
	gHalfColours2D = 0;
	CRGBA colour(0, 0, 0, 255);
	CSprite2d::DrawRect(CRect(x + 2.0f, y + 2.0f, x + width + 1.0f + 2.0f, y + height + 1.0f + 2.0f), colour, true);
	CSprite2d::DrawRect(CRect(x - 1.0f, y - 1.0f, x + width + 1.0f, y + height + 1.0f), colour, true);
	if (filled)
		colour = GetFocusColour();
	else
		colour = GetColour();
	CSprite2d::DrawRect(CRect(x, y, x + width, y + height), colour, true);
	gHalfColours2D = halfColours;
}

void
cSliderMenuItem::UpdateValue()
{
	int32 value = GetValue(nil);
	m_position = ((float)value - m_min) / (m_max - m_min);
}
