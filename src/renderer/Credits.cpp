// Credits.cpp: the credits come from the texts CRxx_yy of the mission text tables CREDxx. VCS measures all lines at the
// start
#include "formats.h"
#include "tinyxml.h"
#include "stl.h"
#include "credits.h"
#include "camera.h"
#include "font.h"
#include "game.h"
#include "menu.h"
#include "pad.h"
#include "text.h"

void DefinedState();

struct sCreditLine {
	int32 y;
	uint16 *text;
}; // name ours
namespace _STL {
template<> struct __type_traits<sCreditLine> {
	typedef __false_type is_trivial;
};
}

bool CCredits::bCreditsGoing = false;
int32 CCredits::m_CreditPosition = 0;
static _STL::vector<sCreditLine> gCreditLines; // 0x510450, name ours

// 0x272E78
void
CCredits::Render()
{
	if (!bCreditsGoing || cMenu::Instance()->IsActive())
		return;

	CPad::UpdatePads();
	if (CPad::GetPad(0)->GetStartJustDown()) {
		Stop();
		return;
	}
	DefinedState();
	if (!CPad::GetPad(0)->NewState.Cross)
		m_CreditPosition += 1;
	else
		m_CreditPosition += 20;

	CFont::SetFontStyle(FONT_STANDARD);
	CFont::Reset();
	CFont::SetJustify(2);
	CFont::SetRect(cTextRect(40.0f, 0.0f, 440.0f, 272.0f));
	for (int32 i = 0; i < TheText.GetNumMissionTexts(); i++)
		PrintCreditText(gCreditLines[i].text, gCreditLines[i].y, 0.6f, m_CreditPosition);

	if (TheCamera.m_WideScreenOn)
		TheCamera.DrawBordersForWideScreen();
	int32 last = gCreditLines[TheText.GetNumMissionTexts() - 1].y;
	int32 top = m_CreditPosition - 448;
	if (last - top < -256)
		Stop();
}

// 0x273080. Returns false while the text is not on the screen
bool
CCredits::PrintCreditText(uint16 *text, int32 lineoffset, float scale, float scrolloffset)
{
	float y = (uint32)lineoffset + 498.0f - scrolloffset;
	if (y > -206.0f && y < 398.0f) {
		CFont::SetFontStyle(FONT_STANDARD);
		CFont::SetScale(scale);
		CFont::SetColour(cColour(220, 220, 220, 255));
		CFont::PrintString(text, 306, y - 1.0f);
		return true;
	}
	return false;
}

// 0x273180
void
CCredits::Start(int32 group)
{
	char str[16];

	sprintf(str, "CRED%02d", group + 1);
	TheText.LoadMissionText(str);
	m_CreditPosition = 48;
	bCreditsGoing = true;
	gCreditLines.erase_elements();

	int32 line = 0;
	int32 y = 0;
	for (int32 i = 0; i < TheText.GetNumMissionTexts(); i++) {
		char key[16];
		sprintf(key, "CR%02d_%02d", group + 1, line + 1);
		if (!TheText.Exists(key)) {
			group++;
			line = 0;
			sprintf(key, "CR%02d_%02d", group + 1, line + 1);
		}
		CFont::SetFontStyle(FONT_STANDARD);
		CFont::SetScale(0.6f);
		int32 height = CFont::GetNumberLines(TheText.Get(key), 0, cTextRect(0.0f, 0.0f, 478.0f, 270.0f), true) *
			CFont::GetLineHeight();
		sCreditLine credit;
		credit.y = y;
		credit.text = TheText.Get(key);
		gCreditLines.push_back(credit);
		y += height;
		line++;
	}
}

// 0x273610
void
CCredits::Stop()
{
	bCreditsGoing = false;
	gCreditLines.erase_elements();
}

// 0x273658
bool
CCredits::AreCreditsDone()
{
	return !bCreditsGoing;
}

// 0x273668
void
CCredits::Init()
{
	Stop();
}
