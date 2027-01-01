// MenuRows.cpp: the pages of the menu that only the PC program has
#pragma once
#include "graphicsrows.h"
class cMenuPage;
class cMenuItem;
void AddOwnRows(cMenuPage *page); // after a page was read (MenuPage.cpp): the ways to our pages
void LayOutPages(); // for the style of the menu
void GoUpAndDown(cMenuItem *item, const char *up, const char *down); // the names of its neighbours
// PcPages.cpp
void SetPs2Look(cMenuPage *page); // everything where the files of the game have it
void SetPcLook(cMenuPage *page);
void LinkRows(cMenuPage *page);
cMenuPage *MakeOwnPage(int32 which); // PAGE_GRAPHICS ... (Frontend.cpp)
