// The pages "GRAPHICS" and "PS2 GRAPHICS", like that of reVC: what the PC program lets the player choose about the
// picture; "KEYBOARD AND MOUSE" and the pages with the keys. The PS2 has nothing like it. The pages are files of the
// disc and stay as they are; (In this folder and not in fakersl: the game frees the rows, so they have to come from its
// heap.) ours take the place, the letters and the colours of their rows from the page for the display, which gets two
// rows that lead to them, that for the controller gets one
#include "menupage.h"
#include "menuitem.h"
#include "menu.h"
#include "preferences.h"
#include "dmaudio.h"
#include "font.h"
#include "text.h"
#include "settings.h"
#include "menurows.h"
#include "keyrows.h"
#include "keysigns.h"
#include "missionretry.h"
#include "windowrows.h"
#include "pcmenu.h"
#include "../skel/keys.h"

static const char DISPLAY[] = "DISPLAY_PAGE", LAST[] = "screen_pos_MI", CONTROLS[] = "CONTROLS_PAGE",
				  VIBRATION[] = "VibrationMode";

class cOwnMenuItem : public cMultiStateMenuItem {
public:
	const sGraphicsRow *m_row;
	CRGBA m_bright, m_brightFocus;

	virtual void Update()
	{
		const bool dark = IsRowDark(*m_row);
		if (m_option == OWN_RESOLUTION)
			m_numChoices = NumResolutions();
		if (m_option == OWN_RESOLUTION || m_option == OWN_SCREENMODE) // not only the menu changes them
			m_choice = GetOwnPreference(m_option);
		const CRGBA bright = m_ps2.kept ? gPcColour : m_bright;
		m_colour = bright;
		m_focusColour = m_ps2.kept ? CRGBA(255, 255, 255, 255) : m_brightFocus;
		if (dark) {
			m_colour = CRGBA(bright.r / 3, bright.g / 3, bright.b / 3, bright.a);
			m_focusColour = CRGBA(m_focusColour.r / 2, m_focusColour.g / 2, m_focusColour.b / 2, m_focusColour.a);
		}
	}

	// The three places for keys, and below all rows what can be done
	enum { HINT_Y = 208, HINT_Y_PC = 232, HINT_MIDDLE = 240, HINT_WIDTH = 440 };
	void PrintFitting(uint16 *text, float left, float y, float width, uint32 justify, const CRGBA &c)
	{
		const cTextRect rect(left, y, left + width, y + m_height);
		const float normal = m_ps2.kept ? 0.48f : m_fontScale; // not the bold letters of the other rows
		float scale = normal;
		int32 length;
		CFont::SetFontStyle(FONT_STANDARD);
		CFont::Reset();
		CFont::SetScale(scale);
		gLetterWidth = 1.0f;
		while (scale > normal * 0.4f && CFont::GetLineWidth(text, &length, left, rect, false) > width)
			CFont::SetScale(scale -= normal * 0.05f);
		CFont::SetJustify(justify);
		CFont::PrintString(text, left, y, cColour(c.r, c.g, c.b, c.a), rect, false);
	}
	void DrawKeys(bool focused)
	{
		const int32 action = m_option - OWN_KEY;
		const float width = (float)m_width / MAX_KEYS;
		for (int32 i = 0; i < MAX_KEYS; i++) {
			const bool chosen = focused && i == ChosenKey();
			const float left = m_x + i * width;
			if (chosen)
				CSprite2d::DrawRect(CRect(left - 3.0f, m_y - 1.0f, left + width - 5.0f, m_y + 14.0f),
					CRGBA(m_focusColour.r, m_focusColour.g, m_focusColour.b, 90), true);
			uint16 text[8] = { '-', 0 };
			if (chosen && KeysWaiting() == action)
				text[0] = '?';
			else if (const int32 key = KeysOf(action, i))
				AddKeySign(text, key);
			PrintFitting(text, left, m_y, width - 8.0f, TEXT_LEFT, focused ? m_focusColour : m_colour);
		}
		if (focused) {
			uint16 hint[200];
			GetKeyHint(hint);
			PrintFitting(hint, HINT_MIDDLE - HINT_WIDTH / 2, m_ps2.kept ? HINT_Y_PC : HINT_Y, HINT_WIDTH, TEXT_CENTRE,
				CRGBA(255, 255, 255, 255));
		}
	}

	// Some texts are longer than their place. The bold letters have no "%"
	void DrawFittingChoice(const CRGBA &colour)
	{
		const float normal = m_fontScale;
		uint16 text[100];
		const uint16 *from = CText::GetInstance()->Get(m_choices[m_choice].c_str());
		uint32 n = 0;
		while (from[n] && n < ARRAY_SIZE(text) - 1 && !(m_ps2.kept && from[n] == ' ' && from[n + 1] == '%')) {
			text[n] = from[n];
			n++;
		}
		text[n] = 0;
		const cTextRect rect(m_x, m_y, m_x + m_width, m_y + m_height);
		for (SetTextState(); m_fontScale > normal * 0.6f && CFont::GetNumberLines(text, m_x, rect, true) > 1;
			SetTextState())
			m_fontScale -= normal * 0.05f;
		CFont::SetJustify(1 << m_justify);
		CFont::PrintString(text, m_x, m_y, cColour(colour.r, colour.g, colour.b, colour.a), rect, true);
		m_fontScale = normal;
	}
	virtual void Draw()
	{
		cMenuItem::Draw();
		if (m_option >= OWN_KEY)
			DrawKeys(false);
		else
			DrawFittingChoice(m_colour);
	}
	virtual void DrawFocused()
	{
		cMenuItem::DrawFocused();
		if (m_option >= OWN_KEY)
			DrawKeys(true);
		else
			DrawFittingChoice(m_focusColour);
	}

	virtual void HandleInput(int32 input)
	{
		if (input == TRIGGER_CANCEL_PRESSED && ReturnToPcMenu())
			return;
		if ((m_option == OWN_RESOLUTION || m_option == OWN_SCREENMODE) && IsRowDark(*m_row) &&
			(input == TRIGGER_LEFT_PRESSED || input == TRIGGER_RIGHT_PRESSED))
			return;
		if (m_option == OWN_BACK && input == TRIGGER_OK_PRESSED) {
			HandleInput(TRIGGER_CANCEL_PRESSED);
			return;
		}
		if (m_option == OWN_ORIGINAL && input == TRIGGER_OK_PRESSED) {
			LikeTheOriginal();
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_HIGHLIGHT_OPTION, 0);
			cMenu::Instance()->GetPageWithFocus()->UpdateValues();
			return;
		}
		if (m_option == OWN_STANDARDKEYS && input == TRIGGER_OK_PRESSED) {
			KeysStandard();
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_HIGHLIGHT_OPTION, 0);
			cMenuItem::HandleInput(TRIGGER_CANCEL_PRESSED); // back to the page before
			return;
		}
		if (m_option >= OWN_KEY) {
			if (input == TRIGGER_OK_PRESSED) {
				AskForKey(m_option - OWN_KEY);
				DMAudio.PlayFrontEndSound(SOUND_FRONTEND_HIGHLIGHT_OPTION, 0);
				return;
			}
			if (input == TRIGGER_LEFT_PRESSED || input == TRIGGER_RIGHT_PRESSED) {
				ChooseKey(ChosenKey() + (input == TRIGGER_LEFT_PRESSED ? -1 : 1));
				DMAudio.PlayFrontEndSound(SOUND_FRONTEND_ENTER_OR_ADJUST, 0);
				return;
			}
			KeysWait(-1); // another row or page: what was said about the last key goes
		}
		if (m_option == OWN_TRYAGAIN || m_option == OWN_GOON) {
			if (input != TRIGGER_OK_PRESSED && input != TRIGGER_CANCEL_PRESSED) {
				cMultiStateMenuItem::HandleInput(input);
				return;
			}
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_HIGHLIGHT_OPTION, 0);
			if (m_option == OWN_TRYAGAIN && input == TRIGGER_OK_PRESSED)
				RetryMission();
			else
				cMenu::Instance()->m_bCloseWanted = true;
			return;
		}
		cMultiStateMenuItem::HandleInput(input);
	}
};

// ----- the pages
static void
CopyLook(cMultiStateMenuItem *to, const cMultiStateMenuItem *from)
{
	to->m_x = from->m_x;
	to->m_y = from->m_y;
	to->m_width = from->m_width;
	to->m_height = from->m_height;
	to->m_scale = from->m_scale;
	to->m_bVisible = from->m_bVisible;
	to->m_bLabel = from->m_bLabel;
	to->m_labelX = from->m_labelX;
	to->m_labelY = from->m_labelY;
	to->m_colour = from->m_colour;
	to->m_focusColour = from->m_focusColour;
	to->m_fontScaleX = from->m_fontScaleX;
	to->m_fontScale = from->m_fontScale;
	to->m_justify = from->m_justify;
	to->m_justifyVertical = from->m_justifyVertical;
	to->m_font = from->m_font;
}

static void
Go(cMenuItem *item, int32 input, int32 action, const char *target)
{
	item->AddAction(input, action, _STL::string(target), _STL::string(""));
}

static cMultiStateMenuItem *
FindRow(cMenuPage *page, const char *name)
{
	return MenuCast<cMultiStateMenuItem>(page->FindItem(_STL::string(name)));
}

static const char *
RowName(int32 page, int32 i)
{
	static char names[NUM_OWN_PAGES][MAX_GRAPHICS_ROWS][16];
	char *name = names[page][i];
	if (name[0] == 0)
		sprintf(name, "own_row_%d_%d", page, i);
	return name;
}

static const char *
NameOfPage(int32 page)
{
	static const char *const names[NUM_OWN_PAGES] = { "GRAPHICS_PAGE", "PS2_GRAPHICS_PAGE", "MOUSE_PAGE", "KEYS_PAGE_0",
		"KEYS_PAGE_1", "KEYS_PAGE_2", "KEYS_PAGE_3", "STANDARD_KEYS_PAGE", RETRY_PAGE };
	return names[page];
}
static const char *
ParentOfPage(int32 page)
{
	return page < NUM_GRAPHICS_PAGES ? DISPLAY : page == PAGE_MOUSE ? CONTROLS : NameOfPage(PAGE_MOUSE);
}
static const char *
RowOfPage(int32 page) // there
{
	static const char *const names[] = { "graphics_MI", "ps2_graphics_MI", "mouse_MI" };
	if (page < PAGE_KEYS)
		return names[page];
	const sGraphicsPage &mouse = GetOwnPage(PAGE_MOUSE);
	int32 i = 0;
	while (i < mouse.num - 1 && mouse.rows[i].option != OWN_LINK + page)
		i++;
	return RowName(PAGE_MOUSE, i);
}

static cOwnMenuItem *
MakeRow(const sGraphicsRow &r, const char *name, const cMultiStateMenuItem *like)
{
	cOwnMenuItem *row = new cOwnMenuItem;
	CopyLook(row, like);
	row->m_row = &r;
	row->m_bright = row->m_colour;
	row->m_brightFocus = row->m_focusColour;
	row->m_name = _STL::string(name);
	row->m_option = r.option;
	if (r.label) {
		char label[16];
		strcpy(label, r.label);
		memcpy(label, "own_", 4); // with a colon, see FindOwnText
		row->m_label = _STL::string(label);
	}
	if (r.label && r.option < OWN_KEY) {
		Go(row, TRIGGER_LEFT_PRESSED, ACTION_PREV_MENU_STATE, name);
		Go(row, TRIGGER_RIGHT_PRESSED, ACTION_NEXT_MENU_STATE, name);
	}
	for (uint32 k = 0; k < ARRAY_SIZE(r.choices) && r.choices[k]; k++) {
		row->m_choices.push_back(_STL::string(r.choices[k]));
		row->m_numChoices++;
	}
	return row;
}

static void
RemoveRow(cMenuPage *page, const char *name)
{
	cMenuElement *e = page->FindItem(_STL::string(name));
	for (uint32 i = 0; e && i < page->m_items.size(); i++)
		if (page->m_items[i] == e) {
			page->m_items.erase(page->m_items.begin() + i);
			delete e;
			return;
		}
}

void
GoUpAndDown(cMenuItem *item, const char *up, const char *down)
{
	item->ClearActions(TRIGGER_UP_PRESSED);
	item->ClearActions(TRIGGER_DOWN_PRESSED);
	Go(item, TRIGGER_UP_PRESSED, ACTION_HIGHLIGHT_ELEMENT_BY_NAME, up);
	Go(item, TRIGGER_DOWN_PRESSED, ACTION_HIGHLIGHT_ELEMENT_BY_NAME, down);
}

static cMultiStateMenuItem *
MakeEntry(int32 which, const cMultiStateMenuItem *like)
{
	cMultiStateMenuItem *entry = new cMultiStateMenuItem;
	CopyLook(entry, like);
	entry->m_name = _STL::string(RowOfPage(which));
	entry->m_numChoices = 1;
	entry->m_choices.push_back(_STL::string(GetOwnPage(which).entry));
	Go(entry, TRIGGER_OK_PRESSED, ACTION_SET_ACTIVE_PAGE, NameOfPage(which));
	Go(entry, TRIGGER_CANCEL_PRESSED, ACTION_FOCUS_TO_MASTER_PAGE, "");
	return entry;
}

static const char BACK[] = "own_back";

// The help below the picture says how to go back in the style of the PS2, and there is none in that of the PC
static void
AddBackRow(cMenuPage *page, const cMultiStateMenuItem *like)
{
	static const sGraphicsRow back = { OWN_BACK, nil, { "FEM_BCK" }, NUM_SETTINGS, false };
	if (like == nil)
		return;
	cOwnMenuItem *row = MakeRow(back, BACK, like);
	row->m_bLabel = row->m_bVisible = false;
	row->m_y = 272; // the last one
	for (uint32 i = 0; i < like->m_actions[TRIGGER_CANCEL_PRESSED].size(); i++) {
		const cMenuAction *action = like->m_actions[TRIGGER_CANCEL_PRESSED][i];
		row->AddAction(TRIGGER_CANCEL_PRESSED, action->m_type, action->m_target, action->m_value);
	}
	page->AddItem(row);
}

// In the menu of the PC style its lists lead to our pages (PcMenu.cpp), not these rows
static void
ShowRows(cMenuPage *page, const char *const *rows, int32 num, int32 top, int32 height)
{
	cMenuItem *shown[16];
	int32 n = 0;
	for (int32 i = 0; i < num; i++) {
		cMenuItem *e = MenuCast<cMenuItem>(page->FindItem(_STL::string(rows[i])));
		if (e == nil)
			continue;
		bool leads = false;
		for (int32 k = 0; k <= PAGE_MOUSE; k++)
			leads |= strcmp(rows[i], RowOfPage(k)) == 0;
		e->m_bVisible = !leads || !IsPcMenu();
		if (e->m_bVisible)
			shown[n++] = e;
	}
	for (int32 i = 0; i < n; i++) {
		if (height)
			shown[i]->m_y = top + (height * i + (n - 1) / 2) / (n - 1);
	}
}

static const char *const gControlRows[] = { "Config_MI", "Controller_Display_MI", "Invert_MI", VIBRATION,
	RowOfPage(PAGE_MOUSE) };
enum { NUM_CONTROL_ROWS = ARRAY_SIZE(gControlRows) };

static void
LayOutControls(cMenuPage *page)
{
	ShowRows(page, gControlRows, NUM_CONTROL_ROWS, 0, 0);
}

// Below the other rows, above the picture of the controller
static void
AddMouseRow(cMenuPage *page)
{
	enum { SPACING = 13 };
	for (int32 i = 0; i < NUM_CONTROL_ROWS - 1; i++)
		if (FindRow(page, gControlRows[i]) == nil)
			return;
	cMultiStateMenuItem *entry = MakeEntry(PAGE_MOUSE, FindRow(page, VIBRATION));
	entry->m_x = 0;
	entry->m_width = page->m_width;
	entry->m_justify = 1;
	entry->m_bLabel = false;
	entry->m_y += SPACING;
	page->AddItem(entry);
}

static const char *const gDisplayRows[] = { "Brightness_MI", "Subtitles_MI", "RADAR_MODE_MI", "HUD_MODE_MI",
	"mission_retry_MI", "menu_style_MI", RowOfPage(PAGE_GRAPHICS), RowOfPage(PAGE_PS2GRAPHICS), LAST };
enum { NUM_KEPT = 4, NUM_DISPLAY_ROWS = ARRAY_SIZE(gDisplayRows) };

// The first and the last row stay where they were
static void
LayOutDisplay(cMenuPage *page)
{
	const int32 top = page->FindItem(_STL::string(gDisplayRows[0]))->m_y;
	ShowRows(page, gDisplayRows, NUM_DISPLAY_ROWS, top, page->FindItem(_STL::string(LAST))->m_y - top);
}

// Every page for the style that is chosen
static void
SetLook(cMenuPage *page)
{
	if (strcmp(page->m_name.c_str(), "MASTER") == 0) // the names of the pages, only there on the PS2
		return;
	SetPs2Look(page);
	if (FindRow(page, RowOfPage(PAGE_MOUSE)))
		LayOutControls(page);
	else if (FindRow(page, gDisplayRows[NUM_KEPT]))
		LayOutDisplay(page);
	cMenuElement *back = page->FindItem(_STL::string(BACK));
	if (back)
		back->m_bVisible = IsPcMenu();
	if (IsPcMenu())
		SetPcLook(page);
	if (back)
		LinkRows(page);
}

// Two rows that lead to our pages and two that only the PC program has. Those of the game for the wide screen and the
// trails are in our pages, so they go
void
AddOwnRows(cMenuPage *page)
{
	const char *name = page->m_name.c_str();
	if (strcmp(name, "LOAD_PAGE") == 0)
		AddBackRow(page, FindRow(page, "LoadGame_MI"));
	else if (strncmp(name, "AUDIO_PAGE", 10) == 0) // and ..._WIDE
		AddBackRow(page, FindRow(page, "MONO_STEREO"));
	else if (strncmp(name, CONTROLS, sizeof(CONTROLS) - 1) == 0) {
		AddMouseRow(page);
		AddBackRow(page, FindRow(page, VIBRATION));
	}
	if (strcmp(name, DISPLAY) != 0) {
		SetLook(page);
		return;
	}
	const cMultiStateMenuItem *last = FindRow(page, LAST);
	for (int32 i = 0; i < NUM_KEPT; i++)
		if (page->FindItem(_STL::string(gDisplayRows[i])) == nil)
			return;
	if (last == nil)
		return;
	for (int32 i = 0; i < NUM_GRAPHICS_PAGES; i++)
		page->AddItem(MakeEntry(i, last));
	static const sGraphicsRow *const own[] = { &gMissionRetryRow, &gMenuStyleRow };
	for (uint32 i = 0; i < ARRAY_SIZE(own); i++) {
		cMultiStateMenuItem *row = MakeRow(*own[i], gDisplayRows[NUM_KEPT + i], FindRow(page, gDisplayRows[1]));
		Go(row, TRIGGER_CANCEL_PRESSED, ACTION_FOCUS_TO_MASTER_PAGE, "");
		page->AddItem(row);
	}
	RemoveRow(page, "wide_scr_MI");
	RemoveRow(page, "Trails_MI");
	AddBackRow(page, FindRow(page, gDisplayRows[1]));
	SetLook(page);
}

void
LayOutPages()
{
	cMenu *menu = cMenu::Instance();
	for (uint32 i = 0; i < menu->m_pages.size(); i++) {
		cMenuPage *page = menu->m_pages[i];
		SetLook(page);
	}
}

cMenuPage *
MakeOwnPage(int32 which)
{
	enum { TOP = 44, BOTTOM = 192, WIDTH = 220, SPACING = 24 };
	const sGraphicsPage &g = GetOwnPage(which);
	cMenuPage *page = new cMenuPage("DspPg_US");
	SetPs2Look(page); // AddOwnRows was there already
	cMultiStateMenuItem *normal = FindRow(page, "Subtitles_MI"), *centred = FindRow(page, LAST),
						*title = FindRow(page, "UnNamed Asset4");
	if (normal == nil || centred == nil || title == nil) {
		delete page;
		return nil;
	}
	cOwnMenuItem *rows[MAX_GRAPHICS_ROWS];
	const int32 height = g.num == 2 ? SPACING : BOTTOM - TOP, top = (TOP + BOTTOM - height) / 2;
	for (int32 i = 0; i < g.num; i++) {
		const sGraphicsRow &r = g.rows[i];
		cOwnMenuItem *row = rows[i] = MakeRow(r, RowName(which, i), r.label ? normal : centred);
		row->m_y = top + height * i / (g.num - 1);
		if (r.label)
			row->m_width = WIDTH;
		if (r.option >= OWN_LINK && r.option < OWN_KEY)
			Go(row, TRIGGER_OK_PRESSED, ACTION_SET_ACTIVE_PAGE, NameOfPage(r.option - OWN_LINK));
		GoUpAndDown(row, RowName(which, (i + g.num - 1) % g.num), RowName(which, (i + 1) % g.num));
		if (which == PAGE_RETRY)
			continue;
		Go(row, TRIGGER_CANCEL_PRESSED, ACTION_SET_ACTIVE_PAGE, ParentOfPage(which));
		Go(row, TRIGGER_CANCEL_PRESSED, ACTION_HIGHLIGHT_ELEMENT_BY_NAME, RowOfPage(which));
	}
	title->SetChoice(0, _STL::string(g.title));
	title->m_width = 2 * title->m_width; // two words
	// the background and the title stay. In place: this vector has no operator= of its own
	uint32 kept = 0;
	for (uint32 i = 0; i < page->m_items.size(); i++) {
		cMenuElement *e = page->m_items[i];
		if (e == title || MenuCast<cImageMenuItem>(e))
			page->m_items[kept++] = e;
		else
			delete e;
	}
	page->m_items.erase(page->m_items.begin() + kept, page->m_items.end());
	for (int32 i = 0; i < g.num; i++)
		page->AddItem(rows[i]);
	page->m_name = _STL::string(NameOfPage(which));
	page->m_firstItem = _STL::string(RowName(which, 0));
	if (which == PAGE_RETRY)
		page->m_helpBar = 0; // with "select"
	else if (which != PAGE_STANDARDKEYS) // has a row for it
		AddBackRow(page, rows[g.num - 1]);
	SetLook(page);
	return page;
}
