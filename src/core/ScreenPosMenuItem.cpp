// CUSTOM_ITEM_SCREENPOS (0x262f78-0x263610): moves the picture on the television with the pad
#include "custommenuitems.h"
#include "preferences.h"
#include "pad.h"

extern bool gbControllerMessageShown;
void RsSetScreenOffset(int32 x, int32 y);

cScreenPosMenuItem::cScreenPosMenuItem()
	: m_offsetX(240.0f), m_offsetY(107.0f), unk_E8(0.0f), unk_EC(0.0f), unk_F0(0.0f), m_speed(2.0f), unk_F8(0)
{
}

cScreenPosMenuItem::~cScreenPosMenuItem() {}

void
cScreenPosMenuItem::Draw()
{
	if (HasFocus())
		DrawBorder();
}

void
cScreenPosMenuItem::DrawFocused()
{
	if (HasFocus())
		DrawBorder();
}

void
cScreenPosMenuItem::Update()
{
	if (HasFocus())
		Move();
}

bool
cScreenPosMenuItem::Load(TiXmlElement *element)
{
	return cMenuItem::Load(element) != 0;
}

void
cScreenPosMenuItem::DrawBorder()
{
	CRGBA colour(255, 255, 255, 255);
	CSprite2d::DrawRect(CRect(0.0f, 0.0f, 480.0f, 8.0f), colour, true);
	CSprite2d::DrawRect(CRect(0.0f, 264.0f, 480.0f, 272.0f), colour, true);
	CSprite2d::DrawRect(CRect(0.0f, 8.0f, 8.0f, 264.0f), colour, true);
	CSprite2d::DrawRect(CRect(472.0f, 8.0f, 480.0f, 264.0f), colour, true);
}

void
cScreenPosMenuItem::Move()
{
	float move = 0.0f;

	if (gbControllerMessageShown)
		return;
	m_offsetX = cPreferences::Instance()->GetScreenOffsetX();
	m_offsetY = cPreferences::Instance()->GetScreenOffsetY();
	if (CPad::GetPad(0)->GetDPadUp() || CPad::GetPad(0)->GetAnalogueUpDown() < 0) {
		if (CPad::GetPad(0)->GetDPadUp())
			move = m_speed;
		if (CPad::GetPad(0)->GetAnalogueUpDown() < 0)
			move = CPad::GetPad(0)->GetAnalogueUpDown() * (-1.0f / 32.0f);
		float limit = -34.0f;
		if (m_offsetY > limit)
			m_offsetY -= move;
	}
	if (CPad::GetPad(0)->GetDPadDown() || CPad::GetPad(0)->GetAnalogueUpDown() > 0) {
		if (CPad::GetPad(0)->GetDPadDown())
			move = m_speed;
		if (CPad::GetPad(0)->GetAnalogueUpDown() > 0)
			move = CPad::GetPad(0)->GetAnalogueUpDown() * (1.0f / 32.0f);
		float limit = 34.0f;
		if (m_offsetY < limit)
			m_offsetY += move;
	}
	if (CPad::GetPad(0)->GetDPadLeft() || CPad::GetPad(0)->GetAnalogueLeftRight() < 0) {
		if (CPad::GetPad(0)->GetDPadLeft())
			move = m_speed;
		if (CPad::GetPad(0)->GetAnalogueLeftRight() < 0)
			move = CPad::GetPad(0)->GetAnalogueLeftRight() * (-1.0f / 32.0f);
		float limit = -60.0f;
		if (m_offsetX > limit)
			m_offsetX -= move;
	}
	if (CPad::GetPad(0)->GetDPadRight() || CPad::GetPad(0)->GetAnalogueLeftRight() > 0) {
		if (CPad::GetPad(0)->GetDPadRight())
			move = m_speed;
		if (CPad::GetPad(0)->GetAnalogueLeftRight() > 0)
			move = CPad::GetPad(0)->GetAnalogueLeftRight() * (1.0f / 32.0f);
		float limit = 60.0f;
		if (m_offsetX < limit)
			m_offsetX += move;
	}
	cPreferences::Instance()->SetScreenOffsetX(m_offsetX);
	cPreferences::Instance()->SetScreenOffsetY(m_offsetY);
	int32 x = cPreferences::Instance()->GetScreenOffsetX();
	RsSetScreenOffset(x, cPreferences::Instance()->GetScreenOffsetY());
}
