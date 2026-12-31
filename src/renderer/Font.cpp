// What is left of the CFont of Vice City: the texts in 16-bit characters and the tokens. The output of text is new:
// FontText.cpp
#include "font.h"

void
AsciiToUnicode(const char *src, uint16 *dst)
{
	while (*src != '\0') {
		*dst = (uint8)*src++;
		dst++;
	}
	*dst = '\0';
}

inline uint16 *
StrcpyInline(uint16 *dst, const uint16 *src)
{
	const uint16 *q = src;
	uint16 *p = dst;
	while (*q != '\0') {
		*p = *q;
		q++;
		p++;
	}
	*p = '\0';
	return dst;
}

//! MAYBE: a helper of ours, whether the original had one is not known
inline void
AppendString(const uint16 *src, uint16 *p)
{
	while (*p != '\0')
		p++;
	while (*src != '\0') {
		*p = *src;
		src++;
		p++;
	}
	*p = '\0';
}

uint16 *
UnicodeStrcat(uint16 *dst, const uint16 *append)
{
	AppendString(append, dst);
	return dst;
}

uint16 *
UnicodeStrcpy(uint16 *dst, const uint16 *src)
{
	return StrcpyInline(dst, src);
}

uint16 *
UnicodeMakeUpperCase(uint16 *dst, const uint16 *src)
{
	uint16 *p = dst;
	while (*src != '\0') {
		if (*src >= 'a' && *src <= 'z')
			*p = *src++ + ('A' - 'a');
		else
			*p = *src++;
		p++;
	}
	*p = '\0';
	return dst;
}

CFontDetails CFont::Details; // 0x4E5C20, set by nothing but the tokens

uint16 *
CFont::ParseToken(uint16 *str, CRGBA &color, bool &flash, bool &bold)
{
	Details.bTokenColor = false;
	uint16 *s = str;
	s++;
	if (Details.color.r || Details.color.g || Details.color.b) {
		switch (*s) {
		case 'r':
			color.r = 174;
			color.g = 0;
			color.b = 0;
			break;
		case 'g':
			color.r = 255;
			color.g = 150;
			color.b = 225;
			break;
		case 'b':
			color.r = 77;
			color.g = 155;
			color.b = 210;
			break;
		case 'w':
			color.r = 225;
			color.g = 225;
			color.b = 225;
			break;
		case 'h':
			color.r = 255;
			color.g = 255;
			color.b = 255;
			break;
		case 'y':
			color.r = 255;
			color.g = 255;
			color.b = 0;
			break;
		case 'Y':
			color.r = 255;
			color.g = 227;
			color.b = 79;
			break;
		case 'p':
			color.r = 151;
			color.g = 82;
			color.b = 197;
			break;
		case 'l':
			color.r = 0;
			color.g = 0;
			color.b = 0;
			break;
		case 'q':
			color.r = 199;
			color.g = 144;
			color.b = 203;
			break;
		case 't':
			color.r = 86;
			color.g = 212;
			color.b = 146;
			break;
		case 'o':
			color.r = 229;
			color.g = 125;
			color.b = 126;
			break;
		case 'x':
			color.r = 132;
			color.g = 146;
			color.b = 197;
			break;
		case 'f': flash = !flash; break;
		case 'B': bold = !bold; break;
		}
	}
	while (*s != '~')
		s++;
	if (*s == '\0')
		s++;
	return s + 1;
}

// the same with the colour of the text itself
uint16 *
CFont::ParseToken(uint16 *str)
{
	uint16 *s = str;
	s++;
	Details.bTokenColor = false;
	if (Details.color.r || Details.color.g || Details.color.b) {
		switch (*s) {
		case 'r':
			Details.color.r = 255;
			Details.color.g = 72;
			Details.color.b = 77;
			Details.bTokenColor = true;
			break;
		case 'g':
			Details.color.r = 255;
			Details.color.g = 150;
			Details.color.b = 225;
			Details.bTokenColor = true;
			break;
		case 'b':
			Details.color.r = 27;
			Details.color.g = 89;
			Details.color.b = 130;
			Details.bTokenColor = true;
			break;
		case 'w':
			Details.color.r = 225;
			Details.color.g = 225;
			Details.color.b = 225;
			Details.bTokenColor = true;
			break;
		case 'h':
			Details.color.r = 255;
			Details.color.g = 255;
			Details.color.b = 255;
			Details.bTokenColor = true;
			break;
		case 'y':
			Details.color.r = 255;
			Details.color.g = 227;
			Details.color.b = 79;
			Details.bTokenColor = true;
			break;
		case 'p':
			Details.color.r = 168;
			Details.color.g = 110;
			Details.color.b = 252;
			Details.bTokenColor = true;
			break;
		case 'l':
			Details.color.r = 0;
			Details.color.g = 0;
			Details.color.b = 0;
			Details.bTokenColor = true;
			break;
		case 'q':
			Details.color.r = 199;
			Details.color.g = 144;
			Details.color.b = 203;
			Details.bTokenColor = true;
			break;
		case 't':
			Details.color.r = 86;
			Details.color.g = 212;
			Details.color.b = 146;
			Details.bTokenColor = true;
			break;
		case 'o':
			Details.color.r = 229;
			Details.color.g = 125;
			Details.color.b = 126;
			Details.bTokenColor = true;
			break;
		case 'x':
			Details.color.r = 132;
			Details.color.g = 146;
			Details.color.b = 197;
			Details.bTokenColor = true;
			break;
		case 'f':
			Details.bFlash = !Details.bFlash;
			if (!Details.bFlash)
				Details.color.a = 255;
			break;
		case 'B': Details.bBold = !Details.bBold; break;
		}
	}
	while (*s != '~')
		s++;
	if (*s == '\0')
		s++;
	return s + 1;
}

CVector2D unk_4E5C88; // not used
//! GUESS: name as in Vice City; nothing uses them any more, only the constructors are left
CSprite2d gUnk4E5C90[3];
