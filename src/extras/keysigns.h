// KeySigns.cpp: pictures of keys and of the mouse in the texts of the game, as the fonts have them for the buttons of
// the controller. Nothing comes from a file: they are drawn from simple shapes and the letters of the font
#pragma once
#include "types.h"
class cFontFace;
class cFontMetrics;
struct sFontGlyph;

enum {
	FIRST_KEY_SIGN = 0xE000, // + a key of skel/keys.h: the token between two ~, where the fonts have 'X' for the cross
	SIGN_MOUSE = 0xE800, // the mouse moves
	SIGN_WHEEL
};
uint16 *AddKeySign(uint16 *text, int32 key); // the token and the 0 after it; result: where the 0 is
sFontGlyph *FindKeySign(cFontMetrics *metrics, uint16 sign); // only how wide it is (FontMetrics.cpp)
int32 DrawKeySign(cFontFace *face, uint16 sign, int32 x, int32 y, bool shadow); // x behind it (FontFace.cpp)
