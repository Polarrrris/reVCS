// The pages "GRAPHICS" and "PS2 GRAPHICS", like that of reVC: what the PC program lets the player choose about the
// picture. The PS2 has nothing like it. The pages are files of the disc and stay as they are; (In this folder and not
// in fakersl: the game frees the rows, so they have to come from its heap.) ours take the place, the letters and the
// colours of their rows from the page for the display, which gets two rows that lead to them
#include "menupage.h"
#include "menuitem.h"
#include "menu.h"
#include "preferences.h"
#include "dmaudio.h"
#include "settings.h"
#include "menurows.h"

static const char DISPLAY[] = "DISPLAY_PAGE", LAST[] = "screen_pos_MI";

class cOwnMenuItem : public cMultiStateMenuItem {
public:
	const sGraphicsRow *m_row;
	CRGBA m_bright, m_brightFocus;

	virtual void Update()
	{
		const bool dark = IsRowDark(*m_row);
		m_colour = m_bright;
		m_focusColour = m_brightFocus;
		if (dark) {
			m_colour = CRGBA(m_bright.r / 3, m_bright.g / 3, m_bright.b / 3, m_bright.a);
			m_focusColour = CRGBA(m_brightFocus.r / 2, m_brightFocus.g / 2, m_brightFocus.b / 2, m_brightFocus.a);
		}
	}

	virtual void HandleInput(int32 input)
	{
		if (m_option == OWN_ORIGINAL && input == TRIGGER_OK_PRESSED) {
			LikeTheOriginal();
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_HIGHLIGHT_OPTION, 0);
			cMenu::Instance()->GetPageWithFocus()->UpdateValues();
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
RowOfPage(int32 page)
{
	return page == PAGE_GRAPHICS ? "graphics_MI" : "ps2_graphics_MI";
}
static const char *
NameOfPage(int32 page)
{
	return page == PAGE_GRAPHICS ? "GRAPHICS_PAGE" : "PS2_GRAPHICS_PAGE";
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

static void
GoUpAndDown(cMenuItem *item, const char *up, const char *down)
{
	item->ClearActions(TRIGGER_UP_PRESSED);
	item->ClearActions(TRIGGER_DOWN_PRESSED);
	Go(item, TRIGGER_UP_PRESSED, ACTION_HIGHLIGHT_ELEMENT_BY_NAME, up);
	Go(item, TRIGGER_DOWN_PRESSED, ACTION_HIGHLIGHT_ELEMENT_BY_NAME, down);
}

// Two rows that lead to our pages. Those of the game for the wide screen and the trails are in these pages, so they go.
// The first and the last row stay where they were
void
AddOwnRows(cMenuPage *page)
{
	static const char *const rows[] = { "Brightness_MI", "Subtitles_MI", "RADAR_MODE_MI", "HUD_MODE_MI",
		RowOfPage(PAGE_GRAPHICS), RowOfPage(PAGE_PS2GRAPHICS), LAST };
	enum { NUM_KEPT = 4, NUM = ARRAY_SIZE(rows) };
	if (strcmp(page->m_name.c_str(), DISPLAY) != 0)
		return;
	const cMultiStateMenuItem *last = FindRow(page, LAST);
	for (int32 i = 0; i < NUM_KEPT; i++)
		if (page->FindItem(_STL::string(rows[i])) == nil)
			return;
	if (last == nil)
		return;
	for (int32 i = 0; i < NUM_GRAPHICS_PAGES; i++) {
		cMultiStateMenuItem *entry = new cMultiStateMenuItem;
		CopyLook(entry, last);
		entry->m_name = _STL::string(RowOfPage(i));
		entry->m_numChoices = 1;
		entry->m_choices.push_back(_STL::string(gGraphicsPages[i].entry));
		Go(entry, TRIGGER_OK_PRESSED, ACTION_SET_ACTIVE_PAGE, NameOfPage(i));
		Go(entry, TRIGGER_CANCEL_PRESSED, ACTION_FOCUS_TO_MASTER_PAGE, "");
		page->AddItem(entry);
	}
	RemoveRow(page, "wide_scr_MI");
	RemoveRow(page, "Trails_MI");
	const int32 top = page->FindItem(_STL::string(rows[0]))->m_y, height = last->m_y - top;
	for (int32 i = 0; i < NUM; i++)
		if (cMenuItem *e = MenuCast<cMenuItem>(page->FindItem(_STL::string(rows[i])))) {
			e->m_y = top + (height * i + (NUM - 1) / 2) / (NUM - 1);
			GoUpAndDown(e, rows[(i + NUM - 1) % NUM], rows[(i + 1) % NUM]);
		}
}

static const char *
RowName(int32 page, int32 i)
{
	static char names[NUM_GRAPHICS_PAGES][MAX_GRAPHICS_ROWS][16];
	char *name = names[page][i];
	if (name[0] == 0)
		sprintf(name, "own_row_%d_%d", page, i);
	return name;
}

cMenuPage *
MakeOwnPage(int32 which)
{
	enum { TOP = 44, BOTTOM = 192, WIDTH = 220 };
	const sGraphicsPage &g = gGraphicsPages[which];
	cMenuPage *page = new cMenuPage("DspPg_US");
	cMultiStateMenuItem *normal = FindRow(page, "Subtitles_MI"), *centred = FindRow(page, LAST),
						*title = FindRow(page, "UnNamed Asset4");
	if (normal == nil || centred == nil || title == nil) {
		delete page;
		return nil;
	}
	cOwnMenuItem *rows[MAX_GRAPHICS_ROWS];
	for (int32 i = 0; i < g.num; i++) {
		const sGraphicsRow &r = g.rows[i];
		cOwnMenuItem *row = rows[i] = new cOwnMenuItem;
		CopyLook(row, r.label ? normal : centred);
		row->m_row = &r;
		row->m_bright = row->m_colour;
		row->m_brightFocus = row->m_focusColour;
		row->m_name = _STL::string(RowName(which, i));
		row->m_y = TOP + (BOTTOM - TOP) * i / (g.num - 1);
		row->m_option = r.option;
		if (r.label) {
			row->m_width = WIDTH;
			char label[16];
			strcpy(label, r.label);
			memcpy(label, "own_", 4); // with a colon, see FindOwnText
			row->m_label = _STL::string(label);
			Go(row, TRIGGER_LEFT_PRESSED, ACTION_PREV_MENU_STATE, RowName(which, i));
			Go(row, TRIGGER_RIGHT_PRESSED, ACTION_NEXT_MENU_STATE, RowName(which, i));
		}
		for (uint32 k = 0; k < ARRAY_SIZE(r.choices) && r.choices[k]; k++) {
			row->m_choices.push_back(_STL::string(r.choices[k]));
			row->m_numChoices++;
		}
		GoUpAndDown(row, RowName(which, (i + g.num - 1) % g.num), RowName(which, (i + 1) % g.num));
		Go(row, TRIGGER_CANCEL_PRESSED, ACTION_SET_ACTIVE_PAGE, DISPLAY);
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
	return page;
}
