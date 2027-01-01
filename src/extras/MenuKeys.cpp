#include "menupage.h"
#include "menuitem.h"
#include "font.h"
#include "text.h"
#include "menukeys.h"
#include "keyrows.h"
#include "mouselook.h"
#include "graphicsrows.h"
#include "../fakersl/gameside.h"
#include "../skel/keys.h"
#include "../skel/sdlinput.h"

enum { LONGEST = 40, GAP = 7 };
static const CRGBA gKeyColour(30, 255, 255, 255);

// The arrows are keys too: they stay
static bool
NameOfPicture(const char *texture, bool map, char *name)
{
	// the mouse does these two in the map, which its keys would be too long for
	static const char *const wheel[] = { "WHEEL", "MOLETTE", "MAUSRAD", "ROTELLA", "RUEDA" };
	static const char *const click[] = { "CLICK", "CLIC", "KLICK", "CLIC", "CLIC" };
	const eKeyLanguage language = KeyLanguage(GameLanguage());
	name[0] = 0;
	if (strcmp(texture, "btn_cross_PSP") == 0)
		KeyName(KeysFind(SITUATION_MENU, SKELPAD_CROSS), language, name, LONGEST);
	else if (strcmp(texture, "btn_triangle_PSP") == 0)
		KeyName(KeysFind(SITUATION_MENU, SKELPAD_TRIANGLE), language, name, LONGEST);
	else if (map && strcmp(texture, "btn_square_PSP") == 0)
		strcpy(name, click[language]);
	else if (map && strcmp(texture, "btn_L_PSP") == 0)
		strcpy(name, wheel[language]);
	else
		return map && strcmp(texture, "btn_R_PSP") == 0;
	return true;
}

static uint16 *
Letters(const char *s, uint16 *to)
{
	uint16 *p = to;
	while (*s)
		*p++ = GameLetter((uint8)*s++);
	*p = 0;
	return to;
}

enum { SAME_ROW = 10, BESIDE = 24 };
static int32
HeightOfRow(cMenuPage *bar, const cMenuItem *picture) // the pictures are a little above or below their texts
{
	const cMultiStateMenuItem *nearest = nil;
	for (uint32 i = 0; i < bar->m_items.size(); i++)
		if (const cMultiStateMenuItem *label = MenuCast<cMultiStateMenuItem>(bar->m_items[i]))
			if (Abs(label->m_y - picture->m_y) < SAME_ROW &&
				(nearest == nil || Abs(label->m_x - picture->m_x) < Abs(nearest->m_x - picture->m_x)))
				nearest = label;
	return nearest ? nearest->m_y : picture->m_y;
}

bool
DrawHelpBarWithKeys(cMenuPage *bar)
{
	if (!IsMouseUsed())
		return false;
	const bool map = bar->FindItem(_STL::string("LegendOnOff")) != nil;
	const cMultiStateMenuItem *look =
		MenuCast<cMultiStateMenuItem>(bar->FindItem(_STL::string(map ? "Back" : "Select")));
	for (uint32 i = 0; i < bar->m_items.size() && look == nil; i++)
		look = MenuCast<cMultiStateMenuItem>(bar->m_items[i]);
	if (look == nil)
		return false;
	float ends[16];
	const cImageMenuItem *keys[16];
	uint32 num = 0;
	for (uint32 i = 0; i < bar->m_items.size(); i++) {
		cImageMenuItem *picture = MenuCast<cImageMenuItem>(bar->m_items[i]);
		char name[LONGEST];
		if (picture == nil || !picture->m_bVisible)
			continue;
		if (!NameOfPicture(picture->m_texture.c_str(), map, name)) {
			picture->Draw();
			continue;
		}
		uint16 text[LONGEST];
		Letters(name, text);
		CFont::SetFontStyle(look->m_font);
		CFont::Reset();
		CFont::SetScale(look->m_fontScale);
		CFont::SetJustify(TEXT_LEFT);
		const int32 y = HeightOfRow(bar, picture);
		const cTextRect rect(picture->m_x, y, 480.0f, y + 20.0f);
		const CRGBA c = gKeyColour;
		int32 length;
		CFont::PrintString(text, picture->m_x, y, cColour(c.r, c.g, c.b, c.a), rect, false);
		if (num < ARRAY_SIZE(keys)) {
			keys[num] = picture;
			ends[num++] = picture->m_x + CFont::GetLineWidth(text, &length, picture->m_x, rect, false);
		}
	}
	for (uint32 i = 0; i < bar->m_items.size(); i++) {
		cMultiStateMenuItem *label = MenuCast<cMultiStateMenuItem>(bar->m_items[i]);
		if (label == nil || !label->m_bVisible)
			continue;
		const int32 x = label->m_x;
		for (uint32 k = 0; k < num; k++) // behind the name of its key
			if (label->m_justify == 0 && Abs(label->m_y - keys[k]->m_y) < SAME_ROW && x > keys[k]->m_x &&
				x < keys[k]->m_x + BESIDE)
				label->m_x = Max(x, (int32)ends[k] + GAP);
		label->Draw();
		label->m_x = x;
	}
	return true;
}

// "Hold ~X~ to display the map options."
uint16 *
TextWithKeys(uint16 *text)
{
	static uint16 result[256];
	if (!IsMouseUsed())
		return text;
	char name[LONGEST];
	NameOfPicture("btn_cross_PSP", false, name);
	uint16 *to = result;
	while (*text && to < result + ARRAY_SIZE(result) - LONGEST) {
		if (text[0] == '~' && text[1] == 'X' && text[2] == '~') {
			Letters(name, to);
			while (*to)
				to++;
			text += 3;
		} else
			*to++ = *text++;
	}
	*to = 0;
	return result;
}
