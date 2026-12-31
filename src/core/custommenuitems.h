// The menu items that show something of their own (SCROLLING_ITEM, CONTROL_PAD_ITEM, CUSTOM_ITEM_..). Names of the
// classes and members are ours
#pragma once
#include "menuitem.h"

// SCROLLING_ITEM: the statistics and the last texts of the mission, running over the screen
enum eScrollType { SCROLL_LEFT, SCROLL_RIGHT, SCROLL_UP, SCROLL_DOWN, SCROLL_BY_HAND }; // names ours

class cScrollingMenuItem : public cMenuItem {
public: // size 0x12C ok, vtable 0x48F9A8
	int32 m_scrollType; // 0xDC
	int32 m_source;  // 0xE0, eTextSource
	float m_offset;  // 0xE4
	float m_speed, m_handSpeed; // 0xE8
	int32 m_spacing; // 0xF0, between the lines
	uint32 m_numLines; // 0xF4
	_STL::vector<float> m_places; // 0xF8, for the types that run to the side: where each line begins
	_STL::vector<int32> unk_108; // only cleared
	uint8 m_fontHeight; // 0x118
	_STL::vector<int32> m_wraps; // 0x11C, how many lines more each line needs

	cScrollingMenuItem(); // 0x1568F8
	MENU_CLASS_FROM(cScrollingMenuItem, cMenuItem)
	virtual ~cScrollingMenuItem(); // 0x156990
	virtual void Draw(); // 0x156D00
	virtual void Update(); // 0x156AC0
	virtual void Open(); // 0x156E38
	virtual void Close(); // 0x157FB0
	virtual bool Load(TiXmlElement *element); // 0x156E80
	virtual void DrawFocused() { Draw(); }
	virtual void Next() {}
	virtual void Previous() {}
	virtual void UpdateValue() {}
	void GetPosition(uint16 line, int32 *x, int32 *y, uint16 wraps); // 0x157300
	uint16 *GetLine(uint16 line); // 0x1574E0
	uint16 GetNumLines(); // 0x157628
	float GetLineWidth(uint16 line); // 0x1576B0
	float GetPlace(uint16 line); // 0x157720
	void SetPlaces(); // 0x157798
	void HandlePad(); // 0x157988
	void CountWraps(); // 0x157C28
};

// A picture and a text of the item below, names ours
struct sPadPicture // size 0x28 ok
{
	uint8 config; // for which control mode
	int32 x, y, width, height;
	RslTexture *texture; // 0x14
	_STL::string textureName; // 0x18
	sPadPicture &operator=(const sPadPicture &other); // 0x42DC00
};
struct sPadText // size 0x18 ok
{
	uint8 config;
	int32 x, y;
	char key[8];
	int32 justify; // 0x14, 0 left, 1 centre, 2 right
};
namespace _STL {
template<> struct __type_traits<sPadPicture> {
	typedef __false_type is_trivial;
};
template<> struct __type_traits<sPadText> {
	typedef __false_type is_trivial;
};
}

// CONTROL_PAD_ITEM: a picture of the pad with the meaning of the buttons
class cControlPadMenuItem : public cMenuItem {
public: // size 0x14C ok, vtable 0x491F68
	_STL::string m_dictionary, m_textureName; // 0xDC
	RslTexture *m_texture; // 0xFC, the pad
	_STL::vector<sPadPicture> m_pictures; // 0x100
	sPadPicture m_mark; // 0x110, read but not drawn
	_STL::vector<sPadText> m_texts; // 0x138
	uint8 m_numConfigs; // 0x148
	uint8 m_config;  // 0x149

	cControlPadMenuItem(); // 0x42DB68
	MENU_CLASS_FROM(cControlPadMenuItem, cMenuItem)
	virtual ~cControlPadMenuItem(); // 0x42DE70
	virtual void Draw(); // 0x42E238
	virtual void DrawFocused() { Draw(); }
	virtual void Update() {}
	virtual void Open() {}
	virtual bool Load(TiXmlElement *element); // 0x42E8A8
	virtual void LoadTextures(); // 0x42FFF0
	virtual void Next(); // 0x42E720
	virtual void Previous(); // 0x42E760
	virtual void UpdateValue(); // 0x42E790
};

// CUSTOM_ITEM_MAP
class cMapMenuItem : public cMenuItem {
public: // size 0x114 ok, vtable 0x4905E8
	uint8 m_optionRow; // of the box with the options, 0: spots, 1: empires
	CSprite2d m_sprite; // 0xE0
	float m_centreX, m_centreY; // 0xE4, of the map, on the screen
	uint32 m_zoomTime; // 0xEC
	float m_mapSize; // 0xF0
	float m_cursorX, m_cursorY; // 0xF4, from the middle of the item
	float m_cursorSpeed; // 0xFC
	float m_zoomSpeed; // 0x100
	float m_minSize, m_maxSize; // 0x104
	bool m_bPlaySound; // 0x10C, at the next movement
	uint8 m_bZoomInitialised; // 0x110
	uint8 m_bWaitForCross; // 0x111, the cross button that opened the page is still pressed

	cMapMenuItem(); // 0x26B678
	MENU_CLASS_FROM(cMapMenuItem, cMenuItem)
	virtual ~cMapMenuItem(); // 0x26B818
	virtual void Draw(); // 0x26B880
	virtual void Update(); // 0x26B998
	virtual void Open(); // 0x26B9C8
	virtual bool Load(TiXmlElement *element); // 0x26BA40
	virtual void LoadTextures(); // 0x26E948
	virtual void DrawFocused(); // 0x26B8A0
	virtual void Next() {}
	virtual void Previous() {}
	virtual void UpdateValue() {}

	void UpdateHelpBar(); // 26b8c0, names of these ours
	void DrawMap();  // 26ba60
	void Move();  // 26be00
	float GetZoomStep(float t); // 26dcb8
	void unk_26DCE8(); // empty
	void DrawCross(); // 26dcf0
	void DrawLegend(); // 26de08, and the name of the zone
	void DrawOptions(); // 26e488
};

struct sTrackLine // name ours: a line of the list of tracks
{
	int32 track; // number in cUserTracks::m_songs
	float y;
	int32 unk_8;
	float unk_C;
	int32 unk_10;
};
namespace _STL {
template<> struct __type_traits<sTrackLine> {
	typedef __false_type is_trivial;
};
}

// CUSTOM_ITEM_TRACKS: tracks of the user, left over from the PSP
class cTracksMenuItem : public cMenuItem {
public: // size 0x134 ok, vtable 0x491FB0
	int32 m_listY, m_listX, m_listWidth, m_listHeight; // 0xDC, of the item
	int32 m_lineHeight; // 0xEC
	_STL::vector<sTrackLine> m_lines; // 0xF0
	int32 m_selected; // 0x100
	float unk_104;
	CRGBA unk_108, unk_10C, unk_110, unk_114;
	float m_scale;  // 0x118
	bool m_bOrderChanged; // 0x11C
	int32 unk_120;
	int32 m_radioMode; // 0x124, the last value of the setting
	bool m_bEditing; // 0x128, the buttons go to the list
	bool m_bRadioStarted; // 0x12C
	int32 m_restartDelay; // 0x130, frames until the radio is started again
	static cTracksMenuItem *ms_instance; // 48a9cc

	cTracksMenuItem(); // 0x43F988
	MENU_CLASS_FROM(cTracksMenuItem, cMenuItem)
	virtual ~cTracksMenuItem(); // 0x43FB88
	virtual void Draw(); // 0x43FC50
	virtual void Update(); // 0x43FCE0
	virtual bool Load(TiXmlElement *element); // 0x43FE58
	virtual void DrawFocused(); // 0x43FCB8
	virtual void Next() {}
	virtual void Previous() {}
	virtual void UpdateValue() {}
	virtual void Open() {}
	virtual void HandleInput(int32 input); // 0x440C80
	void unk_43FEB0(); // empty
	float GetScrollOffset(); // 43feb8, names of these ours
	void Scroll();  // 43ff50
	void DrawLines(); // 440090, empty
	void FillLines(); // 4400a0
	void ScrollUp(int32 distance); // 440420
	void ScrollDown(int32 distance); // 4404e8
	void SetFont();  // 4405b0
	void MoveLine(); // 4405d8
	void unk_440AB8(); // empty
	void unk_440AC0(); // empty
	void StoreOrder(bool changed); // 440ac8
	void PlayLine(bool play); // 440af8
	void UpdateRadioMode(); // 440b60
	void UpdateEditing(); // 440d20
	void StopRadio(); // 440dd0
	void RestartRadio(); // 440e08
};

// CUSTOM_ITEM_MULTIPLAYER: left over from the PSP, the functions of cMultiplayer are empty
class cMultiplayerMenuItem : public cMenuItem {
public: // size 0xDC ok, vtable 0x491F00
	cMultiplayerMenuItem(); // 0x42D508
	MENU_CLASS_FROM(cMultiplayerMenuItem, cMenuItem)
	virtual ~cMultiplayerMenuItem(); // 0x42D568
	virtual void Draw(); // 0x42D590
	virtual void Update(); // 0x42D610
	virtual bool Load(TiXmlElement *element); // 0x42D650
	virtual void DrawFocused(); // 0x42D5D0
	virtual void Next() {}
	virtual void Previous() {}
	virtual void Open() {}
	virtual void UpdateValue() {}
};

// CUSTOM_ITEM_SCREENPOS: moves the picture on the television
class cScreenPosMenuItem : public cMenuItem {
public: // size 0xFC ok, vtable 0x4905A0
	CSprite2d m_sprite; // 0xDC
	float m_offsetX, m_offsetY; // 0xE0
	float unk_E8, unk_EC, unk_F0;
	float m_speed; // 0xF4
	uint8 unk_F8;

	cScreenPosMenuItem(); // 0x262F78
	MENU_CLASS_FROM(cScreenPosMenuItem, cMenuItem)
	virtual ~cScreenPosMenuItem(); // 0x262FE8
	virtual void Draw(); // 0x263038
	virtual void Update(); // 0x2630A8
	virtual bool Load(TiXmlElement *element); // 0x2630E0
	virtual void DrawFocused(); // 0x263070
	virtual void Next() {}
	virtual void Previous() {}
	virtual void UpdateValue() {}
	virtual void Open() {}
	void DrawBorder(); // 0x263100
	void Move(); // 0x263220
};

// CUSTOM_ITEM_SAVESLOT1 to 8
class cSaveSlotMenuItem : public cMenuItem {
public: // size 0xE0 ok, vtable 0x48F4B0
	uint8 m_slot; // 0xDC, from 1, 255: none

	cSaveSlotMenuItem(); // 0x1073F8
	cSaveSlotMenuItem(int32 slot); // 0x107438
	MENU_CLASS_FROM(cSaveSlotMenuItem, cMenuItem)
	virtual ~cSaveSlotMenuItem(); // 0x107480
	virtual void Draw(); // 0x1077D8
	virtual void Update(); // 0x107500
	virtual bool Load(TiXmlElement *element); // 0x1079E0
	virtual void DrawFocused(); // 0x107810
	virtual void Next() {}
	virtual void Previous() {}
	virtual void Open() {}
	virtual void UpdateValue() {}
	void SetSlotTextState(); // 0x107720
	void DrawSlot(); // 0x107880
};

// CUSTOM_ITEM_UPDATE_SAVE, _LOAD, _DELETE: do the work after the page with "saving", "loading" is shown
class cUpdateSaveMenuItem : public cSaveSlotMenuItem {
public: // size 0xE0 ok, vtable 0x48F468
	cUpdateSaveMenuItem(); // 0x107A00
	MENU_CLASS_FROM(cUpdateSaveMenuItem, cSaveSlotMenuItem)
	virtual ~cUpdateSaveMenuItem(); // 0x107A38
	virtual void Update(); // 0x107B20
	void Save(); // 0x108128
	void Format(); // 0x108338
};
class cUpdateLoadMenuItem : public cSaveSlotMenuItem {
public: // size 0xE0 ok, vtable 0x48F420
	cUpdateLoadMenuItem(); // 0x107A60
	MENU_CLASS_FROM(cUpdateLoadMenuItem, cSaveSlotMenuItem)
	virtual ~cUpdateLoadMenuItem(); // 0x107A98
	virtual void Update(); // 0x108868
};
class cUpdateDeleteMenuItem : public cSaveSlotMenuItem {
public: // size 0xE0 ok, vtable 0x48F3D8
	cUpdateDeleteMenuItem(); // 0x107AC0
	MENU_CLASS_FROM(cUpdateDeleteMenuItem, cSaveSlotMenuItem)
	virtual ~cUpdateDeleteMenuItem(); // 0x107AF8
	virtual void Update(); // 0x108A40
};

// CUSTOM_ITEM_RADIO_ICONS
class cRadioIconsMenuItem : public cMenuItem {
public: // size 0x194 ok, vtable 0x48FDC8
	enum { NUM_ICONS = 9 };
	RslTexture *m_icons[NUM_ICONS]; // 0xDC
	_STL::string m_names[NUM_ICONS]; // 0x100
	const char *m_dictionary; // 0x190

	cRadioIconsMenuItem(); // 0x1A8268
	MENU_CLASS_FROM(cRadioIconsMenuItem, cMenuItem)
	virtual ~cRadioIconsMenuItem(); // 0x1A9590
	virtual void Draw(); // 0x1A9660
	virtual void Update(); // 0x1A9808
	virtual bool Load(TiXmlElement *element); // 0x1A9858
	virtual void LoadTextures(); // 0x1A9878
	virtual void DrawFocused(); // 0x1A97E8
	virtual void Next() {}
	virtual void Previous() {}
	virtual void Open() {}
	virtual void UpdateValue() {}
};
