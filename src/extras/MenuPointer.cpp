#include "custommenuitems.h"
#include "menu.h"
#include "pad.h"
#include "timer.h"
#include "menupointer.h"
#include "pcmenu.h"
#include "graphicsrows.h"
#include "keyrows.h"
#include "dmaudio.h"
#include "../skel/sdlinput.h"
#include "../skel/keys.h"

void WindowToPicture(float *x, float *y); // PictureManager.cpp

enum { SCREEN_W = 480, SCREEN_H = 272, ROW_MIDDLE = 7, ROW_HALF = 10, TABS_TOP = 222 };

bool
GetMenuPointer(sPointer *p)
{
	if (gbControllerMessageShown || !SkelInputPointer(&p->x, &p->y, &p->moved, &p->down, &p->clicked, &p->clickedRight))
		return false;
	WindowToPicture(&p->x, &p->y);
	p->x *= SCREEN_W;
	p->y *= SCREEN_H;
	return true;
}

static bool
Does(cMenuItem *item, int32 input)
{
	return !item->m_actions[input].empty();
}

static bool
CanBePressed(cMenuItem *item) // our rows know themselves what to do then (MenuRows.cpp)
{
	return Does(item, TRIGGER_OK_PRESSED) ||
		(item->m_option >= FIRST_OWN_PREFERENCE && !Does(item, TRIGGER_RIGHT_PRESSED));
}

// Titles do nothing, and what only knows the way back (the map, the texts that run) keeps the focus
static bool
IsRow(cMenuItem *item)
{
	return item && item->m_bVisible &&
		(CanBePressed(item) || Does(item, TRIGGER_LEFT_PRESSED) || Does(item, TRIGGER_RIGHT_PRESSED));
}

static cMenuItem *
FindRowAt(cMenuPage *page, const sPointer &p)
{
	enum { LABEL_WIDTH = 220 };
	cMenuItem *best = nil;
	float nearest = ROW_HALF;
	for (uint32 i = 0; i < page->m_items.size(); i++) {
		cMenuItem *item = MenuCast<cMenuItem>(page->m_items[i]);
		if (!IsRow(item))
			continue;
		const float left = item->m_ps2.labelWidth ? item->m_x - item->m_ps2.labelWidth
			: item->m_bLabel                      ? item->m_x + item->m_labelX - LABEL_WIDTH
												  : item->m_x;
		const float distance = fabsf(p.y - (item->m_y + ROW_MIDDLE));
		if (p.x >= left && p.x < item->m_x + item->m_width && distance < nearest) {
			nearest = distance;
			best = item;
		}
	}
	return best;
}

// The names stand in two rows, each begins where the item is
static cMenuItem *
FindTabAt(cMenuPage *tabs, const sPointer &p)
{
	enum { BEFORE = 6, LONGEST = 90 };
	cMenuItem *best = nil;
	for (uint32 i = 0; i < tabs->m_items.size(); i++) {
		cMenuItem *item = MenuCast<cMenuItem>(tabs->m_items[i]);
		if (IsRow(item) && fabsf(p.y - (item->m_y + ROW_MIDDLE)) <= ROW_HALF && p.x >= item->m_x - BEFORE &&
			p.x < item->m_x + LONGEST && (best == nil || item->m_x > best->m_x))
			best = item;
	}
	return best;
}

static void
Focus(cMenuPage *page, cMenuItem *item)
{
	if (item == page->m_focus)
		return;
	cMenuAction action(ACTION_HIGHLIGHT_ELEMENT_BY_NAME, item->m_name, _STL::string("")); // with its sound
	action.Execute();
}

enum { BOX = 10 }; // of a slider
static cSliderMenuItem *gHeld; // the left button was pressed on it and is still down
static bool
PullSlider(cMenuPage *page, const sPointer &p)
{
	if (gHeld && (!p.down || gHeld != page->m_focus))
		gHeld = nil;
	if (gHeld == nil)
		return false;
	const int32 step = Clamp((int32)floorf((p.x - gHeld->m_x) / BOX) + 1, 0, (int32)gHeld->m_numSteps);
	if (step != (int32)(gHeld->m_position * gHeld->m_numSteps + 0.5f)) {
		gHeld->m_position = (float)step / gHeld->m_numSteps;
		gHeld->SetValue(gHeld->m_position * (gHeld->m_max - gHeld->m_min) + gHeld->m_min);
	}
	return true;
}

// As in the menus of the PC versions: the wheel changes what is chosen, and a slider goes on as long as left or right
// is held
static void
ChangeValue(cMenuItem *row, int32 steps)
{
	if (!Does(row, TRIGGER_LEFT_PRESSED) && !Does(row, TRIGGER_RIGHT_PRESSED))
		return;
	const int32 times = MenuCast<cSliderMenuItem>(row) ? Abs(steps) : Min(Abs(steps), 1);
	for (int32 i = 0; i < times; i++)
		row->HandleInput(steps > 0 ? TRIGGER_RIGHT_PRESSED : TRIGGER_LEFT_PRESSED);
}
static void
RepeatSlider(cMenuPage *page)
{
	enum { STICK = 64, FIRST = 300, NEXT = 100 }; // ms
	static int32 last;
	static uint32 next;
	CPad *pad = CPad::GetPad(0);
	const int32 stick = pad->GetAnalogueLeftRight();
	const int32 way = (pad->NewState.DPadRight || stick > STICK) - (pad->NewState.DPadLeft || stick < -STICK);
	const uint32 now = CTimer::GetTimeInMillisecondsPauseMode();
	if (way != last || MenuCast<cSliderMenuItem>(page->m_focus) == nil) {
		last = way;
		next = now + FIRST;
	} else if (way && now >= next) {
		next = now + NEXT;
		ChangeValue(page->m_focus, way);
	}
}

static void
Click(cMenuItem *item, const sPointer &p)
{
	if (cSliderMenuItem *slider = MenuCast<cSliderMenuItem>(item)) {
		const float steps = (p.x - slider->m_x) / BOX;
		if (steps <= -1.0f || steps >= slider->m_numSteps)
			return;
		gHeld = IsPcMenu() ? slider : nil;
		// one step up or down for the sound, then to the place
		slider->HandleInput(TRIGGER_RIGHT_PRESSED);
		slider->m_position = steps < 0.0f ? 0.0f : ((int32)steps + 1.0f) / slider->m_numSteps;
		slider->SetValue(slider->m_position * (slider->m_max - slider->m_min) + slider->m_min);
	} else if (CanBePressed(item))
		item->HandleInput(TRIGGER_OK_PRESSED);
	else if (Does(item, TRIGGER_RIGHT_PRESSED))
		item->HandleInput(TRIGGER_RIGHT_PRESSED);
}

// Texts that are longer than their window
static bool
RunTexts(cMenuPage *page, int32 steps)
{
	enum { STEP = 24 };
	bool any = false;
	if (steps)
		StopTexts();
	for (uint32 i = 0; i < page->m_items.size(); i++)
		if (cScrollingMenuItem *text = MenuCast<cScrollingMenuItem>(page->m_items[i])) {
			text->m_offset += steps * (text->m_scrollType == SCROLL_UP ? -STEP : STEP);
			any = true;
		}
	return any;
}

bool
HandlePointer(cMenuPage *page)
{
	if (KeysWaiting() >= 0) // KeyRows.cpp: the next key is for that
		return true;
	const bool tabs = page == cMenu::Instance()->m_pMaster.Get();
	SkelInputTakeWheel(!tabs && page->m_focus && !IsRow(page->m_focus));
	if (!tabs && page->m_focus && page->m_focus->m_option >= OWN_KEY && CPad::GetPad(0)->GetSquareJustDown()) {
		ClearKey(page->m_focus->m_option - OWN_KEY);
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_HIGHLIGHT_OPTION, 0);
		return true;
	}
	if (!tabs && IsPcMenu() && page->m_focus)
		RepeatSlider(page);
	sPointer p;
	if (!GetMenuPointer(&p))
		return false;
	if (tabs) {
		cMenuItem *tab = FindTabAt(page, p);
		if (!p.clicked)
			return false;
		if (tab) {
			Focus(page, tab);
			return true;
		}
		if (p.y >= TABS_TOP || cMenu::Instance()->m_nPage < 0)
			return false;
		page->m_focus->HandleInput(TRIGGER_OK_PRESSED); // into the page, and what was clicked there
		if (cMenu::Instance()->TabsHaveFocus())
			return true;
		page = cMenu::Instance()->GetPageWithFocus();
	} else if (IsPcMenu() && page->m_focus && IsRow(page->m_focus))
		ChangeValue(page->m_focus, SkelInputWheel());
	else
		RunTexts(page, SkelInputWheel());
	if (PullSlider(page, p))
		return true;
	if (page->m_focus && !IsRow(page->m_focus))
		return false;
	cMenuItem *row = p.moved || p.clicked ? FindRowAt(page, p) : nil;
	if (row == nil)
		return false;
	if (row != page->m_focus)
		KeysWait(-1);
	Focus(page, row);
	if (row->m_option >= OWN_KEY && p.x >= row->m_x)
		ChooseKey((p.x - row->m_x) * MAX_KEYS / row->m_width);
	if (!p.clicked)
		return false;
	Click(row, p);
	return true;
}

bool
MovePointerOnMap(cMapMenuItem *map, bool free, CVector2D *place)
{
	enum { CLICK = 3, WHEEL = 40 };
	static bool pulling;
	static float last[2], way;
	const bool pc = IsPcMenu();
	sPointer p;
	bool click = false;
	if (!GetMenuPointer(&p) || !free) {
		pulling = false;
		return false;
	}
	if (p.clicked && p.y < map->m_y + map->m_height) {
		pulling = true;
		way = 0.0f;
		last[0] = p.x;
		last[1] = p.y;
	}
	const float middleX = map->m_width / 2, middleY = map->m_height / 2 + 2.0f; // Move: the map stays around it
	if (pulling) {
		const float x = p.x - last[0], y = p.y - last[1];
		way += fabsf(x) + fabsf(y);
		if (way > CLICK) {
			map->m_centreX += x;
			map->m_centreY += y;
			map->m_cursorX = map->m_cursorY = 0.0f;
		}
		last[0] = p.x;
		last[1] = p.y;
		if (!p.down) {
			pulling = false;
			click = way <= CLICK && !pc;
			*place = CVector2D(p.x, p.y);
		}
	}
	if (pc && p.clickedRight && p.y < map->m_y + map->m_height) {
		click = true;
		*place = CVector2D(p.x, p.y);
	}
	if (const int32 steps = SkelInputWheel()) { // what is under the pointer stays there
		const float size = Clamp(map->m_mapSize + steps * WHEEL, map->m_minSize, map->m_maxSize);
		const float larger = size / map->m_mapSize;
		map->m_centreX = p.x + (map->m_centreX - p.x) * larger;
		map->m_centreY = p.y + (map->m_centreY - p.y) * larger;
		map->m_mapSize = size;
		map->m_cursorX = map->m_cursorY = 0.0f;
	}
	const float most = Max(map->m_mapSize - map->m_minSize, 0.0f);
	if (pulling || SkelInputWheel()) {
		map->m_centreX = Clamp(map->m_centreX, middleX - most, middleX + most);
		map->m_centreY = Clamp(map->m_centreY, middleY - most, middleY + most);
	}
	return click;
}
