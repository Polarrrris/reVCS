// The base class of the menu items (0x410380-0x4120d4)
#include "tinyxml.h"
#include "tostring.h"
#include "menuitem.h"
#include "menu.h"
#include "font.h"
#include "fontface.h"
#include "text.h"
#include "preferences.h"
#include "onscreentimer.h"
#ifdef LCS_LIBRW
#include "../extras/pcmenu.h"
#endif

CRGBA COnscreenTimer::ms_nextColour(255, 255, 255, 255); // 0x356220, no colour set
CRGBA COnscreenTimer::ms_nextColour2(255, 255, 255, 255);

cMenuItem::cMenuItem()
	: m_option(0), m_optionType(0), m_bLabel(false), m_label(""), m_labelX(0), m_labelY(0),
	  m_colour(255, 255, 255, 255), m_fontScaleX(0.5f), m_fontScale(0.7f), m_justify(0), m_justifyVertical(1), m_font(1)
{
}

cMenuItem::~cMenuItem()
{
	for (int32 i = 0; i < NUM_TRIGGERS; i++) {
		for (uint32 j = 0; j < m_actions[i].size(); j++)
			delete m_actions[i][j];
		m_actions[i].clear();
	}
}

void
cMenuItem::Draw()
{
	if (m_bLabel) {
		SetTextState();
		DrawLabel();
	}
}

void
cMenuItem::DrawFocused()
{
	if (m_bLabel) {
		SetTextState();
		CRGBA colour = m_focusColour;
		CFont::SetColour(cColour(colour.r, colour.g, colour.b, colour.a));
		DrawLabel();
	}
}

bool
cMenuItem::AddAction(int32 input, int32 type, const _STL::string &target, const _STL::string &value)
{
	cMenuAction *action = new cMenuAction(type, target, value);
	for (uint32 i = 0; i < m_actions[input].size(); i++)
		if (m_actions[input][i] == action)
			return true;
	m_actions[input].push_back(action);
	return true;
}

void
cMenuItem::ClearActions(int32 input)
{
	for (uint32 i = 0; i < m_actions[input].size(); i++)
		delete m_actions[input][i];
	m_actions[input].clear();
}

bool
cMenuItem::HasFocus()
{
	return cMenu::Instance()->GetPageWithFocus()->m_focus == this;
}

void
cMenuItem::SetValue(int32 value)
{
	if (m_option)
		cPreferences::Instance()->Set(m_option, value);
}

int32
cMenuItem::GetValue(_STL::string *text)
{
	if (m_option == 0)
		return -1;
	return cPreferences::Instance()->Get(m_option, text);
}

bool
cMenuItem::Load(TiXmlElement *element)
{
	if (!cMenuElement::Load(element))
		return false;

	TiXmlElement *child;
	const char *text;
	TiXmlElement *trigger = element->FirstChildElement(GetMenuTag(MENUTAG_TRIGGER, 0).c_str());
	while (trigger) {
		text = trigger->Attribute(GetMenuTag(MENUTAG_TRIGGER_NAME, 0).c_str());
		int32 input = GetTrigger(_STL::string(text));
		child = trigger->FirstChildElement(GetMenuTag(MENUTAG_ACTION, 0).c_str());
		while (child) {
			_STL::string target("");
			_STL::string value("");
			text = child->Attribute(GetMenuTag(MENUTAG_VALUE, 0).c_str());
			int32 action = GetAction(_STL::string(text));
			if (child->Attribute("P1"))
				target = child->Attribute("P1");
			if (child->Attribute("P2"))
				value = child->Attribute("P2");
			AddAction(input, action, target, value);
			child = child->NextSiblingElement(GetMenuTag(MENUTAG_ACTION, 0).c_str());
		}
		trigger = trigger->NextSiblingElement(GetMenuTag(MENUTAG_TRIGGER, 0).c_str());
	}

	child = element->FirstChildElement(GetMenuTag(MENUTAG_HOOK, 0).c_str());
	if (child) {
		text = child->Attribute(GetMenuTag(MENUTAG_VALUE, 0).c_str());
		if (text)
			m_option = GetHook(_STL::string(text));
		text = child->Attribute("type");
		if (text)
			m_optionType = GetHookType(_STL::string(text));
	}
	child = element->FirstChildElement(GetMenuTag(MENUTAG_LABEL, 0).c_str());
	if (child) {
		int32 value = atoi(child->Attribute(GetMenuTag(MENUTAG_VALUE, 0).c_str()));
		m_bLabel = value != 0;
	}
	child = element->FirstChildElement(GetMenuTag(MENUTAG_LABEL_POSITION, 0).c_str());
	if (child) {
		int32 x = atoi(child->Attribute("X"));
		int32 y = atoi(child->Attribute("Y"));
		m_labelX = x;
		m_labelY = y;
	}
	child = element->FirstChildElement(GetMenuTag(MENUTAG_LABEL_TEXT, 0).c_str());
	if (child) {
		text = child->Attribute(GetMenuTag(MENUTAG_VALUE, 0).c_str());
		if (text)
			m_label = _STL::string(text);
	}
	child = element->FirstChildElement(GetMenuTag(MENUTAG_COLOUR, 0).c_str());
	if (child) {
		int32 r = atoi(child->Attribute("R"));
		int32 g = atoi(child->Attribute("G"));
		int32 b = atoi(child->Attribute("B"));
		int32 a = atoi(child->Attribute("A"));
		CRGBA colour(r, g, b, a);
		m_colour = colour;
	}
	child = element->FirstChildElement(GetMenuTag(MENUTAG_FOCUS_COLOUR, 0).c_str());
	if (child) {
		int32 r = atoi(child->Attribute("R"));
		int32 g = atoi(child->Attribute("G"));
		int32 b = atoi(child->Attribute("B"));
		int32 a = atoi(child->Attribute("A"));
		CRGBA colour(r, g, b, a);
		m_focusColour = colour;
	}
	child = element->FirstChildElement(GetMenuTag(MENUTAG_FONT_SCALE, 0).c_str());
	if (child) {
		float x = 0.5f;
		float y = 0.7f;
		if (child->Attribute("x"))
			x = atof(child->Attribute("x"));
		if (child->Attribute("y"))
			y = atof(child->Attribute("y"));
		m_fontScaleX = x;
		m_fontScale = y;
	}
	child = element->FirstChildElement(GetMenuTag(MENUTAG_FONT, 0).c_str());
	if (child) {
		uint16 style = 1;
		if (child->Attribute(GetMenuTag(MENUTAG_VALUE, 0).c_str()))
			style = atoi(child->Attribute(GetMenuTag(MENUTAG_VALUE, 0).c_str()));
		m_font = style;
	}
	child = element->FirstChildElement(GetMenuTag(MENUTAG_JUSTIFY, 0).c_str());
	if (child) {
		text = child->Attribute("Horizontal");
		if (text)
			m_justify = atoi(text);
		text = child->Attribute("Vertical");
		if (text)
			m_justifyVertical = atoi(text);
	}
	return true;
}

void
cMenuItem::SetTextState()
{
	CFont::SetFontStyle(m_font);
	CFont::Reset();
	CFont::SetRect(cTextRect(m_x, m_y, m_x + m_width, m_y + m_height));
	CRGBA colour = m_colour;
	CFont::SetColour(cColour(colour.r, colour.g, colour.b, colour.a));
	CFont::SetScale(m_fontScale);
	REPLAY(SetPcLetters(this);)
	if (m_justify == 2)
		CFont::SetJustify(TEXT_RIGHT);
	else if (m_justify == 1)
		CFont::SetJustify(TEXT_CENTRE);
}

void
cMenuItem::HandleInput(int32 input)
{
	for (uint32 i = 0; i < m_actions[input].size(); i++)
		m_actions[input][i]->Execute();
}

void
cMenuItem::DrawLabel()
{
	REPLAY(if (DrawPcLabel(this)) return;)
	CFont::SetFontStyle(m_font);
	CFont::SetJustify(TEXT_RIGHT);
	float top = m_y + m_labelY;
	float right = m_x + m_labelX;
	float width = m_width;
	float height = m_height;
	cTextRect rect(right - width, top, right, top + height);
	cColour colour = CFont::GetColour();
	CFont::PrintString(CText::GetInstance()->Get(m_label.c_str()), m_x + m_labelX, m_y + m_labelY, colour, rect, false);
}
