// FontFace.cpp: the glyphs of one font and the layout of a text. New in VCS, file name and all names ours
#include "tostring.h"
#include "tinyxml.h"
#include "fontface.h"
#include "preferences.h"
#ifdef LCS_LIBRW
#include "../extras/keysigns.h"
#include "../extras/pcmenu.h"
#endif

int32 gFontRedTokens = 0; // 0x487480

cFontMetrics *
cFontFace::GetMetrics()
{
	return &m_metrics;
}
int32
cFontFace::GetTexList()
{
	return m_texList;
}
void
cFontFace::SetTextureWidth(int16 w)
{
	m_textureWidth = w;
}
int16
cFontFace::GetTextureWidth()
{
	return m_textureWidth;
}
void
cFontFace::SetTextureHeight(int16 h)
{
	m_textureHeight = h;
}
int16
cFontFace::GetTextureHeight()
{
	return m_textureHeight;
}

inline float
cFontFace::GetLineHeight()
{
	return Ceil(GetMetrics()->GetHeight() * GetScale());
}

// where the next line begins
#define SET_LINE_START(X, START, LENGTH) \
	if (GetJustify() & TEXT_LEFT) \
		X = rect.left; \
	else if (GetJustify() & TEXT_CENTRE) \
		X = rect.left + ((rect.right - rect.left) * 0.5f - GetLineWidth(str, &LENGTH, rect.left, rect, wrap) / 2); \
	else if (GetJustify() & TEXT_RIGHT) \
		X = rect.right - GetLineWidth(str, &LENGTH, rect.left, rect, wrap); \
	else \
		X = START;

int32
cFontFace::RenderGlyph(
	const sFontGlyph *glyph, int32 x, int32 y, const cColour &colour, const cTextRect &clip, float scale)
{
	if (glyph) {
		float offset = 0.0f;
		if (!GetProportional())
			offset = (GetMetrics()->GetFixedWidth() * GetScale() * GetAspectScale() -
						 glyph->GetWidth() * GetScale() * GetAspectScale()) *
				0.5f;

		cTextRect rect(x - glyph->GetLeft() * GetScale() * GetAspectScale() + offset, y,
			x + (glyph->GetWidth() + glyph->GetRight()) * GetScale() * GetAspectScale() + offset,
			y + glyph->GetHeight() * GetScale());
		cTextRect clipRect = clip;
		if (clipRect.IsPointInside(cTextPoint(rect.left, rect.bottom)) ||
			clipRect.IsPointInside(cTextPoint(rect.left, rect.top)) ||
			clipRect.IsPointInside(cTextPoint(rect.right, rect.bottom)) ||
			clipRect.IsPointInside(cTextPoint(rect.right, rect.top)))
			DrawGlyph(glyph, rect, colour, scale);
		return x + Ceil(GetGlyphWidth(glyph) * GetScale() * GetAspectScale());
	}
	return x;
}

int32
cFontFace::RenderCharacter(uint16 c, int32 x, int32 y, const cColour &colour, const cTextRect &clip)
{
	if (GetMetrics())
		return RenderGlyph(GetMetrics()->FindGlyph(c), x, y, colour, clip, 1.0f);
	return x;
}

int32
cFontFace::RenderButton(uint16 c, int32 x, int32 y, const cColour &colour, const cTextRect &clip)
{
	if (GetMetrics()) {
		float scale = 1.0f;
		if ((char)c == 'X' || (char)c == 'O' || (char)c == 'T' || (char)c == 'S')
			scale = 1.33f;
		return RenderGlyph(GetMetrics()->FindButton(c), x, y, colour, clip, scale);
	}
	return x;
}

void
cFontFace::Render(uint16 *str, int32 x, int32 y, const cColour &colour, const cTextRect &rect, bool wrap, bool shadow)
{
	int32 border = GetBorder();
	if (GetBackground())
		DrawBackground(rect, border, GetBackgroundColour());
	if (GetOutline())
		DrawOutline(rect, border, GetOutlineColour());
	SetClip(rect);
	int32 startX = x;
	SetTexture();
	SetColour(colour);

	int32 length = 0;
	if (GetJustify() & TEXT_LEFT)
		x = rect.left;
	else if (GetJustify() & TEXT_CENTRE)
		x = rect.left + ((rect.right - rect.left) * 0.5f - GetLineWidth(str, &length, rect.left, rect, wrap) / 2);
	else if (GetJustify() & TEXT_RIGHT) {
		if (GetMetrics()->GetEncoding() == 0) {
			cTextRect wide = rect;
			wide.right += 5.0f;
			SetClip(wide);
		}
		x = rect.right - GetLineWidth(str, &length, rect.left, rect, wrap);
	}

	int32 lines = GetNumberLines(str, x, rect, wrap);
	if (GetJustify() & TEXT_TOP)
		y = rect.top;
	else if (GetJustify() & TEXT_MIDDLE)
		y = rect.top + ((rect.bottom - rect.top) * 0.5f - lines * GetLineHeight() * 0.5f);
	else if (GetJustify() & TEXT_BOTTOM)
		y = rect.bottom - lines * GetLineHeight();

	while (*str != '\0') {
		uint16 token = GetToken(str);
		char c = '\0';
		if (token != 0) {
			str += 3;
			switch (token) {
			case 'Y':
			case 'b':
			case 'g':
			case 'h':
			case 'l':
			case 'p':
			case 'r':
			case 't':
			case 'w':
			case 'y':
				if (!shadow)
					SetTokenColour(token);
				break;
			case 'n':
				SET_LINE_START(x, startX, length)
				y += GetLineHeight();
				break;
			default:
				REPLAY(if (token >= FIRST_KEY_SIGN) {
					x = DrawKeySign(this, token, x, y, shadow);
					break;
				})
				if (GetMetrics()->FindButton(token))
					x = RenderButton(token, x, y, cColour(255, 255, 255, GetColour().a), rect);
				break;
			}
		} else {
			x = RenderCharacter(*str, x, y, GetColour(), rect);
			c = *str;
			str++;
		}
		if (wrap && c == ' ' && x + GetWordWidth(str, nil) > rect.right) {
			SET_LINE_START(x, startX, length)
			y += GetLineHeight();
		}
	}
	Flush();
	ResetTexture();
	ResetClip();
}

uint16
cFontFace::GetToken(uint16 *str)
{
	if (str[0] == '~') {
		uint16 token = str[1];
		if (str[2] == '~')
			return token;
	}
	return 0;
}

void
cFontFace::SetTokenColour(int32 token)
{
	switch (token) {
	case 'w': SetColour(cColour(255, 255, 255, GetColour().a)); break;
	case 'h': SetColour(cColour(30, 255, 255, GetColour().a)); break;
	case 'r':
		if (gFontRedTokens)
			SetColour(cColour(237, 130, 180, GetColour().a));
		else
			SetColour(cColour(174, 0, 0, GetColour().a));
		break;
	case 'g': SetColour(cColour(75, 151, 75, GetColour().a)); break;
	case 'b': SetColour(cColour(77, 155, 210, GetColour().a)); break;
	case 'Y':
	case 'y': SetColour(cColour(237, 130, 180, GetColour().a)); break;
	case 'p': SetColour(cColour(151, 82, 197, GetColour().a)); break;
	case 'l': SetColour(cColour(0, 0, 0, GetColour().a)); break;
	case 't': SetColour(cColour(30, 255, 255, GetColour().a)); break;
	}
}

void
cFontFace::SetColour(const cColour &colour)
{
	m_colour = colour;
}
cColour &
cFontFace::GetColour()
{
	return m_colour;
}
void
cFontFace::SetScale(float scale)
{
	m_scale = scale;
}
float
cFontFace::GetScale()
{
	return m_scale;
}
float
cFontFace::GetAspectScale()
{
	return REPLAY(gLetterWidth *)(WIDE_LAYOUT(cPreferences::Instance()->GetWidescreen()) == false ? 1.0f : 0.75f);
}
void
cFontFace::SetProportional(bool on)
{
	m_bProportional = on;
}
bool
cFontFace::GetProportional()
{
	return m_bProportional;
}
void
cFontFace::SetJustify(uint32 justify)
{
	m_justify = justify;
}
uint32
cFontFace::GetJustify()
{
	return m_justify;
}

int32
cFontFace::GetWordWidth(uint16 *str, int32 *length)
{
	int32 width = 0;
	if (length)
		*length = 0;
	while (*str != '\0' && *str != ' ') {
		uint16 token = GetToken(str);
		if (token != 0) {
			switch (token) {
			case 'Y':
			case 'b':
			case 'g':
			case 'h':
			case 'l':
			case 'p':
			case 'r':
			case 't':
			case 'w':
			case 'y': break;
			case 'n':
				if (length)
					*length += 3;
				return width == 0 ? 1 : width;
			default: {
				sFontGlyph *glyph = GetMetrics()->FindButton(token);
				if (glyph)
					width += Ceil(GetGlyphWidth(glyph) * GetScale() * GetAspectScale());
				break;
			}
			}
			str += 3;
			if (length)
				*length += 3;
		} else {
			sFontGlyph *glyph = GetMetrics()->FindGlyph(*str);
			if (glyph)
				width += Ceil(GetGlyphWidth(glyph) * GetScale() * GetAspectScale());
			str++;
			if (length)
				*length += 1;
		}
	}
	return width;
}

int32
cFontFace::GetLineWidth(uint16 *str, int32 *length, int32 x, const cTextRect &rect, bool wrap)
{
	int32 wordLength = 0;
	int32 width = 0;
	PC_ONLY(uint16 *start = str;)
	if (length)
		*length = 0;
	while (*str != '\0') {
		int32 wordWidth = GetWordWidth(str, &wordLength);
		if (wordLength > 0) {
			if (x + width + wordWidth > rect.right && wrap) {
				if (width == 0) {
					width = wordWidth;
					if (length)
						*length += wordLength;
				}
				break;
			}
			str += wordLength;
			if (length)
				*length += wordLength;
			width += wordWidth;
			//! @bug can read in front of the text
			if (PC_ONLY(str - start >= 3 &&) GetToken(str - 3) == 'n')
				break;
		} else if (*str == ' ') {
			sFontGlyph *glyph = GetMetrics()->FindGlyph(*str);
			if (glyph) {
				if (GetProportional())
					width += Ceil(ScaleX(glyph->width));
				else
					width += Ceil(ScaleX(GetMetrics()->GetFixedWidth()));
			}
			str++;
			if (length)
				*length += 1;
		}
	}
	// spaces at the end of the line do not count
	str--;
	//! @bug can read in front of the text
	while (PC_ONLY(str >= start &&) * str == ' ') {
		sFontGlyph *glyph = GetMetrics()->FindGlyph(*str);
		if (glyph) {
			if (GetProportional())
				width -= Ceil(ScaleX(glyph->width));
			else
				width -= Ceil(ScaleX(GetMetrics()->GetFixedWidth()));
		}
		str--;
	}
	return width;
}

int32
cFontFace::GetNumberLines(uint16 *str, int32 x, const cTextRect &rect, bool wrap)
{
	int32 lines = 0;
	int32 length = 0;
	int32 unused = 0;
	int32 startX = x;
	while (*str != '\0' && GetLineWidth(str, &length, x, rect, wrap) > 0) {
		lines++;
		str += length;
		SET_LINE_START(x, startX, unused)
	}
	return lines;
}

char *
cFontFace::GetTextureName()
{
	return m_textureName;
}
void
cFontFace::SetOutline(bool on, const cColour &colour)
{
	m_bOutline = on;
	m_outlineColour = colour;
}
bool
cFontFace::GetOutline()
{
	return m_bOutline;
}
cColour &
cFontFace::GetOutlineColour()
{
	return m_outlineColour;
}
void
cFontFace::SetBackground(bool on, const cColour &colour)
{
	m_bBackground = on;
	m_backgroundColour = colour;
}
bool
cFontFace::GetBackground()
{
	return m_bBackground;
}
cColour &
cFontFace::GetBackgroundColour()
{
	return m_backgroundColour;
}
void
cFontFace::SetBorder(int32 border)
{
	m_border = border;
}
int32
cFontFace::GetBorder()
{
	return m_border;
}
