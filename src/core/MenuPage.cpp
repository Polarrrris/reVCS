// The pages of the menu (0x3cd978-0x3cf618)
#include "tinyxml.h"
#include "menupage.h"
#include "custommenuitems.h"
#include "menu.h"
#include "cdfile.h"
#include "preferences.h"
#ifdef LCS_LIBRW
#include "../extras/menurows.h"
#endif
extern "C" int sprintf(char *buf, const char *fmt, ...);
extern "C" int strcasecmp(const char *a, const char *b);
extern "C" int strcmp(const char *a, const char *b);

static inline const char *
GetLanguageFolder() // name ours
{
	switch (cLanguage::Instance()->language) {
	case cLanguage::AMERICAN: return "/EN";
	case cLanguage::FRENCH: return "/FR";
	case cLanguage::GERMAN: return "/GE";
	case cLanguage::ITALIAN: return "/IT";
	case cLanguage::SPANISH: return "/SP";
	}
	return "";
}

cMenuPage::cMenuPage(const char *file)
	: m_name(""), m_width(0), m_height(0), m_bButtonDown(false), m_firstItem(""), m_focus(nil), m_helpBar(6)
{
	char path[1024];
	const char *language = GetLanguageFolder();
	sprintf(path, "%sRUNDATA/FrontEnd%s/%s.psp", "cdrom0:/", language, file);
	cUmdFile *f = UmdOpen(path);
	if (f == nil)
		sprintf(path, "%sRUNDATA/FrontEnd/DEFAULT/%s.psp", "cdrom0:/", file);
	else
		UmdClose(f);
	Load(path);
}

cMenuPage::cMenuPage(const char *folder, const char *file)
	: m_name(""), m_width(0), m_height(0), m_bButtonDown(false), m_firstItem(""), m_focus(nil), m_helpBar(6)
{
	char path[1024];
	const char *language = GetLanguageFolder();
	sprintf(path, "%sRUNDATA/FrontEnd%s/%s/%s.psp", "cdrom0:/", language, folder, file);
	cUmdFile *f = UmdOpen(path);
	if (f == nil)
		sprintf(path, "%sRUNDATA/FrontEnd/DEFAULT/%s/%s.psp", "cdrom0:/", folder, file);
	else
		UmdClose(f);
	Load(path);
}

cMenuPage::~cMenuPage()
{
	for (uint32 i = 0; i < m_items.size(); i++)
		delete m_items[i];
	m_items.erase_elements();
	m_focus = nil;
}

void
cMenuPage::Update()
{
	for (uint32 i = 0; i < m_items.size(); i++) {
		m_items[i]->Update();
		if (!cMenu::Instance()->IsActive() || cMenu::Instance()->m_bInputBlocked)
			break;
	}
}

void
cMenuPage::Open()
{
	for (uint32 i = 0; i < m_items.size(); i++)
		m_items[i]->Open();
}

void
cMenuPage::Draw()
{
	for (uint32 i = 0; i < m_items.size(); i++) {
		cMenuItem *item = (cMenuItem *)m_items[i];
		if (item->m_bVisible) {
			if (cMenu::Instance()->GetPageWithFocus() == this && item == m_focus)
				item->DrawFocused();
			else
				item->Draw();
		}
	}
}

void
cMenuPage::HandleInput()
{
	int32 input;
	if (!cMenu::Instance()->GetInput(&input))
		m_bButtonDown = false;
	else if (!m_bButtonDown) {
		m_bButtonDown = true;
		SetDirection(input);
		m_focus->HandleInput(input);
	}
}

bool
cMenuPage::SetChoice(const char *item, uint8 choice)
{
	_STL::string name(item);
	cMenuElement *element = FindItem(name);
	if (element) {
		MenuCast<cMultiStateMenuItem>(element)->m_choice = choice;
		return true;
	}
	return false;
}

static inline bool
IsSame(const _STL::string &a, const _STL::string &b)
{
	bool same = false;
	if (strcmp(a.c_str(), b.c_str()) == 0)
		same = true;
	return same;
}

cMenuElement *
cMenuPage::FindItem(const _STL::string &name)
{
	int32 num = m_items.size();
	for (int32 i = 0; i < num; i++) {
		cMenuElement *item = m_items[i];
		if (IsSame(item->m_name, name))
			return item;
	}
	return nil;
}

bool
cMenuPage::SetFocus(const _STL::string &name)
{
	cMenuElement *item = FindItem(name);
	if (item) {
		m_focus = MenuCast<cMenuItem>(item);
		if (m_focus)
			return true;
	}
	return false;
}

void
cMenuPage::UpdateValues()
{
	for (uint32 i = 0; i < m_items.size(); i++) {
		cMenuItem *item = MenuCast<cMenuItem>(m_items[i]);
		if (item)
			item->UpdateValue();
	}
}

void
cMenuPage::Reset()
{
	m_focus = (cMenuItem *)FindItem(m_firstItem);
	m_focus->HandleInput(TRIGGER_ON_HIGHLIGHT);
}

void
cMenuPage::SetFocusItem(_STL::string name)
{
	m_focus = (cMenuItem *)FindItem(name);
}

void
cMenuPage::AddItem(cMenuElement *item)
{
	m_items.push_back(item);
}

bool
cMenuPage::Load(const char *file)
{
	TiXmlDocument document(file);
	while (!document.LoadFile())
		;

	TiXmlElement *root = document.RootElement();
	TiXmlElement *child = root->FirstChildElement(GetMenuTag(MENUTAG_PAGE_NAME, 0).c_str());
	if (child == nil)
		return false;
	m_name = child->Attribute(GetMenuTag(MENUTAG_VALUE, 0).c_str());
	child = root->FirstChildElement(GetMenuTag(MENUTAG_PAGE_SIZE, 0).c_str());
	if (child == nil)
		return false;
	m_width = atoi(child->Attribute(GetMenuTag(MENUTAG_WIDTH, 0).c_str()));
	m_height = atoi(child->Attribute(GetMenuTag(MENUTAG_HEIGHT, 0).c_str()));
	child = root->FirstChildElement(GetMenuTag(MENUTAG_FIRST_ITEM, 0).c_str());
	if (child == nil)
		return false;
	m_firstItem = child->Attribute(GetMenuTag(MENUTAG_VALUE, 0).c_str());

	child = root->FirstChildElement(GetMenuTag(MENUTAG_AB, 0).c_str());
	if (child) {
		int32 value = 0;
		if (child->Attribute(GetMenuTag(MENUTAG_VALUE, 0).c_str()))
			value = atoi(child->Attribute(GetMenuTag(MENUTAG_VALUE, 0).c_str()));
		m_helpBar = value;
	}
	child = root->FirstChildElement(GetMenuTag(MENUTAG_AC, 0).c_str());
	if (child) {
		int32 value = 0;
		if (child->Attribute(GetMenuTag(MENUTAG_VALUE, 0).c_str()))
			value = atoi(child->Attribute(GetMenuTag(MENUTAG_VALUE, 0).c_str()));
		unk_48 = value;
	}

	TiXmlElement *element = root->FirstChildElement(GetMenuTag(MENUTAG_ITEM, 0).c_str());
	while (element) {
		cMenuElement *item = nil;
		child = element->FirstChildElement(GetMenuTag(MENUTAG_ITEM_TYPE, 0).c_str());
		TiXmlNode *type = child->FirstChild();
		if (strcasecmp(type->Value(), "MULTISTATE_MENU_ITEM") == 0)
			item = new cMultiStateMenuItem;
		else if (strcasecmp(type->Value(), "SLIDER_MENU_ITEM") == 0)
			item = new cSliderMenuItem;
		else if (strcasecmp(type->Value(), "IMAGE_MENU_ITEM") == 0)
			item = new cImageMenuItem;
		else if (strcasecmp(type->Value(), "SCROLLING_ITEM") == 0)
			item = new cScrollingMenuItem;
		else if (strcasecmp(type->Value(), "CONTROL_PAD_ITEM") == 0)
			item = new cControlPadMenuItem;
		else if (strcasecmp(type->Value(), "CUSTOM_ITEM") == 0) {
			TiXmlElement *custom = element->FirstChildElement(GetMenuTag(MENUTAG_CUSTOM_TYPE, 0).c_str());
			const char *name = custom->Attribute(GetMenuTag(MENUTAG_VALUE, 0).c_str());
			if (strcasecmp(name, "CUSTOM_ITEM_MAP") == 0)
				item = new cMapMenuItem;
			else if (strcasecmp(name, "CUSTOM_ITEM_TRACKS") == 0)
				item = new cTracksMenuItem;
			else if (strcasecmp(name, "CUSTOM_ITEM_MULTIPLAYER") == 0)
				item = new cMultiplayerMenuItem;
			else if (strcasecmp(name, "CUSTOM_ITEM_SCREENPOS") == 0)
				item = new cScreenPosMenuItem;
			else if (strcasecmp(name, "CUSTOM_ITEM_SAVESLOT1") == 0)
				item = new cSaveSlotMenuItem(1);
			else if (strcasecmp(name, "CUSTOM_ITEM_SAVESLOT2") == 0)
				item = new cSaveSlotMenuItem(2);
			else if (strcasecmp(name, "CUSTOM_ITEM_SAVESLOT3") == 0)
				item = new cSaveSlotMenuItem(3);
			else if (strcasecmp(name, "CUSTOM_ITEM_SAVESLOT4") == 0)
				item = new cSaveSlotMenuItem(4);
			else if (strcasecmp(name, "CUSTOM_ITEM_SAVESLOT5") == 0)
				item = new cSaveSlotMenuItem(5);
			else if (strcasecmp(name, "CUSTOM_ITEM_SAVESLOT6") == 0)
				item = new cSaveSlotMenuItem(6);
			else if (strcasecmp(name, "CUSTOM_ITEM_SAVESLOT7") == 0)
				item = new cSaveSlotMenuItem(7);
			else if (strcasecmp(name, "CUSTOM_ITEM_SAVESLOT8") == 0)
				item = new cSaveSlotMenuItem(8);
			else if (strcasecmp(name, "CUSTOM_ITEM_UPDATE_SAVE") == 0)
				item = new cUpdateSaveMenuItem;
			else if (strcasecmp(name, "CUSTOM_ITEM_UPDATE_LOAD") == 0)
				item = new cUpdateLoadMenuItem;
			else if (strcasecmp(name, "CUSTOM_ITEM_UPDATE_DELETE") == 0)
				item = new cUpdateDeleteMenuItem;
			else if (strcasecmp(name, "CUSTOM_ITEM_RADIO_ICONS") == 0)
				item = new cRadioIconsMenuItem;
		}
		if (item) {
			item->Load(element);
			AddItem(item);
		}
		element = element->NextSiblingElement(GetMenuTag(MENUTAG_ITEM, 0).c_str());
	}
	REPLAY(AddOwnRows(this);)
	return true;
}

void
cMenuPage::LoadTextures()
{
	for (uint32 i = 0; i < m_items.size(); i++)
		m_items[i]->LoadTextures();
}

void
cMenuPage::SetDirection(int32 input)
{
	if (input == TRIGGER_UP_PRESSED || input == TRIGGER_DOWN_PRESSED)
		m_lastDirection = input;
}

void
cMenuPage::Close()
{
	for (uint32 i = 0; i < m_items.size(); i++)
		m_items[i]->Close();
}
