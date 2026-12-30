// The menu (0x3b4580-0x3b89c8). VCS replaced CMenuManager of Liberty City Stories; the pages are read from XML files.
// The names in this file are ours unless a comment says something else
#include "menu.h"
#ifdef LCS_LIBRW
#include "../extras/menurows.h"
#endif
#include "multiplayer.h"
#include "camera.h"
#include "cdstream.h"
#include "dmaudio.h"
#include "font.h"
#include "fontface.h"
#include "frontend.h"
#include "game.h"
#include "genericgamestorage.h"
#include "hud.h"
#include "inflate.h"
#include "memorycard.h"
#include "musicmanager.h"
#include "pad.h"
#include "preferences.h"
#include "radar.h"
#include "render.h"
#include "sampman.h"
#include "sprite2d.h"
#include "streaming.h"
#include "text.h"
#include "texlist.h"
#include "timer.h"
#include "world.h"
#include "worldstream.h"
extern "C" int strcmp(const char *a, const char *b);
extern "C" int strcasecmp(const char *a, const char *b);
extern "C" char *strcpy(char *a, const char *b);
extern "C" char *strcat(char *a, const char *b);

bool DoRslStuffBeginFrame(
	int16 topRed, int16 topGreen, int16 topBlue, int16 bottomRed, int16 bottomGreen, int16 bottomBlue, int16 alpha);
void DoRslStuffEndFrame(bool flip);
void DefinedState();
void LoadingScreen(const char *text1, const char *text2, const char *splash, int32 final);
void setLoadingScreenMsg(int32 msg);
void ClearLoadBuffer();
extern bool gPlayerWasted; // 0x487424, name ours
extern bool gbControllerMessageShown;
extern int32 unk_489F0C;

#define MENU_TEXLIST "frontend1"
#define NO_PAGE ""

// 0x489F38
const char *gErrorMessages[] = { "SVRLOST", "MP_SUS", "MP_TUB", "NOWIFI2", "CLILOST", "LDCHK1", "NEWCHK1", "RESCHK1",
	"MEMCRDF" };
uint32 gCardCheckTimer; // 0x489F68, frames since the last look at the memory card
uint32 gLastCardState = 4; // 0x489F6C
bool gbPadMessageShown; // 0x489F5C
int32 gPadMessageTimer; // 0x489F60
int32 gBlankTimer; // 0x489F64
int32 gMemoryCardAnswer; // 0x48A674: 1 yes, 2 no
int32 gLastHelpBar; // 0x70F310
uint8 gLastTab;  // 0x70F308

cMenu *
cMenu::Instance() // 0x471400
{
	static cMenu instance; // 0x729480
	return &instance;
}

// Not identical: the original reads an 8-byte struct that is passed by value as two words (lwu, lwu, dsll32, or); this
// compiler build cannot be made to do that
cMenu::cMenu()
	: m_nPage(-1), m_nHelpBar(-1), m_bTabsHaveFocus(true), m_bDisabled(false), m_bActive(false),
	  m_bCompressedTexturesLoaded(false), m_bTexturesLoaded(false), m_nDrawState(DRAW_NORMAL), m_bCloseWanted(false),
	  unk_54(0), m_bLoadWanted(false), m_bWaitsForSplashScreen(false), m_bSwitchWanted(false), m_openPage(nil),
	  unk_68(false), m_compressedTextures(nil), m_bPausedTimer(false), m_nMusicMode(1), m_nRadioStation(0),
	  m_bRadioChanged(false), m_nEffectsVolume(0)
{
	cVolatileRam *volatileRam = &cVolatileRam::msInstance;
	volatileRam->AddCallback(MakeVolatileCallback2(&cMenu::SuspendHandler, this));
}

cMenu::~cMenu()
{
	if (IsActive())
		SwitchOff();
	UnloadPages();
}

void
cMenu::SuspendHandler(eVolatileCallbackState state)
{
	if (m_bPausedTimer) {
		switch (state) {
		case 3:
			LoadCompressedTextures();
			LoadPageTextures();
			if (strcmp(GetPageWithFocus()->m_name.c_str(), "MP_P1_PAGE") == 0 ||
				strcmp(GetPageWithFocus()->m_name.c_str(), "MP_ERROR_PAGE") == 0) {
				cMenu::Instance()->ShowErrorPage(1, false);
				cMenu *menu = cMenu::Instance();
				menu->m_bSwitchWanted = false;
				menu->m_openPage = "MP_ERROR_PAGE";
			}
			break;
		case 1:
		case 2: UnloadCompressedTextures(false); break;
		case 0: break;
		}
	}
}

void
cMenu::SwitchOn(bool sound)
{
	int32 ok = true;
	int32 wanted;
	MusicManager.unk_18A240();
	CPad::StopPadsShaking();
	wanted = unk_54;
	if (m_bDisabled || wanted)
		ok = wanted && m_bSwitchWanted;
	if (ok) {
		m_bPausedTimer = true;
		unk_3B6B28(false);
		CStreaming::Disable();
		CTimer::StartUserPause();
		cMenu::Instance()->SetDrawState(DRAW_NORMAL);
		OpenPages();
		LoadCompressedTextures();
		LoadPageTextures();
		if (sound) {
			m_bRadioChanged = false;
			m_nMusicMode = MusicManager.m_nUpcomingMusicMode;
			if (MusicManager.m_nPlayingTrack == 110 || MusicManager.m_nFrontendTrack == 110)
				m_nMusicMode = 1;
			MusicManager.SaveRadioPosition();
			m_nRadioStation = cPreferences::Instance()->GetRadioStation();
			if (m_nRadioStation == cPreferences::RADIO_STATION_USER_TRACKS) {
				if (cPreferences::Instance()->GetRadioMode() != cPreferences::RADIO_MODE_USER_TRACKS)
					cPreferences::Instance()->SetRadioStation(0);
			}
		}
		DMAudio.PlayFrontEndSound(0xAA, 0);
		DMAudio.ChangeMusicMode(0);
		DMAudio.Service();
		m_nEffectsVolume = SampleManager.m_nEffectsFadeVolume;
		SampleManager.SetEffectsFadeVolume(127);
		CRadar::Instance()->m_bMenuMap = true;
		if (m_openPage) {
			OpenPage(m_openPage);
			FocusPage();
			if (strcmp(m_openPage, "MP_P1_PAGE") == 0 || strcmp(m_openPage, "MP_ERROR_PAGE") == 0) {
				SetHelpBar(1);
				m_pMaster->SetFocusItem(_STL::string("Multiplayer_t"));
			}
			m_openPage = nil;
		} else if (gbOpenSaveMenu) {
			if (CPad::bHasPlayerCheated)
				OpenPage("SAVE_CHEAT_WARN");
			else
				OpenPage("SURE_SAVE_GAME_PAGE");
			FocusPage();
		} else {
			m_pMaster->Reset();
			SetHelpBar(0);
			FocusTabs();
		}
		m_bActive = true;
	}
}

void
cMenu::SwitchOff()
{
	if (unk_54 == 0) {
		if (cPreferences::Instance()->GetLanguageChanged())
			ChangeLanguage();
		if (CPad::GetPad(0)->GetTriangleJustUp()) {
			CPad::GetPad(0)->NewState.Clear();
			CPad::GetPad(0)->OldState.Clear();
		}
		UnloadCompressedTextures(false);
		EndPause();
	}
}

void
cMenu::UnloadPages()
{
	if (m_bTexturesLoaded) {
		if (m_pMaster.Get())
			delete m_pMaster.Get();
		m_pMaster.Release();
		for (uint32 i = 0; i < m_pages.size(); i++)
			delete m_pages[i];
		m_pages.clear();
		for (uint32 i = 0; i < m_helpBars.size(); i++)
			delete m_helpBars[i];
		m_helpBars.clear();
		m_bTexturesLoaded = false;
	}
}

void
cMenu::EndPause()
{
	CRadar::Instance()->m_bMenuMap = false;
	m_bPausedTimer = false;
	unk_489F0C = 0;
	CStreaming::Enable();
	CTimer::EndUserPause();
	DMAudio.StopFrontEndTrack();
	if (m_nRadioStation == cPreferences::RADIO_STATION_USER_TRACKS && !m_bRadioChanged)
		cPreferences::Instance()->SetRadioStation(m_nRadioStation);
	DMAudio.ChangeMusicMode(m_nMusicMode);
	SampleManager.SetEffectsFadeVolume(m_nEffectsVolume);
	for (uint32 i = 0; i < m_pages.size(); i++)
		m_pages[i]->Close();
	m_bActive = false;
	CHud::Instance()->m_ZoneState = 1;
}

bool
cMenu::IsActive()
{
	return m_bActive;
}

void
cMenu::Process()
{
	ProcessRequests();
	if ((!TheCamera.m_WideScreenOn || gPlayerWasted) && !unk_68 && !gbControllerMessageShown &&
		((!(CPad::GetPad(0)->DisablePlayerControls & 0x200) && CPad::GetPad(0)->GetStartJustDown()) ||
			(CPad::GetPad(0)->GetTriangleJustUp() && m_bTabsHaveFocus && IsActive()) || gbOpenSaveMenu ||
			m_bControllerMessage)) {
		if (!IsActive()) {
			m_bControllerMessage = false;
			SwitchOn(true);
			if (gbOpenSaveMenu)
				gbOpenSaveMenu = false;
		} else if (!IsCardWorkWaiting())
			SwitchOff();
	} else if (m_bCloseWanted && !IsCardWorkWaiting()) {
		m_bCloseWanted = false;
		SwitchOff();
	}
	if (IsActive() && !unk_68) {
		if (TabsHaveFocus()) {
			if (cMultiplayer::Instance()->unk_1F0)
				cMultiplayer::Instance()->unk_17C350(false);
		}
		m_pMaster->Update();
		uint8 num = m_pages.size();
		if (num && m_nPage >= 0 && m_nPage <= m_pages.size() && m_pages[m_nPage])
			m_pages[m_nPage]->Update();
		if (IsActive() && !unk_68)
			HandleInput();
	}
}

void
cMenu::HandleInput()
{
	if (m_bTabsHaveFocus)
		m_pMaster->HandleInput();
	else {
		uint8 num = m_pages.size();
		if (num && m_nPage >= 0 && m_nPage <= m_pages.size() && m_pages[m_nPage])
			m_pages[m_nPage]->HandleInput();
	}
}

void
cMenu::Draw()
{
	if (!IsActive())
		return;
	switch (m_nDrawState) {
	case DRAW_ONLY_PAGE: {
		uint8 num = m_pages.size();
		if (num && m_nPage >= 0 && m_nPage <= m_pages.size() && m_pages[m_nPage])
			m_pages[m_nPage]->Draw();
		if (m_helpBars.size() && m_nHelpBar >= 0 && m_nHelpBar < m_helpBars.size() && m_helpBars[m_nHelpBar])
			m_helpBars[m_nHelpBar]->Draw();
		// a black bar behind the menu for the position of the screen
		if (strcmp(m_pages[m_nPage]->m_name.c_str(), "DISPLAY_PAGE") == 0 ||
			strcmp(m_pages[m_nPage]->m_name.c_str(), "DISPLAY_PAGE_WIDE") == 0) {
			cMenuItem *item = (cMenuItem *)m_pages[m_nPage]->FindItem(_STL::string("screen_pos_MA"));
			if (item && item->HasFocus())
				CSprite2d::DrawRect(CRect(15.0f, 262.0f, 165.0f, 247.0f), CRGBA(0, 0, 0), CRGBA(0, 0, 0),
					CRGBA(0, 0, 0), CRGBA(0, 0, 0));
		}
		break;
	}
	case DRAW_NORMAL: {
		uint8 num = m_pages.size();
		if (num && m_nPage >= 0 && m_nPage <= m_pages.size() && m_pages[m_nPage])
			m_pages[m_nPage]->Draw();
		m_pMaster->Draw();
		if (m_helpBars.size() && m_nHelpBar >= 0 && m_nHelpBar < m_helpBars.size() && m_helpBars[m_nHelpBar])
			m_helpBars[m_nHelpBar]->Draw();
		break;
	}
	case DRAW_BLACK: CSprite2d::DrawRect(CRect(0.0f, 0.0f, 640.0f, 448.0f), CRGBA(0, 0, 0, 255), true); break;
	case DRAW_NOTHING: break;
	}
	if (!IsCardWorkWaiting())
		CPad::PrintErrorMessage();
}

// false: no button. The sticks count like the direction buttons
bool
cMenu::GetInput(int32 *input)
{
	if (gbControllerMessageShown || CPad::GetPad(0)->DisablePlayerControls & 0x200) {
		*input = TRIGGER_NONE;
		return false;
	}
	if (CPad::GetPad(0)->GetAnaloguePadDown() || CPad::GetPad(0)->GetDPadDownJustDown())
		*input = TRIGGER_DOWN_PRESSED;
	else if (CPad::GetPad(0)->GetAnaloguePadUp() || CPad::GetPad(0)->DPadUpJustDown())
		*input = TRIGGER_UP_PRESSED;
	else if (CPad::GetPad(0)->GetAnaloguePadLeft() || CPad::GetPad(0)->GetDPadLeftJustDown())
		*input = TRIGGER_LEFT_PRESSED;
	else if (CPad::GetPad(0)->GetAnaloguePadRight() || CPad::GetPad(0)->GetDPadRightJustDown_())
		*input = TRIGGER_RIGHT_PRESSED;
	else if (CPad::GetPad(0)->GetTriangleJustUp())
		*input = TRIGGER_CANCEL_PRESSED;
	else if (CPad::GetPad(0)->GetCrossJustDownForMenu())
		*input = TRIGGER_OK_PRESSED;
	else {
		*input = TRIGGER_NONE;
		return false;
	}
	return true;
}

cMenuPage *
cMenu::GetHelpBar(int32 n)
{
	if (WIDE_LAYOUT(cPreferences::Instance()->GetWidescreen()))
		n += 6;
	if (n < m_helpBars.size())
		return m_helpBars[n];
	return nil;
}

cMenuPage *
cMenu::FindPage(const char *name)
{
	if (name == "MASTER")
		return m_pMaster.Get();
	cMenuPage *wide = FindPageForScreen(name, nil);
	if (wide)
		return wide;
	for (uint32 i = 0; i < m_pages.size(); i++) {
		cMenuPage *page = m_pages[i];
		if (strcasecmp(page->m_name.c_str(), name) == 0)
			return page;
	}
	return nil;
}

// some pages have a second version for wide screens: NAME_WIDE
cMenuPage *
cMenu::FindPageForScreen(const char *name, uint32 *index)
{
	if (WIDE_LAYOUT(cPreferences::Instance()->GetWidescreen())) {
		char wide[256];
		const char *suffix = "_WIDE";
		uint32 length = strlen(name);
		uint32 suffixLength = strlen(suffix);
		if (length > suffixLength) {
			if (strcasecmp(name + (length - suffixLength), suffix) == 0)
				strcpy(wide, name);
			else {
				strcpy(wide, name);
				strcat(wide, suffix);
			}
		} else {
			strcpy(wide, name);
			strcat(wide, suffix);
		}
		for (uint32 i = 0; i < m_pages.size(); i++) {
			cMenuPage *page = m_pages[i];
			if (index)
				*index = i;
			if (strcasecmp(page->m_name.c_str(), wide) == 0)
				return page;
		}
	}
	return nil;
}

cMenuPage *
cMenu::GetPageWithFocus()
{
	if (m_bTabsHaveFocus)
		return m_pMaster.Get();
	return m_pages[m_nPage];
}

// The page and the action of its yes button for the questions that share one page
void
cMenu::OpenPage(const char *name)
{
	if (name != NO_PAGE) {
		if (strcmp(name, "CONFIRM_LOAD_PAGE") == 0) {
			SetErrorMessage(5);
			OpenPage("CONFIRM_PAGE");
			cMenuElement *item = m_pages[m_nPage]->FindItem(_STL::string("BTN_SPECIAL_CONFIRM"));
			if (item && MenuCast<cMenuItem>(item)) {
				MenuCast<cMenuItem>(item)->ClearActions(TRIGGER_OK_PRESSED);
				AddSelectAction(ACTION_LOAD_GAME, _STL::string(""), _STL::string(""));
			}
		} else if (strcmp(name, "CONFIRM_NEW_PAGE") == 0) {
			SetErrorMessage(6);
			OpenPage("CONFIRM_PAGE");
			cMenuElement *item = m_pages[m_nPage]->FindItem(_STL::string("BTN_SPECIAL_CONFIRM"));
			if (item && MenuCast<cMenuItem>(item)) {
				MenuCast<cMenuItem>(item)->ClearActions(TRIGGER_OK_PRESSED);
				AddSelectAction(ACTION_NEW_GAME, _STL::string(""), _STL::string(""));
			}
		} else if (strcmp(name, "CONFIRM_RESET_PAGE") == 0) {
			SetErrorMessage(7);
			OpenPage("CONFIRM_PAGE");
			cMenuElement *item = m_pages[m_nPage]->FindItem(_STL::string("BTN_SPECIAL_CONFIRM"));
			if (item && MenuCast<cMenuItem>(item)) {
				MenuCast<cMenuItem>(item)->ClearActions(TRIGGER_OK_PRESSED);
				AddSelectAction(ACTION_RESET_GAME_OPTIONS, _STL::string(""), _STL::string(""));
				AddSelectAction(ACTION_SET_ACTIVE_PAGE, _STL::string("GAME_PAGE"), _STL::string(""));
			}
		} else {
			uint32 index;
			cMenuPage *page = FindPageForScreen(name, &index);
			if (page == nil) {
				for (uint32 i = 0; i < m_pages.size(); i++) {
					cMenuPage *p = m_pages[i];
					if (strcasecmp(p->m_name.c_str(), name) == 0) {
						index = i;
						page = p;
					}
				}
			}
			if (page) {
				m_nPage = index;
				page->Reset();
				page->UpdateValues();
				if (!m_bTabsHaveFocus)
					cMenu::Instance()->ShowHelpBarOfPage();
			} else
				m_nPage = -1;
		}
	} else
		m_nPage = -1;
}

void
cMenu::FocusTabs()
{
	m_bTabsHaveFocus = true;
	ShowHelpBarOfTabs();
	cMenu::Instance()->SetDrawState(DRAW_NORMAL);
}

void
cMenu::FocusPage()
{
	m_bTabsHadFocus = false;
	m_bTabsHaveFocus = false;
	ShowHelpBarOfPage();
	if (strcmp(m_pages[m_nPage]->m_name.c_str(), "DISPLAY_PAGE") == 0)
		m_pages[m_nPage]->Reset();
	cMenu::Instance()->SetDrawState(DRAW_ONLY_PAGE);
}

bool
cMenu::TabsHaveFocus()
{
	return m_bTabsHaveFocus;
}

bool
cMenu::AddPage(const char *file)
{
	cMenuPage *page = new cMenuPage(file);
	m_pages.push_back(page);
	return true;
}

bool
cMenu::AddPage(const char *folder, const char *file)
{
	cMenuPage *page = new cMenuPage(folder, file);
	m_pages.push_back(page);
	return true;
}

bool
cMenu::AddHelpBar(const char *file)
{
	cMenuPage *page = new cMenuPage(file);
	m_helpBars.push_back(page);
	return true;
}

bool
cMenu::LoadCompressedTextures()
{
	if (m_bCompressedTexturesLoaded)
		return true;
	CTexListStore::PushCurrentTexList();
	int32 slot = CTexListStore::FindTexListSlot(MENU_TEXLIST);
	if (slot == -1)
		slot = CTexListStore::AddTexListSlot(MENU_TEXLIST);
	void *buf = cWorldStream::Instance()->GrabFrontendMemory();
	Inflate(buf, m_compressedTextures, 0x100000, nil);
	CTexListStore::LoadChunk(buf, slot);
	m_bCompressedTexturesLoaded = true;
	CTexListStore::AddRef(slot);
	CTexListStore::PopCurrentTexList();
	return true;
}

void
cMenu::UnloadCompressedTextures(bool)
{
	if (m_bCompressedTexturesLoaded) {
		int32 slot = CTexListStore::FindTexListSlot(MENU_TEXLIST);
		if (slot != -1) {
			m_bCompressedTexturesLoaded = false;
			CTexListStore::RemoveRefWithoutDelete(slot);
			CTexListStore::LoadTexList(slot, nil, nil);
		}
	}
}

void
cMenu::SetCompressedTextures(void *textures)
{
	m_compressedTextures = textures;
}
bool
cMenu::IsDisabled()
{
	return m_bDisabled;
}
void
cMenu::SetDisabled(bool on)
{
	m_bDisabled = on;
}
void
cMenu::SetDrawState(int32 state)
{
	m_nDrawState = state;
}

void
cMenu::DrawLoadingText(const char *text, bool black)
{
	if (black) {
		if (!DoRslStuffBeginFrame(0, 0, 0, 0, 0, 0, 255))
			return;
	} else {
		if (!DoRslStuffBeginFrame(0, 0, 0, 0, 0, 0, 0))
			return;
	}
	CSprite2d::InitPerFrame();
	DefinedState();
	CRect rect(0.0f, 0.0f, 640.0f, 448.0f);
	CRGBA white(255, 255, 255, 255);
	if (black)
		CSprite2d::DrawRect(CRect(0.0f, 0.0f, 640.0f, 448.0f), CRGBA(0, 0, 0, 255), true);
	CFont::SetFontStyle(1);
	CFont::Reset();
	CFont::SetRect(cTextRect(20.0f, 20.0f, 458.0f, 250.0f));
	CFont::SetJustify(TEXT_CENTRE | TEXT_MIDDLE);
	CFont::SetColour(cColour(30, 255, 255, 255));
	CFont::SetScale(0.7f);
	CFont::PrintString(CText::GetInstance()->Get(text), 0, 0);
	DoRslStuffEndFrame(true);
}

int32
cMenu::unk_3B6B18()
{
	return unk_54;
}
void
cMenu::unk_3B6B20(int32 value)
{
	unk_54 = value;
}
void
cMenu::unk_3B6B28(bool on)
{
	unk_68 = on;
}

void
cMenu::LoadPageTextures()
{
	uint32 i;
	m_pMaster->LoadTextures();
	for (i = 0; i < m_helpBars.size(); i++)
		m_helpBars[i]->LoadTextures();
	for (i = 0; i < m_pages.size(); i++)
		m_pages[i]->LoadTextures();
}

void
cMenu::SetErrorMessage(int32 message)
{
	m_nErrorMessage = message;
}

void
cMenu::AddSelectAction(int32 type, const _STL::string &target, const _STL::string &value)
{
	cMenuElement *item = m_pages[m_nPage]->FindItem(_STL::string("BTN_SPECIAL_CONFIRM"));
	if (item && MenuCast<cMenuItem>(item))
		MenuCast<cMenuItem>(item)->AddAction(TRIGGER_OK_PRESSED, type, target, value);
}

void
cMenu::AddBackAction(int32 type, const _STL::string &target, const _STL::string &value)
{
	cMenuElement *item = m_pages[m_nPage]->FindItem(_STL::string("BTN_SPECIAL_CONFIRM"));
	if (item && MenuCast<cMenuItem>(item))
		MenuCast<cMenuItem>(item)->AddAction(TRIGGER_CANCEL_PRESSED, type, target, value);
}

// an error of the multiplayer game: the button goes back to its page or closes the menu
// Not identical: the original reads an 8-byte struct that is passed by value as two words (lwu, lwu, dsll32, or); this
// compiler build cannot be made to do that
void
cMenu::ShowErrorPage(int32 message, bool restart)
{
	SetErrorMessage(message);
	FindPage("MASTER")->SetFocus(_STL::string("Multiplayer_t"));
	OpenPage("MP_ERROR_PAGE");
	cMenuElement *item = m_pages[m_nPage]->FindItem(_STL::string("BTN_SPECIAL_CONFIRM"));
	if (item && MenuCast<cMenuItem>(item)) {
		MenuCast<cMenuItem>(item)->ClearActions(TRIGGER_OK_PRESSED);
		MenuCast<cMenuItem>(item)->ClearActions(TRIGGER_CANCEL_PRESSED);
		AddSelectAction(ACTION_SET_ACTIVE_PAGE, _STL::string("MP_P1_PAGE"), _STL::string(""));
		AddBackAction(ACTION_SET_ACTIVE_PAGE, _STL::string("MP_P1_PAGE"), _STL::string(""));
		cMultiplayer::Instance()->unk_17C408(&cMultiplayer::unk_17C420, &cMultiplayer::unk_17C428);
		if (restart) {
			AddSelectAction(ACTION_FOCUS_TO_ACTIVE_PAGE, _STL::string(""), _STL::string(""));
			AddBackAction(ACTION_FOCUS_TO_ACTIVE_PAGE, _STL::string(""), _STL::string(""));
		} else {
			AddSelectAction(ACTION_FOCUS_TO_MASTER_PAGE, _STL::string(""), _STL::string(""));
			AddBackAction(ACTION_FOCUS_TO_MASTER_PAGE, _STL::string(""), _STL::string(""));
		}
	}
	FocusPage();
}

void
cMenu::ProcessRequests()
{
	if (m_bLoadWanted && IsActive()) {
		if (m_bWaitsForSplashScreen) {
			UnloadCompressedTextures(false);
			SetDrawState(DRAW_BLACK);
		} else {
			m_bLoadWanted = false;
			UnloadCompressedTextures(false);
			EndPause();
		}
	}
	if (m_bSwitchWanted) {
		if (IsActive())
			SwitchOn(false);
		m_bSwitchWanted = false;
	}
}

void
cMenu::LoadTextures()
{
	if (m_bTexturesLoaded)
		return;
	if (CTexListStore::FindTexListSlot(MENU_TEXLIST) == -1)
		CTexListStore::AddTexListSlot(MENU_TEXLIST);
	m_pMaster.Reset(new cMenuPage("Master"));
	AddPage("MapPg");
	AddPage("BrfPg");
	AddPage("LdPage");
	AddPage("SttPg");
	AddPage("CtrlPg");
	AddPage("AudPg");
	AddPage("DspPg_US");
	REPLAY(for (int32 i = 0; i < NUM_GRAPHICS_PAGES; i++) if (cMenuPage *own = MakeOwnPage(i)) m_pages.push_back(own);)
	AddPage("CtrlPgW");
	AddPage("MC1", "MCLdGS");
	AddPage("MC1", "MCSNG");
	AddPage("MC1", "MCDelGS");
	AddPage("MC1", "MCSvGS");
	AddPage("MC1", "MCSSG");
	AddPage("MC1", "MCSrDG");
	AddPage("MC1", "MCSrLG");
	AddPage("MC1", "MCSrSG");
	AddPage("MC1", "MCSrFG");
	AddPage("MC1", "MCDelOk");
	AddPage("MC1", "MCDelF");
	AddPage("MC1", "MCSavR");
	AddPage("MC1", "MCLdFail");
	AddPage("MC2", "MCSP");
	AddPage("MC2", "MCFP");
	AddPage("MC2", "MCLP");
	AddPage("MC2", "MCDP");
	AddPage("MC2", "MCSNon");
	AddPage("MC2", "MCDNon");
	AddPage("MC2", "MCLNon");
	AddPage("MC2", "MCChtWrn");
	AddHelpBar("MBtns");
	AddHelpBar("UDBtns");
	AddHelpBar("SelBtns");
	AddHelpBar("ACBtns");
	AddHelpBar("MapBtns");
	AddHelpBar("BrfBtns");
	AddHelpBar("MBtnsW");
	AddHelpBar("UDBtnsW");
	AddHelpBar("SelBtnsW");
	AddHelpBar("ACBtnsW");
	AddHelpBar("MapBtnsW");
	AddHelpBar("BrfBtnsW");
	m_bTexturesLoaded = true;
}

void
cMenu::SplashScreenLoaded()
{
	if (m_bLoadWanted)
		SetDrawState(DRAW_NOTHING);
	m_bWaitsForSplashScreen = false;
}

void
cMenu::SetHelpBar(int32 bar)
{
	m_nHelpBar = bar;
	gLastHelpBar = (int8)bar;
}

void
cMenu::OpenPages()
{
	for (uint32 i = 0; i < m_pages.size(); i++)
		m_pages[i]->Open();
}

// reads all pages again
void
cMenu::ChangeLanguage()
{
	CPad::GetPad(0)->DisablePlayerControls |= 0x200;
	setLoadingScreenMsg(1);
	LoadingScreen(nil, nil, nil, 0);
	LoadingScreen(nil, nil, nil, 0);
	cPreferences::Instance()->SetLanguageChanged(false);
	cMenu::Instance()->UnloadPages();
	cMenu::Instance()->LoadTextures();
	cMenu::Instance()->OpenPages();
	cMenu::Instance()->LoadCompressedTextures();
	cMenu::Instance()->LoadPageTextures();
	if (TabsHaveFocus())
		cMenu::Instance()->GetPageWithFocus()->SetFocusItem(_STL::string("Display_t"));
	cMenu::Instance()->FindPage("DISPLAY_PAGE")->UpdateValues();
	for (int32 i = 9; i >= 0; i--)
		CPad::UpdatePads();
	CPad::GetPad(0)->DisablePlayerControls &= ~0x200;
}

void
cMenu::ShowPage(const char *name)
{
	if (name != NO_PAGE) {
		for (uint32 i = 0; i < m_pages.size(); i++) {
			cMenuPage *page = m_pages[i];
			if (strcasecmp(page->m_name.c_str(), name) == 0) {
				SetDrawState(DRAW_ONLY_PAGE);
				m_nPage = i;
				page->Reset();
				page->UpdateValues();
				if (!m_bTabsHaveFocus)
					cMenu::Instance()->ShowHelpBarOfPage();
				return;
			}
		}
	}
	m_nPage = -1;
}

void
cMenu::OpenOnlyPage(const char *name)
{
	m_bPausedTimer = true;
	CTimer::StartUserPause();
	cMenu::Instance()->SetDrawState(DRAW_NORMAL);
	LoadCompressedTextures();
	for (uint32 i = 0; i < m_pages.size(); i++)
		m_pages[i]->LoadTextures();
	ShowPage(name);
	m_bActive = true;
	m_bTabsHaveFocus = false;
}

// Before the game starts: is there a card, is there room, is there a controller. The player can go on without a card
void
cMenu::CheckMemoryCard(bool noPad)
{
	_STL::string errorItem("CardErrorMsg");
	const char *name = nil;
	cMenuElement *item = cMenu::Instance()->FindPage("MC_NO_CARD")->FindItem(errorItem);
	if (!noPad) {
		OpenOnlyPage("MC_CHECKING");
		for (int32 i = 89; i >= 0; i--) {
			DoRslStuffBeginFrame(0, 0, 0, 0, 0, 0, 255);
			RslRenderStateSet(rslRENDERSTATETEXTUREFILTER, (void *)rslFILTERLINEAR);
			if (!noPad)
				DrawPage("MC_CHECKING");
			RslRenderStateSet(rslRENDERSTATETEXTUREFILTER, (void *)rslFILTERNEAREST);
			DoRslStuffEndFrame(false);
		}
	}
	if (!noPad) {
		switch (TheMemoryCard.CheckCardStateAtGameStartUp(0)) {
		case 0: return;
		case 3:
			name = "MC_NO_CARD";
			MenuCast<cMultiStateMenuItem>(item)->m_choice = 0;
			break;
		case 1:
			name = "MC_NO_CARD";
			MenuCast<cMultiStateMenuItem>(item)->m_choice = 1;
			break;
		case 2:
			name = "MC_NO_CARD";
			MenuCast<cMultiStateMenuItem>(item)->m_choice = 2;
			break;
		}
	} else
		name = "NO_CONTROLLER";
	CTimer::Initialise();
	CTimer::StartUserPause();
	bool done = false;
	gMemoryCardAnswer = 0;
	if (!IsActive())
		OpenOnlyPage(name);
	for (;;) {
		CPad::UpdatePads();
		if (++gCardCheckTimer > 30 || gMemoryCardAnswer == 2) {
			uint32 state = TheMemoryCard.CheckCardStateAtGameStartUp(0);
			gCardCheckTimer = 0;
			if (gLastCardState != state)
				gLastCardState = state;
			switch (state) {
			case 0:
				name = nil;
				done = true;
				break;
			case 3:
				name = "MC_NO_CARD";
				MenuCast<cMultiStateMenuItem>(item)->m_choice = 0;
				break;
			case 1:
				name = "MC_NO_CARD";
				MenuCast<cMultiStateMenuItem>(item)->m_choice = 1;
				break;
			case 2:
				name = "MC_NO_CARD";
				MenuCast<cMultiStateMenuItem>(item)->m_choice = 2;
				break;
			}
			gMemoryCardAnswer = 0;
		}
		DoRslStuffBeginFrame(0, 0, 0, 0, 0, 0, 255);
		RslRenderStateSet(rslRENDERSTATETEXTUREFILTER, (void *)rslFILTERLINEAR);
		if (CPad::bDisplayNoControllerMessage || CPad::bObsoleteControllerMessage || gbPadMessageShown) {
			if (CPad::bDisplayNoControllerMessage || CPad::bObsoleteControllerMessage)
				gPadMessageTimer = 70;
			if (gbPadMessageShown) {
				if (--gPadMessageTimer <= 0) {
					gbPadMessageShown = false;
					done = false;
					gMemoryCardAnswer = 2;
				}
			} else {
				gbPadMessageShown = true;
				gPadMessageTimer = 70;
			}
			SetPageChoice("NO_CONTROLLER", "PleaseConnectPad", 0);
			DrawPage("NO_CONTROLLER");
		} else {
			if ((gBlankTimer == 0 || --gBlankTimer == 0) && name)
				DrawPage(name);
			else
				DrawPage("BLANK_SCREEN");
			if (gMemoryCardAnswer == 2)
				gBlankTimer = 5;
		}
		RslRenderStateSet(rslRENDERSTATETEXTUREFILTER, (void *)rslFILTERNEAREST);
		DoRslStuffEndFrame(false);
		if (CPad::bDisplayNoControllerMessage || CPad::bObsoleteControllerMessage || gbPadMessageShown)
			continue;
		if (gMemoryCardAnswer == 1 || done)
			break;
	}
	DoRslStuffBeginFrame(0, 0, 0, 0, 0, 0, 255);
	DoRslStuffEndFrame(false);
	DoRslStuffBeginFrame(0, 0, 0, 0, 0, 0, 255);
	DoRslStuffEndFrame(false);
	CTimer::EndUserPause();
	CTimer::Stop();
	gMemoryCardAnswer = 0;
}

void
cMenu::DrawPage(const char *name)
{
	cMenuPage *wanted = FindPage(name);
	uint8 num = m_pages.size();
	if (num && m_nPage >= 0 && m_nPage <= m_pages.size()) {
		cMenuPage *current = m_pages[m_nPage];
		if (current) {
			cMenuPage *page = current;
			if (wanted && wanted != page) {
				ShowPage(name);
				page = wanted;
				m_bTabsHaveFocus = false;
			}
			if (page) {
				page->Update();
				page->Draw();
			}
		}
	}
	if (IsActive())
		HandleInput();
}

void
cMenu::LoadLanguageTextures()
{
	if (!m_bTexturesLoaded) {
		if (CTexListStore::FindTexListSlot(MENU_TEXLIST) == -1)
			CTexListStore::AddTexListSlot(MENU_TEXLIST);
		AddPage("MC2", "MCCheck");
		AddPage("MC2", "MCNoCard");
		AddPage("MC2", "MCNoCont");
		AddPage("MC2", "BlankScr");
		m_bTexturesLoaded = true;
	}
}

void
cMenu::UnloadLanguageTextures()
{
	if (m_bCompressedTexturesLoaded) {
		int32 slot = CTexListStore::FindTexListSlot(MENU_TEXLIST);
		if (slot != -1) {
			m_bCompressedTexturesLoaded = false;
			CTexListStore::RemoveRefWithoutDelete(slot);
		}
		CTexListStore::LoadTexList(slot, nil, nil);
		UnloadPages();
		m_bActive = false;
	}
}

bool
cMenu::SaveSlot(int32)
{
	if (TheMemoryCard.PopulateSlotInfo(0)) {
		ShowPage("SAVE_PROCESS");
		return true;
	} else
		return false;
}

bool
cMenu::FormatCard()
{
	if (TheMemoryCard.PopulateSlotInfo(0) == 1) {
		ShowPage("FORMAT_PROCESS");
		return true;
	}
	return false;
}

bool
cMenu::LoadGame(uint8 slot)
{
	if (CheckSlotDataValid(slot)) {
		cMenu::Instance()->m_bLoadWanted = true;
		ClearLoadBuffer();
		b_FoundRecentSavedGameWantToLoad = true;
	} else {
		cMenu::Instance()->OpenPage("FAIL_LOAD_GAME_PAGE");
		cMenu::Instance()->FocusPage();
	}
	return false;
}

bool
cMenu::DeleteSlot(int32)
{
	OpenPage("DELETE_PROCESS");
	FocusPage();
	return false;
}

void
cMenu::ShowHelpBarOfPage()
{
	cMenuPage *page = m_pages[m_nPage];
	if (page)
		ShowHelpBarOf(page);
}

bool
cMenu::ShowHelpBarOfTabs()
{
	return ShowHelpBarOf(m_pMaster.Get());
}

bool
cMenu::ShowHelpBarOf(cMenuPage *page)
{
	int32 bar = page->m_helpBar;
	if (bar < 0 || bar >= m_helpBars.size()) {
		SetHelpBar(m_helpBars.size());
		return true;
	} else {
		SetHelpBar(WIDE_LAYOUT(cPreferences::Instance()->GetWidescreen()) ? bar + 6 : bar);
		return true;
	}
}

bool
cMenu::SetPageChoice(const char *page, const char *item, uint8 choice)
{
	_STL::string name;
	name = _STL::string(item);
	MenuCast<cMultiStateMenuItem>(cMenu::Instance()->FindPage(page)->FindItem(name))->m_choice = choice;
	return true;
}

uint8
cMenu::GetPageChoice(const char *page, const char *item)
{
	_STL::string name;
	name = _STL::string(item);
	return MenuCast<cMultiStateMenuItem>(cMenu::Instance()->FindPage(page)->FindItem(name))->m_choice;
}

// 0x3FB290: takes the "~x~" out of a text; used by the statistics
void
CMenuManager::FilterOutColorMarkersFromString(uint16 *string)
{
	uint16 copy[256];
	UnicodeStrcpy(copy, string);
	uint16 *src = copy;
	int32 length = 0;
	while (*src != '\0') {
		if (*src == '~') {
			src++;
			if (*src != '~') {
				src++;
				uint16 c;
				do
					c = *src++;
				while (c != '~');
				continue;
			}
		} else {
			string[length] = *src;
			length++;
		}
		src++;
	}
	string[length] = '\0';
}

// Data that other files use (values and addresses from the original program)
bool gbOpenSaveMenu = false; // 0x48A65C
