// The menu of VCS: pages with items (class names from the menu file: MULTISTATE_MENU_ITEM, SLIDER_MENU_ITEM ...).
// It replaces CMenuManager of Liberty City Stories. Names ours unless they stand in the strings of the game
#pragma once
#include "types.h"

#include "menupage.h"
#include "volatileram.h"

class cPagePtr { // auto_ptr
	cMenuPage *m_page;
public:
	cPagePtr(cMenuPage *page = nil) : m_page(page) {}
	~cPagePtr() { delete m_page; }
	cMenuPage *operator->() { return m_page; }
	cMenuPage *Get() { return m_page; }
	void Release() { m_page = nil; }
	void Reset(cMenuPage *page = nil)
	{
		if (page != m_page && m_page)
			delete m_page;
		m_page = page;
	}
};

class cMenu {
public: // size 0x8C, the only object is at 0x729480
	enum { DRAW_NORMAL, DRAW_BLACK, DRAW_NOTHING, DRAW_ONLY_PAGE }; // m_nDrawState

	cPagePtr m_pMaster; // 0x00, the bar with the names of the pages
	_STL::vector<cMenuPage *> m_pages; // 0x04
	_STL::vector<cMenuPage *> m_helpBars; // 0x14, what the buttons do; the second half is for wide screens
	int8 m_nPage;  // 0x24, the page that is shown, -1: none
	int8 m_nHelpBar; // 0x25
	bool m_bTabsHaveFocus; // 0x28
	bool m_bTabsHadFocus; // 0x2C, written by FocusPage
	bool m_bControllerMessage; // 0x30: CPad::Update asks for the message that no controller is there
	uint32 m_nMessageTime; // 0x34, how long "done" is shown after formatting or deleting
	uint8 unk_38[4];
	bool m_bDisabled; // 0x3C
	bool m_bActive;  // 0x40
	bool m_bCompressedTexturesLoaded; // 0x44
	bool m_bTexturesLoaded; // 0x48, the pages too
	int32 m_nDrawState; // 0x4C
	bool m_bCloseWanted; // 0x50
	int32 unk_54;
	bool m_bLoadWanted; // 0x58, DoFade: the brightness counts although the menu is there; Update closes the menu then
	bool m_bWaitsForSplashScreen; // 0x5C, the draw state has to be set when the splash screen is loaded
	bool m_bSwitchWanted; // 0x60
	const char *m_openPage; // 0x64, the page to begin with when the menu is opened
	bool m_bInputBlocked;
	void *m_compressedTextures; // 0x6C
	bool m_bPausedTimer; // 0x70
	uint8 unk_74[4];
	int32 m_nErrorMessage; // 0x78
	int32 m_nMusicMode; // 0x7C, for the time after the menu
	int32 m_nRadioStation; // 0x80, before the menu
	uint8 m_bRadioChanged; // 0x84, the radio station was changed in the menu
	int32 m_nEffectsVolume; // 0x88, before the menu

	cMenu();
	~cMenu(); // 0x3B4958
	static cMenu *Instance();
	void SuspendHandler(eVolatileCallbackState state); // 0x3B4A48
	void SwitchOn(bool sound); // 0x3B4B30
	void SwitchOff(); // 0x3B4E00
	void UnloadPages(); // 0x3B4EB0
	void EndPause(); // 0x3B4FD8
	bool IsActive(); // 0x3B5130
	void Process(); // 0x3B5138
	void HandleInput(); // 0x3B5380
	void Draw();  // 0x3B53F8
	bool GetInput(int32 *input); // 0x3B5758
	cMenuPage *GetHelpBar(int32 n); // 0x3B58D8
	cMenuPage *FindPage(const char *name); // 0x3B5960
	cMenuPage *FindPageForScreen(const char *name, uint32 *index); // 0x3B5A48
	cMenuPage *GetPageWithFocus(); // 0x3B5BA8
	void OpenPage(const char *name); // 0x3B5BD8
	void FocusTabs(); // 0x3B6218
	void FocusPage(); // 0x3B6250
	bool TabsHaveFocus();
	bool AddPage(const char *file); // 0x3B62F0
	bool AddPage(const char *folder, const char *file); // 0x3B6488
	bool AddHelpBar(const char *file); // 0x3B6628
	bool LoadCompressedTextures(); // 0x3B67C0
	void UnloadCompressedTextures(bool unk); // 0x3B6890
	void SetCompressedTextures(void *textures); // 0x3B68F8
	bool IsDisabled(); // 0x3B6900, name ours, member 0x3C
	void SetDisabled(bool on); // 0x3B6908, name ours
	void SetDrawState(int32 state); // 0x3B6910
	void DrawLoadingText(const char *text, bool black); // 0x3B6918, tables: CMenuManager::DrawLoadingText
	int32 unk_3B6B18();
	void unk_3B6B20(int32 value); // member 0x54; the tables call it CStreaming::RequestBigBuildings
	void SetInputBlocked(bool on); // member 0x68
	void LoadPageTextures(); // 0x3B6B38
	void SetErrorMessage(int32 message); // 0x3B6C20
	void AddSelectAction(int32 type, const _STL::string &target, const _STL::string &value); // 0x3B6C28
	void AddBackAction(int32 type, const _STL::string &target, const _STL::string &value); // 0x3B6D38
	void ShowErrorPage(int32 message, bool restart); // 0x3B6E48
	void ProcessRequests(); // 0x3B7428
	void LoadTextures(); // 0x3B74D0
	void SplashScreenLoaded(); // 0x3B7860, name ours, after the splash screen was loaded
	void SetHelpBar(int32 bar); // 0x3B7898
	void OpenPages(); // 0x3B78B0
	void ChangeLanguage(); // 0x3B7938
	void ShowPage(const char *name); // 0x3B7AA8
	void OpenOnlyPage(const char *name); // 0x3B7BA8
	void CheckMemoryCard(bool noPad); // 0x3B7C80, name after LCS: the screens before the game starts
	void DrawPage(const char *name); // 0x3B8248
	void LoadLanguageTextures(); // 0x3B8320
	void UnloadLanguageTextures(); // 0x3B83D8
	bool SaveSlot(int32 slot); // 0x3B8450
	bool FormatCard(); // 0x3B84A0
	bool LoadGame(uint8 slot); // 0x3B84F0
	bool DeleteSlot(int32 slot); // 0x3B8568
	// 0x3B85A0, name ours, sets the help bar again after a change of the page or of the widescreen setting
	void ShowHelpBarOfPage();
	bool ShowHelpBarOfTabs(); // 0x3B85D8, name ours
	bool ShowHelpBarOf(cMenuPage *page); // 0x3B85F8
	bool SetPageChoice(const char *page, const char *item, uint8 choice); // 0x3B8698
	uint8 GetPageChoice(const char *page, const char *item); // 0x3B89C8
};
inline cMenu *
cMenu::Instance()
{
	static cMenu instance;
	return &instance;
}
extern bool gbOpenSaveMenu; // 0x48A65C, name ours
extern const char *gErrorMessages[]; // 0x489F38, name ours: SVRLOST, MP_SUS .. MEMCRDF
