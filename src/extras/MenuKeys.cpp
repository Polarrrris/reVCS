#include "menupage.h"
#include "menuitem.h"
#include "font.h"
#include "text.h"
#include "menukeys.h"
#include "keysigns.h"
#include "mouselook.h"
#include "graphicsrows.h"
#include "pcmenu.h"
#include "../skel/keys.h"
#include "../skel/sdlinput.h"

enum { GAP = 5 };

// The arrows are keys too: they stay. 0: nothing in this place
static bool
SignOfPicture(const char *texture, bool map, int32 *sign)
{
	*sign = 0;
	if (strcmp(texture, "btn_cross_PSP") == 0)
		*sign = KeysFind(SITUATION_MENU, SKELPAD_CROSS);
	else if (strcmp(texture, "btn_triangle_PSP") == 0)
		*sign = KeysFind(SITUATION_MENU, SKELPAD_TRIANGLE);
	else if (map && strcmp(texture, "btn_square_PSP") == 0) // the mouse does these two in the map
		*sign = KEY_MOUSE_LEFT;
	else if (map && strcmp(texture, "btn_L_PSP") == 0)
		*sign = SIGN_WHEEL;
	else
		return map && strcmp(texture, "btn_R_PSP") == 0;
	return true;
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
	if (IsPcMenu()) // has none
		return true;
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
		int32 sign;
		if (picture == nil || !picture->m_bVisible)
			continue;
		if (!SignOfPicture(picture->m_texture.c_str(), map, &sign)) {
			picture->Draw();
			continue;
		}
		if (sign == 0)
			continue;
		uint16 text[4];
		AddKeySign(text, sign);
		CFont::SetFontStyle(look->m_font);
		CFont::Reset();
		CFont::SetScale(look->m_fontScale);
		CFont::SetJustify(TEXT_LEFT);
		const int32 y = HeightOfRow(bar, picture);
		const cTextRect rect(picture->m_x, y, 480.0f, y + 20.0f);
		int32 length;
		CFont::PrintString(text, picture->m_x, y, cColour(255, 255, 255, 255), rect, false);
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
	const bool keys = IsMouseUsed(), pc = IsPcMenu();
	if (!keys && !pc)
		return text;
	int32 sign;
	SignOfPicture("btn_cross_PSP", false, &sign);
	if (pc)
		sign = KeysFind(SITUATION_PCMAP, SKELPAD_CROSS);
	uint16 *to = result;
	while (*text && to < result + ARRAY_SIZE(result) - 4) {
		if (text[0] == '~' && text[1] == 'X' && text[2] == '~') {
			if (keys)
				to = AddKeySign(to, sign);
			else { // the other button: see AsInPcMenu in SdlInput.cpp
				*to++ = '~';
				*to++ = 'S';
				*to++ = '~';
			}
			text += 3;
		} else
			*to++ = *text++;
	}
	*to = 0;
	return result;
}
