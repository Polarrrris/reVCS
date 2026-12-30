// Commands of the scripts: Particles. See Script.cpp for the table
#include "commands.h"
#include "flyingdollars.h"

// 0x1EC068: a line of particles that drift down slowly or rise, four steps for each unit of length
void
unk_1EC068(int32 type, const CVector &from, const CVector &step, float length, float size)
{
	RslRGBA colour = { 240, 240, 240, 255 };
	if (length < 1.0f)
		length = 1.0f;
	CVector pos = from;
	int32 num = length * 4.0f;
	for (int32 i = 0; i < num; i++) {
		CParticle::AddParticle((tParticleType)type, pos,
			CVector(CGeneral::GetRandomNumberInRange(-0.02f, 0.02f), CGeneral::GetRandomNumberInRange(-0.02f, 0.02f),
				CGeneral::GetRandomNumberInRange(-0.02f, 0.0f)),
			nil, size, colour);
		CParticle::AddParticle((tParticleType)type, pos,
			CVector(CGeneral::GetRandomNumberInRange(-0.04f, 0.04f), CGeneral::GetRandomNumberInRange(-0.04f, 0.04f),
				CGeneral::GetRandomNumberInRange(0.0f, 0.07f)),
			nil, size, colour);
		CParticle::AddParticle((tParticleType)type, pos,
			CVector(CGeneral::GetRandomNumberInRange(-0.04f, 0.04f), CGeneral::GetRandomNumberInRange(-0.04f, 0.04f),
				CGeneral::GetRandomNumberInRange(0.0f, 0.07f)),
			nil, size, colour);
		pos += step;
	}
}
extern float gParticleValue556; // 0x489EC4, name ours

// 231 ADD_MOVING_PARTICLE_EFFECT
int32
CRunningScript::CommandAddMovingParticleEffect(int32 command)
{
	float x, y, z;
	float radius;
	CollectParameters(&m_nIp, 12);
	x = GET_FLOAT_PARAM(1);
	y = GET_FLOAT_PARAM(2);
	z = GET_FLOAT_PARAM(3);
	z = GetGroundZ(x, y, z);
	float targetX = GET_FLOAT_PARAM(4);
	float targetY = GET_FLOAT_PARAM(5);
	float targetZ = GET_FLOAT_PARAM(6);
	radius = GET_FLOAT_PARAM(7);
	if (radius < 0.0f)
		radius = 0.0f;
	RslRGBA color;
	if (ScriptParams[0] == 17) {
		color.r = ScriptParams[8];
		color.g = ScriptParams[9];
		color.b = ScriptParams[10];
		color.a = 255;
	} else
		*(uint32 *)&color = 0;
	CParticleObject::AddObject(
		ScriptParams[0], CVector(x, y, z), CVector(targetX, targetY, targetZ), radius, ScriptParams[11], color, 1);
	return 0;
}

// 240 REMOVE_PARTICLE_EFFECTS_IN_AREA
int32
CRunningScript::CommandRemoveParticleEffectsInArea(int32 command)
{
	float infX, infY, infZ, supX, supY, supZ;
	CollectParameters(&m_nIp, 6);
	infX = GET_FLOAT_PARAM(0);
	infY = GET_FLOAT_PARAM(1);
	infZ = GET_FLOAT_PARAM(2);
	supX = GET_FLOAT_PARAM(3);
	supY = GET_FLOAT_PARAM(4);
	supZ = GET_FLOAT_PARAM(5);
	CParticleObject *pObject;
	pObject = CParticleObject::pCloseListHead;
	while (pObject) {
		CParticleObject *pNext = pObject->m_pNext;
		if (pObject->IsWithinArea(infX, infY, infZ, supX, supY, supZ))
			pObject->RemoveObject();
		pObject = pNext;
	}
	pObject = CParticleObject::pFarListHead;
	while (pObject) {
		CParticleObject *pNext = pObject->m_pNext;
		if (pObject->IsWithinArea(infX, infY, infZ, supX, supY, supZ))
			pObject->RemoveObject();
		pObject = pNext;
	}
	return 0;
}

// 29F CREATE_SINGLE_PARTICLE
int32
CRunningScript::CommandCreateSingleParticle(int32 command)
{
	CollectParameters(&m_nIp, 8);
	CParticle::AddParticle(
		(tParticleType)ScriptParams[0], GET_VECTOR_PARAM(1), GET_VECTOR_PARAM(4), nil, GET_FLOAT_PARAM(7), 0, 0, 0, 0);
	return 0;
}

// 476 ADD_PARTICLES_ALONG_LINE
int32
CRunningScript::CommandAddParticlesAlongLine(int32 command)
{
	CollectParameters(&m_nIp, 10);
	int32 type = ScriptParams[0];
	CVector from(GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3));
	CVector to(GET_FLOAT_PARAM(4), GET_FLOAT_PARAM(5), GET_FLOAT_PARAM(6));
	float a = GET_FLOAT_PARAM(7);
	float b = GET_FLOAT_PARAM(8);
	CVector dir = to - from;
	dir.Normalise();
	unk_1EC068(type, from, CVector(dir), a, b);
	return 0;
}

// 49F CREATE_FLYING_DOLLARS: names ours: 0 removes them
// name: Sanny Builder library
int32
CRunningScript::CommandSwitchDollarParticle(int32 command)
{
	CollectParameters(&m_nIp, 1);
	if (ScriptParams[0])
		cFlyingDollars::Create();
	else
		cFlyingDollars::Remove();
	return 0;
}

// 4A0 ADD_FLYING_DOLLARS
// name: Sanny Builder library
int32
CRunningScript::CommandAddDollarParticle(int32 command)
{
	CollectParameters(&m_nIp, 8);
	CVector pos(GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3));
	CVector dir(GET_FLOAT_PARAM(4), GET_FLOAT_PARAM(5), GET_FLOAT_PARAM(6));
	uint8 type = ScriptParams[0];
	gpFlyingDollars->Add(type, pos, dir, GET_FLOAT_PARAM(7));
	return 0;
}

// 556 SET_UNK489_EC4: 0.1 instead of 1
// name: Sanny Builder library
int32
CRunningScript::CommandSetNearclipZLimit(int32 command)
{
	CollectParameters(&m_nIp, 1);
	if (ScriptParams[0])
		gParticleValue556 = 0.1f;
	else
		gParticleValue556 = 1.0f;
	return 0;
}
