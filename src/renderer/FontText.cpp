// FontText.cpp: CFont of VCS, the state of the text output and the four fonts. File name and most names ours
#include "font.h"
#include "volatileram.h"

float floorf(float x);

cTextRect::cTextRect()
{
	left = 1000000.0f;
	right = -1000000.0f;
	bottom = -1000000.0f;
	top = 1000000.0f;
}
cTextRect::cTextRect(float l, float t, float r, float b)
{
	left = l;
	top = t;
	right = r;
	bottom = b;
}
void
sFontGlyph::SetWidth(int16 w)
{
	width = w;
}

static sFontList *gFonts = nil; // 0x48A1D8
static int32 gStyle = 0; // 0x48A1DC
static cColour gColour(255, 255, 255, 255); // 0x711F30
static cTextRect gRect(0.0f, 0.0f, 478.0f, 270.0f); // 0x711F38
static bool gWrap = true; // 0x48A1E0
static float gScale = 1.0f; // 0x48A1E4
static bool gProportional = true; // 0x48A1E8
static uint32 gJustify = 0; // 0x48A1EC
static int32 gTexListSize = 0; // 0x48A1F0
static void *gCompressedTexList = nil; // 0x48A1F4
static bool gOutline = false; // 0x48A1F8
static cColour gOutlineColour(255, 0, 0, 255); // 0x711F48
static bool gBackground = false; // 0x48A1FC
static cColour gBackgroundColour(0, 0, 0, 128); // 0x711F50
static int32 gBorder = 2; // 0x48A200

void
CFont::Initialise(sFontList *fonts)
{
	if (gFonts != nil)
		return;
	if (fonts == nil) {
		gFonts = new sFontList;
		memset(gFonts, 0, sizeof(sFontList));
	} else
		gFonts = fonts;
	cFontFace::Initialise();
	for (int32 i = 0; i < GetNumFonts(); i++)
		gFonts->fonts[i]->GetMetrics()->SetEncoding(i);
	gFonts->fonts[0]->GetMetrics()->FindGlyph('o')->SetWidth(8);
	gFonts->fonts[1]->GetMetrics()->FindGlyph(0xAE)->SetWidth(9);
	gFonts->fonts[1]->GetMetrics()->FindGlyph('/')->SetWidth(6);
	gFonts->fonts[1]->GetMetrics()->FindButton('O')->SetWidth(29);
	gFonts->fonts[1]->GetMetrics()->FindButton('X')->SetWidth(29);
	gFonts->fonts[1]->GetMetrics()->FindButton('T')->SetWidth(29);
	gFonts->fonts[1]->GetMetrics()->FindButton('S')->SetWidth(29);
}

void
CFont::Shutdown()
{
	gFonts = nil;
}

void
CFont::Reset()
{
	SetColour(cColour(255, 255, 255, 255));
	SetRect(cTextRect(0.0f, 0.0f, 478.0f, 270.0f));
	SetWrap(true);
	SetScale(1.0f);
	SetProportional(true);
	SetJustify(0);
	SetOutline(false, cColour(255, 0, 0, 255));
	SetBackground(false, cColour(0, 0, 0, 128));
	SetBorder(2);
}

void
CFont::PrintString(uint16 *str, int32 x, int32 y)
{
	PrintString(str, x, y, GetColour(), GetRect(), GetWrap());
}

void
CFont::PrintString(uint16 *str, int32 x, int32 y, const cColour &colour, const cTextRect &rect, bool wrap)
{
	if (!cVolatileRam::msInstance.m_locked)
		return;
	cFontFace *font = gFonts->fonts[GetFontStyle()];
	font->SetScale(GetScale());
	font->SetProportional(GetProportional());
	font->SetJustify(GetJustify());
	font->SetOutline(GetOutline(), GetOutlineColour());
	font->SetBackground(GetBackground(), GetBackgroundColour());
	font->SetBorder(GetBorder());
	if (GetFontStyle() == FONT_BANK || GetFontStyle() == FONT_HEADING) {
		// the shadow
		cColour shadow(0, 0, 0, colour.a);
		int32 offset = GetFontStyle() == FONT_BANK ? GetScale() * 2.0f : GetScale() * 3.0f;
		cTextRect shadowRect(rect.left + offset, rect.top + offset, rect.right + offset, rect.bottom + offset);
		font->Render(str, x + offset, y + offset, shadow, shadowRect, wrap, true);
	}
	font->Render(str, x, y, colour, rect, wrap, false);
	SetOutline(false, cColour(255, 0, 0, 255));
	SetBackground(false, cColour(0, 0, 0, 128));
}

int32
CFont::GetNumFonts()
{
	return gFonts->num;
}
void
CFont::SetFontStyle(int32 style)
{
	gStyle = style;
}
int32
CFont::GetFontStyle()
{
	return gStyle;
}
void
CFont::SetColour(const cColour &colour)
{
	gColour = colour;
}
cColour &
CFont::GetColour()
{
	return gColour;
}
void
CFont::SetRect(const cTextRect &rect)
{
	gRect = rect;
}
cTextRect &
CFont::GetRect()
{
	return gRect;
}
void
CFont::SetWrap(bool on)
{
	gWrap = on;
}
bool
CFont::GetWrap()
{
	return gWrap;
}

void
CFont::SetScale(float scale)
{
	gScale = scale;
	gFonts->fonts[GetFontStyle()]->SetScale(gScale);
}

float
CFont::GetScale()
{
	return gScale;
}
int32
CFont::GetHeight()
{
	return GetMetrics()->GetHeight();
}
float
CFont::GetLineHeight()
{
	return -floorf(-(GetHeight() * GetScale()));
}

void
CFont::SetProportional(bool on)
{
	gProportional = on;
	gFonts->fonts[GetFontStyle()]->SetProportional(gProportional);
}

bool
CFont::GetProportional()
{
	return gProportional;
}

void
CFont::SetJustify(uint32 justify)
{
	gJustify = justify;
	gFonts->fonts[GetFontStyle()]->SetJustify(gJustify);
}

uint32
CFont::GetJustify()
{
	return gJustify;
}
void
CFont::SetTexListSize(int32 size)
{
	gTexListSize = size;
}
int32
CFont::GetTexListSize()
{
	return gTexListSize;
}
void
CFont::SetCompressedTexList(void *list)
{
	gCompressedTexList = list;
}
void *
CFont::GetCompressedTexList()
{
	return gCompressedTexList;
}

int32
CFont::GetLineWidth(uint16 *str, int32 *length, int32 x, const cTextRect &rect, bool wrap)
{
	return gFonts->fonts[GetFontStyle()]->GetLineWidth(str, length, x, rect, wrap);
}

int32
CFont::GetNumberLines(uint16 *str, int32 x, const cTextRect &rect, bool wrap)
{
	return gFonts->fonts[GetFontStyle()]->GetNumberLines(str, x, rect, wrap);
}

cFontMetrics *
CFont::GetMetrics()
{
	return gFonts->fonts[GetFontStyle()]->GetMetrics();
}

void
CFont::SetOutline(bool on, const cColour &colour)
{
	gOutline = on;
	gOutlineColour = colour;
	gFonts->fonts[GetFontStyle()]->SetOutline(gOutline, gOutlineColour);
}

bool
CFont::GetOutline()
{
	return gOutline;
}
cColour &
CFont::GetOutlineColour()
{
	return gOutlineColour;
}

void
CFont::SetBackground(bool on, const cColour &colour)
{
	gBackground = on;
	gBackgroundColour = colour;
	gFonts->fonts[GetFontStyle()]->SetBackground(gBackground, gBackgroundColour);
}

bool
CFont::GetBackground()
{
	return gBackground;
}
cColour &
CFont::GetBackgroundColour()
{
	return gBackgroundColour;
}

void
CFont::SetBorder(int32 border)
{
	gBorder = border;
	gFonts->fonts[GetFontStyle()]->SetBorder(gBorder);
}

int32
CFont::GetBorder()
{
	return gBorder;
}
