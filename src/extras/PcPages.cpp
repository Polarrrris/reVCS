// The pages of the menu in the PC style: the picture behind them without the black bar for the help, and the rows as in
// III and Vice City, their names on the left and the values on the right. The places in the files of the game are kept
// in cMenuItem::m_ps2 and come back with the style of the PS2
#include "menupage.h"
#include "menuitem.h"
#include "custommenuitems.h"
#include "menu.h"
#include "font.h"
#include "render.h"
#include "display.h"
#include "sprite2d.h"
#include "text.h"
#include "preferences.h"
#include "graphicsrows.h"
#include "menurows.h"
#include "pcmenu.h"

// The sizes of Vice City's pages: a row takes 25 of its 448 lines. They stay as wide as on a 4:3 screen
enum { VALUE_WIDTH = 170, TOP = 52, BOTTOM = 244, SPACING = 15, MAX_ROWS = 32 };
static int32 gLeft = 40, gRight = 440;

// Its letters are wider than the game draws them here
float gLetterWidth = 1.0f;
static const float WIDER = 1.3f, LETTERS = 0.38f;
const CRGBA gPcColour(237, 130, 180, 255); // that of the titles in the files of the game's menu

static bool
IsPage(const cMenuPage *page, const char *name) // and ..._WIDE
{
	return strncmp(page->m_name.c_str(), name, strlen(name)) == 0;
}

static cImageMenuItem *
PictureOf(cMenuPage *page)
{
	cImageMenuItem *image = MenuCast<cImageMenuItem>(page->FindItem(_STL::string("Background")));
	return image && strcmp(image->m_texture.c_str(), "Frontend_background") == 0 ? image : nil;
}

// What can be chosen, from top to bottom; not the titles
static int32
FindRows(cMenuPage *page, cMenuItem **rows)
{
	int32 num = 0;
	for (uint32 i = 0; i < page->m_items.size() && num < MAX_ROWS; i++) {
		cMenuItem *row = MenuCast<cMultiStateMenuItem>(page->m_items[i]);
		if (row == nil)
			row = MenuCast<cSliderMenuItem>(page->m_items[i]);
		uint32 actions = 0;
		for (int32 k = 0; row && k < NUM_TRIGGERS; k++)
			actions += row->m_actions[k].size();
		if (actions == 0 || !row->m_bVisible || row->m_font == FONT_BANK)
			continue;
		int32 place = num++;
		for (; place > 0 && rows[place - 1]->m_y > row->m_y; place--)
			rows[place] = rows[place - 1];
		rows[place] = row;
	}
	return num;
}

static void
Keep(cMenuItem *item)
{
	sPs2Look &k = item->m_ps2;
	if (k.kept)
		return;
	k.kept = true;
	k.x = item->m_x;
	k.y = item->m_y;
	k.width = item->m_width;
	k.height = item->m_height;
	k.justify = item->m_justify;
	k.font = item->m_font;
	k.fontScale = item->m_fontScale;
	k.colour = item->m_colour;
	k.focusColour = item->m_focusColour;
}

static void
Restore(cMenuItem *item)
{
	sPs2Look &k = item->m_ps2;
	if (!k.kept)
		return;
	k.kept = false;
	k.labelWidth = 0;
	item->m_x = k.x;
	item->m_y = k.y;
	item->m_width = k.width;
	item->m_height = k.height;
	item->m_justify = k.justify;
	item->m_font = k.font;
	item->m_fontScale = k.fontScale;
	item->m_colour = k.colour;
	item->m_focusColour = k.focusColour;
}

static cMenuItem *
Move(cMenuPage *page, const char *name, int32 down, int32 higher)
{
	cMenuItem *item = MenuCast<cMenuItem>(page->FindItem(_STL::string(name)));
	if (item) {
		Keep(item);
		item->m_y += down;
		item->m_height += higher;
	}
	return item;
}

void
SetPs2Look(cMenuPage *page)
{
	for (uint32 i = 0; i < page->m_items.size(); i++)
		if (cMenuItem *item = MenuCast<cMenuItem>(page->m_items[i]))
			Restore(item);
	if (cMenuItem *picture = PictureOf(page))
		picture->m_bVisible = true;
}

static void
SetPlaces(cMenuPage *page, cMenuItem **rows, int32 num)
{
	const bool keys = IsPage(page, "KEYS_PAGE"), pad = IsPage(page, "CONTROLS_PAGE"),
			   radio = IsPage(page, "AUDIO_PAGE");
	// "back" stands below the picture of the controller or the signs of the radio stations
	const int32 bottom = keys ? 228 : pad ? 96 : radio ? 112 : BOTTOM, top = pad ? 46 : TOP;
	const int32 even = pad || radio ? num - 1 : num;
	const float spacing = Min((float)SPACING, (bottom - top) / Max(even - 1.0f, 1.0f));
	for (int32 i = 0; i < num; i++) {
		cMenuItem *row = rows[i];
		cSliderMenuItem *slider = MenuCast<cSliderMenuItem>(row);
		enum { BOX = 10, GAP = 3, LINE = 12 };
		row->m_y = i < even ? top + (int32)(i * spacing + 0.5f) : BOTTOM;
		if (!row->m_bLabel) {
			row->m_x = gLeft;
			row->m_width = gRight - gLeft;
			row->m_justify = 0;
			continue;
		}
		if (keys) { // three places
			row->m_x = gLeft + (gRight - gLeft) * 2 / 5;
			row->m_width = gRight - row->m_x;
		} else {
			row->m_width = slider ? slider->m_numSteps * BOX - GAP : VALUE_WIDTH;
			row->m_x = gRight - row->m_width;
			row->m_justify = 2;
		}
		row->m_ps2.labelWidth = (keys || slider ? row->m_x : gRight - VALUE_WIDTH / 2) - gLeft - LINE;
	}
	if (pad)
		Move(page, "pad", page->m_name == "CONTROLS_PAGE" ? 15 : 21, 0);
	if (radio)
		Move(page, "CUSTOM_RADIO_ICONS_MI", 5, 0);
}

void
SetPcLook(cMenuPage *page)
{
	const bool wide = WIDE_LAYOUT(cPreferences::Instance()->GetWidescreen());
	gLeft = wide ? 70 : 56;
	gRight = 480 - gLeft;
	const float perLine = 0.0315f;
	cMenuItem *rows[MAX_ROWS];
	const int32 num = FindRows(page, rows);
	for (int32 i = 0; i < num; i++) {
		Keep(rows[i]);
		rows[i]->m_font = FONT_HEADING;
		rows[i]->m_focusColour = CRGBA(255, 255, 255, 255);
	}
	if (IsPage(page, "CONTROLS_PAGE") || IsPage(page, "AUDIO_PAGE") || IsPage(page, "DISPLAY_PAGE") ||
		IsPage(page, "GRAPHICS_PAGE") || IsPage(page, "PS2_GRAPHICS_PAGE") || IsPage(page, "MOUSE_PAGE") ||
		IsPage(page, "KEYS_PAGE"))
		SetPlaces(page, rows, num);
	else if (IsPage(page, "LOAD_PAGE"))
		for (int32 i = 0; i < num; i++)
			rows[i]->m_y = 100 + i * SPACING;
	int32 distance = SPACING;
	for (int32 i = 1; i < num; i++)
		if (rows[i]->m_y != rows[i - 1]->m_y)
			distance = Min(distance, rows[i]->m_y - rows[i - 1]->m_y);
	for (int32 i = 0; i < num; i++)
		rows[i]->m_fontScale = Min(LETTERS, distance * perLine);
	if (IsPage(page, "STATS_PAGE") || IsPage(page, "BRIEF_PAGE"))
		for (uint32 i = 0; i < page->m_items.size(); i++) { // these reach to the edges of the screen
			cMenuItem *item = MenuCast<cMenuItem>(page->m_items[i]);
			if (item == nil || item->m_font == FONT_BANK || MenuCast<cImageMenuItem>(item))
				continue;
			Keep(item);
			item->m_x = 240 + (item->m_x - 240) * 4 / 5;
			item->m_width = item->m_width * 4 / 5;
			if (item->m_y < TOP) // the line above the others
				item->m_y = TOP - 2;
		}
	// where the black bar was
	enum { BAR = 40 };
	Move(page, "Brief_Scroll_Titles", 0, BAR);
	Move(page, "Stats_Scroll_Titles", 0, BAR);
	Move(page, "Stats_Scroll_values", 0, BAR);
	Move(page, "Map_AE", 0, 272 - 224);
	for (uint32 i = 0; i < page->m_items.size(); i++) { // one colour for all texts
		cMenuItem *item = MenuCast<cMenuItem>(page->m_items[i]);
		const CRGBA blue(30, 255, 255, 255);
		if (item == nil || MenuCast<cImageMenuItem>(item) || memcmp(&item->m_colour, &blue, 3) != 0)
			continue;
		Keep(item);
		item->m_colour = gPcColour;
	}
	if (cMenuItem *picture = PictureOf(page))
		picture->m_bVisible = false; // DrawPcPage draws it
}

// Up and down go through the rows that are shown
void
LinkRows(cMenuPage *page)
{
	cMenuItem *rows[MAX_ROWS];
	const int32 num = FindRows(page, rows);
	for (int32 i = 0; i < num; i++)
		GoUpAndDown(rows[i], rows[(i + num - 1) % num]->m_name.c_str(), rows[(i + 1) % num]->m_name.c_str());
}

// ----- the drawing
// Behind what is chosen
void
DrawPcBar(float left, float right, float y, float scale)
{
	const float middle = y + 17.5f * scale, half = 19.5f * scale;
	CSprite2d::DrawRect(CRect(left, middle - half, right, middle + half), CRGBA(255, 255, 255, 80), true);
}

// The lower part of the picture is the black bar for the help. What is above it fills the screen in the same
// proportions
static void
DrawPicture(const cImageMenuItem *picture)
{
	const float part = 0.82f, left = 1.0f - part;
	const CRGBA c = picture->m_colour;
	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, picture->m_image->raster);
	gGSDevice.SetWrap(1, 1);
	CSprite2d::SetVertices(
		CRect(0.0f, 0.0f, 480.0f, 272.0f), c, c, c, c, left, 0.0f, 1.0f, 0.0f, left, part, 1.0f, part);
	Draw2DPrimitive(rslPRIMTYPETRIFAN, CSprite2d::maVertices, 4);
}

// For the lists: any page has it
void
DrawPcBackground()
{
	cMenu *menu = cMenu::Instance();
	for (uint32 i = 0; i < menu->m_pages.size(); i++)
		if (cImageMenuItem *picture = PictureOf(menu->m_pages[i])) {
			DrawPicture(picture);
			return;
		}
}

void
DrawPcPage(cMenuPage *page)
{
	cImageMenuItem *picture = PictureOf(page);
	if (!IsPcMenu() || picture == nil)
		return;
	DrawPicture(picture);
	cMenuItem *row = page->m_focus;
	if (cMenu::Instance()->GetPageWithFocus() != page || row == nil || !row->m_bVisible || row->m_font != FONT_HEADING)
		return;
	enum { BEYOND = 10 };
	float left = gLeft, right = gRight;
	if (row->m_justify == 1) {
		cMultiStateMenuItem *word = MenuCast<cMultiStateMenuItem>(row);
		if (word == nil)
			return;
		int32 length;
		row->SetTextState();
		const float width = CFont::GetLineWidth(CText::GetInstance()->Get(word->m_choices[word->m_choice].c_str()),
			&length, 0, cTextRect(0.0f, 0.0f, 480.0f, 60.0f), false);
		left = row->m_x + (row->m_width - width) / 2;
		right = left + width;
	}
	DrawPcBar(left - BEYOND, right + BEYOND, row->m_y, row->m_fontScale);
}

void
SetPcLetters(const cMenuItem *row)
{
	gLetterWidth = row->m_ps2.kept && row->m_font == FONT_HEADING ? WIDER : 1.0f;
}

// One bar beside the other, from low to high
bool
DrawPcSlider(cSliderMenuItem *slider, float position)
{
	if (!slider->m_ps2.kept)
		return false;
	enum { STEP = 10, WIDTH = 5, LOWEST = 3, TALL = 10 };
	const bool focused = cMenu::Instance()->GetPageWithFocus()->m_focus == slider;
	const CRGBA on = focused ? slider->m_focusColour : slider->m_colour, off(on.r / 4, on.g / 4, on.b / 4, 255);
	const float bottom = slider->m_y + 11.5f, shadow = 1.0f;
	const int32 halfColours = gHalfColours2D;
	gHalfColours2D = 0;
	for (int32 i = 0; i < slider->m_numSteps; i++) {
		const float x = slider->m_x + i * STEP + STEP - WIDTH - 3,
					tall = LOWEST + (float)(TALL - LOWEST) * i / Max(slider->m_numSteps - 1, 1);
		const bool filled = (i + 0.5f) / slider->m_numSteps < position;
		CSprite2d::DrawRect(
			CRect(x + shadow, bottom - tall + shadow, x + WIDTH + shadow, bottom + shadow), CRGBA(0, 0, 0, 255), true);
		CSprite2d::DrawRect(CRect(x, bottom - tall, x + WIDTH, bottom), filled ? on : off, true);
	}
	gHalfColours2D = halfColours;
	return true;
}

// The name of a row on the left, without the colon that the texts of the game have
bool
DrawPcLabel(cMenuItem *row)
{
	if (row->m_ps2.labelWidth == 0)
		return false;
	uint16 text[100];
	const uint16 *from = CText::GetInstance()->Get(row->m_label.c_str());
	uint32 n = 0;
	while (from[n] && n < ARRAY_SIZE(text) - 1) {
		text[n] = from[n];
		n++;
	}
	while (n > 0 && (text[n - 1] == ':' || text[n - 1] == ' '))
		n--;
	text[n] = 0;
	const float width = row->m_ps2.labelWidth;
	const cTextRect rect(gLeft, row->m_y, gLeft + width, row->m_y + row->m_height);
	float scale = row->m_fontScale;
	int32 length;
	CFont::SetFontStyle(row->m_font);
	CFont::SetJustify(TEXT_LEFT);
	while (scale > row->m_fontScale * 0.5f && CFont::GetLineWidth(text, &length, gLeft, rect, false) > width)
		CFont::SetScale(scale -= row->m_fontScale * 0.05f);
	CFont::PrintString(text, gLeft, row->m_y, CFont::GetColour(), rect, false);
	CFont::SetScale(row->m_fontScale);
	return true;
}
