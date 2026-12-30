// Commands of the scripts: Clock. See Script.cpp for the table
#include "commands.h"
extern bool gbClockStopped; // Game.cpp

// 5A GET_TIME_OF_DAY
int32
CRunningScript::CommandGetTimeOfDay(int32 command)
{
	ScriptParams[0] = CClock::GetHours();
	ScriptParams[1] = CClock::GetMinutes();
	StoreParameters(&m_nIp, 2);
	return 0;
}

// 5B SET_TIME_OF_DAY
int32
CRunningScript::CommandSetTimeOfDay(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CClock::SetGameClock(ScriptParams[0], ScriptParams[1]);
	return 0;
}

// 5C GET_MINUTES_TO_TIME_OF_DAY
int32
CRunningScript::CommandGetMinutesToTimeOfDay(int32 command)
{
	CollectParameters(&m_nIp, 2);
	ScriptParams[0] = CClock::GetGameClockMinutesUntil(ScriptParams[0], ScriptParams[1]);
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 108 FORCE_WEATHER
int32
CRunningScript::CommandForceWeather(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CWeather::ForceWeather(ScriptParams[0]);
	return 0;
}

// 109 FORCE_WEATHER_NOW
int32
CRunningScript::CommandForceWeatherNow(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CWeather::ForceWeatherNow(ScriptParams[0]);
	return 0;
}

// 10A RELEASE_WEATHER
int32
CRunningScript::CommandReleaseWeather(int32 command)
{
	CWeather::ReleaseWeather();
	return 0;
}

// 166 STORE_WEATHER
int32
CRunningScript::CommandStoreWeather(int32 command)
{
	CWeather::StoreWeatherState();
	return 0;
}

// 167 RESTORE_WEATHER
int32
CRunningScript::CommandRestoreWeather(int32 command)
{
	CWeather::RestoreWeatherState();
	return 0;
}

// 168 STORE_CLOCK
int32
CRunningScript::CommandStoreClock(int32 command)
{
	CClock::StoreClock();
	return 0;
}

// 169 RESTORE_CLOCK
int32
CRunningScript::CommandRestoreClock(int32 command)
{
	CClock::RestoreClock();
	return 0;
}

// 49B GET_DAYS_PASSED
// name: Sanny Builder library
int32
CRunningScript::CommandGetNumberOfDaysPassed(int32 command)
{
	ScriptParams[0] = CStats::DaysPassed;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 4DE SET_TIME_STOPPED: the clock of the game
// name: Sanny Builder library
int32
CRunningScript::CommandFreezeTime(int32 command)
{
	CollectParameters(&m_nIp, 1);
	if (ScriptParams[0])
		gbClockStopped = true;
	else {
		gbClockStopped = false;
		CClock::ms_nLastClockTick = CTimer::m_snTimeInMilliseconds;
	}
	return 0;
}
