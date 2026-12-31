// The particles and sounds that an object shows when it is damaged or destroyed (CObject::BreakEffect). In LCS a part
// of CObject::ObjectDamage; names of the file and the functions ours
#include "formats.h"
#include "object.h"
#include "particle.h"
#include "general.h"
#include "audio_enums.h"
#include "audioscriptobject.h"
#include "camera.h"

static uint8 nFrameGen = 0;

// glass, 9
void
BreakEffect9(CVector pos, CObject *object, float amount)
{
	RslRGBA colours[2] = { { 144, 173, 196, 100 }, { 142, 190, 198, 120 } };
	amount *= 0.0002f;
	for (int32 i = 0; i < 10; i++) {
		CVector dir;
		dir.x = CGeneral::GetRandomNumberInRange(-0.35f, 0.35f);
		dir.y = CGeneral::GetRandomNumberInRange(-0.35f, 0.35f);
		dir.z = amount + CGeneral::GetRandomNumberInRange(0.1f, 0.25f);
		int32 rotationSpeed = CGeneral::GetRandomNumberInRange(-40, 40);
		int32 frame = ++nFrameGen & 3;
		float size = CGeneral::GetRandomNumberInRange(0.01f, 0.05f);
		const RslRGBA &colour = nFrameGen & 1 ? colours[0] : colours[1];
		CParticle::AddParticle(PARTICLE_CAR_DEBRIS, pos, dir, nil, size, colour, rotationSpeed, 0, frame, 0);
	}
	PlayOneShotScriptObject(SCRIPT_SOUND_GLASS_LIGHT_BREAK, pos, (uint32)object);
}

// glass, 10
void
BreakEffect10(CVector pos, CObject *object, float amount)
{
	RslRGBA colours[2] = { { 144, 173, 196, 100 }, { 142, 190, 198, 120 } };
	amount *= 0.0002f;
	for (int32 i = 0; i < 10; i++) {
		CVector dir;
		dir.x = CGeneral::GetRandomNumberInRange(-0.35f, 0.35f);
		dir.y = CGeneral::GetRandomNumberInRange(-0.35f, 0.35f);
		dir.z = amount + CGeneral::GetRandomNumberInRange(0.1f, 0.25f);
		int32 rotationSpeed = CGeneral::GetRandomNumberInRange(-40, 40);
		int32 frame = ++nFrameGen & 3;
		float size = CGeneral::GetRandomNumberInRange(0.01f, 0.05f);
		const RslRGBA &colour = nFrameGen & 1 ? colours[0] : colours[1];
		CParticle::AddParticle(PARTICLE_CAR_DEBRIS, pos, dir, nil, size, colour, rotationSpeed, 0, frame, 0);
	}
	PlayOneShotScriptObject(SCRIPT_SOUND_GLASS_LIGHT_BREAK, pos, (uint32)object);
}

// red and white pieces, like the traffic cone of LCS
void
RedWhiteDebris(CVector pos, CObject *object, float amount)
{
	RslRGBA colours[2] = { { 200, 0, 0, 255 }, { 200, 200, 200, 255 } };
	amount *= 0.0002f;
	for (int32 i = 0; i < 10; i++) {
		CVector dir;
		dir.x = CGeneral::GetRandomNumberInRange(-0.35f, 0.35f);
		dir.y = CGeneral::GetRandomNumberInRange(-0.35f, 0.35f);
		dir.z = amount + CGeneral::GetRandomNumberInRange(0.1f, 0.25f);
		int32 rotationSpeed = CGeneral::GetRandomNumberInRange(-40, 40);
		int32 frame = ++nFrameGen & 3;
		float size = CGeneral::GetRandomNumberInRange(0.02f, 0.2f);
		const RslRGBA &colour = nFrameGen & 1 ? colours[0] : colours[1];
		CParticle::AddParticle(PARTICLE_CAR_DEBRIS, pos, dir, nil, size, colour, rotationSpeed, 0, frame, 0);
	}
}

void
BreakEffect1(CVector pos, CObject *object, float amount)
{
	RedWhiteDebris(pos, object, amount);
	PlayOneShotScriptObject(SCRIPT_SOUND_TIRE_COLLISION, pos, (uint32)object);
}

void
BreakEffect2(CVector pos, CObject *object, float amount)
{
	const RslRGBA grey = { 128, 128, 128, 255 };
	amount *= 0.0002f;
	for (int32 i = 0; i < 45; i++) {
		CVector dir;
		dir.x = CGeneral::GetRandomNumberInRange(-0.35f, 0.35f);
		dir.y = CGeneral::GetRandomNumberInRange(-0.35f, 0.35f);
		dir.z = amount + CGeneral::GetRandomNumberInRange(0.1f, 0.25f);
		int32 rotationSpeed = CGeneral::GetRandomNumberInRange(-40, 40);
		int32 frame = ++nFrameGen & 3;
		float size = CGeneral::GetRandomNumberInRange(0.02f, 0.2f);
		float factor = CGeneral::GetRandomNumberInRange(0.5f, 1.0f);
		RslRGBA colour = grey;
		colour.r *= factor;
		colour.g *= factor;
		colour.b *= factor;
		CParticle::AddParticle(PARTICLE_CAR_DEBRIS, pos, dir, nil, size, colour, rotationSpeed, 0, frame, 0);
	}
	PlayOneShotScriptObject(SCRIPT_SOUND_BOX_DESTROYED_1, pos, (uint32)object);
}

void
BreakEffect3(CVector pos, CObject *object, float amount)
{
	const RslRGBA grey = { 128, 128, 128, 255 };
	amount *= 0.0002f;
	for (int32 i = 0; i < 20; i++) {
		CVector dir;
		dir.x = CGeneral::GetRandomNumberInRange(-0.35f, 0.35f);
		dir.y = CGeneral::GetRandomNumberInRange(-0.35f, 0.35f);
		dir.z = amount + CGeneral::GetRandomNumberInRange(0.1f, 0.25f);
		int32 rotationSpeed = CGeneral::GetRandomNumberInRange(-40, 40);
		int32 frame = ++nFrameGen & 3;
		float size = CGeneral::GetRandomNumberInRange(0.01f, 0.04f);
		float factor = CGeneral::GetRandomNumberInRange(0.5f, 1.0f);
		RslRGBA colour = grey;
		colour.r *= factor;
		colour.g *= factor;
		colour.b *= factor;
		CParticle::AddParticle(PARTICLE_CAR_DEBRIS, pos, dir, nil, size, colour, rotationSpeed, 0, frame, 0);
	}
	PlayOneShotScriptObject(SCRIPT_SOUND_BOX_DESTROYED_1, pos, (uint32)object);
}

// newspaper stand
void
BreakEffect5(CVector pos, CObject *object, float amount)
{
	RslRGBA colours[2] = { { 255, 255, 255, 255 }, { 255, 255, 255, 255 } };
	amount *= 0.0002f;
	for (int32 i = 0; i < 16; i++) {
		CVector dir;
		dir.x = CGeneral::GetRandomNumberInRange(-0.35f, 0.35f);
		dir.y = CGeneral::GetRandomNumberInRange(-0.35f, 0.35f);
		dir.z = amount + CGeneral::GetRandomNumberInRange(0.1f, 0.25f);
		int32 rotationSpeed = CGeneral::GetRandomNumberInRange(-40, 40);
		int32 frame = ++nFrameGen & 3;
		float size = CGeneral::GetRandomNumberInRange(0.02f, 0.2f);
		const RslRGBA &colour = nFrameGen & 1 ? colours[0] : colours[1];
		CParticle::AddParticle(PARTICLE_CAR_DEBRIS, pos, dir, nil, size, colour, rotationSpeed, 0, frame, 0);
		if (i % 7 == 0) {
			const RslRGBA colours2[4] = { { 160, 96, 96, 255 }, { 96, 160, 96, 255 }, { 96, 96, 160, 255 },
				{ 160, 160, 160, 255 } };
			CParticle::AddParticle(
				PARTICLE_DEBRIS, pos, dir * 0.5f, nil, 0.1f, colours2[nFrameGen & 3], rotationSpeed, 0, 1, 0);
		}
	}
	PlayOneShotScriptObject(SCRIPT_SOUND_METAL_COLLISION, pos, (uint32)object);
}

void
BreakEffect4(CVector pos, CObject *object, float amount)
{
	RslRGBA colours[2] = { { 200, 0, 0, 255 }, { 200, 200, 200, 255 } };
	amount *= 0.0002f;
	for (int32 i = 0; i < 32; i++) {
		CVector dir;
		dir.x = CGeneral::GetRandomNumberInRange(-0.35f, 0.35f);
		dir.y = CGeneral::GetRandomNumberInRange(-0.35f, 0.35f);
		dir.z = amount + CGeneral::GetRandomNumberInRange(0.1f, 0.25f);
		int32 rotationSpeed = CGeneral::GetRandomNumberInRange(-40, 40);
		int32 frame = ++nFrameGen & 3;
		float size = CGeneral::GetRandomNumberInRange(0.02f, 0.2f);
		const RslRGBA &colour = nFrameGen & 1 ? colours[0] : colours[1];
		CParticle::AddParticle(PARTICLE_CAR_DEBRIS, pos, dir, nil, size, colour, rotationSpeed, 0, frame, 0);
	}
	PlayOneShotScriptObject(SCRIPT_SOUND_METAL_COLLISION, pos, (uint32)object);
}

// a cloud that sinks slowly
void
BreakEffect7(CVector pos, CObject *object, float amount)
{
	const RslRGBA grey = { 128, 128, 128, 128 };
	for (int32 i = 0; i < 5; i++) {
		CVector dir;
		dir.x = CGeneral::GetRandomNumberInRange(-0.005f, 0.005f);
		dir.y = CGeneral::GetRandomNumberInRange(-0.005f, 0.005f);
		dir.z = CGeneral::GetRandomNumberInRange(-0.01f, 0.0f);
		int32 rotationSpeed = CGeneral::GetRandomNumberInRange(-40, 40);
		int32 frame = ++nFrameGen & 3;
		float size = CGeneral::GetRandomNumberInRange(0.1f, 0.1f);
		float factor = CGeneral::GetRandomNumberInRange(0.5f, 0.75f);
		RslRGBA colour = grey;
		colour.r *= factor;
		colour.g *= factor;
		colour.b *= factor;
		CParticle::AddParticle(PARTICLE_DRY_ICE, pos, dir, nil, size, colour, rotationSpeed, 0, frame, 0);
	}
	PlayOneShotScriptObject(SCRIPT_SOUND_OBJECT_DUST, pos, (uint32)object);
}

// a ring of heat haze, seen from the front
void
BreakEffect8(CVector pos)
{
	CVector dir;
	CVector toCamera(TheCamera.GetPosition().x - pos.x, TheCamera.GetPosition().y - pos.y, 0.0f);
	if (toCamera.MagnitudeSqr() < 0.01f)
		toCamera.x = 1.0f;
	toCamera.Normalise();
	CVector up(0.0f, 0.0f, 1.0f);
	CVector right = CrossProduct(up, toCamera);
	for (int32 i = 0; i < 12; i++) {
		int32 angle = i * (1024.0f / 12.0f);
		dir = up * (CParticle::Cos(angle & 0x3FF) * 0.1f) + right * (CParticle::Sin(angle & 0x3FF) * 0.1f);
		float size = CGeneral::GetRandomNumberInRange(1.5f, 2.0f);
		const RslRGBA colour = { 0, 0, 0, 0 };
		CParticle::AddParticle(PARTICLE_79, pos, dir, nil, size, colour, 0, 0, 0, 1000);
	}
	PlayOneShotScriptObject(SCRIPT_SOUND_39, pos);
}
