// Dollar bills that fly away and lie on the ground for a while (new in VCS). No name of the original is known
#include "formats.h"
#include "flyingdollars.h"
#include "general.h"
#include "render.h"
#include "rsl.h"
#include "texlist.h"
#include "timer.h"
#include "world.h"

cFlyingDollars *gpFlyingDollars = nil; // 488784

// 32f528
void
cFlyingDollars::Create()
{
	gpFlyingDollars = new cFlyingDollars("dollar");
}

// 32f568
void
cFlyingDollars::Remove()
{
	delete gpFlyingDollars;
	gpFlyingDollars = nil;
}

// 32f5a0
cFlyingDollars::cFlyingDollars(const char *texture)
{
	CTexListStore::PushCurrentTexList();
	CTexListStore::SetCurrentTexList(CTexListStore::FindTexListSlot("particle"));
	m_texture = RslTextureRead(texture, nil);
	m_raster = m_texture->raster;
	CTexListStore::PopCurrentTexList();
	m_lifeTime = 4000;
	m_next = 0;
	for (uint8 i = 0; i < NUM_FLYING_DOLLARS; i++) {
		m_dollars[i].m_bActive = false;
		m_dollars[i].m_bFlying = true;
		m_dollars[i].m_time = 0;
		m_dollars[i].m_matrix.px = 0.0f;
	}
	m_indices[0] = 0;
	m_indices[1] = 1;
	m_indices[2] = 2;
	m_indices[3] = 1;
	m_indices[4] = 3;
	m_indices[5] = 2;
}

// 32f6a0
cFlyingDollars::~cFlyingDollars() {}

// 32f738
void
cFlyingDollars::Add(int32 n, CVector pos, CVector dir, float spread)
{
	CVector forward = dir;
	forward.Normalise();
	CVector right = CrossProduct(forward, CVector(0.0f, 0.0f, 1.0f));
	dir.z = 4.0f * dir.Magnitude();

	for (int8 i = 0; i < n; i++) {
		m_dollars[m_next].m_matrix.rx = right.x;
		m_dollars[m_next].m_matrix.ry = right.y;
		m_dollars[m_next].m_matrix.rz = right.z;
		m_dollars[m_next].m_matrix.ux = 0.0f;
		m_dollars[m_next].m_matrix.uy = 0.0f;
		m_dollars[m_next].m_matrix.uz = 1.0f;
		CVector v = CrossProduct(m_dollars[m_next].m_matrix.GetRight(), m_dollars[m_next].m_matrix.GetUp());
		v.Normalise();
		m_dollars[m_next].m_matrix.fx = v.x;
		m_dollars[m_next].m_matrix.fy = v.y;
		m_dollars[m_next].m_matrix.fz = v.z;

		if (spread == 0.0f) {
			m_dollars[m_next].m_matrix.px = pos.x;
			m_dollars[m_next].m_matrix.py = pos.y;
			m_dollars[m_next].m_matrix.pz = pos.z;
		} else {
			CVector p = pos + right * CGeneral::GetRandomNumberInRange(-spread * 0.5f, spread * 0.5f);
			m_dollars[m_next].m_matrix.px = p.x;
			m_dollars[m_next].m_matrix.py = p.y;
			m_dollars[m_next].m_matrix.pz = p.z;
		}

		CVector speed = dir / 1.1f;
		float z = speed.z;
		speed.z += CGeneral::GetRandomNumberInRange(z / 3.0f, -z / 3.0f);
		speed += right * CGeneral::GetRandomNumberInRange(-0.4f, -0.4f); // no range in the original either
		m_dollars[m_next].m_speed = speed;
		m_dollars[m_next].m_turnSpeed = CVector(((base::Random() & 0x7F) - 0x40) * 0.007f,
			((base::Random() & 0x7F) - 0x40) * 0.007f, ((base::Random() & 0x7F) - 0x40) * 0.007f);
		m_dollars[m_next].m_time = 0;
		m_dollars[m_next].m_bActive = true;
		m_dollars[m_next].m_bFlying = true;
		m_next++;
		if (m_next >= NUM_FLYING_DOLLARS)
			m_next = 0;
	}
}

// 32fd78
void
cFlyingDollars::Update()
{
	//! MAYBE: MaxV in place of Max is chosen for the match
	uint8 last = MaxV<int32>(m_next, NUM_FLYING_DOLLARS) - 1;
	bool found = false;
	float ground;
	uint8 i = m_next;
	CVector pos = m_dollars[last].m_matrix.GetPosition();
	if (m_dollars[last].m_bActive)
		ground = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z, &found);
	if (!found)
		ground = 0.0f;

	for (uint8 n = 0; n < NUM_FLYING_DOLLARS; n++) {
		i--;
		if (i == 255)
			i = NUM_FLYING_DOLLARS - 1;
		if (!m_dollars[i].m_bActive)
			break;
		sFlyingDollar &dollar = m_dollars[i];
		dollar.m_time += CTimer::GetTimeStep();
		if (dollar.m_time > m_lifeTime) {
			dollar.m_bActive = false;
		} else {
			uint8 r = CGeneral::GetRandomNumberInRange(0, 60);
			if (dollar.m_bFlying) {
				dollar.m_speed *= 1.0f / 1.4f;
				dollar.m_speed.z += -0.03f;
				if (r == 2)
					dollar.m_speed.z = 0.7f;
				dollar.m_matrix.px += dollar.m_speed.x;
				dollar.m_matrix.py += dollar.m_speed.y;
				dollar.m_matrix.pz += dollar.m_speed.z;
				if (dollar.m_matrix.pz <= ground) {
					dollar.m_bFlying = false;
					dollar.m_matrix.pz = ground + 0.01f;
				}
				CVector v = CrossProduct(dollar.m_turnSpeed, dollar.m_matrix.GetRight());
				dollar.m_matrix.rx += v.x;
				dollar.m_matrix.ry += v.y;
				dollar.m_matrix.rz += v.z;
				v = CrossProduct(dollar.m_turnSpeed, dollar.m_matrix.GetForward());
				dollar.m_matrix.fx += v.x;
				dollar.m_matrix.fy += v.y;
				dollar.m_matrix.fz += v.z;
				v = CrossProduct(dollar.m_turnSpeed, dollar.m_matrix.GetUp());
				dollar.m_matrix.ux += v.x;
				dollar.m_matrix.uy += v.y;
				dollar.m_matrix.uz += v.z;
			}
		}
	}
}

// 330188
void
cFlyingDollars::Render()
{
	uint8 i = m_next;
	TempBufferIndicesStored = 0;
	TempBufferVerticesStored = 0;

	for (uint8 n = 0; n < NUM_FLYING_DOLLARS - 1; n++) {
		i--;
		if (i == 255)
			i = NUM_FLYING_DOLLARS - 1;
		if (!m_dollars[i].m_bActive)
			break;
		CVector corner0, corner1, corner2, corner3;
		CVector forward = m_dollars[i].m_matrix.GetForward();
		if (!m_dollars[i].m_bFlying && forward.x != 0.0f && forward.y != 0.0f)
			forward.z = 0.0f;
		forward.Normalise();
		CVector right = m_dollars[i].m_matrix.GetRight();
		if (!m_dollars[i].m_bFlying && right.x != 0.0f && right.y != 0.0f)
			right.z = 0.0f;
		right.Normalise();

		corner0 = m_dollars[i].m_matrix.GetPosition();
		corner1 = m_dollars[i].m_matrix.GetPosition() + forward * 0.4f;
		corner2 = m_dollars[i].m_matrix.GetPosition() + right * 0.22f;
		corner3 = m_dollars[i].m_matrix.GetPosition() + forward * 0.4f + right * 0.22f;
		TempVertexBuffer[TempBufferVerticesStored + 0].SetPos(corner0.x, corner0.y, corner0.z);
		TempVertexBuffer[TempBufferVerticesStored + 1].SetPos(corner1.x, corner1.y, corner1.z);
		TempVertexBuffer[TempBufferVerticesStored + 2].SetPos(corner2.x, corner2.y, corner2.z);
		TempVertexBuffer[TempBufferVerticesStored + 3].SetPos(corner3.x, corner3.y, corner3.z);
		TempVertexBuffer[TempBufferVerticesStored + 0].SetRGBA(100, 100, 100, 200);
		TempVertexBuffer[TempBufferVerticesStored + 1].SetRGBA(100, 100, 100, 200);
		TempVertexBuffer[TempBufferVerticesStored + 2].SetRGBA(100, 100, 100, 200);
		TempVertexBuffer[TempBufferVerticesStored + 3].SetRGBA(100, 100, 100, 200);
		TempVertexBuffer[TempBufferVerticesStored + 0].SetU(0.0f);
		TempVertexBuffer[TempBufferVerticesStored + 0].SetV(0.0f);
		TempVertexBuffer[TempBufferVerticesStored + 1].SetU(1.0f);
		TempVertexBuffer[TempBufferVerticesStored + 1].SetV(0.0f);
		TempVertexBuffer[TempBufferVerticesStored + 2].SetU(0.0f);
		TempVertexBuffer[TempBufferVerticesStored + 2].SetV(1.0f);
		TempVertexBuffer[TempBufferVerticesStored + 3].SetU(1.0f);
		TempVertexBuffer[TempBufferVerticesStored + 3].SetV(1.0f);
		for (uint8 j = 0; j < 6; j++)
			TempBufferRenderIndexList[TempBufferIndicesStored + j] = m_indices[j] + TempBufferVerticesStored;
		TempBufferIndicesStored += 6;
		TempBufferVerticesStored += 4;
	}

	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)FALSE);
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
	RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)TRUE);
	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, m_raster);
	if (TempBufferIndicesStored != 0 && Draw3DBegin(TempVertexBuffer, TempBufferVerticesStored, nil, 1)) {
		Draw3DIndexedPrimitive(rslPRIMTYPETRILIST, TempBufferRenderIndexList, TempBufferIndicesStored);
		Draw3DEnd();
	}
	RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)FALSE);
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)FALSE);
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
}
