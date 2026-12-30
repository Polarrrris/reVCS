// Commands of the scripts: Maths. See Script.cpp for the table
#include "commands.h"

// 3C GENERATE_RANDOM_FLOAT
int32
CRunningScript::CommandGenerateRandomFloat(int32 command)
{
	int32 *ptr;
	ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
	CGeneral::GetRandomNumber();
	CGeneral::GetRandomNumber();
	CGeneral::GetRandomNumber(); // to make it EXTRA random
	*(float *)ptr = CGeneral::GetRandomNumber() / 65536.0f;
	return 0;
}

// 3D GENERATE_RANDOM_INT
int32
CRunningScript::CommandGenerateRandomInt(int32 command)
{
	int32 *ptr;
	ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
	*ptr = CGeneral::GetRandomNumber();
	return 0;
}

// 131 SQRT
int32
CRunningScript::CommandSqrt(int32 command)
{
	CollectParameters(&m_nIp, 1);
	SET_FLOAT_PARAM(0, Sqrt(GET_FLOAT_PARAM(0)));
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 138 GENERATE_RANDOM_FLOAT_IN_RANGE
int32
CRunningScript::CommandGenerateRandomFloatInRange(int32 command)
{
	CollectParameters(&m_nIp, 2);
	float low = GET_FLOAT_PARAM(0);
	float high = GET_FLOAT_PARAM(1);
	SET_FLOAT_PARAM(0, CGeneral::GetRandomNumberInRange(low, high));
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 139 GENERATE_RANDOM_INT_IN_RANGE
int32
CRunningScript::CommandGenerateRandomIntInRange(int32 command)
{
	CollectParameters(&m_nIp, 2);
	ScriptParams[0] = CGeneral::GetRandomNumberInRange(ScriptParams[0], ScriptParams[1]);
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 1D2 SIN
int32
CRunningScript::CommandSin(int32 command)
{
	CollectParameters(&m_nIp, 1);
	SET_FLOAT_PARAM(0, Sin(DEGTORAD(GET_FLOAT_PARAM(0))));
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 1D3 COS
int32
CRunningScript::CommandCos(int32 command)
{
	CollectParameters(&m_nIp, 1);
	SET_FLOAT_PARAM(0, Cos(DEGTORAD(GET_FLOAT_PARAM(0))));
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 292 CONVERT_METRES_TO_FEET
int32
CRunningScript::CommandConvertMetresToFeet(int32 command)
{
	CollectParameters(&m_nIp, 1);
	SET_FLOAT_PARAM(0, GET_FLOAT_PARAM(0) * FEET_IN_METER);
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 297 CONVERT_METRES_TO_FEET_INT
int32
CRunningScript::CommandConvertMetresToFeetInt(int32 command)
{
	CollectParameters(&m_nIp, 1);
	ScriptParams[0] = ScriptParams[0] * FEET_IN_METER;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 31D GET_DISTANCE_BETWEEN_COORDS_2D
int32
CRunningScript::CommandGetDistanceBetweenCoords2d(int32 command)
{
	float x1, y1, x2, y2;
	CollectParameters(&m_nIp, 4);
	x1 = GET_FLOAT_PARAM(0);
	y1 = GET_FLOAT_PARAM(1);
	x2 = GET_FLOAT_PARAM(2);
	y2 = GET_FLOAT_PARAM(3);
	CVector2D pos1(x1, y1);
	CVector2D pos2(x2, y2);
	CVector2D dist;
	dist = pos1 - pos2;
	SET_FLOAT_PARAM(0, dist.Magnitude());
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 31E GET_DISTANCE_BETWEEN_COORDS_3D
int32
CRunningScript::CommandGetDistanceBetweenCoords3d(int32 command)
{
	float x1, y1, z1, x2, y2, z2;
	CollectParameters(&m_nIp, 6);
	x1 = GET_FLOAT_PARAM(0);
	y1 = GET_FLOAT_PARAM(1);
	z1 = GET_FLOAT_PARAM(2);
	x2 = GET_FLOAT_PARAM(3);
	y2 = GET_FLOAT_PARAM(4);
	z2 = GET_FLOAT_PARAM(5);
	CVector pos1, pos2, dist;
	pos1 = CVector(x1, y1, z1);
	pos2 = CVector(x2, y2, z2);
	dist = pos1 - pos2;
	SET_FLOAT_PARAM(0, dist.Magnitude());
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 372 GET_DOT_PRODUCT_2D
int32
CRunningScript::CommandGetDotProduct2d(int32 command)
{
	CollectParameters(&m_nIp, 4);
	SET_FLOAT_PARAM(0,
		DotProduct2D(
			CVector2D(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1)), CVector2D(GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3))));
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 373 GET_DOT_PRODUCT_3D
int32
CRunningScript::CommandGetDotProduct3d(int32 command)
{
	CollectParameters(&m_nIp, 6);
	SET_FLOAT_PARAM(0, DotProduct(GET_VECTOR_PARAM(0), GET_VECTOR_PARAM(3)));
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 3EE GET_ANGLE_BETWEEN_POINTS
int32
CRunningScript::CommandGetAngleBetweenPoints(int32 command)
{
	CollectParameters(&m_nIp, 4);
	float angle =
		CGeneral::GetAngleBetweenPoints(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3));
	SET_FLOAT_PARAM(0, angle);
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 48D SET_BITS
// Sanny Builder library: BIT_OR
int32
CRunningScript::CommandSetBits(int32 command)
{
	CollectParameters(&m_nIp, 2);
	ScriptParams[0] = ScriptParams[1] = ScriptParams[1] | ScriptParams[0];
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 48E CLEAR_BITS: of the second number those of the first
// Sanny Builder library: BIT_AND
int32
CRunningScript::CommandClearBits(int32 command)
{
	CollectParameters(&m_nIp, 2);
	ScriptParams[0] = ScriptParams[1] = ScriptParams[1] & ~ScriptParams[0];
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 48F ARE_BITS_SET
// name: Sanny Builder library
int32
CRunningScript::CommandIsAnyBitSet(int32 command)
{
	CollectParameters(&m_nIp, 2);
	if (ScriptParams[1] & ScriptParams[0]) {
		UpdateCompareFlag(true);
		return 0;
	}
	UpdateCompareFlag(false);
	return 0;
}
