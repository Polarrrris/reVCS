// The items of the menu pages. The pages are XML files (RUNDATA/FrontEnd/*.psp), read with TinyXML; an item has a name,
// a place, a text and for each button a list of actions.
// The names of the files are in the game (MULTISTATE_MENU_ITEM, SLIDER_MENU_ITEM ...), the names of classes and members
// are ours
#pragma once
#include "types.h"
#include "stlstring.h"
#include "sprite2d.h"
#include "menunames.h"
class TiXmlElement;
#include "rsl.h"

enum eTrigger // order of cMenuItem::m_actions
{
	TRIGGER_LEFT_PRESSED,
	TRIGGER_RIGHT_PRESSED,
	TRIGGER_UP_PRESSED,
	TRIGGER_DOWN_PRESSED,
	TRIGGER_OK_PRESSED,
	TRIGGER_CANCEL_PRESSED,
	TRIGGER_ON_HIGHLIGHT, // not a button: the item got the focus
	NUM_TRIGGERS,
	TRIGGER_NONE = 7
};

enum eAction {
	ACTION_HIGHLIGHT_ELEMENT_BY_NAME,
	ACTION_NEXT_MENU_STATE,
	ACTION_PREV_MENU_STATE,
	ACTION_SET_ACTIVE_PAGE,
	ACTION_CLEAR_ACTIVE_PAGE,
	ACTION_FOCUS_TO_ACTIVE_PAGE,
	ACTION_FOCUS_TO_MASTER_PAGE,
	ACTION_RESET_SCROLLING_TEXT,
	ACTION_LOAD_GAME,
	ACTION_NEW_GAME,
	ACTION_DELETE_GAME,
	ACTION_REFRESH_PAGE,
	ACTION_UNLOAD_MULTIPLAYER_MODULES,
	ACTION_SET_NAMED_ELEMENT_VISIBLE,
	ACTION_RETURN_TO_GAME,
	ACTION_SAVE_GAME,
	ACTION_LOAD_GAME_CONFIRM_YES,
	ACTION_LOAD_GAME_CONFIRM_NO,
	ACTION_MEM_CARD_PROCEED,
	ACTION_MEM_CARD_RECHECK,
	ACTION_SET_ACTIVE_PAGE_IF_SLOT_VALID,
	ACTION_PRE_LOAD_SLOT_CHECK,
	ACTION_PRE_DELETE_SLOT_CHECK,
	ACTION_PRE_SAVE_SLOT_CHECK,
	ACTION_SET_BUTTON_CONFIG,
	ACTION_RESET_GAME_OPTIONS,
	ACTION_VIBRATE_PAD,
	NUM_ACTIONS
};

class cMenuAction {
public: // size 0x28 ok
	int32 m_type; // 0x00, eAction
	_STL::string m_target; // 0x04, name of an item or a page
	_STL::string m_value; // 0x14
	// 0x24 vtable

	cMenuAction(int32 type, const _STL::string &target, const _STL::string &value);
	virtual ~cMenuAction();
	bool Execute();
	float ToFloat(const _STL::string &s);
	bool HighlightElementByName();
	bool NextMenuState();
	bool PrevMenuState();
	bool SetActivePage();
	bool ClearActivePage();
	bool FocusToActivePage();
	bool FocusToMasterPage();
	bool ResetScrollingText();
	bool LoadGame();
	bool NewGame();
	bool DeleteGame();
	bool RefreshPage();
	bool UnloadMultiplayerModules();
	bool SetNamedElementVisible();
	bool ReturnToGame();
	bool SaveGame();
	bool LoadGameConfirmYes();
	bool LoadGameConfirmNo();
	bool MemCardProceed();
	bool MemCardRecheck();
	bool SetActivePageIfSlotValid();
	bool PreLoadSlotCheck();
	bool PreDeleteSlotCheck();
	bool PreSaveSlotCheck();
	bool SetButtonConfig();
	bool ResetGameOptions();
	bool VibratePad();
};

// The class of an item is asked for at run time: the address of a function of the class stands for it
#define MENU_CLASS(name) \
	static const void *ClassId() { return (const void *)&name::ClassId; } \
	virtual const void *GetClassId() { return (const void *)&name::ClassId; }
#define MENU_CLASS_FROM(name, base) \
	MENU_CLASS(name) \
	virtual bool IsA(const void *id) { return id == (const void *)&name::ClassId || base::IsA(id); }

class cMenuElement {
public: // size 0x2C ok, vtable 0x490630
	_STL::string m_name; // 0x00
	int32 m_x, m_y, m_width, m_height; // 0x10
	float m_scale; // 0x20
	bool m_bVisible; // 0x24
	// 0x28 vtable

	cMenuElement();
	int32 GetX() { return m_x; }
	int32 GetY() { return m_y; }
	int32 GetWidth() { return m_width; }
	int32 GetHeight() { return m_height; }

	MENU_CLASS(cMenuElement)
	virtual bool IsA(const void *id) { return id == (const void *)&cMenuElement::ClassId; }
	virtual ~cMenuElement();
	virtual void Draw() = 0;
	virtual void Update() = 0;
	virtual void Open() = 0; // the page is shown now
	virtual void Close() {} // 0x478d08
	virtual bool Load(TiXmlElement *element); // 0x279BA0
	virtual void LoadTextures() {} // 0x478d10
};

#ifdef LCS_LIBRW
struct sPs2Look { // PcPages.cpp: the place in the files of the game while the menu has the PC style
	bool kept = false;
	int32 x, y, width, height, justify;
	uint16 font;
	float fontScale;
	CRGBA colour, focusColour;
	int32 labelWidth = 0; // 0: the label stands beside the item, as in the files
};
#endif

class cMenuItem : public cMenuElement {
public: // size 0xDC ok, vtable 0x491EB8
	int32 m_option; // 0x2C, a number for cPreferences::Get and Set, 0: none
	int32 m_optionType; // 0x30, 0: the value is a number, 1: a text
	bool m_bLabel; // 0x34
	_STL::string m_label; // 0x38, key of the text next to the item
	int32 m_labelX, m_labelY; // 0x48, from the place of the item
	CRGBA m_colour; // 0x50
	CRGBA m_focusColour; // 0x54
	float m_fontScaleX; // 0x58
	float m_fontScale; // 0x5C
	int32 m_justify; // 0x60, 0 left, 1 centre, 2 right
	int32 m_justifyVertical; // 0x64
	uint16 m_font; // 0x68
	_STL::vector<cMenuAction *> m_actions[NUM_TRIGGERS]; // 0x6C
	PC_ONLY(sPs2Look m_ps2;)

	cMenuItem();
	MENU_CLASS_FROM(cMenuItem, cMenuElement)
	virtual ~cMenuItem();
	virtual void Draw();
	virtual bool Load(TiXmlElement *element); // 0x410AB0
	virtual void DrawFocused();
	virtual void Next() = 0;
	virtual void Previous() = 0;
	virtual void UpdateValue() = 0; // takes the value of the preferences
	virtual void HandleInput(int32 input);

	bool AddAction(int32 input, int32 type, const _STL::string &target, const _STL::string &value);
	void ClearActions(int32 input);
	bool HasFocus();
	void SetValue(int32 value);
	int32 GetValue(_STL::string *text);
	void SetTextState();
	void DrawLabel();
	CRGBA GetColour() { return m_colour; }
	CRGBA GetFocusColour() { return m_focusColour; }
};

template<class T> inline T *
MenuCast(cMenuElement *p)
{
	return p && p->IsA((const void *)&T::ClassId) ? (T *)p : nil;
}

// A choice between several texts, "< on >"
class cMultiStateMenuItem : public cMenuItem {
public: // vtable 0x490A58
	_STL::vector<_STL::string> m_choices; // 0xDC, keys of the texts
	uint8 m_numChoices; // 0xEC
	uint8 m_choice; // 0xED
	uint8 m_lastChoice; // 0xEE

	cMultiStateMenuItem(); // 0x2F0768
	MENU_CLASS_FROM(cMultiStateMenuItem, cMenuItem)
	virtual ~cMultiStateMenuItem();
	virtual void Draw();
	virtual void Update() {}
	virtual void Open() {}
	virtual bool Load(TiXmlElement *element); // 0x2F0FB8
	virtual void DrawFocused();
	virtual void Next();
	virtual void Previous();
	virtual void UpdateValue();
	void DrawChoice();
	bool SetChoice(uint32 n, const _STL::string &text);
	void SelectChoice(uint8 n) { m_choice = n; } // name ours
	void SkipUnavailable();
};

class cSliderMenuItem : public cMenuItem {
public: // vtable 0x490680
	float m_position; // 0xDC, 0 to 1
	int32 m_min, m_max; // 0xE0
	uint8 m_numSteps; // 0xE8

	cSliderMenuItem(); // 0x2AB508
	MENU_CLASS_FROM(cSliderMenuItem, cMenuItem)
	virtual ~cSliderMenuItem();
	virtual void Draw();
	virtual void Update() {}
	virtual void Open() {}
	virtual bool Load(TiXmlElement *element);
	virtual void DrawFocused();
	virtual void Next();
	virtual void Previous();
	virtual void UpdateValue();
	int32 DrawBar(float x, float y, float position);
	void DrawBox(float x, float y, float width, float height, bool filled);
};

class cImageMenuItem : public cMenuItem {
public: // vtable 0x48FE10
	RslTexture *m_image; // 0xDC
	_STL::string m_dictionary; // 0xE0
	_STL::string m_texture; // 0xF0

	cImageMenuItem(); // 0x1AAD80
	MENU_CLASS_FROM(cImageMenuItem, cMenuItem)
	virtual ~cImageMenuItem();
	virtual void Draw();
	virtual void Update() {}
	virtual void Open() {}
	virtual bool Load(TiXmlElement *element); // 0x1AB018
	virtual void LoadTextures(); // 0x1AB578
	virtual void DrawFocused();
	virtual void Next();
	virtual void Previous();
	virtual void UpdateValue();
};

// The slots for saved games (CUSTOM_ITEM_SAVESLOT1 ...); names ours
extern uint8 gSelectedSlot; // 0x4818AC
enum { CARDSTATE_OK, CARDSTATE_UNFORMATTED, CARDSTATE_NONE };
extern int32 gCardState; // 0x4818B4, result of CheckCardState
void CheckCardState(); // 0x1074A8
bool OpenSavePage(); // 0x108678: the page that comes next on the way to saving
bool IsCardWorkWaiting(); // 0x108640: something is to be written when the page with "saving" was drawn
