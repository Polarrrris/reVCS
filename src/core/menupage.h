// A page of the menu: the items of one XML file
#pragma once
#include "menuitem.h"
class cMenuPage {
public: // size 0x4C ok
	_STL::string m_name; // 0x00
	int32 m_width, m_height; // 0x10
	bool m_bButtonDown; // 0x18, a button has to be released before the next one counts
	_STL::string m_firstItem; // 0x1C, gets the focus when the page is opened
	_STL::vector<cMenuElement *> m_items; // 0x2C
	cMenuItem *m_focus; // 0x3C
	int32 m_lastDirection; // 0x40, TRIGGER_UP_PRESSED or TRIGGER_DOWN_PRESSED
	int32 m_helpBar; // 0x44
	int32 unk_48;

	cMenuPage(const char *file); // 0x3CD978
	cMenuPage(const char *folder, const char *file); // 0x3CDAE0
	~cMenuPage();
	void Update();
	void Open();
	void Draw();
	void HandleInput();
	bool SetChoice(const char *item, uint8 choice);
	cMenuElement *FindItem(const _STL::string &name);
	bool SetFocus(const _STL::string &name);
	void UpdateValues();
	void Reset();
	void SetFocusItem(_STL::string name);
	void AddItem(cMenuElement *item);
	bool Load(const char *file); // 0x3CE550
	void LoadTextures();
	void SetDirection(int32 input);
	void Close();
};
