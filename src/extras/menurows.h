// MenuRows.cpp: two pages of the menu that only the PC program has
#pragma once
#include "graphicsrows.h"
class cMenuPage;
void AddOwnRows(cMenuPage *page); // after a page was read (MenuPage.cpp): the ways to our pages
cMenuPage *MakeOwnPage(int32 which); // PAGE_GRAPHICS or PAGE_PS2GRAPHICS (Frontend.cpp)
