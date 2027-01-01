// CUSTOM_ITEM_MAP (0x26b678-0x26e998): the map of the menu. In LCS a part of CMenuManager (Process and PrintMap)
#include "tinyxml.h"
#include "formats.h"
#include "custommenuitems.h"
#include "menu.h"
#include "render.h"
#include "texlist.h"
#include "display.h"
#include "preferences.h"
#include "radar.h"
#include "zones.h"
#include "text.h"
#include "font.h"
#include "timer.h"
#include "world.h"
#include "pad.h"
#include "dmaudio.h"
#include "empire.h"
#ifdef LCS_LIBRW
#include "../extras/menupointer.h"
#include "../extras/menukeys.h"
#endif

const char *pMapTextureName = "gta3_pause_map"; // 4874a0
const char *pMapTexListName = "frontend1"; // 4874a4

#ifdef LCS_LIBRW
#define MIDDLE_Y (m_height / 2 + 2.0f) // it is higher in the PC style
#else
#define MIDDLE_Y 114.0f // the map stays around it
#endif
#define CROSS_HAIR CVector2D(m_width / 2 + m_cursorX + 1.0f, m_height / 2 + m_cursorY) // on the screen
#define CEIL(x) ((int32) - floorf(-(x)))

cMapMenuItem::cMapMenuItem() : m_optionRow(0)
{
	m_centreX = 240.0f;
	m_centreY = MIDDLE_Y + 1.0f;
	m_mapSize = 110.0f;
	m_cursorSpeed = 4.0f;
	m_zoomSpeed = 8.0f;
	m_minSize = 100.0f;
	m_maxSize = 580.0f;
	m_zoomTime = 0;
	m_cursorX = 0.0f;
	m_cursorY = 0.0f;
	m_bPlaySound = true;
	m_bWaitForCross = true;
	m_bZoomInitialised = false;
	cPreferences::Instance()->GetMapSpots()[0].name = "MO_USJ";
	cPreferences::Instance()->GetMapSpots()[0].sprite = 48;
	cPreferences::Instance()->GetMapSpots()[1].name = "MO_RAMP";
	cPreferences::Instance()->GetMapSpots()[1].sprite = 49;
	cPreferences::Instance()->GetMapSpots()[2].name = "MO_HP";
	cPreferences::Instance()->GetMapSpots()[2].sprite = 50;
}

cMapMenuItem::~cMapMenuItem() { m_sprite.Delete(); }

void
cMapMenuItem::Draw()
{
	DrawMap();
}
void
cMapMenuItem::DrawFocused()
{
	DrawMap();
}

void
cMapMenuItem::UpdateHelpBar()
{
	cMenuPage *bar = cMenu::Instance()->GetHelpBar(4);
	if (cPreferences::Instance()->GetMapTargetSet())
		bar->SetChoice("TargetOnOff", 0);
	else
		bar->SetChoice("TargetOnOff", 1);
	if (cPreferences::Instance()->GetMapLegend())
		bar->SetChoice("LegendOnOff", 0);
	else
		bar->SetChoice("LegendOnOff", 1);
}

void
cMapMenuItem::Update()
{
	UpdateHelpBar();
	Move();
}

void
cMapMenuItem::Open()
{
	m_mapSize = 110.0f;
	m_centreX = 240.0f;
	m_centreY = MIDDLE_Y + 1.0f;
	m_cursorSpeed = 4.0f;
	m_zoomSpeed = 8.0f;
	m_minSize = 100.0f;
	m_maxSize = 580.0f;
	m_bPlaySound = true;
	m_cursorX = 0.0f;
	m_cursorY = 0.0f;
	m_bZoomInitialised = false;
	m_optionRow = 0;
	m_zoomTime = 0;
	m_bWaitForCross = true;
}

bool
cMapMenuItem::Load(TiXmlElement *element)
{
	return cMenuItem::Load(element) != 0;
}

void
cMapMenuItem::DrawMap()
{
	gGSDevice.SetWrap(1, 1);
	SetScissor(m_x, m_y, m_width, m_height);
	CRadar::Instance()->InitFrontEndMap();
	CRadar::Instance()->SetMapCentre(m_centreX, m_centreY);
	CRadar::Instance()->SetMapSize(m_mapSize);
	RslRenderStateSet(rslRENDERSTATETEXTUREFILTER, (void *)rslFILTERLINEAR);
	RslRenderStateSet(rslRENDERSTATETEXTUREADDRESS, (void *)1);
	float scale = WIDE_LAYOUT(cPreferences::Instance()->GetWidescreen()) ? 1.0f : 4.0f / 3.0f;
	REPLAY(ReplayMap(); cVertex2D::finePos = gReplaying; ReplayKey(0x5D0);)
	m_sprite.Draw(CRect(m_centreX - scale * m_mapSize, m_centreY - m_mapSize, m_centreX + scale * m_mapSize,
					  m_centreY + m_mapSize),
		CRGBA(255, 255, 255, 255));
	unk_26DCE8();
	REPLAY(ReplayKey(0x5D2);)
	if (HasFocus())
		DrawCross();
	REPLAY(ReplayKey(0);)
	if (CWorld::Players[CWorld::PlayerInFocus].m_pPed) {
		if (cPreferences::Instance()->GetShownSpots() != -1)
			CRadar::Instance()->DrawPath(cPreferences::Instance()->GetShownSpots(),
				cPreferences::Instance()->GetMapSpots()[cPreferences::Instance()->GetShownSpots()].sprite);
		if (cPreferences::Instance()->GetShowEmpires() && gbEmpiresEnabled) {
			bool info = m_zoomTime + 1200 <= CTimer::GetTimeInMillisecondsPauseMode(); // the map stands still
			CRadar::Instance()->DrawEmpireMap(
				m_cursorX, m_cursorY, m_x, m_y, m_width, m_height, 0.6f, m_focusColour, info);
		} else {
			SetScissor(m_x, m_y, m_width, m_height);
			CRadar::Instance()->DrawBlips();
		}
		REPLAY(cVertex2D::finePos = false;)
		DrawLegend();
		if (cPreferences::Instance()->GetMapOptions())
			DrawOptions();
	}
	REPLAY(cVertex2D::finePos = false;)
	CRadar::Instance()->unk_1112B8();
	gGSDevice.SetWrap(0, 0);
}

// Buttons of the map: zoom, cross, marker, options
void
cMapMenuItem::Move()
{
	if (gbControllerMessageShown)
		return;
	if (HasFocus()) {
		CRadar::Instance()->InitFrontEndMap();
		CRadar::Instance()->SetMapCentre(m_centreX, m_centreY);
		CRadar::Instance()->SetMapSize(m_mapSize);
		static CVector2D zoomStart = CVector2D(0.0f, 0.0f); // 510378: the place under the cross when the map was opened
		if (!m_bZoomInitialised) {
			if (FindPlayerPed())
				m_zoomTime = CTimer::m_snTimeInMillisecondsPauseMode;
			m_bZoomInitialised = true;
			CVector2D radar;
			CRadar::Instance()->TransformScreenSpaceToRadarPoint(radar, CROSS_HAIR);
			CRadar::Instance()->TransformRadarPointToRealWorldSpace(zoomStart, radar, 1.0f);
		}
		CVector playerPos;
		if (CRadar::Instance()->GetEntrance() == CVector(0.0f, 0.0f, 0.0f))
			playerPos = FindPlayerCentreOfWorld_NoSniperShift();
		else
			playerPos = CRadar::Instance()->GetEntrance();
		CVector2D player(0.0f, 0.0f); // on the screen; not used afterwards
		if (FindPlayerPed()) {
			CVector2D radar;
			CRadar::Instance()->TransformRealWorldPointToRadarSpace(radar, CVector2D(playerPos.x, playerPos.y), 1.0f);
			CRadar::Instance()->TransformRadarPointToScreenSpace(player, radar);
		}
		CVector2D move(0.0f, 0.0f);
		float zoomStep = move.x;
		bool zoomOut = false, zoomIn = false;
		CVector2D radar, point;
		if (m_zoomTime && CTimer::m_snTimeInMillisecondsPauseMode < m_zoomTime + 1200) {
			// the map slides from the first place to the player
			uint32 start = CTimer::m_snTimeInMillisecondsPauseMode - 1200;
			float t = 1.0f - GetZoomStep((m_zoomTime - start) / 1200.0f);
			if (m_mapSize > 400.0f)
				zoomOut = true;
			else if (m_mapSize < 400.0f)
				zoomIn = true;
			CRadar::Instance()->TransformScreenSpaceToRadarPoint(radar, CROSS_HAIR);
			CRadar::Instance()->TransformRadarPointToRealWorldSpace(point, radar, 1.0f);
			CVector2D target = zoomStart + t * (CVector2D(playerPos) - zoomStart);
			CVector2D radar2, screen;
			CRadar::Instance()->TransformRealWorldPointToRadarSpace(radar2, target, 1.0f);
			CRadar::Instance()->TransformRadarPointToScreenSpace(screen, radar2);
			move = screen - CROSS_HAIR;
			zoomStep = 290.0f * t + 110.0f - m_mapSize;
		}
		if (CPad::GetPad(0)->IsCrossHeld()) {
			cPreferences::Instance()->SetMapLegend(false);
			cPreferences::Instance()->SetMapOptions(true);
		}
		if (CPad::GetPad(0)->GetCrossJustUp()) {
			if (!cPreferences::Instance()->GetMapOptions() && !m_bWaitForCross)
				cPreferences::Instance()->SetMapLegend(!cPreferences::Instance()->GetMapLegend());
			else
				cPreferences::Instance()->SetMapOptions(false);
		}
		if (cPreferences::Instance()->GetMapOptions()) {
			if (CPad::GetPad(0)->GetAnaloguePadLeft() || CPad::GetPad(0)->DPadLeftJustDown() ||
				CPad::GetPad(0)->GetAnaloguePadRight() || CPad::GetPad(0)->DPadRightJustDown()) {
				if (m_optionRow == 1)
					cPreferences::Instance()->SetShowEmpires(!cPreferences::Instance()->GetShowEmpires());
				else {
					int8 spots = cPreferences::Instance()->GetShownSpots();
					if (CPad::GetPad(0)->GetAnaloguePadLeft() || CPad::GetPad(0)->DPadLeftJustDown())
						spots--;
					else
						spots++;
					cPreferences::Instance()->SetShownSpots(spots);
				}
			}
			if (gbEmpiresEnabled) {
				if (CPad::GetPad(0)->GetAnaloguePadDown() || CPad::GetPad(0)->DPadDownJustDown() ||
					CPad::GetPad(0)->GetAnaloguePadUp() || CPad::GetPad(0)->DPadUpJustDown())
					m_optionRow = !m_optionRow;
			} else
				m_optionRow = 0;
		}
		float speed = 0.0f;
		REPLAY(CVector2D clicked;
			const bool click = MovePointerOnMap(this, move.x == 0.0f && move.y == 0.0f, &clicked);)
		if (CPad::GetPad(0)->GetSquareJustDown() REPLAY(|| click)) {
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_STARTING, 0);
			if (cPreferences::Instance()->GetMapTargetSet()) {
				cPreferences::Instance()->SetMapTargetSet(false);
				CRadar::Instance()->ClearBlip(cPreferences::Instance()->GetMapTargetBlip());
				cPreferences::Instance()->SetMapTargetBlip(0);
			} else {
				CRadar::Instance()->TransformScreenSpaceToRadarPoint(radar, REPLAY(click ? clicked :) CROSS_HAIR);
				CRadar::Instance()->TransformRadarPointToRealWorldSpace(point, radar, 1.0f);
				cPreferences::Instance()->SetMapTarget(CVector2D(point.x, point.y));
				cPreferences::Instance()->SetMapTargetBlip(
					CRadar::Instance()->SetTargetBlip(CVector(point.x, point.y, 0.0f)));
				if (cPreferences::Instance()->GetMapTargetBlip())
					cPreferences::Instance()->SetMapTargetSet(true);
			}
		}
		if ((CPad::GetPad(0)->NewState.RightShoulder1 && !CPad::GetPad(0)->NewState.LeftShoulder1 && !zoomOut) ||
			zoomIn) {
			float step = m_zoomSpeed;
			if (zoomIn)
				step = zoomStep;
			if (m_mapSize + step < m_maxSize) {
				CRadar::Instance()->TransformScreenSpaceToRadarPoint(radar, CROSS_HAIR);
				bool movedX = false, movedY = false;
				m_mapSize += step;
				float minX = 240.0f - (m_mapSize - m_minSize);
				float maxX = 240.0f + (m_mapSize - m_minSize);
				float minY = MIDDLE_Y - (m_mapSize - m_minSize);
				float maxY = MIDDLE_Y + (m_mapSize - m_minSize);
				if (m_cursorY != 0.0f && fabsf(m_cursorY) > 0.01f) {
					if (m_cursorY < 0.0f)
						m_centreY = maxY;
					else
						m_centreY = minY;
					movedY = true;
				} else {
					if (m_centreY > MIDDLE_Y || m_centreY < MIDDLE_Y)
						m_centreY = (m_centreY - MIDDLE_Y) * ((m_mapSize + m_zoomSpeed) / m_mapSize) + MIDDLE_Y;
				}
				if (m_cursorX != 0.0f && fabsf(m_cursorX) > 0.01f) {
					if (m_cursorX < 0.0f)
						m_centreX = maxX;
					else
						m_centreX = minX;
					movedX = true;
				} else {
					if (m_centreX > 240.0f || m_centreX < 240.0f)
						m_centreX = (m_centreX - 240.0f) * ((m_mapSize + m_zoomSpeed) / m_mapSize) + 240.0f;
				}
				// keep the cross on the same place
				CRadar::Instance()->TransformRadarPointToScreenSpace(point, radar);
				float newX = point.x - (m_width / 2 + 1);
				float newY = point.y - m_height * 0.5f;
				if ((m_cursorX >= 0.0f && newX < 0.0f) || (m_cursorX <= 0.0f && newX > 0.0f))
					m_cursorX = 0.0f;
				else if (movedX && ((newX > 0.0f && m_centreX < 0.0f) || (newX < 0.0f && m_centreX > 0.0f)))
					m_cursorX = newX;
				if ((m_cursorY >= 0.0f && newY < 0.0f) || (m_cursorY <= 0.0f && newY > 0.0f))
					m_cursorY = 0.0f;
				else if (movedY && ((newY > 0.0f && m_centreY < 0.0f) || (newY < 0.0f && m_centreY > 0.0f)))
					m_cursorY = newY;
				m_cursorY = FMax(1 - m_height / 2, m_cursorY);
				m_cursorX = FMax(1 - m_width / 2, m_cursorX);
				m_cursorY = FMin(m_height / 2, m_cursorY);
				m_cursorX = FMin(m_width / 2 - 1, m_cursorX);
			}
		}
		if ((CPad::GetPad(0)->NewState.LeftShoulder1 && !CPad::GetPad(0)->NewState.RightShoulder1 && !zoomIn) ||
			zoomOut) {
			float step = -m_zoomSpeed;
			if (zoomOut)
				step = zoomStep;
			if (m_mapSize > m_minSize) {
				CRadar::Instance()->TransformScreenSpaceToRadarPoint(radar, CROSS_HAIR);
				bool movedX = false, movedY = false;
				m_mapSize += step;
				float minX = 240.0f - (m_mapSize - m_minSize);
				float maxX = 240.0f + (m_mapSize - m_minSize);
				float minY = MIDDLE_Y - (m_mapSize - m_minSize);
				float maxY = MIDDLE_Y + (m_mapSize - m_minSize);
				if (m_cursorY != 0.0f && fabsf(m_cursorY) > 0.01f) {
					if (m_cursorY < 0.0f)
						m_centreY = maxY;
					else
						m_centreY = minY;
					movedY = true;
				} else {
					if (m_centreY > MIDDLE_Y || m_centreY < MIDDLE_Y)
						m_centreY = (m_centreY - MIDDLE_Y) * ((m_mapSize - m_zoomSpeed) / m_mapSize) + MIDDLE_Y;
					if (m_centreY > maxY || m_centreY < minY) {
						m_centreY = FMin(maxY, FMax(minY, m_centreY));
						movedY = true;
					}
				}
				if (m_cursorX != 0.0f && fabsf(m_cursorX) > 0.01f) {
					if (m_cursorX < 0.0f)
						m_centreX = maxX;
					else
						m_centreX = minX;
					movedX = true;
				} else {
					if (m_centreX > 240.0f || m_centreX < 240.0f)
						m_centreX = (m_centreX - 240.0f) * ((m_mapSize - m_zoomSpeed) / m_mapSize) + 240.0f;
					if (m_centreX > maxX || m_centreX < minX) {
						m_centreX = FMin(maxX, FMax(minX, m_centreX));
						movedX = true;
					}
				}
				// keep the cross on the same place
				CRadar::Instance()->TransformRadarPointToScreenSpace(point, radar);
				float newX = point.x - (m_width / 2 + 1);
				float newY = point.y - m_height * 0.5f;
				if ((m_cursorX > 0.0f && newX < 0.0f) || (m_cursorX < 0.0f && newX > 0.0f))
					m_cursorX = 0.0f;
				else if (movedX && ((newX > 0.0f && m_centreX < 0.0f) || (newX < 0.0f && m_centreX > 0.0f)))
					m_cursorX = newX;
				if ((m_cursorY > 0.0f && newY < 0.0f) || (m_cursorY < 0.0f && newY > 0.0f))
					m_cursorY = 0.0f;
				else if (movedY && ((newY > 0.0f && m_centreY < 0.0f) || (newY < 0.0f && m_centreY > 0.0f)))
					m_cursorY = newY;
				m_cursorY = FMax(1 - m_height / 2, m_cursorY);
				m_cursorX = FMax(1 - m_width / 2, m_cursorX);
				m_cursorY = FMin(m_height / 2, m_cursorY);
				m_cursorX = FMin(m_width / 2 - 1, m_cursorX);
			}
		}
		// move the map until its end is reached, then the cross
		bool moved = false;
		if (((CPad::GetPad(0)->GetDPadUp() || CPad::GetPad(0)->GetAnalogueUpDown() < 0) &&
				!cPreferences::Instance()->GetMapOptions() && move.y <= 0.0f) ||
			move.y < 0.0f) {
			if (move.y < 0.0f)
				speed = -move.y;
			else {
				if (CPad::GetPad(0)->GetDPadUp())
					speed = m_cursorSpeed;
				if (CPad::GetPad(0)->GetAnalogueUpDown() < 0) // the stick counts more
					speed = CPad::GetPad(0)->GetAnalogueUpDown() / -16.0f;
			}
			moved = true;
			float limit = MIDDLE_Y + (m_mapSize - m_minSize);
			float cursor = m_cursorY;
			if (cursor == 0.0f || fabsf(cursor) < 0.01f) {
				if (m_centreY < limit)
					m_centreY += speed;
				else
					m_cursorY = FMax(1 - m_height / 2, cursor - speed);
			} else {
				float pos = cursor - speed;
				if (cursor > 0.0f && pos < 0.0f && m_mapSize > m_minSize)
					m_cursorY = 0.0f;
				else
					m_cursorY = FMax(1 - m_height / 2, pos);
			}
		}
		if (((CPad::GetPad(0)->GetDPadDown() || CPad::GetPad(0)->GetAnalogueUpDown() > 0) &&
				!cPreferences::Instance()->GetMapOptions() && move.y >= 0.0f) ||
			move.y > 0.0f) {
			if (move.y > 0.0f)
				speed = move.y;
			else {
				if (CPad::GetPad(0)->GetDPadDown())
					speed = m_cursorSpeed;
				if (CPad::GetPad(0)->GetAnalogueUpDown() > 0) // the stick counts more
					speed = CPad::GetPad(0)->GetAnalogueUpDown() / 16.0f;
			}
			moved = true;
			float limit = MIDDLE_Y - (m_mapSize - m_minSize);
			float cursor = m_cursorY;
			if (cursor == 0.0f || fabsf(cursor) < 0.01f) {
				if (m_centreY > limit)
					m_centreY -= speed;
				else
					m_cursorY = FMin(m_height / 2, cursor + speed);
			} else {
				float pos = cursor + speed;
				if (cursor < 0.0f && pos > 0.0f && m_mapSize > m_minSize)
					m_cursorY = 0.0f;
				else
					m_cursorY = FMin(m_height / 2, pos);
			}
		}
		if (((CPad::GetPad(0)->GetDPadLeft() || CPad::GetPad(0)->GetAnalogueLeftRight() < 0) &&
				!cPreferences::Instance()->GetMapOptions() && move.x <= 0.0f) ||
			move.x < 0.0f) {
			if (move.x < 0.0f)
				speed = -move.x;
			else {
				if (CPad::GetPad(0)->GetDPadLeft())
					speed = m_cursorSpeed;
				if (CPad::GetPad(0)->GetAnalogueLeftRight() < 0) // the stick counts more
					speed = CPad::GetPad(0)->GetAnalogueLeftRight() / -16.0f;
			}
			moved = true;
			float limit = 240.0f + (m_mapSize - m_minSize);
			float cursor = m_cursorX;
			if (cursor == 0.0f || fabsf(cursor) < 0.01f) {
				if (m_centreX < limit)
					m_centreX += speed;
				else
					m_cursorX = FMax(1 - m_width / 2, cursor - speed);
			} else {
				float pos = cursor - speed;
				if (cursor > 0.0f && pos < 0.0f && m_mapSize > m_minSize)
					m_cursorX = 0.0f;
				else
					m_cursorX = FMax(1 - m_width / 2, pos);
			}
		}
		if (((CPad::GetPad(0)->GetDPadRight() || CPad::GetPad(0)->GetAnalogueLeftRight() > 0) &&
				!cPreferences::Instance()->GetMapOptions() && move.x >= 0.0f) ||
			move.x > 0.0f) {
			if (move.x > 0.0f)
				speed = move.x;
			else {
				if (CPad::GetPad(0)->GetDPadRight())
					speed = m_cursorSpeed;
				if (CPad::GetPad(0)->GetAnalogueLeftRight() > 0) // the stick counts more
					speed = CPad::GetPad(0)->GetAnalogueLeftRight() / 16.0f;
			}
			moved = true;
			float limit = 240.0f - (m_mapSize - m_minSize);
			float cursor = m_cursorX;
			if (cursor == 0.0f || fabsf(cursor) < 0.01f) {
				if (m_centreX > limit)
					m_centreX -= speed;
				else
					m_cursorX = FMin(m_width / 2 - 1, cursor + speed);
			} else {
				float pos = cursor + speed;
				if (cursor < 0.0f && pos > 0.0f && m_mapSize > m_minSize)
					m_cursorX = 0.0f;
				else
					m_cursorX = FMin(m_width / 2 - 1, pos);
			}
		}
		// not further than the ends of the world
		CRadar::Instance()->TransformRealWorldPointToRadarSpace(radar, CVector2D(-1900.0f, -1880.0f), 1.0f);
		CRadar::Instance()->TransformRadarPointToScreenSpace(point, radar);
		point.x -= m_width / 2 + 1;
		point.y -= m_height * 0.5f;
		m_cursorX = FMax(FMin(point.x, 0.0f), m_cursorX);
		m_cursorY = FMin(FMax(point.y, 0.0f), m_cursorY);
		CRadar::Instance()->TransformRealWorldPointToRadarSpace(radar, CVector2D(1150.0f, 1900.0f), 1.0f);
		CRadar::Instance()->TransformRadarPointToScreenSpace(point, radar);
		point.x -= m_width / 2 + 1;
		point.y -= m_height * 0.5f;
		m_cursorX = FMin(FMax(point.x, 0.0f), m_cursorX);
		m_cursorY = FMax(FMin(point.y, 0.0f), m_cursorY);
		if (moved) {
			if (m_bPlaySound) {
				m_bPlaySound = false;
				DMAudio.PlayFrontEndSound(SOUND_FRONTEND_ENTER_OR_ADJUST, 0);
			}
		} else
			m_bPlaySound = true;
		CRadar::Instance()->unk_1112B8();
		if (m_bWaitForCross && !CPad::GetPad(0)->NewState.Cross)
			m_bWaitForCross = false;
	} else
		m_bWaitForCross = true;
}

float
cMapMenuItem::GetZoomStep(float t) // 1 to 0, slow at both ends
{
	float sq = t * t;
	float cube = sq * t;
	return 1.0f - (2.0f * cube - 3.0f * sq + 1.0f);
}

void
cMapMenuItem::unk_26DCE8()
{
}

void
cMapMenuItem::DrawCross()
{
	float y = m_height / 2 + m_cursorY;
	CSprite2d::DrawRect(CRect(m_x, y - 1.0f, m_width, y + 1.0f), CRGBA(255, 139, 194, 180), true);
	float x = m_width / 2 + m_cursorX;
	CSprite2d::DrawRect(CRect(x - 1.0f, 0.0f, x + 1.0f, 401.0f), CRGBA(255, 139, 194, 180), true);
}

void
cMapMenuItem::DrawLegend()
{
	if (cPreferences::Instance()->GetMapLegend()) {
		float bottom = 22.0f;
		int32 rows = CEIL((CRadar::Instance()->MapLegendCounter - 1) * 0.5f);
		for (int32 i = 0; i < rows; i++)
			bottom += 16.0f;
		CFont::SetFontStyle(FONT_STANDARD);
		CFont::Reset();
		CFont::SetScale(0.6f);
		CRGBA colour = m_colour;
		CFont::SetColour(cColour(colour.r, colour.g, colour.b, colour.a));
		uint16 *note = TheText.Get("MAP_OMM");
		REPLAY(note = TextWithKeys(note);)
		int32 x = 43, y = 59;
		int32 skipped = 0;
		float height =
			CFont::GetNumberLines(note, 0, cTextRect(0.0f, 0.0f, 478.0f, 270.0f), true) * CFont::GetLineHeight() + 8.0f;
		bottom += height;
		CSprite2d::DrawRect(CRect(13.0f, bottom + 45.0f, 467.0f, 45.0f), CRGBA(100, 100, 100, 190), true);
		for (int32 i = 1; i < CRadar::Instance()->MapLegendCounter; i++) {
			if (CRadar::Instance()->DrawLegend(x, y, CRadar::Instance()->MapLegendList[i]))
				y = y + 16.0f;
			else {
				skipped++;
				if (skipped == 2) {
					rows--;
					skipped = 0;
				}
			}
			if (i == rows) {
				x = 240;
				y = 59;
			}
		}
		memset(&CRadar::Instance()->bLegendRed, 0, 4); // all three of them in one word
		CFont::PrintString(REPLAY(TextWithKeys)(TheText.Get("MAP_OMM")), 43, bottom + 45.0f - height + 8.0f - 8.0f);
	}

	// the zone under the cross
	CVector2D radar, point;
	CRadar::Instance()->TransformScreenSpaceToRadarPoint(radar, CROSS_HAIR);
	CRadar::Instance()->TransformRadarPointToRealWorldSpace(point, radar, 1.0f);
	CVector pos(point.x, point.y, 25.0f);
	uint16 text[256];
	CZone *zone = nil;
	if (gpTheZones->PointLiesWithinZone(&pos, gpTheZones->NavigationZoneArray))
		zone = gpTheZones->FindSmallestNavigationZoneForPosition(&pos, true, false);
	if (zone)
		UnicodeStrcpy(text, zone->GetTranslatedName());
	else
		UnicodeStrcpy(text, TheText.Get("CITYZON"));
	CFont::SetFontStyle(FONT_HEADING);
	CFont::Reset();
	CFont::SetScale(m_fontScale);
	CFont::SetJustify(TEXT_LEFT);
	float left = m_x + 20.0f;
	float top = m_y + 20.0f;
	float right = m_x + m_width - 20.0f;
	float bottom = m_y + m_height;
	cTextRect rect(left, top, right, bottom);
	cColour colour = CFont::GetColour();
	CFont::PrintString(text, left, bottom - CFont::GetHeight() * 0.5f, colour, rect, false);
}

void
cMapMenuItem::DrawOptions()
{
	float height = 35.0f;
	height += (gbEmpiresEnabled + 1) * 16.0f;
	CSprite2d::DrawRect(CRect(13.0f, height + 45.0f, 467.0f, 45.0f), CRGBA(100, 100, 100, 190), true);
	CFont::SetFontStyle(FONT_STANDARD);
	CFont::Reset();
	CFont::SetScale(0.6f);
	CRGBA colour = m_focusColour;
	CFont::SetColour(cColour(colour.r, colour.g, colour.b, colour.a));
	int32 y = 59;
	if (m_optionRow == 0) {
		colour = GetFocusColour();
		CFont::SetColour(cColour(colour.r, colour.g, colour.b, colour.a));
	} else {
		colour = GetColour();
		CFont::SetColour(cColour(colour.r, colour.g, colour.b, colour.a));
	}
	CFont::PrintString(TheText.Get("MO_SH_C"), 43, y);
	if (cPreferences::Instance()->GetShownSpots() == -1)
		CFont::PrintString(TheText.Get("FEM_OFF"), 313, y);
	else
		CFont::PrintString(
			TheText.Get(cPreferences::Instance()->GetMapSpots()[cPreferences::Instance()->GetShownSpots()].name), 313,
			y);
	y = y + 16.0f;
	if (gbEmpiresEnabled) {
		if (m_optionRow == 1) {
			colour = GetFocusColour();
			CFont::SetColour(cColour(colour.r, colour.g, colour.b, colour.a));
		} else {
			colour = GetColour();
			CFont::SetColour(cColour(colour.r, colour.g, colour.b, colour.a));
		}
		CFont::PrintString(TheText.Get("MO_EMP"), 43, y);
		if (cPreferences::Instance()->GetShowEmpires())
			CFont::PrintString(TheText.Get("FEM_ON"), 313, y);
		else
			CFont::PrintString(TheText.Get("FEM_OFF"), 313, y);
	}
}

void
cMapMenuItem::LoadTextures()
{
	CTexListStore::PushCurrentTexList();
	CTexListStore::SetCurrentTexList(CTexListStore::FindTexListSlot(pMapTexListName));
	m_sprite.SetTexture(pMapTextureName);
	CTexListStore::PopCurrentTexList();
}
