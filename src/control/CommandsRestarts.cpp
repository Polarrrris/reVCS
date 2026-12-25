// Commands of the scripts: Restarts. See Script.cpp for the table
#include "commands.h"

// CB ADD_HOSPITAL_RESTART
int32 CRunningScript::CommandAddHospitalRestart(int32 command)
{
	float x, y, z;
	CollectParameters(&m_nIp, 4);
	x = GET_FLOAT_PARAM(0);
	y = GET_FLOAT_PARAM(1);
	z = GET_FLOAT_PARAM(2);
	z = GetGroundZ(x, y, z);
	CRestart::AddHospitalRestartPoint(CVector(x, y, z), GET_FLOAT_PARAM(3));
	return 0;
}

// CC ADD_POLICE_RESTART
int32 CRunningScript::CommandAddPoliceRestart(int32 command)
{
	float x, y, z;
	CollectParameters(&m_nIp, 4);
	x = GET_FLOAT_PARAM(0);
	y = GET_FLOAT_PARAM(1);
	z = GET_FLOAT_PARAM(2);
	z = GetGroundZ(x, y, z);
	CRestart::AddPoliceRestartPoint(CVector(x, y, z), GET_FLOAT_PARAM(3));
	return 0;
}

// CD OVERRIDE_NEXT_RESTART
int32 CRunningScript::CommandOverrideNextRestart(int32 command)
{
	float x, y, z;
	CollectParameters(&m_nIp, 4);
	x = GET_FLOAT_PARAM(0);
	y = GET_FLOAT_PARAM(1);
	z = GET_FLOAT_PARAM(2);
	z = GetGroundZ(x, y, z);
	CRestart::OverrideNextRestart(CVector(x, y, z), GET_FLOAT_PARAM(3));
	return 0;
}

//@@TODO
