// MULTISTATE_MENU_ITEM (0x2f0768-0x2f13b8)
#include "menuitem.h"
#include "menu.h"
#include "font.h"
#include "fontface.h"
#include "text.h"
#include "preferences.h"
#include "tinyxml.h"
extern "C" int atoi(const char *s);
extern "C" int sprintf(char *s, const char *format, ...);

extern const char *gErrorMessages[]; // 0x489F38, name ours: SVRLOST, MP_SUS .. MEMCRDF

cMultiStateMenuItem::cMultiStateMenuItem() : m_numChoices(0), m_choice(0), m_lastChoice(0) {}

cMultiStateMenuItem::~cMultiStateMenuItem() { m_choices.erase_elements(); }

void
cMultiStateMenuItem::Draw()
{
	cMenuItem::Draw();
	SetTextState();
	DrawChoice();
}

void
cMultiStateMenuItem::DrawFocused()
{
	cMenuItem::DrawFocused();
	SetTextState();
	CRGBA colour = m_focusColour;
	CFont::SetColour(cColour(colour.r, colour.g, colour.b, colour.a));
	DrawChoice();
}

void
cMultiStateMenuItem::Next()
{
	m_lastChoice = m_choice;
	if (m_choice < m_numChoices - 1)
		m_choice++;
	else
		m_choice = 0;
	SkipUnavailable();
	SetValue(m_choice);
}

void
cMultiStateMenuItem::Previous()
{
	m_lastChoice = m_choice;
	if (m_choice)
		m_choice--;
	else
		m_choice = m_numChoices - 1;
	SkipUnavailable();
	SetValue(m_choice);
}

void
cMultiStateMenuItem::UpdateValue()
{
	if (m_option) {
		if (m_optionType == 0)
			m_choice = GetValue(nil);
		else if (m_optionType == 1) {
			_STL::string text("");
			GetValue(&text);
			SetChoice(m_choice, text);
		}
	}
}

// FE_XTRA stands for the text of the last error
void
cMultiStateMenuItem::DrawChoice()
{
	_STL::string choice(m_choices[m_choice]);
	CFont::SetFontStyle(m_font);
	CFont::SetJustify(1 << m_justify);
	float left = m_x;
	float top = m_y;
	float width = m_width;
	float height = m_height;
	cTextRect rect(left, top, left + width, top + height);
	cColour colour = CFont::GetColour();
	if (choice == "FE_XTRA")
		CFont::PrintString(CText::GetInstance()->Get(gErrorMessages[cMenu::Instance()->m_nErrorMessage]), m_x, m_y,
			colour, rect, true);
	else
		CFont::PrintString(CText::GetInstance()->Get(choice.c_str()), m_x, m_y, colour, rect, true);
}

bool
cMultiStateMenuItem::SetChoice(uint32 n, const _STL::string &text)
{
	if (n >= m_choices.size())
		return false;
	m_choices[n] = text;
	return true;
}

// the display mode cannot be changed, and the radio station 9 (own music) only exists with files on the memory card
void
cMultiStateMenuItem::SkipUnavailable()
{
	switch (m_option) {
	case 13:
		if (m_choice == 9) {
			if (m_lastChoice == 8)
				m_choice = 0;
			else
				m_choice = 8;
		}
		break;
	case 12: m_choice = 2; break;
	}
}

// the number of texts and their keys: S0="..." S1="..."
bool
cMultiStateMenuItem::Load(TiXmlElement *element)
{
	if (!cMenuItem::Load(element))
		return false;
	TiXmlElement *child = element->FirstChildElement(GetMenuTag(0x9C, 0).c_str());
	if (child)
		m_numChoices = atoi(child->Attribute(GetMenuTag(0xAD, 0).c_str()));
	child = element->FirstChildElement(GetMenuTag(0x9D, 0).c_str());
	if (child == nil)
		return true;
	for (int32 i = 0; i < m_numChoices; i++) {
		char name[16];
		sprintf(name, "S%d", i);
		const char *text = child->Attribute(name);
		if (text)
			m_choices.push_back(_STL::string(text));
	}
	return true;
}
