// Commands of the scripts: HudItems. See Script.cpp for the table
#include "commands.h"
#include "basestring.h"
#include "fontface.h"
#include "empirehud.h"

// 44E HUD_PANEL_SET_VISIBLE
// name: Sanny Builder library
int32
CRunningScript::CommandSetEmpireHudElementVisibleState(int32 command)
{
	CollectParameters(&m_nIp, 2);
	cEmpireHud::Instance()->SetPanelVisible(ScriptParams[0], ScriptParams[1] != 0);
	return 0;
}

// 44F HUD_PANELS_CLEAR
// name: Sanny Builder library
int32
CRunningScript::CommandClearAllEmpireHudElements(int32 command)
{
	cEmpireHud::Instance()->Clear();
	return 0;
}

// 450 HUD_PANEL_SET_POSITION
// name: Sanny Builder library
int32
CRunningScript::CommandSetEmpireHudElementStartPosition(int32 command)
{
	CollectParameters(&m_nIp, 3);
	cEmpireHud::Instance()->SetPanelPosition(ScriptParams[0], ScriptParams[1], ScriptParams[2]);
	return 0;
}

// 451 HUD_PANEL_SET_SIZE
// name: Sanny Builder library
int32
CRunningScript::CommandSetEmpireHudElementSize(int32 command)
{
	CollectParameters(&m_nIp, 3);
	cEmpireHud::Instance()->SetPanelSize(ScriptParams[0], ScriptParams[1], ScriptParams[2]);
	return 0;
}

// 452 HUD_PANEL_SET_COLOUR1
// name: Sanny Builder library
int32
CRunningScript::CommandSetEmpireHudElementBackgroundColour(int32 command)
{
	CollectParameters(&m_nIp, 5);
	cColour colour(ScriptParams[1], ScriptParams[2], ScriptParams[3], ScriptParams[4]);
	cEmpireHud::Instance()->SetPanelColour1(ScriptParams[0], colour);
	return 0;
}

// 453 HUD_PANEL_SET_COLOUR2
// name: Sanny Builder library
int32
CRunningScript::CommandSetEmpireHudElementBorderColour(int32 command)
{
	CollectParameters(&m_nIp, 5);
	cColour colour(ScriptParams[1], ScriptParams[2], ScriptParams[3], ScriptParams[4]);
	cEmpireHud::Instance()->SetPanelColour2(ScriptParams[0], colour);
	return 0;
}

// 454 HUD_PANEL_ADD_TEXT
// name: Sanny Builder library
int32
CRunningScript::CommandAddEmpireHudTextElement(int32 command)
{
	char *text = GetTextParam();
	CollectParameters(&m_nIp, 3);
	int32 index = cEmpireHud::Instance()->AddText(
		ScriptParams[0], base::cStringT<char>(text), ScriptParams[1], ScriptParams[2], 0, -1, -1);
	ScriptParams[0] = index;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 455 HUD_PANEL_ADD_TEXT_WITH_NUMBERS
// name: Sanny Builder library
int32
CRunningScript::CommandAddEmpireHudTextElementWithNumbers(int32 command)
{
	char *text = GetTextParam();
	CollectParameters(&m_nIp, 10);
	int32 index = cEmpireHud::Instance()->AddTextWithNumbers(ScriptParams[0], base::cStringT<char>(text),
		ScriptParams[1], ScriptParams[2], ScriptParams[3], ScriptParams[4], ScriptParams[5], ScriptParams[6],
		ScriptParams[7], ScriptParams[8], ScriptParams[9]);
	ScriptParams[0] = index;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 456 HUD_PANEL_CLEAR
// name: Sanny Builder library
int32
CRunningScript::CommandRemoveEmpireHudElement(int32 command)
{
	CollectParameters(&m_nIp, 1);
	cEmpireHud::Instance()->ClearPanel(ScriptParams[0]);
	return 0;
}

// 457 HUD_TEXT_SET_COLOUR
// name: Sanny Builder library
int32
CRunningScript::CommandSetEmpireHudTextElementColour(int32 command)
{
	CollectParameters(&m_nIp, 5);
	cColour colour(ScriptParams[1], ScriptParams[2], ScriptParams[3], ScriptParams[4]);
	cEmpireHud::Instance()->SetTextColour(ScriptParams[0], colour);
	return 0;
}

// 458 HUD_TEXT_SET_SCALE
// name: Sanny Builder library
int32
CRunningScript::CommandSetEmpireHudTextElementSize(int32 command)
{
	CollectParameters(&m_nIp, 2);
	cEmpireHud::Instance()->SetTextScale(ScriptParams[0], GET_FLOAT_PARAM(1));
	return 0;
}

// 459 HUD_TEXT_SET_VALUE18
// name: Sanny Builder library
int32
CRunningScript::CommandSetEmpireHudTextElementStyle(int32 command)
{
	CollectParameters(&m_nIp, 2);
	cEmpireHud::Instance()->SetFontStyle(ScriptParams[0], ScriptParams[1]);
	return 0;
}

// 45A HUD_TEXT_SET_VALUE14
// name: Sanny Builder library
int32
CRunningScript::CommandSetEmpireHudTextElementAlignment(int32 command)
{
	CollectParameters(&m_nIp, 2);
	cEmpireHud::Instance()->SetJustify(ScriptParams[0], ScriptParams[1]);
	return 0;
}

// 45B HUD_TEXT_SET_POSITION
// name: Sanny Builder library
int32
CRunningScript::CommandSetEmpireHudTextElementPosition(int32 command)
{
	CollectParameters(&m_nIp, 3);
	cEmpireHud::Instance()->SetTextPosition(ScriptParams[0], ScriptParams[1], ScriptParams[2]);
	return 0;
}

// 45C HUD_TEXT_REMOVE
// Sanny Builder library: REMOVE_EMPIRE_HUD_ELEMENT_FIRST
int32
CRunningScript::CommandHudTextRemove(int32 command)
{
	CollectParameters(&m_nIp, 1);
	cEmpireHud::Instance()->RemoveText(ScriptParams[0]);
	return 0;
}

// 45D HUD_TEXT_SET_SHADOW
// Sanny Builder library: SET_EMPIRE_HUD_ELEMENT_BACKGROUND
int32
CRunningScript::CommandHudTextSetShadow(int32 command)
{
	CollectParameters(&m_nIp, 6);
	cColour colour(ScriptParams[2], ScriptParams[3], ScriptParams[4], ScriptParams[5]);
	cEmpireHud::Instance()->SetTextShadow(ScriptParams[0], ScriptParams[1], colour);
	return 0;
}

// 48B HUD_PANEL_ADD_SPRITE
// name: Sanny Builder library
int32
CRunningScript::CommandAddEmpireHudIconElement(int32 command)
{
	char *text = GetTextParam();
	CollectParameters(&m_nIp, 5);
	int32 index = cEmpireHud::Instance()->AddText(ScriptParams[0], base::cStringT<char>(text), ScriptParams[1],
		ScriptParams[2], 1, ScriptParams[3], ScriptParams[4]);
	ScriptParams[0] = index;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 48C HUD_SPRITE_SET_SIZE
// name: Sanny Builder library
int32
CRunningScript::CommandSetEmpireHudIconElementSize(int32 command)
{
	CollectParameters(&m_nIp, 3);
	cEmpireHud::Instance()->SetSpriteSize(ScriptParams[0], ScriptParams[1], ScriptParams[2]);
	return 0;
}
