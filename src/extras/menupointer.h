// MenuPointer.cpp: the menu with the mouse. The PS2 has nothing like it
#pragma once
class cMenuPage;
class cMapMenuItem;
class CVector2D;

struct sPointer {
	float x, y; // as the items of the menu have them
	bool moved, down, clicked, clickedRight;
};
bool GetMenuPointer(sPointer *p); // false: the player uses a controller

// The page that has the focus, in every tick. true: the buttons do nothing in this tick
bool HandlePointer(cMenuPage *page);
// The left button pulls the map, the wheel makes it larger or smaller. free: it does not move by itself. true: the
// player clicked on a place, on the screen: with the right button in the menu of the PC, otherwise with the left one
bool MovePointerOnMap(cMapMenuItem *map, bool free, CVector2D *place);
