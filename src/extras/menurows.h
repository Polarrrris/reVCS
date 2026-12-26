// MenuRows.cpp: a page of the menu that only the PC program has
#pragma once
#include "graphicsrows.h"
class cMenuPage;
void AddOwnRows(cMenuPage *page);	// after a page was read (MenuPage.cpp): the way to our page
cMenuPage *MakeOwnPage();	// "PS2 GRAPHICS" (Frontend.cpp)
