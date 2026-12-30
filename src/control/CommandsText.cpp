// Commands of the scripts: Text. See Script.cpp for the table
#include "commands.h"

// 55 PRINT_BIG
int32
CRunningScript::CommandPrintBig(int32 command)
{
	uint16 *text;
	text = GetTextByKeyFromScript();
	CollectParameters(&m_nIp, 2);
	CMessages::AddBigMessage(text, ScriptParams[0], ScriptParams[1] - 1);
	return 0;
}

// 56 PRINT
int32
CRunningScript::CommandPrint(int32 command)
{
	uint16 *text;
	text = GetTextByKeyFromScript();
	CollectParameters(&m_nIp, 2);
	CMessages::AddMessage(text, ScriptParams[0], ScriptParams[1]);
	return 0;
}

// 57 PRINT_NOW
int32
CRunningScript::CommandPrintNow(int32 command)
{
	uint16 *text;
	text = GetTextByKeyFromScript();
	CollectParameters(&m_nIp, 2);
	CMessages::AddMessageJumpQ(text, ScriptParams[0], ScriptParams[1], false, true);
	return 0;
}

// 58 PRINT_SOON
int32
CRunningScript::CommandPrintSoon(int32 command)
{
	uint16 *text;
	text = GetTextByKeyFromScript();
	CollectParameters(&m_nIp, 2);
	CMessages::AddMessageSoon(text, ScriptParams[0], ScriptParams[1]);
	return 0;
}

// 59 CLEAR_PRINTS
int32
CRunningScript::CommandClearPrints(int32 command)
{
	CMessages::ClearMessages();
	return 0;
}

// 11D PRINT_WITH_NUMBER_BIG
int32
CRunningScript::CommandPrintWithNumberBig(int32 command)
{
	uint16 *text;
	text = GetTextByKeyFromScript();
	CollectParameters(&m_nIp, 3);
	CMessages::AddBigMessageWithNumber(text, ScriptParams[1], ScriptParams[2] - 1, ScriptParams[0], -1, -1, -1, -1, -1);
	return 0;
}

// 11E PRINT_WITH_NUMBER
int32
CRunningScript::CommandPrintWithNumber(int32 command)
{
	uint16 *text;
	text = GetTextByKeyFromScript();
	CollectParameters(&m_nIp, 3);
	CMessages::AddMessageWithNumber(text, ScriptParams[1], ScriptParams[2], ScriptParams[0], -1, -1, -1, -1, -1);
	return 0;
}

// 11F PRINT_WITH_NUMBER_NOW
int32
CRunningScript::CommandPrintWithNumberNow(int32 command)
{
	uint16 *text;
	text = GetTextByKeyFromScript();
	CollectParameters(&m_nIp, 3);
	CMessages::AddMessageJumpQWithNumber(
		text, ScriptParams[1], ScriptParams[2], ScriptParams[0], -1, -1, -1, -1, -1, 1);
	return 0;
}

// 120 PRINT_WITH_NUMBER_SOON
int32
CRunningScript::CommandPrintWithNumberSoon(int32 command)
{
	uint16 *text;
	text = GetTextByKeyFromScript();
	CollectParameters(&m_nIp, 3);
	CMessages::AddMessageSoonWithNumber(text, ScriptParams[1], ScriptParams[2], ScriptParams[0], -1, -1, -1, -1, -1);
	return 0;
}

// 143 PRINT_BIG_Q
int32
CRunningScript::CommandPrintBigQ(int32 command)
{
	uint16 *text;
	text = GetTextByKeyFromScript();
	CollectParameters(&m_nIp, 2);
	CMessages::AddBigMessageQ(text, ScriptParams[0], ScriptParams[1] - 1);
	return 0;
}

// 144 PRINT_WITH_NUMBER_BIG_Q
int32
CRunningScript::CommandPrintWithNumberBigQ(int32 command)
{
	uint16 *text;
	text = GetTextByKeyFromScript();
	CollectParameters(&m_nIp, 3);
	CMessages::AddBigMessageWithNumberQ(
		text, ScriptParams[1], ScriptParams[2] - 1, ScriptParams[0], -1, -1, -1, -1, -1);
	return 0;
}

// 1AD MESSAGE_WAIT
int32
CRunningScript::CommandMessageWait(int32 command)
{
	CollectParameters(&m_nIp, 2);
	m_nWakeTime = CTimer::GetTimeInMilliseconds() + ScriptParams[0];
	if (ScriptParams[1] != 0)
		m_bSkipWakeTime = true;
	return 1;
}

// 1D8 PRINT_WITH_2_NUMBERS
int32
CRunningScript::CommandPrintWith2Numbers(int32 command)
{
	uint16 *text;
	text = GetTextByKeyFromScript();
	CollectParameters(&m_nIp, 4);
	CMessages::AddMessageWithNumber(
		text, ScriptParams[2], ScriptParams[3], ScriptParams[0], ScriptParams[1], -1, -1, -1, -1);
	return 0;
}

// 1D9 PRINT_WITH_2_NUMBERS_NOW
int32
CRunningScript::CommandPrintWith2NumbersNow(int32 command)
{
	uint16 *text;
	text = GetTextByKeyFromScript();
	CollectParameters(&m_nIp, 4);
	CMessages::AddMessageJumpQWithNumber(
		text, ScriptParams[2], ScriptParams[3], ScriptParams[0], ScriptParams[1], -1, -1, -1, -1, 1);
	return 0;
}

// 1DA PRINT_WITH_2_NUMBERS_SOON
int32
CRunningScript::CommandPrintWith2NumbersSoon(int32 command)
{
	uint16 *text;
	text = GetTextByKeyFromScript();
	CollectParameters(&m_nIp, 4);
	CMessages::AddMessageSoonWithNumber(
		text, ScriptParams[2], ScriptParams[3], ScriptParams[0], ScriptParams[1], -1, -1, -1, -1);
	return 0;
}

// 1DB PRINT_WITH_3_NUMBERS
int32
CRunningScript::CommandPrintWith3Numbers(int32 command)
{
	uint16 *text;
	text = GetTextByKeyFromScript();
	CollectParameters(&m_nIp, 5);
	CMessages::AddMessageWithNumber(
		text, ScriptParams[3], ScriptParams[4], ScriptParams[0], ScriptParams[1], ScriptParams[2], -1, -1, -1);
	return 0;
}

// 1DC PRINT_WITH_3_NUMBERS_NOW
int32
CRunningScript::CommandPrintWith3NumbersNow(int32 command)
{
	uint16 *text;
	text = GetTextByKeyFromScript();
	CollectParameters(&m_nIp, 5);
	CMessages::AddMessageJumpQWithNumber(
		text, ScriptParams[3], ScriptParams[4], ScriptParams[0], ScriptParams[1], ScriptParams[2], -1, -1, -1, 1);
	return 0;
}

// 1DD PRINT_WITH_4_NUMBERS
int32
CRunningScript::CommandPrintWith4Numbers(int32 command)
{
	uint16 *text;
	text = GetTextByKeyFromScript();
	CollectParameters(&m_nIp, 6);
	CMessages::AddMessageWithNumber(text, ScriptParams[4], ScriptParams[5], ScriptParams[0], ScriptParams[1],
		ScriptParams[2], ScriptParams[3], -1, -1);
	return 0;
}

// 1DE PRINT_WITH_6_NUMBERS
int32
CRunningScript::CommandPrintWith6Numbers(int32 command)
{
	uint16 *text;
	text = GetTextByKeyFromScript();
	CollectParameters(&m_nIp, 8);
	CMessages::AddMessageWithNumber(text, ScriptParams[6], ScriptParams[7], ScriptParams[0], ScriptParams[1],
		ScriptParams[2], ScriptParams[3], ScriptParams[4], ScriptParams[5]);
	return 0;
}

// 203 DISPLAY_TEXT
int32
CRunningScript::CommandDisplayText(int32 command)
{
	uint16 *text;
	CollectParameters(&m_nIp, 2);
	text = GetTextByKeyFromScript();
	if (CTheScripts::NumberOfIntroTextLinesThisFrame >= MAX_NUM_INTRO_TEXT_LINES)
		return 0;
	CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_fAtX = GET_FLOAT_PARAM(0);
	CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_fAtY = GET_FLOAT_PARAM(1);
	CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_bTextBeforeFade = false;
	int32 len = 0;
	while (text[len])
		len++;
	if (len >= SCRIPT_TEXT_MAX_LENGTH) {
		text[SCRIPT_TEXT_MAX_LENGTH - 1] = 0;
		len = SCRIPT_TEXT_MAX_LENGTH - 1;
	}
	int32 i;
	for (i = 0; i < len; i++)
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_Text[i] = text[i];
	for (; i < SCRIPT_TEXT_MAX_LENGTH; i++)
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_Text[i] = 0;
	++CTheScripts::NumberOfIntroTextLinesThisFrame;
	return 0;
}

// 204 SET_TEXT_SCALE
int32
CRunningScript::CommandSetTextScale(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_fScaleX = GET_FLOAT_PARAM(0);
	CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_fScaleY = GET_FLOAT_PARAM(1);
	return 0;
}

// 205 SET_TEXT_COLOUR
int32
CRunningScript::CommandSetTextColour(int32 command)
{
	CRGBA color;
	CollectParameters(&m_nIp, 4);
	color = CRGBA(ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3]);
	CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_sColor = color;
	return 0;
}

// 206 SET_TEXT_JUSTIFY
int32
CRunningScript::CommandSetTextJustify(int32 command)
{
	CollectParameters(&m_nIp, 1);
	if (ScriptParams[0] != 0)
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_bJustify = true;
	else
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_bJustify = false;
	return 0;
}

// 207 SET_TEXT_CENTRE
int32
CRunningScript::CommandSetTextCentre(int32 command)
{
	CollectParameters(&m_nIp, 1);
	if (ScriptParams[0] != 0)
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_bCentered = true;
	else
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_bCentered = false;
	return 0;
}

// 208 SET_TEXT_WRAPX
int32
CRunningScript::CommandSetTextWrapx(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_fWrapX = GET_FLOAT_PARAM(0);
	if (CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_fWrapX > 480.0f)
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_fWrapX = 480.0f;
	return 0;
}

// 209 SET_TEXT_BACKGROUND
int32
CRunningScript::CommandSetTextBackground(int32 command)
{
	CollectParameters(&m_nIp, 1);
	if (ScriptParams[0] != 0)
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_bBackground = true;
	else
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_bBackground = false;
	return 0;
}

// 20A SET_TEXT_PROPORTIONAL
int32
CRunningScript::CommandSetTextProportional(int32 command)
{
	CollectParameters(&m_nIp, 1);
	if (ScriptParams[0] != 0)
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_bTextProportional = true;
	else
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_bTextProportional = false;
	return 0;
}

// 21E PRINT_WITH_2_NUMBERS_BIG
int32
CRunningScript::CommandPrintWith2NumbersBig(int32 command)
{
	uint16 *text;
	text = GetTextByKeyFromScript();
	CollectParameters(&m_nIp, 4);
	CMessages::AddBigMessageWithNumber(
		text, ScriptParams[2], ScriptParams[3] - 1, ScriptParams[0], ScriptParams[1], -1, -1, -1, -1);
	return 0;
}

// 21F PRINT_WITH_3_NUMBERS_BIG
int32
CRunningScript::CommandPrintWith3NumbersBig(int32 command)
{
	uint16 *text;
	text = GetTextByKeyFromScript();
	CollectParameters(&m_nIp, 5);
	CMessages::AddBigMessageWithNumber(
		text, ScriptParams[3], ScriptParams[4] - 1, ScriptParams[0], ScriptParams[1], ScriptParams[2], -1, -1, -1);
	return 0;
}

// 226 PRINT_STRING_IN_STRING_NOW
int32
CRunningScript::CommandPrintStringInStringNow(int32 command)
{
	uint16 *source = GetTextByKeyFromScript();
	uint16 *pstr = GetTextByKeyFromScript();
	CollectParameters(&m_nIp, 2);
	CMessages::AddMessageJumpQWithString(source, ScriptParams[0], ScriptParams[1], pstr);
	return 0;
}

// 25D CLEAR_THIS_PRINT
int32
CRunningScript::CommandClearThisPrint(int32 command)
{
	uint16 *text = GetTextByKeyFromScript();
	CMessages::ClearThisPrint(text);
	return 0;
}

// 25E CLEAR_THIS_BIG_PRINT
int32
CRunningScript::CommandClearThisBigPrint(int32 command)
{
	uint16 *text = GetTextByKeyFromScript();
	CMessages::ClearThisBigPrint(text);
	return 0;
}

// 266 SET_TEXT_RIGHT_JUSTIFY
int32
CRunningScript::CommandSetTextRightJustify(int32 command)
{
	CollectParameters(&m_nIp, 1);
	if (ScriptParams[0] != 0)
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_bRightJustify = true;
	else
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_bRightJustify = false;
	return 0;
}

// 267 PRINT_HELP
int32
CRunningScript::CommandPrintHelp(int32 command)
{
	uint16 *text = GetTextByKeyFromScript();
	CHud::Instance()->SetHelpMessage(text, false, false, true);
	return 0;
}

// 268 CLEAR_HELP
int32
CRunningScript::CommandClearHelp(int32 command)
{
	CHud::Instance()->SetLastPrintForeverString(nil);
	CHud::Instance()->SetHelpMessage(nil, false, false, true);
	return 0;
}

// 26C CLEAR_SMALL_PRINTS
int32
CRunningScript::CommandClearSmallPrints(int32 command)
{
	CMessages::ClearSmallMessagesOnly();
	CHud::Instance()->ClearSmallMessages();
	return 0;
}

// 270 USE_TEXT_COMMANDS
int32
CRunningScript::CommandUseTextCommands(int32 command)
{
	CollectParameters(&m_nIp, 1);
	if (ScriptParams[0] != 0)
		CTheScripts::UseTextCommands = 2;
	else
		CTheScripts::UseTextCommands = 1;
	return 0;
}

// 2B1 DISPLAY_TEXT_WITH_NUMBER
int32
CRunningScript::CommandDisplayTextWithNumber(int32 command)
{
	CollectParameters(&m_nIp, 2);
	uint16 *text = GetTextByKeyFromScript();
	CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_fAtX = GET_FLOAT_PARAM(0);
	CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_fAtY = GET_FLOAT_PARAM(1);
	CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_bTextBeforeFade = false;
	CollectParameters(&m_nIp, 1);
	if (CTheScripts::NumberOfIntroTextLinesThisFrame >= MAX_NUM_INTRO_TEXT_LINES)
		return 0;
	CMessages::InsertNumberInString(text, ScriptParams[0], -1, -1, -1, -1, -1,
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_Text);
	CTheScripts::NumberOfIntroTextLinesThisFrame++;
	return 0;
}

// 2B2 DISPLAY_TEXT_WITH_2_NUMBERS
int32
CRunningScript::CommandDisplayTextWith2Numbers(int32 command)
{
	CollectParameters(&m_nIp, 2);
	uint16 *text = GetTextByKeyFromScript();
	CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_fAtX = GET_FLOAT_PARAM(0);
	CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_fAtY = GET_FLOAT_PARAM(1);
	CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_bTextBeforeFade = false;
	CollectParameters(&m_nIp, 2);
	if (CTheScripts::NumberOfIntroTextLinesThisFrame >= MAX_NUM_INTRO_TEXT_LINES)
		return 0;
	CMessages::InsertNumberInString(text, ScriptParams[0], ScriptParams[1], -1, -1, -1, -1,
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_Text);
	CTheScripts::NumberOfIntroTextLinesThisFrame++;
	return 0;
}

// 323 PRINT_HELP_FOREVER
int32
CRunningScript::CommandPrintHelpForever(int32 command)
{
	uint16 *text = GetTextByKeyFromScript();
	CHud::Instance()->SetHelpMessage(text, false, true, true);
	if (text != CHud::Instance()->GetLastPrintForeverString()) {
		CHud::Instance()->SetLastPrintForeverString(text);
		DMAudio.PlayFrontEndSound(SOUND_HUD, 0);
	}
	return 0;
}

// 3C2 CLEAR_BIG_MESSAGES
int32
CRunningScript::CommandClearBigMessages(int32 command)
{
	CMessages::ClearBigMessagesOnly();
	CHud::Instance()->ClearBigMessagesExcept(2, 2);
	CGarages::MessageEndTime = CGarages::MessageStartTime;
	return 0;
}

// 3D3 PRINT_HELP_ALWAYS
int32
CRunningScript::CommandPrintHelpAlways(int32 command)
{
	CHud::Instance()->SetAlwaysAllowHelpText(true);
	uint16 *text = GetTextByKeyFromScript();
	CHud::Instance()->SetHelpMessage(text, false, false, true);
	return 0;
}

// 3D4 PRINT_HELP_FOREVER_ALWAYS
int32
CRunningScript::CommandPrintHelpForeverAlways(int32 command)
{
	CHud::Instance()->SetAlwaysAllowHelpText(true);
	uint16 *text = GetTextByKeyFromScript();
	CHud::Instance()->SetHelpMessage(text, false, true, true);
	return 0;
}

// 3EA PRINT_NOW_IF_SUBTITLES
// Sanny Builder library: PRINT_SUBTITLE_NOW
int32
CRunningScript::CommandPrintNowIfSubtitles(int32 command)
{
	uint16 *text;
	text = GetTextByKeyFromScript();
	CollectParameters(&m_nIp, 2);
	if (cPreferences::Instance()->GetSubtitles())
		CMessages::AddMessageJumpQ(text, ScriptParams[0], ScriptParams[1], false, true);
	else
		CMessages::AddToPreviousBriefArray(text, -1, -1, -1, -1, -1, -1, nil);
	return 0;
}

// 3EB PRINT_NOW_IF_SUBTITLES_AFTER_FADE
// Sanny Builder library: PRINT_SUBTITLE_NOW_OVERRIDE_FADE
int32
CRunningScript::CommandPrintNowIfSubtitlesAfterFade(int32 command)
{
	uint16 *text;
	text = GetTextByKeyFromScript();
	CollectParameters(&m_nIp, 2);
	if (cPreferences::Instance()->GetSubtitles())
		CMessages::AddMessageJumpQ(text, ScriptParams[0], ScriptParams[1], true, true);
	else
		CMessages::AddToPreviousBriefArray(text, -1, -1, -1, -1, -1, -1, nil);
	return 0;
}

// 3EC PRINT_NOW_NO_BRIEF
// Sanny Builder library: PRINT_SUBTITLE_NOW_NO_BRIEF
int32
CRunningScript::CommandPrintNowNoBrief(int32 command)
{
	uint16 *text;
	text = GetTextByKeyFromScript();
	CollectParameters(&m_nIp, 2);
	CMessages::AddMessageJumpQ(text, ScriptParams[0], ScriptParams[1], false, false);
	return 0;
}

// 3ED PRINT_WITH_NUMBER_NOW_NO_BRIEF
int32
CRunningScript::CommandPrintWithNumberNowNoBrief(int32 command)
{
	uint16 *text;
	text = GetTextByKeyFromScript();
	CollectParameters(&m_nIp, 3);
	CMessages::AddMessageJumpQWithNumber(
		text, ScriptParams[1], ScriptParams[2], ScriptParams[0], -1, -1, -1, -1, -1, false);
	return 0;
}

// 3F4 PRINT_WITH_2_NUMBERS_NOW_NO_BRIEF
int32
CRunningScript::CommandPrintWith2NumbersNowNoBrief(int32 command)
{
	uint16 *text;
	text = GetTextByKeyFromScript();
	CollectParameters(&m_nIp, 4);
	CMessages::AddMessageJumpQWithNumber(
		text, ScriptParams[2], ScriptParams[3], ScriptParams[0], ScriptParams[1], -1, -1, -1, -1, false);
	return 0;
}

// 406 PRINT_HELP_NO_BRIEF
int32
CRunningScript::CommandPrintHelpNoBrief(int32 command)
{
	uint16 *text;
	text = GetTextByKeyFromScript();
	CHud::Instance()->SetHelpMessage(text, false, false, false);
	return 0;
}

// 407 PRINT_HELP_FOREVER_NO_BRIEF
int32
CRunningScript::CommandPrintHelpForeverNoBrief(int32 command)
{
	uint16 *text;
	text = GetTextByKeyFromScript();
	CHud::Instance()->SetHelpMessage(text, false, true, false);
	return 0;
}

// 408 PRINT_HELP_ALWAYS_NO_BRIEF
int32
CRunningScript::CommandPrintHelpAlwaysNoBrief(int32 command)
{
	uint16 *text;
	CHud::Instance()->SetAlwaysAllowHelpText(true);
	text = GetTextByKeyFromScript();
	CHud::Instance()->SetHelpMessage(text, false, false, false);
	return 0;
}

// 409 PRINT_HELP_FOREVER_ALWAYS_NO_BRIEF
int32
CRunningScript::CommandPrintHelpForeverAlwaysNoBrief(int32 command)
{
	uint16 *text;
	CHud::Instance()->SetAlwaysAllowHelpText(true);
	text = GetTextByKeyFromScript();
	CHud::Instance()->SetHelpMessage(text, false, true, false);
	return 0;
}

// 1F, 20 ARE_STRINGS_EQUAL (name ours; IS_FLOAT_VAR_EQUAL_TO_NUMBER and IS_FLOAT_LVAR_EQUAL_TO_NUMBER in LCS)
int32
CRunningScript::CommandAreStringsEqual(int32 command)
{
	char *str1 = GetTextParam();
	char *str2 = GetTextParam();
	UpdateCompareFlag(strcmp(str1, str2) == 0);
	return 0;
}

// 40D SET_TEXT_LABEL_NUMBER: writes a number with leading zeros into a text of the script
int32
CRunningScript::CommandSetTextLabelNumber(int32 command)
{
	char *label = GetTextParam();
	CollectParameters(&m_nIp, 3);
	int32 number = ScriptParams[0];
	int32 digits = ScriptParams[1];
	char *p = label + digits + ScriptParams[2];
	for (int32 i = 0; i < digits; i++) {
		*--p = number % 10 + '0';
		number /= 10;
	}
	return 0;
}

// 40E COPY_TEXT_LABEL
int32
CRunningScript::CommandCopyTextLabel(int32 command)
{
	char *dst = GetTextParam();
	char *src = GetTextParam();
	strcpy(dst, src);
	return 0;
}

// 40F GET_TEXT_LENGTH
// name: Sanny Builder library
int32
CRunningScript::CommandGetStringLength(int32 command)
{
	uint16 *text = GetTextByKeyFromScript();
	ScriptParams[0] = 0;
	while (*text) {
		ScriptParams[0]++;
		text++;
	}
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 4CD DISPLAY_ZONE_NAME: name ours: a text in the place of the name of the zone
// Sanny Builder library: SET_AREA_NAME
int32
CRunningScript::CommandDisplayZoneName(int32 command)
{
	uint16 *text = GetTextByKeyFromScript();
	CollectParameters(&m_nIp, 1);
	if (ScriptParams[0]) {
		CHud::Instance()->SetScriptZoneName((int32)text);
		CUserDisplay::PlaceName.Display();
		CHud::Instance()->m_ZoneState = 1;
	} else {
		CHud::Instance()->SetScriptZoneName(0);
		CUserDisplay::PlaceName.Display();
		CHud::Instance()->SetLastZoneName(CHud::Instance()->GetZoneName());
		CHud::Instance()->m_ZoneState = 3;
	}
	return 0;
}

// 4F7 DISPLAY_TEXT_BEFORE_FADE: like DISPLAY_TEXT
// Sanny Builder library: DISPLAY_TEXT_WITHOUT_HIGHLIGHTING_GXT
int32
CRunningScript::CommandDisplayTextBeforeFade(int32 command)
{
	CollectParameters(&m_nIp, 2);
	uint16 *text = GetTextByKeyFromScript();
	if (CTheScripts::NumberOfIntroTextLinesThisFrame >= MAX_NUM_INTRO_TEXT_LINES)
		return 0;
	CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_fAtX = GET_FLOAT_PARAM(0);
	CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_fAtY = GET_FLOAT_PARAM(1);
	CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_bTextBeforeFade = true;
	int32 len = 0;
	while (text[len])
		len++;
	if (len >= SCRIPT_TEXT_MAX_LENGTH) {
		text[SCRIPT_TEXT_MAX_LENGTH - 1] = 0;
		len = SCRIPT_TEXT_MAX_LENGTH - 1;
	}
	int32 i;
	for (i = 0; i < len; i++)
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_Text[i] = text[i];
	for (; i < SCRIPT_TEXT_MAX_LENGTH; i++)
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_Text[i] = 0;
	++CTheScripts::NumberOfIntroTextLinesThisFrame;
	return 0;
}

// 54A SET_TEXT_FONT_STYLE
// name: Sanny Builder library
int32
CRunningScript::CommandSetTextFont(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_nFont = ScriptParams[0];
	return 0;
}
