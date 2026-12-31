// cEmpireHud: panels with texts, numbers and sprites that the scripts put on the screen (0x104720-0x106918). New in
// VCS, names ours
#include "formats.h"
#include "types.h"
#include "empirehud.h"
#include "font.h"
#include "text.h"
#include "messages.h"
#include "display.h"
#include "sprite2d.h"
#include "texlist.h"
#include "cdfile.h"
#include "streaming.h"
#include "heap.h"

cEmpireHud::cEmpireHud()
{
	m_nextId = 0;
	m_scaleX = 1.0f;
	m_scaleY = 1.0f;
	m_unloadTimer = 0;
	CTexListStore::AddTexListSlot("empire");
	for (int32 i = 0; i < 10; i++)
		m_panels.push_back(new sPanel);
	Clear();
}

void
cEmpireHud::Clear()
{
	for (uint32 i = 0; i < m_panels.size(); i++) {
		m_panels.at(i)->m_texts.erase_elements();
		m_panels.at(i)->m_bVisible = false;
	}
}

void
cEmpireHud::Draw()
{
	for (uint32 i = 0; i < m_panels.size(); i++)
		DrawPanel(m_panels.at(i));
}

void
cEmpireHud::Process()
{
	UpdateUnloading();
}

void
cEmpireHud::DrawPanel(sPanel *panel)
{
	if (!panel->m_bVisible)
		return;
	cTextRect rect(panel->m_x, panel->m_y, panel->m_x + panel->m_width, panel->m_y + panel->m_height);
	CFont::SetFontStyle(FONT_STANDARD);
	CFont::Reset();
	CFont::SetOutline(true, panel->m_colour2);
	CFont::SetBackground(true, panel->m_colour1);
	CFont::SetRect(rect);
	CFont::PrintString((uint16 *)L" ", 0, 0);
	for (sText *text = panel->m_texts.begin(); text != panel->m_texts.end(); ++text) {
		CFont::SetFontStyle(text->m_fontStyle);
		CFont::SetScale(text->m_scale);
		CFont::SetColour(text->m_colour);
		CFont::SetJustify(text->m_justify);
		SetScissor(int32(panel->m_x * m_scaleX), int32(panel->m_y * m_scaleY), int32(panel->m_width * m_scaleX),
			int32(panel->m_height * m_scaleY));
		DrawTextBox(panel, text);
		DrawText(panel, text);
	}
}

void
cEmpireHud::DrawTextBox(sPanel *panel, sText *text)
{
	cTextRect rect(panel->m_x, panel->m_y, panel->m_x + panel->m_width, panel->m_y + panel->m_height);
	cTextRect box;
	box.left = 0.0f;
	box.right = 0.0f;
	box.bottom = panel->m_y + text->m_y;
	box.top = box.bottom + CFont::GetLineHeight();
	uint16 *str = TheText.Get(text->m_text.m_data);
	switch (text->m_box) {
	case 0: break;
	case 1:
		box.left = text->m_x + panel->m_x;
		if (text->m_numNumbers == 0)
			box.right = box.left + CFont::GetLineWidth(str, nil, 0, rect, true);
		else {
			uint16 buffer[256];
			InsertNumbers(str, buffer, text);
			box.right = box.left + CFont::GetLineWidth(buffer, nil, 0, rect, true);
		}
		break;
	case 2:
		box.left = panel->m_x;
		box.right = box.left + panel->m_width;
		break;
	}
	if (box.right != 0.0f)
		DrawBox(box, 2, text->m_boxColour);
}

void
cEmpireHud::DrawText(sPanel *panel, sText *text)
{
	if (text->m_bSprite)
		DrawSprite(panel, text);
	else if (text->m_numNumbers == 0)
		CFont::PrintString(TheText.Get(text->m_text.m_data), text->m_x + panel->m_x, text->m_y + panel->m_y);
	else {
		uint16 buffer[256];
		InsertNumbers(TheText.Get(text->m_text.m_data), buffer, text);
		CFont::PrintString(buffer, text->m_x + panel->m_x, text->m_y + panel->m_y);
	}
}

void
cEmpireHud::InsertNumbers(uint16 *str, uint16 *out, sText *text)
{
	int32 numbers[6];
	for (int32 i = 0; i < 6; i++) {
		if (i < text->m_numNumbers)
			numbers[i] = text->m_numbers[i];
		else
			numbers[i] = -1;
	}
	CMessages::InsertNumberInString(str, numbers[0], numbers[1], numbers[2], numbers[3], numbers[4], numbers[5], out);
}

void
cEmpireHud::SetPanelPosition(int32 panel, int32 x, int32 y)
{
	sPanel *p = m_panels.at(panel);
	p->m_x = x;
	p->m_y = y;
}

void
cEmpireHud::SetPanelSize(int32 panel, int32 w, int32 h)
{
	sPanel *p = m_panels.at(panel);
	p->m_width = w;
	p->m_height = h;
}

void
cEmpireHud::SetPanelColour1(int32 panel, cColour colour)
{
	m_panels.at(panel)->m_colour1 = colour;
}

void
cEmpireHud::SetPanelColour2(int32 panel, cColour colour)
{
	m_panels.at(panel)->m_colour2 = colour;
}

void
cEmpireHud::SetPanelVisible(int32 panel, bool bVisible)
{
	m_panels.at(panel)->m_bVisible = bVisible;
}

int32
cEmpireHud::AddText(int32 panel, const base::cStringT<char> &key, int32 x, int32 y, bool bSprite, int32 w, int32 h)
{
	sPanel *p = m_panels.at(panel);
	sText text;
	text.m_id = m_nextId;
	m_nextId++;
	text.m_numNumbers = 0;
	text.m_text = key;
	text.m_x = x;
	text.m_y = y;
	text.m_bSprite = bSprite;
	text.m_width = w;
	text.m_height = h;
	p->m_texts.push_back(text);
	return text.m_id;
}

int32
cEmpireHud::AddTextWithNumbers(int32 panel, const base::cStringT<char> &key, int32 x, int32 y, int32 number, int32 a,
	int32 b, int32 c, int32 d, int32 e, int32 f)
{
	sPanel *p = m_panels.at(panel);
	sText text;
	text.m_id = m_nextId;
	m_nextId++;
	text.m_numNumbers = number;
	text.m_numbers[0] = a;
	text.m_numbers[1] = b;
	text.m_numbers[2] = c;
	text.m_numbers[3] = d;
	text.m_numbers[4] = e;
	text.m_numbers[5] = f;
	text.m_text = key;
	text.m_x = x;
	text.m_y = y;
	p->m_texts.push_back(text);
	return text.m_id;
}

void
cEmpireHud::ClearPanel(int32 panel)
{
	m_panels.at(panel)->m_texts.erase_elements();
}

cEmpireHud::sTextRef
cEmpireHud::FindText(int32 id)
{
	sTextRef ref;
	for (uint32 i = 0; i < m_panels.size(); i++) {
		sPanel *panel = m_panels.at(i);
		for (sText *text = panel->m_texts.begin(); text != panel->m_texts.end(); ++text) {
			if (text->m_id == id) {
				ref.text = text;
				ref.panel = i;
				return ref;
			}
		}
	}
	return ref;
}

void
cEmpireHud::SetTextColour(int32 text, cColour colour)
{
	FindText(text).text->m_colour = colour;
}

void
cEmpireHud::SetTextScale(int32 text, float scale)
{
	FindText(text).text->m_scale = scale;
}

void
cEmpireHud::SetFontStyle(int32 text, int32 value)
{
	FindText(text).text->m_fontStyle = value;
}

void
cEmpireHud::SetJustify(int32 text, int32 value)
{
	FindText(text).text->m_justify = value;
}

void
cEmpireHud::SetTextPosition(int32 text, int32 x, int32 y)
{
	sText *t = FindText(text).text;
	t->m_x = x;
	t->m_y = y;
}

void
cEmpireHud::RemoveText(int32 text)
{
	sTextRef ref = FindText(text);
	m_panels.at(ref.panel)->m_texts.erase(ref.text);
}

void
cEmpireHud::SetTextShadow(int32 text, int8 size, cColour colour)
{
	sText *t = FindText(text).text;
	t->m_box = size;
	t->m_boxColour = colour;
}

void
cEmpireHud::DrawBox(const cTextRect &rect, int32 border, const cColour &colour)
{
	CSprite2d::DrawRect(CRect(rect.left - border, rect.top + border, rect.right + border, rect.bottom - border),
		CRGBA(colour.r, colour.g, colour.b, colour.a), true);
}

void
cEmpireHud::DrawSprite(sPanel *panel, sText *text)
{
	CTexListStore::PushCurrentTexList();
	CTexListStore::SetCurrentTexList(CTexListStore::FindTexListSlot("empire"));
	{
		const char *name = text->m_text.m_data;
		CSprite2d sprite;
		int32 x = text->m_x + panel->m_x;
		int32 y = text->m_y + panel->m_y;
		CRect rect(x, y, x + text->m_width, y + text->m_height);
		sprite.SetTexture(name);
		sprite.Draw(rect, CRGBA(text->m_colour.r, text->m_colour.g, text->m_colour.b, text->m_colour.a));
		CTexListStore::PopCurrentTexList();
	}
}

void
cEmpireHud::SetSpriteSize(int32 text, int32 w, int32 h)
{
	sText *t = FindText(text).text;
	t->m_width = w;
	t->m_height = h;
}

void
cEmpireHud::LoadTextures()
{
	if (m_unloadTimer != 0) {
		m_unloadTimer = 0; // they are still there
		return;
	}
	int32 slot = CTexListStore::FindTexListSlot("empire");
	base::cStringT<char> name;
	name += "cdrom0:/RUNDATA/EMPHUD.XTX";
	cUmdFile *file = UmdOpen(name.m_data);
	int32 size = UmdLength(file);
	CStreaming::MakeSpaceFor(size);
	void *buffer = cSmallHeap::msInstance.Allocate(size);
	UmdRead(file, buffer, size);
	UmdClose(file);
	CTexListStore::LoadChunk(buffer, slot);
}

void
cEmpireHud::UpdateUnloading()
{
	if (m_unloadTimer == 1) {
		m_unloadTimer = 0;
		CTexListStore::RemoveTexList(CTexListStore::FindTexListSlot("empire"));
	} else if (m_unloadTimer > 1)
		m_unloadTimer--;
}

void
cEmpireHud::UnloadTextures()
{
	m_unloadTimer = 5;
}
