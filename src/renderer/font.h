// CFont (static): text output. In VCS a new module on top of cFontFace (fontface.h); names ours except where Vice City
// has them
#pragma once
#include "types.h"
#include "volatilestate.h"
#include "rgba.h"
#include "sprite2d.h"
#include "fontface.h"
enum { FONT_BANK = 0, FONT_STANDARD = 1, FONT_HEADING = 2 }; // numbers seen in the calls

// what the text that follows is to look like, 0x64. Only the tokens still use it
struct CFontDetails {
	CRGBA color; // 0x0
	float scaleX; // 0x4
	float scaleY; // 0x8
	float slant; // 0xC
	float slantRefX; // 0x10
	float slantRefY; // 0x14
	uint8 justify; // 0x18
	uint8 centre; // 0x19
	uint8 rightJustify; // 0x1A
	uint8 background; // 0x1B
	uint8 backgroundOnlyText; // 0x1C
	uint8 proportional; // 0x1D
	uint8 bIsShadow; // 0x1E
	uint8 bFlash; // 0x1F
	uint8 bBold; // 0x20
	float alphaFade; // 0x24
	CRGBA backgroundColor; // 0x28
	float wrapX; // 0x2C
	float centreSize; // 0x30
	float rightJustifyWrap; // 0x34
	int16 style; // 0x38
	uint8 bFontHalfTexture; // 0x3A
	int32 unk_3C;
	int16 dropShadowPosition; // 0x40
	CRGBA dropColor; // 0x44
	uint8 bFlashState; // 0x48
	uint32 nFlashTimer; // 0x4C
	uint8 bTokenColor; // 0x50, a token of the text has changed the colour
	uint32 anonymous_25; // 0x54, number of printed texts
	CRGBA outlineColor; // 0x58
	int32 outlineOn; // 0x5C
	int32 lineSpacing; // 0x60
};

class CFont {
public:
	// Font.cpp
	static CFontDetails Details; // 0x4E5C20
	static uint16 *ParseToken(uint16 *str, CRGBA &color, bool &flash, bool &bold); // 0x1A7798
	static uint16 *ParseToken(uint16 *str); // 0x1A7930

	// FontText.cpp, 0x3F3A80. A text is placed in a rectangle; the state stays set until the next change
	static void Initialise(sFontList *fonts);
	static void Shutdown();
	static void Reset();
	static void PrintString(uint16 *str, int32 x, int32 y);
	static void PrintString(uint16 *str, int32 x, int32 y, const cColour &colour, const cTextRect &rect, bool wrap);
	static int32 GetNumFonts();
	static void SetFontStyle(int32 style);
	static int32 GetFontStyle();
	static void SetColour(const cColour &colour);
	static cColour &GetColour();
	static void SetRect(const cTextRect &rect);
	static cTextRect &GetRect();
	static void SetWrap(bool on);
	static bool GetWrap();
	static void SetScale(float scale);
	static float GetScale();
	static int32 GetHeight();
	static float GetLineHeight();
	static void SetProportional(bool on);
	static bool GetProportional();
	static void SetJustify(uint32 justify); // TEXT_LEFT and so on
	static uint32 GetJustify();
	static void SetTexListSize(int32 size);
	static int32 GetTexListSize();
	static void SetCompressedTexList(void *list);
	static void *GetCompressedTexList();
	static int32 GetLineWidth(uint16 *str, int32 *length, int32 x, const cTextRect &rect, bool wrap);
	static int32 GetNumberLines(uint16 *str, int32 x, const cTextRect &rect, bool wrap);
	static cFontMetrics *GetMetrics();
	static void SetOutline(bool on, const cColour &colour);
	static bool GetOutline();
	static cColour &GetOutlineColour();
	static void SetBackground(bool on, const cColour &colour);
	static bool GetBackground();
	static cColour &GetBackgroundColour();
	static void SetBorder(int32 border);
	static int32 GetBorder();

	// The interface of LCS. VCS has none of these: a file that still calls them is not converted yet
	static void InitPerFrame();
	static int32 GetNumberLines(float x, float y, uint16 *str);
	static void GetTextRect(CRect *rect, float x, float y, uint16 *str);
	static void SetFlashOff();
	static void SetOutlineOn(int32 on);
	static void SetLineSpacing(int32 spacing);
	static void SetScale(float x, float y);
	static void SetColor(CRGBA col);
	static void SetPropOn();
	static void SetPropOff();
	static void SetCentreOn();
	static void SetCentreSize(float size);
	static void SetJustifyOn();
	static void SetJustifyOff();
	static void SetBackGroundOnlyTextOff();
	static void SetWrapx(float x);
	static void SetRightJustifyOn();
	static void SetRightJustifyOff();
	static void SetRightJustifyWrap(float wrap);
	static void SetDropColor(CRGBA col);
	static void SetDropShadowPosition(int16 pos);
	static void PrintStringFromBottom(float x, float y, uint16 *str);
	static void PrintString(float x, float y, uint16 *str, int32 *unk = nil);
	static void SetSlantRefPoint(float x, float y);
	static void SetSlant(float slant);
	static void SetCentreOff();
	static void SetBackgroundOn();
	static void SetBackgroundColor(CRGBA col);
	static void SetBackGroundOnlyTextOn();
	static void SetAlphaFade(float fade);
	static void SetOutlineColor(CRGBA col);
	static void DrawFonts();
	static float GetStringWidth(uint16 *str, bool spaces = false);
};
void AsciiToUnicode(const char *src, uint16 *dst);
char *UnicodeToAnsi(uint16 *src);
uint16 *UnicodeStrcpy(uint16 *dst, const uint16 *src);
uint16 *UnicodeMakeUpperCase(uint16 *dst, const uint16 *src);
