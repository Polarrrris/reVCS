// MenuRows.cpp: a page of the menu that only the PC program has
#pragma once
#include "types.h"
class cMenuPage;
enum { FIRST_OWN_PREFERENCE = 100 };	// from here on the numbers for cPreferences::Get and Set are ours
void AddOwnRows(cMenuPage *page);	// after a page was read (MenuPage.cpp): the way to our page
cMenuPage *MakeOwnPage();	// "PS2 GRAPHICS" (Frontend.cpp)
int32 GetOwnPreference(int32 id);
void SetOwnPreference(int32 id, int32 value);
uint16 *FindOwnText(const char *key);	// nil: not one of ours (Text.cpp)
