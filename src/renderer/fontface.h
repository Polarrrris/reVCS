// The new font code of VCS: one object for each font, drawn glyph by glyph. All names ours
#pragma once
#include "types.h"
#include "vector.h"
#include "rgba.h"
#include "volatilestate.h"

// A colour without the alignment and the written-out copy of CRGBA. A template: its functions are not inlined
template<class T> class cColourT {
public:
	T r, g, b, a;
	cColourT() {}
	cColourT(const cColourT &c)
	{
		r = c.r;
		g = c.g;
		b = c.b;
		a = c.a;
	}
	cColourT(T red, T green, T blue, T alpha) { Set(red, green, blue, alpha); }
	cColourT(uint32 rgba)
	{
		r = rgba >> 24;
		g = rgba >> 16;
		b = rgba >> 8;
		a = rgba;
	}
	void Set(T red, T green, T blue, T alpha); // 0x470e40
};
template<class T> void
cColourT<T>::Set(T red, T green, T blue, T alpha)
{
	r = red;
	g = green;
	b = blue;
	a = alpha;
}
typedef cColourT<uint8> cColour;

struct cTextPoint {
	int32 unk_0;
	float x, y;
	cTextPoint(float x_, float y_) : x(x_), y(y_) {}
};

class cTextRect {
public: // members as in CRect, but the arguments in the order left, top, right, bottom
	float left;
	float bottom;
	float right;
	float top;
	cTextRect(); // 0x17A7E8: empty, every rectangle joined with it stays as it is
	cTextRect(float l, float t, float r, float b); // 0x17a818
	bool IsPointInside(const cTextPoint &p) const
	{
		if (p.x < left || p.x > right || p.y < top || p.y > bottom)
			return false;
		return true;
	}
};

struct sFontGlyph { // 0xE
	int16 left, width, right; // what goes before, in and behind the glyph
	uint16 height;
	uint16 character;
	uint16 u, v; // in texels

	void SetWidth(int16 w); // 0x17c328
	int32 GetLeft() const { return left; }
	int32 GetWidth() const { return width; }
	int32 GetRight() const { return right; }
	uint32 GetHeight() const { return height; }
	uint32 GetU() const { return u; }
	uint32 GetV() const { return v; }
	int32 GetFullWidth() const { return left + width + right; }
};

class cFontMetrics {
public:
	uint16 m_numGlyphs, m_numButtons;
	uint16 m_fixedWidth, m_height;
	sFontGlyph *m_glyphs, *m_buttons;
	int8 m_encoding; // 0x10, 2: only capital letters

	uint16 GetNumGlyphs();
	uint16 GetNumButtons();
	uint16 GetFixedWidth();
	uint16 GetHeight();
	sFontGlyph *FindGlyph(uint16 character);
	sFontGlyph *FindButton(uint16 button);
	void ReplaceUnknownCharacters(uint16 *str); // 0x3e5ee8
	void SetEncoding(int8 encoding);
	int8 GetEncoding();
	void ToUpperCase(uint16 *character); // 0x3e5f68
};

enum { // how a text is placed in its rectangle
	TEXT_LEFT = 1,
	TEXT_CENTRE = 2,
	TEXT_RIGHT = 4,
	TEXT_TOP = 8,
	TEXT_MIDDLE = 0x10,
	TEXT_BOTTOM = 0x20
};

class cFontFace {
public: // 0x50
	cFontMetrics m_metrics;
	int32 m_texList; // 0x14
	int16 m_textureWidth, m_textureHeight; // 0x18
	cColour m_colour; // 0x1C
	float m_scale;  // 0x20
	bool m_bProportional; // 0x24
	uint32 m_justify; // 0x28
	char m_textureName[16]; // 0x2C
	bool m_bOutline; // 0x3C
	cColour m_outlineColour; // 0x40
	bool m_bBackground; // 0x44
	cColour m_backgroundColour; // 0x48
	int32 m_border;  // 0x4C

	cFontMetrics *GetMetrics();
	int32 GetTexList();
	void SetTextureWidth(int16 w);
	int16 GetTextureWidth();
	void SetTextureHeight(int16 h);
	int16 GetTextureHeight();
	int32 RenderGlyph(
		const sFontGlyph *glyph, int32 x, int32 y, const cColour &colour, const cTextRect &clip, float scale);
	int32 RenderCharacter(uint16 c, int32 x, int32 y, const cColour &colour, const cTextRect &clip);
	int32 RenderButton(uint16 c, int32 x, int32 y, const cColour &colour, const cTextRect &clip);
	void Render(uint16 *str, int32 x, int32 y, const cColour &colour, const cTextRect &rect, bool wrap, bool shadow);
	uint16 GetToken(uint16 *str);
	void SetTokenColour(int32 token);
	void SetColour(const cColour &colour);
	cColour &GetColour();
	void SetScale(float scale);
	float GetScale();
	float GetAspectScale(); // 0.75 with the wide screen
	void SetProportional(bool on);
	bool GetProportional();
	void SetJustify(uint32 justify);
	uint32 GetJustify();
	int32 GetWordWidth(uint16 *str, int32 *length);
	int32 GetLineWidth(uint16 *str, int32 *length, int32 x, const cTextRect &rect, bool wrap);
	int32 GetNumberLines(uint16 *str, int32 x, const cTextRect &rect, bool wrap);
	char *GetTextureName();
	void SetOutline(bool on, const cColour &colour);
	bool GetOutline();
	cColour &GetOutlineColour();
	void SetBackground(bool on, const cColour &colour);
	bool GetBackground();
	cColour &GetBackgroundColour();
	void SetBorder(int32 border);
	int32 GetBorder();

	// the part for the machine: FontDevice.cpp
	static void Initialise(); // 0x3B95B0
	static void SuspendHandler(eVolatileCallbackState state); // 0x3B9890
	void SetTexture();
	void ResetTexture();
	void SetClip(const cTextRect &rect);
	void ResetClip();
	void DrawGlyph(const sFontGlyph *glyph, const cTextRect &rect, const cColour &colour, float scale);
	void Flush();
	void DrawBackground(const cTextRect &rect, int32 border, const cColour &colour);
	void DrawOutline(const cTextRect &rect, int32 border, const cColour &colour);

	// inline
	int32 GetGlyphWidth(const sFontGlyph *glyph)
	{
		return GetProportional() ? glyph->width : GetMetrics()->GetFixedWidth();
	}
	float ScaleX(int32 width) { return width * GetScale() * GetAspectScale(); }
	float ScaleY(uint32 height) { return height * GetScale(); }
	float GetLineHeight();
};

struct sFontList { // 0x14
	cFontFace *fonts[4];
	int32 num;
};
extern int32 gFontRedTokens; // 0x487480, FontFace.cpp: 1 while the big messages are printed
