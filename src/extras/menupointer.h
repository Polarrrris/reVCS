// MenuPointer.cpp: the menu with the mouse. The PS2 has nothing like it
#pragma once
class cMenuPage;
class cMapMenuItem;
class CVector2D;

// The page that has the focus, in every tick. true: the buttons do nothing in this tick
bool HandlePointer(cMenuPage *page);
// The left button pulls the map, the wheel makes it larger or smaller. free: it does not move by itself. true: the
// player clicked on a place, on the screen
bool MovePointerOnMap(cMapMenuItem *map, bool free, CVector2D *place);
