// The page "PS2 GRAPHICS", as in reVC: what the PC program lets the player choose about the picture. The PS2 has nothing like it. The pages are files of the disc and stay as they are;
// (In this folder and not in fakersl: the game frees the rows, so they have to come from its heap.)
// ours takes the place, the letters and the colours of its rows from the page for the display, which gets one more row that leads to it
#include "menupage.h"
#include "menuitem.h"
#include "menu.h"
#include "preferences.h"
#include "dmaudio.h"
#include "settings.h"
#include "menurows.h"

static const char OWN_PAGE[] = "PS2_GRAPHICS_PAGE", DISPLAY[] = "DISPLAY_PAGE", ENTRY[] = "ps2_graphics_MI", ABOVE[] = "Trails_MI", BELOW[] = "screen_pos_MI";

// ----- the rows
enum { OWN_PS2GRAPHICS = FIRST_OWN_PREFERENCE, OWN_FRAMERATE, OWN_RESOLUTION, OWN_SHAPE, OWN_SCALING, OWN_SOFTENING, OWN_COLOURS16, OWN_GLOW, OWN_FILTER, OWN_ORIGINAL };
static const struct sRow {
	int32 option;
	const char *label;
	const char *choices[7];
	eSetting setting;	// NUM_SETTINGS: not simply the value of one
	bool needsPs2;		// dark and without effect while PS2 graphics are off
} gRows[] = {
	{ OWN_PS2GRAPHICS, "OWN_PS2", { "FEM_OFF", "FEM_ON" }, SETTING_PS2GRAPHICS, false },
	{ OWN_FRAMERATE, "OWN_FPS", { "OWN_30", "OWN_40", "OWN_60", "OWN_90", "OWN_120", "OWN_SCR" }, NUM_SETTINGS, false },
	{ OWN_RESOLUTION, "OWN_RES", { "OWN_R0", "OWN_R1", "OWN_SCR" }, SETTING_RESOLUTION, false },
	{ OWN_SHAPE, "OWN_SHP", { "OWN_FUL", "OWN_43" }, NUM_SETTINGS, false },
	{ OWN_SCALING, "OWN_SCL", { "OWN_SMO", "OWN_SHA" }, SETTING_SHARPSCALING, false },
	{ OWN_SOFTENING, "OWN_SFT", { "FEM_OFF", "FEM_ON" }, SETTING_TVSOFTENING, true },
	{ OWN_COLOURS16, "OWN_DTH", { "FEM_OFF", "FEM_ON" }, SETTING_COLOURS16BIT, true },
	{ OWN_GLOW, "OWN_GLW", { "FEM_OFF", "FEM_ON" }, SETTING_GLOW, true },
	{ OWN_FILTER, "OWN_FLT", { "FEM_OFF", "FEM_ON" }, SETTING_COLOURFILTER, true },
	{ OWN_ORIGINAL, nil, { "OWN_ORG" }, NUM_SETTINGS, false },
};
enum { NUM_ROWS = ARRAY_SIZE(gRows) };

int32
GetOwnPreference(int32 id)
{
	switch(id){
	case OWN_FRAMERATE: return FrameRateIndex();
	case OWN_SHAPE: return !cPreferences::Instance()->GetWidescreen();
	}
	for(const sRow &r : gRows)
		if(r.option == id && r.setting != NUM_SETTINGS)
			return GetSetting(r.setting);
	return 0;
}

void
SetOwnPreference(int32 id, int32 value)
{
	switch(id){
	case OWN_FRAMERATE: SetFrameRateIndex(value); return;
	case OWN_SHAPE: cPreferences::Instance()->Set(PREF_WIDESCREEN, !value); return;
	}
	for(const sRow &r : gRows)
		if(r.option == id && r.setting != NUM_SETTINGS)
			SetSetting(r.setting, value);
}

// The picture and the speed of the PS2. The short shaders stay: they only change at the next start, and a slow machine needs them
static void
LikeTheOriginal()
{
	SetSetting(SETTING_PS2GRAPHICS, 1);
	SetSetting(SETTING_FRAMERATE, 30);
	SetSetting(SETTING_RESOLUTION, RESOLUTION_PS2);
	SetSetting(SETTING_SHARPSCALING, 0);
	SetSetting(SETTING_TVSOFTENING, 1);
	SetSetting(SETTING_COLOURS16BIT, 0);
	SetSetting(SETTING_GLOW, 1);
	SetSetting(SETTING_COLOURFILTER, 1);
	cPreferences::Instance()->SetTrails(true);
	cPreferences::Instance()->Set(PREF_WIDESCREEN, false);
}

class cOwnMenuItem : public cMultiStateMenuItem { public:
	bool m_needsPs2;
	CRGBA m_bright, m_brightFocus;

	virtual void
	Update()
	{
		const bool dark = m_needsPs2 && !GetSetting(SETTING_PS2GRAPHICS);
		m_colour = m_bright;
		m_focusColour = m_brightFocus;
		if(dark){
			m_colour = CRGBA(m_bright.r / 3, m_bright.g / 3, m_bright.b / 3, m_bright.a);
			m_focusColour = CRGBA(m_brightFocus.r / 2, m_brightFocus.g / 2, m_brightFocus.b / 2, m_brightFocus.a);
		}
	}

	virtual void
	HandleInput(int32 input)
	{
		if(m_option == OWN_ORIGINAL && input == TRIGGER_OK_PRESSED){
			LikeTheOriginal();
			DMAudio.PlayFrontEndSound(0xC4, 0);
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
	to->unk_58 = from->unk_58;
	to->m_fontScale = from->m_fontScale;
	to->m_justify = from->m_justify;
	to->unk_64 = from->unk_64;
	to->m_font = from->m_font;
}

static void
Go(cMenuItem *item, int32 input, int32 action, const char *target)
{
	item->AddAction(input, action, _STL::string(target), _STL::string(""));
}

static cMultiStateMenuItem *FindRow(cMenuPage *page, const char *name) { return MenuCast<cMultiStateMenuItem>(page->FindItem(_STL::string(name))); }

// The rows get a little closer, so that the last one stays where it was: the bar with the help is under it
void
AddOwnRows(cMenuPage *page)
{
	static const char *const rows[] = { "Brightness_MI", "Subtitles_MI", "wide_scr_MI", "RADAR_MODE_MI", "HUD_MODE_MI", ABOVE, ENTRY, BELOW };
	if(strcmp(page->m_name.c_str(), DISPLAY) != 0)
		return;
	cMultiStateMenuItem *above = FindRow(page, ABOVE), *below = FindRow(page, BELOW);
	cMenuElement *first = page->FindItem(_STL::string(rows[0]));
	if(above == nil || below == nil || first == nil)
		return;
	cMultiStateMenuItem *entry = new cMultiStateMenuItem;
	CopyLook(entry, below);
	entry->m_name = _STL::string(ENTRY);
	entry->m_numChoices = 1;
	entry->m_choices.push_back(_STL::string("OWN_PS2"));
	Go(entry, TRIGGER_UP_PRESSED, ACTION_HIGHLIGHT_ELEMENT_BY_NAME, ABOVE);
	Go(entry, TRIGGER_DOWN_PRESSED, ACTION_HIGHLIGHT_ELEMENT_BY_NAME, BELOW);
	Go(entry, TRIGGER_OK_PRESSED, ACTION_SET_ACTIVE_PAGE, OWN_PAGE);
	Go(entry, TRIGGER_CANCEL_PRESSED, ACTION_FOCUS_TO_MASTER_PAGE, "");
	above->ClearActions(TRIGGER_DOWN_PRESSED);
	Go(above, TRIGGER_DOWN_PRESSED, ACTION_HIGHLIGHT_ELEMENT_BY_NAME, ENTRY);
	below->ClearActions(TRIGGER_UP_PRESSED);
	Go(below, TRIGGER_UP_PRESSED, ACTION_HIGHLIGHT_ELEMENT_BY_NAME, ENTRY);
	page->AddItem(entry);
	const int32 top = first->m_y, height = below->m_y - top, last = ARRAY_SIZE(rows) - 1;
	for(int32 i = 1; i < last; i++)
		if(cMenuElement *e = page->FindItem(_STL::string(rows[i])))
			e->m_y = top + (height * i + last / 2) / last;
}

static const char *
RowName(int32 i)
{
	static char names[NUM_ROWS][16];
	if(names[i][0] == 0)
		sprintf(names[i], "own_row_%d", i);
	return names[i];
}

cMenuPage *
MakeOwnPage()
{
	enum { TOP = 40, BOTTOM = 195, WIDTH = 220 };
	cMenuPage *page = new cMenuPage("DspPg_US");
	cMultiStateMenuItem *normal = FindRow(page, ABOVE), *centred = FindRow(page, BELOW), *title = FindRow(page, "UnNamed Asset4");
	if(normal == nil || centred == nil || title == nil){
		delete page;
		return nil;
	}
	cOwnMenuItem *rows[NUM_ROWS];
	for(int32 i = 0; i < NUM_ROWS; i++){
		const sRow &r = gRows[i];
		cOwnMenuItem *row = rows[i] = new cOwnMenuItem;
		CopyLook(row, r.label ? normal : centred);
		row->m_needsPs2 = r.needsPs2;
		row->m_bright = row->m_colour;
		row->m_brightFocus = row->m_focusColour;
		row->m_name = _STL::string(RowName(i));
		row->m_y = TOP + (BOTTOM - TOP) * i / (NUM_ROWS - 1);
		row->m_option = r.option;
		if(r.label){
			row->m_width = WIDTH;
			row->m_label = _STL::string(r.label);
			Go(row, TRIGGER_LEFT_PRESSED, ACTION_PREV_MENU_STATE, RowName(i));
			Go(row, TRIGGER_RIGHT_PRESSED, ACTION_NEXT_MENU_STATE, RowName(i));
		}
		for(uint32 k = 0; k < ARRAY_SIZE(r.choices) && r.choices[k]; k++){
			row->m_choices.push_back(_STL::string(r.choices[k]));
			row->m_numChoices++;
		}
		Go(row, TRIGGER_UP_PRESSED, ACTION_HIGHLIGHT_ELEMENT_BY_NAME, RowName((i + NUM_ROWS - 1) % NUM_ROWS));
		Go(row, TRIGGER_DOWN_PRESSED, ACTION_HIGHLIGHT_ELEMENT_BY_NAME, RowName((i + 1) % NUM_ROWS));
		Go(row, TRIGGER_CANCEL_PRESSED, ACTION_SET_ACTIVE_PAGE, DISPLAY);
		Go(row, TRIGGER_CANCEL_PRESSED, ACTION_HIGHLIGHT_ELEMENT_BY_NAME, ENTRY);
	}
	title->SetChoice(0, _STL::string("OWN_TIT"));
	title->m_width = 2 * title->m_width;	// two words
	// the background and the title stay. In place: this vector has no operator= of its own
	uint32 kept = 0;
	for(uint32 i = 0; i < page->m_items.size(); i++){
		cMenuElement *e = page->m_items[i];
		if(e == title || MenuCast<cImageMenuItem>(e))
			page->m_items[kept++] = e;
		else
			delete e;
	}
	page->m_items.erase(page->m_items.begin() + kept, page->m_items.end());
	for(cOwnMenuItem *row : rows)
		page->AddItem(row);
	page->m_name = _STL::string(OWN_PAGE);
	page->m_firstItem = _STL::string(RowName(0));
	return page;
}

// ----- the texts, which no GXT file has. Letters beyond ASCII as in Latin-1
uint16*
FindOwnText(const char *key)
{
	static const struct { const char *key, *english, *french, *german, *italian, *spanish; } texts[] = {	// nil: as in English
		{ "OWN_TIT", "PS2 Graphics" },
		{ "OWN_PS2", "PS2 GRAPHICS", "GRAPHISMES PS2", "PS2-GRAFIK", "GRAFICA PS2", "GR\301FICOS PS2" },
		{ "OWN_ORG", "LIKE THE ORIGINAL PS2", "COMME LA PS2 D'ORIGINE", "WIE DIE ORIGINALE PS2", "COME LA PS2 ORIGINALE", "COMO LA PS2 ORIGINAL" },
		{ "OWN_FPS", "FRAME RATE", "IMAGES PAR SECONDE", "BILDRATE", "IMMAGINI AL SECONDO", "IM\301GENES POR SEGUNDO" },
		{ "OWN_RES", "RESOLUTION", "RESOLUTION", "AUFL\326SUNG", "RISOLUZIONE", "RESOLUCI\323N" },
		{ "OWN_SHP", "SCREEN SHAPE", "FORMAT D'IMAGE", "BILDFORMAT", "FORMATO SCHERMO", "FORMATO DE PANTALLA" },
		{ "OWN_SCL", "SCALING", "MISE A L'ECHELLE", "SKALIERUNG", "SCALATURA", "ESCALADO" },
		{ "OWN_SFT", "TV SOFTENING", "ADOUCISSEMENT TV", "TV-WEICHZEICHNER", "SFOCATURA TV", "SUAVIZADO DE TV" },
		{ "OWN_DTH", "16 BIT COLOURS", "COULEURS 16 BITS", "16-BIT-FARBEN", "COLORI A 16 BIT", "COLORES DE 16 BITS" },
		{ "OWN_GLW", "GLOW", "HALO LUMINEUX", "LEUCHTEN", "BAGLIORE", "RESPLANDOR" },
		{ "OWN_FLT", "COLOUR FILTER", "FILTRE DE COULEUR", "FARBFILTER", "FILTRO COLORE", "FILTRO DE COLOR" },
		{ "OWN_SCR", "SAME AS SCREEN", "COMME L'ECRAN", "WIE BILDSCHIRM", "COME LO SCHERMO", "COMO LA PANTALLA" },
		{ "OWN_FUL", "FULL SCREEN", "PLEIN ECRAN", "VOLLBILD", "SCHERMO INTERO", "PANTALLA COMPLETA" },
		{ "OWN_SMO", "SMOOTH", "LISSE", "WEICH", "MORBIDA", "SUAVE" },
		{ "OWN_SHA", "SHARP", "NETTE", "SCHARF", "NITIDA", "N\315TIDO" },
		{ "OWN_43", "4:3" }, { "OWN_R0", "640 X 448" }, { "OWN_R1", "1280 X 896" },
		{ "OWN_30", "30" }, { "OWN_40", "40" }, { "OWN_60", "60" }, { "OWN_90", "90" }, { "OWN_120", "120" },
	};
	enum { LONGEST = 32 };
	static uint16 text[4][LONGEST];
	static uint32 turn;
	if(strncmp(key, "OWN_", 4) != 0)
		return nil;
	for(const auto &t : texts){
		if(strcmp(key, t.key) != 0)
			continue;
		const char *s = nil;
		switch(cLanguage::Instance()->language){
		case cLanguage::FRENCH: s = t.french; break;
		case cLanguage::GERMAN: s = t.german; break;
		case cLanguage::ITALIAN: s = t.italian; break;
		case cLanguage::SPANISH: s = t.spanish; break;
		default: break;
		}
		if(s == nil)
			s = t.english;
		uint16 *to = text[turn++ % ARRAY_SIZE(text)];
		uint32 i = 0;
		for(; s[i] && i < LONGEST - 1; i++)
			to[i] = (uint8)s[i];
		to[i] = 0;
		return to;
	}
	return nil;
}
