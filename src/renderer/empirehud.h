// What is drawn on the screen for the empire business (messages about attacks and so on)
#pragma once
#include "singleton.h"
#include "basestring.h"
#include "rgba.h"
#include "fontface.h"
#include "stl.h"
class cEmpireHud : public base::cSingleton<cEmpireHud> {
public: // 0x48F370, size 0x2C
	struct sText { // 0x4C
		base::cStringT<char> m_text; // the key of the text, or the name of the texture
		int32 m_id;  // 0x8
		int32 m_x, m_y;  // 0xC, in the panel
		uint32 m_justify; // 0x14
		int32 m_fontStyle; // 0x18
		float m_scale;  // 0x1C
		cColour m_colour; // 0x20
		int8 m_box;  // 0x24, what is behind the text: 1 a box as wide as the text, 2 one as wide as the panel
		cColour m_boxColour; // 0x25
		int8 m_numNumbers; // 0x29
		bool m_bSprite;  // 0x2C
		int16 m_width, m_height; // 0x30, of the sprite
		int32 m_numbers[6]; // 0x34
		sText()
			: m_id(0), m_x(0), m_y(0), m_justify(0), m_fontStyle(1), m_scale(1.0f), m_colour(255, 255, 255, 255),
			  m_box(0), m_boxColour(255, 0, 0, 64), m_bSprite(false), m_width(0), m_height(0)
		{
		}
	};
	struct sPanel { // 0x30
		bool m_bVisible;
		int32 m_x, m_y, m_width, m_height; // 0x4
		int32 unk_14;
		cColour m_colour1, m_colour2; // 0x18 background, 0x1C outline
		_STL::vector<sText> m_texts; // 0x20
		sPanel()
			: m_bVisible(false), m_x(0), m_y(0), m_width(0), m_height(0), unk_14(0), m_colour1(127, 127, 127, 127),
			  m_colour2(0, 0, 0, 255)
		{
		}
	};
	struct sTextRef {
		sText *text;
		int32 panel;
		sTextRef() : text(nil), panel(0) {}
	};
	_STL::vector<sPanel *> m_panels; // 0xC, 10
	int32 m_nextId;  // 0x1C
	float m_scaleX, m_scaleY; // 0x20, only for the scissor
	int32 m_unloadTimer; // 0x28, frames until the textures go

	void Process();  // 0x104BB0
	void DrawPanel(sPanel *panel); // 0x104BD0
	void DrawTextBox(sPanel *panel, sText *text); // 0x104D70
	void DrawText(sPanel *panel, sText *text); // 0x104F88
	void InsertNumbers(uint16 *str, uint16 *out, sText *text); // 0x1050A0
	sTextRef FindText(int32 id); // 0x106168
	void DrawBox(const cTextRect &rect, int32 border, const cColour &colour); // 0x1065D0
	void DrawSprite(sPanel *panel, sText *text); // 0x106658
	void UpdateUnloading(); // 0x1068B0
	cEmpireHud();
	void Clear(); // 0x104988
	void Draw(); // 0x104AF8, name ours
	// panels with texts and sprites that the scripts put on the screen; names ours
	void SetPanelPosition(int32 panel, int32 x, int32 y); // 0x105118
	void SetPanelSize(int32 panel, int32 w, int32 h); // 0x105170
	void SetPanelColour1(int32 panel, cColour colour); // 0x1051C8
	void SetPanelColour2(int32 panel, cColour colour); // 0x105228
	void SetPanelVisible(int32 panel, bool bVisible); // 0x105288
	// 0x1052D8, bSprite: the text is the name of a texture; returns the number of the text
	int32 AddText(int32 panel, const base::cStringT<char> &text, int32 x, int32 y, bool bSprite, int32 w, int32 h);
	// 0x1059B0
	int32 AddTextWithNumbers(int32 panel, const base::cStringT<char> &text, int32 x, int32 y, int32 number, int32 a,
		int32 b, int32 c, int32 d, int32 e, int32 f);
	void ClearPanel(int32 panel); // 0x1060A0
	void SetTextColour(int32 text, cColour colour); // 0x106250
	void SetTextScale(int32 text, float scale); // 0x106298
	void SetFontStyle(int32 text, int32 value); // 0x1062D0, sets m_fontStyle
	void SetJustify(int32 text, int32 value); // 0x106310, sets m_justify
	void SetTextPosition(int32 text, int32 x, int32 y); // 0x106350
	void RemoveText(int32 text); // 0x1063A0
	void SetTextShadow(int32 text, int8 size, cColour colour); // 0x106570
	void SetSpriteSize(int32 text, int32 w, int32 h); // 0x106768
	void LoadTextures(); // 0x1067B8, loads the textures
	void UnloadTextures(); // 0x106908, the textures go in 5 frames
};
namespace _STL {
template<> struct __type_traits<cEmpireHud::sText> {
	typedef __false_type is_trivial;
};
}
