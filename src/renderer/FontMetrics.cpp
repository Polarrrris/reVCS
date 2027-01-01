// FontMetrics.cpp: sizes and places of the glyphs of a font. New in VCS, file name and all names ours
#include "formats.h"
#include "fontface.h"
#ifdef LCS_LIBRW
#include "../extras/keysigns.h"
#endif

uint16
cFontMetrics::GetNumGlyphs()
{
	return m_numGlyphs;
}
uint16
cFontMetrics::GetNumButtons()
{
	return m_numButtons;
}
uint16
cFontMetrics::GetFixedWidth()
{
	return m_fixedWidth;
}
uint16
cFontMetrics::GetHeight()
{
	return m_height;
}

// The glyphs are sorted and begin with the space, so the place of a character is known if none is missing
sFontGlyph *
cFontMetrics::FindGlyph(uint16 character)
{
	if (m_encoding == 2)
		ToUpperCase(&character);
	sFontGlyph *first = m_glyphs;
	sFontGlyph *end = m_glyphs + GetNumGlyphs();
	sFontGlyph *glyph = m_glyphs + character - ' ';
	if (glyph < end && glyph->character == character)
		return glyph;
	for (glyph = first; glyph != end; glyph++)
		if (glyph->character == character)
			return glyph;
	return nil;
}

sFontGlyph *
cFontMetrics::FindButton(uint16 button)
{
	REPLAY(if (button >= FIRST_KEY_SIGN) return FindKeySign(this, button);)
	for (int32 i = 0; i < GetNumButtons(); i++)
		if (m_buttons[i].character == button)
			return &m_buttons[i];
	return nil;
}

void
cFontMetrics::ReplaceUnknownCharacters(uint16 *str)
{
	while (str && *str != '\0') {
		if (!FindGlyph(*str))
			*str = m_encoding == 0 ? '?' : 0xFF80;
		str++;
	}
}

void
cFontMetrics::SetEncoding(int8 encoding)
{
	m_encoding = encoding;
}
int8
cFontMetrics::GetEncoding()
{
	return m_encoding;
}

void
cFontMetrics::ToUpperCase(uint16 *character)
{
	if ((*character >= 'a' && *character <= 'z') || (*character >= 0xE0 && *character <= 0xFE && *character != 0xF7))
		*character -= 32;
}
