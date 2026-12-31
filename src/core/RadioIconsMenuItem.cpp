// CUSTOM_ITEM_RADIO_ICONS (0x1a8268-0x1a98f0): the signs of the radio stations in two rows, the chosen one in the
// colour of the focus
#include "tinyxml.h"
#include "tostring.h"
#include "custommenuitems.h"
#include "menu.h"
#include "render.h"
#include "texlist.h"
#include "preferences.h"
#include "dmaudio.h"
#include "musicmanager.h"

#define ICON_SIZE 45
#define ICONS_IN_ROW 5 // four gaps in each row

cRadioIconsMenuItem::cRadioIconsMenuItem()
{
	m_names[0] = "radio_1";
	m_names[1] = "radio_2";
	m_names[2] = "radio_3";
	m_names[3] = "radio_4";
	m_names[4] = "radio_5";
	m_names[5] = "radio_6";
	m_names[6] = "radio_7";
	m_names[7] = "radio_8";
	m_names[8] = "radio_9";
	m_dictionary = "frontend1";
	for (int32 i = NUM_ICONS - 1; i >= 0; i--)
		m_icons[i] = nil;
}

cRadioIconsMenuItem::~cRadioIconsMenuItem()
{
	for (int32 i = 0; i < NUM_ICONS; i++)
		if (m_icons[i])
			m_icons[i] = nil;
}

void
cRadioIconsMenuItem::Draw()
{
	cMenuItem::Draw();
	uint32 station = cPreferences::Instance()->GetRadioStation();
	if (station < NUM_ICONS) {
		int32 i = 0;
		int32 gaps = ICONS_IN_ROW - 1;
		for (; i < NUM_ICONS; i++) {
			RslRenderStateSet(rslRENDERSTATETEXTURERASTER, m_icons[i]->raster);
			int32 x, y;
			bool firstRow = i <= gaps;
			if (firstRow) {
				x = GetX() + i * ((GetWidth() - ICON_SIZE) / gaps);
				y = GetY();
			} else {
				x = GetX() + (i - ICONS_IN_ROW) * ((GetWidth() + ICON_SIZE) / gaps);
				y = GetY() + GetHeight() - ICON_SIZE;
			}
			CRect rect(x, y, x + ICON_SIZE, y + ICON_SIZE);
			if (station == i)
				CSprite2d::DrawRect(rect, GetFocusColour());
			else
				CSprite2d::DrawRect(rect, GetColour());
		}
	}
}

void
cRadioIconsMenuItem::DrawFocused()
{
	cMenuItem::DrawFocused();
}

void
cRadioIconsMenuItem::Update()
{
	if (cMenu::Instance()->TabsHaveFocus() == true && cMusicStreamer::IsFilePlaying())
		DMAudio.StopFrontEndTrack();
}

bool
cRadioIconsMenuItem::Load(TiXmlElement *element)
{
	return cMenuItem::Load(element) != 0;
}

void
cRadioIconsMenuItem::LoadTextures()
{
	CTexListStore::PushCurrentTexList();
	CTexListStore::SetCurrentTexList(CTexListStore::FindTexListSlot(m_dictionary));
	for (int32 i = 0; i < NUM_ICONS; i++)
		m_icons[i] = RslTextureRead(m_names[i].c_str(), m_names[i].c_str());
	CTexListStore::PopCurrentTexList();
}
