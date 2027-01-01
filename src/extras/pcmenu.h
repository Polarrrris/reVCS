// PcMenu.cpp: the pages of the menu in lists one below the other, as III and Vice City have them on the PC
#pragma once
bool IsPcMenu(); // chosen: SETTING_MENUSTYLE
void PcMenuOpened(); // the menu begins with its first list
bool PcMenuInside(); // a list below the first one is shown: "back" does not leave the menu
bool HandlePcMenu(); // instead of the names of the pages below the picture. false: that of the PS2 is chosen
bool DrawPcMenu();
bool IsPcMapOpen(); // the page with the map has the focus
// PcPages.cpp
class cMenuPage;
class cMenuItem;
class cSliderMenuItem;
class CRGBA;
extern float gLetterWidth; // 1: as the game draws them (FontFace.cpp)
void DrawPcPage(cMenuPage *page); // the picture behind a page and what marks the chosen row
void SetPcLetters(const cMenuItem *row); // after the size of the letters
bool DrawPcSlider(cSliderMenuItem *slider, float position); // false: as on the PS2
bool DrawPcLabel(cMenuItem *row); // false: as on the PS2
extern const CRGBA gPcColour; // of all texts but the chosen one
void DrawPcBackground();
void DrawPcBar(float left, float right, float y, float scale);
// In the menu of the PS2 the statistics run by themselves as long as only their name is chosen; here they do it in
// their page, until the player moves them (ScrollingMenuItem.cpp, MenuPointer.cpp)
bool DoTextsRun();
void StopTexts();
bool ReturnToPcMenu(); // "back" on a page that one of the lists leads to
void MenuStyleChanged();
