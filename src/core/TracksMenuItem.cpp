// CUSTOM_ITEM_TRACKS (0x43f988-0x440e78): the list of the player's own tracks, left over from the PSP. The functions
// that draw it are empty
#include "tinyxml.h"
#include "tostring.h"
#include "custommenuitems.h"
#include "menu.h"
#include "preferences.h"
#include "usertracks.h"
#include "dmaudio.h"
#include "font.h"
#include "pad.h"

cTracksMenuItem *cTracksMenuItem::ms_instance;

cTracksMenuItem::cTracksMenuItem()
	: m_listY(80), m_listX(20), m_listWidth(300), m_listHeight(72), m_lineHeight(16), m_selected(0), unk_104(2.0f),
	  unk_108(255, 255, 255, 255), m_scale(0.7f), m_bOrderChanged(false)
{
	m_radioMode = cPreferences::Instance()->GetRadioMode() ^ 1; // different, so that UpdateRadioMode sees a change
	m_bEditing = false;
	m_bRadioStarted = false;
	FillLines();
	ms_instance = this;
	unk_108 = CRGBA(255, 255, 255, 200);
	unk_10C = CRGBA(249, 232, 91, 255);
	unk_110 = CRGBA(32, 32, 32, 255);
	unk_114 = CRGBA(255, 0, 0, 255);
}

cTracksMenuItem::~cTracksMenuItem() { ms_instance = nil; }

void
cTracksMenuItem::Draw()
{
	if (cPreferences::Instance()->GetRadioMode() == cPreferences::RADIO_MODE_USER_TRACKS) {
		SetTextState();
		SetFont();
		DrawLines();
	}
}

void
cTracksMenuItem::DrawFocused()
{
	Draw();
}

void
cTracksMenuItem::Update()
{
	SetTextState();
	if (cMenu::Instance()->TabsHaveFocus() == true) {
		m_bRadioStarted = false;
		return;
	}
	SetFont();
	UpdateRadioMode();
	RestartRadio();
	if (m_lines.size() != 0 && HasFocus()) {
		UpdateEditing();
		if (m_bEditing) {
			m_bOrderChanged = false;
			unk_43FEB0();
			Scroll();
			MoveLine();
			unk_440AB8();
			unk_440AC0();
			PlayLine(false);
			StoreOrder(m_bOrderChanged);
		}
	} else if (!m_bRadioStarted) {
		DMAudio.SetRadioInCar(cPreferences::Instance()->GetRadioStation());
		DMAudio.PlayFrontEndTrack(cPreferences::Instance()->GetRadioStation(), 1, 0);
	}
	m_bRadioStarted = true;
}

bool
cTracksMenuItem::Load(TiXmlElement *element)
{
	if (!cMenuItem::Load(element))
		return false;
	m_listY = m_y;
	m_listX = m_x;
	m_listWidth = m_width;
	m_listHeight = m_height;
	return true;
}

void
cTracksMenuItem::unk_43FEB0()
{
}

float
cTracksMenuItem::GetScrollOffset()
{
	return (float)m_selected / m_lines.size() * (m_listHeight - m_lineHeight / 2);
}

void
cTracksMenuItem::Scroll()
{
	int32 y = m_lines.at(m_selected).y;
	int32 target = GetScrollOffset();
	if (target < y)
		ScrollUp(y - target);
	else if (y < target)
		ScrollDown(target - y);
	if (CPad::GetPad(0)->GetDPadDownJustDown()) {
		m_selected++;
		if (m_selected > m_lines.size() - 1)
			m_selected = m_lines.size() - 1;
	} else if (CPad::GetPad(0)->DPadUpJustDown()) {
		m_selected--;
		if (m_selected < 0)
			m_selected = 0;
	}
}

void
cTracksMenuItem::DrawLines()
{
}

void
cTracksMenuItem::FillLines()
{
	m_lines.erase_all();
	for (uint32 i = 0; i < cUserTracks::Instance()->m_songs.size(); i++) {
		sTrackLine line;
		line.track = cUserTracks::Instance()->m_order[i];
		line.y = (int32)(i * m_lineHeight);
		line.unk_8 = 0;
		line.unk_C = 0.0f;
		line.unk_10 = 1;
		m_lines.push_back(line);
	}
}

void
cTracksMenuItem::ScrollUp(int32 distance)
{
	distance = (distance >> 2) + 1;
	for (uint32 i = 0; i < m_lines.size(); i++)
		m_lines.at(i).y -= distance;
}

void
cTracksMenuItem::ScrollDown(int32 distance)
{
	distance = (distance >> 2) + 1;
	for (uint32 i = 0; i < m_lines.size(); i++)
		m_lines.at(i).y += distance;
}

void
cTracksMenuItem::SetFont()
{
	CFont::SetScale(m_scale);
	CFont::SetWrap(false);
}

// L1 and R1 move the chosen line up and down
void
cTracksMenuItem::MoveLine()
{
	if (m_lines.size() < 2)
		return;
	bool down = CPad::GetPad(0)->GetRightShoulder1JustDown();
	bool up = CPad::GetPad(0)->GetLeftShoulder1JustDown();
	for (uint32 i = 0; i < m_lines.size(); i++) {
		if (i == m_selected) {
			int32 track = m_lines.at(i).track;
			if (down && i != m_lines.size() - 1) {
				m_lines.at(i).track = m_lines.at(i + 1).track;
				m_lines.at(i + 1).track = track;
				int32 x = m_lines.at(i).unk_10;
				m_lines.at(i).unk_10 = m_lines.at(i + 1).unk_10;
				m_lines.at(i + 1).unk_10 = x;
				float f = m_lines.at(i).unk_C;
				m_lines.at(i).unk_C = m_lines.at(i + 1).unk_C;
				m_lines.at(i + 1).unk_C = f;
				m_bOrderChanged = true;
				m_selected++;
				return;
			}
			if (up && i != 0) {
				m_lines.at(i).track = m_lines.at(i - 1).track;
				m_lines.at(i - 1).track = track;
				int32 x = m_lines.at(i).unk_10;
				m_lines.at(i).unk_10 = m_lines.at(i - 1).unk_10;
				m_lines.at(i - 1).unk_10 = x;
				float f = m_lines.at(i).unk_C;
				m_lines.at(i).unk_C = m_lines.at(i - 1).unk_C;
				m_lines.at(i - 1).unk_C = f;
				m_bOrderChanged = true;
				m_selected--;
				return;
			}
		}
	}
}

void
cTracksMenuItem::unk_440AB8()
{
}
void
cTracksMenuItem::unk_440AC0()
{
}

void
cTracksMenuItem::StoreOrder(bool changed)
{
	if (changed)
		cUserTracks::Instance()->Reset();
}

void
cTracksMenuItem::PlayLine(bool play)
{
	if (CPad::GetPad(0)->GetCrossJustDown_() || play)
		cUserTracks::Instance()->Reset();
}

void
cTracksMenuItem::UpdateRadioMode()
{
	if (cPreferences::Instance()->GetRadioMode() != m_radioMode) {
		m_radioMode = cPreferences::Instance()->GetRadioMode();
		if (cPreferences::Instance()->GetRadioMode() != cPreferences::RADIO_MODE_USER_TRACKS) {
			cUserTracks::Instance()->SetActive(false);
			DMAudio.SetRadioInCar(cPreferences::Instance()->GetRadioStation());
			DMAudio.PlayFrontEndTrack(cPreferences::Instance()->GetRadioStation(), 1, 0);
		} else
			cUserTracks::Instance()->SetActive(true);
	}
}

void
cTracksMenuItem::HandleInput(int32 input)
{
	if (!m_bEditing)
		cMenuItem::HandleInput(input);
	if (cPreferences::Instance()->GetRadioMode() != cPreferences::RADIO_MODE_USER_TRACKS) {
		cMenuPage *page = cMenu::Instance()->GetPageWithFocus();
		if (input == TRIGGER_ON_HIGHLIGHT)
			cMenuItem::HandleInput(page->m_lastDirection);
	}
}

void
cTracksMenuItem::UpdateEditing()
{
	if (m_bEditing) {
		if (CPad::GetPad(0)->GetTriangleJustUp_() || CPad::GetPad(0)->GetCircleJustUp())
			m_bEditing = false;
	} else {
		if (CPad::GetPad(0)->GetCrossJustUp())
			m_bEditing = true;
	}
}

void
cTracksMenuItem::StopRadio()
{
	DMAudio.StopFrontEndTrack();
	m_restartDelay = 20;
}

void
cTracksMenuItem::RestartRadio()
{
	if (m_restartDelay > 0) {
		m_restartDelay--;
		return;
	}
	DMAudio.PlayFrontEndTrack(cPreferences::Instance()->GetRadioStation(), 1, 0);
}
