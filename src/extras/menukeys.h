// MenuKeys.cpp: the menu names the keys in the place of the buttons while keyboard and mouse are used
#pragma once
#include "types.h"
class cMenuPage;
bool DrawHelpBarWithKeys(cMenuPage *bar); // false: a controller is used, nothing was drawn
uint16 *TextWithKeys(uint16 *text); // the same text if a controller is used
