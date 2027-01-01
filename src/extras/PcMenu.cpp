// The menu in the way of III and Vice City on the PC: a list of everything in the middle, another one with the options,
// and the end of the program. What it looks like comes from this game: one of its loading pictures in the colour of its
// menu, its handwriting for the titles and the two colours of its texts. The pages are the same as in the menu of the
// PS2, which has their names below the picture; SETTING_MENUSTYLE chooses between the two
#include "menupage.h"
#include "menuitem.h"
#include "custommenuitems.h"
#include "menu.h"
#include "pools.h"
#include "dmaudio.h"
#include "font.h"
#include "pad.h"
#include "render.h"
#include "sprite2d.h"
#include "streaming.h"
#include "text.h"
#include "texlist.h"
#include "graphicsrows.h"
#include "menupointer.h"
#include "menurows.h"
#include "pcmenu.h"
#include "settings.h"
#include "../skel/window.h"

enum { LIST_MAIN, LIST_OPTIONS, LIST_QUIT, NUM_LISTS };
enum { DO_RESUME, DO_PAGE, DO_LIST, DO_QUIT };
struct sEntry {
	const char *text;
	int32 what, list;
	const char *page, *tab; // tab: what has the focus in the menu of the PS2 then
};
struct sList {
	const char *title, *question;
	sEntry entries[8];
	int32 num, parent;
};
static const sList gLists[NUM_LISTS] = {
	{ nil, nil,
		{
			{ "OWN_RSM", DO_RESUME },
			{ "FEB_MAP", DO_PAGE, 0, "MAP_PAGE", "Map_t" },
			{ "FEH_BRI", DO_PAGE, 0, "BRIEF_PAGE", "Brief_t" },
			{ "FEH_LOA", DO_PAGE, 0, "LOAD_PAGE", "Game_t" },
			{ "FEP_STA", DO_PAGE, 0, "STATS_PAGE", "Stats_t" },
			{ "OWN_OPT", DO_LIST, LIST_OPTIONS },
			{ "OWN_QIT", DO_LIST, LIST_QUIT },
		},
		7, LIST_MAIN },
	{ "OWN_OPT", nil,
		{
			{ "FEB_CON", DO_PAGE, 0, "CONTROLS_PAGE", "Controls_t" },
			{ "OWN_TIM", DO_PAGE, 0, "MOUSE_PAGE", "Controls_t" },
			{ "FEB_AUD", DO_PAGE, 0, "AUDIO_PAGE", "Audio_t" },
			{ "FEB_DIS", DO_PAGE, 0, "DISPLAY_PAGE", "Display_t" },
			{ "OWN_TIG", DO_PAGE, 0, "GRAPHICS_PAGE", "Display_t" },
			{ "OWN_TIT", DO_PAGE, 0, "PS2_GRAPHICS_PAGE", "Display_t" },
			{ "FEM_BCK", DO_LIST, LIST_MAIN },
		},
		7, LIST_MAIN },
	{ "OWN_QIT", "OWN_QIQ",
		{
			{ "FEM_NO", DO_LIST, LIST_MAIN },
			{ "FEM_YES", DO_QUIT },
		},
		2, LIST_MAIN },
};
static int32 gList, gFocus[NUM_LISTS];

// ----- one of the loading pictures behind the lists, every time another, and the name of the game. Both are files of
// the disc that the game reads for other purposes
struct sPicture {
	const char *slot;
	CSprite2d sprite;
};
static sPicture gPeople = { "pcmenu1" }, gLogo = { "pcmenu2" };

static void
Unload(sPicture &p)
{
	const int32 slot = CTexListStore::FindTexListSlot(p.slot);
	if (p.sprite.m_pTexture == nil || slot == -1)
		return;
	CStreaming::UnregisterPointer(&p.sprite, 1);
	p.sprite.m_pTexture = nil;
	CTexListStore::RemoveTexList(slot);
}

static void
Load(sPicture &p, const char *name)
{
	char file[64];
	Unload(p);
	sprintf(file, "cdrom0:/RUNDATA/SPLASH/%s.XTX", name);
	int32 slot = CTexListStore::FindTexListSlot(p.slot);
	if (slot == -1)
		slot = CTexListStore::AddTexListSlot(p.slot);
	CTexListStore::PushCurrentTexList();
	CTexListStore::LoadFile(file, slot);
	if (RslTexList *list = CTexListStore::ms_pTexListPool->GetSlot(slot)->texList) {
		p.sprite.m_pTexture = RslTexListFindNamedTexture(list, name);
		CStreaming::RegisterPointer(&p.sprite, 1, true);
	}
	CTexListStore::PopCurrentTexList();
}

// Those with the face in the part that is shown, and the colours of what is behind them: at the top, in the middle and
// at the bottom of the picture
struct sPeople {
	const char *name;
	uint8 behind[3][3];
};
static const sPeople gAllPeople[] = {
	{ "loadsc9", { { 148, 219, 243 }, { 160, 220, 243 }, { 168, 231, 250 } } },
	{ "loadsc7", { { 10, 83, 120 }, { 9, 63, 87 }, { 4, 35, 51 } } },
	{ "loadsc5", { { 255, 94, 112 }, { 255, 180, 165 }, { 26, 122, 162 } } },
	{ "loadsc4", { { 249, 165, 215 }, { 190, 140, 165 }, { 103, 152, 174 } } },
	{ "loadsc11", { { 150, 243, 225 }, { 140, 195, 232 }, { 132, 162, 237 } } },
	{ "loadsc2", { { 87, 191, 219 }, { 67, 165, 182 }, { 140, 195, 200 } } },
	{ "loadsc6", { { 77, 142, 207 }, { 60, 100, 177 }, { 7, 46, 103 } } },
	{ "loadsc1", { { 174, 231, 231 }, { 49, 100, 110 }, { 0, 57, 59 } } },
	{ "loadsc10", { { 202, 255, 255 }, { 190, 255, 249 }, { 170, 175, 129 } } },
};
static int32 gShown = -1;

static void
LoadPictures()
{
	gShown = (gShown + 1) % ARRAY_SIZE(gAllPeople);
	Load(gPeople, gAllPeople[gShown].name);
	Load(gLogo, "splash2");
}

static void
UnloadPictures()
{
	Unload(gPeople);
	Unload(gLogo);
}

// ----- where things are
enum { MIDDLE = 240, SPACING = 18, HALF_WIDTH = 100, HEIGHT = 272, PEOPLE_TOP = 72 };
static float
TopOfList(const sList &list)
{
	return (list.question ? 160 : 140) - (list.num - 1) * SPACING / 2.0f; // middle of the first row
}

static int32
EntryAt(const sList &list, float x, float y)
{
	const float row = (y - TopOfList(list)) / SPACING + 0.5f;
	return fabsf(x - MIDDLE) < HALF_WIDTH && row >= 0.0f && row < list.num ? (int32)row : -1;
}

// ----- what can be done
bool
IsPcMenu()
{
	return GetSetting(SETTING_MENUSTYLE) == MENUSTYLE_PC;
}

static void
Sound(int32 sound)
{
	DMAudio.PlayFrontEndSound(sound, 0);
}

static void
OpenList(int32 list)
{
	if (gLists[list].parent == gList) // from above, not back
		gFocus[list] = 0;
	gList = list;
}

static bool gTextsRun;
bool
DoTextsRun()
{
	int32 input;
	if (gTextsRun && cMenu::Instance()->GetInput(&input) &&
		(input == TRIGGER_UP_PRESSED || input == TRIGGER_DOWN_PRESSED))
		gTextsRun = false;
	return gTextsRun;
}
void
StopTexts()
{
	gTextsRun = false;
}
static void
StartTexts(cMenuPage *page) // not with an empty page: there is a good part of them already
{
	gTextsRun = true;
	for (uint32 i = 0; i < page->m_items.size(); i++)
		if (cScrollingMenuItem *text = MenuCast<cScrollingMenuItem>(page->m_items[i]))
			text->m_offset = text->m_height * 0.8f;
}

static void
Choose(const sEntry &e)
{
	cMenu *menu = cMenu::Instance();
	if (e.what != DO_PAGE)
		Sound(SOUND_FRONTEND_HIGHLIGHT_OPTION);
	switch (e.what) {
	case DO_RESUME: menu->m_bCloseWanted = true; break;
	case DO_LIST: OpenList(e.list); break;
	case DO_QUIT: WindowQuit(); break;
	case DO_PAGE:
		menu->m_pMaster->SetFocusItem(_STL::string(e.tab));
		menu->OpenPage(e.page);
		if (menu->m_nPage < 0)
			menu->OpenPage("MAP_PAGE");
		else {
			StartTexts(menu->m_pages[menu->m_nPage]);
			cMenuAction(ACTION_FOCUS_TO_ACTIVE_PAGE, _STL::string(""), _STL::string("")).Execute(); // with its sound
		}
		break;
	}
}

void
PcMenuOpened()
{
	if (!IsPcMenu())
		return;
	gList = LIST_MAIN;
	gFocus[LIST_MAIN] = 0;
	LayOutPages();
	LoadPictures();
}

void
PcMenuClosed()
{
	UnloadPictures();
}

bool
PcMenuInside()
{
	return IsPcMenu() && cMenu::Instance()->TabsHaveFocus() && gList != LIST_MAIN;
}

bool
HandlePcMenu()
{
	if (!IsPcMenu())
		return false;
	cMenuPage *tabs = cMenu::Instance()->m_pMaster.Get();
	const sList &list = gLists[gList];
	int32 &focus = gFocus[gList];
	sPointer p;
	if (GetMenuPointer(&p) && (p.moved || p.clicked)) {
		const int32 at = EntryAt(list, p.x, p.y);
		if (at >= 0 && at != focus) {
			focus = at;
			Sound(SOUND_FRONTEND_ENTER_OR_ADJUST);
		}
		if (at >= 0 && p.clicked) {
			Choose(list.entries[at]);
			return true;
		}
	}
	int32 input;
	if (!cMenu::Instance()->GetInput(&input)) {
		tabs->m_bButtonDown = false;
		return true;
	}
	if (tabs->m_bButtonDown) // it has to be released first
		return true;
	tabs->m_bButtonDown = true;
	switch (input) {
	case TRIGGER_UP_PRESSED:
	case TRIGGER_DOWN_PRESSED:
		focus = (focus + (input == TRIGGER_UP_PRESSED ? list.num - 1 : 1)) % list.num;
		Sound(SOUND_FRONTEND_ENTER_OR_ADJUST);
		break;
	case TRIGGER_OK_PRESSED: Choose(list.entries[focus]); break;
	case TRIGGER_CANCEL_PRESSED: // in the first list cMenu::Process has closed the menu
		if (gList != LIST_MAIN) {
			Sound(SOUND_FRONTEND_HIGHLIGHT_OPTION);
			OpenList(list.parent);
		}
		break;
	}
	return true;
}

bool
ReturnToPcMenu()
{
	if (!IsPcMenu())
		return false;
	const char *page = cMenu::Instance()->GetPageWithFocus()->m_name.c_str();
	const sList &options = gLists[LIST_OPTIONS];
	for (int32 i = 0; i < options.num; i++)
		if (options.entries[i].page && strcmp(options.entries[i].page, page) == 0) {
			Sound(SOUND_FRONTEND_HIGHLIGHT_OPTION);
			cMenu::Instance()->FocusTabs();
			return true;
		}
	return false;
}

void
MenuStyleChanged()
{
	LayOutPages();
	if (!IsPcMenu()) {
		UnloadPictures();
		return;
	}
	gList = LIST_OPTIONS; // the page for the display, where this is chosen
	while (strcmp(gLists[gList].entries[gFocus[gList]].tab, "Display_t") != 0)
		gFocus[gList] = (gFocus[gList] + 1) % (gLists[gList].num - 1);
	LoadPictures();
}

// ----- the drawing
static const CRGBA BLUE(30, 255, 255, 255), PINK(237, 130, 180, 255); // as in the files of the game's menu

static void
Print(const char *key, int32 font, float scale, float x, float y, float width, uint32 justify, const CRGBA &c)
{
	uint16 *text = CText::GetInstance()->Get(key);
	const cTextRect rect(x, y, x + width, y + 60.0f);
	CFont::SetFontStyle(font);
	CFont::Reset();
	CFont::SetScale(scale);
	gLetterWidth = font == FONT_HEADING ? 1.3f : 1.0f;
	CFont::SetJustify(justify);
	CFont::PrintString(text, x, y, cColour(c.r, c.g, c.b, c.a), rect, true);
	gLetterWidth = 1.0f;
}

static float
WidthOf(const char *key, int32 font, float scale)
{
	int32 length;
	CFont::SetFontStyle(font);
	CFont::Reset();
	CFont::SetScale(scale);
	gLetterWidth = font == FONT_HEADING ? 1.3f : 1.0f;
	const float width =
		CFont::GetLineWidth(CText::GetInstance()->Get(key), &length, 0, cTextRect(0.0f, 0.0f, 480.0f, 60.0f), false);
	gLetterWidth = 1.0f;
	return width;
}

// How bright the picture is, and what is behind it: the letters have to be read on both
enum { BRIGHT = 128 };
static CRGBA
Behind(int32 place, float bright)
{
	const uint8 *c = gAllPeople[gShown].behind[place];
	return CRGBA((uint8)(c[0] * bright), (uint8)(c[1] * bright), (uint8)(c[2] * bright), 255);
}

static void
SetBlending()
{
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)1);
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
	RslRenderStateSet(rslRENDERSTATESHADEMODE, (void *)rslSHADEMODEGOURAUD);
}

// The colours of the picture over the whole screen. SetVertices takes the lower corners first, for colours
void
DrawPcBackground(float bright)
{
	const float heights[4] = { 0.0f, PEOPLE_TOP, (PEOPLE_TOP + HEIGHT) / 2, HEIGHT };
	SetBlending();
	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, nil);
	for (int32 i = 0; i < 3; i++) {
		const CRGBA above = Behind(Max(i - 1, 0), bright), below = Behind(i, bright);
		CSprite2d::SetVertices(CRect(0.0f, heights[i], 480.0f, heights[i + 1]), below, below, above, above, 0.0f, 0.0f,
			0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
		Draw2DPrimitive(rslPRIMTYPETRIFAN, CSprite2d::maVertices, 4);
	}
}

// At the lower right; to the left and to the top it fades out
static void
DrawPeople()
{
	const float name = 0.34f; // left of it the name of the game stands in the picture
	const float shape = FitToSplash(CRect(0.0f, 272.0f, 480.0f, 0.0f)).right / 240.0f - 1.0f; // 1: 4:3, less: wider
	const float tall = HEIGHT - PEOPLE_TOP, whole = 480.0f * shape * tall / HEIGHT,
				left = 480.0f - whole * (1.0f - name);
	const float x[3] = { left, left + 60.0f, 480.0f }, y[3] = { PEOPLE_TOP, PEOPLE_TOP + 8.0f, HEIGHT };
	SetBlending();
	gPeople.sprite.SetRenderState();
	for (int32 i = 0; i < 2; i++)
		for (int32 k = 0; k < 2; k++) {
			const CRGBA clear(BRIGHT, BRIGHT, BRIGHT, 0), full(BRIGHT, BRIGHT, BRIGHT, 255);
			const float u0 = 1.0f - (480.0f - x[i]) / whole, u1 = 1.0f - (480.0f - x[i + 1]) / whole;
			const float v0 = (y[k] - PEOPLE_TOP) / tall, v1 = (y[k + 1] - PEOPLE_TOP) / tall;
			CSprite2d::SetVertices(CRect(x[i], y[k], x[i + 1], y[k + 1]), i ? full : clear, full, i && k ? full : clear,
				k ? full : clear, u0, v0, u1, v0, u0, v1, u1, v1);
			Draw2DPrimitive(rslPRIMTYPETRIFAN, CSprite2d::maVertices, 4);
		}
}

// It stands on black: added to what is there
static void
DrawLogo()
{
	enum { LEFT = 58, WIDTH = 66, TALL = 85, TOP = 140 - TALL / 2 }; // beside the middle of the list
	const float u0 = 0.25f, u1 = 0.75f, v0 = 0.11f, v1 = 0.89f;
	SetBlending();
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDONE);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDONE);
	gLogo.sprite.Draw(
		CRect(LEFT, TOP, LEFT + WIDTH, TOP + TALL), CRGBA(230, 230, 230, 255), u0, v0, u1, v0, u0, v1, u1, v1);
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
}

static void
DrawBackground()
{
	DrawPcBackground(1.0f);
	if (gPeople.sprite.m_pTexture)
		DrawPeople();
	if (gList == LIST_MAIN && gLogo.sprite.m_pTexture)
		DrawLogo();
}

bool
DrawPcMenu()
{
	cMenu *menu = cMenu::Instance();
	if (!IsPcMenu() || !menu->TabsHaveFocus())
		return false;
	enum { FONT = FONT_HEADING };
	const float scale = 0.39f, textTop = 6.5f;
	const sList &list = gLists[gList];
	DrawBackground();
	if (gList != LIST_MAIN)
		Print(list.title, FONT_BANK, 1.2f, 20.0f, 10.0f, 440.0f, TEXT_LEFT, PINK);
	if (list.question)
		Print(list.question, FONT_STANDARD, 0.6f, 135.0f, 92.0f, 210.0f, TEXT_CENTRE, BLUE);
	for (int32 i = 0; i < list.num; i++) {
		const float y = TopOfList(list) + i * SPACING;
		const char *text = list.entries[i].text;
		const bool focused = i == gFocus[gList];
		if (focused) {
			const float half = WidthOf(text, FONT, scale) / 2 + 10.0f;
			DrawPcBar(MIDDLE - half, MIDDLE + half, y - textTop, scale);
		}
		Print(text, FONT, scale, MIDDLE - HALF_WIDTH + 0.5f, y - textTop + 0.5f, 2 * HALF_WIDTH, TEXT_CENTRE,
			CRGBA(0, 0, 0, 255));
		Print(text, FONT, scale, MIDDLE - HALF_WIDTH, y - textTop, 2 * HALF_WIDTH, TEXT_CENTRE,
			focused ? CRGBA(255, 255, 255, 255) : BLUE);
	}
	return true;
}
