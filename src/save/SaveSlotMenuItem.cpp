// CUSTOM_ITEM_SAVESLOT1 to 8, CUSTOM_ITEM_UPDATE_SAVE, _LOAD and _DELETE (0x1073f8-0x108d58)
#include "tinyxml.h"
#include "tostring.h"
#include "custommenuitems.h"
#include "menupage.h"
#include "menu.h"
#include "font.h"
#include "fontface.h"
#include "text.h"
#include "timer.h"
#include "memorycard.h"
extern "C" char *strcpy(char *dst, const char *src);
extern "C" char *strcat(char *dst, const char *src);
extern "C" int strncmp(const char *a, const char *b, size_t n);
extern "C" size_t strlen(const char *s);
extern "C" int sprintf(char *s, const char *format, ...);

#define NO_SLOT 255
#define MESSAGE_TIME 1500

// What the item SaveResult of the page SAVE_RESULT says
enum { SAVERESULT_FAILED, SAVERESULT_NO_SPACE, SAVERESULT_FORMAT_FAILED, SAVERESULT_NO_CARD, SAVERESULT_OK };

uint8 gSelectedSlot = NO_SLOT; // 0x4818AC
int32 gbSlotsRead = 0; // 0x4818B0, name ours like all of these
int32 gCardState = CARDSTATE_NONE; // 0x4818B4
bool gbFormatWaiting = false; // 0x4818B8
bool gbSaveWaiting = false; // 0x4818BC
bool gbDeleteWaiting = false; // 0x4818C0
extern bool gbCardBusy;

// A macro, not an inline: only so the addresses of the names stay in registers as in the original
#define IsPageOpen(name) (strncmp(cMenu::Instance()->GetPageWithFocus()->m_name.c_str(), name, strlen(name)) == 0)

cSaveSlotMenuItem::cSaveSlotMenuItem() : m_slot(NO_SLOT) {}
cSaveSlotMenuItem::cSaveSlotMenuItem(int32 slot) : m_slot(slot) {}
cSaveSlotMenuItem::~cSaveSlotMenuItem() {}

void
CheckCardState()
{
	int32 state;

	switch (TheMemoryCard.PopulateSlotInfo(CARD_ONE)) {
	case CMemoryCard::ERR_NONE: state = CARDSTATE_NONE; break;
	case CMemoryCard::ERR_NOFORMAT: state = CARDSTATE_UNFORMATTED; break;
	default: state = CARDSTATE_OK; break;
	}
	gCardState = state;
}

// Only the item of the first slot looks at the card
void
cSaveSlotMenuItem::Update()
{
	if (m_slot != 1)
		return;
	CheckCardState();
	TheMemoryCard.PopulateSlotInfo(CARD_ONE);
	if (gCardState == CARDSTATE_OK) {
		gbSlotsRead = 1;
		return;
	}
	gbSlotsRead = 0;
	const char *noCard = "_NOCARD";
	char pages[3][10] = { "LOAD", "DELETE", "SAVE" };
	char name[100];
	for (int32 i = 0; i < 3; i++) {
		strcpy(name, pages[i]);
		strcat(name, noCard);
		if (IsPageOpen(pages[i])) {
			cMenu::Instance()->OpenPage(name);
			if (i < 2) {
				cMenuPage *page = cMenu::Instance()->FindPage(name);
				if (gCardState == CARDSTATE_UNFORMATTED)
					page->SetChoice("SaveResult", 1);
				else
					page->SetChoice("SaveResult", 0);
			} else if (gCardState == CARDSTATE_UNFORMATTED)
				cMenu::Instance()->OpenPage("YESNO_FORMAT_GAME_PAGE");
			cMenu::Instance()->FocusPage();
			return;
		}
	}
}

void
cSaveSlotMenuItem::SetSlotTextState()
{
	CFont::SetFontStyle(m_font);
	CFont::Reset();
	CFont::SetRect(cTextRect(m_x, m_y, m_x + m_width, m_y + m_height));
	CRGBA colour = m_colour;
	CFont::SetColour(cColour(colour.r, colour.g, colour.b, colour.a));
	CFont::SetScale(m_fontScale);
}

void
cSaveSlotMenuItem::Draw()
{
	cMenuItem::Draw();
	SetSlotTextState();
	DrawSlot();
}

void
cSaveSlotMenuItem::DrawFocused()
{
	cMenuItem::DrawFocused();
	SetSlotTextState();
	CRGBA colour = m_focusColour;
	CFont::SetColour(cColour(colour.r, colour.g, colour.b, colour.a));
	gSelectedSlot = m_slot - 1;
	DrawSlot();
}

void
cSaveSlotMenuItem::DrawSlot()
{
	uint16 text[256];
	char key[100];
	uint16 *name = nil;
	uint16 *date = nil;

	if (m_slot == NO_SLOT || gbSlotsRead == 0)
		return;
	if (Slots[m_slot - 1] == CMemoryCard::SLOT_PRESENT) {
		name = GetNameOfSavedGame(m_slot - 1);
		date = TheMemoryCard.GetDateAndTimeOfSavedGame(m_slot - 1);
	} else {
		sprintf(key, "FEM_SL%1d", m_slot);
		UnicodeStrcpy(text, TheText.Get(key));
	}
	if (name) {
		UnicodeStrcpy(text, name);
		CFont::SetJustify(TEXT_LEFT);
		CFont::PrintString(text, m_x, m_y);
		if (date) {
			CFont::SetJustify(TEXT_RIGHT);
			CFont::PrintString(date, m_x, m_y);
		}
	} else {
		CFont::SetJustify(TEXT_CENTRE);
		CFont::PrintString(text, m_x, m_y);
	}
}

bool
cSaveSlotMenuItem::Load(TiXmlElement *element)
{
	return cMenuItem::Load(element) != 0;
}

cUpdateSaveMenuItem::cUpdateSaveMenuItem() {}
cUpdateSaveMenuItem::~cUpdateSaveMenuItem() {}
cUpdateLoadMenuItem::cUpdateLoadMenuItem() {}
cUpdateLoadMenuItem::~cUpdateLoadMenuItem() {}
cUpdateDeleteMenuItem::cUpdateDeleteMenuItem() {}
cUpdateDeleteMenuItem::~cUpdateDeleteMenuItem() {}

void
cUpdateSaveMenuItem::Update()
{
	char noCard[] = "SAVE_NOCARD";
	char saveQuestion[] = "YESNO_SAVE";
	char formatQuestion[] = "YESNO_FORMAT";
	char saving[] = "SAVE_PROCESS";
	char formatting[] = "FORMAT_PROCESS";
	char result[] = "SAVE_RESULT";

	CheckCardState();
	if (IsPageOpen(noCard) || IsPageOpen(saveQuestion) || IsPageOpen(formatQuestion) || IsPageOpen(result)) {
		if (gCardState == CARDSTATE_OK) {
			if (IsPageOpen(saveQuestion))
				return;
			if (IsPageOpen(result)) {
				if (cMenu::Instance()->GetPageChoice(result, "SaveResult") == SAVERESULT_OK ||
					cMenu::Instance()->GetPageChoice(result, "SaveResult") == SAVERESULT_NO_SPACE ||
					cMenu::Instance()->GetPageChoice(result, "SaveResult") == SAVERESULT_NO_CARD ||
					cMenu::Instance()->GetPageChoice(result, "SaveResult") == SAVERESULT_FORMAT_FAILED ||
					cMenu::Instance()->GetPageChoice(result, "SaveResult") == SAVERESULT_FAILED)
					return;
				switch (TheMemoryCard.CheckCardStateAtGameStartUp(CARD_ONE)) {
				case CMemoryCard::MCSTATE_NEED_500KB:
					cMenu::Instance()->SetPageChoice("SAVE_RESULT", "SaveResult", 1);
					cMenu::Instance()->OpenPage("SAVE_RESULT");
					cMenu::Instance()->FocusPage();
					break;
				case CMemoryCard::MCSTATE_NEED_200KB:
					cMenu::Instance()->SetPageChoice("SAVE_RESULT", "SaveResult", 0);
					cMenu::Instance()->OpenPage("SAVE_NOCARD");
					cMenu::Instance()->FocusPage();
					break;
				}
			} else
				OpenSavePage();
		} else if (gCardState == CARDSTATE_UNFORMATTED) {
			if (IsPageOpen(result) &&
				cMenu::Instance()->GetPageChoice(result, "SaveResult") == SAVERESULT_FORMAT_FAILED)
				return;
			if (IsPageOpen(formatQuestion))
				return;
			cMenu::Instance()->OpenPage("YESNO_FORMAT_GAME_PAGE");
			cMenu::Instance()->FocusPage();
		} else {
			if (IsPageOpen(result))
				if (cMenu::Instance()->GetPageChoice(result, "SaveResult") == SAVERESULT_NO_CARD ||
					cMenu::Instance()->GetPageChoice(result, "SaveResult") == SAVERESULT_FORMAT_FAILED)
					return;
			cMenu::Instance()->OpenPage("SAVE_NOCARD");
			cMenu::Instance()->FocusPage();
		}
		return;
	}
	if (IsPageOpen(saving))
		Save();
	if (IsPageOpen(formatting))
		Format();
}

// The first call only lets the page be drawn when there is room on the card
void
cUpdateSaveMenuItem::Save()
{
	if (!gbSaveWaiting && TheMemoryCard.IsEnoughSpaceToSave(gSelectedSlot)) {
		gbSaveWaiting = true;
		return;
	}
	_STL::string name("SaveResult");
	cMenuElement *item = cMenu::Instance()->FindPage("SAVE_RESULT")->FindItem(name);
	TheMemoryCard.PopulateSlotInfo(CARD_ONE);
	gbCardBusy = true;
	TheMemoryCard.SaveSlot(gSelectedSlot);
	gbCardBusy = false;
	if (TheMemoryCard.nError == CMemoryCard::NO_ERR_SUCCESS)
		MenuCast<cMultiStateMenuItem>(item)->m_choice = SAVERESULT_OK;
	else {
		uint8 result;
		switch (TheMemoryCard.nError) {
		default: result = SAVERESULT_NO_CARD; break;
		case CMemoryCard::ERR_SAVEFAILED: result = SAVERESULT_FAILED; break;
		case CMemoryCard::ERR_FORMATFAILED: result = SAVERESULT_FORMAT_FAILED; break;
		case CMemoryCard::ERR_WRITEFULLDEVICE:
		case CMemoryCard::ERR_DIRFULLDEVICE: result = SAVERESULT_NO_SPACE; break;
		}
		TheMemoryCard.PopulateSlotInfo(CARD_ONE);
		MenuCast<cMultiStateMenuItem>(item)->m_choice = result;
	}
	cMenu::Instance()->OpenPage("SAVE_RESULT");
	cMenu::Instance()->FocusPage();
	gbSaveWaiting = false;
}

void
cUpdateSaveMenuItem::Format()
{
	cMenuElement *message = cMenu::Instance()->GetPageWithFocus()->FindItem("FormattingCard");

	if (!gbFormatWaiting) {
		gbFormatWaiting = true;
		cMenu::Instance()->m_nMessageTime = 0;
		MenuCast<cMultiStateMenuItem>(message)->m_choice = 0;
	} else if (cMenu::Instance()->m_nMessageTime == 0) {
		CTimer::Stop();
		_STL::string name("SaveResult");
		cMenuElement *result = cMenu::Instance()->FindPage("SAVE_RESULT")->FindItem(name);
		TheMemoryCard.PopulateSlotInfo(CARD_ONE);
		gbCardBusy = true;
		TheMemoryCard.FormatCard(CARD_ONE);
		gbCardBusy = false;
		if (TheMemoryCard.nError == CMemoryCard::NO_ERR_SUCCESS) {
			MenuCast<cMultiStateMenuItem>(message)->m_choice = 1;
			cMenu::Instance()->m_nMessageTime = CTimer::GetTimeInMillisecondsPauseMode() + MESSAGE_TIME;
			return;
		}
		MenuCast<cMultiStateMenuItem>(result)->m_choice = SAVERESULT_FORMAT_FAILED;
		cMenu::Instance()->OpenPage("SAVE_RESULT");
		cMenu::Instance()->FocusPage();
		gbFormatWaiting = false;
	} else if (cMenu::Instance()->m_nMessageTime <= CTimer::GetTimeInMillisecondsPauseMode()) {
		gSelectedSlot = 0;
		if (!cMenu::Instance()->SaveSlot(gSelectedSlot))
			OpenSavePage();
		MenuCast<cMultiStateMenuItem>(message)->m_choice = 0;
		gbFormatWaiting = false;
	}
}

bool
IsCardWorkWaiting()
{
	if (gbDeleteWaiting || gbSaveWaiting || gbFormatWaiting)
		return true;
	return false;
}

bool
OpenSavePage()
{
	if (strncmp(cMenu::Instance()->GetPageWithFocus()->m_name.c_str(), "SAVE_RESULT", strlen("SAVE_RESULT")) == 0) {
		if (cMenu::Instance()->GetPageChoice("SAVE_RESULT", "SaveResult") == SAVERESULT_OK)
			cMenu::Instance()->m_bLoadWanted = true;
		else {
			cMenu::Instance()->OpenPage("SURE_SAVE_GAME_PAGE");
			cMenu::Instance()->FocusPage();
		}
		return true;
	} else {
		CheckCardState();
		if (gCardState == CARDSTATE_UNFORMATTED) {
			cMenu::Instance()->OpenPage("YESNO_FORMAT_GAME_PAGE");
			cMenu::Instance()->FocusPage();
			return true;
		}
		switch (TheMemoryCard.CheckCardStateAtGameStartUp(CARD_ONE)) {
		case CMemoryCard::MCSTATE_OK:
			cMenu::Instance()->OpenPage("SAVE_GAME_SLOT_PAGE");
			cMenu::Instance()->FocusPage();
			return true;
		case CMemoryCard::MCSTATE_NOCARD:
			cMenu::Instance()->OpenPage("SAVE_NOCARD");
			cMenu::Instance()->FocusPage();
			return true;
		case CMemoryCard::MCSTATE_NEED_500KB:
			cMenu::Instance()->SetPageChoice("SAVE_RESULT", "SaveResult", 1);
			cMenu::Instance()->OpenPage("SAVE_RESULT");
			cMenu::Instance()->FocusPage();
			break;
		case CMemoryCard::MCSTATE_NEED_200KB:
			cMenu::Instance()->SetPageChoice("SAVE_RESULT", "SaveResult", 0);
			cMenu::Instance()->OpenPage("SAVE_RESULT");
			cMenu::Instance()->FocusPage();
			break;
		}
	}
	return true;
}

void
cUpdateLoadMenuItem::Update()
{
	char noCard[] = "LOAD_NOCARD";
	char question[] = "YESNO_LOAD";

	CheckCardState();
	if (IsPageOpen(noCard) || IsPageOpen(question)) {
		if (gCardState == CARDSTATE_OK) {
			if (IsPageOpen(question))
				return;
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
	}
}

void
cUpdateDeleteMenuItem::Update()
{
	char noCard[] = "DELETE_NOCARD";
	char question[] = "YESNO_DELETE";

	CheckCardState();
	if (IsPageOpen(noCard) || IsPageOpen(question)) {
		if (gCardState == CARDSTATE_OK) {
			if (IsPageOpen(question))
				return;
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
	} else if (!gbDeleteWaiting) {
		gbDeleteWaiting = true;
		cMenu::Instance()->m_nMessageTime = 0;
	} else if (cMenu::Instance()->m_nMessageTime == 0) {
		if (!TheMemoryCard.IsAnyOtherSlotUsed(CARD_ONE, gSelectedSlot))
			TheMemoryCard.DeleteEverythingInGameRoot(CARD_ONE);
		else
			TheMemoryCard.DeleteSlot(gSelectedSlot);
		if (TheMemoryCard.nError == CMemoryCard::NO_ERR_SUCCESS) {
			TheMemoryCard.PopulateSlotInfo(CARD_ONE);
			cMenu::Instance()->m_nMessageTime = CTimer::GetTimeInMillisecondsPauseMode() + MESSAGE_TIME;
		} else {
			TheMemoryCard.PopulateSlotInfo(CARD_ONE);
			cMenu::Instance()->OpenPage("DELETE_FAILED");
			cMenu::Instance()->FocusPage();
			gbDeleteWaiting = false;
		}
	} else if (cMenu::Instance()->m_nMessageTime <= CTimer::GetTimeInMillisecondsPauseMode()) {
		cMenu::Instance()->OpenPage("DELETE_SUCCESS");
		cMenu::Instance()->FocusPage();
		gbDeleteWaiting = false;
	}
}
