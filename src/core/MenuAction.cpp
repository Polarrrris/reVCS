// What the buttons do in the menu (0x3156a0-0x3164ec); names ours
#include "tinyxml.h"
#include "tostring.h"
#include "custommenuitems.h"
#include "menupage.h"
#include "menu.h"
#include "dmaudio.h"
#include "pad.h"
#include "preferences.h"
#include "memorycard.h"
extern "C" int atoi(const char *s);
extern "C" int strncmp(const char *a, const char *b, size_t n);
extern volatile bool gbStartNewGame;
extern bool gbGameRestarted;
extern int32 gMemoryCardAnswer; // Frontend.cpp
void DoSettingsBeforeStartingAGame(); // 0x3BAD28, the tables have it in CMenuManager

cMenuAction::cMenuAction(int32 type, const _STL::string &target, const _STL::string &value)
	: m_type(type), m_target(target), m_value(value)
{
}
cMenuAction::~cMenuAction() {}
float
cMenuAction::ToFloat(const _STL::string &s)
{
	return atoi(s.c_str());
}

bool
cMenuAction::Execute()
{
	switch (m_type) {
	case ACTION_HIGHLIGHT_ELEMENT_BY_NAME: return HighlightElementByName();
	case ACTION_NEXT_MENU_STATE: return NextMenuState();
	case ACTION_PREV_MENU_STATE: return PrevMenuState();
	case ACTION_SET_ACTIVE_PAGE: return SetActivePage();
	case ACTION_CLEAR_ACTIVE_PAGE: return ClearActivePage();
	case ACTION_FOCUS_TO_ACTIVE_PAGE: return FocusToActivePage();
	case ACTION_FOCUS_TO_MASTER_PAGE: return FocusToMasterPage();
	case ACTION_RESET_SCROLLING_TEXT: return ResetScrollingText();
	case ACTION_LOAD_GAME: return LoadGame();
	case ACTION_NEW_GAME: return NewGame();
	case ACTION_DELETE_GAME: return DeleteGame();
	case ACTION_REFRESH_PAGE: return RefreshPage();
	case ACTION_UNLOAD_MULTIPLAYER_MODULES: return UnloadMultiplayerModules();
	case ACTION_SET_NAMED_ELEMENT_VISIBLE: return SetNamedElementVisible();
	case ACTION_RETURN_TO_GAME: return ReturnToGame();
	case ACTION_SAVE_GAME: return SaveGame();
	case ACTION_LOAD_GAME_CONFIRM_YES: return LoadGameConfirmYes();
	case ACTION_LOAD_GAME_CONFIRM_NO: return LoadGameConfirmNo();
	case ACTION_MEM_CARD_PROCEED: return MemCardProceed();
	case ACTION_MEM_CARD_RECHECK: return MemCardRecheck();
	case ACTION_SET_ACTIVE_PAGE_IF_SLOT_VALID: return SetActivePageIfSlotValid();
	case ACTION_PRE_LOAD_SLOT_CHECK: return PreLoadSlotCheck();
	case ACTION_PRE_DELETE_SLOT_CHECK: return PreDeleteSlotCheck();
	case ACTION_PRE_SAVE_SLOT_CHECK: return PreSaveSlotCheck();
	case ACTION_SET_BUTTON_CONFIG: return SetButtonConfig();
	case ACTION_RESET_GAME_OPTIONS: return ResetGameOptions();
	case ACTION_VIBRATE_PAD: return VibratePad();
	}
	return false;
}

bool
cMenuAction::HighlightElementByName()
{
	cMenuPage *page = cMenu::Instance()->GetPageWithFocus();
	if (!page->SetFocus(m_target))
		return false;
	page->m_focus->HandleInput(TRIGGER_ON_HIGHLIGHT);
	DMAudio.PlayFrontEndSound(SOUND_FRONTEND_ENTER_OR_ADJUST, 0);
	return true;
}

bool
cMenuAction::NextMenuState()
{
	cMenuElement *element = cMenu::Instance()->GetPageWithFocus()->FindItem(m_target);
	if (element) {
		cMenuItem *item = MenuCast<cMenuItem>(element);
		if (item) {
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_BACK, 0);
			item->Next();
			return true;
		}
	}
	return false;
}

bool
cMenuAction::PrevMenuState()
{
	cMenuElement *element = cMenu::Instance()->GetPageWithFocus()->FindItem(m_target);
	if (element) {
		cMenuItem *item = MenuCast<cMenuItem>(element);
		if (item) {
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_BACK, 0);
			item->Previous();
			return true;
		}
	}
	return false;
}

bool
cMenuAction::SetActivePage()
{
	cMenu::Instance()->OpenPage(m_target.c_str());
	return true;
}

bool
cMenuAction::ClearActivePage()
{
	cMenu::Instance()->m_nPage = -1;
	return true;
}

bool
cMenuAction::FocusToActivePage()
{
	DMAudio.PlayFrontEndSound(SOUND_FRONTEND_HIGHLIGHT_OPTION, 0);
	cMenu::Instance()->FocusPage();
	CPad::GetPad(0)->OldState = CPad::GetPad(0)->NewState;
	return true;
}

bool
cMenuAction::FocusToMasterPage()
{
	DMAudio.PlayFrontEndSound(SOUND_FRONTEND_BACK, 0);
	cMenu::Instance()->FocusTabs();
	if (cPreferences::Instance()->GetLanguageChanged())
		cMenu::Instance()->ChangeLanguage();
	CPad::GetPad(0)->OldState = CPad::GetPad(0)->NewState;
	return true;
}

bool
cMenuAction::ResetScrollingText()
{
	cMenuElement *element = cMenu::Instance()->GetPageWithFocus()->FindItem(m_target);
	if (element) {
		cScrollingMenuItem *item = MenuCast<cScrollingMenuItem>(element);
		if (item) {
			item->Open();
			return true;
		}
	}
	return false;
}

bool
cMenuAction::LoadGame()
{
	return false;
}

bool
cMenuAction::NewGame()
{
	cPreferences::Instance()->SetShowHud(true);
	DoSettingsBeforeStartingAGame();
	gbStartNewGame = true;
	return false;
}

bool
cMenuAction::DeleteGame()
{
	return cMenu::Instance()->DeleteSlot(gSelectedSlot);
}

bool
cMenuAction::RefreshPage()
{
	cMenu::Instance()->GetPageWithFocus()->UpdateValues();
	return true;
}

bool
cMenuAction::UnloadMultiplayerModules()
{
	return true;
}

bool
cMenuAction::SetNamedElementVisible()
{
	cMenuElement *item = cMenu::Instance()->GetPageWithFocus()->FindItem(m_target);
	if (!item)
		return false;
	item->m_bVisible = atoi(m_value.c_str()) != 0;
	return true;
}

bool
cMenuAction::ReturnToGame()
{
	cMenu::Instance()->m_bLoadWanted = true;
	return true;
}

bool
cMenuAction::SaveGame()
{
	if (strncmp(cMenu::Instance()->GetPageWithFocus()->m_name.c_str(), "YESNO_FORMAT", 12) == 0)
		return cMenu::Instance()->FormatCard();
	return cMenu::Instance()->SaveSlot(gSelectedSlot);
}

bool
cMenuAction::LoadGameConfirmYes()
{
	return cMenu::Instance()->LoadGame(gSelectedSlot);
}

bool
cMenuAction::LoadGameConfirmNo()
{
	gbGameRestarted = false;
	return true;
}
bool
cMenuAction::MemCardProceed()
{
	gMemoryCardAnswer = 1;
	return true;
}
bool
cMenuAction::MemCardRecheck()
{
	gMemoryCardAnswer = 2;
	return true;
}

static inline uint8
SelectedSlot()
{
	return gSelectedSlot;
}
static inline int32
SlotStatus(int32 slot)
{
	return Slots[slot];
}

// a slot with a game asks before it is overwritten; other pages need a slot with a game
bool
cMenuAction::SetActivePageIfSlotValid()
{
	if (strncmp(m_target.c_str(), "YESNO_SAVE_GAME_PAGE", 20) == 0) {
		_STL::string name("AreSureSaveOverWrite");
		cMenuElement *item = cMenu::Instance()->FindPage("YESNO_SAVE_GAME_PAGE")->FindItem(name);
		bool overwrite;
		if (SlotStatus(SelectedSlot()) == 1)
			overwrite = false;
		else
			overwrite = SlotStatus(SelectedSlot()) != 2;
		MenuCast<cMultiStateMenuItem>(item)->m_choice = overwrite;
		cMenu::Instance()->OpenPage(m_target.c_str());
		return true;
	}
	if (SlotStatus(SelectedSlot()) == 1 || SlotStatus(SelectedSlot()) == 2)
		return false;
	cMenu::Instance()->OpenPage(m_target.c_str());
	return true;
}

bool
cMenuAction::PreLoadSlotCheck()
{
	CheckCardState();
	if (gCardState == CARDSTATE_OK) {
		cMenu::Instance()->OpenPage("LOAD_GAME_SLOT_PAGE");
		cMenu::Instance()->FocusPage();
	} else {
		cMenu::Instance()->OpenPage("LOAD_NOCARD");
		cMenu::Instance()->FocusPage();
		cMenuPage *page = cMenu::Instance()->GetPageWithFocus();
		if (gCardState == CARDSTATE_UNFORMATTED)
			page->SetChoice("SaveResult", 1);
		else
			page->SetChoice("SaveResult", 0);
	}
	return true;
}

bool
cMenuAction::PreDeleteSlotCheck()
{
	CheckCardState();
	if (gCardState == CARDSTATE_OK) {
		cMenu::Instance()->OpenPage("DELETE_GAME_SLOT_PAGE");
		cMenu::Instance()->FocusPage();
	} else {
		cMenu::Instance()->OpenPage("DELETE_NOCARD");
		cMenu::Instance()->FocusPage();
		cMenuPage *page = cMenu::Instance()->GetPageWithFocus();
		if (gCardState == CARDSTATE_UNFORMATTED)
			page->SetChoice("SaveResult", 1);
		else
			page->SetChoice("SaveResult", 0);
	}
	return true;
}

bool
cMenuAction::PreSaveSlotCheck()
{
	return OpenSavePage();
}

bool
cMenuAction::SetButtonConfig()
{
	cMenu::Instance()->SetHelpBar(ToFloat(m_target));
	return true;
}

bool
cMenuAction::ResetGameOptions()
{
	cPreferences::Instance()->SetDefaults();
	DMAudio.SetMusicMasterVolume(80);
	DMAudio.SetEffectsMasterVolume(112);
	for (int32 i = 0; i < 2; i++) {
		CPad::GetPad(i)->Clear(true);
		CPad::GetPad(i)->Mode = 2;
		CPad::m_bSwapNippleAndDPad = false;
	}
	CPad::bInvertLook4Pad = false;
	return true;
}

bool
cMenuAction::VibratePad()
{
	if (cMenu::Instance()->GetPageWithFocus()->FindItem(m_target)) {
		CPad::GetPad(0)->StartShake(1024, 128);
		return true;
	}
	return false;
}
