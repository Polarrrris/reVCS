// Commands of the scripts: Locate. See Script.cpp for the table
#include "commands.h"

// 80 LOCATE_CHAR_ANY_MEANS_2D, 81 LOCATE_CHAR_ON_FOOT_2D, 82 LOCATE_CHAR_IN_CAR_2D, 83
// LOCATE_STOPPED_CHAR_ANY_MEANS_2D, 84 LOCATE_STOPPED_CHAR_ON_FOOT_2D, 85 LOCATE_STOPPED_CHAR_IN_CAR_2D
int32
CRunningScript::CommandLocateCharAnyMeans2d(int32 command)
{
	LocateCharCommand(command, &m_nIp);
	return 0;
}

// 89 LOCATE_CHAR_ANY_MEANS_3D, 8A LOCATE_CHAR_ON_FOOT_3D, 8B LOCATE_CHAR_IN_CAR_3D, 8C
// LOCATE_STOPPED_CHAR_ANY_MEANS_3D, 8D LOCATE_STOPPED_CHAR_ON_FOOT_3D, 8E LOCATE_STOPPED_CHAR_IN_CAR_3D
int32
CRunningScript::CommandLocateCharAnyMeans3d(int32 command)
{
	LocateCharCommand(command, &m_nIp);
	return 0;
}

// 8F LOCATE_CHAR_ANY_MEANS_CHAR_3D, 90 LOCATE_CHAR_ON_FOOT_CHAR_3D, 91 LOCATE_CHAR_IN_CAR_CHAR_3D
int32
CRunningScript::CommandLocateCharAnyMeansChar3d(int32 command)
{
	LocateCharCharCommand(command, &m_nIp);
	return 0;
}

// 86 LOCATE_CHAR_ANY_MEANS_CHAR_2D, 87 LOCATE_CHAR_ON_FOOT_CHAR_2D, 88 LOCATE_CHAR_IN_CAR_CHAR_2D
int32
CRunningScript::CommandLocateCharAnyMeansChar2d(int32 command)
{
	LocateCharCharCommand(command, &m_nIp);
	return 0;
}

// 132 LOCATE_CHAR_ANY_MEANS_CAR_2D, 133 LOCATE_CHAR_ON_FOOT_CAR_2D, 134 LOCATE_CHAR_IN_CAR_CAR_2D, 135
// LOCATE_CHAR_ANY_MEANS_CAR_3D, 136 LOCATE_CHAR_ON_FOOT_CAR_3D, 137 LOCATE_CHAR_IN_CAR_CAR_3D
int32
CRunningScript::CommandLocateCharAnyMeansCar2d(int32 command)
{
	LocateCharCarCommand(command, &m_nIp);
	return 0;
}

// 102 LOCATE_CAR_2D, 103 LOCATE_STOPPED_CAR_2D, 104 LOCATE_CAR_3D, 105 LOCATE_STOPPED_CAR_3D
int32
CRunningScript::CommandLocateCar2d(int32 command)
{
	LocateCarCommand(command, &m_nIp);
	return 0;
}

// 2C1 LOCATE_CHAR_ANY_MEANS_OBJECT_2D, 2C2 LOCATE_CHAR_ON_FOOT_OBJECT_2D, 2C3 LOCATE_CHAR_IN_CAR_OBJECT_2D, 2C4
// LOCATE_CHAR_ANY_MEANS_OBJECT_3D, 2C5 LOCATE_CHAR_ON_FOOT_OBJECT_3D, 2C6 LOCATE_CHAR_IN_CAR_OBJECT_3D
int32
CRunningScript::CommandLocateCharAnyMeansObject2d(int32 command)
{
	LocateCharObjectCommand(command, &m_nIp);
	return 0;
}

// 304 LOCATE_OBJECT_2D, 305 LOCATE_OBJECT_3D
int32
CRunningScript::CommandLocateObject2d(int32 command)
{
	LocateObjectCommand(command, &m_nIp);
	return 0;
}

// 4A2 IS_CHAR_IN_ANGLED_AREA
int32
CRunningScript::CommandIsCharInAngledArea(int32 command)
{
	CharInAngledAreaCheckCommand(command, &m_nIp);
	return 0;
}
