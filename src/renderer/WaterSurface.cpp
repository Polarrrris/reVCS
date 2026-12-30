// CWaterSurface: the waves near the camera (new in VCS, 0x11A458..0x11B288; in LCS CWaterLevel::CalcWaves did a part of
// it). File name ours
#include "waterlevel.h"
#include "timer.h"
#include "animblend.h"
#include "types.h"

#define WATER_TWOPI 6.283f // 2 * 3.1415, not the TWOPI of the other files
#define WATER_ANGLE ((CTimer::GetTimeInMilliseconds() & 4095) * (WATER_TWOPI / 4096.0f))

float fWaterLightA = 96.0f, fWaterLightB = 10.0f, fWaterLightC = 90.0f; // names ours, as the following
float fNoiseUVScale = 0.0125f;
float fNoiseNormalScale = 0.2f;
float fNoisePersistence = 0.8f;
float fWaveWindOffset = 0.0f; // 0x48651C, name ours

CWaterSurface::CWaterSurface(float sizeX, float sizeY)
{
	m_current = 0;
	unk_4 = 0;
	m_colour = 0xFF0000FF;
	unk_8 = 0;
	unk_C = 0;
	uint16 n = 0;
	int32 stride = 2 * SURFACE_POINTS;
	for (uint16 strip = 0; strip < SURFACE_STRIPS; strip++) {
		for (uint16 i = strip * stride; i < strip * stride + SURFACE_POINTS; i++) {
			m_indices[n++] = i;
			m_indices[n++] = i + SURFACE_POINTS;
		}
		for (uint16 i = strip * stride + (stride - 1); i > strip * stride + SURFACE_POINTS - 1; i--) {
			m_indices[n++] = i;
			m_indices[n++] = i + SURFACE_POINTS;
		}
	}
	for (int32 b = 0; b < 2; b++) {
		tSurfaceVertex *vertex = m_vertices[b];
		for (int32 i = 0; i < SURFACE_POINTS; i++)
			for (int32 j = 0; j < SURFACE_POINTS; j++) {
				vertex->u = i * 8.0f;
				vertex->v = j * 8.0f;
				vertex->x = i * 2;
				vertex->y = j * 2;
				if (i == SURFACE_POINTS - 1)
					vertex->x += 0.015f;
				if (j == SURFACE_POINTS - 1)
					vertex->y += 0.015f;
				vertex->z = 0.0f;
				vertex++;
			}
	}
}

void
CWaterSurface::Suspend()
{
}

void
CWaterSurface::CalcWaves(float wind)
{
	wind += fWaveWindOffset;
	if (wind > 1.0f)
		wind = 1.0f;
	float fAngle = WATER_ANGLE;

	float waveX[SURFACE_POINTS]; // by x
	float ripple[2 * SURFACE_POINTS - 1]; // by y - x
	float shape[SURFACE_POINTS]; // 0 at the edges of the tile
	float base = wind * 0.9f;
	for (int32 i = 0; i < SURFACE_POINTS; i++)
		waveX[i] = base + (base + 0.05f) * Sin(fAngle + i * (WATER_TWOPI / 17.0f));
	waveX[SURFACE_POINTS - 1] = waveX[0];

	float amplitude = wind * 0.1f + 0.075f;
	float sign = 1.0f;
	for (int32 i = 0; i < 2 * SURFACE_POINTS - 1; i++) {
		ripple[i] = Cos(fAngle + i * (WATER_TWOPI / 8.0f)) * amplitude * sign;
		sign = -sign;
	}

	float swell = Sin(fAngle + 8.0f * PI) * (wind * 0.9f + 0.1f);
	for (int32 i = 1; i < SURFACE_POINTS - 1; i++)
		shape[i] = Sin(i * (PI / 17.0f));
	shape[0] = 0.0f;
	shape[SURFACE_POINTS - 1] = 0.0f;

	float fTime = CTimer::GetTimeStep() * 0.02f;
	gpWaterNoise->SetPersistence(fNoisePersistence);
	gpWaterNoise->Update(fTime);
	CWaterLevel::msWavyWaterModel->SetAmbient(0x7F7F7F);
	CWaterLevel::msWavyWaterModel->SetLight(fWaterLightA, fWaterLightB, fWaterLightC);
	CWaterLevel::msWavyWaterModel->BeginVertices();

	tSurfaceVertex *vertex = m_vertices[m_current];
	int32 n = 0;
	for (int32 i = 0; i < SURFACE_POINTS; i++)
		for (int32 j = 0; j < SURFACE_POINTS; j++) {
			int32 x = 0, y = 0;
			if (i != SURFACE_POINTS - 1)
				x = i;
			if (j != SURFACE_POINTS - 1)
				y = j;
			float z = waveX[i] + shape[x] * shape[y] * swell;
			int32 d = y - x + SURFACE_POINTS;
			m_heights[n] = z;
			n++;
			z += ripple[d];
			vertex->z = z;
			vertex++;
			CWaterLevel::msWavyWaterModel->SelectVertex(i, j);
			CWaterLevel::msWavyWaterModel->SetPositionComponent(z, 2);
		}

	float fx = 0.0f;
	float fStep = 1.0f / 16.0f;
	vertex = m_vertices[m_current];
	for (int32 i = 0; i < SURFACE_POINTS; i++) {
		float fy = 0.0f;
		for (int32 j = 0; j < SURFACE_POINTS; j++, fy += 1.0f / 16.0f) {
			tSurfaceVertex *first = &vertex[i * SURFACE_POINTS];
			tSurfaceVertex *cur = &vertex[j + i * SURFACE_POINTS];
			if (j == SURFACE_POINTS - 1) {
				cur->normal.x = first->normal.x;
				cur->normal.y = first->normal.y;
				cur->normal.z = first->normal.z;
			} else if (i == SURFACE_POINTS - 1) {
				cur->normal.x = vertex[j].normal.x;
				cur->normal.y = vertex[j].normal.y;
				cur->normal.z = vertex[j].normal.z;
			} else {
				tSurfaceVertex *left =
					j == 0 ? &vertex[i * SURFACE_POINTS + SURFACE_POINTS - 1] : &vertex[(j - 1) + i * SURFACE_POINTS];
				tSurfaceVertex *right =
					j == SURFACE_POINTS - 1 ? &vertex[i * SURFACE_POINTS] : &vertex[(j + 1) + i * SURFACE_POINTS];
				tSurfaceVertex *up =
					i == 0 ? &vertex[(SURFACE_POINTS - 1) * SURFACE_POINTS + j] : &vertex[j + (i - 1) * SURFACE_POINTS];
				tSurfaceVertex *down = i == SURFACE_POINTS - 1 ? &vertex[j] : &vertex[j + (i + 1) * SURFACE_POINTS];
				float z = cur->z;
				CVector vA(4.0f, 0.0f, (z - up->z) - (z - down->z));
				CVector vB(0.0f, 4.0f, (z - left->z) - (z - right->z));
				CVector norm = CrossProduct(vA, vB);
				norm.Normalise();
				cur->normal.x = norm.x;
				cur->normal.y = norm.y;
				cur->normal.z = norm.z;
			}

			CVuVector norm;
			norm.x = cur->normal.x;
			norm.y = cur->normal.y;
			norm.z = cur->normal.z;
			norm.w = 1.0f;
			CWaterLevel::msWavyWaterModel->SelectVertex(i, j);
			tNoise noise = gpWaterNoise->Get(fx, fy);
			norm.x += fNoiseNormalScale * noise.x;
			norm.y += fNoiseNormalScale * noise.y;
			((CVector &)norm).Normalise();
			CWaterLevel::msWavyWaterModel->SetNormal(norm.x, norm.y, norm.z);
			CWaterLevel::msWavyWaterModel->SetUV(
				i / 16.0f + TEXTURE_ADDU + fNoiseUVScale * noise.z, j / 16.0f + TEXTURE_ADDV + fNoiseUVScale * noise.w);
		}
		fx += fStep;
	}
	CWaterLevel::msWavyWaterModel->EndVertices();
}

inline int32
WrapDown(int32 i)
{
	if (i < 0)
		i = SURFACE_POINTS - 1;
	return i;
}
inline int32
WrapUp(int32 i)
{
	if (i >= SURFACE_POINTS)
		i = 0;
	return i;
}

// The cell of the tile at a place in the world: the indices of its corners and the position in it
#define SURFACE_CELL \
	fX = fX + WATER_OFFSET + WATER_OFFSET_X; \
	fY = fY + WATER_OFFSET; \
	int32 sectorX = fX / SMALL_SECTOR_SIZE; \
	int32 sectorY = fY / SMALL_SECTOR_SIZE; \
	fX -= sectorX * SMALL_SECTOR_SIZE; \
	fX *= 0.5f; \
	fY -= sectorY * SMALL_SECTOR_SIZE; \
	fY *= 0.5f; \
	int32 x0 = WrapDown(fX); \
	int32 y0 = WrapDown(fY); \
	int32 x1 = WrapUp(fX + 1.0f); \
	int32 y1 = WrapUp(fY + 1.0f);

void
CWaterSurface::GetVertices(float fX, float fY, float *fracX, float *fracY, tSurfaceVertex **vertices)
{
	SURFACE_CELL
	vertices[0] = &m_vertices[m_current][y0 + x0 * SURFACE_POINTS];
	vertices[1] = &m_vertices[m_current][y0 + x1 * SURFACE_POINTS];
	vertices[2] = &m_vertices[m_current][y1 + x0 * SURFACE_POINTS];
	vertices[3] = &m_vertices[m_current][y1 + x1 * SURFACE_POINTS];
	fX -= x0;
	fY -= y0;
	*fracX = fX;
	*fracY = fY;
}

float
CWaterSurface::GetHeight(float fX, float fY)
{
	SURFACE_CELL
	float fracX = fX - x0, fracY = fY - y0;
	int32 row0 = x0 * SURFACE_POINTS, row1 = x1 * SURFACE_POINTS;
	float h00 = m_heights[y0 + row0];
	float h10 = m_heights[y0 + row1];
	float h01 = m_heights[y1 + row0];
	float h11 = m_heights[y1 + row1];
	return h00 * ((1.0f - fracX) * (1.0f - fracY)) + h10 * (fracX * (1.0f - fracY)) + h01 * ((1.0f - fracX) * fracY) +
		h11 * (fracX * fracY);
}
